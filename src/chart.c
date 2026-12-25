/* THE DEEP x86 - TAB chart (port of view2.asm map_*).  A full-screen nautical
   chart: sea tinted by depth with depth contours, land with hill shading and a
   dark coastline, a grid with kilometre marks; the compass rose with our
   heading and the view direction, the key, and the boat's data on the right.
   Arrows scroll, O own boat, I next enemy, U next friendly, ENTER centre and
   follow, N zoom X1/X2/X4/X8, TAB or ESC back.  The game runs on meanwhile. */
#include <string.h>
#include <math.h>
#include "game.h"
#include "gen/seabed.h"

int wp_pos(u16 *x, u16 *y);
#define CW 440                  /* chart square */
#define CX0 8
#define CY0 20
#define RX 464                  /* right column */
/* chart palette (only while the chart shows): 64.. */
#define K_SEA 64                /* 24 sea shades, shallow -> deep */
#define K_LAND 88               /* 24 land shades: 3 heights x 8 light levels */
#define K_COAST 112
#define K_CONT 113
#define K_GRID 114
#define K_GRIDL 115
#define K_PAPER 116
#define K_INK 117

static u8 *bg;                  /* chart picture (land, sea, grid) being drawn */
static int bg_ox = -1, bg_oy = -1, bg_zs = -1;
static u8 *bgc[4];              /* one cached picture per zoom, with its origin: TAB and N are instant when unchanged */
static int bgc_ox[4] = {-1, -1, -1, -1}, bgc_oy[4] = {-1, -1, -1, -1};
static int map_ox, map_oy, map_span, mcx = 32768, mcy = 32768, redraw, last_draw;
static double dmin(double a, double b) { return a < b ? a : b; }

static void chart_palette(void)
{
    int i;
    for (i = 0; i < 24; i++) {          /* Admiralty-style: pale shallows, deeper blue */
        double t = i / 23.0;
        pal_set(K_SEA + i, (int)(214 - 120 * t), (int)(232 - 92 * t), (int)(240 - 50 * t));
    }
    for (i = 0; i < 24; i++) {          /* lowland sand, hills ochre, mountains brown; 8 light levels */
        static const int base[3][3] = {{236, 222, 172}, {214, 184, 118}, {170, 132, 88}};
        int h = i / 8, l = i % 8;
        double f = 0.62 + l * 0.075;
        pal_set(K_LAND + i, (int)dmin(255, base[h][0] * f), (int)dmin(255, base[h][1] * f), (int)dmin(255, base[h][2] * f));
    }
    pal_set(K_COAST, 70, 56, 40);
    pal_set(K_CONT, 120, 150, 185);
    pal_set(K_GRID, 150, 160, 175);
    pal_set(K_GRIDL, 60, 70, 90);
    pal_set(K_PAPER, 232, 224, 200);
    pal_set(K_INK, 40, 36, 30);
    pal_apply();
}

#include "chartgen.h"
static int depth_band(double d) { return d < 20 ? 0 : d < 50 ? 1 : d < 100 ? 2 : d < 150 ? 3 : 4; }

/* the chart raster (data/THEDEEP.MAP, tools/mkmap.c): 1024 x 1024 samples 64 m apart, height plane then depth
   plane. It is not kept in memory (2 MB): the chart reads the two rows it needs from the file while it draws.
   Without the file the rows are computed (slow on a 486: some seconds per picture). */
static FILE *mfile;
static int mfile_tried;
static u8 mrow[2][2048];             /* per plane: rows r and r + 1 */
static int mrow_r[2] = {-9, -9};
static void raster_open(void)
{
    static char vb[16384];
    if (mfile || mfile_tried) return;
    mfile_tried = 1;
    mfile = fopen("THEDEEP.MAP", "rb");
    if (!mfile) mfile = fopen("../data/THEDEEP.MAP", "rb");
    if (mfile) setvbuf(mfile, vb, _IOFBF, sizeof vb);
}
static void raster_close(void)
{
    if (mfile) fclose(mfile);
    mfile = NULL; mfile_tried = 0;
    mrow_r[0] = mrow_r[1] = -9;
}
static void raster_row(int plane, int r, u8 *o)
{
    if (r > 1023) r = 1023;
    if (mfile && !fseek(mfile, ((long)plane << 20) + (long)r * 1024, SEEK_SET) && fread(o, 1, 1024, mfile) == 1024) return;
    {
        int x;
        u8 h, d;
        for (x = 0; x < 1024; x++) { map_sample(x * 64.0, r * 64.0, &h, &d); o[x] = plane ? d : h; }
    }
}
static const u8 *raster_rows(int plane, int r)
{
    u8 *m = mrow[plane];
    if (mrow_r[plane] == r) return m;
    if (mrow_r[plane] == r - 1) { memcpy(m, m + 1024, 1024); raster_row(plane, r + 1, m + 1024); }
    else { raster_row(plane, r, m); raster_row(plane, r + 1, m + 1024); }
    mrow_r[plane] = r;
    return m;
}

