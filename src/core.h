/* THE DEEP x86 - core game state shared by all modules.
 * The simulation is a C port of the Enterprise 128 Z80 code (BUILD 204); names follow
 * the original labels so that the EP CLAUDE.md stays a useful reference. */
#ifndef CORE_H
#define CORE_H
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "gen/strs.h"
#include "gen/incdata.h"

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t s16;

#define W16(p, o) (*(u16 *)((u8 *)(p) + (o)))
#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define OX(p) W16(p, 3)          /* object x in metres */
#define OY(p) W16(p, 6)

/* ---- ship slots (34 bytes, layout as on the EP) ---- */
#define MAX_SHIPS 16
#define CONV_SLOTS 10
#define ALLY_SLOT 10
#define HOSP_SLOT (MAX_SHIPS - 1)
#define SH_SIZE 34
enum { SH_TYPE = 0, SH_STATE = 1, SH_X = 2, SH_Y = 5, SH_HEAD = 8, SH_THEAD = 9, SH_SPD = 10,
       SH_SINK = 12, SH_TX = 13, SH_TY = 15, SH_TIMER = 17, SH_DROPS = 18, SH_SEEN = 19,
       SH_DIST = 20, SH_BRG = 22, SH_OFFX = 24, SH_OFFY = 26, SH_LOST = 28, SH_PING = 29,
       SH_TONS = 30, SH_GUN = 31, SH_HP = 32, SH_FLASH = 33 };
enum { T_FREIGHTER = 1, T_TANKER, T_DESTROYER, T_TORPBOAT, T_ALLYSUB, T_CRUISER, T_ALLYDD,
       T_HOSP, T_ESUB, T_SCHOONER, NTYPES = 10 };
enum { TY_TURN, TY_ACC, TY_HUNT, TY_DCS, TY_GUN, TY_SIZE, TY_HP, TY_FLAGS };
#define TF_ESCORT 1
#define TF_ALLY 2
#define TF_HOSP 4
enum { ST_CRUISE, ST_HUNT, ST_SINK };
#define PORT_X 4000
#define PORT_Y 61000
extern u8 ships[MAX_SHIPS][SH_SIZE];
extern const u8 ty_tab[NTYPES][8];
#define TY(ix, f) ty_tab[(ix)[SH_TYPE] - 1][f]

/* torpedoes, depth charges */
#define MAX_TORP 4
#define TP_SIZE 12
#define MAX_DC 8
#define DC_SIZE 8
extern u8 torps[MAX_TORP][TP_SIZE];
extern u8 dcs[MAX_DC][DC_SIZE];

/* game modes, mission types, mission record */
enum { GM_TUT, GM_FREE, GM_RAND, GM_CAREER };
enum { MT_TONS, MT_TANK, MT_DEST, MT_RECON, MT_RUN, MT_FLEET, MT_LAND, MT_RESC, MT_SUB };
enum { MR_TYPE, MR_GOAL, MR_FLAGS, MR_NM, MR_NE, MR_SKILL, MR_HOUR, MR_LIMIT, MR_SX, MR_SY,
       MR_HEAD, MR_CWAIT, MR_CDIR, MR_CSPD, MR_TORP, MR_CFG };
#define NMIS EQ_NMIS

/* sounds */
enum { FX_PING, FX_TORP, FX_BOOM, FX_KLAXON, FX_BEEP, FX_DCHG, FX_CREAK, FX_SPLASH, FX_FAR,
       FX_BELL, FX_GUN, FX_MG, FX_PLANE, FX_BOMB, FX_WAVE, FX_WIND, FX_RASP, FX_SQUEAL, FX_SONAR,
       FX_N };
enum { PAN_C, PAN_L, PAN_R };

#define SURF_D 4
#define ALARM_T 150
#define CRUSH_D 150
#define REP_SEC 240
#define RUD_HOLD 6
#define ECHO_N 128
#define ECHO_HEAR 2500
#define MG_RNDS 470

