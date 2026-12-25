/* THE DEEP x86 - Type 291W radar A-scope (port of radar.asm), SPACE-release
   firing and salvos (allies.asm sv_fire), keys 4/5/6: salvo, oil decoy,
   repair party, and their once-a-second logic (subd.asm nf_keys / nf_tick).
   Y opens the radar view; the aerial points where the view looks (Z / X, R
   ahead); SPACE or U switches the transmitter.  Range left to right 0..16 km:
   an echo is a peak, higher for bigger and nearer targets, weaker towards the
   edge of the beam.  The green CRT keeps an afterglow. */
#include <string.h>
#include <math.h>
#include "game.h"

#define RAD_X0 64
#define RAD_X1 576              /* 16 km: 31.25 m a pixel */
#define RAD_Y 168               /* baseline */
#define RAD_HMAX 136
#define RAD_BEAM 8
#define RAD_ESM 9000
#define OIL_N 2
void fire_torpedo(void);
int hunted(void);

#define GLOW_W (RAD_X1 - RAD_X0 + 16)
static u8 (*glow)[GLOW_W];      /* afterglow, only while the radar shows (118 KB) */
static int rad_best, rad_bh;
u8 rad_hit;

/* messages with a digit for '#' */
static void xmsg(const char *s, int col, int digit)
{
    char t[96];
    int i, n = 0;
    for (i = 0; s[i] && n < 94; i++) t[n++] = s[i] == '#' ? '0' + digit : s[i];
    t[n] = 0;
    post_msg(t, col);
}

static int rad_fitted(void) { return game_mode != GM_CAREER || mis_no >= 28; }

static void rad_toggle(void)
{
    if (!(ext_view & 2)) {
        if (!rad_fitted()) { post_msg(S(y_rno), 2); return; }
        ext_view |= 2;
        post_msg(S(y_ropen), 1);
    } else {
        ext_view &= ~2;
        if (rad_tx) post_msg(S(y_ron), 2);
    }
    force_full = 2;
    need_pal = 1;
    rad_hit = 0;
    if (!(ext_view & 2)) { free(glow); glow = NULL; }
    else if (glow) memset(glow, 0, VIEW_H * GLOW_W);
}

static void rad_txt(void)
{
    rad_tx ^= 1;
    if (rad_tx) post_msg(S(y_ron), 2); else post_msg(S(y_roff), 1);
}

/* every frame from handle_input: Y radar view, U transmitter, ; echo sounder */
void rq_tick(void);
void rad_keys(void)
{
    rq_tick();
    if (KH(A_RADAR)) rad_toggle();
    if (map_on) return;
    if (KH(A_RADTX)) {
        if (rad_tx || rad_fitted()) rad_txt();
        else post_msg(S(y_rno), 2);
    }
    if (KH(A_ECHOTOG)) {
        echo_on ^= 1;
        if (echo_on) post_msg(S(y_eon), 2);
        else { echo_cnt = 0; post_msg(S(y_eoff), 1); }
    }
}

/* SPACE released: the transmitter in the radar view, else a torpedo salvo of
   salvo_n + 1 torpedoes fanned 1.4 degrees apart round the bow */
void sv_fire(void)
{
    int n, off, i;
    u16 vb, sh;
    if (gs_lk) return;
    if (ext_view & 2) { rad_txt(); return; }
    if (!salvo_n) { fire_torpedo(); return; }
    n = salvo_n + 1;
    off = -(salvo_n >> 1);
    vb = view_brg; sh = sub_head;
    for (i = 0; i < n; i++) {
        sub_head = sh + (off + i) * 256;
        fire_torpedo();
    }
    sub_head = sh;
    view_brg = peri_rel ? vb : sh;
}

