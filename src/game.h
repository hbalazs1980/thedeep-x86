/* THE DEEP x86 - module prototypes */
#ifndef GAME_H
#define GAME_H
#include <stdio.h>
#include <stdlib.h>
#include "core.h"
#include "gfx.h"

/* colours (palette.c) */
enum {
    C_BLACK = 0, C_WHITE, C_YELLOW, C_RED, C_CYAN, C_GREEN, C_GREY, C_DGREY, C_LGREY, C_ORANGE,
    C_CREAM, C_BROWN, C_BLUE, C_DRED, C_DGREEN, C_SAND,
    C_STEEL = 16,      /* 16..23 steel ramp dark->light */
    C_BRASS = 24,      /* 24..31 brass ramp */
    C_FACE = 32,       /* 32..35 dial face cream ramp */
    C_PANEL = 36,      /* 36..43 panel green-grey ramp */
    C_GLASS = 44,      /* 44..47 */
    C_CHART = 48,      /* 48..63 chart colours */
    C_SKY = 64, N_SKY = 56, C_CLOUD2 = 120,   /* 120..127: the darker half of the 16 cloud shades */
    C_SEA = 128, N_SEA = 48,
    C_HULL = 176, C_SUPER = 182, C_SLIGHT = 188, C_SCROSS = 189, C_SWHITE = 190, C_SGREEN = 191,
    C_LAND = 192,      /* 192..207 land shades (far..near, hill/mountain) */
    C_CLOUD = 208,     /* 208..215 cloud white..grey */
    C_FIRE = 216,      /* 216..223 fire/smoke */
    C_HYD = 224,       /* 224..239 phosphor green / radar */
    C_SUN = 240, C_MOON, C_STAR, C_FOAM, C_SPLASH, C_FLASH, C_LAMPR, C_LAMPY, C_LAMPG, C_LAMPOFF,
    C_PAPER = 250, C_INK, C_PAPER2, C_X3, C_X4, C_X5
};
#define C_PAGEBG 252   /* 252, 253: page background under a picture (pictures use 32..251) */
#define COL_RED C_RED
#define COL_ORANGE C_ORANGE
#define COL_WHITE C_WHITE

/* screen layout */
#define STAT_Y 0
#define STAT_H 18
#define VIEW_Y 18
#define VIEW_H 224
#define HORIZON 112          /* row inside the view */
#define PANEL_Y (VIEW_Y + VIEW_H)
#define PANEL_H 220
#define MSG_Y (PANEL_Y + PANEL_H)
#define MSG_H 18

/* input (input.c) */
enum { A_FASTER, A_SLOWER, A_LEFT, A_RIGHT, A_UP, A_DOWN, A_FLOOD, A_BLOW, A_ENGINE, A_COMPR,
       A_FIRE, A_TDEPTH, A_GUN, A_MG, A_PERI, A_VLEFT, A_VRIGHT, A_AHEAD, A_ZOOM, A_BINO,
       A_EXT, A_MAP, A_SMAP, A_WARP, A_HELP, A_KEYS, A_DMG, A_RADIO1, A_RADIO2, A_RADIO3,
       A_ECHO, A_RADAR, A_RADTX, A_ECHOTOG, A_WARPDN, A_SPEC, N_ACT };
extern u8 key_bind[N_ACT];
extern const u8 key_default[N_ACT];
extern u8 kpress[256];
extern u8 kmap_on;
void kbd_edges(void);
int any_key(void);
#define KT(a) (key_down[key_bind[a]])
#define KH(a) (kpress[key_bind[a]])
#define KHS(sc) (kpress[sc])
#define KTS(sc) (key_down[sc])
const char *key_name(int sc);
int key_load(void);
void key_save(void);
void key_reset(void);

/* misc state */
extern u8 view_mode, need_pal, force_full, cur_shape, pal_idx, uw_level;
extern u8 map_zs, map_sel, map_fol;
extern u16 map_cx, map_cy;
extern u8 kb_hu;           /* QWERTZ key names */