/* ---- state (vars.c); the ones marked [S] go into the save file ---- */
extern u8 lang, difficulty, ctrl_mode, music_on, mus_game, sky_on, aid_aim, aid_map, son_on, cin_on, tf_on;
extern u8 game_mode, mis_no, mis_rec[16], car_rank, car_medals;   /* [S] */
extern u16 car_tons, car_ships, car_id;                              /* [S] */
extern char car_cap[24];                                             /* [S] */
extern u8 car_log[64 * 4];                                           /* [S] */
extern u8 game_over, tick_acc, time_scale, paused;
extern u8 clk_sec, clk_min, clk_hour, clk_day, tod_idx;
extern u8 sub_obj[8];
#define sub_x W16(sub_obj, 3)
#define sub_y W16(sub_obj, 6)
extern u16 sub_head, sub_depth;
extern s16 sub_spd, sub_vz;
extern u8 ballast, telegraph, engine, compressor, air, damage, sec_cond[6], tubes[4], reserve, tdepth;
extern s8 planes, rudder, rud_hold;
extern u16 battery, fuel, oxygen;
extern u8 sea_state, fog, peri_up, zoom, map_scale, docked, warn_flags, edge_f, score_n, air_k;
extern u16 peri_rel, view_brg, score_t;
extern u8 creak_t, leak_t, fired_t;
extern u8 conv_head, conv_num, conv_alert, conv_seen;
extern u16 conv_spd, conv_zig, conv_wait;
extern u8 conv_obj[8];
extern u8 cs_dir, cs_base, cs_nm, cs_ne, cs_ft;
extern u16 cur_vis;
extern u8 shake, dc_msg_t;
extern u8 mis_state, mis_result, mis_rcn, prev_min, kills[11];
extern u16 mis_elapsed, team_t;
extern u8 rep_on, atk_sig, radio_q, stat_i;
extern u16 rep_x, rep_y, radio_arg;
extern int radio_ix;
extern u8 tut_step, tut_t, tut_flag, tut_val, tut_end;
extern u8 floor_d, echo_on, echo_t, echo_cnt, echo_pos, echo_n, echo_buf[2 * ECHO_N];
extern u8 ext_view, bino, gun_ammo, mg_ay, mg_fl, alarm_t, salvo_n, oil_used, oil_t;
extern u16 mg_rnd, gd_mt;
extern u8 rp_on, rp_acc, rp_p, rc_b;
extern u16 rc_t;
#define RLOG_N 32                   /* the radio log on the H page, newest first */
#define RLOG_W 52
extern u8 rlog_n;                   /* entries kept */
extern u16 rlog_t[RLOG_N];          /* hh:mm of each (hour << 8 | min) */
extern char rlog_s[RLOG_N][RLOG_W]; /* the text without the "RÁDIÓ: " prefix */
void rlog_io(FILE *f, int wr);
extern u8 flash_t, flash_col;
extern u8 title_mode;          /* 1 title demo, 2 game over screen */
extern u8 tut_les, tr_back, tut_air;
extern u8 rad_tx, rad_plot[MAX_SHIPS];
extern u8 gs_on, gs_res, gd_fl, gs_lk;
extern u16 gs_rng;
extern u8 map_on;
extern u16 frame_cnt;          /* 50 Hz frames */
extern u8 gr_hint;
extern u8 fk_eng;
extern u16 fk_x, fk_y;
extern u8 mine_on;

/* helpers (math.c) */
u8 rnd(void);
u16 rnd16(void);
extern u16 rnd_state;
s16 dsub(u16 a, u16 b);
u16 approx_dist(s16 dx, s16 dy);
u16 atan2_16(s16 dx, s16 dy);                    /* 0 = north, clockwise */
s8 sin_a(u8 a);
static inline s8 cos_a(u8 a) { return sin_a(a + 64); }
u16 mulfrac(u16 v, u8 a);                        /* (v * a) >> 8 */
s16 mulsin(u16 mag, s8 a);                       /* signed((mag * a) >> 7) */
s16 smul(s16 v, s8 a);
void move_obj(u8 *o, u8 head, u16 dist);
u16 deg_from_byte(u8 a);
u16 deg_from_16(u16 a);
s16 abs16(s16 v);

/* strings */
#define S(x) ((const char *)str_tab[lang][S_##x])
#define SI(i) ((const char *)str_tab[lang][i])

/* modules */
void post_msg(const char *s, int col);
void game_msg(const char *s, int col);
void game_msg_n(const char *s, int col, const char *tail);
void snd_play(int fx, int pan);
void snd_amb(int fx, int pan);
void add_damage(int pts);
void add_damage_z(int pts, int sec);
void dmg_recalc(void);
enum { F_AIR = 16, F_ESUB = 32, F_ESUB2 = 64, MF_SUBS = 0x06, MF_FORCEK = 0x08 };
enum { TUT_HLP = 8, TUT_EXT = 15, TUT_SHIP = 30, TUT_HOME = 33, TUT_GUN = 34, TUT_AIR = 36, TUT_JU88 = 40, TUT_FLT = 46, TUT_ETP = 54 };
#endif
