/* THE DEEP x86 - career file, patrol log, hall of fame, name entry and the
   five save slots (log.asm, slots.asm, career parts of menu.asm).
   THEDEEP.CAR  career + patrol log (one file on the PC)
   THEDEEP.HOF  the five best careers by tonnage
   THEDEEPn.SAV a saved game (n = 1..5): header for the slot page, career,
                the whole game state, ships, torpedoes, depth charges */
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "plat.h"

#define NSLOT 5
#define LOGE(i) (car_log + (i) * 4)          /* tons lo, hi, ships | planes << 5, tries */

/* ---------------------------------------------------------------- career file */
static const char car_magic[4] = {'T', 'D', 'X', '1'};
static int car_io(FILE *f, int wr)
{
#define IOB(v, n) do { if (wr) fwrite(v, n, 1, f); else if (fread(v, n, 1, f) != 1) return 0; } while (0)   /* the first n bytes (kills: schooners in sc_io) */
#define IO(v) do { if (wr) fwrite(&(v), sizeof(v), 1, f); else if (fread(&(v), sizeof(v), 1, f) != 1) return 0; } while (0)
    IO(car_cap); IO(car_id); IO(mis_no); IO(car_rank); IO(car_medals); IO(car_tons); IO(car_ships); IO(car_log);
    return 1;
}
/* after the career: the bonus tasks (files written before them simply end) */
static void car_tail(FILE *f, int wr)
{
    if (wr) fwrite(&car_bonus, sizeof car_bonus, 1, f);
    else if (fread(&car_bonus, sizeof car_bonus, 1, f) != 1) car_bonus = 0;
}
/* a file written in full and closed without error (a write-protected or full disk fails here) */
static int wdone(FILE *f) { int e = ferror(f); return (fclose(f) == 0) & !e; }
/* the career, THEDEEP.CAR -> 0 if it could not be written */
static int career_write(void)
{
    FILE *f = fopen("THEDEEP.CAR", "wb");
    if (!f) return 0;
    fwrite(car_magic, 4, 1, f);
    car_io(f, 1);
    car_tail(f, 1);
    jr_io(f, 1);
    tqc_io(f, 1);
    return wdone(f);
}
/* a save that failed is not passed over in silence (Amiga deep test 2026-12-24):
   SPACE tries again, ESC goes on without it */
static int save_retry(int (*fn)(void))
{
    while (!fn()) {
        scr_open(0);
        scr_ctext(8, 3, S(s_saverr));
        scr_ctext(10, 1, S(s_saverr2));
        scr_ctext(23, 2, S(s_saverr3));
        if (scr_wait()) { scr_close(); return 0; }
        scr_close();
    }
    return 1;
}
void career_save(void) { save_retry(career_write); }
int career_load(void)
{
    FILE *f;
    char m[4];
    int ok = 0;
    if (getenv("THEDEEP_FAKECAR")) {    /* test: a running career "mission special-bits" without a file (manual pictures) */
        int a = 5, b = 0;
        sscanf(getenv("THEDEEP_FAKECAR"), "%d %d", &a, &b);
        strcpy(car_cap, "J. ASHDOWN"); mis_no = a; car_sp = b; car_id = 4321;
        return 1;
    }
    f = fopen("THEDEEP.CAR", "rb");
    if (!f) return 0;
    if (fread(m, 4, 1, f) == 1 && !memcmp(m, car_magic, 4)) ok = car_io(f, 0);
    if (ok) { car_tail(f, 0); jr_io(f, 0); tqc_io(f, 0); }
    fclose(f);
    car_cap[sizeof car_cap - 1] = 0;
    if (ok && mis_no >= NMIS) ok = 0;        /* a finished career cannot be continued */
    return ok;
}

/* end of a career mission (before the award): count the try, keep the result */
void log_mission(void)
{
    u8 *e;
    int a;
    if (game_mode != GM_CAREER) return;
    e = LOGE(mis_no < NMIS ? mis_no : NMIS - 1);
    if (e[3] < 99) e[3]++;
    if (mis_result == 1) {
        e[0] = score_t & 255; e[1] = score_t >> 8;
        a = air_k > 7 ? 7 : air_k;
        e[2] = (score_n & 31) | (a << 5);
    }
    career_save();
}

