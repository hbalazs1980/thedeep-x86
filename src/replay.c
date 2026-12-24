/* THE DEEP x86 - the patrol replay (his wish 2026-12-24, with the EP and the Amiga):
   the boat's track and what happened on it are written down during the mission,
   and at its end the chart plays them back fast (chart.c replay_show).

   Track: a point every game minute; when the list is full every second point is
   dropped and the interval doubles, so a mission of any length fits.
   Events: torpedo fired, ship sunk by us, we were hit, plane shot down; with the
   game minute and the place.  Both travel in a save (after the radio log). */
#include <string.h>
#include "game.h"

rp_pt rp_trk[RP_N];
rp_ev rp_evs[RP_EV];
int rp_n, rp_ne;
u16 rp_min, rp_step;            /* game minutes since the start; minutes between two points */

static void rp_point(void)
{
    if (rp_n == RP_N) {         /* full: keep every second point, half the rate from now on */
        int i;
        for (i = 0; i < RP_N / 2; i++) rp_trk[i] = rp_trk[i * 2];
        rp_n = RP_N / 2;
        rp_step *= 2;
    }
    rp_trk[rp_n].x = sub_x;
    rp_trk[rp_n].y = sub_y;
    rp_n++;
}

void rp_reset(void)
{
    rp_n = rp_ne = 0;
    rp_min = 0;
    rp_step = 1;
    rp_point();
}

/* every game minute (clock_tick) */
void rp_tick(void)
{
    if (game_mode == GM_TUT || !rp_n) return;
    rp_min++;
    if (rp_min % rp_step == 0) rp_point();
}

void rp_event(int kind, u16 x, u16 y, int extra)
{
    rp_ev *e;
    if (game_mode == GM_TUT || !rp_n) return;
    if (kind == RPE_HIT && rp_ne) {     /* one mark for a pattern of depth charges or a stick of bombs */
        int i;
        for (i = rp_ne - 1; i >= 0 && rp_min - rp_evs[i].t <= 3; i--)
            if (rp_evs[i].kind == RPE_HIT) return;
    }
    if (rp_ne == RP_EV) { memmove(rp_evs, rp_evs + 1, sizeof rp_evs[0] * (RP_EV - 1)); rp_ne--; }
    e = &rp_evs[rp_ne++];
    e->kind = (u8)kind; e->extra = (u8)extra; e->t = rp_min; e->x = x; e->y = y;
}

void rp_io(FILE *f, int wr)     /* after the radio log; an older save has none: no replay */
{
    u16 n = (u16)rp_n, ne = (u16)rp_ne;
    if (wr) {
        fwrite(&n, 2, 1, f); fwrite(&ne, 2, 1, f); fwrite(&rp_min, 2, 1, f); fwrite(&rp_step, 2, 1, f);
        fwrite(rp_trk, sizeof rp_trk[0], n, f); fwrite(rp_evs, sizeof rp_evs[0], ne, f);
        fwrite(&mis_seed, 2, 1, f);     /* the random mission's code */
        return;
    }
    if (fread(&n, 2, 1, f) != 1 || fread(&ne, 2, 1, f) != 1 || n > RP_N || ne > RP_EV ||
        fread(&rp_min, 2, 1, f) != 1 || fread(&rp_step, 2, 1, f) != 1 || !rp_step ||
        fread(rp_trk, sizeof rp_trk[0], n, f) != n || fread(rp_evs, sizeof rp_evs[0], ne, f) != ne) {
        rp_reset(); mis_seed = 0;
        return;
    }
    rp_n = n; rp_ne = ne;
    if (fread(&mis_seed, 2, 1, f) != 1) mis_seed = 0;
}
