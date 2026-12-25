/* THE DEEP x86 - upper view: periscope / bridge / binoculars, hydrophone
 * (port of view.asm, the shape/hydrophone parts of view2.asm and the sky of land.asm,
 *  redrawn for 640x224 with 256-colour gradients) */
#include <string.h>
#include <math.h>
#include "game.h"
#include "fx.h"
#include "gen/tod.h"
#include "gen/sprites.h"

static short peri_m[VIEW_H];      /* periscope ellipse: left margin per row */
static short bino_m[VIEW_H];      /* binocular: half width of each of the two overlapping circles per row (a lying 8, one picture, like the EP) */
#define BINO_C1 256
#define BINO_C2 384
static u16 cld_drift;

u8 hp_rows;                        /* unused (the EP needed band palettes for the red crosses) */

#define VX(x) (x)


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
    u8 kn[7][3];
    const u8 (*k)[3] = tod_tab[idx];
    /* night 21:30-04:30: black sea under a dark blue sky, so the horizon shows and ships stand
       out as dark shapes (EP BUILD 294, his "Maradjon így. Ez jó" 2026-12-24); half way at
       21:00 and 04:30.  Stars, moon, shore lights and fires are drawn as before. */
    if (idx < 48) {
        static const u8 nt[4][3] = {{6, 8, 44}, {24, 30, 104}, {7, 7, 12}, {0, 0, 2}};
        double w = (idx >= 43 || idx <= 8) ? 1.0 : (idx == 42 || idx == 9) ? 0.5 : 0.0;
        if (w > 0) {
            memcpy(kn, k, sizeof kn);
            for (i = 0; i < 4; i++) lerp3(kn[i], k[i], nt[i], w);
            k = (const u8 (*)[3])kn;
        }
    }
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
        pal_set(C_SWHITE, night ? 235 : (k[5][0] + 255 * 3) / 4, night ? 235 : (k[5][1] + 255 * 3) / 4, night ? 225 : (k[5][2] + 255 * 3) / 4);
        {   /* its mid and shadow whites and dark window panes (lit at night) in the free entries 253..255 */
            u8 wr = palette[C_SWHITE * 3], wg = palette[C_SWHITE * 3 + 1], wb = palette[C_SWHITE * 3 + 2];
            pal_set(253, wr * 70 / 100, wg * 72 / 100, wb * 80 / 100);
            pal_set(254, wr * 87 / 100, wg * 88 / 100, wb * 92 / 100);
            if (night) pal_set(255, 250, 220, 140); else pal_set(255, wr * 30 / 100, wg * 33 / 100, wb * 40 / 100);
        }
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
            w[0] = w[1] = 150; w[2] = 160; g[0] = g[1] = 92; g[2] = 104;
        } else {
            w[0] = 255; w[1] = 255; w[2] = 255;
            g[0] = (k[1][0] + 200) / 2; g[1] = (k[1][1] + 200) / 2; g[2] = (k[1][2] + 220) / 2;
            if ((idx >= 10 && idx <= 14) || (idx >= 35 && idx <= 40)) { w[1] = 230; w[2] = 190; }
        }
        for (i = 0; i < 16; i++) {      /* sunlit white -> blue-grey shade -> darker base */
            double f = i / 15.0;
            u8 d[3];
            d[0] = g[0] * 0.72; d[1] = g[1] * 0.74; d[2] = g[2] * 0.8;
            if (f < 0.6) lerp3(c, w, g, f / 0.6); else lerp3(c, g, d, (f - 0.6) / 0.4);
            pal_set(i < 8 ? C_CLOUD + i : C_CLOUD2 + i - 8, c[0], c[1], c[2]);
        }
    }
    pal_set(C_SUN, 255, 250, 210);
    pal_set(C_MOON, 235, 235, 210);
    pal_set(C_STAR, 220, 220, 240);
    { u8 f[3]; lerp3(f, k[2], (const u8 *)"\xff\xff\xff", 0.75); pal_set(C_FOAM, f[0], f[1], f[2]); }
    pal_set(C_SPLASH, 230, 240, 250);
}

const u8 *view_tod_rgb(void) { return &tod_rgb[0][0]; }
int view_pal_gen;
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
    if (view_mode == 0 || (ext_view & 1)) {
        int t = view_tod();
        if (uw_level != 0xFF) { uw_level = 0xFF; need_pal = 1; }
        if (need_pal || t != cur_tod) { set_tod_palette(t); cur_tod = t; need_pal = 0; pal_apply(); view_pal_gen++; }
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
        bino_m[y] = (short)(126 * sqrt(dmax(0, 1 - dy * dy)));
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
        } else b = VS_RECT;        /* hydrophone: the whole screen, no eyepiece */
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
            int c1 = BINO_C1, c2 = BINO_C2;
            if (hw <= 0) { hline(0, 639, yy, shade); continue; }
            hline(0, c1 - hw - 1, yy, shade);
            if (c1 + hw < c2 - hw) hline(c1 + hw + 1, c2 - hw - 1, yy, shade);     /* the waist of the 8 */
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
    return L_cld_cnt[(sea_state & 3) * 4 + ((mis_rec[9] + mis_rec[10] + mis_no) & 3)];
}

/* soft cloud: the EP outline (rows of x0..x1) filled with overlapping puffs, lit from above */
#define CB_W 1024
static int CB_H = 300;           /* rows of the build buffer: 300, or 200 when memory is short */
static u8 *cbuf;                 /* only while a panorama is built (200 KB) */
/* the sky all round (gradient + clouds) for X1 (4096 wide) and X4 (16384 columns, stored at half width:
   8192, each column shown twice; 0.9 MB instead of 1.8): built when the cloud cover changes */
