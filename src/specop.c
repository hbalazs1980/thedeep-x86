/* THE DEEP x86 - special operations (EP BUILD 303, melyseg/.wip/kulonleges_szabalyok.md FINAL):
 * six operations of their own menu, only with a running career: periscope photographs (1, 3),
 * mine laying (2, 5), human torpedoes (4) and a raid inside the harbour (6). One key: ENTER.
 * Each one done = a decoration on the uniform and a dagger on the Jolly Roger (jolly.c, uniform.c);
 * the marks live in the career file (career.c car_sp). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "game.h"
#include "gen/bins.h"

u8 spec_op;                      /* 0 = none, 1..6 */
u8 sp_held;                      /* held by the net */
static void trace(const char *s) { if (getenv("THEDEEP_TRACE")) fprintf(stderr, "sp %02d:%02d:%02d %s\n", clk_hour, clk_min, clk_sec, s); }

/* the enemy harbour in the corner of the Sicilian coast (metres) */
#define NET_Y 9000
#define NET_X0 6100
#define NET_X1 13300
#define NET_YE 6100
#define GATE_X0 9600
#define GATE_X1 10200
#define GATE_X 9900               /* the divers' 1-4 km are measured from here */
#define HB_X 10400                /* the middle of the guards' line */
#define HB_Y 9700
#define GUARD0 11                 /* the two guards: free slots 11, 12 (the convoy keeps 0..9) */
static const u16 anch[4][2] = {{9200, 7700}, {10300, 7300}, {11400, 7000}, {12400, 6800}};

static struct {
    u8 got, nm, hits, ch_st, wait, in, alarm, pad;
    u16 last, ch_t, ch_x, ch_y, secs;
    u16 mx[8], my[8], mage[8];
    u8 mlive[8];
} sp;

static int sp_photo(void) { return spec_op == 1 || spec_op == 3; }
int sp_mines(void) { return spec_op == 2 || spec_op == 5; }
int sp_harbour(void) { return spec_op == 3 || spec_op == 4 || spec_op == 6; }   /* net, guards, ships at anchor */
int sp_goal(void) { static const u8 g[7] = {0, 3, 2, 4, 2, 2, 2}; return g[spec_op % 7]; }

void sp_reset(void) { memset(&sp, 0, sizeof sp); sp_held = 0; }

/* ---------------------------------------------------------------- the convoy lane (2, 5) */
/* -> 1 and the start point and heading of the convoy keeping to its straight lane (no zigzag) */
int sp_lane(u16 *x, u16 *y, u8 *head)
{
    if (spec_op == 2) { *x = 40000; *y = 2400; *head = 128; return 1; }     /* south across the area */
    if (spec_op == 5) { *x = 10400; *y = 9700; *head = 121; return 1; }     /* out of the harbour, 170 degrees */
    return 0;
}

/* ---------------------------------------------------------------- the harbour */
static int crosses(long ax, long ay, long bx, long by)
{   /* does a -> b cross the net? (its gate is open only in operation 6) */
    if ((ay < NET_Y) != (by < NET_Y)) {
        long x = ax + (bx - ax) * (NET_Y - ay) / (by - ay ? by - ay : 1);
        if (x >= NET_X0 && x <= NET_X1 && !(spec_op == 6 && x >= GATE_X0 && x <= GATE_X1)) return 1;
    }
    if ((ax < NET_X1) != (bx < NET_X1)) {
        long y = ay + (by - ay) * (NET_X1 - ax) / (bx - ax ? bx - ax : 1);
        if (y >= NET_YE && y <= NET_Y) return 1;
    }
    return 0;
}
static int inside(long x, long y) { return y < NET_Y && x < NET_X1; }

