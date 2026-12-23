/* THE DEEP x86 - headless host platform for tests (Linux).
 * Virtual clock: every plat_present() advances 20 ms; plat_idle() 1 ms.
 * Script (env THEDEEP_SCRIPT): one command per line
 *   wait N        let N presented frames pass
 *   press KEY     key down, 3 frames, key up
 *   down KEY / up KEY
 *   type TEXT     press each character
 *   shot FILE     write the screen as PPM
 *   quit
 * Sound is mixed into THEDEEP_WAV (if set) at 22050 Hz stereo. */
unsigned long plat_free(void) { return 0; }
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "plat.h"

volatile uint8_t key_down[256];
int snd_rate = 22050;
char plat_info[256] = "host test runner";
static uint8_t pal[768];
static uint32_t vclock;
static FILE *scr, *wav, *vdump;
static long wav_bytes;
static int wait_n, frames;
static int kq[64], kq_h, kq_t;
static int pend_up[256];
static uint8_t last_fb[SCR_W * SCR_H];

static void push(int c) { int n = (kq_h + 1) & 63; if (n != kq_t) { kq[kq_h] = c; kq_h = n; } }
int plat_getkey(void) { int c; if (kq_t == kq_h) return 0; c = kq[kq_t]; kq_t = (kq_t + 1) & 63; return c; }
void plat_inject(int c) { int n = (kq_h + 1) & 63; if (n != kq_t) { kq[kq_h] = c; kq_h = n; } }
uint32_t plat_ms(void) { return vclock; }
#include <time.h>
uint32_t plat_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (uint32_t)(t.tv_sec * 1000000ull + t.tv_nsec / 1000); }
int plat_joy(void) { return 0; }
const char *plat_name(void) { return plat_info; }

static const struct { const char *n; int c; } names[] = {
    {"ESC", SC_ESC}, {"SPACE", SC_SPACE}, {"ENTER", SC_ENTER}, {"TAB", SC_TAB}, {"BKSP", SC_BKSP},
    {"UP", SC_UP}, {"DOWN", SC_DOWN}, {"LEFT", SC_LEFT}, {"RIGHT", SC_RIGHT}, {"DEL", SC_DEL},
    {"F1", SC_F1}, {"F2", SC_F2}, {"F3", SC_F3}, {"F4", SC_F4}, {"F5", SC_F5}, {"F12", SC_F12},
    {"LSHIFT", SC_LSHIFT}, {"SEMI", SC_SEMI}, {"COMMA", SC_COMMA}, {"DOT", SC_DOT}, {"MINUS", SC_MINUS},
    {"PGUP", SC_PGUP}, {"PGDN", SC_PGDN}, {"HOME", SC_HOME}, {"END", SC_END}, {0, 0}};
static const char *qwerty = "QWERTYUIOP";
static const char *asdf = "ASDFGHJKL";
static const char *zxcv = "ZXCVBNM";
int host_code(const char *s)
{
    int i;
    for (i = 0; names[i].n; i++) if (!strcmp(names[i].n, s)) return names[i].c;
    if (strlen(s) == 1) {
        int c = toupper((unsigned char)s[0]);
        const char *p;
        if (c >= '1' && c <= '9') return SC_1 + c - '1';
        if (c == '0') return SC_0;
        if ((p = strchr(qwerty, c))) return SC_Q + (p - qwerty);
        if ((p = strchr(asdf, c))) return SC_A + (p - asdf);
        if ((p = strchr(zxcv, c))) return SC_Z + (p - zxcv);
        if (c == ' ') return SC_SPACE;
    }
    return strtol(s, NULL, 16);
}

static void kdown(int c) { if (!key_down[c]) push(c); key_down[c] = 1; }
static void shot(const char *fn)
{
    FILE *f = fopen(fn, "wb");
    int i;
    if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", SCR_W, SCR_H);
    for (i = 0; i < SCR_W * SCR_H; i++) fwrite(pal + last_fb[i] * 3, 1, 3, f);
    fclose(f);
}