/* ---------------------------------------------------------------- hall of fame */
typedef struct { char name[sizeof car_cap]; u16 id, tons; u8 rank, mis; } hof_t;
static hof_t hof[5];
static void hof_load(void)
{
    FILE *f = fopen("THEDEEP.HOF", "rb");
    memset(hof, 0, sizeof hof);
    if (!f) return;
    if (fread(hof, sizeof hof, 1, f) != 1) memset(hof, 0, sizeof hof);
    fclose(f);
}
static int hof_write(void)
{
    FILE *f = fopen("THEDEEP.HOF", "wb");
    if (!f) return 0;
    fwrite(hof, sizeof hof, 1, f);
    return wdone(f);
}
static long hof_key(const hof_t *h) { return h->mis ? h->tons + 1L : 0; }
void hof_update(void)
{
    int i, j, k = -1;
    hof_load();
    for (i = 0; i < 5; i++) if (hof[i].mis && hof[i].id == car_id) k = i;
    if (k < 0) { if (car_tons + 1L <= hof_key(&hof[4])) return; k = 4; }
    memcpy(hof[k].name, car_cap, sizeof car_cap);
    hof[k].id = car_id; hof[k].tons = car_tons; hof[k].rank = car_rank; hof[k].mis = mis_no;
    for (i = 0; i < 4; i++)
        for (j = 0; j < 4 - i; j++)
            if (hof_key(&hof[j + 1]) > hof_key(&hof[j])) { hof_t t = hof[j]; hof[j] = hof[j + 1]; hof[j + 1] = t; }
    save_retry(hof_write);
}
void hof_show(void)
{
    char b[64];
    int i;
    hof_load();
    scr_open(0);
    scr_ctext(1, 2, S(f_title));
    for (i = 0; i < 5; i++) {
        int y = 4 + i * 3;
        sprintf(b, "%d. ", i + 1);
        scr_text(y, 2, 1, b);
        if (!hof[i].mis) { scr_text(y, 5, 1, S(l_dash)); continue; }
        hof[i].name[sizeof hof[i].name - 1] = 0;
        scr_text(y, 5, 3, hof[i].name);
        sprintf(b, "%ld%s", hof[i].tons * 100L, S(h_brt));
        text(600 - text_w(b, 2), scr_row_y(y), b, C_YELLOW, 2);
        sprintf(b, "%s%s%s%d%s", str_tab[lang][S_r_0 + (hof[i].rank > 5 ? 5 : hof[i].rank)], S(l_comma), S(f_mis1), hof[i].mis, S(f_mis2));
        scr_text(y + 1, 5, 1, b);
    }
    scr_ctext(23, 2, S(s_space));
    scr_wait();
}