/* the guards are warned */
static void sp_alarm(void)
{
    void contact(u8 *);
    int i;
    sp.alarm = 1;
    for (i = GUARD0; i < GUARD0 + 2; i++)
        if (ships[i][SH_TYPE] == T_TORPBOAT && ships[i][SH_STATE] != ST_SINK) contact(ships[i]);
    conv_alert = 1;
}
/* the guard rule (EP 303): until warned or hunting a guard notices nothing beyond 1024 m */
u16 sp_detect(u8 *ix, u16 r)
{
    int i = (int)(ix - ships[0]) / SH_SIZE;
    if (!sp_harbour() || i < GUARD0 || i > GUARD0 + 1) return r;
    if (sp.alarm || conv_alert || ix[SH_STATE] == ST_HUNT) return r;
    return r > 1024 ? 1024 : r;
}

/* the boat moved from (ox, oy): into the net -> held where she was, the guards warned */
void sp_net_sub(u16 ox, u16 oy)
{
    if (!sp_harbour()) return;
    if (!crosses(ox, oy, sub_x, sub_y)) { sp.in = inside(sub_x, sub_y); return; }
    sub_x = ox; sub_y = oy;
    if (sub_spd > 0) sub_spd = 0;
    if (!sp_held) { sp_held = 1; game_msg(S(sx_net), 2); trace(S(sx_net)); snd_play(FX_RASP, PAN_C); sp_alarm(); time_scale = 0; }
}
/* a torpedo moved from (ox, oy): the net stops it -> 1 */
int sp_net_torp(u16 ox, u16 oy, u16 x, u16 y)
{
    return sp_harbour() && crosses(ox, oy, x, y);
}

/* the anchored ships and the two guards */
static void harbour_setup(void)
{
    static const s16 f0[2] = {0, 0};
    int i;
    memset(ships, 0, CONV_SLOTS * SH_SIZE);
    OX(conv_obj) = anch[0][0]; OY(conv_obj) = anch[0][1];
    conv_spd = 0; conv_head = cs_base = 70;
    for (i = 0; i < 4; i++) {
        u8 *ix = ships[i];
        ship_place(ix, i == 1 ? T_TANKER : T_FREIGHTER, f0);
        OX(ix) = anch[i][0]; OY(ix) = anch[i][1];
        ix[SH_HEAD] = ix[SH_THEAD] = 70 + i * 9;
        W16(ix, SH_SPD) = 0;
    }
    for (i = 0; i < 2; i++) {
        u8 *ix = ships[GUARD0 + i];
        ship_place(ix, T_TORPBOAT, f0);
        OX(ix) = HB_X + (i ? 2200 : -2200); OY(ix) = HB_Y;
        ix[SH_HEAD] = ix[SH_THEAD] = i ? 192 : 64;
        W16(ix, SH_SPD) = 8 << 8;
    }
    conv_wait = 65535;
}
/* an anchored ship keeps her place */
int sp_anchored(u8 *ix)
{
    int i = (int)(ix - ships[0]) / SH_SIZE;
    if (!sp_harbour() || i > 3 || ix[SH_STATE] == ST_SINK) return 0;
    speed_toward(ix, 0);
    ship_move(ix);
    return 1;
}
/* a guard not hunting goes to and fro on her half of the line, the two always on opposite
   ends (centre +-2200 m), turning every 16 minutes */
int sp_patrol(u8 *ix)
{
    int i = (int)(ix - ships[0]) / SH_SIZE, side = (mis_elapsed & 16) ? 1 : -1;
    s16 dx, dy;
    if (!sp_harbour() || i < GUARD0 || i > GUARD0 + 1) return 0;
    if (i == GUARD0 + 1) side = -side;
    W16(ix, SH_TX) = HB_X + side * 2200; W16(ix, SH_TY) = HB_Y;
    tgt_delta(ix, &dx, &dy);
    turn_toward(ix, atan2_16(dx, dy) >> 8, 3);
    speed_toward(ix, approx_dist(dx, dy) > 200 ? 8 << 8 : 0);
    ship_move(ix);
    return 1;
}

