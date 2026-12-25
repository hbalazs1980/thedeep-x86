/* THE DEEP x86 - the chart's land height and sea depth in world metres (bilinear grids + value noise).
   Used by tools/mkmap.c to precompute data/THEDEEP.MAP (64 m raster), and by chart.c when that file is missing. */
#include <math.h>
#include <stdint.h>
/* bilinear samples of the 64 x 64 land and seabed grids (1024 m cells) */
static double land_h(double x, double y)
{
    double fx = x / 1024.0 - 0.5, fy = y / 1024.0 - 0.5;
    int cx = (int)floor(fx), cy = (int)floor(fy), i, j;
    double ax = fx - cx, ay = fy - cy, v[2][2];
    for (j = 0; j < 2; j++) for (i = 0; i < 2; i++) {
        int gx = cx + i, gy = cy + j;
        if (gx < 0) gx = 0;
        if (gy < 0) gy = 0;
        if (gx > 63) gx = 63;
        if (gy > 63) gy = 63;
        v[j][i] = (L_land_map[gy * 16 + (gx >> 2)] >> ((gx & 3) * 2)) & 3;
    }
    return (v[0][0] * (1 - ax) + v[0][1] * ax) * (1 - ay) + (v[1][0] * (1 - ax) + v[1][1] * ax) * ay;
}
static double sea_d(double x, double y)
{
    double fx = x / 1024.0 - 0.5, fy = y / 1024.0 - 0.5;
    int cx = (int)floor(fx), cy = (int)floor(fy), i, j;
    double ax = fx - cx, ay = fy - cy, v[2][2];
    for (j = 0; j < 2; j++) for (i = 0; i < 2; i++) {
        int gx = cx + i, gy = cy + j;
        if (gx < 0) gx = 0;
        if (gy < 0) gy = 0;
        if (gx > 63) gx = 63;
        if (gy > 63) gy = 63;
        v[j][i] = seabed_tab[gy * 64 + gx];
    }
    return (v[0][0] * (1 - ax) + v[0][1] * ax) * (1 - ay) + (v[1][0] * (1 - ax) + v[1][1] * ax) * ay;
}
/* value noise in world metres: the coast and the shallows are not cut on cell lines */
static double vnoise(double x, double y)
{
    int ix = (int)floor(x), iy = (int)floor(y), i, j;
    double fx = x - ix, fy = y - iy, v[2][2];
    for (j = 0; j < 2; j++) for (i = 0; i < 2; i++) {
        uint32_t h = (uint32_t)(ix + i) * 374761393u + (uint32_t)(iy + j) * 668265263u;
        h = (h ^ (h >> 13)) * 1274126177u;
        v[j][i] = ((h >> 8) & 1023) / 1023.0;
    }
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy);
    return (v[0][0] * (1 - fx) + v[0][1] * fx) * (1 - fy) + (v[1][0] * (1 - fx) + v[1][1] * fx) * fy;
}
static double coast_n(double x, double y)
{
    return (vnoise(x / 700, y / 700) - 0.5) * 0.5 + (vnoise(x / 230, y / 230) - 0.5) * 0.25 + (vnoise(x / 80, y / 80) - 0.5) * 0.1;
}
/* the two raster planes: height (h + 0.5) * 64 and depth in metres (with its noise), 0..255 */
static void map_sample(double wx, double wy, unsigned char *h, unsigned char *d)
{
    double hv = (land_h(wx, wy) + coast_n(wx, wy) + 0.5) * 64, dv = sea_d(wx, wy) * (0.85 + vnoise(wx / 1800, wy / 1800) * 0.3);
    /* the enemy harbour of the special operations (EP 303): its basin behind the net is water on the chart too,
       where the game's 1 km land cells are water (x 8..13.3 km, y 6.1..9 km), with quays along its edge */
    if (wx >= 8000 && wx < 13300 && wy >= 6100 && wy < 9000) {
        int cx = (int)(wx / 1024), cy = (int)(wy / 1024);
        if (!((L_land_map[cy * 16 + (cx >> 2)] >> ((cx & 3) * 2)) & 3)) {
            double e = 1e9, q;
            int i, j;
            for (j = -1; j <= 1; j++) for (i = -1; i <= 1; i++) {       /* metres to the nearest land cell */
                int gx = cx + i, gy = cy + j;
                if ((i || j) && gx >= 0 && gy >= 0 && ((L_land_map[gy * 16 + (gx >> 2)] >> ((gx & 3) * 2)) & 3)) {
                    double x0 = gx * 1024.0, y0 = gy * 1024.0, ddx = wx < x0 ? x0 - wx : wx > x0 + 1024 ? wx - x0 - 1024 : 0,
                           ddy = wy < y0 ? y0 - wy : wy > y0 + 1024 ? wy - y0 - 1024 : 0;
                    q = sqrt(ddx * ddx + ddy * ddy);
                    if (q < e) e = q;
                }
            }
            if (e > 90) { if (hv > 28) hv = 28; if (dv < 14) dv = 14; }
            else { hv = 40; dv = 0; }                                   /* the quay: a straight edge */
        }
    }
    *h = hv < 0 ? 0 : hv > 255 ? 255 : (unsigned char)(hv + 0.5);
    *d = dv < 0 ? 0 : dv > 255 ? 255 : (unsigned char)(dv + 0.5);
}