static void bg_build(void)
{
    /* fixed point: per column / row the raster cell and an 8-bit fraction; per pixel a bilinear lookup */
    static int cxi[CW], cyi[CW];
    static u8 cxf[CW], cyf[CW], cxo[CW];
    static int hrow[2][CW];
    static u8 brow[2][CW];
    static int vrow_h[1026], vrow_d[1026];
    static u8 dk[256], db[256];
    int px, py, sc16 = (map_span << 8) / CW, div, near;
    raster_open();
    if (!bg) return;
    if (!db[255]) for (px = 0; px < 256; px++) {   /* depth -> shade, depth -> contour band */
        dk[px] = px / 9 > 23 ? 23 : px / 9;
        db[px] = px < 20 ? 0 : px < 50 ? 1 : px < 100 ? 2 : px < 150 ? 3 : 4;
    }
    for (px = 0; px < CW; px++) {           /* world metre * 4 of the pixel centre -> raster cell (64 m) */
        int w = map_ox * 4 + ((2 * px + 1) * sc16 >> 7);
        int c = w >> 8;
        cxo[px] = (w >> 2) >= 64000;
        if (c > 1022) { c = 1022; w = (c + 1) << 8; }
        cxi[px] = c; cxf[px] = w & 255;
    }
    for (py = 0; py < CW; py++) {
        int w = map_oy * 4 + ((2 * py + 1) * sc16 >> 7);
        int c = w >> 8;
        if (c > 1022) { c = 1022; w = (c + 1) << 8; }
        cyi[py] = c; cyf[py] = w & 255;
    }
    /* light: l = 4 - (gx + gy) * 9 / (sc / 143 + 0.5), heights here * 64 */
    div = (int)(64 * ((map_span / (double)CW) / 143 + 0.5));
    if (div < 1) div = 1;
    near = map_zs < 2;                      /* X1, X2: a pixel spans >= 1 raster cell: nearest sample */
    if (near) for (px = 0; px < CW; px++) if (cxf[px] >= 128 && cxi[px] < 1023) cxi[px]++;
    for (py = 0; py < CW; py++) {
        int *hr = hrow[py & 1], *hp = hrow[(py & 1) ^ 1];
        u8 *br = brow[py & 1], *bp = brow[(py & 1) ^ 1];
        u8 *o = bg + py * CW;
        int ay = cyf[py], wyo = ((map_oy + (int)((py + 0.5) * map_span / CW)) >= 64000);
        int cy = cyi[py] + (near && ay >= 128 ? 1 : 0);
        const u8 *h0 = raster_rows(0, cy), *d0 = raster_rows(1, cy);
        int *vh = vrow_h, *vd = vrow_d;
        if (!near) {   /* the two raster rows blended once per row (columns the chart spans), * 256 */
            int c0 = cxi[0], c1 = cxi[CW - 1] + 1, c;
            for (c = c0; c <= c1; c++) {
                vh[c] = h0[c] * (256 - ay) + h0[c + 1024] * ay;
                vd[c] = d0[c] * (256 - ay) + d0[c + 1024] * ay;
            }
        }
        {
            int bl = -1, l;
            const u8 *bu = py ? bp : NULL;
            for (px = 0; px < CW; px++) {
                int i = cxi[px], c, h, b;
                if (near) h = h0[i];
                else h = (vh[i] + ((vh[i + 1] - vh[i]) * cxf[px] >> 8)) >> 8;   /* (height + 0.5) * 64 */
                hr[px] = h;
                if (h < 64) {                   /* sea: shade and contour band by depth */
                    int d = near ? d0[i] : (vd[i] + ((vd[i + 1] - vd[i]) * cxf[px] >> 8)) >> 8;
                    c = K_SEA + dk[d]; b = db[d];
                } else {                        /* land: height class, lit from the north-west */
                    int gx = px ? h - hr[px - 1] : 0, gy = py ? h - hp[px] : 0;
                    l = 4 - (gx + gy) * 9 / div;
                    if (l < 0) l = 0;
                    if (l > 7) l = 7;
                    c = K_LAND + (h < 115 ? 0 : h < 173 ? 8 : 16) + l;
                    b = 8;
                }
                if (cxo[px] || wyo) { c = K_GRID; b = 9; }
                br[px] = b;
                if (bl < 0) bl = b;
                {   /* coastline and depth contours: where the class changes against the left / upper pixel */
                    int u = bu ? bu[px] : b;
                    if ((b != bl || b != u) && b != 9) {
                        if ((b != bl && (b == 8 || bl == 8)) || (b != u && (b == 8 || u == 8))) c = K_COAST;
                        else if (b < 8 && ((bl < 8 && b != bl) || (u < 8 && b != u))) c = K_CONT;
                    }
                }
                bl = b;
                o[px] = c;
            }
        }
    }
    {   /* grid: one square = 8 km at X1, 4 at X2, 2 at X4, 1 at X8 */
        double sc = map_span / (double)CW;
        int step = 8192 >> bg_zs, g;
        for (g = 0; g <= 65536; g += step) {
            int p = (int)((g - map_ox) / sc), k;
            if (p >= 0 && p < CW) for (k = 0; k < CW; k += 2) if (bg[k * CW + p] < K_LAND || bg[k * CW + p] >= K_COAST) bg[k * CW + p] = K_GRID;
            p = (int)((g - map_oy) / sc);
            if (p >= 0 && p < CW) for (k = 0; k < CW; k += 2) if (bg[p * CW + k] < K_LAND || bg[p * CW + k] >= K_COAST) bg[p * CW + k] = K_GRID;
        }
    }
}

static void map_origin(void)
{
    map_span = 65536 >> map_zs;
    if (map_fol) {
        u8 *ix = map_sel < MAX_SHIPS && ships[map_sel][SH_TYPE] ? ships[map_sel] : NULL;
        if (map_sel < MAX_SHIPS && !ix) map_sel = 0xFF;
        mcx = ix ? OX(ix) : sub_x;
        mcy = ix ? OY(ix) : sub_y;
    }
    map_ox = mcx - map_span / 2;
    map_oy = mcy - map_span / 2;
    if (map_ox < 0) map_ox = 0;
    if (map_oy < 0) map_oy = 0;
    if (map_ox > 65536 - map_span) map_ox = 65536 - map_span;
    if (map_oy > 65536 - map_span) map_oy = 65536 - map_span;
    map_ox &= ~511; map_oy &= ~511;
}

/* world metres -> screen pixel; 0 = off the chart */
static int map_xy(int x, int y, int *sx, int *sy)
{
    *sx = CX0 + (int)((long)(x - map_ox) * CW / map_span);
    *sy = CY0 + (int)((long)(y - map_oy) * CW / map_span);
    return *sx >= CX0 && *sx < CX0 + CW && *sy >= CY0 && *sy < CY0 + CW;
}

