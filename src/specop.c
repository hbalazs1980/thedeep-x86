/* THE DEEP x86 - special operations (EP BUILD 303 rules, melyseg/.wip/kulonleges_szabalyok.md):
 * six operations of their own menu, only with a running career: periscope photographs (1, 3),
 * mine laying (2, 5), human torpedoes (4) and a raid inside the harbour (6). One key: ENTER. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "game.h"
#include <math.h>

u8 spec_op;                      /* 0 = none, 1..6 */
u8 sp_held;                      /* held by the net */
static void trace(const char *s) { if (getenv("THEDEEP_TRACE")) fprintf(stderr, "sp %02d:%02d:%02d %s\n", clk_hour, clk_min, clk_sec, s); }

/* the harbour in the corner of the Sicilian coast (metres) */
#define NET_Y 9000
#define NET_X0 6100
#define NET_X1 13300
#define NET_YE 6100
#define GAP_X0 9600
#define GAP_X1 10200
#define GUARD0 11                /* the two guards: free slots 11, 12 (the convoy keeps 0..9) */
static const u16 anch[4][2] = {{9200, 7700}, {10300, 7300}, {11400, 6900}, {12500, 6800}};

static struct {
    u8 film, got, nm, hits, ch_st, pad;
    u16 last, ch_t, ch_x, ch_y, secs;
    u16 mx[8], my[8], mage[8];
    u8 mdep[8], mlive[8];
} sp;

int sp_harbour(void) { return spec_op >= 3; }          /* net and guards: 3, 4, 5, 6 */
static int sp_anch(void) { return spec_op == 3 || spec_op == 4 || spec_op == 6; }   /* ships at anchor */
int sp_mines(void) { return spec_op == 2 || spec_op == 5; }
static int sp_photo(void) { return spec_op == 1 || spec_op == 3; }

void sp_reset(void) { memset(&sp, 0, sizeof sp); sp_held = 0; sp.film = 12; }

/* ---------------------------------------------------------------- the convoy lane (2, 5) */
/* -> 1 and the start point and heading of the convoy keeping to its lane (no zigzag) */
int sp_lane(u16 *x, u16 *y, u8 *head)
{
    if (spec_op == 2) { *x = 2400; *y = 26000; *head = 64 + 10; return 1; }   /* westward from Tunisia's side: draft */
    if (spec_op == 5) { *x = (GAP_X0 + GAP_X1) / 2; *y = NET_Y + 400; *head = 128 + 8; return 1; }   /* out of the harbour, south */
    return 0;
}

/* ---------------------------------------------------------------- the harbour */
static int crosses(long ax, long ay, long bx, long by)
{   /* does a -> b cross the net (not through the gap)? */
    if ((ay < NET_Y) != (by < NET_Y)) {
        long x = ax + (bx - ax) * (NET_Y - ay) / (by - ay ? by - ay : 1);
        if (x >= NET_X0 && x <= NET_X1 && !(x >= GAP_X0 && x <= GAP_X1)) return 1;
    }
    if ((ax < NET_X1) != (bx < NET_X1)) {
        long y = ay + (by - ay) * (NET_X1 - ax) / (bx - ax ? bx - ax : 1);
        if (y >= NET_YE && y <= NET_Y) return 1;
    }
    return 0;
}

/* the guards hear it */
static void sp_alarm(void)
{
    void contact(u8 *);
    int i;
    for (i = 0; i < MAX_SHIPS; i++)
        if (ships[i][SH_TYPE] == T_TORPBOAT && ships[i][SH_STATE] != ST_SINK) contact(ships[i]);
    conv_alert = 1;
}

/* the boat moved from (ox, oy): into the net -> held where she was */
void sp_net_sub(u16 ox, u16 oy)
{
    if (!sp_harbour()) return;
    if (!crosses(ox, oy, sub_x, sub_y)) return;
    sub_x = ox; sub_y = oy;
    if (sub_spd > 0) sub_spd = 0;
    if (!sp_held) { sp_held = 1; game_msg(S(sp_net), 2); trace(S(sp_net)); snd_play(FX_RASP, PAN_C); sp_alarm(); time_scale = 0; }
}
/* a torpedo moved from (ox, oy): the net stops it -> 1 */
int sp_net_torp(u16 ox, u16 oy, u16 x, u16 y)
{
    return sp_harbour() && crosses(ox, oy, x, y);
}

