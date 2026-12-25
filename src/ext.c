/* THE DEEP x86 - outside view (V): our boat from the side in the water
   (port of view2.asm render_ext).  True scale, 6 px per metre: the boat sinks
   in the picture until about 20 m, then the camera follows it down.  Sky and
   waves above, the water darker with depth, light shafts near the surface,
   drifting particles, the seabed when it is near; screw wash by the
   telegraph, air bubbles when blowing, oil and wreckage (key 5), enemy
   torpedoes running over us, the raised periscope, the Lewis gun. */
#include <string.h>
#include <math.h>
#include "game.h"
#include "gen/ownsub.h"
static double dmin(double a, double b) { return a < b ? a : b; }
int view_tod(void);
int hull_hits(const u8 *ix);

extern u8 blow_now;
extern int view_pal_gen;
const u8 *view_tod_rgb(void);

#define OS_KEEL 68              /* keel row of the boat picture (top of the standards: row 3, 10.8 m higher) */
#define EXT_Y0 104              /* waterline row when surfaced */
#define EXT_SINK 46             /* rows the boat sinks in the picture */
#define DEEP_M 100              /* depth of the darkest water shade */
#define K_UW C_LAND             /* 12: the hull under water; 12..15 the seabed */

static int ext_key = -1, ext_gen = -1;
static u32 scroll;              /* 1/256 m the world has slid past */

static void lerpc(u8 *o, const u8 *a, const u8 *b, double t)
{
    int i;
    for (i = 0; i < 3; i++) o[i] = (u8)(a[i] + (b[i] - a[i]) * t + 0.5);
}

static void ext_palette(int depth)
{
    const u8 *k = view_tod_rgb();               /* 7 rgb: sky top, horizon, sea far, sea near, hull, super, light */
    double lt = (k[15] + k[16] + k[17]) / 500.0;
    u8 top[3], deep[3] = {4, 10, 20}, c[3], g[3];
    int i;
    if (lt > 1.1) lt = 1.1;
    if (lt < 0.12) lt = 0.12;
    top[0] = (u8)dmin(255, k[6] * 0.7 + 10 * lt); top[1] = (u8)dmin(255, k[7] * 0.8 + 30 * lt); top[2] = (u8)dmin(255, k[8] * 0.8 + 40 * lt);
    for (i = 0; i < N_SEA; i++) {               /* water by depth: 0 .. DEEP_M m */
        lerpc(c, top, deep, pow(i / (double)(N_SEA - 1), 0.6));
        pal_set(C_SEA + i, c[0], c[1], c[2]);
    }
    for (i = 0; i < 12; i++) {                  /* the hull: steel grey, in daylight / under water */
        double f = 0.18 + i * 0.075;
        g[0] = (u8)dmin(255, (60 + 150 * f) * lt + 8); g[1] = (u8)dmin(255, (64 + 152 * f) * lt + 8); g[2] = (u8)dmin(255, (70 + 156 * f) * lt + 10);
        pal_set(C_HULL + i, (int)(g[0] * f * 1.3), (int)(g[1] * f * 1.3), (int)(g[2] * f * 1.3));
        {
            int wi = depth * N_SEA / DEEP_M;
            const u8 *w = palette + (C_SEA + (wi > N_SEA - 1 ? N_SEA - 1 : wi)) * 3;
            double m = 0.35 + depth / 120.0;
            if (m > 0.85) m = 0.85;
            pal_set(K_UW + i, (int)(g[0] * f * 1.3 * (1 - m) + w[0] * m), (int)(g[1] * f * 1.3 * (1 - m) + w[1] * m), (int)(g[2] * f * 1.3 * (1 - m) + w[2] * m));
        }
    }
    for (i = 0; i < 4; i++) {                   /* seabed: sand and rock, dimmed by the water */
        double f = (0.55 + i * 0.15) * (1 - dmin(0.8, depth / 140.0)) * lt;
        pal_set(K_UW + 12 + i, (int)(150 * f + 6), (int)(138 * f + 10), (int)(100 * f + 18));
    }
    pal_apply();
}

/* row of a depth (m) */
static int row_of(int ys, double m) { return ys + (int)(m * OS_PX); }

static double hashf(int i) { u32 h = (u32)i * 2654435761u; h ^= h >> 15; return (h & 1023) / 1023.0; }

/* ---------------------------------------------------------------- a surface ship passing over us
   80 m long, hull 3 m above the water and 5 m below (EP 243/245), true scale 6 px/m.  Seen from the
   side under water: plated hull with strakes and seams, boot-topping, bilge keel, rudder and a turning
   screw; above the water the hull with portholes and hawse pipe, and her superstructure by type
   (bridge house, funnel, masts with derricks; destroyers low with guns, two funnels). */
static int ps_ys, ps_xa, ps_len, ps_sgn;
static double ps_e;                     /* |cos| of her heading against ours: foreshortening */
static void psp(int x, int y, int c) { if (x >= 0 && x < 640 && y >= 0 && y < VIEW_H) fb[VYR(y) * SCR_W + x] = c; }
/* along-hull position (m from her stern, 0..80) -> screen x */
static double ps_full = 80;          /* her length in m: 80 (steamers), 30 (schooner) */
static int ps_x(double m) { double v = m / ps_full; if (ps_sgn < 0) v = 1 - v; return ps_xa + (int)(v * ps_len); }
/* a box from m0..m1 along the hull, h0..h1 metres above the water (h1 > h0) */
static void ps_box(double m0, double m1, double h0, double h1, int c)
{
    int xa = ps_x(m0), xb = ps_x(m1), y0 = ps_ys - (int)(h1 * OS_PX), y1 = ps_ys - (int)(h0 * OS_PX), x, y;
    if (xa > xb) { int t = xa; xa = xb; xb = t; }
    if (xb - xa < 1) xb = xa + 1;
    for (y = y0; y < y1; y++) for (x = xa; x < xb; x++) psp(x, y, c);
}
static void ps_mast(double m, double h0, double h1, int c)
{
    int x = ps_x(m), y;
    for (y = ps_ys - (int)(h1 * OS_PX); y < ps_ys - (int)(h0 * OS_PX); y++) { psp(x, y, c); psp(x + 1, y, c); }
}
static void ps_line(double m0, double h0, double m1, double h1, int c)
{
    int x0 = ps_x(m0), y0 = ps_ys - (int)(h0 * OS_PX), x1 = ps_x(m1), y1 = ps_ys - (int)(h1 * OS_PX), n, k;
    n = abs(x1 - x0) > abs(y1 - y0) ? abs(x1 - x0) : abs(y1 - y0);
    if (n < 1) n = 1;
    for (k = 0; k <= n; k++) psp(x0 + (x1 - x0) * k / n, y0 + (y1 - y0) * k / n, c);
}