static u8 *pano, *pano_buf[2];
static void row_span(int y, int *x0, int *x1);
static int pano_w, pano_hs, pano_key[2] = {-1, -1}, cld_seed;
/* the 16 cloud shades, sunlit top (0) .. shaded base (15): 208..215 and 120..127 */
#define CLD_RAMP(i) ((i) < 8 ? C_CLOUD + (i) : C_CLOUD2 + (i) - 8)
static const u8 cbayer[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
#define NZ 128
static u8 isq[4096];             /* isqrt for the puff spheres */
static short isq156[4096];       /* 156 * isqrt */
static u8 shv[8 * 513];          /* (lit, vertical shade 0..7) -> shade * 16 + 1 */
static void puff_tables(void)
{
    int k, v;
    if (isq[4095]) return;
    for (k = 0; k < 4096; k++) { isq[k] = (u8)sqrt((double)k); isq156[k] = 156 * isq[k]; }
    for (v = 0; v < 8; v++) for (k = -256; k <= 256; k++) {
        int sh = ((256 - k) * 9 >> 9) + v;          /* lit side 0, far side 9, + depth */
        if (sh < 0) sh = 0;
        if (sh > 14) sh = 14;
        shv[v * 513 + k + 256] = sh * 16 + 1;
    }
}
static u8 *cnoise;               /* 128x128 tileable smooth noise, only while a panorama is built */
static void noise_build(void)
{
    static const int oct[3][2] = {{8, 150}, {16, 70}, {32, 35}};
    int x, y, o;
    u8 g[33 * 33];
    u32 s = 0x2545F491u;
    if (cnoise) return;                  /* built once, kept (16 KB) */
    cnoise = malloc(NZ * NZ);
    if (!cnoise) return;
    memset(cnoise, 0, NZ * NZ);
    for (o = 0; o < 3; o++) {
        int n = oct[o][0], amp = oct[o][1], c = NZ / n;
        for (y = 0; y < n * n; y++) { s = s * 1103515245u + 12345; g[y] = (s >> 16) & 255; }
        for (y = 0; y < NZ; y++) for (x = 0; x < NZ; x++) {   /* smoothstep-blended value noise, wraps */
            int gx = x / c, gy = y / c, fx = (x % c) * 256 / c, fy = (y % c) * 256 / c;
            int a = g[gy * n + gx], b = g[gy * n + (gx + 1) % n], cc = g[((gy + 1) % n) * n + gx], d = g[((gy + 1) % n) * n + (gx + 1) % n];
            int sx = fx * fx * (768 - 2 * fx) >> 16, sy = fy * fy * (768 - 2 * fy) >> 16;
            int top = a + ((b - a) * sx >> 8), bot = cc + ((d - cc) * sx >> 8), v = top + ((bot - top) * sy >> 8);
            int q = cnoise[y * NZ + x] + v * amp / 255;
            cnoise[y * NZ + x] = q > 255 ? 255 : q;
        }
    }
}
/* a cumulus from the EP outline (rows of x0..x1), built of shaded puffs painted
   back to front (the upper rows are further away, the lower ones in front): each
   puff is a sphere lit from the upper left, so the cloud gets the rounded,
   cauliflower look; the whole cloud darkens downwards to a flat grey base.
   16 shades, ordered dithering between them; far clouds (near the horizon)
   lose contrast in the haze */
static void sky_shape(const u8 *shp, int xc, int ybase, int body, int under, int zm)
{
    int rows = 0, i, x, y, sx = 2 * zm, rh = 2 * zm, xmin = 999, xmax = -999, h, hf, w, ox, oy, R0, skip, base;
    int hs = pano_hs, hm = (1 << pano_hs) - 1, wb, oxb;   /* X4: the buffer at half width, as the panorama */
    const u8 *p = shp + 1;
    u32 seed = shp[0] * 77 + cld_seed;
    (void)body; (void)under;
    for (i = 0; p[i * 2] != 0x80; i++) {
        rows++;
        if ((s8)p[i * 2] < xmin) xmin = (s8)p[i * 2];
        if ((s8)p[i * 2 + 1] > xmax) xmax = (s8)p[i * 2 + 1];
    }
    if (!rows) return;
    R0 = rh * 2 + zm;
    w = (xmax - xmin) * sx + 5 * R0 + 2;
    hf = rows * rh + 5 * R0;
    if (w > CB_W) w = CB_W;
    h = hf > CB_H ? CB_H : hf;
    skip = hf - h;                      /* a tall cloud loses its top (above the picture anyway at X4) */
    ox = xc + xmin * sx - 2 * R0;
    oy = ybase - hf + 1 + R0 / 2 + skip;
    base = hf - 1 - R0 / 2 - skip;      /* the flat base, buffer row */
    wb = (w + hm) >> hs; oxb = ox >> hs;
    for (y = 0; y < h; y++) memset(cbuf + y * CB_W, 0, wb);
    for (i = rows - 1; i >= -1; i -= (zm > 1 && i > 2 && i < rows - 1) ? 3 : 1) {  /* back (top rows) to front; -1 = low puffs under the base; X4: every other row (the puffs are 3 rows tall) */
        int r = i < 0 ? 0 : i;
        int x0 = (s8)p[r * 2] * sx, x1 = (s8)p[r * 2 + 1] * sx, cy = base - i * rh - rh / 2;
        int step = (zm > 1 ? R0 * 5 / 6 : R0 * 2 / 3) + 1, px, k;
        int top = i == rows - 1 || (i >= 0 && i + 1 < rows && ((s8)p[i * 2 + 2] * sx > x0 + R0 || (s8)p[i * 2 + 3] * sx < x1 - R0));
        for (k = 0; k < (top ? 2 : 1); k++)
        for (px = x0 + (k ? step / 2 : 0); px <= x1; px += step) {
            int R, cx, cyy, yy, R2, vy, inv;
            seed = seed * 1103515245u + 12345;
            R = R0 * 3 / 4 + (int)((seed >> 16) % (unsigned)(R0 * 3 / 4 + 1));
            cx = px - xmin * sx + 2 * R0 + (int)((seed >> 20) % (unsigned)(R0 / 2 + 1)) - R0 / 4;
            cyy = cy + (int)((seed >> 26) % 3) - 1;
            if (k) {                    /* the cauliflower: smaller bumps on top */
                R = R0 / 2 + (int)((seed >> 24) % (unsigned)(R0 / 2 + 1));
                cyy = cy - R0 * 3 / 4;
            }
            if (i < 0) { R = R0 * 2 / 3 + 1; cyy = base - R / 3; }
            if (cx - R < 0 || cx + R >= w) continue;
            R2 = R * R;
            /* the shade falls downwards through the whole cloud */
            vy = (cyy * 7) / (base + 1);
            inv = 65536 / R;
            for (yy = -R; yy <= R; yy++) {
                int yb = cyy + yy, hw, xb, xb0, xb1, rowc, vyr, r2y;
                u8 *q;
                if (yb < 0 || yb > base) continue;
                r2y = R2 - yy * yy;
                hw = isq[r2y];
                q = cbuf + yb * CB_W;
                rowc = -166 * yy;
                vyr = vy + (base - yb < rh ? 3 : 0);
                if (vyr > 7) vyr = 7;
                if (vyr < 0) vyr = 0;
                xb0 = (cx - hw + hm) >> hs; xb1 = (cx + hw) >> hs;
                if ((xb0 + yb) & 1) xb0++;                    /* soft rim: every other end pixel */
                if ((xb1 + yb) & 1) xb1--;
                {   /* lambert, light from the upper left and the front: L = (-0.45, -0.65, 0.61);
                       everything incremental along the row, no divide (the 486 rule) */
                    int d = 1 << hs, xx = (xb0 << hs) - cx, rr = r2y - xx * xx, drr = -(2 * xx * d + d * d), ddrr = -2 * d * d;
                    int lx = rowc - 115 * xx, dlx = -115 * d;
                    const u8 *st = shv + vyr * 513 + 256;
                    for (xb = xb0; xb <= xb1; xb++) {
                        int lit = ((lx + isq156[rr < 0 ? 0 : rr]) * inv) >> 16;   /* -256..256 */
                        q[xb] = st[lit] + 15 - (lit & 15);       /* shade * 16 + 1 + fraction, 0 = empty */
                        lx += dlx; rr += drr; drr += ddrr;
                    }
                }
            }
        }
    }
    for (y = 0; y < h; y++) {
        int yy = oy + y, haze, mid = 6, k;
        const u8 *q = cbuf + y * CB_W;
        u8 lut[16], *o;
        const u8 *bt;
        if (yy >= HORIZON) break;
        if (yy < 0) continue;
        {   /* by the elevation (as at X1), not by the picture row */
            int y1 = HORIZON - (HORIZON - yy) / zm;
            haze = 256 - (y1 > HORIZON / 3 ? (y1 - HORIZON / 3) * 150 / (HORIZON - HORIZON / 3) : 0);
        }
        for (k = 0; k < 16; k++) {             /* this row's shades in the haze: flatter and lighter */
            int sh = mid + ((k - mid) * haze >> 8) - (256 - haze) / 64;
            lut[k] = CLD_RAMP(sh < 0 ? 0 : sh > 15 ? 15 : sh);
        }
        o = pano + yy * pano_w;
        bt = cbayer + (yy & 3) * 4;
        for (x = 0; x < wb; x++) {
            int v = q[x], sh;
            if (!v) continue;
            v--;
            sh = v >> 4;
            if ((v & 15) > bt[(oxb + x) & 3] && sh < 15) sh++;
            o[(oxb + x) & (pano_w - 1)] = lut[sh];
        }
    }
}

/* the sky's extras: 1 = an overcast deck (gale, rain, fog), 2 = high cirrus (fair weather) */
static int sky_extra(int n) { return (sea_state >= 3 || fog >= 2) ? 1 : n <= 8 ? 2 : 0; }
/* an overcast deck: a cloud plane seen in perspective (texture stretched and squeezed
   towards the horizon), dark where thick, with paler gaps, hazy low down */
static void sky_deck(int zm, int ya, int yb)
{
    int x, y;
    if (yb > HORIZON - 2) yb = HORIZON - 2;
    for (y = ya; y < yb; y++) {
        int dy = (HORIZON - y) * 64 / zm + 16;           /* elevation, X1 units * 64 */
        int ty = 403000 / dy, kx = 310000 / dy;
        int y1 = HORIZON - (HORIZON - y) / zm;
        int haze = y1 > HORIZON * 2 / 3 ? (y1 - HORIZON * 2 / 3) * 256 / (HORIZON / 3) : 0;
        const u8 *r1 = cnoise + (ty & (NZ - 1)) * NZ, *r2 = cnoise + ((ty * 2 + 37) & (NZ - 1)) * NZ;
        u8 *o = pano + y * pano_w;
        for (x = 0; x < pano_w; x++) {
            int a = (x << pano_hs) >> (zm > 1 ? 2 : 0);     /* azimuth, X1 columns */
            int tx = a * kx >> 8;
            int d = (r1[tx & (NZ - 1)] * 2 + r2[(tx * 2 + 11) & (NZ - 1)]) / 3;
            if (haze) d = (d * (256 - haze) + 150 * haze) >> 8;   /* far off it blurs into one grey */
            int sh, dither = cbayer[(y & 3) * 4 + (x & 3)];
            if (d < 70 + haze / 8) continue;               /* a gap: the grey sky behind */
            sh = 6 + (d - 70) * 9 / 150 - haze * 5 / 256;
            if (((d * 3) & 15) > dither) sh++;
            if (d < 86 && dither > 7) continue;            /* ragged gap edge */
            if (sh < 3) sh = 3;
            if (sh > 15) sh = 15;
            o[x] = CLD_RAMP(sh);
        }
    }
}
/* high cirrus: thin bright streaks, stretched along the horizon */
static void sky_cirrus(int zm, int ya, int yb)
{
    int x, y;
    if (ya < 4) ya = 4;
    if (yb > HORIZON * 2 / 3) yb = HORIZON * 2 / 3;
    for (y = ya; y < yb; y++) {
        int dy = (HORIZON - y) * 64 / zm + 16, kx = 93000 / dy;
        int sky0 = y * N_SKY / HORIZON;
        const u8 *r = cnoise + ((y * 2 / zm + 70) & (NZ - 1)) * NZ, *r2 = cnoise + ((y * 6 / zm + 9) & (NZ - 1)) * NZ;
        u8 *o = pano + y * pano_w;
        for (x = 0; x < pano_w; x++) {
            int a = (x << pano_hs) >> (zm > 1 ? 2 : 0), d = r[((a * kx >> 8) + y * 2 / zm) & (NZ - 1)], e, dither = cbayer[(y & 3) * 4 + (x & 3)];
            d = (d * 3 + r2[((a * kx >> 7) + 50) & (NZ - 1)]) >> 2;   /* fibres */
            e = (d - 166) * 4 + dither * 2;
            if (e <= 0) continue;
            if (e > 200) { o[x] = CLD_RAMP(e > 240 ? 1 : 3); continue; }
            /* a thin veil: the sky's own lighter shade (the gradient lightens downwards) */
            e = sky0 + e / 6;
            o[x] = C_SKY + (e >= N_SKY ? N_SKY - 1 : e);
        }
    }
}
/* the far cumuli low on the horizon: small flat heaps, many in a cloudy sky */
static void sky_far(int zm, int n, int ka, int kb)
{
    static u8 shp[16];
    int k;
    u32 s = 0x51ED27u + n * 977;
    for (k = 0; k < ka; k++) s = s * 1103515245u + 12345;   /* the seed of heap ka */
    if (kb > n * 2) kb = n * 2;
    for (k = ka; k < kb; k++) {
        int r, rows, wdt, y, x;
        s = s * 1103515245u + 12345;
        rows = 1 + (s >> 13) % 3; wdt = 4 + (s >> 17) % 9;
        shp[0] = k;
        for (r = 0; r < rows; r++) { int ww = wdt - r * (2 + (s >> (20 + r)) % 2); if (ww < 2) ww = 2; shp[1 + r * 2] = (u8)(s8)(-ww); shp[2 + r * 2] = (u8)ww; }
        shp[1 + rows * 2] = 0x80;
        y = HORIZON - 3 - (s >> 24) % 10;
        x = (int)(((s >> 3) & 4095) * zm) >> pano_hs << pano_hs;
        if (zm > 1) y = HORIZON - (HORIZON - y) * 4;
        cld_seed = k * 71;
        sky_shape(shp, x, y, C_CLOUD, C_CLOUD, zm);
    }
}

static void pano_build(int zi, int n);
void sea_test(void);
/* test: the panorama of zoom zi as a PPM (THEDEEP_PANODUMP) */
void pano_dump(const char *fn, int zi)
{
    FILE *f;
    int x, y;
    if (!pano_buf[zi] || !(f = fopen(fn, "wb"))) return;
    pano = pano_buf[zi]; pano_w = 65536 >> (zi ? 2 : 4) >> (zi ? 1 : 0);
    fprintf(f, "P6 %d %d 255\n", pano_w, HORIZON);
    for (y = 0; y < HORIZON; y++) for (x = 0; x < pano_w; x++) fwrite(palette + 3 * pano[y * pano_w + x], 3, 1, f);
    fclose(f);
}
u32 pano_ms[3];
static int pano_step(int zi, int n, int key, u32 budget_us);
u32 pano_step_max[2];
/* test: the panorama rebuilt in single steps as in a weather change; the longest step of each zoom */
static void pano_step_test(void)
{
    int zi;
    for (zi = 0; zi < 2; zi++) {
        int key = 16 | sky_extra(16) << 8 | 0x4000;
        u32 mx = 0;
        pano_key[zi] = 0;
        for (;;) {
            u32 t = plat_us();
            int done = pano_step(zi, 16, key, 1);
            t = plat_us() - t;
            if (t > mx) mx = t;
            if (done) break;
        }
        pano_step_max[zi] = mx / 1000;
    }
}
int pano_test(void) { pano_step_test(); u32 t0; sea_test(); t0 = plat_us(); noise_build(); pano_ms[2] = (plat_us() - t0) / 1000; t0 = plat_us(); pano_build(0, 16); pano_ms[0] = (plat_us() - t0) / 1000; t0 = plat_us(); pano_build(1, 16); pano_ms[1] = (plat_us() - t0) / 1000; return (pano_buf[0] != NULL) + 2 * (pano_buf[1] != NULL); }
/* one cumulus of the panorama */
static void pano_cloud(int i, int zm, int sh)
{
    const u8 *e = L_cld_tab + i * 4;
    int y = e[1] * 2, x = (e[0] << 8) >> sh;
    const u8 *shp = inc_clouds + (e[2] | (e[3] << 8));
    if (zm > 1) {
        y = HORIZON - (HORIZON - y) * 4;
        if (y < 40) return;
    }
    if (y > HORIZON - 4) y = HORIZON - 4 - (y - (HORIZON - 4)) / 4;
    cld_seed = i * 131;
    if (cbuf && cnoise) sky_shape(shp, x, y, C_CLOUD, C_CLOUD + 6, zm);
}
/* The panorama is built in steps: stage 0 = buffers, 1 = gradient rows, 2 = deck / cirrus rows,
   3 = far heaps, 4 = cumuli, 5 = done.  Before a mission all at once; when the weather changes
   during a mission (his wish 2026-12-25, with the EP) a few milliseconds a frame, so the game
   does not stop and the new sky builds up in front of you. */
static int pb_zi = -1, pb_n, pb_key, pb_stage, pb_i;
static void pb_set(int zi)
{
    pano_hs = zi ? 1 : 0;
    pano_w = 65536 >> (zi ? 2 : 4) >> pano_hs;
    pano = pano_buf[zi];
}
/* -> 1 when the panorama is complete */
static int pano_step(int zi, int n, int key, u32 budget_us)
{
    int zm = zi ? 4 : 1, sh = zi ? 2 : 4, ex;
    u32 t0 = plat_us();
    if (pb_zi != zi || pb_key != key) {         /* a new job (or the weather changed again) */
        if (cbuf) { free(cbuf); cbuf = NULL; }
        pb_zi = zi; pb_n = n; pb_key = key; pb_stage = 0; pb_i = 0;
    }
    ex = sky_extra(pb_n);
    for (;;) {
        pb_set(zi);
        switch (pb_stage) {
        case 0:
            if (!pano_buf[zi]) pano_buf[zi] = malloc(pano_w * HORIZON);
            pb_set(zi);
            if (!pano) { pb_zi = -1; return 0; }
            CB_H = 300;
            if (!(cbuf = malloc(CB_W * CB_H))) { CB_H = 200; cbuf = malloc(CB_W * CB_H); }
            noise_build();
            puff_tables();
            pb_stage = 1; pb_i = 0;
            break;
        case 1:
            memset(pano + pb_i * pano_w, C_SKY + pb_i * N_SKY / HORIZON, pano_w);
            if (++pb_i >= HORIZON) { pb_stage = 2; pb_i = 0; }
            break;
        case 2:
            if (cbuf && cnoise && ex == 1) sky_deck(zm, pb_i, pb_i + 4);
            else if (cbuf && cnoise && ex == 2) sky_cirrus(zm, pb_i, pb_i + 4);
            else pb_i = HORIZON;
            if ((pb_i += 4) >= HORIZON) { pb_stage = 3; pb_i = 0; }
            break;
        case 3:
            if (cbuf && cnoise && ex != 1 && pb_i < pb_n * 2) { sky_far(zm, pb_n, pb_i, pb_i + 1); pb_i++; }
            else { pb_stage = 4; pb_i = 0; }
            break;
        case 4:
            if (pb_i < pb_n && pb_i < EQ_CLD_N && ex != 1) { pano_cloud(pb_i, zm, sh); pb_i++; }
            else pb_stage = 5;
            break;
        default:
            free(cbuf); cbuf = NULL;
            pano_key[zi] = key;
            pb_zi = -1;
            return 1;
        }
        if (budget_us && plat_us() - t0 >= budget_us) return 0;
    }
}
static void pano_build(int zi, int n)
{
    int key = n | sky_extra(n) << 8;
    pb_zi = -1;
    pano_key[zi] = -1;
    pano_step(zi, n, key, 0);
}
/* the sky rows: clouds (if any) from the panorama, else the plain gradient */
static int sky_clouds;
/* build the panoramas before a mission starts (a pause there is natural), so
   the first look round or the first X4 zoom does not stop the game */
void sky_prepare(void)
{
    int zi, n = 0;
    noise_build();      /* kept (16 KB): a weather change later need not build it (124 ms on a DX2-66) */
    if (!(title_mode == 1 || !sky_on || fog == 1)) n = cld_count();
    if (!n) return;
    for (zi = 0; zi < 2; zi++) {
        int key = n | sky_extra(n) << 8;
        if (pano_key[zi] != key || !pano_buf[zi]) pano_build(zi, n);
    }
}
static void draw_sky(void)
{
    int y, zi = zoom ? 1 : 0, n = 0, key, off;
    sky_clouds = 0;
    if (!(title_mode == 1 || !sky_on || fog == 1 || is_night())) n = cld_count();
    if (n) {
        key = n | sky_extra(n) << 8;
        if (pano_key[zi] != key || !pano_buf[zi]) {
            if (pano_key[zi] == -1 || !pano_buf[zi]) pano_build(zi, n);    /* the first one: at once */
            else pano_step(zi, n, key, 6000);   /* the weather changed: 6 ms a frame, it builds up */
        }
        pano = pano_buf[zi];
        pano_hs = zi ? 1 : 0;
        pano_w = 65536 >> (zi ? 2 : 4) >> pano_hs;
        if (pano) sky_clouds = 1;
    }
    cld_drift = (u16)(clk_hour * 60 + clk_min) * 2 * 60 / 60 + clk_sec / 30;
    cld_drift <<= 8;
    off = (int)((u16)(view_brg - cld_drift / 64) >> (zi ? 2 : 4)) - 320;
    for (y = 0; y < HORIZON; y++) {
        int x0, x1;
        u8 *p = fb + VYR(y) * SCR_W;
        row_span(y, &x0, &x1);
        if (!sky_clouds) { if (x1 > x0) memset(p + x0, C_SKY + y * N_SKY / HORIZON, x1 - x0); }
        else {
            const u8 *src = pano + y * pano_w;
            int x = x0;
            if (!pano_hs) while (x < x1) {
                int sx = (off + x) & (pano_w - 1), n2 = pano_w - sx;
                if (n2 > x1 - x) n2 = x1 - x;
                memcpy(p + x, src + sx, n2);
                x += n2;
            } else {   /* half-width X4 panorama: every stored column twice */
                int w2 = pano_w * 2 - 1, sx = (off + x) & w2;
                if ((sx & 1) && x < x1) { p[x++] = src[sx >> 1]; sx = (sx + 1) & w2; }
                while (x + 1 < x1) {   /* runs up to the panorama's wrap: two stored columns -> one 32-bit write */
                    int si = sx >> 1, n = pano_w - si, m = (x1 - x) >> 1, k;
                    const u8 *s2 = src + si;
                    u8 *d = p + x;
                    if (n > m) n = m;
                    for (k = 0; k + 3 < n; k += 4) {   /* 4 stored columns A B C D -> A A B B C C D D */
                        u32 w, t, u;
                        memcpy(&w, s2 + k, 4);
                        t = ((w & 0xffff) | (w & 0xffff) << 8) & 0x00ff00ffu;
                        u = ((w >> 16) | (w >> 16) << 8) & 0x00ff00ffu;
                        t |= t << 8; u |= u << 8;
                        memcpy(d + k * 2, &t, 4);
                        memcpy(d + k * 2 + 4, &u, 4);
                    }
                    for (; k + 1 < n; k += 2) {
                        u32 v = s2[k] * 0x101u | s2[k + 1] * 0x1010000u;
                        memcpy(d + k * 2, &v, 4);
                    }
                    if (k < n) { d[k * 2] = d[k * 2 + 1] = s2[k]; }
                    x += n * 2; sx = (sx + n * 2) & w2;
                }
                if (x < x1) p[x] = src[sx >> 1];
            }
        }
        dirty[VYR(y)] = 1;
    }
}
static void draw_clouds(void) { }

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
    {   /* behind the clouds: only sky pixels take the disc */
        int sy, sx;
        for (sy = -r; sy <= r; sy++) {
            int w = (int)sqrt((double)(r * r - sy * sy)), yy = VYR(y + sy);
            if (yy < clip_y0 || yy >= clip_y1) continue;
            for (sx = x - w; sx <= x + w; sx++) {
                u8 *q;
                if (sx < clip_x0 || sx >= clip_x1) continue;
                q = fb + yy * SCR_W + sx;
                if (*q >= C_SKY && *q < C_SKY + N_SKY) *q = col;
            }
        }
    }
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
static short crest_t[4096], land_cov[SCR_W];   /* rows of land already drawn above the horizon, per column */
static u8 scrub_t[64 * 192];     /* 64 rows, repeated: a column of up to 128 rows from any start row needs no wrap */
static void crest_init(void)
{
    int i, j;
    for (i = 0; i < 4096; i++) {
        double t = i * 6.283185307 / 4096;
        crest_t[i] = (short)(1024 * (0.08 * sin(t * 3) + 0.05 * sin(t * 7 + 1) + 0.03 * sin(t * 17 + 2) + 0.015 * sin(t * 43 + 3)));
    }
    for (j = 0; j < 64; j++)
        for (i = 0; i < 64; i++)
            scrub_t[j * 64 + i] = (((i * 7 + j * 13) ^ (i >> 3) * 5) % 23 == 0) ||
                (sin(i * 6.283185307 / 32 + j * 0.37) + sin(i * 6.283185307 / 64 - j * 6.283185307 / 32) > 1.5);
    memcpy(scrub_t + 4096, scrub_t, 4096);
    memcpy(scrub_t + 8192, scrub_t, 4096);
}
static void draw_land(void)
{
    int i;
    if ((sub_depth >> 8) >= 15) return;
    if (!crest_t[1]) crest_init();
    static u8 ord[EQ_LAND_NF];
    static u32 od[EQ_LAND_NF];
    int oi;
    for (i = 0; i < EQ_LAND_NF; i++) {        /* nearest first */
        const u8 *f = L_land_feat + i * 9;
        u32 d = approx_dist(dsub(W16(f, 0), sub_x), dsub(W16(f, 2), sub_y));
        int k = i;
        while (k > 0 && od[k - 1] > d) { od[k] = od[k - 1]; ord[k] = ord[k - 1]; k--; }
        od[k] = d; ord[k] = i;
    }
    int dmin = SCR_H, dmax = -1;
    for (oi = 0; oi < EQ_LAND_NF; oi++) {
        const u8 *f = L_land_feat + (i = ord[oi]) * 9;
        u16 fx = W16(f, 0), fy = W16(f, 2), kw = W16(f, 4), kh = W16(f, 6);
        int shape = f[8];
        s16 dx = dsub(fx, sub_x), dy = dsub(fy, sub_y);
        u32 dist = approx_dist(dx, dy), vis = (u32)cur_vis * 4;
        if (is_night() && fog < 2 && vis < 16000) vis = 16000;     /* a clear night: the coast's outline to 16 km (EP 281) */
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
            static short hts[SCR_W + 2];
            int32_t du = (int32_t)(65536.0 / hw), tp = (int32_t)(top * 1024), sh = 1024 - tp + 1;
            if (x1 < x0) continue;
            for (xx = x0; xx <= x1; xx++) {            /* profile, fixed point, crest from a table */
                int32_t u = ((xx - xc) * du) >> 6, au = u < 0 ? -u : u, e, ht;
                if (au >= 1106) { hts[xx - x0 + 1] = 0; continue; }
                e = au <= tp ? 1024 : 1024 - ((au - tp) << 10) / sh;
                if (e < 0) e = 0;
                e = (e * e >> 10) * (3072 - 2 * e) >> 10;
                ht = (h * (e * (880 + crest_t[(u * 3 + i * 311) & 4095]) >> 10) + (au < 1024 ? h * (1024 - au) / 25600 : 0)) >> 10;
                if (ht > HORIZON - 4) ht = HORIZON - 4;
                hts[xx - x0 + 1] = ht < 1 ? 0 : ht;
            }
            hts[0] = hts[1]; hts[x1 - x0 + 2] = hts[x1 - x0 + 1];
            for (xx = x0; xx <= x1; xx++) {
                int ht = hts[xx - x0 + 1], yy, lit, cb, cs, cc, csh;
                const u8 *tx = scrub_t + ((xx + i * 19) & 63);
                if (!ht) continue;
                lit = hts[xx - x0 + 1 + (xx + 4 <= x1 ? 4 : 0)] - hts[xx - x0 + 1 - (xx - 4 >= x0 ? 4 : 0)] >= -1;   /* faces lit from the left (west-ish light) */
                cb = C_LAND + c + (lit ? 0 : 8);
                cs = c > 1 ? cb - 1 : cb;
                cc = lit && c < 7 ? C_LAND + c + 1 : cb;     /* sunlit crest */
                csh = C_LAND + 8 + (c > 1 ? c - 1 : 0);     /* shore shadow */
                yy = land_cov[xx];
                if (yy >= ht) continue;
                land_cov[xx] = ht;
                {   /* one tight column: rows yy..ht-1 above the horizon, clipped once */
                    int ylo = VYR(HORIZON - 1), ya = yy, yb = ht;
                    u8 *d;
                    if (ylo - ya >= clip_y1) ya = ylo - clip_y1 + 1;
                    if (ylo - (yb - 1) < clip_y0) yb = ylo - clip_y0 + 1;
                    if (ya >= yb) continue;
                    if (ylo - (yb - 1) < dmin) dmin = ylo - (yb - 1);
                    if (ylo - ya > dmax) dmax = ylo - ya;
                    d = fb + (ylo - ya) * SCR_W + xx;
                    {
                        const u8 *t = tx + ((ya & 63) << 6);
                        u8 m = (u8)(cb - cs), b = (u8)cb;
                        for (yy = yb - ya; yy > 0; yy--, d -= SCR_W, t += 64)
                            *d = b - (*t & m);
                    }
                    d = fb + (ylo - (yb - 1)) * SCR_W + xx;
                    if (yb == ht) *d = cc;
                    for (yy = 0; yy < 1 + zm / 2 && yy < yb; yy++)
                        if (yy >= ya) fb[(ylo - yy) * SCR_W + xx] = csh;
                }
            }
        }
    }
    for (oi = dmin; oi <= dmax; oi++) dirty[oi] = 1;
}

