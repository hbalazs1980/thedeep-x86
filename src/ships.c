/* THE DEEP x86 - ships: convoys, escorts, torpedoes, depth charges, enemy guns
 * (port of ships.asm, torp.asm and the gun parts of weapons.asm) */
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "fx.h"

u8 ships[MAX_SHIPS][SH_SIZE];
u8 torps[MAX_TORP][TP_SIZE];
u8 dcs[MAX_DC][DC_SIZE];

/* turn/tick, accel, hunt kn, dc pattern, gun range (100 m), size, hit points, flags */
const u8 ty_tab[NTYPES][8] = {
    {2, 0x10, 0, 0, 0, 16, 1, 0},             /* freighter */
    {1, 0x0C, 0, 0, 0, 18, 2, 0},             /* tanker */
    {5, 0x40, 32, 6, 60, 13, 1, TF_ESCORT},   /* destroyer (Soldati / Navigatori) */
    {6, 0x48, 30, 4, 45, 9, 1, TF_ESCORT},    /* torpedo boat (Spica) */
    {2, 0x20, 10, 0, 0, 7, 1, TF_ALLY},       /* U-class submarine */
    {3, 0x30, 30, 0, 110, 19, 3, TF_ALLY},    /* Arethusa-class cruiser */
    {5, 0x40, 32, 0, 60, 13, 2, TF_ALLY},     /* L-class destroyer */
    {2, 0x10, 0, 0, 0, 20, 2, TF_HOSP},       /* hospital ship */
    {3, 0x20, 0, 0, 0, 7, 1, 0},              /* Italian submarine */
    {1, 0x08, 0, 0, 0, 12, 1, 0},             /* sailing schooner (EP 299): size x sprite px/m = 58 like the others */
};

int ty_flag(const u8 *ix, int f) { return TY(ix, TY_FLAGS) & f; }

int gun_limit(const u8 *iy)
{
    switch (iy[SH_TYPE]) {
    case T_ESUB: case T_TORPBOAT: return 3;
    case T_SCHOONER: return sc_armed(iy) ? 4 : 3;      /* EP 299 */
    case T_DESTROYER: return 5;
    case T_CRUISER: return 12;
    default: return 8;
    }
}

void obj_delta(const u8 *ix, s16 *dx, s16 *dy) { *dx = dsub(OX(ix), sub_x); *dy = dsub(OY(ix), sub_y); }
void tgt_delta(const u8 *ix, s16 *dx, s16 *dy)
{
    *dx = dsub(W16(ix, SH_TX), OX(ix));
    *dy = dsub(W16(ix, SH_TY), OY(ix));
}

void turn_toward(u8 *ix, u8 target, int c)
{
    s8 d;
    c = TY(ix, TY_TURN);
    d = (s8)(target - ix[SH_HEAD]);
    if (!d) return;
    if (d > 0) ix[SH_HEAD] += d < c ? d : c;
    else { int n = -d; ix[SH_HEAD] -= n < c ? n : c; }
}

void speed_toward(u8 *ix, s16 target)
{
    int acc = TY(ix, TY_ACC);
    s16 cur = S16(ix, SH_SPD);
    int diff = target - cur;
    if (!diff) return;
    if (diff > 0) { if (diff <= acc) cur = target; else cur += acc; }
    else { if (-diff <= acc) cur = target; else cur -= acc; }
    S16(ix, SH_SPD) = cur;
}

void ship_move(u8 *ix)
{
    move_obj(ix, ix[SH_HEAD], mulfrac((u16)S16(ix, SH_SPD), 132));
    ship_land(ix);
}

/* ---------------------------------------------------------------- convoy */
static const s16 form_merchant[5][2] = {{0, 0}, {0, -700}, {0, 700}, {-800, -350}, {-800, 350}};
static const s16 form_escort[4][2] = {{1600, 0}, {-300, -1500}, {-300, 1500}, {-1800, 0}};

static void rot_off(u8 h, s16 al, s16 ac, s16 *dx, s16 *dy)
{
    *dx = smul(al, sin_a(h)) + smul(ac, cos_a(h));
    *dy = smul(ac, sin_a(h)) - smul(al, cos_a(h));
}

void ship_place(u8 *ix, int type, const s16 *form)
{
    s16 dx, dy;
    ix[SH_TYPE] = type;
    ix[SH_STATE] = ST_CRUISE;
    ix[SH_HP] = ty_tab[type - 1][TY_HP];
    if (type == T_TORPBOAT) ix[SH_TONS] = 7;
    else if (type == T_DESTROYER) ix[SH_TONS] = 17;
    else if (type == T_TANKER) ix[SH_TONS] = (rnd() & 15) + 78;
    else ix[SH_TONS] = (rnd() & 15) + 42;
    ix[SH_HEAD] = conv_head;
    W16(ix, SH_SPD) = conv_spd;
    rot_off(conv_head, form[0], form[1], &dx, &dy);
    S16(ix, SH_OFFX) = dx;
    S16(ix, SH_OFFY) = dy;
    OX(ix) = OX(conv_obj) + dx;
    OY(ix) = OY(conv_obj) + dy;
    ix[2] = ix[5] = 0;
    ix[SH_PING] = rnd() & 31;
}

