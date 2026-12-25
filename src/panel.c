/* THE DEEP x86 - cabin panel: dials, glass tube gauges, lamps, chart table,
 * status line and message line (port of panel.asm, new 640x480 artwork) */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "game.h"

u16 msg_timer;
static char msg_buf[96];
static int msg_col;
static const char *pm_last;
static u8 panel_bg[PANEL_H * SCR_W];
static int bg_ok, bg_lang = -1;

#define PY(y) (PANEL_Y + (y))
#define CH_X 450
#define CH_Y (PANEL_Y + 6)
#define CH_W 184
#define CH_H 184

static const int msg_cols[4] = {C_WHITE, C_YELLOW, C_RED, C_CYAN};

/* ---------------------------------------------------------------- messages */
/* the radio log: every "RÁDIÓ: ..." and recce plane message, newest in entry 0;
   msg_append() keeps the open entry in step with the message line */
static int rlog_cur = -1, rlog_skip;
static void rlog_sync(void)
{
    if (rlog_cur < 0) return;
    strncpy(rlog_s[0], msg_buf + rlog_skip, RLOG_W - 1);
    rlog_s[0][RLOG_W - 1] = 0;
}
static void rlog_start(const char *s)
{
    const char *r = S(s_radio), *p = S(m_scout);
    size_t nr = strlen(r), np = strchr(p, ':') ? (size_t)(strchr(p, ':') - p + 1) : strlen(p);
    rlog_cur = -1;
    if (title_mode || s == S(y_rn7)) return;
    if (!strncmp(s, r, nr)) rlog_skip = nr;
    else if (!strncmp(s, p, np) || s == S(b_rad) || s == S(y_rmal) ||    /* recce plane, bonus order, Malta */
             s == S(y_apl0) || s == S(y_apl1) || s == S(y_apl2) || s == S(y_apl3) ||   /* plane alarms and air raids (EP 269) */
             s == S(y_ahrb) || s == S(y_abomb) || s == S(y_asunk) || s == S(y_aturn) || s == S(y_afk) || s == S(m_errat)) rlog_skip = 0;   /* an erratic run too (EP 304) */
    else return;
    memmove(rlog_s[1], rlog_s[0], sizeof rlog_s[0] * (RLOG_N - 1));
    memmove(&rlog_t[1], &rlog_t[0], sizeof rlog_t[0] * (RLOG_N - 1));
    if (rlog_n < RLOG_N) rlog_n++;
    rlog_t[0] = clk_hour << 8 | clk_min;
    rlog_cur = 0;
}
void rlog_io(FILE *f, int wr)       /* after the other save tails; an old save has none */
{
    if (wr) { fwrite(&rlog_n, 1, 1, f); fwrite(rlog_t, sizeof rlog_t, 1, f); fwrite(rlog_s, sizeof rlog_s, 1, f); return; }
    if (fread(&rlog_n, 1, 1, f) != 1 || fread(rlog_t, sizeof rlog_t, 1, f) != 1 || fread(rlog_s, sizeof rlog_s, 1, f) != 1 || rlog_n > RLOG_N) rlog_n = 0;
    rlog_cur = -1;
}
void post_msg(const char *s, int col)
{
    if (msg_timer && col == msg_col && s == pm_last && !strcmp(s, msg_buf)) { msg_timer = 300; return; }
    pm_last = s;
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "msg %d %02d:%02d %s\n", col, clk_hour, clk_min, s);
    msg_col = col;
    strncpy(msg_buf, s, sizeof msg_buf - 1);
    msg_buf[sizeof msg_buf - 1] = 0;
    msg_timer = 300;
    rlog_start(s);
    rlog_sync();
}
void game_msg(const char *s, int col) { if (!title_mode) post_msg(s, col); }
void game_msg_n(const char *s, int col, const char *tail) { if (!title_mode) { post_msg(s, col); msg_append(tail); } }
void msg_append(const char *s)
{
    size_t n = strlen(msg_buf);
    strncat(msg_buf, s, sizeof msg_buf - 1 - n);
    pm_last = NULL;
    rlog_sync();
}
void msg_num(long n, int digits)
{
    char t[16];
    sprintf(t, "%*ld", digits, n);
    msg_append(t);
}
void post_msg_n(const char *s, int col, long n, int digits, const char *tail)
{
    post_msg(s, col);
    msg_num(n, digits);
    if (tail) msg_append(tail);
}

