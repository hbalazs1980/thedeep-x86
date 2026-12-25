/* THE DEEP x86 - mission flow (mission.asm, brfl.asm, endp.asm): records,
   briefing officer + operation orders, weather, the hospital ship, the end of
   a patrol (debriefing / failed / lost / court martial pages), retry. */
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "plat.h"
#include "gen/bins.h"
#include "gen/pics.h"

#define BR_FREE  NMIS
#define BR_RAND  (NMIS + 1)
#define BR_LES   (NMIS + 2)

static u8 retry_f;

/* PC-only texts (HU, EN) */
static const char *const t_hq[2] = {"10. TENGERALATTJÁRÓ-FLOTTILLA, MÁLTA", "10TH SUBMARINE FLOTILLA, MALTA"};
static const char *const t_ord[2] = {"HADMŰVELETI PARANCS", "OPERATION ORDERS"};
static const char *const t_sec[2] = {"TITKOS", "SECRET"};
static const char *const t_to[2] = {"CÍMZETT: HMS UNDERTOW PARANCSNOKA", "TO: COMMANDING OFFICER, HMS UNDERTOW"};
static const char *const t_wx[2] = {"IDŐJÁRÁS:", "WEATHER:"};
static const char *const t_wxs[2][5] = {
    {"NYUGODT TENGER", "ENYHE HULLÁMZÁS", "ERŐS HULLÁMZÁS", "VIHAR", "VIHAR"},
    {"CALM SEA", "SLIGHT SEA", "ROUGH SEA", "GALE", "GALE"}};
static const char *const t_fogs[2][4] = {{"", ", KÖD", ", BORULT ÉG", ", ESŐ"}, {"", ", FOG", ", OVERCAST", ", RAIN"}};
static const char *const t_torp[2] = {"TORPEDÓK A FEDÉLZETEN:", "TORPEDOES ABOARD:"};
static const char *const t_sign[2] = {"S. R. HAWKINS, SORHAJÓKAPITÁNY", "CAPTAIN S. R. HAWKINS, R.N."};

/* ---------------------------------------------------------------- records */
static void load_rec(int n) { memcpy(mis_rec, bin_missions + n * 16, 16); }

/* weather at the start (brfl wx_w) */
static void weather(void)
{
    static const u8 cfg[5][2] = {{0, 0}, {0, 1}, {1, 2}, {1, 3}, {3, 3}};
    int r, c;
    sea_state = fog = 0;
    if (game_mode == GM_TUT || spec_op) return;               /* special operations: clear weather (EP 303) */
    if (game_mode == GM_CAREER && mis_no == 0) return;        /* the first live patrol is always calm */
    c = (mis_rec[MR_CFG] >> 3) & 7;
    if (game_mode == GM_FREE && c >= 1 && c <= 5) { sea_state = cfg[c - 1][0]; fog = cfg[c - 1][1]; return; }
    r = rnd() & 255;
    sea_state = r < 100 ? 0 : r < 180 ? 1 : r < 230 ? 2 : 3;
    r = rnd() & 255;
    if (r < 50) fog = 3;
    else if (r < 90) fog = 2;
    else if (sea_state < 2 && (rnd() & 255) < 26) fog = 1;
}

/* sometimes a hospital ship crosses the area (brfl hi_entry) */
static void hosp_ship(void)
{
    u8 *ix = ships[HOSP_SLOT];
    int c = 128, r;
    if (game_mode == GM_TUT || spec_op) return;
    if (game_mode == GM_CAREER) { if (mis_no < 3) return; c = 100; }
    if (game_mode == GM_FREE && (mis_rec[MR_CFG] & 0x80)) return;
    if (!(game_mode == GM_FREE && (mis_rec[MR_CFG] & 0x40)) && (rnd() & 255) >= c) return;
    if (ix[SH_TYPE]) return;
    memset(ix, 0, SH_SIZE);
    ix[SH_TYPE] = T_HOSP;
    ix[SH_STATE] = ST_CRUISE;
    ix[SH_HP] = 2;
    ix[SH_TONS] = 0;
    W16(ix, SH_SPD) = 12 << 8;
    W16(ix, 6) = 24000 + (rnd() & 255) * 64;
    r = rnd();
    if (r & 1) { W16(ix, 3) = 1200; ix[SH_HEAD] = 64; }
    else { W16(ix, 3) = 62800; ix[SH_HEAD] = 192; }
    ix[SH_PING] = rnd() & 31;
}