static void convoy_spawn_(void)
{
    int i, b;
    u16 cross;
    conv_num++;
    if (mis_rec[MR_CFG] & 7) conv_num = (mis_rec[MR_CFG] & 7) - 1;
    rep_on = atk_sig = conv_alert = conv_seen = 0;
    memset(ships, 0, CONV_SLOTS * SH_SIZE);
    b = rnd() & 3;
    cs_dir = mis_rec[MR_CDIR] < 4 ? mis_rec[MR_CDIR] : b;
    b = (s8)((rnd() & 31) - 16);
    cross = (u16)(rnd() << 7) + 16000;
    conv_obj[2] = conv_obj[5] = 0;
    switch (cs_dir) {
    case 0: OX(conv_obj) = 2400; OY(conv_obj) = cross; conv_head = 64; break;
    case 1: OX(conv_obj) = 62600; OY(conv_obj) = cross; conv_head = 192; break;
    case 2: OY(conv_obj) = 2400; OX(conv_obj) = cross; conv_head = 128; break;
    default: OY(conv_obj) = 62600; OX(conv_obj) = cross; conv_head = 0; break;
    }
    conv_head += b;
    {   /* special operations: the convoy keeps to its lane (EP 303) */
        u16 lx, ly; u8 lh;
        if (sp_lane(&lx, &ly, &lh)) { OX(conv_obj) = lx; OY(conv_obj) = ly; conv_head = lh; }
    }
    cs_base = conv_head;
    conv_spd = ((rnd() & 3) + 7) << 8;
    if (mis_rec[MR_CSPD]) conv_spd = mis_rec[MR_CSPD] << 8;
    conv_zig = 500;
    cs_nm = conv_num + 1 < 6 ? conv_num + 1 : 5;
    cs_ne = (conv_num >> 1) + 1 < 4 ? (conv_num >> 1) + 1 : 3;
    if (game_mode != GM_FREE) {
        cs_nm = mis_rec[MR_NM];
        cs_ne = mis_rec[MR_NE];
        cs_ft = mis_rec[MR_TYPE] == MT_TANK ? mis_rec[MR_GOAL] : 0;
    }
    for (i = 0; i < cs_nm && i < 5; i++) {
        int t;
        if (cs_ft) { cs_ft--; t = T_TANKER; }
        else t = rnd() < 80 ? T_TANKER : T_FREIGHTER;
        ship_place(ships[i], t, form_merchant[i]);
    }
    for (b = 0; b < cs_ne && b < 4; b++)
        ship_place(ships[i + b], rnd() < 110 ? T_TORPBOAT : T_DESTROYER, form_escort[b]);
}
/* a random mission's convoy comes from its code's seed, whatever happened before (mission codes) */
void convoy_spawn(void)
{
    u16 keep = rnd_state;
    if (game_mode == GM_RAND && mis_seed) rnd_state = (u16)(mis_seed ^ (conv_num + 1) * 0x9E37u) | 1;
    convoy_spawn_();
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "convoy %d at %u,%u head %d\n", conv_num, OX(conv_obj), OY(conv_obj), conv_head);
    if (game_mode == GM_RAND && mis_seed) rnd_state = keep;
}

/* the radio report of the convoy; scout = 1: a recce plane's repeat with the range */
static void msg_convoy(int scout)
{
    s16 dx, dy;
    char t[24];
    u16 brg;
    long r;
    {   /* exact metres: the convoy may be more than 32 km away on an axis */
        long ex = (long)OX(conv_obj) - sub_x, ey = (long)OY(conv_obj) - sub_y;
        dx = ex / 2; dy = ey / 2;
        r = (long)sqrt((double)ex * ex + (double)ey * ey);
    }
    brg = atan2_16(dx, dy);
    rc_b = brg >> 8;
    rc_t = clk_min | ((clk_hour | 0x80) << 8);
    sprintf(t, " %03u%c", deg_from_byte(brg >> 8), EQ_CH_DEG);
    if (scout)
        sprintf(t + strlen(t), ", %ld KM", (r + 500) / 1000);
    game_msg_n(scout ? S(m_scout) : S(m_convoy), 1, t);
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "radio %d %02d:%02d%s\n", scout, clk_hour, clk_min, t);
    time_scale = 0;
    snd_play(FX_BEEP, PAN_C);
}

/* a convoy ship went over the edge of the area: when that was the last merchant afloat of a
   reported convoy, the radio says so, once (EP, his wish 2026-12-24); the old report goes */
static void conv_left(void)
{
    int i;
    if (game_mode == GM_TUT || !(rc_t & 0x8000)) return;
    for (i = 0; i < CONV_SLOTS; i++)
        if (ships[i][SH_TYPE] && ships[i][SH_TYPE] < T_DESTROYER && ships[i][SH_STATE] != ST_SINK) return;
    rc_t = 0;
    post_msg(S(s_radio), 1); msg_append(S(r_cgone));
}
static void convoy_tick(void)
{
    int i;
    for (i = 0; i < CONV_SLOTS; i++) if (ships[i][SH_TYPE]) break;
    if (i == CONV_SLOTS) {
        if (conv_wait) { conv_wait--; return; }
        conv_wait = 900;
        convoy_spawn();
        msg_convoy(0);
        return;
    }
    /* found = a convoy ship seen or heard, or the convoy alerted; until then a
       recce plane reports it every 30 game minutes (Malta's Marylands did) */
    if (!conv_seen) {
        if (conv_alert) conv_seen = 1;
        for (i = 0; i < CONV_SLOTS; i++) if (ships[i][SH_TYPE] && ships[i][SH_SEEN]) conv_seen = 1;
        if (!conv_seen && game_mode != GM_TUT && (rc_t & 0x8000)) {
            int now = clk_hour * 60 + clk_min, then = ((rc_t >> 8) & 0x7F) * 60 + (rc_t & 255);
            if ((now - then + 1440) % 1440 >= 30) msg_convoy(1);
        }
    }
    if (getenv("THEDEEP_CGONE")) {      /* test: once reported, the convoy is put 1.5 km from the east edge, eastbound */
        static int moved;
        if (!moved && (rc_t & 0x8000)) {
            moved = 1;
            for (i = 0; i < CONV_SLOTS; i++) if (ships[i][SH_TYPE]) {
                W16(ships[i], 3) = W16(ships[i], 3) - OX(conv_obj) + 63900;
                W16(ships[i], 6) = W16(ships[i], 6) - OY(conv_obj) + 30000;
                ships[i][SH_HEAD] = ships[i][SH_THEAD] = 64;
            }
            W16(conv_obj, 3) = 63900; W16(conv_obj, 6) = 30000; conv_head = cs_base = 64;
        }
    }
    move_obj(conv_obj, conv_head, mulfrac(conv_spd, 132));
    conv_land();
    if (--conv_zig) return;
    conv_zig = 420;
    if (sp_mines()) return;             /* on the lane: no zigzag (EP 303) */
    conv_head = cs_base + (s8)((rnd() & 31) - 16);
}

