/* THE DEEP x86 - friendly units and the two-way radio (port of allies.asm,
   subc.asm al_init3 / al_tick3 / fk_tick, subd.asm helpers, radio.asm).
   U-class boats of the 10th Flotilla on a patrol line across the convoy
   route, and Force K (a light cruiser and a destroyer) waiting in Grand
   Harbour.  They think every 4 game seconds (staggered), steer and move in
   between.  Radio: 1 contact report, 2 attack signal, 3 status of the next
   friend, 7 answer the last message; our report and signal are answered. */
#include "game.h"

enum { AS_WAIT = 0, AS_GO = 1, AS_ATTACK = 3, AS_HOME = 4 };
enum { RM_CONTACT = 1, RM_ATTACK, RM_HIT, RM_MISS, RM_LOST, RM_SORTIE, RM_ENGAGE, RM_DAMAGED, RM_STATUS };

static u8 fk_out, al_hits;
static u16 al_d;
static u8 rq_in, rq_m, rq_t, rq_lm, rq_fc;
static int rq_ix = ALLY_SLOT, rq_fol = -1;
u8 rq_ok;                       /* the last message we answered (training step) */
#define RQ_T 100

static void radio_msg(int m, u8 *ix)
{
    radio_q = m;
    radio_ix = (int)(ix - ships[0]) / SH_SIZE;
    radio_tick();
}

/* ---------------------------------------------------------------- setup */
void allies_init(void)
{
    int n = (mis_rec[MR_FLAGS] & MF_SUBS) >> 1, c, sl = ALLY_SLOT;
    u8 *ix;
    fk_eng = fk_out = 0;
    rq_in = rq_t = 0; rq_fol = -1; rq_lm = 0xFF;
    for (c = 0; c < n; c++) {                   /* a patrol line across the route, 10 km apart */
        u16 a = 22000 + c * 10000, b = 32000;
        ix = ships[sl++];
        memset(ix, 0, SH_SIZE);
        ix[SH_TYPE] = T_ALLYSUB;
        ix[SH_HP] = ty_tab[T_ALLYSUB - 1][TY_HP];
        ix[SH_STATE] = AS_WAIT;
        ix[SH_DROPS] = 8;                       /* torpedoes on board */
        ix[SH_TONS] = c;                        /* name index */
        if (mis_rec[MR_CDIR] >= 2) { u16 t = a; a = b; b = t; }   /* N-S route: the line runs west-east */
        OX(ix) = a; OY(ix) = b;
        W16(ix, SH_OFFX) = a; W16(ix, SH_OFFY) = b;
        ix[SH_HEAD] = ix[SH_THEAD] = ix[SH_PING] = rnd();
    }
    if (mis_rec[MR_FLAGS] & MF_FORCEK)          /* Force K in Grand Harbour */
        for (c = 3; c <= 4 && sl < MAX_SHIPS; c++) {
            ix = ships[sl++];
            memset(ix, 0, SH_SIZE);
            ix[SH_TYPE] = c == 3 ? T_CRUISER : T_ALLYDD;
            ix[SH_TONS] = c;
            ix[SH_HP] = ty_tab[ix[SH_TYPE] - 1][TY_HP];
            ix[SH_STATE] = AS_WAIT;
            OX(ix) = PORT_X + (c == 4 ? 2200 : 1200);
            OY(ix) = PORT_Y - 600;
            ix[SH_HEAD] = ix[SH_THEAD] = 64;
        }
    es_init();
}