/* ---------------------------------------------------------------- ships */
/* what happens on a ship: its guns firing (SH_FLASH 6), our shell bursting
   (8, merchants 40: she burns), a bomb (20) or a torpedo (30) striking -
   a column of water, a ball of fire, smoke drifting off */
static struct { u8 kind, t, last; s8 ofs; } sfx[MAX_SHIPS];
/* where the torpedo struck her, seen from here: the point on her keel line (ship_hit_at,
   % of the half length towards the bow) projected across the picture the way render_ship
   foreshortens the hull: offset from her middle in 1/128 of the drawn half length */
static int hit_ofs(u8 *ix, int idx)
{
    int asp = sin_a(ix[SH_HEAD] - ix[SH_BRG + 1]), lf = asp < 0 ? -asp : asp, o;
    if (lf < 36) lf = 36;
    o = (ship_hit_at[idx] * asp + ship_hit_b[idx] * cos_a(ix[SH_HEAD] - ix[SH_BRG + 1])) * 128 / 100 / lf;
    return o > 118 ? 118 : o < -118 ? -118 : o;   /* (b: abreast of her keel, end-on hits) */
}
static void ship_fx(u8 *ix, int xc, int left, int L, int wl, int mir, int h)
{
    int i = (int)(ix - ships[0]) / SH_SIZE, f = ix[SH_FLASH];
    double k = fx_pxr() / (W16(ix, SH_DIST) > 150 ? W16(ix, SH_DIST) : 150);
    if (f && f >= sfx[i].last && (f == 6 || f == 8 || f == 20 || f == 30 || f == 40)) {
        sfx[i].kind = f; sfx[i].t = 0; sfx[i].ofs = (s8)(rnd() % 61) - 30;
    }
    sfx[i].last = f;
    if (f && !title_mode) ix[SH_FLASH]--;
    if (!sfx[i].kind) return;
    {
        int kd = sfx[i].kind, t = sfx[i].t, life = kd == 6 ? 50 : kd == 30 ? 130 : kd == 20 ? 110 : 80;
        int ex = kd == 30 && ship_hit_at[i] != 127 ? xc + hit_ofs(ix, i) * L / 256   /* where the torpedo struck (his report) */
               : xc + sfx[i].ofs * L / 100, gy = wl - 1;
        u32 sd = i * 7919 + kd;
        if (kd == 6) {                      /* muzzle flash forward / aft, then a puff of smoke */
            int mx = ix[SH_TYPE] >= T_DESTROYER ? (mir ? left + L * 3 / 4 : left + L / 4) : xc;
            int my = wl - h / 3 - 2;
            if (t < 4) {
                int r = (int)(3 * k) + 2;
                fx_puff(mx, VYR(my), r, C_FIRE, 3, 0, sd + t);
                hline(mx - r * 2, mx + r * 2, VYR(my), C_FLASH);
            } else fx_puff(mx + (t - 4) / 4, VYR(my - (t - 4) / 5), (int)((2 + t * 0.12) * k) + 1, C_CLOUD + 2, 5, t * 5 > 230 ? 230 : t * 5, sd);
        } else {
            if (kd == 20 || kd == 30)       /* the column of water at her side */
                fx_column(ex, gy, (int)((kd == 30 ? 60 : 40) * k) + 3, (int)((kd == 30 ? 5 : 3.5) * k) + 1, t, life, sd);
            if (t < 14) {                   /* the burst: a ball of fire on the hull */
                int r = (int)((2 + t * (kd == 8 ? 0.5 : 0.9)) * k) + 1;
                fx_puff(ex, VYR(gy - r - (int)(2 * k)), r, C_FIRE + (t > 8 ? 1 : 0), 4, t > 9 ? (t - 9) * 40 : 0, sd + t);
            }
            if (t > 6) {                    /* black smoke rolling up */
                int a = t - 6, n;
                for (n = 0; n < 3; n++) {
                    int age = a - n * 8;
                    if (age < 0) continue;
                    fx_puff(ex + (int)(age * 0.25 * k), VYR(gy - (int)((4 + age * 0.45) * k)), (int)((2.5 + age * 0.12) * k) + 1,
                            C_FIRE + 5, 3, age * 3 > 230 ? 230 : age * 3, sd + n * 17);
                }
            }
        }
        if (!title_mode && !paused && ++sfx[i].t >= life) sfx[i].kind = 0;
    }
}

