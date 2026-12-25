/* THE DEEP x86 - the briefing officer (brief.asm): the painted briefing room,
   the officer talks (mouth patches) while his orders are typed out below,
   he blinks now and then, the stirring march plays.  SPACE / ENTER shows the
   whole text at once, a second press goes on; ESC = back to the main menu. */
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "plat.h"
#include "gen/pics.h"
#include "gen/bins.h"

#define BR_Y0    0              /* picture top */
#define BR_TY    310            /* title row */
#define BR_LY    344            /* first text row */
#define BR_LH    19
#define BR_MAXL  7
#define BR_W     604            /* text width in pixels */
#define CPS      32             /* typed characters per second */

static char br_line[BR_MAXL][128];
static int br_n;
static u8 *br_save[OFF_NPATCH];

/* the EP lines are cut for a 38-column screen ("PA-" / "RANCSNOKA"): join them
   into one paragraph, then wrap again for the proportional font */
static void reflow(const char *src)
{
    static char para[1024];
    char word[128];
    int pl = 0, wl;
    const char *s = src, *p;
    br_n = 0;
    while (*s && pl < (int)sizeof para - 64) {
        int n = strlen(s);
        memcpy(para + pl, s, n);
        pl += n;
        if (pl > 1 && para[pl - 1] == '-' && para[pl - 2] != ' ') pl--;   /* word broken in two */
        else para[pl++] = ' ';
        s += n + 1;
        if ((u8)*s == 0xFF) break;             /* end of this briefing */
    }
    para[pl] = 0;
    br_line[0][0] = 0;
    p = para;
    while (*p && br_n < BR_MAXL) {
        while (*p == ' ') p++;
        if (!*p) break;
        for (wl = 0; p[wl] && p[wl] != ' ' && wl < 120; wl++) word[wl] = p[wl];
        word[wl] = 0;
        {
            char tryl[1200];
            int ll = strlen(br_line[br_n]);
            snprintf(tryl, sizeof tryl, "%s%s%s", br_line[br_n], ll ? " " : "", word);
            if (ll && text_w(tryl, 2) > BR_W) {
                if (++br_n >= BR_MAXL) break;
                strcpy(br_line[br_n], word);
            } else if (strlen(tryl) < sizeof br_line[0]) strcpy(br_line[br_n], tryl);
        }
        p += wl;
    }
    if (br_n < BR_MAXL && br_line[br_n][0]) br_n++;
}

static void patch(int i, int on)
{
    int x = off_patch_box[i][0], y = off_patch_box[i][1] + BR_Y0, w = off_patch_box[i][2], h = off_patch_box[i][3], r;
    const u8 *src = on ? off_patch[i] : br_save[i];
    for (r = 0; r < h; r++) memcpy(fb + (y + r) * SCR_W + x, src + r * w, w);
    gfx_dirty(y, y + h);
}

/* mouth 0 closed, 1 half open, 2 open (patches 0 and 1 share the mouth); eyes shut = patch 2 */
static int mouth_cur = -1, eyes_cur = -1;
static void face(int mouth, int shut)
{
    if (mouth != mouth_cur) {
        patch(0, 0); patch(1, 0);
        if (mouth) patch(mouth - 1, 1);
        mouth_cur = mouth;
        eyes_cur = -1;              /* the mouth boxes may touch the eye box */
    }
    if (shut != eyes_cur) { patch(2, shut); eyes_cur = shut; }
}

static void draw_glyphs(int li, int from, int to)
{
    /* characters from..to-1 of line li (counted in glyphs) */
    const char *s = br_line[li];
    char buf[8];
    int k = 0, x = 18, y = BR_LY + li * BR_LH;
    while (*s && k < to) {
        const char *s0 = s;
        int n;
        glyph_code(&s);
        n = s - s0;
        memcpy(buf, s0, n);
        buf[n] = 0;
        if (k >= from) { text(x + 1, y + 1, buf, C_BLACK, 2); text(x, y, buf, C_CREAM, 2); }
        x += text_w(buf, 2);
        k++;
    }
}