/* ---------------------------------------------------------------- patrol log */
extern const char *mis_date(int i);
void log_view(void)
{
    char b[96];
    int first = 0, i, row, planes = 0;
    if (!career_load() && !car_cap[0]) {
        scr_open(0);
        scr_ctext(1, 2, S(l_title));
        scr_ctext(10, 1, S(l_none));
        scr_ctext(23, 2, S(s_space));
        if (!scr_wait()) hof_show();
        return;
    }
    for (i = 0; i < NMIS; i++) planes += LOGE(i)[2] >> 5;
    for (;;) {
        scr_open(0);
        scr_ctext(1, 2, S(l_title));
        sprintf(b, "%s", S(l_cap)); scr_text(3, 1, 1, b); text(16 + text_w(b, 2) + 8, scr_row_y(3), car_cap, C_RED, 2);
        sprintf(b, "%s", S(l_rank)); scr_text(4, 1, 1, b);
        text(16 + text_w(b, 2) + 8, scr_row_y(4), str_tab[lang][S_r_0 + (car_rank > 5 ? 5 : car_rank)], C_RED, 2);
        {   /* column heads from the EP header "#  DATE   GRT SHIP AIR TRIES" */
            static const char *const hd[2][5] = {{"#", "IDŐPONT", "BRT", "HAJÓ", "GÉP"}, {"#", "DATE", "GRT", "SHIP", "AIR"}};
            static const char *const tr[2] = {"PRÓBA", "TRIES"};
            int y = scr_row_y(5);
            text(20, y, hd[lang][0], C_YELLOW, 2); text(56, y, hd[lang][1], C_YELLOW, 2);
            text(390 - text_w(hd[lang][2], 2), y, hd[lang][2], C_YELLOW, 2);
            text(462 - text_w(hd[lang][3], 2), y, hd[lang][3], C_YELLOW, 2);
            text(526 - text_w(hd[lang][4], 2), y, hd[lang][4], C_YELLOW, 2);
            text(604 - text_w(tr[lang], 2), y, tr[lang], C_YELLOW, 2);
            hline(16, 623, y + 18, C_BRASS + 3);
        }
        for (i = first, row = 6; i < NMIS && row < 21; i++) {
            u8 *e = LOGE(i);
            int y = scr_row_y(row) + 2;
            if (i > mis_no || (i == mis_no && !e[3])) break;
            sprintf(b, "%d", i + 1); text(44 - text_w(b, 2), y, b, C_WHITE, 2);
            text(56, y, mis_date(i), C_WHITE, 2);
            if (i == mis_no) text(300, y, S(l_run), C_YELLOW, 2);
            else {
                sprintf(b, "%ld", (e[0] | e[1] << 8) * 100L); text(390 - text_w(b, 2), y, b, C_RED, 2);
                sprintf(b, "%d", e[2] & 31); text(462 - text_w(b, 2), y, b, C_RED, 2);
                sprintf(b, "%d", e[2] >> 5); text(526 - text_w(b, 2), y, b, C_RED, 2);
                if (bonus_of_mission(i) >= 0 && (car_bonus >> bonus_of_mission(i) & 1)) text(608, y, "B", C_YELLOW, 2);   /* bonus task done, after the attempts (EP 227) */
            }
            if (e[3]) sprintf(b, "%d", e[3]); else strcpy(b, S(l_dash4));
            text(604 - text_w(b, 2), y, b, C_WHITE, 2);
            row++;
        }
        sprintf(b, "%s%ld%s%s%d%s%s%d%s", S(l_tot), car_tons * 100L, S(h_brt), S(l_comma), car_ships, S(l_ships), S(l_comma), planes, S(o_lair));
        text(320 - text_w(b, 2) / 2, scr_row_y(21) + 4, b, C_WHITE, 2);
        scr_ctext(23, 2, S(s_space));
        if (scr_wait()) return;
        if (i >= NMIS || i > mis_no || (i == mis_no && !LOGE(i)[3])) { hof_show(); return; }
        first = i;
    }
}