/* a hit ship burns (fire.asm): two fires while damaged, three as she sinks;
   merchants burn round the torpedo's impact point.  Flames flicker on deck
   and are cut at the waterline as she goes down, black smoke rolls up and
   drifts off with the wind; once the deck is under, only smoke is left. */
static void ship_burn(u8 *ix, int left, int L, int wl, int ch, int off)
{
    static const u8 sf_k[4] = {0, 12, 52, 32};
    int n, b, seed, fh, tw, base, idx = (int)(ix - ships[0]) / SH_SIZE;
    double k = fx_pxr() / (W16(ix, SH_DIST) > 150 ? W16(ix, SH_DIST) : 150);
    if (ix[SH_SINK]) n = 3; else if (ix[SH_GUN] && ix[SH_TYPE] != T_HOSP) n = 2; else return;
    if (ship_hit_at[idx] != 127) {      /* round the torpedo's impact point, on every ship type (EP 290) */
        int hx = 128 + hit_ofs(ix, idx);
        seed = (hx - 30) & 255;
        if (hx - 30 < 0) seed = 0;
        if (hx + 30 > 255) seed = 255 - 52 - 8;
    } else if (ix[SH_TYPE] < T_DESTROYER) { int f = ix[SH_PING] ? ix[SH_PING] : 128; seed = (f >> 1) + (f >> 2); }
    else seed = (idx & 31) + 64;
    fh = ch / 4 + 2;
    tw = 1 + ch / 24;
    base = wl - 1 - ch / 4 + off;           /* on deck; sinking, the deck goes down with her */
    for (b = 1; b <= n; b++) {
        int x = left + L * ((sf_k[b] + seed) & 255) / 256, a;
        u32 sd = idx * 131 + b * 977;
        /* smoke first, the flames in front of it */
        for (a = 0; a < 7; a++) {
            int age = (int)((frame_cnt / 2 + a * 20 + b * 5) % 140);
            int r = (int)((2.5 + age * 0.13) * k) + 1;
            int sx = x + (int)(age * (0.14 + 0.06 * sea_state) * k), sy = base - fh / 2 - (int)((2 + age * 0.42) * k);
            if (sy < 4) continue;
            fx_puff(sx, VYR(sy), r, C_FIRE + 5 + (age > 70), 3, age * 3 / 2 > 190 ? 190 : age * 3 / 2, sd + age / 9);
        }
        /* the flames die at the same sinking depth in every view (about a third
           of the hull under water, like the EP), not by pixels: then only smoke */
        if (ix[SH_SINK] < 85) {
            int y0 = clip_y1, fb0 = base < wl - 2 ? base : wl - 2;
            clip_y1 = VYR(wl - 1);             /* nothing burns under water */
            if (clip_y1 > y0) clip_y1 = y0;
            fx_flames(x, VYR(fb0), tw * 2, fh, sd);
            clip_y1 = y0;
        }
    }
}

/* the near coast (coast.asm): every land cell within 2.6 km is drawn on the
   horizon as two mounds, as wide as the cell looks from here and taller the
   closer it is, so a coast ahead is seen before the boat runs onto it; and
   Grand Harbour from the sea within 4 km: breakwater, lighthouse, Fort
   St Elmo, the houses of Valletta, the dome, a spire, the dockyard cranes */
