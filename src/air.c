/* THE DEEP x86 - enemy aircraft (port of air.asm, plane.asm, subp.asm ap_nt /
   ar_spmsg, subq.asm mq / q_dmg, subr.asm ar_pk, subc.asm ar_spot).
   Four types (as on the EP): CANT Z.506B floatplane, SM.79 Sparviero,
   Ju 88, Ju 87 Stuka; the Germans from career mission 3.  A plane goes for
   us, for a friendly ship (fleet missions) or, near Malta, for the harbour.
   The flight is simulated once a game second; in the picture the plane is a
   small shaded 3D model (built at start-up from tubes and slabs), carried
   smoothly between the steps, banking in turns, its underside seen from
   below.  Shot down it burns, trails smoke, falls and burns on the water. */
#include <math.h>
#include "game.h"
#include "fx.h"

static double dmin2(double a, double b) { return a < b ? a : b; }
#define AIR_SEE 12000           /* lookouts report the plane at 12 km, as soon as it comes (EP 258: 6 and 9 km left no time to dive) */
#define HB_TIME 200
#define A_PI 3.14159265358979

u8 air_st, air_seen, air_brg, air_alt;
u16 air_dist;

static int pl_vis, pl_sx, pl_sy, pl_hw, pl_hh;
static u8 pa_st, pa_seen, pa_typ, pa_tgt, pa_pass, pa_lt, hb_t, ar_lm = 0xFF;
static double pa_x, pa_y, pa_alt, pa_hd, pa_vz, pa_bank, pa_roll;       /* metres, radians */
static double pv_x, pv_y, pv_alt, pv_hd, pv_bank;                       /* the step before */
static u16 pa_dist, pa_tx, pa_ty;
static u16 pa_brg;

static const u8 ar_spds[4] = {70, 105, 125, 95};       /* m per game second */
static const u8 ar_dmgb[4] = {4, 6, 9, 12};
static const u8 ar_hitc[4] = {77, 102, 115, 140};
static const double spanpx[4] = {26.5, 21.2, 20.1, 13.8};
static const short ar_cruise[4] = {420, 320, 520, 640}; /* metres */

/* ---------------------------------------------------------------- the models */
#define MV 360                      /* largest model: 296 vertices, 532 triangles (THEDEEP_AIRCNT) */
#define MT 640
static float mv[8][MV][3];
static short mt[8][MT][4];          /* 3 vertices + material: 0 paint, 1 glass, 2 dark */
static float mn[8][MT][3];          /* face normals (model space) */
static int nv[8], nt[8];
static float eng_p[8][3][3];        /* propeller hubs */
static int eng_n[8];
static int cur_m, lod;

static int vtx(double x, double y, double z)
{
    float *v;
    if (nv[cur_m] >= MV) return MV - 1;
    v = mv[cur_m][nv[cur_m]];
    v[0] = x; v[1] = y; v[2] = z;
    return nv[cur_m]++;
}
/* a triangle facing away from the part's centre c */
static void tri3(int a, int b, int c, const double *ctr, int mat)
{
    float *A = mv[cur_m][a], *B = mv[cur_m][b], *C = mv[cur_m][c];
    double ux = B[0] - A[0], uy = B[1] - A[1], uz = B[2] - A[2];
    double vx = C[0] - A[0], vy = C[1] - A[1], vz = C[2] - A[2];
    double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx, l;
    double gx = (A[0] + B[0] + C[0]) / 3 - ctr[0], gy = (A[1] + B[1] + C[1]) / 3 - ctr[1], gz = (A[2] + B[2] + C[2]) / 3 - ctr[2];
    short *t;
    if (nt[cur_m] >= MT) return;
    t = mt[cur_m][nt[cur_m]];
    l = sqrt(nx * nx + ny * ny + nz * nz);
    if (l < 1e-9) return;
    if (nx * gx + ny * gy + nz * gz < 0) { int s = b; b = c; c = s; nx = -nx; ny = -ny; nz = -nz; }
    t[0] = a; t[1] = b; t[2] = c; t[3] = mat;
    mn[cur_m][nt[cur_m]][0] = nx / l; mn[cur_m][nt[cur_m]][1] = ny / l; mn[cur_m][nt[cur_m]][2] = nz / l;
    nt[cur_m]++;
}
static void quad(int a, int b, int c, int d, const double *ctr, int mat) { tri3(a, b, c, ctr, mat); tri3(a, c, d, ctr, mat); }

/* a tube along z: stations {z, rx, ry, yc}, centred on x = xc */
typedef struct { double z, rx, ry, yc; } st_t;
static void tube(double xc, const st_t *s, int ns, int sides, int mat, int glass_to)
{
    int i, j, ring[12][12];
    if (lod) sides = sides > 8 ? 6 : 4;
    for (i = 0; i < ns; i++)
        for (j = 0; j < sides; j++) {
            double a = 2 * A_PI * (j + 0.5) / sides;
            ring[i][j] = vtx(xc + s[i].rx * sin(a), s[i].yc + s[i].ry * cos(a), s[i].z);
        }
    for (i = 0; i + 1 < ns; i++) {
        double c[3] = {xc, (s[i].yc + s[i + 1].yc) / 2, (s[i].z + s[i + 1].z) / 2};
        for (j = 0; j < sides; j++) {
            int k = (j + 1) % sides, m = mat;
            if (i < glass_to && (j < 2 || j >= sides - 2)) m = 1;   /* glazed nose / canopy: upper half */
            quad(ring[i][j], ring[i][k], ring[i + 1][k], ring[i + 1][j], c, m);
        }
    }
    for (i = 0; i < ns; i += ns - 1) {      /* end caps */
        double c[3] = {xc, s[i].yc, s[i].z + (i ? 1 : -1) * -0.5};
        int ctr = vtx(xc, s[i].yc, s[i].z);
        for (j = 0; j < sides; j++) tri3(ctr, ring[i][j], ring[i][(j + 1) % sides], c, i ? mat : 2);
        if (ns == 1) break;
    }
}
static void tube2(double xc, const st_t *s, int ns, int sides, int mat) { tube(xc, s, ns, sides, mat, 0); tube(-xc, s, ns, sides, mat, 0); }

