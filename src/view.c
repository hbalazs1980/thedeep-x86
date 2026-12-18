/* THE DEEP x86 - upper view: periscope / bridge / binoculars, hydrophone
 * (port of view.asm, the shape/hydrophone parts of view2.asm and the sky of land.asm,
 *  redrawn for 640x224 with 256-colour gradients) */
#include <string.h>
#include <math.h>
#include "game.h"
#include "gen/tod.h"
#include "gen/sprites.h"

enum { VS_PERI, VS_RECT, VS_BINO };
static short peri_m[VIEW_H];      /* periscope ellipse: left margin per row */
static short bino_m[VIEW_H];      /* binocular: half width of each eyepiece per row */
static u16 cld_drift;
static u8 cld_last;
u8 hp_rows;                        /* unused (the EP needed band palettes for the red crosses) */

#define VX(x) (x)
#define VYR(y) (VIEW_Y + (y))

/* ---------------------------------------------------------------- palette */
static double dmin(double a, double b) { return a < b ? a : b; }
static double dmax(double a, double b) { return a > b ? a : b; }
static void lerp3(u8 *o, const u8 *a, const u8 *b, double t)
{
    int i;
    for (i = 0; i < 3; i++) o[i] = (u8)(a[i] + (b[i] - a[i]) * t + 0.5);
}
static int cur_tod = -1;
static u8 tod_rgb[7][3];

static void set_tod_palette(int idx)
{
    int i;
    u8 c[3];
    const u8 (*k)[3] = tod_tab[idx];
    memcpy(tod_rgb, k, sizeof tod_rgb);
    for (i = 0; i < N_SKY; i++) {
        lerp3(c, k[0], k[1], pow(i / (double)(N_SKY - 1), 1.6));
        pal_set(C_SKY + i, c[0], c[1], c[2]);
    }
    for (i = 0; i < N_SEA; i++) {
        lerp3(c, k[2], k[3], pow(i / (double)(N_SEA - 1), 0.7));
        pal_set(C_SEA + i, c[0], c[1], c[2]);
    }
    /* ship hull and superstructure shades: the EP colours 1 and 2, light from above */
    for (i = 0; i < 6; i++) {
        double f = 1.25 - i * 0.12;
        pal_set(C_HULL + i, (u8)dmin(255, k[4][0] * f + 6), (u8)dmin(255, k[4][1] * f + 6), (u8)dmin(255, k[4][2] * f + 8));
        f = 1.15 - i * 0.09;
        pal_set(C_SUPER + i, (u8)dmin(255, k[5][0] * f), (u8)dmin(255, k[5][1] * f), (u8)dmin(255, k[5][2] * f));
    }
    pal_set(C_SLIGHT, k[6][0], k[6][1], k[6][2]);
    {   /* hospital ship: white hull, lit at night, green band, red crosses */
        int night = idx < 10 || idx >= 41 || idx == 49 || idx == 51;
        pal_set(C_SWHITE, night ? 235 : (k[5][0] + 255) / 2, night ? 235 : (k[5][1] + 255) / 2, night ? 225 : (k[5][2] + 255) / 2);
        pal_set(C_SGREEN, 30, night ? 120 : 100, 40);
        pal_set(C_SCROSS, 220, 20, 20);
    }
    /* land: hazy far -> darker near, tinted by the horizon */
    for (i = 0; i < 8; i++) {
        double t = i / 7.0;
        u8 far[3], near[3];
        far[0] = (k[1][0] * 2 + k[5][0]) / 3; far[1] = (k[1][1] * 2 + k[5][1]) / 3; far[2] = (k[1][2] * 2 + k[5][2]) / 3;
        {   /* sunlit Mediterranean hills (limestone, scrub), dimmed with the daylight */
            double lt = (k[5][0] + k[5][1] + k[5][2]) / 420.0;
            if (lt > 1.2) lt = 1.2;
            if (lt < 0.08) lt = 0.08;
            near[0] = (u8)dmin(255, 150 * lt); near[1] = (u8)dmin(255, 132 * lt); near[2] = (u8)dmin(255, 82 * lt);
        }
        lerp3(c, far, near, pow(t, 0.8));
        pal_set(C_LAND + i, c[0], c[1], c[2]);
        {   /* shadow side: darker and bluer by the sky light */
            double f = 0.62 + 0.3 * (1 - t);
            pal_set(C_LAND + 8 + i, c[0] * f, c[1] * f, dmin(255, c[2] * f + 10 * t));
        }
    }
    /* clouds: white body, grey underside; golden at dawn/dusk, dark in a gale */
    {
        u8 w[3], g[3];
        if (idx == 52 || sea_state == 3 || fog >= 2) {
            w[0] = w[1] = 110; w[2] = 120; g[0] = g[1] = 80; g[2] = 90;
        } else {
            w[0] = 255; w[1] = 255; w[2] = 255;
            g[0] = (k[1][0] + 200) / 2; g[1] = (k[1][1] + 200) / 2; g[2] = (k[1][2] + 220) / 2;
            if ((idx >= 10 && idx <= 14) || (idx >= 35 && idx <= 40)) { w[1] = 230; w[2] = 190; }
        }
        for (i = 0; i < 8; i++) { lerp3(c, w, g, i / 7.0); pal_set(C_CLOUD + i, c[0], c[1], c[2]); }
    }
    pal_set(C_SUN, 255, 250, 210);
    pal_set(C_MOON, 235, 235, 210);
    pal_set(C_STAR, 220, 220, 240);
    { u8 f[3]; lerp3(f, k[2], (const u8 *)"\xff\xff\xff", 0.75); pal_set(C_FOAM, f[0], f[1], f[2]); }
    pal_set(C_SPLASH, 230, 240, 250);
}

