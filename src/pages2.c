/* THE DEEP x86 - the key redefinition page (keysm.asm) and the L echo
   sounder page (echo.asm) */
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "plat.h"
const char *keys_fmt(const char *s);

#define C_ECHP 240      /* page only: paper bands (no picture on this page) */
#define C_ECHI 242      /* ink: dark, mid, light */

/* ---------------------------------------------------------------- keys */
#define KL_ROWS 18
static int km_sel;
static void keys_list(void)
{
    int i;
    rectfill(4, scr_row_y(2), 632, scr_row_y(21) - scr_row_y(2), C_PANEL);
    for (i = 0; i < N_ACT; i++) {
        int col = i < KL_ROWS ? 0 : 20, row = 3 + (i < KL_ROWS ? i : i - KL_ROWS);
        int x = col * 16 + 8, y = scr_row_y(row);
        char b[16];
        if (i == km_sel) rectfill(x - 4, y - 1, 19 * 16, 18, C_PANEL + 1), rect(x - 4, y - 1, 19 * 16, 18, C_BRASS + 4);
        snprintf(b, sizeof b, "%s", key_name(key_bind[i]));
        text(x, y, b, i == km_sel ? C_WHITE : C_YELLOW, 2);
        text(x + 7 * 16, y + 4, SI(S_ka_0 + i), C_WHITE, 1);
    }
}
static void km_line(int c, const char *s)
{
    rectfill(4, scr_row_y(21), 632, 19, C_PANEL);
    scr_ctext(21, c, s);
}
/* wait for the new key of km_sel; ESC keeps the old one, a key another action
   has is swapped with it */
static void keys_define(void)
{
    int sc, i;
    km_line(3, S(s_kt3));
    while (1) {                                  /* let go of ENTER first */
        int any = 0;
        for (sc = 0; sc < 256; sc++) any |= key_down[sc];
        if (!any) break;
        frame_present();
    }
    for (;;) {
        frame_present();
        kbd_edges();
        if (kpress[SC_ESC]) break;
        for (sc = 1; sc < 256; sc++) {
            const char *n;
            if (!kpress[sc] || sc == SC_ESC) continue;
            n = key_name(sc);
            if (!n || n[0] == '#') continue;          /* no name: cannot be bound */
            for (i = 0; i < N_ACT; i++) if (i != km_sel && key_bind[i] == sc) key_bind[i] = key_bind[km_sel];
            key_bind[km_sel] = sc;
            beep();
            goto done;
        }
    }
done:
    kbd_edges();
    km_line(1, S(s_kt4));
}
void keys_menu(void)
{
    km_sel = 0;
    scr_open(0);
    scr_ctext(1, 2, S(k_title));
    keys_list();
    km_line(1, S(s_kt4));
    scr_ctext(22, 2, S(s_kt1));
    scr_ctext(23, 2, S(s_kt2));
    for (;;) {
        int s = km_sel;
        frame_present();
        kbd_edges();
        if (kpress[SC_UP]) s = s ? s - 1 : N_ACT - 1;
        else if (kpress[SC_DOWN]) s = s + 1 < N_ACT ? s + 1 : 0;
        else if (kpress[SC_LEFT]) { if (s >= KL_ROWS) s -= KL_ROWS; }
        else if (kpress[SC_RIGHT]) { if (s + KL_ROWS < N_ACT) s += KL_ROWS; }
        else if (kpress[SC_F1]) { key_reset(); beep(); keys_list(); }
        else if (kpress[SC_ESC]) break;
        else if (kpress[SC_ENTER] || kpress[SC_SPACE]) { beep(); keys_define(); keys_list(); }
        if (s != km_sel) { km_sel = s; keys_list(); }
    }
    beep();
    key_save();
    scr_close();
}

/* ---------------------------------------------------------------- echo sounder */
/* the paper trace of the Type 758N recorder: 0..250 m, the seabed a dark smear,
   our own depth a blue line, sampled every 8 game seconds while it is on */
