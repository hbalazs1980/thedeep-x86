/* THE DEEP x86 - fixed point helpers (port of math.asm) */
#include <stdlib.h>
#include "core.h"

u16 rnd_state = 0x5A3C;
u8 rnd(void)
{
    /* 16-bit xorshift (the EP used its own shift/xor generator) */
    u16 x = rnd_state;
    x ^= x << 7; x ^= x >> 9; x ^= x << 8;
    rnd_state = x ? x : 0x5A3C;
    return (u8)(rnd_state ^ (rnd_state >> 8));
}
u16 rnd16(void) { u16 a = rnd(); return (a << 8) | rnd(); }

s16 abs16(s16 v) { return v < 0 ? -v : v; }

/* difference of two unsigned map coordinates, clamped to +-32767 */
s16 dsub(u16 a, u16 b)
{
    int32_t d = (int32_t)a - (int32_t)b;
    if (d > 32767) return 32767;
    if (d < -32767) return -32767;
    return (s16)d;
}

u16 approx_dist(s16 dx, s16 dy)
{
    u16 a = (u16)abs16(dx), b = (u16)abs16(dy), mx, mn;
    if (a >= b) { mx = a; mn = b; } else { mx = b; mn = a; }
    mn >>= 2;
    mx += mn;
    mn >>= 1;
    return mx + mn;
}

static const u16 *atan_tab(void) { return (const u16 *)L_tbl_atan; }

/* div_frac: min*256/max clamped 255 (max > 0, min <= max) */
static u8 div_frac(u16 mn, u16 mx)
{
    uint32_t v = ((uint32_t)mn << 8) / mx;
    return v > 255 ? 255 : (u8)v;
}

u16 atan2_16(s16 dx, s16 dy)
{
    u16 ax = (u16)abs16(dx), ay = (u16)abs16(dy), th;
    if (!ax && !ay) return 0;
    if (ax < ay) th = atan_tab()[div_frac(ax, ay)];
    else th = 16384 - atan_tab()[div_frac(ay, ax)];
    if (dy >= 0) {          /* south half */
        if (dx < 0) return 32768 + th;
        return 32768 - th;
    }
    if (dx < 0) return (u16)(-(s16)th);
    return th;
}

s8 sin_a(u8 a) { return (s8)L_tbl_sin[a]; }

u16 mulfrac(u16 v, u8 a) { return (u16)(((uint32_t)v * a) >> 8); }

s16 mulsin(u16 mag, s8 a)
{
    uint32_t p;
    if (a < 0) { p = ((uint32_t)mag * (u8)(-a)) >> 7; return (s16)(-(int32_t)(p & 0xFFFF)); }
    p = ((uint32_t)mag * (u8)a) >> 7;
    return (s16)(p & 0xFFFF);
}
s16 smul(s16 v, s8 a)
{
    if (v < 0) return -mulsin((u16)(-v), a);
    return mulsin((u16)v, a);
}

/* object with 24-bit x at +2..+4 and y at +5..+7 (8.8 metres); dist = 8.8 m */
void move_obj(u8 *o, u8 head, u16 dist)
{
    int32_t x = o[2] | (o[3] << 8) | (o[4] << 16);
    int32_t y = o[5] | (o[6] << 8) | (o[7] << 16);
    x += mulsin(dist, sin_a(head));
    y += mulsin(dist, (s8)(-cos_a(head)));
    o[2] = x; o[3] = x >> 8; o[4] = x >> 16;
    o[5] = y; o[6] = y >> 8; o[7] = y >> 16;
}

u16 deg_from_byte(u8 a) { return (u16)(((uint32_t)a * 360) >> 8); }
u16 deg_from_16(u16 a) { return (u16)(((uint32_t)a * 360 + 32768) >> 16) % 360; }
void rnd_seed(u32 s) { rnd_state = (u16)(s ^ (s >> 16)) | 1; }
