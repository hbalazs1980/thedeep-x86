/* THE DEEP x86 - torpedo analysis (his wish 2026-12-25, rules and texts of EP BUILD 297):
   every shot of the mission is followed while it runs; the ship that comes nearest to it
   (within 510 m; not a friend, not a submerged submarine, not one already sinking) is noted
   at each new nearest point with the run so far, the angle between the courses (0..90) and
   the side of her bow.  After the replay a page lists the last 8 shots, with the mission's
   and the career's torpedoes and hits.  A hit = it exploded; a dud only counts as fired. */
#include <string.h>
#include <stdio.h>
#include "game.h"

#define TQ_N 64
typedef struct { u8 type, out, ang, ahead; u16 near, run; } tq_rec;
static tq_rec tq[TQ_N];
static u16 tq_fired, tq_hits;           /* [S] this mission */
static s8 tq_slot[MAX_TORP];            /* [S] record of each torpedo in flight, -1 none */
u16 car_tf, car_th;                     /* [S] career: torpedoes fired, hits (every try) */
enum { TO_RUN, TO_HITF, TO_DUD, TO_MISS, TO_NONE, TO_SHORE, TO_UNDER, TO_SUNK, TO_WILD };

void tq_reset(void)
{
    memset(tq, 0, sizeof tq);
    memset(tq_slot, -1, sizeof tq_slot);
    tq_fired = tq_hits = 0;
}
static tq_rec *rec(int slot) { int k = tq_slot[slot]; return k < 0 ? NULL : &tq[k % TQ_N]; }

void tq_fire(int slot)
{
    tq_rec *r;
    if (game_mode == GM_TUT) return;
    r = &tq[tq_fired % TQ_N];
    memset(r, 0, sizeof *r);
    r->near = 0xFFFF;
    tq_slot[slot] = (s8)(tq_fired % TQ_N);
    tq_fired++;
}
/* every move of torpedo slot ix: the nearest ship so far */
void tq_track(int slot, const u8 *ix)
{
    tq_rec *r = rec(slot);
    int i, best = -1;
    u16 bd = 511;
    if (!r) return;
    for (i = 0; i < MAX_SHIPS; i++) {
        const u8 *iy = ships[i];
        int t = iy[SH_TYPE];
        u16 d;
        if (!t || iy[SH_STATE] == ST_SINK || ty_flag(iy, TF_ALLY)) continue;
        if (t == T_ESUB ? iy[SH_LOST] != 0 : (t >= T_ALLYSUB && t != T_HOSP)) continue;
        d = approx_dist(dsub(OX(iy), OX(ix)), dsub(OY(iy), OY(ix)));
        if (d < bd) { bd = d; best = i; }
    }
    if (best < 0 || bd >= r->near) return;
    {
        const u8 *iy = ships[best];
        int a = (u8)(ix[8] - iy[SH_HEAD]), b;
        u16 brg = atan2_16(dsub(OX(ix), OX(iy)), dsub(OY(ix), OY(iy)));    /* her bearing to the torpedo */
        a = a * 360 / 256; if (a > 180) a = 360 - a; if (a > 90) a = 180 - a;
        b = (u8)((brg >> 8) - iy[SH_HEAD]); if (b > 128) b = 256 - b;
        r->near = bd; r->type = iy[SH_TYPE]; r->ang = (u8)a; r->ahead = b < 64;
        r->run = 4570 - W16(ix, 9);
    }
}
/* the end of torpedo slot: how (TO_*) */
void tq_end(int slot, int how, const u8 *ix)
{
    tq_rec *r = rec(slot);
    tq_slot[slot] = -1;
    if (!r) return;
    if (how == TO_HITF || how == TO_SUNK) tq_hits++;
    if (how == TO_MISS) {
        if (ix[11] & 16) how = TO_UNDER;
        else if (ix[11] & 2) how = TO_WILD;
        else if (r->near == 0xFFFF) how = TO_NONE;
    }
    r->out = (u8)how;
}
void tq_career(void) { if (game_mode == GM_CAREER) { car_tf += tq_fired; car_th += tq_hits; } }
int tq_any(void) { return tq_fired > 0; }

