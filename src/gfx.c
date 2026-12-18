#include <stdio.h>
/* THE DEEP x86 - 640x480x256 software frame buffer, primitives, font */
#include <string.h>
#include <stdlib.h>
#include "gfx.h"
#include "gen/font.h"

uint8_t fb[SCR_W * SCR_H];
uint8_t dirty[SCR_H];
uint8_t palette[768];
int clip_x0 = 0, clip_y0 = 0, clip_x1 = SCR_W, clip_y1 = SCR_H;

void gfx_clip(int x0, int y0, int x1, int y1)
{
    clip_x0 = x0 < 0 ? 0 : x0; clip_y0 = y0 < 0 ? 0 : y0;
    clip_x1 = x1 > SCR_W ? SCR_W : x1; clip_y1 = y1 > SCR_H ? SCR_H : y1;
}
void gfx_noclip(void) { clip_x0 = clip_y0 = 0; clip_x1 = SCR_W; clip_y1 = SCR_H; }
void gfx_dirty(int y0, int y1)
{
    if (y0 < 0) y0 = 0;
    if (y1 > SCR_H) y1 = SCR_H;
    if (y1 > y0) memset(dirty + y0, 1, y1 - y0);
}
void gfx_all_dirty(void) { memset(dirty, 1, SCR_H); }
void gfx_present(void) { plat_present(fb, dirty); memset(dirty, 0, SCR_H); }

void hline(int x0, int x1, int y, int c)
{
    if (x0 > x1) { int t = x0; x0 = x1; x1 = t; }
    if (y < clip_y0 || y >= clip_y1) return;
    if (x0 < clip_x0) x0 = clip_x0;
    if (x1 >= clip_x1) x1 = clip_x1 - 1;
    if (x1 < x0) return;
    memset(fb + y * SCR_W + x0, c, x1 - x0 + 1);
    dirty[y] = 1;
}
void vline(int x, int y0, int y1, int c)
{
    int y;
    if (y0 > y1) { int t = y0; y0 = y1; y1 = t; }
    if (x < clip_x0 || x >= clip_x1) return;
    if (y0 < clip_y0) y0 = clip_y0;
    if (y1 >= clip_y1) y1 = clip_y1 - 1;
    for (y = y0; y <= y1; y++) { fb[y * SCR_W + x] = c; dirty[y] = 1; }
}
void rectfill(int x, int y, int w, int h, int c)
{
    int i;
    for (i = 0; i < h; i++) hline(x, x + w - 1, y + i, c);
}
void rect(int x, int y, int w, int h, int c)
{
    hline(x, x + w - 1, y, c); hline(x, x + w - 1, y + h - 1, c);
    vline(x, y, y + h - 1, c); vline(x + w - 1, y, y + h - 1, c);
}
void line(int x0, int y0, int x1, int y1, int c)
{
    int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
    int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        pset(x0, y0, c);
        if (x0 == x1 && y0 == y1) break;
        {
            int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
        }
    }
}
void circle(int cx, int cy, int r, int c)
{
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        pset(cx + x, cy + y, c); pset(cx - x, cy + y, c); pset(cx + x, cy - y, c); pset(cx - x, cy - y, c);
        pset(cx + y, cy + x, c); pset(cx - y, cy + x, c); pset(cx + y, cy - x, c); pset(cx - y, cy - x, c);
        y++;
        if (err < 0) err += 2 * y + 1; else { x--; err += 2 * (y - x) + 1; }
    }
}
void disc(int cx, int cy, int r, int c)
{
    int y;
    for (y = -r; y <= r; y++) {
        int w = 0;
        while ((w + 1) * (w + 1) + y * y <= r * r + r) w++;
        hline(cx - w, cx + w, cy + y, c);
    }
}
void ring(int cx, int cy, int r0, int r1, int c)
{
    int y;
    for (y = -r1; y <= r1; y++) {
        int wo = 0, wi = -1;
        while ((wo + 1) * (wo + 1) + y * y <= r1 * r1 + r1) wo++;
        if (abs(y) <= r0) { wi = 0; while ((wi + 1) * (wi + 1) + y * y <= r0 * r0 - r0) wi++; }
        if (wi < 0) hline(cx - wo, cx + wo, cy + y, c);
        else { hline(cx - wo, cx - wi - 1, cy + y, c); hline(cx + wi + 1, cx + wo, cy + y, c); }
    }
}
void tri(int x0, int y0, int x1, int y1, int x2, int y2, int c)
{
    int t, y;
    if (y0 > y1) { t = y0; y0 = y1; y1 = t; t = x0; x0 = x1; x1 = t; }
    if (y0 > y2) { t = y0; y0 = y2; y2 = t; t = x0; x0 = x2; x2 = t; }
    if (y1 > y2) { t = y1; y1 = y2; y2 = t; t = x1; x1 = x2; x2 = t; }
    if (y2 == y0) { int a = x0, b = x0; if (x1 < a) a = x1; if (x2 < a) a = x2; if (x1 > b) b = x1; if (x2 > b) b = x2; hline(a, b, y0, c); return; }
    for (y = y0; y <= y2; y++) {
        int xa = x0 + (x2 - x0) * (y - y0) / (y2 - y0), xb;
        if (y < y1) xb = x0 + (x1 - x0) * (y - y0) / (y1 - y0 ? y1 - y0 : 1);
        else xb = y2 == y1 ? x1 : x1 + (x2 - x1) * (y - y1) / (y2 - y1);
        hline(xa, xb, y, c);
    }
}
void cls(int c) { memset(fb, c, sizeof fb); gfx_all_dirty(); }

