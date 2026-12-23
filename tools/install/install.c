/* INSTALL.EXE: THE DEEP's DOS installer (16-bit real mode, Open Watcom).
 *
 * One file: this program with the packed game appended (tools/mkinst.py).
 * It checks the machine (memory, VESA 640x480x256, Sound Blaster, joystick,
 * disk space), asks the language, the target directory, the sound card
 * settings, the keyboard layout, the controls and the difficulty, unpacks
 * the game with CRC check, then writes THEDEEP.CFG and THEDEEP.BAT for this
 * machine.  An existing install is updated: saves, career, hall of fame and
 * key settings stay.
 *
 * Text mode 80x25; the Hungarian accented letters are made from the VGA ROM
 * font and loaded into the character slots 80h..91h.
 *
 * Test switches: /K:file  keys from a file (one per line: ENTER ESC UP DOWN
 *                         LEFT RIGHT TAB BKSP, T:text, SHOT:file = screen dump)
 *                /D:dir   default target directory
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <dos.h>
#include <conio.h>
#include <direct.h>
#include <process.h>
#include <malloc.h>
#include "inflate.h"

typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned long u32;

/* ------------------------------------------------------------ texts */
static int L = 0;                       /* 0 magyar, 1 English */
#define T(hu, en) (L ? (en) : (hu))

/* ------------------------------------------------------------ screen */
static u16 __far *scr = (u16 __far *)MK_FP(0xB800, 0);
static int vga_ok = 0;

/* UTF-8 to the screen codes: the Hungarian letters live in 80h..91h */
static const char *const acc_utf[18] = {"á","é","í","ó","ö","ő","ú","ü","ű","Á","É","Í","Ó","Ö","Ő","Ú","Ü","Ű"};
static int next_ch(const char **ps)
{
    const unsigned char *s = (const unsigned char *)*ps;
    int i;
    if (*s < 0x80) { *ps += 1; return *s; }
    for (i = 0; i < 18; i++) {
        size_t n = strlen(acc_utf[i]);
        if (!memcmp(s, acc_utf[i], n)) { *ps += n; return vga_ok ? 0x80 + i : "aeiooouuuAEIOOOUUU"[i]; }
    }
    if (s[0] == 0xE2 && s[1] == 0x80 && s[2] == 0x93) { *ps += 3; return '-'; }   /* en dash */
    if (s[0] == 0xC2 && s[1] == 0xB0) { *ps += 2; return 0xF8; }                   /* degree */
    *ps += 1;
    while ((**ps & 0xC0) == 0x80) *ps += 1;
    return '?';
}
static int ulen(const char *s) { int n = 0; while (*s) { next_ch(&s); n++; } return n; }

static void putc_at(int x, int y, int a, int c) { if (x >= 0 && x < 80 && y >= 0 && y < 25) scr[y * 80 + x] = (u16)((a << 8) | (c & 255)); }
static int puts_at(int x, int y, int a, const char *s)
{
    while (*s) { int c = next_ch(&s); putc_at(x++, y, a, c); }
    return x;
}
static void fill(int x, int y, int w, int h, int a, int c)
{
    int i, j;
    for (j = 0; j < h; j++) for (i = 0; i < w; i++) putc_at(x + i, y + j, a, c);
}
static void center(int y, int a, const char *s) { puts_at(40 - ulen(s) / 2, y, a, s); }

static void box(int x, int y, int w, int h, int a, const char *title)
{
    int i;
    fill(x, y, w, h, a, ' ');
    for (i = 1; i < w - 1; i++) { putc_at(x + i, y, a, 0xCD); putc_at(x + i, y + h - 1, a, 0xCD); }
    for (i = 1; i < h - 1; i++) { putc_at(x, y + i, a, 0xBA); putc_at(x + w - 1, y + i, a, 0xBA); }
    putc_at(x, y, a, 0xC9); putc_at(x + w - 1, y, a, 0xBB); putc_at(x, y + h - 1, a, 0xC8); putc_at(x + w - 1, y + h - 1, a, 0xBC);
    for (i = 0; i < h; i++) { int k = (y + i + 1) * 80 + x + w; if (y + i + 1 < 25) { if (x + w < 80) scr[k] = (scr[k] & 0xFF) | 0x0800; if (x + w + 1 < 80) scr[k + 1] = (scr[k + 1] & 0xFF) | 0x0800; } }
    for (i = 2; i < w + 2; i++) { int k = (y + h) * 80 + x + i; if (y + h < 25 && x + i < 80) scr[k] = (scr[k] & 0xFF) | 0x0800; }
    if (title) { int n = ulen(title) + 2; puts_at(x + (w - n) / 2, y, a, " "); puts_at(x + (w - n) / 2 + 1, y, (a & 0xF0) | 0x0E, title); puts_at(x + (w - n) / 2 + n - 1, y, a, " "); }
}

#define A_BG   0x17    /* desktop: grey on blue */
#define A_WIN  0x1F    /* window: white on blue */
#define A_TXT  0x1F
#define A_DIM  0x17
#define A_HI   0x1E    /* yellow on blue */
#define A_SEL  0x30    /* black on cyan */
#define A_OK   0x1A    /* green */
#define A_BAD  0x1C    /* red */
#define A_BAR  0x70    /* black on grey */

static const char *build_id = "";

static void desktop(const char *step)
{
    int i;
    fill(0, 0, 80, 25, A_BG, 0xB0);
    fill(0, 0, 80, 1, A_BAR, ' ');
    puts_at(1, 0, A_BAR, "THE DEEP");
    puts_at(10, 0, 0x78, T("– HMS UNDERTOW, Málta 1940–1944 – telepítő", "– HMS UNDERTOW, Malta 1940–1944 – installer"));
    puts_at(79 - ulen(build_id), 0, 0x78, build_id);
    fill(0, 24, 80, 1, A_BAR, ' ');
    puts_at(1, 24, A_BAR, step);
    i = 79 - ulen(T("ESC: vissza", "ESC: back"));
    puts_at(i, 24, A_BAR, T("ESC: vissza", "ESC: back"));
}