/* a ship symbol: a pointed hull along her course */
static void ship_sym(int x, int y, u8 head, int len, int wid, int c)
{
    double a = head * 6.2831853 / 256, dx = sin(a), dy = -cos(a);
    int bx = x + (int)(dx * len), by = y + (int)(dy * len), sx = x - (int)(dx * len), sy = y - (int)(dy * len);
    int lx = (int)(-dy * wid), ly = (int)(dx * wid);
    tri(bx, by, sx + lx, sy + ly, sx - lx, sy - ly, c);
    tri(sx + lx, sy + ly, sx - lx, sy - ly, x - (int)(dx * len * 1.3), y - (int)(dy * len * 1.3), c);
}

static int visible_on_chart(u8 *ix, int slot)
{
    if (ty_flag(ix, TF_ALLY)) return 1;
    if (!aid_map && !ix[SH_SEEN]) return 0;
    if (ix[SH_TYPE] == T_ESUB && ix[SH_LOST] && !ix[SH_SEEN]) return 0;
    if (W16(ix, SH_DIST) < 9000) return 1;
    if (!aid_map || !rad_plot[slot]) return 0;
    {
        int a = clk_min + 1 - rad_plot[slot];
        if (a < 0) a += 60;
        return a < 3;
    }
}

static void rose(void)
{
    int cx = RX + 84, cy = CY0 + 86, r = 66, a;
    disc(cx, cy, r + 6, K_PAPER);
    circle(cx, cy, r + 6, K_INK);
    circle(cx, cy, r - 10, K_GRID);
    for (a = 0; a < 256; a += 2) {
        double an = a * 6.2831853 / 256;
        int l = (a & 31) == 0 ? 12 : (a & 7) == 0 ? 7 : 3;
        line(cx + (int)(sin(an) * r), cy - (int)(cos(an) * r), cx + (int)(sin(an) * (r - l)), cy - (int)(cos(an) * (r - l)), K_INK);
    }
    text_ctr(cx, cy - r - 2 + 12, S(s_rn), C_RED, 2);
    text_ctr(cx, cy + r - 26, S(s_rs), K_INK, 2);
    text(cx - r + 14, cy - 8, S(s_rw), K_INK, 2);
    text(cx + r - 26, cy - 8, S(s_re), K_INK, 2);
    {   /* needles: our heading (red), the view direction (dark) */
        double h = sub_head * 6.2831853 / 65536, v = (u16)(sub_head + peri_rel) * 6.2831853 / 65536;
        int hx = cx + (int)(sin(h) * (r - 14)), hy = cy - (int)(cos(h) * (r - 14));
        line(cx, cy, cx + (int)(sin(v) * (r - 24)), cy - (int)(cos(v) * (r - 24)), C_DGREY);
        tri(hx, hy, cx + (int)(cos(h) * 5), cy + (int)(sin(h) * 5), cx - (int)(cos(h) * 5), cy - (int)(sin(h) * 5), C_RED);
        disc(cx, cy, 4, K_INK);
    }
}

static void info(void)
{
    char t[48];
    static const int leg[5] = {S_s_ml1, S_s_ml2, S_s_ml3, S_s_ml4, S_s_ml5};
    static const u8 tsk[5] = {1, 4, 8, 16, 32};
    int y = CY0 + 172, i;
    for (i = 0; i < 5; i++, y += 18) text_sh(RX + 4, y, SI(leg[i]), C_CREAM, C_BLACK, 2);
    y += 8;
    sprintf(t, "%s%d", S(s_mzoom), 1 << map_zs);
    text_sh(RX + 4, y, t, C_YELLOW, C_BLACK, 2); y += 20;
    sprintf(t, "%02d:%02d  X%d", clk_hour, clk_min, tsk[time_scale % 5]);
    text_sh(RX + 4, y, t, C_WHITE, C_BLACK, 2); y += 20;
    sprintf(t, "%d%s", abs16(sub_spd) >> 8, S(s_kn));
    text_sh(RX + 4, y, t, C_WHITE, C_BLACK, 2); y += 20;
    sprintf(t, "%d M  %03d%c", sub_depth >> 8, deg_from_16(sub_head), CH_DEG);
    text_sh(RX + 4, y, t, C_WHITE, C_BLACK, 2); y += 26;
    /* scale bar: one grid square */
    {
        int w = CW / 8 * 1;
        rectfill(RX + 4, y, w, 5, C_WHITE);
        rectfill(RX + 4 + w / 2, y, w / 2, 5, C_BLACK);
        rect(RX + 4, y, w, 5, C_WHITE);
        sprintf(t, "%d KM", 8 >> map_zs ? 8 >> map_zs : 1);
        text_sh(RX + 12 + w, y - 5, t, C_WHITE, C_BLACK, 2);
    }
}

