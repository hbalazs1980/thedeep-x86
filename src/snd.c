#include <stdlib.h>
#include <stdio.h>
/* THE DEEP x86 - Sound Blaster mixer: sampled effects (THEDEEP.SND), engine loops,
   and the tunes played on sampled instruments (brass, strings, flute, bass, timpani, drums) */
#include <string.h>
#include <math.h>
#include "game.h"
#include "plat.h"
#include "gen/tunes.h"

enum { I_BRASS, I_STRINGS, I_FLUTE, I_PIZZ, I_TIMP, I_SNARE, I_CYMBAL, I_N };
#define N_SMP (FX_N + 2 + I_N + 2)
#define SMP_SCREWF (FX_N + 2 + I_N)
#define SMP_SCREWS (FX_N + 3 + I_N)
#define SMP_DIESEL FX_N
#define SMP_ELEC (FX_N + 1)
#define SMP_INSTR (FX_N + 2)
/* samples are kept as 8-bit mu-law (half the memory of 16-bit, ~13-bit dynamics) and expanded by table */
typedef struct { u8 *d; u32 len, loop; double base; } smp_t;
static int16_t ulaw_dec[256];
static smp_t smp[N_SMP];
static int snd_ok;

#define FRAC 12
typedef struct {
    const smp_t *s;
    u32 pos, step;            /* 20.12 fixed */
    int vol, tvol, vl, vr;    /* vol 0..4096 (ramped toward tvol), pan gains 0..256 */
    int id, rel;              /* fx id / -1; release: fade out then stop */
} voice_t;
#define NV_FX 12
#define NV_MUS 8
static voice_t vfx[NV_FX], vmus[NV_MUS], veng, vscr[2];
u8 engine_vol;
static int eng_kind = -1, eng_step = 1 << FRAC;

/* ---------------------------------------------------------------- loading */
void snd_init(void)
{
    FILE *f = fopen("THEDEEP.SND", "rb");
    char hd[6];
    unsigned short n = 0;
    int i, j;
    static int16_t buf[2048];
    u8 *enc;
    if (!f) return;
    for (i = 0; i < 256; i++) {            /* G.711 mu-law expansion */
        int u = ~i & 255, t = ((u & 15) << 3) + 0x84;
        t <<= (u & 0x70) >> 4;
        ulaw_dec[i] = (int16_t)((u & 0x80) ? 0x84 - t : t - 0x84);
    }
    enc = malloc(16384);                   /* (sample >> 2) + 8192 -> the nearest mu-law code */
    if (!enc) { fclose(f); return; }
    for (i = 0; i < 16384; i++) {          /* G.711 mu-law compression */
        int v = (i - 8192) * 4, sg = 0, ex = 7, mask;
        if (v < 0) { v = -v; sg = 0x80; }
        if (v > 32635) v = 32635;
        v += 0x84;
        for (mask = 0x4000; !(v & mask) && ex > 0; mask >>= 1) ex--;
        enc[i] = (u8)~(sg | (ex << 4) | ((v >> (ex + 3)) & 15));
    }
    if (fread(hd, 1, 6, f) != 6 || memcmp(hd, "TDSND1", 6) || fread(&n, 2, 1, f) != 1) { fclose(f); return; }
    for (i = 0; i < n && i < N_SMP; i++) {
        u32 len, loop;
        unsigned short base;
        if (fread(&len, 4, 1, f) != 1 || fread(&loop, 4, 1, f) != 1 || fread(&base, 2, 1, f) != 1) break;
        smp[i].d = malloc(len + 2);
        if (!smp[i].d) break;
        {
            u32 k = 0, m;
            while (k < len) {
                m = len - k > 2048 ? 2048 : len - k;
                if (fread(buf, 2, m, f) != m) break;
                for (j = 0; j < (int)m; j++) smp[i].d[k + j] = enc[(buf[j] >> 2) + 8192];
                k += m;
            }
            if (k < len) break;
        }
        smp[i].d[len] = smp[i].d[len + 1] = enc[8192];
        smp[i].len = len; smp[i].loop = loop; smp[i].base = base / 16.0;
    }
    fclose(f);
    free(enc);
    snd_ok = i == N_SMP;
}

static u32 rate_step(double ratio) { return (u32)(ratio * 22050.0 / (snd_rate ? snd_rate : 22050) * (1 << FRAC)); }
static void pan_set(voice_t *v, int pan)   /* -256 left .. 256 right */
{
    v->vl = pan > 0 ? 256 - pan : 256;
    v->vr = pan < 0 ? 256 + pan : 256;
}
static void vstart(voice_t *v, const smp_t *s, double ratio, int vol, int pan, int id)
{
    v->s = s; v->pos = 0; v->step = rate_step(ratio);
    v->vol = vol; v->tvol = vol; v->rel = 0; v->id = id;
    pan_set(v, pan);
}