static int coast_at(int32_t dx, int32_t dy, u32 range, int *xc, int *d8)
{
    u32 d = approx_dist(dx, dy);
    u16 brg;
    if (d > range) return 0;
    brg = atan2_16(dx, dy);
    if (abs((s16)(brg - view_brg)) > 0x3000) return 0;
    *xc = brg_x(brg);
    *d8 = d / 8 < 30 ? 30 : d / 8;
    return 1;
}
static short hbuf[SCR_W];
static void mound(int xc, int w, int hh, int c, int seed)
{
    /* a rounded hill into the height buffer: smooth shoulders, a rugged crest
       fixed to the land cell (fixed point, a table for the crest: no sin per column) */
    int W = w + hh, x, x0 = xc - W, x1 = xc + W;
    int32_t du = (1024 << 8) / W;
    (void)c;
    if (x0 < clip_x0) x0 = clip_x0;
    if (x1 >= clip_x1) x1 = clip_x1 - 1;
    for (x = x0; x <= x1; x++) {
        int32_t u = ((x - xc) * du) >> 8, e;
        int ht;
        if (u <= -1024 || u >= 1024) continue;
        e = 1024 - (u * u >> 10);
        e = (e * e >> 10) * (3072 - 2 * e) >> 10;
        ht = (int)((int32_t)hh * e * (922 + crest_t[(u * 2 + seed * 97) & 4095]) >> 20);
        if (ht > hbuf[x]) hbuf[x] = ht;
    }
}
static void mound_paint(int c)
{
    /* one pass over the buffer: faces turned west are sunlit, east faces in shadow,
       steep sunny faces brightest; scrub and terraces in rows */
    int x, dmin = VYR(HORIZON - 1);
    for (x = clip_x0; x < clip_x1; x++) {
        int ht = hbuf[x], yy, sl, base, alt, crest, shore = 1 + (zoom ? 2 : 0);
        const u8 *tx = scrub_t + (x & 63);
        if (ht <= 0) continue;
        sl = (x + 2 < clip_x1 ? hbuf[x + 2] : ht) - (x - 2 >= clip_x0 ? hbuf[x - 2] : ht);
        base = sl > 2 ? C_LAND + c - 1 : sl >= 0 ? C_LAND + c : sl > -3 ? C_LAND + 8 + c - 1 : C_LAND + 8 + c;
        alt = base + (base < C_LAND + 8 ? 8 : -1);
        crest = sl >= 0 ? C_LAND + c - 2 : base;
        if (ht > HORIZON - 4) ht = HORIZON - 4;
        if (ht > land_cov[x]) land_cov[x] = ht;
        {
            int ylo = VYR(HORIZON - 1), yb = ht;
            u8 *d = fb + ylo * SCR_W + x;
            if (ylo - (yb - 1) < clip_y0) yb = ylo - clip_y0 + 1;
            if (ylo - (yb - 1) < dmin) dmin = ylo - (yb - 1);
            {
                const u8 *t = tx;
                u8 m = (u8)(base - alt), b = (u8)base;     /* alt = base + 8 or base - 1: both fit a byte mask trick */
                if (alt == base - 1) for (yy = yb; yy > 0; yy--, d -= SCR_W, t += 64) *d = b - *t;
                else for (yy = yb; yy > 0; yy--, d -= SCR_W, t += 64) *d = b + (*t << 3);
                (void)m;
            }
            if (yb == ht) d[SCR_W] = crest;
            for (yy = 0; yy < shore && yy < yb; yy++) fb[(ylo - yy) * SCR_W + x] = C_LAND + 8 + c - 1;
        }
    }
    for (x = dmin; x <= VYR(HORIZON - 1); x++) dirty[x] = 1;
}
/* Grand Harbour from the sea, to scale (EP 239, his wish "élethűbb dokk"), left to right:
   Fort Ricasoli's long low wall, the breakwater light, the entrance with Fort St Angelo
   deep inside, St Elmo light and Fort St Elmo's bastion, then Valletta on its bastions:
   houses, the Carmelite dome, St Paul's spire, the co-cathedral's two belfries.
   EP 240: 63 blocks, 1.6 km (Ricasoli, breakwater light, St Angelo, St Elmo, Valletta,
   the Carmelite dome, St Paul's spire, St John's towers, Floriana, the dockyard crane).
   Units 16 m wide, 4 m high (drawn the same size, as the EP); the mark (St Angelo) is at unit 28. */
enum { HK_WALL, HK_LIGHT, HK_GAP, HK_FAR, HK_FART, HK_TOWER, HK_CRANE, HK_HOUSE, HK_DOME, HK_SPIRE, HK_BELF };
static const u8 hb_el[][3] = {
    {2, 1, HK_WALL}, {3, 2, HK_WALL}, {4, 3, HK_WALL}, {1, 4, HK_TOWER}, {4, 3, HK_WALL}, {2, 4, HK_WALL},
    {1, 2, HK_WALL}, {3, 1, HK_WALL}, {1, 3, HK_WALL}, {1, 6, HK_LIGHT}, {1, 2, HK_WALL}, {2, 0, HK_GAP},
    {1, 3, HK_FAR}, {2, 5, HK_FAR}, {1, 7, HK_FART}, {1, 8, HK_FART}, {1, 7, HK_FART}, {2, 5, HK_FAR},
    {1, 3, HK_FAR}, {2, 0, HK_GAP}, {1, 2, HK_WALL}, {1, 7, HK_LIGHT}, {2, 1, HK_WALL}, {1, 2, HK_WALL},
    {2, 3, HK_WALL}, {4, 4, HK_WALL}, {1, 6, HK_WALL}, {2, 4, HK_WALL}, {1, 5, HK_WALL}, {2, 6, HK_WALL},
    {1, 8, HK_WALL}, {2, 9, HK_WALL}, {1, 10, HK_WALL}, {2, 9, HK_WALL}, {1, 11, HK_HOUSE}, {1, 13, HK_HOUSE},
    {1, 15, HK_HOUSE}, {1, 16, HK_DOME}, {1, 15, HK_HOUSE}, {1, 13, HK_HOUSE}, {2, 10, HK_HOUSE}, {1, 11, HK_HOUSE},
    {2, 10, HK_HOUSE}, {1, 12, HK_HOUSE}, {1, 14, HK_HOUSE}, {1, 20, HK_SPIRE}, {1, 14, HK_HOUSE}, {2, 10, HK_HOUSE},
    {1, 9, HK_HOUSE}, {2, 10, HK_HOUSE}, {1, 14, HK_HOUSE}, {1, 15, HK_BELF}, {2, 11, HK_HOUSE}, {1, 15, HK_BELF},
    {1, 14, HK_HOUSE}, {2, 9, HK_HOUSE}, {2, 8, HK_HOUSE}, {3, 5, HK_HOUSE}, {1, 4, HK_HOUSE}, {2, 5, HK_HOUSE},
    {2, 0, HK_GAP}, {2, 3, HK_WALL}, {1, 10, HK_CRANE}};
static void hcol(int x, int h, int c)              /* one column of a building, h rows above the horizon */
{
    int yy, ylo = VYR(HORIZON - 1);
    if (x < clip_x0 || x >= clip_x1 || h <= 0) return;
    if (h > HORIZON - 4) h = HORIZON - 4;
    for (yy = 0; yy < h; yy++) {
        int y = ylo - yy;
        if (y < clip_y0) break;
        fb[y * SCR_W + x] = c;
        dirty[y] = 1;
    }
    if (h > land_cov[x]) land_cov[x] = h;
}
static void hpix(int x, int yy, int c)             /* a detail pixel yy rows above the horizon */
{
    int y = VYR(HORIZON - 1) - yy;
    if (x < clip_x0 || x >= clip_x1 || y < clip_y0 || yy < 0) return;
    fb[y * SCR_W + x] = c;
}
static void harbour_draw(int zm, u16 port_x, u16 port_y)
{
    int xc, d8, k, night = is_night(), u0;
    int32_t pw, ph, x;                    /* 1/256 pixel per unit across, per unit up */
    if (!coast_at((int32_t)port_x - sub_x, (int32_t)port_y - sub_y, 6000, &xc, &d8)) return;
    pw = (int32_t)16 * 10432 * zm * 13 / 10 / d8;  /* 40.75 px per m at d8 = 1, x256; 1.3 x wide, and a */
    ph = pw / 2;                                /* 4 m height unit 2/3 of a width unit: 2.7 x high */
    if (pw < 64) return;                  /* under a quarter pixel a unit: too far to matter */
    x = (int32_t)xc * 256 - 28 * pw;
    u0 = (int)(pw >> 8); if (u0 < 1) u0 = 1;
    for (k = 0; k < (int)(sizeof hb_el / sizeof hb_el[0]); k++) {
        int kind = hb_el[k][2], xa = (int)(x >> 8), xb = (int)((x + hb_el[k][0] * pw) >> 8), xx;
        int H = (int)(hb_el[k][1] * ph >> 8), w = xb - xa;
        int lit = night ? C_LAND + 15 : C_LAND + 3, sh = night ? C_LAND + 15 : C_LAND + 11, dk = night ? C_LAND + 15 : C_LAND + 14;
        if (hb_el[k][1] && H < 1) H = 1;
        if (w < 1) w = 1;
        for (xx = 0; xx < w; xx++) {
            int X = xa + xx, h = H, c = lit;
            int t256 = xx * 256 / w;
            switch (kind) {
            case HK_GAP: h = 0; break;
            case HK_WALL: {               /* rampart: battered faces at both ends, shadowed east end */
                int sl = w / 8 + 1;
                if (xx < sl) h = H * (xx + 1) / (sl + 1) + H / 3;
                if (xx >= w - sl) { h = H * (w - xx) / (sl + 1) + H / 3; c = sh; }
                if (h > H) h = H;
                break; }
            case HK_FAR: case HK_FART:    /* St Angelo across the harbour: hazier */
                c = night ? C_LAND + 15 : C_LAND + 1;
                if (kind == HK_FAR && (xx < w / 6 || xx >= w - w / 6)) h = H * 3 / 4;
                if (kind == HK_FART && (xx < w / 4 || xx >= w - w / 4)) h = H * 2 / 3;
                break;
            case HK_TOWER: if (t256 > 170) c = sh; break;
            case HK_CRANE:                /* dockyard crane: a mast and its jib */
                h = (t256 > 100 && t256 < 156) ? H : 0;
                break;
            case HK_LIGHT:                /* slim white tower */
                if (t256 < 80 || t256 > 176) h = H / 5; else c = night ? C_LAND + 15 : C_LAND + 0;
                break;
            case HK_HOUSE: {              /* houses a third of a unit wide, roofs stepping, a shadow between */
                int hw = (int)(pw / 3 >> 8), seg, sx;
                if (hw < 2) hw = 2;
                seg = xx / hw + k * 7; sx = xx % hw;
                h = H - (int)(((seg * 37) % 5 == 0 ? ph * 3 / 2 : (seg * 37) % 3 == 0 ? ph / 2 : (seg * 37) % 7 == 1 ? ph : 0) >> 8);
                if (h < 1) h = 1;
                if (sx == hw - 1) c = sh;
                break; }
            case HK_DOME: {               /* drum to 60 %, then the dome */
                int drum = H * 6 / 10, r = H - drum, dx = (t256 - 128) * w / 256;
                int rw = w / 2 > 0 ? w / 2 : 1, hh2;
                hh2 = r * r - (dx * dx * r * r) / (rw * rw);
                h = drum + (hh2 > 0 ? (int)sqrt((double)hh2) : 0);
                c = night ? C_LAND + 15 : t256 > 160 ? C_LAND + 13 : C_LAND + 5;
                if (h > drum + 1 || t256 < 40 || t256 > 216) { if (h <= drum) c = t256 > 160 ? sh : lit; }
                else c = t256 > 160 ? sh : lit;
                break; }
            case HK_SPIRE: {              /* tower to 45 %, then a slender spire */
                int base = H * 45 / 100, ad = t256 > 128 ? t256 - 128 : 128 - t256;
                h = base + (H - base) * (128 - ad) / 128;
                if (t256 > 140) c = sh;
                break; }
            case HK_BELF: {               /* square belfry, small pyramid cap */
                int cap = H / 6 + 1, ad = t256 > 128 ? t256 - 128 : 128 - t256;
                h = H - cap + cap * (128 - ad) / 128;
                if (t256 > 160) c = sh;
                break; }
            }
            hcol(X, h, c);
        }
        if (!night && kind == HK_LIGHT && H > 2) hpix(xa + w / 2, H, C_LAND + 15);       /* lantern */
        if (kind == HK_CRANE) {          /* the jib reaching out over the water to the right */
            int jl = (int)(2 * pw >> 8), j;
            for (j = 0; j < jl; j++) { hpix(xa + w / 2 + j, H - 1, night ? C_LAND + 15 : C_LAND + 12); hpix(xa + w / 2 + j, H - 2 - (jl - j) / 4, night ? C_LAND + 15 : C_LAND + 12); }
        }
        if (kind >= HK_HOUSE) {          /* Valletta stands on its bastions: the lower rows are the wall */
            int hb2 = (int)(7 * ph >> 8), yy;
            if (hb2 > H * 7 / 10) hb2 = H * 7 / 10;
            for (xx = 0; xx < w; xx++) for (yy = 0; yy < hb2; yy++) hpix(xa + xx, yy, night ? C_LAND + 15 : (yy == hb2 - 1 ? C_LAND + 1 : C_LAND + 4));
            if (!night && u0 >= 2 && kind == HK_HOUSE)                                   /* windows above it */
                for (yy = hb2 + 2; yy < H - 2; yy += 3)
                    for (xx = 1; xx < w - 1; xx += 2) hpix(xa + xx, yy, dk);
        }
        if (!night && kind == HK_WALL && u0 >= 2 && H > 6) {                            /* embrasures, masonry courses, the sea-washed foot */
            int yy;
            for (xx = 2; xx < w - 2; xx += 4) hpix(xa + xx, H - 3, dk);
            for (yy = 3; yy < H - 4; yy += 4) for (xx = 1 + (yy & 4); xx < w - 1; xx += 9) hpix(xa + xx, yy, C_LAND + 5);
            for (xx = 0; xx < w; xx++) hpix(xa + xx, 0, C_LAND + 12);
        }
        if (!night && kind == HK_WALL && H > 2) for (xx = 0; xx < w; xx++) hpix(xa + xx, H - 1 - (xx < w / 8 + 1 || xx >= w - w / 8 - 1 ? 9999 : 0), C_LAND + 1);   /* cornice */
        x += hb_el[k][0] * pw;
    }
}