void msg_draw(void)
{
    static char last[sizeof msg_buf + 2];
    char cur[sizeof msg_buf + 2];
    if (msg_timer) msg_timer--;
    memset(cur, 0, sizeof cur);
    if (msg_timer) { memcpy(cur, msg_buf, sizeof msg_buf); cur[sizeof msg_buf] = msg_col | 0x10; }
    if (!panel_inval && !memcmp(cur, last, sizeof cur)) return;
    panel_inval = 0;            /* msg_draw comes last of status, panel, message */
    memcpy(last, cur, sizeof cur);
    rectfill(0, MSG_Y, 640, MSG_H, C_BLACK);
    if (msg_timer) {      /* a long message (bonus tasks) in the small font */
        if (text_w(msg_buf, 2) <= 640) text(0, MSG_Y + 1, msg_buf, msg_cols[msg_col & 3], 2);
        else text(0, MSG_Y + 4, msg_buf, msg_cols[msg_col & 3], 1);
    }
}

/* ---------------------------------------------------------------- status line */
static u8 alarm_shown, bell_t;
void status_bar(void)
{
    char t[48];
    int x;
    {   /* redraw only on a change */
        static int32_t last[8] = {-1};
        int32_t sg[8];
        sg[0] = alarm_t && (frame_cnt & 16); sg[1] = clk_day; sg[2] = clk_hour * 60 + clk_min; sg[3] = score_t;
        sg[4] = lang; sg[5] = panel_inval; sg[6] = sg[7] = 0;
        if (!panel_inval && !memcmp(sg, last, sizeof sg)) return;
        memcpy(last, sg, sizeof sg);
    }
    rectfill(0, STAT_Y, 640, STAT_H, C_BLACK);
    if (alarm_t && (frame_cnt & 16)) {
        rectfill(0, STAT_Y, 128, STAT_H, C_WHITE);
        text(0, STAT_Y + 1, S(m_alarm8), C_RED, 2);
    } else text(0, STAT_Y + 1, S(s_name), C_ORANGE, 2);
    x = 9 * 16;
    sprintf(t, "%s%d%s", S(s_daypre), clk_day + 1, S(s_day));
    text(x, STAT_Y + 1, t, C_WHITE, 2);
    sprintf(t, "%02d:%02d", clk_hour, clk_min);
    text(17 * 16, STAT_Y + 1, t, C_WHITE, 2);
    text(24 * 16, STAT_Y + 1, S(s_sunk), C_WHITE, 2);
    sprintf(t, "%6lu", (unsigned long)score_t * 100);
    text(640 - 6 * 16, STAT_Y + 1, t, C_CYAN, 2);
}

void alarm_tick(void)
{
    if (!alarm_t) { alarm_shown = 0; return; }
    alarm_t--;
    if (bell_t) bell_t--;
    else { bell_t = 12; snd_play(FX_BELL, PAN_C); }
}

/* ---------------------------------------------------------------- background */
static void rivet(int x, int y)
{
    pset(x, y, C_STEEL + 7); pset(x + 1, y, C_STEEL + 5);
    pset(x, y + 1, C_STEEL + 5); pset(x + 1, y + 1, C_STEEL + 1);
}

