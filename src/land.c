/* THE DEEP x86 - land, seabed, night, minefields, weather, hospital ship
 * (logic parts of land.asm; the drawing is in view.c) */
#include <stdlib.h>
#include "game.h"
#include "gen/seabed.h"

u8 fl_t;
u16 fl_x, fl_y;
u8 mine_in;
#define FL_LIFE 30

int land_at(u16 x, u16 y)
{
    int cx, cy;
    if ((x >> 8) >= 0xFA || (y >> 8) >= 0xFA) return 0;
    cx = (x >> 10) & 63;
    cy = (y >> 10) & 63;
    return (L_land_map[cy * 16 + (cx >> 2)] >> ((cx & 3) * 2)) & 3;
}
int land_obj(const u8 *ix) { return land_at(OX(ix), OY(ix)); }

void ship_land(u8 *ix)
{
    if (!land_obj(ix)) return;
    move_obj(ix, ix[SH_HEAD] + 128, 60 * 256);
    ix[SH_HEAD] += 32;
    ix[SH_THEAD] = ix[SH_HEAD];
}

void conv_land(void)
{
    s16 dx = (s8)sin_a(conv_head) * 12, dy = (s8)cos_a(conv_head) * 12;
    if (!land_at(OX(conv_obj) + dx, OY(conv_obj) - dy)) return;
    conv_head += 24;
    cs_base = conv_head;
}

int is_night(void) { return tod_idx < 10 || tod_idx >= 41; }

/* palette index (0..47 time of day, 48/49 star shell, 50..52 weather) */
int view_tod(void)
{
    if (fl_t && is_night()) return fl_t >= 12 ? 48 : 49;
    if (fog == 1) return is_night() ? 51 : 50;
    if ((fog >= 2 || sea_state == 3) && !is_night()) return 52;
    return tod_idx;
}

void night_tick(void)
{
    int i;
    if (fl_t) { if (--fl_t == 0) clock_tod(); return; }
    if (!is_night() || (sub_depth >> 8) >= 15 || (clk_sec & 7)) return;
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        if (!ix[SH_TYPE] || ix[SH_STATE] != ST_HUNT || !ty_flag(ix, TF_ESCORT)) continue;
        if (W16(ix, SH_DIST) >= 6000) continue;
        if (rnd() >= 90) return;
        ix[SH_FLASH] = 6;
        fl_x = sub_x + (s16)(((s8)(rnd() - 128)) * 4);
        fl_y = sub_y + (s16)(((s8)(rnd() - 128)) * 4);
        fl_t = FL_LIFE;
        fl_vis();
        post_msg(S(m_flare), 2);
        return;
    }
}

void fl_vis(void) { if (fl_t && cur_vis > 5000) cur_vis = 5000; }

/* ---------------------------------------------------------------- minefields */
int mine_field_on(int first)
{
    if (game_mode != GM_CAREER) return 1;
    return mis_no >= first;
}
int mine_at(void)
{
    int i, cx = sub_x >> 10, cy = sub_y >> 10;
    const u8 *m = L_mine_tab;
    for (i = 0; i < EQ_MINE_N; i++, m += 6)
        if (cx >= m[0] && cy >= m[1] && cx <= m[2] && cy <= m[3] && mine_field_on(m[5])) return m[4];
    return 0;
}
void mine_tick(void)
{
    int c;
    if (game_mode == GM_TUT) return;
    c = mine_at();
    if (!c) { mine_in = 0; return; }
    if (!mine_in) {
        char t[16];
        mine_in = 1;
        sprintf(t, "%d", c);
        post_msg(S(m_minein), 2);
        msg_append(t);
        msg_append(S(m_minem));
    }
    if ((sub_depth >> 8) >= c) {
        if (rnd() >= 2) return;
        snd_play(FX_RASP, PAN_C);
        snd_play(FX_SQUEAL, PAN_C);
        post_msg(S(m_cable), 1);
        return;
    }
    {
        int k = sub_spd >> 8;
        if (k < 0) k = -k;
        if (!k) return;
        if (rnd16() >= (u16)(k * 7)) return;
    }
    snd_play(FX_BOOM, PAN_C);
    flash_col = COL_RED;
    flash_t = 8;
    shake = 1;
    add_damage(30);
    post_msg(S(m_mine), 2);
}