/* main loop, flow (game.c) */
void new_game_state(void);
void new_game(void);
void title_screen(void);
int game_loop(void);
void wait_frame(void);
void frame_present(void);
void save_game(int slot);
int load_game(int slot);
void music_toggle(void);
void car_files(void);

/* sim.c */
void handle_input(void);
void input_reset(void);
void sim_tick(void);
void clock_tick(void);
void clock_tod(void);
void sub_tick(void);
void beep(void);

/* ships.c */
int ty_flag(const u8 *ix, int f);
int gun_limit(const u8 *iy);
void obj_delta(const u8 *ix, s16 *dx, s16 *dy);
void turn_toward(u8 *ix, u8 target, int c);
void speed_toward(u8 *ix, s16 target);
void ship_move(u8 *ix);
void convoy_spawn(void);
void ships_tick(void);
int can_see(void);
u16 eff_skill(void);
u16 detect_range(u8 *ix);
int pan_of_ship(const u8 *ix);
void contact(u8 *ix);
void dcs_tick(void);
void torps_tick(void);
void fire_torpedo(void);
void enemy_gun(u8 *ix);
void set_ping(u8 *iy, u8 a);
u8 *sight_target(void);
int is_target(const u8 *ix);
void own_kill(u8 *iy);
extern s8 ship_hit_at[MAX_SHIPS], ship_hit_b[MAX_SHIPS];

/* land.c */
int land_at(u16 x, u16 y);
int land_obj(const u8 *ix);
void ship_land(u8 *ix);
void conv_land(void);
int is_night(void);
#define LIGHT_N 11
typedef struct { u16 x, y; u8 n, period, side, elev; } lighthouse_t;
extern const lighthouse_t light_tab[LIGHT_N];
int light_side_on(int i);
int light_lit(int i);
int view_tod(void);
void night_tick(void);
void fl_vis(void);
void mine_tick(void);
int mine_at(void);
int mine_field_on(int first);
void wx_vis(void);
u16 wx_sonar(u16 hl);
void wx_heave(void);
void son_tick(void);
void wx_text(char *out);
u16 ship_vis(const u8 *ix);
void hosp_tick(u8 *ix);
void hosp_init(void);
void floor_tick(void);
extern u8 fl_t;
extern u16 fl_x, fl_y;
extern u8 mine_in;

/* allies.c / radio.c */
void ally_tick(u8 *ix, int slot);
void allies_init(void);
void radio_tick(void);
void radio_key(int k);

/* subd.c: Italian submarines, salvo, decoy, repair */
void esub_tick(u8 *ix, int slot);
void etorp_one(u8 *ix);
void nf_keys(void);
void nf_tick(void);
void sv_fire(void);
void es_init(void);

/* air.c */
void air_tick(void);
void air_init(void);
extern u8 air_st, air_seen, air_brg, air_alt;
extern u16 air_dist;

/* gun.c / shell.c */
void gs_keys(void);
void fire_gun(void);
void fire_mg(void);
void sh_tick(void);

/* mtick.c */
void mission_tick(void);
int objective_done(void);
void echo_tick(void);
void sp_point(u16 *x, u16 *y, const u8 **rec);
void phase_tick(void);

/* messages / status (panel.c) */
void post_msg_n(const char *s, int col, long n, int digits, const char *tail);
void msg_append(const char *s);
void msg_num(long n, int digits);
extern u16 msg_timer;
void status_bar(void);
void panel_init(void);
void panel_draw(void);
void msg_draw(void);

/* views (view.c) */
void render_view(void);
void render_ext(void);
void render_radar(void);
void render_sight(void);
void view_overlay(void);
void draw_title_overlay(void);
void palette_init(void);
void alarm_tick(void);
void gs_clear(void);
void view_palette(void);
extern u16 frame_cnt;