/* ---------------------------------------------------------------- orders page */
static int ord_y;
static void paper_line(const char *lab, const char *val, int vc)
{
    int x = 64;
    if (lab && *lab) { text(x, ord_y, lab, C_INK, 2); x += text_w(lab, 2) + 10; }
    if (val && *val) text(x, ord_y, val, vc, 2);
    ord_y += 21;
}
static void desk_paper(void)
{
    int x, y;
    cls(C_BLACK);
    palette_init();
    pal_set(C_X3, 70, 42, 24);         /* desk */
    pal_set(C_X5, 52, 30, 18);
    for (y = 0; y < 480; y++) {
        int c = ((y * 7 + (y >> 3) * 13) % 23 < 9) ? C_X5 : C_X3;
        hline(0, 639, y, c);
    }
    rectfill(40, 14, 572, 458, C_BLACK);               /* shadow */
    rectfill(32, 8, 572, 458, C_PAPER);
    for (y = 8; y < 466; y++)                          /* a little grain */
        for (x = 32 + ((y * 37) & 15); x < 604; x += 17 + ((x * y) & 7)) fb[y * SCR_W + x] = C_PAPER2;
    rect(32, 8, 572, 458, C_PAPER2);
    gfx_all_dirty();
}
static void stamp(int x, int y, const char *s)
{
    int w = text_w(s, 2) + 16;
    rect(x, y, w, 26, C_RED);
    rect(x + 2, y + 2, w - 4, 22, C_RED);
    text(x + 8, y + 5, s, C_RED, 2);
}

/* -> 1 ESC (main menu) */
static int orders_page(void)
{
    char b[96], v[64];
    int t = mis_rec[MR_TYPE];
    const char *txt = spec_op ? sp_brief() : (const char *)brief_tab[lang][game_mode == GM_CAREER ? mis_no : game_mode == GM_RAND ? BR_RAND : BR_LES + tut_les];
    const char *title = txt, *date = txt + strlen(txt) + 1;
    desk_paper();
    text(64, 26, t_hq[lang], C_INK, 2);
    text(64, 48, t_ord[lang], C_DRED, 2);
    if (game_mode == GM_CAREER) {
        sprintf(b, "%d%s", mis_no + 1, S(s_misn));
        text(584 - text_w(b, 2), 48, b, C_INK, 2);
    }
    if (mc_line() && !spec_op) text(584 - text_w(mc_line(), 1), 54, mc_line(), C_INK, 1);   /* the mission code and the difficulty */
    hline(56, 584, 72, C_INK);
    ord_y = 82;
    text(64, ord_y, title, C_DRED, 2);
    if (text_w(title, 2) + text_w(date, 2) + 24 > 520) ord_y += 21;     /* a long title: the date below it */
    text(584 - text_w(date, 2), ord_y, date, C_INK, 2);
    ord_y += 26;
    paper_line(t_to[lang], "", C_INK);
    ord_y += 4;
    if (game_mode == GM_TUT) { paper_line(S(s_obj), "", C_INK); paper_line(les_goal(), "", C_DRED); goto done; }
    paper_line(S(s_obj), "", C_INK);
    /* objective (brfl ob_entry) */
    if (spec_op) {                      /* special operations (EP 303) */
        paper_line(sp_objective(), "", C_DRED);
    } else if (t == MT_TONS || t == MT_FLEET) {
        sprintf(v, "%d%s", mis_rec[MR_GOAL] * 1000, S(o_brt));
        paper_line(t == MT_FLEET ? S(o_fleet) : S(o_tons), v, C_DRED);
    } else if (t == MT_TANK || t == MT_DEST || t == MT_SUB) {
        sprintf(v, "%d", mis_rec[MR_GOAL]);
        paper_line(t == MT_TANK ? S(o_tank) : t == MT_DEST ? S(o_dest) : S(bo_sub), v, C_DRED);
    } else paper_line(t == MT_RECON ? S(o_recon) : t == MT_LAND ? S(o_land) : t == MT_RESC ? S(o_resc) : S(o_run), "", C_DRED);
    if (t == MT_RECON) paper_line("", S(o_rcnb), C_RED);    /* no attack before the report (EP 265) */
    if (mis_rec[MR_FLAGS] & 1) paper_line(S(o_ret), "", C_INK);
    if (mis_rec[MR_FLAGS] & (F_ESUB | F_ESUB2)) paper_line("", S(bo_esb), C_RED);
    if (bonus_idx() >= 0) paper_line(S(b_exp), "", C_INK);
    ord_y += 4;
    sprintf(v, "%d", mis_rec[MR_LIMIT]);
    paper_line(S(o_limit), v, C_DRED);
    sprintf(v, "%d", mis_rec[MR_NE]);
    paper_line(S(o_esc), v, C_DRED);
    sprintf(v, "%02d:00%s", mis_rec[MR_HOUR], (mis_rec[MR_HOUR] < 5 || mis_rec[MR_HOUR] >= 20) ? S(s_night) : "");
    paper_line(S(o_start), v, C_DRED);
    sprintf(v, "%d", mis_rec[MR_TORP]);
    paper_line(t_torp[lang], v, C_DRED);
    sprintf(v, "%s%s", t_wxs[lang][sea_state > 4 ? 4 : sea_state], t_fogs[lang][fog & 3]);
    paper_line(t_wx[lang], v, C_DRED);
    if (mis_rec[MR_FLAGS] & (MF_SUBS | MF_FORCEK)) {
        int n = (mis_rec[MR_FLAGS] & MF_SUBS) >> 1;
        v[0] = 0;
        if (n) sprintf(v, "%d%s", n, S(o_asubs));
        if (mis_rec[MR_FLAGS] & MF_FORCEK) { if (n) strcat(v, " + "); strcat(v, S(o_fk)); }
        ord_y += 4;
        paper_line(S(o_ally), v, C_DRED);
        paper_line(S(o_radio), "", C_INK);
        paper_line(S(o_radio2), "", C_INK);
    }
done:
    text(584 - text_w(t_sign[lang], 2), 414, t_sign[lang], C_INK, 2);
    hline(584 - text_w(t_sign[lang], 2), 584, 410, C_INK);
    stamp(60, 406, t_sec[lang]);
    text(320 - text_w(S(o_bsp), 2) / 2, 440, S(o_bsp), C_DRED, 2);
    gfx_all_dirty();
    return scr_wait();
}