/* a filled polygon of (m along the hull, h metres above the water) points: sails */
static void ps_poly(const double *pt, int n, int c)
{
    int xs[8], yv[8], i, x, y, x0 = 9999, x1 = -9999, y0 = 9999, y1 = -9999;
    for (i = 0; i < n; i++) {
        xs[i] = ps_x(pt[2 * i]); yv[i] = ps_ys - (int)(pt[2 * i + 1] * OS_PX);
        if (xs[i] < x0) x0 = xs[i];
        if (xs[i] > x1) x1 = xs[i];
        if (yv[i] < y0) y0 = yv[i];
        if (yv[i] > y1) y1 = yv[i];
    }
    if (y0 < 0) y0 = 0;
    if (y1 >= VIEW_H) y1 = VIEW_H - 1;
    for (y = y0; y <= y1; y++) {
        int cx[8], k = 0, a, b;
        for (i = 0; i < n; i++) {
            int j = (i + 1) % n;
            if ((yv[i] <= y && yv[j] > y) || (yv[j] <= y && yv[i] > y))
                cx[k++] = xs[i] + (y - yv[i]) * (xs[j] - xs[i]) / (yv[j] - yv[i]);
        }
        for (a = 0; a + 1 < k; a += 2) {
            int l = cx[a] < cx[a + 1] ? cx[a] : cx[a + 1], r = cx[a] < cx[a + 1] ? cx[a + 1] : cx[a];
            if (l < 0) l = 0;
            if (r > 639) r = 639;
            for (x = l; x <= r; x++) psp(x, y, c);
            (void)b;
        }
    }
    (void)x0; (void)x1;
}

/* a two-masted schooner (EP 299) passing over us: 30 m, a wooden hull 1.5 m above the water and
   2.5 m below, long keel and rudder, no screw; gaff fore- and mainsail, two jibs on the bowsprit,
   a deck gun once she has shown herself as a Q-ship (his question 2026-12-25) */
static void passing_schooner(u8 *ix, int ys, int far_)
{
    int x, y, wl = 0, xa = ps_xa, xb = ps_xa + ps_len;
    int dk = far_ ? C_HULL + 4 : C_HULL + 2, lt = far_ ? C_HULL + 6 : C_HULL + 6;
    int sail = far_ ? C_HULL + 8 : C_HULL + 10, sails = far_ ? C_HULL + 6 : C_HULL + 8;
    for (x = xa < 0 ? 0 : xa; x <= xb && x < 640; x++) {
        double u = (double)(x - xa) / (ps_len + 1), v = ps_sgn > 0 ? u : 1 - u;
        double sheer = (v - 0.5) * (v - 0.5) * 3.2 + (v > 0.85 ? (v - 0.85) * 4 : 0);   /* a sweeping sheer, high bow */
        double dr = v < 0.08 ? 2.5 * v / 0.08 : v > 0.8 ? 2.5 * (1 - (v - 0.8) / 0.2) : 2.5;  /* long keel, rounded forefoot */
        int top = ys - (int)((1.5 + sheer * ps_e) * OS_PX), bot = ys + (int)(dr * OS_PX);
        if (v < 0.03 && ps_e > 0.3) bot = ys + (int)(2.3 * OS_PX);                      /* rudder */
        for (y = top; y <= bot; y++) {
            int c;
            if (y < ys) c = y - top < 2 ? lt : (ys - y) < 2 ? C_BLACK : ((y - top) % 5 == 4 && !far_ ? C_HULL + 3 : dk);   /* rail, planks */
            else {
                int lv = (int)(6 - 5 * (double)(y - ys) / (bot - ys + 1)) - (far_ ? 3 : 0);
                if (y < ys + 2) lv = 0;
                else if (!far_ && ((y - ys) % 5) == 0) lv -= 1;                     /* planking */
                c = K_UW + (lv < 0 ? 0 : lv);
            }
            psp(x, y, c);
        }
        wl++;
    }
    if (!wl || ys - 22 * OS_PX > VIEW_H || ys < 0) return;
    {   /* bowsprit, masts, gaffs, sails (seen at an angle the sails narrow with her length) */
        double fm = 19, mm = 10, bs = 30 + 6 * ps_e;
        double jib[6] = {fm, 15.5, 29.5, 2.4, fm, 2.6}, jib2[6] = {fm, 12.5, bs - 0.5, 2.6, fm + 0.6, 3.0};
        double fore[8] = {fm - 0.6, 2.8, mm + 1.2, 2.8, mm + 1.6, 10.5, fm - 0.6, 13.5};
        double main_[8] = {mm - 0.6, 2.8, -1.5, 2.6, -1.0, 12.0, mm - 0.6, 16.0};
        ps_line(29, 2.2, bs, 2.6, C_BLACK);                                    /* bowsprit */
        ps_poly(jib2, 3, sails); ps_poly(jib, 3, sail);
        ps_poly(fore, 4, sail); ps_poly(main_, 4, sail);
        ps_line(mm + 1.6, 10.5, fm - 0.6, 13.5, sails);                        /* gaffs */
        ps_line(-1.0, 12.0, mm - 0.6, 16.0, sails);
        ps_line(mm + 1.2, 2.8, fm - 0.6, 2.8, sails); ps_line(-1.5, 2.6, mm - 0.6, 2.8, sails);   /* booms */
        ps_mast(fm, 1.6, 17.0, C_BLACK); ps_mast(mm, 1.6, 19.5, C_BLACK);
        ps_line(fm, 17.0, bs, 2.6, C_DGREY);                                   /* forestay */
        ps_line(mm, 19.5, fm, 17.0, C_DGREY);                                  /* spring stay */
        ps_box(22, 25, 1.6, 2.6, dk); ps_box(3, 7, 1.6, 2.8, dk);              /* deckhouses */
        if (sc_spr(ix) == 11) { ps_box(14, 16, 1.6, 2.6, C_DGREY); ps_line(15.5, 2.3, 20, 2.8, C_BLACK); }   /* the Q-ship's gun */
    }
}