/* ---------------------------------------------------------------- per tick */
static void ship_tick(u8 *ix, int slot);

void ships_tick(void)
{
    int i;
    if (fk_eng) fk_eng--;
    convoy_tick();
    if (!spec_op) sc_spawn_tick();      /* schooners (EP 299); none in the special operations */
    pair_tick();                        /* escorts working in pairs, hard (EP 299) */
    if (fired_t) fired_t--;
    for (i = 0; i < MAX_SHIPS; i++) if (ships[i][SH_TYPE]) ship_tick(ships[i], i);
    torps_tick();
    dcs_tick();
}

int can_see(void)
{
    u8 d = sub_depth >> 8;
    if (d < 6) return 1;
    if (d >= 15) return 0;
    return peri_up;
}

static void ship_seen_check(u8 *ix)
{
    u16 d = W16(ix, SH_DIST);
    ix[SH_SEEN] = 0;
    if (can_see() && ship_vis(ix) >= d) { ix[SH_SEEN] = 1; return; }
    if (d <= crew_hydro() && ix[SH_TYPE] != T_SCHOONER) ix[SH_SEEN] = 2;   /* a schooner has no screw to hear (EP 299) */   /* the hydrophone hears farther with an experienced crew (EP 298) */
}

static void ship_sinking(u8 *ix)
{
    speed_toward(ix, 0);
    ship_move(ix);
    ix[SH_SINK] += 2;
    if (ix[SH_SINK] < 250) return;
    if (ty_flag(ix, TF_ALLY)) { ix[SH_TYPE] = 0; game_msg(S(m_fsunk), 2); return; }
    if (ix[SH_LOST] == 0xA5) { ix[SH_TYPE] = 0; team_t += ix[SH_TONS]; return; }
    if (ix[SH_TYPE] == T_HOSP) { ix[SH_TYPE] = 0; mis_result = 4; game_msg(S(m_hosp), 2); return; }
    ship_hit_at[(ix - ships[0]) / SH_SIZE] = 127;
    if (ix[SH_LOST] != 0x5A) { kills[ix[SH_TYPE]]++; score_n++; }   /* lessons, and ships already going down in an old save */
    ix[SH_TYPE] = 0;
    post_msg(S(m_sunk), 2);
}

/* IY = enemy ship, fatally hit by us: she counts at once, with her tons (EP 288); 0x5A = counted */
void own_kill(u8 *iy)
{
    if (iy[SH_LOST] != 0x5A && !ty_flag(iy, TF_ALLY))   /* once, at the fatal hit */
        rp_event(iy[SH_TYPE] < T_DESTROYER || iy[SH_TYPE] == T_HOSP || iy[SH_TYPE] == T_SCHOONER ? RPE_MERCH : RPE_WAR, OX(iy), OY(iy), iy[SH_TYPE]);
    iy[SH_STATE] = ST_SINK;
    iy[SH_SINK] = 0;
    score_t += iy[SH_TONS];
    if (game_mode == GM_TUT || ty_flag(iy, TF_ALLY) || iy[SH_TYPE] == T_HOSP) return;
    kills[iy[SH_TYPE]]++;
    score_n++;
    iy[SH_LOST] = 0x5A;
}

static void merchant_tick(u8 *ix)
{
    s16 dx, dy;
    s16 spd;
    if (sp_anchored(ix)) return;        /* at anchor in the harbour (EP 303) */
    if (conv_alert) { speed_toward(ix, conv_spd + 0x300); ship_move(ix); return; }
    W16(ix, SH_TX) = OX(conv_obj) + S16(ix, SH_OFFX);
    W16(ix, SH_TY) = OY(conv_obj) + S16(ix, SH_OFFY);
    tgt_delta(ix, &dx, &dy);
    if (approx_dist(dx, dy) >= 200) {
        turn_toward(ix, atan2_16(dx, dy) >> 8, 2);
        spd = conv_spd + 0x200;
    } else {
        turn_toward(ix, conv_head, 2);
        spd = conv_spd;
    }
    speed_toward(ix, spd);
    ship_move(ix);
}

u16 eff_skill(void)
{
    int a = mis_rec[MR_SKILL] + difficulty - 1;
    if (a < 0) a = 0;
    if (a > 5) a = 5;
    return a;
}

static u16 detect_range0(u8 *ix)
{
    u8 d = sub_depth >> 8;
    u32 hl;
    if (fired_t) return 5000;
    if (d < 6) return (cur_vis >> 1) + 800;
    if (d < 15 && peri_up) return (cur_vis >> 3) + 300;
    {
        int k = sub_spd >> 8;
        if (k < 0) k = -k;
        hl = (u32)k * 160 + 350;
    }
    if (ix[SH_STATE] == ST_HUNT) hl += 700;
    if (echo_on) hl += ECHO_HEAR;
    hl = wx_sonar((u16)hl);
    if (bot_st == 1) hl >>= 2;     /* silent on the bottom: a quarter (EP 298) */
    if (d >= 80) hl >>= 1;
    return (u16)hl;
}

u16 detect_range(u8 *ix)
{
    u16 hl = detect_range0(ix);
    int k = eff_skill();
    return sp_detect(ix, hl + (u16)((hl >> 2) * k));   /* the harbour guards (EP 303) */
}