static void dial_face(int cx, int cy, int r, int lo_red)
{
    int i;
    disc(cx + 2, cy + 3, r + 6, C_STEEL);           /* shadow */
    disc(cx, cy, r + 6, C_BRASS + 2);
    ring(cx, cy, r + 3, r + 6, C_BRASS + 5);
    for (i = 0; i < 360; i += 3) {                  /* bezel highlight upper left */
        double a = i * M_PI / 180;
        if (i > 110 && i < 250) pset(cx + (int)((r + 5) * cos(a)), cy - (int)((r + 5) * sin(a)), C_BRASS + 7);
    }
    disc(cx, cy, r + 2, C_FACE);
    disc(cx, cy, r, C_FACE + 1);
    (void)lo_red;
}

/* angle in EP byte units (0 = up, clockwise) -> point at radius r */
static void dpt(int cx, int cy, double r, double ang, int *x, int *y)
{
    double a = ang * 2 * M_PI / 256;
    *x = cx + (int)lround(sin(a) * r);
    *y = cy - (int)lround(cos(a) * r);
}

static void scale_ticks(int cx, int cy, int r, int a0, int span, int n, int major, int red_from)
{
    int i;
    for (i = 0; i <= n; i++) {
        double a = a0 + (double)span * i / n;
        int x0, y0, x1, y1, len = (i % major) ? 4 : 8;
        int c = (red_from >= 0 && i >= red_from) ? C_RED : C_BLACK;
        dpt(cx, cy, r, a, &x0, &y0);
        dpt(cx, cy, r - len, a, &x1, &y1);
        line(x0, y0, x1, y1, c);
        if (!(i % major)) { dpt(cx, cy, r - 1, a + 0.3, &x0, &y0); dpt(cx, cy, r - len, a + 0.3, &x1, &y1); line(x0, y0, x1, y1, c); }
    }
}

static void scale_num(int cx, int cy, int r, double a, const char *s, int c)
{
    int x, y;
    dpt(cx, cy, r, a, &x, &y);
    text(x - text_len(s) * 4, y - 3, s, c, 1);
}

static const int dial_x[4] = {58, 168, 278, 388};
#define DIAL_Y PY(56)
#define DIAL_R 44

