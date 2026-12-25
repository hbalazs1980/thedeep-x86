/* THE DEEP x86 - opening screen, title menus (menu.asm, fpmenu.asm, dcinit.asm) */
#include <string.h>
#include "game.h"
#include "plat.h"
#include "gen/pics.h"

enum { MS_CTRL = -1, MS_MUS = -2, MS_DIFF = -3, MS_SKY = -4, MS_AIM = -5, MS_MAP = -6, MS_SON = -7, MS_GMUS = -8, MS_CIN = -9, MS_TF = -10,
       MS_RAW = -100 };      /* MS_RAW - k: menu_raw[k] (built strings) */
char menu_raw[10][48];
static const int *mn_def;
static int mn_n, mn_title, mn_sel;
static unsigned mn_off;       /* items shown dimmed that cannot be chosen (bit per item; set for one menu_run) */
static u8 pic_cur = 0xFF;

/* inc tables hold offsets into their own blob */
const char *inc_str(const u8 *blob, const u8 *tab, int i) { return (const char *)blob + W16(tab, 2 * i); }

/* ---------------------------------------------------------------- pictures */
/* the RLE pictures live in THEDEEP.PIC (tools/mkpics.py); the one shown last stays in memory */
const uint8_t *pic_rle_get(int id)
{
    static u8 *buf;
    static int cur = -1, cap;
    FILE *f;
    u32 tab[2];
    char hd[6];
    if (id == cur && buf) return buf;
    f = fopen("THEDEEP.PIC", "rb");
    if (!f) f = fopen("../data/THEDEEP.PIC", "rb");
    if (!f) return NULL;
    if (fread(hd, 1, 6, f) == 6 && !memcmp(hd, "TDPIC1", 6) && !fseek(f, 8 + 8 * id, SEEK_SET) && fread(tab, 4, 2, f) == 2) {
        if ((int)tab[1] > cap) { free(buf); buf = malloc(tab[1]); cap = buf ? (int)tab[1] : 0; }
        if (buf && !fseek(f, tab[0], SEEK_SET) && fread(buf, 1, tab[1], f) == tab[1]) cur = id;
        else cur = -1;
    }
    fclose(f);
    return cur == id ? buf : NULL;
}
void pic_show(int id, int y0)
{
    const u8 *r = pic_rle_get(id);
    u8 *p = fb + y0 * SCR_W, *e = p + PIC_W * PIC_H;
    int i;
    if (!r) { memset(p, 0, PIC_W * PIC_H); r = (const u8 *)"\0\0"; e = p; }
    while (p < e) { memset(p, r[1], r[0]); p += r[0]; r += 2; }
    for (i = 0; i < PIC_NCOL; i++) pal_set(PIC_BASE + i, pic_pal[id][i * 3], pic_pal[id][i * 3 + 1], pic_pal[id][i * 3 + 2]);
    gfx_dirty(y0, y0 + PIC_H);
    pic_cur = id;
}
/* rows r0..r1-1 of a picture again (no palette change) */
void pic_show_rows(int id, int y0, int r0, int r1)
{
    const u8 *r = pic_rle_get(id);
    int pos = 0, a = r0 * PIC_W, b = r1 * PIC_W;
    if (!r) return;
    while (pos < b) {
        int n = r[0], s = pos > a ? pos : a, e = pos + n < b ? pos + n : b;
        if (e > s) memset(fb + y0 * SCR_W + s, r[1], e - s);
        pos += n;
        r += 2;
    }
    gfx_dirty(y0 + r0, y0 + r1);
}
/* picture pages: palette 0..31 for text, black page */
void page_open(void)
{
    cls(C_BLACK);
    palette_init();
    pic_cur = 0xFF;
}
void page_close(void)
{
    cls(C_BLACK);
    palette_init();
    pal_idx = view_mode = uw_level = 0xFF;
    need_pal = 1;
    force_full = 2;
    panel_init();
}