/* the briefing: the officer, then the orders (none for a free patrol) -> 1 ESC */
static int briefing(void)
{
    int id = game_mode == GM_TUT ? BR_LES + tut_les : game_mode == GM_FREE ? BR_FREE : game_mode == GM_RAND ? BR_RAND : mis_no;
    if (id >= N_BRIEF) id = BR_FREE;
    if (spec_op) { if (brief_officer_t(sp_brief())) return 1; }
    else if (brief_officer(id)) return 1;
    if (game_mode == GM_FREE) return 0;
    return orders_page();
}

/* ---------------------------------------------------------------- end pages */
static void stat_lines2(int y, int ct)
{
    char v[24];
    int x = 120, st = ct ? 20 : 24;
    text(x, y, S(s_dships), C_WHITE, 2); sprintf(v, "%d", score_n); text(520 - text_w(v, 2), y, v, C_YELLOW, 2);
    y += st;
    text(x, y, S(s_dtons), C_WHITE, 2); sprintf(v, "%ld", (long)score_t * 100); text(520 - text_w(v, 2), y, v, C_YELLOW, 2);
    y += st;
    text(x, y, S(s_dtime), C_WHITE, 2); sprintf(v, "%d", mis_elapsed / 60); text(520 - text_w(v, 2), y, v, C_YELLOW, 2);
    y += st;
    text(x, y, S(o_dair), C_WHITE, 2); sprintf(v, "%d", air_k); text(520 - text_w(v, 2), y, v, C_YELLOW, 2);
    if (ct) { y += st; text(x, y, S(ct_deb), C_WHITE, 2); sprintf(v, "%d", ct); text(520 - text_w(v, 2), y, v, C_YELLOW, 2); }   /* EP 298 */
}

static void stat_lines(int y) { stat_lines2(y, 0); }