/* ---- chart symbols: one function per mark, used by the chart and by the legend test ---- */
static void sym_harbour(int sx, int sy)
{
    rectfill(sx - 6, sy - 2, 13, 5, C_BLACK);
    rectfill(sx - 4, sy - 1, 9, 3, C_WHITE);
    disc(sx, sy - 6, 2, C_YELLOW);
}
static void sym_harbour_label(int sx, int sy, const char *t)
{
    text_sh(sx + 10 > CX0 + CW - 120 ? CX0 + CW - 120 : sx + 10, sy - 4, t, C_BLACK, K_PAPER, 1);
}
/* a minefield between screen corners x0,y0 .. x1,y1 (clipped to the chart), mines down to depth m */
static void sym_minefield(int x0, int y0, int x1, int y1, int depth)
{
    int x, y, cx0 = CX0, cy0 = CY0, cx1 = CX0 + CW - 1, cy1 = CY0 + CW - 1, sp;
    if (x1 < cx0 || x0 > cx1 || y1 < cy0 || y0 > cy1) return;
    for (y = y0 < cy0 ? cy0 : y0; y <= y1 && y <= cy1; y++)          /* hatching, 45 degrees */
        for (x = x0 < cx0 ? cx0 : x0; x <= x1 && x <= cx1; x++) {
            int d = (x + y) % 7;
            if (d == 0) pset(x, y, C_RED);
            else if (d == 1 && ((x ^ y) & 1)) pset(x, y, C_DRED);
        }
    for (x = x0; x <= x1; x++) {                                        /* dashed border */
        int on = ((x - x0) / 5) & 1 ? C_RED : C_DRED;
        if (x < cx0 || x > cx1) continue;
        if (y0 >= cy0 && y0 <= cy1) { pset(x, y0, on); if (y0 + 1 <= cy1) pset(x, y0 + 1, on); }
        if (y1 >= cy0 && y1 <= cy1) { pset(x, y1, on); if (y1 - 1 >= cy0) pset(x, y1 - 1, on); }
    }
    for (y = y0; y <= y1; y++) {
        int on = ((y - y0) / 5) & 1 ? C_RED : C_DRED;
        if (y < cy0 || y > cy1) continue;
        if (x0 >= cx0 && x0 <= cx1) { pset(x0, y, on); if (x0 + 1 <= cx1) pset(x0 + 1, y, on); }
        if (x1 >= cx0 && x1 <= cx1) { pset(x1, y, on); if (x1 - 1 >= cx0) pset(x1 - 1, y, on); }
    }
    sp = (x1 - x0) / 3;                                                 /* moored mines */
    if (sp > 34) sp = 34;
    if (sp < 12) sp = 12;
    for (y = y0 + sp / 2; y < y1 - 3; y += sp)
        for (x = x0 + sp / 2 + (((y - y0) / sp) & 1) * sp / 2; x < x1 - 3; x += sp) {
            int k;
            if (x < cx0 + 4 || x > cx1 - 4 || y < cy0 + 4 || y > cy1 - 4) continue;
            vline(x, y + 3, y + 6, C_BLACK);                            /* the mooring cable */
            disc(x, y, 3, C_BLACK);
            for (k = 0; k < 4; k++) {                                   /* the horns */
                static const s8 hx[4] = {0, 4, 0, -4}, hy[4] = {-4, 0, 4, 0};
                if (k == 2) continue;
                pset(x + hx[k], y + hy[k], C_BLACK);
                pset(x + hx[k] * 3 / 4, y + hy[k] * 3 / 4, C_BLACK);
            }
            pset(x - 1, y - 1, C_GREY);
        }
    {
        char t[32];
        {   /* the name from the message "AKNAZÁR! ..." (the font's own letter codes) */
            const char *nm = S(m_minein);
            int n = 0;
            while (nm[n] && nm[n] != '!' && n < 16) { t[n] = nm[n]; n++; }
            sprintf(t + n, " 0-%d M", depth);
        }
        {
            int tx = x0 + 6 < cx0 + 2 ? cx0 + 2 : x0 + 6, ty = y0 + 5 < cy0 + 2 ? cy0 + 2 : y0 + 5;
            if (x1 - x0 > text_w(t, 1) + 10 && tx + text_w(t, 1) < cx1 && ty + 10 < cy1) {
                rectfill(tx - 2, ty - 1, text_w(t, 1) + 4, 11, K_PAPER);
                text(tx, ty, t, C_DRED, 1);
            }
        }
    }
}
static void sym_patrol(int sx, int sy) { circle(sx, sy, 9, C_WHITE); circle(sx, sy, 8, C_BLACK); circle(sx, sy, 7, C_WHITE); }
static void sym_meet(int sx, int sy) { circle(sx, sy, 8, C_WHITE); circle(sx, sy, 7, C_BLACK); disc(sx, sy, 2, C_WHITE); }
static void sym_sunk(int sx, int sy, u8 head) { ship_sym(sx, sy, head, 5, 2, C_GREY); }
static void sym_ally(int sx, int sy, u8 head) { circle(sx, sy, 6, C_SAND); circle(sx, sy, 5, C_SAND); ship_sym(sx, sy, head, 4, 2, C_DGREEN); }
static void sym_hosp(int sx, int sy)
{
    rectfill(sx - 6, sy - 6, 13, 13, C_WHITE);
    rectfill(sx - 5, sy - 1, 11, 3, C_RED);
    rectfill(sx - 1, sy - 5, 3, 11, C_RED);
}
/* an enemy ship; esc = escort (longer, slimmer), hunt = hunting us (red ring), target = white frame */
static void sym_enemy(int sx, int sy, u8 head, int esc, int hunt, int target)
{
    if (hunt) { circle(sx, sy, 10, C_RED); circle(sx, sy, 9, C_RED); }
    if (target) rect(sx - 9, sy - 9, 19, 19, C_WHITE);
    ship_sym(sx, sy, head, esc ? 7 : 5, esc ? 2 : 3, C_BLACK);
    ship_sym(sx, sy, head, esc ? 6 : 4, esc ? 1 : 2, C_RED);
}
static void sym_plane(int sx, int sy, u8 ph)
{
    double a = ph * 6.2831853 / 256, fx = sin(a), fy = -cos(a);
    line(sx - (int)(fx * 7) + 1, sy - (int)(fy * 7) + 1, sx + (int)(fx * 7) + 1, sy + (int)(fy * 7) + 1, C_BLACK);
    line(sx - (int)(fx * 6), sy - (int)(fy * 6), sx + (int)(fx * 6), sy + (int)(fy * 6), C_RED);
    line(sx - (int)(fy * 8) + (int)(fx * 2), sy + (int)(fx * 8) + (int)(fy * 2), sx + (int)(fy * 8) + (int)(fx * 2), sy - (int)(fx * 8) + (int)(fy * 2), C_RED);
    line(sx - (int)(fy * 3) - (int)(fx * 5), sy + (int)(fx * 3) - (int)(fy * 5), sx + (int)(fy * 3) - (int)(fx * 5), sy - (int)(fx * 3) - (int)(fy * 5), C_RED);
}
/* a running torpedo: a filled disc, yellow (own) or red (enemy), with a white wake behind it
   (a disc, so it is not mistaken for a ship; like the EP) */