int pan_of_ship(const u8 *ix)
{
    u8 a = ix[SH_BRG + 1] - (sub_head >> 8);
    if (a < 16 || a >= 240) return PAN_C;
    return a < 128 ? PAN_R : PAN_L;
}

void contact(u8 *ix)
{
    u16 m;
    int b;
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "contact slot %d dist %u\n", (int)(ix - ships[0]) / SH_SIZE, W16(ix, SH_DIST));
    ix[SH_LOST] = 0;
    m = W16(ix, SH_DIST) >> 4;
    b = (int)(rnd() & 7) - 4;
    W16(ix, SH_TX) = sub_x + (u16)((s16)(m * b) >> 2);
    m = W16(ix, SH_DIST) >> 4;
    b = (int)(rnd() & 7) - 4;
    W16(ix, SH_TY) = sub_y + (u16)((s16)(m * b) >> 2);
    if (ix[SH_STATE] == ST_HUNT) return;
    ix[SH_STATE] = ST_HUNT;
    ix[SH_TIMER] = 0;
    if (!conv_alert) { game_msg(S(m_detected), 2); time_scale = 0; }
}

static void drop_charge(u8 *ix)
{
    int i, a;
    u8 *iy = NULL;
    for (i = 0; i < MAX_DC; i++) if (!dcs[i][0]) { iy = dcs[i]; break; }
    if (!iy) return;
    iy[0] = 1;
    iy[1] = ix[3]; iy[2] = ix[4]; iy[3] = ix[6]; iy[4] = ix[7];
    iy[5] = 0;
    if (ix[SH_LOST] < 4) a = (sub_depth >> 8) + (int)(rnd() & 31) - 16;
    else a = (rnd() & 127) + 20;
    if (a < 12) a = 12;
    if (a > 240) a = 240;
    iy[6] = a;
    if (dc_msg_t) return;
    dc_msg_t = 60;
    game_msg(S(m_dc), 2);
    snd_play(FX_SPLASH, pan_of_ship(ix));
}

/* escorts working in pairs (EP 299, hard only): when two or more hunt us within 3 km, one LISTENS (8 kn,
   circling 256-768 m from her contact, no charges) and the other ATTACKS: no ASDIC pings, steered by the
   listener's fix (position and contact age), full hunting speed down to 12 kn inside 768 m, her pattern
   from 60 m with half as many charges again; right after it they change roles.  The fix is only as good
   as the listener's contact: 9 missed listens (~36 s) and both hunt singly again. */
s8 pr_l = -1, pr_a = -1;                /* [S] slots of the listener and the attacker */
u8 pr_run, pr_msg;                      /* [S] the attacker's run has started; the message of this hunt is out */
static int pair_ok(int i)
{
    u8 *ix = ships[i];
    return i >= 0 && i < MAX_SHIPS && ix[SH_TYPE] && ty_flag(ix, TF_ESCORT) && ix[SH_STATE] == ST_HUNT && W16(ix, SH_DIST) < 3000;
}
void pair_tick(void)
{
    int i, n = 0, hunt = 0, best = -1, other = -1;
    if (pr_l >= 0 && !(pair_ok(pr_l) && pair_ok(pr_a) && ships[pr_l][SH_LOST] < 9)) {
        if (getenv("THEDEEP_TRACE")) fprintf(stderr, "pair off: %d %d lost %d dist %u %u st %d %d\n", pair_ok(pr_l), pair_ok(pr_a), ships[pr_l][SH_LOST], W16(ships[pr_l], SH_DIST), W16(ships[pr_a], SH_DIST), ships[pr_l][SH_STATE], ships[pr_a][SH_STATE]);
        if (pr_a >= 0 && ships[pr_a][SH_TYPE] && ships[pr_a][SH_LOST] < ships[pr_l][SH_LOST]) ships[pr_a][SH_LOST] = ships[pr_l][SH_LOST];   /* she had no contact of her own */
        pr_l = pr_a = -1;
    }   
    for (i = 0; i < MAX_SHIPS; i++) {
        if (ships[i][SH_TYPE] && ty_flag(ships[i], TF_ESCORT) && ships[i][SH_STATE] == ST_HUNT) hunt = 1;
        if (pr_l >= 0 || !pair_ok(i)) continue;
        n++;
        if (best < 0 || ships[i][SH_LOST] < ships[best][SH_LOST] ||
            (ships[i][SH_LOST] == ships[best][SH_LOST] && W16(ships[i], SH_DIST) < W16(ships[best], SH_DIST))) { other = best; best = i; }
        else if (other < 0 || W16(ships[i], SH_DIST) < W16(ships[other], SH_DIST)) other = i;
    }
    if (!hunt) pr_msg = 0;
    if (difficulty < 2 || game_mode == GM_TUT) { pr_l = pr_a = -1; return; }
    if (pr_l < 0 && n >= 2 && ships[best][SH_LOST] < 2) {     /* the one with the freshest contact listens */
        pr_l = (s8)best; pr_a = (s8)other; pr_run = 0;
        if (getenv("THEDEEP_TRACE")) fprintf(stderr, "pair listener %d attacker %d\n", pr_l, pr_a);
        if (!pr_msg) { pr_msg = 1; game_msg(S(pr_two), 2); }
    }
    if (pr_l < 0) return;
    {   /* the attacker runs at the listener's fix: her position and her contact age */
        u8 *a = ships[pr_a], *l = ships[pr_l];
        W16(a, SH_TX) = W16(l, SH_TX); W16(a, SH_TY) = W16(l, SH_TY);
        a[SH_LOST] = l[SH_LOST];
        if (a[SH_DROPS]) pr_run = 1;
        else if (pr_run) {                 /* pattern done: change roles at once */
            a[SH_TIMER] = 0;
            s8 t = pr_l; pr_l = pr_a; pr_a = t; pr_run = 0;
            if (getenv("THEDEEP_TRACE")) fprintf(stderr, "pair swap: listener %d attacker %d\n", pr_l, pr_a);
        }
    }
}
static int pair_role(const u8 *ix)
{
    int s = (int)(ix - ships[0]) / SH_SIZE;
    return s == pr_l ? 1 : s == pr_a ? 2 : 0;
}