/* ---------------------------------------------------------------- name entry */
static const char *const ne_abc[] = {" ", "A", "Á", "B", "C", "D", "E", "É", "F", "G", "H", "I", "Í", "J", "K", "L", "M", "N",
    "O", "Ó", "Ö", "Ő", "P", "Q", "R", "S", "T", "U", "Ú", "Ü", "Ű", "V", "W", "X", "Y", "Z",
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ".", "-"};
#define NE_N ((int)(sizeof ne_abc / sizeof ne_abc[0]))
#define NE_MAX 10
static int sc_letter(int sc)
{
    static const char row1[] = "QWERTYUIOP", row2[] = "ASDFGHJKL", row3[] = "ZXCVBNM";
    char c = 0;
    if (sc >= SC_Q && sc < SC_Q + 10) c = row1[sc - SC_Q];
    else if (sc >= SC_A && sc < SC_A + 9) c = row2[sc - SC_A];
    else if (sc >= SC_Z && sc < SC_Z + 7) c = row3[sc - SC_Z];
    else if (sc >= SC_1 && sc <= SC_9) c = '1' + sc - SC_1;
    else if (sc == SC_0) c = '0';
    else if (sc == SC_SPACE) c = ' ';
    else if (sc == SC_MINUS) c = '-';
    else if (sc == SC_DOT) c = '.';
    if (kb_hu && c == 'Y') c = 'Z'; else if (kb_hu && c == 'Z') c = 'Y';
    if (!c) return -1;
    { int i; char s[2] = {c, 0}; for (i = 0; i < NE_N; i++) if (!strcmp(ne_abc[i], s)) return i; }
    return -1;
}
/* -> 1 name taken (car_cap), 0 ESC */
static int name_entry(void)
{
    u8 ch[NE_MAX];
    int n = 0, pos = 0, i, sc;
    memset(ch, 0, sizeof ch);
    for (;;) {
        char b[64] = "";
        int x, w;
        scr_open(0);
        scr_ctext(2, 2, S(n_title));
        scr_ctext(8, 1, S(n_ask));
        for (i = 0; i < n; i++) strcat(b, ne_abc[ch[i]]);
        w = NE_MAX * 24;
        x = 320 - w / 2;
        rectfill(x - 8, scr_row_y(11) - 6, w + 16, 30, C_DGREY);
        for (i = 0; i < NE_MAX; i++) {
            int cx = x + i * 24;
            if (i < n) text_ctr(cx + 12, scr_row_y(11), ne_abc[ch[i]], C_YELLOW, 2);
            hline(cx + 3, cx + 20, scr_row_y(11) + 19, i == pos ? C_WHITE : C_GREY);
        }
        scr_ctext(16, 1, S(n_h1));
        scr_ctext(17, 1, S(n_h2));
        scr_ctext(19, 2, S(n_h3));
        scr_ctext(21, 1, S(o_ndel));
        for (;;) {
            frame_present();
            kbd_edges();
            if (kpress[SC_ESC]) return 0;
            if (kpress[SC_ENTER] || kpress[SC_KPENTER]) {
                char out[sizeof car_cap];
                out[0] = 0;
                while (n > 0 && ch[n - 1] == 0) n--;
                for (i = 0; i < n && strlen(out) + 3 < sizeof out; i++) strcat(out, ne_abc[ch[i]]);
                if (!out[0]) break;
                strcpy(car_cap, out);
                return 1;
            }
            if (kpress[SC_UP] || kpress[SC_DOWN]) {
                if (pos >= n) { if (n >= NE_MAX) break; n = pos + 1; ch[pos] = 0; }
                ch[pos] = (ch[pos] + (kpress[SC_UP] ? 1 : NE_N - 1)) % NE_N;
                break;
            }
            if (kpress[SC_RIGHT] || kpress[SC_LCTRL]) { if (pos < n && pos < NE_MAX - 1) pos++; break; }
            if (kpress[SC_LEFT]) { if (pos > 0) pos--; break; }
            if (kpress[SC_BKSP] || kpress[SC_DEL]) {
                if (pos > 0 && (pos >= n || kpress[SC_BKSP])) { pos--; }
                if (pos < n) { memmove(ch + pos, ch + pos + 1, n - pos - 1); n--; }
                break;
            }
            for (sc = 1; sc < 0x60; sc++)
                if (kpress[sc] && (i = sc_letter(sc)) >= 0) {
                    if (pos < NE_MAX) { ch[pos] = i; if (pos >= n) n = pos + 1; if (pos < NE_MAX - 1) pos++; }
                    break;
                }
            if (sc < 0x60) break;
        }
    }
}

/* new career: the name, a new id, an empty log; saved at once */
int career_new(void)
{
    char keep[sizeof car_cap];
    { void cine_reset(void); cine_reset(); }      /* a new career shows the history scenes again */
    memcpy(keep, car_cap, sizeof keep);
    if (!name_entry()) { memcpy(car_cap, keep, sizeof keep); scr_close(); return 0; }
    car_id = (rnd() | (rnd() << 8)) | 1;
    mis_no = car_rank = car_medals = 0;
    car_bonus = 0;
    jr_reset();
    car_tf = car_th = 0; car_ct = 0;
    car_tons = car_ships = 0;
    memset(car_log, 0, sizeof car_log);
    career_save();
    return 1;
}