static void sym_torp(int sx, int sy, u8 head, int enemy)
{
    double a = head * 6.2831853 / 256, fx = sin(a), fy = -cos(a);
    int k;
    for (k = 7; k <= 25; k += 3) {      /* the wake: white dots, a little wider further back */
        int wx = sx - (int)(fx * k), wy = sy - (int)(fy * k);
        pset(wx, wy, C_WHITE);
        if (k > 14) { pset(wx + (int)(fy * 2), wy - (int)(fx * 2), C_WHITE); pset(wx - (int)(fy * 2), wy + (int)(fx * 2), C_WHITE); }
    }
    disc(sx, sy, 4, C_BLACK);
    disc(sx, sy, 3, enemy == 1 ? C_RED : enemy == 2 ? C_SAND : C_YELLOW);   /* 2: our own, running wild (EP 304) */
}
static void sym_light(int sx, int sy)
{   /* the EP's 5 x 5 white cross with a red centre, at PC scale: 9 x 9 with a dark rim */
    rectfill(sx - 5, sy - 1, 11, 3, C_BLACK); rectfill(sx - 1, sy - 5, 3, 11, C_BLACK);
    hline(sx - 4, sx + 4, sy, C_WHITE); vline(sx, sy - 4, sy + 4, C_WHITE);
    rectfill(sx - 1, sy - 1, 3, 3, C_RED);
}
static void sym_view(int sx, int sy, u16 brg)
{   /* the direction we look in on the bridge / periscope: red dots every 2 px out to 16 px */
    double a = brg * 6.2831853 / 65536;
    int k;
    for (k = 4; k <= 16; k += 2) {
        int px = sx + (int)floor(sin(a) * k + 0.5), py = sy - (int)floor(cos(a) * k + 0.5);
        rectfill(px, py, 2, 2, C_RED);
    }
}
static void sym_own(int sx, int sy, u16 head)
{
    double a = head * 6.2831853 / 65536;
    line(sx, sy, sx + (int)(sin(a) * 22), sy - (int)(cos(a) * 22), C_BLACK);
    ship_sym(sx, sy, head >> 8, 7, 3, C_BLACK);
    ship_sym(sx, sy, head >> 8, 6, 2, C_WHITE);
}
static void sym_sel(int sx, int sy)
{
    int k;
    for (k = 0; k < 2; k++) {
        int r = 13 + k;
        hline(sx - r, sx - r + 6, sy - r, C_WHITE); hline(sx + r - 6, sx + r, sy - r, C_WHITE);
        hline(sx - r, sx - r + 6, sy + r, C_WHITE); hline(sx + r - 6, sx + r, sy + r, C_WHITE);
        vline(sx - r, sy - r, sy - r + 6, C_WHITE); vline(sx + r, sy - r, sy - r + 6, C_WHITE);
        vline(sx - r, sy + r - 6, sy + r, C_WHITE); vline(sx + r, sy + r - 6, sy + r, C_WHITE);
    }
}

static void markers(void)
{
    int i, sx, sy;
    u16 wx, wy;
    /* harbour: Valletta, a small mole with a light */
    if (map_xy(PORT_X, PORT_Y, &sx, &sy)) {
        sym_harbour(sx, sy);
        if (aid_map) {   /* its distance and bearing */
            char t[24];
            int dx = PORT_X - sub_x, dy = PORT_Y - sub_y;
            double d = sqrt((double)dx * dx + (double)dy * dy) / 1000;
            int b = (int)(atan2(dx, -dy) * 180 / M_PI + 360.5) % 360;
            sprintf(t, "%.1f KM %03d%c", d, b, CH_DEG);
            for (i = 0; t[i]; i++) if (t[i] == '.') t[i] = ',';
            sym_harbour_label(sx, sy, t);
        }
    }
    /* minefields: a red-hatched area in a dashed border, moored-mine
       symbols scattered over it and its name with the depth of the mines */
    {
        const u8 *m = L_mine_tab;
        for (i = 0; i < EQ_MINE_N; i++, m += 6) {
            int x0, y0, x1, y1;
            if (!mine_field_on(m[5])) continue;
            map_xy(m[0] * 1024, m[1] * 1024, &x0, &y0);
            map_xy((m[2] + 1) * 1024 > 65535 ? 65535 : (m[2] + 1) * 1024, (m[3] + 1) * 1024 > 65535 ? 65535 : (m[3] + 1) * 1024, &x1, &y1);
            sym_minefield(x0, y0, x1, y1, m[4]);
        }
    }
    /* lighthouses (EP 283): a white cross with a red centre, 5 x 5, at every zoom, day and night, whatever
       the chart aids say (real charts show them too) */
    for (i = 0; i < LIGHT_N; i++) if (map_xy(light_tab[i].x, light_tab[i].y, &sx, &sy)) sym_light(sx, sy);
    ct_chart(map_xy);           /* targets on the coast: a red bar, always (EP 298) */
    sp_chart(map_xy);           /* special operations: net, lane, mines, ring (EP 303) */
    /* patrol point: a white ring */
    if (wp_pos(&wx, &wy) && map_xy(wx, wy, &sx, &sy)) sym_patrol(sx, sy);
    /* special mission meeting point: ring with a dot */
    if (game_mode != GM_FREE && !mis_state && mis_rec[MR_TYPE] >= MT_LAND && mis_rec[MR_TYPE] != MT_SUB) {
        sp_point(&wx, &wy, NULL);
        if (map_xy(wx, wy, &sx, &sy)) sym_meet(sx, sy);
    }
    /* ships */
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        if (!ix[SH_TYPE] || !visible_on_chart(ix, i)) continue;
        if (!map_xy(OX(ix), OY(ix), &sx, &sy)) continue;
        if (ix[SH_STATE] == ST_SINK) { sym_sunk(sx, sy, ix[SH_HEAD]); continue; }
        if (ty_flag(ix, TF_ALLY)) { sym_ally(sx, sy, ix[SH_HEAD]); continue; }
        if (ix[SH_TYPE] == T_HOSP) { sym_hosp(sx, sy); continue; }
        sym_enemy(sx, sy, ix[SH_HEAD], ty_flag(ix, TF_ESCORT), aid_map && ix[SH_STATE] == ST_HUNT, is_target(ix));
    }
    {   /* the plane, once spotted (aids on): a red aircraft cross along its course */
        int px, py;
        u8 ph;
        int air_pos(int *x, int *y, u8 *head);
        if (air_pos(&px, &py, &ph) && map_xy(px, py, &sx, &sy)) sym_plane(sx, sy, ph);
    }
    /* running torpedoes (chart aid, like the EP): yellow = own, red = fired at us by the enemy */
    for (i = 0; i < MAX_TORP && aid_map; i++) if (torps[i][0] && map_xy(OX(torps[i]), OY(torps[i]), &sx, &sy))
        sym_torp(sx, sy, torps[i][8], torps[i][11] & 0x80 ? 1 : torps[i][11] & 8 ? 2 : 0);
    /* own boat: white, with a heading line; under it (chart aid) the direction we look in on the
       bridge / periscope: red dots every 2 px out to 16 px (EP 281) */
    if (map_xy(sub_x, sub_y, &sx, &sy)) {
        if (aid_map) sym_view(sx, sy, view_brg);
        sym_own(sx, sy, sub_head);
    }
    /* selection frame: white corners */
    {
        int x = sub_x, y = sub_y;
        if (map_sel < MAX_SHIPS && ships[map_sel][SH_TYPE]) { x = OX(ships[map_sel]); y = OY(ships[map_sel]); }
        if (map_xy(x, y, &sx, &sy)) sym_sel(sx, sy);
    }
}