static void draw_background(void)
{
    int x, y, i;
    char t[12];
    /* steel plate with brushed lines */
    for (y = 0; y < PANEL_H; y++) {
        int c = C_PANEL + 3 + ((y * 7 + (y >> 3)) % 3 == 0 ? 1 : 0);
        hline(0, 639, PY(y), c);
    }
    hline(0, 639, PY(0), C_PANEL + 7);
    hline(0, 639, PY(1), C_PANEL + 6);
    for (x = 8; x < 640; x += 104) { rivet(x, PY(5)); rivet(x, PY(PANEL_H - 7)); }
    /* dials */
    for (i = 0; i < 4; i++) dial_face(dial_x[i], DIAL_Y, DIAL_R, 0);
    /* depth 0..250 m, red from 100 */
    scale_ticks(dial_x[0], DIAL_Y, DIAL_R - 2, 160, 192, 25, 5, 10);
    for (i = 0; i <= 25; i += 5) { sprintf(t, "%d", i * 10); scale_num(dial_x[0], DIAL_Y, DIAL_R - 17, 160 + 192.0 * i / 25, t, i >= 10 ? C_RED : C_BLACK); }
    /* speed 0..15 kn */
    scale_ticks(dial_x[1], DIAL_Y, DIAL_R - 2, 160, 195, 15, 5, -1);
    for (i = 0; i <= 15; i += 5) { sprintf(t, "%d", i); scale_num(dial_x[1], DIAL_Y, DIAL_R - 16, 160 + 195.0 * i / 15, t, C_BLACK); }
    /* compass */
    scale_ticks(dial_x[2], DIAL_Y, DIAL_R - 2, 0, 256, 36, 9, -1);
    scale_num(dial_x[2], DIAL_Y, DIAL_R - 15, 0, "N", C_RED);
    scale_num(dial_x[2], DIAL_Y, DIAL_R - 15, 64, "E", C_BLACK);
    scale_num(dial_x[2], DIAL_Y, DIAL_R - 15, 128, "S", C_BLACK);
    scale_num(dial_x[2], DIAL_Y, DIAL_R - 15, 192, "W", C_BLACK);
    /* engine telegraph: astern (red), stop, slow, half, full */
    {
        static const int ang[5] = {256 - 71, 256 - 36, 0, 36, 71};
        static const char *lab[5] = {"\x68", "0", "1", "2", "3"};
        for (i = 0; i < 5; i++) {
            int x0, y0, x1, y1;
            dpt(dial_x[3], DIAL_Y, DIAL_R - 2, ang[i], &x0, &y0);
            dpt(dial_x[3], DIAL_Y, DIAL_R - 10, ang[i], &x1, &y1);
            line(x0, y0, x1, y1, i ? C_BLACK : C_RED);
            scale_num(dial_x[3], DIAL_Y, DIAL_R - 18, ang[i], lab[i], i ? C_BLACK : C_RED);
        }
    }
    /* labels under the dials */
    text_ctr(dial_x[0], PY(110), S(pl_depth), C_CREAM, 1);
    text_ctr(dial_x[1], PY(110), S(pl_speed), C_CREAM, 1);
    text_ctr(dial_x[2], PY(110), S(pl_head), C_CREAM, 1);
    /* gauge labels */
    {
        static const int l1[3] = {S_pl_batt, S_pl_air, S_pl_oxy};
        static const int l2[3] = {S_pl_fuel, S_pl_ball, S_pl_dmg};
        for (i = 0; i < 3; i++) {
            text(6, PY(126 + i * 18), SI(l1[i]), C_CREAM, 1);
            text(222, PY(126 + i * 18), SI(l2[i]), C_CREAM, 1);
            rectfill(80, PY(124 + i * 18), 132, 12, C_BLACK);
            rectfill(296, PY(124 + i * 18), 132, 12, C_BLACK);
        }
    }
    text(6, PY(184), S(pl_torp), C_CREAM, 1);
    text(170, PY(184), S(pl_rud), C_CREAM, 1);
    text(330, PY(184), S(pl_time), C_CREAM, 1);
    /* lamp labels */
    text(6, PY(202), S(pl_diesel), C_CREAM, 1);
    text(96, PY(202), S(pl_elec), C_CREAM, 1);
    text(176, PY(202), S(pl_comp), C_CREAM, 1);
    text(256, PY(202), S(pl_peri), C_CREAM, 1);
    /* chart table frame */
    rectfill(CH_X - 6, CH_Y - 4, CH_W + 12, PANEL_H - 6, C_BROWN);
    rect(CH_X - 6, CH_Y - 4, CH_W + 12, PANEL_H - 6, C_BRASS + 6);
    rect(CH_X - 1, CH_Y - 1, CH_W + 2, CH_H + 2, C_BLACK);
    memcpy(panel_bg, fb + PANEL_Y * SCR_W, sizeof panel_bg);
    bg_ok = 1;
    bg_lang = lang;
}

int panel_inval = 1;
void panel_init(void) { bg_ok = 0; panel_inval = 1; }

/* ---------------------------------------------------------------- needles */
static void needle(int cx, int cy, int r, double ang, int col)
{
    int x, y, x2, y2, x3, y3;
    dpt(cx, cy, r, ang, &x, &y);
    dpt(cx, cy, 6, ang + 64, &x2, &y2);
    dpt(cx, cy, 6, ang - 64, &x3, &y3);
    tri(x, y, x2, y2, x3, y3, col);
    {
        int xs, ys;
        dpt(cx, cy, 10, ang + 128, &xs, &ys);
        line(cx, cy, xs, ys, col);
    }
    disc(cx, cy, 4, C_BLACK);
    pset(cx - 1, cy - 1, C_GREY);
}

static void counter(int cx, int cy, int v, int digits)
{
    char t[8];
    sprintf(t, "%0*d", digits, v);
    rectfill(cx - digits * 4 - 2, cy + 18, digits * 8 + 4, 11, C_BLACK);
    text(cx - digits * 4, cy + 20, t, C_CREAM, 1);
}

