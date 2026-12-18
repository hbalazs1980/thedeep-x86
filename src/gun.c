/* THE DEEP x86 - 12-pounder deck gun, Lewis gun, gun sights and the shell in
   flight (port of gun.asm, gund.asm, shell.asm, weapons.asm fire_gun, subc.asm
   gs_chk / gs_miss, subq.asm mq).
   G opens the gun sight on the surface (the bridge picture at X4): Z / X train
   it, UP / DOWN set the range on the sight (25 m a step), SPACE fires.  J opens
   the Lewis-gun sight: UP / DOWN raise / lower the ring sight, SPACE fires
   bursts while held.  The same key again, another view key or diving closes
   them.  A round set more than 60 m + range/16 off the target's range falls
   short or over, and the water column shows which. */
#include <math.h>
#include "game.h"

#define GUN_RANGE 5500
#define MG_BURST 5
extern int aim_best;
extern u8 *aim_ix;

static u8 sh_t, sh_n = 1, sh_hit, sh_spl, gs_sb, sh_lf, gd_lf;
static u8 *sh_tgt, *gs_last;
static u16 sh_tb, sh_d;
static int gs_mz;

/* ---------------------------------------------------------------- Lewis timer */
static void gun_tick(void)
{
    u8 d = (u8)(frame_cnt - gd_lf);
    gd_lf = frame_cnt;
    if ((sub_depth >> 8) >= 6) gd_mt = 0;        /* dived: the gun went below with the crew */
    gd_mt = gd_mt > d ? gd_mt - d : 0;
}

/* ---------------------------------------------------------------- keys */
void gs_keys(void)
{
    int c = 0;
    gun_tick();
    if (map_on) goto done;
    if (gs_on) {
        if (zoom != 1 || ext_view || bino || view_mode || (sub_depth >> 8) >= 6) goto close;
        if (gs_on == 2) {               /* Lewis: raise / lower the ring sight */
            if (KT(A_UP) && mg_ay >= 14) mg_ay--;
            if (KT(A_DOWN) && mg_ay < HORIZON / 2 - 3) mg_ay++;
        } else {                        /* range on the sight */
            int r = gs_rng;
            if (KT(A_UP)) r += 25;
            if (KT(A_DOWN)) r -= 25;
            if (r < 200) r = 200;
            if (r > GUN_RANGE) r = GUN_RANGE;
            gs_rng = r;
        }
    }
    if (KH(A_GUN)) c = 1;
    else if (KH(A_MG)) c = 2;
    if (!c) goto done;
    if (gs_on == c) goto close;
    if ((sub_depth >> 8) >= 6) { post_msg(S(m_gsurf), 3); goto done; }
    gs_on = c;
    zoom = 1;
    bino = 0;
    ext_view = 0;
    force_full = 2;
    need_pal = 1;
    goto done;
close:
    gs_lk = 40;                         /* ~1 s: a reflex SPACE fires no torpedo */
    gs_on = 0;
    zoom = 0;
    force_full = 2;
    need_pal = 1;
done:
    if (gs_lk) gs_lk--;
}

/* ---------------------------------------------------------------- firing */
static void gun_hit(u8 *iy)
{
    iy[SH_FLASH] = 8;                   /* flash on the hull, merchants burn where it struck */
    if (iy[SH_TYPE] < T_DESTROYER) { set_ping(iy, sh_tb >> 8); iy[SH_FLASH] = 40; }
    iy[SH_GUN]++;
    if (iy[SH_GUN] >= gun_limit(iy)) {
        iy[SH_STATE] = ST_SINK;
        iy[SH_SINK] = 0;
        score_t += iy[SH_TONS];
        conv_alert = 1;
        post_msg(S(m_gsink), 2);
    } else post_msg(S(m_ghit), 1);
}

static void gs_chk(u8 *iy)              /* set range against her range: 0 ok, 1 short, 2 over */
{
    int d = W16(iy, SH_DIST), tol = (d >> 4) + 60, diff = gs_rng - d;
    gs_res = diff >= 0 ? 2 : 1;
    if (abs(diff) < tol) gs_res = 0;
}

static void sh_land(void)
{
    u8 *iy = sh_tgt;
    sh_t = 0;
    if (iy && iy[SH_TYPE]) {
        if (sh_hit) { snd_play(FX_FAR, PAN_C); gun_hit(iy); return; }
        sh_tb = W16(iy, SH_BRG);        /* the column at her */
    }
    snd_play(FX_SPLASH, PAN_C);
    sh_spl = 40;
    if (!gs_res) { gs_sb = HORIZON + 4; post_msg(S(m_gmiss), 3); }
    else if (gs_res == 1) { gs_sb = HORIZON + 4; post_msg(S(y_gsho), 3); }
    else { gs_sb = zoom ? HORIZON - 20 : HORIZON - 6; post_msg(S(y_gove), 3); }
}

