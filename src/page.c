/* THE DEEP x86 - full-screen pages (screen.asm): 40 x 25 text grid at 2x scale */
#include <string.h>
#include "game.h"
#include "plat.h"
#include "gen/pics.h"

u8 pic_on;
static int pic_rows;          /* rows 0..pic_rows-1 hold a picture */
int scr_xk = -1;              /* the key that opened the page closes it too */
static const u8 scr_col[4] = {C_BLACK, C_WHITE, C_YELLOW, C_RED};

int scr_row_y(int row)
{
    if (pic_rows && row >= pic_rows) return PIC_Y0 + PIC_H + 6 + (row - pic_rows) * (480 - PIC_Y0 - PIC_H - 8) / (25 - pic_rows);
    return 4 + row * 19;
}
static void page_bg(int y0)
{
    int y, c = y0 ? C_PAGEBG : C_PANEL;    /* under a picture: colours the picture does not use */
    if (y0) { pal_set(C_PAGEBG, 10, 14, 34); pal_set(C_PAGEBG + 1, 16, 22, 48); }
    for (y = y0; y < 480; y++) hline(0, 639, y, c);
}
/* n_pic: 0 text page, else a picture (PIC_*) + 1 on top */
void scr_open(int n_pic)
{
    kmap_on = 0;
    engine_vol = 0;
    pic_on = 1;
    cls(C_BLACK);
    palette_init();
    pal_set(C_PANEL, 10, 14, 34);       /* page navy */
    pal_set(C_PANEL + 1, 16, 22, 48);
    pic_rows = 0;
    if (n_pic) {
        pic_show(n_pic - 1, PIC_Y0);
        pic_rows = 19;
        page_bg(PIC_Y0 + PIC_H);
    } else page_bg(0);
    rect(1, 1, 638, 478, C_BRASS + 4);
}
void scr_close(void)
{
    pic_on = 0;
    pic_rows = 0;
    page_close();
    status_bar();
}
void scr_text(int row, int col, int c, const char *s)
{
    text(col * 16, scr_row_y(row), s, scr_col[c & 3], 2);
}
void scr_ctext(int row, int c, const char *s)
{
    text(320 - text_w(s, 2) / 2, scr_row_y(row), s, scr_col[c & 3], 2);
}
/* small text (1x) for long lines */
void scr_text1(int row, int col8, int c, const char *s) { text(col8 * 8, scr_row_y(row) + 4, s, scr_col[c & 3], 1); }
/* -> 0 SPACE / ENTER / fire, 1 ESC or the page's own key */
int scr_wait(void)
{
    for (;;) {
        frame_present();
        kbd_edges();
        if (kpress[SC_ESC]) return 1;
        if (scr_xk >= 0 && kpress[scr_xk]) return 1;
        if (kpress[SC_SPACE] || kpress[SC_ENTER]) return 0;
    }
}
