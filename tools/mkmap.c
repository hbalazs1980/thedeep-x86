/* tools/mkmap.c: data/THEDEEP.MAP = the chart raster, 1024 x 1024 samples 64 m apart
   (sample i at world metre i * 64): 1 MB height plane, then 1 MB depth plane.
   Built by the Makefile with the host gcc; the game reads it on the first TAB. */
#include <stdio.h>
#include <stdlib.h>
#include "../src/gen/incdata.h"
#include "../src/gen/seabed.h"
#include "../src/chartgen.h"
int main(int argc, char **argv)
{
    static unsigned char h[1024 * 1024], d[1024 * 1024];
    int x, y;
    FILE *f;
    for (y = 0; y < 1024; y++)
        for (x = 0; x < 1024; x++) map_sample(x * 64.0, y * 64.0, &h[y * 1024 + x], &d[y * 1024 + x]);
    f = fopen(argc > 1 ? argv[1] : "data/THEDEEP.MAP", "wb");
    if (!f) return 1;
    fwrite(h, 1, sizeof h, f); fwrite(d, 1, sizeof d, f);
    fclose(f);
    return 0;
}