/* test (THEDEEP_LEGEND): every chart mark in its own cell, for the manual's legend */
int map_legend;
static void legend(void)
{
    int c, w = 110, h = 88;
    for (c = 0; c < 19; c++) {
        int cx = CX0 + (c & 3) * w + w / 2, cy = CY0 + (c >> 2) * h + h / 2;
        switch (c) {
        case 0: sym_own(cx, cy + 4, 0x2000); break;
        case 17: sym_light(cx, cy); break;
        case 18: sym_view(cx, cy + 4, 0xC000); sym_own(cx, cy + 4, 0x2000); break;
        case 1: sym_enemy(cx, cy, 64, 0, 0, 0); break;
        case 2: sym_enemy(cx, cy, 64, 1, 0, 0); break;
        case 3: sym_enemy(cx, cy, 64, 0, 0, 1); break;
        case 4: sym_enemy(cx, cy, 64, 1, 1, 0); break;
        case 5: sym_sunk(cx, cy, 64); break;
        case 6: sym_hosp(cx, cy); break;
        case 7: sym_ally(cx, cy, 64); break;
        case 8: sym_plane(cx, cy, 64); break;
        case 9: sym_torp(cx + 8, cy, 64, 0); break;
        case 10: sym_torp(cx + 8, cy, 64, 1); break;
        case 11: sym_patrol(cx, cy); break;
        case 12: sym_meet(cx, cy); break;
        case 13: { char t[16]; sprintf(t, "6,9 KM 223%c", CH_DEG); sym_harbour(cx - 46, cy); sym_harbour_label(cx - 46, cy, t); break; }
        case 14: sym_minefield(cx - w / 2 + 4, cy - h / 2 + 4, cx + w + w / 2 - 4, cy + h / 2 - 4, 20); break;
        case 16: sym_sel(cx, cy); sym_enemy(cx, cy, 64, 0, 0, 0); break;
        }
    }
}

static void map_draw(void)
{
    int y, k;
    char t[12];
    map_origin();
    {   /* while the chart is open: X1 (it never moves) and the zoom shown; the others are given back */
        int z;
        for (z = 1; z < 4; z++) if (z != map_zs && bgc[z]) { free(bgc[z]); bgc[z] = NULL; bgc_ox[z] = bgc_oy[z] = -1; }
    }
    if (!bgc[map_zs]) bgc[map_zs] = malloc(CW * CW);
    bg = bgc[map_zs];
    if (!bg) return;
    if (bgc_ox[map_zs] != map_ox || bgc_oy[map_zs] != map_oy) {
        bgc_ox[map_zs] = bg_ox = map_ox; bgc_oy[map_zs] = bg_oy = map_oy; bg_zs = map_zs;
        bg_build();
    }
    rectfill(0, STAT_H, 640, 480 - STAT_H, C_BLACK);
    for (y = 0; y < CW; y++) memcpy(fb + (CY0 + y) * SCR_W + CX0, bg + y * CW, CW);
    gfx_dirty(CY0, CY0 + CW);
    /* kilometre marks along the top and left edge */
    {
        int step = 8192 >> map_zs, g;
        for (g = 0; g <= 65536; g += step) {
            int p = CX0 + (int)((long)(g - map_ox) * CW / map_span);
            if (p > CX0 + 4 && p < CX0 + CW - 20) { sprintf(t, "%d", g / 1024); text(p + 2, CY0 + 2, t, K_GRIDL, 1); }
            p = CY0 + (int)((long)(g - map_oy) * CW / map_span);
            if (p > CY0 + 12 && p < CY0 + CW - 10) { sprintf(t, "%d", g / 1024); text(CX0 + 2, p + 2, t, K_GRIDL, 1); }
        }
    }
    gfx_clip(CX0, CY0, CX0 + CW, CY0 + CW);
    if (map_legend) legend(); else markers();
    gfx_noclip();
    for (k = 0; k < 3; k++) rect(CX0 - 1 - k, CY0 - 1 - k, CW + 2 + 2 * k, CW + 2 + 2 * k, k == 1 ? C_BRASS + 5 : C_BRASS + 2);
    rose();
    info();
    text_ctr(320, 463, S(s_maph), C_YELLOW, 2);
}

void map_open(void)
{
    map_on = 1;
    map_legend = getenv("THEDEEP_LEGEND") != NULL;
    map_sel = 0xFF;
    map_fol = 1;
    redraw = 1;
    chart_palette();
}

void map_close(void)
{
    int z;
    map_on = 0;
    raster_close();
    for (z = 0; z < 4; z++) { free(bgc[z]); bgc[z] = NULL; bgc_ox[z] = bgc_oy[z] = -1; }   /* 8 MB: no chart memory while it is closed */
    tut_flag = 1;
    cls(C_BLACK);
    palette_init();
    pal_idx = view_mode = uw_level = 0xFF;
    need_pal = 1;
    force_full = 2;
    panel_init();
}