static void tube(int x, int y, int v, int c, int mark)
{
    int w = v * 128 / 255;
    rectfill(x + 2, PY(y + 2), 128, 8, C_DGREY);
    if (w > 0) {
        rectfill(x + 2, PY(y + 2), w, 8, c);
        hline(x + 2, x + 1 + w, PY(y + 3), c == C_RED ? C_ORANGE : C_WHITE);
    }
    if (mark >= 0) rectfill(x + 2 + mark * 128 / 255 - 1, PY(y), 3, 12, C_RED);
}

static void lamp(int x, int y, int on_col, int on)
{
    disc(x, PY(y), 5, C_BLACK);
    disc(x, PY(y), 4, on ? on_col : C_LAMPOFF);
    if (on) pset(x - 1, PY(y) - 2, C_WHITE);
}

/* ---------------------------------------------------------------- small chart */
static int mp_shift;
static u16 mp_ox, mp_oy;
static int map_xy(u16 x, u16 y, int *sx, int *sy)
{
    s16 dx = dsub(x, mp_ox), dy = dsub(y, mp_oy);
    *sx = CH_X + CH_W / 2 + (dx >> mp_shift);
    *sy = CH_Y + CH_H / 2 + (dy >> mp_shift);
    return *sx >= CH_X && *sx < CH_X + CH_W && *sy >= CH_Y && *sy < CH_Y + CH_H;
}
static void map_box(u16 x, u16 y, int sz, int c)
{
    int sx, sy;
    if (!map_xy(x, y, &sx, &sy)) return;
    rectfill(sx - sz / 2, sy - sz / 2, sz, sz, c);
}
void map_plot_dot(u16 x, u16 y, int c) { map_box(x, y, 2, c); }