static void script_step(void)
{
    char line[512];
    int i;
    for (i = 0; i < 256; i++) if (pend_up[i] && --pend_up[i] == 0) key_down[i] = 0;
    if (wait_n > 0) { wait_n--; return; }
    while (scr && fgets(line, sizeof line, scr)) {
        char cmd[32], arg[480];
        arg[0] = 0;
        line[strcspn(line, "\r\n")] = 0;
        if (sscanf(line, "%31s %479[^\n]", cmd, arg) < 1 || cmd[0] == '#') continue;
        if (!strcmp(cmd, "wait")) { wait_n = atoi(arg) - 1; return; }
        if (!strcmp(cmd, "press")) { int c = host_code(arg); kdown(c); pend_up[c] = 3; wait_n = 5; return; }
        if (!strcmp(cmd, "hold")) { char k[32]; int n = 10; sscanf(arg, "%31s %d", k, &n); { int c = host_code(k); kdown(c); pend_up[c] = n; } continue; }
        if (!strcmp(cmd, "down")) { kdown(host_code(arg)); continue; }
        if (!strcmp(cmd, "up")) { key_down[host_code(arg)] = 0; continue; }
        if (!strcmp(cmd, "type")) {
            char *p;
            for (p = arg; *p; p++) { char k[2] = {*p, 0}; int c = host_code(k); push(c); }
            wait_n = 3; return;
        }
        if (!strcmp(cmd, "shot")) { shot(arg); continue; }
        if (!strcmp(cmd, "quit")) { plat_shutdown(); exit(0); }
        fprintf(stderr, "script: unknown '%s'\n", line);
    }
    if (scr && feof(scr)) { fprintf(stderr, "script ended at frame %d\n", frames); plat_shutdown(); exit(0); }
}

int plat_init(void)
{
    const char *s = getenv("THEDEEP_SCRIPT"), *w = getenv("THEDEEP_WAV");
    if (s) scr = fopen(s, "r");
    if (getenv("THEDEEP_VDUMP")) vdump = fopen(getenv("THEDEEP_VDUMP"), "wb");   /* every frame as raw rgb24 (videos) */
    if (w) { wav = fopen(w, "wb"); if (wav) fwrite("RIFF\0\0\0\0WAVEfmt \20\0\0\0\1\0\2\0\42\126\0\0\210\130\1\0\4\0\20\0data\0\0\0\0", 1, 44, wav); }
    return 0;
}

static void wr32(FILE *f, long pos, uint32_t v) { uint8_t b[4] = {v, v >> 8, v >> 16, v >> 24}; fseek(f, pos, SEEK_SET); fwrite(b, 1, 4, f); }
void plat_shutdown(void)
{
    if (vdump) { fclose(vdump); vdump = NULL; }
    if (wav) { wr32(wav, 4, 36 + wav_bytes); wr32(wav, 40, wav_bytes); fclose(wav); wav = NULL; }
}

void plat_setpal(const uint8_t *rgb, int first, int n) { memcpy(pal + first * 3, rgb, n * 3); }

static void audio_frame(int ms)
{
    static int16_t buf[22050 * 2];
    static double acc;
    int n;
    acc += 22050.0 * ms / 1000.0;
    n = (int)acc; acc -= n;
    mix_render(buf, n);
    if (wav) { fwrite(buf, 4, n, wav); wav_bytes += n * 4; }
}

void plat_present(const uint8_t *fb, const uint8_t *dirty)
{
    (void)dirty;
    memcpy(last_fb, fb, sizeof last_fb);
    if (vdump) { static uint8_t row[SCR_W * 3]; int y, x; for (y = 0; y < SCR_H; y++) { for (x = 0; x < SCR_W; x++) memcpy(row + 3 * x, pal + 3 * fb[y * SCR_W + x], 3); fwrite(row, 1, sizeof row, vdump); } }
    vclock += 20;
    frames++;
    audio_frame(20);
    script_step();
}
void plat_idle(void) { vclock += 1; audio_frame(1); }
void plat_audio_pump(void) {}
