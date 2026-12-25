/* THE DEEP x86 - main, title, game loop (game.asm) */
#include <string.h>
#include <math.h>
#include "game.h"
#include "plat.h"

void gs_clear(void);
void palette_init(void);
void alarm_tick(void);
static const u8 ts_ticks[5] = {1, 4, 8, 16, 32};
static u16 last_frame, last_rend;
u8 in_reset = 1;
static u32 t0;
u32 prof_acc[12], prof_last; int prof_on;

/* ---------------------------------------------------------------- timing */
static u16 frames_now(void) { return (u16)((plat_ms() - t0) / 20); }
void wait_frame(void)
{
    u16 f = frame_cnt;
    for (;;) {
        plat_audio_pump();
        frame_cnt = frames_now();
        if (frame_cnt != f) break;
        plat_idle();
    }
}
static int auto_n, auto_step, shot_no;
static u16 auto_t;
void shot_key(void)
{
    char fn[24];
    for (; shot_no < 1000; shot_no++) {
        FILE *f;
        sprintf(fn, "SHOT%03d.BMP", shot_no);
        if ((f = fopen(fn, "rb")) == NULL) break;
        fclose(f);
    }
    gfx_bmp(fn);
}
/* THEDEEP_AUTO=n: test run - screenshot AUTO0.BMP after n frames, then
   SPACE, AUTO1.BMP after n more frames, AUTO2.BMP with the periscope up, quit */
static void auto_test(void)
{
    char fn[16];
    if (!auto_n || ++auto_t < auto_n) return;
    auto_t = 0;
    sprintf(fn, "AUTO%d.BMP", auto_step);
    gfx_bmp(fn);
    auto_step++;
    if (auto_step == 1) plat_inject(SC_SPACE);
    else if (auto_step == 2) plat_inject(SC_P);
    else { plat_shutdown(); printf("%s\n", plat_info); exit(0); }
}
void frame_present(void)
{
    if (kpress[SC_F12]) shot_key();
    auto_test();
    if (need_pal & 2) { need_pal &= ~2; }
    pal_apply();
    gfx_present();
    wait_frame();
}

/* ---------------------------------------------------------------- state */
void new_game_state(void)
{
    gs_clear();
    pal_idx = view_mode = uw_level = 0xFF;
    need_pal = 1;
    battery = fuel = oxygen = 0xFFFF;
    memset(sec_cond, 100, 6);
    air = 255;
    ballast = 100;
    memset(tubes, 255, 4);
    reserve = 8;
    engine = 1;
    map_scale = 1;
    telegraph = 3;
    sub_head = 0x2000;
    sub_spd = 0x800;
    sub_x = 9000; sub_y = 56000;
    clk_hour = 5; clk_min = 20;
    conv_wait = 40;
    cur_vis = 11000;
    floor_d = 250;
    gs_rng = 2000;
    mg_ay = 30;
    rud_hold = -1;
    rud_ang = 0;
    air_init();
    last_frame = frame_cnt;
    clock_tod();
}
void new_game(void)
{
    u8 les = tut_les;           /* the lesson the training menu picked: gs_clear() would reset it */
    new_game_state();
    tut_les = les;
    memset(ships, 0, sizeof ships);
    memset(ship_hit_at, 127, sizeof ship_hit_at);
    sea_state = fog = 0;    /* wx_init: weather from the setup / random */
    panel_init();
    status_bar();
    post_msg(S(m_start), 1);
}
/* am_entry: apply mis_rec to a fresh game state */
void apply_mission(void)
{
    u8 *r = mis_rec;
    u32 w;
    clk_hour = r[MR_HOUR];
    clk_min = prev_min = 0;
    sub_x = r[MR_SX] << 8;
    sub_y = r[MR_SY] << 8;
    sub_head = (sub_head & 255) | (r[MR_HEAD] << 8);
    reserve = r[MR_TORP] - 4;
    w = r[MR_CWAIT] * 60;
    if (game_mode == GM_CAREER && r[MR_CFG]) {
        w += r[MR_CFG] * 3600;
        sub_x = 16 * 256; sub_y = 238 * 256;
    }
    conv_wait = w > 65535 ? 65535 : w;
    gun_ammo = 120;
    mg_rnd = MG_RNDS;
    mg_ay = 36;
    echo_on = ext_view = rad_tx = 0;
    memset(rad_plot, 0, sizeof rad_plot);
    echo_n = echo_pos = 0;
    clock_tod();
    allies_init();
    air_init();
    if (game_mode == GM_TUT) les_init();
    rp_reset();                 /* the replay's track starts here */
    wx_reset();                 /* the first weather look after 90 minutes */
    tq_reset();                 /* the torpedo analysis of this mission */
    crew_pend = 1;
    bot_st = 0;                 /* not on the bottom */
    td_reset();                 /* the torpedo director off */
    ct_reset();                 /* the coast targets whole */
    sc_reset();                 /* schooners: the first look after 20 minutes; no escort pair (EP 299) */              /* "the crew has gained experience" at the first second (EP 298) */
    if (getenv("THEDEEP_RPDEMO")) { void rp_demo(void); rp_demo(); replay_show(); plat_shutdown(); exit(0); }
}