static void destroyer_tick(u8 *ix)
{
    s16 dx, dy;
    int role = pair_role(ix);
    if (W16(ix, SH_DIST) < 45 && (sub_depth >> 8) < 12 && !(clk_sec & 3)) {
        add_damage_z(30, 1);
        sub_depth = (12 << 8) | (sub_depth & 255);
        game_msg(S(m_ram), 2);
        snd_play(FX_BOOM, PAN_C);
    }
    if (!((clk_sec + ix[SH_PING]) & 3)) {
        if (ix[SH_LOST] >= 100) ix[SH_LOST]--;
        else if (role == 2) ;           /* the attacker goes by the listener's fix (pair_tick) */
        else if (detect_range(ix) >= W16(ix, SH_DIST)) contact(ix);
        else if (ix[SH_STATE] == ST_HUNT) {
            if (++ix[SH_LOST] >= 50) { ix[SH_STATE] = ST_CRUISE; game_msg(S(m_lost), 3); }
        }
    }
    if (ix[SH_STATE] == ST_HUNT) {
        int drop = 0;
        if ((s8)(--ix[SH_PING]) < 0) {
            ix[SH_PING] = 30;
            if (W16(ix, SH_DIST) < 7000 && role != 2) snd_play(FX_PING, pan_of_ship(ix));   /* the attacker runs in silent */
        }
        if (role == 1) {                /* the listener: 500-900 m off her contact, circling, no charges */
            u16 d;
            u8 b;
            tgt_delta(ix, &dx, &dy);
            d = approx_dist(dx, dy);
            b = atan2_16(dx, dy) >> 8;
            turn_toward(ix, d < 256 ? b + 128 : d > 768 ? b : b + 64, 5);
            ix[SH_DROPS] = 0; ix[SH_TIMER] = 0;
            speed_toward(ix, 8 << 8);
            ship_move(ix);
            return;
        }
        if (ix[SH_TIMER]) {
            u8 t = ix[SH_TIMER]--;
            if (t >= 25) drop = 1;
        }
        if (!drop) {
            u16 d;
            tgt_delta(ix, &dx, &dy);
            d = approx_dist(dx, dy);
            turn_toward(ix, atan2_16(dx, dy) >> 8, 5);
            if (d < (role == 2 ? 60 : 140) && !ix[SH_TIMER]) {    /* the paired attacker: from 60 m, half as many again */
                ix[SH_DROPS] = role == 2 ? TY(ix, TY_DCS) * 3 / 2 : TY(ix, TY_DCS);
                ix[SH_TIMER] = 50;
            }
        }
        if (ix[SH_DROPS] && !(clk_sec & 1)) { ix[SH_DROPS]--; drop_charge(ix); }
        {
            int near = 0;
            if (role == 2) { tgt_delta(ix, &dx, &dy); near = approx_dist(dx, dy) < 768; }
            speed_toward(ix, near ? 12 << 8 : TY(ix, TY_HUNT) << 8);   /* the attacker slows to 12 kn inside 768 m */
        }
        ship_move(ix);
        return;
    }
    if (sp_patrol(ix)) return;          /* a harbour guard on her beat (EP 303) */
    if (fk_eng) {
        W16(ix, SH_TX) = fk_x;
        W16(ix, SH_TY) = fk_y;
        tgt_delta(ix, &dx, &dy);
        turn_toward(ix, atan2_16(dx, dy) >> 8, 0);
        speed_toward(ix, TY(ix, TY_HUNT) << 8);
        ship_move(ix);
        return;
    }
    W16(ix, SH_TX) = OX(conv_obj) + S16(ix, SH_OFFX);
    W16(ix, SH_TY) = OY(conv_obj) + S16(ix, SH_OFFY);
    tgt_delta(ix, &dx, &dy);
    if (approx_dist(dx, dy) >= 300) {
        turn_toward(ix, atan2_16(dx, dy) >> 8, 4);
        speed_toward(ix, conv_spd + 0x800);
    } else {
        turn_toward(ix, conv_head, 3);
        speed_toward(ix, conv_spd);
    }
    ship_move(ix);
}

static int outchk(u16 v) { return v < 600 || v >= 65400; }

/* a surface ship's hull (80 m, 5 m deep, as the outside view draws it) touching ours: the gauge shows
   our keel depth and the top of our standards is 10.8 m higher, so above 15.8 m a ship passing
   right over us hits it.  Same as the outside view shows: no collision there means no overlap in the picture. */
int hull_hits(const u8 *ix)
{
    int dist = W16(ix, SH_DIST);
    double rb, rh, fwd, lat;
    if (ix[SH_TYPE] == T_ESUB || ix[SH_TYPE] == T_ALLYSUB || ix[SH_TYPE] == T_SCHOONER || ix[SH_STATE] == ST_SINK || dist >= 75 || sub_depth >= 4045) return 0;
    rb = (u16)(W16(ix, SH_BRG) - sub_head) * (2 * M_PI / 65536);
    rh = (u8)(ix[SH_HEAD] - (sub_head >> 8)) * (2 * M_PI / 256);
    fwd = dist * cos(rb); lat = fabs(dist * sin(rb));
    return lat < 8 && fabs(fwd) < 40 * fabs(cos(rh)) + 6 * fabs(sin(rh)) + 29;
}

static void hull_touch(u8 *ix)
{
    if ((clk_sec & 3) || !hull_hits(ix)) return;
    add_damage_z(30, 1);
    sub_depth = 16 << 8;
    game_msg(S(m_ram), 2);
    snd_play(FX_BOOM, PAN_C);
}

