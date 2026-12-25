/* THE DEEP x86 - the campaign (his wish 2026-12-25 "Mindet csinald meg", rules and texts of EP BUILD 299):
   the supply balance of a career and the newspaper after a patrol.
   Supply balance: nothing new is saved, it comes from the career log.  Window = the last 4 won career
   missions (no effect before 3).  T = our tonnage in them (hundreds of GRT), P = the sum of their pars
   (30 + tonnage goal * 10, fleet goal * 5, tanker goal * 80, warship goal * 12).  Through = 100 - 40 T / P,
   20..100 %.  75 % or more: a strong enemy (+1 escort up to 4, escort skill +1 up to 4); 50 % or less: a
   weak one (-1 escort, never below 1 nor below a warship goal; skill -1); only for missions with escorts.
   Newspaper ("MALTA DISPATCH", fictitious): after the debriefing, the replay and the torpedo analysis of
   a won career or random mission, and after the boat was lost; the boat's name only in the loss notice. */
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "gen/bins.h"
#include "gen/news.h"

#define LOGE(i) (car_log + (i) * 4)

static int par_of(int i)
{
    const u8 *r = bin_missions + i * 16;
    int g = r[MR_GOAL];
    switch (r[MR_TYPE]) {
    case MT_TONS: return 30 + g * 10;
    case MT_FLEET: return 30 + g * 5;
    case MT_TANK: return 30 + g * 80;
    case MT_DEST: return 30 + g * 12;
    default: return 30;
    }
}

/* % of the Axis supplies that got through, over the won missions up to `last`; -1 = fewer than 3 */
int sup_pct(int last)
{
    long t = 0, p = 0;
    int i, first = last - 3 < 0 ? 0 : last - 3, pc;
    if (last >= NMIS) last = NMIS - 1;
    if (last - first + 1 < 3) return -1;
    for (i = first; i <= last; i++) { t += LOGE(i)[0] | LOGE(i)[1] << 8; p += par_of(i); }
    pc = (int)(100 - 40 * t / (p ? p : 1));
    return pc < 20 ? 20 : pc > 100 ? 100 : pc;
}

/* on the copy of the career mission's record, before the orders page (a retry gives the same) */
void sup_apply(void)
{
    int pc, ne = mis_rec[MR_NE], sk = mis_rec[MR_SKILL];
    if (game_mode != GM_CAREER || !ne) return;
    pc = sup_pct(mis_no - 1);
    if (getenv("THEDEEP_SUP")) pc = atoi(getenv("THEDEEP_SUP"));     /* test: the balance */
    if (pc < 0) return;
    if (pc >= 75) { if (ne < 4) ne++; if (sk < 4) sk++; }
    else if (pc <= 50) {
        int lo = mis_rec[MR_TYPE] == MT_DEST && mis_rec[MR_GOAL] > 1 ? mis_rec[MR_GOAL] : 1;
        if (ne > lo) ne--;
        if (sk > 0) sk--;
    }
    mis_rec[MR_NE] = ne; mis_rec[MR_SKILL] = sk;
}

/* ---------------------------------------------------------------- the newspaper */
#define NP 64                   /* 16 greys from ink to paper: palette 64..79 (no sky on this page) */
static int nw_x0, nw_x1;

/* the headline that fits first (EP 299 final): 0 lost, 1 coast, 2 >= 3 merchants, 3 Italian sub, 4 escort,
   5 landing, 6 rescue, 7 recon, 8 blockade run, 9 1-2 merchants (or only schooners or other ships), 10 nothing */
static int nw_kind(int lost)
{
    int merch = kills[T_FREIGHTER] + kills[T_TANKER], t = mis_rec[MR_TYPE];
    if (lost) return 0;
    if (spec_op) return sp_mines() ? 11 : spec_op == 1 || spec_op == 3 ? 12 : 13;   /* special operations (EP 303) */
    if (ct_count()) return 1;
    if (merch >= 3) return 2;
    if (kills[T_ESUB]) return 3;
    if (kills[T_DESTROYER] + kills[T_TORPBOAT]) return 4;
    if (t == MT_LAND) return 5;
    if (t == MT_RESC) return 6;
    if (t == MT_RECON) return 7;
    if (t == MT_RUN) return 8;
    return score_n ? 9 : 10;
}
static const u8 nw_photo[14] = {0, 1, 2, 3, 3, 4, 4, 4, 4, 2, 5, 2, 5, 1};