/* id: index into brief_tab (career 0..34, free, random, lessons) -> 0 go on, 1 ESC */
int brief_officer_t(const char *txt);
int brief_officer(int id) { return brief_officer_t((const char *)brief_tab[lang][id]); }
int brief_officer_t(const char *txt)
{
    const char *title = txt, *date = txt + strlen(txt) + 1, *body = date + strlen(date) + 1;
    int i, total = 0, shown = 0, y;
    int len[BR_MAXL];
    u32 t0, blink_at, blink_end = 0;
    int prompt = 0;

    reflow(body);
    page_open();
    pic_show(PIC_OFFICER, BR_Y0);
    for (y = BR_Y0 + PIC_H; y < 480; y++) hline(0, 639, y, (y & 1) ? C_PAGEBG : C_PAGEBG + 1);
    pal_set(C_PAGEBG, 10, 14, 34);
    pal_set(C_PAGEBG + 1, 12, 17, 40);
    hline(0, 639, BR_Y0 + PIC_H, C_BRASS + 2);
    hline(12, 627, BR_LY - 8, C_BRASS + 4);
    rect(1, 1, 638, 478, C_BRASS + 4);
    text_sh(18, BR_TY, title, C_YELLOW, C_BLACK, 2);
    if (18 + text_w(title, 2) + 16 <= 622 - text_w(date, 2)) text_sh(622 - text_w(date, 2), BR_TY, date, C_CREAM, C_BLACK, 2);
    else text_sh(622 - text_w(date, 1), BR_TY + 4, date, C_CREAM, C_BLACK, 1);   /* a long title: the place in the small font, no overlap */
    for (i = 0; i < OFF_NPATCH; i++) {
        int x = off_patch_box[i][0], yy = off_patch_box[i][1] + BR_Y0, w = off_patch_box[i][2], h = off_patch_box[i][3], r;
        br_save[i] = malloc(w * h);
        for (r = 0; r < h; r++) memcpy(br_save[i] + r * w, fb + (yy + r) * SCR_W + x, w);
    }
    mouth_cur = eyes_cur = -1;
    for (i = 0; i < br_n; i++) { len[i] = text_len(br_line[i]); total += len[i]; }
    music_play(TUNE_BRIEF);
    t0 = plat_ms();
    blink_at = t0 + 1800;
    for (;;) {
        u32 now = plat_ms();
        int want = (int)((now - t0) * CPS / 1000), talking = 0, ret = -1;
        kbd_edges();
        if (kpress[SC_ESC]) ret = 1;
        else if (kpress[SC_SPACE] || kpress[SC_ENTER]) {
            if (shown < total) want = total; else ret = 0;
        }
        if (want > total) want = total;
        if (want > shown) {                     /* type the new characters */
            int a = 0, li;
            for (li = 0; li < br_n; li++) {
                int lo = shown - a, hi = want - a;
                if (hi > 0 && lo < len[li]) draw_glyphs(li, lo < 0 ? 0 : lo, hi > len[li] ? len[li] : hi);
                a += len[li];
            }
            shown = want;
        }
        if (shown < total) {                    /* he speaks while the text runs */
            static const u8 seq[6] = {1, 2, 2, 1, 0, 1};
            talking = seq[(now / 70) % 6];
            {   /* closed between words */
                int a = 0, li;
                for (li = 0; li < br_n; li++) {
                    if (shown - a < len[li]) {
                        const char *s = br_line[li];
                        int k = 0;
                        while (*s && k < shown - a) { glyph_code(&s); k++; }
                        if (*s == ' ' || (k > 0 && s[-1] == ',')) talking = 0;
                        break;
                    }
                    a += len[li];
                }
            }
        }
        if (now >= blink_at) { blink_end = now + 130; blink_at = now + 2200 + rnd16() % 3200; }
        face(talking, now < blink_end);
        {   /* the prompt blinks once the text is complete */
            int pr = shown >= total && ((now / 500) & 1) == 0;
            if (pr != prompt) {
                if (pr) text_sh(622 - text_w(S(s_space), 2), 282, S(s_space), C_YELLOW, C_BLACK, 2);
                else pic_show_rows(PIC_OFFICER, BR_Y0, 280, 302);
                prompt = pr;
            }
        }
        frame_present();
        if (ret >= 0) {
            for (i = 0; i < OFF_NPATCH; i++) { free(br_save[i]); br_save[i] = 0; }
            return ret;
        }
    }
}