#define NEAR_R 3900               /* near coast cells drawn within this range (m) */
static void coast_draw(void)
{
    static const u16 kt[4] = {0, 1200, 2250, 3750};
    int i, j, zm = zoom ? 4 : 1, cx0 = ((int32_t)sub_x - NEAR_R) >> 10, cy0 = ((int32_t)sub_y - NEAR_R) >> 10;
    int nx = (((int32_t)sub_x + NEAR_R) >> 10) - cx0 + 1, ny = (((int32_t)sub_y + NEAR_R) >> 10) - cy0 + 1;   /* every cell within reach (EP 238: the harbour's south shore was missing) */
    if ((sub_depth >> 8) >= 15) return;
    if (!crest_t[1]) crest_init();
    memset(hbuf, 0, sizeof hbuf);
    for (j = 0; j < ny; j++)
        for (i = 0; i < nx; i++) {
            int cx = cx0 + i, cy = cy0 + j, t, xc, d8, w, hh, c;
            if (cx < 0 || cy < 0 || cx > 63 || cy > 63) continue;
            t = (L_land_map[cy * 16 + (cx >> 2)] >> ((cx & 3) * 2)) & 3;
            if (!t) continue;
            if (!coast_at((int32_t)cx * 1024 + 512 - sub_x, (int32_t)cy * 1024 + 512 - sub_y, NEAR_R, &xc, &d8)) continue;
            w = 20862 / d8 * zm;                 /* half width (PC pixels) */
            hh = kt[t] / d8 * zm * 2;
            if (hh > 68) hh = 68;
            if (hh < 2) hh = 2;
            c = 7;
            {   /* a near cell is wide: a row of hills, never one flat-topped block */
                int hw = hh * 2 + 6, n = w * 2 / hw + 1, k;
                if (n > 6) n = 6;
                for (k = 0; k < n; k++) {
                    int sd = cx * 7 + cy * 13 + k * 5, x = xc - w + (2 * w * k + w) / n;
                    int h2 = hh * (70 + (sd * 37 % 31)) / 100;
                    mound(x, (w / n > hw ? hw : w / n) + 2, h2, c, sd);
                }
            }
        }
    mound_paint(7);
    harbour_draw(zm, PORT_X, PORT_Y);
    if (sp_harbour()) harbour_draw(zm, 10300, 6300);   /* the enemy harbour of the special operations: the same list (EP 303) */

}

/* lighthouses at night (EP 281): a flashing light on its own small tongue of land, so a light never
   stands over the water; seen to 22 km (in fog only as far as the coast), hidden behind nearer land */
static void draw_lights(void)
{
    int i, zm = zoom ? 4 : 1;
    u32 range;
    if (!is_night() || (sub_depth >> 8) >= 15) return;
    range = fog >= 2 ? (u32)cur_vis * 4 : 22000;
    if (range > 22000) range = 22000;
    for (i = 0; i < LIGHT_N; i++) {
        const lighthouse_t *l = &light_tab[i];
        s16 dx, dy;
        u32 d;
        int xc, hy, hw, x, ylo = VYR(HORIZON - 1), hid;
        if (!light_side_on(i)) continue;
        dx = dsub(l->x, sub_x); dy = dsub(l->y, sub_y);
        d = approx_dist(dx, dy);
        if (d > range) continue;
        if (d < 150) d = 150;
        if (abs((s16)(atan2_16(dx, dy) - view_brg)) > 0x3000) continue;
        xc = brg_x(atan2_16(dx, dy));
        if (xc < clip_x0 - 20 || xc >= clip_x1 + 20) continue;
        hy = (int)((u32)l->elev * 652 * zm / d);          /* rows above the horizon, the land's scale */
        if (hy < 2) hy = 2;
        if (hy > HORIZON - 8) hy = HORIZON - 8;
        (void)hid;      /* a light stands on the shore facing us: it shows against the island's own hills */
        if (xc >= clip_x0 && xc < clip_x1 && land_cov[xc] > 2 && land_cov[xc] + 1 < hy) hy = land_cov[xc] + 1;   /* on the ridge, not over it */
        /* the tongue of land: from the horizon up to the light, dark like the night coast */
        hw = 4 + (int)(40000 / d) * zm;
        if (hw > 16 * zm) hw = 16 * zm;
        for (x = xc - hw; x <= xc + hw; x++) {
            int ht = hy * (hw - abs(x - xc) / 2) / hw, yy;
            if (x < clip_x0 || x >= clip_x1 || ht <= land_cov[x]) continue;
            for (yy = land_cov[x]; yy < ht; yy++) { int y = ylo - yy; if (y >= clip_y0 && y < clip_y1) { fb[y * SCR_W + x] = C_LAND + 7 + 8 * ((x - xc) > 0); dirty[y] = 1; } }
            land_cov[x] = ht;
        }
            if (!light_lit(i)) continue;
        {   /* the light: a bright core, a warm halo when it is near */
            int y = ylo - hy - 1, r = d < 3000 ? 2 : d < 9000 ? 1 : 0, a, b;
            for (b = -r - 1; b <= r + 1; b++) for (a = -r - 1; a <= r + 1; a++) {
                int px = xc + a, py = y + b, dd = a * a + b * b;
                if (px < clip_x0 || px >= clip_x1 || py < clip_y0 || py >= clip_y1) continue;
                if (dd <= r * r) fb[py * SCR_W + px] = C_FLASH;
                else if (dd <= (r + 1) * (r + 1) && r) fb[py * SCR_W + px] = C_FIRE;
                else continue;
                dirty[py] = 1;
            }
            if (!r) { pset(xc, y, C_FLASH); if (xc + 1 < clip_x1) pset(xc + 1, y, C_FLASH); }
        }
    }
}

static u8 spr_top[SPR_N][SPR_W], spr_top_ok[SPR_N];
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
    if (ix[SH_TYPE] == T_SCHOONER) spr = sc_spr(ix);    /* EP 299 */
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
            {   /* per column: sprite column and the swell offset (fixed point, no floats per pixel) */
                static short cx_t[1280], cdy[1280];
                static int ry_t[400];
                int x0 = left < clip_x0 ? clip_x0 - left : 0, x1 = left + L > clip_x1 ? clip_x1 - left : L, i;
                int cy0 = clip_y0 - VIEW_Y, cy1 = clip_y1 - VIEW_Y;
                if (x1 > 1280) x1 = 1280;
                if (ch > 400) ch = 400;
                {
                    int32_t sx = (int32_t)(((int64_t)x0 * spr_w[spr] << 16) / L), dsx = (int32_t)(((int32_t)spr_w[spr] << 16) / L);
                    int32_t yv = (int32_t)((bob + pitch * (x0 - L / 2)) * 65536), dyv = (int32_t)(pitch * 65536);
                    for (i = x0; i < x1; i++, sx += dsx, yv += dyv) {
                        int c2 = sx >> 16;
                        cx_t[i] = mir ? spr_w[spr] - 1 - c2 : c2;
                        cdy[i] = (short)(yv >> 16);
                    }
                }
                for (j = 0; j < ch; j++) ry_t[j] = (SPR_H - spr_h[spr] + j * spr_h[spr] / ch) * SPR_W;
                if (!spr_top_ok[spr]) {      /* first opaque row of each sprite column */
                    int a2, b2;
                    spr_top_ok[spr] = 1;
                    for (a2 = 0; a2 < SPR_W; a2++) {
                        for (b2 = SPR_H - spr_h[spr]; b2 < SPR_H && !spr_data[spr][b2 * SPR_W + a2]; b2++) ;
                        spr_top[spr][a2] = b2 - (SPR_H - spr_h[spr]);
                    }
                }
                for (i = x0; i < x1; i++) {
                    const u8 *col = spr_data[spr] + cx_t[i];
                    int ty = y0 + cdy[i], jb = (spr_top[spr][cx_t[i]] * ch) / spr_h[spr], je = ch;
                    u8 *q;
                    if (ty + je > wl) je = wl - ty;
                    if (ty + je > cy1) je = cy1 - ty;
                    if (jb > 0) jb--;
                    if (ty + jb < cy0) jb = cy0 - ty;
                    if (ty < 0 && -ty > jb) jb = -ty;
                    q = fb + (VIEW_Y + ty + jb) * SCR_W + left + i;
                    for (j = jb; j < je; j++, q += SCR_W) {
                        u8 c = col[ry_t[j]];
                        if (c) *q = c;
                    }
                }
            }
        }
    }
    /* bow wave and wake on the waterline */
    if (h >= 10 && S16(ix, SH_SPD) > 0x200 && ix[SH_STATE] != ST_SINK) {
        int wx = mir ? left + L : left;
        hline(wx - 3, wx + 3, VYR(wl - 1), C_FOAM);
    }
    if (!title_mode) ship_burn(ix, left, L, wl, h * 3 * spr_h[spr] / (2 * SPR_H), off);
    ship_fx(ix, xc, left, L, wl, mir, h);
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
    static const u8 tsk2[5] = {1, 4, 8, 16, 32};
    double f = title_mode ? 0 : tick_acc * tsk2[time_scale % 5] / 24.0;
    fx_torps_draw(f > 1 ? 1 : f);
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
    {   /* right group: [depth] [D:dock] X1/X4; the dock's distance and bearing only with the
           chart aid and at periscope depth or above, like the EP ("HÍD 042° D:196 M 227° X1") */
        const char *zs = zoom ? "X4" : "X1";
        char dk[32];
        int x = 528;
        dk[0] = 0;
        if (aid_map && d <= 14) {
            void port_str(char *b);
            strcpy(dk, S(s_dock));
            port_str(dk + strlen(dk));
            x = 604 - text_w(zs, 2);
        }
        text_sh(x, VYR(28), zs, C_WHITE, C_BLACK, 2);
        if (dk[0]) { x -= 14 + text_w(dk, 2); text_sh(x, VYR(28), dk, C_YELLOW, C_BLACK, 2); }
        if (d >= 6) {
            sprintf(t, "%d M", d);
            if (dk[0]) x -= 14 + text_w(t, 2); else x = 400;
            text_sh(x, VYR(28), t, C_WHITE, C_BLACK, 2);
        }
        sprintf(t, "%03u%c", deg_from_byte(view_brg >> 8), CH_DEG);   /* the bearing, moved left if the group is long */
        x -= 14 + text_w(t, 2);
        text_sh(x < 288 ? x : 288, VYR(28), t, C_WHITE, C_BLACK, 2);
    }
}

