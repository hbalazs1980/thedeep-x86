/* THE DEEP x86 - water columns, spray and smoke puffs for the views
   (bomb and shell splashes, torpedo hits, burning wrecks).  Everything is
   drawn from a seed, so a column keeps its shape from frame to frame. */
#include <math.h>
#include <stdlib.h>
#include "game.h"
#include "fx.h"

static u32 hsh(u32 a)
{
    a ^= a >> 16; a *= 0x7feb352d; a ^= a >> 15; a *= 0x846ca68b; a ^= a >> 16;
    return a;
}
static inline u32 hq(u32 a) { a ^= a >> 15; a *= 0x2C1B3C6Du; a ^= a >> 12; return a; }
static inline void pp(int x, int y, int c)
{
    if (x >= clip_x0 && x < clip_x1 && y >= clip_y0 && y < clip_y1) fb[y * SCR_W + x] = c;
}
static void hl(int x0, int x1, int y, int c)
{
    if (y < clip_y0 || y >= clip_y1) return;
    if (x0 < clip_x0) x0 = clip_x0;
    if (x1 >= clip_x1) x1 = clip_x1 - 1;
    if (x0 > x1) return;
    memset(fb + y * SCR_W + x0, c, x1 - x0 + 1);
    dirty[y] = 1;
}

/* sea row (inside the view) of an object on the water d metres away */
int fx_sea_row(int d)
{
    int y;
    if (d < 30) d = 30;
    y = HORIZON + 1 + (int)(4800L * (zoom ? 4 : 1) / d);
    return y > VIEW_H - 1 ? VIEW_H - 1 : y;
}
double fx_pxr(void) { return zoom ? 2607.6 : 651.9; }

/* a lit blob of white water: radius r, 'thin' 0..255 = how much is gone */
static const u8 wramp[6] = {C_SPLASH, C_SPLASH, C_FOAM, C_CLOUD + 1, C_CLOUD + 2, C_CLOUD + 4};
static void wblob(int x, int y, int r, int thin, u32 seed)
{
    int i, j, r2 = r * r;
    int32_t ir2, ia, ib;                      /* 16.16: 1/r^2, 1/(2.2 r), 0.6/(2.2 r) */
    if (r < 1) { if (thin < 160) pp(x, y, C_FOAM); return; }
    ir2 = 65536 / r2; ia = (int32_t)(65536 / (2.2 * r)); ib = ia * 3 / 5;
    for (j = -r; j <= r; j++) {
        int yy = y + j, xa, xb;
        u8 *row;
        if (yy < clip_y0 || yy >= clip_y1) continue;
        row = fb + yy * SCR_W;
        xa = x - r < clip_x0 ? clip_x0 - x : -r;
        xb = x + r >= clip_x1 ? clip_x1 - 1 - x : r;
        for (i = xa; i <= xb; i++) {
            int d2 = i * i + j * j, s;
            int32_t e2, l;
            u32 q;
            if (d2 > r2) continue;
            e2 = d2 * ir2;
            q = hq(seed + i * 0x9E3779B1u + j * 0x85EBCA77u);
            if (e2 > 34079 && (int)(q & 255) < ((e2 - 34079) * 530 >> 16)) continue;   /* soft rim */
            if (thin && (int)((q >> 8) & 255) < thin) continue;
            l = 20972 + i * ia - j * ib + (e2 * 23 >> 6);                              /* sun from the upper left */
            s = (l * 6) >> 16;
            if (s < 0) s = 0;
            if (s > 5) s = 5;
            row[x + i] = wramp[s];
        }
        dirty[yy] = 1;
    }
}

/* a column of water thrown up by a bomb, shell or torpedo: a stalk of
   white water that rises fast, hangs, then the crown spreads and falls back
   as a curtain, leaving mist.  x, yb: foot on the water (screen x, view row),
   H: full height, W: half width at the foot (pixels), t / life: age */