/* ---------------------------------------------------------------- 4 / 5 / 6 */
static u8 *rp_low(void)
{
    int i, c = 60;
    u8 *w = NULL;
    for (i = 0; i < 6; i++) if (sec_cond[i] < c) { c = sec_cond[i]; w = &sec_cond[i]; }
    return w;
}
void nf_keys(void)
{
    if (KHS(SC_4)) { salvo_n = (salvo_n + 1) & 3; xmsg(S(x_salvo), 1, salvo_n + 1); }
    if (KHS(SC_5)) {
        if ((sub_depth >> 8) < 15) xmsg(S(x_oilsurf), 3, 0);
        else if (oil_used >= OIL_N) xmsg(S(x_oilnone), 3, 0);
        else { oil_used++; oil_t = 10; xmsg(S(x_oil), 1, OIL_N - oil_used); }
    }
    if (KHS(SC_6)) {
        if (docked) xmsg(S(x_repdock), 1, 0);
        else {
            rp_on ^= 1;
            if (!rp_on) xmsg(S(x_repoff), 1, 0);
            else if (rp_low()) xmsg(S(x_repon), 1, 0);
            else { rp_on = 0; xmsg(S(x_repnone), 1, 0); }
        }
    }
}

static int hunt_near(void)
{
    int i;
    for (i = 0; i < CONV_SLOTS; i++)
        if (ships[i][SH_TYPE] && ships[i][SH_STATE] == ST_HUNT && ships[i][SH_DIST + 1] < 5000 / 256) return 1;
    return 0;
}

/* the oil reaches the surface: hunters within 4 km may take it for a kill */
static void oil_res(void)
{
    int i, seen = 0, fooled = 0;
    for (i = 0; i < CONV_SLOTS; i++) {
        u8 *ix = ships[i];
        int ch;
        if (!ix[SH_TYPE] || ix[SH_STATE] != ST_HUNT || ix[SH_DIST + 1] >= 4000 / 256) continue;
        seen++;
        ch = difficulty == 0 ? 192 : difficulty == 1 ? 128 : 85;
        if ((rnd() & 255) >= ch) continue;
        ix[SH_STATE] = ST_CRUISE;
        ix[SH_LOST] = 190;               /* deaf for about 6 game minutes */
        fooled++;
    }
    if (!seen) return;
    if (fooled) xmsg(S(x_oilok), 3, 0); else xmsg(S(x_oilno), 2, 0);
}

/* once a game second */
void nf_tick(void)
{
    if (docked) {                       /* the dock refills the guns and decoys */
        gun_ammo = 120;
        mg_rnd = MG_RNDS;
        oil_used = oil_t = rp_on = 0;
        return;
    }
    if (oil_t && --oil_t == 0) oil_res();
    if (!rp_on) return;
    if (hunt_near()) {                  /* hammering is heard: pause */
        if (!rp_p) { rp_p = 1; xmsg(S(x_repp), 3, 0); }
        return;
    }
    rp_p = 0;
    if (++rp_acc < crew_repair()) return;   /* experienced crew (EP 298) */
    rp_acc = 0;
    {
        u8 *w = rp_low();
        if (!w) { rp_on = 0; xmsg(S(x_repdone), 3, 0); return; }
        (*w)++;
        dmg_recalc();
    }
}

/* escorts may take a bearing on the transmissions (once a game second) */
void radar_esm(void)
{
    int i;
    if ((sub_depth >> 8) >= 15) return;
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        if (!ix[SH_TYPE] || ix[SH_STATE] == ST_SINK || !ty_flag(ix, TF_ESCORT)) continue;
        if (W16(ix, SH_DIST) >= RAD_ESM) continue;
        if ((rnd() & 15) < 2) contact(ix);
    }
}

/* ---------------------------------------------------------------- the A-scope */
static void rad_palette(void)
{
    int i;
    for (i = 0; i < 16; i++) {          /* P7-like green phosphor, glowing white at the core */
        double t = i / 15.0;
        pal_set(C_HYD + i, (int)(8 + 120 * t * t * t), (int)(14 + 230 * pow(t, 0.8)), (int)(10 + 110 * t * t * t));
    }
    pal_apply();
}

