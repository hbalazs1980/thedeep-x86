/* THE DEEP x86 - keyboard edges, key bindings (keys.asm) */
#include <string.h>
#include "game.h"
#include "plat.h"

const u8 key_default[N_ACT] = {
    SC_Q, SC_A, SC_LEFT, SC_RIGHT, SC_UP, SC_DOWN, SC_W, SC_S, SC_E, SC_C,
    SC_SPACE, SC_F, SC_G, SC_J, SC_P, SC_Z, SC_X, SC_R, SC_N, SC_B,
    SC_V, SC_TAB, SC_M, SC_T, SC_H, SC_K, SC_D, SC_1, SC_2, SC_3,
    SC_L, SC_Y, SC_U, SC_SEMI, SC_BKSP, SC_ENTER};
u8 key_bind[N_ACT];
u8 kpress[256];
u8 kmap_on;
static u8 jprev;

/* one call per frame: kpress[sc] = 1 for every key pressed since the last call */
void kbd_edges(void)
{
    int k;
    u8 j;
    memset(kpress, 0, sizeof kpress);
    while ((k = plat_getkey()) != 0) kpress[k & 255] = 1;
    /* joystick (game port, unless the controls are keyboard only): the stick
       steers and dives like the cursor keys (the bound keys of those actions),
       fire (a short press, on release) = torpedo; fire held + stick down / up = flood / blow the tanks */
    static u8 fdir;
    j = ctrl_mode ? plat_joy() : 0;
    if (j != jprev) {
        static const u8 act[4] = {A_UP, A_DOWN, A_LEFT, A_RIGHT};
        int b, f = j & 16;
        for (b = 0; b < 4; b++) {
            int a = act[b], on = (j >> b) & 1, was = (jprev >> b) & 1;
            if (f && b < 2) a = b == 0 ? A_BLOW : A_FLOOD;
            if (on && !was) { key_down[key_bind[a]] = 1; kpress[key_bind[a]] = 1; }
            if (!on && was) {
                key_down[key_bind[a]] = 0;
                if (b < 2) key_down[key_bind[b == 0 ? A_BLOW : A_FLOOD]] = 0, key_down[key_bind[act[b]]] = 0;
            }
        }
        if (f && (j & 3)) fdir = 1;                  /* fire held for the ballast: no torpedo */
        if (!f && (jprev & 16)) { if (!fdir) kpress[key_bind[A_FIRE]] = kpress[SC_SPACE] = 1; fdir = 0; }   /* torpedo on release */
    }
    jprev = j;
    if (kpress[SC_F3]) music_toggle();
}
int any_key(void)
{
    int i;
    for (i = 1; i < 256; i++) if (kpress[i]) return i;
    return 0;
}

static const char *const kn[0x59] = {
    0, "ESC", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "-", "=", "BKSP", "TAB",
    "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "(", ")", "ENTER", "CTRL", "A", "S",
    "D", "F", "G", "H", "J", "K", "L", ";", "'", "`", "SHIFT", "\\", "Z", "X", "C", "V",
    "B", "N", "M", ",", ".", "/", "RSHIFT", "NUM*", "ALT", "SPACE", "CAPS", "F1", "F2", "F3", "F4", "F5",
    "F6", "F7", "F8", "F9", "F10", "NUMLK", "SCRLK", "NUM7", "NUM8", "NUM9", "NUM-", "NUM4", "NUM5", "NUM6", "NUM+", "NUM1",
    "NUM2", "NUM3", "NUM0", "NUM.", 0, 0, 0, "F11", "F12"};
const char *key_name(int sc)
{
    static char b[8];
    switch (sc) {
    case SC_UP: return "\x66";
    case SC_DOWN: return "\x67";
    case SC_LEFT: return "\x68";
    case SC_RIGHT: return "\x69";
    case SC_INS: return "INS"; case SC_DEL: return "DEL"; case SC_HOME: return "HOME"; case SC_END: return "END";
    case SC_PGUP: return "PGUP"; case SC_PGDN: return "PGDN"; case SC_KPENTER: return "NUMENT";
    case SC_RCTRL: return "RCTRL"; case SC_RALT: return "ALTGR";
    }
    if (kb_hu) {     /* Hungarian QWERTZ: the keycaps say Z on the Y key and vice versa */
        if (sc == SC_Y) return "Z";
        if (sc == SC_Z) return "Y";
        if (sc == SC_0) return "\x5F";   /* Ö */
        if (sc == SC_SEMI) return "\x5C"; /* É */
    }
    if (sc < 0x59 && kn[sc]) return kn[sc];
    sprintf(b, "#%02X", sc);
    return b;
}
void key_reset(void) { memcpy(key_bind, key_default, N_ACT); }
int key_load(void)
{
    FILE *f = fopen("THEDEEP.KEY", "rb");
    u8 b[N_ACT + 4];
    key_reset();
    if (!f) return 0;
    {   /* files of earlier builds lack the last action(s): those keep their default */
        size_t n = fread(b, 1, N_ACT + 4, f);
        if (n > 4 + 33 && !memcmp(b, "TDK1", 4)) memcpy(key_bind, b + 4, n - 4);
    }
    fclose(f);
    return 1;
}
void key_save(void)
{
    FILE *f = fopen("THEDEEP.KEY", "wb");
    if (!f) return;
    fwrite("TDK1", 1, 4, f);
    fwrite(key_bind, 1, N_ACT, f);
    fclose(f);
}