/* ---------------------------------------------------------------- effects */
static const short fx_vol[FX_N] = {   /* relative loudness, 4096 = full */
    3000, 3600, 4096, 3000, 1800, 4096, 2600, 3000, 2600, 2400, 3800, 3000, 2600, 4096, 1800, 2000, 2400, 1800, 1600};
static void play(int fx, int pan, int amb)
{
    int i, best = 0, bp = 0x7FFFFFFF, pn = pan == PAN_L ? -170 : pan == PAN_R ? 170 : 0;
    if (!snd_ok || fx < 0 || fx >= FX_N) return;
    for (i = 0; i < NV_FX; i++) {
        if (amb && vfx[i].s && vfx[i].id == fx) return;      /* ambient: only if not already sounding */
        if (!vfx[i].s && bp != -1) { best = i; bp = -1; }
    }
    if (bp != -1) {          /* all busy: take the one nearest its end */
        u32 most = 0;
        for (i = 0; i < NV_FX; i++) {
            u32 left = (vfx[i].s->len << FRAC) - vfx[i].pos;
            if (!i || left < most) { most = left; best = i; }
        }
    }
    vstart(&vfx[best], &smp[fx], 1.0, fx_vol[fx], pn, fx);
}
void snd_play(int fx, int pan) { play(fx, pan, 0); }
void snd_amb(int fx, int pan) { play(fx, pan, 1); }

/* engine: diesel thump / electric hum, pitch and level with the speed (EP engine_sound) */
void engine_sound(void)
{
    int kn = sub_spd >> 8, k;
    if (kn < 0) kn = -kn;
    if (title_mode || game_over) { engine_vol = 0; }
    else if (engine) engine_vol = kn * 2 + 14;
    else engine_vol = kn * 2;
    k = engine ? SMP_DIESEL : SMP_ELEC;
    if (!snd_ok) return;
    if (k != eng_kind) { eng_kind = k; vstart(&veng, &smp[k], 1.0, 0, 0, -1); }
    eng_step = rate_step(engine ? 0.75 + kn * 0.035 : 0.85 + kn * 0.05);
    veng.step = eng_step;
    veng.tvol = engine_vol * (engine ? 60 : 45);
}

/* screw noise of the nearest moving ship (rules shared with the EP and the Amiga): one blade beat retriggered
   rate/100 times a second, kind 0 escort (bright hiss), 1 merchant (deep thud), -1 silent; vol 0..4096 */
static u32 scr_ph;
static int scr_v;
void snd_screw(int kind, int rate, int vol, int pan)
{
    int pn = pan == PAN_L ? -170 : pan == PAN_R ? 170 : 0;
    if (!snd_ok) return;
    if (kind < 0) { scr_ph = 0; vscr[0].rel = vscr[1].rel = vscr[0].s != NULL || vscr[1].s != NULL; return; }
    scr_ph += (u32)rate * 65536 / 5000;           /* one frame = 1/50 s; a beat = 65536 */
    if (scr_ph < 65536) return;
    scr_ph -= 65536;
    if (scr_ph >= 65536) scr_ph = 0;
    scr_v ^= 1;
    vstart(&vscr[scr_v], &smp[kind ? SMP_SCREWS : SMP_SCREWF], 0.94 + (rnd() & 15) / 128.0, vol, pn, -1);
}