static void passing_ship(u8 *ix, int ys, int far_)
{
    int type = ix[SH_TYPE], x, y, wl = 0;
    int esc = type == T_DESTROYER || type == T_TORPBOAT || type == T_ALLYDD;
    int white = type == T_HOSP;
    int dk = far_ ? C_HULL + 4 : C_HULL + 2, mid = far_ ? C_HULL + 5 : C_HULL + 4, lt = far_ ? C_HULL + 7 : C_HULL + 7;
    int deck = 3, xa = ps_xa, xb = ps_xa + ps_len;
    if (white) { dk = C_HULL + 8; mid = C_HULL + 9; lt = C_HULL + 10; }
    /* the hull, column by column */
    for (x = xa < 0 ? 0 : xa; x <= xb && x < 640; x++) {
        double u = (double)(x - xa) / (ps_len + 1), v = ps_sgn > 0 ? u : 1 - u, m = v * 80;
        int top, bot, yb = ys + 5 * OS_PX;
        double sheer = v > 0.8 ? (v - 0.8) * 6 : v < 0.12 ? (0.12 - v) * 6 : 0;   /* raised forecastle and poop */
        top = ys - (int)((deck + sheer * ps_e) * OS_PX);
        bot = yb;
        if (v > 0.86) bot = yb - (int)((v - 0.86) / 0.14 * (yb - ys + OS_PX) * ps_e);              /* raked stem */
        else if (v < 0.07) bot = yb - (int)((0.07 - v) / 0.07 * 3 * OS_PX * ps_e);                 /* cut-up stern */
        if (v > 0.015 && v < 0.035 && ps_e > 0.3) bot = yb;                                          /* rudder */
        for (y = top; y <= bot; y++) {
            int c;
            if (y < ys) {
                int hy = ys - y;
                c = y - top < 2 ? lt : hy < 2 ? (white ? C_HULL + 3 : C_BLACK) : dk;   /* sheer strake, boot-topping */
                if (white && hy >= 6 && hy < 12) c = C_GREEN;                          /* hospital ship's green band */
                if (!far_ && ((int)(m * 8) % 64) == 0 && y - top >= 2 && hy >= 2) c = mid;          /* plate seams */
            } else {
                double r = (double)(y - ys) / (yb - ys + 1);
                int lv = (int)(7 - 6 * r) - (far_ ? 3 : 0);
                if (y >= bot - 1) lv += 2;                               /* light on the bilge */
                if (y < ys + 2) lv = 0;                                  /* boot-topping */
                else if (!far_ && ((y - ys) % 9) == 0) lv -= 1;          /* strakes */
                else if (!far_ && ((int)(m * 8) % 64) == 0) lv -= 1;     /* plate seams */
                c = K_UW + (lv < 0 ? 0 : lv > 11 ? 11 : lv);
            }
            psp(x, y, c);
        }
        wl++;
    }
    if (!wl) return;
    /* bilge keel along the middle, hawse pipe and anchor at the bow, portholes */
    if (ps_e > 0.3) {
        int y = ys + (int)(4.2 * OS_PX);
        int xe = ps_x(56); x = ps_x(24);
        if (x > xe) { int t = x; x = xe; xe = t; }
        if (x < 0) x = 0;
        if (xe > 639) xe = 639;
        for (; x <= xe; x++) { psp(x, y, K_UW); psp(x, y + 1, K_UW + 1); }
        ps_box(74, 75.5, 1.4, 2.4, C_BLACK);                 /* hawse pipe */
        ps_line(74.7, 1.4, 74.7, 0.4, C_DGREY);              /* anchor chain to the anchor */
        ps_box(74.1, 75.3, 0.2, 0.6, C_DGREY);
        if (!esc) { double m; for (m = 14; m < 70; m += esc ? 99 : 3.2) if (m < 34 || m > 46) ps_box(m, m + 0.5, 1.6, 2.0, white ? C_HULL + 2 : C_HULL + 8); }
        {   /* the screw: four blades turning */
            int sx = ps_x(4.5), sy = ys + (int)(3.4 * OS_PX), ph = frame_cnt & 3, h = ph == 0 ? 16 : ph == 2 ? 6 : 11;
            rectfill(sx - 1, VYR(sy - h / 2), 3, h, K_UW + 1);
            rectfill(sx - 3, VYR(sy - 2), 7, 4, K_UW + 2);
            psp(sx, sy, K_UW + 4);
        }
        ps_box(1.2, 4.0, -4.8, -1.5, K_UW + 2);              /* rudder blade */
        if (white) { double m; for (m = 26; m < 60; m += 26) { ps_box(m, m + 2.4, 0.5, 1.0, C_RED); ps_box(m + 0.95, m + 1.45, 0.05, 1.45, C_RED); } }   /* red crosses */
    }
    /* the superstructure (only where the sky is in the picture) */
    if (ys - 24 * OS_PX > VIEW_H || ys < 0) return;
    {
        int fc = white ? C_HULL + 9 : mid, fl = white ? C_HULL + 10 : lt, fun = white ? C_HULL + 8 : C_HULL + 3;
        if (esc) {      /* a destroyer / torpedo boat: low, bridge forward, two raked funnels, guns, a mast */
            ps_box(52, 62, deck + 0.4, deck + 3.4, fc); ps_box(55, 61, deck + 3.4, deck + 5.6, fc);
            ps_box(55, 61, deck + 5.0, deck + 5.6, fl);
            ps_box(54.5, 61.5, deck + 4.1, deck + 4.6, C_BLACK);             /* bridge windows */
            ps_box(36, 40, deck, deck + 7.0, fun); ps_box(36, 40, deck + 6.2, deck + 7.0, C_BLACK);
            ps_box(26, 30, deck, deck + 6.4, fun); ps_box(26, 30, deck + 5.6, deck + 6.4, C_BLACK);
            ps_box(64, 67, deck, deck + 1.8, fc); ps_line(66, deck + 1.2, 71, deck + 1.6, C_BLACK);   /* A gun */
            ps_box(12, 15, deck, deck + 1.8, fc); ps_line(13, deck + 1.2, 8, deck + 1.6, C_BLACK);    /* Y gun */
            ps_box(18, 24, deck, deck + 1.2, fc);                                                      /* torpedo tubes */
            ps_mast(50, deck + 5.6, deck + 14, C_BLACK);
            ps_line(50, deck + 14, 4, deck + 1, C_DGREY);                                              /* aerial */
        } else {        /* merchant / tanker / hospital: bridge house, funnel, masts and derricks */
            double bm = type == T_TANKER ? 50 : 40;                 /* tankers: bridge forward of midships, engines aft */
            double fm = type == T_TANKER ? 8 : bm - 8;
            ps_box(bm - 7, bm + 7, deck, deck + 2.6, fc); ps_box(bm - 6, bm + 6, deck + 2.6, deck + 5.0, fc);
            ps_box(bm - 4, bm + 5, deck + 5.0, deck + 7.2, fc); ps_box(bm - 4.5, bm + 5.5, deck + 7.0, deck + 7.4, fl);
            for (x = 0; x < 6; x++) ps_box(bm - 3.4 + x * 1.5, bm - 2.6 + x * 1.5, deck + 5.8, deck + 6.6, C_BLACK);   /* bridge windows */
            ps_box(bm - 6.5, bm + 6.5, deck + 2.4, deck + 2.7, fl);      /* boat deck rail */
            ps_box(bm - 5, bm - 2, deck + 2.7, deck + 3.6, white ? C_HULL + 8 : C_HULL + 9);   /* lifeboats */
            ps_box(bm + 1, bm + 4, deck + 2.7, deck + 3.6, white ? C_HULL + 8 : C_HULL + 9);
            if (type == T_TANKER) { ps_box(4, 16, deck, deck + 3.2, fc); ps_box(4, 16, deck + 3.0, deck + 3.4, fl); }
            ps_box(fm - 2.5, fm + 2.5, deck + 2.6, deck + 10.5, fun);    /* funnel with its black top */
            ps_box(fm - 2.5, fm + 2.5, deck + 9.2, deck + 10.5, C_BLACK);
            if (white) ps_box(fm - 2.5, fm + 2.5, deck + 5.5, deck + 7.0, C_RED);
            if (type == T_TANKER) {   /* catwalk and one mast */
                ps_box(16, 70, deck + 1.6, deck + 1.8, C_DGREY);
                ps_mast(66, deck, deck + 13, C_BLACK);
            } else {                  /* two masts with derricks over the holds, forecastle */
                ps_mast(62, deck, deck + 15, C_BLACK); ps_mast(20, deck, deck + 14, C_BLACK);
                ps_line(62, deck + 1, 70, deck + 9, C_DGREY); ps_line(62, deck + 1, 54, deck + 8, C_DGREY);
                ps_line(20, deck + 1, 28, deck + 8, C_DGREY); ps_line(20, deck + 1, 12, deck + 8, C_DGREY);
                ps_box(61, 63, deck, deck + 1.2, fc); ps_box(19, 21, deck, deck + 1.2, fc);   /* winch houses */
                ps_line(62, deck + 15, 79, deck + 1.5, C_DGREY); ps_line(20, deck + 14, 1, deck + 2, C_DGREY);   /* stays */
                ps_line(62, deck + 14, 20, deck + 13, C_DGREY);                                                    /* aerial */
            }
            if (ix[SH_SPD + 1] && !white) {   /* smoke from the funnel, drifting aft */
                int n;
                for (n = 0; n < 40; n++) {
                    double a = ((frame_cnt + n * 13) % 80) / 80.0;
                    int px = ps_x(fm - ps_sgn * 0 - a * 18) , py = ps_ys - (int)((deck + 10.5 + a * 4) * OS_PX) - (int)(hashf(n) * 8 * (a + 0.3));
                    psp(px + (int)(hashf(n + 9) * 10) - 5, py, a < 0.4 ? C_DGREY : C_GREY);
                }
            }
        }
    }
}