static void draw_chart(void)
{
    static const int shifts[3] = {4, 6, 9};
    int i, sx, sy;
    char t[16];
    mp_shift = shifts[map_scale % 3];
    if (map_scale == 2) { mp_ox = mp_oy = 32000; }
    else { mp_ox = sub_x; mp_oy = sub_y; }
    gfx_clip(CH_X, CH_Y, CH_X + CH_W, CH_Y + CH_H);
    rectfill(CH_X, CH_Y, CH_W, CH_H, C_PAPER);
    for (i = 23; i < CH_W; i += 23) { vline(CH_X + i, CH_Y, CH_Y + CH_H - 1, C_PAPER2); hline(CH_X, CH_X + CH_W - 1, CH_Y + i, C_PAPER2); }
    if (map_scale == 2) {
        int x0, y0, x1, y1;
        map_xy(0, 0, &x0, &y0);
        map_xy(64000, 64000, &x1, &y1);
        rect(x0, y0, x1 - x0, y1 - y0, C_BLACK);
        /* land in the whole-area scale */
        for (sy = 0; sy < 64; sy++) for (sx = 0; sx < 64; sx++) {
            int c = land_at(sx * 1024 + 512, sy * 1024 + 512);
            if (c) { int px, py; map_xy(sx * 1024, sy * 1024, &px, &py); rectfill(px, py, 2, 2, C_SAND); }
        }
    }
    map_box(PORT_X, PORT_Y, 4, C_BLACK);
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        if (!ix[SH_TYPE] || !ix[SH_SEEN]) continue;
        if (ix[SH_STATE] == ST_SINK) { map_box(OX(ix), OY(ix), 2, C_GREY); continue; }
        if (ty_flag(ix, TF_ALLY)) { map_box(OX(ix), OY(ix), 5, C_DGREEN); continue; }
        if (ix[SH_TYPE] == T_HOSP) {
            if (map_xy(OX(ix), OY(ix), &sx, &sy)) { rectfill(sx - 4, sy - 1, 9, 3, C_RED); rectfill(sx - 1, sy - 4, 3, 9, C_RED); }
            continue;
        }
        if (is_target(ix) && map_xy(OX(ix), OY(ix), &sx, &sy)) rect(sx - 5, sy - 5, 11, 11, C_BLACK);
        map_box(OX(ix), OY(ix), ty_flag(ix, TF_ESCORT) ? 7 : 5, C_RED);
    }
    {   /* the plane, once spotted (chart aid): a short horizontal red bar, like the EP */
        int px, py;
        u8 ph;
        int air_pos(int *x, int *y, u8 *head);
        if (air_pos(&px, &py, &ph) && map_xy(px, py, &sx, &sy)) rectfill(sx - 3, sy, 7, 2, C_RED);
    }
    for (i = 0; i < MAX_TORP && aid_map; i++) if (torps[i][0] && map_xy(OX(torps[i]), OY(torps[i]), &sx, &sy)) {
        disc(sx, sy, 3, C_BLACK);   /* torpedo: a small filled disc with a dark rim (chart aid): own yellow, enemy red */
        disc(sx, sy, 2, (torps[i][11] & 0x80) ? C_RED : (torps[i][11] & 8) ? C_SAND : C_YELLOW);   /* sand: told running wild (EP 304) */
    }
    if (map_xy(sub_x, sub_y, &sx, &sy)) {
        int ex, ey;
        if (aid_map && (u8)((view_brg >> 8) - (sub_head >> 8) + 1) > 2) {   /* where we are looking (chart aid): a dashed red line */
            int k, vx, vy;
            dpt(sx, sy, 20, (view_brg >> 8), &vx, &vy);
            for (k = 4; k <= 20; k++) if ((k / 2) & 1) pset(sx + (vx - sx) * k / 20, sy + (vy - sy) * k / 20, C_RED), pset(sx + (vx - sx) * k / 20 + 1, sy + (vy - sy) * k / 20, C_RED);
        }
        dpt(sx, sy, 12, (sub_head >> 8), &ex, &ey);
        line(sx, sy, ex, ey, C_BLACK);
        disc(sx, sy, 3, C_BLACK);
    }
    gfx_noclip();
    /* north arrow and scale */
    tri(CH_X + 10, CH_Y + 4, CH_X + 6, CH_Y + 14, CH_X + 14, CH_Y + 14, C_RED);
    vline(CH_X + 10, CH_Y + 12, CH_Y + 20, C_RED);
    rectfill(CH_X, CH_Y + CH_H + 4, CH_W, 12, C_BLACK);
    sprintf(t, "%d KM", (int)(((long)CH_W << mp_shift) / 1000));
    text_ctr(CH_X + CH_W / 2, CH_Y + CH_H + 6, t, C_CREAM, 1);
}

