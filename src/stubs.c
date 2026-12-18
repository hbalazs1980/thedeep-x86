/* THE DEEP x86 - modules not ported yet */
#include "game.h"
void air_tick(void) {}
void air_init(void) {}
void allies_init(void) {}
void ally_tick(u8 *ix, int slot) { (void)ix; (void)slot; }
void esub_tick(u8 *ix, int slot) { (void)ix; (void)slot; }
void etorp_one(u8 *ix) { (void)ix; }
void fire_gun(void) {}
void fire_mg(void) {}
void gs_keys(void) {}
void nf_keys(void) {}
void nf_tick(void) {}
void radio_key(int k) { (void)k; }
void radio_tick(void) {}
void render_ext(void) {}
void render_radar(void) {}
void render_sight(void) {}
void sh_tick(void) {}
void sv_fire(void) {}
void view_overlay(void) {}
int train_menu(void) { return -1; }
int career_new(void) { return 0; }
int career_load(void) { return 0; }
int slot_pick(int load) { (void)load; return 0; }
void log_view(void) {}
void keys_menu(void) {}
void radar_esm(void) {}
void tut_go(void) {}
void echo_show(void) {}
void help_tut(void) {}
void map_close(void) { map_on = 0; }
void dmg_show(void);