static void set_uw_palette(int lvl)
{
    int i;
    /* hydrophone CRT: green phosphor, dimmer deeper (the EP pal_uw idea) */
    double b = 1.0 - lvl * 0.03;
    for (i = 0; i < 16; i++) {
        double t = i / 15.0;
        pal_set(C_HYD + i, (u8)(10 + 70 * t * t * b), (u8)((30 + 210 * t) * b), (u8)(15 + 60 * t * t * b));
    }
}

void view_palette(void)
{
    if (flash_t) {
        int i;
        if (--flash_t == 0) { need_pal = 1; }
        else {
            u8 r = palette[flash_col * 3], g = palette[flash_col * 3 + 1], b = palette[flash_col * 3 + 2];
            if (flash_t & 1) r = g = b = 255;
            for (i = C_SKY; i < C_HYD + 16; i++) {
                u8 *p = palette + i * 3;
                p[0] = (p[0] + r) / 2; p[1] = (p[1] + g) / 2; p[2] = (p[2] + b) / 2;
            }
            pal_apply();
            cur_tod = -1;
            return;
        }
    }
    if (view_mode == 0) {
        int t = view_tod();
        if (need_pal || t != cur_tod) { set_tod_palette(t); cur_tod = t; need_pal = 0; pal_apply(); }
    } else {
        int l = (sub_depth >> 8) >> 4;
        if (need_pal || l != uw_level) { set_uw_palette(l); uw_level = l; need_pal = 0; cur_tod = -1; pal_apply(); }
    }
}

/* ---------------------------------------------------------------- shapes */
static void shapes_init(void)
{
    static int done;
    int y;
    if (done) return;
    done = 1;
    for (y = 0; y < VIEW_H; y++) {
        double dy = (y + 0.5 - VIEW_H / 2.0) / (VIEW_H / 2.0 + 2);
        double w = sqrt(dmax(0, 1 - dy * dy));
        peri_m[y] = (short)(320 - 300 * pow(w, 0.6));
        dy = (y + 0.5 - VIEW_H / 2.0) / (VIEW_H / 2.0 - 4);
        bino_m[y] = (short)(150 * sqrt(dmax(0, 1 - dy * dy)));
    }
}

static void view_shape_check(void)
{
    int b = VS_RECT;
    if (!ext_view) {
        b = VS_PERI;
        if (view_mode == 0) {
            if ((sub_depth >> 8) >= 6) bino = 0;
            else b = bino ? VS_BINO : VS_RECT;
        }
    }
    if (cur_shape != b) { cur_shape = b; force_full = 2; need_pal = 1; }
}

/* steel housing around the eyepiece */
static void housing(void)
{
    int y;
    for (y = 0; y < VIEW_H; y++) {
        int yy = VYR(y), m;
        int shade = C_STEEL + 1 + (y * 3 / VIEW_H);
        if (cur_shape == VS_PERI) {
            m = peri_m[y];
            if (m > 0) { hline(0, m - 1, yy, shade); hline(640 - m, 639, yy, shade); }
            if (m > 2) { pset(m - 1, yy, C_STEEL + 6); pset(m - 2, yy, C_STEEL + 4); pset(640 - m, yy, C_STEEL); pset(641 - m, yy, C_STEEL + 2); }
        } else if (cur_shape == VS_BINO) {
            int hw = bino_m[y];
            int c1 = 165, c2 = 475;
            if (hw <= 0) { hline(0, 639, yy, shade); continue; }
            hline(0, c1 - hw - 1, yy, shade);
            if (c1 + hw < c2 - hw) hline(c1 + hw + 1, c2 - hw - 1, yy, shade);
            hline(c2 + hw + 1, 639, yy, shade);
            pset(c1 - hw - 1, yy, C_STEEL + 6); pset(c2 + hw + 1, yy, C_STEEL);
        }
    }
}

