#ifndef FX_H
#define FX_H
int fx_sea_row(int d);
double fx_pxr(void);
void fx_column(int x, int yb, int H, int W, int t, int life, u32 seed);
void fx_puff(int x, int y, int r, int c0, int n, int thin, u32 seed);
void fx_flames(int x, int y, int w, int h, u32 seed);
void wsplash(u16 x, u16 y, int big);
void torp_trail_tick(void);
int torp_trail(int i, int k, u16 *x, u16 *y);
int fx_proj(double x, double y, double *sx, double *row, double *dist);
void fx_torps_draw(double frac);
#endif