void fx_column(int x, int yb, int H, int W, int t, int life, u32 seed)
{
    double p = (double)t / life, top, fall, thin;
    int k;
    if (p >= 1 || H < 1) return;
    if (W < 1) W = 1;
    if (p < 0.2) top = sqrt(p / 0.2);
    else top = 1.0;
    fall = p < 0.35 ? 0 : (p - 0.35) / 0.65;             /* 0 .. 1 while it falls back */
    thin = fall * fall * 230;
    {   /* blobs up the stalk, spaced by about half their radius */
        double hj0 = 0;
        int cnt = 0;
        while (hj0 <= H && cnt < 48) {
            double f = hj0 / H, hj, r, dx;
            u32 q = hsh(seed + cnt * 977);
            int th;
            r = W * (0.75 + 1.4 * f * sqrt(f) * (0.6 + 0.4 * top)) * (0.85 + (q & 63) / 210.0);
            dx = ((int)((q >> 6) & 63) - 32) / 64.0 * W * (0.4 + 1.6 * f * f);
            if (f > 0.7) r *= 0.55 + ((q >> 12) & 63) / 90.0;
            hj = f * H * top;
            if (fall > 0) {                     /* the crown spreads and sinks */
                hj -= fall * fall * H * f * 0.8;
                r *= 1 + fall * (0.45 + f * 0.9);
                dx *= 1 + fall * 3;
            }
            if (hj < 0) hj = 0;
            th = (int)(thin + (f > 0.85 ? (f - 0.85) * 600 : 0));
            if (th > 255) th = 255;
            wblob(x + (int)dx, VYR(yb - (int)hj), (int)(r + 0.5), th, seed + cnt * 31);
            hj0 += r * 0.8 > 1.5 ? r * 0.8 : 1.5;
            cnt++;
        }
    }
    /* drops flung from the crown */
    if (p > 0.12 && H > 8) {
        int nd = H / 4 + 4;
        if (nd > 30) nd = 30;
        for (k = 0; k < nd; k++) {
            u32 q = hsh(seed * 3 + k * 101);
            double tau = p - 0.12 - ((q >> 20) & 15) / 300.0;
            int dx, dy;
            if (tau <= 0) continue;
            dx = (int)(((int)(q & 255) - 128) / 128.0 * W * 5 * tau);
            dy = (int)(H * (0.75 + ((q >> 8) & 31) / 100.0) + H * 2.2 * tau - H * 4.5 * tau * tau);
            if (dy < 0) continue;
            pp(x + dx, VYR(yb - dy), (q >> 14) & 1 ? C_SPLASH : C_CLOUD + 1);
        }
    }
    /* the foam skirt on the water and the mist round the foot */
    {
        int fw = (int)(W * (1.8 + p * 3.5)), mh = (int)(H * 0.1 * (0.5 + p)) + 1, y;
        for (y = 0; y <= mh; y++) {
            int ww = fw - y * fw / (mh + 1);
            for (k = -ww; k <= ww; k++) {
                u32 q = hsh(seed + y * 53 + k * 29);
                double e = (double)abs(k) / (ww + 1);
                if ((int)(q & 255) < 255 * (1.0 - e * e) * (1.0 - p * 0.6))
                    pp(x + k, VYR(yb - y), y == 0 ? C_FOAM : (e < 0.4 ? C_FOAM : C_CLOUD + 2));
            }
        }
        hl(x - fw, x + fw, VYR(yb + 1), C_FOAM);
    }
}

/* a soft, lit smoke (or flame) puff: radius r, colours c0 (lit) .. c0+n-1 (shadow) */
#define PUFF_RMAX 48
#define PUFF_TL 6
static u8 *puff_sh[PUFF_TL][PUFF_RMAX + 1];
static short *puff_sp[PUFF_TL][PUFF_RMAX + 1];
/* a puff of radius r and thinning level tl computed once: per pixel its light
   (0..254, 255 = not drawn) and per row the span of drawn pixels; a puff is
   then one table read a pixel */