/* ---------------------------------------------------------------- save slots */
static const char sav_magic[4] = {'T', 'D', 'X', 'S'};
typedef struct { u8 mode, mis, day, hour, min; char name[sizeof car_cap]; } slot_hdr;

static void slot_name(int n, char *fn) { sprintf(fn, "THEDEEP%d.SAV", (n & 0xFF) % 10); }   /* slots 1..5; the bound keeps gcc -Wformat-overflow quiet */
static int slot_head(int n, slot_hdr *h)
{
    char fn[16], m[4];
    FILE *f;
    int ok = 0;
    slot_name(n, fn);
    if (!(f = fopen(fn, "rb"))) return 0;
    if (fread(m, 4, 1, f) == 1 && !memcmp(m, sav_magic, 4) && fread(h, sizeof *h, 1, f) == 1) ok = 1;
    fclose(f);
    h->name[sizeof h->name - 1] = 0;
    return ok;
}

extern s16 rud_ang;
static int state_io(FILE *f, int wr)
{
    if (!car_io(f, wr)) return 0;
    IO(game_mode); IO(mis_rec);
    IO(game_over); IO(tick_acc); IO(time_scale); IO(paused); IO(clk_sec); IO(clk_min); IO(clk_hour); IO(clk_day); IO(tod_idx);
    IO(sub_obj); IO(sub_head); IO(sub_depth); IO(sub_spd); IO(sub_vz); IO(ballast); IO(telegraph); IO(engine); IO(compressor);
    IO(air); IO(damage); IO(sec_cond); IO(tubes); IO(reserve); IO(tdepth); IO(planes); IO(rudder); IO(rud_hold);
    IO(battery); IO(fuel); IO(oxygen); IO(sea_state); IO(fog); IO(peri_up); IO(zoom); IO(map_scale); IO(docked);
    IO(warn_flags); IO(edge_f); IO(score_n); IO(air_k); IO(peri_rel); IO(view_brg); IO(score_t); IO(creak_t); IO(leak_t);
    IO(fired_t); IO(conv_head); IO(conv_num); IO(conv_alert); IO(conv_seen); IO(conv_spd); IO(conv_zig); IO(conv_wait);
    IO(conv_obj); IO(cs_dir); IO(cs_base); IO(cs_nm); IO(cs_ne); IO(cs_ft); IO(cur_vis); IO(shake); IO(dc_msg_t);
    IO(mis_state); IO(mis_result); IO(mis_rcn); IO(prev_min); IOB(kills, 10); IO(mis_elapsed); IO(team_t); IO(rep_on);
    IO(atk_sig); IO(radio_q); IO(stat_i); IO(rep_x); IO(rep_y); IO(radio_arg); IO(radio_ix); IO(tut_step); IO(tut_t);
    IO(tut_flag); IO(tut_val); IO(tut_end); IO(floor_d); IO(echo_on); IO(echo_t); IO(echo_cnt); IO(echo_pos); IO(echo_n);
    IO(echo_buf); IO(ext_view); IO(bino); IO(gun_ammo); IO(mg_ay); IO(mg_fl); IO(alarm_t); IO(salvo_n); IO(oil_used);
    IO(oil_t); IO(mg_rnd); IO(gd_mt); IO(rp_on); IO(rp_acc); IO(rp_p); IO(rc_b); IO(rc_t); IO(tut_les); IO(tut_air);
    IO(rad_tx); IO(rad_plot); IO(gs_rng); IO(gr_hint); IO(fk_eng); IO(fk_x); IO(fk_y); IO(mine_on);
    IO(ships); IO(torps); IO(dcs); IO(rud_ang);
    return 1;
}

#define SM_CAR 0x80                          /* slot mode: a career saved from the menu */
/* the slot page: kind 0 save game, 1 load game (in a mission: no career-only slots),
   2 save from the main menu (the career), 3 load from the main menu (anything),
   4 the automatic career save after a mission when all slots are taken
   -> chosen slot 1..5, 0 = cancelled */