/* ---------------------------------------------------------------- sea */
/* THEDEEP.SEA (tools/mksea.py): 512x512 shade texture (0..191 light, 192+ crest
   foam rank) and its light-only mips 256, 128, 64.  Each sea row samples one
   texture row through a colour table built for that row (distance haze, wave
   contrast by sea state, foam above a rank).  Near rows are magnified, so they
   are sampled every second pixel; far rows use the smaller mips. */
#define ST_N 512
static u8 *sea_mip[4];
static u8 sea_lut[VIEW_H - HORIZON][256];
static int lut_ss = -1, lut_zm = -1;
static u8 sea_fallback[64 * 64];
static void sea_load(void);
void sea_test(void) { sea_load(); }
static void sea_load(void)
{
    static int done;
    FILE *f;
    char mg[6];
    int l;
    if (done) return;
    done = 1;
    f = fopen("THEDEEP.SEA", "rb");
    if (f && fread(mg, 1, 6, f) == 6 && !memcmp(mg, "TDSEA1", 6)) {
        for (l = 0; l < 4; l++) {
            int n = (ST_N >> l) * (ST_N >> l);
            sea_mip[l] = malloc(n);
            if (!sea_mip[l] || fread(sea_mip[l], 1, n, f) != (size_t)n) { while (l >= 0) { free(sea_mip[l]); sea_mip[l--] = NULL; } break; }
        }
    }
    if (f) fclose(f);
    if (!sea_mip[0]) {   /* no file (or short): a flat sea, as big as the largest level is indexed */
        u8 *flat = malloc(ST_N * ST_N);
        if (!flat) { memset(sea_fallback, 96, sizeof sea_fallback); flat = sea_fallback; }
        else memset(flat, 96, ST_N * ST_N);
        for (l = 0; l < 4; l++) sea_mip[l] = flat;
    }
}
static int sea_reff(int r) { return zoom ? r / 4 : r; }
static void sea_luts(void)
{
    static const u8 amp_t[4] = {16, 24, 34, 46};
    static const u8 foam_t[4] = {64, 54, 32, 12};
    int r, v;
    if (lut_ss == sea_state && lut_zm == zoom) return;
    lut_ss = sea_state; lut_zm = zoom;
    for (r = 0; r < VIEW_H - HORIZON; r++) {
        int re = sea_reff(r + 1), base = re * N_SEA / (VIEW_H - HORIZON), ra = zoom ? r + 1 : re;
        int amp = amp_t[sea_state & 3] * (ra < 50 ? 20 + ra : 70) / 70, ft = foam_t[sea_state & 3];
        for (v = 0; v < 256; v++) {
            int c;
            if (v >= 192) {
                if (v - 192 >= ft + 5) { sea_lut[r][v] = v - 192 >= ft + 20 || re < 6 ? C_SPLASH : C_FOAM; continue; }
                c = v - 192 >= ft ? 0 : base - (70 * amp >> 7);
            } else c = base + ((96 - v) * amp >> 6);
            if (c < 0) c = 0;
            if (c > N_SEA - 1) c = N_SEA - 1;
            sea_lut[r][v] = C_SEA + c;
        }
    }
}

/* sea row inner loops: dst, n, texture row, colour table, U, dU (texel index
   in the top 'bits' of U), shift = 32 - bits */
#if defined(__DJGPP__)
static u8 *sp_end; static u32 sp_du;   /* absolute: the asm moves esp */
#endif
static void span1(u8 *d, int n, const u8 *row, const u8 *lut, u32 U, u32 dU, int sh)
{
#if defined(__DJGPP__)
    if (n <= 0) return;
    sp_end = d + n; sp_du = dU;
    __asm__ __volatile__(
        "pushl %%ebp\n\t"
        "movl %6, %%ebp\n\t"
        "1:\n\t"
        "movl %%edx, %%eax\n\t"
        "shrl %%cl, %%eax\n\t"
        "movzbl (%%esi,%%eax), %%eax\n\t"
        "movb (%%ebx,%%eax), %%al\n\t"
        "movb %%al, (%%edi)\n\t"
        "incl %%edi\n\t"
        "addl %%ebp, %%edx\n\t"
        "cmpl %5, %%edi\n\t"
        "jb 1b\n\t"
        "popl %%ebp\n\t"
        : "+D"(d), "+d"(U)
        : "S"(row), "b"(lut), "c"(sh), "m"(sp_end), "m"(sp_du)
        : "eax", "memory", "cc");
#else
    while (n-- > 0) { *d++ = lut[row[U >> sh]]; U += dU; }
#endif
}
#if defined(__DJGPP__)
/* n samples, each written to 2 pixels; 2 samples (one dword) per loop; the
   shift is an immediate (one copy per texture size), so ecx is free */
#define SPAN2(NAME, SH) \
static void NAME(u8 *d, int n, const u8 *row, const u8 *lut, u32 U, u32 dU) \
{ \
    sp_end = d + (n & ~1) * 2; sp_du = dU; \
    if (n >= 2) __asm__ __volatile__( \
        "pushl %%ebp\n\t" \
        "movl %5, %%ebp\n\t" \
        "1:\n\t" \
        "movl %%edx, %%eax\n\t" \
        "shrl $" #SH ", %%eax\n\t" \
        "addl %%ebp, %%edx\n\t" \
        "movl %%edx, %%ecx\n\t" \
        "shrl $" #SH ", %%ecx\n\t" \
        "addl %%ebp, %%edx\n\t" \
        "movzbl (%%esi,%%eax), %%eax\n\t" \
        "movzbl (%%esi,%%ecx), %%ecx\n\t" \
        "movb (%%ebx,%%eax), %%al\n\t" \
        "movb (%%ebx,%%ecx), %%ah\n\t" \
        "movb %%ah, %%cl\n\t" \
        "movb %%cl, %%ch\n\t" \
        "movb %%al, %%ah\n\t" \
        "shll $16, %%ecx\n\t" \
        "orl %%eax, %%ecx\n\t" \
        "movl %%ecx, (%%edi)\n\t" \
        "addl $4, %%edi\n\t" \
        "cmpl %4, %%edi\n\t" \
        "jb 1b\n\t" \
        "popl %%ebp\n\t" \
        : "+D"(d), "+d"(U) \
        : "S"(row), "b"(lut), "m"(sp_end), "m"(sp_du) \
        : "eax", "ecx", "memory", "cc"); \
    if (n & 1) { u8 c = lut[row[U >> SH]]; d[0] = d[1] = c; } \
}
SPAN2(span2_9, 23)
SPAN2(span2_8, 24)
SPAN2(span2_7, 25)
SPAN2(span2_6, 26)
static void span2(u8 *d, int n, const u8 *row, const u8 *lut, u32 U, u32 dU, int sh)
{
    if (n <= 0) return;
    switch (sh) {
    case 23: span2_9(d, n, row, lut, U, dU); break;
    case 24: span2_8(d, n, row, lut, U, dU); break;
    case 25: span2_7(d, n, row, lut, U, dU); break;
    default: span2_6(d, n, row, lut, U, dU); break;
    }
}
#else
static void span2(u8 *d, int n, const u8 *row, const u8 *lut, u32 U, u32 dU, int sh)
{
    while (n-- > 0) { u8 c = lut[row[U >> sh]]; d[0] = d[1] = c; d += 2; U += dU; }
}
#endif
/* visible span of a view row (the eyepiece housing covers the rest) */
static void row_span(int y, int *x0, int *x1)
{
    *x0 = 0; *x1 = 640;
    if (cur_shape == VS_PERI && !title_mode) { int m = peri_m[y] - 2; if (m > 0) { *x0 = m; *x1 = 640 - m; } }
    else if (cur_shape == VS_BINO) { int hw = bino_m[y]; *x0 = BINO_C1 - hw - 1; *x1 = BINO_C2 + hw + 2; if (hw <= 0) *x0 = *x1 = 320; }
    *x0 &= ~7; *x1 = (*x1 + 7) & ~7;       /* whole 8-pixel blocks (view_motion) */
    if (*x0 < 0) *x0 = 0;
    if (*x1 > 640) *x1 = 640;
}
/* ---------------------------------------------------------------- rain (fog 3): short slanted
   streaks on the bridge, in the periscope and the binoculars; light grey by day, dim grey at
   night.  Drawn right after the sky and the sea, so they show over those only (EP 293).  Not in the outside view or on the hydrophone (as on the EP and the Amiga). */
static void rain_draw(void)
{
    int i, k, night = clk_hour < 6 || clk_hour >= 19, c = night ? C_DGREY : C_LGREY;
    if (fog != 3 || title_mode) return;
    for (i = 0; i < 30; i++) {
        u32 h = (u32)i * 2654435761u;
        int len = zoom ? 18 : 10 + (h >> 7 & 7);
        int x = (int)((h >> 3) % 700) - 30 + (frame_cnt * 3 + i * 17) % 40;
        int y = (int)((h >> 13) % (VIEW_H + 40) + frame_cnt * (zoom ? 22 : 14) + i * 7) % (VIEW_H + 40) - 30;
        for (k = 0; k < len; k++) {
            int yy = y + k, xx = x - k / 3;
            if (yy >= 0 && yy < VIEW_H && xx >= 0 && xx < 640 && ((k + i) & 3) != 3) fb[VYR(yy) * SCR_W + xx] = c;
        }
    }
}