#define EX0 64
#define EX1 576
#define EY0 134
#define ESC_Y(m) (EY0 + (m) * 246 / 256)       /* 50 m = 48 lines */
static void ech_hdr(void)
{
    char b[48];
    rectfill(4, scr_row_y(2), 632, scr_row_y(4) - scr_row_y(2), C_PANEL);
    scr_ctext(2, echo_on ? 1 : 3, SI(echo_on ? S_e_1 : S_e_2));
    if (!echo_on) return;
    scr_text(3, 2, 1, SI(S_e_3));
    sprintf(b, "%3d M", floor_d);
    text(10 * 16, scr_row_y(3), b, C_WHITE, 2);
    scr_text(3, 18, 1, SI(S_e_4));
    sprintf(b, "%3d M", floor_d > (sub_depth >> 8) ? floor_d - (sub_depth >> 8) : 0);
    text(34 * 16, scr_row_y(3), b, C_WHITE, 2);
}
static void ech_paper(void)
{
    int k, y, x;
    /* the paper: warm grey bands, ruled */
    for (y = ESC_Y(0) - 8; y < ESC_Y(250) + 10; y++) hline(EX0, EX1, y, C_ECHP + ((y >> 3) & 1));
    for (k = 0; k <= 5; k++) {
        char b[16];
        y = ESC_Y(k * 50);
        sprintf(b, "%d M", k * 50);
        text(EX0 - 8 - text_w(b, 1), y - 4, b, C_WHITE, 1);
        if (k == 3) { hline(EX0, EX1, y, C_RED); continue; }     /* the 150 m crush line */
        for (x = EX0; x < EX1; x += 4) pset(x, y, C_ECHI + 1);
    }
    if (!echo_n) { scr_ctext(12, 1, SI(S_e_10)); return; }
    {   /* oldest on the left, newest at the right edge, 4 px a sample */
        int i, idx = (echo_pos - echo_n) & (ECHO_N - 1);
        x = EX1 - echo_n * 4;
        for (i = 0; i < echo_n; i++, x += 4, idx = (idx + 1) & (ECHO_N - 1)) {
            int fd = echo_buf[idx * 2], od = echo_buf[idx * 2 + 1], yy;
            int fy = ESC_Y(fd > 250 ? 250 : fd);
            for (yy = 0; yy < 8 && fy + yy < ESC_Y(250) + 10; yy++)              /* the seabed smear */
                hline(x, x + 3, fy + yy, C_ECHI + (yy < 2 ? 0 : yy < 5 ? 1 : 2));
            for (yy = fy + 8; yy < ESC_Y(250) + 10; yy += 2)                       /* the bottom, faintly */
                hline(x + (yy & 2) / 2, x + (yy & 2) / 2, yy, C_ECHI + 2), hline(x + 2 + (yy & 2) / 2, x + 2 + (yy & 2) / 2, yy, C_ECHI + 2);
            yy = ESC_Y(od > 250 ? 250 : od);
            hline(x, x + 3, yy, C_BLUE); hline(x, x + 3, yy + 1, C_BLUE);
        }
    }
}
void echo_show(void)
{
    scr_open(0);
    pal_set(C_ECHP, 222, 214, 192); pal_set(C_ECHP + 1, 210, 202, 180);
    pal_set(C_ECHI, 30, 26, 30); pal_set(C_ECHI + 1, 90, 84, 86); pal_set(C_ECHI + 2, 150, 142, 136);
    scr_ctext(0, 2, SI(S_e_0));
    ech_hdr();
    {   /* the legend, with a swatch of each trace */
        int y = scr_row_y(5) + 2;
        rectfill(80, y + 3, 16, 8, C_ECHI); text(104, y, SI(S_e_5), C_WHITE, 2);
        rectfill(250, y + 6, 16, 3, C_BLUE); text(274, y, SI(S_e_6), C_YELLOW, 2);
        hline(430, 446, y + 7, C_RED); text(454, y, SI(S_e_7), C_RED, 2);
    }
    ech_paper();
    scr_ctext(22, 1, keys_fmt(SI(S_e_9)));
    scr_ctext(24, 1, keys_fmt(SI(S_e_8)));
    while (!scr_wait()) {                       /* SPACE / ENTER switch it */
        echo_on ^= 1;
        echo_cnt = 0;
        ech_hdr();
    }
    scr_close();
}