/* ---------------------------------------------------------------- per frame */
void panel_draw(void)
{
    int i, a;
    char t[32];
    {   /* redraw only when something shown has changed (the chart twice a second) */
        static int32_t last[40];
        int32_t sg[40];
        int n = 0;
        sg[n++] = sub_depth >> 8; sg[n++] = abs16(sub_spd) >> 4; sg[n++] = sub_head >> 6; sg[n++] = view_brg >> 9; sg[n++] = telegraph;
        sg[n++] = battery >> 8; sg[n++] = air; sg[n++] = oxygen >> 8; sg[n++] = fuel >> 8; sg[n++] = ballast;
        sg[n++] = damage; sg[n++] = tubes[0] | tubes[1] << 8 | tubes[2] << 16 | (u32)tubes[3] << 24; sg[n++] = reserve;
        sg[n++] = tdepth; sg[n++] = rudder; sg[n++] = planes; sg[n++] = time_scale; sg[n++] = engine;
        sg[n++] = compressor; sg[n++] = peri_up; sg[n++] = rad_tx; sg[n++] = echo_on; sg[n++] = gun_ammo;
        sg[n++] = mg_rnd; sg[n++] = lang; sg[n++] = map_scale; sg[n++] = frame_cnt / 25; sg[n++] = rud_ang;
        if (!panel_inval && !memcmp(sg, last, n * sizeof(int32_t))) return;
        memcpy(last, sg, n * sizeof(int32_t));
    }
    if (!bg_ok || bg_lang != lang) draw_background();
    PM(7);
    memcpy(fb + PANEL_Y * SCR_W, panel_bg, sizeof panel_bg);
    gfx_dirty(PANEL_Y, PANEL_Y + PANEL_H);
    PM(9);
    /* depth */
    a = (sub_depth >> 8);
    needle(dial_x[0], DIAL_Y, DIAL_R - 6, 160 + a * 192.0 / 250, C_RED);
    counter(dial_x[0], DIAL_Y, a, 3);
    {
        int k = abs16(sub_spd);
        double v = k / 256.0;
        if (v > 15) v = 15;
        needle(dial_x[1], DIAL_Y, DIAL_R - 6, 160 + v * 195 / 15, C_RED);
        counter(dial_x[1], DIAL_Y, k >> 8, 2);
    }
    needle(dial_x[2], DIAL_Y, DIAL_R - 6, (sub_head >> 8) + (sub_head & 255) / 256.0, C_RED);
    counter(dial_x[2], DIAL_Y, deg_from_16(sub_head), 3);
    {
        static const int ang[5] = {256 - 71, 256 - 36, 0, 36, 71};
        static const int tn[5] = {S_s_tel0, S_s_tel1, S_s_tel2, S_s_tel3, S_s_tel4};
        needle(dial_x[3], DIAL_Y, DIAL_R - 6, ang[telegraph % 5], C_RED);
        rectfill(dial_x[3] - 40, PY(108), 80, 11, C_BLACK);
        text_ctr(dial_x[3], PY(110), SI(tn[telegraph % 5]), C_CREAM, 1);
    }
    /* gauges */
    tube(80, 124, battery >> 8, (battery >> 8) < 51 ? C_RED : C_CREAM, -1);
    tube(80, 142, air, air < 51 ? C_RED : C_CREAM, -1);
    tube(80, 160, oxygen >> 8, (oxygen >> 8) < 27 ? C_RED : C_CREAM, -1);
    tube(296, 124, fuel >> 8, (fuel >> 8) < 51 ? C_RED : C_CREAM, -1);
    tube(296, 142, ballast, C_CYAN, 128);
    {
        int d = damage * 5 / 2;
        if (d > 255) d = 255;
        tube(296, 160, d, damage >= 50 ? C_RED : C_CREAM, -1);
    }
    /* torpedo tubes */
    for (i = 0; i < 4; i++) lamp(66 + i * 14, 188, tubes[i] == 255 ? C_LAMPY : C_LAMPR, tubes[i] != 0);
    sprintf(t, "%d%c", reserve, tdepth ? 'M' : 'S');
    text(126, PY(184), t, C_CREAM, 1);
    /* rudder */
    rectfill(222, PY(182), 64, 12, C_BLACK);
    {
        int rx = 254 + rud_ang * 24 / 256;
        if (planes) { text(250, PY(184), planes < 0 ? "\x66" : "\x67", C_YELLOW, 1); }
        rectfill(rx - 1, PY(183), 3, 10, C_CREAM);
    }
    {
        static const char *ts[5] = {"X1", "X4", "X8", "X16", "X32"};
        rectfill(372, PY(182), 40, 12, C_BLACK);
        text(378, PY(184), ts[time_scale % 5], C_CREAM, 1);
    }
    lamp(70, 206, C_LAMPR, engine == 1);
    lamp(150, 206, C_LAMPG, engine == 0);
    lamp(236, 206, C_LAMPY, compressor);
    lamp(300, 206, C_LAMPG, peri_up);
    text(320, PY(202), "RADAR", C_CREAM, 1);
    lamp(372, 206, C_LAMPR, rad_tx);
    lamp(388, 206, C_LAMPR, echo_on);
    sprintf(t, "L:%3d G:%3d", gun_ammo, mg_rnd);
    text(452, PY(208), t, C_CREAM, 1);
    PM(10);
    draw_chart();
    PM(11);
}