/* ---------------------------------------------------------------- sky */
static int bshift(void) { return zoom ? 2 : 4; }   /* 640 px: X1 = rel >> 4, X4 = rel >> 2 */
static int brg_x(u16 brg)
{
    s16 rel = (s16)(brg - view_brg);
    return 320 + (rel >> bshift());
}

static const u8 L_cld_cnt[16] = {0,4,8,12, 4,8,12,16, 10,13,16,16, 16,16,16,16};
static int cld_count(void)
{
    if (fog >= 2) return 16;
    return L_cld_cnt[sea_state * 4 + ((mis_rec[9] + mis_rec[10] + mis_no) & 3)];
}

/* soft cloud: the EP outline (rows of x0..x1) filled with overlapping puffs, lit from above */
#define CB_W 1024
#define CB_H 200
static u8 cbuf[CB_W * CB_H];
static void sky_shape(const u8 *shp, int xc, int ybase, int body, int under, int zm)
{
    int rows = 0, i, x, y, sx = 2 * zm, rh = 2 * zm, xmin = 999, xmax = -999, h, ox, oy;
    const u8 *p = shp + 1;
    u32 seed = shp[0] * 77 + xc;
    (void)under;
    for (i = 0; p[i * 2] != 0x80; i++) {
        rows++;
        if ((s8)p[i * 2] < xmin) xmin = (s8)p[i * 2];
        if ((s8)p[i * 2 + 1] > xmax) xmax = (s8)p[i * 2 + 1];
    }
    if (!rows) return;
    {
        int R0 = rh * 2 + zm;
        int w = (xmax - xmin) * sx + 4 * R0 + 2;
        h = rows * rh + 3 * R0;
        if (w > CB_W) w = CB_W;
        if (h > CB_H) h = CB_H;
        ox = xc + xmin * sx - 2 * R0;   /* buffer origin on screen */
        oy = ybase - h + 1;
        memset(cbuf, 0, CB_W * h);
        for (i = 0; i < rows; i++) {
            int x0 = (s8)p[i * 2] * sx, x1 = (s8)p[i * 2 + 1] * sx, cy = h - 1 - i * rh - rh / 2;
            int step = R0 + zm, px;
            for (px = x0; px <= x1; px += step) {
                int R, cx, yy, xx;
                seed = seed * 1103515245u + 12345;
                R = R0 + (int)((seed >> 16) % (unsigned)(R0 / 2 + 1));
                if (i == 0) R = R0 / 2 + 1;
                cx = px - xmin * sx + 2 * R0 + (int)((seed >> 24) % 3) - 1;
                for (yy = -R; yy <= R; yy++) {
                    int yb = cy + yy, hw;
                    if (yb < 0 || yb >= h) continue;
                    hw = (int)sqrt((double)(R * R - yy * yy));
                    for (xx = cx - hw; xx <= cx + hw; xx++)
                        if (xx >= 0 && xx < w) cbuf[yb * CB_W + xx] = 1;
                }
            }
        }
        /* shade: distance below the top of each column; flat darker base */
        for (x = 0; x < w; x++) {
            int sxp = ox + x, t0 = -1;
            if (sxp < clip_x0 || sxp >= clip_x1) continue;
            for (y = 0; y < h; y++) {
                int c, d, yy = oy + y;
                if (!cbuf[y * CB_W + x]) { t0 = -1; continue; }
                if (t0 < 0) t0 = y;
                if (yy < 8 || VYR(yy) < clip_y0 || VYR(yy) >= clip_y1) continue;
                d = (y - t0) * 10 / (rh * 3 + 1) + (h - 1 - y < rh ? 2 : 0);
                if (x + 1 < w && !cbuf[y * CB_W + x + 1]) d += 1;   /* shadow side */
                c = body + (d > 7 ? 7 : d);
                fb[VYR(yy) * SCR_W + sxp] = c;
                dirty[VYR(yy)] = 1;
            }
        }
    }
}

static void draw_clouds(void)
{
    int n, i, zm = zoom ? 4 : 1;
    int body = C_CLOUD, under = C_CLOUD + 6;
    if (clk_min != cld_last) { cld_last = clk_min; }
    cld_drift = (u16)(clk_hour * 60 + clk_min) * 2 * 60 / 60 + clk_sec / 30;
    cld_drift <<= 8;
    n = cld_count();
    for (i = 0; i < n && i < EQ_CLD_N; i++) {
        const u8 *e = L_cld_tab + i * 4;
        u16 brg = (e[0] << 8) + cld_drift / 64;
        int y = e[1] * 2;             /* EP row (base) -> our row */
        int x = brg_x(brg);
        const u8 *shp = inc_clouds + (e[2] | (e[3] << 8));
        if (zm > 1) {
            y = HORIZON - (HORIZON - y) * 4;
            if (y < 40) continue;
        }
        if (y > HORIZON - 4) y = HORIZON - 4 - (y - (HORIZON - 4)) / 4;
        if (x < -200 * zm || x > 840 + 200 * zm) continue;
        sky_shape(shp, x, y, body, under, zm);
    }
}

