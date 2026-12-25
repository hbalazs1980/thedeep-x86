/* THE DEEP x86 - sailing schooners (his wish 2026-12-25 "Mindet csinald meg", rules and texts of EP
   BUILD 299): small coasters of 100-300 GRT, 35 m, 5 knots.  The first may show up 20 game minutes
   into a patrol, then every 40 minutes with an even chance (not in a gale, not in lessons, one at a
   time), 10 km away on the water north of 45 km, steering roughly towards us.  No screw: never heard.
   Torpedoes run under her, so it is the gun: the first hit stops an unarmed one (the crew takes to the
   boats); 3 hits sink her.  Some are Q-ships (a quarter easy, a third normal, half hard): she unmasks
   her gun when we are surfaced within 1800 m or at the first hit, then fires every 8 s up to 3000 m;
   4 hits sink her.  She counts as a merchant (score, tonnage, Jolly Roger), never as a mission target.
   Ship bytes: SH_TIMER = flags (SC_ARMED, SC_SHOWN, SC_STOP, SC_TOLD). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "game.h"
#include "fx.h"

#define SC_ARMED 1
#define SC_SHOWN 2
#define SC_STOP 4
#define SC_TOLD 8
#define SC_WAIT 16              /* skips her first gun turn: first shot 8-16 s after the gun shows (EP 299 final) */
static u16 sc_t = 20 * 60;              /* [S] game seconds to the next look */
extern s8 pr_l, pr_a;
extern u8 pr_run, pr_msg;

void sc_reset(void) { sc_t = 20 * 60; pr_l = pr_a = -1; pr_run = pr_msg = 0; }
int sc_armed(const u8 *ix) { return (ix[SH_TIMER] & SC_ARMED) != 0; }
int sc_spr(const u8 *ix) { return ix[SH_TIMER] & SC_SHOWN ? 11 : 10; }   /* the sprite: the gun shows once unmasked */

static int sc_place(u8 *ix, u8 brg, u16 d)
{
    long x = (long)sub_x + (long)d * sin_a(brg) / 127, y = (long)sub_y - (long)d * cos_a(brg) / 127;
    if (x < 1000 || x > 64500 || y < 1000 || y >= 45000) return 0;
    if (land_at((u16)x, (u16)y)) return 0;
    W16(ix, 3) = (u16)x; W16(ix, 6) = (u16)y; ix[2] = ix[5] = 0;
    return 1;
}

/* a new schooner at distance d, bearing brg (byte) from us; armed: -1 by chance */
static int sc_spawn(u16 d, int brg, int armed)
{
    int i, k;
    u8 *ix = NULL;
    for (i = 0; i < MAX_SHIPS; i++) if (ships[i][SH_TYPE] == T_SCHOONER) return 0;
    for (i = ALLY_SLOT + 1; i <= MAX_SHIPS - 2; i++) if (!ships[i][SH_TYPE]) { ix = ships[i]; break; }
    if (!ix) return 0;
    memset(ix, 0, SH_SIZE);
    for (k = 0; k < 12; k++) {
        u8 b = brg >= 0 && !k ? (u8)brg : rnd();
        if (sc_place(ix, b, d)) { brg = b; break; }
    }
    if (k == 12) return 0;
    ix[SH_TYPE] = T_SCHOONER;
    ix[SH_STATE] = ST_CRUISE;
    ix[SH_HP] = 1;
    ix[SH_TONS] = (rnd() & 1) ? 1 : 2 + (rnd() & 1);   /* 100 GRT half the time, else 200 or 300 (EP 299) */
    ix[SH_HEAD] = ix[SH_THEAD] = (u8)(brg + 128 + (int)(rnd() % 43) - 21);   /* towards us, +-30 degrees */
    W16(ix, SH_SPD) = 5 << 8;
    ix[SH_PING] = rnd() & 7;
    if (armed < 0) armed = rnd() < (difficulty == 0 ? 64 : difficulty == 1 ? 85 : 128);
    if (armed) ix[SH_TIMER] = SC_ARMED;
    {   /* her distance and bearing at once (ship_tick may skip a second far out) */
        s16 dx, dy;
        obj_delta(ix, &dx, &dy);
        W16(ix, SH_DIST) = approx_dist(dx, dy);
        W16(ix, SH_BRG) = atan2_16(dx, dy);
    }
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "schooner at %u,%u armed %d\n", OX(ix), OY(ix), armed);
    return 1;
}

