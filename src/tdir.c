/* THE DEEP x86 - own torpedo director (his wish 2026-12-25 "Mindet csinald meg", rules and texts of
   EP BUILD 298).  In the periscope and on the bridge (not binoculars, gun sights, outside view):
   8 = next field (off, TYPE, ANGLE, RANGE, SPEED, ready, off), 9 less, 0 more (held: repeats).
   TYPE / ANGLE / RANGE: two ticks round the view centre as far apart as that ship would look:
   when they fit her, the range is right.  SPEED / ready: a gate at bearing = course -/+ lead,
   sin(lead) = Vt / 45 * sin(angle on the bow): fire when her middle is between the posts.  The ▼
   aiming aid is unchanged.  A torpedo fired with SPEED or ready stores the estimate and the truth
   of the visible enemy nearest to the gate (within 20 degrees) for the torpedo analysis. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "plat.h"
#include "gen/sprites.h"

u8 td_field;                            /* 0 off .. 5 ready; a new mission: off */
static u8 td_type, td_spd = 8;          /* kept while the program runs */
static u16 td_ang = 90, td_rng = 2400;  /* angle 0..350 (0..180 right, 190..350 = 170..10 left) */
static int td_rep;
static const u8 td_ty[5] = {T_FREIGHTER, T_TANKER, T_DESTROYER, T_TORPBOAT, T_ESUB};
static const u8 td_v0[5] = {8, 8, 9, 9, 10};
/* the last director shot of the mission [S]: estimate and truth */
typedef struct { u8 on, e_spd, a_spd, a_type; u16 e_ang, e_rng, a_ang, a_rng; } td_shot_t;
static td_shot_t td_shot;

void td_reset(void) { td_field = 0; memset(&td_shot, 0, sizeof td_shot); }
static int td_where(void)               /* periscope or bridge, no sight */
{
    return !title_mode && !ext_view && !gs_on && cur_shape != VS_BINO && game_mode != GM_TUT;
}
static void step(int d)
{
    switch (td_field) {
    case 1: td_type = (u8)((td_type + 5 + d) % 5); td_spd = td_v0[td_type]; break;
    case 2: td_ang = (u16)((td_ang + 360 + d * 10) % 360); break;
    case 3: { int r = td_rng + d * 200; if (r < 400) r = 400; if (r > 6000) r = 6000; td_rng = (u16)r; } break;
    case 4: { int v = td_spd + d; if (v < 0) v = 0; if (v > 35) v = 35; td_spd = (u8)v; } break;
    }
}
void td_keys(void)
{
    int d = 0;
    if (!td_where()) return;
    if (kpress[SC_8]) td_field = (u8)((td_field + 1) % 6);
    if (kpress[SC_9]) { d = -1; td_rep = 0; } else if (kpress[SC_0]) { d = 1; td_rep = 0; }
    else if (key_down[SC_9] || key_down[SC_0]) {      /* held: repeats after 0.4 s, 8 a second */
        if (++td_rep > 20 && !(td_rep & 3) && td_field >= 1 && td_field <= 4) d = key_down[SC_9] ? -1 : 1;
    }
    if (d && td_field >= 1 && td_field <= 4) step(d);
}
/* the angle on the bow, degrees 0..180, and her side: +1 she moves right */
static int td_aob(int *side) { *side = td_ang <= 180 ? 1 : -1; return td_ang <= 180 ? td_ang : 360 - td_ang; }
/* lead in 16-bit bearing units, signed: + = aim to the right of her */
static s16 td_lead(void)
{
    int side, a = td_aob(&side);
    double s = td_spd / 45.0 * sin(a * M_PI / 180);
    if (s > 1) s = 1;
    return (s16)(side * asin(s) * 32768 / M_PI);
}
static u16 td_gate(void) { return (u16)(sub_head - td_lead()); }   /* she must be there when you fire */

/* the ship's drawn length (render_ship's formula) */
static int td_len(void)
{
    int side, a = td_aob(&side), spr = td_ty[td_type] - 1, h, lf;
    u32 k = (u32)ty_tab[td_ty[td_type] - 1][TY_SIZE] * 812 * (zoom ? 4 : 1);
    h = (int)(k / td_rng); if (h > 90) h = 90; if (h < 1) h = 1; h *= 2;
    lf = abs(sin_a((u8)(a * 256 / 360))); if (lf < 36) lf = 36;
    return h * 3 * spr_w[spr] * lf / (2 * SPR_H * 127);
}