static int sky_min(void) { return clk_hour * 60 + clk_min; }

static int sun_x = -999, sun_glit;
static void draw_body(int f, int az0, int span, int col, int r, int phase)
{
    u16 az = (u16)((az0 << 8) + f * span);
    int x = brg_x(az), h = (int)(sin_a(f >> 1) * 51 / 127) * 2;
    int y = HORIZON - 4 - h - r, zm = zoom ? 4 : 1;
    if (zm > 1) { y = HORIZON - (HORIZON - y) * 4; r *= 2; }
    if (y < 10 || x < -40 || x > 680) return;
    if (col == C_SUN) { sun_x = x; sun_glit = y > HORIZON - 70; }
    disc(x, VYR(y), r, col);
    if (phase) {   /* moon phase: sky coloured disc shifted left */
        int sh = phase * r / 4;
        int sy, skyc = C_SKY + (y * N_SKY) / HORIZON;
        if (skyc >= C_SKY + N_SKY) skyc = C_SKY + N_SKY - 1;
        for (sy = -r; sy <= r; sy++) {
            int w = (int)sqrt((double)(r * r - sy * sy));
            hline(x - sh - w, x - sh + w, VYR(y + sy), skyc);
        }
    }
}

static void draw_sky_objs(void)
{
    sun_glit = 0;
    if (title_mode == 1 || !sky_on || fog == 1) return;
    if (is_night()) {
        int n = cld_count(), t;
        if (n < 8) {
            int i;
            for (i = 0; i < EQ_N_STARS; i++) {
                const u8 *s = L_stars + i * 2;
                int x = brg_x(s[0] << 8), y = s[1] * 2;
                if (y >= HORIZON - 6) continue;
                if (zoom) { y = HORIZON - (HORIZON - y) * 4; if (y < 8) continue; }
                pset(x, VYR(y), C_STAR);
                if (i & 1) pset(x + 1, VYR(y), C_STAR);
            }
        }
        if (n < 12) {
            t = sky_min() - 1080;
            if (t < 0) t += 1440;
            if (t < 720) {
                static const int cut[4] = {0, 3, 5, 7};
                draw_body(t * 91 / 256, 80, 96, C_MOON, 9, cut[(mis_no + clk_day) & 3] ? cut[(mis_no + clk_day) & 3] - 2 : 0);
            }
        }
        return;
    }
    if (sea_state != 3 && fog < 2) {
        int t = sky_min() - 360;
        if (t >= 0 && t < 780) draw_body(t * 84 / 256, 72, 112, C_SUN, 10, 0);
    }
    draw_clouds();
}

/* ---------------------------------------------------------------- land */
static void draw_land(void)
{
    int i;
    if ((sub_depth >> 8) >= 15) return;
    for (i = 0; i < EQ_LAND_NF; i++) {
        const u8 *f = L_land_feat + i * 9;
        u16 fx = W16(f, 0), fy = W16(f, 2), kw = W16(f, 4), kh = W16(f, 6);
        int shape = f[8];
        s16 dx = dsub(fx, sub_x), dy = dsub(fy, sub_y);
        u32 dist = approx_dist(dx, dy), vis = (u32)cur_vis * 4;
        u16 brg = atan2_16(dx, dy);
        int w, h, xc, zm = zoom ? 4 : 1, c;
        double hw;
        if (dist > vis) continue;
        dist >>= 6;
        if (dist < 4) dist = 4;
        w = kw / dist; if (w > 170) w = 170;
        h = kh / dist * zm; if (h > HORIZON / 2 - 4) h = HORIZON / 2 - 4;
        if (h < 1) h = 1;
        h *= 2;                       /* 2x vertical */
        xc = brg_x(brg);
        if (abs(xc - 320) > (w * zm * 2) + 340) continue;
        hw = w * 2.0 * zm;
        c = dist < 40 ? 7 : dist < 80 ? 5 : dist < 160 ? 3 : 1;
        if (is_night()) c = 7;
        {   /* ridge line: the EP outline (flat top fraction 1 - shape/256) with a rugged
               profile in feature coordinates, lit from the left */
            int x0 = (int)(xc - hw * 1.08) , x1 = (int)(xc + hw * 1.08), xx;
            double top = 1.0 - shape / 256.0;
            if (x0 < clip_x0) x0 = clip_x0;
            if (x1 > clip_x1 - 1) x1 = clip_x1 - 1;
            for (xx = x0; xx <= x1; xx++) {
                double u = (xx - xc) / hw, e, n, au = fabs(u);
                int ht, yy, col;
                if (au >= 1.08) continue;
                e = au <= top ? 1.0 : 1.0 - (au - top) / (1.0 - top + 1e-6);
                if (e < 0) e = 0;
                e = e * e * (3 - 2 * e);                       /* rounded shoulders */
                n = 0.10 * sin(u * 7.1 + i * 1.7) + 0.06 * sin(u * 17.3 + i * 4.1) + 0.035 * sin(u * 41.0 + i)
                  + 0.02 * sin(u * 97.0 + i * 2.3);
                ht = (int)(h * (e * (0.86 + n) + (au < 1.0 ? 0.04 * (1 - au) : 0)));
                if (ht < 1) continue;
                if (ht > HORIZON - 4) ht = HORIZON - 4;
                {
                    /* slope of the smooth profile: faces lit from the left (west-ish light) */
                    double u2 = u + 0.02, au2 = fabs(u2), e2 = au2 <= top ? 1.0 : 1.0 - (au2 - top) / (1.0 - top + 1e-6), sl;
                    if (e2 < 0) e2 = 0;
                    e2 = e2 * e2 * (3 - 2 * e2);
                    sl = (e2 * (0.86 + 0.10 * sin(u2 * 7.1 + i * 1.7) + 0.06 * sin(u2 * 17.3 + i * 4.1))
                        - e * (0.86 + 0.10 * sin(u * 7.1 + i * 1.7) + 0.06 * sin(u * 17.3 + i * 4.1)));
                    for (yy = 0; yy < ht; yy++) {
                        int lit = sl >= -0.004;
                        double sc = sin(u * 23.0 + yy * 0.21 + i) + sin(u * 9.0 - yy * 0.13 + i * 2);
                        col = C_LAND + c + (lit ? 0 : 8);
                        if (sc > 1.3 && c > 1) col -= 1;                         /* scrub / terraces */
                        if (yy >= ht - 1 && lit && c < 7) col = C_LAND + c + 1;  /* sunlit crest */
                        if (yy < 1 + zm / 2) col = C_LAND + 8 + (c > 1 ? c - 1 : 0);  /* shore shadow */
                        pset(xx, VYR(HORIZON - 1 - yy), col);
                    }
                }
            }
        }
    }
}