/* ---------------------------------------------------------------- title */
static const u16 demo_pos[8][2] = {
    {32900, 29200}, {30200, 28800}, {35500, 31000}, {28500, 33500},
    {33800, 34900}, {31100, 35800}, {27800, 30300}, {36500, 33000}};

void title_screen(void)
{
    int i;
    new_game_state();
    clk_hour = 18; clk_min = 40;
    clock_tod();
    sub_x = sub_y = 32000;
    game_mode = GM_FREE;
    conv_num = 3;            /* a big convoy: 5 merchants, 3 escorts */
    convoy_spawn();
    for (i = 0; i < MAX_SHIPS && i < 8; i++) {
        if (!ships[i][SH_TYPE]) continue;
        ships[i][3] = demo_pos[i][0] & 255; ships[i][4] = demo_pos[i][0] >> 8;
        ships[i][6] = demo_pos[i][1] & 255; ships[i][7] = demo_pos[i][1] >> 8;
    }
    sub_head = 64444;        /* look north between two freighters */
    sub_depth = 11 << 8;     /* periscope view over the convoy */
    peri_up = 1;
    title_mode = 1;
    msg_timer = 0;
}

void draw_title_overlay(void)
{
    if (title_mode == 2) {
        text_sh(320 - text_w(S(s_over1), 2) / 2, VIEW_Y + 60, S(s_over1), C_RED, C_BLACK, 2);
        return;
    }
    logo_draw(320, VIEW_Y + 22);
    text_sh(320 - text_w(S(s_title_sub), 2) / 2, VIEW_Y + 106, S(s_title_sub), C_CREAM, C_BLACK, 2);
    text_sh(320 - 12 * 8, VIEW_Y + 192, "PC 486 \x6D VGA", C_YELLOW, C_BLACK, 2);
}

/* ---------------------------------------------------------------- game loop */
static void draw_frame(void)
{
    if (force_full) { force_full--; panel_inval = 1; }
    status_bar();
    render_view();
    panel_draw();
    msg_draw();
}

static int autowin_n;
static int game_loop_run(void);
/* the chart's buffers and the MAP file are freed when a mission ends with the TAB chart open (Amiga deep test) */
int game_loop(void)
{
    int r = game_loop_run();
    snd_screw(-1, 0, 0, 0);
    if (map_on) map_close();
    return r;
}