/* words over lines of at most w pixels at scale sc, from y; -> the y under the last line */
static int nw_wrap(int x, int y, int w, const char *s, int sc, int lh, int draw)
{
    char line[160], word[96];
    int n = 0;
    line[0] = 0;
    while (*s) {
        int k = 0;
        while (*s == ' ') s++;
        while (*s && *s != ' ' && k < 95) word[k++] = *s++;
        word[k] = 0;
        if (!k) break;
        if (n && text_w(line, sc) + text_w(" ", sc) + text_w(word, sc) > w) {
            if (draw) text(x, y, line, NP, sc);
            y += lh; line[0] = 0; n = 0;
        }
        if (n) strcat(line, " ");
        if (strlen(line) + strlen(word) < sizeof line - 1) strcat(line, word);
        n++;
    }
    if (n) { if (draw) text(x, y, line, NP, sc); y += lh; }
    return y;
}

static void nw_row(int x, int *y, int w, const char *lab, const char *val)
{
    int i;
    text(x, *y, lab, NP, 1);
    text(x + w - text_w(val, 1), *y, val, NP, 1);
    for (i = x + text_w(lab, 1) + 2; i < x + w - text_w(val, 1) - 3; i += 3) pset(i, *y + 6, NP + 7);   /* leader dots */
    *y += 12;
}
static void nw_rule(int y, int thick) { int i; for (i = 0; i < thick; i++) hline(nw_x0, nw_x1, y + i, NP); }

/* the headline: one line at scale 4, two lines at scale 4, or scale 2; -> y under it */
static int nw_head(int y, const char *s)
{
    int w = nw_x1 - nw_x0 - 16;
    if (text_w(s, 4) <= w) { text_ctr(320, y, s, NP, 4); return y + 36; }
    {
        int n = (int)strlen(s), best = -1, i;
        for (i = 1; i < n; i++) if (s[i] == ' ' && (best < 0 || abs(i - n / 2) < abs(best - n / 2))) best = i;
        if (best > 0) {
            char a[96], b[96];
            snprintf(a, sizeof a, "%.*s", best, s);
            snprintf(b, sizeof b, "%s", s + best + 1);
            if (text_w(a, 4) <= w && text_w(b, 4) <= w) {
                text_ctr(320, y, a, NP, 4); text_ctr(320, y + 34, b, NP, 4);
                return y + 70;
            }
        }
    }
    text_ctr(320, y, s, NP, 2);
    return y + 20;
}

static void nw_photo_draw(int x, int y, int n)
{
    int i, j;
    const u8 *p = news_pix[n % NEWS_N];
    for (j = 0; j < NEWS_H; j++) {
        u8 *q = fb + (y + j) * SCR_W + x;
        for (i = 0; i < NEWS_W; i += 2, p++) { q[i] = NP + (*p >> 4); q[i + 1] = NP + (*p & 15); }
    }
    rect(x - 1, y - 1, NEWS_W + 2, NEWS_H + 2, NP);
}