/* ---------------------------------------------------------------- ships */
static void render_ship(u8 *ix)
{
    u32 dist = W16(ix, SH_DIST), k;
    int h, xc, mir, lf, L, left, wl, off, y0, spr, j;
    s8 asp;
    if (dist < 120) dist = 120;
    k = (u32)TY(ix, TY_SIZE) * 812 * (zoom ? 4 : 1);
    h = k / dist;
    if (h > 90) h = 90;
    if (h < 1) h = 1;
    h *= 2;
    xc = brg_x(W16(ix, SH_BRG));
    asp = sin_a(ix[SH_HEAD] - ix[SH_BRG + 1]);
    mir = asp > 0;
    lf = asp < 0 ? -asp : asp;
    if (lf < 36) lf = 36;
    spr = ix[SH_TYPE] - 1;
    if (ix[SH_TYPE] == T_CRUISER && mis_no >= 24) spr = 9;
    if (spr < 0 || spr >= SPR_N) return;
    {   /* square sprite pixels: content spr_w x spr_h of a 128-row box that is h high */
        int ch = h * 3 * spr_h[spr] / (2 * SPR_H);
        L = h * 3 * spr_w[spr] * lf / (2 * SPR_H * 127);
        if (L < 4) L = 4;
        left = xc - L / 2;
        wl = HORIZON + 2 + h / 8;
        if (wl > VIEW_H) wl = VIEW_H;
        off = ix[SH_SINK] * ch >> 8;
        if (ch < 4) { hline(left, left + L, VYR(wl - 1), C_HULL + 1); return; }
        y0 = wl - ch + off;
        {   /* the sea moves the ship: it pitches and sinks into the swell (never lifts clear) */
            static const double sa[4] = {0.0, 0.03, 0.07, 0.13};
            int idx = (int)(ix - ships[0]) / SH_SIZE;
            double t = frame_cnt / 50.0, ph = idx * 1.7;
            double pitch = sa[sea_state & 3] * 0.35 * sin(0.9 * t + ph) * ch / (L + 1);
            double bob = sa[sea_state & 3] * ch * (0.6 + 0.4 * sin(1.3 * t + ph * 1.3)) + fabs(pitch) * L / 2;
            if (mir) pitch = -pitch;
            for (j = 0; j < ch; j++) {
                int yy = y0 + j, sy, i, x0 = left < 0 ? -left : 0, x1 = left + L > 640 ? 640 - left : L;
                const u8 *row;
                sy = SPR_H - spr_h[spr] + j * spr_h[spr] / ch;
                row = spr_data[spr] + sy * SPR_W;
                for (i = x0; i < x1; i++) {
                    int sx = i * spr_w[spr] / L, c, ty = yy + (int)(bob + pitch * (i - L / 2));
                    if (ty >= wl || ty < 0) continue;
                    if (mir) sx = spr_w[spr] - 1 - sx;
                    c = row[sx];
                    if (c) pset(left + i, VYR(ty), c);
                }
            }
        }
    }
    /* bow wave and wake on the waterline */
    if (h >= 10 && S16(ix, SH_SPD) > 0x200 && ix[SH_STATE] != ST_SINK) {
        int wx = mir ? left + L : left;
        hline(wx - 3, wx + 3, VYR(wl - 1), C_FOAM);
    }
    if (ix[SH_FLASH]) {     /* gun flash / torpedo water column */
        int fx = ix[SH_TYPE] >= T_DESTROYER ? (mir ? left + L * 3 / 4 : left + L / 4) : xc;
        int fh = ix[SH_FLASH] >= 20 ? h : h / 3 + 2;
        rectfill(fx - 2, VYR(wl - fh), 5, fh, ix[SH_FLASH] >= 20 ? C_SPLASH : C_YELLOW);
        if (!title_mode) ix[SH_FLASH]--;
    }
}