static void ship_tick(u8 *ix, int slot)
{
    int full = 1;
    if (time_scale >= 3) full = !(clk_sec & 3);
    else if (ix[SH_DIST + 1] >= 16) full = !(((slot) ^ clk_sec) & 1);
    if (full) {
        s16 dx, dy;
        obj_delta(ix, &dx, &dy);
        W16(ix, SH_DIST) = approx_dist(dx, dy);
        W16(ix, SH_BRG) = atan2_16(dx, dy);
    }
    ship_seen_check(ix);
    if (ix[SH_STATE] == ST_SINK) { ship_sinking(ix); return; }
    if (outchk(OX(ix)) || outchk(OY(ix))) {     /* over the edge of the area: gone */
        int merch = slot < CONV_SLOTS && ix[SH_TYPE] < T_DESTROYER;
        ix[SH_TYPE] = 0;
        if (merch) conv_left();
        return;
    }
    hull_touch(ix);
    if (ty_flag(ix, TF_ALLY)) { ally_tick(ix, slot); return; }
    if (ix[SH_TYPE] == T_HOSP) { hosp_tick(ix); return; }
    if (ix[SH_TYPE] == T_ESUB) { esub_tick(ix, slot); return; }
    if (ix[SH_TYPE] == T_SCHOONER) { sc_tick(ix); return; }
    enemy_gun(ix);
    if (ty_flag(ix, TF_ESCORT)) destroyer_tick(ix);
    else merchant_tick(ix);
}

/* ---------------------------------------------------------------- depth charges */
void dcs_tick(void)
{
    int i;
    if (dc_msg_t) dc_msg_t--;
    for (i = 0; i < MAX_DC; i++) {
        u8 *iy = dcs[i];
        s16 dx, dy;
        u16 hd, d3;
        int pan, vd;
        u8 a;
        if (!iy[0]) continue;
        iy[5] += 5;
        if (iy[5] < iy[6]) continue;
        iy[0] = 0;
        dx = dsub(W16(iy, 1), sub_x);
        dy = dsub(W16(iy, 3), sub_y);
        hd = approx_dist(dx, dy);
        a = (atan2_16(dx, dy) >> 8) - (sub_head >> 8);
        pan = (a < 16 || a >= 240) ? PAN_C : a < 128 ? PAN_R : PAN_L;
        vd = (sub_depth >> 8) - iy[6];
        if (vd < 0) vd = -vd;
        d3 = approx_dist(vd, hd);
        if (d3 >= 500) { snd_play(FX_FAR, pan); continue; }
        snd_play(FX_DCHG, pan);
        alarm_t = ALARM_T;
        shake = 1;
        if (d3 >= 75) continue;
        add_damage((75 - d3) / 4 + 2);
        flash_col = COL_RED;
        flash_t = 6;
        post_msg(S(m_dcdmg), 2);
    }
}

/* ---------------------------------------------------------------- damage */
void add_damage(int pts) { add_damage_z(pts, -1); }
void add_damage_z(int b, int sec)
{
    if (b >= 10) rp_event(RPE_HIT, sub_x, sub_y, b);   /* attacks, not the strain of depth or a scrape */
    int c, e;
    alarm_t = ALARM_T;
    if (difficulty == 0) { b >>= 1; if (!b) b = 1; }
    else if (difficulty >= 2) { b = b + (b >> 1); if (b > 255) b = 255; }
    e = (sec >= 0 && sec < 6) ? sec : rnd() % 6;
    c = b >= 85 ? 255 : b * 3;
    for (;;) {
        if (sec_cond[e] >= c) { sec_cond[e] -= c; break; }
        c -= sec_cond[e];
        sec_cond[e] = 0;
        if (e == 5) break;
        e = 5;
    }
    dmg_recalc();
    if (sec_cond[1] < 25) peri_up = 0;
}

void dmg_recalc(void)
{
    int i, s = 0;
    for (i = 0; i < 6; i++) s += 100 - sec_cond[i];
    s >>= 1;
    damage = s > 100 ? 100 : s;
}

/* ---------------------------------------------------------------- our torpedoes */
/* where the torpedo struck along her hull: -100 stern .. 100 bow (view.c puts the column and the fires there);
   127 = not known (a gun hit, a loaded game) */
s8 ship_hit_at[MAX_SHIPS], ship_hit_b[MAX_SHIPS];
static void torp_hit(u8 *ix, u8 *iy)
{
    {   /* where her keel line crosses the torpedo's track (shared with the Amiga): p = torpedo - ship,
           u = torpedo course, s = her heading, a = (p x u) / (s x u) metres from her middle */
        long px = (s16)dsub(OX(ix), OX(iy)), py = (s16)dsub(OY(ix), OY(iy));
        long ux = sin_a(ix[8]), uy = -cos_a(ix[8]), sx = sin_a(iy[SH_HEAD]), sy = -cos_a(iy[SH_HEAD]);
        long sxu = sx * uy - sy * ux, half = TY(iy, TY_SIZE) * 15 / 2, a;
        long b = 0;
        if (labs(sxu) < 3065) {        /* end on (|sin| < 0.19): the end nearer to the torpedo (EP 290), */
            a = px * sx + py * sy > 0 ? 92 : -92;   /* abreast of her keel as far as the track runs */
            b = (px * -sy + py * sx) * 100 / (127 * (half ? half : 1));
            b = b > 60 ? 60 : b < -60 ? -60 : b;
        } else a = (px * uy - py * ux) * 127 * 100 / (sxu * (half ? half : 1));   /* % of the half length (u, s scaled by 127) */
        if (getenv("THEDEEP_TRACE")) fprintf(stderr, "torp hit along %ld %% of half length\n", a);
        ship_hit_b[(iy - ships[0]) / SH_SIZE] = (s8)b;
        ship_hit_at[(iy - ships[0]) / SH_SIZE] = a > 92 ? 92 : a < -92 ? -92 : (s8)a;
    }
    ix[0] = 0;
    if (ix[11] & 1) { tq_end((int)(ix - torps[0]) / TP_SIZE, 2, ix); game_msg(S(m_dud), 2); return; }
    snd_play(FX_BOOM, pan_of_ship(iy));
    iy[SH_FLASH] = 30;
    set_ping(iy, ix[8]);
    time_scale = 0;
    game_msg(S(m_hit), 2);
    conv_alert = 1;
    fired_t = 30;
    {
        int slot = (int)(ix - torps[0]) / TP_SIZE;
        if (iy[SH_TYPE] != T_HOSP) {
            u8 c = ix[11];
            if (--iy[SH_HP]) {
                if (!(c & 4) || iy[SH_TYPE] >= T_DESTROYER || --iy[SH_HP]) { tq_end(slot, 1, ix); return; }
            }
        }
        tq_end(slot, 7, ix);    /* torpedo analysis: hit and sunk */
    }
    own_kill(iy);
}

