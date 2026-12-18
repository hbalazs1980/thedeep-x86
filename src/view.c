/* THE DEEP x86 - upper view: periscope / bridge / binoculars, hydrophone
 * (port of view.asm, the shape/hydrophone parts of view2.asm and the sky of land.asm,
 *  redrawn for 640x224 with 256-colour gradients) */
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
        near[0] = k[5][0] * 0.55 + 18 * (k[5][0] > 40); near[1] = k[5][1] * 0.6 + 14 * (k[5][1] > 40); near[2] = k[5][2] * 0.45;
        lerp3(c, far, near, t);
        pal_set(C_LAND + i, c[0], c[1], c[2]);
        pal_set(C_LAND + 8 + i, c[0] * 0.8, c[1] * 0.85, c[2] * 0.7);   /* shadow side */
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

static void sky_shape(const u8 *shp, int xc, int ybase, int body, int under, int zm)
{
    int hw = shp[0], rows = 0, i, yy;
    const u8 *p = shp + 1;
    (void)hw;
    for (i = 0; p[i * 2] != 0x80; i++) rows++;
    for (i = 0; i < rows; i++) {
        int x0 = (s8)p[i * 2], x1 = (s8)p[i * 2 + 1];
        int col = i == 0 ? under : body;
        int k;
        if (i < 2) col = under;
        else if (i < 4) col = body + 4;
        for (k = 0; k < 2 * zm; k++) {
            yy = ybase - i * 2 * zm - k;
            if (yy < 8) return;
            hline(xc + x0 * 2 * zm, xc + x1 * 2 * zm, VYR(yy), col + (i < 2 ? (k & 1) : 0));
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

static void draw_body(int f, int az0, int span, int col, int r, int phase)
{
    u16 az = (u16)((az0 << 8) + f * span);
    int x = brg_x(az), h = (int)(sin_a(f >> 1) * 51 / 127) * 2;
    int y = HORIZON - 4 - h - r, zm = zoom ? 4 : 1;
    if (zm > 1) { y = HORIZON - (HORIZON - y) * 4; r *= 2; }
    if (y < 10 || x < -40 || x > 680) return;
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
        int w, h, xc, y, zm = zoom ? 4 : 1, c;
        double hw, step;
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
        step = hw * shape / 256.0 / h;
        c = C_LAND + (dist < 40 ? 7 : dist < 80 ? 5 : dist < 160 ? 3 : 1);
        if (is_night()) c = C_LAND + 7;
        for (y = 0; y < h; y++) {
            int yy = HORIZON - 1 - y;
            int a = (int)hw;
            if (a < 0) break;
            hline(xc - a, xc, VYR(yy), c);
            hline(xc + 1, xc + a + 1, VYR(yy), c + 8);
            hw -= step;
            if (hw < 0) hw = 0;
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
    L = h * lf * 2 >> 5;
    if (L < 4) L = 4;
    left = xc - L / 2;
    wl = HORIZON + 2 + h / 8;
    if (wl > VIEW_H) wl = VIEW_H;
    off = ix[SH_SINK] * h >> 8;
    if (h < 6) { hline(left, left + L, VYR(wl - 1), C_HULL + 1); return; }
    spr = ix[SH_TYPE] - 1;
    if (ix[SH_TYPE] == T_CRUISER && mis_no >= 24) spr = 9;
    if (spr < 0 || spr >= SPR_N) return;
    y0 = wl - h + off;
    for (j = 0; j < h; j++) {
        int yy = y0 + j, sy, i, x0 = left < 0 ? -left : 0, x1 = left + L > 640 ? 640 - left : L;
        const u8 *row;
        if (yy >= wl) break;
        if (yy < 0) continue;
        sy = j * SPR_H / h;
        row = spr_data[spr] + sy * SPR_W;
        for (i = x0; i < x1; i++) {
            int sx = i * SPR_W / L, c;
            if (mir) sx = SPR_W - 1 - sx;
            c = row[sx];
            if (c) pset(left + i, VYR(yy), c);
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

static void sky_sea(void)
{
    int y;
    for (y = 0; y < VIEW_H; y++) {
        int c;
        if (y < HORIZON) c = C_SKY + y * N_SKY / HORIZON;
        else c = C_SEA + (y - HORIZON) * N_SEA / (VIEW_H - HORIZON);
        hline(0, 639, VYR(y), c);
    }
    /* horizon haze line and wave crests by sea state */
    hline(0, 639, VYR(HORIZON), C_SEA + 1);
    if (sea_state) {
        int i, n = sea_state * 24;
        u16 seed = (u16)(frame_cnt / 8) * 31 + (view_brg >> 6);
        for (i = 0; i < n; i++) {
            int yy, xx, w;
            seed = seed * 25173 + 13849;
            yy = HORIZON + 2 + ((seed >> 8) % (VIEW_H - HORIZON - 2));
            seed = seed * 25173 + 13849;
            xx = (seed >> 6) % 640;
            w = 2 + (yy - HORIZON) / 10;
            hline(xx, xx + w, VYR(yy), C_FOAM);
        }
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
static void draw_periscope(void)
{
    sky_sea();
    draw_sky_objs();
    draw_land();
    draw_ships();
    draw_torp_wakes();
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