static int game_loop_run(void)
{
    for (;;) {
        u16 d;
        int c, i;
        kmap_on = 1;
        kbd_edges();
        if (!map_on && kpress[SC_ESC]) {
            post_msg(S(s_pause), 3);
            for (;;) {
                draw_frame();
                frame_present();
                kbd_edges();
                if (kpress[SC_M]) return 0;
                if (any_key()) break;
            }
            msg_timer = 0;
            last_frame = frame_cnt;
            in_reset = 1;
            continue;
        }
        if (getenv("THEDEEP_TRACE")) fprintf(stderr, "f %u head %u rud %d spd %d depth %u bal %u\n", frame_cnt, sub_head, rud_ang, sub_spd, sub_depth, ballast);
        if (!map_on && KH(A_MAP)) { map_open(); }
        else if (map_on && map_keys()) { last_frame = frame_cnt; in_reset = 1; continue; }
        if (!map_on && page_keys()) { last_frame = frame_cnt; in_reset = 1; continue; }
        if (!map_on && (kpress[SC_F1] || kpress[SC_F2]) && game_mode != GM_TUT) {   /* save / load (slots.asm) */
            int n, ld = kpress[SC_F2];
            n = slot_pick(ld);
            page_close();
            if (n && !ld) post_msg(game_save(n) ? S(m_saved) : S(s_saverr), 3);
            else if (n) post_msg(game_load(n) ? S(m_loaded) : S(m_loaderr), 3);
            last_frame = frame_cnt; in_reset = 1;
            continue;
        }
        if (in_reset) { in_reset = 0; input_reset(); }
        handle_input();
        d = frame_cnt - last_frame;
        last_frame = frame_cnt;
        c = time_scale >= 3 ? 60 : 12;
        if (d > c) d = c;
        tick_acc += d;
        while (tick_acc >= 24) {
            tick_acc -= 24;
            for (i = 0; i < ts_ticks[time_scale]; i++) {
                sim_tick();
                if (game_over) break;
            }
            if (game_over) break;
        }
        if (map_on) map_frame();
        else if (time_scale < 3 || (u16)(frame_cnt - last_rend) >= 25) {
            last_rend = frame_cnt;
            draw_frame();
        } else engine_sound();
        if (damage >= 100) game_over = 1;
        if (game_over) { mis_result = 3; return 3; }
        engine_sound();
        screw_tick();
        alarm_tick();
        mission_tick();
        if (getenv("THEDEEP_AUTOWIN") && game_mode != GM_TUT && ++autowin_n > (atoi(getenv("THEDEEP_AUTOWIN")) > 1 ? atoi(getenv("THEDEEP_AUTOWIN")) : 150)) {   /* test: every mission won after 3 s (career walk) */
            autowin_n = 0; score_n = 3; score_t = 120; mis_elapsed = 8 * 60; mis_result = 1;
        }
        if (getenv("THEDEEP_AUTOFAIL") && game_mode != GM_TUT) {    /* test: "kind frames": the mission ends with that result */
            int k = 2, n = 300;
            sscanf(getenv("THEDEEP_AUTOFAIL"), "%d %d", &k, &n);
            if (++autowin_n > n) { autowin_n = 0; mis_result = k; }
        }
        if (mis_result) return mis_result;
        frame_present();
    }
}

/* ---------------------------------------------------------------- settings file */
void settings_save(void)
{
    FILE *f = fopen("THEDEEP.CFG", "wb");
    u8 b[12];
    if (!f) return;
    memcpy(b, "TDC1", 4);
    b[4] = lang; b[5] = difficulty; b[6] = ctrl_mode; b[7] = music_on;
    b[8] = mus_game; b[9] = (sky_on) | (aid_aim << 1) | (aid_map << 2) | (son_on << 3) | (!cin_on << 4) | (!tf_on << 5); b[10] = kb_hu; b[11] = 0;
    fwrite(b, 1, 12, f);
    fclose(f);
}
void settings_load(void)
{
    FILE *f = fopen("THEDEEP.CFG", "rb");
    u8 b[12];
    if (!f) return;
    if (fread(b, 1, 12, f) == 12 && !memcmp(b, "TDC1", 4)) {
        lang = b[4] & 1; difficulty = b[5] % 3; ctrl_mode = b[6] ? 1 : 0; music_on = b[7] & 1;
        mus_game = b[8] & 1; sky_on = b[9] & 1; aid_aim = b[9] >> 1 & 1; aid_map = b[9] >> 2 & 1;
        son_on = b[9] >> 3 & 1; cin_on = !(b[9] >> 4 & 1); tf_on = !(b[9] >> 5 & 1);   /* torpedo failures: on unless switched off (his wish 2026-12-25) */ kb_hu = b[10] & 1;
    }
    fclose(f);
}