/* ---------------------------------------------------------------- opening screen */
void opening_screen(void)
{
    int i;
    static const short ys[4] = {0, 404, 424, 456};
    static const u8 cols[4] = {C_YELLOW, C_CREAM, C_CREAM, C_YELLOW};
    page_open();
    pic_show(PIC_SPLASH, 16);
    for (i = 0; i < 4; i++) {
        const char *s = inc_str(inc_splash, L_spl_tab, i * 2 + lang);
        if (i == 0) logo_draw(320, 322);
        else text_c(ys[i], s, cols[i], 2);
    }
#ifdef BUILD_ID
    text_sh(632 - text_w(BUILD_ID, 1), 22, BUILD_ID, C_CREAM, C_BLACK, 1);    /* in the picture, top right */
#endif
    music_title();
    for (;;) {
        frame_present();
        kbd_edges();
        if (kpress[SC_SPACE] || kpress[SC_ENTER]) break;
        if (kpress[SC_ESC]) break;
    }
    rnd_seed(plat_ms());
}

/* ---------------------------------------------------------------- menus */
static const char *item_str(int it, char *buf)
{
    static const u8 *const tg_var[7] = {&sky_on, &aid_aim, &aid_map, &son_on, &mus_game, &cin_on, &tf_on};
    static const int tg_lbl[7] = {S_y_sky, S_y_aim, S_y_map, S_y_son, S_y_gmus, S_y_cin, S_y_tf};
    if (it >= 0) return SI(it);
    if (it <= MS_RAW) return menu_raw[MS_RAW - it];
    switch (it) {
    case MS_DIFF: return SI(S_s_diff0 + difficulty);
    case MS_CTRL: return SI(S_s_ctrl0 + ctrl_mode);
    case MS_MUS: return music_on ? S(s_mus1) : S(s_mus0);
    default: {
        int k = MS_SKY - it;
        strcpy(buf, SI(tg_lbl[k]));
        strcat(buf, *tg_var[k] ? S(y_on) : S(y_off));
        return buf;
    }
    }
}
static int box_y(int n) { return n > 7 ? PANEL_Y - 100 : PANEL_Y; }
static int item_y(int c, int n)
{
    int h = MSG_Y - box_y(n) - 56, sp = h / n;
    if (sp > 28) sp = 28;
    return box_y(n) + 30 + c * sp + (h - sp * n) / 2;
}
static u8 menu_on;
void menu_draw(void)
{
    int c, y0 = box_y(mn_n), h = MSG_Y - y0, y;
    char buf[64];
    pal_ramp(C_CHART, 8, 3, 6, 16, 24, 36, 70);   /* menu navy (the chart colours are not on screen here) */
    for (y = y0; y < y0 + h; y++)            /* deep navy, darker towards the bottom */
        hline(0, 639, y, C_CHART + 7 - (y - y0) * 7 / h);
    hline(0, 639, y0, C_BRASS + 6);
    hline(0, 639, y0 + 1, C_BRASS + 3);
    hline(0, 639, y0 + 2, C_BRASS);
    text_c(y0 + 8, SI(mn_title), C_BRASS + 7, 2);
    { int tw = text_w(SI(mn_title), 2) / 2 + 12; if (tw < 160) tw = 160; hline(320 - tw, 319 + tw, y0 + 27, C_BRASS + 3); }
    for (c = 0; c < mn_n; c++) {
        const char *s = item_str(mn_def[c], buf);
        int yy = item_y(c, mn_n), w = text_w(s, 2);
        if (c == mn_sel) {
            int x0 = 320 - w / 2 - 28, x1 = 320 + w / 2 + 28, k;
            for (k = 0; k < 20; k++) hline(x0, x1, yy - 2 + k, C_BRASS + (k < 10 ? 2 + k / 3 : 7 - (k - 10) / 3));
            text(x0 + 6, yy, "\x69", C_BLACK, 2);
            text(x1 - 22, yy, "\x68", C_BLACK, 2);
            text_c(yy, s, C_BLACK, 2);
        } else text_c(yy, s, mn_off >> c & 1 ? C_DGREY : C_LGREY, 2);
    }
    text_c(MSG_Y - 14, S(s_mhint), C_BRASS + 4, 1);
}
/* one frame of the title demo behind the menu */
void title_frame(void)
{
    kmap_on = 0;
    peri_rel += 40;
    if ((frame_cnt & 3) == 0) ships_tick();
    rectfill(0, STAT_Y, 640, STAT_H, C_BLACK);
    render_view();
    if (menu_on && mn_n > 7) menu_draw();
    msg_draw();
    frame_present();
    kbd_edges();
}
/* -> choice, -1 = ESC */
int menu_run(const int *def, int n, int title, int sel)
{
    unsigned off = mn_off;
    mn_def = def; mn_n = n; mn_title = title; mn_sel = sel;
    mn_off = 0;
    if (off >> sel & 1) while (off >> mn_sel & 1) mn_sel = (mn_sel + 1) % n;
    mn_off = off;
    menu_on = 1;
    if (n <= 7) { rectfill(0, PANEL_Y - 100, 640, 100, C_BLACK); force_full = 2; }
    menu_draw();
    for (;;) {
        title_frame();
        if (KHS(SC_UP)) { do mn_sel = mn_sel ? mn_sel - 1 : n - 1; while (mn_off >> mn_sel & 1); beep(); menu_draw(); }
        else if (KHS(SC_DOWN)) { do mn_sel = mn_sel + 1 < n ? mn_sel + 1 : 0; while (mn_off >> mn_sel & 1); beep(); menu_draw(); }
        else if (KHS(SC_ESC)) { menu_on = 0; mn_off = 0; return -1; }
        else if (KHS(SC_ENTER) || KHS(SC_SPACE)) { beep(); menu_on = 0; mn_off = 0; return mn_sel; }
    }
}
void menu_redraw(void) { menu_draw(); }