void blit(const uint8_t *src, int sw, int sh, int x, int y)
{
    int i, j;
    for (j = 0; j < sh; j++) {
        int yy = y + j;
        if (yy < clip_y0 || yy >= clip_y1) continue;
        for (i = 0; i < sw; i++) {
            int xx = x + i, c = src[j * sw + i];
            if (c && xx >= clip_x0 && xx < clip_x1) fb[yy * SCR_W + xx] = c;
        }
        dirty[yy] = 1;
    }
}
void blit_raw(const uint8_t *src, int sw, int sh, int x, int y)
{
    int j;
    for (j = 0; j < sh; j++) {
        int yy = y + j, x0 = x, x1 = x + sw, o = 0;
        if (yy < clip_y0 || yy >= clip_y1) continue;
        if (x0 < clip_x0) { o = clip_x0 - x0; x0 = clip_x0; }
        if (x1 > clip_x1) x1 = clip_x1;
        if (x1 > x0) memcpy(fb + yy * SCR_W + x0, src + j * sw + o, x1 - x0);
        dirty[yy] = 1;
    }
}
void blit_scaled(const uint8_t *src, int sw, int sh, int x, int y, int dw, int dh, int flip)
{
    int i, j;
    if (dw <= 0 || dh <= 0) return;
    for (j = 0; j < dh; j++) {
        int yy = y + j, sy;
        const uint8_t *row;
        int xs = x < clip_x0 ? clip_x0 - x : 0, xe = x + dw > clip_x1 ? clip_x1 - x : dw;
        if (yy < clip_y0 || yy >= clip_y1) continue;
        sy = j * sh / dh;
        row = src + sy * sw;
        for (i = xs; i < xe; i++) {
            int sx = i * sw / dw, c;
            if (flip) sx = sw - 1 - sx;
            c = row[sx];
            if (c) fb[yy * SCR_W + x + i] = c;
        }
        dirty[yy] = 1;
    }
}

/* ---------------- palette ---------------- */
void pal_set(int i, int r, int g, int b) { palette[i * 3] = r; palette[i * 3 + 1] = g; palette[i * 3 + 2] = b; }
void pal_ramp(int i0, int n, int r0, int g0, int b0, int r1, int g1, int b1)
{
    int i;
    for (i = 0; i < n; i++) {
        int d = n > 1 ? n - 1 : 1;
        pal_set(i0 + i, r0 + (r1 - r0) * i / d, g0 + (g1 - g0) * i / d, b0 + (b1 - b0) * i / d);
    }
}
void pal_apply(void) { plat_setpal(palette, 0, 256); }
void pal_fade(int level)
{
    uint8_t p[768];
    int i;
    for (i = 0; i < 768; i++) p[i] = palette[i] * level >> 8;
    plat_setpal(p, 0, 256);
}