static int vis_list[MAX_SHIPS], vis_n;
static void draw_ships(void)
{
    int i, j;
    u16 fov = zoom ? 0x0A00 : 0x2800;
    vis_n = 0;
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        if (!ix[SH_TYPE]) continue;
        if (W16(ix, SH_DIST) > ship_vis(ix)) continue;
        if (abs16((s16)(W16(ix, SH_BRG) - view_brg)) >= (s16)fov) continue;
        vis_list[vis_n++] = i;
    }
    for (i = 0; i < vis_n; i++)
        for (j = 0; j + 1 < vis_n - i; j++)
            if (W16(ships[vis_list[j + 1]], SH_DIST) > W16(ships[vis_list[j]], SH_DIST)) {
                int t = vis_list[j]; vis_list[j] = vis_list[j + 1]; vis_list[j + 1] = t;
            }
    for (i = 0; i < vis_n; i++) render_ship(ships[vis_list[i]]);
}

static void draw_torp_wakes(void)
{
    int i;
    for (i = 0; i < MAX_TORP; i++) {
        u8 *ix = torps[i];
        s16 dx, dy, rel;
        u16 d;
        int x, y;
        if (!ix[0] || (ix[11] & 0x80)) continue;
        obj_delta(ix, &dx, &dy);
        d = approx_dist(dx, dy);
        rel = (s16)(atan2_16(dx, dy) - view_brg);
        if (abs16(rel) >= 0x2800) continue;
        x = 320 + (rel >> bshift());
        if (d < 40) d = 40;
        y = HORIZON + 1 + 4800 / d;
        if (y > VIEW_H - 1) y = VIEW_H - 1;
        hline(x, x + 12, VYR(y), C_FOAM);
        hline(x + 2, x + 9, VYR(y + 1), C_FOAM);
    }
}

/* ---------------------------------------------------------------- reticle, labels */
static void draw_reticle(void)
{
    int step, x;
    u16 vb = view_brg;
    rectfill(319, VYR(36), 2, 52, C_WHITE);
    rectfill(319, VYR(HORIZON + 28), 2, 80, C_WHITE);
    hline(240, 300, VYR(HORIZON), C_WHITE);
    hline(340, 400, VYR(HORIZON), C_WHITE);
    step = zoom ? 256 : 64;
    x = 320 - ((vb & 1023) >> bshift());
    while (x - step >= 0) x -= step;
    for (; x < 640; x += step) rectfill(x, VYR(20), 2, 4, C_WHITE);
}

static void draw_labels(void)
{
    char t[40];
    int d = sub_depth >> 8;
    if (d >= 6) text_sh(64, VYR(28), S(s_peri), C_WHITE, C_BLACK, 2);
    else if (!bino) text_sh(64, VYR(28), S(s_bridge), C_WHITE, C_BLACK, 2);
    sprintf(t, "%03u%c", deg_from_byte(view_brg >> 8), CH_DEG);
    text_sh(288, VYR(28), t, C_WHITE, C_BLACK, 2);
    if (d >= 6) { sprintf(t, "%2d M", d); text_sh(400, VYR(28), t, C_WHITE, C_BLACK, 2); }
    text_sh(528, VYR(28), zoom ? "X4" : "X1", C_WHITE, C_BLACK, 2);
}

/* sea texture: tileable wave heights 0..255 (sum of sines + noise) */
static u8 wave_tex[256 * 256];
static void wave_init(void)
{
    static int done;
    int x, y;
    u32 r = 12345;
    if (done) return;
    done = 1;
    for (y = 0; y < 256; y++)
        for (x = 0; x < 256; x++) {
            double a = 2 * M_PI / 256, v;
            r = r * 1103515245u + 12345;
            v = sin(y * a * 9 + sin(x * a * 2) * 1.5) * 0.45 + sin((y * 5 + x * 3) * a + 1.3) * 0.25
              + sin((y * 13 - x * 4) * a + 0.4) * 0.18 + sin((x * 7 + y * 17) * a) * 0.08
              + ((r >> 16) & 255) / 255.0 * 0.12 - 0.06;
            v = v * 0.5 + 0.5;
            if (v < 0) v = 0;
            if (v > 1) v = 1;
            wave_tex[y * 256 + x] = (u8)(v * 255);
        }
}