void fire_gun(void)
{
    u8 *iy;
    u16 d;
    if ((sub_depth >> 8) >= 6) { post_msg(S(m_gsurf), 3); return; }
    if (!gun_ammo) { post_msg(S(m_gammo), 3); return; }
    gun_ammo--;
    snd_play(FX_GUN, PAN_C);
    fired_t = 40;                       /* gunfire is heard by the escorts */
    gd_fl = 6;
    if (sh_t) sh_land();
    iy = sight_target();
    sh_hit = 0;
    if (!iy) { sh_tgt = NULL; gs_res = 0; d = gs_rng; }
    else {
        sh_tgt = iy;
        gs_chk(iy);
        if (gs_res) d = gs_rng;
        else {
            d = W16(iy, SH_DIST);
            if (d < GUN_RANGE) sh_hit = (rnd() & 255) < 230 - d / 24;
        }
    }
    sh_d = d;
    sh_n = sh_t = d / 40 + 4;
    sh_tb = view_brg;
    sh_lf = frame_cnt;
}

/* SPACE held in the Lewis sight: bursts of 5 rounds (planes: air.c) */
void air_mg_burst(void);
void fire_mg(void)
{
    if (mg_rnd < MG_BURST) { post_msg(S(m_gammo), 3); return; }
    mg_rnd -= MG_BURST;
    snd_play(FX_MG, PAN_C);
    mg_fl = 5;
    gd_mt = 750;                        /* the Lewis stays shipped on the bridge a while */
    air_mg_burst();
}

/* per game loop: shell flight and splash timers */
void sh_tick(void)
{
    u8 c = (u8)(frame_cnt - sh_lf);
    sh_lf = frame_cnt;
    sh_spl = sh_spl > c ? sh_spl - c : 0;
    if (!sh_t) return;
    if (sh_t <= c) sh_land(); else sh_t -= c;
}

/* ---------------------------------------------------------------- drawing */
static int rel_x(u16 brg) { return 320 + ((s16)(brg - view_brg) >> (zoom ? 2 : 4)); }

static void sh_draw(void)
{
    if (title_mode || cur_shape != VS_RECT) return;
    if (!sh_t) {                        /* the water column, falling back */
        int h = sh_spl, x, y, k;
        if (!h) return;
        x = rel_x(sh_tb);
        h = h * (zoom ? 3 : 1);
        for (y = 0; y < h; y++) {       /* a column of spray, wider at the top as it falls */
            int w = 2 + (zoom ? 3 : 1) + (sh_spl < 24 ? (h - y) * (24 - sh_spl) / 60 : 0);
            int yy = gs_sb - y;
            if (yy < 0) break;
            for (k = -w; k <= w; k++)
                if (((k * 7 + y * 3 + sh_spl) & 3) || abs(k) < w - 1)
                    pset(x + k, VYR(yy), abs(k) < 2 ? C_SPLASH : C_FOAM);
        }
        return;
    }
    {   /* the shell: a bright dot on an arc from the gun to the target */
        int p = (sh_n - sh_t) * 256 / sh_n, tx, x, y, arc;
        u16 tb = sh_tgt && sh_tgt[SH_TYPE] ? W16(sh_tgt, SH_BRG) : sh_tb;
        tx = rel_x(tb) - 320;
        x = 320 + tx * p / 256;
        y = gs_on == 1 ? gs_mz : 208;
        y = y - (y - HORIZON) * p / 256;
        arc = (24 + sh_d / 64) * 4 * p * (256 - p) / 65536;
        y -= arc;
        if (y < 4) y = 4;
        rectfill(x - 1, VYR(y - 1), 3, 3, C_YELLOW);
        pset(x, VYR(y), C_WHITE);
    }
}

/* shaded box: dark body, lit top edge, darker right edge */
static void sbox(int x, int y, int w, int h, int base)
{
    int yy;
    for (yy = 0; yy < h; yy++) {
        int c = base + (yy < 2 ? 3 : yy < h / 3 ? 2 : 1);
        hline(x, x + w - 1, VYR(y + yy), c);
        pset(x + w - 1, VYR(y + yy), base);
        pset(x, VYR(y + yy), base + 3);
    }
}

/* the gun sight: the 12-pdr from behind as the layer sees it, the barrel
   rising with the set range; or the Lewis from behind with its ring sight */