/* a flat slab (wing, tailplane, fin): root and tip sections given by leading
   edge point (x, y, z) and chord; thickness t; vertical = fin */
static void slab(double rx, double ry, double rz, double rc, double tx, double ty, double tz, double tc, double t, int vertical)
{
    int v[8], i;
    double c[3];
    double p[8][3] = {
        {rx, ry, rz}, {rx, ry, rz - rc}, {tx, ty, tz - tc}, {tx, ty, tz},
        {rx, ry, rz}, {rx, ry, rz - rc}, {tx, ty, tz - tc}, {tx, ty, tz}};
    for (i = 0; i < 8; i++) {
        double th = (i % 4 < 2 ? t : t * 0.45) / 2 * (i < 4 ? 1 : -1);
        if (i % 4 == 1 || i % 4 == 2) th *= 0.35;                 /* thin trailing edge */
        if (vertical) p[i][0] += th; else p[i][1] += th;
    }
    c[0] = (rx + tx) / 2; c[1] = (ry + ty) / 2; c[2] = (rz + tz - rc / 2 - tc / 2) / 2;
    for (i = 0; i < 8; i++) v[i] = vtx(p[i][0], p[i][1], p[i][2]);
    quad(v[0], v[1], v[2], v[3], c, 0);
    quad(v[4], v[5], v[6], v[7], c, 0);
    quad(v[0], v[3], v[7], v[4], c, 0);
    quad(v[1], v[2], v[6], v[5], c, 0);
    quad(v[2], v[3], v[7], v[6], c, 0);
    quad(v[0], v[1], v[5], v[4], c, 0);
}
static void wing2(double rx, double ry, double rz, double rc, double tx, double ty, double tz, double tc, double t)
{
    slab(rx, ry, rz, rc, tx, ty, tz, tc, t, 0);
    slab(-rx, ry, rz, rc, -tx, ty, tz, tc, t, 0);
}
static void eng(double x, double y, double z)
{
    float *e = eng_p[cur_m][eng_n[cur_m]++];
    e[0] = x; e[1] = y; e[2] = z;
}

static void build_models(void)
{
    /* 0 CANT Z.506B: trimotor floatplane, 26.5 m span */
    {
        static const st_t fu[] = {{9.4, .25, .25, .3}, {8.6, .75, .85, .25}, {6, 1.0, 1.25, .3}, {2, 1.0, 1.3, .4}, {-4, .65, .85, .65}, {-9.6, .18, .3, 1.0}};
        static const st_t ne[] = {{10.4, .25, .25, .35}, {10.1, .7, .7, .35}, {8.8, .7, .7, .35}};
        static const st_t na[] = {{4.6, .25, .25, .65}, {4.3, .62, .62, .65}, {1.5, .55, .55, .65}, {-1.2, .18, .18, .7}};
        static const st_t fl[] = {{5.6, .08, .08, -2.6}, {4.6, .5, .45, -2.55}, {0, .6, .55, -2.6}, {-4.2, .18, .2, -2.45}};
        cur_m = 0 + lod * 4;
        tube(0, fu, 6, 10, 0, 2);
        tube(0, ne, 3, 8, 0, 0);
        tube2(4.2, na, 4, 8, 0);
        tube2(3.6, fl, 4, 8, 0);
        wing2(0.9, 0.7, 2.6, 4.2, 13.25, 1.35, 0.8, 1.8, 0.55);
        slab(3.5, -2.2, 2.4, 0.5, 3.9, 0.6, 2.2, 0.5, 0.18, 1); slab(-3.5, -2.2, 2.4, 0.5, -3.9, 0.6, 2.2, 0.5, 0.18, 1);
        slab(3.5, -2.2, -1.0, 0.5, 3.9, 0.6, -0.4, 0.5, 0.18, 1); slab(-3.5, -2.2, -1.0, 0.5, -3.9, 0.6, -0.4, 0.5, 0.18, 1);
        wing2(0.3, 1.1, -7.2, 2.2, 4.5, 1.2, -8.0, 1.2, 0.18);
        slab(0, 1.0, -6.8, 2.8, 0, 4.0, -8.6, 1.3, 0.2, 1);
        eng(0, .35, 10.5); eng(4.2, .65, 4.7); eng(-4.2, .65, 4.7);
    }
    /* 1 SM.79 Sparviero: trimotor, the hump, 21.2 m */
    {
        static const st_t fu[] = {{8.1, .2, .2, 0}, {7.3, .72, .78, 0}, {5, .85, 1.0, .1}, {2, .9, 1.15, .2}, {-3, .58, .8, .4}, {-8.1, .15, .25, .8}};
        static const st_t hu[] = {{5.2, .1, .1, .95}, {4.4, .42, .5, 1.05}, {1.2, .45, .5, 1.05}, {-1.2, .1, .15, .9}};
        static const st_t ne[] = {{8.9, .22, .22, 0}, {8.6, .7, .7, 0}, {7.3, .72, .72, 0}};
        static const st_t na[] = {{4.8, .25, .25, -.35}, {4.5, .65, .65, -.35}, {1.6, .58, .58, -.35}, {-.8, .18, .18, -.3}};
        cur_m = 1 + lod * 4;
        tube(0, fu, 6, 10, 0, 0);
        tube(0, hu, 4, 8, 0, 2);
        tube(0, ne, 3, 8, 0, 0);
        tube2(3.5, na, 4, 8, 0);
        wing2(0.9, -0.55, 3.0, 3.8, 10.6, -0.05, 1.0, 1.6, 0.5);
        wing2(0.3, 0.6, -6.2, 1.9, 3.8, 0.65, -7.0, 1.0, 0.16);
        slab(0, 0.5, -5.8, 2.3, 0, 3.4, -7.4, 1.1, 0.18, 1);
        eng(0, 0, 9.0); eng(3.5, -.35, 4.9); eng(-3.5, -.35, 4.9);
    }
    /* 2 Ju 88: twin engines, glazed nose, 20.1 m */
    {
        static const st_t fu[] = {{7.2, .3, .3, .1}, {6.4, .75, .85, .2}, {4.5, .85, 1.0, .1}, {1, .8, .95, 0}, {-3, .52, .68, .2}, {-7.2, .15, .2, .5}};
        static const st_t go[] = {{5.0, .08, .08, -.85}, {4.2, .36, .34, -.8}, {2.0, .36, .34, -.75}, {1.0, .08, .08, -.7}};
        static const st_t na[] = {{4.8, .3, .3, -.4}, {4.5, .75, .75, -.4}, {2.5, .68, .68, -.4}, {-1.6, .22, .22, -.3}};
        cur_m = 2 + lod * 4;
        tube(0, fu, 6, 10, 0, 2);
        tube(0, go, 4, 8, 0, 0);
        tube2(2.9, na, 4, 8, 0);
        wing2(0.8, -0.3, 2.2, 3.4, 10.05, 0.45, 0.2, 1.3, 0.48);
        wing2(0.3, 0.4, -5.4, 1.7, 3.2, 0.45, -6.0, 0.9, 0.16);
        slab(0, 0.3, -5.0, 2.0, 0, 3.0, -6.0, 1.0, 0.18, 1);
        eng(2.9, -.4, 4.9); eng(-2.9, -.4, 4.9);
    }
    /* 3 Ju 87 Stuka: inverted gull wings, spatted wheels, 13.8 m */
    {
        static const st_t fu[] = {{5.5, .22, .22, 0}, {5.1, .6, .7, 0}, {3, .65, .8, .1}, {0, .6, .85, .25}, {-5.5, .14, .3, .6}};
        static const st_t ca[] = {{1.9, .1, .1, .75}, {1.2, .36, .42, .9}, {-1.5, .36, .42, .9}, {-2.6, .1, .14, .8}};
        static const st_t ra[] = {{4.5, .1, .1, -.8}, {4.0, .36, .3, -.75}, {3.0, .36, .3, -.7}, {2.5, .1, .1, -.6}};
        static const st_t sp[] = {{1.8, .08, .1, -1.75}, {1.2, .28, .45, -2.1}, {-.2, .24, .4, -2.2}, {-.8, .05, .1, -2.3}};
        cur_m = 3 + lod * 4;
        tube(0, fu, 5, 10, 0, 0);
        tube(0, ca, 4, 8, 0, 3);
        tube(0, ra, 4, 8, 0, 0);
        tube2(2.6, sp, 4, 8, 0);
        wing2(0.6, -0.5, 1.4, 2.6, 2.6, -1.2, 1.1, 2.4, 0.42);
        wing2(2.6, -1.2, 1.1, 2.4, 6.9, -0.3, 0.5, 1.2, 0.3);
        wing2(0.3, 0.5, -4.2, 1.4, 2.6, 0.55, -4.6, 0.9, 0.14);
        slab(0, 0.4, -4.0, 1.6, 0, 2.4, -4.8, 0.9, 0.16, 1);
        eng(0, 0, 5.6);
    }
}