/* ---------------- text ---------------- */
int glyph_code(const char **sp)
{
    const unsigned char *s = (const unsigned char *)*sp;
    unsigned u;
    int i;
    if (s[0] < 0x80) {   /* EP font codes: 32..109 direct (91..109 = accents/symbols) */
        u = s[0]; *sp += 1;
        if (u >= 32 && u < 110) return u - 32;
        if (u >= 'a' && u <= 'z') return u - 64;
        return '?' - 32;
    }
    else if ((s[0] & 0xE0) == 0xC0) { u = ((s[0] & 31) << 6) | (s[1] & 63); *sp += 2; }
    else if ((s[0] & 0xF0) == 0xE0) { u = ((s[0] & 15) << 12) | ((s[1] & 63) << 6) | (s[2] & 63); *sp += 3; }
    else { *sp += 1; return 0; }
    if (u >= 'a' && u <= 'z') u -= 32;
    if (u >= 32 && u < 91) return u - 32;
    for (i = 0; font_uni[i]; i++) if (font_uni[i] == u) return 59 + i;
    switch (u) {      /* lower-case accents and a few stand-ins */
    case 0xE1: u = 0xC1; break; case 0xE9: u = 0xC9; break; case 0xED: u = 0xCD; break;
    case 0xF3: u = 0xD3; break; case 0xF6: u = 0xD6; break; case 0x151: u = 0x150; break;
    case 0xFA: u = 0xDA; break; case 0xFC: u = 0xDC; break; case 0x171: u = 0x170; break;
    case '[': return '(' - 32; case ']': return ')' - 32; case '\'': return '\'' - 32;
    default: return '?' - 32;
    }
    for (i = 0; font_uni[i]; i++) if (font_uni[i] == u) return 59 + i;
    return '?' - 32;
}
int text_len(const char *s) { int n = 0; while (*s) { glyph_code(&s); n++; } return n; }

#include "gen/font16.h"
static void draw_glyph16(int x, int y, int g, int c, int bg, int k)
{
    int r, b, yy;
    x -= (16 - font16_adv[g]) / 2 * k;   /* glyphs sit centred in their 16 px cell */
    if (bg >= 0) rectfill(x + (16 - font16_adv[g]) / 2 * k, y, font16_adv[g] * k, 16 * k, bg);
    if (k == 1 && x >= clip_x0 && x + 16 <= clip_x1 && y >= clip_y0 && y + 16 <= clip_y1) {
        uint8_t *p = fb + y * SCR_W + x;  /* fully inside: direct */
        for (r = 0; r < 16; r++, p += SCR_W) {
            unsigned v = font16[g][r];
            if (!v) continue;
            for (b = 0; b < 16; b++) if (v & (0x8000 >> b)) p[b] = c;
            dirty[y + r] = 1;
        }
        return;
    }
    for (r = 0; r < 16; r++) {          /* runs of set bits */
        unsigned v = font16[g][r];
        b = 0;
        while (v && b < 16) {
            int e;
            if (!(v & (0x8000 >> b))) { b++; continue; }
            for (e = b; e < 16 && (v & (0x8000 >> e)); e++) ;
            for (yy = 0; yy < k; yy++) hline(x + b * k, x + e * k - 1, y + r * k + yy, c);
            b = e;
        }
    }
}
void logo_draw(int cx, int y)
{
    int i, j, x0 = cx - LOGO_W / 2;
    for (j = 0; j < LOGO_H; j++) {
        if (y + j < clip_y0 || y + j >= clip_y1) continue;
        for (i = 0; i < LOGO_W; i++) {
            int c = logo_px[j * LOGO_W + i];
            if (c && x0 + i >= clip_x0 && x0 + i < clip_x1) fb[(y + j) * SCR_W + x0 + i] = c;
        }
        dirty[y + j] = 1;
    }
}
static void draw_glyph(int x, int y, int g, int c, int bg, int scale)
{
    if (scale == 2 || scale == 4) { draw_glyph16(x, y, g, c, bg, scale / 2); return; }
    {
    int r, b;
    const uint8_t *gl = font8[g];
    for (r = 0; r < 8; r++) {
        for (b = 0; b < 8; b++) {
            int on = gl[r] & (0x80 >> b);
            if (on || bg >= 0) {
                int col = on ? c : bg;
                if (scale == 1) pset(x + b, y + r, col);
                else {
                    int yy;
                    for (yy = 0; yy < scale; yy++) hline(x + b * scale, x + b * scale + scale - 1, y + r * scale + yy, col);
                }
            }
        }
    }
}
}