/* ---------------------------------------------------------------- helpers */
static void set_tgt(u8 *ix, u16 x, u16 y) { W16(ix, SH_TX) = x; W16(ix, SH_TY) = y; }
static u16 tgt_dist(const u8 *ix) { return approx_dist(dsub(W16(ix, SH_TX), OX(ix)), dsub(W16(ix, SH_TY), OY(ix))); }
static void steer_tgt(u8 *ix)
{
    ix[SH_THEAD] = atan2_16(dsub(W16(ix, SH_TX), OX(ix)), dsub(W16(ix, SH_TY), OY(ix))) >> 8;
    turn_toward(ix, ix[SH_THEAD], 0);
}
static u16 d_conv(const u8 *ix) { return approx_dist(dsub(OX(conv_obj), OX(ix)), dsub(OY(conv_obj), OY(ix))); }
static int conv_alive(void)
{
    int i;
    for (i = 0; i < CONV_SLOTS; i++) if (ships[i][SH_TYPE]) return 1;
    return 0;
}
/* nearest afloat convoy ship (escorts only if esc) -> slot, al_d; NULL if none */
static u8 *near_conv(const u8 *ix, int esc)
{
    int i;
    u8 *best = NULL;
    al_d = 0xFFFF;
    for (i = 0; i < CONV_SLOTS; i++) {
        u8 *iy = ships[i];
        u16 d;
        if (!iy[SH_TYPE] || iy[SH_STATE] == ST_SINK) continue;
        if (esc && !ty_flag(iy, TF_ESCORT)) continue;
        d = approx_dist(dsub(OX(iy), OX(ix)), dsub(OY(iy), OY(ix)));
        if (d < al_d) { al_d = d; best = iy; }
    }
    return best;
}
static int hunted_near(const u8 *ix)
{
    u8 *iy = near_conv(ix, 1);
    return iy && iy[SH_STATE] == ST_HUNT && al_d < 700;
}
static u8 *pick_merchant(void)
{
    int b = (rnd() & 7) + 1, c, i = 0;
    for (c = 0; c < CONV_SLOTS * 2; c++, i = (i + 1) % CONV_SLOTS) {
        u8 *iy = ships[i];
        if (!iy[SH_TYPE] || iy[SH_TYPE] >= T_DESTROYER || iy[SH_STATE] == ST_SINK) continue;
        if (!--b) return iy;
    }
    return NULL;
}
/* four torpedoes at the convoy: each hits a random merchant with 35 % */
static void salvo_result(u8 *ix)
{
    int t;
    u8 *iy;
    al_hits = 0;
    for (t = 0; t < 4; t++) {
        if (rnd() >= 90 || !(iy = pick_merchant())) continue;
        al_hits++;
        if (!--iy[SH_HP]) { iy[SH_STATE] = ST_SINK; iy[SH_SINK] = 0; iy[SH_LOST] = 0xA5; }
    }
    if ((iy = near_conv(ix, 1))) {          /* the nearest escort counter-attacks */
        iy[SH_STATE] = ST_HUNT; iy[SH_TIMER] = 0; iy[SH_LOST] = 0;
        W16(iy, SH_TX) = OX(ix); W16(iy, SH_TY) = OY(ix);
    }
    if (al_hits) { snd_play(FX_BOOM, pan_of_ship(ix)); radio_msg(RM_HIT, ix); }
    else radio_msg(RM_MISS, ix);
}
/* back to Malta; Force K waits there again, submarines leave the area */
static void go_home(u8 *ix)
{
    set_tgt(ix, PORT_X + 800, PORT_Y - 400);
    steer_tgt(ix);
    speed_toward(ix, ix[SH_TYPE] == T_ALLYSUB ? 0x0900 : 0x1800);
    ship_move(ix);
    if (tgt_dist(ix) >= 1200) return;
    if (ix[SH_TYPE] == T_ALLYSUB) { ix[SH_TYPE] = 0; return; }
    fk_out = 0;
    ix[SH_STATE] = AS_WAIT;
    if (ix[SH_GUN] >= ix[SH_HP]) ix[SH_TYPE] = 0;   /* badly damaged: stays in dock */
}

