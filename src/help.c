#include <stdlib.h>
/* THE DEEP x86 - mission logic and the in-game pages: mtick.asm, help.asm, helpo.asm,
   helpk.asm, dmg.asm (H task/hint, K keys, D damage report) */
#include <string.h>
#include <math.h>
#include "game.h"
#include "plat.h"

void radar_esm(void);
void tut_go(void);
static u8 ph_last = 0xFF;

/* ---------------------------------------------------------------- objectives */
static const u8 sp_tab[2][4] = {{58, 22, 0x80 | 10, 50}, {162, 106, 3, 25}};
void sp_point(u16 *x, u16 *y, const u8 **rec)
{
    const u8 *r = sp_tab[mis_rec[MR_GOAL] & 1];
    *x = r[0] << 8; *y = r[1] << 8;
    if (rec) *rec = r;
}
int objective_done(void)
{
    int t = mis_rec[MR_TYPE], g = mis_rec[MR_GOAL], i;
    if (spec_op) return sp_done();      /* special operations (EP 303) */
    switch (t) {
    case MT_TONS: return score_t >= g * 10;
    case MT_TANK: return kills[T_TANKER] >= g;
    case MT_DEST: return kills[T_DESTROYER] + kills[T_TORPBOAT] >= g;
    case MT_SUB: return kills[T_ESUB] >= g;
    case MT_FLEET: return score_t + team_t >= g * 10;
    case MT_RUN: return docked;
    case MT_RECON:
        for (i = 0; i < MAX_SHIPS; i++) {
            u8 *ix = ships[i];
            if (ix[SH_TYPE] && ix[SH_TYPE] < T_DESTROYER && W16(ix, SH_DIST) < 6000) {
                if (++mis_rcn == 1 && game_mode != GM_TUT) post_msg(S(m_rcn1), 3);   /* once, when the shadowing starts */
                if (mis_rcn >= 15) return 1;   /* the report goes; "REPORT SENT" a minute after FELADAT KÉSZ (EP 265) */
                return 0;
            }
        }
        return 0;
    default: {     /* landing / rescue: lie stopped on the surface at the point */
        u16 px, py;
        const u8 *r;
        int d;
        sp_point(&px, &py, &r);
        d = approx_dist(dsub(px, sub_x), dsub(py, sub_y));
        if (d >= r[3] * 16) return 0;
        if ((sub_depth >> 8) >= 6 || (sub_spd >> 8 != 0 && sub_spd >> 8 != -1)) { post_msg(S(t_spsurf), 2); return 0; }
        if ((r[2] & 0x80) && !is_night()) { post_msg(S(t_spdark), 2); return 0; }
        if (!mis_rcn) post_msg(t == MT_LAND ? S(m_landgo) : S(m_rescgo), 1);
        mis_rcn++;
        if ((r[2] & 0x7F) - 1 >= mis_rcn) return 0;
        post_msg(t == MT_LAND ? S(m_landok) : S(m_rescok), 3);
        return 1;
    }
    }
}

/* echo sounder (Type 758N): a sample every 8 game seconds */
void echo_tick(void)
{
    char t[16];
    int u;
    if (!echo_on || clk_sec == echo_t || (clk_sec & 7)) return;
    echo_t = clk_sec;
    echo_buf[echo_pos * 2] = floor_d + (frame_cnt & 3);
    echo_buf[echo_pos * 2 + 1] = sub_depth >> 8;
    echo_pos = (echo_pos + 1) & (ECHO_N - 1);
    if (echo_n < ECHO_N) echo_n++;
    if (echo_cnt++ & 3) return;
    post_msg(S(m_keel), 1);
    u = floor_d - (sub_depth >> 8);
    sprintf(t, "%d", u < 0 ? 0 : u);
    msg_append(t);
    msg_append(S(s_spm));
}

