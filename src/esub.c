/* THE DEEP x86 - Italian submarines (port of subd.asm es_init / es_tick3 /
   es_fire / et_hit3 / et_pass3 and torp.asm etorp_one).
   SH_LOST 1 = submerged, SH_DROPS torpedoes left, SH_PING 1 = contact
   reported, SH_OFFX fire cool-down, SH_OFFY dive cycle, SH_TIMER stalk
   time left, SH_TX/TY waypoint.  It patrols surfaced at night and
   alternates by day; it dives and closes in when it sees or hears us, and
   fires two torpedoes from 2.5 km if our keel is above 15 m. */
#include "game.h"

#define ES_STALK 5

/* a message with a number for '$' (bearing) */
static void xmsg_n(const char *s, int col, int num)
{
    char t[96], d[8];
    int i, n = 0, k;
    sprintf(d, "%03d", num);
    for (i = 0; s[i] && n < 90; i++)
        if (s[i] == '$') for (k = 0; d[k]; k++) t[n++] = d[k];
        else t[n++] = s[i];
    t[n] = 0;
    post_msg(t, col);
}

static u16 es_rnd(void) { return rnd() | (((rnd() & 0xBF) + 0x20) << 8); }    /* 8 .. 56 km */
static void es_way(u8 *ix) { W16(ix, SH_TX) = es_rnd(); W16(ix, SH_TY) = es_rnd(); }
static void es_place(u8 *ix)
{
    s16 dx, dy;
    memset(ix, 0, SH_SIZE);
    ix[SH_TYPE] = T_ESUB;
    ix[SH_HP] = 1;
    ix[SH_DROPS] = 4;
    ix[SH_TONS] = 9;                    /* hundreds of tons (Adua class) */
    ix[SH_OFFY] = 40;
    do {
        OX(ix) = es_rnd(); OY(ix) = es_rnd();
        obj_delta(ix, &dx, &dy);
    } while (approx_dist(dx, dy) < 10000);
    es_way(ix);
}

void es_init(void)
{
    int n, i;
    if (mis_rec[MR_FLAGS] & 0x80) {     /* depth-charged before the start */
        sec_cond[1] = 45; sec_cond[3] = 38; sec_cond[5] = 52;
        dmg_recalc();
    }
    if (!(mis_rec[MR_FLAGS] & (F_ESUB | F_ESUB2))) return;
    n = (mis_rec[MR_FLAGS] & (F_ESUB | F_ESUB2)) == (F_ESUB | F_ESUB2) ? 2 : 1;
    for (i = MAX_SHIPS - 2; i >= ALLY_SLOT && n; i--)
        if (!ships[i][SH_TYPE]) { es_place(ships[i]); n--; }
}

/* we are detected: surfaced within half the visual range, the periscope up
   within 1.2 km, or our screws (6+ kn) within 2 km */
static int es_det(const u8 *ix)
{
    u16 d = W16(ix, SH_DIST);
    int dep = sub_depth >> 8;
    if (dep < 6) return d < cur_vis / 2;
    if (dep < 15 && peri_up) return d < 1200;
    if (sub_spd >= 0x600) return d < 2000;
    return 0;
}

static void es_fire(u8 *ix)
{
    u8 obj[8];
    u32 lead;
    int k, sp = sub_spd > 0 ? sub_spd >> 8 : 0;
    u8 b;
    ix[SH_DROPS]--;
    memcpy(obj, sub_obj, 8);
    lead = (W16(ix, SH_DIST) >> 6) * sp;    /* our run in the torpedo's time (45 kn) */
    lead += lead / 2;
    while (lead >= 200) { move_obj(obj, sub_head >> 8, 200 * 256); lead -= 200; }
    move_obj(obj, sub_head >> 8, lead * 256);
    b = atan2_16(dsub(OX(obj), OX(ix)), dsub(OY(obj), OY(ix))) >> 8;
    for (k = 0; k < 2; k++) {               /* the first on the aim, the second 1.4 deg off */
        int i;
        for (i = 0; i < MAX_TORP; i++) {
            u8 *tp = torps[i];
            if (tp[0]) continue;
            memset(tp, 0, TP_SIZE);
            tp[0] = 1;
            tp[8] = b + k;
            memcpy(tp + 2, ix + 2, 6);
            W16(tp, 9) = W16(ix, SH_DIST) + 600;    /* runs on 600 m past us */
            tp[11] = 0x80;
            break;
        }
    }
    time_scale = 0;                         /* the hydrophone hears them */
    snd_play(FX_BEEP, PAN_C);
    xmsg_n(S(x_etorp), 2, deg_from_byte(ix[SH_BRG + 1]));
}