static void sky_sea(void)
{
    int y, x;
    u32 t = frame_cnt * (6 + sea_state * 3);
    static const u8 amp_t[4] = {12, 20, 34, 52};
    int amp0 = amp_t[sea_state & 3];
    wave_init();
    for (y = 0; y < HORIZON; y++) hline(0, 639, VYR(y), C_SKY + y * N_SKY / HORIZON);
    for (y = HORIZON; y < VIEW_H; y++) {
        int r = y - HORIZON + 1, base = C_SEA + (zoom ? (y - HORIZON) / 4 : (y - HORIZON)) * N_SEA / (VIEW_H - HORIZON);
        int zf = zoom ? 4 : 1;                                   /* X4: row r looks like X1 row r/4 */
        u32 z = 196608u * zf / (r + 2 * zf);                     /* distance of this row (16.8 tex units) */
        u32 v = ((z >> 2) + t) >> 4 & 255;
        u32 du = z / (64 * zf), u = (u32)((view_brg >> 2) << 8) / zf * zf - du * 320;
        int amp = amp0 * (r < 60 ? r : 60) / 60 + 1, foam = sea_state >= 2 ? 246 - sea_state * 14 : 999;
        int gl = sun_glit ? (8 + r * 3) : 0;
        const u8 *row = wave_tex + (v << 8);
        u8 *p = fb + VYR(y) * SCR_W;
        if (r <= 1) { hline(0, 639, VYR(y), C_SEA + 1); continue; }
        for (x = 0; x < 640; x++, u += du) {
            int w = row[(u >> 8) & 255], c = base - ((w - 128) * amp >> 7);
            if (c < C_SEA) c = C_SEA;
            if (c > C_SEA + N_SEA - 1) c = C_SEA + N_SEA - 1;
            if (w > foam && wave_tex[((v * 7 + 91) & 255) * 256 + ((u >> 6) & 255)] > 150) c = C_FOAM;
            else if (w > foam - 14 && sea_state >= 2) c = C_SEA + 2 + (w & 1);
            if (gl && w > 200 - r / 2 && x > sun_x - gl && x < sun_x + gl) c = w > 228 ? C_SUN : C_FOAM;
            p[x] = c;
        }
        dirty[VYR(y)] = 1;
    }
}

/* ---------------------------------------------------------------- bridge front */
static void bridge_front(void)
{
    int y;
    /* the conning tower rim at the bottom of the bridge view */
    for (y = VIEW_H - 18; y < VIEW_H; y++) {
        int c = C_STEEL + 2 + (y - (VIEW_H - 18)) / 5;
        int inset = (VIEW_H - y) * 3;
        hline(inset, 639 - inset, VYR(y), c);
    }
    hline(54, 585, VYR(VIEW_H - 18), C_STEEL + 6);
}

/* ---------------------------------------------------------------- periscope picture */
/* sea motion: our boat heaves and rolls with the sea state (more on the surface) */
static int heave_px;
static double roll_k;
static void motion_calc(void)
{
    static const u8 ha[4] = {0, 2, 6, 13};
    static const double ra[4] = {0, 0.008, 0.026, 0.055};
    double t = frame_cnt / 50.0, k = (sub_depth >> 8) < 6 ? 1.3 : 1.0;
    int ss = sea_state & 3;
    heave_px = (int)(ha[ss] * k * (0.62 * sin(1.07 * t) + 0.38 * sin(1.93 * t + 1.0)) * (zoom ? 1.6 : 1));
    roll_k = ra[ss] * k * (sin(0.71 * t) + 0.3 * sin(1.63 * t + 0.4));
}
/* shift each column of the view by the heave and the roll (the eyepiece stays still) */
static void view_motion(void)
{
    static u8 col[VIEW_H + 64];
    int x, y;
    if (!heave_px && roll_k == 0) return;
    for (x = 0; x < 640; x++) {
        int dy = heave_px + (int)(roll_k * (x - 320));
        u8 *p = fb + VYR(0) * SCR_W + x;
        if (!dy) continue;
        if (dy > 60) dy = 60;
        if (dy < -60) dy = -60;
        for (y = 0; y < VIEW_H; y++) col[y] = p[y * SCR_W];
        for (y = 0; y < VIEW_H; y++) {
            int sy = y - dy;
            if (sy < 0) sy = 0;
            if (sy >= VIEW_H) sy = VIEW_H - 1;
            p[y * SCR_W] = col[sy];
        }
    }
}
/* in a gale a wave sometimes washes over the periscope head */
static void wave_wash(void)
{
    int lvl, x;
    if (sea_state < 2 || (sub_depth >> 8) < 6 || zoom > 1) return;
    lvl = heave_px - (sea_state == 3 ? 8 : 4);
    if (lvl <= 0) return;
    lvl = lvl * 14;
    for (x = 0; x < 640; x++) {
        int top = VIEW_H - lvl + (int)(5 * sin(x / 23.0 + frame_cnt * 0.2) + 3 * sin(x / 7.0 - frame_cnt * 0.3)), y;
        if (top < 0) top = 0;
        for (y = top; y < VIEW_H; y++) {
            int k = wave_tex[((y * 3 + frame_cnt * 4) & 255) * 256 + ((x * 2) & 255)];
            fb[VYR(y) * SCR_W + x] = y < top + 2 ? C_FOAM : k > 200 ? C_FOAM : C_SEA + 6 + (y - top) / 4 + (k >> 6) > C_SEA + N_SEA - 1 ? C_SEA + N_SEA - 1 : C_SEA + 6 + (y - top) / 4 + (k >> 6);
        }
    }
}
static void draw_periscope(void)
{
    motion_calc();
    sky_sea();
    draw_sky_objs();
    draw_land();
    draw_ships();
    draw_torp_wakes();
    view_motion();
    wave_wash();
    if (title_mode) return;
    draw_reticle();
}