/* ---------------------------------------------------------------- free patrol setup */
static u8 fp_cfg[8];
static int fp_menu(void)
{
    static int def[10];
    int i, n = L_fp_n[0] ? 8 : 8, sel = 0, c;
    for (;;) {
        for (i = 0; i < n; i++) {
            const char *lab = inc_str(inc_fpm, L_fp_lt, i * 2 + lang);
            const u8 *vt = inc_fpm + W16(L_fp_vt, 2 * i);
            const char *val = (const char *)inc_fpm + W16(vt, 2 * (fp_cfg[i] * 2 + lang));
            snprintf(menu_raw[i], sizeof menu_raw[i], "%s%s", lab, val);
            def[i] = MS_RAW - i;
        }
        strcpy(menu_raw[8], inc_str(inc_fpm, L_fp_st, lang));
        def[8] = MS_RAW - 8;
        def[9] = S_s_mback;
        c = menu_run(def, 10, S_s_mfree, sel);
        if (c == 8) break;
        if (c < 0 || c > 8) return -1;
        fp_cfg[c] = (fp_cfg[c] + 1) % L_fp_n[c];
        sel = c;
    }
    /* INDULÁS: mis_rec = free_rec + the choices */
    {
        static const u8 free_rec[16] = {MT_TONS, 0, 0, 0, 0, 0, 5, 0, 35, 219, 32, 1, 0xFF, 0, 8, 0};
        static const u8 hours[4] = {5, 10, 18, 23};
        static const u8 flags[6] = {0, 2, 4, 6, MF_FORCEK, MF_SUBS | MF_FORCEK};
        u8 f;
        memcpy(mis_rec, free_rec, 16);
        mis_rec[MR_HOUR] = hours[fp_cfg[1] < 4 ? fp_cfg[1] : rnd() & 3];
        mis_rec[MR_CFG] = (fp_cfg[0] << 3) | fp_cfg[2] | ((fp_cfg[3] << 6) & 0xC0);
        f = flags[fp_cfg[4]];
        if (fp_cfg[7] == 1) f |= F_ESUB;
        if (fp_cfg[7] == 2) f |= F_ESUB | F_ESUB2;
        mis_rec[MR_FLAGS] = f;
    }
    return 0;
}
int fp_air(int k) { return fp_cfg[5 + k]; }   /* scouts (0) / bombers (1) per hour setting */

