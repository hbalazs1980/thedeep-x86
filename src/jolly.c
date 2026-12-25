/* THE DEEP x86 - the Jolly Roger (his wish 2026-12-24, rules shared with the EP and the
   Amiga).  British submarines flew one coming home: here it fills up over the career,
   counting the won career missions: a white bar for every merchant ship sunk, a red bar
   for every warship (destroyer, torpedo boat, submarine), a small plane for every plane
   shot down, a dagger for a special action (landing party, rescue) and a star for a
   bonus task done.  PROGRESS -> MY JOLLY ROGER shows it. */
#include <string.h>
#include <math.h>
#include "game.h"
#include "plat.h"
#include "gen/bins.h"

jr_t car_jr;                    /* [S] career, after car_bonus in THEDEEP.CAR and the saves */

/* a won career mission, before career_award() moves mis_no on */
void jr_award(void)
{
    int t = mis_rec[MR_TYPE];
    if (game_mode != GM_CAREER) return;
    car_jr.merch += kills[T_FREIGHTER] + kills[T_TANKER] + kills[T_SCHOONER];   /* schooners count as merchants (EP 299) */
    car_jr.war += kills[T_DESTROYER] + kills[T_TORPBOAT] + kills[T_ESUB];
    car_jr.air += air_k;
    if (t == MT_LAND || t == MT_RESC) car_jr.spec++;
    if (bn_st == 3) car_jr.bonus++;
}

/* a career written before the flag: rebuilt from the log (ships of the warship missions
   count as warships, the others as merchants), the mission types and the bonus bits */
static void jr_rebuild(void)
{
    int i;
    memset(&car_jr, 0, sizeof car_jr);
    for (i = 0; i < mis_no && i < NMIS; i++) {
        const u8 *e = car_log + i * 4, *r = bin_missions + i * 16;
        int ships = e[2] & 31;
        if (r[MR_TYPE] == MT_DEST || r[MR_TYPE] == MT_SUB) car_jr.war += ships; else car_jr.merch += ships;
        car_jr.air += e[2] >> 5;
        if (r[MR_TYPE] == MT_LAND || r[MR_TYPE] == MT_RESC) car_jr.spec++;
    }
    for (i = 0; i < 16; i++) if (car_bonus >> i & 1) car_jr.bonus++;
}
void jr_io(FILE *f, int wr)
{
    if (wr) { fwrite(&car_jr, sizeof car_jr, 1, f); return; }
    if (fread(&car_jr, sizeof car_jr, 1, f) != 1) jr_rebuild();
}
void jr_reset(void) { memset(&car_jr, 0, sizeof car_jr); }

