/* THE DEEP x86 - targets on the coast (his wish 2026-12-25 "Mindet csinald meg", rules and texts of
   EP BUILD 298): three railway viaducts on Sicily and a fuel depot on Lampedusa, each with a shore
   battery 180 m to its right.  The 12-pdr can wreck them (viaduct 6 hits, depot 4); at night an
   ammunition train may stand on a viaduct (two minutes in sixteen), and a hit then blows it up.
   The battery fires at a surfaced boat within 5 km: by day by itself within 4 km, otherwise for 30
   minutes after our shot.  No tonnage; the debriefing counts them, a career adds them to the
   special actions of the Jolly Roger.  Not in lessons. */
#include <stdio.h>
#include <string.h>
#include "game.h"
#include "fx.h"
#include "gfx.h"

#define CT_N 4
static const u16 ct_x[CT_N] = {59 * 256, 38 * 256, 18 * 256, 229 * 256};
static const u16 ct_y[CT_N] = {13 * 256, 27 * 256, 35 * 256, 217 * 256};
static const u8 ct_kind[CT_N] = {0, 0, 0, 1};          /* 0 viaduct, 1 fuel depot */
typedef struct { u8 hits[CT_N], seen[CT_N], dead[CT_N], notrain[CT_N], n, warned, first, pad; u16 bat_t; } ct_state_t;
static ct_state_t ct;                   /* [S] */
static u8 bat_fl, bat_k;                /* the battery's muzzle flash (frames), at which target */
u8 car_ct;                              /* [S] career: coast targets destroyed (every try) */

void ct_reset(void) { memset(&ct, 0, sizeof ct); bat_fl = 0; }
int ct_count(void) { return ct.n; }
static u16 ct_dist(int i) { return approx_dist(dsub(ct_x[i], sub_x), dsub(ct_y[i], sub_y)); }
static u16 ct_brg(int i) { return atan2_16(dsub(ct_x[i], sub_x), dsub(ct_y[i], sub_y)); }
static u16 ct_range(void) { u32 r = (u32)cur_vis * 3 / 2; return r > 7000 ? 7000 : (u16)r; }
static int night_train(void)            /* 21:30 - 05:00 */
{
    int m = clk_hour * 60 + clk_min;
    return m >= 21 * 60 + 30 || m < 5 * 60;
}
static int ct_train(int i)              /* the ammunition train stands on viaduct i now */
{
    return ct_kind[i] == 0 && !ct.dead[i] && !ct.notrain[i] && night_train() && ((clk_min + 4 * i) & 15) < 2;
}

/* once a game second */
void ct_tick(void)
{
    int i, near = -1;
    u16 nd = 0xFFFF;
    if (game_mode == GM_TUT || title_mode || spec_op) return;   /* none in the special operations (EP 303) */
    if (ct.bat_t) ct.bat_t--;
    for (i = 0; i < CT_N; i++) {
        u16 d = ct_dist(i);
        if (d < nd) { nd = d; near = i; }
        if (!ct.seen[i] && d < ct_range() && can_see()) {   /* first sight from the bridge / periscope */
            char m[64];
            ct.seen[i] = 1;
            sprintf(m, "%s%03u%c", ct_kind[i] ? S(ct_sdep) : S(ct_sbr), deg_from_byte(ct_brg(i) >> 8), CH_DEG);
            post_msg(m, 1); beep();
        }
        if (ct_kind[i] == 0 && ct.seen[i] && !ct.dead[i] && !ct.notrain[i] && night_train() && clk_sec == 0 &&
            ((clk_min + 4 * i) & 15) == 15) post_msg(S(ct_train), 1);    /* a minute before */
    }
    /* the battery of the nearest target */
    if (near >= 0 && nd < 5000 && (sub_depth >> 8) < 6 && ((!is_night() && nd < 4000) || ct.bat_t)) {
        if (clk_sec & 7) return;
        bat_fl = 8; bat_k = (u8)near;
        snd_play(FX_FAR, PAN_C);
        time_scale = 0;
        if (!ct.first) { ct.first = 1; post_msg(S(ct_bat), 2); return; }   /* the first round always misses */
        if ((rnd() & 255) < (is_night() ? 14 : 26)) {
            add_damage_z(6, 1);
            shake = 1;
            wsplash(sub_x + (s8)rnd() / 8, sub_y + (s8)rnd() / 8, 0);
            post_msg(S(m_shelled), 2);
        } else {
            u8 a = rnd();
            u16 d = 40 + (rnd() & 255);
            wsplash(sub_x + mulsin(d, sin_a(a)), sub_y - mulsin(d, cos_a(a)), 0);
            post_msg(S(m_splash), 3);
        }
    }
}