/* ---------------------------------------------------------------- submarine */
static void sub_ally(u8 *ix)
{
    if (ix[SH_STATE] != AS_HOME && hunted_near(ix) && rnd() < 12) {   /* the boat may be lost */
        ix[SH_STATE] = ST_SINK; ix[SH_SINK] = 0;
        radio_msg(RM_LOST, ix);
        return;
    }
    switch (ix[SH_STATE]) {
    case AS_GO:
        if (!conv_alive()) goto idle;
        set_tgt(ix, OX(conv_obj), OY(conv_obj));          /* shadow, submerged full speed */
        steer_tgt(ix);
        speed_toward(ix, 0x0900);
        ship_move(ix);
        if (clk_sec < 4 && ix[SH_PING]) ix[SH_PING]--;
        if ((atk_sig || !ix[SH_PING]) && d_conv(ix) < 4500) {
            ix[SH_STATE] = AS_ATTACK; ix[SH_TIMER] = 0;
            radio_msg(RM_ATTACK, ix);
        }
        return;
    case AS_ATTACK:
        if (!conv_alive()) goto idle;
        if (!ix[SH_TIMER]) {                              /* close in to firing range */
            set_tgt(ix, OX(conv_obj), OY(conv_obj));
            steer_tgt(ix);
            speed_toward(ix, 0x0700);
            ship_move(ix);
            if (d_conv(ix) >= 2500) return;
            ix[SH_TIMER] = 20;                            /* four torpedoes run ~80 s */
            conv_alert = 1;
            return;
        }
        if (--ix[SH_TIMER]) return;
        salvo_result(ix);
        ix[SH_DROPS] -= 4;
        if (!ix[SH_DROPS]) { ix[SH_STATE] = AS_HOME; return; }
        ix[SH_STATE] = AS_GO; ix[SH_PING] = 20;           /* reload, then again */
        return;
    case AS_HOME:
        go_home(ix);
        return;
    }
    /* the patrol line: slow, back and forth */
    speed_toward(ix, 0x0300);
    if (!(clk_min & 15) && clk_sec < 4) ix[SH_THEAD] = ix[SH_HEAD] + 128;
    turn_toward(ix, ix[SH_THEAD], 0);
    ship_move(ix);
    if (!conv_alive()) return;
    if (d_conv(ix) < 8000) {                              /* sighted: report it */
        rep_x = OX(conv_obj); rep_y = OY(conv_obj); rep_on = 1;
        ix[SH_STATE] = AS_GO; ix[SH_TIMER] = 0; ix[SH_PING] = 30;
        radio_msg(RM_CONTACT, ix);
        return;
    }
    if (!rep_on) return;
    set_tgt(ix, rep_x, rep_y);                            /* reported: intercept if not too far */
    if (tgt_dist(ix) >= 40000) return;
    ix[SH_STATE] = AS_GO; ix[SH_PING] = 30;
    return;
idle:
    if (!ix[SH_DROPS]) { ix[SH_STATE] = AS_HOME; return; }
    ix[SH_STATE] = AS_WAIT; ix[SH_TIMER] = 0;
}

/* ---------------------------------------------------------------- Force K */
static void fk_home(u8 *ix) { ix[SH_STATE] = AS_HOME; fk_eng = 0; }
static void fk_tick(u8 *ix)
{
    u8 *iy;
    switch (ix[SH_STATE]) {
    case AS_GO:
        if (!conv_alive()) { fk_home(ix); return; }
        set_tgt(ix, rep_x, rep_y);                        /* the reported place, then the convoy */
        if (tgt_dist(ix) < 12000) set_tgt(ix, OX(conv_obj), OY(conv_obj));
        steer_tgt(ix);
        speed_toward(ix, 0x1C00);                         /* 28 kn */
        ship_move(ix);
        if (!near_conv(ix, 0) || al_d > TY(ix, TY_GUN) * 100) return;
        ix[SH_STATE] = AS_ATTACK; ix[SH_TIMER] = 0;
        if (ix[SH_TYPE] == T_CRUISER) radio_msg(RM_ENGAGE, ix);
        return;
    case AS_ATTACK:
        if (!conv_alive() || ++ix[SH_TIMER] >= 150) { fk_home(ix); return; }   /* ~10 min of action */
        set_tgt(ix, OX(conv_obj), OY(conv_obj));          /* guns on the convoy at ~6 km */
        steer_tgt(ix);
        speed_toward(ix, tgt_dist(ix) >= 6000 ? 0x1400 : 0x0C00);
        ship_move(ix);
        fk_eng = 6;                                       /* the escorts turn against Force K */
        fk_x = OX(ix); fk_y = OY(ix);
        if ((iy = near_conv(ix, 0)) && al_d <= TY(ix, TY_GUN) * 100) {   /* a salvo every 4 s */
            int cr = ix[SH_TYPE] == T_CRUISER;
            snd_play(FX_GUN, pan_of_ship(ix));
            ix[SH_FLASH] = 6;
            if (rnd() <= (cr ? 14 : 9)) {                 /* night gunnery: few hits */
                iy[SH_GUN] += cr ? 3 : 2;                 /* a 6-inch hit = 3 twelve-pounder hits */
                if (iy[SH_GUN] >= gun_limit(iy)) {
                    iy[SH_STATE] = ST_SINK; iy[SH_SINK] = 0; iy[SH_LOST] = 0xA5;
                    conv_alert = 1;
                }
            }
        }
        if (near_conv(ix, 1) && al_d < 6000 && rnd() < 20 && ++ix[SH_GUN] >= ix[SH_HP]) {   /* return fire */
            if (ix[SH_TYPE] == T_CRUISER) { ix[SH_STATE] = AS_HOME; radio_msg(RM_DAMAGED, ix); }
            else { ix[SH_STATE] = ST_SINK; ix[SH_SINK] = 0; }
        }
        return;
    case AS_HOME:
        go_home(ix);
        return;
    }
    speed_toward(ix, 0);                                  /* in harbour, waiting for a report */
    if (!rep_on || !conv_alive()) return;
    ix[SH_STATE] = AS_GO;
    if (fk_out) return;
    fk_out = 1;
    radio_msg(RM_SORTIE, ix);
}