/* sound (snd.c) */
void snd_init(void);
void engine_sound(void);
void snd_screw(int kind, int rate, int vol, int pan);
void screw_tick(void);
void music_play(int tune);
void music_next_game(void);
void music_game_pick(int i);
int music_game_idx(int i);
void music_stop(void);
void music_cine(int k);
int cine_play(int n);              /* history scene n (0..7); 1 = skipped */
int cine_ok(void);                 /* THEDEEP.CIN is there */
int music_len(int tune);
void music_title(void);
extern u8 engine_vol;
enum { TUNE_TITLE, TUNE_GAME, TUNE_VICTORY, TUNE_FUNERAL, TUNE_BRIEF, TUNE_FINALE, TUNE_SAD, TUNE_N };

/* menu.c, flow */
extern char menu_raw[10][48];
const char *inc_str(const u8 *blob, const u8 *tab, int i);
void pic_show(int id, int y0);
void pic_show_rows(int id, int y0, int r0, int r1);
int brief_officer(int id); int brief_officer_t(const char *txt);
void apply_mission(void);
void random_mission(void);
void mission_start(void);
extern u8 in_reset;
void log_mission(void);
void career_award(void);
void career_save(void);
void career_done(void);
void hof_update(void);
void hof_show(void);
void mission_resume(void);
int game_save(int n);
int game_load(int n);
const char *mis_date(int i);
void les_init(void);
const char *les_goal(void);
void train_done(void);
int train_menu(void);
void page_open(void);
void page_close(void);
void opening_screen(void);
void title_frame(void);
int menu_run(const int *def, int n, int title, int sel);
int main_menu(void);
int fp_air(int k);
void settings_save(void);
void settings_load(void);
int train_menu(void);
int career_new(void);
int career_load(void);
void uniform_view(void);
int slot_pick(int load);
int career_save_slot(void);
int menu_load_slot(void);
int career_autosave(void);
void sky_prepare(void);
void log_view(void);
void keys_menu(void);
void rnd_seed(u32 s);
void shot_key(void);

/* page.c */
#define PIC_Y0 8
extern u8 pic_on;
extern int scr_xk;
int scr_row_y(int row);
void scr_open(int n_pic);
void scr_close(void);
void scr_text(int row, int col, int c, const char *s);
void scr_ctext(int row, int c, const char *s);
void scr_text1(int row, int col8, int c, const char *s);
int scr_wait(void);
/* help.c */
int mis_phase(void);
int hunted(void);
int page_keys(void);
void help_show(int pg);
void wx_msg(void);
void help_tut(void);
void map_close(void);
void map_open(void);
void rad_keys(void);
int map_keys(void);
void map_frame(void);
int mine_field_on(int first);
void panel_init(void);
void palette_init(void);
void dmg_show(void);
void echo_show(void);

/* text helpers (EP-coded strings) */
#define CH_DEG ((char)EQ_CH_DEG)
#define CH_UP ((char)EQ_CH_UP)
#define CH_DOWN ((char)EQ_CH_DOWN)