static void gs_draw(void)
{
    char t[48];
    int y, ry = mg_ay * 2;
    gs_mz = gs_on == 2 ? ry / 2 + 100 : HORIZON + 44 - (gs_rng >> 7);
    for (y = gs_mz; y < VIEW_H; y++) {  /* barrel: a cylinder, lit from the upper left */
        int w = gs_on == 2 ? 3 + (y - gs_mz) / 10 : 4 + (y - gs_mz) / 4, x0 = 320 - w, x1 = 320 + w;
        hline(x0, x1, VYR(y), C_STEEL + 1);
        hline(x0 + w / 3, x0 + w * 2 / 3 + 1, VYR(y), C_STEEL + 3);
        hline(x0 + w / 2, x0 + w / 2 + 1, VYR(y), C_STEEL + 5);
        pset(x1, VYR(y), C_STEEL);
        pset(x0, VYR(y), C_STEEL);
    }
    if (gs_on == 1) {
        rectfill(316, VYR(gs_mz - 2), 9, 3, C_STEEL + 2);          /* muzzle ring */
        sbox(280, 184, 81, 40, C_STEEL);                            /* breech */
        sbox(232, 206, 177, 18, C_STEEL);                           /* cradle */
        sbox(226, 190, 54, 10, C_STEEL + 1);                        /* layer's telescope */
        rectfill(222, VYR(192), 5, 6, C_GLASS + 2);
        rectfill(300, VYR(190), 41, 4, C_STEEL + 4);                /* breech block lever */
    } else {
        sbox(264, 188, 113, 12, C_STEEL);                           /* drum magazine */
        hline(268, 372, VYR(189), C_STEEL + 5);
        sbox(300, 200, 41, 24, C_STEEL);                            /* receiver */
        sbox(280, 210, 13, 14, C_STEEL + 1);                        /* spade grips */
        sbox(348, 210, 13, 14, C_STEEL + 1);
        {   /* ring sight round the aim point, and its bead */
            int a;
            for (a = 0; a < 64; a++) {
                double an = a * 6.2831853 / 64;
                pset(320 + (int)(24 * cos(an)), VYR(ry + (int)(22 * sin(an))), C_YELLOW);
            }
            hline(296, 344, VYR(ry), C_YELLOW);
            vline(320, VYR(ry - 22), VYR(ry + 22), C_YELLOW);
            rectfill(319, VYR(ry - 1), 3, 3, C_RED);
        }
    }
    {   /* muzzle flash (and Lewis tracers up through the ring) */
        u8 *fl = gs_on == 1 ? &gd_fl : &mg_fl;
        if (*fl) {
            int k;
            (*fl)--;
            for (k = 0; k < 14; k++) {
                int w = 14 - k;
                hline(320 - w, 320 + w, VYR(gs_mz - 4 - k), k < 4 ? C_WHITE : k < 9 ? C_YELLOW : C_ORANGE);
            }
            if (gs_on == 2) {
                for (y = ry - 20 + ((~frame_cnt) & 7); y < gs_mz - 18; y += 10) rectfill(318, VYR(y), 4, 4, C_YELLOW);
            }
        }
    }
    /* sight texts */
    if (gs_on == 1) {
        sprintf(t, "%s %4d M", S(y_gsight), gs_rng);
        text_sh(40, VYR(186), t, C_YELLOW, C_BLACK, 2);
        if (aid_aim) {
            if (aim_best >= 0) {
                gs_last = aim_ix;
                sprintf(t, "%s %5d M", S(y_gdist), W16(aim_ix, SH_DIST));
                text_sh(600 - text_w(t, 2), VYR(186), t, C_YELLOW, C_BLACK, 2);
            } else if (gs_last && gs_last[SH_TYPE] && gs_last[SH_SEEN] == 1 && gs_last[SH_STATE] == ST_SINK)
                text_sh(600 - text_w(S(y_gsink), 2), VYR(186), S(y_gsink), C_YELLOW, C_BLACK, 2);
        }
    } else {
        sprintf(t, "%s", S(y_gsight));
        text_sh(40, VYR(186), t, C_YELLOW, C_BLACK, 2);
    }
}

/* the Lewis gun on its bridge pillar, front right, shown while it is shipped */
static void lewis_bridge(void)
{
    int gx = 320 - ((s16)peri_rel >> 4) + 224, y, lean = -((s16)peri_rel >> 10);
    if (lean > 6) lean = 6;
    if (lean < -6) lean = -6;
    if (gx < -60 || gx > 700) return;
    /* pillar */
    for (y = 186; y < VIEW_H - 14; y++) { hline(gx - 2, gx + 3, VYR(y), C_STEEL + 3); pset(gx + 3, VYR(y), C_STEEL + 1); }
    rectfill(gx - 5, VYR(VIEW_H - 16), 12, 3, C_STEEL + 2);
    /* receiver and grips */
    sbox(gx - 12, 178, 26, 9, C_STEEL + 1);
    sbox(gx - 16, 186, 5, 9, C_STEEL + 1);
    /* barrel jacket: forward and up, leaning with the view */
    for (y = 0; y < 22; y++) {
        int x0 = gx + 10 + y + lean * y / 8, yy = 180 - y / 2;
        hline(x0, x0 + 3, VYR(yy), C_STEEL + 4);
        hline(x0, x0 + 3, VYR(yy + 1), C_STEEL + 2);
    }
    /* pan magazine on top */
    rectfill(gx - 14, VYR(173), 26, 4, C_STEEL + 2);
    hline(gx - 13, gx + 10, VYR(173), C_STEEL + 5);
    if (mg_fl) { int fx = gx + 34 + lean * 22 / 8; rectfill(fx, VYR(166), 6, 5, C_YELLOW); pset(fx + 2, VYR(168), C_WHITE); }
}

void gun_draw(void)
{
    sh_draw();
    if (title_mode || cur_shape != VS_RECT) return;
    if (gs_on) { gs_draw(); return; }
    if (zoom) return;
    if (gd_mt) lewis_bridge();
}