/* ---------------------------------------------------------------- setup */
void sp_setup(void)
{
    sp_reset();
    if (!spec_op) return;
    if (sp_harbour()) harbour_setup();
    if (sp_mines()) reserve = 0;
    if (getenv("THEDEEP_SPPOS")) {      /* test: "x y heading-degrees depth [hour] [1 = stopped]" */
        int x = sub_x, y = sub_y, h = 0, d = 0, hr = -1, st = 0;
        sscanf(getenv("THEDEEP_SPPOS"), "%d %d %d %d %d %d", &x, &y, &h, &d, &hr, &st);
        if (st) { telegraph = 1; sub_spd = 0; }
        sub_x = x; sub_y = y; sub_head = h * 65536 / 360; sub_depth = d << 8;
        if (hr >= 0) { clk_hour = hr; clock_tod(); }
    }
    if (sp_harbour()) {                 /* their distances now: a stale 0 would be a contact in the first second */
        int i;
        for (i = 0; i < MAX_SHIPS; i++)
            if (ships[i][SH_TYPE]) {
                long dx = (long)OX(ships[i]) - sub_x, dy = (long)OY(ships[i]) - sub_y;
                W16(ships[i], SH_DIST) = approx_dist((s16)(dx / 2), (s16)(dy / 2)) * 2;
                W16(ships[i], SH_BRG) = atan2_16((s16)(dx / 2), (s16)(dy / 2));
            }
    }
    if (getenv("THEDEEP_SPMINES")) {    /* test: n live mines on the lane, 4..12 km along it */
        int n = atoi(getenv("THEDEEP_SPMINES")), k;
        u16 x, y; u8 h;
        if (sp_lane(&x, &y, &h))
            for (k = 0; k < n && k < 8; k++) {
                long d = 4000 + k * 1200;
                sp.mx[k] = x + (long)sin_a(h) * d / 127; sp.my[k] = y - (long)cos_a(h) * d / 127;
                sp.mage[k] = 600; sp.mlive[k] = 1; sp.nm++;
            }
    }
}

/* ---------------------------------------------------------------- ENTER */
static void say(int id, int c) { post_msg(SI(id), c); trace(SI(id)); time_scale = 0; }
static void say_n(int id, int n)
{
    char t[16];
    say(id, 1);
    sprintf(t, "%d/%d", n, sp_goal());
    msg_append(t);
}
static void photo_take(void)
{
    int i, best = -1, bd = 999;
    snd_play(FX_CREAK, PAN_C);
    for (i = 0; i < CONV_SLOTS; i++) {          /* the merchant nearest to the middle of the view */
        u8 *ix = ships[i];
        int db;
        if (!ix[SH_TYPE] || ix[SH_TYPE] >= T_DESTROYER || ix[SH_SEEN] != 1 || ix[SH_STATE] == ST_SINK) continue;
        db = abs((s16)(W16(ix, SH_BRG) - (u16)(sub_head + peri_rel))) * 360 / 65536;
        if (db < bd) { bd = db; best = i; }
    }
    if (!can_see() || best < 0 || bd > 4) { say(S_sx_pnone, 3); return; }
    {
        u8 *ix = ships[best];
        int asp = (s8)(ix[SH_HEAD] - (W16(ix, SH_BRG) >> 8) - 128);   /* her bow: 0 = towards us */
        if (asp < 0) asp = -asp;
        if (is_night()) say(S_sx_pdark, 3);
        else if (W16(ix, SH_DIST) > (zoom ? 3000 : 1000)) say(S_sx_pfar, 3);
        else if (asp < 30 * 256 / 360 || asp > 128 - 30 * 256 / 360) say(S_sx_pang, 3);
        else if (sp.got >> best & 1) say(S_sx_pold, 3);
        else {
            flash_col = COL_WHITE; flash_t = 2;
            sp.got |= 1 << best; sp.hits++;
            rp_event(RPE_MAIN, OX(ix), OY(ix), 0);
            say_n(S_sx_pgood, sp.hits);
        }
    }
}
static void mine_lay(void)
{
    char t[8];
    if (sp.nm >= 8) { say(S_sx_mno, 2); return; }
    if ((sub_depth >> 8) > 30) { say(S_sx_mdeep, 2); return; }
    if (sp.last && (u16)(sp.secs - sp.last) < 60) { say(S_sx_mwait, 3); return; }
    sp.mx[sp.nm] = sub_x; sp.my[sp.nm] = sub_y; sp.mage[sp.nm] = 0; sp.mlive[sp.nm] = 1;
    sp.nm++;
    sp.last = sp.secs ? sp.secs : 1;
    snd_play(FX_CREAK, PAN_C);
    say(S_sx_mlaid, 1);
    sprintf(t, "%d", 8 - sp.nm);
    msg_append(t);
}
static int still(void) { return (sub_depth >> 8) < 6 && sub_spd > -256 && sub_spd < 256; }
static void chariot_go(void)
{
    long dx = (long)sub_x - GATE_X, dy = (long)sub_y - NET_Y, d = (long)sqrt((double)dx * dx + (double)dy * dy);
    if (sp.ch_st) return;
    if (!is_night() || !still() || d < 1000 || d > 4000) { say(S_sx_cnow0, 2); return; }
    sp.ch_st = 1; sp.ch_t = 300; sp.ch_x = sub_x; sp.ch_y = sub_y;
    say(S_sx_cprep, 1);
}
void sp_key(void)
{
    if (!spec_op || paused || mis_state) return;
    if (sp_photo()) photo_take();
    else if (sp_mines()) mine_lay();
    else if (spec_op == 4) chariot_go();
}

