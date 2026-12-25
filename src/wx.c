/* THE DEEP x86 - changing weather (his wish 2026-12-25, rules of EP BUILD 296 wxch.asm).
   First look 90 game minutes after the start, then every 60..187 minutes.  Each look tries
   the sea or the sky first (half and half); if that one stays, the other one tries; at most
   one of them changes, by one step.  Chances in 256ths keep the starting shares (sea
   40/30/20/10 %), about 8 changes in 24 hours.  Fixed weather: lessons, career mission 1, a
   free patrol with a chosen weather.  A random mission draws from its code and the minute,
   so the code fixes the weather to the end.  Told on the message line; the H page shows
   the current weather.  fog: 0 clear, 1 fog, 2 overcast, 3 rain. */
#include <stdlib.h>
#include <stdio.h>
#include "game.h"

static const u8 up_c[4] = {87, 69, 64, 0}, dn_c[4] = {0, 115, 102, 128};
enum { C_FOGC = 20, C_OVC = 51, C_LIFT = 170, C_RAIN = 102, C_CLR = 141, C_DRY = 102 };
static u16 wx_next;             /* [S] game minutes to the next look */
static u16 wx_min;              /* minutes since the start (the random mission's draws) */
static u32 wx_rs;

static int wx_fixed(void)
{
    int c = (mis_rec[MR_CFG] >> 3) & 7;
    if (game_mode == GM_TUT || spec_op) return 1;
    if (game_mode == GM_CAREER && mis_no == 0) return 1;
    if (game_mode == GM_FREE && c >= 1 && c <= 5) return 1;
    return 0;
}
static int R(void)
{
    if (game_mode == GM_RAND && mis_seed) { wx_rs = wx_rs * 1103515245u + 12345; return (wx_rs >> 16) & 255; }
    return rnd() & 255;
}
void wx_reset(void) { wx_next = 90; wx_min = 0; }

static int sea_try(void)
{
    int q = R();
    if (q < up_c[sea_state]) {
        if (sea_state == 1 && fog == 1) { fog = 0; return 2; }   /* the fog lifts instead */
        sea_state++;
        if (sea_state == 3 && fog == 0) fog = 2;
        return 1;
    }
    if (q - up_c[sea_state] < dn_c[sea_state]) { sea_state--; return 1; }
    return 0;
}
static int sky_try(void)
{
    int q = R();
    switch (fog) {
    case 0:
        if (q < C_OVC) { fog = 2; return 2; }
        if (q - C_OVC < C_FOGC && sea_state < 2) { fog = 1; return 2; }
        return 0;
    case 1: if (q < C_LIFT) { fog = 0; return 2; } return 0;
    case 2:
        if (q < C_RAIN) { fog = 3; return 2; }
        if (q - C_RAIN < C_CLR && sea_state < 3) { fog = 0; return 2; }
        return 0;
    default: if (q < C_DRY) { fog = 2; return 2; } return 0;
    }
}
static const char *sky_text(int o, int n)
{
    if (o == 0 && n == 2) return S(wx_s1);
    if (o == 2 && n == 3) return S(wx_s2);
    if (o == 3 && n == 2) return S(wx_s3);
    if (o == 2 && n == 0) return S(wx_s4);
    if (o == 0 && n == 1) return S(wx_s5);
    return S(wx_s6);            /* fog -> clear */
}
/* every game minute (clock_tick) */
void wx_tick(void)
{
    int os, of, r;
    if (title_mode) return;
    if (getenv("THEDEEP_WXSET")) {      /* test: "minute sea fog": that weather at that minute, told as usual */
        int m = 0, ns = 0, nf = 0;
        sscanf(getenv("THEDEEP_WXSET"), "%d %d %d", &m, &ns, &nf);
        if (++wx_min == (u16)m) {
            os = sea_state; of = fog; sea_state = ns; fog = nf; need_pal = 1;
            if (sea_state != os) { static const int u[4] = {0, S_wx_u1, S_wx_u2, S_wx_u3}, d[3] = {S_wx_d0, S_wx_d1, S_wx_d2}; post_msg(SI(sea_state > os ? u[sea_state] : d[sea_state]), 1); }
            else if (fog != of) post_msg(sky_text(of, fog), 1);
        }
        return;
    }
    if (wx_fixed()) return;
    wx_min++;
    if (wx_next && --wx_next) return;
    if (game_mode == GM_RAND && mis_seed) wx_rs = (u32)mis_seed * 0x9E37u ^ (u32)wx_min * 0x2545u;
    wx_next = 60 + (R() & 127);
    if (sea_state > 3) sea_state = 3;
    if (fog > 3) fog = 0;
    if (sea_state == 3 && fog == 0) fog = 2;      /* in a gale a clear sky counts as overcast */
    os = sea_state; of = fog;
    if (R() & 1) { if (!(r = sea_try())) r = sky_try(); }
    else { if (!(r = sky_try())) r = sea_try(); }
    if (!r) return;
    need_pal = 1;
    if (sea_state != os) {
        static const int upt[4] = {0, S_wx_u1, S_wx_u2, S_wx_u3}, dnt[3] = {S_wx_d0, S_wx_d1, S_wx_d2};
        post_msg(SI(sea_state > os ? upt[sea_state] : dnt[sea_state]), 1);
    } else if (fog != of) post_msg(sky_text(of, fog), 1);
}
void wx_io(FILE *f, int wr)     /* after the Jolly Roger in a game save; older saves: 60 minutes */
{
    if (wr) { fwrite(&wx_next, 2, 1, f); fwrite(&wx_min, 2, 1, f); return; }
    if (fread(&wx_next, 2, 1, f) != 1 || fread(&wx_min, 2, 1, f) != 1) { wx_next = 60; wx_min = 0; }
}

/* test (THEDEEP_WXSIM=n): n random 24-hour patrols, share of time per weather and changes a day,
   to compare with the EP model (tesztrobot wxm.py: sea 40/30/20/10 %, about 8 changes) */
void wx_sim(int n)
{
    long t[8] = {0}, ch = 0;
    int k;
    u8 ss = sea_state, fg = fog;
    for (k = 0; k < n; k++) {
        int m = 0, d = 90, q;
        q = rnd() & 255; sea_state = q < 100 ? 0 : q < 180 ? 1 : q < 230 ? 2 : 3;
        q = rnd() & 255; fog = q < 50 ? 3 : q < 90 ? 2 : 0;
        if (!fog && sea_state < 2 && (rnd() & 255) < 26) fog = 1;
        while (m < 1440) {
            int os, of;
            if (d > 1440 - m) d = 1440 - m;
            t[sea_state] += d; t[4 + fog] += d; m += d;
            if (m >= 1440) break;
            if (sea_state == 3 && fog == 0) fog = 2;
            os = sea_state; of = fog;
            if (R() & 1) { if (!sea_try()) sky_try(); } else { if (!sky_try()) sea_try(); }
            ch += os != sea_state || of != fog;
            d = 60 + (R() & 127);
        }
    }
    fprintf(stderr, "sea %.1f %.1f %.1f %.1f  clear %.1f fog %.1f overcast %.1f rain %.1f  changes/day %.1f\n",
            t[0] * 100.0 / (n * 1440.0), t[1] * 100.0 / (n * 1440.0), t[2] * 100.0 / (n * 1440.0), t[3] * 100.0 / (n * 1440.0),
            t[4] * 100.0 / (n * 1440.0), t[5] * 100.0 / (n * 1440.0), t[6] * 100.0 / (n * 1440.0), t[7] * 100.0 / (n * 1440.0), ch / (double)n);
    sea_state = ss; fog = fg;
}
