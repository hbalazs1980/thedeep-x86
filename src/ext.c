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

void render_ext(void)
{
    int dep = sub_depth >> 8, off, by, ys, y, x, i, x0, pal_k;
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
        int dist = W16(ix, SH_DIST), cx, hl, xa, xb, yt, yb, sgn, wl;
        double rb, rh, lat, fwd, ch;
        if (!ix[SH_TYPE] || ix[SH_TYPE] == T_ESUB || ix[SH_TYPE] == T_ALLYSUB || dist >= 160) continue;   /* (ships.c hull_touch: overlapping hulls are a collision) */
        rb = (u16)(W16(ix, SH_BRG) - sub_head) * (2 * M_PI / 65536);
        fwd = dist * cos(rb); lat = fabs(dist * sin(rb));
        rh = (u8)(ix[SH_HEAD] - (sub_head >> 8)) * (2 * M_PI / 256);
        ch = cos(rh);
        sgn = ch >= 0 ? 1 : -1;                          /* +1: her bow to the right like ours */
        hl = (int)((40 * fabs(ch) + 6 * fabs(sin(rh))) * OS_PX);   /* seen at an angle she looks shorter */
        if (ix[SH_STATE] == ST_SINK && ix[SH_SINK] > 60) continue;
        if (sub_depth < 4045 && !hull_hits(ix)) continue;   /* shallower than 15.8 m the picture can not show her
                                                           beside us: only the one that is hitting us (EP 245) */
        cx = 320 + (int)(fwd * OS_PX);
        xa = cx - hl; xb = cx + hl;
        if (xb < 0 || xa >= 640) continue;
        yt = ys - 3 * OS_PX; yb = ys + 5 * OS_PX;
        wl = 0;
        for (x = xa < 0 ? 0 : xa; x <= xb && x < 640; x++) {
            double u = (double)(x - xa) / (2 * hl + 1);  /* 0 stern .. 1 bow when sgn > 0 */
            double v = sgn > 0 ? u : 1 - u, e = fabs(ch);
            int y1, y2, top;
            /* sheer rising to the bow, raked stem, cut-up stern; end-on she is all midship */
            y1 = yt - (v > 0.8 ? (int)((v - 0.8) * 5 * OS_PX * e) : 0);
            y2 = yb;
            if (v > 0.86) y2 = yb - (int)((v - 0.86) / 0.14 * (yb - ys + OS_PX) * e);
            else if (v < 0.07) y2 = yb - (int)((0.07 - v) / 0.07 * 3 * OS_PX * e);
            if (v > 0.015 && v < 0.035 && e > 0.3) y2 = yb;          /* the rudder */
            top = y1;
            if (y1 < 0) y1 = 0;
            for (y = y1; y <= y2 && y < VIEW_H; y++) {
                int c;
                if (y < ys) {                            /* above the water: dark steel, a light sheer strake */
                    c = y - top < 2 ? C_HULL + 6 : y > ys - 3 ? C_BLACK : C_HULL + 2;
                    if (lat > 100) c = C_HULL + 4;
                } else {
                    double r = (double)(y - ys) / (yb - ys + 1);
                    int lv = (int)(7 - 6 * r) - (int)(lat / 28);
                    if (y >= y2 - 1) lv += 2;           /* light catching the bilge */
                    if (y < ys + 2) lv = 0;              /* boot-topping at the waterline */
                    if (lat > 120) {                     /* far: only a shade in the water */
                        double m = (y - ys) / (double)OS_PX;
                        int wi = (int)(m * N_SEA / DEEP_M) + 3;
                        c = C_SEA + (wi > N_SEA - 1 ? N_SEA - 1 : wi);
                    } else c = K_UW + (lv < 0 ? 0 : lv > 11 ? 11 : lv);
                }
                fb[VYR(y) * SCR_W + x] = c;
            }
            wl++;
        }
        {   /* her screw, turning */
            int sx = (sgn > 0 ? xa : xb) + sgn * (int)(0.06 * 2 * hl), sy = ys + (int)(3.6 * OS_PX), h = (frame_cnt & 2) ? 14 : 6;
            if (sx >= 2 && sx < 638 && fabs(ch) > 0.3) { rectfill(sx - 1, VYR(sy - h / 2), 3, h, K_UW + 1); rectfill(sx - 3, VYR(sy - 1), 7, 3, K_UW + 2); }
        }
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
            p[x] = v == 13 ? C_BLACK : base + v;
        }
    }
    {   /* screws: two blades turning with the telegraph */
        int sx = x0 + OS_X0 - (int)(0.4 * OS_PX), sy = by + (int)(2.1 * OS_PX), ph = (frame_cnt * (telegraph > 1 ? telegraph - 1 : 1)) & 3;
        int h = ph == 0 ? 12 : ph == 2 ? 4 : 8, c = sy > ys ? K_UW + 2 : C_HULL + 2;
        if (telegraph == 1) h = 10;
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
                char t[8];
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