/* debriefing with the officer: the patrol counts */
static void debrief_page(void)
{
    page_open();
    pic_show(PIC_OFFICER, 0);
    {
        int y;
        pal_set(C_PAGEBG, 10, 14, 34);
        for (y = PIC_H; y < 480; y++) hline(0, 639, y, C_PAGEBG);
        hline(0, 639, PIC_H, C_BRASS + 2);
        rect(1, 1, 638, 478, C_BRASS + 4);
    }
    text_sh(320 - text_w(game_mode == GM_TUT ? S(s_tutok) : S(s_ok), 2) / 2, 312, game_mode == GM_TUT ? S(s_tutok) : S(s_ok), C_YELLOW, C_BLACK, 2);
    stat_lines2(bonus_idx() >= 0 || ct_count() ? 334 : 342, ct_count());   /* coast targets: one more line (EP 298) */
    if (bonus_idx() >= 0) {      /* the bonus task of a career mission */
        char t[96];
        const char *u = bn_st == 3 ? S(b_done) : S(b_dno);
        snprintf(t, sizeof t, "%s%s", S(b_hpg), SI(S_bt_0 + bonus_idx()));
        text_sh(320 - text_w(t, 2) / 2, 430, t, C_WHITE, C_BLACK, 2);
        text_sh(320 - text_w(u, 2) / 2, 450, u, bn_st == 3 ? C_YELLOW : C_LGREY, C_BLACK, 2);
    }
    if (mc_line()) text_sh(320 - text_w(mc_line(), 2) / 2, 444, mc_line(), C_CREAM, C_BLACK, 2);
    text_sh(622 - text_w(S(s_space), 2), 282, S(s_space), C_YELLOW, C_BLACK, 2);
    scr_wait();
}

/* failed (out of time), court martial (hospital ship), boat lost -> 0 retry, 1 menu */
static int fail_wait(int kind);
static int fail_page(int kind)
{
    if (kind == 3) {
        int y;
        music_play(TUNE_FUNERAL);
        page_open();
        pic_show(PIC_SUNK, 0);
        pal_set(C_PAGEBG, 10, 14, 34);
        for (y = PIC_H; y < 480; y++) hline(0, 639, y, C_PAGEBG);
        hline(0, 639, PIC_H, C_BRASS + 2);
        rect(1, 1, 638, 478, C_BRASS + 4);
        text_sh(320 - text_w(S(s_lost), 2) / 2, 330, S(s_lost), C_RED, C_BLACK, 2);
        text_sh(320 - text_w(S(s_fail), 2) / 2, 360, S(s_fail), C_WHITE, C_BLACK, 2);
        text_sh(320 - text_w(S(s_retry), 2) / 2, 440, S(s_retry), C_YELLOW, C_BLACK, 2);
        if (rp_n >= 2 || tq_any()) text_sh(320 - text_w(S(rp_fkey), 2) / 2, 410, S(rp_fkey), C_CREAM, C_BLACK, 2);
        return fail_wait(kind);
    }
    else {
        music_play(TUNE_SAD);
        scr_open(0);
        if (kind == 4) { scr_ctext(1, 3, S(s_hosp1)); scr_ctext(3, 1, S(s_hosp2)); scr_ctext(4, 1, S(s_hosp3)); }
        else { scr_ctext(2, 3, S(s_fail)); scr_ctext(4, 1, sp_failed() ? S(o_phf) : mis_rec[MR_TYPE] == MT_RECON && conv_alert && !mis_state ? S(o_rcnf) : S(s_tout)); }
        stat_lines(scr_row_y(6));
    }
    scr_ctext(23, 2, S(s_retry));
    if (rp_n >= 2 || tq_any()) scr_ctext(21, 1, S(rp_fkey));
    return fail_wait(kind);
}
/* the failed / lost page: SPACE again, ESC menu, R the patrol replay (then the page again) */
static int fail_wait(int kind)
{
    for (;;) {
        frame_present();
        kbd_edges();
        if (kpress[SC_ESC]) return 1;
        if (kpress[SC_SPACE] || kpress[SC_ENTER]) return 0;
        if (kpress[SC_R] && (rp_n >= 2 || tq_any())) { page_close(); replay_show(); tq_page(); return fail_page(kind); }
    }
}

/* ---------------------------------------------------------------- the flow */
static int mission_end(void);