static void torp_one(u8 *ix)
{
    int i;
    if (ix[11] & 0x80) { etorp_one(ix); return; }
    if (ix[11] & 2) {
        ix[8] += (s8)((rnd() & 15) - 7);
        if (!(ix[11] & 8) && W16(ix, 9) < 4570 - 250) {   /* noticed after about 250 m (EP 304) */
            ix[11] |= 8; game_msg(S(m_errat), 2); alarm_t = ALARM_T; time_scale = 0; }   /* plainly told (2026-12-25) */
    }
    {
        u16 ox = OX(ix), oy = OY(ix);
        move_obj(ix, ix[8], 5933);
        if (sp_net_torp(ox, oy, OX(ix), OY(ix))) { if (getenv("THEDEEP_TRACE")) fprintf(stderr, "torpedo in the net\n"); ix[0] = 0; tq_end((int)(ix - torps[0]) / TP_SIZE, 5, ix); post_msg(S(sp_tnet), 3); return; }
    }
    if (land_obj(ix)) { ix[0] = 0; tq_end((int)(ix - torps[0]) / TP_SIZE, 5, ix); post_msg(S(m_tshore), 3); return; }
    if (W16(ix, 9) < 23) { ix[0] = 0; tq_end((int)(ix - torps[0]) / TP_SIZE, 3, ix); post_msg(S(m_miss), 3); return; }
    W16(ix, 9) -= 23;
    tq_track((int)(ix - torps[0]) / TP_SIZE, ix);
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *iy = ships[i];
        u16 d, r;
        int t = iy[SH_TYPE];
        if (!t || iy[SH_STATE] == ST_SINK) continue;
        d = approx_dist(dsub(OX(iy), OX(ix)), dsub(OY(iy), OY(ix)));
        if (t == T_ESUB) { if (iy[SH_LOST]) continue; }
        else if (t != T_HOSP) {
            if (t == T_SCHOONER && d < 40 && !(ix[11] & 16)) { ix[11] |= 16; post_msg(S(sc_under), 3); }   /* 2-3 m draught (EP 299) */
            if (t >= T_ALLYSUB) continue;
            if (t >= T_DESTROYER && (ix[11] & 4)) {
                if (d < 60 && !(ix[11] & 16)) { ix[11] |= 16; post_msg(S(m_under), 3); }
                continue;
            }
        }
        r = (t < T_DESTROYER || t == T_HOSP) ? 70 : t == T_DESTROYER ? 45 : 35;   /* hit distances (EP 290: destroyer 45 m) */
        if (d < r) { torp_hit(ix, iy); return; }
    }
}

void torps_tick(void)
{
    int i;
    for (i = 0; i < MAX_TORP; i++) if (torps[i][0]) torp_one(torps[i]);
    torp_trail_tick();
}

/* the faults a torpedo is fired with: bit 0 dud, bit 1 erratic, bit 2 set deep */
static u8 torp_flags(void)
{
    u8 c = 0;
    int b;
    /* torpedo failures (his choice 2026-12-25 "Kapcsoló, és ritkább hibák", default on): duds 5 %, erratic
       runs easy 0.8 %, normal 1.6 %, hard 2.3 %, set shallow +1.6 % a sea state, a damaged torpedo room up to
       +5 % (EP 304 FINAL, melyseg/.wip/torpedohiba_szabalyok.md); switched off: none (the deep setting still works) */
    if (tf_on && rnd() < 13) c |= 1;
    b = 2 + 2 * difficulty;
    if (tdepth) c |= 4;
    else b += sea_state * 4;
    b += (100 - (sec_cond[0] > 100 ? 100 : sec_cond[0])) * 13 / 100;   /* a damaged torpedo room: +0.5 % per 10 % missing, up to +5 % */
    if (tf_on && rnd() < b) c |= 2;
    if (getenv("THEDEEP_TFFORCE")) c |= atoi(getenv("THEDEEP_TFFORCE")) & 3;   /* test: force a dud (1) / an erratic run (2) */
    return c;
}
/* test: THEDEEP_TFSIM="n tf difficulty sea" -> the share of duds and erratic runs in n firings */
void tf_sim(const char *a)
{
    long n = 100000, d = 0, e = 0, i;
    int t = 1, df = 1, sea = 0;
    sscanf(a, "%ld %d %d %d", &n, &t, &df, &sea);
    tf_on = t; difficulty = df; sea_state = sea; tdepth = 0; sec_cond[0] = 100;
    for (i = 0; i < n; i++) { u8 c = torp_flags(); d += c & 1; e += c >> 1 & 1; }
    printf("tf %d diff %d sea %d: duds %.2f %%, erratic %.2f %%\n", t, df, sea, d * 100.0 / n, e * 100.0 / n);
}

