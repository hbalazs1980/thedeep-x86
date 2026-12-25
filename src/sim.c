/* THE DEEP x86 - player input and submarine physics (port of sim.asm) */
#include "game.h"

static const s16 tel_elec[5] = {-0x200, 0, 0x200, 0x500, 0x900};
static const s16 tel_dies[5] = {-0x300, 0, 0x500, 0x800, 0xB40};
static const u8 bat_drain[5] = {5, 4, 5, 23, 116};
static const u8 bat_chg[5] = {48, 64, 64, 48, 32};
static const u8 fuel_drain[5] = {6, 4, 6, 9, 18};
static u8 bat_frac, fuel_frac;
static u16 rep_t;
static u8 bl_flood, bl_blow, sp_down = 1, sp_used = 1;
static u8 sv_pos[6], gr_old;
static int32_t head_acc;
u8 blow_now;
s16 rud_ang;
#define RUD_STEP 12

#define DEPTH (sub_depth >> 8)

void input_reset(void) { sp_down = 1; sp_used = 1; }

void beep(void) { snd_play(FX_BEEP, PAN_C); }

void handle_input(void)
{
    td_keys();                  /* the torpedo director, keys 8 9 0 (EP 298) */
    if (KH(A_SPEC)) sp_key();   /* ENTER: mine, photograph, human torpedoes (EP 303) */
    u16 de;
    sh_tick();
    rudder = planes = 0;
    bl_flood = bl_blow = 0;
    {   /* smooth steering: the helmsman puts the rudder over gradually while the
           key is held and brings it back amidships when it is let go; the boat
           turns a little every frame (a short tap = a fine correction) */
        static const u8 tsk[5] = {1, 4, 8, 16, 32};
        int c = 0, t;
        if (!map_on) { if (KT(A_LEFT)) c = -1; else if (KT(A_RIGHT)) c = 1; }
        if (c) {
            int st = (c > 0) == (rud_ang < 0) ? RUD_STEP * 2 : RUD_STEP;
            rud_ang += c * st;
            if (rud_ang > 256) rud_ang = 256;
            if (rud_ang < -256) rud_ang = -256;
        } else if (rud_ang > 0) { rud_ang -= RUD_STEP; if (rud_ang < 0) rud_ang = 0; }
        else if (rud_ang < 0) { rud_ang += RUD_STEP; if (rud_ang > 0) rud_ang = 0; }
        rudder = rud_ang > 128 ? 2 : rud_ang < -128 ? -2 : rud_ang > 0 ? 1 : rud_ang < 0 ? -1 : 0;
        t = ((u16)abs16(sub_spd) / 8 + 364) / 2;    /* full rudder: 2t = |speed| / 8 + 364 per game second, at a standstill
                                                       too (EP 285: 2 degrees + speed / 8; holding and tapping the same) */
        if (sec_cond[4] < 50) t >>= 1;
        if (!paused) {
            int q;
            head_acc += 2 * t * rud_ang * tsk[time_scale % 5] / 24;
            q = head_acc / 256;
            head_acc -= q * 256;
            sub_head += q;
        }
    }
    if (!map_on && !gs_on) {
        if (KT(A_FIRE)) {
            if (KT(A_UP)) { bl_blow = 1; sp_used = 1; }
            if (KT(A_DOWN)) { bl_flood = 1; sp_used = 1; }
        } else {
            if (KT(A_UP)) planes = -2;
            if (KT(A_DOWN)) planes = 2;
        }
    }
    {   /* flooding: every tap counts (+4, even one between two frames), held +2 per 1/50 s of real time,
           so slow frames do not flood slower (EP 258) */
        static u16 fl_last;
        u16 now = frame_cnt, de = (u16)(now - fl_last);
        int add = 0;
        fl_last = now;
        if (de > 10) de = 10;
        if (KH(A_FLOOD)) add = 4;
        else if (KT(A_FLOOD) || bl_flood) add = 2 * (int)de;
        if (add) ballast = ballast + add > 247 ? 247 : ballast + add;
    }
    blow_now = (KT(A_BLOW) || bl_blow) && air && ballast >= 3;
    if (KT(A_BLOW) || bl_blow) {
        if (!air) {
            if (!(warn_flags & 4)) { warn_flags |= 4; post_msg(S(m_airlow), 3); }
        } else if (ballast >= 3) {
            ballast -= 3;
            if (!(frame_cnt & 3)) air--;
        }
    }
    de = zoom ? 40 : 160;
    if (ext_view & 2) de = 768;
    if (KT(A_VLEFT)) peri_rel -= de;
    if (KT(A_VRIGHT)) peri_rel += de;

    if (KH(A_FASTER) && telegraph < 4) { telegraph++; beep(); }
    if (KH(A_SLOWER) && telegraph) { telegraph--; beep(); }
    if (KH(A_ENGINE)) {
        if (engine) { engine = 0; beep(); }
        else if (DEPTH < 6) { engine = 1; beep(); }
        else post_msg(S(m_nodiesel), 3);
    }
    if (KH(A_COMPR)) { compressor ^= 1; beep(); }
    if (KH(A_PERI)) {
        if (peri_up) { peri_up = 0; beep(); }
        else if (DEPTH >= 15) post_msg(S(m_pdeep), 2);
        else if (sec_cond[1] < 25) post_msg(S(m_perid), 2);
        else { peri_up = 1; beep(); }
    }
    if (DEPTH >= 15) peri_up = 0;
    if (KH(A_TDEPTH)) {
        tdepth ^= 1;
        post_msg(tdepth ? S(m_tdd) : S(m_tds), 1);
        beep();
    }
    if (KH(A_AHEAD)) peri_rel = 0;
    if (KH(A_ZOOM) && !map_on) zoom ^= 1;
    gs_keys();
    rad_keys();
    if (KH(A_EXT)) {
        ext_view ^= 1;
        need_pal = 1;
        force_full = 2;
        if (tut_step == TUT_EXT) tut_flag = 1;
    }
    if (KH(A_BINO) && DEPTH < 6) { bino ^= 1; zoom = bino; need_pal = 1; }
    if (KH(A_SMAP)) { map_scale = (map_scale + 1) % 3; }
    if (KH(A_WARP)) { time_scale = (time_scale + 1) % 5; }
    if (KH(A_WARPDN)) time_scale = (time_scale + 4) % 5;   /* back down X32 -> X16 -> X8 -> X4 -> X1, from X1 round to X32 */
    { static int wh = -1; if (wh < 0) wh = getenv("THEDEEP_WARP") != NULL; if (wh) time_scale = 4; }   /* test: always X32 */
    nf_keys();
    if (KH(A_RADIO1)) radio_key(1);
    if (KH(A_RADIO2)) radio_key(2);
    if (KH(A_RADIO3)) radio_key(3);
    if (KHS(SC_7)) radio_key(4);
    if (gs_on) {
        if (gs_on == 1) { if (KH(A_FIRE)) fire_gun(); }
        else if ((KT(A_FIRE) || KH(A_FIRE)) && !mg_fl) fire_mg();
    } else {
        int a = KT(A_FIRE) ? 1 : 0;
        if (a != sp_down) {
            sp_down = a;
            if (a) sp_used = bl_flood | bl_blow;
            else {
                int was = sp_used;
                sp_used = 1;
                if (!was) sv_fire();
            }
        }
    }
    if (KH(A_FLOOD) && DEPTH < 6) snd_play(FX_KLAXON, PAN_C);
}

