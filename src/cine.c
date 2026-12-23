/* THE DEEP x86 - the animated history scenes (EP design 2026-12-23).
 * Data: THEDEEP.CIN (tools/mkcine.py).  A scene = a painted 640 x 352 picture,
 * sprites that move along a timeline (50 ticks a second), sounds, a scene tune and
 * 2-3 texts in the black band below the picture.  Only the rows the sprites touch
 * are restored and redrawn each frame, so a 486 keeps up at 50 Hz.
 * SPACE / ENTER / ESC / joystick fire skips. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "core.h"
#include "game.h"
#include "gfx.h"
void palette_init(void);
unsigned long plat_free(void);

#define CW 640
#define CH 352
#define NSLOT 16
#define CTY 360            /* text band */

typedef struct { int on, base, n, div, mode, st; long x, y, vx, vy; } slot_t;
typedef struct { int x0, y0, x1, y1; } rect_t;

static u8 *blob, *bgbuf;
static const u8 **frm;
static int nfrm;
static slot_t sl[NSLOT];
static rect_t prev[NSLOT], cur[NSLOT];
static u8 cpal[224 * 3];
static u32 st_max, st_sum;
static long st_n;

static int rd16(const u8 *p) { return p[0] | p[1] << 8; }
static long rd32(const u8 *p) { return p[0] | p[1] << 8 | (long)p[2] << 16 | (long)p[3] << 24; }

static FILE *cin_open(void)
{
    FILE *f = fopen("THEDEEP.CIN", "rb");
    if (!f) f = fopen("../data/THEDEEP.CIN", "rb");
    return f;
}
int cine_ok(void) { FILE *f = cin_open(); if (!f) return 0; fclose(f); return 1; }

static long load(int n)         /* the scene's bytes into blob; length or 0 */
{
    FILE *f = cin_open();
    u8 h[8 + 4 * 16];
    long off, end, len;
    int cnt;
    if (!f) return 0;
    if (fread(h, 1, 8, f) != 8 || memcmp(h, "TDCIN1", 6)) { fclose(f); return 0; }
    cnt = rd16(h + 6);
    if (n < 0 || n >= cnt || cnt > 16 || fread(h + 8, 4, cnt, f) != (size_t)cnt) { fclose(f); return 0; }
    off = rd32(h + 8 + 4 * n);
    if (n + 1 < cnt) end = rd32(h + 8 + 4 * (n + 1));
    else { fseek(f, 0, SEEK_END); end = ftell(f); }
    len = end - off;
    blob = malloc(len);
    if (!blob) { fclose(f); return 0; }
    fseek(f, off, SEEK_SET);
    if (fread(blob, 1, len, f) != (size_t)len) { free(blob); blob = NULL; len = 0; }
    fclose(f);
    return len;
}

static void put_pal(int flash_r, int flash_g, int flash_b, int ph)
{
    int i;
    for (i = 0; i < 224; i++) {
        const u8 *c = cpal + 3 * (i < 2 ? (i ^ ph) : i);
        int r = c[0] + flash_r, g = c[1] + flash_g, b = c[2] + flash_b;
        pal_set(32 + i, r > 255 ? 255 : r, g > 255 ? 255 : g, b > 255 ? 255 : b);
    }
}

/* draw frame k with its top left at (x, y), clipped to the picture; returns its rectangle */
static rect_t draw_frame(int k, int x, int y)
{
    const u8 *p = frm[k];
    int w = rd16(p), h = rd16(p + 2), r;
    rect_t rc;
    rc.x0 = x < 0 ? 0 : x; rc.y0 = y < 0 ? 0 : y;
    rc.x1 = x + w > CW ? CW : x + w; rc.y1 = y + h > CH ? CH : y + h;
    p += 4;
    for (r = 0; r < h; r++) {
        int nr = rd16(p), yy = y + r, xx = x;
        p += 2;
        while (nr--) {
            int skip = rd16(p), n = rd16(p + 2), a, b;
            p += 4;
            xx += skip;
            if (yy >= 0 && yy < CH) {
                a = xx < 0 ? -xx : 0; b = xx + n > CW ? CW - xx : n;
                if (b > a) memcpy(fb + yy * SCR_W + xx + a, p + a, b - a);
            }
            p += n; xx += n;
        }
    }
    if (rc.x1 > rc.x0 && rc.y1 > rc.y0) gfx_dirty(rc.y0, rc.y1 - 1);
    else rc.x1 = rc.x0 = rc.y0 = rc.y1 = 0;
    return rc;
}