/* the gun: a target within 4 degrees of the line of sight (no ship on the hair) -> index, else -1 */
int ct_sight(void)
{
    int i, best = -1;
    u16 bd = 0xFFFF;
    if (game_mode == GM_TUT || spec_op) return -1;
    for (i = 0; i < CT_N; i++) {
        u16 d = ct_dist(i);
        if (!ct.seen[i] || ct.dead[i] || d >= ct_range()) continue;
        if (abs((s16)(ct_brg(i) - view_brg)) > 4 * 182) continue;
        if (d < bd) { bd = d; best = i; }
    }
    return best;
}
u16 ct_dist_of(int i) { return ct_dist(i); }
u16 ct_brg_of(int i) { return ct_brg(i); }
void ct_shot(void) { ct.bat_t = 1800; }  /* the battery answers for 30 minutes */

static void ct_destroyed(int i)
{
    ct.dead[i] = 1;
    ct.n++;
    if (game_mode == GM_CAREER && car_ct < 127) car_ct++;
}
void ct_hit(int i)
{
    if (ct.dead[i]) return;
    if (ct_train(i)) {                  /* the ammunition train: two hits on the bridge, one target */
        ct.notrain[i] = 1;
        ct.hits[i] += 2;
        post_msg(S(ct_tboom), 2);
        if (ct_kind[i] == 0) { ct.n++; if (game_mode == GM_CAREER && car_ct < 127) car_ct++; }
    } else {
        ct.hits[i]++;
        post_msg(ct_kind[i] ? S(ct_hdep) : S(ct_hbr), 1);
    }
    if (ct.hits[i] >= (ct_kind[i] ? 4 : 6)) {
        ct_destroyed(i);
        post_msg(ct_kind[i] ? S(ct_ddep) : S(ct_dbr), 2);
    }
}