/* the anchored ships and the two guards */
static void harbour_setup(void)
{
    int i;
    for (i = 0; i < 2; i++) {
        static const s16 f0[2] = {0, 0};
        u8 *ix = ships[GUARD0 + i];
        ship_place(ix, T_TORPBOAT, f0);
        OX(ix) = i ? 12000 : 8000; OY(ix) = 9700;
        ix[SH_HEAD] = ix[SH_THEAD] = i ? 192 : 64;
        W16(ix, SH_SPD) = 8 << 8;
        ix[SH_TIMER] = i;
    }
    if (!sp_anch()) return;
    memset(ships, 0, CONV_SLOTS * SH_SIZE);
    OX(conv_obj) = anch[0][0]; OY(conv_obj) = anch[0][1];
    conv_spd = 0; conv_head = cs_base = 70;
    for (i = 0; i < 4; i++) {
        static const s16 f0[2] = {0, 0};
        u8 *ix = ships[i];
        ship_place(ix, i == 1 ? T_TANKER : T_FREIGHTER, f0);
        OX(ix) = anch[i][0]; OY(ix) = anch[i][1];
        ix[SH_HEAD] = ix[SH_THEAD] = 70 + i * 9;
        W16(ix, SH_SPD) = 0;
    }
    conv_wait = 65535;
}
/* an anchored ship keeps still */
int sp_anchored(u8 *ix)
{
    int i = (int)(ix - ships[0]) / SH_SIZE;
    if (!sp_anch() || i > 3 || ix[SH_STATE] == ST_SINK) return 0;
    speed_toward(ix, 0);
    ship_move(ix);
    return 1;
}
/* a guard not hunting patrols along y = 9700 between x 7500 and 12500 */
int sp_patrol(u8 *ix)
{
    int i = (int)(ix - ships[0]) / SH_SIZE;
    u16 tx;
    s16 dx, dy;
    if (!sp_harbour() || i < GUARD0 || i > GUARD0 + 1) return 0;
    tx = ix[SH_TIMER] & 1 ? 7500 : 12500;
    if (abs((int)OX(ix) - tx) < 150) ix[SH_TIMER] ^= 1;
    W16(ix, SH_TX) = tx; W16(ix, SH_TY) = 9700;
    tgt_delta(ix, &dx, &dy);
    turn_toward(ix, atan2_16(dx, dy) >> 8, 3);
    speed_toward(ix, 8 << 8);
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
    if (getenv("THEDEEP_SPPOS")) {      /* test: "x y heading-degrees depth [hour]" */
        int x = sub_x, y = sub_y, h = 0, d = 0, hr = -1, st = 0;
        sscanf(getenv("THEDEEP_SPPOS"), "%d %d %d %d %d %d", &x, &y, &h, &d, &hr, &st);
        if (st) { telegraph = 1; sub_spd = 0; }   /* 6th field 1: stopped */
        sub_x = x; sub_y = y; sub_head = h * 65536 / 360; sub_depth = d << 8;
        if (hr >= 0) { clk_hour = hr; clock_tod(); }
    }
    if (getenv("THEDEEP_SPMINES")) {    /* test: n live mines on the lane, 4..12 km along it */
        int n = atoi(getenv("THEDEEP_SPMINES")), k;
        u16 x, y; u8 h;
        if (sp_lane(&x, &y, &h))
            for (k = 0; k < n && k < 8; k++) {
                long d = 4000 + k * 1200;
                sp.mx[k] = x + (long)sin_a(h) * d / 127; sp.my[k] = y - (long)cos_a(h) * d / 127;
                sp.mdep[k] = 10; sp.mage[k] = 600; sp.mlive[k] = 1; sp.nm++;
            }
    }
}