static void restore(rect_t r)
{
    int y;
    if (r.x1 <= r.x0) return;
    for (y = r.y0; y < r.y1; y++) memcpy(fb + y * SCR_W + r.x0, bgbuf + y * CW + r.x0, r.x1 - r.x0);
    gfx_dirty(r.y0, r.y1 - 1);
}

static const char *txt_k(const u8 *tx, int k, int part)   /* text k, current language, part 0..2 */
{
    const char *s = (const char *)tx;
    int i, skip = k * 6 + (lang ? 3 : 0) + part;
    for (i = 0; i < skip; i++) s += strlen(s) + 1;
    return s;
}

static int skip_key(void)
{
    static int jprev;
    int j = plat_joy() & 16, hit = j && !jprev;
    jprev = j;
    return kpress[SC_SPACE] || kpress[SC_ENTER] || kpress[SC_ESC] || kpress[SC_KPENTER] || hit;
}

int cine_play(int n)
{
    const u8 *p, *ev, *tx;
    int tune, ntext, nev, i, ei = 0, t = 0, done = 0, skipped = 0, fade = 0, out = 0;
    int fl_r = 0, fl_g = 0, fl_b = 0, fl_d = 0, fl_t = 0, period = 7, ph = 0;
    int tk = -1, tchars = 0;
    u16 f0;
    long len, bl;
    if (!load(n)) return 0;
    len = 0;
    p = blob;
    tune = p[0]; nfrm = rd16(p + 1); ntext = p[3]; (void)ntext;
    memcpy(cpal, p + 4, sizeof cpal);
    p += 4 + sizeof cpal;
    bl = rd32(p); p += 4;
    bgbuf = malloc(CW * CH);
    frm = malloc(sizeof *frm * (nfrm ? nfrm : 1));
    if (!bgbuf || !frm) goto quit;
    {   /* the picture */
        const u8 *q = p, *qe = p + bl;
        u8 *d = bgbuf, *de = bgbuf + CW * CH;
        if (bl == (long)CW * CH) memcpy(bgbuf, q, CW * CH);
        else while (q < qe && d < de) { int c = q[0]; if (c > de - d) c = de - d; memset(d, q[1], c); d += c; q += 2; }
        p = qe;
    }
    for (i = 0; i < nfrm; i++) {   /* index the sprite frames */
        int w = rd16(p), h = rd16(p + 2), r;
        (void)w;
        frm[i] = p; p += 4;
        for (r = 0; r < h; r++) { int nr = rd16(p); p += 2; while (nr--) { p += 4 + rd16(p + 2); } }
    }
    nev = rd16(p); ev = p + 2; tx = ev + 16 * nev;
    memset(sl, 0, sizeof sl); memset(prev, 0, sizeof prev);

    /* the screen: picture on top, black text band below, all dark at first */
    pal_fade(0);
    palette_init();            /* the text colours */
    cls(C_BLACK);
    for (i = 0; i < CH; i++) memcpy(fb + i * SCR_W, bgbuf + i * CW, CW);
    gfx_all_dirty();
    put_pal(0, 0, 0, 0);
    music_cine(tune);
    kbd_edges();
    f0 = frame_cnt;
    while (!done) {
        u16 now;
        u32 w0 = plat_us();
        kbd_edges();
        if (!out && skip_key()) { out = 1; skipped = 1; fade = 256; }
        /* events up to tick t */
        while (ei < nev && rd16(ev + 16 * ei) <= t) {
            const u8 *e = ev + 16 * ei, *a = e + 3;
            int typ = e[2];
            switch (typ) {
            case 0: if (!out) { out = 1; fade = 256; } break;
            case 1: if (a[0] < NSLOT) {
                    slot_t *s = &sl[a[0]];
                    s->on = 1; s->base = a[1] | a[2] << 8; s->n = a[3] ? a[3] : 1; s->div = a[4]; s->mode = a[5];
                    s->x = (short)(a[6] | a[7] << 8); s->y = (short)(a[8] | a[9] << 8);
                    s->vx = (short)(a[10] | a[11] << 8); s->vy = (short)a[12];   /* high byte: the next event */
                    s->st = rd16(e);
                    if (s->base + s->n > nfrm) s->on = 0;
                } break;
            case 9: if (a[0] < NSLOT) sl[a[0]].vy = (short)((sl[a[0]].vy & 255) | a[1] << 8); break;
            case 2: if (a[0] < NSLOT) sl[a[0]].on = 0; break;
            case 3: snd_play(a[0], (signed char)a[1] < -40 ? PAN_L : (signed char)a[1] > 40 ? PAN_R : PAN_C); break;
            case 4: tk = a[0]; tchars = tk ? text_len(txt_k(tx, tk, 0)) : 0; rectfill(0, CTY, SCR_W, SCR_H - CTY, C_BLACK); break;
            case 5: fl_r = a[0]; fl_g = a[1]; fl_b = a[2]; fl_d = a[3] ? a[3] : 1; fl_t = fl_d; break;
            case 6: if (a[0] < NSLOT && sl[a[0]].on) {     /* new speed from here on */
                    slot_t *s = &sl[a[0]];
                    long dt = rd16(e) - s->st;
                    s->x = (s->x * 16 + s->vx * dt) / 16; s->y = (s->y * 16 + s->vy * dt) / 16;
                    s->vx = (short)(a[1] | a[2] << 8); s->vy = (short)(a[3] | a[4] << 8); s->st = rd16(e);
                } break;
            case 7: period = a[0] | a[1] << 8; if (period < 1) period = 1; break;
            }
            ei++;
        }
        /* sprites: put back what they covered, then draw them in slot order */
        for (i = 0; i < NSLOT; i++) restore(prev[i]);
        for (i = 0; i < NSLOT; i++) {
            slot_t *s = &sl[i];
            int fi, dt;
            cur[i].x0 = cur[i].x1 = 0;
            if (!s->on) continue;
            dt = t - s->st;
            fi = s->div == 255 ? 0 : dt / (s->div ? s->div : 1);
            if (s->mode == 1 && fi >= s->n) continue;
            fi = s->mode >= 1 ? (fi < s->n ? fi : s->n - 1) : fi % s->n;
            {
                long X = s->x * 16 + s->vx * dt, Y = s->y * 16 + s->vy * dt;   /* 1/256 px */
                cur[i] = draw_frame(s->base + fi, (int)(X >> 8), (int)(Y >> 8));
            }
        }
        memcpy(prev, cur, sizeof prev);
        /* the text types itself in */
        if (tk >= 0 && tchars < 200) {
            const char *ti = txt_k(tx, tk, 0), *l1 = txt_k(tx, tk, 1), *l2 = txt_k(tx, tk, 2);
            char buf[3][96];
            int left = tchars, k;
            const char *src[3] = {ti, l1, l2};
            tchars += 2;
            for (k = 0; k < 3; k++) {
                const char *q = src[k];
                int c = 0, m;
                while (*q && c < left) { glyph_code(&q); c++; }
                m = q - src[k]; if (m > 95) m = 95;
                memcpy(buf[k], src[k], m); buf[k][m] = 0;
                left -= c;
            }
            rectfill(0, CTY, SCR_W, SCR_H - CTY, C_BLACK);
            text_ctr(SCR_W / 2, CTY + 10, buf[0], C_YELLOW, 2);
            text_ctr(SCR_W / 2, CTY + 52, buf[1], C_WHITE, 2);
            text_ctr(SCR_W / 2, CTY + 80, buf[2], C_WHITE, 2);
            if (left > 0) tchars = 200;           /* all shown */
            gfx_dirty(CTY, SCR_H - 1);
        }
        /* glints, flash, fades */
        ph = (t / period) & 1;
        if (fl_t > 0) {
            int k = fl_t * 256 / fl_d;
            put_pal(fl_r * k >> 8, fl_g * k >> 8, fl_b * k >> 8, ph);
            fl_t--;
        } else put_pal(0, 0, 0, ph);
        if (out) {
            fade -= skipped ? 32 : 12;
            if (fade <= 0) done = 1;
            pal_fade(fade < 0 ? 0 : fade); gfx_present();
        } else if (t < 24) {
            pal_fade(t * 256 / 24); gfx_present();
        } else { pal_fade(256); gfx_present(); }
        {   /* test (THEDEEP_CINETEST): drawing time per frame */
            u32 us = plat_us() - w0;
            if (us > st_max) st_max = us;
            st_sum += us; st_n++;
        }
        wait_frame();
        now = frame_cnt;
        t += (u16)(now - f0); f0 = now;
        if (t > 60 * 50) done = 1;
    }
    if (getenv("THEDEEP_CINETEST")) {
        FILE *o = fopen("CINE.TXT", "w");
        if (o) { fprintf(o, "scene %d: %ld frames, draw avg %lu us max %lu us, free %lu KB\n", n, st_n, (unsigned long)(st_n ? st_sum / st_n : 0), (unsigned long)st_max, plat_free() / 1024); fclose(o); }
    }
quit:
    music_stop();
    free(frm); frm = NULL;
    free(bgbuf); bgbuf = NULL;
    free(blob); blob = NULL;
    (void)len;
    cls(C_BLACK); gfx_all_dirty();
    pal_fade(0);
    while (plat_getkey()) ;             /* the skip key must not also turn the briefing's first page */
    kbd_edges();
    return skipped;
}