/* ---------------------------------------------------------------- one game second */
void sim_tick(void)
{
    crew_news();
    clock_tick();
    ct_tick();
    sub_tick();
    ships_tick();
    radio_tick();
    night_tick();
    mine_tick();
    wx_heave();
    son_tick();
    nf_tick();
    air_tick();
    sp_tick();                  /* special operations (EP 303) */
}

void clock_tick(void)
{
    if (++clk_sec < 60) return;
    clk_sec = 0;
    rp_tick();
    wx_tick();               /* changing weather (EP 296) */
    if (++clk_min >= 60) {
        clk_min = 0;
        if (++clk_hour >= 24) { clk_hour = 0; clk_day++; }
    }
    clock_tod();
}

void clock_tod(void)
{
    tod_idx = clk_hour * 2 + (clk_min >= 30);
    cur_vis = ((const u16 *)L_tbl_visrange)[tod_idx];
    wx_vis();
    fl_vis();
}

static void clamp1(u16 *v)
{
    u16 h = *v;
    if ((h >> 8) >= 0xFA || h < 600) { *v = 600; edge_f = 1; }
    else if (h >= 63400) { *v = 63400; edge_f = 1; }
}

static void aground(void)
{
    s16 s;
    memcpy(sub_obj + 2, sv_pos, 6);
    s = abs16(sub_spd) >> 8;
    sub_spd = 0;
    gr_hint = 10;
    post_msg(S(m_aground), 2);
    if (s >= 3) add_damage_z(4, 0);
}

