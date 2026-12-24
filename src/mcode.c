/* THE DEEP x86 - mission codes for the random mission (his wish 2026-12-24, format shared
   with the EP and the Amiga): 4 characters of ABCDEFGHJKLMNPQRSTUVWXYZ23456789 carry
   20 bits, the first character the highest five: bits 0-15 the seed, bits 16-19 a check
   (the seed's four nibbles XORed, XOR 5).  The seed fixes the mission, the weather and
   the convoy; the difficulty is not in the code.  A code is not portable to the EP or
   the Amiga: their generators differ (the manual says so). */
#include <string.h>
#include "game.h"

static const char mc_abc[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
u16 mis_seed;                   /* the random mission's seed, 0 = none (career, free patrol, training) */
static int mc_check(u16 s) { return ((s ^ s >> 4 ^ s >> 8 ^ s >> 12) & 15) ^ 5; }
void mc_encode(u16 seed, char *out)
{
    u32 v = (u32)mc_check(seed) << 16 | seed;
    out[0] = mc_abc[v >> 15 & 31]; out[1] = mc_abc[v >> 10 & 31];
    out[2] = mc_abc[v >> 5 & 31]; out[3] = mc_abc[v & 31]; out[4] = 0;
}
/* -> 1 and the seed for a valid code */
static int mc_decode(const int *ix, u16 *seed)
{
    u32 v = (u32)ix[0] << 15 | (u32)ix[1] << 10 | (u32)ix[2] << 5 | (u32)ix[3];
    if ((int)(v >> 16) != mc_check((u16)v)) return 0;
    *seed = (u16)v;
    return 1;
}
static int mc_key(void)         /* the code character of the key pressed, -1 none */
{
    static const char row1[] = "QWERTYUIOP", row2[] = "ASDFGHJKL", row3[] = "ZXCVBNM";
    int sc;
    for (sc = 0; sc < 128; sc++) {
        char c = 0;
        const char *p;
        if (!kpress[sc]) continue;
        if (sc >= SC_Q && sc < SC_Q + 10) c = row1[sc - SC_Q];
        else if (sc >= SC_A && sc < SC_A + 9) c = row2[sc - SC_A];
        else if (sc >= SC_Z && sc < SC_Z + 7) c = row3[sc - SC_Z];
        else if (sc >= SC_1 && sc <= SC_9) c = '1' + sc - SC_1;
        if (kb_hu && c == 'Y') c = 'Z'; else if (kb_hu && c == 'Z') c = 'Y';
        if (c && (p = strchr(mc_abc, c))) return (int)(p - mc_abc);
    }
    return -1;
}
/* the code of the mission now played, with the difficulty, for the orders and debriefing pages */
const char *mc_line(void)
{
    static char b[48];
    char c[5];
    static const int dn[3] = {S_s_diff0, S_s_diff1, S_s_diff2};
    if (game_mode != GM_RAND || !mis_seed) return NULL;
    mc_encode(mis_seed, c);
    snprintf(b, sizeof b, "%s%s  %s", S(mc_lab), c, SI(dn[difficulty % 3]));
    return b;
}
/* RANDOM MISSION: a page with a fresh code; another may be typed over it.  SPACE starts
   (the seed is set: mis_seed and the generator), ESC back -> 0 */
int mcode_page(void)
{
    int ix[4], pos = 0, bad = 0, i, k;
    char c[5];
    u16 s = (u16)(rnd16() ^ plat_us() ^ frame_cnt * 40503u);
    if (getenv("THEDEEP_MCODE")) s = (u16)strtol(getenv("THEDEEP_MCODE"), NULL, 0);   /* test: a fixed fresh seed */
    mc_encode(s, c);
    for (i = 0; i < 4; i++) ix[i] = (int)(strchr(mc_abc, c[i]) - mc_abc);
    for (;;) {
        int x0 = 320 - 2 * 44;
        scr_open(0);
        scr_ctext(2, 2, S(mc_title));
        scr_ctext(7, 1, S(mc_code));
        rectfill(x0 - 10, scr_row_y(9) - 8, 4 * 44 + 20, 46, C_DGREY);
        for (i = 0; i < 4; i++) {
            char t[2] = {mc_abc[ix[i]], 0};
            text_ctr(x0 + i * 44 + 22, scr_row_y(9), t, C_YELLOW, 3);
            hline(x0 + i * 44 + 6, x0 + i * 44 + 38, scr_row_y(9) + 32, i == pos ? C_WHITE : C_GREY);
        }
        if (bad) scr_ctext(13, 3, S(mc_bad));
        scr_ctext(16, 1, S(mc_help1));
        scr_ctext(17, 1, S(mc_help2));
        scr_ctext(23, 2, S(mc_keys));
        for (;;) {
            frame_present();
            kbd_edges();
            if (kpress[SC_ESC]) { scr_close(); return 0; }
            if (kpress[SC_SPACE] || kpress[SC_ENTER] || kpress[SC_KPENTER]) {
                u16 seed;
                if (mc_decode(ix, &seed)) {
                    scr_close();
                    mis_seed = seed;
                    rnd_state = seed ? seed : 0x5A3C;
                    return 1;
                }
                bad = 1; break;
            }
            if ((k = mc_key()) >= 0) { ix[pos] = k; if (pos < 3) pos++; bad = 0; break; }
            if (kpress[SC_UP] || kpress[SC_DOWN]) { ix[pos] = (ix[pos] + (kpress[SC_UP] ? 1 : 31)) & 31; bad = 0; break; }
            if (kpress[SC_RIGHT]) { if (pos < 3) pos++; break; }
            if (kpress[SC_LEFT] || kpress[SC_BKSP]) { if (pos > 0) pos--; break; }
        }
    }
}