/* ---------------------------------------------------------------- main menu */
static void set_menu(void)
{
    /* three pages; ELŐZŐ / KÖVETKEZŐ OLDAL switch between them */
    static const int p1[6] = {MS_DIFF, S_s_mlang, MS_CTRL, S_s_mkeys, S_s_mnext, S_s_mback};
    static const int p2[8] = {MS_MUS, MS_GMUS, MS_SKY, MS_SON, MS_CIN, S_s_mprev, S_s_mnext, S_s_mback};
    static const int p3[5] = {MS_AIM, MS_MAP, MS_TF, S_s_mprev, S_s_mback};
    static const int *const pd[3] = {p1, p2, p3};
    static const int pn[3] = {6, 8, 5}, pt[3] = {S_s_set1, S_s_set2, S_s_set3};
    int pg = 0, c = 0, it;
    for (;;) {
        c = menu_run(pd[pg], pn[pg], pt[pg], c);
        if (c < 0) return;
        it = pd[pg][c];
        switch (it) {
        case S_s_mback: return;
        case S_s_mnext: pg++; c = 0; continue;
        case S_s_mprev: pg--; c = 0; continue;
        case MS_DIFF: difficulty = (difficulty + 1) % 3; break;
        case S_s_mlang: lang ^= 1; break;
        case MS_CTRL: ctrl_mode = !ctrl_mode; break;
        case S_s_mkeys: keys_menu(); title_screen(); page_close(); continue;
        case MS_MUS: music_on ^= 1; if (music_on) music_title(); else music_stop(); break;
        case MS_GMUS: mus_game ^= 1; break;
        case MS_SKY: sky_on ^= 1; break;
        case MS_SON: son_on ^= 1; break;
        case MS_CIN: cin_on ^= 1; break;
        case MS_AIM: aid_aim ^= 1; break;
        case MS_MAP: aid_map ^= 1; break;
        case MS_TF: tf_on ^= 1; break;
        }
        settings_save();
    }
}

/* JÁTÉKÁLLÁS / KARRIER: -> 2 a game was loaded, 0 back */
static int save_menu(void)
{
    static const int sm[3] = {S_s_mload, S_s_mgsav, S_s_mback};
    int c = 0, g;
    for (;;) {
        c = menu_run(sm, 3, S_s_msav, c);
        switch (c) {
        case 0:   /* a mission save goes on in the mission, a menu save stays here */
            g = menu_load_slot();
            if (g == 2) return 2;
            title_screen(); page_close();
            if (g == 1) { post_msg(S(s_cldd), 2); return 0; }
            if (g < 0) post_msg(S(m_loaderr), 2);
            break;
        case 1:   /* in the menu there is no mission: the save holds the career */
            g = career_save_slot();
            if (g < 0) break;      /* no active career: the message, no slot page */
            title_screen(); page_close();
            if (g) post_msg(S(s_csaved), 2);
            break;
        default: return 0;
        }
    }
}

/* KÜLÖNLEGES BEVETÉSEK / SPECIAL OPERATIONS (EP 303): the six; a done one stays on the list, dimmed, and
   cannot be chosen any more (his wish 2026-12-25) -> 1 one chosen */
static int spec_menu(void)
{
    static int last;      /* the last one chosen: the cursor starts there while it is open, else on the next open one */
    int def[7], i, c;
    for (i = 0; i < 6; i++) {
        snprintf(menu_raw[i], sizeof menu_raw[i], "%d. %s%s%s", i + 1, sp_brief_n(i), car_sp >> i & 1 ? " - " : "", car_sp >> i & 1 ? S(sp_done) : "");
        def[i] = MS_RAW - i;
    }
    def[6] = S_s_mback;
    if ((car_sp & 63) == 63) post_msg(S(sp_all), 1);
    else {
        static char m[96];
        snprintf(m, sizeof m, "%s %s", S(so_1), S(so_2));
        post_msg(m, 1);
    }
    mn_off = car_sp & 63;
    c = menu_run(def, 7, S_sp_menu, last);       /* all six done: only VISSZA */
    if (c < 0 || c == 6) return 0;
    last = c;
    spec_op = c + 1;
    sp_car = car_id;
    return 1;
}

/* KARRIER FOLYTATÁSA / CONTINUE CAREER (his wish 2026-12-25): the next career mission, the special
   operations (only here: they need a running career), back to the main menu -> GM_* or -1 */
static int cont_menu(void)
{
    static const int cm[3] = {S_s_mcnext, S_sp_menu, S_s_mback};
    int c = 0;
    spec_op = 0;
    if (career_load() && mis_no >= NMIS) return GM_CAREER;     /* a finished career: no submenu (as the EP) */
    for (;;) {
        spec_op = 0;
        c = menu_run(cm, 3, S_s_mccont, c);
        if (c < 0 || c == 2) return -1;
        if (c == 0) return career_load() ? GM_CAREER : -1;
        if (career_load() && spec_menu()) return GM_RAND;
    }
}