/* ---------------------------------------------------------------- ENTER */
static void photo_take(void)
{
    int i, best = -1, bd = 999, why = 0;
    if (!sp.film) { post_msg(S(sp_nofilm), 2); trace(S(sp_nofilm)); return; }
    if (!can_see()) { post_msg(S(sp_noview), 2); trace(S(sp_noview)); return; }
    sp.film--;
    snd_play(FX_CREAK, PAN_C);
    flash_col = COL_WHITE; flash_t = 2;
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        int db;
        if (!ix[SH_TYPE] || ix[SH_SEEN] != 1 || ix[SH_STATE] == ST_SINK) continue;
        db = abs((s16)(W16(ix, SH_BRG) - (u16)(sub_head + peri_rel))) * 360 / 65536;
        if (db < bd) { bd = db; best = i; }
    }
    if (best < 0 || bd > 4) why = S_sp_mid;
    else {
        u8 *ix = ships[best];
        int asp = (s8)(ix[SH_HEAD] - (W16(ix, SH_BRG) >> 8) - 128);   /* her bow: 0 = towards us */
        int d = W16(ix, SH_DIST);
        if (asp < 0) asp = -asp;
        if (is_night()) why = S_sp_dark;
        else if (d > (zoom ? 3000 : 1000)) why = S_sp_far;
        else if (asp < 30 * 256 / 360 || asp > 128 - 30 * 256 / 360) why = S_sp_angle;
        else if (spec_op == 1 && ix[SH_TYPE] >= T_DESTROYER) why = S_sp_mid;
        else if (spec_op == 3 && best > 3) why = S_sp_mid;
        else if (sp.got >> best & 1) why = S_sp_have;
        else { sp.got |= 1 << best; why = S_sp_ok; rp_event(RPE_MAIN, OX(ix), OY(ix), 0); }
    }
    {
        char t[16];
        int n = 0;
        for (i = 0; i < 16; i++) n += sp.got >> i & 1;
        post_msg(SI(why), why == S_sp_ok ? 1 : 3);
        sprintf(t, " %d/%d", n, spec_op == 1 ? 3 : 4);
        if (why == S_sp_ok) msg_append(t);
    }
}
static void mine_lay(void)
{
    int d = sub_depth >> 8;
    if (sp.nm >= 8) { post_msg(S(sp_nomine), 2); trace(S(sp_nomine)); return; }
    if (d < 4 || d > 30) { post_msg(S(sp_mdep), 2); trace(S(sp_mdep)); return; }
    if (sp.last && (u16)(sp.secs - sp.last) < 60) { post_msg(S(sp_mwait), 3); trace(S(sp_mwait)); return; }
    sp.mx[sp.nm] = sub_x; sp.my[sp.nm] = sub_y; sp.mdep[sp.nm] = d;
    sp.mage[sp.nm] = 0; sp.mlive[sp.nm] = 1;
    sp.nm++;
    sp.last = sp.secs ? sp.secs : 1;
    snd_play(FX_CREAK, PAN_C);
    {
        char t[16];
        post_msg(S(sp_mlaid), 1); trace(S(sp_mlaid));
        sprintf(t, " %d/8", sp.nm);
        msg_append(t);
    }
}
static void chariot_go(void)
{
    long dx = (long)sub_x - (GAP_X0 + GAP_X1) / 2, dy = (long)sub_y - NET_Y, d = (long)sqrt((double)dx * dx + (double)dy * dy);
    if (sp.ch_st) { post_msg(S(sp_chdone), 3); trace(S(sp_chdone)); return; }
    if (!is_night() || (sub_depth >> 8) >= 6 || (sub_spd >> 8 != 0 && sub_spd >> 8 != -1)) { post_msg(S(sp_chcond), 2); trace(S(sp_chcond)); return; }
    if (d < 1000 || d > 3500) { post_msg(S(sp_chdist), 2); trace(S(sp_chdist)); return; }
    sp.ch_st = 1; sp.ch_t = 300; sp.ch_x = sub_x; sp.ch_y = sub_y;
    post_msg(S(sp_chwork), 1); trace(S(sp_chwork));
}
void sp_key(void)
{
    if (!spec_op || paused) return;
    if (sp_photo()) photo_take();
    else if (sp_mines()) mine_lay();
    else if (spec_op == 4) chariot_go();
}

