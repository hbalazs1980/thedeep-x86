/* THE DEEP x86 - guided tours in the training (tour.asm, tourc.asm): the
   first time a view is on screen in a lesson, the game stops and shows its
   parts one by one, a blinking frame round the part and a short text.
   Tours: 0+1 panel, 2 bridge, 3 binoculars, 4 full chart, 5 outside view,
   6 periscope, 7 hydrophone (texts: tools/ep/tours.py). */
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "plat.h"
#include "gen/tours.h"

extern u8 tr_seen;
static u8 tr_last = 0xFF, tr_wait;

/* the PC places of the panel and chart parts (x, y, w, h) */
static const short pan_r[2][6][4] = {
    {{4, 246, 112, 120}, {114, 246, 112, 120}, {224, 246, 112, 120}, {334, 246, 112, 120}, {0, 362, 218, 56}, {216, 362, 228, 56}},
    {{0, 420, 158, 18}, {156, 420, 288, 18}, {0, 437, 444, 22}, {444, 242, 196, 218}, {0, 0, 0, 0}, {0, 0, 0, 0}}};
static const short chart_r[5][4] = {{4, 20, 436, 440}, {462, 24, 176, 164}, {462, 286, 176, 104}, {462, 190, 176, 96}, {0, 460, 640, 20}};

static void unit_rect(int t, int i, int *r)
{
    const short *e = tours[t].u[i].r;
    if (t <= 1) { r[0] = pan_r[t][i][0]; r[1] = pan_r[t][i][1]; r[2] = pan_r[t][i][2]; r[3] = pan_r[t][i][3]; return; }
    if (t == 4) { r[0] = chart_r[i][0]; r[1] = chart_r[i][1]; r[2] = chart_r[i][2]; r[3] = chart_r[i][3]; return; }
    r[0] = e[0] * 8; r[2] = e[1] * 8;                       /* the view: EP 80 bytes x 128 rows */
    r[1] = VIEW_Y + e[2] * 7 / 4; r[3] = e[3] * 7 / 4;
    if (r[1] + r[3] > VIEW_Y + VIEW_H) r[3] = VIEW_Y + VIEW_H - r[1];
}

static u8 *snap;
static void restore(void) { memcpy(fb, snap, SCR_W * SCR_H); gfx_all_dirty(); }

/* one unit -> 0 next, 1 skip (ESC) */
static int show_unit(int t, int i)
{
    const tour_unit *u = &tours[t].u[i];
    int r[4], bx, by, bw, bh, k, on = -1;
    char b[96];
    unit_rect(t, i, r);
    if (t <= 1) { bx = 8; by = VIEW_Y + 4; bw = 624; bh = VIEW_H - 8; }          /* text over the view */
    else if (t == 4) { bx = 8; by = 250; bw = 428; bh = 204; }                 /* over the lower chart */
    else { bx = 8; by = PANEL_Y + 4; bw = 624; bh = PANEL_H - 8; }             /* over the panel */
    if (r[2] && r[1] < by + bh && r[1] + r[3] > by) {                          /* keep the part visible */
        if (t > 1 && t != 4) { by = VIEW_Y + 4; bh = VIEW_H - 8; if (r[1] < VIEW_Y + VIEW_H / 2) { by = PANEL_Y + 4; bh = PANEL_H - 8; } }
    }
    for (;;) {
        int now = (frame_cnt >> 4) & 1;
        if (now != on) {
            int y;
            on = now;
            restore();
            rectfill(bx, by, bw, bh, C_BLACK);
            rect(bx, by, bw, bh, C_BRASS + 4);
            rect(bx + 2, by + 2, bw - 4, bh - 4, C_BRASS + 1);
            y = by + 10;
            text(bx + 14, y, u->title[lang], C_YELLOW, 2);
            y += 26;
            for (k = 0; k < u->n; k++) { text(bx + 14, y, u->ln[k][lang], C_WHITE, 2); y += 20; }
            sprintf(b, "%d%s", i + 1, tour_foot[lang]);
            text(bx + bw - 14 - text_w(b, 2), by + bh - 24, b, C_CREAM, 2);
            if (on && r[2]) {
                rect(r[0], r[1], r[2], r[3], C_YELLOW);
                rect(r[0] + 1, r[1] + 1, r[2] - 2, r[3] - 2, C_YELLOW);
                rect(r[0] + 2, r[1] + 2, r[2] - 4, r[3] - 4, C_BLACK);
            }
        }
        frame_present();
        kbd_edges();
        if (kpress[SC_ESC]) return 1;
        if (kpress[SC_SPACE] || kpress[SC_ENTER]) return 0;
    }
}

static int tour_one(int t)
{
    int i;
    for (i = 0; i < tours[t].n; i++) if (show_unit(t, i)) return 1;
    return 0;
}

void tour_go(int t)
{
    if (!snap) snap = malloc(SCR_W * SCR_H);
    if (!snap) return;
    memcpy(snap, fb, SCR_W * SCR_H);
    if (!tour_one(t) && t == 0) { tr_seen |= 2; tour_one(1); }
    restore();
    force_full = 2;
    panel_inval = 1;
    input_reset();
}

/* from the lesson tick: the tour of the view that is on screen, after ~2 s on it */
void tour_check(void)
{
    int c, bit;
    if (!(tr_seen & 1)) c = 0;
    else if (map_on) c = 4;
    else if (ext_view == 1) c = 5;
    else if (bino) c = 3;
    else if (view_mode != 0) c = 7;
    else if ((sub_depth >> 8) >= 6) c = 6;
    else c = 2;
    if (c != tr_last) { tr_last = c; tr_wait = 0; }
    bit = 1 << c;
    if (tr_seen & bit) return;
    if (++tr_wait < 90) return;
    tr_seen |= bit;
    tour_go(c);
}