static void puff_make(int r, int tl)
{
    int i, j, d = 2 * r + 1, r2 = r * r, thin = tl * 40;
    int32_t ir2 = 65536 / r2, ia = (int32_t)(65536 / (2.8 * r));
    u8 *sh = malloc(d * d);
    short *sp = malloc(d * 2 * sizeof(short));
    for (j = -r; j <= r; j++) {
        int a = d, b = -1;
        for (i = -r; i <= r; i++) {
            int d2 = i * i + j * j, o = (j + r) * d + i + r, v;
            u32 q = hq(r * 7919u + i * 0x9E3779B1u + j * 0x85EBCA77u);
            int32_t e2 = d2 * ir2;
            if (d2 > r2 || (e2 > 23593 && (int)(q & 255) < ((e2 - 23593) * 400 >> 16)) || (int)((q >> 8) & 255) < thin) { sh[o] = 255; continue; }
            v = (32768 + (i + j) * ia + (e2 >> 2)) >> 8;       /* lit from the upper left */
            sh[o] = v < 0 ? 0 : v > 254 ? 254 : v;
            if (i + r < a) a = i + r;
            b = i + r;
        }
        sp[(j + r) * 2] = a - r; sp[(j + r) * 2 + 1] = b - r;
    }
    puff_sh[tl][r] = sh; puff_sp[tl][r] = sp;
}
/* a soft, lit smoke (or flame) puff: radius r, colours c0 (lit) .. c0+n-1 (shadow) */
void fx_puff(int x, int y, int r, int c0, int n, int thin, u32 seed)
{
    int i, j, d, tl, xa, xb, ya, yb;
    const u8 *lut, *sh;
    const short *sp;
    (void)seed;
    if (r < 1) { pp(x, y, c0 + n / 2); return; }
    if (r > PUFF_RMAX) r = PUFF_RMAX;
    tl = (thin + 20) / 40; if (tl >= PUFF_TL) tl = PUFF_TL - 1;
    if (!puff_sh[tl][r]) puff_make(r, tl);
    sh = puff_sh[tl][r]; sp = puff_sp[tl][r]; d = 2 * r + 1;
    {   /* the colour table of the last (c0, n): rebuilt only when they change */
        static u8 lc0 = 0, ln = 0, lt[256];
        if (lc0 != c0 || ln != n) { for (i = 0; i < 255; i++) lt[i] = c0 + (i * n >> 8); lc0 = c0; ln = n; }
        lut = lt;
    }
    ya = y - r < clip_y0 ? clip_y0 - y : -r;
    yb = y + r >= clip_y1 ? clip_y1 - 1 - y : r;
    for (j = ya; j <= yb; j++) {
        u8 *row = fb + (y + j) * SCR_W + x;
        const u8 *s1 = sh + (j + r) * d + r;
        xa = sp[(j + r) * 2]; xb = sp[(j + r) * 2 + 1];
        if (x + xa < clip_x0) xa = clip_x0 - x;
        if (x + xb >= clip_x1) xb = clip_x1 - 1 - x;
        for (i = xa; i <= xb; i++) {
            u8 v = s1[i];
            if (v != 255) row[i] = lut[v];
        }
        dirty[y + j] = 1;
    }
}

/* flames licking up from (x, y): w wide, h high */
void fx_flames(int x, int y, int w, int h, u32 seed)
{
    int k, j;
    if (h < 2) h = 2;
    for (k = -w; k <= w; k++) {
        u32 q = hsh(seed + k * 37 + (frame_cnt / 3) * 911);
        int th = h * (40 + (int)(q & 63)) / 100 * (w - abs(k) / 2 + 1) / (w + 1);
        int j1 = (th + 1) / 4, j2 = (th + 1) / 2, j3 = (th + 1) * 4 / 5, j7 = (th + 1) * 7 / 10;
        for (j = 0; j < th; j++) {
            int c = j < j1 ? C_FIRE + 0 : j < j2 ? C_FIRE + 1 : j < j3 ? C_FIRE + 2 : C_FIRE + 3;
            if (j > j7 && ((q >> (j & 15)) & 3) == 0) continue;
            pp(x + k, y - j, c);
        }
        if (y >= clip_y0 && y < clip_y1) dirty[y] = 1;
    }
}

/* ---------------------------------------------------------------- torpedo tracks */
/* every running torpedo (ours and the enemy's) leaves a track of bubbles on
   the surface: its positions once a game second, kept for 40 s */
#define TR_N 40
static u16 tr_x[MAX_TORP][TR_N], tr_y[MAX_TORP][TR_N];
static u8 tr_n[MAX_TORP], tr_h[MAX_TORP];
void torp_trail_tick(void)
{
    int i;
    for (i = 0; i < MAX_TORP; i++) {
        u8 *ix = torps[i];
        if (!ix[0]) { tr_n[i] = 0; continue; }
        tr_h[i] = (tr_h[i] + 1) % TR_N;
        tr_x[i][tr_h[i]] = OX(ix); tr_y[i][tr_h[i]] = OY(ix);
        if (tr_n[i] < TR_N) tr_n[i]++;
    }
}
/* point k back along torpedo i's track (0 = newest); 0 if none */
int torp_trail(int i, int k, u16 *x, u16 *y)
{
    int j;
    if (k >= tr_n[i]) return 0;
    j = (tr_h[i] + TR_N - k) % TR_N;
    *x = tr_x[i][j]; *y = tr_y[i][j];
    return 1;
}

/* a point on the sea -> screen x and view row (sub-pixel); 0 if out of the view */
int fx_proj(double x, double y, double *sx, double *row, double *dist)
{
    double dx = x - (double)sub_x, dy = (double)sub_y - y, d = sqrt(dx * dx + dy * dy), rel;
    if (d < 25) return 0;
    rel = atan2(dx, dy) - view_brg * (6.283185307 / 65536);
    rel = fmod(rel + 3 * 3.14159265, 6.283185307) - 3.14159265;
    if (fabs(rel) > 0.75) return 0;
    *sx = 320 + rel * fx_pxr();
    *row = HORIZON + 1 + 4800.0 * (zoom ? 4 : 1) / d;
    *dist = d;
    return *row < VIEW_H + 40;
}

