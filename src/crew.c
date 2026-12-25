/* THE DEEP x86 - experienced crew (his wish 2026-12-25 "Mindet csinald meg", rules of EP BUILD 298):
   in a career the crew gets better with the missions won: 0-4 green, 5-11 trained, 12-21 seasoned,
   22+ veteran.  Reload 180/160/140/120 s, repair at sea 120/105/90/75 s per %, hydrophone
   7.0/7.7/8.4/9.1 km.  Other modes: green.  Nothing is stored: the level follows mis_no. */
#include "game.h"

static int lvl_of(int won) { return won >= 22 ? 3 : won >= 12 ? 2 : won >= 5 ? 1 : 0; }
int crew_level(void) { return game_mode == GM_CAREER ? lvl_of(mis_no) : 0; }
int crew_reload(void) { return 180 - 20 * crew_level(); }
int crew_repair(void) { return 120 - 15 * crew_level(); }
u16 crew_hydro(void) { return (u16)(7000 + 700 * crew_level()); }
const char *crew_name(void) { return SI(S_cr_l0 + lvl_of(mis_no)); }   /* MY UNIFORM: the career's level */
/* the first second of a mission: a better level than at the mission before */
u8 crew_pend;                   /* set at a new mission, the message comes with its first game second */
void crew_news(void)
{
    if (!crew_pend) return;
    crew_pend = 0;
    if (game_mode == GM_CAREER && mis_no > 0 && lvl_of(mis_no) > lvl_of(mis_no - 1)) post_msg(S(cr_up), 3);
}