void esub_tick(u8 *ix, int slot)
{
    int det;
    if (ix[SH_STATE] == ST_SINK) return;
    if (ix[SH_LOST]) {                      /* submerged: heard only within 2.5 km */
        ix[SH_SEEN] = W16(ix, SH_DIST) < 2500 ? 2 : 0;
    }
    if (ix[SH_SEEN]) {                      /* contact report, once per contact */
        if (!ix[SH_PING]) {
            ix[SH_PING] = 1;
            xmsg_n(ix[SH_SEEN] == 1 ? S(x_essee) : S(x_eshear), 1, deg_from_byte(ix[SH_BRG + 1]));
        }
    } else if (W16(ix, SH_DIST) >= 9000) ix[SH_PING] = 0;
    if ((clk_sec + slot) & 3) {
        turn_toward(ix, ix[SH_THEAD], 0);
        ship_move(ix);
        return;
    }
    if (ix[SH_OFFX]) ix[SH_OFFX]--;
    det = es_det(ix);
    if (ix[SH_STATE] == ES_STALK) {
        if (det) {
            s16 dx, dy;
            ix[SH_TIMER] = 60;
            obj_delta(ix, &dx, &dy);
            ix[SH_THEAD] = atan2_16(-dx, -dy) >> 8;           /* head for us */
            if (W16(ix, SH_DIST) < 2500 && (sub_depth >> 8) < 15 && !ix[SH_OFFX] && ix[SH_DROPS]) {
                es_fire(ix);
                ix[SH_OFFX] = 75;                             /* about 5 minutes */
                ix[SH_STATE] = ST_CRUISE;
                ix[SH_THEAD] += 100;
            }
        } else if (!--ix[SH_TIMER]) ix[SH_STATE] = ST_CRUISE;
        speed_toward(ix, 0x0700);                             /* 7 kn submerged */
        ship_move(ix);
        return;
    }
    /* patrol */
    if (det && !ix[SH_OFFX]) { ix[SH_STATE] = ES_STALK; ix[SH_LOST] = 1; ix[SH_TIMER] = 60; }
    {
        s16 dx = dsub(W16(ix, SH_TX), OX(ix)), dy = dsub(W16(ix, SH_TY), OY(ix));
        if (approx_dist(dx, dy) < 1000) es_way(ix);
        else {
            ix[SH_THEAD] = atan2_16(dx, dy) >> 8;
            if (!(++ix[SH_TIMER] & 3) && !--ix[SH_OFFY]) {    /* surfaced at night; by day 15 min up, 25 down */
                if (is_night()) { ix[SH_LOST] = 0; ix[SH_OFFY] = 56; }
                else { ix[SH_LOST] ^= 1; ix[SH_OFFY] = ix[SH_LOST] ? 94 : 56; }
            }
        }
    }
    speed_toward(ix, ix[SH_LOST] ? 0x0400 : 0x0A00);
    ship_move(ix);
}

/* an Italian torpedo, once a game second: it runs over us when we are deep */
void etorp_one(u8 *ix)
{
    s16 dx, dy;
    u16 d;
    move_obj(ix, ix[8], 5933);
    if (land_obj(ix) || W16(ix, 9) < 23) {
        ix[0] = 0;
        post_msg(S(x_epass), 3);
        return;
    }
    W16(ix, 9) -= 23;
    obj_delta(ix, &dx, &dy);
    d = approx_dist(dx, dy);
    ix[11] &= ~0x40;
    if (d < 128) {                          /* close: shown in the outside view */
        u8 rel = (atan2_16(dx, dy) >> 8) - (sub_head >> 8);
        ix[1] = (u8)(s8)((int)d * cos_a(rel) / 128);
        ix[11] |= 0x60;
    }
    if (d >= 40 || (sub_depth >> 8) >= 15) return;
    ix[0] = 0;                              /* hit: bow, tower, battery or engine room */
    add_damage_z(40, rnd() & 3);
    snd_play(FX_BOOM, PAN_C);
    shake = 1;
    post_msg(S(x_ehit), 2);
}