/* INT 10h 1130h / 1110h use ES:BP, which REGS has no field for */
static u8 __far *rom_font(void);
#pragma aux rom_font = \
    "push bp" "mov ax,1130h" "mov bh,6" "int 10h" "mov ax,bp" "mov dx,es" "pop bp" \
    value [dx ax] modify [bx cx es];
static void load_font(u8 __far *tab, int n, int first);
#pragma aux load_font = \
    "push bp" "mov bp,bx" "mov ax,1110h" "mov bx,1000h" "int 10h" "pop bp" \
    parm [es bx] [cx] [dx] modify [ax bx];

/* the accented letters: made from the ROM 8x16 font (CP437 glyphs where it has them) */
static void make_font(void)
{
    union REGS r;
    struct SREGS sr;
    static u8 tab[18 * 16];
    u8 __far *rom;
    int i, j;
    /* sources: base glyph, and which accent: 1 acute, 2 double acute, 3 keep (CP437 has it) */
    static const u8 src[18] = {0xA0, 0x82, 0xA1, 0xA2, 0x94, 0x94, 0xA3, 0x81, 0x81, 0x8E, 0x90, 'I', 0x99, 0x99, 0x99, 0x9A, 0x9A, 0x9A};
    static const u8 how[18] = {3, 3, 3, 3, 3, 2, 3, 3, 2, 1, 3, 4, 1, 3, 2, 1, 3, 2};
    r.x.ax = 0x1A00; int86(0x10, &r, &r);
    if (r.h.al != 0x1A) return;                 /* not VGA: plain letters */
    rom = rom_font();
    for (i = 0; i < 18; i++) {
        u8 *g = tab + i * 16;
        for (j = 0; j < 16; j++) g[j] = rom[src[i] * 16 + j];
        if (how[i] == 1 || how[i] == 2) {       /* replace the umlaut dots (the top rows down to the first empty one) */
            int a = 0, b;
            while (a < 16 && !g[a]) a++;
            b = a;
            while (b < 16 && g[b]) b++;
            for (j = a; j < b; j++) g[j] = 0;
            if (b - a >= 2) { g[a] = how[i] == 1 ? 0x0C : 0x36; g[a + 1] = how[i] == 1 ? 0x18 : 0x6C; }
            else { g[a] = how[i] == 1 ? 0x18 : 0x6C; if (a > 0) g[a - 1] = how[i] == 1 ? 0x0C : 0x36; }
        } else if (how[i] == 4) {               /* capital I: squeeze it one row down, acute on top */
            u8 t[16];
            int a = 0;
            for (j = 0; j < 16; j++) t[j] = g[j];
            while (a < 16 && !t[a]) a++;
            for (j = 0; j < 16; j++) g[j] = 0;
            for (j = a; j < 15; j++) if (j != a + 1) g[j + (j > a + 1 ? 0 : 1)] = t[j];
            g[a - 2 >= 0 ? a - 2 : 0] = 0x0C; g[a - 1 >= 0 ? a - 1 : 0] = 0x18;
        }
    }
    load_font((u8 __far *)tab, 18, 0x80);
    vga_ok = 1;
}

static void cursor_off(void) { union REGS r; r.h.ah = 1; r.x.cx = 0x2000; int86(0x10, &r, &r); }
static void cursor_at(int x, int y) { union REGS r; r.h.ah = 2; r.h.bh = 0; r.h.dh = (u8)y; r.h.dl = (u8)x; int86(0x10, &r, &r); r.h.ah = 1; r.x.cx = 0x0D0E; int86(0x10, &r, &r); }
static void text_mode(void) { union REGS r; r.x.ax = 0x0003; int86(0x10, &r, &r); }
static void blink_off(void) { union REGS r; r.x.ax = 0x1003; r.h.bl = 0; int86(0x10, &r, &r); }

/* ------------------------------------------------------------ keys (BIOS, or the test file) */
#define K_ENTER 13
#define K_ESC 27
#define K_TAB 9
#define K_BKSP 8
#define K_UP 0x148
#define K_DOWN 0x150
#define K_LEFT 0x14B
#define K_RIGHT 0x14D
#define K_HOME 0x147
#define K_END 0x14F
#define K_DEL 0x153
static FILE *kfile = 0;
static FILE *trf = 0;
#define TR(x) do { if (trf) { fprintf(trf, "%s\n", x); fflush(trf); } } while (0)
static char ktext[80];
static int kti = 0;

static void shot(const char *fn)
{   /* test: the text screen (char, attr) + the 256 x 16 font as it is now */
    FILE *f = fopen(fn, "wb");
    union REGS r;
    struct SREGS sr;
    u8 __far *rom;
    int i, j;
    if (!f) return;
    for (i = 0; i < 2000; i++) { fputc(scr[i] & 255, f); fputc(scr[i] >> 8, f); }
    rom = rom_font();
    /* read the live font from plane 2 */
    outpw(0x3C4, 0x0402); outpw(0x3C4, 0x0704); outpw(0x3CE, 0x0204); outpw(0x3CE, 0x0005); outpw(0x3CE, 0x0006);
    for (i = 0; i < 256; i++) for (j = 0; j < 16; j++) fputc(((u8 __far *)MK_FP(0xA000, 0))[i * 32 + j], f);
    outpw(0x3C4, 0x0302); outpw(0x3C4, 0x0304); outpw(0x3CE, 0x0004); outpw(0x3CE, 0x1005); outpw(0x3CE, 0x0E06);
    (void)rom;
    fclose(f);
}

static int getkey(void)
{
    if (kfile) {
        char ln[100];
        for (;;) {
            if (ktext[kti]) return (u8)ktext[kti++];
            if (!fgets(ln, sizeof ln, kfile)) { fclose(kfile); kfile = 0; break; }
            ln[strcspn(ln, "\r\n")] = 0;
            TR(ln);
            if (!strncmp(ln, "SHOT:", 5)) { shot(ln + 5); continue; }
            if (!strncmp(ln, "T:", 2)) { strcpy(ktext, ln + 2); kti = 0; continue; }
            if (!strcmp(ln, "ENTER")) return K_ENTER;
            if (!strcmp(ln, "ESC")) return K_ESC;
            if (!strcmp(ln, "UP")) return K_UP;
            if (!strcmp(ln, "DOWN")) return K_DOWN;
            if (!strcmp(ln, "LEFT")) return K_LEFT;
            if (!strcmp(ln, "RIGHT")) return K_RIGHT;
            if (!strcmp(ln, "TAB")) return K_TAB;
            if (!strcmp(ln, "BKSP")) return K_BKSP;
            if (!strcmp(ln, "END")) return K_END;
            if (!strcmp(ln, "QUIT")) { text_mode(); exit(3); }
        }
    }
    {
        union REGS r;
        r.h.ah = 0; int86(0x16, &r, &r);
        if (r.h.al == 0 || r.h.al == 0xE0) return 0x100 | r.h.ah;
        return r.h.al;
    }
}