/* ---------------------------------------------------------------- every game second */
static void mine_boom(u8 *iy)
{
    char t[8];
    snd_play(FX_FAR, pan_of_ship(iy));
    iy[SH_FLASH] = 30;
    own_kill(iy);
    conv_alert = 1;
    sp.hits++;
    say(S_sx_mhit, 1);
    sprintf(t, "%d/%d", sp.hits, sp_goal());
    msg_append(t);
}
void sp_tick(void)
{
    int i, k;
    if (!spec_op) return;
    sp.secs++;
    if (sp_held && sub_spd < 0) sp_held = 0;           /* astern: free of the net */
    if (sp_harbour()) conv_wait = 65535;                /* no convoy comes to the harbour */
    for (k = 0; k < sp.nm; k++) {
        if (!sp.mlive[k]) continue;
        if (sp.mage[k] < 600) { sp.mage[k]++; continue; }   /* live after 10 minutes */
        for (i = 0; i < MAX_SHIPS; i++) {               /* any ship within 120 m, escorts too */
            u8 *ix = ships[i];
            if (!ix[SH_TYPE] || ix[SH_STATE] == ST_SINK || ty_flag(ix, TF_ALLY) || ix[SH_TYPE] == T_SCHOONER) continue;
            if (abs((int)OX(ix) - sp.mx[k]) < 120 && abs((int)OY(ix) - sp.my[k]) < 120) { mine_boom(ix); sp.mlive[k] = 0; break; }
        }
        if (sp.mlive[k] && abs((int)sub_x - sp.mx[k]) < 60 && abs((int)sub_y - sp.my[k]) < 60) {   /* our own mine: 60 m */
            sp.mlive[k] = 0;
            snd_play(FX_BOOM, PAN_C);
            flash_col = COL_RED; flash_t = 8; shake = 1;
            add_damage_z(40, 3);
            game_msg(S(m_mine), 2); trace(S(m_mine));
        }
    }
    if (spec_op == 4 && sp.ch_st) {
        long dx = (long)sub_x - sp.ch_x, dy = (long)sub_y - sp.ch_y;
        int near = dx * dx + dy * dy < 500L * 500;
        switch (sp.ch_st) {
        case 1:                                         /* 5 minutes launching: moving or diving stops it */
            if (!still()) { sp.ch_st = 0; say(S_sx_cnow0, 3); break; }
            if (--sp.ch_t == 0) { sp.ch_st = 2; sp.ch_t = 2400; say(S_sx_cgo, 1); }
            break;
        case 2:                                         /* 40 minutes: the charges, the task is done */
            if (--sp.ch_t) break;
            for (i = 0, k = 0; i < 4 && k < 2; i++)
                if (ships[i][SH_TYPE] && ships[i][SH_STATE] != ST_SINK) { snd_play(FX_FAR, PAN_C); ships[i][SH_FLASH] = 30; own_kill(ships[i]); k++; }
            sp_alarm();
            say(S_sx_cboom, 1);
            sp.ch_st = 3; sp.ch_t = 0; sp.wait = 0;
            break;
        case 3:                                         /* 3 minutes stopped within 500 m: the crews back; 50 minutes: lost */
            if (++sp.ch_t >= 3000) { sp.ch_st = 5; say(S_sx_clost, 3); break; }
            if (near && still()) {
                if (++sp.wait >= 180) { sp.ch_st = 4; say(S_sx_cback, 1); }
            } else sp.wait = 0;
            break;
        }
    }
    /* photographs: our own attack before they are done fails it; being seen does not */
    if (sp_photo() && !mis_state && !mis_result && sp.hits < sp_goal() && fired_t) { mis_result = 2; sp.pad = 1; game_msg(S(o_phf), 2); trace(S(o_phf)); }
}