/* ---------------------------------------------------------------- palette */
/* C_HYD (the hydrophone / radar phosphor, unused in the outside picture):
   0..6 upper surfaces dark..light, 7..13 undersides, 14 glass, 15 dark */
static int pal_typ = -1, pal_gen = -1;
extern int view_pal_gen;
const u8 *view_tod_rgb(void);
static void air_palette(int typ)
{
    static const u8 up[4][3] = {{150, 150, 132}, {150, 136, 92}, {78, 92, 64}, {80, 94, 66}};
    static const u8 lo[4][3] = {{176, 182, 176}, {168, 172, 164}, {130, 158, 182}, {130, 158, 182}};
    const u8 *k = view_tod_rgb();
    double lt = (k[15] + k[16] + k[17]) / 470.0;   /* the daylight on the ships (tod colour 5) */
    int i, c;
    if (lt > 1.15) lt = 1.15;
    if (lt < 0.12) lt = 0.12;
    for (i = 0; i < 7; i++) {
        double f = (0.32 + 0.68 * i / 6.0) * lt;
        for (c = 0; c < 3; c++) palette[(C_HYD + i) * 3 + c] = (u8)dmin2(255, up[typ][c] * f + k[3 + c] * 0.08);
        f = (0.2 + 0.36 * i / 6.0) * lt;
        for (c = 0; c < 3; c++) palette[(C_HYD + 7 + i) * 3 + c] = (u8)dmin2(255, lo[typ][c] * f + k[3 + c] * 0.12);
    }
    palette[(C_HYD + 14) * 3] = (u8)(110 * lt); palette[(C_HYD + 14) * 3 + 1] = (u8)dmin2(255, 150 * lt); palette[(C_HYD + 14) * 3 + 2] = (u8)dmin2(255, 180 * lt);
    palette[(C_HYD + 15) * 3] = palette[(C_HYD + 15) * 3 + 1] = palette[(C_HYD + 15) * 3 + 2] = (u8)(28 * lt);
    pal_apply();
    pal_typ = typ; pal_gen = view_pal_gen;
}

/* ---------------------------------------------------------------- triangle fill */
static void ftri(float x0, float y0, float x1, float y1, float x2, float y2, int c)
{
    float t, sa, sb1, sb2, xa, xb;
    int y, ys, ye, ym;
    if (y0 > y1) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y0 > y2) { t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y1 > y2) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    if (y2 - y0 < 1e-4f) return;
    ys = (int)ceilf(y0 - 0.5f); ye = (int)ceilf(y2 - 0.5f); ym = (int)ceilf(y1 - 0.5f);
    sa = (x2 - x0) / (y2 - y0);
    sb1 = y1 - y0 > 1e-4f ? (x1 - x0) / (y1 - y0) : 0;
    sb2 = y2 - y1 > 1e-4f ? (x2 - x1) / (y2 - y1) : 0;
    if (ys < clip_y0) ys = clip_y0;
    if (ye > clip_y1) ye = clip_y1;
    for (y = ys; y < ye; y++) {
        float yc = y + 0.5f;
        int a, b;
        xa = x0 + sa * (yc - y0);
        xb = y < ym ? x0 + sb1 * (yc - y0) : x1 + sb2 * (yc - y1);
        if (xa > xb) { t = xa; xa = xb; xb = t; }
        a = (int)ceilf(xa - 0.5f); b = (int)ceilf(xb - 0.5f);
        if (a < clip_x0) a = clip_x0;
        if (b > clip_x1) b = clip_x1;
        if (b > a) { memset(fb + y * SCR_W + a, c, b - a); dirty[y] = 1; }
    }
}