/* ---------------------------------------------------------------- per game second */
static void mine_boom(u8 *iy)
{
    snd_play(FX_BOOM, pan_of_ship(iy));
    iy[SH_FLASH] = 30;
    own_kill(iy);
    sp.hits++;
    post_msg(S(s_radio), 1); msg_append(S(sp_mhit)); trace(S(sp_mhit));
}
void sp_tick(void)
{
    int i, k;
    if (!spec_op) return;
    sp.secs++;
    if (sp_held && sub_spd < 0) sp_held = 0;           /* astern: free of the net */
    if (sp_anch()) conv_wait = 65535;                   /* no convoy comes to the harbour */
    for (k = 0; k < sp.nm; k++) {
        if (!sp.mlive[k]) continue;
        if (sp.mage[k] < 600) { sp.mage[k]++; continue; }   /* live after 10 minutes */
        for (i = 0; i < MAX_SHIPS; i++) {
            u8 *ix = ships[i];
            if (!ix[SH_TYPE] || ix[SH_STATE] == ST_SINK || ty_flag(ix, TF_ALLY)) continue;
            if (abs((int)OX(ix) - sp.mx[k]) < 120 && abs((int)OY(ix) - sp.my[k]) < 120) { mine_boom(ix); sp.mlive[k] = 0; break; }
        }
        if (sp.mlive[k] && abs((int)sub_x - sp.mx[k]) < 120 && abs((int)sub_y - sp.my[k]) < 120) {   /* our own mine */
            sp.mlive[k] = 0;
            snd_play(FX_BOOM, PAN_C);
            flash_col = COL_RED; flash_t = 8; shake = 1;
            add_damage_z(40, 3);
            game_msg(S(sp_mown), 2); trace(S(sp_mown));
        }
    }
    if (spec_op == 4 && sp.ch_st) {
        long dx = (long)sub_x - sp.ch_x, dy = (long)sub_y - sp.ch_y;
        int near = dx * dx + dy * dy < 500L * 500, still = (sub_depth >> 8) < 6 && (sub_spd >> 8 == 0 || sub_spd >> 8 == -1);
        switch (sp.ch_st) {
        case 1:                                         /* 5 minutes of work, stopped on the surface */
            if (!still) { sp.ch_t = 300; break; }
            if (--sp.ch_t == 0) { sp.ch_st = 2; sp.ch_t = 2400; post_msg(S(sp_chgo), 1); trace(S(sp_chgo)); }
            break;
        case 2:                                         /* 40 minutes: the charges */
            if (--sp.ch_t) break;
            for (i = 0, k = 0; i < 4 && k < 2; i++)
                if (ships[i][SH_TYPE] && ships[i][SH_STATE] != ST_SINK) { snd_play(FX_FAR, PAN_C); ships[i][SH_FLASH] = 30; own_kill(ships[i]); k++; }
            sp_alarm();
            post_msg(S(sp_chboom), 1); trace(S(sp_chboom));
            sp.ch_st = 3; sp.ch_t = 0;
            break;
        case 3:                                         /* back to the ring: 3 minutes stopped there at night */
            sp.ch_t++;
            if (sp.ch_t >= 5400) { sp.ch_st = 5; post_msg(S(sp_chlost), 3); trace(S(sp_chlost)); break; }
            if (near && still && is_night()) {
                if (++sp.pad >= 180) { sp.ch_st = 4; post_msg(S(sp_chback), 1); trace(S(sp_chback)); }
            } else sp.pad = 0;
            break;
        }
    }
    /* photographs: being found out before the work is done fails it */
    if (sp_photo() && !mis_state && (conv_alert || hunted())) { mis_result = 2; post_msg(S(sp_seen), 2); trace(S(sp_seen)); }
}

/* -> 1 the task of the operation is done */
int sp_done(void)
{
    int n = 0, i;
    switch (spec_op) {
    case 1: case 3:
        for (i = 0; i < 16; i++) n += sp.got >> i & 1;
        return n >= (spec_op == 1 ? 3 : 4);
    case 2: case 5: return sp.hits >= 2;
    case 4: return sp.ch_st >= 4;
    case 6: return kills[T_FREIGHTER] + kills[T_TANKER] >= 2;
    }
    return 0;
}

/* the H page's progress line: done of goal, then the film or the mines left */
void sp_progress(char *b)
{
    int n = 0, i;
    switch (spec_op) {
    case 1: case 3:
        for (i = 0; i < 16; i++) n += sp.got >> i & 1;
        sprintf(b, "%d%s%d  %s%d", n, S(h_of), spec_op == 1 ? 3 : 4, S(sp_film), sp.film);
        break;
    case 2: case 5: sprintf(b, "%d%s2  %s%d", sp.hits, S(h_of), S(sp_minel), 8 - sp.nm); break;
    case 4: sprintf(b, "%d%s4", sp.ch_st, S(h_of)); break;
    default: sprintf(b, "%d%s2", kills[T_FREIGHTER] + kills[T_TANKER], S(h_of)); break;
    }
}