/* ------------------------------------------------------------ the machine */
static u32 xms_kb = 0, ext_kb = 0;
static int has_xms = 0;
static int vesa_ver = 0, vesa_101 = 0, vesa_lfb = 0;
static char vesa_name[40] = "";
static int sb_found = 0, sb_ver = 0;      /* 0 none; DSP version major*256+minor */
static char blaster[64] = "";
static int blaster_env = 0;
static int joy_found = 0;
static int dos_major = 0;

static void __far *xms_entry;
static u16 xms_free_kb(void);
#pragma aux xms_free_kb = \
    "mov ah,8" \
    "call dword ptr xms_entry" \
    value [dx] modify [ax bx cx dx];

static void probe_memory(void)
{
    union REGS r;
    struct SREGS sr;
    r.x.ax = 0x4300; int86(0x2F, &r, &r);
    if (r.h.al == 0x80) {
        r.x.ax = 0x4310; int86x(0x2F, &r, &r, &sr);
        xms_entry = MK_FP(sr.es, r.x.bx);
        has_xms = 1;
        xms_kb = xms_free_kb();
    }
    r.h.ah = 0x88; int86(0x15, &r, &r);
    if (!r.x.cflag) ext_kb = r.x.ax;
}

static void probe_vesa(void)
{
    static u8 __far buf[512];
    union REGS r;
    struct SREGS sr;
    _fmemcpy(buf, "VBE2", 4);
    r.x.ax = 0x4F00; r.x.di = FP_OFF(buf); sr.es = FP_SEG(buf);
    int86x(0x10, &r, &r, &sr);
    if (r.x.ax != 0x004F || _fmemcmp(buf, "VESA", 4)) return;
    vesa_ver = buf[4] | (buf[5] << 8);
    {
        char __far *nm = (char __far *)MK_FP(*(u16 __far *)(buf + 8), *(u16 __far *)(buf + 6));
        int i;
        for (i = 0; i < 38 && nm[i]; i++) vesa_name[i] = (char)(nm[i] >= 32 && nm[i] < 127 ? nm[i] : ' ');
        vesa_name[i] = 0;
    }
    _fmemset(buf, 0, 256);
    r.x.ax = 0x4F01; r.x.cx = 0x101; r.x.di = FP_OFF(buf); sr.es = FP_SEG(buf);
    int86x(0x10, &r, &r, &sr);
    if (r.x.ax == 0x004F && (buf[0] & 1)) { vesa_101 = 1; vesa_lfb = vesa_ver >= 0x200 && (buf[0] & 0x80); }
}

static void delay_us(unsigned n) { while (n--) inp(0x80); }     /* ~1 us per port read on ISA */

static int dsp_reset(unsigned base)
{
    int i;
    outp(base + 6, 1); delay_us(10); outp(base + 6, 0);
    for (i = 0; i < 2000; i++) if (inp(base + 0x0E) & 0x80) break;
    if (i == 2000) return 0;
    for (i = 0; i < 2000; i++) if (inp(base + 0x0A) == 0xAA) return 1;
    return 0;
}
static int dsp_read(unsigned base) { int i; for (i = 0; i < 20000; i++) if (inp(base + 0x0E) & 0x80) return inp(base + 0x0A); return -1; }
static void dsp_write(unsigned base, int v) { int i; for (i = 0; i < 20000; i++) if (!(inp(base + 0x0C) & 0x80)) break; outp(base + 0x0C, v); }

static void probe_sound(void)
{
    static const unsigned ports[4] = {0x220, 0x240, 0x260, 0x280};
    const char *b = getenv("BLASTER");
    unsigned base = 0;
    int i;
    if (b && *b) {
        const char *p = b;
        strncpy(blaster, b, sizeof blaster - 1);
        blaster_env = 1;
        while (*p) { if (toupper(*p) == 'A') { base = (unsigned)strtoul(p + 1, 0, 16); break; } p++; }
    }
    if (!base) for (i = 0; i < 4; i++) if (dsp_reset(ports[i])) { base = ports[i]; break; }
    if (!base || !dsp_reset(base)) { if (base && blaster_env) sb_found = 0; return; }
    dsp_write(base, 0xE1);
    i = dsp_read(base);
    sb_ver = (i << 8) | (dsp_read(base) & 255);
    sb_found = 1;
    if (!blaster_env) {
        int irq = 5, dma = 1, hdma = 0, m;
        if (sb_ver >= 0x400) {                  /* SB16 / AWE: the mixer knows the IRQ and DMA */
            outp(base + 4, 0x80); m = inp(base + 5);
            irq = m & 1 ? 2 : m & 2 ? 5 : m & 4 ? 7 : m & 8 ? 10 : 5;
            outp(base + 4, 0x81); m = inp(base + 5);
            dma = m & 1 ? 0 : m & 2 ? 1 : m & 8 ? 3 : 1;
            hdma = m & 0x20 ? 5 : m & 0x40 ? 6 : m & 0x80 ? 7 : 0;
        }
        if (sb_ver >= 0x400 && hdma) sprintf(blaster, "A%X I%d D%d H%d T6", base, irq, dma, hdma);
        else sprintf(blaster, "A%X I%d D%d T%d", base, irq, dma, sb_ver >= 0x300 ? 4 : sb_ver >= 0x201 ? 3 : 1);
    }
}

static void probe_joy(void)
{
    long i;
    int v;
    outp(0x201, 0xFF);
    for (i = 0; i < 20000L; i++) { v = inp(0x201); if ((v & 3) == 0) { joy_found = 1; return; } }
    /* stick A never timed out: none (or not plugged in) */
}

