/* THE DEEP x86 - fixed UI palette (0..63, lamps, paper); view.c sets the scene colours */
#include "game.h"

void palette_init(void)
{
    static const u8 ui[16][3] = {
        {0, 0, 0}, {255, 255, 255}, {255, 220, 60}, {230, 40, 30}, {90, 220, 230}, {80, 210, 90},
        {150, 150, 150}, {70, 72, 76}, {200, 200, 200}, {255, 140, 30}, {240, 228, 190}, {130, 85, 40},
        {50, 90, 200}, {130, 20, 15}, {30, 100, 40}, {205, 180, 120}};
    int i;
    for (i = 0; i < 16; i++) pal_set(i, ui[i][0], ui[i][1], ui[i][2]);
    pal_ramp(C_STEEL, 8, 28, 32, 36, 150, 158, 166);     /* gunmetal */
    pal_ramp(C_BRASS, 8, 70, 45, 12, 250, 215, 120);     /* brass */
    pal_ramp(C_FACE, 4, 190, 180, 150, 250, 244, 222);   /* dial face */
    pal_ramp(C_PANEL, 8, 26, 34, 30, 112, 128, 116);     /* panel green-grey */
    pal_ramp(C_GLASS, 4, 20, 30, 34, 120, 150, 160);
    /* chart: sea blues, land, grid */
    pal_ramp(C_CHART, 8, 40, 70, 110, 120, 160, 200);
    pal_ramp(C_CHART + 8, 8, 120, 100, 60, 230, 210, 150);
    for (i = 0; i < 256 - 240; i++) ;
    pal_set(C_FLASH, 255, 240, 200);
    pal_set(C_LAMPR, 255, 50, 30);
    pal_set(C_LAMPY, 255, 210, 40);
    pal_set(C_LAMPG, 60, 240, 80);
    pal_set(C_LAMPOFF, 50, 40, 36);
    pal_set(C_PAPER, 232, 222, 190);
    pal_set(C_INK, 40, 40, 70);
    pal_set(C_PAPER2, 200, 188, 150);
    pal_set(C_X3, 160, 120, 60);
    pal_set(C_X4, 90, 130, 170);
    pal_set(C_X5, 60, 60, 60);
    /* fire / smoke */
    {
        static const u8 fi[8][3] = {{255, 250, 180}, {255, 220, 80}, {255, 160, 30}, {230, 90, 20},
                                    {160, 50, 20}, {90, 80, 76}, {60, 56, 54}, {36, 34, 34}};
        for (i = 0; i < 8; i++) pal_set(C_FIRE + i, fi[i][0], fi[i][1], fi[i][2]);
    }
}