void ally_tick(u8 *ix, int slot)
{
    (void)slot;
    if ((clk_sec + ix[SH_TONS]) & 3) {      /* steering and movement between the decisions */
        turn_toward(ix, ix[SH_THEAD], 0);
        ship_move(ix);
        return;
    }
    if (ix[SH_TYPE] == T_ALLYSUB) sub_ally(ix);
    else fk_tick(ix);
}

/* ---------------------------------------------------------------- radio */
static const int al_names[15] = {S_n_uph, S_n_urg, S_n_unb, S_n_aur, S_n_liv,
                                 S_n_ubr, S_n_uni, S_n_unr, S_n_pen, S_n_liv,
                                 S_n_unr, S_n_uns, S_n_ult, S_n_cle, S_n_jer};
static void al_name(const u8 *ix)
{
    int p = mis_no < 14 ? 0 : mis_no < 24 ? 5 : 10;      /* names change in 1942 and 1943 */
    msg_append(SI(al_names[(ix[SH_TONS] % 5) + p]));
}
/* " bbb° dd KM" of a place, from us */
static void brgdist(u16 x, u16 y)
{
    char t[24];
    s16 dx = dsub(x, sub_x), dy = dsub(y, sub_y);
    sprintf(t, " %03u%c %2u", deg_from_byte(atan2_16(dx, dy) >> 8), CH_DEG, approx_dist(dx, dy) / 1000);
    msg_append(t);
    msg_append(S(s_km));
}
static void radio_show(void)
{
    static const int r_st[5] = {S_r_s0, S_r_s1, S_r_s0, S_r_s3, S_r_s4};
    u8 *ix = ships[radio_ix];
    int q = radio_q;
    rq_in = q; rq_ix = radio_ix;
    if (q == RM_SORTIE) { game_msg(S(s_radio), 1); msg_append(S(r_sortie)); return; }
    if (q == RM_LOST) { game_msg(S(s_radio), 2); al_name(ix); msg_append(S(r_lost)); return; }
    game_msg(S(s_radio), 1);
    al_name(ix);
    switch (q) {
    case RM_CONTACT: msg_append(S(r_cont)); brgdist(rep_x, rep_y); break;
    case RM_ATTACK: msg_append(S(r_att)); break;
    case RM_HIT: msg_append(S(r_hit)); break;
    case RM_MISS: msg_append(S(r_miss)); break;
    case RM_ENGAGE: msg_append(S(r_eng)); break;
    case RM_DAMAGED: msg_append(S(r_dmg)); break;
    default:   /* status: where it is and what it is doing */
        brgdist(OX(ix), OY(ix));
        msg_append(SI(r_st[ix[SH_STATE] % 5]));
    }
}
/* once a game second: a message waits until we are near the surface */
void radio_tick(void)
{
    if (!radio_q || (sub_depth >> 8) >= 15 || title_mode) return;
    radio_show();
    radio_q = 0;
}