static int heights[RAD_X1 - RAD_X0 + 1];
static void peak(int d, int h)
{
    int x, c;
    if (h > RAD_HMAX) h = RAD_HMAX;
    if (d >= 16000) return;
    c = d * (RAD_X1 - RAD_X0) / 16000;
    for (x = -10; x <= 10; x++) {       /* a sharp echo with a broad foot */
        int k = c + x, v;
        if (k < 0 || k > RAD_X1 - RAD_X0) continue;
        v = abs(x) < 3 ? h - abs(x) * h / 8 : (h / 2) * (10 - abs(x)) / 8;
        if (v > heights[k]) heights[k] = v;
    }
}
static int rad_beam(u8 brg)
{
    int a = (s8)(brg - (view_brg >> 8));
    if (a < 0) a = -a;
    return a < RAD_BEAM ? RAD_BEAM - a : 0;
}

void render_radar(void)
{
    static const u8 rmax[10] = {13000 / 256, 14000 / 256, 10000 / 256, 9000 / 256, 4000 / 256, 14000 / 256, 10000 / 256, 13000 / 256, 4000 / 256, 4000 / 256};   /* last: the schooner (EP 299), short range */
    int x, y, i, live, W = RAD_X1 - RAD_X0;
    char t[48];
    const char *msg = NULL;
    if (!glow) glow = calloc(VIEW_H, GLOW_W);
    if (!glow) return;
    if (palette[(C_HYD + 15) * 3 + 1] != 244 || palette[(C_HYD + 15) * 3] != 128) rad_palette();
    /* CRT face: dark, a little lighter in the middle */
    for (y = 0; y < VIEW_H; y++) {
        int dy = abs(y - 112);
        memset(fb + VYR(y) * SCR_W, dy < 80 ? C_HYD + 1 : C_HYD, 640);
        dirty[VYR(y)] = 1;
    }
    memset(heights, 0, sizeof heights);
    rad_bh = 0;
    rad_hit = 0;
    live = rad_tx && (sub_depth >> 8) < 15 && sec_cond[1] >= 50;
    if ((sub_depth >> 8) >= 15) msg = S(y_rdeep);
    else if (sec_cond[1] < 50) msg = S(y_rdmg);
    else if (!rad_tx) msg = S(y_ropen);
    if (live) {
        u8 obj[8];
        int k;
        peak(0, RAD_HMAX - 20);                         /* the main bang */
        for (x = 0; x <= W; x++) {                      /* grass */
            int g = 1 + (rnd() & 3);
            if (g > heights[x]) heights[x] = g;
        }
        memcpy(obj, sub_obj, 8);                        /* land along the bearing */
        for (k = 1; k <= 64; k++) {
            int c;
            move_obj(obj, view_brg >> 8, 250 * 256);
            c = land_obj(obj);
            if (c) {
                int h = c * 16 + (rnd() & 15);
                if (!rad_bh) { rad_bh = 1; rad_best = k * 250; }
                peak(k * 250, h);
                rad_hit = h;
            }
        }
        for (i = 0; i < MAX_SHIPS; i++) {
            u8 *ix = ships[i];
            int f, lim, h;
            if (!ix[SH_TYPE] || ix[SH_STATE] == ST_SINK) continue;
            if (ix[SH_TYPE] == T_ESUB && ix[SH_LOST]) continue;   /* a submerged boat gives no echo */
            if (!(f = rad_beam(ix[SH_BRG + 1]))) continue;
            lim = rmax[(ix[SH_TYPE] - 1) % 10] * 256;
            if (W16(ix, SH_DIST) >= lim) continue;
            h = (lim - W16(ix, SH_DIST)) / 128 * f / 8 + (rnd() & 3) + 3;
            peak(W16(ix, SH_DIST), h);
            rad_hit = h;
            rad_plot[i] = clk_min + 1;                   /* a fix for the chart */
            if (h > rad_bh) { rad_bh = h; rad_best = W16(ix, SH_DIST); }
        }
        {   /* a plane in the beam: a weaker, flickering echo */
            u16 air_radar(void); u8 air_rbrg(void);
            u16 r = air_radar();
            int f;
            if (r && r < 15000 && (f = rad_beam(air_rbrg()))) {
                int h = (15000 - r) / 160 * f / 8 + (rnd() & 7) + 2;
                peak(r, h);
                if (h > rad_bh) { rad_bh = h; rad_best = r; }
            }
        }
    }
    /* phosphor: fade the old picture, draw the new trace bright */
    for (y = 0; y < VIEW_H; y++) {
        u8 *g = glow[y];
        for (x = 0; x <= W; x++) g[x] = g[x] > 24 ? g[x] - g[x] / 5 - 4 : 0;
    }
    if (live || 1) {
        int prev = RAD_Y - heights[0];
        for (x = 0; x <= W; x++) {
            int yy = RAD_Y - (live ? heights[x] : 0), a = prev < yy ? prev : yy, b = prev < yy ? yy : prev;
            for (y = a; y <= b; y++) if (y >= 0 && y < VIEW_H) {
                glow[y][x] = 255;
                if (x > 0 && glow[y][x - 1] < 150) glow[y][x - 1] = 150;     /* halo */
                if (x < W && glow[y][x + 1] < 150) glow[y][x + 1] = 150;
            }
            if (yy > 0 && glow[yy - 1][x] < 110) glow[yy - 1][x] = 110;
            if (yy + 1 < VIEW_H && glow[yy + 1][x] < 110) glow[yy + 1][x] = 110;
            prev = yy;
        }
    }
    for (y = 0; y < VIEW_H; y++) {
        u8 *p = fb + VYR(y) * SCR_W + RAD_X0, *g = glow[y];
        for (x = 0; x <= W; x++) if (g[x] > 20) { int c = C_HYD + 2 + (g[x] * 13 >> 8); if (c > p[x]) p[x] = c; }
    }
    /* graticule: range ticks every 2 km, faint height lines */
    for (i = 0; i <= 8; i++) {
        int gx = RAD_X0 + i * W / 8;
        vline(gx, VYR(RAD_Y + 2), VYR(RAD_Y + (i & 1 ? 6 : 10)), C_HYD + 9);
        for (y = RAD_Y - RAD_HMAX; y < RAD_Y; y += 6) pset(gx, VYR(y), C_HYD + 4);
    }
    for (y = RAD_Y - RAD_HMAX; y < RAD_Y; y += 34) for (x = RAD_X0; x <= RAD_X1; x += 6) pset(x, VYR(y), C_HYD + 4);
    text_sh(64, VYR(14), S(y_radar), C_HYD + 15, C_BLACK, 2);
    sprintf(t, "%03d%c", deg_from_byte(view_brg >> 8), CH_DEG);
    text_sh(300, VYR(14), t, C_HYD + 15, C_BLACK, 2);
    for (i = 0; i <= 4; i++) {
        sprintf(t, i == 4 ? "%d KM" : "%d", i * 4);
        text_ctr(RAD_X0 + i * W / 4 + (i == 4 ? 16 : 0), VYR(RAD_Y + 14), t, C_HYD + 12, 2);
    }
    if (msg) text_ctr(320, VYR(RAD_Y - 70), msg, C_HYD + 14, 2);
    else {
        if (!rad_bh) strcpy(t, S(y_rnone));
        else sprintf(t, "%s %5d%s", S(y_rtgt), rad_best, S(y_rm));
        text_sh(64, VYR(RAD_Y + 34), t, C_HYD + 15, C_BLACK, 2);
    }
    {   /* aerial dial: where it points */
        int cx = 560, cy = VYR(34), a2;
        double an = view_brg * 6.2831853 / 65536;
        circle(cx, cy, 20, C_HYD + 8);
        for (a2 = 0; a2 < 8; a2++) pset(cx + (int)(sin(a2 * 0.785) * 17), cy - (int)(cos(a2 * 0.785) * 17), C_HYD + 10);
        rectfill(cx - 1, cy - 25, 3, 4, C_HYD + 15);
        line(cx, cy, cx + (int)(sin(an) * 16), cy - (int)(cos(an) * 16), C_HYD + 15);
    }
}