/* ------------------------------------------------------------ the choices */
static char target[80] = "C:\\THEDEEP";
static int c_sound = 1;     /* 1 Sound Blaster (blaster), 0 none */
static int c_kbhu = 1;      /* keyboard: 1 Hungarian, 0 US */
static int c_joy = 0;       /* controls: 0 keyboard, 1 + joystick */
static int c_diff = 1;      /* 0 easy 1 normal 2 hard */
static int c_lfb = 1;       /* fast linear frame buffer if the card has it */

/* the packed game appended to this EXE */
typedef struct { char name[32]; u32 off, csize, usize, crc; } entry;
static entry __far *dir = 0;
static int ndir = 0;
static u32 total_size = 0;
static char self[128];

static int read_dir(void)
{
    FILE *f = fopen(self, "rb");
    static u8 tr[48];
    u32 doff, cnt, i;
    if (!f) return 0;
    if (fseek(f, -48L, SEEK_END) || fread(tr, 1, 48, f) != 48 || memcmp(tr, "TDINST01", 8)) { fclose(f); return 0; }
    doff = *(u32 *)(tr + 8); cnt = *(u32 *)(tr + 12);
    tr[47] = 0; build_id = (const char *)tr + 16;
    if (cnt == 0 || cnt > 200) { fclose(f); return 0; }
    dir = (entry __far *)_fmalloc((size_t)cnt * sizeof(entry));
    if (!dir) { fclose(f); return 0; }
    fseek(f, (long)doff, SEEK_SET);
    for (i = 0; i < cnt; i++) {
        entry e;
        if (fread(&e, sizeof e, 1, f) != 1) { fclose(f); return 0; }
        e.name[31] = 0;
        _fmemcpy(&dir[i], &e, sizeof e);
        total_size += e.usize;
    }
    ndir = (int)cnt;
    fclose(f);
    return 1;
}

/* ------------------------------------------------------------ widgets */
/* a vertical menu inside a window; returns the index, -1 on ESC */
static int menu(int x, int y, int w, const char *const *items, int n, int sel)
{
    int k, i;
    for (;;) {
        for (i = 0; i < n; i++) {
            fill(x, y + i, w, 1, i == sel ? A_SEL : A_WIN, ' ');
            puts_at(x + 2, y + i, i == sel ? A_SEL : A_WIN, items[i]);
        }
        k = getkey();
        if (k == K_UP) sel = sel > 0 ? sel - 1 : n - 1;
        else if (k == K_DOWN || k == K_TAB) sel = sel < n - 1 ? sel + 1 : 0;
        else if (k == K_HOME) sel = 0;
        else if (k == K_END) sel = n - 1;
        else if (k == K_ENTER) return sel;
        else if (k == K_ESC) return -1;
    }
}

/* a line editor (ASCII); returns 1 on ENTER, 0 on ESC */
static int edit(int x, int y, int w, char *buf, int max, int upper)
{
    int pos = (int)strlen(buf), k, i;
    for (;;) {
        fill(x, y, w, 1, 0x70, ' ');
        for (i = 0; buf[i] && i < w - 1; i++) putc_at(x + i, y, 0x70, buf[i]);
        cursor_at(x + pos, y);
        k = getkey();
        if (k == K_ENTER) { cursor_off(); return 1; }
        if (k == K_ESC) { cursor_off(); return 0; }
        if (k == K_BKSP && pos > 0) { memmove(buf + pos - 1, buf + pos, strlen(buf + pos) + 1); pos--; }
        else if (k == K_DEL && buf[pos]) memmove(buf + pos, buf + pos + 1, strlen(buf + pos));
        else if (k == K_LEFT && pos > 0) pos--;
        else if (k == K_RIGHT && buf[pos]) pos++;
        else if (k == K_HOME) pos = 0;
        else if (k == K_END) pos = (int)strlen(buf);
        else if (k >= 32 && k < 127 && (int)strlen(buf) < max && (int)strlen(buf) < w - 2) {
            if (upper) k = toupper(k);
            memmove(buf + pos + 1, buf + pos, strlen(buf + pos) + 1);
            buf[pos++] = (char)k;
        }
    }
}

static void wrap(int x, int y, int w, int a, const char *s)
{   /* word wrap a UTF-8 text into the width */
    char line[100];
    while (*s) {
        const char *p = s, *br = 0;
        int n = 0;
        while (*p && *p != '\n') {
            const char *q = p;
            next_ch(&q);
            if (*p == ' ') br = p;
            if (++n > w) break;
            p = q;
        }
        if (*p && *p != '\n' && br) p = br;
        memcpy(line, s, (size_t)(p - s)); line[p - s] = 0;
        puts_at(x, y++, a, line);
        s = p;
        if (*s == ' ' || *s == '\n') s++;
    }
}

static void message(const char *title, const char *text, int a)
{
    box(14, 8, 52, 9, a, title);
    wrap(17, 10, 46, a, text);
    center(15, a, T("[ ENTER ]", "[ ENTER ]"));
    while (getkey() != K_ENTER) ;
}

static int yesno(const char *title, const char *q)
{
    static const char *it[2];
    int r;
    it[0] = T("Igen", "Yes"); it[1] = T("Nem", "No");
    box(18, 8, 44, 8, A_WIN, title);
    wrap(21, 10, 38, A_WIN, q);
    r = menu(34, 12, 12, it, 2, 1);
    return r == 0;
}

/* ------------------------------------------------------------ pages */
static void status_line(int x, int y, const char *label, int ok, const char *value)
{
    puts_at(x, y, A_TXT, label);
    putc_at(x + 22, y, ok ? A_OK : ok < 0 ? A_HI : A_BAD, ok > 0 ? 0xFB : ok < 0 ? '!' : 'x');
    puts_at(x + 24, y, ok > 0 ? A_TXT : ok < 0 ? A_HI : A_BAD, value);
}

static int page_lang(void)
{
    static const char *it[2] = {"Magyar", "English"};
    int r;
    desktop("1/6");
    box(22, 7, 36, 9, A_WIN, "Nyelv / Language");
    puts_at(25, 9, A_TXT, "A telepítő és a játék nyelve:");
    puts_at(25, 10, A_DIM, "Installer and game language:");
    r = menu(30, 12, 20, it, 2, L);
    if (r < 0) return -1;
    L = r;
    return 1;
}