void mission_tick(void)
{
    echo_tick();
    if (rad_tx) radar_esm();
    if (game_mode == GM_TUT) tut_go();
    /* back in the dock with the objective done (or a breakthrough): end at once,
       not at the next game minute (his "slow to notice", EP 268) */
    if (docked && !mis_result && (game_mode == GM_CAREER || game_mode == GM_RAND) &&
        (mis_state || mis_rec[MR_TYPE] == MT_RUN)) {
        bonus_dock();
        mis_result = 1;
        post_msg(S(m_misok), 3);
        return;
    }
    if (clk_min == prev_min) return;
    prev_min = clk_min;
    mis_elapsed++;
    if (gr_hint) gr_hint--;
    phase_tick();
    if (game_mode == GM_FREE) return;
    /* the time limit holds whether the objective is done or not (EP 275); lessons have none */
    if (game_mode != GM_TUT && mis_elapsed > mis_rec[MR_LIMIT] * 60) { mis_result = 2; post_msg(S(m_timeup), 2); return; }
    if (!mis_state) {
        /* reconnaissance (EP 265, his wish): until the report is sent any attack that alarms the
           convoy (torpedo hit, a ship sunk, a companion attacking on the attack signal) fails it */
        if (getenv("THEDEEP_RCNTEST") && atoi(getenv("THEDEEP_RCNTEST")) == 1) conv_alert = 1;   /* test: attacked early */
        if (mis_rec[MR_TYPE] == MT_RECON && game_mode != GM_TUT && conv_alert) {
            mis_result = 2; post_msg(S(m_rcnatk), 2); return;
        }
        if (!objective_done() || game_mode == GM_TUT) return;
        rp_event(RPE_MAIN, sub_x, sub_y, 0);
        if (mis_rec[MR_FLAGS] & 1) { mis_state = 1; post_msg(S(m_objok), 3); bonus_start(); return; }
    } else if (!docked) {
        if (game_mode == GM_TUT) return;
        if (mis_rec[MR_TYPE] == MT_RECON && mis_rcn == 15) { mis_rcn++; post_msg(S(m_recon), 3); }
        bonus_tick();
        return;
    }
    bonus_dock();
    mis_result = 1;
    post_msg(S(m_misok), 3);
}

/* ---------------------------------------------------------------- phases */
/* career, on the way from Malta: the patrol point; 0 = none */
int wp_pos(u16 *x, u16 *y)
{
    if (game_mode != GM_CAREER || !mis_rec[MR_CFG]) return 0;
    *x = mis_rec[MR_SX] << 8; *y = mis_rec[MR_SY] << 8;
    return 1;
}
int hunted(void)
{
    int i;
    for (i = 0; i < MAX_SHIPS; i++)
        if (ships[i][SH_TYPE] && ships[i][SH_STATE] == ST_HUNT && !ty_flag(ships[i], TF_ALLY)) return 1;
    return 0;
}
static int mp_scan(void)
{
    int i;
    u16 x, y;
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        /* any convoy ship seen, heard or hunting us within 9 km ends the search (EP 288); a submarine hunt needs the submarine */
        if (!ix[SH_TYPE] || ix[SH_STATE] == ST_SINK || ty_flag(ix, TF_ALLY) || ix[SH_TYPE] == T_HOSP || ix[SH_DIST + 1] >= 9000 / 256) continue;
        if (!ix[SH_SEEN] && ix[SH_STATE] != ST_HUNT) continue;
        if (game_mode != GM_FREE && mis_rec[MR_TYPE] == MT_SUB && ix[SH_TYPE] != T_ESUB) continue;
        if (mis_rec[MR_TYPE] == MT_RUN && game_mode == GM_FREE) continue;
        if (game_mode != GM_FREE && mis_rec[MR_TYPE] == MT_RECON) return 2;
        return 1;
    }
    if (!wp_pos(&x, &y)) return 0;
    if (abs((int)x - sub_x) < 2000 && abs((int)y - sub_y) < 2000) { mis_rec[MR_CFG] = 0; return 0; }
    return 7;
}
/* 0 search, 1 attack, 2 shadow, 3 return, 4 reach the harbour, 5 landing, 6 rescue, 7 to the patrol point */
int mis_phase(void)
{
    int t = mis_rec[MR_TYPE];
    if (mis_state) return 3;
    /* the objective met: home at once, not from the next game minute (EP 288) */
    if (game_mode != GM_TUT && t != MT_RECON && t != MT_RUN && (mis_rec[MR_FLAGS] & 1) && objective_done()) return 3;
    if (game_mode != GM_FREE) {
        if (t == MT_RUN) return 4;
        if (t >= MT_LAND && t != MT_SUB) return t - 1;
    }
    return mp_scan();
}
static const int ph_tab[8] = {S_p_srch, S_p_atk, S_p_shad, S_p_home, S_p_run, S_p_land, S_p_resc, S_p_patr};
void wx_msg(void)
{
    char t[64];
    post_msg(S(h_wx), 1);
    wx_text(t);
    msg_append(t);
}
void phase_tick(void)
{
    int p;
    if (game_mode == GM_TUT) return;
    if (mis_elapsed == 1) { wx_msg(); return; }
    if (mis_elapsed == 6) { post_msg(S(p_hkey), 1); return; }
    if (mis_elapsed < 2) { ph_last = 0xFF; return; }
    p = mis_phase();
    if (p == ph_last) return;
    ph_last = p;
    post_msg(S(p_pre), 3);
    msg_append(SI(ph_tab[p]));
}