/* ---------------------------------------------------------------- flight */
static double ar_spd(void) { return ar_spds[pa_typ]; }
static u8 *ar_ship(void) { return ships[pa_tgt - 1]; }
static int is_friend(const u8 *ix) { return ix[SH_TYPE] >= T_ALLYSUB && ix[SH_TYPE] <= T_ALLYDD && ix[SH_TYPE] != T_HOSP; }

/* the target's position now; 1: the ship is gone */
static int ar_tpos(void)
{
    if (pa_tgt == 0) { pa_tx = sub_x; pa_ty = sub_y; return 0; }
    if (pa_tgt == 0xFF) { pa_tx = PORT_X; pa_ty = PORT_Y; return 0; }
    {
        u8 *ix = ar_ship();
        if (!is_friend(ix) || ix[SH_STATE] == ST_SINK) return 1;
        pa_tx = OX(ix); pa_ty = OY(ix);
    }
    return 0;
}
static u16 dist_to(u16 x, u16 y, u16 x2, u16 y2) { return approx_dist(dsub(x, x2), dsub(y, y2)); }
static int ar_near(u16 m) { return dist_to(sub_x, sub_y, PORT_X, PORT_Y) < m; }

/* a friendly ship at sea within 20 km to bomb (Force K not while in harbour) */
static int ar_pick(void)
{
    int i, c = rnd() & 15;
    for (i = 0; i < MAX_SHIPS; i++, c = (c + 1) & 15) {
        u8 *ix = ships[c];
        if (!is_friend(ix)) continue;
        if (ix[SH_TYPE] != T_ALLYSUB && ix[SH_STATE] == 0) continue;     /* AS_WAIT */
        if (ix[SH_STATE] == ST_SINK) continue;
        if (abs16(dsub(OX(ix), sub_x)) >= 20000 || abs16(dsub(OY(ix), sub_y)) >= 20000) continue;
        return c + 1;
    }
    return 0;
}

static void ar_rel(void)
{
    s16 dx = (s16)((int)pa_x - (int)sub_x), dy = (s16)((int)pa_y - (int)sub_y);
    pa_dist = approx_dist(dx, dy);
    pa_brg = atan2_16(dx, dy);
    if (!pa_seen && pa_st < 3 && pa_dist < AIR_SEE) {     /* the lookouts have it */
        static const int msg[4] = {S_y_apl0, S_y_apl1, S_y_apl2, S_y_apl3};
        pa_seen = 1;
        time_scale = 0;
        alarm_t = ALARM_T;
        snd_play(FX_PLANE, PAN_C);
        post_msg(SI(msg[pa_typ]), 2);
    }
}

static void ar_spawn(u8 a)
{
    pa_x = pa_tx + 12000.0 * sin_a(a) / 128;
    pa_y = pa_ty - 12000.0 * cos_a(a) / 128;
    if (pa_x < 200) pa_x = 200;
    if (pa_x > 65000) pa_x = 65000;
    if (pa_y < 200) pa_y = 200;
    if (pa_y > 65000) pa_y = 65000;
    pa_hd = atan2(pa_tx - pa_x, pa_y - pa_ty);
    pa_alt = ar_cruise[pa_typ];
    pa_bank = pa_roll = pa_vz = 0;
    pa_seen = pa_lt = 0;
    pa_pass = game_mode != GM_TUT && pa_typ == 0;
    pa_st = 1;
    pv_x = pa_x; pv_y = pa_y; pv_alt = pa_alt; pv_hd = pa_hd; pv_bank = 0;
    ar_rel();
}
static void ar_us(void) { pa_tgt = 0; ar_tpos(); ar_spawn(rnd()); }
static void ar_go(int typ)
{
    pa_typ = typ;
    if (ar_near(8000) && rnd() < 128) {
        pa_tgt = 0xFF;
        ar_tpos();
        ar_spawn((rnd() & 63) - 32);        /* from the north: the airfields of Sicily */
        return;
    }
    if (rnd() < 100 && (pa_tgt = ar_pick())) { ar_tpos(); ar_spawn(rnd()); return; }
    ar_us();
}
/* a new plane? once a game minute, by day in good visibility */
static void ap_nt(void)
{
    int b, c;
    if (clk_min == ar_lm) return;
    ar_lm = clk_min;
    if (sea_state == 3 || cur_vis < 8000) return;
    if (game_mode == GM_FREE) {
        static const u8 rt[5] = {0, 4, 9, 17, 34};
        if (rnd() < rt[fp_air(1) % 5]) { int t = rnd() & 3; ar_go(t ? t : 1); return; }
        if (rnd() < rt[fp_air(0) % 5]) ar_go(0);
        return;
    }
    if (clk_min & ((mis_rec[MR_FLAGS] & F_AIR) ? 1 : 3)) return;
    b = eff_skill() * 4 + 6;
    if (mis_rec[MR_FLAGS] & F_AIR) b += b / 4;
    else if (ar_near(8000)) b += 16;              /* Malta is raided all day */
    if ((rnd() & 63) >= b) return;
    c = rnd() & 3;
    if (game_mode == GM_CAREER && mis_no < 2) c &= 1;   /* Italians only in 1940 */
    ar_go(c);
}