static int page_check(void)
{
    char v[80];
    int y = 7, ok = 1, k;
    u32 mem = has_xms ? xms_kb : ext_kb;
    desktop(T("2/6  A gép", "2/6  This machine"));
    box(6, 4, 68, 17, A_WIN, T("A gép vizsgálata", "Checking this machine"));
    puts_at(9, 5, A_DIM, T("Amit a telepítő talált (a játék indításkor maga is felismeri):", "Found on this machine (the game checks it again at start):"));
    sprintf(v, "%lu KB %s", mem, has_xms ? T("szabad XMS", "free XMS") : T("bővített", "extended"));
    if (mem < 6000) { strcat(v, T("  – legalább 8 MB RAM kell", "  – needs at least 8 MB RAM")); ok = 0; }
    status_line(9, y++, T("Memória", "Memory"), mem >= 6000 ? 1 : 0, v);
    if (vesa_101) sprintf(v, "VESA %d.%d 640x480x256%s", vesa_ver >> 8, vesa_ver & 255, vesa_lfb ? T(", lineáris (gyors)", ", linear (fast)") : T(", bankváltós", ", banked"));
    else if (vesa_ver) sprintf(v, T("VESA %d.%d, de nincs 640x480x256 mód", "VESA %d.%d, but no 640x480x256 mode"), vesa_ver >> 8, vesa_ver & 255);
    else strcpy(v, T("nincs VESA: töltsd be a kártya VESA-meghajtóját", "no VESA: load the card's VESA driver"));
    status_line(9, y++, T("Videó", "Video"), vesa_101 ? 1 : 0, v);
    if (vesa_name[0]) { puts_at(33, y++, A_DIM, vesa_name); }
    if (sb_found) sprintf(v, "Sound Blaster, DSP %d.%02d%s", sb_ver >> 8, sb_ver & 255, sb_ver >= 0x400 ? T(" (16 bites)", " (16-bit)") : "");
    else strcpy(v, blaster_env ? T("a BLASTER címén nem válaszol", "no answer at the BLASTER address") : T("nem találtam (a játék néma lesz)", "not found (the game will be silent)"));
    status_line(9, y++, T("Hangkártya", "Sound card"), sb_found ? 1 : -1, v);
    if (sb_found) { sprintf(v, "BLASTER=%s%s", blaster, blaster_env ? "" : T("  (felismerve)", "  (detected)")); puts_at(33, y++, A_DIM, v); }
    status_line(9, y++, "Joystick", joy_found ? 1 : -1, joy_found ? T("van", "found") : T("nincs (billentyűzet)", "none (keyboard)"));
    sprintf(v, "DOS %d", dos_major);
    status_line(9, y++, T("Rendszer", "System"), dos_major >= 5 ? 1 : -1, v);
    y++;
    wrap(9, y, 62, ok && vesa_101 ? A_TXT : A_HI, ok && vesa_101
         ? T("A gép megfelel. ENTER: tovább.", "This machine is fine. ENTER: next.")
         : T("Valami hiányzik (pirossal jelölve). Telepíteni így is lehet, de a játék csak a hiány pótlása után fut. ENTER: tovább.",
             "Something is missing (marked red). You can still install, but the game runs only once it is fixed. ENTER: next."));
    for (;;) { k = getkey(); if (k == K_ENTER) return 1; if (k == K_ESC) return -1; }
}

static int page_dir(void)
{
    static char buf[80];
    int first = 1;
    struct diskfree_t df;
    u32 freek;
    int drv;
    for (;;) {
        desktop(T("3/6  Hova", "3/6  Where to"));
        box(8, 6, 64, 12, A_WIN, T("Célkönyvtár", "Target directory"));
        wrap(11, 8, 58, A_TXT, T("Ebbe a könyvtárba kerül a játék. Ha már van benne egy korábbi THE DEEP, a telepítő frissíti: a mentések, a karrier és a dicsőségtábla megmaradnak.",
                                 "The game goes into this directory. If an earlier THE DEEP is there, it is updated: saves, career and hall of fame stay."));
        {
            char need[40];
            sprintf(need, T("Kell: %lu KB.", "Needs: %lu KB."), total_size / 1024 + 64);
            puts_at(11, 12, A_DIM, need);
        }
        puts_at(11, 16, A_DIM, T("ENTER: tovább   ESC: vissza", "ENTER: next   ESC: back"));
        if (first) strcpy(buf, target);       /* after an error the wrong path stays there to fix */
        first = 0;
        if (!edit(11, 14, 56, buf, 64, 1)) return -1;
        /* tidy: drive letter, no trailing backslash */
        while (strlen(buf) > 3 && buf[strlen(buf) - 1] == '\\') buf[strlen(buf) - 1] = 0;
        if (strlen(buf) < 3 || buf[1] != ':' || buf[2] != '\\' || !isalpha((u8)buf[0])) {
            message(T("Hibás út", "Bad path"), T("Teljes utat adj meg meghajtóval, például C:\\THEDEEP", "Give a full path with the drive, e.g. C:\\THEDEEP"), 0x4F);
            continue;
        }
        {   /* 8.3 parts only (MS-DOS 6, DR-DOS 5) */
            char *p = buf + 3;
            int bad = 0, n = 0, ext = -1;
            for (; *p; p++) {
                if (*p == '\\') { if (n == 0) bad = 1; n = 0; ext = -1; continue; }
                if (*p == '.') { if (ext >= 0 || n == 0) bad = 1; ext = 0; continue; }
                if (strchr(" \"*+,/:;<=>?[]|", *p)) bad = 1;
                if (ext >= 0) { if (++ext > 3) bad = 1; } else if (++n > 8) bad = 1;
            }
            if (bad) { message(T("Hibás út", "Bad path"), T("DOS-os nevek kellenek: legfeljebb 8 betű, pont után 3, szóköz nélkül.", "DOS names only: up to 8 letters, 3 after a dot, no spaces."), 0x4F); continue; }
        }
        drv = toupper((u8)buf[0]) - 'A' + 1;
        if (_dos_getdiskfree(drv, &df)) {
            message(T("Nincs ilyen meghajtó", "No such drive"), T("Ez a meghajtó nem érhető el.", "This drive is not available."), 0x4F);
            continue;
        }
        freek = (u32)df.avail_clusters * df.sectors_per_cluster * df.bytes_per_sector / 1024;
        if (freek < total_size / 1024 + 64) {
            char m[120];
            sprintf(m, T("A %c: meghajtón csak %lu KB szabad, %lu KB kell.", "Drive %c: has only %lu KB free, %lu KB needed."), buf[0], freek, total_size / 1024 + 64);
            message(T("Kevés a hely", "Not enough space"), m, 0x4F);
            continue;
        }
        strcpy(target, buf);
        return 1;
    }
}