/* keys while the chart shows; 1 = it was closed */
int map_keys(void)
{
    int step = map_span / 4;
    if (KH(A_MAP) || kpress[SC_ESC]) { map_close(); return 1; }
    if (KH(A_ZOOM)) { map_zs = (map_zs + 1) & 3; redraw = 1; }
    if (kpress[SC_LEFT] || kpress[SC_RIGHT] || kpress[SC_UP] || kpress[SC_DOWN]) {
        map_origin();
        mcx = map_ox + map_span / 2;
        mcy = map_oy + map_span / 2;
        if (kpress[SC_LEFT]) mcx -= step;
        if (kpress[SC_RIGHT]) mcx += step;
        if (kpress[SC_UP]) mcy -= step;
        if (kpress[SC_DOWN]) mcy += step;
        if (mcx < 0) mcx = 0;
        if (mcy < 0) mcy = 0;
        if (mcx > 65535) mcx = 65535;
        if (mcy > 65535) mcy = 65535;
        map_fol = 0;
        redraw = 1;
    }
    if (kpress[SC_O]) { map_sel = 0xFF; map_fol = 1; redraw = 1; }
    if (kpress[SC_I] || kpress[SC_U]) {   /* next enemy on the chart / next friendly */
        int want = kpress[SC_U] ? 1 : 0, n, s = map_sel;
        for (n = 0; n < MAX_SHIPS; n++) {
            u8 *ix;
            s = (s + 1) % MAX_SHIPS;
            ix = ships[s];
            if (!ix[SH_TYPE] || (ty_flag(ix, TF_ALLY) ? 1 : 0) != want) continue;
            if (!want && (!visible_on_chart(ix, s) || W16(ix, SH_DIST) >= 9000)) continue;
            map_sel = s;
            map_fol = 1;
            break;
        }
        redraw = 1;
    }
    if (kpress[SC_ENTER]) { map_fol = 1; redraw = 1; }
    return 0;
}

/* every frame while the chart is open: redraw twice a second or after a key */
void map_frame(void)
{
    if (redraw || (u16)(frame_cnt - last_draw) >= 25) {
        redraw = 0;
        last_draw = frame_cnt;
        status_bar();
        map_draw();
    }
}

/* test (THEDEEP_MAPBENCH): time of the chart picture at X1..X8, in BENCH.TXT */
void map_bench(void)
{
    FILE *f = fopen("BENCH.TXT", "w");
    int z;
    u32 t = plat_us();
    raster_open();
    if (f) fprintf(f, "raster %lu ms\n", (unsigned long)(plat_us() - t) / 1000);
    for (z = 0; z < 4; z++) {
        map_zs = z; map_fol = 1; map_sel = 0xFF;
        map_origin(); bg_zs = map_zs;
        if (!bgc[z]) bgc[z] = malloc(CW * CW);
        bg = bgc[z];
        t = plat_us();
        bg_build();
        if (f) fprintf(f, "X%d %lu ms\n", 1 << z, (unsigned long)(plat_us() - t) / 1000);
    }
    if (f) fclose(f);
}

/* ---------------------------------------------------------------- the patrol replay
   (his wish 2026-12-24, rules shared with the EP and the Amiga): the chart, framed
   round the whole track, draws our way as a dotted line in about twelve seconds for
   any mission, with the elapsed time and the last event; the marks appear when the
   boat gets there.  SPACE jumps to the end, R plays it again, then SPACE (or ESC)
   goes on. */
