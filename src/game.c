/* THE DEEP x86 - main, title, game loop (game.asm) */
#include <string.h>
#include "game.h"
#include "plat.h"

void gs_clear(void);
void palette_init(void);
void alarm_tick(void);
static const u8 ts_ticks[5] = {1, 4, 8, 16, 32};
static u16 last_frame, last_rend;
static u8 in_reset = 1;
static u32 t0;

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
    last_frame = frame_cnt;
    clock_tod();
}
void new_game(void)
{
    new_game_state();
    memset(ships, 0, sizeof ships);
    sea_state = fog = 0;    /* wx_init: weather from the setup / random */
    panel_init();
    status_bar();
    post_msg(S(m_start), 1);
}
/* am_entry: apply mis_rec to a fresh game state */
static void apply_mission(void)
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
        text_sh(320 - text_len(S(s_over1)) * 8, VIEW_Y + 60, S(s_over1), C_RED, C_BLACK, 2);
        return;
    }
    text_sh(320 - text_len(S(s_name)) * 16, VIEW_Y + 34, S(s_name), C_RED, C_BLACK, 4);
    text_sh(320 - text_len(S(s_title_sub)) * 8, VIEW_Y + 76, S(s_title_sub), C_CREAM, C_BLACK, 2);
    text_sh(320 - 12 * 8, VIEW_Y + 192, "PC 486 \x6D VGA", C_YELLOW, C_BLACK, 2);
}

static void title_panel(void)
{
    static const struct { u8 row, col; int s; } tl[] = {
        {0, 2, S_s_help7}, {2, 1, S_s_help1}, {3, 1, S_s_help2}, {4, 1, S_s_help3}, {5, 1, S_s_help4},
        {6, 1, S_s_help5}, {7, 1, S_s_help6}, {8, 1, S_s_help9}, {9, 2, S_s_help8}, {10, 1, S_s_lang},
        {12, 3, S_s_title_start}};
    static const u8 cols[4] = {C_BLACK, C_CREAM, C_YELLOW, C_ORANGE};
    unsigned i;
    rectfill(0, PANEL_Y, 640, PANEL_H, C_PANEL + 1);
    rect(2, PANEL_Y + 2, 636, PANEL_H - 4, C_BRASS + 4);
    for (i = 0; i < sizeof tl / sizeof tl[0]; i++)
        text_c(PANEL_Y + 8 + tl[i].row * 16, SI(tl[i].s), cols[tl[i].col], 2);
    text(640 - 8 * 22, PANEL_Y + PANEL_H - 10, "BUILD X86 PROTOTYPE", C_DGREY, 1);
}

/* the title demo runs the world (ships sail) until a key */
static int title_run(void)
{
    title_screen();
    cls(C_BLACK);
    palette_init();
    title_panel();
    for (;;) {
        kbd_edges();
        if (kpress[SC_L]) { lang ^= 1; title_panel(); }
        if (kpress[SC_ESC]) return 0;
        if (kpress[SC_SPACE] || kpress[SC_ENTER]) return 1;
        if ((frame_cnt & 15) == 0) ships_tick();
        status_bar();
        render_view();
        msg_draw();
        frame_present();
    }
}

/* ---------------------------------------------------------------- game loop */
static void draw_frame(void)
{
    status_bar();
    render_view();
    panel_draw();
    msg_draw();
}

int game_loop(void)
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
        if (time_scale < 3 || (u16)(frame_cnt - last_rend) >= 25) {
            last_rend = frame_cnt;
            draw_frame();
        } else engine_sound();
        if (damage >= 100) game_over = 1;
        if (game_over) { mis_result = 3; return 3; }
        alarm_tick();
        mission_tick();
        if (mis_result) return mis_result;
        frame_present();
    }
}

static const u8 free_rec[16] = {MT_TONS, 0, 0, 0, 0, 0, 5, 0, 35, 219, 32, 1, 0xFF, 0, 8, 0};

static void free_patrol(void)
{
    game_mode = GM_FREE;
    memcpy(mis_rec, free_rec, 16);
    if (getenv("THEDEEP_HOUR")) mis_rec[MR_HOUR] = atoi(getenv("THEDEEP_HOUR"));
    title_mode = 0;
    new_game();
    apply_mission();
    cls(C_BLACK);
    palette_init();
    need_pal = 1;
    force_full = 2;
    game_loop();
}

int main(void)
{
    if (plat_init()) return 1;
    t0 = plat_ms();
    if (getenv("THEDEEP_AUTO")) auto_n = atoi(getenv("THEDEEP_AUTO"));
    key_load();
    snd_init();
    for (;;) {
        if (!title_run()) break;
        free_patrol();
    }
    plat_shutdown();
    printf("THE DEEP x86 - %s\n", plat_info);
    return 0;
}