static int tel_rate(const u8 *t) { return t[telegraph]; }
static u16 bat_frac16(int a)
{
    a += bat_frac;
    bat_frac = a & 15;
    return (a >> 4) & 15;
}

static void resources(void)
{
    if (DEPTH < 6) {
        u32 o = (u32)oxygen + 300;
        oxygen = o > 0xFFFF ? 0xFFFF : o;
        warn_flags &= 0xF7;
        if (compressor && !(clk_sec & 1) && air != 255) { air++; warn_flags &= 0xFB; }
    } else {
        if (!oxygen) { game_over = 2; return; }
        oxygen--;
        if (oxygen < 7000 && !(warn_flags & 8)) { warn_flags |= 8; post_msg(S(m_oxylow), 2); }
    }
    if (!engine) {
        int a = tel_rate(bat_drain);
        u16 de;
        if (sec_cond[2] < 50) a += a;
        de = bat_frac16(a & 255);
        if (battery < de) {
            battery = 0;
            if (!(warn_flags & 1)) { warn_flags |= 1; post_msg(S(m_battlow), 3); }
        } else battery -= de;
        if ((battery >> 8) < 51 && !(warn_flags & 16)) { warn_flags |= 16; post_msg(S(m_bat20), 3); }
    } else {
        int a = tel_rate(fuel_drain) + fuel_frac;
        u16 de = a > 255;
        fuel_frac = a & 255;
        fuel = fuel < de ? 0 : fuel - de;
        if (!fuel) {
            if (!(warn_flags & 32)) { warn_flags |= 32; post_msg(S(m_fuel), 3); }
            return;
        }
        {
            u32 b = (u32)battery + bat_frac16(tel_rate(bat_chg));
            battery = b > 0xFFFF ? 0xFFFF : b;
        }
        warn_flags &= 0xFE;
        if ((battery >> 8) >= 64) warn_flags &= 0xEF;
    }
}

static void crush_check(void)
{
    if (sec_cond[5] < 50 && !(clk_sec & 3) && ballast < 247) ballast++;
    if (DEPTH < 100) return;
    if (DEPTH >= CRUSH_D || !sec_cond[5]) { game_over = 1; return; }
    alarm_t = ALARM_T;
    if (clk_sec & 3) return;
    add_damage_z(((DEPTH - 100) >> 4) + 1, 5);
    if (creak_t) { creak_t--; return; }
    creak_t = 4;
    snd_play(FX_CREAK, PAN_C);
    post_msg(S(m_crush), 2);
}

static void tubes_tick(void)
{
    int i;
    if (sec_cond[0] < 50 && (clk_sec & 1)) return;
    for (i = 0; i < 4; i++) {
        if (!tubes[i] || tubes[i] == 255) continue;
        if (--tubes[i] == 0) { tubes[i] = 255; post_msg(S(m_reload), 1); }
    }
}

static void dock_check(void)
{
    int i;
    if (DEPTH >= SURF_D + 1 || (abs16(sub_spd) >> 8) ||
        approx_dist(dsub(sub_x, PORT_X), dsub(sub_y, PORT_Y)) >= 900) { docked = 0; return; }
    if (!docked) { docked = 1; post_msg(S(m_dock), 1); }
    fuel = fuel > 0xFFFF - 500 ? 0xFFFF : fuel + 500;
    battery = battery > 0xFFFF - 500 ? 0xFFFF : battery + 500;
    air = air > 251 ? 255 : air + 4;
    if (damage) {
        if (++rep_t >= REP_SEC) {
            rep_t -= REP_SEC;
            for (i = 0; i < 6; i++) if (sec_cond[i] < 100) sec_cond[i]++;
            dmg_recalc();
        }
    }
    reserve = 8;
    for (i = 0; i < 4; i++) tubes[i] = 255;
    if (docked == 2) return;
    if ((fuel >> 8) != 255 || (battery >> 8) != 255 || damage) return;
    docked = 2;
    post_msg(S(m_docked), 1);
}

/* lying on the bottom (his wish 2026-12-25, rules of EP BUILD 298): on the seabed at 15 m or deeper,
   heavy ballast (>= 148), below 1 knot, telegraph STOP, electric motor, echo sounder off: the boat
   is silent (1), the escorts hear her from a quarter of the range.  Moving the telegraph or a noise
   while the ballast is still heavy: stuck and noisy (2), speed held at 0.  Off when she rises or
   the ballast is lighter.  Not in lessons. */