/* our own damage on the boat picture (his wish 2026-12-23, all versions): the six sections of the D page
   at their place along the hull (rules shared with the EP and the Amiga): below 75 % dents and scraped paint,
   below 50 % torn holes (bubbles under water, thin smoke above it), below 25 % a big hole and plates missing
   from the outline (bow eaten away, tower top torn, rudder in shreds).  Repair takes them back by the same limits.
   x0, by: where the boat picture is; ys: the surface row. Sprite metres: x from the stern post, h up from the waterline. */
static const struct { u8 sec, x0, x1, tower; } dmg_zone[6] = {
    {4, 2, 11, 0}, {3, 12, 26, 0}, {1, 28, 35, 1}, {2, 37, 46, 0}, {0, 46, 55, 0}, {5, 6, 52, 0}};
static double hull_top(double x) { return x < 4 ? 0.6 + (x + 0.6) / 4.6 : x > 52 ? 1.6 - (x - 52) / 7.6 * 1.3 : 1.6; }
static double hull_bot(double x) { return x < 7 ? -1.4 - pow(x / 7, 0.7) * 2.4 : x > 53 ? -3.8 + pow((x - 53) / 6.6, 1.6) * 4.2 : -3.8; }
/* the damage marks are painted once into an overlay in sprite space (codes: 0 none, 0x20|k k shades darker,
   0x40|v hull shade v, 0x80 black) and made again only when a section changes band: cheap enough for the 486 */