/* ---------------------------------------------------------------- bombs */
#define NSPL 8
static struct { u16 x, y; u8 t, on, big; u32 seed; } spl[NSPL];
/* a column of water at a place on the sea: big 0 = a shell, 1 = a bomb */
void wsplash(u16 x, u16 y, int big)
{
    int i, best = 0;
    for (i = 0; i < NSPL; i++) if (!spl[i].on || spl[i].t > spl[best].t) { best = i; if (!spl[i].on) break; }
    spl[best].x = x; spl[best].y = y; spl[best].t = 0; spl[best].on = 1; spl[best].big = big;
    spl[best].seed = rnd16() * 7919u + rnd();
}
/* a stick of bombs along the plane's track, the aim off by up to 'spread' metres */
static void stick(u16 x, u16 y, int spread, int n)
{
    int i;
    double ex = (s8)rnd() * spread / 128.0, ey = (s8)rnd() * spread / 128.0, fx = sin(pa_hd), fy = -cos(pa_hd);
    for (i = 0; i < n; i++) {
        double a = (i - (n - 1) / 2.0) * 45 + (s8)rnd() / 16.0, l = (s8)rnd() / 8.0;
        wsplash((u16)(x + ex + fx * a - fy * l), (u16)(y + ey + fy * a + fx * l), 1);
    }
}
static void q_dmg(void)
{
    int d;
    snd_play(FX_BOMB, PAN_C);
    shake = 1;
    d = (rnd() & 15) + ar_dmgb[pa_typ];
    if ((sub_depth >> 8) >= 12) d /= 2;
    add_damage(d);
    game_msg(S(m_bombed), 2);
}
static void ar_shit(u8 *ix)
{
    ix[SH_FLASH] = 20;
    ix[SH_GUN]++;
    if (pa_typ >= 2) ix[SH_GUN]++;
    snd_play(FX_BOMB, pan_of_ship(ix));
}
static void ar_bomb(void)
{
    int n = pa_typ >= 2 ? 4 : pa_typ == 1 ? 3 : 2;
    if (pa_tgt == 0) {
        if ((sub_depth >> 8) >= 15) { stick(sub_x, sub_y, 160, n); return; }
        stick(sub_x, sub_y, 70, n);
        q_dmg();
        return;
    }
    if (pa_tgt == 0xFF) {
        hb_t = HB_TIME;
        snd_play(FX_BOMB, PAN_C);
        if (ar_near(15000)) post_msg(S(y_ahrb), 2);
        if (ar_near(1500) && (sub_depth >> 8) < 8 && rnd() < 150) q_dmg();
        return;
    }
    {
        u8 *ix = ar_ship();
        int b;
        stick(OX(ix), OY(ix), 130, n);
        if (ix[SH_TYPE] != T_ALLYSUB && rnd() < 50) {          /* Force K's anti-aircraft guns */
            pa_st = 4; pa_lt = 0; pa_vz = 6;
            post_msg(S(y_afk), 1);
            return;
        }
        b = ar_hitc[pa_typ];
        if (ix[SH_TYPE] == T_ALLYSUB) b /= 2;                  /* a submarine may get under in time */
        if (rnd() >= b) return;
        ar_shit(ix);
        if (ix[SH_GUN] < ix[SH_HP]) { post_msg(S(y_abomb), 2); return; }
        if (ix[SH_TYPE] == T_CRUISER) { ix[SH_STATE] = 4; post_msg(S(y_abomb), 2); return; }   /* AS_HOME: limps home */
        ix[SH_STATE] = ST_SINK; ix[SH_SINK] = 0; ix[SH_LOST] = 0xA5;
        post_msg(S(y_asunk), 2);
    }
}

/* ---------------------------------------------------------------- smoke trail */
#define NPUFF 40
static struct { float x, y, alt; u16 age; u8 on; } puf[NPUFF];
static int puf_i;
static void puff_add(double x, double y, double alt)
{
    puf[puf_i].x = x; puf[puf_i].y = y; puf[puf_i].alt = alt; puf[puf_i].age = 0; puf[puf_i].on = 1;
    puf_i = (puf_i + 1) % NPUFF;
}

/* ---------------------------------------------------------------- once a game second */
static double ang_diff(double a, double b) { double d = fmod(a - b + 3 * A_PI, 2 * A_PI) - A_PI; return d; }
static void ar_mv(void)
{
    double v = ar_spd() * (pa_st == 4 ? 0.8 : 1.0);
    pa_x += v * sin(pa_hd);
    pa_y -= v * cos(pa_hd);
}
static void steer(double want)
{
    double d = ang_diff(want, pa_hd), lim = 9 * A_PI / 180;
    if (d > lim) d = lim;
    if (d < -lim) d = -lim;
    pa_hd = fmod(pa_hd + d + 2 * A_PI, 2 * A_PI);
    pa_bank = d * 4.5;                         /* bank into the turn (radians) */
}
static void ar_act(void)
{
    if (pa_st == 4) {                          /* shot down: burning, falling */
        if (pa_alt > 0) {
            pa_vz += 7;
            pa_alt -= pa_vz;
            pa_roll += 0.45;
            ar_mv();
            if (pa_alt <= 0) {
                pa_alt = 0;
                air_k++; rp_event(RPE_PLANE, sub_x, sub_y, 0);                        /* one more shot down (debriefing, log) */
                wsplash((u16)pa_x, (u16)pa_y, 1);
                if (pa_dist < 6000) snd_play(FX_FAR, PAN_C);
            }
            return;
        }
        if (++pa_lt >= 30) pa_st = 0;           /* sinks, burning, gone after 30 s */
        return;
    }
    if (pa_st != 3) {
        double want, dt;
        if ((sub_depth >> 8) < 6 && pa_dist < 12000) snd_amb(FX_PLANE, PAN_C);   /* on the surface we hear it coming */
        if (ar_tpos()) { pa_st = 3; goto leave; }
        want = atan2((double)pa_tx - pa_x, pa_y - (double)pa_ty);
        steer(want);
        dt = sqrt(((double)pa_tx - pa_x) * ((double)pa_tx - pa_x) + ((double)pa_ty - pa_y) * ((double)pa_ty - pa_y));
        {   /* the attack run: down to a glide toward the target */
            double a = dt * 0.085;
            if (a > ar_cruise[pa_typ]) a = ar_cruise[pa_typ];
            if (a < 45) a = 45;
            pa_alt += (a - pa_alt) * 0.5;
        }
        if (dt < ar_spd() * 1.2 && fabs(ang_diff(want, pa_hd)) < 0.6) {   /* over the target: bombs away */
            pa_st = 3;
            ar_bomb();
            ar_rel();
            return;
        }
        ar_mv();
        ar_rel();
        return;
    }
leave:
    pa_bank *= 0.5;
    pa_lt++;
    if (pa_alt < ar_cruise[pa_typ]) pa_alt += 14;
    if (pa_lt == 50 && pa_pass) {               /* the floatplane turns back */
        pa_pass = 0; pa_lt = 0; pa_st = 1;
        if (pa_seen) post_msg(S(y_aturn), 2);
    } else if (pa_lt >= 130 && pa_dist >= 12000) {
        pa_st = pa_seen = 0;
        return;
    }
    ar_mv();
    ar_rel();
}