/* ---------------------------------------------------------------- weather */
void wx_vis(void)
{
    if (fog == 3) { cur_vis -= cur_vis >> 2; return; }
    if (fog == 1) { if (cur_vis > 2500) cur_vis = 2500; return; }
    if (sea_state == 3) cur_vis -= cur_vis >> 2;
}
u16 wx_sonar(u16 hl)
{
    if (sea_state < 2) return hl;
    if (sea_state == 3) return hl >> 1;
    return hl - (hl >> 2);
}
static void wx_sound(void)
{
    int pan, r;
    if ((sub_depth >> 8) >= 24) return;
    pan = rnd() & 3;
    if (pan == 3) pan = PAN_C;
    r = rnd();
    if (sea_state == 3 ? r < 140 : r < 64) snd_amb(FX_WAVE, pan);
    if (sea_state != 3 || (sub_depth >> 8) >= 7) return;
    if (rnd() < 80) snd_amb(FX_WIND, PAN_C);
}
/* the swell lifts and drops the boat near the surface; the kick is r minus the last r,
   so the kicks add up to the last r only and the boat bobs about 1 m round its depth
   (summed random kicks made the depth wander: 15 m -> 5 m in two minutes; EP 272) */
static int heave_r;
void wx_heave(void)
{
    int b, a;
    if (sea_state < 2) { heave_r = 0; return; }
    wx_sound();
    if ((sub_depth >> 8) < 6 || (sub_depth >> 8) >= 25) { heave_r = 0; return; }
    b = sea_state == 3 ? 0x7F : 0x3F;
    a = (rnd() & b) - (b >> 1);
    sub_vz += a - heave_r;
    heave_r = a;
}
void son_tick(void)
{
    if (!son_on || time_scale || (sub_depth >> 8) < 14) return;
    if (rnd() >= 12) return;
    snd_amb(FX_SONAR, (rnd() & 1) + 1);
}
void wx_text(char *out)
{
    static const int ws[4] = {S_w_0, S_w_1, S_w_2, S_w_3};
    static const int wf[3] = {S_w_fog, S_w_ovc, S_w_rain};
    strcpy(out, SI(ws[sea_state & 3]));
    if (fog) strcat(out, SI(wf[(fog - 1) % 3]));
}

/* ---------------------------------------------------------------- hospital ship */
u16 ship_vis(const u8 *ix)
{
    if (ix[SH_TYPE] == T_ESUB) return ix[SH_LOST] ? 0 : cur_vis >> 1;
    if (ix[SH_TYPE] == T_HOSP && fog != 1 && is_night()) return 7000;
    return cur_vis;
}
void hosp_tick(u8 *ix) { speed_toward(ix, 0x0C00); ship_move(ix); }

/* ---------------------------------------------------------------- seabed */
void floor_tick(void)
{
    int cx = (sub_x >> 10) & 63, cy = (sub_y >> 10) & 63;
    floor_d = seabed_tab[cy * 64 + cx];
}

/* ---------------------------------------------------------------- lighthouses (EP 281, the shared list:
   melyseg/vilagitotornyok.md).  Real lights, today's published character rounded to whole seconds:
   n flashes of 1 s with 1 s dark between, then dark to the end of the period.  Wartime: the Malta side
   is lit for our boat coming home (west of 12.75 km, south of 47.75 km), the Axis side while their
   convoy is at sea.  elev = the light's height above the sea (m) for the picture. */
const lighthouse_t light_tab[LIGHT_N] = {
    {1664, 50816, 1, 8, 0, 180},     /* Giordan, Gozo (1853) */
    {7040, 59008, 1, 2, 0, 16},      /* St Elmo breakwater, Grand Harbour (1908) */
    {6784, 62848, 1, 2, 0, 16},      /* Ricasoli breakwater, Grand Harbour (1908) */
    {6784, 64384, 1, 15, 0, 40},     /* Delimara, Malta (1855) */
    {64128, 56960, 1, 5, 1, 80},     /* Capo Grecale, Lampedusa (1855) */
    {51840, 57984, 2, 10, 1, 40},    /* Lampione (1935) */
    {54912, 49536, 4, 20, 1, 30},    /* Punta Beppe Tuccio, Linosa (1890) */
    {3712, 8832, 2, 10, 1, 90},      /* Capo Rossello, Sicily (1859) */
    {7808, 7808, 1, 5, 1, 30},       /* San Giacomo, Licata (1895) */
    {11904, 5760, 3, 10, 1, 25},     /* Scoglitti */
    {14976, 4736, 2, 8, 1, 35},      /* Capo Scaramia, Punta Secca (1859) */
};
int light_side_on(int i)
{
    if (light_tab[i].side == 0) return sub_x < 13056 && sub_y >= 48896;
    return conv_wait == 0;
}
int light_lit(int i)
{   /* phase (seconds + x / 256) mod period, like the EP (whole day seconds: no jump at a new minute) */
    const lighthouse_t *l = &light_tab[i];
    int ph;
    if (!light_side_on(i)) return 0;
    if (getenv("THEDEEP_LIGHTON")) return 1;          /* test (manual pictures): every light on */
    ph = (int)(((long)clk_hour * 3600 + clk_min * 60 + clk_sec + l->x / 256) % l->period);
    return ph < 2 * l->n && !(ph & 1);
}