/* -> 1 failed by an attack before the photographs (the fail page says so) */
int sp_failed(void) { return spec_op && sp.pad; }

/* -> 1 the task of the operation is done */
int sp_done(void)
{
    switch (spec_op) {
    case 1: case 2: case 3: case 5: return sp.hits >= sp_goal();
    case 4: return sp.ch_st >= 3;
    case 6: return kills[T_FREIGHTER] + kills[T_TANKER] >= 2;
    }
    return 0;
}
/* the H page: done of goal */
void sp_progress(char *b)
{
    int n = spec_op == 4 ? (sp.ch_st >= 3 ? 1 : 0) : spec_op == 6 ? kills[T_FREIGHTER] + kills[T_TANKER] : sp.hits;
    sprintf(b, "%d%s%d", n, S(h_of), spec_op == 4 ? 1 : sp_goal());
}
/* the H page: the task, and what to do now */
int sp_task(void) { static const int t[7] = {0, S_sx_ptask, S_sx_mtask, S_sx_ptask, S_sx_ctask, S_sx_mtask, S_sx_rtask}; return t[spec_op % 7]; }
int sp_now(void)
{
    if (mis_state || sp_done()) return spec_op == 4 && sp.ch_st == 3 ? S_sx_cnow3 : S_p_home;
    switch (spec_op) {
    case 1: case 3: return S_sx_pnow;
    case 2: case 5: return sp.nm < 8 ? S_sx_mnow1 : S_sx_mnow2;
    case 4: return sp.ch_st == 0 ? S_sx_cnow0 : S_sx_cnow2;
    default: return sp.in ? S_sx_rnow2 : S_sx_rnow1;
    }
}

/* the chart: the net (gate in operation 6), the lane (a dot every 3 km), our mines, the divers' ring */
void sp_chart(int (*xy)(int, int, int *, int *))
{
    int sx, sy, k;
    u16 x, y;
    u8 h;
    if (!spec_op) return;
    if (sp_harbour()) {
        int x0, y0, x1, y1, x2, y2, g0 = -9999, g1 = -9999, gy;
        int v = xy(NET_X0, NET_Y, &x0, &y0) | xy(NET_X1, NET_Y, &x1, &y1) | xy(NET_X1, NET_YE, &x2, &y2);
        if (spec_op == 6) { xy(GATE_X0, NET_Y, &g0, &gy); xy(GATE_X1, NET_Y, &g1, &gy); }
        if (v) {
            for (k = x0; k <= x1; k++) if ((k < g0 || k > g1) && (k & 3) < 2) { pset(k, y0, C_BLACK); pset(k, y0 + 1, C_BLACK); }
            for (k = y2; k <= y1; k++) if ((k & 3) < 2) { pset(x1, k, C_BLACK); pset(x1 + 1, k, C_BLACK); }
        }
    }
    if (sp_lane(&x, &y, &h)) {
        for (k = 0; k < 30; k++) {
            long px = x + (long)sin_a(h) * k * 3000 / 127, py = y - (long)cos_a(h) * k * 3000 / 127;
            if (px < 0 || py < 0 || px > 65535 || py > 65535) break;
            if (xy((int)px, (int)py, &sx, &sy)) { disc(sx, sy, 3, C_BLACK); disc(sx, sy, 2, C_WHITE); }
        }
    }
    for (k = 0; k < sp.nm; k++)
        if (xy(sp.mx[k], sp.my[k], &sx, &sy)) {
            int c = sp.mlive[k] ? (sp.mage[k] >= 600 ? C_RED : C_YELLOW) : C_GREY;
            disc(sx, sy, 4, C_BLACK); disc(sx, sy, 3, c);
        }
    if (spec_op == 4 && sp.ch_st >= 1 && sp.ch_st <= 3 && xy(sp.ch_x, sp.ch_y, &sx, &sy)) {
        circle(sx, sy, 8, C_WHITE); circle(sx, sy, 7, C_BLACK);
    }
}

