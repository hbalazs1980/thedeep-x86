/* THE DEEP x86 - aiming aid (port of aim.asm): a simplified torpedo director.
   For the visible enemy ship nearest to the middle of the periscope / bridge
   view (within 5 km) a small triangle above the horizon marks where to aim
   so that a 45-knot Mk VIII meets her: sin(lead) = Vt / 45 * sin(course - bearing).
   On normal and hard the speed estimate is a little off (fixed per ship). */
#include "game.h"

int aim_best = -1;
u8 *aim_ix;
static u8 *aim_lock;   /* the ship chosen with O */
#define AIM_Y (HORIZON - 30)

void gun_draw(void);

static int aim_cand(u8 *ix)
{
    return ix[SH_TYPE] && ix[SH_SEEN] == 1 && ix[SH_STATE] != ST_SINK && !ty_flag(ix, TF_ALLY) && ix[SH_DIST + 1] < 5000 / 256 + 1;
}

void aim_draw(void)
{
    int i, best = 255, x;
    int32_t lead;
    s8 sg;
    gun_draw();
    u8 *prev = aim_ix;
    aim_best = -1;
    if (!aid_aim || title_mode || cur_shape == VS_BINO) return;
    for (i = 0; i < MAX_SHIPS; i++) {
        u8 *ix = ships[i];
        int d;
        if (!aim_cand(ix)) continue;
        d = (s8)(ix[SH_BRG + 1] - (view_brg >> 8));
        if (d < 0) d = -d;
        if (d >= 21) continue;
        if (ix == prev && gs_on != 1) d >>= 1;    /* the last target counts at half its angle: the mark stays on one
                                        ship and does not hop between two of a convoy (EP 242) */
        if (d >= best) continue;
        best = d;
        aim_best = i;
        aim_ix = ix;
    }
    if (gs_on == 1) aim_lock = 0;           /* the gun sight: always the visible enemy nearest to the hair (EP 298) */
    if (aim_lock && aim_best >= 0) {         /* a ship picked with O stays the target while it is in the window */
        int d = (s8)(aim_lock[SH_BRG + 1] - (view_brg >> 8));
        if (d < 0) d = -d;
        if (aim_cand(aim_lock) && d < 21) { aim_ix = aim_lock; aim_best = (int)((aim_lock - ships[0]) / SH_SIZE); }
        else aim_lock = 0;
    }
    if (kpress[SC_O] && aim_best >= 0) {   /* O: the next ship in the window, in ship-table order, round (EP 243) */
        int k, p0 = prev ? (int)((prev - ships[0]) / SH_SIZE) : -1;
        for (k = 1; k <= MAX_SHIPS; k++) {
            int j = (p0 + k + MAX_SHIPS) % MAX_SHIPS, d;
            u8 *ix = ships[j];
            if (!aim_cand(ix)) continue;
            d = (s8)(ix[SH_BRG + 1] - (view_brg >> 8));
            if (d < 0) d = -d;
            if (d >= 21) continue;
            aim_best = j; aim_ix = ix; aim_lock = ix;
            break;
        }
    }
    if (aim_best < 0) return;
    {
        u8 *ix = aim_ix;
        sg = sin_a(ix[SH_HEAD] - ix[SH_BRG + 1]);
        lead = ((int32_t)(sg < 0 ? -sg : sg) * W16(ix, SH_SPD) >> 8) * 117 >> 6;   /* speed 8.8, not whole knots (EP 242) */
        if (sg < 0) lead = -lead;
        if (difficulty) {   /* estimate error: (-1..2) x difficulty x 0.7 degrees, fixed per ship */
            u8 s = (u8)(aim_best * SH_SIZE + 0x20);
            int e = ((((s >> 3) | (s << 5)) ^ s) & 3) - 1;
            e = (e * (1 << difficulty)) >> 1;
            lead += e * 128;
        }
        lead += W16(ix, SH_BRG);
        x = 320 + ((s16)(u16)(lead - view_brg) >> (zoom ? 2 : 4));
    }
    if (x < 12 || x > 628 || gs_on) return;   /* no torpedo lead mark in the gun / Lewis sights: no torpedo from there (EP 255) */
    {   /* triangle pointing down, dark rim */
        int r;
        for (r = 0; r < 10; r++) {
            int w = 9 - r;
            hline(x - w - 1, x + w + 1, VYR(AIM_Y + r), C_BLACK);
            if (w >= 0 && r < 9) hline(x - w, x + w, VYR(AIM_Y + r), C_YELLOW);
        }
    }
}

void view_overlay(void) { aim_draw(); td_draw(); }