/* ---------------------------------------------------------------- music */
static int mus_tune = -1;
static struct { const unsigned short *p; int left; } trk[2];
static int beat_t, bar_n;
static double note_ratio(int n, double base) { return 65.406 * pow(2.0, (n - 1) / 12.0) / base; }
static void mus_note(int slot, int instr, int note, int vol, int pan)
{
    voice_t *v = &vmus[slot];
    if (v->s) v->rel = 1;                     /* the old note fades in the release */
    if (!note) return;
    {   /* the released voice keeps sounding in a free slot if there is one */
        int j;
        if (v->s) for (j = 6; j < NV_MUS; j++) if (!vmus[j].s) { vmus[j] = *v; break; }
    }
    vstart(v, &smp[SMP_INSTR + instr], instr >= I_SNARE ? 1.0 : note_ratio(note, smp[SMP_INSTR + instr].base), vol, pan, -1);
}
static const u8 tune_arr[TUNE_N + N_GTUNE - 1 + N_CTUNE][4] = {   /* melody, double (octave down), bass, march drums */
    {I_BRASS, I_STRINGS, I_TIMP, 1},     /* title */
    {I_STRINGS, I_FLUTE, I_PIZZ, 0},     /* game */
    {I_BRASS, I_STRINGS, I_TIMP, 1},     /* victory */
    {I_STRINGS, I_BRASS, I_TIMP, 0},     /* funeral */
    {I_BRASS, I_STRINGS, I_PIZZ, 1},     /* brief */
    {I_BRASS, I_STRINGS, I_TIMP, 1},     /* finale */
    {I_FLUTE, I_STRINGS, I_PIZZ, 0},     /* sad */
    /* the other in-mission tunes (EP 271) */
    {I_FLUTE, I_STRINGS, I_PIZZ, 0},     /* 1 Csendes mélység: slow, A minor */
    {I_BRASS, I_STRINGS, I_TIMP, 1},     /* 2 Őrjárat: march, E minor */
    {I_STRINGS, I_BRASS, I_TIMP, 0},     /* 3 Vadászat: tense, C minor */
    {I_FLUTE, I_STRINGS, I_PIZZ, 0},     /* 4 Hajnal: lyrical, G major */
    {I_BRASS, I_FLUTE, I_PIZZ, 0},       /* 5 Málta: shanty, D minor */
    /* the history scenes (EP ZTUNES) */
    {I_STRINGS, I_BRASS, I_TIMP, 0},     /* 0 night attack, D minor */
    {I_BRASS, I_STRINGS, I_TIMP, 1},     /* 1 naval march, G major */
    {I_STRINGS, I_BRASS, I_TIMP, 0}};    /* 2 siege, C minor */
/* in-mission tunes: every mission starts the next one, and one that has played
   twice gives way to the next during the mission too (EP 271, same rule) */
static int gt_cur, gt_pass;
static int gt_tune(int i) { return i == 0 ? TUNE_GAME : TUNE_N + i - 1; }
static void mus_step(void)                 /* one 50 Hz frame of the sequencer */
{
    int k;
    const u8 *ar;
    if (mus_tune < 0) return;
    ar = tune_arr[mus_tune];
    for (k = 0; k < 2; k++) {
        if (--trk[k].left > 0) continue;
        if (trk[k].p[0] == 255) {
            if (!tune_tab[mus_tune].loop) { if (k == 0) { mus_tune = -1; return; } trk[k].left = 1 << 14; continue; }
            if (k == 0 && mus_tune == gt_tune(gt_cur) && ++gt_pass >= 2) {    /* played twice: the next one */
                gt_cur = (gt_cur + 1) % N_GTUNE;
                music_play(TUNE_GAME);
                return;
            }
            trk[k].p = k ? tune_tab[mus_tune].b : tune_tab[mus_tune].m;
            if (k == 0 && ar[3]) mus_note(5, I_CYMBAL, 1, 1400, 120);
        }
        {
            int n = trk[k].p[0], len = trk[k].p[1];
            trk[k].p += 2;
            trk[k].left = len;
            if (k == 0) {
                mus_note(0, ar[0], n, 2600, -60);
                mus_note(1, ar[1], n ? n - 12 : 0, 1300, 80);
            } else {
                mus_note(2, ar[2], n ? n + (ar[2] == I_TIMP ? 0 : 12) : 0, 2600, 0);
                if (n) {   /* sustained chord over the bass root */
                    int third = tune_tab[mus_tune].minor ? 3 : 4;
                    mus_note(3, I_STRINGS, n + 12 + third, 700, -140);
                    mus_note(4, I_STRINGS, n + 19, 700, 140);
                }
            }
        }
    }
    if (ar[3]) {     /* snare on the beats of a march */
        int q = tune_tab[mus_tune].unit * 4;
        if (beat_t-- <= 0) {
            beat_t = q - 1;
            vstart(&vmus[7], &smp[SMP_INSTR + I_SNARE], 1.0, (bar_n & 1) ? 900 : 1500, 0, -1);
            bar_n++;
        }
    }
}
void music_play(int tune)
{
    int i;
    if (!music_on || tune < 0 || tune >= TUNE_N) { music_stop(); return; }
    if (tune == TUNE_GAME && !mus_game) { music_stop(); return; }
    if (tune == TUNE_GAME) { tune = gt_tune(gt_cur); gt_pass = 0; }
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "music %d (in-mission %d)\n", tune, gt_cur);
    for (i = 0; i < NV_MUS; i++) vmus[i].rel = vmus[i].s ? 1 : 0;
    mus_tune = tune;
    trk[0].p = tune_tab[tune].m; trk[1].p = tune_tab[tune].b;
    trk[0].left = trk[1].left = 1;
    beat_t = 0; bar_n = 0;
}
void music_cine(int k)                    /* history scene tune k (255 = the finale march); plays even with in-mission music off */
{
    int i, tune;
    if (k == 255) { music_play(TUNE_FINALE); return; }
    if (!music_on || k < 0 || k >= N_CTUNE) { music_stop(); return; }
    tune = TUNE_N + N_GTUNE - 1 + k;
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "music %d (scene %d)\n", tune, k);
    for (i = 0; i < NV_MUS; i++) vmus[i].rel = vmus[i].s ? 1 : 0;
    mus_tune = tune;
    trk[0].p = tune_tab[tune].m; trk[1].p = tune_tab[tune].b;
    trk[0].left = trk[1].left = 1;
    beat_t = 0; bar_n = 0;
}
int music_len(int tune)                   /* frames of one pass of the melody */
{
    const unsigned short *p = tune_tab[tune].m;
    int n = 0;
    for (; p[0] != 255; p += 2) n += p[1];
    return n;
}
void music_game_pick(int i)               /* tools/hangok.sh: in-mission tune i, its tune_tab index back */
{
    gt_cur = i % N_GTUNE;
    music_play(TUNE_GAME);
}
int music_game_idx(int i) { return gt_tune(i % N_GTUNE); }
void music_next_game(void)              /* a new mission: the next in-mission tune */
{
    gt_cur = (gt_cur + 1) % N_GTUNE;
    music_play(TUNE_GAME);
}
void music_stop(void)
{
    int i;
    mus_tune = -1;
    for (i = 0; i < NV_MUS; i++) if (vmus[i].s) vmus[i].rel = 1;
}
void music_title(void) { music_play(TUNE_TITLE); }
void music_toggle(void)
{
    music_on ^= 1;
    if (!music_on) music_stop();
    else music_play(title_mode ? TUNE_TITLE : TUNE_GAME);
}