/* once a game second (ships_tick) */
void sc_spawn_tick(void)
{
    static u8 tested;
    if (!tested && getenv("THEDEEP_SCHOONER")) {     /* test: "distance bearing-degrees armed(0/1, 2 = unmasked)" */
        int d = 3000, b = 0, a = 0, i;
        tested = 1;
        sscanf(getenv("THEDEEP_SCHOONER"), "%d %d %d", &d, &b, &a);
        if (sc_spawn((u16)d, (u8)(b * 256 / 360 + (sub_head >> 8)), a != 0))
            for (i = 0; i < MAX_SHIPS; i++) if (ships[i][SH_TYPE] == T_SCHOONER) {
                ships[i][SH_HEAD] = ships[i][SH_THEAD] = (u8)(ships[i][SH_BRG + 1] + 64);   /* broadside on for the pictures */
                if (a == 2) ships[i][SH_TIMER] |= SC_SHOWN | SC_TOLD;
            }
        return;
    }
    if (game_mode == GM_TUT || title_mode) return;
    if (sc_t > 1) { sc_t--; return; }
    sc_t = 40 * 60;
    if ((rnd() & 1) || sea_state >= 3) return;
    sc_spawn(10000, -1, -1);
}

static void sc_unmask(u8 *ix)
{
    if (ix[SH_TIMER] & SC_SHOWN) return;
    ix[SH_TIMER] |= SC_SHOWN | SC_TOLD | SC_WAIT;
    game_msg(S(sc_gun), 2);
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "schooner unmasks at %lu\n", (unsigned long)clk_sec);
    time_scale = 0;
}

void sc_tick(u8 *ix)
{
    u8 f = ix[SH_TIMER];
    u16 d = W16(ix, SH_DIST);
    if (d > 20000) { ix[SH_TYPE] = 0; return; }       /* sailed away */
    if (!(f & SC_TOLD) && ix[SH_SEEN] == 1) {         /* first sight */
        char m[64];
        ix[SH_TIMER] |= SC_TOLD;
        sprintf(m, "%s%03u%c", S(sc_seen), deg_from_byte(ix[SH_BRG + 1]), CH_DEG);
        game_msg(m, 1);
        time_scale = 0;
        beep();
    }
    speed_toward(ix, f & SC_STOP ? 0 : 5 << 8);
    ship_move(ix);
    if ((f & SC_ARMED) && !(f & SC_SHOWN) && (sub_depth >> 8) < 6 && d < 1800) sc_unmask(ix);
    if (!(ix[SH_TIMER] & SC_SHOWN) || title_mode || (sub_depth >> 8) >= 7 || d > 3000 || ((clk_sec + ix[SH_PING]) & 7)) return;
    if (ix[SH_TIMER] & SC_WAIT) { ix[SH_TIMER] &= ~SC_WAIT; return; }   /* the trap message can be read */
    snd_play(FX_FAR, pan_of_ship(ix));                /* the Q-ship's gun */
    if (getenv("THEDEEP_TRACE")) fprintf(stderr, "schooner fires at %lu\n", (unsigned long)clk_sec);
    ix[SH_FLASH] = 6;
    if (rnd() < 26) {
        add_damage_z(5, 1);
        shake = 1;
        wsplash(sub_x + (s8)rnd() / 8, sub_y + (s8)rnd() / 8, 0);
        post_msg(S(m_shelled), 2);
    } else {
        u8 a = rnd();
        u16 r = 40 + (rnd() & 255);
        wsplash(sub_x + mulsin(r, sin_a(a)), sub_y - mulsin(r, cos_a(a)), 0);
        post_msg(S(m_splash), 3);
    }
}

/* a shell hit her and she is still afloat: -> 1 when the message is said here */
int sc_hit(u8 *ix)
{
    if (ix[SH_TIMER] & SC_ARMED) { sc_unmask(ix); return 1; }
    if (ix[SH_TIMER] & SC_STOP) return 0;
    ix[SH_TIMER] |= SC_STOP | SC_TOLD;
    post_msg(S(sc_stop), 1);
    return 1;
}

void sc_io(FILE *f, int wr)             /* after the coast targets in a game save; older saves: defaults */
{
    u8 b[7];
    if (wr) {
        b[0] = sc_t & 255; b[1] = sc_t >> 8; b[2] = kills[T_SCHOONER]; b[3] = (u8)pr_l; b[4] = (u8)pr_a; b[5] = pr_run; b[6] = pr_msg;
        fwrite(b, 7, 1, f);
        return;
    }
    if (fread(b, 7, 1, f) != 1) { sc_reset(); kills[T_SCHOONER] = 0; return; }
    sc_t = b[0] | b[1] << 8; kills[T_SCHOONER] = b[2]; pr_l = (s8)b[3]; pr_a = (s8)b[4]; pr_run = b[5]; pr_msg = b[6];
    if (pr_l >= MAX_SHIPS || pr_a >= MAX_SHIPS || pr_l < -1 || pr_a < -1) pr_l = pr_a = -1;
}