static int page_settings(void)
{
    static const char *lab_hu[6] = {"Hang", "BLASTER", "Billentyűzet", "Irányítás", "Nehézség", "Képmemória"};
    static const char *lab_en[6] = {"Sound", "BLASTER", "Keyboard", "Controls", "Difficulty", "Video memory"};
    static char init_for[80] = "";
    int sel = 0, k, i;
    if (strcmp(init_for, target)) {         /* first visit for this directory: defaults, or the old install's settings */
        char fn[100];
        FILE *f;
        strcpy(init_for, target);
        if (!sb_found && !blaster_env) c_sound = 0;
        if (!blaster[0]) strcpy(blaster, "A220 I5 D1 H5 T6");
        c_joy = joy_found;
        if (!vesa_lfb) c_lfb = 0;
        sprintf(fn, "%s\\THEDEEP.CFG", target);
        f = fopen(fn, "rb");
        if (f) {
            u8 b[12];
            if (fread(b, 1, 12, f) == 12 && !memcmp(b, "TDC1", 4)) { c_diff = b[5] % 3; c_joy = b[6] ? 1 : 0; c_kbhu = b[10] & 1; }
            fclose(f);
        }
    }
    for (;;) {
        const char *val[6];
        desktop(T("4/6  Beállítás", "4/6  Settings"));
        box(6, 4, 68, 17, A_WIN, T("Beállítások", "Settings"));
        puts_at(9, 6, A_DIM, T("FEL/LE: választás   BALRA/JOBBRA: módosítás   ENTER: tovább", "UP/DOWN: choose   LEFT/RIGHT: change   ENTER: next"));
        val[0] = c_sound ? "Sound Blaster" : T("nincs (néma)", "none (silent)");
        val[1] = c_sound ? blaster : "-";
        val[2] = c_kbhu ? T("magyar (QWERTZ)", "Hungarian (QWERTZ)") : T("amerikai (QWERTY)", "US (QWERTY)");
        val[3] = c_joy ? T("billentyűzet + joystick", "keyboard + joystick") : T("billentyűzet", "keyboard");
        val[4] = c_diff == 0 ? T("könnyű", "easy") : c_diff == 1 ? T("normál", "normal") : T("nehéz", "hard");
        val[5] = c_lfb ? T("lineáris (gyors, VESA 2.0)", "linear (fast, VESA 2.0)") : T("bankváltós (biztonságos)", "banked (safe)");
        for (i = 0; i < 6; i++) {
            int a = i == sel ? A_SEL : A_WIN;
            fill(9, 8 + i * 2, 62, 1, a, ' ');
            puts_at(11, 8 + i * 2, a, L ? lab_en[i] : lab_hu[i]);
            puts_at(30, 8 + i * 2, a, i == 1 || !(i == sel) ? "" : "< ");
            puts_at(32, 8 + i * 2, (i == 1 && !c_sound) ? (a & 0xF0) | 0x08 : a, val[i]);
            if (i == sel && i != 1) puts_at(33 + ulen(val[i]), 8 + i * 2, a, ">");
        }
        {
            static const char *help_hu[6] = {
                "A játék a BLASTER változóból tudja, hol a kártya.",
                "ENTER: szerkesztés. A=port, I=IRQ, D=8 bites DMA, H=16 bites DMA, T=típus (6 = SB16/AWE).",
                "A billentyű-kiosztás a játékban (Y/Z helye; a BEÁLLÍTÁSOKBAN is átállítható).",
                "Joystick: kormány és mélységi kormány, tűzgomb = torpedó.",
                "Később a játék BEÁLLÍTÁSOK menüjében is módosítható.",
                "Ha hibás a kép, válaszd a bankváltóst (THEDEEP_NOLFB)." };
            static const char *help_en[6] = {
                "The game finds the card through the BLASTER variable.",
                "ENTER: edit. A=port, I=IRQ, D=8-bit DMA, H=16-bit DMA, T=type (6 = SB16/AWE).",
                "The keyboard layout in the game (where Y/Z are; also in SETTINGS).",
                "Joystick: rudder and planes, fire button = torpedo.",
                "Can be changed later in the game's SETTINGS menu.",
                "If the picture is broken, choose banked (THEDEEP_NOLFB)." };
            fill(8, 19, 64, 1, A_WIN, ' ');
            puts_at(9, 19, A_HI, L ? help_en[sel] : help_hu[sel]);
        }
        k = getkey();
        if (k == K_ESC) return -1;
        if (k == K_UP) { sel = sel > 0 ? sel - 1 : 5; if (sel == 1 && !c_sound) sel = 0; }
        else if (k == K_DOWN || k == K_TAB) { sel = sel < 5 ? sel + 1 : 0; if (sel == 1 && !c_sound) sel = 2; }
        else if (k == K_LEFT || k == K_RIGHT) {
            int d = k == K_RIGHT ? 1 : -1;
            if (sel == 0) c_sound ^= 1;
            else if (sel == 2) c_kbhu ^= 1;
            else if (sel == 3) c_joy ^= 1;
            else if (sel == 4) c_diff = (c_diff + d + 3) % 3;
            else if (sel == 5) { if (vesa_lfb) c_lfb ^= 1; }
        } else if (k == K_ENTER) {
            if (sel == 1) {
                char b[64];
                strcpy(b, blaster);
                if (edit(32, 10, 36, b, 40, 1) && b[0]) strcpy(blaster, b);
            } else return 1;
        }
    }
}