/* ---------------------------------------------------------------- hydrophone */
static void draw_hydro(void)
{
    int y, i;
    char t[40];
    for (y = 0; y < VIEW_H; y++) hline(0, 639, VYR(y), C_HYD + 1 + (y > 40 && y < 200 ? 1 : 0));
    for (y = 60; y < 200; y += 28) hline(0, 639, VYR(y), C_HYD + 3);
    text_sh(64, VYR(28), S(s_hydro), C_HYD + 15, C_BLACK, 2);
    sprintf(t, "%s%3d%s", S(s_depth), sub_depth >> 8, S(s_m));
    text_sh(400, VYR(28), t, C_HYD + 15, C_BLACK, 2);
    hline(0, 639, VYR(208), C_HYD + 8);
    for (i = 0; i < 640; i += 80) rectfill(i, VYR(210), 4, 8, C_HYD + 8);
    rectfill(318, VYR(192), 4, 32, C_HYD + 15);
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        int d, hgt, x, c;
        s8 rel;
        if (!ix[SH_TYPE]) continue;
        if (ix[SH_TYPE] == T_ESUB && ix[SH_LOST] && W16(ix, SH_DIST) > 2500) continue;
        d = W16(ix, SH_DIST);
        if (d > 9000) continue;
        hgt = (9000 - d) / 128;
        if (hgt > 60) hgt = 60;
        hgt += rnd() & 3;
        if (ix[SH_STATE] == ST_HUNT) hgt += 12;
        hgt *= 2;
        rel = (s8)(ix[SH_BRG + 1] - (sub_head >> 8));
        x = 320 + rel * 2 + rel / 2;
        c = ty_flag(ix, TF_ESCORT) ? C_HYD + 15 : ty_flag(ix, TF_ALLY) ? C_HYD + 9 : C_HYD + 12;
        rectfill(x - 2, VYR(207 - hgt), 6, hgt, c);
    }
    /* own noise: grass along the baseline, taller with speed */
    {
        int k = abs16(sub_spd) >> 8, x;
        static u16 seed = 1234;
        for (x = 0; x < 640; x += 3) {
            int g;
            seed = seed * 25173 + 13849;
            g = ((seed >> 9) % (2 + k * 2));
            if (g) vline(x, VYR(207 - g), VYR(207), C_HYD + 6);
        }
    }
}

/* ---------------------------------------------------------------- main entry */
void render_view(void)
{
    int vm;
    shapes_init();
    view_brg = sub_head + peri_rel;
    vm = can_see() ? 0 : 1;
    if (vm != view_mode) { view_mode = vm; need_pal = 1; force_full = 2; }
    view_shape_check();
    if (cur_shape == VS_RECT && !gs_on) zoom = 0;
    view_palette();
    gfx_clip(0, VIEW_Y, 640, VIEW_Y + VIEW_H);
    if (ext_view & 1 && !(ext_view & 2)) render_ext();
    else if (ext_view & 2) render_radar();
    else if (gs_on) render_sight();
    else if (view_mode == 0) {
        draw_periscope();
        view_overlay();
        if (cur_shape == VS_RECT) bridge_front();
        housing();
        if (!title_mode) draw_labels();
    } else {
        draw_hydro();
        housing();
    }
    if (title_mode) draw_title_overlay();
    gfx_noclip();
}