/* ---------------------------------------------------------------- H page */
static char *num(char *b, long v) { sprintf(b, "%ld", v); return b; }
static void tons(char *o, long h) { if (h) sprintf(o, "%ld00", h); else strcpy(o, "0"); }
static int h_rpage, h_rpages;     /* radio log page on the H page */
static void help_task(void)
{
    static const int objs[9] = {S_h_o0, S_h_o1, S_h_o2, S_h_o3, S_h_o4, S_h_o5, S_h_o6, S_h_o7, S_h_o8};
    char b[96], n1[16], n2[16];
    int ph = game_mode ? mis_phase() : 0, row;
    scr_ctext(1, 2, S(h_title));
    if (game_mode == GM_FREE) strcpy(b, S(h_ofree));
    else if (game_mode == GM_TUT) { strcpy(b, S(h_otut)); b[17] = 0; sprintf(b + strlen(b), "%d", tut_les + 1); }
    else if (spec_op) strcpy(b, SI(spec_op == 5 ? S_sp_o2 : S_sp_o1 + spec_op - 1));   /* special operations (EP 303) */
    else {
        strcpy(b, SI(objs[mis_rec[MR_TYPE] % 9]));
        if (mis_rec[MR_TYPE] == MT_TANK || mis_rec[MR_TYPE] == MT_DEST) sprintf(b + strlen(b), "%d", mis_rec[MR_GOAL]);   /* goal number (EP 286) */
        if (mis_rec[MR_TYPE] == MT_SUB && mis_rec[MR_GOAL] > 1) sprintf(b, "%s%d%s", S(h_o8a), mis_rec[MR_GOAL], S(h_o8b));   /* mission 18: two of them (Amiga deep test) */
    }
    scr_text(3, 1, 1, b);
    if (game_mode != GM_FREE && game_mode != GM_TUT) {
        int t = mis_rec[MR_TYPE], g = mis_rec[MR_GOAL];
        if (mis_rec[MR_FLAGS] & 1) scr_text(4, 1, 1, S(h_ret));
        if (t == MT_RECON) scr_text(5, 1, mis_state ? 2 : 3, mis_state ? S(o_rcnok) : S(o_rcnno));   /* when attacking is allowed (EP 265) */
        scr_text(6, 1, 1, S(h_prog));
        if (spec_op) sp_progress(b);
        else if (t == MT_TONS || t == MT_FLEET) {
            tons(n1, t == MT_FLEET ? score_t + team_t : score_t); tons(n2, g * 10L);
            sprintf(b, "%s%s%s%s", n1, S(h_of), n2, S(h_brt));
        } else if (t == MT_TANK || t == MT_DEST || t == MT_SUB) {
            int k = t == MT_TANK ? kills[T_TANKER] : t == MT_SUB ? kills[T_ESUB] : kills[T_DESTROYER] + kills[T_TORPBOAT];
            sprintf(b, "%d%s%d", k, S(h_of), g);
        } else if (t == MT_RECON || t >= MT_LAND) {
            const u8 *r; u16 x, y;
            int lim = 15;
            if (t >= MT_LAND && t != MT_SUB) { sp_point(&x, &y, &r); lim = r[2] & 0x7F; }
            sprintf(b, "%d%s%d%s", mis_rcn > lim ? lim : mis_rcn, S(h_of), lim, S(h_min));
        } else strcpy(b, "-");
        text(16 + text_w(S(h_prog), 2), scr_row_y(6), b, C_RED, 2);
        scr_text(7, 1, 1, S(h_left));
        {
            long left = mis_rec[MR_LIMIT] * 60L - mis_elapsed;
            if (left < 0) left = 0;
            sprintf(b, "%ld%s%ld%s", left / 60, S(h_hour), left % 60, S(h_min));
            text(16 + text_w(S(h_left), 2), scr_row_y(7), b, C_RED, 2);
        }
    }
    if (game_mode != GM_TUT) {
        scr_text(9, 1, 2, S(h_now));
        text(16 + text_w(S(h_now), 2), scr_row_y(9), SI(ph_tab[ph]), C_WHITE, 2);
    }
    if (game_mode != GM_TUT || gr_hint) {
        int a, c;
        scr_text(11, 1, 2, S(h_tip));
        if (gr_hint) { a = S_t_gr1; c = S_t_gr2; }
        else if (damage >= 60) { a = S_t_dmg1; c = S_t_dmg2; }
        else if ((sub_depth >> 8) >= 95) { a = S_t_deep1; c = S_t_deep2; }
        else if (hunted()) { a = S_t_hunt1; c = S_t_hunt2; }
        else if ((battery >> 8) < 0x30) { a = S_t_bat1; c = S_t_bat2; }
        else if (air < 40) { a = S_t_air1; c = S_t_air2; }
        else if (!(reserve | tubes[0] | tubes[1] | tubes[2] | tubes[3])) { a = S_t_torp1; c = S_t_torp2; }
        else switch (ph) {
            case 0: case 7: a = S_t_src1; c = S_t_src2; break;
            case 1: a = S_t_atk1; c = S_t_atk2; break;
            case 2: a = S_t_shd1; c = S_t_shd2; break;
            case 3: case 4: a = S_t_home1; c = S_t_home2; break;
            default: a = S_t_spc1; c = S_t_spc2; break;
        }
        scr_text(12, 1, 1, SI(a));
        scr_text(13, 1, 1, SI(c));
    }
    if (game_mode == GM_TUT) help_tut();
    row = 17;
    if (bonus_hline(b, sizeof b)) {     /* the bonus task of a career mission, its state below (EP 227) */
        int i = bonus_idx();
        scr_text(17, 1, 2, S(b_hpg));
        text(16 + text_w(S(b_hpg), 2), scr_row_y(17), SI(S_bt_0 + i), C_WHITE, 2);
        text(16 + text_w(S(b_hpg), 2), scr_row_y(18), b, bn_st == 3 ? C_GREEN : bn_st == 4 ? C_RED : C_YELLOW, 2);
        row = 19;
    }
    if (rlog_n) {                       /* every radio message, newest first, paged with the arrows */
        int per = 22 - row, pages = (rlog_n + per - 1) / per, i, x = 16;
        if (h_rpage >= pages) h_rpage = pages - 1;
        scr_text(row, 1, 2, S(o_rad));
        if (pages > 1) {
            sprintf(b, "%d/%d %c%c", h_rpage + 1, pages, CH_UP, CH_DOWN);
            text(624 - text_w(b, 2), scr_row_y(row), b, C_YELLOW, 2);
        }
        for (i = 0; i < per && h_rpage * per + i < rlog_n; i++) {
            int k = h_rpage * per + i;
            sprintf(b, "%02d:%02d %s", rlog_t[k] >> 8, rlog_t[k] & 255, rlog_s[k]);
            while (strlen(b) > 8 && text_w(b, 2) > 624 - x) b[strlen(b) - 1] = 0;    /* never past the frame */
            text(x, scr_row_y(row + 1 + i), b, i || h_rpage ? C_LGREY : C_WHITE, 2);
        }
        h_rpages = pages;
    } else h_rpages = 1;
    scr_text(15, 1, 2, S(h_wx));
    wx_text(b);
    text(16 + text_w(S(h_wx), 2), scr_row_y(15), b, C_WHITE, 2);
    scr_ctext(23, 1, S(h_more));
    (void)row; (void)num;
}
/* K page: the bindings in two columns, then the fixed keys */
static void help_keys(void)
{
    int i;
    scr_ctext(1, 2, S(k_title));
    for (i = 0; i < N_ACT; i++) {
        int col = i < 17 ? 0 : 20, row = 3 + (i < 17 ? i : i - 17);
        char b[48];
        snprintf(b, sizeof b, "%-6s", key_name(key_bind[i]));
        text(col * 16 + 8, scr_row_y(row), b, C_YELLOW, 2);
        text(col * 16 + 8 + 7 * 16, scr_row_y(row) + 4, SI(S_ka_0 + i), C_WHITE, 1);
    }
    scr_text(21, 0, 1, S(k_14));
    scr_text(22, 0, 1, S(k_td));          /* the torpedo director (EP 298) */
    scr_ctext(23, 1, S(h_back));
}
void help_show(int pg)
{
    h_rpage = 0;
    for (;;) {
        int k;
        scr_open(0);
        if (pg == 0) help_task(); else help_keys();
        for (;;) {                      /* the H page: arrows / PgUp PgDn page the radio log */
            frame_present();
            kbd_edges();
            if (kpress[SC_ESC] || (scr_xk >= 0 && kpress[scr_xk])) { k = 1; break; }
            if (kpress[SC_SPACE] || kpress[SC_ENTER]) { k = 0; break; }
            if (!pg && (kpress[SC_UP] || kpress[SC_PGUP]) && h_rpage > 0) { h_rpage--; k = 2; break; }
            if (!pg && (kpress[SC_DOWN] || kpress[SC_PGDN]) && h_rpage + 1 < h_rpages) { h_rpage++; k = 2; break; }
        }
        if (k == 2) continue;
        if (k || pg) break;
        pg = 1;
    }
    scr_close();
}