static int page_confirm(void)
{
    char v[100];
    int k;
    desktop(T("5/6  Indulhat?", "5/6  Ready?"));
    box(10, 6, 60, 13, A_WIN, T("Telepítés", "Install"));
    sprintf(v, T("Ide: %s", "To: %s"), target); puts_at(13, 8, A_TXT, v);
    sprintf(v, T("%d fájl, %lu KB", "%d files, %lu KB"), ndir, total_size / 1024); puts_at(13, 9, A_DIM, v);
    sprintf(v, T("Hang: %s", "Sound: %s"), c_sound ? blaster : T("nincs", "none")); puts_at(13, 11, A_TXT, v);
    sprintf(v, T("Billentyűzet: %s,  irányítás: %s", "Keyboard: %s,  controls: %s"), c_kbhu ? T("magyar", "Hungarian") : T("amerikai", "US"),
            c_joy ? "joystick" : T("billentyűzet", "keyboard")); puts_at(13, 12, A_TXT, v);
    sprintf(v, T("Nehézség: %s,  nyelv: magyar", "Difficulty: %s,  language: English"), c_diff == 0 ? T("könnyű", "easy") : c_diff == 1 ? T("normál", "normal") : T("nehéz", "hard"));
    puts_at(13, 13, A_TXT, v);
    puts_at(13, 15, A_HI, T("A CONFIG.SYS-hez és az AUTOEXEC.BAT-hoz nem nyúlok.", "CONFIG.SYS and AUTOEXEC.BAT are not touched."));
    puts_at(13, 17, A_TXT, T("ENTER: telepítés   ESC: vissza", "ENTER: install   ESC: back"));
    for (;;) { k = getkey(); if (k == K_ENTER) return 1; if (k == K_ESC) return -1; }
}

/* ------------------------------------------------------------ unpacking */
static u32 done_before, cur_usize;
static void bar(u32 done)
{
    int w = 50, n = total_size ? (int)((done * (u32)w) / total_size) : w, i;
    char t[16];
    for (i = 0; i < w; i++) putc_at(15 + i, 13, i < n ? 0x1B : 0x18, i < n ? 0xDB : 0xB0);
    sprintf(t, "%3lu%%", total_size ? done * 100UL / total_size : 100UL);
    puts_at(66, 13, A_TXT, t);
}
static void prog(u32 out) { bar(done_before + out); }

static int mkdirs(const char *path)
{
    char b[80];
    int i;
    strcpy(b, path);
    for (i = 3; ; i++) {
        if (b[i] == '\\' || b[i] == 0) {
            char c = b[i];
            b[i] = 0;
            mkdir(b);
            b[i] = c;
            if (!c) break;
        }
    }
    {   struct find_t ft; return _dos_findfirst(path, _A_SUBDIR, &ft) == 0 && (ft.attrib & _A_SUBDIR); }
}

static int exists(const char *fn) { struct find_t ft; return _dos_findfirst(fn, _A_NORMAL | _A_RDONLY | _A_HIDDEN, &ft) == 0; }

static int page_install(void)
{
    FILE *in, *out;
    char fn[120], t[80];
    int i, r;
    int updating;
    desktop(T("6/6  Telepítés", "6/6  Installing"));
    box(10, 8, 60, 9, A_WIN, T("Telepítés", "Installing"));
    sprintf(fn, "%s\\THEDEEP.EXE", target);
    updating = exists(fn);
    if (!mkdirs(target)) { message(T("Hiba", "Error"), T("A célkönyvtárat nem tudtam létrehozni.", "Could not create the target directory."), 0x4F); return -1; }
    in = fopen(self, "rb");
    if (!in) { message(T("Hiba", "Error"), T("A telepítő nem tudja olvasni önmagát.", "The installer cannot read itself."), 0x4F); return -1; }
    done_before = 0;
    for (i = 0; i < ndir; i++) {
        entry e;
        u32 crc;
        char *p;
        _fmemcpy(&e, &dir[i], sizeof e);
        /* sub directories in the name (INDITO\MSDOS6\CONFIG.SYS) */
        sprintf(fn, "%s\\%s", target, e.name);
        for (p = fn + strlen(target) + 1; *p; p++) if (*p == '\\') { *p = 0; mkdir(fn); *p = '\\'; }
        fill(12, 11, 56, 1, A_WIN, ' ');
        sprintf(t, "%s", e.name);
        puts_at(15, 11, A_TXT, t);
        cur_usize = e.usize;
        out = fopen(fn, "wb");
        if (!out) {
            fclose(in);
            sprintf(t, T("Nem írható: %s", "Cannot write: %s"), fn);
            message(T("Hiba", "Error"), t, 0x4F);
            return -1;
        }
        fseek(in, (long)e.off, SEEK_SET);
        r = inflate_file(in, e.csize, out, &crc, prog);
        if (fclose(out) || r || crc != e.crc) {
            fclose(in);
            sprintf(t, r == -20 || !r ? T("Írási hiba (tele a lemez?): %s", "Write error (disk full?): %s") : T("Sérült telepítő (%d): %s", "Damaged installer (%d): %s"), r ? r : 0, e.name);
            if (r == -20 || !r) sprintf(t, T("Írási hiba (tele a lemez?): %s", "Write error (disk full?): %s"), e.name);
            else sprintf(t, T("Sérült telepítőfájl (hiba %d): %s", "Damaged installer file (error %d): %s"), r, e.name);
            message(T("Hiba", "Error"), t, 0x4F);
            return -1;
        }
        done_before += e.usize;
        bar(done_before);
    }
    fclose(in);
    /* THEDEEP.CFG: the game's settings file (game.c settings_save); an old one keeps its other switches */
    {
        u8 b[12];
        FILE *f;
        sprintf(fn, "%s\\THEDEEP.CFG", target);
        memcpy(b, "TDC1", 4); b[4] = 0; b[5] = 1; b[6] = 1; b[7] = 1; b[8] = 1; b[9] = 0x0F; b[10] = 1; b[11] = 0;
        f = fopen(fn, "rb");
        if (f) { u8 o[12]; if (fread(o, 1, 12, f) == 12 && !memcmp(o, "TDC1", 4)) memcpy(b, o, 12); fclose(f); }
        b[4] = (u8)L; b[5] = (u8)c_diff; b[6] = (u8)c_joy; b[10] = (u8)c_kbhu;
        f = fopen(fn, "wb");
        if (!f || fwrite(b, 1, 12, f) != 12) { if (f) fclose(f); message(T("Hiba", "Error"), T("A THEDEEP.CFG nem írható.", "Cannot write THEDEEP.CFG."), 0x4F); return -1; }
        fclose(f);
    }
    /* THEDEEP.BAT: this machine's settings, cleared again after the game */
    {
        FILE *f;
        sprintf(fn, "%s\\THEDEEP.BAT", target);
        f = fopen(fn, "w");
        if (!f) { message(T("Hiba", "Error"), T("A THEDEEP.BAT nem írható.", "Cannot write THEDEEP.BAT."), 0x4F); return -1; }
        fprintf(f, "@ECHO OFF\n");
        fprintf(f, "REM THE DEEP - 486 DOS (640x480x256, Sound Blaster)\n");
        fprintf(f, "REM %s INSTALL.EXE %s\n", L ? "Written by" : "Irta:", build_id);
        fprintf(f, "%c:\nCD %s\n", target[0], target + 2);
        if (c_sound) {
            if (!(blaster_env && !strcmp(blaster, getenv("BLASTER") ? getenv("BLASTER") : ""))) fprintf(f, "SET BLASTER=%s\n", blaster);
        } else fprintf(f, "SET THEDEEP_NOSOUND=1\n");
        if (!c_joy) fprintf(f, "SET THEDEEP_NOJOY=1\n");
        if (!c_lfb) fprintf(f, "SET THEDEEP_NOLFB=1\n");
        fprintf(f, "REM HDPMI32 stays only until the game ends\n");
        fprintf(f, "HDPMI32\n");
        fprintf(f, "THEDEEP %%1 %%2\n");
        if (!c_sound) fprintf(f, "SET THEDEEP_NOSOUND=\n");
        if (!c_joy) fprintf(f, "SET THEDEEP_NOJOY=\n");
        if (!c_lfb) fprintf(f, "SET THEDEEP_NOLFB=\n");
        if (fclose(f)) { message(T("Hiba", "Error"), T("A THEDEEP.BAT nem írható.", "Cannot write THEDEEP.BAT."), 0x4F); return -1; }
    }
    return updating ? 2 : 1;
}