static void text_any(int x, int y, const char *s, int c, int bg, int scale)
{
    while (*s) {
        int g;
        if (*s == '\n') { s++; continue; }
        g = glyph_code(&s);
        draw_glyph(x, y, g, c, bg, scale);
        x += (scale == 2 || scale == 4) ? font16_adv[g] * scale / 2 : 8 * scale;
    }
}
void text(int x, int y, const char *s, int c, int scale) { text_any(x, y, s, c, -1, scale); }
void text_bg(int x, int y, const char *s, int c, int bg, int scale) { text_any(x, y, s, c, bg, scale); }
void text_sh(int x, int y, const char *s, int c, int sh, int scale)
{
    text_any(x + scale, y + scale, s, sh, -1, scale);
    text_any(x, y, s, c, -1, scale);
}
int text_w(const char *s, int scale)
{
    int w = 0;
    while (*s) {
        int g;
        if (*s == '\n') { s++; continue; }
        g = glyph_code(&s);
        w += (scale == 2 || scale == 4) ? font16_adv[g] * scale / 2 : 8 * scale;
    }
    return w;
}
void text_c(int y, const char *s, int c, int scale) { text(320 - text_w(s, scale) / 2, y, s, c, scale); }
void text_ctr(int cx, int y, const char *s, int c, int scale) { text(cx - text_w(s, scale) / 2, y, s, c, scale); }

int text_wrap(int x, int y, int w, const char *s, int c, int scale, int lh)
{
    char buf[256];
    int rows = 0;
    while (*s) {
        const char *p = s, *brk = NULL, *q;
        int n = 0;
        while (*p == ' ') p++;
        s = p;
        q = p;
        while (*q && *q != '\n' && n < w) {
            if (*q == ' ') brk = q;
            glyph_code(&q); n++;
        }
        if (*q && *q != '\n' && *q != ' ' && brk) q = brk;
        if (q - s > 255) q = s + 255;
        memcpy(buf, s, q - s); buf[q - s] = 0;
        text(x, y + rows * lh, buf, c, scale);
        rows++;
        s = q;
        if (*s == '\n') s++;
    }
    return rows;
}

/* write the screen as an 8-bit BMP (F12 in the game, test runs) */
int gfx_bmp(const char *fn)
{
    FILE *f = fopen(fn, "wb");
    int y, i;
    unsigned char h[54] = {'B', 'M'};
    unsigned sz = 54 + 1024 + SCR_W * SCR_H;
    if (!f) return 0;
    h[2] = sz; h[3] = sz >> 8; h[4] = sz >> 16; h[10] = (54 + 1024) & 255; h[11] = (54 + 1024) >> 8;
    h[14] = 40; h[18] = SCR_W & 255; h[19] = SCR_W >> 8; h[22] = SCR_H & 255; h[23] = SCR_H >> 8; h[26] = 1; h[28] = 8;
    fwrite(h, 1, 54, f);
    for (i = 0; i < 256; i++) { unsigned char q[4] = {palette[i * 3 + 2], palette[i * 3 + 1], palette[i * 3], 0}; fwrite(q, 1, 4, f); }
    for (y = SCR_H - 1; y >= 0; y--) fwrite(fb + y * SCR_W, 1, SCR_W, f);
    fclose(f);
    return 1;
}