/* ---------------------------------------------------------------- mission flow */
/* random mission (rndm.asm): type weighted to tonnage, difficulty 0..3 */
void random_mission(void)
{
    static const u8 free_rec[16] = {MT_TONS, 0, 0, 0, 0, 0, 5, 0, 35, 219, 32, 1, 0xFF, 0, 8, 0};
    int d, t;
    memcpy(mis_rec, free_rec, 16);
    d = rnd() & 3;
    mis_rec[MR_SKILL] = d;
    t = rnd() & 7;
    if (t >= 5) t = 0;
    mis_rec[MR_TYPE] = t;
    mis_rec[MR_NM] = d + 2;
    mis_rec[MR_NE] = d + 1;
    mis_rec[MR_GOAL] = t == MT_TONS ? 6 + 4 * d : t < MT_RECON ? 1 + d / 2 : 0;
    mis_rec[MR_FLAGS] = 1;
    if (t == MT_RUN) {
        mis_rec[MR_NM] = 0; mis_rec[MR_FLAGS] = 0; mis_rec[MR_NE] = d + 2;
        mis_rec[MR_SX] = 234; mis_rec[MR_SY] = 24; mis_rec[MR_HEAD] = 160;
        mis_rec[MR_CDIR] = 3; mis_rec[MR_CSPD] = 14;
    }
    mis_rec[MR_HOUR] = 2 + (rnd() & 15);
    mis_rec[MR_LIMIT] = 21;
    mis_rec[MR_CWAIT] = 30;
}
/* THEDEEP_SCENE="hour zoom": test picture - ships of every kind ahead at 1.2..5 km */
static void scene_test(const char *arg)
{
    int hr = 10, zm = 0, i, ss = 0, px = 32000, py = 40000, hd = 0, dp = 10, ns = 8;
    static const u8 kinds[8] = {T_FREIGHTER, T_TANKER, T_DESTROYER, T_TORPBOAT, T_CRUISER, T_HOSP, T_FREIGHTER, T_DESTROYER};
    sscanf(arg, "%d %d %d %d %d %d %d %d", &hr, &zm, &ss, &px, &py, &hd, &dp, &ns);
    if (ns > MAX_SHIPS - 1) ns = MAX_SHIPS - 1;
    new_game_state();
    clk_hour = hr; clk_min = 0;
    if (hr >= 100) { clk_hour = hr / 100; clk_min = hr % 100; }   /* hhmm, e.g. 642 = 06:42 */
    clock_tod();
    sub_x = px; sub_y = py; sub_head = hd * 65536 / 360; sub_spd = 0;
    sub_depth = dp << 8; peri_up = 1; zoom = zm; sea_state = ss;
    if (getenv("THEDEEP_FOG")) { fog = atoi(getenv("THEDEEP_FOG")); }   /* test: 3 = rain */
    if (getenv("THEDEEP_NOAIM")) aid_aim = 0;
    if (getenv("THEDEEP_CTSET")) { void ct_test(const char *); ct_test(getenv("THEDEEP_CTSET")); }   /* test: coast targets */
    if (getenv("THEDEEP_TDSET")) { void td_test(const char *); td_test(getenv("THEDEEP_TDSET")); }   /* test: the director set */   /* test: manual pictures without the aiming mark */
    if (zm == 2) { zoom = 1; bino = 1; }   /* zoom 2 = binoculars on the bridge */
    gun_ammo = 120; mg_rnd = MG_RNDS;
    memset(ships, 0, sizeof ships);
    for (i = 0; i < ns; i++) {
        u8 *ix = ships[i];
        int d = ns > 8 ? 700 + i * 260 : 1200 + i * 500, a = ns > 8 ? (i % 8 - 4) * 4 : (i - 4) * 5;
        ix[SH_TYPE] = kinds[i & 7];
        W16(ix, 3) = 32000 + d * a / 57;
        W16(ix, 6) = 40000 - d;
        ix[SH_HEAD] = (i & 1) ? 64 : 192 - 20 * (i & 2);
        ix[SH_HP] = 100;
    }
    if (getenv("THEDEEP_KIND")) {      /* test: one ship of a kind straight ahead: "type dist head [hp] [knots]" */
        int t = T_FREIGHTER, d = 2000, h = 64, hp = 100, kn = 0;
        sscanf(getenv("THEDEEP_KIND"), "%d %d %d %d %d", &t, &d, &h, &hp, &kn);
        memset(ships, 0, sizeof ships);
        if (t == 10) { t = T_CRUISER; mis_no = 24; }     /* the Dido class from 1943 */
        ships[0][SH_TYPE] = t; ships[0][SH_HP] = hp; W16(ships[0], SH_SPD) = kn << 8; ships[0][SH_HEAD] = ships[0][SH_THEAD] = h;
        W16(ships[0], 3) = sub_x + (int)(d * sin(sub_head * 6.2831853 / 65536));
        W16(ships[0], 6) = sub_y - (int)(d * cos(sub_head * 6.2831853 / 65536));
    }
    if (getenv("THEDEEP_HUNT")) { void contact(u8 *); contact(ships[0]); }   /* test: the KIND ship hunts us */
    if (getenv("THEDEEP_PAIR")) {      /* test (EP 299): two destroyers hunting us 1.5 / 2.2 km off; the value = difficulty */
        void contact(u8 *);
        int k;
        difficulty = atoi(getenv("THEDEEP_PAIR")) % 3;
        memset(ships, 0, sizeof ships);
        for (k = 0; k < 2; k++) {
            u8 *ix = ships[k];
            ix[SH_TYPE] = T_DESTROYER; ix[SH_HP] = 1; ix[SH_HEAD] = ix[SH_THEAD] = k ? 64 : 192;
            W16(ix, 3) = sub_x + (k ? -2200 : 300); W16(ix, 6) = sub_y - (k ? 400 : 1500);
            W16(ix, SH_DIST) = k ? 2236 : 1530;
            contact(ix);
        }
    }
    if (getenv("THEDEEP_ETORP")) {     /* test: an enemy torpedo running at us: "dist relbrg(0..255)" */
        int d = 2000, r = 40;
        u8 *tp = torps[MAX_TORP - 1];
        double a;
        sscanf(getenv("THEDEEP_ETORP"), "%d %d", &d, &r);
        a = ((sub_head >> 8) + r) * 6.2831853 / 256;
        memset(tp, 0, TP_SIZE);
        tp[0] = 1;
        memcpy(tp + 2, sub_obj + 2, 6);
        W16(tp, 3) = sub_x + (int)(d * sin(a));
        W16(tp, 6) = sub_y - (int)(d * cos(a));
        tp[8] = (sub_head >> 8) + r + 128;
        W16(tp, 9) = d + 600;
        tp[11] = 0x80;
    }
    title_mode = 0;
    page_close();
    for (i = 0; i < 4; i++) { ships_tick(); }
    view_brg = sub_head;
    if (getenv("THEDEEP_DMG")) {        /* test: section conditions "bow tower battery engine stern hull" */
        int a[6] = {100, 100, 100, 100, 100, 100}, k;
        sscanf(getenv("THEDEEP_DMG"), "%d %d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4, a + 5);
        for (k = 0; k < 6; k++) sec_cond[k] = a[k];
    }
    if (getenv("THEDEEP_MTARGET")) {    /* test: "type mis_state bn_st mis_no goal" - target frames after the objective */
        int a[5] = {0, 0, 0, 0, 1};
        sscanf(getenv("THEDEEP_MTARGET"), "%d %d %d %d %d", a, a + 1, a + 2, a + 3, a + 4);
        mis_rec[MR_GOAL] = a[4]; mis_rec[MR_FLAGS] |= 1; mis_rec[MR_LIMIT] = 21;
        game_mode = GM_CAREER; mis_rec[MR_TYPE] = a[0]; mis_state = a[1]; bn_st = a[2]; mis_no = a[3];
    }
    if (getenv("THEDEEP_VIEW")) { peri_rel = (u16)(atoi(getenv("THEDEEP_VIEW")) * 65536L / 360); view_brg = sub_head + peri_rel; }   /* test: look off the bow */
    if (getenv("THEDEEP_SFX") && atoi(getenv("THEDEEP_SFX")) > 1) ships[1][SH_FLASH] = atoi(getenv("THEDEEP_SFX"));
    else if (getenv("THEDEEP_SFX")) { ships[1][SH_FLASH] = 6; ships[2][SH_FLASH] = 8; ships[3][SH_FLASH] = 20; ships[4][SH_FLASH] = 30; ships[0][SH_FLASH] = 40; }
    if (getenv("THEDEEP_ESUB")) {   /* an Italian boat stalking us, about to fire */
        u8 *ix = ships[14];
        memset(ix, 0, SH_SIZE);
        ix[SH_TYPE] = T_ESUB; ix[SH_HP] = 1; ix[SH_DROPS] = 4; ix[SH_STATE] = 5; ix[SH_LOST] = 1; ix[SH_TIMER] = 60;
        OX(ix) = sub_x + atoi(getenv("THEDEEP_ESUB")); OY(ix) = sub_y - 1100;
    }
    if (getenv("THEDEEP_BURN")) {      /* test: burning ships, one sinking */
        ships[0][SH_GUN] = 1; ships[0][SH_PING] = 90;
        ships[1][SH_GUN] = 1; ships[1][SH_PING] = 170;
        ships[2][SH_GUN] = 2;
        ships[6][SH_GUN] = 1; ships[6][SH_SINK] = atoi(getenv("THEDEEP_BURN"));
        if (getenv("THEDEEP_KIND")) { ships[0][SH_SINK] = ships[6][SH_SINK]; ships[0][SH_STATE] = ST_SINK; }   /* the one test ship sinks */
    }
    if (getenv("THEDEEP_PLANE")) { void air_test(const char *); air_test(getenv("THEDEEP_PLANE")); }
    if (getenv("THEDEEP_SCENEPLAY")) {
        in_reset = 1; sub_spd = 0x400; telegraph = 3;
        if (getenv("THEDEEP_TELE")) { telegraph = atoi(getenv("THEDEEP_TELE")); sub_spd = atoi(getenv("THEDEEP_SPD") ? getenv("THEDEEP_SPD") : "0"); }   /* test: engine order, speed */
        if (getenv("THEDEEP_BAL")) ballast = atoi(getenv("THEDEEP_BAL"));   /* test: ballast (128 = neutral) */
        if (getenv("THEDEEP_TQPAGE")) { game_mode = GM_FREE; car_tf = 31; car_th = 12; tq_reset(); }   /* test: the torpedo analysis after the scene */
        game_loop();
        if (getenv("THEDEEP_TQPAGE")) { void tq_fake(int); game_mode = GM_CAREER; if (getenv("THEDEEP_TQFAKE")) tq_fake(atoi(getenv("THEDEEP_TQFAKE"))); tq_career(); tq_page(); }
        return;
    }
    if (getenv("THEDEEP_BENCH")) {   /* render n frames flat out, print the time of each part */
        static const char *nm[12] = {"motion", "sky+sea", "clouds/sun", "land", "ships", "roll/wash", "overlay", "panel+status", "present", "panel copy", "dials", "chart"};
        int n = atoi(getenv("THEDEEP_BENCH")), f;
        u32 t1;
        FILE *o = fopen("BENCH.TXT", "w");
        prof_on = 1;
        if (getenv("THEDEEP_EXTV")) ext_view = 1;   /* bench the outside view */
        prof_last = t1 = plat_us();
        if (getenv("THEDEEP_PANODUMP")) {   /* both panoramas as PPMs after one frame */
            void pano_dump(const char *, int);
            render_view(); zoom = !zoom; render_view(); zoom = !zoom;
            pano_dump("PANO0.PPM", 0); pano_dump("PANO1.PPM", 1);
        }
        for (f = 0; f < n; f++) {
            frame_cnt += 2; sub_head += 40;
            status_bar(); PM(7);
            render_view(); PM(6);
            panel_draw(); msg_draw(); PM(7);
            pal_apply(); gfx_present(); PM(8);
        }
        t1 = plat_us() - t1;
        fprintf(o, "%d frames %lu ms = %.1f fps (%s)\n", n, (unsigned long)t1 / 1000, n * 1e6 / t1, arg);
        for (i = 0; i < 12; i++) fprintf(o, "%-14s %6.2f ms\n", nm[i], prof_acc[i] / 1000.0 / n);
        fclose(o);
        gfx_bmp("BENCH.BMP");
        return;
    }
    for (;;) {
        status_bar();
        render_view();
        panel_draw();
        msg_draw();
        frame_present();
        kbd_edges();
        if (kpress[SC_ESC]) break;
    }
}

static unsigned long mem0, mem1;
int main(void)
{
    unsigned long plat_free(void);
    mem0 = plat_free();
    if (plat_init()) return 1;
    t0 = plat_ms();
    if (getenv("THEDEEP_AUTO")) auto_n = atoi(getenv("THEDEEP_AUTO"));
    settings_load();
    if (getenv("THEDEEP_LANG")) lang = atoi(getenv("THEDEEP_LANG"));   /* test: language for every hook */
    key_load();
    snd_init();
    mem1 = plat_free();
    if (getenv("THEDEEP_AUTOSAVE")) {   /* test: the automatic career save after a mission */
        int n;
        if (!career_load()) { fprintf(stderr, "no career\n"); plat_shutdown(); return 0; }
        n = career_autosave();
        fprintf(stderr, "autosave slot %d\n", n);
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_SCENE")) { scene_test(getenv("THEDEEP_SCENE")); plat_shutdown(); return 0; }
    if (getenv("THEDEEP_MEMTEST")) {   /* test: every big buffer at once, then the free DPMI memory */
        void map_bench(void); int pano_test(void), pt; unsigned long plat_free(void);
        FILE *f; unsigned long a = plat_free();
        { u32 t = plat_us(); pt = pano_test(); t = plat_us() - t; f = fopen("PANO.TXT", "w"); if (f) { { extern u32 pano_ms[3]; fprintf(f, "pano X1+X4 build %lu ms (X1 %lu, X4 %lu, noise %lu)\n", (unsigned long)t / 1000, (unsigned long)pano_ms[0], (unsigned long)pano_ms[1], (unsigned long)pano_ms[2]); } { extern u32 pano_step_max[2]; fprintf(f, "longest single step X1 %lu ms, X4 %lu ms\n", (unsigned long)pano_step_max[0], (unsigned long)pano_step_max[1]); } fclose(f); } }
        {   /* the worst moment: sky X1 + X4, sea, chart X1 + one zoom, radar afterglow, tour snapshot */
            void *b[4]; unsigned long lo = 0, hi = 4096;
            b[0] = malloc(440 * 440); b[1] = malloc(440 * 440); b[2] = malloc(232 * 500); b[3] = malloc(640 * 480);
            while (lo < hi) { unsigned long mid = (lo + hi + 1) / 2; void *q = malloc(mid << 10); if (q) { free(q); lo = mid; } else hi = mid - 1; }
            f = fopen("MEM.TXT", "w");
            if (f) { fprintf(f, "free at main %lu KB, after sound %lu KB, start %lu KB; pano bits %d, peak buffers %s; then still allocatable: %lu KB\n",
                             mem0 >> 10, mem1 >> 10, a >> 10, pt, b[0] && b[1] && b[2] && b[3] ? "ok" : "FAIL", lo); fclose(f); }
        }
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_MAPBENCH")) { void map_bench(void); map_bench(); plat_shutdown(); return 0; }
    if (getenv("THEDEEP_SNDONE")) {    /* tools/hangok.sh: one tune ("t k"), effect ("f k sec") or engine ("e 1|0 sec") into THEDEEP_WAV */
        char c = 0; int k = 0, sec = 4, f, n;
        sscanf(getenv("THEDEEP_SNDONE"), " %c %d %d", &c, &k, &sec);
        cls(0); palette_init();
        music_on = 1; mus_game = 1;
        if (c == 't' || c == 'g') {     /* g: in-mission tune k (0..5) */
            if (c == 'g') { music_game_pick(k); n = music_len(music_game_idx(k)) + 150; }
            else { music_play(k); n = music_len(k) + 150; }
            for (f = 0; f < n; f++) frame_present();
            music_stop();
            for (f = 0; f < 100; f++) frame_present();
        } else if (c == 'f') {
            snd_play(k, PAN_C);
            for (f = 0; f < sec * 50; f++) frame_present();
        } else if (c == 'e') {
            title_mode = 0; engine = k; sub_spd = k ? 0x900 : 0x500;
            for (f = 0; f < sec * 50; f++) { engine_sound(); frame_present(); }
        }
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_SNDTEST")) {   /* sound demo: the tunes, then every effect */
        int k, f, n = atoi(getenv("THEDEEP_SNDTEST"));
        cls(0); palette_init();
        for (k = 0; k < TUNE_N; k++) {
            music_play(k);
            for (f = 0; f < n * 50; f++) frame_present();
        }
        music_stop();
        for (k = 0; k < FX_N; k++) { snd_play(k, k % 3); for (f = 0; f < 150; f++) frame_present(); }
        title_mode = 0; engine = 1; sub_spd = 0x900;
        for (f = 0; f < 200; f++) { engine_sound(); frame_present(); }
        engine = 0; sub_spd = 0x500;
        for (f = 0; f < 200; f++) { engine_sound(); frame_present(); }
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_PLAY")) {   /* test: straight into a patrol */
        int fl = atoi(getenv("THEDEEP_PLAY"));
        new_game(); title_mode = 0; page_close();
        if (fl > 1) { game_mode = GM_FREE; random_mission(); mis_rec[MR_FLAGS] = fl; mis_rec[MR_CWAIT] = 1; apply_mission(); }
        in_reset = 1; game_loop();
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_SPEC")) {       /* test: special operation n (1..6) from its briefing (EP 303) */
        if (getenv("THEDEEP_LANG")) lang = atoi(getenv("THEDEEP_LANG"));
        game_mode = GM_RAND; spec_op = atoi(getenv("THEDEEP_SPEC"));
        mission_start();
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_MISSION")) {    /* test: career mission n from its briefing */
        if (getenv("THEDEEP_LANG")) lang = atoi(getenv("THEDEEP_LANG"));
        game_mode = GM_CAREER; mis_no = atoi(getenv("THEDEEP_MISSION"));
        mission_start();
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_UNIFORM")) { void uniform_test(const char *); uniform_test(getenv("THEDEEP_UNIFORM")); plat_shutdown(); return 0; }
    if (getenv("THEDEEP_WXSIM")) { void wx_sim(int); wx_sim(atoi(getenv("THEDEEP_WXSIM"))); plat_shutdown(); return 0; }
    if (getenv("THEDEEP_JOLLY")) {  /* test: "merchants warships planes specials bonus" */
        int v[5] = {0, 0, 0, 0, 0};
        int tf = 0, th = 0;
        sscanf(getenv("THEDEEP_JOLLY"), "%d %d %d %d %d %d %d", v, v + 1, v + 2, v + 3, v + 4, &tf, &th);
        car_tf = tf; car_th = th;
        car_jr.merch = v[0]; car_jr.war = v[1]; car_jr.air = v[2]; car_jr.spec = v[3]; car_jr.bonus = v[4];
        strcpy(car_cap, "J. ASHDOWN");
        jolly_page(); plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_LOG")) {    /* test: a patrol log with five patrols, then the hall of fame */
        int i;
        strcpy(car_cap, "KOVÁCS P."); car_id = 77; mis_no = 5; car_rank = 1; car_tons = 0; car_ships = 0;
        for (i = 0; i < 5; i++) {
            u8 *e = car_log + i * 4; int t = 40 + i * 37;
            e[0] = t & 255; e[1] = t >> 8; e[2] = (1 + i % 3) | ((i == 3) << 5); e[3] = 1 + (i == 2);
            car_tons += t; car_ships += 1 + i % 3;
        }
        car_log[5 * 4 + 3] = 1;
        career_save(); hof_update();
        log_view(); plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_TFSIM")) { void tf_sim(const char *); tf_sim(getenv("THEDEEP_TFSIM")); plat_shutdown(); return 0; }
    if (getenv("THEDEEP_END")) { void end_test(int); game_mode = GM_CAREER; end_test(atoi(getenv("THEDEEP_END"))); plat_shutdown(); return 0; }
    if (getenv("THEDEEP_PAGE")) {   /* test: the keys page (k) or the echo page with a sample trace (e) */
        void keys_menu(void), echo_show(void);
        if (getenv("THEDEEP_LANG")) lang = atoi(getenv("THEDEEP_LANG"));
        if (*getenv("THEDEEP_PAGE") == 'k') keys_menu();
        else {
            int i;
            echo_on = 1; floor_d = 182; sub_depth = 38 << 8;
            for (i = 0; i < 100; i++) {
                echo_buf[i * 2] = 120 + (int)(60 * sin(i * 0.07)) + (i & 3);
                echo_buf[i * 2 + 1] = i < 30 ? 10 + i * 2 : i < 70 ? 70 - (i - 30) / 2 : 50 - (i - 70);
            }
            echo_n = 100; echo_pos = 100;
            echo_show();
        }
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_CINE")) {   /* test: history scene n */
        if (getenv("THEDEEP_LANG")) lang = atoi(getenv("THEDEEP_LANG"));
        cine_play(atoi(getenv("THEDEEP_CINE")));
        plat_shutdown(); return 0;
    }
    if (getenv("THEDEEP_BRIEF")) {  /* test: the briefing officer for mission n */
        if (getenv("THEDEEP_LANG")) lang = atoi(getenv("THEDEEP_LANG"));
        brief_officer(atoi(getenv("THEDEEP_BRIEF")));
        plat_shutdown(); return 0;
    }
    opening_screen();
    for (;;) {
        int r;
        title_screen();
        page_close();
        r = main_menu();
        if (r == 0) break;
        if (r == 1) mission_start();
        else mission_resume();
    }
    plat_shutdown();
    printf("THE DEEP x86 - %s\n", plat_info);
    return 0;
}