/* profiling (THEDEEP_BENCH) */
/* special operations (EP 303): specop.c */
extern u8 spec_op, sp_held;
void tgt_delta(const u8 *ix, s16 *dx, s16 *dy);
void ship_place(u8 *ix, int type, const s16 *form);
int sp_harbour(void); int sp_mines(void); void sp_reset(void); int sp_lane(u16 *x, u16 *y, u8 *head);
void sp_net_sub(u16 ox, u16 oy); int sp_net_torp(u16 ox, u16 oy, u16 x, u16 y); u16 sp_detect(u8 *ix, u16 r);
int sp_anchored(u8 *ix); int sp_patrol(u8 *ix); void sp_setup(void); void sp_key(void); void sp_tick(void);
void sp_rec_load(void); const char *sp_brief(void); const char *sp_brief_n(int n); const char *sp_objective(void); const char *sp_date(void);
int sp_done(void); int sp_failed(void); int sp_goal(void); void sp_progress(char *b); int sp_task(void); int sp_now(void);
void sp_chart(int (*xy)(int, int, int *, int *)); void sp_io(FILE *f, int wr);
extern u32 prof_acc[12], prof_last; extern int prof_on;
u32 plat_us(void);
static inline void PM(int i) { if (prof_on) { u32 t = plat_us(); prof_acc[i] += t - prof_last; prof_last = t; } }
extern int panel_inval;
extern s16 rud_ang;
/* view shapes, view rows */
enum { VS_PERI, VS_RECT, VS_BINO };
#ifndef VYR
#define VYR(y) (VIEW_Y + (y))
#endif
/* bonus.c */
#define NBONUS 10
extern u16 car_bonus, bn_t0;
extern u8 bn_st, bn_esc, bn_air, bn_shp;
int bonus_idx(void);
int bonus_of_mission(int m);
int bonus_count(u16 b);
int bonus_medals(u16 b);
void bonus_reset(void);
void bonus_start(void);
void bonus_tick(void);
int bonus_target(const u8 *ix);
void bonus_dock(void);
int bonus_hline(char *b, int n);
void bonus_io(FILE *f, int wr);
/* replay.c: the patrol replay (track + events, shown by chart.c replay_show) */
#define RP_N 720
#define RP_EV 96
enum { RPE_TORP = 1, RPE_MERCH, RPE_WAR, RPE_PLANE, RPE_HIT, RPE_MAIN, RPE_BONUS };
typedef struct { u16 x, y; } rp_pt;
typedef struct { u8 kind, extra; u16 t, x, y; } rp_ev;
extern rp_pt rp_trk[RP_N];
extern rp_ev rp_evs[RP_EV];
extern int rp_n, rp_ne;
extern u16 rp_min, rp_step;
void rp_reset(void);
void rp_tick(void);
void rp_event(int kind, u16 x, u16 y, int extra);
void rp_io(FILE *f, int wr);
int replay_show(void);
/* mcode.c: mission codes for the random mission */
extern u16 mis_seed;
void mc_encode(u16 seed, char *out);
const char *mc_line(void);
int mcode_page(void);
/* the Jolly Roger (jolly.c) */
typedef struct { u16 merch, war, air, spec, bonus; } jr_t;
extern jr_t car_jr;
void jr_award(void);
void jr_io(FILE *f, int wr);
void jr_reset(void);
void jolly_page(void);
/* changing weather (wx.c) */
void wx_reset(void);
void wx_tick(void);
void wx_io(FILE *f, int wr);
/* torpedo analysis (tq.c) */
extern u16 car_tf, car_th;
void tq_reset(void);
void tq_fire(int slot);
void tq_track(int slot, const u8 *ix);
void tq_end(int slot, int how, const u8 *ix);
void tq_career(void);
int tq_any(void);
void tq_io(FILE *f, int wr);
void tqc_io(FILE *f, int wr);
void tq_page(void);
/* experienced crew (crew.c) */
int crew_level(void);
int crew_reload(void);
int crew_repair(void);
u16 crew_hydro(void);
const char *crew_name(void);
void crew_news(void);
extern u8 crew_pend;
extern u8 bot_st;
/* torpedo director (tdir.c) */
extern u8 td_field;
void td_reset(void);
void td_keys(void);
void td_draw(void);
void td_fire(void);
int td_lines(char *e, char *a);
void td_io(FILE *f, int wr);
/* targets on the coast (coast.c) */
extern u8 car_ct;
extern u8 car_sp, sp_new; extern u16 sp_car; int sp_count(void); int sp_kind(int op); int sp_kind_n(int k); void sp_mark_done(void); void sp_award_page(void);
void ct_reset(void);
int ct_count(void);
void ct_tick(void);
int ct_sight(void);
u16 ct_dist_of(int i);
u16 ct_brg_of(int i);
void ct_shot(void);
void ct_hit(int i);
void ct_draw(void);
void ct_chart(int (*xy)(int, int, int *, int *));
void ct_io(FILE *f, int wr);
/* schooners, escorts in pairs (schooner.c, ships.c) and the campaign: supply balance, newspaper (campaign.c), EP 299 */
void sc_reset(void);
int sc_armed(const u8 *ix);
int sc_spr(const u8 *ix);
void sc_spawn_tick(void);
void sc_tick(u8 *ix);
int sc_hit(u8 *ix);
void sc_io(FILE *f, int wr);
void pair_tick(void);
int sup_pct(int last);
void sup_apply(void);
void news_page(int lost);
#endif