/* the game, then its end; resume = a loaded game goes on where it was */
/* the history scene before career missions 1, 6, 11 ... 31 (not again for a retried mission) */
static int cin_last = -1;
void cine_reset(void) { cin_last = -1; }
static void mission_run(int resume)
{
    retry_f = 0;
    for (;;) {
        if (!resume) {
            if (game_mode == GM_CAREER) { load_rec(mis_no); sup_apply(); }   /* the supply balance (EP 299) */
            else if (game_mode == GM_TUT) load_rec(NMIS);
            if (game_mode != GM_RAND) mis_seed = 0;
            else if (spec_op) { mis_seed = 0; sp_rec_load(); }    /* a special operation (EP 303) */
            else {                          /* the mission code page first; a retry plays the same code again */
                if (!retry_f && !mcode_page()) return;
                rnd_state = mis_seed ? mis_seed : 0x5A3C;
                random_mission();
            }
            if (getenv("THEDEEP_HOUR")) mis_rec[MR_HOUR] = atoi(getenv("THEDEEP_HOUR"));
            new_game();
            bonus_reset();
            weather();
            hosp_ship();
            if (game_mode == GM_CAREER && cin_on && mis_no % 5 == 0 && mis_no < NMIS && mis_no != cin_last && !retry_f) {
                cin_last = mis_no;
                cine_play(mis_no / 5);
            }
            if (briefing()) { scr_close(); return; }      /* ESC: back to the main menu */
            title_mode = 0;
            page_close();
            apply_mission();
            sp_setup();                 /* special operations: harbour, guards, mines (EP 303) */
            wx_vis();
            sky_prepare();
            if (getenv("THEDEEP_BTEST")) {    /* test: the main task done: 1 bonus told, 2 bonus done, 3 home with it */
                int k = atoi(getenv("THEDEEP_BTEST"));
                mis_state = 1; bonus_start(); bonus_tick();
                if (k >= 2) { kills[T_DESTROYER]++; score_n++; bonus_tick(); }
                if (k >= 3) { score_t = 83; mis_elapsed = 9 * 60 + 40; mis_result = 1; }
            }
            if (getenv("THEDEEP_RLOG")) {     /* test: n radio messages in the log (H page paging) */
                int n = atoi(getenv("THEDEEP_RLOG")), i;
                char t[32];
                for (i = 0; i < n; i++) {
                    clk_hour = 6 + i / 6; clk_min = (i * 10) % 60;
                    switch (i % 5) {
                    case 0: sprintf(t, " %03d%c", 300 + i, CH_DEG); post_msg(S(m_convoy), 1); msg_append(t); break;
                    case 1: post_msg(S(s_radio), 1); msg_append("UPHOLDER"); msg_append(S(r_cont)); sprintf(t, " %03d%c %2d", 120 + i, CH_DEG, 4 + i % 9); msg_append(t); msg_append(S(s_km)); break;
                    case 2: sprintf(t, " %03d%c, %d KM", 280 + i, CH_DEG, 12 + i); post_msg(S(m_scout), 1); msg_append(t); break;
                    case 3: post_msg(S(s_radio), 1); msg_append("URGE"); msg_append(S(r_hit)); break;
                    default: post_msg(S(s_radio), 1); msg_append(S(r_sortie)); break;
                    }
                }
                clk_hour = 8; clk_min = 0;
            }
            if (getenv("THEDEEP_RCNTEST")) {  /* test (reconnaissance): 1 attacked early, 2 shadowing for a minute, 3 report sent */
                int k = atoi(getenv("THEDEEP_RCNTEST"));
                if (k == 2) mis_rcn = 1;
                if (k == 4) { mis_rcn = 1; post_msg(S(m_rcn1), 3); }
                if (k == 3) { mis_rcn = 15; mis_state = 1; }
            }
        } else { title_mode = 0; page_close(); panel_init(); sky_prepare(); }
        if (resume) music_play(TUNE_GAME); else music_next_game();   /* every mission the next tune (EP 271) */
        resume = 0;
        in_reset = 1;
        game_loop();
        if (!mis_result) { page_close(); return; }      /* M in the pause: main menu */
        if (mission_end()) return;
        retry_f = 1;
    }
}
void mission_start(void) { mission_run(0); }
void mission_resume(void) { mission_run(1); }

/* the date of career mission i (log page): the briefing's date line up to the comma */
const char *mis_date(int i)
{
    static char b[40];
    const char *t = (const char *)brief_tab[lang][i];
    int n;
    t += strlen(t) + 1;
    for (n = 0; t[n] && t[n] != ',' && n < 38; n++) b[n] = t[n];
    b[n] = 0;
    return b;
}

