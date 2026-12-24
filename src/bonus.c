/* THE DEEP x86 - bonus tasks (EP design 2026-12-21): ten career missions from the
   5th on have an optional task, told by radio once the main task is done; the
   mission still ends at the dock in Malta.  Done tasks are kept in car_bonus
   (bit = task); six decorations come only from them. */
#include <string.h>
#include "game.h"
#include "plat.h"

u16 car_bonus;                       /* [S] career: bit i = bonus task i completed */
u8 bn_st;                            /* 0 none, 1 to be told, 2 running, 3 completed, 4 failed */
u8 bn_esc, bn_air, bn_shp;           /* the counts when the main task was done */
u16 bn_t0;                           /* mis_elapsed then */

enum { BK_ESC, BK_MERCH, BK_ESUB, BK_AIR, BK_SHIPS, BK_SOUND, BK_FAST };
static const u8 bn_mis[NBONUS] = {4, 6, 8, 11, 16, 19, 22, 26, 29, 32};     /* career missions 5, 7, 9 ... 33 */
static const u8 bn_kind[NBONUS] = {BK_ESC, BK_MERCH, BK_ESUB, BK_ESC, BK_AIR, BK_SHIPS, BK_SOUND, BK_ESC, BK_FAST, BK_ESC};
static const u8 bn_n[NBONUS] = {1, 0, 1, 1, 1, 2, 25, 2, 6, 1};

static int esc_kills(void) { return kills[T_DESTROYER] + kills[T_TORPBOAT]; }

/* the bonus task of this mission, or -1 */
int bonus_idx(void)
{
    int i;
    if (game_mode != GM_CAREER) return -1;
    for (i = 0; i < NBONUS; i++) if (bn_mis[i] == mis_no) return i;
    return -1;
}
int bonus_of_mission(int m)
{
    int i;
    for (i = 0; i < NBONUS; i++) if (bn_mis[i] == m) return i;
    return -1;
}
int bonus_count(u16 b)
{
    int n = 0;
    for (; b; b >>= 1) n += b & 1;
    return n;
}
/* the bonus-only decorations held with these task bits (bit k = decoration k) */
int bonus_medals(u16 b)
{
    int n = bonus_count(b), m = 0;
    if (n >= 1) m |= 1;                  /* Greek War Cross: the first one */
    if (b & (1 << 3)) m |= 2;            /* Polish Cross of Valour: mission 12 */
    if (b & (1 << 7)) m |= 4;            /* Croix de Guerre with palm: mission 27 (Torch) */
    if (b & (1 << 9)) m |= 8;            /* Legion of Merit: mission 33 (Husky) */
    if (n >= 5) m |= 16;                 /* OBE: five */
    if (n >= NBONUS) m |= 32;            /* second bar to the DSO: all ten */
    return m;
}

void bonus_reset(void) { bn_st = 0; bn_esc = bn_air = bn_shp = 0; bn_t0 = 0; }

/* the main task is done (mis_state 1) */
void bonus_start(void)
{
    if (bonus_idx() < 0) return;
    bn_st = 1;
    bn_esc = esc_kills(); bn_air = air_k; bn_shp = score_n; bn_t0 = mis_elapsed;
}

static int achieved(int i, int at_dock)
{
    switch (bn_kind[i]) {
    case BK_ESC: return esc_kills() >= bn_n[i];      /* escorts sunk before the announcement count too (his EP wish 2026-12-23) */
    case BK_MERCH: return kills[T_FREIGHTER] + kills[T_TANKER] >= mis_rec[MR_NM];
    case BK_ESUB: return kills[T_ESUB] >= bn_n[i];
    case BK_AIR: return air_k - bn_air >= bn_n[i];
    case BK_SHIPS: return score_n - bn_shp >= bn_n[i];
    case BK_SOUND: return at_dock && damage <= bn_n[i];
    case BK_FAST: return at_dock && mis_elapsed - bn_t0 <= bn_n[i] * 60;
    }
    return 0;
}
static void done(int i)
{
    bn_st = 3;              /* car_bonus gets it with the award of the won mission */
    post_msg(S(s_radio), 3); msg_append(S(r_bdone));   /* and the radio says so, into the H page log too (EP, his wish 2026-12-24) */
    rp_event(RPE_BONUS, sub_x, sub_y, 0);
    (void)i;
}

/* once a game minute while the main task is done and the boat is not home */
void bonus_tick(void)
{
    int i = bonus_idx();
    if (i < 0 || !bn_st || bn_st >= 3) return;
    if (bn_st == 1) { post_msg(S(b_rad), 3); msg_append(SI(S_bt_0 + i)); bn_st = 2; return; }
    if (achieved(i, 0)) done(i);
    else if (bn_kind[i] == BK_FAST && mis_elapsed - bn_t0 > bn_n[i] * 60) bn_st = 4;   /* time is up: it can't come true any more */
}
/* docked in Malta: the tasks of the voyage home are decided here */
/* IX = ship, the main objective done: is it a target of the running bonus task? (his EP wish 2026-12-23) */
int bonus_target(const u8 *ix)
{
    int i = bonus_idx();
    if (i < 0 || bn_st != 2) return 0;
    switch (bn_kind[i]) {
    case BK_ESC: return ty_flag(ix, TF_ESCORT) != 0;
    case BK_MERCH: return ix[SH_TYPE] == T_FREIGHTER || ix[SH_TYPE] == T_TANKER;
    case BK_ESUB: return ix[SH_TYPE] == T_ESUB;
    case BK_SHIPS: return 1;
    default: return 0;
    }
}

void bonus_dock(void)
{
    int i = bonus_idx();
    if (i < 0 || bn_st == 0 || bn_st >= 3) return;
    if (achieved(i, 1)) done(i);
}

/* H page row: "BÓNUSZ: <task>  FOLYAMATBAN" or nothing */
int bonus_hline(char *b, int n)
{
    int i = bonus_idx();
    if (i < 0) return 0;
    snprintf(b, n, "%s", bn_st < 2 ? S(b_aft) : bn_st == 2 ? S(b_run) : bn_st == 3 ? S(b_done) : S(b_fail));
    return 1;
}

/* the game state extras (appended to a save; old saves end before them) */
void bonus_io(FILE *f, int wr)
{
#define BIO(v) do { if (wr) fwrite(&(v), sizeof(v), 1, f); else if (fread(&(v), sizeof(v), 1, f) != 1) return; } while (0)
    BIO(bn_st); BIO(bn_esc); BIO(bn_air); BIO(bn_shp); BIO(bn_t0);
}