void td_draw(void)
{
    char t[64];
    int side, a;
    if (!td_field || !td_where()) return;
    a = td_aob(&side);
    if (td_field <= 3) {                 /* the size ticks round the view centre */
        int L = td_len() / 2;
        rectfill(320 - L - 1, VYR(HORIZON - 8), 2, 17, C_YELLOW);
        rectfill(320 + L - 1, VYR(HORIZON - 8), 2, 17, C_YELLOW);
    } else {                             /* the gate */
        int x = 320 + ((s16)(td_gate() - view_brg) >> (zoom ? 2 : 4));
        if (x > 8 && x < 632) {
            rectfill(x - 8, VYR(HORIZON - 16), 2, 10, C_YELLOW);
            rectfill(x + 6, VYR(HORIZON - 16), 2, 10, C_YELLOW);
        }
    }
    switch (td_field) {
    case 1: sprintf(t, "%s%s", S(td_tl), SI(S_td_t1 + td_type)); break;
    case 2: sprintf(t, "%s%d%c%s", S(td_al), a, CH_DEG, a == 0 || a == 180 ? "" : side > 0 ? S(td_r) : S(td_l)); break;
    case 3: sprintf(t, "%s%u M", S(td_rl), td_rng); break;
    case 4: sprintf(t, "%s%u%s", S(td_sl), td_spd, S(td_kn)); break;
    default:
        if (td_rng >= 4600) strcpy(t, S(td_far));
        else {
            int ld = (int)lround(fabs(td_lead() * 180.0 / 32768));
            sprintf(t, "%s%d%c%s%u S", S(td_ld), ld, CH_DEG, S(td_ru), (unsigned)((td_rng * 432UL + 5000) / 10000));
        }
    }
    text_sh(320 - text_w(t, 2) / 2, VYR(172), t, C_YELLOW, C_BLACK, 2);
}

/* a torpedo is fired: with SPEED or ready, the estimate and the truth of the visible enemy nearest to the gate */
void td_fire(void)
{
    int i, best = 21, bi = -1;
    u8 g;
    if (td_field < 4 || game_mode == GM_TUT) return;
    g = (u8)(td_gate() >> 8);
    for (i = 0; i < MAX_SHIPS; i++) {
        const u8 *ix = ships[i];
        int d;
        if (!ix[SH_TYPE] || ix[SH_SEEN] != 1 || ix[SH_STATE] == ST_SINK || ty_flag(ix, TF_ALLY)) continue;
        d = abs((s8)(ix[SH_BRG + 1] - g));
        if (d < best) { best = d; bi = i; }
    }
    if (bi < 0) return;
    {
        const u8 *ix = ships[bi];
        int rel = (s8)(ix[SH_HEAD] - ix[SH_BRG + 1]), deg = abs(rel) * 360 / 256;   /* + = she moves right */
        int aob = 180 - deg;
        td_shot.on = 1;
        td_shot.e_ang = td_ang; td_shot.e_rng = td_rng; td_shot.e_spd = td_spd;
        td_shot.a_ang = (u16)(rel >= 0 ? aob : 360 - aob);
        if (td_shot.a_ang == 360) td_shot.a_ang = 0;
        td_shot.a_rng = W16(ix, SH_DIST);
        td_shot.a_spd = (u8)((abs(S16(ix, SH_SPD)) + 128) >> 8);
        td_shot.a_type = ix[SH_TYPE];
    }
}
static void fmt(char *b, const char *pre, u16 ang, u16 rng, u8 spd)
{
    int a = ang <= 180 ? ang : 360 - ang;
    sprintf(b, "%s%d%c%s %u M %u%s", pre, a, CH_DEG, a == 0 || a == 180 ? "" : ang <= 180 ? S(td_r) : S(td_l),
            (rng + 5) / 10 * 10, spd, S(td_kn));
}
/* the analysis page: two lines, or none */
int td_lines(char *e, char *a)
{
    if (!td_shot.on) return 0;
    fmt(e, S(td_est), td_shot.e_ang, td_shot.e_rng, td_shot.e_spd);
    fmt(a, S(td_act), td_shot.a_ang, td_shot.a_rng, td_shot.a_spd);
    return 1;
}
void td_io(FILE *f, int wr)     /* after the career's torpedo totals in a game save */
{
    if (wr) { fwrite(&td_shot, sizeof td_shot, 1, f); return; }
    if (fread(&td_shot, sizeof td_shot, 1, f) != 1) memset(&td_shot, 0, sizeof td_shot);
    td_shot.on = td_shot.on ? 1 : 0;
}
/* test (THEDEEP_TDSET="field type ang rng spd") */
void td_test(const char *s)
{
    int f = 0, ty = 0, a = 90, r = 2400, v = 8;
    sscanf(s, "%d %d %d %d %d", &f, &ty, &a, &r, &v);
    td_field = (u8)f; td_type = (u8)(ty % 5); td_ang = (u16)(a % 360); td_rng = (u16)r; td_spd = (u8)v;
}