static u8 dmg_ov[OS_W * OS_H];
static struct { short col, row, ry, seed; } dmg_hole[18];
static int dmg_nh, dmg_any;
static u32 dmg_key = 0xFFFFFFFFu;
static void dmg_px(int col, int row, int c)
{
    if (col < 0 || col >= OS_W || row < 0 || row >= OS_H) return;
    if (!os_px[row * OS_W + col] || os_px[row * OS_W + col] == 13) return;
    dmg_ov[row * OS_W + col] = c;
}
/* below 25 %: plates missing from the outline: 1 = do not draw this sprite pixel */
static int dmg_cut(int col, int row)
{
    double x = (col - OS_X0) / (double)OS_PX, h = (OS_WL - row) / (double)OS_PX;
    int j = (int)(hashf(col * 3 + row / 3) * 3);
    if (sec_cond[0] < 25 && x > 54.6 - j * 0.4 - fabs(h + 1) * 0.35) return 1;                       /* bow eaten away */
    if (sec_cond[1] < 25 && x > 27.5 && x < 35.5 && h > 4.4 - j * 0.35 - 0.7 * hashf(col / 4)) return 1;   /* tower top torn */
    if (sec_cond[4] < 25 && x < 0.2 && ((col / 3 + row / 4) % 3 == 0 || h < -2.4 - j * 0.3)) return 1;    /* rudder in shreds */
    return 0;
}
static u8 cut_mask[OS_W * OS_H];      /* dmg_cut for every sprite pixel, made again when bow / tower / stern changes band */
static int cut_key = -1;
static void cut_prepare(void)
{
    int k = (sec_cond[0] < 25) | (sec_cond[1] < 25) << 1 | (sec_cond[4] < 25) << 2, x, y;
    if (k == cut_key) return;
    cut_key = k;
    for (y = 0; y < OS_H; y++) for (x = 0; x < OS_W; x++) cut_mask[y * OS_W + x] = k ? dmg_cut(x, y) : 0;
}
static int zone_key(int c) { return c >= 75 ? 0 : 1 + (75 - c) / 15 + 8 * (c < 50 ? (50 - c) / 17 + 1 : 0) + 64 * (c < 25); }
static void dmg_build(void)
{
    int z, k;
    u32 key = 0;
    for (z = 0; z < 6; z++) key = key * 131 + zone_key(sec_cond[dmg_zone[z].sec]);
    if (key == dmg_key) return;
    dmg_key = key;
    memset(dmg_ov, 0, sizeof dmg_ov);
    dmg_nh = dmg_any = 0;
    for (z = 0; z < 6; z++) {
        int c = sec_cond[dmg_zone[z].sec], nd, nh;
        if (c >= 75) continue;
        dmg_any = 1;
        nd = (75 - c) / 15 + 1;                      /* dents: 1 .. 5 */
        nh = c < 50 ? (50 - c) / 17 + 1 : 0;         /* holes: 1 .. 3, the first one big below 25 % */
        for (k = 0; k < nd + nh; k++) {
            int seed = z * 40 + k, hole = k >= nd, big = hole && k == nd && c < 25, col, row, rx, ry, dx, dy;
            double x = dmg_zone[z].x0 + hashf(seed) * (dmg_zone[z].x1 - dmg_zone[z].x0), h;
            if (dmg_zone[z].tower) h = 2.2 + hashf(seed + 7) * 2.6;
            else { double t = hull_top(x) - 0.35, b = hull_bot(x) + 0.7; h = b + hashf(seed + 7) * (t - b); }
            col = OS_X0 + (int)(x * OS_PX); row = OS_WL - (int)(h * OS_PX);
            if (!hole) {                             /* a dent: darker, ragged-edged blotch with a scratch */
                rx = 4 + (int)(hashf(seed + 3) * 6); ry = 2 + (int)(hashf(seed + 5) * 3);
                for (dy = -ry; dy <= ry; dy++) for (dx = -rx; dx <= rx; dx++) {
                    double e = (dx * dx) / (double)(rx * rx) + (dy * dy) / (double)(ry * ry);
                    if (e <= 1.0 - 0.35 * hashf(seed * 31 + dx * 7 + dy * 13)) dmg_px(col + dx, row + dy, 0x20 | (e < 0.3 ? 4 : 2));
                }
                for (dx = 0; dx < rx + 3; dx++) dmg_px(col - rx / 2 + dx, row - ry + dx / 3, 0x40 | 10);
            } else {                                 /* a torn hole: black core, bright torn steel above, shadow below */
                rx = 2 + (int)(hashf(seed + 3) * 3); ry = 2 + (int)(hashf(seed + 5) * 2);
                if (big) { rx += 5; ry += 2; }
                for (dy = -ry - 2; dy <= ry + 2; dy++) for (dx = -rx - 2; dx <= rx + 2; dx++) {
                    double e = (dx * dx) / (double)(rx * rx) + (dy * dy) / (double)(ry * ry), j = 0.4 * hashf(seed * 17 + dx * 5 + dy * 11);
                    if (e <= 1.0 - j / 2) dmg_px(col + dx, row + dy, 0x80);
                    else if (e <= 2.2 + j) dmg_px(col + dx, row + dy, dy < 0 ? 0x40 | 9 : 0x20 | 5);
                }
                if (dmg_nh < 18) { dmg_hole[dmg_nh].col = col; dmg_hole[dmg_nh].row = row; dmg_hole[dmg_nh].ry = ry; dmg_hole[dmg_nh++].seed = seed; }
            }
        }
    }
}
/* every frame: thin smoke out of the holes above the water, strings of bubbles below it */
static void dmg_effects(int x0, int by, int ys)
{
    int k, n;
    for (k = 0; k < dmg_nh; k++) {
        int seed = dmg_hole[k].seed, sx0 = x0 + dmg_hole[k].col, sy0 = by - OS_WL + dmg_hole[k].row - dmg_hole[k].ry;
        if (sy0 < ys - 2) {
            for (n = 0; n < 14; n++) {
                int a = (frame_cnt + n * 11 + seed * 7) % 60;
                int px = sx0 - a / 2 - (int)(hashf(n + seed) * 4), py = sy0 - a - (int)(hashf(n + 5) * a / 6);
                if (px >= 0 && px < 640 && py >= 0 && py < ys) pset(px, VYR(py), a < 25 ? C_DGREY : C_GREY);
            }
        } else if (sy0 > ys + 4) {
            int rng = sy0 - ys - 2;
            if (rng > 150) rng = 150;
            for (n = 0; n < 7; n++) {
                int a = (frame_cnt * (2 + (seed & 1)) + n * rng / 7 + seed * 13) % rng, px = sx0 + (int)(2.5 * sin(a * 0.15 + n)) + (a >> 4) * ((seed & 2) ? 1 : -1), py = sy0 - a;
                if (px < 1 || px >= 639 || py <= ys + 1 || py >= VIEW_H) continue;
                pset(px, VYR(py), C_FOAM);
                if (a > rng / 2) { pset(px + 1, VYR(py), C_FOAM); pset(px, VYR(py - 1), C_FOAM); }
            }
        }
    }
}