/* -> GM_* game mode chosen (mis_rec ready), or -1 back */
static int mode_menu(void)
{
    static const int md0[5] = {S_s_mtut, S_s_mfree, S_s_mrand, S_s_mcar, S_s_mback};
    static const int cf[2] = {S_s_cyes, S_s_mback};
    int sel = 0, c;
    for (;;) {
        spec_op = 0;
        sel = menu_run(md0, 5, S_s_mmode, sel);
        if (sel < 0) return -1;
        c = sel;        /* 0 training, 1 free, 2 random, 3 career, 4 back */
        if (c >= 4) return -1;
        if (c == 0) { if (train_menu() >= 0) return GM_TUT; continue; }
        if (c == 1) { if (fp_menu() == 0) return GM_FREE; continue; }
        if (c == 2) return GM_RAND;
        /* KARRIER: a new career; one already running is only replaced after a yes (like the EP);
           continuing it is the main menu's KARRIER FOLYTATÁSA */
        if (career_load()) {        /* warn: an unsaved career is lost (his wish, like the EP) */
            int r;
            r = menu_run(cf, 2, S_s_cwarn, 1);      /* the warning is the title (EP 234) */
            if (r != 0) continue;
        }
        if (career_new()) return GM_CAREER;
    }
}

/* the title loop: -> 1 start a mission (game_mode set), 2 a game was loaded, 0 exit */
/* ELŐREHALADÁS / PROGRESS (EP 238): the log with the hall of fame and the jacket */
/* TÖRTÉNELEM / HISTORY: the history scenes the career has reached, also with the switch off */
static void history_menu(void)
{
    int def[10], n = 0, k, c = 0;
    if (!career_load()) { post_msg(S(s_unoc), 3); return; }
    for (k = 0; k < 7; k++) if (mis_no >= 5 * k) def[n++] = S_c_n0 + k;
    if (mis_no >= NMIS) def[n++] = S_c_n7;
    def[n++] = S_s_mback;
    for (;;) {
        c = menu_run(def, n, S_o_cin, c);
        if (c < 0 || c == n - 1) return;
        cine_play(def[c] - S_c_n0);
        music_title();
        title_screen(); page_close();
    }
}

static void progress_menu(void)
{
    static const int pm[5] = {S_s_mlog, S_s_muni, S_jr_menu, S_o_cin, S_s_mback};
    int c = 0;
    for (;;) {
        c = menu_run(pm, 5, S_s_mprog, c);
        if (c < 0 || c == 4) return;
        if (c == 0) { log_view(); title_screen(); page_close(); }
        else if (c == 3) history_menu();
        else if (c == 2) {    /* MY JOLLY ROGER (his wish 2026-12-24) */
            if (!career_load() || !car_cap[0]) { post_msg(S(s_unoc), 3); continue; }
            jolly_page();
            title_screen(); page_close();
        }
        else {      /* the jacket of the saved career, with the march */
            if (!career_load() || !car_cap[0]) { post_msg(S(s_unoc), 3); continue; }
            music_play(TUNE_VICTORY);
            uniform_view();
            music_title();
            title_screen(); page_close();
        }
    }
}

int main_menu(void)
{
    int mm[7], n, c = 0, g, i, id = -1, car;
    engine_vol = 0;
    if (tr_back) {   /* after a lesson: straight back to KIKÉPZÉS */
        tr_back = 0;
        if (train_menu() >= 0) { game_mode = GM_TUT; return 1; }
    }
    for (;;) {
        /* with a career: KARRIER FOLYTATÁSA on top and ELŐREHALADÁS (EP 238) */
        car = career_load();
        n = 0;
        if (car) mm[n++] = S_s_mccont;
        mm[n++] = S_s_mnew;
        mm[n++] = S_s_msav;
        if (car) mm[n++] = S_s_mprog;
        mm[n++] = S_y_mset;
        mm[n++] = S_s_mexit;
        c = 0;
        for (i = 0; i < n; i++) if (mm[i] == id) c = i;
        if (id == -2) c = 0;                       /* back from row 0: CONTINUE CAREER (or NEW GAME) */
        c = menu_run(mm, n, S_s_mmain, c);
        id = c < 0 ? -2 : mm[c];
        switch (id) {
        case -2: break;
        case S_s_mccont:
            g = cont_menu();
            if (g >= 0) { game_mode = g; return 1; }
            break;
        case S_s_mnew:
            g = mode_menu();
            if (g >= 0) { game_mode = g; return 1; }
            id = -2;
            break;
        case S_s_msav:
            if (save_menu() == 2) return 2;
            break;
        case S_s_mprog: progress_menu(); break;
        case S_y_mset: set_menu(); break;
        case S_s_mexit: return 0;
        }
    }
}