static void wake_span(double cx, double row, double w, double dens, u32 seed)
{
    int y = (int)row, a, b, x;
    if (y < 0 || y >= VIEW_H) return;
    a = (int)(cx - w); b = (int)(cx + w + 0.999);
    for (x = a; x <= b; x++) {
        u32 q = hsh(seed + x * 977 + y * 131);
        double e = fabs(x - cx) / (w + 0.5);
        if ((q & 255) > dens * (1.25 - e * e) * 255) continue;
        pp(x, VYR(y), e < 0.3 && (q & 256) ? C_FOAM : (q & 1536) == 1536 ? C_SPLASH : C_SEA + ((q >> 12) & 3));
    }
    dirty[VYR(y)] = 1;
}

/* the tracks in the periscope / bridge view, newest end at the torpedo
   carried smoothly between the steps (frac of a game second) */
void fx_torps_draw(double frac)
{
    int i, k;
    for (i = 0; i < MAX_TORP; i++) {
        u8 *ix = torps[i];
        double hx, hy, px, pr, pd;
        u16 x, y;
        if (!ix[0] || !tr_n[i]) continue;
        {   /* the head: 23 m a game second along its course */
            double a = ix[8] * 6.283185307 / 256;
            hx = OX(ix) + 23.2 * frac * sin(a);
            hy = OY(ix) - 23.2 * frac * cos(a);
        }
        if (!fx_proj(hx, hy, &px, &pr, &pd)) { px = -9999; }
        for (k = 0; torp_trail(i, k, &x, &y); k++) {
            double qx, qr, qd, ax = hx, ay = hy;
            int n, s;
            if (k) { torp_trail(i, k - 1, &x, &y); ax = x; ay = y; torp_trail(i, k, &x, &y); }
            /* segment from (ax, ay) back to (x, y): age k .. k+1 s */
            {
                double bx = x, by = y, len = sqrt((ax - bx) * (ax - bx) + (ay - by) * (ay - by));
                double r1, r2, x1, x2, d1, d2;
                n = (int)(len / 4) + 1;
                if (fx_proj(ax, ay, &x1, &r1, &d1) && fx_proj(bx, by, &x2, &r2, &d2)) {   /* no gaps between rows */
                    int m = (int)(fabs(r1 - r2) * 1.5 + fabs(x1 - x2) * 0.7) + 1;
                    if (m > n) n = m;
                    if (n > 400) n = 400;
                }
                for (s = 0; s < n; s++) {
                    double t = (double)s / n, wx = ax + (bx - ax) * t, wy = ay + (by - ay) * t, age = k + t + frac;
                    double w, dens;
                    if (!fx_proj(wx, wy, &qx, &qr, &qd)) continue;
                    if (qr >= VIEW_H) continue;
                    w = (1.8 + age * 0.2) * fx_pxr() / qd;          /* the track spreads as it ages */
                    dens = age < 2 ? 1.0 : 1.08 - age / 28.0;
                    if (dens <= 0.05) continue;
                    if (w < 1.0) w = 1.0;
                    if (w > 6) dens *= 6 / w;                       /* near and old: thin bubbles */
                    wake_span(qx, qr, w, dens, (u32)(i * 7777 + (int)(wx * 0.5) * 13 + (int)(wy * 0.5)));
                }
            }
            (void)qx;
        }
        /* the torpedo itself, a dark shape running just under the surface,
           and the boil of its screws (close by, or at X4) */
        if (px > -9000 && pr < VIEW_H) {
            double k2 = fx_pxr() / pd, a = (ix[8] * 1.40625) * 3.14159265 / 180 - view_brg * (6.283185307 / 65536);
            int l = (int)(7.2 * k2 * fabs(sin(a))) + 1, yy = (int)pr;
            if (k2 > 0.8) {
                int dir = sin(a) > 0 ? 1 : -1, xx;
                for (xx = 0; xx <= l; xx++) pp((int)px - dir * xx, VYR(yy), C_SEA + 40);
                if (k2 > 2) for (xx = 1; xx < l; xx++) pp((int)px - dir * xx, VYR(yy + 1), C_SEA + 34);
            }
            wake_span(px - (sin(a) > 0 ? 1 : -1) * l, pr, 3 * k2 + 1.5, 1.0, frame_cnt * 31 + i);
            if (pr > 1) wake_span(px - (sin(a) > 0 ? 1 : -1) * l, pr - 1, 2 * k2 + 1, 0.8, frame_cnt * 17 + i);
        }
    }
}