void render_ext(void)
{
    int dep = sub_depth >> 8, off, by, ys, y, x, i, x0, pal_k, cut;
    static const u8 amp_t[4] = {2, 4, 9, 16};
    int amp = amp_t[sea_state & 3];
    double t = frame_cnt / 50.0;
    /* camera */
    off = (int)((u32)sub_depth * OS_PX >> 8) - (OS_KEEL - OS_WL);   /* true scale: our keel exactly at the gauge depth */
    if (off < 0) off = 0;
    if (off < 0) off = 0;
    by = EXT_Y0 + (off > EXT_SINK ? EXT_SINK : off);
    ys = by - off;                               /* surface row (may be above the picture) */
    pal_k = view_tod() * 1000 + dep / 3;
    if (pal_k != ext_key || ext_gen != view_pal_gen) { ext_key = pal_k; ext_gen = view_pal_gen; ext_palette(dep); }
    scroll += (u32)(abs16(sub_spd) >> 2) * (sub_spd < 0 ? -1 : 1) * (time_scale ? 2 : 1);
    /* sky and water, row by row */
    for (y = 0; y < VIEW_H; y++) {
        u8 *p = fb + VYR(y) * SCR_W;
        if (y < ys - amp - 2) {
            int c = C_SKY + N_SKY - 1 - (ys - y) * N_SKY / 200;
            if (c < C_SKY) c = C_SKY;
            memset(p, c, 640);
        } else {
            double m = (y - ys) / (double)OS_PX;
            int wi = (int)(m * N_SEA / DEEP_M);
            if (wi < 0) wi = 0;
            if (wi > N_SEA - 1) wi = N_SEA - 1;
            memset(p, C_SEA + wi, 640);
            if (m > 0 && m < 45 && wi > 1) {     /* light shafts slanting down from the waves */
                int k;
                for (k = 0; k < 7; k++) {
                    int cx = (int)(k * 101 + 40 * sin(t * 0.3 + k) - (scroll >> 9) % 640 + 1280) % 760 - 60 + (int)(m * 2.2);
                    int w = 10 + k % 3 * 6 - (int)(m / 6);
                    if (w > 2) hline(cx - w, cx + w, VYR(y), C_SEA + wi - 1 - (m < 15));
                }
            }
        }
        dirty[VYR(y)] = 1;
    }
    /* the waves: sky above the moving surface line, a bright underside */
    if (ys + amp + 2 > 0 && ys - amp - 2 < VIEW_H) {
        for (x = 0; x < 640; x++) {
            double wx = x + (scroll >> 8) * OS_PX;
            int s = ys + (int)(amp * (0.6 * sin(wx / 37.0 + t * 1.7) + 0.4 * sin(wx / 13.0 - t * 2.3)));
            for (y = ys - amp - 2; y < s; y++) if (y >= 0 && y < VIEW_H) {
                int c = C_SKY + N_SKY - 1 - (ys - y) * N_SKY / 200;
                fb[VYR(y) * SCR_W + x] = c < C_SKY ? C_SKY : c;
            }
            if (s >= 0 && s < VIEW_H) fb[VYR(s) * SCR_W + x] = sea_state >= 2 && ((x * 7 + frame_cnt) & 15) < 5 ? C_FOAM : C_SEA;
            if (s + 1 >= 0 && s + 1 < VIEW_H) fb[VYR(s + 1) * SCR_W + x] = C_SEA + 1;
        }
    }
    /* the seabed, when it is within the picture */
    {
        int fr = row_of(ys, floor_d);
        if (fr - 14 < VIEW_H) {
            for (x = 0; x < 640; x++) {
                double wx = x / (double)OS_PX + scroll / 256.0;
                int b = fr - (int)(5 * sin(wx / 9.0) + 3 * sin(wx / 3.7 + 1) + 2 * hashf((int)(wx * 2)));
                for (y = b < 0 ? 0 : b; y < VIEW_H; y++) {
                    int c = K_UW + 12 + (y - b < 2 ? 3 : y - b < 6 ? 2 : ((int)(wx * 3) + y) % 5 == 0 ? 0 : 1);
                    fb[VYR(y) * SCR_W + x] = c;
                }
            }
        }
    }
    /* drifting particles (marine snow) under water */
    for (i = 0; i < 70; i++) {
        int px = (int)(hashf(i) * 1280 - (scroll >> 7)) % 640, py = (int)(hashf(i + 99) * VIEW_H + t * (2 + i % 3)) % VIEW_H;
        if (px < 0) px += 640;
        if (py > ys + 3 && py < VIEW_H) pset(px, VYR(py), C_SEA + (py - ys) * N_SEA / (DEEP_M * OS_PX) / 2);
    }
    /* surface ships passing over us within 160 m: a dark hull 80 m long, 3 m above the water and
       5 m below (EP 243), along our axis at dist * cos(bearing - our heading); our bow is to the right */
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        int dist = W16(ix, SH_DIST), cx, hl, xa, xb, sgn, wl;
        double rb, rh, lat, fwd, ch;
        if (!ix[SH_TYPE] || ix[SH_TYPE] == T_ESUB || ix[SH_TYPE] == T_ALLYSUB || dist >= 160) continue;   /* (ships.c hull_touch: overlapping hulls are a collision) */
        rb = (u16)(W16(ix, SH_BRG) - sub_head) * (2 * M_PI / 65536);
        fwd = dist * cos(rb); lat = fabs(dist * sin(rb));
        rh = (u8)(ix[SH_HEAD] - (sub_head >> 8)) * (2 * M_PI / 256);
        ch = cos(rh);
        sgn = ch >= 0 ? 1 : -1;                          /* +1: her bow to the right like ours */
        hl = (int)((40 * fabs(ch) + 6 * fabs(sin(rh))) * OS_PX);   /* seen at an angle she looks shorter */
        if (ix[SH_TYPE] == T_SCHOONER) hl = (int)((15 * fabs(ch) + 3 * fabs(sin(rh))) * OS_PX);   /* 30 m */
        if (ix[SH_STATE] == ST_SINK && ix[SH_SINK] > 60) continue;
        if (sub_depth < 4045 && !hull_hits(ix)) continue;   /* shallower than 15.8 m the picture can not show her
                                                           beside us: only the one that is hitting us (EP 245) */
        cx = 320 + (int)(fwd * OS_PX);
        xa = cx - hl; xb = cx + hl;
        if (xb < 0 || xa >= 640) continue;
        ps_ys = ys; ps_xa = xa; ps_len = xb - xa; ps_sgn = sgn; ps_e = fabs(ch);
        if (ix[SH_TYPE] == T_SCHOONER) { ps_full = 30; passing_schooner(ix, ys, lat > 90); ps_full = 80; continue; }   /* no screw, no wash */
        passing_ship(ix, ys, lat > 90);
        wl = 1;
        if (wl && ix[SH_SPD + 1]) {                      /* her screw wash, behind the stern */
            int sx = sgn > 0 ? xa : xb, sy = ys + 4 * OS_PX, n;
            for (n = 0; n < 30; n++) {
                int a = (frame_cnt * 3 + n * 31) % 70, px = sx - sgn * (a + (int)(hashf(n + i * 50) * 10)), py = sy + (int)((hashf(n + 3) - 0.5) * (4 + a / 3)) - a / 5;
                if (py <= ys) py = ys + 1;
                if (px >= 0 && px < 640 && py < VIEW_H) pset(px, VYR(py), C_FOAM);
            }
        }
    }
    /* the boat */
    cut = sec_cond[0] < 25 || sec_cond[1] < 25 || sec_cond[4] < 25;
    if (cut) cut_prepare();
    dmg_build();
    x0 = 320 - (OS_X0 + (int)(29 * OS_PX));
    for (y = 0; y < OS_H; y++) {
        int sy = by - OS_WL + y, base;
        const u8 *r = os_px + y * OS_W;
        u8 *p;
        if (sy < 0 || sy >= VIEW_H) continue;
        base = sy > ys ? K_UW - 1 : C_HULL - 1;
        p = fb + VYR(sy) * SCR_W + x0;
        for (x = 0; x < OS_W; x++) {
            u8 v = r[x];
            if (!v) continue;
            if (cut && cut_mask[y * OS_W + x]) continue;
            if (dmg_any && dmg_ov[y * OS_W + x]) {
                int o = dmg_ov[y * OS_W + x];
                if (o & 0x80) { p[x] = C_BLACK; continue; }
                if (o & 0x40) { p[x] = base + 1 + (o & 15); continue; }
                v = v > (o & 15) ? v - (o & 15) : 1;
            }
            p[x] = v == 13 ? C_BLACK : base + v;
        }
    }
    dmg_effects(x0, by, ys);
    {   /* screws: two blades turning with the telegraph */
        int sx = x0 + OS_X0 - (int)(0.4 * OS_PX), sy = by + (int)(2.1 * OS_PX), ph = (frame_cnt * (telegraph > 1 ? telegraph - 1 : 1)) & 3;
        int h = ph == 0 ? 12 : ph == 2 ? 4 : 8, c = sy > ys ? K_UW + 2 : C_HULL + 2;
        if (telegraph == 1) h = 10;
        if (sec_cond[4] < 50) h = h * 2 / 3 + (int)(hashf(frame_cnt >> 2) * 3);   /* a bent blade: shorter, wobbling */
        rectfill(sx - 1, VYR(sy - h / 2), 3, h, c);
        rectfill(sx - 2, VYR(sy - 1), 5, 3, c + 1);
    }
    if (peri_up) {   /* the raised periscope: above the standards */
        int px = x0 + OS_X0 + 32 * OS_PX, top = by - OS_WL + (int)((7.6 - 7.0) * OS_PX) - (int)(5.6 * OS_PX);
        for (y = top; y < by - 7 * OS_PX + 2; y++) if (y >= 0 && y < VIEW_H) {
            u8 c = y > ys ? K_UW + 7 : C_HULL + 8;
            fb[VYR(y) * SCR_W + px] = c; fb[VYR(y) * SCR_W + px + 1] = c - 3;
        }
        if (top >= 0 && top < VIEW_H) rectfill(px - 1, VYR(top), 4, 3, top > ys ? K_UW + 5 : C_HULL + 6);
    }
    if (gd_mt && dep < 6) {   /* the Lewis on the bridge */
        int lx = x0 + OS_X0 + 33 * OS_PX, ly = by - (int)(6.4 * OS_PX);
        rectfill(lx, VYR(ly), 2, 7, C_BLACK);
        line(lx - 4, VYR(ly), lx + 14, VYR(ly - 3), C_BLACK);
        rectfill(lx - 5, VYR(ly - 3), 6, 2, C_BLACK);
    }
    /* screw wash: bubbles behind the stern, more with each telegraph step */
    if (telegraph != 1) {
        int n = telegraph == 0 ? 14 : (telegraph - 1) * 22, sx = x0 + OS_X0, sy = by + 2 * OS_PX;
        for (i = 0; i < n; i++) {
            int a = (frame_cnt * 3 + i * 37) % 90, px = sx - a - (int)(hashf(i) * 12), py = sy + (int)((hashf(i + 7) - 0.5) * (6 + a / 3)) - a / 6;
            if (sy > ys) { if (py <= ys) py = ys + 1; }
            else py = ys;
            if (py >= 0 && py < VIEW_H) pset(px, VYR(py), (i & 3) ? C_FOAM : C_SPLASH);
        }
    }
    /* surfaced and under way: bow wave and foam along the hull */
    if (dep < 6 && abs16(sub_spd) > 0x100) {
        int bx = x0 + OS_X0 + 59 * OS_PX, k = abs16(sub_spd) >> 8;
        for (i = 0; i < 40 + k * 8; i++) {
            int px = bx - (int)(hashf(i) * (60 + k * 30)), py = ys - (int)(hashf(i + 3) * (2 + k / 2)) + ((i + frame_cnt) & 1);
            if (py >= 0 && py < VIEW_H) pset(px, VYR(py), i & 1 ? C_FOAM : C_SPLASH);
        }
    }
    /* blowing the tanks: air bursting up from the saddle tanks */
    if (blow_now && dep >= 3) {
        for (i = 0; i < 60; i++) {
            int a = (frame_cnt * 4 + i * 29) % 120, px = x0 + OS_X0 + (int)(hashf(i) * 50 * OS_PX), py = by - a - (int)(hashf(i + 5) * 10);
            if (py > ys && py < VIEW_H) rectfill(px + (int)(3 * sin(a / 9.0 + i)), VYR(py), 2 + (i & 1), 2, C_FOAM);
        }
    }
    /* oil and wreckage released (key 5): a dark cloud rising to the surface */
    if (oil_t) {
        int top = by - 26 - (10 - oil_t) * 18;
        for (i = 0; i < 50; i++) {
            int px = x0 + OS_X0 + 20 * OS_PX + (int)(hashf(i) * 140) - 70, py = top + (int)(hashf(i + 11) * 60);
            if (py < ys + 1) py = ys + 1;
            if (py >= 0 && py < VIEW_H) rectfill(px, VYR(py), 3 + (i % 3), 2, i % 4 ? C_BLACK : C_DGREY);
        }
    }
    /* enemy torpedoes running over us: body and bubble wake (+1 = metres along our hull) */
    for (i = 0; i < MAX_TORP; i++) {
        u8 *tp = torps[i];
        int tx, ty;
        if (!tp[0] || !(tp[11] & 0x40)) continue;
        ty = row_of(ys, 4);
        tx = x0 + OS_X0 + (29 + (s8)tp[1]) * OS_PX;
        if (ty < 3 || ty >= VIEW_H - 3) continue;
        rectfill(tx - 21, VYR(ty), 42, 4, C_BLACK);
        rectfill(tx - 19, VYR(ty), 38, 1, C_DGREY);
        for (x = 0; x < 120; x += 3) pset(tx + 22 + x + (frame_cnt & 3), VYR(ty - 2 - ((x * 7) & 3)), C_FOAM);
    }
    {   /* depth scale on the right edge: a tick every metre, numbers every 5 m (true scale, 6 px/m) */
        int m;
        for (m = 1; m <= 120; m++) {
            int yy = ys + m * OS_PX;
            if (yy < 0) continue;
            if (yy >= VIEW_H - 4) break;
            hline(m % 5 ? 634 : 626, 639, VYR(yy), C_WHITE);
            if (!(m % 5) && yy > 40) {
                char t[12];
                sprintf(t, "%d", m);
                text_sh(622 - text_w(t, 1), VYR(yy - 4), t, C_WHITE, C_BLACK, 1);
            }
        }
    }
    {
        char s[40];
        sprintf(s, "%s %3d M", S(s_vext), dep);
        text_sh(64, VYR(28), s, C_WHITE, C_BLACK, 2);
    }
}
