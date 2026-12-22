/* THE DEEP x86 - KIKÉPZÉS / training (train.asm, trainm.asm): ten lessons,
   each a range of steps; a step shows its task (t_N) and, by turns, a hint
   (u_N) on the message line until its condition is met.  '@'+letter in the
   texts is a game key (action 'A'+n), written with the player's own key. */
#include <string.h>
#include "game.h"
#include "plat.h"
#include "gen/pics.h"

#define TUT_N 56
static const u8 les_tab[10][2] = {{0, 9}, {9, 19}, {19, 28}, {28, 33}, {33, 34}, {34, 37}, {37, 44}, {44, 49}, {49, 52}, {52, 56}};
static const u8 les_seen[10] = {0xFC, 0xC3, 0x7F, 0xBF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
u8 tr_seen;
static u8 tut_moved, tut_ph;

int air_state(void);
extern s16 rud_ang;
extern u8 rad_hit, rq_ok;
void tour_check(void);

/* a text with the bound keys filled in: '@' + the EP code 'A' + action; the codes
   past 'Z' are the accented letters (UTF-8 here) */
const char *keys_fmt(const char *s)
{
    static const char *acc[9] = {"\xC3\x81", "\xC3\x89", "\xC3\x8D", "\xC3\x93", "\xC3\x96", "\xC5\x90", "\xC3\x9A", "\xC3\x9C", "\xC5\xB0"};
    static char buf[200];
    char *o = buf;
    while (*s && o < buf + sizeof buf - 12) {
        if (*s == '@' && s[1]) {
            int a = -1, n = 1, j;
            if ((u8)s[1] < 0x80) a = s[1] - 'A';
            else for (j = 0; j < 9; j++) if (!strncmp(s + 1, acc[j], 2)) { a = 26 + j; n = 2; break; }
            if (a >= 0 && a < N_ACT) {
                const char *k = key_name(key_bind[a]);
                while (*k && o < buf + sizeof buf - 12) *o++ = *k++;
                s += 1 + n;
                continue;
            }
        }
        *o++ = *s++;
    }
    *o = 0;
    return buf;
}
/* text t_N / u_N with the bound keys filled in */
const char *tut_fmt(int id) { return keys_fmt(str_tab[lang][S_t_0 + id]); }

/* ---------------------------------------------------------------- conditions */
static int tut_sink(void) { int i; for (i = 0; i < MAX_SHIPS; i++) if (ships[i][SH_SINK]) return 1; return 0; }
static void tc_mv(void)
{
    /* the target: put it north of us heading south-east, crossing 2 km ahead */
    if (tut_moved || !ships[0][SH_TYPE]) return;
    tut_moved = 1;
    W16(ships[0], 3) = W16(ships[0], 13) = W16(conv_obj, 3) = sub_x + 707;
    W16(ships[0], 6) = W16(ships[0], 15) = W16(conv_obj, 6) = sub_y - 2121;
    ships[0][8] = conv_head = cs_base = 96;
    {
        char b[64];
        sprintf(b, "%s 018%c", S(m_convoy), CH_DEG);
        game_msg(b, 1);
    }
}
static int depth(void) { return sub_depth >> 8; }
static int cond(int st)
{
    int i;
    switch (st) {
    /* lesson 1: the boat */
    case 0: return rud_ang != 0;
    case 1: return telegraph >= 2;
    case 2: case 5: return telegraph >= 4;
    case 3: return telegraph == 1;
    case 4: return telegraph == 0;
    case 6: return time_scale != 0;
    case 7: return time_scale == 0;
    case 8: return tut_flag;
    /* 2: the bridge, binoculars, chart, outside view, radar */
    case 9: return peri_rel != 0;
    case 10: return peri_rel == 0;
    case 11: return bino;
    case 12: return !bino;
    case 13: case 15: return tut_flag;
    case 14: return map_scale != tut_val;
    case 16: return rad_hit;
    case 17: return !(ext_view & 2);
    case 18: return !(ext_view & 2) && !rad_tx;
    /* 3: diving */
    case 19: return !peri_up;
    case 20: return engine == 0;
    case 21: return depth() >= 12;
    case 22: return depth() >= 10 && depth() <= 20 && ballast >= 112 && ballast <= 143;
    case 23: return echo_on;
    case 24: return depth() >= 40;
    case 25: return !echo_on;
    case 26: return depth() < 6;
    case 27: return engine != 0;
    /* 4: the torpedo attack */
    case 28: return tdepth;
    case 29: return peri_up && depth() >= 6 && depth() < 15;
    case 30: tc_mv(); return zoom;
    case 31: tc_mv(); return fired_t;
    case 32: return score_n;
    /* 5: back to harbour */
    case 33: return docked;
    /* 6: the gun, then the aircraft */
    case 34: tc_mv(); return gun_ammo < 120;
    case 35: return tut_sink();
    case 36: return air_state() >= 3;
    /* 7: hiding from aircraft, surface, damage report */
    case 37: case 40: return depth() >= 15;
    case 38: case 41: return !tut_air && !air_state();
    case 39: case 42: return depth() < 6;
    case 43: return tut_flag;
    /* 8: the fleet */
    case 44: return stat_i != 0xFF;
    case 45: if (!rq_ok) return 0; return ++rq_ok >= 100;
    case 46: tc_mv(); return rep_on;
    case 47: return atk_sig;
    case 48: return tut_sink();
    /* 9: repairs */
    case 49: return tut_flag;
    case 50: return rp_on;
    case 51: for (i = 0; i < 6; i++) if (sec_cond[i] < 60) return 0; return 1;
    /* 10: the Italian submarine */
    case 52: return ships[MAX_SHIPS - 2][SH_SEEN] == 1;
    case 53: return score_n;
    case 54:
        for (i = 0; i < MAX_TORP; i++)
            if (torps[i][0] && (((torps[i][11] ^ 0x20) & 0xE0) >= 0xA0)) return 0;
        return depth() >= 20;
    case 55: return !oil_t && oil_used;
    }
    return 0;
}

/* lesson 10: the sinking Italian boat fires one last torpedo at us */
static void tut_etorp(void)
{
    u8 *tp = torps[MAX_TORP - 1], *ix = ships[MAX_SHIPS - 2];
    s16 dx, dy;
    tp[0] = 1;
    memcpy(tp + 2, ix + 2, 6);
    obj_delta(ix, &dx, &dy);
    tp[8] = (atan2_16(dx, dy) >> 8) + 128;
    tp[10] = 0x10;
    tp[11] = 0x80;
}

static void tut_ship(void) { conv_wait = 20; tut_moved = 0; }

/* "KIKÖTŐ: 12,4 KM 225°" */
void port_str(char *b)
{
    s16 dx = (s16)((PORT_X >> 1) - (sub_x >> 1)), dy = (s16)((PORT_Y >> 1) - (sub_y >> 1));
    int d = deg_from_byte(atan2_16(dx, dy) >> 8);
    u16 m = approx_dist(dx, dy);
    if (m < 500) sprintf(b, "%d M %03d%c", m * 2, d, CH_DEG);
    else sprintf(b, "%d%c%d KM %03d%c", m / 500, lang ? '.' : ',', (m / 50) % 10, d, CH_DEG);
}

static void show(int b)
{
    int st = tut_step;
    if (st == TUT_SHIP + 2 && tut_sink()) st = TUT_N;      /* a ship sinking: say so, not "fire again" */
    post_msg(tut_fmt(st * 2 + b), 3);
}

/* from the game loop while the lesson runs */
void tut_go(void)
{
    if (tut_step >= tut_end) return;
    tour_check();
    if (getenv("THEDEEP_TTRACE")) fprintf(stderr, "step %d end %d rud %d\n", tut_step, tut_end, rud_ang);
    if (cond(tut_step)) {
        tut_step++;
        tut_t = tut_flag = rq_ok = 0;
        tut_val = map_scale;
        if (tut_step == TUT_SHIP || tut_step == TUT_GUN || tut_step == TUT_FLT) tut_ship();
        if (tut_step == TUT_AIR) tut_air = 1;
        if (tut_step == TUT_JU88) tut_air = 1 + 2 * 2;
        if (tut_step == TUT_ETP) tut_etorp();
        if (tut_step >= tut_end) { mis_result = 1; post_msg(S(s_tutok), 3); return; }
        show(0);
        return;
    }
    if ((frame_cnt & 0xF0) == tut_ph) return;
    tut_ph = frame_cnt & 0xF0;
    tut_t--;
    if (tut_t & 7) return;
    if (tut_step == TUT_HOME && (tut_t & 0x10)) {
        char b[64], p[32];
        port_str(p);
        sprintf(b, "%s: %s", S(s_port), p);
        post_msg(b, 3);
        return;
    }
    show((tut_t & 8) != 0);
}

/* H page: the step's task and hint */
void help_tut(void)
{
    if (tut_step == TUT_HLP) tut_flag = 1;
    if (tut_step >= tut_end) return;
    scr_text(5, 1, 2, S(h_task));
    scr_text(6, 1, 1, tut_fmt(tut_step * 2));
    scr_text(8, 1, 2, S(h_tip));
    scr_text(9, 1, 1, tut_fmt(tut_step * 2 + 1));
}

/* ---------------------------------------------------------------- lesson start */
void les_init(void)
{
    int l = tut_les;
    tut_step = les_tab[l][0];
    tut_end = les_tab[l][1];
    tr_seen = les_seen[l];
    tut_t = 8;
    peri_up = 1;
    conv_wait = 0xFFFF;
    if (l == 0) { telegraph = 1; sub_spd = 0; }
    if (l == 5) { tut_ship(); return; }
    if (l == 6) { engine = 0; telegraph = 2; tut_air = 1; return; }
    if (l == 7) {                       /* a friendly U-class and Force K close by */
        static const short off[3][2] = {{-1500, -1000}, {-2000, 2500}, {-1000, 2700}};
        int i;
        mis_rec[MR_FLAGS] = 11;
        allies_init();
        for (i = 0; i < 3; i++) {
            u8 *ix = ships[ALLY_SLOT + i];
            W16(ix, 3) = sub_x + off[i][0];
            W16(ix, 6) = sub_y + off[i][1];
            if (i == 0) { W16(ix, SH_OFFX) = W16(ix, 3); W16(ix, SH_OFFY) = W16(ix, 6); }
        }
        stat_i = 0xFF;
        telegraph = 1; sub_spd = 0;
        return;
    }
    if (l == 8) { mis_rec[MR_FLAGS] = 128; allies_init(); return; }
    if (l == 9) {                       /* an Italian submarine 2.5 km ahead on the surface */
        u8 *ix = ships[MAX_SHIPS - 2];
        ix[SH_TYPE] = T_ESUB; ix[SH_HP] = 1; ix[SH_TONS] = 9;
        ix[SH_OFFX] = ix[SH_OFFY] = 255;
        W16(ix, 3) = W16(ix, SH_TX) = sub_x + 1200;
        W16(ix, 6) = sub_y - 2200;
        W16(ix, SH_TY) = sub_y - 2200 - 8000;
        return;
    }
    if (l == 3) { peri_up = 0; engine = 0; sub_vz = 0; telegraph = 2; sub_depth = 10 << 8; ballast = 128; }
}

/* ---------------------------------------------------------------- menu, goal, end */
static const int tm_p[2][7] = {{S_y_les0, S_y_les1, S_y_les2, S_y_les3, S_y_les4, S_y_mnext, S_s_mback},
                               {S_y_les5, S_y_les6, S_y_les7, S_y_les8, S_y_les9, S_y_mprev, S_s_mback}};
/* -> lesson 0..9 (tut_les set), -1 back */
int train_menu(void)
{
    int pg = tut_les >= 5 && tut_les < 10 ? 1 : 0, c = tut_les % 5;
    for (;;) {
        c = menu_run(tm_p[pg], 7, S_s_mtut, c);
        if (c < 0 || c == 6) return -1;
        if (c == 5) { pg ^= 1; c = 0; continue; }
        tut_les = pg * 5 + c;
        return tut_les;
    }
}
const char *les_goal(void) { return str_tab[lang][S_y_lg0 + tut_les]; }

/* lesson completed: the training picture, then back to KIKÉPZÉS */
void train_done(void)
{
    int y;
    page_open();
    pic_show(PIC_TRAIN, 0);
    pal_set(C_PAGEBG, 10, 14, 34);
    for (y = PIC_H; y < 480; y++) hline(0, 639, y, C_PAGEBG);
    hline(0, 639, PIC_H, C_BRASS + 2);
    rect(1, 1, 638, 478, C_BRASS + 4);
    text_sh(320 - text_w(S(s_tutok), 2) / 2, 318, S(s_tutok), C_YELLOW, C_BLACK, 2);
    {
        const char *t = str_tab[lang][tm_p[tut_les / 5][tut_les % 5]];
        text_sh(320 - text_w(t, 2) / 2, 348, t, C_WHITE, C_BLACK, 2);
    }
    text_sh(320 - text_w(S(y_tdone), 2) / 2, 384, S(y_tdone), C_YELLOW, C_BLACK, 2);
    text_sh(320 - text_w(S(y_tback), 2) / 2, 446, S(y_tback), C_CREAM, C_BLACK, 2);
    scr_wait();
    if (tut_les < 9) tut_les++;
}