/* lost: the boat did not come back (before "try again") */
void news_page(int lost)
{
    char b[160], v[32];
    int k = nw_kind(lost), y, i, x, ph = nw_photo[k], pc = -1, yr;
    if (game_mode != GM_CAREER && game_mode != GM_RAND) return;
    if (game_mode == GM_CAREER) pc = sup_pct(lost ? mis_no - 1 : mis_no);
    if (getenv("THEDEEP_SUP")) pc = atoi(getenv("THEDEEP_SUP"));     /* test: the balance */
    page_open();
    pal_set(C_X3, 70, 42, 24);         /* the desk under the paper */
    pal_set(C_X5, 52, 30, 18);
    for (y = 0; y < 480; y++) hline(0, 639, y, ((y * 7 + (y >> 3) * 13) % 23 < 9) ? C_X5 : C_X3);
    for (i = 0; i < 16; i++)            /* newsprint: ink (28, 24, 20) .. paper (226, 218, 196) */
        pal_set(NP + i, 28 + i * 198 / 15, 24 + i * 194 / 15, 20 + i * 176 / 15);
    nw_x0 = 30; nw_x1 = 609;
    rectfill(26, 12, 592, 462, C_BLACK);               /* shadow */
    rectfill(20, 6, 592, 462, NP + 15);
    for (y = 6; y < 468; y++)                          /* the grain of cheap paper */
        for (x = 20 + ((y * 41) & 15); x < 612; x += 13 + ((x * y) & 7)) fb[y * SCR_W + x] = NP + 14;
    /* the masthead */
    snprintf(b, sizeof b, "%s, %s", S(nw_town), game_mode == GM_CAREER ? mis_date(mis_no) : spec_op ? sp_date() : mis_date(NMIS + 1));
    text(nw_x0 + 4, 14, b, NP, 1);
    text(nw_x1 - 4 - text_w(S(nw_price), 1), 14, S(nw_price), NP, 1);
    nw_rule(25, 1);
    {                                   /* the masthead: letter-spaced at scale 4 over the full width */
        const char *m = S(nw_name);
        int n = 0, i2, w = 0, sc = 4, gap, xx;
        const char *q;
        char c2[2] = {0, 0};
        for (q = m; *q; q++) if (*q != ' ') { c2[0] = *q; w += text_w(c2, sc); } else n++;
        while (sc > 2 && w > nw_x1 - nw_x0 - 40) {            /* too long even unspaced: smaller */
            sc--; w = 0;
            for (q = m; *q; q++) if (*q != ' ') { c2[0] = *q; w += text_w(c2, sc); }
        }
        gap = n ? (nw_x1 - nw_x0 - 40 - w) / n : 0;
        if (gap > 7 * sc) gap = 7 * sc;
        xx = 320 - (w + gap * n) / 2;
        for (i2 = 0; m[i2]; i2++) {
            if (m[i2] == ' ') { xx += gap; continue; }
            c2[0] = m[i2]; text(xx, 30 + (4 - sc) * 4, c2, NP, sc); xx += text_w(c2, sc);
        }
    }
    nw_rule(66, 2); nw_rule(70, 1);
    /* the headline */
    y = nw_head(78, SI(S_nw_h0 + k * 3));
    nw_rule(y + 2, 1);
    y += 10;
    /* the photo and its caption */
    nw_photo_draw(nw_x0 + 6, y, ph);
    nw_wrap(nw_x0 + 6, y + NEWS_H + 6, NEWS_W, SI(S_nw_c0 + ph), 1, 10, 1);
    /* the news column */
    x = nw_x0 + 6 + NEWS_W + 16;
    for (i = y; i < y + NEWS_H + 20; i++) pset(x - 8, i, NP + 6);
    yr = y;
    {
        int cw = nw_x1 - x - 4;
        snprintf(b, sizeof b, "%s %s", SI(S_nw_a0 + k * 3), SI(S_nw_b0 + k * 3));     /* the deck under the headline */
        yr = nw_wrap(x, yr, cw, b, 2, 19, 1) + 8;
        if (score_n) {                      /* the figures, a little table */
            sprintf(v, "%d%s", score_n, S(nw_s2)); nw_row(x, &yr, cw, S(nw_s1), v);
            sprintf(v, "%ld%s", (long)score_t * 100, S(nw_s3)); nw_row(x, &yr, cw, "", v);
        } else if (!lost) { text(x, yr, S(nw_s0), NP, 1); yr += 12; text(x, yr, S(nw_s0b), NP, 1); yr += 12; }
        if (air_k) { sprintf(v, "%d", air_k); nw_row(x, &yr, cw, S(nw_s4), v); }
        if (ct_count()) { sprintf(v, "%d", ct_count()); nw_row(x, &yr, cw, S(nw_s5), v); }
        if (!lost) { text(x, yr + 4, S(nw_s6), NP, 1); yr += 16; }   /* the censor */
    }
    /* the supply balance of the career (from the 3rd won mission) */
    y = 470 - 72;
    if (pc >= 0) {
        int bw = 300, bx = nw_x0 + 6, by = y + 22, f = bw * pc / 100;
        nw_rule(y - 4, 1);
        sprintf(v, "%d %%", pc);
        snprintf(b, sizeof b, "%s%s", S(nw_l), v);
        text(bx, y + 2, b, NP, 2);
        rect(bx, by, bw, 14, NP);
        for (i = 1; i < f; i++) if (i & 1) { int j; for (j = 1; j < 13; j++) if ((i + j) & 1) pset(bx + i, by + j, NP); }
        rectfill(bx + 1, by + 1, f > 1 ? f - 1 : 0, 2, NP);
        for (i = 25; i < 100; i += 25) vline(bx + bw * i / 100, by - 3, by, NP);
        nw_wrap(bx + bw + 14, by - 2, nw_x1 - bx - bw - 18, pc >= 75 ? S(nw_e0) : pc <= 50 ? S(nw_e2) : S(nw_e1), 1, 11, 1);
    } else {                            /* a notice of the island under siege fills the corner */
        const char *f = (mis_no & 1) ? S(nw_f2) : S(nw_f1);
        int fw = text_w(f, 2) + 24, fx = nw_x0 + 6;
        nw_rule(y - 4, 1);
        rect(fx, y + 6, fw, 30, NP); rect(fx + 2, y + 8, fw - 4, 26, NP);
        text(fx + 12, y + 13, f, NP, 2);
    }
    text(nw_x1 - 4 - text_w(S(s_space), 1), 456, S(s_space), NP + 4, 1);
    gfx_all_dirty();
    scr_wait();
}