u8 bot_st;
static void bottom_tick(void)
{
    int on = DEPTH >= floor_d && DEPTH >= 15 && ballast >= 148 && game_mode != GM_TUT;
    int noisy = telegraph != 1 || engine || echo_on;
    if (!bot_st) {
        if (on && abs16(sub_spd) < 0x100 && !noisy) { bot_st = 1; post_msg(S(bt_on), 1); }
        return;
    }
    if (DEPTH < floor_d || ballast < 148) { bot_st = 0; post_msg(S(bt_off), 1); return; }
    if (noisy && bot_st == 1) { bot_st = 2; post_msg(telegraph != 1 ? S(bt_tel) : S(bt_noise), 3); }
    else if (!noisy && bot_st == 2) { bot_st = 1; post_msg(S(bt_on), 1); }
}

void sub_tick(void)
{
    s16 hl, de;
    int tv;
    if (DEPTH >= 6 && engine) { engine = 0; post_msg(S(m_nodiesel), 3); }
    hl = engine ? tel_dies[telegraph] : tel_elec[telegraph];
    if (!engine) { if (!(battery >> 8)) hl = 0; }
    else if (!fuel) hl = 0;
    if (sea_state == 3 && DEPTH < 6) hl -= hl >> 2;
    if (sec_cond[3] < 50) hl >>= 1;
    {
        int diff = hl - sub_spd;
        if (diff > 0) sub_spd += diff > 0x30 ? 0x30 : diff;
        else if (diff < 0) sub_spd -= -diff > 0x30 ? 0x30 : -diff;
    }
    if (bot_st == 2) sub_spd = 0;       /* stuck on the bottom while the ballast is heavy (EP 298) */
    /* move */
    {
        u16 d = (u16)abs16(sub_spd);
        u8 h = sub_head >> 8;
        if (sub_spd < 0) h += 128;
        memcpy(sv_pos, sub_obj + 2, 6);
        gr_old = land_obj(sub_obj);
        {
            u16 ox = sub_x, oy = sub_y;
            move_obj(sub_obj, h, mulfrac(d, 132));
            sp_net_sub(ox, oy);         /* the harbour net holds her (EP 303) */
        }
        if (land_obj(sub_obj)) {
            if (!gr_old) aground();
            else {
                gr_hint = 10;
                if (sub_spd < -0x200) sub_spd = -0x200;
                else if (sub_spd >= 0x200) sub_spd = 0x200;
            }
        }
    }
    edge_f = 0;
    { u16 x = sub_x, y = sub_y; clamp1(&x); clamp1(&y); sub_x = x; sub_y = y; }
    if (edge_f) { sub_head ^= 0x8000; post_msg(S(m_edge), 2); }
    /* depth */
    /* ballast 112..143 is neutral (the red mark in its middle, about 7 px either side on the tube),
       elsewhere (ballast-128)/2 in steps of 32 (EP 259) */
    tv = (((int)ballast - 112) >> 5) * 16;
    {
        int p = ((u16)abs16(sub_spd)) >> 5;
        if (planes < 0) tv -= p; else if (planes > 0) tv += p;
    }
    de = sub_vz;
    {   /* ease toward the target; the arithmetic shift never reaches it from below (it stopped at
           -7: the boat kept rising slowly at neutral ballast), so the last step is one unit */
        int st = (tv - de) / 8;                 /* rounds toward zero both ways: a shift decayed a sinking */
        if (!st && tv != de) st = tv > de ? 1 : -1;   /* push faster than a rising one, and the swell lifted the boat */
        sub_vz = (s16)(de + st);
    }
    floor_tick();
    {
        int32_t nd = (int32_t)sub_depth + sub_vz;
        if (nd > 0xFFFF) nd = 0xFFFF;
        if (nd < 0 || (nd >> 8) < SURF_D) {
            sub_vz = 0;
            if (DEPTH >= SURF_D + 1) post_msg(S(m_surface), 1);
            nd = SURF_D << 8;
        } else if ((nd >> 8) >= floor_d) {
            if ((nd >> 8) - floor_d >= 2 || (sub_vz >> 8)) {
                add_damage_z(5, 5);
                post_msg(S(m_seabed), 2);
            }
            sub_vz = 0;
            nd = floor_d << 8;
        }
        sub_depth = (u16)nd;
    }
    bottom_tick();
    resources();
    crush_check();
    tubes_tick();
    dock_check();
}