/* ---- the page ---- */
#define FX 120                  /* the flag */
#define FY 34
#define FW 400
#define FH 300
static void bone(int x0, int y0, int x1, int y1)
{
    int d;
    double dx = x1 - x0, dy = y1 - y0, l = sqrt(dx * dx + dy * dy), px = -dy / l * 5, py = dx / l * 5;
    for (d = -3; d <= 3; d++) line(x0, y0 + d, x1, y1 + d, C_CREAM);
    disc(x0 + (int)px - (int)(dx / l * 3), y0 + (int)py - (int)(dy / l * 3), 6, C_CREAM);
    disc(x0 - (int)px - (int)(dx / l * 3), y0 - (int)py - (int)(dy / l * 3), 6, C_CREAM);
    disc(x1 + (int)px + (int)(dx / l * 3), y1 + (int)py + (int)(dy / l * 3), 6, C_CREAM);
    disc(x1 - (int)px + (int)(dx / l * 3), y1 - (int)py + (int)(dy / l * 3), 6, C_CREAM);
}
static void skull(int cx, int cy)
{
    int k;
    bone(cx - 60, cy + 14, cx + 60, cy + 78);           /* the crossed bones, under the skull */
    bone(cx + 60, cy + 14, cx - 60, cy + 78);
    disc(cx, cy, 30, C_CREAM);                          /* the skull */
    rectfill(cx - 17, cy + 18, 35, 18, C_CREAM);
    disc(cx - 11, cy + 2, 8, C_BLACK); disc(cx + 11, cy + 2, 8, C_BLACK);
    tri(cx, cy + 11, cx - 5, cy + 20, cx + 5, cy + 20, C_BLACK);
    for (k = -12; k <= 12; k += 6) line(cx + k, cy + 27, cx + k, cy + 35, C_BLACK);
}
static void plane(int x, int y)
{
    rectfill(x - 9, y - 1, 19, 3, C_CREAM);         /* wings */
    rectfill(x - 1, y - 6, 3, 14, C_CREAM);         /* fuselage */
    rectfill(x - 4, y + 6, 9, 2, C_CREAM);          /* tail */
}
static void dagger(int x, int y)
{
    tri(x - 2, y - 2, x + 2, y - 2, x, y - 14, C_CREAM);   /* blade */
    rectfill(x - 6, y - 2, 13, 2, C_CREAM);         /* guard */
    rectfill(x - 1, y, 3, 6, C_BRASS + 5);          /* grip */
}
static void star(int x, int y)
{
    int k;
    for (k = 0; k < 5; k++) {
        double a = k * 1.2566371, b = a + 0.6283185;
        tri(x, y, x + (int)(sin(a) * 8), y - (int)(cos(a) * 8), x + (int)(sin(b) * 3), y - (int)(cos(b) * 3), C_YELLOW);
        tri(x, y, x + (int)(sin(a) * 8), y - (int)(cos(a) * 8), x + (int)(sin(a - 0.6283185) * 3), y - (int)(cos(a - 0.6283185) * 3), C_YELLOW);
    }
}
/* tally bars in columns down one side of the flag: 10 to a column, past 40 smaller, 15 to a column */
static void bars(int x0, int dir, int n, int c)
{
    int i, big = n <= 40, w = big ? 26 : 18, per = big ? 10 : 15, dy = big ? 10 : 7, h = big ? 5 : 4;
    for (i = 0; i < n && i < 6 * per; i++) {
        int col = i / per, row = i % per;
        int x = dir > 0 ? x0 + col * (w + 5) : x0 - col * (w + 5) - w;
        rectfill(x, FY + 16 + row * dy, w, h, c);
    }
}
void jolly_page(void)
{
    static const int lab[5] = {S_jr_k1, S_jr_k2, S_jr_k3, S_jr_k4, S_jr_k5};
    char t[48];
    int i, k, y, x;
    int v[5];
    v[0] = car_jr.merch; v[1] = car_jr.war; v[2] = car_jr.air; v[3] = car_jr.spec + car_ct + sp_count();   /* a dagger for each special operation too (EP 303) */ v[4] = car_jr.bonus;
    page_open();
    pal_set(C_PAGEBG, 10, 14, 34);
    for (y = 0; y < 480; y++) hline(0, 639, y, C_PAGEBG);
    rect(1, 1, 638, 478, C_BRASS + 4);
    text_sh(320 - text_w(S(jr_menu), 2) / 2, 8, S(jr_menu), C_YELLOW, C_BLACK, 2);
    /* the staff (the periscope standard) and the flag, its free end a little wavy */
    rectfill(FX - 10, FY - 6, 6, FH + 40, C_BRASS + 3);
    disc(FX - 7, FY - 8, 5, C_BRASS + 6);
    for (i = 0; i < FW; i++) {
        int w = (int)(sin(i * 0.035) * 5.0 * i / FW);
        vline(FX + i, FY + w, FY + FH + w, i < 2 ? C_DGREY : C_BLACK);
    }
    skull(FX + FW / 2, FY + 116);
    bars(FX + 12, 1, v[0], C_WHITE);
    bars(FX + FW - 12, -1, v[1], C_RED);
    {   /* along the foot: the planes, above them the daggers and the stars; closer when many */
        int room = FW - 40, st, n2 = v[3] + v[4];
        int up = v[2] > 15 ? 18 : 0;    /* 15 planes to a row, a second row above */
        for (k = 0; k < v[2] && k < 30; k++) plane(FX + 24 + (k % 15) * 24, FY + FH - 22 - (k / 15) * 18);
        st = n2 ? (room - (v[3] && v[4] ? 10 : 0)) / n2 : 0; if (st > 20) st = 20;
        x = FX + 24;
        for (k = 0; k < v[3]; k++, x += st) dagger(x, FY + FH - 44 - up);
        if (v[3]) x += 10;
        for (k = 0; k < v[4]; k++, x += st) star(x, FY + FH - 50 - up);
    }
    /* the key with the totals */
    y = FY + FH + 16;
    for (k = 0; k < 5; k++) {
        int ky = y + (k % 3) * 22, kx = k < 3 ? 70 : 350, sy = ky + 6;
        switch (k) {
        case 0: rectfill(kx, sy - 2, 22, 5, C_WHITE); break;
        case 1: rectfill(kx, sy - 2, 22, 5, C_RED); break;
        case 2: plane(kx + 11, sy); break;
        case 3: dagger(kx + 11, sy + 6); break;
        default: star(kx + 11, sy); break;
        }
        sprintf(t, "%s: %d", SI(lab[k]), v[k]);
        text_sh(kx + 32, ky, t, C_CREAM, C_BLACK, 1);
    }
    if (car_cap[0]) text_sh(350 + 32, y + 44, car_cap, C_YELLOW, C_BLACK, 1);
    if (car_tf) {   /* the career's torpedo hit rate (EP 297), rounded down */
        sprintf(t, "%s: %u", S(jr_hit), (unsigned)(car_th * 100UL / car_tf));
        text_sh(350 + 32, y + 66, t, C_CREAM, C_BLACK, 1);
    }
    text_sh(622 - text_w(S(s_space), 2), 452, S(s_space), C_YELLOW, C_BLACK, 2);
    scr_wait();
}