/* ---------------------------------------------------------------- mixer */
static int mix_one(voice_t *v, int32_t *acc, int n, int gain)
{
    int i;
    const u8 *d;
    u32 end;
    if (!v->s || !v->s->d) return 0;
    d = v->s->d;
    end = v->s->len << FRAC;
    for (i = 0; i < n; i++) {
        int s, idx, fr;
        if (v->pos >= end) {
            if (v->s->loop != 0xFFFFFFFFu) v->pos = v->s->loop << FRAC;
            else { v->s = NULL; return 0; }
        }
        idx = v->pos >> FRAC; fr = v->pos & ((1 << FRAC) - 1);
        {
            int a = ulaw_dec[d[idx]], b = ulaw_dec[d[idx + 1]];
            s = a + (((b - a) * fr) >> FRAC);
        }
        if (v->rel) { v->vol -= 6; if (v->vol <= 0) { v->s = NULL; return 0; } }
        else if (v->vol != v->tvol) v->vol += v->vol < v->tvol ? 2 : -2;
        s = (s * v->vol >> 12) * gain >> 8;
        acc[i * 2] += s * v->vl >> 8;
        acc[i * 2 + 1] += s * v->vr >> 8;
        v->pos += v->step;
    }
    return 1;
}
void mix_render(int16_t *out, int frames)
{
    static int32_t acc[4096];
    static int spf_acc;
    int i, done = 0;
    while (done < frames) {
        int n = frames - done, spf = (snd_rate ? snd_rate : 22050) / 50;
        if (n > 1024) n = 1024;
        if (n > spf - spf_acc) n = spf - spf_acc;
        memset(acc, 0, n * 8);
        for (i = 0; i < NV_FX; i++) mix_one(&vfx[i], acc, n, 230);
        for (i = 0; i < NV_MUS; i++) mix_one(&vmus[i], acc, n, 110);
        if (engine_vol || veng.vol) mix_one(&veng, acc, n, 200);
        mix_one(&vscr[0], acc, n, 220);
        mix_one(&vscr[1], acc, n, 220);
        for (i = 0; i < n * 2; i++) {
            int32_t s = acc[i];
            if (s > 24000) s = 24000 + (s - 24000) / 4;      /* soft knee */
            if (s < -24000) s = -24000 + (s + 24000) / 4;
            if (s > 32767) s = 32767;
            if (s < -32768) s = -32768;
            out[(done) * 2 + i] = (int16_t)s;
        }
        done += n;
        spf_acc += n;
        if (spf_acc >= spf) { spf_acc = 0; mus_step(); }
    }
}