static int slot_last;                        /* the page starts on the slot used last */
static int slot_page(int kind)
{
    int load = kind & 1;
    slot_hdr h[NSLOT + 1];
    int ok[NSLOT + 1], sel = slot_last, i;
    static const int modes[4] = {S_s_mtut, S_s_mfree, S_s_mrand, S_s_mcar};
    for (i = 1; i <= NSLOT; i++) ok[i] = slot_head(i, &h[i]);
    for (;;) {
        char b[96];
        scr_open(0);
        scr_ctext(1, 2, kind == 4 ? S(s_autot) : load ? S(y_tload) : S(y_tsave));
        for (i = 1; i <= NSLOT; i++) {
            int row = 2 + i * 3, c = (i - 1 == sel) ? 2 : 1;
            sprintf(b, "%s %d", i - 1 == sel ? S(y_mark) : " ", i);
            scr_text(row, 2, c, b);
            if (!ok[i]) { scr_text(row, 6, 1, S(y_empty)); continue; }
            if (h[i].mode & SM_CAR) {
                sprintf(b, "%s  %s %d", S(y_cslot), S(y_mis), h[i].mis + 1);
                scr_text(row, 6, c, b);
                sprintf(b, "%s%s", S(y_car), h[i].name);
                scr_text(row + 1, 6, 1, b);
                continue;
            }
            sprintf(b, "%s", str_tab[lang][modes[h[i].mode & 3]]);
            if (h[i].mode == GM_CAREER) sprintf(b + strlen(b), "  %s %d", S(y_mis), h[i].mis + 1);
            scr_text(row, 6, c, b);
            sprintf(b, "%s %d  %02d%s%02d", S(y_day), h[i].day + 1, h[i].hour, S(y_colon), h[i].min);
            if (h[i].name[0]) sprintf(b + strlen(b), "  %s%s", S(y_car), h[i].name);
            scr_text(row + 1, 6, 1, b);
        }
        if (kind == 4) scr_ctext(20, 1, S(s_autof));
        if (!load) scr_ctext(21, 1, S(y_over));
        scr_ctext(23, 2, S(y_foot));
        for (;;) {
            frame_present();
            kbd_edges();
            if (kpress[SC_ESC]) return 0;
            if (kpress[SC_UP]) { sel = (sel + NSLOT - 1) % NSLOT; break; }
            if (kpress[SC_DOWN]) { sel = (sel + 1) % NSLOT; break; }
            if (kpress[SC_ENTER] || kpress[SC_SPACE] || kpress[SC_KPENTER]) {
                if (load && !ok[sel + 1]) continue;
                if (kind == 1 && (h[sel + 1].mode & SM_CAR)) continue;   /* a career only: from the main menu */
                slot_last = sel;
                return sel + 1;
            }
            if (kpress[SC_1 + 0] || kpress[SC_2] || kpress[SC_3] || kpress[SC_4] || kpress[SC_5]) {
                for (i = 0; i < NSLOT; i++) if (kpress[SC_1 + i]) sel = i;
                break;
            }
        }
    }
}

int slot_pick(int load) { return slot_page(load ? 1 : 0); }

static int car_slot_write(int n)
{
    char fn[16];
    slot_hdr h;
    FILE *f;
    slot_name(n, fn);
    if (!(f = fopen(fn, "wb"))) return 0;
    memset(&h, 0, sizeof h);
    h.mode = SM_CAR; h.mis = mis_no;
    memcpy(h.name, car_cap, sizeof h.name);
    fwrite(sav_magic, 4, 1, f);
    fwrite(&h, sizeof h, 1, f);
    car_io(f, 1);
    car_tail(f, 1);
    jr_io(f, 1);
    tqc_io(f, 1);
    return wdone(f) ? n : 0;
}
/* JÁTÉKÁLLÁS MENTÉSE in the main menu: the current career (THEDEEP.CAR) into a slot;
   0 = cancelled, -1 = no active career */
int career_save_slot(void)
{
    int n;
    if (!career_load() || !car_cap[0]) { post_msg(S(s_noact), 3); return -1; }
    if (!(n = slot_page(2))) return 0;
    return car_slot_write(n);
}
/* after a won career mission: the career is saved by itself, into the slot that
   already holds this captain's career save, else into a free slot; with all five
   taken the player picks one (ESC: no save). -> slot, 0 = none */
