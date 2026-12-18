/* THE DEEP x86 - platform layer (DOS: VESA + SB16 + keyboard IRQ; host: headless test runner) */
#ifndef PLAT_H
#define PLAT_H
#include <stdint.h>

#define SCR_W 640
#define SCR_H 480

/* scan codes (set 1); extended keys get 0x80 | code */
enum {
    SC_ESC = 0x01, SC_1 = 0x02, SC_2, SC_3, SC_4, SC_5, SC_6, SC_7, SC_8, SC_9, SC_0,
    SC_MINUS = 0x0C, SC_EQUALS, SC_BKSP, SC_TAB, SC_Q, SC_W, SC_E, SC_R, SC_T, SC_Y, SC_U,
    SC_I, SC_O, SC_P, SC_LBR, SC_RBR, SC_ENTER, SC_LCTRL, SC_A, SC_S, SC_D, SC_F, SC_G,
    SC_H, SC_J, SC_K, SC_L, SC_SEMI, SC_QUOTE, SC_GRAVE, SC_LSHIFT, SC_BSLASH, SC_Z, SC_X,
    SC_C, SC_V, SC_B, SC_N, SC_M, SC_COMMA, SC_DOT, SC_SLASH, SC_RSHIFT, SC_KPMUL, SC_LALT,
    SC_SPACE, SC_CAPS, SC_F1, SC_F2, SC_F3, SC_F4, SC_F5, SC_F6, SC_F7, SC_F8, SC_F9, SC_F10,
    SC_NUMLK, SC_SCRLK, SC_KP7, SC_KP8, SC_KP9, SC_KPMIN, SC_KP4, SC_KP5, SC_KP6, SC_KPPLUS,
    SC_KP1, SC_KP2, SC_KP3, SC_KP0, SC_KPDOT,
    SC_F11 = 0x57, SC_F12 = 0x58,
    SC_UP = 0x80 | 0x48, SC_DOWN = 0x80 | 0x50, SC_LEFT = 0x80 | 0x4B, SC_RIGHT = 0x80 | 0x4D,
    SC_INS = 0x80 | 0x52, SC_DEL = 0x80 | 0x53, SC_HOME = 0x80 | 0x47, SC_END = 0x80 | 0x4F,
    SC_PGUP = 0x80 | 0x49, SC_PGDN = 0x80 | 0x51, SC_KPENTER = 0x80 | 0x1C, SC_RCTRL = 0x80 | 0x1D,
    SC_RALT = 0x80 | 0x38
};

extern volatile uint8_t key_down[256];   /* 1 while held */

int  plat_init(void);            /* video + keyboard + timer + sound; 0 = ok */
void plat_shutdown(void);
void plat_setpal(const uint8_t *rgb, int first, int n);   /* 8-bit RGB triples */
void plat_present(const uint8_t *fb, const uint8_t *dirty);  /* dirty[y] != 0 = row changed */
void plat_inject(int c);          /* put a key press into the queue (test runs) */
int  plat_getkey(void);          /* next key press scan code from the queue, 0 = none */
uint32_t plat_ms(void);
uint32_t plat_us(void);          /* microseconds (profiling) */          /* milliseconds since start */
void plat_idle(void);            /* called while waiting: host advances its clock */
void plat_audio_pump(void);      /* keep the sound buffer filled */
int  plat_joy(void);             /* bit0 up 1 down 2 left 3 right 4 fire; 0 if none */
const char *plat_name(void);     /* description of the detected hardware */
extern int snd_rate;             /* mixer rate, 0 = no sound */
extern char plat_info[256];

/* filled by the mixer (snd.c) */
void mix_render(int16_t *out, int frames);   /* stereo interleaved */
#endif