void air_init_models(void);
void air_init(void)
{
    air_init_models();
    pa_st = pa_seen = hb_t = 0;
    ar_lm = 0xFF;
    memset(spl, 0, sizeof spl);
    memset(puf, 0, sizeof puf);
}

void air_tick(void)
{
    if (hb_t) hb_t--;
    pv_x = pa_x; pv_y = pa_y; pv_alt = pa_alt; pv_hd = pa_hd; pv_bank = pa_bank;
    if ((tut_air & 1) || !pa_st) {
        if (game_mode == GM_TUT) {
            if (tut_air & 1) { pa_typ = (tut_air >> 1) & 3; tut_air = 0; ar_us(); }
        } else { static int na = -1; if (na < 0) na = getenv("THEDEEP_NOAIR") != NULL; if (!na) ap_nt(); }   /* test: no aircraft */
    } else ar_act();
    air_st = pa_st; air_seen = pa_seen; air_brg = pa_brg >> 8; air_dist = pa_dist;
    air_alt = pa_alt > 255 ? 255 : (u8)pa_alt;
}

/* the plane's position for the chart (aids on, spotted, flying) */
int air_pos(int *x, int *y, u8 *head)
{
    if (!aid_map || !pa_seen || pa_st < 1 || pa_st > 3) return 0;
    *x = (int)pa_x; *y = (int)pa_y;
    *head = (u8)(pa_hd * 128 / A_PI);
    return 1;
}
/* radar: a flying plane in the beam -> its range, else 0 */
u16 air_radar(void)
{
    if (pa_st < 1 || pa_st > 3) return 0;
    return pa_dist ? pa_dist : 1;
}
u8 air_rbrg(void) { return pa_brg >> 8; }

/* ---------------------------------------------------------------- drawing */

static const u8 tsk[5] = {1, 4, 8, 16, 32};

/* screen position of a point in the air (or on the sea, alt 0); 0: behind / off */
static int air_proj(double x, double y, double alt, double *sx, double *sy, double *dist)
{
    double dx = x - (double)sub_x, dy = (double)sub_y - y, d = sqrt(dx * dx + dy * dy), rel, e;
    if (d < 20) d = 20;
    rel = atan2(dx, dy) - view_brg * (2 * A_PI / 65536);
    rel = fmod(rel + 3 * A_PI, 2 * A_PI) - A_PI;
    if (fabs(rel) > 0.9) return 0;
    *sx = 320 + rel * fx_pxr();
    if (alt <= 0) *sy = fx_sea_row((int)d) + 0.5;
    else { e = atan2(alt - 6, d); *sy = HORIZON - e * fx_pxr(); }
    *dist = d;
    return 1;
}

static void draw_model(double px, double py, double k, double yaw, double pitch, double bank, double elev)
{
    static float sv[MV][2], sz[MV];
    static short ord[MT];
    static u8 tc2[MT];
    static float tz[MT];
    static u8 tc[MT];
    int m = pa_typ + (k * spanpx[pa_typ] < 40 ? 4 : 0), i, n = 0;
    double cb = cos(bank), sb = sin(bank), cp = cos(pitch), sp = sin(pitch), ca = cos(yaw), sa = sin(yaw), ce = cos(elev), se = sin(elev);
    double L[3] = {-0.35, 0.85, -0.4};
    {
        double l = sqrt(L[0] * L[0] + L[1] * L[1] + L[2] * L[2]);
        L[0] /= l; L[1] /= l; L[2] /= l;
    }
    /* one matrix: bank, pitch, yaw, then the look up to the plane */
    float M[3][3];
    {
        int c;
        for (c = 0; c < 3; c++) {
            double in[3] = {c == 0, c == 1, c == 2};
            double x1 = in[0] * cb + in[1] * sb, y1 = in[1] * cb - in[0] * sb, z1 = in[2];
            double y2 = y1 * cp + z1 * sp, z2 = z1 * cp - y1 * sp;
            double X0 = x1 * ca + z2 * sa, Z0 = -x1 * sa + z2 * ca;
            M[0][c] = X0; M[1][c] = y2 * ce - Z0 * se; M[2][c] = Z0 * ce + y2 * se;
        }
    }
#define XF(in, X, Y, Z) do { X = M[0][0] * in[0] + M[0][1] * in[1] + M[0][2] * in[2]; \
        Y = M[1][0] * in[0] + M[1][1] * in[1] + M[1][2] * in[2]; \
        Z = M[2][0] * in[0] + M[2][1] * in[1] + M[2][2] * in[2]; } while (0)
    for (i = 0; i < nv[m]; i++) {
        float X, Y, Z;
        XF(mv[m][i], X, Y, Z);
        sv[i][0] = px + X * k; sv[i][1] = py - Y * k; sz[i] = Z;
    }
    for (i = 0; i < nt[m]; i++) {
        float X, Y, Z, l;
        int s;
        short *t = mt[m][i];
        const float *nn = mn[m][i];
        Z = M[2][0] * nn[0] + M[2][1] * nn[1] + M[2][2] * nn[2];
        if (Z > 0.02) continue;                         /* facing away */
        X = M[0][0] * nn[0] + M[0][1] * nn[1] + M[0][2] * nn[2];
        Y = M[1][0] * nn[0] + M[1][1] * nn[1] + M[1][2] * nn[2];
        l = X * L[0] + Y * L[1] + Z * L[2];
        if (t[3] == 1) tc[i] = C_HYD + 14;
        else if (t[3] == 2) tc[i] = C_HYD + 15;
        else {
            s = (int)((0.15 + 0.85 * (l > 0 ? l : 0)) * 6.99);
            tc[i] = mn[m][i][1] < -0.25 ? C_HYD + 7 + (s * 3 + 6) / 4 - 1 : C_HYD + s;
            if (tc[i] > C_HYD + 13) tc[i] = C_HYD + 13;
        }
        tz[i] = sz[t[0]] + sz[t[1]] + sz[t[2]];
        ord[n++] = i;
    }
    {   /* painter: far first - a counting sort on a whole-number depth */
        static short cnt[257], tmp[MT];
        int a2;
        memset(cnt, 0, sizeof cnt);
        for (a2 = 0; a2 < n; a2++) {
            int kq = 255 - (int)((tz[ord[a2]] + 64) * 2);
            if (kq < 0) kq = 0;
            if (kq > 255) kq = 255;
            tc2[a2] = kq;
            cnt[kq + 1]++;
        }
        for (a2 = 0; a2 < 256; a2++) cnt[a2 + 1] += cnt[a2];
        for (a2 = 0; a2 < n; a2++) tmp[cnt[tc2[a2]]++] = ord[a2];
        memcpy(ord, tmp, n * sizeof(int) > sizeof tmp ? sizeof tmp : n * sizeof(short));
    }
    for (i = 0; i < n; i++) {
        short *t = mt[m][ord[i]];
        ftri(sv[t[0]][0], sv[t[0]][1], sv[t[1]][0], sv[t[1]][1], sv[t[2]][0], sv[t[2]][1], tc[ord[i]]);
    }
    /* spinning airscrews: a faint disc of blurred blades in the engine's plane */
    if (k * 3.2 >= 3 && pa_st != 4) {
        for (i = 0; i < eng_n[m]; i++) {
            int a2;
            for (a2 = 0; a2 < 32; a2++) {
                static float cs[32][2];
                float X, Y, Z;
                if (!cs[8][1]) { int q; for (q = 0; q < 32; q++) { cs[q][0] = cos(q * 2 * A_PI / 32); cs[q][1] = sin(q * 2 * A_PI / 32); } }
                double r = (a2 + frame_cnt) % 5 == 0 ? 1.0 : 1.6;
                float pt[3];
                if ((a2 + frame_cnt * 3) % 3 == 0) continue;
                pt[0] = eng_p[m][i][0] + r * cs[a2][0]; pt[1] = eng_p[m][i][1] + r * cs[a2][1]; pt[2] = eng_p[m][i][2];
                XF(pt, X, Y, Z);
                (void)Z;
                pset((int)(px + X * k), (int)(py - Y * k), C_HYD + 2);
            }
        }
    }
