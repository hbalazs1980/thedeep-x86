#ifndef GFX_H
#define GFX_H
#include <stdint.h>
#include "plat.h"

extern uint8_t fb[SCR_W * SCR_H];
extern uint8_t dirty[SCR_H];
extern uint8_t palette[768];
extern int clip_x0, clip_y0, clip_x1, clip_y1;   /* x1/y1 exclusive */

void gfx_clip(int x0, int y0, int x1, int y1);
void gfx_noclip(void);
void gfx_dirty(int y0, int y1);
void gfx_all_dirty(void);
void gfx_present(void);
static inline void pset(int x, int y, int c)
{
    if (x >= clip_x0 && x < clip_x1 && y >= clip_y0 && y < clip_y1) { fb[y * SCR_W + x] = c; dirty[y] = 1; }
}
void hline(int x0, int x1, int y, int c);      /* x1 inclusive */
void vline(int x, int y0, int y1, int c);
void rectfill(int x, int y, int w, int h, int c);
void rect(int x, int y, int w, int h, int c);
void line(int x0, int y0, int x1, int y1, int c);
void circle(int cx, int cy, int r, int c);
void disc(int cx, int cy, int r, int c);
void ring(int cx, int cy, int r0, int r1, int c);
void tri(int x0, int y0, int x1, int y1, int x2, int y2, int c);
void cls(int c);
void blit(const uint8_t *src, int sw, int sh, int x, int y);         /* 0 = transparent */
void blit_raw(const uint8_t *src, int sw, int sh, int x, int y);     /* no transparency */
void blit_scaled(const uint8_t *src, int sw, int sh, int x, int y, int dw, int dh, int flip);

/* palette */
void pal_set(int i, int r, int g, int b);
void pal_ramp(int i0, int n, int r0, int g0, int b0, int r1, int g1, int b1);
void pal_apply(void);
int gfx_bmp(const char *fn);
void logo_draw(int cx, int y);
int text_w(const char *s, int scale);
void pal_fade(int level);   /* 0..256 brightness for the whole screen palette (upload only) */

/* text: UTF-8 strings, upper case glyphs of the original 8x8 font */
#define FONT_N 128
int  glyph_code(const char **s);                     /* decodes one UTF-8 char -> font index */
int  text_len(const char *s);                        /* characters */
void text(int x, int y, const char *s, int c, int scale);          /* transparent background */
void text_bg(int x, int y, const char *s, int c, int bg, int scale);
void text_sh(int x, int y, const char *s, int c, int sh, int scale);  /* with shadow */
void text_c(int y, const char *s, int c, int scale);                  /* centred on 640 */
void text_ctr(int cx, int y, const char *s, int c, int scale);
int  text_wrap(int x, int y, int w_chars, const char *s, int c, int scale, int lh);
#endif
