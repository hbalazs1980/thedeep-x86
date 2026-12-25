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
        fread(&rp_min, 2, 1, f) != 1 || fread(&rp_step, 2, 1, f) != 1 ||
        fread(rp_trk, sizeof rp_trk[0], n, f) != n || fread(rp_evs, sizeof rp_evs[0], ne, f) != ne) {
        rp_reset(); mis_seed = 0;
        return;
    }
    if (!rp_step) rp_step = 1;      /* an empty track (none drawn yet): the rest of the save stays in step */
    rp_n = n; rp_ne = ne;
    if (fread(&mis_seed, 2, 1, f) != 1) mis_seed = 0;
}

/* test (manual picture): THEDEEP_RPDEMO = a made-up patrol out of the harbour: out to
   the convoy route, an attack with two merchants and an escort sunk, depth charges,
   a plane shot down on the way home */
void rp_demo(void)
{
    static const short wp[][3] = {      /* dx, dy (m from the start), event at the point */
        {0, 0, 0}, {2500, -2500, 0}, {6000, -9000, 0}, {9000, -16000, 0}, {14000, -21000, 0},
        {17000, -24500, RPE_TORP}, {17300, -24900, RPE_MERCH}, {17600, -25300, RPE_TORP},
        {17900, -25600, RPE_MERCH}, {18500, -26500, RPE_MAIN}, {19500, -27000, RPE_HIT},
        {20800, -26000, RPE_TORP}, {21200, -25600, RPE_WAR}, {22500, -24000, 0},
        {19000, -18000, 0}, {15000, -12000, RPE_PLANE}, {9000, -6000, 0}, {3000, -2000, 0}, {0, 0, 0}};
    int i, k, n = sizeof wp / sizeof wp[0];
    u16 x0 = sub_x, y0 = sub_y;
    rp_reset();
    for (i = 1; i < n; i++) {
        int dx = wp[i][0] - wp[i - 1][0], dy = wp[i][1] - wp[i - 1][1];
        int d = (dx < 0 ? -dx : dx) + (dy < 0 ? -dy : dy), steps = d / 220 + 1;
        for (k = 1; k <= steps; k++) {
            sub_x = (u16)(x0 + wp[i - 1][0] + dx * k / steps + ((k * 37) % 7 - 3) * 20);
            sub_y = (u16)(y0 + wp[i - 1][1] + dy * k / steps);
            rp_tick();
        }
        if (wp[i][2]) rp_event(wp[i][2], sub_x, sub_y, wp[i][2] == RPE_WAR ? T_DESTROYER : T_FREIGHTER);
    }
    sub_x = x0; sub_y = y0;
}