#undef XF
}

void air_draw(void)
{
    double f, x, y, alt, hd, bank, sx, sy, d, k;
    int i;
    pl_vis = 0;
    if (title_mode) return;
    if (pal_typ != pa_typ || pal_gen != view_pal_gen) air_palette(pa_typ);
    f = tick_acc * tsk[time_scale % 5] / 24.0;
    if (f > 1) f = 1;
    /* bomb and splash columns */
    for (i = 0; i < NSPL; i++) {
        if (!spl[i].on) continue;
        if (air_proj(spl[i].x, spl[i].y, 0, &sx, &sy, &d) && d < cur_vis) {
            k = fx_pxr() / d;
            if (spl[i].big) fx_column((int)sx, (int)sy, (int)(38 * k) + 2, (int)(3.5 * k) + 1, spl[i].t, 110, spl[i].seed);
            else fx_column((int)sx, (int)sy, (int)(15 * k) + 2, (int)(1.6 * k) + 1, spl[i].t, 80, spl[i].seed);
        }
        if (!paused && (spl[i].t += 1) >= (spl[i].big ? 110 : 80)) spl[i].on = 0;
    }
    /* harbour raid: bursts, flak, then a smoke column over Valletta */
    if (hb_t && air_proj(PORT_X, PORT_Y, 0, &sx, &sy, &d) && d > 300 && d < cur_vis) {
        int n;
        k = fx_pxr() / d;
        for (n = 0; n < 18; n++) {
            double h = n * 14.0, r = (5 + n * 1.6) * k;
            int lean = (int)(n * n * 0.08 * k * 4);
            fx_puff((int)sx + lean, VYR((int)(sy - h * k)), (int)r + 1, C_FIRE + 5, 3, 60, 1234 + n * 77 + (frame_cnt >> 4));
        }
        if (hb_t > HB_TIME - 20) {
            for (n = 0; n < 4; n++) {          /* bomb bursts: each stays where it fell, flares, then dims (EP 278) */
                int c = (int)((frame_cnt + n * 7) / 28 & 0xFFFF), ph = (int)((frame_cnt + n * 7) % 28);
                int bx = (int)sx + (int)(((c * 37 + n * 91) % 61 - 30) * k * 3);
                if (ph < 18) fx_puff(bx, VYR((int)sy - 1), (int)((4 + ph * 0.25) * k) + 1, C_FIRE + (ph > 8), 3, ph * 6, c + n);
            }
            for (n = 0; n < 6; n++) {          /* flak bursts over the island: one place each, a flash, then the puff fades */
                int c = (int)((frame_cnt + n * 11) / 64 & 0xFFFF), ph = (int)((frame_cnt + n * 11) % 64);
                int fx = (int)sx + (int)(((n * 71 + c * 13) % 121 - 60) * k * 6);
                int fy = (int)(sy - (180 + ((n * 53 + c * 29) % 200)) * k * 2);
                if (ph < 44) fx_puff(fx, VYR(fy), (int)((2 + ph * 0.06) * k) + 1, ph < 9 ? C_FIRE + ph / 3 : C_FIRE + 6, 2, 80 + ph * 3, n * 13 + c);
            }
        }
    }
    /* smoke trail of a burning plane */
    for (i = 0; i < NPUFF; i++) {
        if (!puf[i].on) continue;
        if (air_proj(puf[i].x, puf[i].y, puf[i].alt, &sx, &sy, &d) && d < cur_vis) {
            int a = puf[i].age;
            k = fx_pxr() / d;
            {
                double rm = 3.0 + a * 0.22;
                if (rm > 26) rm = 26;
                fx_puff((int)sx, VYR((int)sy), (int)(rm * k + 0.5), a < 4 ? C_FIRE + 1 : a < 10 ? C_FIRE + 4 : C_FIRE + 5, 3, a > 60 ? 60 + (a - 60) : a, i * 31);
            }
        }
        if (!paused) {
            puf[i].age++;
            puf[i].alt += 0.25;
            puf[i].x += 0.12;
            if (puf[i].age > 260) puf[i].on = 0;
        }
    }
    if (!pa_st) return;
    x = pv_x + (pa_x - pv_x) * f;
    y = pv_y + (pa_y - pv_y) * f;
    alt = pv_alt + (pa_alt - pv_alt) * f;
    hd = pv_hd + ang_diff(pa_hd, pv_hd) * f;
    bank = pv_bank + (pa_bank - pv_bank) * f;
    if (pa_st == 4) {
        if (alt < 0) alt = 0;
        if (alt > 0 && !paused && (frame_cnt & 1)) puff_add(x, y, alt);
        if (alt <= 0 && !paused && (frame_cnt & 7) == 0) puff_add(x + (rnd() & 7), y, 2);
    }
    if (!air_proj(x, y, alt, &sx, &sy, &d) || d >= cur_vis) return;
    k = fx_pxr() / sqrt(d * d + alt * alt);
    {
        double rel = atan2(x - (double)sub_x, (double)sub_y - y), elev = atan2(alt, d);
        double pitch = 0, roll = bank;
        if (pa_st == 4) { pitch = -0.6 - (pa_vz > 40 ? 0.3 : pa_vz / 130.0); roll = pa_roll + (pa_roll - 0.45) * f * 0; }
        else if (pa_typ == 3 && pa_st == 1 && pa_tgt == 0 && pa_dist < 2600) pitch = -1.0;   /* the Stuka dives */
        else if (pa_st == 3 && pa_alt < ar_cruise[pa_typ]) pitch = 0.12;
        pl_hw = (int)(spanpx[pa_typ] / 2 * k) + 1;
        pl_hh = (int)(3 * k) + 1;
        if (alt <= 0) {                        /* burning on the water, settling */
            int s = (int)(pa_lt * 0.12 * k * 3);
            fx_flames((int)sx, VYR((int)sy), pl_hw / 2 + 1, (int)(5 * k) + 3 - s / 4, 77);
            pl_sx = (int)sx; pl_sy = (int)sy;
            return;
        }
        if (spanpx[pa_typ] * k < 7) {          /* far off: a dark speck, wings and body */
            int w = (int)(spanpx[pa_typ] * k / 2 + 0.5), yy = VYR((int)sy);
            if (w < 1) w = 1;
            hline((int)sx - w, (int)sx + w, yy, C_HYD + 1);
            pset((int)sx, yy - 1, C_HYD + 3);
            if (w > 1) pset((int)sx, yy + 1, C_HYD + 8);
        } else {
            draw_model(sx, VYR(0) + sy, k, hd - rel, pitch, roll, elev);
        }
        if (pa_st == 4) fx_flames((int)sx, VYR(0) + (int)sy, pl_hw / 3 + 1, pl_hh * 3 + 2, 99);
        pl_vis = 1; pl_sx = (int)sx; pl_sy = (int)sy;
    }
}