void fire_torpedo(void)
{
    int i;
    u8 *tube = NULL, *ix = NULL, c;
    u16 dir;
    if ((sub_depth >> 8) >= 21) { post_msg(S(m_toodeep), 3); return; }
    for (i = 0; i < 4; i++) if (tubes[i] == 255) { tube = &tubes[i]; break; }
    if (!tube) { post_msg(S(m_notube), 3); return; }
    for (i = 0; i < MAX_TORP; i++) if (!torps[i][0]) { ix = torps[i]; break; }
    if (!ix) return;
    *tube = 0;
    if (reserve) { if (game_mode != GM_TUT) reserve--; *tube = (u8)crew_reload(); }   /* experienced crew (EP 298) */
    rp_event(RPE_TORP, sub_x, sub_y, sub_head >> 8);   /* training: spares never run out (EP 291) */
    ix[0] = 1;
    memcpy(ix + 2, sub_obj + 2, 6);
    dir = sub_head;                          /* always the bow tubes' way, wherever you look (his choice, EP 238) */
    ix[8] = (dir + 128) >> 8;
    W16(ix, 9) = 4570;
    c = torp_flags();
    ix[11] = c;
    tq_fire((int)(ix - torps[0]) / TP_SIZE);
    td_fire();                          /* the director's estimate (EP 298) */
    fired_t = 60;
    peri_rel = 0;                            /* the view swings ahead to watch it run */
    game_msg(S(m_fire), 1);
    snd_play(FX_TORP, PAN_C);
}

/* ---------------------------------------------------------------- enemy gunfire */
void enemy_gun(u8 *ix)
{
    u16 rng;
    int c, b;
    if (title_mode || (sub_depth >> 8) >= 7 || (clk_sec & 7)) return;
    if (!ty_flag(ix, TF_ESCORT)) {
        if (!(ix[SH_TONS] & 1) || !conv_alert) return;
        rng = 2500; c = 20; b = 3;
    } else {
        if (ix[SH_STATE] != ST_HUNT) return;
        rng = 4500; c = 40; b = 6;
    }
    if (W16(ix, SH_DIST) > rng) return;
    snd_play(FX_FAR, pan_of_ship(ix));
    ix[SH_FLASH] = 6;
    if (rnd() < c) {
        add_damage_z(b, 1);
        shake = 1;                      /* no full-screen flash (his realism rule): the boat shudders */
        wsplash(sub_x + (s8)rnd() / 8, sub_y + (s8)rnd() / 8, 0);
        post_msg(S(m_shelled), 2);
    } else {                            /* short or over: a column beside the boat */
        u8 a = rnd();
        u16 d = 40 + (rnd() & 255);
        wsplash(sub_x + mulsin(d, sin_a(a)), sub_y - mulsin(d, cos_a(a)), 0);
        post_msg(S(m_splash), 3);
    }
}

void set_ping(u8 *iy, u8 a)
{
    iy[SH_DROPS] = iy[SH_GUN] ? iy[SH_PING] : a;
    iy[SH_PING] = a;
}

/* nearest visible enemy ship within 4 degrees of the line of sight */
u8 *sight_target(void)
{
    int i;
    u16 best = 0xFFFF;
    u8 *iy = NULL;
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        s16 db;
        if (!ix[SH_TYPE] || ix[SH_STATE] == ST_SINK || ty_flag(ix, TF_ALLY)) continue;
        if (W16(ix, SH_DIST) >= cur_vis) continue;
        db = (s16)(W16(ix, SH_BRG) - view_brg);
        if (abs16(db) >= 0x02D8) continue;
        if (W16(ix, SH_DIST) >= best) continue;
        best = W16(ix, SH_DIST);
        iy = ix;
    }
    return iy;
}

/* IX = ship: is it a target of the mission? */
int is_target(const u8 *ix)
{
    if (ix[SH_STATE] == ST_SINK || ty_flag(ix, TF_ALLY) || ix[SH_TYPE] == T_SCHOONER) return 0;   /* never a mission target (EP 299) */
    if (mis_state == 1 && game_mode != GM_TUT) return bonus_target(ix);   /* objective done: only the bonus task's ships are targets (EP 286, his wish 2026-12-23) */
    switch (mis_rec[MR_TYPE]) {
    case MT_TANK: return ix[SH_TYPE] == T_TANKER;
    case MT_DEST: return ty_flag(ix, TF_ESCORT) != 0;
    case MT_SUB: return ix[SH_TYPE] == T_ESUB;
    case MT_RUN: return 0;
    default:
        if (mis_rec[MR_TYPE] >= MT_LAND) return 0;
        return !ty_flag(ix, TF_ESCORT);
    }
}

/* screw noise (his wish 2026-12-23, rules shared with the EP and the Amiga): keel at 6 m or deeper, the nearest
   moving ship within 1500 m that is not sinking (allies, merchants and the hospital ship too, submarines not);
   100 % right above us, 18 % at 1500 m; beats per second = knots / 3 for warships, knots / 4 for merchants */
void screw_tick(void)
{
    int i, best = 1500, kind = -1, rate = 0, pan = PAN_C;
    if ((sub_depth >> 8) >= 6 && !map_on && !game_over)
        for (i = 0; i < MAX_SHIPS; i++) {
            u8 *ix = ships[i];
            int t = ix[SH_TYPE], d = W16(ix, SH_DIST), kn = abs16(W16(ix, SH_SPD)) >> 8;
            if (!t || t == T_ESUB || t == T_ALLYSUB || t == T_SCHOONER || ix[SH_STATE] == ST_SINK || kn <= 0 || d >= best) continue;
            best = d;
            kind = t == T_FREIGHTER || t == T_TANKER || t == T_HOSP;
            rate = kind ? kn * 100 / 4 : kn * 100 / 3;
            pan = pan_of_ship(ix);
        }
    snd_screw(kind, rate, 4096 - (int)(3359L * best / 1500), pan);
}