static void sky_sea(void)
{
    int y, x;
    u32 t = frame_cnt * (6 + sea_state * 3);
    int zf = zoom ? 4 : 1;
    sea_load();
    sea_luts();
    PM(0);
    draw_sky();
    PM(2);
    for (y = HORIZON; y < VIEW_H; y++) {
        int r = y - HORIZON + 1, x0, x1, lvl, sz, msk;
        u32 z = 196608u * zf / (r + 2 * zf);                     /* distance of this row */
        u32 du = z / (32 * zf), dv = z / (32 * (r + 2 * zf));    /* 1/256 texel per pixel / per row */
        u32 v, u;
        const u8 *row, *lut = sea_lut[r - 1];
        u8 *p = fb + VYR(y) * SCR_W;
        row_span(y, &x0, &x1);
        dirty[VYR(y)] = 1;
        if (r <= 1) { memset(p + x0, C_SEA + 1, x1 - x0); continue; }
        {   /* every row is sampled once per 2 pixels: mip for that step */
            u32 s = du * 2 > dv / 2 ? du * 2 : dv / 2;
            lvl = s < 384 ? 0 : s < 768 ? 1 : s < 1536 ? 2 : 3;
        }
        sz = ST_N >> lvl;
        msk = sz - 1;
        v = (((z >> 1) + t * 2) >> 4) >> lvl;
        row = sea_mip[lvl] + (v & msk) * sz;
        du >>= lvl;
        u = ((u32)((view_brg >> 2) << 9) / zf * zf - du * 320) + du * x0;
        {   /* texel index in the top bits: u << sh, index = U >> (32 - bits) */
            int bits = 9 - lvl, sh = 32 - 8 - bits;
            u32 U = u << sh, dU = du << sh;
            if (x0 & 3) { U -= dU * (x0 & 3); x0 &= ~3; }     /* dword aligned */
            span2(p + x0, (x1 - x0 + 1) >> 1, row, lut, U, dU * 2, 32 - bits);
        }
        if (sun_glit) {   /* the sun's path on the water: bright facets glitter */
            int gl = 8 + r * 3, gx0 = sun_x - gl, gx1 = sun_x + gl;
            u32 uu;
            if (gx0 < x0) gx0 = x0;
            if (gx1 > x1) gx1 = x1;
            uu = ((u32)((view_brg >> 2) << 9) / zf * zf - du * 320) + du * gx0;
            for (x = gx0; x < gx1; x++, uu += du) {
                int w = row[(uu >> 8) & msk];
                if (w >= 192 || w > 172 - r / 4) p[x] = (w >= 200 || (w > 184 && w < 192)) ? C_SUN : C_FOAM;
            }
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
/* shift the view by the heave and the roll (the eyepiece stays still):
   8-pixel column blocks, each moved up or down by whole rows, in place
   (a block moving down is copied from the bottom up); only the rows the
   eyepiece shows */
static short blk_y0[80], blk_y1[80];
static int blk_shape = -1;
static void view_motion(void)
{
    int b, dyb[80], any = 0;
    u8 *base = fb + VYR(0) * SCR_W;
    if (!heave_px && roll_k == 0) return;
    if (blk_shape != cur_shape * 2 + title_mode) {   /* rows each block shows */
        int y;
        blk_shape = cur_shape * 2 + title_mode;
        for (b = 0; b < 80; b++) { blk_y0[b] = VIEW_H; blk_y1[b] = 0; }
        for (y = 0; y < VIEW_H; y++) {
            int x0, x1;
            row_span(y, &x0, &x1);
            for (b = x0 >> 3; b < 80 && b * 8 < x1; b++) {
                if (y < blk_y0[b]) blk_y0[b] = y;
                blk_y1[b] = y + 1;
            }
        }
    }
    for (b = 0; b < 80; b++) {
        int dy = heave_px + (int)(roll_k * (b * 8 + 4 - 320));
        if (dy > 60) dy = 60;
        if (dy < -60) dy = -60;
        dyb[b] = dy;
        any |= dy;
    }
    if (!any) return;
    for (b = 0; b < 80; b++) {
        int dy = dyb[b], y0 = blk_y0[b], y1 = blk_y1[b], y;
        u32 *col = (u32 *)(base + b * 8);
        if (!dy || y0 >= y1) continue;
        if (dy > 0) {          /* picture moves down: row y takes row y - dy */
            for (y = y1 - 1; y >= y0 + dy && y >= dy; y--) {
                u32 *d = col + y * (SCR_W / 4), *sp = d - dy * (SCR_W / 4);
                d[0] = sp[0]; d[1] = sp[1];
            }
            for (; y >= y0; y--) { u32 *d = col + y * (SCR_W / 4), *sp = col + y0 * (SCR_W / 4); d[0] = sp[0]; d[1] = sp[1]; }
        } else {
            int k = -dy;
            for (y = y0; y + k < y1; y++) {
                u32 *d = col + y * (SCR_W / 4), *sp = d + k * (SCR_W / 4);
                d[0] = sp[0]; d[1] = sp[1];
            }
            for (; y < y1; y++) { u32 *d = col + y * (SCR_W / 4), *sp = col + (y1 - 1) * (SCR_W / 4); d[0] = sp[0]; d[1] = sp[1]; }
        }
    }
}
/* in a gale a wave sometimes washes over the periscope head: murky green
   water rises over the lens with a soft, half-transparent, foaming edge;
   a few drops are thrown above it */
static const u8 bayer4[16] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
static u8 smooth_n(const u8 *m3, int x, int y)       /* bilinear sample of the 64x64 mip */
{
    int x0 = (x >> 4) & 63, y0 = (y >> 4) & 63, fx = x & 15, fy = y & 15;
    int a = m3[y0 * 64 + x0], b = m3[y0 * 64 + ((x0 + 1) & 63)];
    int c = m3[((y0 + 1) & 63) * 64 + x0], d = m3[((y0 + 1) & 63) * 64 + ((x0 + 1) & 63)];
    return (u8)(((a * (16 - fx) + b * fx) * (16 - fy) + (c * (16 - fx) + d * fx) * fy) >> 8);
}
static void wave_wash(void)
{
    int lvl, x, i;
    const u8 *m3 = sea_mip[3];
    if (sea_state < 2 || (sub_depth >> 8) < 6 || zoom > 1) return;
    lvl = (zoom ? heave_px * 5 / 8 : heave_px) - (sea_state == 3 ? 8 : 4);
    if (getenv("THEDEEP_WASH")) lvl = atoi(getenv("THEDEEP_WASH"));
    if (lvl <= 0) return;
    lvl = lvl * 14;
    for (x = 0; x < 640; x++) {
        int e = smooth_n(m3, x * 2, frame_cnt * 3), f = smooth_n(m3, x * 5 + 300, frame_cnt * 7);
        int top = VIEW_H - lvl + (e - 96) / 5 + (int)(roll_k * (x - 320)), y;
        if (top < 0) top = 0;
        for (y = top - 8; y < VIEW_H; y++) {
            u8 *p;
            int d = y - top, c, bt;
            if (y < 0) continue;
            p = fb + VYR(y) * SCR_W + x;
            bt = bayer4[(y & 3) * 4 + (x & 3)];
            if (d < 0) {                                  /* foam thrown up over the edge */
                if (d == -1 && f > 140 && bt < 4) *p = C_SPLASH;
                continue;
            }
            if (d < 14 && bt >= d + 2) {                  /* soft edge: the picture shows through */
                if (f > 135 && d < 5 && bt < 6) *p = C_FOAM;
                continue;
            }
            if (d < 7 && f > 140 && bt < 9 - d) { *p = bt < 3 ? C_SPLASH : C_FOAM; continue; }
            {
                int n = sea_mip[2][((y - (frame_cnt * 9 >> 4)) >> 1 & 127) * 128 + ((x + frame_cnt) >> 2 & 127)];
                c = C_SEA + 26 + d / 7 + ((150 - n) >> 4) + (bt > 11);
                if (c < C_SEA + 18) c = C_SEA + 18;
                if (c > C_SEA + N_SEA - 1) c = C_SEA + N_SEA - 1;
                *p = c;
            }
        }
    }
    for (i = 0; i < 24; i++) {                            /* drops */
        int k = (i * 97 + (frame_cnt >> 2) * 13) & 1023, px = (k * 640) >> 10, age = (frame_cnt + i * 7) & 31;
        int py = VIEW_H - lvl - 10 - age * (24 - age) / 6;
        if (py > 0 && py < VIEW_H - 1) rectfill(px, VYR(py), 2, 2, C_SPLASH);
    }
}
void air_draw(void);
static void draw_periscope(void)
{
    motion_calc();
    PM(0);
    sky_sea();
    PM(1);
    draw_sky_objs();
    rain_draw();                      /* over sky and sea only: land, hulls, rail and gun come on top (EP 293) */
    PM(2);
    memset(land_cov, 0, sizeof land_cov);
    coast_draw();                     /* nearest first: whatever it covers is not drawn again */
    draw_land();
    draw_lights();
    ct_draw();                  /* targets on the coast (EP 298) */
    PM(3);
    draw_ships();
    draw_torp_wakes();
    air_draw();
    PM(4);
    view_motion();
    wave_wash();
    PM(5);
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
/* ships move once a game second; between the steps their bearing and range
   are carried on every frame from both courses and speeds, so they glide */
static void ships_interp(void)
{
    static const u8 tsk[5] = {1, 4, 8, 16, 32};
    double f, vx0, vy0;
    int i;
    if (title_mode) return;
    f = tick_acc / 24.0 * tsk[time_scale % 5];
    {
        u8 h = sub_head >> 8;
        double v = mulfrac((u16)abs16(sub_spd), 132) / 256.0;
        if (sub_spd < 0) h += 128;
        vx0 = v * sin_a(h) / 128.0; vy0 = -v * cos_a(h) / 128.0;
    }
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        s16 dx, dy;
        double x, y, v = 0;
        if (!ix[SH_TYPE]) continue;
        obj_delta(ix, &dx, &dy);
        if (S16(ix, SH_SPD) > 0 && ix[SH_STATE] != ST_SINK) v = mulfrac((u16)S16(ix, SH_SPD), 132) / 256.0;
        x = dx + (ix[2] - sub_obj[2]) / 256.0 + f * (v * sin_a(ix[SH_HEAD]) / 128.0 - vx0);
        y = dy + (ix[5] - sub_obj[5]) / 256.0 + f * (-v * cos_a(ix[SH_HEAD]) / 128.0 - vy0);
        if (x > 30000 || x < -30000 || y > 30000 || y < -30000) continue;
        W16(ix, SH_DIST) = approx_dist((s16)x, (s16)y);
        if (fabs(x) < 8000 && fabs(y) < 8000) W16(ix, SH_BRG) = atan2_16((s16)(x * 4), (s16)(y * 4));
        else W16(ix, SH_BRG) = atan2_16((s16)x, (s16)y);
    }
}

void render_view(void)
{
    ships_interp();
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