static int page_done(int upd)
{
    static const char *it[2];
    char v[100];
    int r;
    desktop(T("Kész", "Done"));
    box(8, 5, 64, 15, A_WIN, T("Kész", "Done"));
    center(7, A_HI, upd == 2 ? T("A THE DEEP frissítve.", "THE DEEP has been updated.") : T("A THE DEEP telepítve.", "THE DEEP is installed."));
    if (upd == 2) center(8, A_DIM, T("A mentések, a karrier és a dicsőségtábla megmaradt.", "Saves, career and hall of fame are kept."));
    puts_at(11, 10, A_TXT, T("Indítás bármikor:", "To start it at any time:"));
    sprintf(v, "   CD %s", target); puts_at(11, 11, A_HI, v);
    puts_at(11, 12, A_HI, "   THEDEEP");
    wrap(11, 14, 58, A_DIM, T("Minta CONFIG.SYS és AUTOEXEC.BAT AWE64-es 486-oshoz: INDITO\\MSDOS6 és INDITO\\DRDOS5. A kézikönyv (THEDEEP_PC_kezikonyv.pdf) a kiadás mellett van.",
                             "Sample CONFIG.SYS and AUTOEXEC.BAT for an AWE64 486: INDITO\\MSDOS6 and INDITO\\DRDOS5. The manual (THEDEEP_PC_manual.pdf) comes with the release."));
    it[0] = T("Indítás most", "Start the game now"); it[1] = T("Kilépés a DOS-ba", "Exit to DOS");
    r = menu(26, 17, 28, it, 2, 0);
    return r == 0;
}

/* ------------------------------------------------------------ main */
int main(int argc, char **argv)
{
    int i, page = 0, r = 0, start = 0;
    union REGS rg;
    strncpy(self, argv[0], sizeof self - 1);
    for (i = 1; i < argc; i++) {
        if (!strnicmp(argv[i], "/K:", 3)) kfile = fopen(argv[i] + 3, "r");
        else if (!strnicmp(argv[i], "/T:", 3)) trf = fopen(argv[i] + 3, "w");
        else if (!strnicmp(argv[i], "/D:", 3)) { strncpy(target, argv[i] + 3, sizeof target - 1); strupr(target); }
    }
    rg.h.ah = 0x30; int86(0x21, &rg, &rg); dos_major = rg.h.al;
    crc_init();
    if (!read_dir()) {
        printf("INSTALL: the packed game is missing from %s / a csomagolt jatek hianyzik.\n", self);
        return 2;
    }
    TR("dir");
    text_mode();
    blink_off();
    make_font();
    TR("font");
    cursor_off();
    probe_memory();
    TR("mem");
    probe_vesa();
    TR("vesa");
    probe_sound();
    TR("sound");
    probe_joy();
    TR("joy");
    while (page >= 0 && page < 6) {
        switch (page) {
        case 0: r = page_lang(); if (r < 0) { if (yesno(T("Kilépés", "Quit"), T("Kilépsz a telepítőből?", "Quit the installer?"))) page = -1; continue; } break;
        case 1: r = page_check(); break;
        case 2: r = page_dir(); break;
        case 3: r = page_settings(); break;
        case 4: r = page_confirm(); break;
        case 5:
            r = page_install();
            if (r > 0) { start = page_done(r); page = 6; continue; }
            r = -1;
            break;
        }
        page += r > 0 ? 1 : -1;
        if (page < 0) page = 0;
    }
    text_mode();
    if (page == 6) {
        printf("THE DEEP: %s\n", target);
        if (start) {
            char bat[100];
            sprintf(bat, "%s\\THEDEEP.BAT", target);
            _chdrive(toupper((u8)target[0]) - 'A' + 1);
            chdir(target);
            fflush(stdout);
            return spawnlp(P_WAIT, getenv("COMSPEC") ? getenv("COMSPEC") : "COMMAND.COM", "COMMAND.COM", "/C", bat, NULL) < 0 ? 1 : 0;
        }
        printf(L ? "Start: CD %s, then THEDEEP\n" : "Inditas: CD %s, majd THEDEEP\n", target);
        return 0;
    }
    return 1;
}