/* the career is complete: the finale picture and the march, then the hall of fame */
void career_done(void)
{
    int y;
    if (cin_on) cine_play(7);          /* homecoming (fictional, the manual says so) */
    music_play(TUNE_FINALE);
    page_open();
    pic_show(PIC_FINALE, 0);
    pal_set(C_PAGEBG, 10, 14, 34);
    for (y = PIC_H; y < 480; y++) hline(0, 639, y, C_PAGEBG);
    hline(0, 639, PIC_H, C_BRASS + 2);
    rect(1, 1, 638, 478, C_BRASS + 4);
    text_sh(320 - text_w(S(s_carend), 2) / 2, 330, S(s_carend), C_YELLOW, C_BLACK, 2);
    text_sh(320 - text_w(str_tab[lang][S_r_0 + (car_rank > 5 ? 5 : car_rank)], 2) / 2, 366, str_tab[lang][S_r_0 + (car_rank > 5 ? 5 : car_rank)], C_CREAM, C_BLACK, 2);
    text_sh(320 - text_w(car_cap, 2) / 2, 392, car_cap, C_CREAM, C_BLACK, 2);
    text_sh(320 - text_w(S(s_space), 2) / 2, 446, S(s_space), C_YELLOW, C_BLACK, 2);
    scr_wait();
    hof_show();
}

/* -> 1 back to the menu, 0 play (again / the next career mission) */
static int mission_end(void)
{
    int i, r = mis_result;
    engine_vol = 0;
    for (i = 0; i < 100; i++) { panel_draw(); frame_present(); }
    log_mission();
    tq_career();                        /* torpedoes and hits of every career try */
    if (r >= 2) {
        if (game_mode == GM_CAREER) career_save();   /* the torpedoes and coast targets of a failed try count too */
        if (r == 3) { news_page(1); page_close(); }  /* the loss notice in the paper (EP 299) */
        if (fail_page(r)) { page_close(); return 1; }
        return 0;
    }
    music_play(TUNE_VICTORY);
    if (game_mode == GM_TUT) { tr_back = 1; train_done(); page_close(); return 1; }
    debrief_page();
    page_close();
    replay_show();                      /* the patrol, played back on the chart (his wish 2026-12-24) */
    tq_page();                          /* then the torpedo analysis (EP 297) */
    sp_mark_done();                     /* a special operation done (EP 303) */
    news_page(0);                       /* then the paper (EP 299): career and random missions */
    if (spec_op && sp_new) sp_award_page();   /* the decoration of a special operation, the first time (EP 303) */
    if (game_mode != GM_CAREER) { page_close(); return 1; }
    jr_award();                         /* the Jolly Roger, before mis_no moves on */
    career_award();
    career_save();
    hof_update();
    if (mis_no < NMIS) {     /* the automatic save of the career */
        static char m[48];
        int n = career_autosave();
        if (n) { snprintf(m, sizeof m, "%s%d", S(s_autook), n); post_msg(m, 1); }
    }
    if (mis_no >= NMIS) { career_done(); page_close(); return 1; }
    retry_f = 0;
    return 0;
}

/* THEDEEP_END=k test: 1 debriefing, 2 failed, 3 lost, 4 court martial */
void end_test(int k)
{
    score_n = 3; score_t = 182; mis_elapsed = 11 * 60 + 20; air_k = 1;
    if (getenv("THEDEEP_CTSET")) { void ct_test(const char *); ct_test(getenv("THEDEEP_CTSET")); }   /* the coast line (EP 298) */
    if (getenv("THEDEEP_NEWSK")) {      /* test: kills "freighters tankers escorts esubs schooners" for the paper */
        int a = 0, b = 0, c = 0, d = 0, e = 0;
        sscanf(getenv("THEDEEP_NEWSK"), "%d %d %d %d %d", &a, &b, &c, &d, &e);
        kills[T_FREIGHTER] = a; kills[T_TANKER] = b; kills[T_DESTROYER] = c; kills[T_ESUB] = d; kills[T_SCHOONER] = e;
        score_n = a + b + c + d + e;
    }
    if (getenv("THEDEEP_SPNEWS")) { spec_op = atoi(getenv("THEDEEP_SPNEWS")); game_mode = GM_RAND; }   /* test: the paper of a special operation */
    if (k == 5 || k == 6) { news_page(k == 6); return; }   /* the newspaper: 5 after a win, 6 boat lost (EP 299) */
    if (k == 1) debrief_page(); else fail_page(k);
}