/* the chart: the net, the lane, our mines, the pick-up ring */
void sp_chart(int (*xy)(int, int, int *, int *))
{
    int sx, sy, ax, ay, k;
    u16 x, y;
    u8 h;
    if (!spec_op) return;
    if (sp_harbour()) {
        int x0, y0, x1, y1, x2, y2;
        int v0 = xy(NET_X0, NET_Y, &x0, &y0), v1 = xy(NET_X1, NET_Y, &x1, &y1), v2 = xy(NET_X1, NET_YE, &x2, &y2);
        if (v0 | v1 | v2) {
            int g0, g1, gy;
            xy(GAP_X0, NET_Y, &g0, &gy); xy(GAP_X1, NET_Y, &g1, &gy);
            for (k = x0; k <= x1; k++) if ((k < g0 || k > g1) && (k & 3) < 2) { pset(k, y0, C_BLACK); pset(k, y0 + 1, C_BLACK); }   /* the net, dashed */
            for (k = y2; k <= y1; k++) if ((k & 3) < 2) { pset(x1, k, C_BLACK); pset(x1 + 1, k, C_BLACK); }
        }
    }
    if (sp_lane(&x, &y, &h)) {
        for (k = 0; k < 60; k++) {
            long px = x + (long)sin_a(h) * k * 1000 / 127, py = y - (long)cos_a(h) * k * 1000 / 127;
            if (px < 0 || py < 0 || px > 65535 || py > 65535) break;
            if (xy((int)px, (int)py, &sx, &sy) && (k & 1)) { pset(sx, sy, C_WHITE); pset(sx + 1, sy, C_WHITE); }
        }
    }
    for (k = 0; k < sp.nm; k++)
        if (xy(sp.mx[k], sp.my[k], &sx, &sy)) {
            int c = sp.mlive[k] ? (sp.mage[k] >= 600 ? C_RED : C_YELLOW) : C_GREY;
            circle(sx, sy, 2, c); pset(sx, sy, c);
        }
    if (spec_op == 4 && sp.ch_st >= 1 && sp.ch_st <= 3 && xy(sp.ch_x, sp.ch_y, &ax, &ay)) {
        circle(ax, ay, 8, C_WHITE); circle(ax, ay, 7, C_BLACK);
    }
}

/* -> the film left / mines left for the H page, or -1 */
int sp_left(void) { return sp_photo() ? sp.film : sp_mines() ? 8 - sp.nm : -1; }

void sp_io(FILE *f, int wr)      /* after sc_io in a game save */
{
    if (wr) { fwrite(&spec_op, 1, 1, f); fwrite(&sp, sizeof sp, 1, f); return; }
    if (fread(&spec_op, 1, 1, f) != 1 || fread(&sp, sizeof sp, 1, f) != 1) { spec_op = 0; sp_reset(); }
}

/* ---------------------------------------------------------------- records, briefing, marks */
/* type goal flags nm ne skill hour limit sx sy head cwait cdir cspd torp cfg (draft numbers) */
static const u8 sp_rec[6][16] = {
    {MT_TONS, 0, 1, 4, 2, 1,  7, 16,  35, 219,   0,  20, 0xFF, 0, 8, 0},
    {MT_TONS, 0, 1, 4, 2, 1, 19, 20,  70, 120,   0,  60, 0xFF, 8, 4, 0},
    {MT_TONS, 0, 1, 0, 0, 2,  9, 16,  40,  80,   0,   0, 0xFF, 0, 8, 0},
    {MT_TONS, 0, 1, 0, 0, 2, 21, 20,  40,  80,   0,   0, 0xFF, 0, 8, 0},
    {MT_TONS, 0, 1, 4, 2, 2, 20, 20,  40,  80,   0,  90, 0xFF, 8, 4, 0},
    {MT_TONS, 0, 1, 0, 0, 2,  1, 20,  40,  80,   0,   0, 0xFF, 0, 8, 0},
};
void sp_rec_load(void) { memcpy(mis_rec, sp_rec[spec_op - 1], 16); }

/* the briefing text in the format of the career's: title, place/date, body, 0xFF */
const char *sp_brief(void)
{
    static char b[900];
    int n = 0, k = spec_op - 1;
    const char *p[3];
    int i;
    p[0] = SI(S_sp_t1 + k); p[1] = SI(S_sp_d1 + k); p[2] = SI(S_sp_b1 + k);
    for (i = 0; i < 3; i++) { int l = (int)strlen(p[i]); if (n + l + 2 >= (int)sizeof b) break; memcpy(b + n, p[i], l + 1); n += l + 1; }
    b[n++] = 0; b[n] = (char)0xFF;
    return b;
}

/* the operations done: THEDEEP.SPC (6 bits) */
u8 sp_marks;
void sp_marks_load(void)
{
    FILE *f = fopen("THEDEEP.SPC", "rb");
    u8 b[5];
    sp_marks = 0;
    if (!f) return;
    if (fread(b, 1, 5, f) == 5 && !memcmp(b, "TDS1", 4)) sp_marks = b[4] & 63;
    fclose(f);
}
void sp_mark_done(void)
{
    FILE *f;
    if (!spec_op) return;
    sp_marks_load();
    sp_marks |= 1 << (spec_op - 1);
    if (!(f = fopen("THEDEEP.SPC", "wb"))) return;
    fwrite("TDS1", 1, 4, f); fwrite(&sp_marks, 1, 1, f);
    fclose(f);
}