static int afloat_friend(const u8 *ix, int last)
{
    return ix[SH_TYPE] >= T_ALLYSUB && ix[SH_TYPE] <= last && ix[SH_STATE] != ST_SINK;
}
static int rk_find(int last)
{
    int i;
    for (i = ALLY_SLOT; i < MAX_SHIPS; i++) if (afloat_friend(ships[i], last)) return i;
    return -1;
}
static void rk_say(int slot, const char *s)
{
    game_msg(S(s_radio), 1);
    al_name(ships[slot]);
    msg_append(s);
}

/* keys 1 report, 2 attack signal, 3 status, 4 (key 7) answer */
void radio_key(int k)
{
    if (sec_cond[1] < 50) { post_msg(S(m_radiod), 2); return; }     /* tower below 50 %: radio out */
    if ((sub_depth >> 8) >= 15) { post_msg(S(m_rdeep), 3); return; }
    if (k == 1) {                               /* a convoy ship seen or heard? */
        int i;
        for (i = 0; i < CONV_SLOTS; i++) if (ships[i][SH_TYPE] && ships[i][SH_SEEN]) break;
        if (i == CONV_SLOTS) { post_msg(S(m_rnone), 3); return; }
        rep_x = OX(conv_obj); rep_y = OY(conv_obj); rep_on = 1;
        rq_m = 1; rq_t = RQ_T;
        post_msg(S(m_rsent), 1);
        return;
    }
    if (k == 2) {
        atk_sig = 1;
        rq_m = 2; rq_t = RQ_T;
        post_msg(S(m_ratk), 1);
        return;
    }
    if (k == 3) {                               /* status of the next friend afloat */
        int c;
        for (c = 0; c < MAX_SHIPS - ALLY_SLOT; c++) {
            stat_i = (stat_i + 1) % (MAX_SHIPS - ALLY_SLOT);
            if (afloat_friend(ships[ALLY_SLOT + stat_i], T_ALLYDD)) {
                radio_q = RM_STATUS; radio_ix = ALLY_SLOT + stat_i;
                radio_show();
                radio_q = 0;
                return;
            }
        }
        post_msg(S(m_rnoal), 3);
        return;
    }
    {   /* key 7: answer the last message we received */
        int q = rq_in;
        rq_in = 0;
        if (!q || q == RM_LOST) { post_msg(S(y_rn7), 3); return; }
        rq_ok = q;
        if (q == RM_CONTACT && ships[rq_ix][SH_TYPE] == T_ALLYSUB) {
            ships[rq_ix][SH_PING] = 60;         /* it waits for us, reporting every 5 minutes */
            rq_fol = rq_ix; rq_fc = 5;
            post_msg(S(y_rcom), 1);
            return;
        }
        post_msg(q == RM_DAMAGED ? S(y_rhom) : S(y_rack), 1);
    }
}

/* every game loop: the answers to our report / signal, and position reports
   from a boat we told we are coming */
void rq_tick(void)
{
    if (clk_min != rq_lm) {
        rq_lm = clk_min;
        if (rq_fol >= 0) {
            u8 *ix = ships[rq_fol];
            if (ix[SH_TYPE] != T_ALLYSUB || ix[SH_STATE] != AS_GO) rq_fol = -1;
            else if (!--rq_fc) {
                rq_fc = 5;
                rep_x = OX(conv_obj); rep_y = OY(conv_obj);
                radio_q = RM_CONTACT; radio_ix = rq_fol;
            }
        }
    }
    if (!rq_t || --rq_t) return;
    if ((sub_depth >> 8) >= 15) { rq_t = 1; return; }    /* gone deep: heard when we come up */
    if (rq_m == 1) {                            /* Malta acknowledges, then a boat turns to intercept */
        post_msg(S(y_rmal), 1);
        rq_m = 3; rq_t = RQ_T;
        return;
    }
    {
        int s = rk_find(rq_m == 3 ? T_ALLYSUB : T_ALLYDD);
        if (s >= 0) { rk_say(s, rq_m == 3 ? S(y_rgo) : S(y_ratt)); return; }
        if (rq_m != 3) post_msg(S(y_rnoa), 3);  /* nobody heard the signal */
    }
}