static int as_slot;
static int as_write(void) { return car_slot_write(as_slot) != 0; }
int career_autosave(void)
{
    slot_hdr h;
    int i, n = 0;
    for (i = 1; i <= NSLOT && !n; i++)
        if (slot_head(i, &h) && (h.mode & SM_CAR) && !strcmp(h.name, car_cap)) n = i;
    for (i = 1; i <= NSLOT && !n; i++)
        if (!slot_head(i, &h)) n = i;
    if (!n) n = slot_page(4);
    if (!n) return 0;
    slot_last = n - 1;
    as_slot = n;
    return save_retry(as_write) ? n : 0;
}
/* JÁTÉKÁLLÁS BETÖLTÉSE in the main menu: a game saved in a mission goes on there (2),
   a career saved in the menu becomes the current career and the player stays in
   the main menu (1); 0 = cancelled, -1 = load error */
int menu_load_slot(void)
{
    char fn[16], m[4];
    slot_hdr h;
    FILE *f;
    int n, ok = 0;
    if (!(n = slot_page(3))) return 0;
    slot_name(n, fn);
    if (!(f = fopen(fn, "rb"))) return -1;
    if (fread(m, 4, 1, f) == 1 && !memcmp(m, sav_magic, 4) && fread(&h, sizeof h, 1, f) == 1) ok = 1;
    if (ok && !(h.mode & SM_CAR)) { fclose(f); return game_load(n) ? 2 : -1; }
    if (ok) ok = car_io(f, 0);
    if (ok) { car_tail(f, 0); jr_io(f, 0); tqc_io(f, 0); }
    fclose(f);
    car_cap[sizeof car_cap - 1] = 0;
    if (!ok) return -1;
    career_save();
    return 1;
}

int game_save(int n)
{
    char fn[16];
    slot_hdr h;
    FILE *f;
    slot_name(n, fn);
    if (!(f = fopen(fn, "wb"))) return 0;
    memset(&h, 0, sizeof h);
    h.mode = game_mode; h.mis = mis_no; h.day = clk_day; h.hour = clk_hour; h.min = clk_min;
    if (game_mode == GM_CAREER) memcpy(h.name, car_cap, sizeof h.name);
    fwrite(sav_magic, 4, 1, f);
    fwrite(&h, sizeof h, 1, f);
    state_io(f, 1);
    car_tail(f, 1);
    bonus_io(f, 1);
    rlog_io(f, 1);
    rp_io(f, 1);
    jr_io(f, 1);
    wx_io(f, 1);
    tq_io(f, 1);
    tqc_io(f, 1);
    td_io(f, 1);
    ct_io(f, 1);
    sc_io(f, 1);
    sp_io(f, 1);                        /* special operations (EP 303) */
    if (!wdone(f)) return 0;
    if (game_mode == GM_CAREER) career_save();    /* the career travels with the save (two captains) */
    return 1;
}
int game_load(int n)
{
    char fn[16], m[4];
    slot_hdr h;
    FILE *f;
    int ok = 0;
    slot_name(n, fn);
    if (!(f = fopen(fn, "rb"))) return 0;
    if (fread(m, 4, 1, f) == 1 && !memcmp(m, sav_magic, 4) && fread(&h, sizeof h, 1, f) == 1) ok = state_io(f, 0);
    if (ok) { bonus_reset(); car_tail(f, 0); bonus_io(f, 0); rlog_io(f, 0); rp_io(f, 0); jr_io(f, 0); wx_io(f, 0); tq_io(f, 0); tqc_io(f, 0); td_io(f, 0); ct_io(f, 0); sc_io(f, 0); sp_io(f, 0); }
    fclose(f);
    if (!ok) return 0;
    crew_pend = 0;
    car_cap[sizeof car_cap - 1] = 0;
    if (game_mode == GM_CAREER) career_save();     /* loading a career save makes it the current career */
    pal_idx = view_mode = uw_level = 0xFF;
    need_pal = 1;
    force_full = 2;
    clock_tod();
    air_init();
    return 1;
}