/* ---------------------------------------------------------------- D page */
static int dm_sec(double x, double y)      /* the EP diagram: x 0..320, y lines */
{
    const double CY = 50, HH = 13;
    double t = (x - 160) / 144, h = 0, top;
    if (fabs(t) < 1) h = HH * sqrt(1 - pow(fabs(t), t < 0 ? 4 : 2));
    if (h > 0 && CY - h <= y && y <= CY + h) {
        if (h < 4 || y < CY - h + 3 || y > CY + h - 3) return 5;
        if (x < 86) return 0;
        if (x >= 88 && x < 148) return 2;
        if (x >= 150 && x < 236) return 3;
        if (x >= 238) return 4;
        return -2;    /* bulkhead */
    }
    top = CY - h;
    if (x >= 140 && x < 186 && y < top - 0.5) {
        double yt = x >= 146 ? 24 : 24 + (146 - x) * 1.8;
        if (y >= yt) return 1;
    }
    if (((x >= 160 && x < 162) || (x >= 170 && x < 172)) && y >= 16 && y < 24) return 1;
    return -1;
}
static int sec_col(int s) { return sec_cond[s] < 40 ? 3 : sec_cond[s] < 70 ? 2 : 1; }
void dmg_show(void)
{
    static const int sn[6] = {S_d_s0, S_d_s1, S_d_s2, S_d_s3, S_d_s4, S_d_s5};
    static const int ef[6] = {S_d_e0, S_d_e1, S_d_e2, S_d_e3, S_d_e4, S_d_e5};
    static const u8 dig[6][3] = {{0, 6, 6}, {1, 3, 20}, {2, 6, 14}, {3, 6, 24}, {4, 6, 32}, {5, 8, 20}};
    char b[64];
    int x, y, i;
    tut_flag = 1;
    scr_open(0);
    /* shaded section colours: green 48.., yellow 56.., red 192.. */
    for (i = 0; i < 8; i++) {
        double f = 0.45 + 0.08 * i;
        pal_set(48 + i, 40 * f, 210 * f, 60 * f);
        pal_set(56 + i, 250 * f, 210 * f, 40 * f);
        pal_set(192 + i, 240 * f, 40 * f, 30 * f);
    }
    scr_ctext(0, 2, S(d_title));
    sprintf(b, "%s%d%s%d", S(d_gun), gun_ammo, S(d_mg), mg_rnd);
    scr_text(2, 1, 1, b);
    for (y = scr_row_y(2) + 22; y < scr_row_y(9); y++) {
        double ey = 16 + (y - (scr_row_y(2) + 22)) * 56.0 / (scr_row_y(9) - scr_row_y(2) - 22);
        for (x = 8; x < 632; x++) {
            double ex = (x - 8) * 320.0 / 624;
            int s = dm_sec(ex, ey), c, base, sh;
            if (s == -1) continue;
            if (s == -2) { fb[y * 640 + x] = C_DGREY; continue; }
            c = sec_col(s);
            base = c == 1 ? 48 : c == 2 ? 56 : 192;
            sh = (int)(7 - fabs(ey - 44) / 5);       /* light from above: a round hull */
            if (sh < 0) sh = 0;
            if (sh > 7) sh = 7;
            fb[y * 640 + x] = base + sh;
        }
        dirty[y] = 1;
    }
    for (i = 0; i < 6; i++) {
        int yy = scr_row_y(2) + 22 + (dig[i][1] * 8 - 16 + 4) * (scr_row_y(9) - scr_row_y(2) - 22) / 56;
        char d[2] = {'1' + i, 0};
        text_sh(dig[i][2] * 16 - 4, yy - 8, d, C_WHITE, C_BLACK, 2);
    }
    for (i = 0; i < 6; i++) {
        int row = 10 + i * 2, v = sec_cond[i];
        const char *e = S(d_ok);
        int ec = 1;
        char d[4] = {'1' + i, 0};
        scr_text(row, 1, 1, d);
        scr_text(row, 3, 1, SI(sn[i]));
        sprintf(b, "%d%%", v);
        text(37 * 16 - text_w(b, 2) + 16, scr_row_y(row), b, (u8[]){0, C_GREEN, C_YELLOW, C_RED}[sec_col(i)], 2);
        if (v < 50) { e = SI(ef[i]); ec = 3; if (i == 1 && v < 25) e = S(d_e1b); }
        if (v < 50) scr_text1(row + 1, 10, ec, e);   /* sections in order get no IN ORDER line (EP 251) */
    }
    if (!damage) scr_text(22, 1, 2, S(d_allok));
    else if (docked) {
        int mn = 100;
        long m;
        for (i = 0; i < 6; i++) if (sec_cond[i] < mn) mn = sec_cond[i];
        m = (100 - mn) * (REP_SEC / 60);
        sprintf(b, "%s%ld%s%ld%s", S(d_rep), m / 60, S(h_hour), m % 60, S(h_min));
        scr_text(22, 1, 2, b);
    } else scr_text(22, 1, 2, rp_on ? S(d_repon) : S(d_norep));
    scr_ctext(24, 1, S(h_back));
    scr_wait();
    scr_close();
}

/* D / L / H / K: their page, the same key closes it; 1 if a page was shown */
void echo_show(void);
int page_keys(void)
{
    int k = KH(A_DMG) ? 1 : KH(A_ECHO) ? 2 : KH(A_HELP) ? 3 : KH(A_KEYS) ? 4 : 0;
    if (!k) return 0;
    scr_xk = key_bind[k == 1 ? A_DMG : k == 2 ? A_ECHO : k == 3 ? A_HELP : A_KEYS];
    if (map_on) map_close();
    if (k == 1) dmg_show();
    else if (k == 2) echo_show();
    else help_show(k == 3 ? 0 : 1);
    scr_xk = -1;
    return 1;
}
