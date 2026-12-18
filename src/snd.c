/* THE DEEP x86 - sound mixer (placeholder: silence until the effects are in) */
#include <string.h>
#include "game.h"
#include "plat.h"
u8 engine_vol;
void snd_init(void) {}
void snd_play(int fx, int pan) { (void)fx; (void)pan; }
void engine_sound(void) {}
void music_play(int tune) { (void)tune; }
void music_stop(void) {}
void music_title(void) {}
void music_toggle(void) { music_on ^= 1; }
void mix_render(int16_t *out, int frames) { memset(out, 0, frames * 4); }
void snd_amb(int fx, int pan) { (void)fx; (void)pan; }