void tq_io(FILE *f, int wr)     /* after the weather in a game save */
{
    if (wr) { fwrite(tq, sizeof tq, 1, f); fwrite(&tq_fired, 2, 1, f); fwrite(&tq_hits, 2, 1, f); fwrite(tq_slot, sizeof tq_slot, 1, f); return; }
    if (fread(tq, sizeof tq, 1, f) != 1 || fread(&tq_fired, 2, 1, f) != 1 || fread(&tq_hits, 2, 1, f) != 1 ||
        fread(tq_slot, sizeof tq_slot, 1, f) != 1) { tq_reset(); return; }
    { int i; for (i = 0; i < MAX_TORP; i++) if (tq_slot[i] >= TQ_N || tq_slot[i] < -1) tq_slot[i] = -1; }
}
/* test (THEDEEP_TQFAKE=n): n made-up shots of every outcome, for the page layout */
void tq_fake(int n)
{
    static const u8 ty[6] = {T_FREIGHTER, T_TANKER, T_DESTROYER, T_TORPBOAT, T_HOSP, T_ESUB};
    int k;
    tq_reset();
    for (k = 0; k < n; k++) {
        tq_rec *r = &tq[k % TQ_N];
        r->type = ty[k % 6]; r->out = (u8)(k % 9); r->near = (u16)(40 + k * 37 % 400);
        r->run = (u16)(600 + k * 211 % 3000); r->ang = (u8)(k * 23 % 91); r->ahead = k & 1;
        if (r->out == TO_NONE) r->near = 0xFFFF;
        if (r->out == TO_HITF || r->out == TO_SUNK) tq_hits++;
        tq_fired++;
    }
}
void tqc_io(FILE *f, int wr)    /* the career totals: after the Jolly Roger in THEDEEP.CAR and the saves */
{
    if (wr) { fwrite(&car_tf, 2, 1, f); fwrite(&car_th, 2, 1, f); fwrite(&car_ct, 1, 1, f); fwrite(&car_sp, 1, 1, f); return; }
    if (fread(&car_tf, 2, 1, f) != 1 || fread(&car_th, 2, 1, f) != 1) car_tf = car_th = 0;
    if (fread(&car_ct, 1, 1, f) != 1) car_ct = 0;   /* coast targets destroyed (EP 298); older files: none */
    if (fread(&car_sp, 1, 1, f) != 1) car_sp = 0;   /* special operations done (EP 303); older files: none */
    car_ct &= 127; car_sp &= 63;
}

static void totals(char *b, const char *pre, u16 f, u16 h)
{
    sprintf(b, "%s%u%s%u (%u%%)", pre, f, S(tq_h), h, f ? (unsigned)(h * 100UL / f) : 0);
}
#define TQ_XRUN 448   /* right edge of the run column (px) */
#define TQ_XANG 592   /* right edge of the angle column */
static void rtext(int row, int xr, const char *s) { text(xr - text_w(s, 2), scr_row_y(row), s, C_YELLOW, 2); }

void tq_page(void)
{
    static const int tn[10] = {0, S_tq_n1, S_tq_n2, S_tq_n3, S_tq_n4, 0, 0, 0, S_tq_n8, S_tq_n9};
    char b[64];
    int k, first, n, row, sp, tdl;
    if (!tq_fired || game_mode == GM_TUT) return;
    scr_open(0);
    scr_ctext(0, 2, S(tq_t));
    totals(b, S(tq_f), tq_fired, tq_hits);
    scr_text(2, 1, 1, b);
    {   /* the font is proportional: the three column titles go to the column edges */
        char w[3][24]; int nw;
        nw = sscanf(S(tq_c), "%23s %23s %23s", w[0], w[1], w[2]);
        if (nw == 3) { scr_text(4, 4, 2, w[0]); rtext(4, TQ_XRUN, w[1]); rtext(4, TQ_XANG, w[2]); }
    }
    {   /* with the director's estimate under the list: the last 7 */
        char e[64], a[64];
        int mx = (tdl = td_lines(e, a)) ? 7 : 8;
        n = tq_fired < mx ? tq_fired : mx;
    }
    first = tq_fired - n;
    sp = n <= (tdl ? 4 : 5) ? 3 : 2;
    row = sp == 3 ? 6 : 5;
    for (k = first; k < (int)tq_fired; k++) {
        const tq_rec *r = &tq[k % TQ_N];
        int hit = r->out == TO_HITF || r->out == TO_SUNK;
        sprintf(b, "%d.", k + 1);
        rtext(row, 48, b);
        if (r->near != 0xFFFF && r->type < 10 && tn[r->type]) {
            scr_text(row, 4, 2, SI(tn[r->type]));
            sprintf(b, "%u", r->run); rtext(row, TQ_XRUN, b);
            sprintf(b, "%u%c", r->ang, CH_DEG); rtext(row, TQ_XANG, b);
        }
        if (r->out == TO_MISS) {
            int half = r->type < T_DESTROYER || r->type == T_HOSP ? 70 : r->type == T_DESTROYER ? 45 : 35, m;
            const char *side;
            if (r->ang < 30) { m = r->near; side = S(tq_s2); }
            else { m = r->near - half; side = r->ahead ? S(tq_s0) : S(tq_s1); }
            m = (m + 5) / 10 * 10; if (m < 10) m = 10;
            sprintf(b, "%s%d%s", S(tq_o3), m, side);
        } else {
            static const int on[9] = {S_tq_o0, S_tq_o1, S_tq_o2, S_tq_o3, S_tq_o4, S_tq_o5, S_tq_o6, S_tq_o7, S_tq_o8};
            strcpy(b, SI(on[r->out < 9 ? r->out : 0]));
        }
        scr_text(row + 1, 4, hit ? 3 : 1, b);
        row += sp;
    }
    {   /* the torpedo director's last estimate against the truth (EP 298) */
        char e[64], a[64];
        int td = td_lines(e, a);
        if (td) { scr_text(19, 1, 2, e); scr_text(20, 1, 1, a); }
        if (game_mode == GM_CAREER) { totals(b, S(tq_k), car_tf, car_th); scr_text(22, 1, 1, b); }
    }
    scr_ctext(24, 2, S(s_space));
    scr_wait();
    scr_close();
}