/* SPACE in the Lewis sight: the plane comes down only if it was in the ring,
   within 1.5 km, and then a third of the bursts */
void air_mg_burst(void)
{
    int ry = mg_ay * 2;
    if (pa_st < 1 || pa_st > 2 || pa_dist >= 1500 || !pl_vis) return;
    if (abs(pl_sy - ry) > 10 + pl_hh) return;
    if (abs(pl_sx - 320) > pl_hw + 8) return;
    if (rnd() >= 85) return;
    pa_st = 4; pa_lt = 0; pa_vz = 4;
    snd_play(FX_BOOM, PAN_C);
    post_msg(S(m_airdown), 1);
}

/* test picture: THEDEEP_PLANE="type dist relbrg alt state heading" */
void air_test(const char *arg)
{
    int t = 1, dd = 2000, rb = 0, al = 200, st = 1, hd = 180;
    double b;
    sscanf(arg, "%d %d %d %d %d %d", &t, &dd, &rb, &al, &st, &hd);
    if (st == 8) { hb_t = HB_TIME; return; }    /* state 8: a raid on the harbour (bursts and flak over Valletta) */
    pa_typ = t & 3;
    b = (view_brg * 360.0 / 65536 + rb) * A_PI / 180;
    pa_x = sub_x + dd * sin(b); pa_y = sub_y - dd * cos(b);
    pa_alt = al; pa_st = st; pa_seen = 1; pa_tgt = 0;
    pa_hd = fmod(b + A_PI + hd * A_PI / 180 + 4 * A_PI, 2 * A_PI);   /* hd 0: straight at us */
    pa_vz = 20; pa_roll = 0.8;
    pv_x = pa_x; pv_y = pa_y; pv_alt = pa_alt; pv_hd = pa_hd; pv_bank = pa_bank = st == 1 ? 0.3 : 0;
    ar_rel();
    if (st == 9) {      /* test: bomb columns ahead at several ages */
        int i;
        pa_st = 0;
        memset(spl, 0, sizeof spl);
        for (i = 0; i < 4; i++) {
            wsplash(sub_x + (i - 2) * 60 + 30, sub_y - dd - i * 70, 1);
            spl[i].t = 8 + i * 18;
        }
        paused = 1;
    }
    if (st == 4) { int i; for (i = 0; i < 30; i++) puff_add(pa_x - i * 6 * sin(pa_hd), pa_y + i * 6 * cos(pa_hd), pa_alt + i * 5); }
}

void air_init_models(void)
{
    static int done;
    if (done) return;
    done = 1;
    lod = 0; build_models();
    lod = 1; build_models();
    if (getenv("THEDEEP_AIRCNT")) { int m; for (m = 0; m < 8; m++) printf("model %d: %d verts %d tris\n", m, nv[m], nt[m]); }
    lod = 0;
}

int air_state(void) { return pa_st; }