static void rp_star(int sx, int sy, int c1, int c2, int big)
{
    int k;
    for (k = 0; k < 8; k++) {
        double a = k * 0.785398;
        int r = k & 1 ? big / 2 : big;
        line(sx, sy, sx + (int)(sin(a) * r), sy - (int)(cos(a) * r), k & 1 ? c2 : c1);
    }
}
static void rp_cross(int sx, int sy)
{
    int d;
    for (d = -1; d <= 1; d++) {
        line(sx - 5, sy - 5 + d, sx + 5, sy + 5 + d, d ? C_BLACK : C_RED);
        line(sx - 5, sy + 5 + d, sx + 5, sy - 5 + d, d ? C_BLACK : C_RED);
    }
}
static void rp_mark(int kind, int sx, int sy)
{
    switch (kind) {
    case RPE_TORP: disc(sx, sy, 3, C_BLACK); disc(sx, sy, 2, C_YELLOW); break;
    case RPE_MERCH: rp_cross(sx, sy); break;
    case RPE_WAR: circle(sx, sy, 8, C_WHITE); circle(sx, sy, 9, C_BLACK); rp_cross(sx, sy); break;
    case RPE_PLANE: sym_plane(sx, sy, 0); break;
    case RPE_HIT: rp_star(sx, sy, C_FIRE + 3, C_YELLOW, 8); disc(sx, sy, 2, C_RED); break;
    case RPE_MAIN:              /* a pennant */
        vline(sx - 3, sy - 8, sy + 6, C_BLACK); vline(sx - 2, sy - 8, sy + 6, C_WHITE);
        tri(sx - 1, sy - 8, sx + 8, sy - 4, sx - 1, sy, C_DGREEN); break;
    case RPE_BONUS: rp_star(sx, sy, C_YELLOW, C_YELLOW, 7); disc(sx, sy, 2, C_YELLOW); break;
    }
}
/* a dotted line (3 on, 3 off, carried over from segment to segment) */
static int rp_dash;
static void rp_line(int x0, int y0, int x1, int y1)
{
    int dx = abs(x1 - x0), dy = abs(y1 - y0), n = dx > dy ? dx : dy, k;
    for (k = 0; k <= n; k++, rp_dash++) {
        int x = n ? x0 + (x1 - x0) * k / n : x0, y = n ? y0 + (y1 - y0) * k / n : y0;
        if ((rp_dash / 3) & 1) continue;
        if (x < CX0 || x >= CX0 + CW - 1 || y < CY0 || y >= CY0 + CW - 1) continue;
        fb[(y + 1) * SCR_W + x + 1] = C_BLACK;
        fb[y * SCR_W + x] = C_YELLOW;
    }
}
static void rp_key(void)
{
    static const int lab[8] = {S_rp_k1, S_rp_k2, S_rp_k3, S_rp_k4, S_rp_k5, S_rp_k6, S_rp_k7, S_rp_k8};
    int i, y = CY0 + 14;
    text_sh(CX0 + CW / 2 - text_w(S(rp_title), 2) / 2, 3, S(rp_title), C_YELLOW, C_BLACK, 2);
    for (i = 0; i < 8; i++, y += 24) {
        int sx = RX + 6, sy = y + 4;
        if (i == 0) { rp_dash = 0; rp_line(sx - 9, sy, sx + 9, sy); hline(sx - 9, sx + 9, sy, C_YELLOW); }
        else rp_mark(i, sx, sy);
        text_sh(RX + 22, y, SI(lab[i]), C_CREAM, C_BLACK, 1);
    }
}
int replay_show(void)
{
    static const int lab[8] = {0, S_rp_k2, S_rp_k3, S_rp_k4, S_rp_k5, S_rp_k6, S_rp_k7, S_rp_k8};
    int x0 = 65535, y0 = 65535, x1 = 0, y1 = 0, i, span, f, total = 600, done = 0, shown = -1, again = 1;
    u16 t0 = frame_cnt;
    char t[40];
    if (rp_n < 2 || game_mode == GM_TUT) return 0;
    for (i = 0; i < rp_n; i++) {
        if (rp_trk[i].x < x0) x0 = rp_trk[i].x;
        if (rp_trk[i].x > x1) x1 = rp_trk[i].x;
        if (rp_trk[i].y < y0) y0 = rp_trk[i].y;
        if (rp_trk[i].y > y1) y1 = rp_trk[i].y;
    }
    span = (x1 - x0 > y1 - y0 ? x1 - x0 : y1 - y0) * 5 / 4 + 3000;
    for (map_zs = 3; map_zs > 0 && (65536 >> map_zs) < span; map_zs--) ;
    map_on = 1; map_legend = 0; map_sel = 0xFF; map_fol = 0;
    mcx = (x0 + x1) / 2; mcy = (y0 + y1) / 2;
    chart_palette();
    map_origin();
    if (!bgc[map_zs]) bgc[map_zs] = malloc(CW * CW);
    bg = bgc[map_zs];
    if (!bg) { map_close(); return 0; }
    bgc_ox[map_zs] = bg_ox = map_ox; bgc_oy[map_zs] = bg_oy = map_oy; bg_zs = map_zs;
    bg_build();
    rectfill(0, 0, 640, 480, C_BLACK);
    for (i = 0; i < 3; i++) rect(CX0 - 1 - i, CY0 - 1 - i, CW + 2 + 2 * i, CW + 2 + 2 * i, i == 1 ? C_BRASS + 5 : C_BRASS + 2);
    rp_key();
    gfx_dirty(0, 480);
    kbd_edges();
    for (;;) {
        int upto, k, last = -1;
        u16 tm;
        if (again) { again = 0; done = 0; t0 = frame_cnt; shown = -1; }
        f = (u16)(frame_cnt - t0);      /* by the clock, so a slow machine takes the same 12 seconds */
        upto = done ? rp_n - 1 : (int)((long)f * (rp_n - 1) / total);
        if (upto >= rp_n - 1) { upto = rp_n - 1; if (!done) shown = -1; done = 1; }
        if (upto != shown) {
            int sx, sy, px, py;
            shown = upto;
            for (k = 0; k < CW; k++) memcpy(fb + (CY0 + k) * SCR_W + CX0, bg + k * CW, CW);
            gfx_clip(CX0, CY0, CX0 + CW, CY0 + CW);
            if (map_xy(PORT_X, PORT_Y, &sx, &sy)) sym_harbour(sx, sy);
            map_xy(rp_trk[0].x, rp_trk[0].y, &px, &py);
            rp_dash = 0;
            for (k = 1; k <= upto; k++) {
                map_xy(rp_trk[k].x, rp_trk[k].y, &sx, &sy);
                rp_line(px, py, sx, sy);
                px = sx; py = sy;
            }
            tm = upto == rp_n - 1 ? rp_min : (u16)(upto * rp_step);
            for (k = 0; k < rp_ne; k++)
                if (rp_evs[k].t <= tm) { last = k; if (map_xy(rp_evs[k].x, rp_evs[k].y, &sx, &sy)) rp_mark(rp_evs[k].kind, sx, sy); }
            disc(px, py, 4, C_BLACK); disc(px, py, 3, C_WHITE);      /* the boat */
            gfx_noclip();
            rectfill(RX, CY0 + 214, 640 - RX, 70, C_BLACK);
            sprintf(t, "%s%d:%02d", S(rp_time), tm / 60, tm % 60);
            text_sh(RX + 4, CY0 + 222, t, C_WHITE, C_BLACK, 2);
            if (last >= 0) {
                rp_mark(rp_evs[last].kind, RX + 6, CY0 + 262);
                sprintf(t, "%02d:%02d", (rp_evs[last].t / 60) % 100, rp_evs[last].t % 60);
                text_sh(RX + 22, CY0 + 252, t, C_CREAM, C_BLACK, 1);
                text_sh(RX + 22, CY0 + 264, SI(lab[rp_evs[last].kind & 7]), C_CREAM, C_BLACK, 1);
            }
            rectfill(0, 452, 640, 28, C_BLACK);
            text_ctr(320, 458, done ? S(rp_keys2) : S(rp_keys), C_YELLOW, 2);
            gfx_dirty(STAT_H, 480);
        }
        frame_present();
        kbd_edges();
        if (kpress[SC_R]) { again = 1; continue; }
        if (kpress[SC_ESC] && done) break;
        if (kpress[SC_SPACE] || kpress[SC_ENTER] || kpress[SC_ESC]) { if (done) break; done = 1; }
    }
    map_close();
    return 0;
}