void sp_io(FILE *f, int wr)      /* after sc_io in a game save */
{
    if (wr) { fwrite(&spec_op, 1, 1, f); fwrite(&sp, sizeof sp, 1, f); fwrite(&sp_car, 2, 1, f); return; }
    if (fread(&spec_op, 1, 1, f) != 1 || fread(&sp, sizeof sp, 1, f) != 1 || fread(&sp_car, 2, 1, f) != 1) { spec_op = 0; sp_reset(); }
    if (spec_op > 6) { spec_op = 0; sp_reset(); }
    if (sp.nm > 8) sp.nm = 8;
}

/* ---------------------------------------------------------------- records, briefing */
/* the six records are the EP's (tools/ep/missions.py, L_sp_recs); here they run as MT_TONS with
   goal 0 (sp_done decides), clear weather (weather) and no hospital ship (hosp_ship) */
void sp_rec_load(void)
{
    memcpy(mis_rec, L_sp_recs + (spec_op - 1) * 16, 16);
    mis_rec[MR_TYPE] = MT_TONS; mis_rec[MR_GOAL] = 0; mis_rec[MR_CFG] = 0;
}
/* the briefing: EP BR_SPEC + n (title, date, lines, 0xFF, the objective) */
const char *sp_brief(void) { return (const char *)brief_tab[lang][EQ_BR_SPEC + spec_op - 1]; }
const char *sp_brief_n(int n) { return (const char *)brief_tab[lang][EQ_BR_SPEC + n]; }
const char *sp_objective(void)
{
    const char *t = sp_brief();
    while ((u8)*t != 0xFF) t += strlen(t) + 1;
    return t + 1;
}
/* the date line of a briefing (the newspaper) */
const char *sp_date(void) { const char *t = sp_brief(); return t + strlen(t) + 1; }

/* ---------------------------------------------------------------- the marks, in the career file */
u8 car_sp;                       /* bit n: operation n+1 done (tqc_io, after car_ct) */
u8 sp_new;                       /* the last one done was new: its decoration (news, uniform) */
u16 sp_car;                      /* the career the operation was started from */
/* the kind of an operation: 0 photographs (1, 3), 1 mines (2, 5), 2 harbour (4, 6) */
int sp_kind(int op) { return op == 1 || op == 3 ? 0 : op == 2 || op == 5 ? 1 : 2; }
/* how many of a kind are done (2 = the bar) */
int sp_kind_n(int k) { int n = 0, i; for (i = 0; i < 6; i++) if ((car_sp >> i & 1) && sp_kind(i + 1) == k) n++; return n; }
int sp_count(void) { int n = 0, i; for (i = 0; i < 6; i++) n += car_sp >> i & 1; return n; }
/* done: the mark goes into the career, if it is still the same career (no second award) */
void sp_mark_done(void)
{
    u16 id = sp_car;
    sp_new = 0;
    if (!spec_op || !career_load() || car_id != id) return;
    if (car_sp >> (spec_op - 1) & 1) return;
    car_sp |= 1 << (spec_op - 1);
    sp_new = 1;
    career_save();
}