/* ---------------------------------------------------------------- the picture */
static void bar(int x0, int x1, int y0, int y1, int c)          /* view rows, y0 above y1 */
{
    int x, y;
    if (x1 < x0) { x = x0; x0 = x1; x1 = x; }
    for (y = y0; y <= y1; y++) {
        int sy = VYR(y);
        if (sy < clip_y0 || sy >= clip_y1) continue;
        for (x = x0; x <= x1; x++) if (x >= clip_x0 && x < clip_x1) fb[sy * SCR_W + x] = (u8)c;
        dirty[sy] = 1;
    }
}
void ct_draw(void)
{
    int i, zm = zoom ? 4 : 1;
    if (game_mode == GM_TUT || spec_op || (sub_depth >> 8) >= 15) return;
    for (i = 0; i < CT_N; i++) {
        u16 d = ct_dist(i), b = ct_brg(i);
        int xc, s16k, hb = HORIZON;
        double s;
        if (d >= ct_range() || abs((s16)(b - view_brg)) > 0x3000) continue;
        if (d < 300) d = 300;
        s = 652.0 * zm / d;                       /* pixels per metre, both ways */
        xc = 320 + ((s16)(b - view_brg) >> (zoom ? 2 : 4));
        s16k = (int)(180 * s);
        if (xc + s16k + 40 < clip_x0 || xc - (int)(140 * s) - 40 >= clip_x1) continue;
#define M(v) ((int)((v) * s + 0.5))
        if (ct_kind[i] == 0) {                    /* viaduct: 270 m, deck at 32 m, seven piers */
            int k, L = M(270), x0 = xc - L / 2, dk = M(32), th = M(4) < 1 ? 1 : M(4), pw = M(7) < 1 ? 1 : M(7);
            for (k = 0; k < 7; k++) {
                int px = x0 + k * L / 6 - pw / 2;
                bar(px, px + pw - 1, hb - dk, hb - 1, C_SUPER + 2);
            }
            if (!ct.dead[i]) bar(x0, x0 + L, hb - dk - th, hb - dk, C_HULL + 3);
            else {                                /* the middle span is gone */
                bar(x0, x0 + L * 2 / 6, hb - dk - th, hb - dk, C_HULL + 3);
                bar(x0 + L * 4 / 6, x0 + L, hb - dk - th, hb - dk, C_HULL + 3);
            }
            if (ct_train(i)) {                    /* the train on the deck: dark, a few lit windows */
                int tl = M(150), tx = xc - tl / 2, th2 = M(5) < 2 ? 2 : M(5), w;
                bar(tx, tx + tl, hb - dk - th - th2, hb - dk - th - 1, C_HULL);
                for (w = tx + 2; w < tx + tl - 1; w += (M(12) > 3 ? M(12) : 3)) bar(w, w, hb - dk - th - th2 / 2 - 1, hb - dk - th - th2 / 2, C_LAMPY);
            }
        } else {                                  /* fuel depot: three tanks 24..32 m */
            static const u8 th[3] = {24, 32, 28};
            int k, dw = M(28) < 2 ? 2 : M(28);
            for (k = 0; k < 3; k++) {
                int tx = xc + (k - 1) * M(40) - dw / 2, h = M(th[k]);
                bar(tx, tx + dw, hb - h, hb - 1, ct.dead[i] ? C_HULL + 1 : C_SUPER + 4);
                bar(tx, tx + dw, hb - h - 1, hb - h, C_HULL + 2);
            }
        }
        {   /* the battery 180 m to the right (EP 299 picture): a sloped concrete parapet 60 m long and 6 m high,
               three guns behind shields with their barrels over the sea, a rangefinder post at the end */
            int bx = xc + M(180), bw = M(60) < 3 ? 3 : M(60), bh = M(6) < 1 ? 1 : M(6), y, k, mh = M(9) < 1 ? 1 : M(9);
            for (y = 0; y < mh; y++) {             /* the rocky headland it stands on: limestone, wider at the foot */
                int out = (mh - y) * M(30) / mh, c = y == mh - 1 ? C_LAND + 2 : C_LAND + 5 - (y * 3 / mh), xa = bx - bw / 2 - M(12) - out, xb = bx + bw / 2 + M(10) + out * 2 / 3, q;
                bar(xa, xb, hb - y - 1, hb - y - 1, c);
                if (y % 3 == 1) for (q = xa + (y * 5) % 7; q < xb; q += 7 + (q % 3)) bar(q, q, hb - y - 1, hb - y - 1, C_LAND + 9);   /* the rock's shadows */
            }
            hb -= mh;
            for (y = 0; y < bh; y++) {             /* the parapet, narrower towards its top, lit along the top */
                int in = (bh - y) * M(5) / (bh ? bh : 1);
                bar(bx - bw / 2 + in, bx + bw / 2 - in, hb - y - 1, hb - y - 1, y == bh - 1 ? C_SUPER + 1 : C_SUPER + 3 + (y < bh / 3));
            }
            for (k = 0; k < 3; k++) {              /* the guns: shield 6 x 3.5 m, barrel 11 m towards the sea (left) */
                int gx = bx + (k - 1) * M(18), sw = M(6) < 1 ? 1 : M(6), sh = M(3.5) < 1 ? 1 : M(3.5), top = hb - bh - sh;
                bar(gx - sw / 2, gx + sw / 2, top, hb - bh - 1, C_HULL + 2);
                bar(gx - sw / 2, gx + sw / 2, top, top, C_HULL + 1);
                bar(gx - sw / 2 - M(8), gx - sw / 2, top + sh / 3, top + sh / 3 + (M(0.8) < 1 ? 0 : M(0.8) - 1), C_HULL + 3);
                if (bat_fl && bat_k == i && k == (frame_cnt >> 4) % 3) {   /* the gun that fired: its muzzle flash */
                    int fx = gx - sw / 2 - M(8), r = M(4) < 2 ? 2 : M(4);
                    bar(fx - r, fx, top + sh / 3 - r / 2, top + sh / 3 + r / 2, C_FLASH);
                }
            }
            {   /* the rangefinder post at the right end */
                int px = bx + bw / 2 - M(6), pw = M(4) < 1 ? 1 : M(4), ph = M(10) < 2 ? 2 : M(10);
                bar(px, px + pw, hb - ph, hb - bh - 1, C_SUPER + 4);
                bar(px - M(2), px + pw + M(2), hb - ph - (M(1.5) < 1 ? 1 : M(1.5)), hb - ph, C_HULL + 2);
            }
            hb += mh;
        }
        if (ct.dead[i]) {                         /* fire and smoke */
            int k, r = M(14) < 1 ? 1 : M(14), top = HORIZON - (ct_kind[i] ? M(28) : M(32));
            for (k = 0; k < 4; k++) {
                int t = (frame_cnt / 3 + k * 9) % 36;
                fx_puff(xc + (k - 2) * r / 2 + t * r / 30, VYR(top - t * r / 6), r + t * r / 24, C_FIRE + 4, 4, t * 3, k);
            }
            fx_puff(xc, VYR(top + r / 2), r * 2 / 3 + 1, C_FIRE + ((frame_cnt >> 2) & 1), 3, 0, 9);
        }
#undef M
    }
    if (bat_fl && !paused) bat_fl--;
}

/* the chart: a red bar at each target, always */
void ct_chart(int (*xy)(int, int, int *, int *))
{
    int i, sx, sy;
    if (spec_op) return;
    for (i = 0; i < CT_N; i++)
        if (xy(ct_x[i], ct_y[i], &sx, &sy)) { rectfill(sx - 5, sy - 3, 11, 7, C_BLACK); rectfill(sx - 4, sy - 2, 9, 5, C_RED); }
}

void ct_io(FILE *f, int wr)     /* after the director's estimate in a game save; older saves: whole targets */
{
    if (wr) { fwrite(&ct, sizeof ct, 1, f); return; }
    if (fread(&ct, sizeof ct, 1, f) != 1) ct_reset();
}
/* test (THEDEEP_CTSET="dead-mask seen-mask"): targets wrecked / reported, for the manual pictures */
void ct_test(const char *s)
{
    int d = 0, n = 0, i;
    sscanf(s, "%d %d", &d, &n);
    for (i = 0; i < CT_N; i++) { if (d >> i & 1) { ct.dead[i] = 1; ct.hits[i] = 6; ct.n++; } if (n >> i & 1) ct.seen[i] = 1; }
}
