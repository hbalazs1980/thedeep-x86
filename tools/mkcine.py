#!/usr/bin/env python3
"""The animated history scenes (EP design 2026-12-23, Balázs: "animációs átvezetés
történelmi történéssel"): before career missions 1, 6, 11, 16, 21, 26, 31 and after 35.
Each scene is a painted 640 x 352 background, moving sprites and a timeline of events,
with 2-3 short texts below.  Texts, dates and the order of events follow the EP scenes
(tools/ep/cinescn.py in the EP repository); the PC draws them at full resolution.

Everything is drawn here in RGB (2x supersampled, numpy + PIL) and quantized per scene
to 222 colours (palette 34..255; 32/33 = the water glints, swapped by the engine;
0..31 stay for the text).  Output: data/THEDEEP.CIN, docs/cine/<n>.png previews.

THEDEEP.CIN: "TDCIN1", u16 n, u32 offset[n]; a scene:
  u8 tune, u8 nframes(lo), u8 nframes(hi), u8 ntext, rgb[224] (8 bit, index 32..255),
  u32 bg_len, bg RLE (count, colour) 640 x 352, or raw bytes when bg_len == 640 * 352,
  frames: u16 w, h, then per row u16 nruns, runs (u16 skip, u16 n, n bytes),
  u16 nev, events of 16 bytes (u16 tick 1/50 s, u8 type, 13 bytes args),
  texts: per text, per language: title \\0 line1 \\0 line2 \\0 (UTF-8)."""
import os, struct, math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 640, 352
SS = 2                                   # supersampling
TPS = 50                                 # timeline ticks a second
GLA, GLB = 32, 33                        # glint palette entries
PBASE, NCOL = 34, 222
FX = dict(PING=0, TORP=1, BOOM=2, KLAXON=3, BEEP=4, DCHG=5, CREAK=6, SPLASH=7, FAR=8, BELL=9, GUN=10, MG=11, PLANE=12, BOMB=13)

# tunes: index into the scene tunes (tools/cinetunes.py, ZTUNES), 255 = the finale march


# ---------------------------------------------------------------- drawing helpers
class Canvas:
    """RGB(A) drawing at SS x the final size; .img() gives the reduced picture"""
    def __init__(s, w, h, bg=(0, 0, 0, 0), mode='RGBA'):
        s.w, s.h = w, h
        s.im = Image.new(mode, (w * SS, h * SS), bg)
        s.d = ImageDraw.Draw(s.im)
    def P(s, pts): return [(x * SS, y * SS) for x, y in pts]
    def poly(s, pts, c): s.d.polygon(s.P(pts), fill=c)
    def rect(s, x0, y0, x1, y1, c): s.d.rectangle([x0 * SS, y0 * SS, x1 * SS - 1, y1 * SS - 1], fill=c)
    def ell(s, x0, y0, x1, y1, c): s.d.ellipse([x0 * SS, y0 * SS, x1 * SS, y1 * SS], fill=c)
    def line(s, pts, c, w=1.0): s.d.line(s.P(pts), fill=c, width=max(1, int(round(w * SS))))
    def img(s): return s.im.resize((s.w, s.h), Image.LANCZOS)

def vgrad(h, w, stops):
    """h x w x 3 float array, vertical gradient through (pos 0..1, rgb) stops"""
    ys = np.linspace(0, 1, h)
    out = np.zeros((h, 3))
    for k in range(3):
        out[:, k] = np.interp(ys, [p for p, _ in stops], [c[k] for _, c in stops])
    return np.repeat(out[:, None, :], w, axis=1)

def to_img(a): return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGB')

def glow(img, cx, cy, r, col, strength):
    """add a soft round glow (moon halo, fire light) to an RGB float array"""
    h, w, _ = img.shape
    yy, xx = np.mgrid[0:h, 0:w]
    d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2) / r
    f = np.exp(-d * d) * strength
    for k in range(3): img[:, :, k] += f * col[k]

def soft_layer(base, draw_fn, blur, alpha=1.0):
    """draw shapes on a black RGBA layer, blur it, composite over the RGB float array"""
    lay = Image.new('RGBA', (base.shape[1], base.shape[0]), (0, 0, 0, 0))
    draw_fn(ImageDraw.Draw(lay))
    if blur: lay = lay.filter(ImageFilter.GaussianBlur(blur))
    a = np.asarray(lay).astype(float)
    al = a[:, :, 3:4] / 255 * alpha
    base[:] = base * (1 - al) + a[:, :, :3] * al

def noise(h, w, amp, seed):
    return np.random.default_rng(seed).normal(0, amp, (h, w, 1))


# ---------------------------------------------------------------- shared pictures
def moon(img, cx, cy, r):
    glow(img, cx, cy, r * 5, (60, 70, 90), 0.9)
    glow(img, cx, cy, r * 2.2, (90, 95, 90), 0.8)
    h, w, _ = img.shape
    yy, xx = np.mgrid[0:h, 0:w]
    d = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
    m = np.clip(r + 0.5 - d, 0, 1)[:, :, None]
    rng = np.random.default_rng(5)
    disc = np.zeros_like(img) + np.array([250, 246, 222])
    for _ in range(9):                                  # maria
        mx, my, mr = cx + rng.uniform(-.55, .55) * r, cy + rng.uniform(-.55, .55) * r, rng.uniform(.15, .35) * r
        dm = np.sqrt((xx - mx) ** 2 + (yy - my) ** 2)
        disc -= (np.clip(mr - dm, 0, 2) / 2)[:, :, None] * np.array([34, 34, 26])
    disc -= (np.clip((d / r) - .7, 0, 1) * 40)[:, :, None]          # limb darkening
    img[:] = img * (1 - m) + disc * m

def stars(img, n, ymax, seed):
    rng = np.random.default_rng(seed)
    for _ in range(n):
        x, y = rng.integers(0, img.shape[1]), rng.integers(0, ymax)
        b = rng.uniform(.4, 1)
        img[y, x] = np.maximum(img[y, x], np.array([235, 235, 255]) * b)
        if b > .9 and 0 < x < img.shape[1] - 1 and 0 < y:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                img[y + dy, x + dx] = np.maximum(img[y + dy, x + dx], np.array([150, 150, 190]) * b)

def clouds(img, specs, lit, dark, seed):
    """moonlit cloud banks: specs (x, y, w, h)"""
    rng = random.Random(seed)
    def body(d):
        for x, y, w, h in specs:
            for _ in range(int(w / 9)):
                px, py = x + rng.uniform(0, w), y + rng.uniform(-h * .3, h * .3)
                r = rng.uniform(.25, .55) * h
                d.ellipse([px - r * 2.2, py - r, px + r * 2.2, py + r * .8], fill=dark + (210,))
    def rim(d):
        for x, y, w, h in specs:
            for _ in range(int(w / 14)):
                px, py = x + rng.uniform(.1, .9) * w, y - h * .25 + rng.uniform(-2, 2)
                r = rng.uniform(.15, .3) * h
                d.ellipse([px - r * 2.5, py - r * .6, px + r * 2.5, py + r * .5], fill=lit + (160,))
    soft_layer(img, body, 3)
    soft_layer(img, rim, 2)

def water_glints(glint, rng, cx, y0, y1, width0, width1, dens):
    """glint mask (0 none, 1 A, 2 B): a glitter path under a light"""
    for y in range(y0, y1, 2):
        t = (y - y0) / max(1, y1 - y0)
        wdt = width0 + (width1 - width0) * t
        for _ in range(int(dens * (1 + 2 * t))):
            x = int(cx + rng.gauss(0, wdt * .45))
            L = int(3 + rng.random() * (4 + 10 * t))
            if 0 <= x < W - L: glint[y, x:x + L] = 1 + (rng.random() < .5)

def ripples(img, y0, y1, cols, rng, n):
    for _ in range(n):
        y = rng.randrange(y0, y1)
        t = (y - y0) / (y1 - y0)
        x = rng.randrange(0, W); L = int(8 + 40 * t * rng.random())
        c = np.array(rng.choice(cols))
        img[y, x:x + L] = img[y, x:x + L] * .5 + c * .5


def warship(cv, x, y, L, body, rim, kind='bb', face=1):
    """a warship silhouette on the waterline y, length L px, bow to the right if face 1;
    rim: the moonlit edge colour along the top"""
    k = L / 200.0
    def q(pts): return [(x + (a if face > 0 else 200 - a) * k, y - b * k) for a, b in pts]
    def P(pts, c=body): cv.poly(q(pts), c)
    def R(a0, b0, a1, b1, c=body): P([(a0, b0), (a1, b0), (a1, b1), (a0, b1)], c)
    P([(4, 0), (1, 9), (2, 12), (60, 11), (124, 12), (176, 14), (200, 19), (194, 6), (190, 0)])     # hull
    P([(2, 11.5), (60, 10.5), (124, 11.5), (176, 13.5), (200, 18.5), (199, 19.5), (176, 15), (124, 13), (60, 12), (2, 13)], rim)
    if kind == 'bb':
        R(64, 11, 136, 22)
        P([(110, 22), (111, 46), (114, 52), (122, 52), (125, 46), (126, 22)])               # tower
        R(108, 42, 128, 45); R(113, 52, 123, 56); R(115, 56, 121, 60)                       # rangefinders
        R(117.5, 60, 119, 80)                                                               # mast
        P([(112, 72), (124, 72), (124, 73), (112, 73)])
        for fx in (82, 96):                                                                  # funnels with caps
            P([(fx - 6, 22), (fx - 5, 40), (fx + 5, 40), (fx + 6, 22)]); R(fx - 6, 40, fx + 6, 42.5, rim)
        R(70, 22, 72, 58); P([(64, 50), (78, 50), (78, 51), (64, 51)])                      # main mast
        for a, b, d, up in ((142, 13, 1, 6), (160, 14, 1, 0), (52, 12, -1, 6), (34, 12, -1, 0)):   # turrets
            P([(a - 9, b + up), (a - 8, b + 8 + up), (a + 8, b + 8 + up), (a + 9, b + up)])
            if up: R(a - 6, b, a + 6, b + up)
            for g in (0, 2.2, 4.4):
                P([(a + 6 * d, b + 4 + up + g * .5), (a + 28 * d, b + 6 + up + g * .5), (a + 28 * d, b + 5 + up + g * .5), (a + 6 * d, b + 3 + up + g * .5)])
            P([(a - 8, b + 8 + up), (a + 8, b + 8 + up), (a + 7, b + 9 + up), (a - 7, b + 9 + up)], rim)
        for a in range(74, 132, 6): R(a, 22, a + 3, 25, rim)                                 # secondary guns, rails
    elif kind == 'ca':
        R(70, 11, 132, 20)
        P([(114, 20), (115, 36), (128, 36), (131, 20)]); R(118, 36, 126, 40); R(121, 40, 122.5, 64)
        P([(92, 20), (89, 39), (100, 39), (104, 20)]); R(89, 39, 100, 41, rim)
        P([(76, 20), (73, 36), (83, 36), (86, 20)]); R(73, 36, 83, 38, rim)
        R(64, 11, 66, 52)
        for a, b, d in ((152, 14, 1), (142, 19, 1), (48, 12, -1), (34, 12, -1)):
            P([(a - 7, b), (a - 6, b + 7), (a + 6, b + 7), (a + 7, b)])
            P([(a + 5 * d, b + 5.5), (a + 22 * d, b + 7.5), (a + 22 * d, b + 6.3), (a + 5 * d, b + 3.6)])
    elif kind == 'dd':
        R(98, 11, 142, 20); P([(124, 20), (124, 32), (138, 32), (141, 20)]); R(128, 32, 135, 35)
        P([(98, 12), (93, 31), (106, 31), (113, 12)]); R(93, 31, 106, 33, rim)
        for a, b, d in ((160, 15, 1), (148, 20, 1), (36, 12, -1)):
            P([(a - 7, b), (a - 6, b + 8), (a + 6, b + 8), (a + 7, b)])
            P([(a + 5 * d, b + 6), (a + 22 * d, b + 8.5), (a + 22 * d, b + 7), (a + 5 * d, b + 4)])
        R(119.5, 33, 121, 58); R(60, 11, 84, 15); R(66, 15, 76, 19)
    elif kind == 'tan':                                                                       # tanker: bridge amidships, engines aft
        R(16, 11, 52, 22); R(20, 22, 46, 28)
        P([(26, 28), (27, 44), (38, 44), (39, 28)]); R(26, 44, 39, 46, rim)
        R(96, 11, 118, 24); R(99, 24, 115, 30); R(105, 30, 106.5, 52)
        R(52, 13, 96, 14.2, rim); R(118, 13, 186, 14.2, rim)                                  # catwalks
        for a in range(60, 96, 9): R(a, 11, a + 1, 13)
        for a in range(124, 184, 9): R(a, 11, a + 1, 13)
        R(176, 11, 178, 40)
    else:                                                                                     # merchant
        R(30, 11, 46, 18); R(150, 11, 166, 17)
        P([(98, 11), (100, 30), (124, 30), (126, 11)]); R(104, 30, 120, 34)
        P([(84, 30), (86, 46), (96, 46), (98, 30)]); R(85, 46, 97, 48, rim)
        R(60, 11, 61.5, 50); R(140, 11, 141.5, 50); R(52, 34, 70, 35); R(132, 34, 150, 35)


def swordfish(s, prop, torp=True, body=(78, 76, 84), light=(140, 146, 170), dark=(18, 18, 24), face=1):
    """the Fairey Swordfish biplane, side view, nose to the right; s = scale (1: 104 px long)"""
    w, h = int(108 * s) + 4, int(56 * s) + 4
    cv = Canvas(w, h)
    def q(pts): return [(2 + (x if face > 0 else 104 - x) * s, 2 + y * s) for x, y in pts]
    P = lambda pts, c: cv.poly(q(pts), c)
    L = lambda pts, c, wd: cv.line(q(pts), c, wd * s)
    P([(50, 2), (86, 0), (88, 4), (52, 6)], light); P([(52, 5), (88, 3.5), (88, 5), (52, 6.5)], dark)     # upper wing
    P([(4, 8), (14, 7), (21, 21), (6, 23)], body); L([(6, 9), (18, 20)], light, 1)                          # fin, rudder line
    P([(0, 22), (24, 20.5), (24, 24.5), (0, 25.5)], dark)                                                  # tailplane
    P([(6, 22), (30, 19), (66, 16), (84, 17), (90, 22), (86, 30), (62, 31), (26, 27), (6, 25.5)], body)    # fuselage
    L([(8, 22), (30, 19.5), (66, 16.5), (84, 17.5)], light, 1.2)                                          # moonlit top edge
    for x in (44, 52): L([(x, 20), (x, 28)], dark, .6)                                                     # panel lines
    for x, c in ((38, 12), (49, 11)):                                                                      # crew heads
        (ax, ay), (bx, by) = q([(x - 3, c)])[0], q([(x + 3, c + 7)])[0]
        cv.ell(min(ax, bx), ay, max(ax, bx), by, dark)
    P([(46, 32), (82, 30), (84, 34), (48, 36)], light); P([(48, 34.5), (84, 32.5), (84, 34), (48, 36)], dark)  # lower wing
    for x in (58, 78): L([(x, 5), (x - 3, 32)], dark, 1.6)                                                 # struts
    L([(58, 5), (75, 32)], dark, .5); L([(78, 5), (61, 32)], dark, .5)                                    # wires
    P([(82, 16.5), (93, 17.5), (93, 30), (82, 31)], dark); P([(84, 17.5), (92, 18.5), (92, 21), (84, 20)], light)  # engine
    L([(68, 31), (66, 44)], dark, 1.6); L([(76, 31), (72, 44)], dark, 1.2)                                # undercarriage
    for wx in (68,):
        a, b = q([(wx - 6, 41)])[0], q([(wx + 4, 50)])[0]
        cv.ell(min(a[0], b[0]), a[1], max(a[0], b[0]), b[1], dark)
    if torp:
        L([(34, 38), (76, 36)], (150, 152, 158), 4.2); L([(34, 37), (76, 35)], (200, 202, 206), 1.2)
        P([(32, 35), (36, 35), (36, 41), (32, 41)], (110, 110, 116))
    if prop == 0: L([(95, 8), (95, 40)], (170, 170, 180), 1.8)
    elif prop == 1: L([(95, 18), (95, 30)], (170, 170, 180), 2.4)
    else:
        (ax, ay), (bx, by) = q([(93, 12)])[0], q([(97, 36)])[0]
        cv.ell(min(ax, bx), ay, max(ax, bx), by, (90, 92, 104, 120))
    return cv.img()

def fbm(h, w, seed, oct=4, base=6):
    """fractal value noise 0..1 (h x w)"""
    rng = np.random.default_rng(seed)
    out = np.zeros((h, w)); amp = 1.0; tot = 0
    for o in range(oct):
        gh, gw = base * 2 ** o + 2, base * 2 ** o + 2
        g = rng.random((gh, gw))
        im = Image.fromarray((g * 255).astype(np.uint8), 'L').resize((w, h), Image.BICUBIC)
        out += np.asarray(im) / 255 * amp; tot += amp; amp *= .5
    return out / tot

BAYER = np.array([[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]]) / 16.0

def smoke_render(w, h, blobs, seed, noff=0, thin=0.0, hot=0.0, dark=(30, 28, 32), lit=(150, 144, 146), glow=(255, 150, 50), light=(-.55, -.75)):
    """billowing smoke: every blob (x, y, r) is a lit sphere-like puff with a ragged edge,
    painted back to front (top first) so the puffs overlap like a real cloud; fractal noise
    gives the texture; thin 0..1 eats holes into it (dithered); hot 0..1 lights the lower
    puffs from inside.  Returns RGBA."""
    yy, xx = np.mgrid[0:h, 0:w].astype(float)
    n = fbm(h, w, seed, 4, 5); n2 = fbm(h, w, seed + 7, 3, 10)
    if noff: n = np.roll(n, noff, axis=0); n2 = np.roll(n2, noff, axis=0)
    L = np.array([light[0], light[1], .62]); L /= np.linalg.norm(L)
    col = np.zeros((h, w, 3)); alpha = np.zeros((h, w), bool)
    bay = np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w]
    rs = random.Random(seed)
    allb = []
    for x, y, r in blobs:                                        # cauliflower: smaller puffs on every puff
        allb.append((x, y, r))
        for j in range(4):
            a = rs.uniform(-math.pi * .95, math.pi * .15) if j < 3 else rs.uniform(0, 2 * math.pi)
            allb.append((x + math.cos(a) * r * .72, y + math.sin(a) * r * .62 - .01, r * rs.uniform(.32, .5)))
    for x, y, r in sorted(allb, key=lambda b: b[1]):
        if r < 1: continue
        x0, x1, y0, y1 = max(0, int(x - r * 1.3)), min(w, int(x + r * 1.3) + 1), max(0, int(y - r * 1.3)), min(h, int(y + r * 1.3) + 1)
        if x0 >= x1 or y0 >= y1: continue
        X, Y = xx[y0:y1, x0:x1], yy[y0:y1, x0:x1]
        nn, nb = n[y0:y1, x0:x1], n2[y0:y1, x0:x1]
        dx, dy = (X - x) / r, (Y - y) / r
        d = np.sqrt(dx * dx + dy * dy)
        edge = .78 + .42 * nn                                    # ragged rim
        m = d < edge
        if thin > 0: m &= (nb * .9 + nn * .3 + .15 - thin * 1.15) > bay[y0:y1, x0:x1] * .25
        z = np.sqrt(np.clip(1 - (d / edge) ** 2, 0, 1))
        lam = np.clip(dx * -L[0] + dy * -L[1] + z * L[2], 0, 1) * (.55 + .45 * z)
        lam = np.clip(lam * (.7 + .6 * nb) + (nn - .5) * .25, 0, 1)
        c = np.array(dark) * (1 - lam[..., None]) + np.array(lit) * lam[..., None]
        if hot > 0:
            hg = np.clip(((Y / h) - .3) * 1.8, 0, 1) * hot * (.5 + .7 * nn) * (1 - .5 * z)
            c = c * (1 - hg[..., None]) + np.array(glow) * hg[..., None]
        col[y0:y1, x0:x1][m] = c[m]; alpha[y0:y1, x0:x1] |= m
    out = np.dstack([np.clip(col, 0, 255).astype(np.uint8), alpha.astype(np.uint8) * 255])
    return Image.fromarray(out, 'RGBA')

def boom_frames(scale=1.0, n=12, seed=4, water=False, dark=(34, 30, 32), lit=(156, 148, 146)):
    """an explosion (or a water column): flash, fireball, then a shaded smoke cloud that
    rises, spreads and breaks up"""
    rng = random.Random(seed)
    out = []
    if water: n = min(n, 6)
    W_, H_ = int(150 * scale), int(150 * scale)
    if water: W_, H_ = int(120 * scale), int(110 * scale)
    lumps = [(rng.uniform(0, 2 * math.pi), rng.random() ** .5, rng.uniform(.18, .38)) for _ in range(26)]
    for k in range(n):
        cv = Canvas(W_, H_)
        t = k / (n - 1)
        cx, by = W_ / 2, H_ - 2
        if water:                                    # a white column: shoots up, hangs, falls back as spray
            g = min(1, t * 2.4) * (1 - max(0, t - .65) * .9)
            blobs = []
            for j in range(18):
                f = j / 17
                y = by - 4 - f * (H_ - 14) * g
                blobs.append((cx + math.sin(j * 2.3) * 4 * scale * (1 + 2 * f), y, (7 + 10 * f * (1 - abs(f - .7))) * scale * (.6 + .6 * g)))
            for j in range(6):                       # the foot spreads
                blobs.append((cx + (j - 2.5) * 7 * scale, by - 3, 6 * scale))
            im = smoke_render(W_, H_, blobs, seed * 7 + 3, 0, max(0, (t - .6) * 1.8), 0, (120, 150, 186), (252, 252, 255), light=(-.4, -.9))
            out.append(im); continue
        rad = H_ * .30 * (.35 + .65 * min(1, t * 2.2))
        cy = by - rad * (1.0 + t * 1.1)
        hot = max(0, 1 - t * 1.9)
        blobs = [(cx + math.cos(a) * rad * r_ + t * 10 * scale, cy + math.sin(a) * rad * r_ * .7, q * rad * (1.05 + .3 * t)) for a, r_, q in lumps]
        if t > .2:                                           # the stem down to the fire
            for j in range(5):
                f = j / 4
                blobs.append((cx + f * 6 * scale, by - 8 * scale - f * (by - cy - rad * .4), (8 + 5 * f) * scale * (1 - t * .3)))
        sm = smoke_render(W_, H_, blobs, seed * 13 + 1, int(-t * 30 * scale), max(0, (t - .45) * 1.7), hot,
                          dark, lit, (255, 150, 50))
        layers = [(.82, (190, 60, 14)), (.62, (245, 140, 34)), (.40, (255, 222, 96)), (.20, (255, 255, 235))]
        for li, (sc, col) in enumerate(layers):
            if hot < .3 or li > hot * 4.2: continue
            c = col + (255,)
            for a, r_, q in lumps:
                x = cx + math.cos(a) * rad * sc * r_ * .9
                y = cy + rad * .25 + math.sin(a) * rad * sc * r_ * .7 + (1 - sc) * rad * .3
                qq = q * rad * (.5 + .45 * sc) * hot ** .5
                cv.ell(x - qq * 1.1, y - qq, x + qq * 1.1, y + qq, c)
        if t < .3:
            for j in range(14):
                a = -rng.random() * math.pi; r = rad * (1.1 + .6 * rng.random() + t * 2)
                x, y = cx + math.cos(a) * r, cy + math.sin(a) * r
                cv.rect(x - 1.5, y - 1, x + 1.5, y + 1, (255, 230, 120, 255))
        fr = sm.copy(); fr.alpha_composite(cv.img())
        out.append(fr)
    return out

def fire_frames(w=48, h=44, n=8, seed=9):
    """flickering flames: fractal noise rising through a tongue-shaped envelope, coloured by heat"""
    out = []
    big = np.asarray(Image.fromarray((fbm(h * 3, w * 3, seed, 4, 5) * 255).astype(np.uint8), 'L').resize((w, h * 3), Image.BILINEAR)) / 255.0
    big = np.asarray(Image.fromarray((big * 255).astype(np.uint8), 'L').resize((w * 2, h * 3), Image.BILINEAR).resize((w, h * 3), Image.BILINEAR)) / 255.0
    yy, xx = np.mgrid[0:h, 0:w].astype(float)
    u = (xx - w / 2) / (w / 2); v = 1 - yy / h               # v: 0 at the base, 1 at the top
    env = np.clip(1 - np.abs(u) ** 1.6, 0, 1) * (1 - v) ** .8
    for k in range(n):
        nz = big[h * 2 - int(k * h * .16): h * 3 - int(k * h * .16)]
        nz = (nz - nz.mean()) / (nz.std() + 1e-6)
        heat = env * (1.05 + .38 * nz) - v * .28 + .06 * nz
        a = heat > .3
        c = np.zeros((h, w, 3))
        ramp = [(.3, (130, 24, 6)), (.36, (190, 48, 10)), (.43, (230, 88, 18)), (.5, (250, 130, 30)), (.58, (254, 170, 50)), (.67, (255, 210, 90)), (.78, (255, 240, 170)), (.9, (255, 255, 235))]
        bay = np.tile(BAYER, (h // 4 + 1, w // 4 + 1))[:h, :w]
        hd = heat + (bay - .5) * .05
        for lim, col in ramp: c[hd > lim] = col
        a = hd > .3
        out.append(Image.fromarray(np.dstack([c.astype(np.uint8), a.astype(np.uint8) * 255]), 'RGBA'))
    return out

def smoke_frames(w=60, h=90, n=4, col=(40, 38, 44), seed=3, lit=None):
    """a standing smoke column (loops): puffs rise and widen, the texture drifts up with them"""
    lit = lit or tuple(min(255, int(c * 2.6 + 30)) for c in col)
    out = []
    for k in range(n):
        blobs = []
        rr = random.Random(seed)
        for j in range(22):
            f = ((j + k / n) / 22)
            r = (4 + f * 10) * rr.uniform(.8, 1.2)
            y = h - 5 - f * (h - 16)
            x = w * .40 + math.sin(f * 4 + j * 1.7) * (3 + 7 * f) + f * 12 + rr.uniform(-2, 2)
            blobs.append((x, y, r))
        out.append(smoke_render(w, h, blobs, seed, int(-k * (h - 18) / 14 / n * 1), max(0, 0), 0,
                                col, lit))
    return out

def tracer(h=60, col=(255, 220, 90)):
    cv = Canvas(8, h)
    for y in range(0, h, 15):
        cv.line([(4, y), (4, y + 8)], col + (255,), 2.2)
        cv.line([(4, y + 1), (4, y + 6)], (255, 255, 230, 255), 1)
    return cv.img()

def puff_frames(n=6, col=(60, 56, 60), hot=(255, 170, 70), lit=None, seed=11):
    """a flak burst: a flash, then a small dark shaded cloud that swells and drifts apart"""
    lit = lit or tuple(min(255, int(c * 2.2 + 20)) for c in col)
    rng = random.Random(seed)
    lumps = [(rng.uniform(0, 2 * math.pi), rng.random() ** .5) for _ in range(7)]
    out = []
    for k in range(n):
        t = k / (n - 1)
        w, h = 40, 34
        R = 5 + 9 * min(1, t * 1.6)
        blobs = [(20 + math.cos(a) * R * r * .8, 17 + math.sin(a) * R * r * .6, R * (.55 + .2 * t)) for a, r in lumps]
        im = smoke_render(w, h, blobs, seed + k, 0, max(0, (t - .5) * 1.4), max(0, 1 - t * 2.5), col, lit, hot)
        if k == 0:
            cv = Canvas(w, h); cv.ell(12, 9, 28, 25, hot + (255,)); cv.ell(16, 13, 24, 21, (255, 255, 230, 255)); im.alpha_composite(cv.img())
        out.append(im)
    return out


# ---------------------------------------------------------------- scene builder
class Scene:
    def __init__(s, tune):
        s.tune = tune
        s.frames, s.spr, s.ev, s.txt = [], {}, [], []
        s.bg = None; s.glint = None; s.gcols = ((255, 250, 210), (60, 80, 130))
    def background(s, rgb, glint=None, gcols=None):
        s.bg = rgb; s.glint = glint if glint is not None else np.zeros((H, W), np.uint8)
        if gcols: s.gcols = gcols
    def sprite(s, name, imgs):
        s.spr[name] = (len(s.frames), len(imgs))
        s.frames += [im.convert('RGBA') for im in imgs]
    # timeline (seconds, screen pixels, pixels a second)
    def at(s, t, typ, *args):
        a = list(args) + [0] * (13 - len(args))
        s.ev.append((int(round(t * TPS)), len(s.ev), typ, a))
    def act(s, t, slot, name, x, y, vx=0, vy=0, fps=0, mode=0, start=0):
        base, n = s.spr[name]
        if not fps: n = 1
        f = lambda v: int(round(v * 16)) & 0xFFFF
        dv = lambda v: int(round(v * 256 / TPS)) & 0xFFFF
        div = max(1, round(TPS / fps)) if fps else 255
        X, Y, VX, VY = f(x), f(y), dv(vx), dv(vy)
        s.at(t, 1, slot, (base + start) & 255, (base + start) >> 8, n, div, mode,
             X & 255, X >> 8, Y & 255, Y >> 8, VX & 255, VX >> 8, VY & 255)
        s.at(t, 9, slot, VY >> 8)                     # the high byte of vy (16-byte events)
    def move(s, t, slot, vx, vy):
        dv = lambda v: int(round(v * 256 / TPS)) & 0xFFFF
        VX, VY = dv(vx), dv(vy)
        s.at(t, 6, slot, VX & 255, VX >> 8, VY & 255, VY >> 8)
    def kill(s, t, slot): s.at(t, 2, slot)
    def snd(s, t, fx, pan=0): s.at(t, 3, FX[fx], pan & 255)
    def flash(s, t, rgb, dur=.15):                   # the whole picture lights up a little
        s.at(t, 5, rgb[0], rgb[1], rgb[2], int(dur * TPS))
    def cycle(s, t, period): s.at(t, 7, int(period * TPS))
    def text(s, t, title, hu, en):
        k = len(s.txt); s.txt.append((title, hu, en)); s.at(t, 4, k)
    def end(s, t): s.at(t, 0)

    def build(s):
        # one palette for the picture and every sprite
        sp = [np.asarray(f) for f in s.frames]
        samp = [s.bg.reshape(-1, 3)]
        for a in sp:
            m = a[:, :, 3] >= 128
            if m.any(): samp.append(np.repeat(a[m][:, :3], 3, axis=0))     # sprites weigh more
        samp = np.concatenate(samp).astype(np.uint8)
        side = int(math.ceil(math.sqrt(len(samp))))
        pad = np.zeros((side * side, 3), np.uint8); pad[:len(samp)] = samp
        q = Image.fromarray(pad.reshape(side, side, 3), 'RGB').quantize(NCOL, method=Image.Quantize.MEDIANCUT)
        pal = q.getpalette()[:NCOL * 3]
        pal += [0] * (NCOL * 3 - len(pal))
        lum = [sum(pal[3 * i:3 * i + 3]) for i in range(NCOL)]
        dk = lum.index(min(lum))                         # the padding entries stand for the darkest colour
        pimg = Image.new('P', (1, 1)); pimg.putpalette(pal + pal[3 * dk:3 * dk + 3] * (256 - NCOL))
        fixq = lambda q: np.where(q >= NCOL, dk, q)
        bgq = fixq(np.asarray(to_img(s.bg).quantize(palette=pimg, dither=Image.Dither.FLOYDSTEINBERG)).astype(np.int32)) + PBASE
        bgq[s.glint == 1] = GLA; bgq[s.glint == 2] = GLB
        frames = []
        for a in sp:
            rgb = Image.fromarray(a[:, :, :3].copy(), 'RGB').quantize(palette=pimg, dither=Image.Dither.NONE)
            idx = fixq(np.asarray(rgb).astype(np.int32)) + PBASE
            idx[a[:, :, 3] < 128] = -1
            frames.append(idx)
        s.q_bg, s.q_frames, s.pal = bgq, frames, pal
        return s

    def preview(s, t):
        """the picture at time t (for docs and checks): sprites placed by the timeline"""
        img = s.bg.copy()
        ph = int(t * TPS) // 7 & 1                       # the glints as the engine shows them
        img[s.glint == 1] = s.gcols[ph]; img[s.glint == 2] = s.gcols[1 - ph]
        act = {}
        for tick, _, typ, a in sorted(s.ev, key=lambda e: e[:2]):
            if tick > t * TPS: break
            if typ == 1: act[a[0]] = [tick, a]
            elif typ == 2: act.pop(a[0], None)
            elif typ == 9 and a[0] in act: act[a[0]].append(a[1])
            elif typ == 6 and a[0] in act:
                st, b = act[a[0]][:2]
                x, y = sx(b, st, tick, act[a[0]][2] if len(act[a[0]]) > 2 else 0)
                b = list(b)
                X, Y = int(round(x * 16)) & 0xFFFF, int(round(y * 16)) & 0xFFFF
                b[6], b[7], b[8], b[9] = X & 255, X >> 8, Y & 255, Y >> 8
                b[10], b[11], b[12] = a[1], a[2], a[3]
                act[a[0]] = [tick, b, a[4]]
        out = to_img(img).convert('RGBA')
        for slot in sorted(act):
            st, b = act[slot][:2]
            vyh = act[slot][2] if len(act[slot]) > 2 else 0
            base = b[1] | b[2] << 8; n, div, mode = b[3], b[4], b[5 - 1 + 1]
            fi = (int((t * TPS - st) // div) if div != 255 else 0)
            if mode == 1 and fi >= n: continue
            fi = min(fi, n - 1) if mode >= 1 else fi % n
            x, y = sx(b, st, t * TPS, vyh)
            out.alpha_composite(s.frames[base + fi], (int(x), int(y))) if 0 <= int(x) < W and 0 <= int(y) < H else \
                _paste_clip(out, s.frames[base + fi], int(x), int(y))
        return out.convert('RGB')

    def blob(s):
        o = bytearray()
        o += struct.pack('<BHB', s.tune, len(s.frames), len(s.txt))
        pal = list(s.gcols[0]) + list(s.gcols[1]) + s.pal
        o += bytes(pal[:224 * 3])
        flat = s.q_bg.reshape(-1)
        rle = bytearray(); i = 0
        while i < len(flat):
            j = i
            while j < len(flat) and j - i < 255 and flat[j] == flat[i]: j += 1
            rle += bytes((j - i, flat[i])); i = j
        if len(rle) >= len(flat): rle = bytes(int(v) for v in flat)   # dithered pictures: raw is smaller (bg_len == 640 * 352)
        o += struct.pack('<I', len(rle)) + bytes(rle)
        for f in s.q_frames:
            h, w = f.shape
            o += struct.pack('<HH', w, h)
            for row in f:
                runs, x = [], 0
                while x < w:
                    while x < w and row[x] < 0: x += 1
                    if x >= w: break
                    x0 = x
                    while x < w and row[x] >= 0: x += 1
                    runs.append((x0, row[x0:x]))
                o += struct.pack('<H', len(runs))
                last = 0
                for x0, px in runs:
                    o += struct.pack('<HH', x0 - last, len(px)) + bytes(int(v) for v in px)
                    last = x0 + len(px)
        evs = sorted(s.ev, key=lambda e: e[:2])
        o += struct.pack('<H', len(evs))
        for tick, _, typ, a in evs:
            o += struct.pack('<HB', tick, typ) + bytes(v & 255 for v in a[:13])
        for title, hu, en in s.txt:
            for lang, lines in ((0, hu), (1, en)):
                ls = (list(lines) + ['', ''])[:2]
                for t_ in (title[lang], ls[0], ls[1]):
                    o += t_.encode('utf-8') + b'\0'
        return bytes(o)

def sx(b, st, tick, vyh=0):
    X = b[6] | b[7] << 8; Y = b[8] | b[9] << 8; VX = b[10] | b[11] << 8; VY = b[12] | vyh << 8
    sg = lambda v: v - 65536 if v >= 32768 else v
    dt = tick - st
    return sg(X) / 16 + sg(VX) / 256 * dt, sg(Y) / 16 + sg(VY) / 256 * dt

def _paste_clip(out, fr, x, y):
    w, h = fr.size
    x0, y0 = max(0, -x), max(0, -y)
    x1, y1 = min(w, W - x), min(h, H - y)
    if x1 > x0 and y1 > y0: out.alpha_composite(fr.crop((x0, y0, x1, y1)), (x + x0, y + y0))


# ================================================================ 1. Taranto, 11 November 1940
# ---------------------------------------------------------------- more shared pictures (scenes 1-7)
def over(img, cv):
    """composite a Canvas (RGBA) over the RGB float array"""
    o = np.asarray(cv.img()).astype(float)
    al = o[:, :, 3:4] / 255
    img[:] = img * (1 - al) + o[:, :, :3] * al

def E(x, y):
    """EP scene units (sprite x 1/4, y 1/2 of the 640 x 304 EP picture) to PC pixels"""
    return x * 4, y * 2 * H / 304

def ship_sprite(kind, L, body, rim, face=1, foam=(225, 232, 240), extra=None, upper=None):
    """a ship as a sprite: waterline 8 px above the bottom, bow wave and wake if foam"""
    k = L / 200.0
    w, h = int(L + 24), int(L * .42 + 16)
    cv = Canvas(w, h)
    wl = h - 8
    warship(cv, 12, wl, L, body + (255,), rim + (255,), kind, face)
    if sum(body) > 120:                                # by day: boot topping and scuttles
        cv.poly([(12 + L * .03, wl - 2.2), (12 + L * .97, wl - 2.2), (12 + L * .96, wl), (12 + L * .04, wl)], tuple(int(c * .45) for c in body) + (255,))
        for j in range(int(L / 14)):
            x = 12 + L * (.15 + .6 * j / max(1, L / 14))
            cv.ell(x - .9, wl - 7 * k - 1, x + .9, wl - 7 * k + 1, tuple(int(c * .4) for c in body) + (255,))
    if extra: extra(cv, 12, wl, k)
    if foam:
        f = foam + (255,)
        bx = 12 + (L * .985 if face > 0 else L * .015)
        d = 1 if face > 0 else -1
        cv.poly([(bx - d * 30 * k, wl - 1), (bx + d * 6 * k, wl - 5 * k), (bx + d * 9 * k, wl + 2), (bx - d * 40 * k, wl + 3)], f)
        cv.poly([(12 + L * .05, wl + .5), (12 + L * .95, wl + .5), (12 + L * .95, wl + 1.6), (12 + L * .05, wl + 1.6)], f[:3] + (255,))   # the wash along the side
        sx_ = 12 + (0 if face > 0 else L)
        cv.poly([(sx_, wl - 1), (sx_ - d * 22 * k, wl), (sx_ - d * 24 * k, wl + 4), (sx_ + d * 8 * k, wl + 3)], f)
    im = cv.img()
    if upper:                                          # superstructure in its own paint
        a = np.asarray(im).copy()
        cut = int(wl - 13 * k)
        m = (a[:cut, :, 3] > 0) & (np.abs(a[:cut, :, :3].astype(int) - np.array(body)).sum(2) < 30)
        a[:cut][m, :3] = upper
        im = Image.fromarray(a, 'RGBA')
    return shade_sprite(im, 1.15, .8, 3) if sum(body) > 120 or upper else im

def day_clouds(img, specs, lit, shade, seed, blur=2.2):
    """fair-weather cumulus: (x, y, w, h); sunlit tops, flat grey bases"""
    rng = random.Random(seed)
    def base(d):
        for x, y, w, h in specs:
            d.ellipse([x, y + h * .2, x + w, y + h * .75], fill=shade + (255,))
            for _ in range(int(w / 10)):
                px = x + w * (.1 + .8 * rng.random()); r = h * (.25 + .3 * rng.random())
                d.ellipse([px - r * 1.4, y + h * .5 - r * 1.6, px + r * 1.4, y + h * .62], fill=shade + (255,))
    def tops(d):
        for x, y, w, h in specs:
            for _ in range(int(w / 9)):
                px = x + w * (.08 + .84 * rng.random()); r = h * (.2 + .3 * rng.random())
                py = y + h * (.15 + .35 * rng.random())
                d.ellipse([px - r * 1.3, py - r, px + r * 1.3, py + r * .55], fill=lit + (255,))
    soft_layer(img, base, blur)
    soft_layer(img, tops, blur * .7)

def sea_band(img, y0, stops, rng, cols, n, seed=4):
    sea = vgrad(H - y0, W, stops)
    img[y0:] = sea + noise(H - y0, W, 2.2, seed)
    ripples(img, y0 + 2, H, cols, rng, n)

def glint_band(glint, rng, y0, y1, dens, x0=0, x1=W):
    """sun-on-water glints scattered over a band"""
    for y in range(y0, y1, 3):
        t = (y - y0) / max(1, y1 - y0)
        for _ in range(int(dens * (1 + t))):
            x = rng.randrange(x0, x1); L = int(4 + rng.random() * (4 + 12 * t))
            if x + L < W: glint[y, x:x + L] = 1 + (rng.random() < .5)

def valletta(cv, by, rng, wall, shade, light, dark, roof, h0=44, x0=0, x1=W, ruins=()):
    """the limestone town over its bastions, from the harbour: by = foot of the bastion"""
    # the bastion wall: sloped face with a lit coping
    cv.poly([(x0, by), (x0, by - 26), (x1, by - 30), (x1, by)], shade + (255,))
    cv.poly([(x0, by - 26), (x1, by - 30), (x1, by - 27), (x0, by - 23)], light + (255,))
    for x in range(x0 + 20, x1, 90):                              # bastion angles and sentry boxes
        cv.poly([(x, by), (x + 18, by - 30), (x + 36, by)], wall + (255,))
        cv.rect(x + 14, by - 38, x + 22, by - 30, wall + (255,)); cv.ell(x + 13, by - 42, x + 23, by - 35, light + (255,))
    for y in range(by - 22, by, 5):                                # courses of stone
        cv.line([(x0, y), (x1, y - 3)], dark + (60,), .5)
    x = x0
    rows = []
    while x < x1:
        bw = rng.choice((22, 28, 34, 40, 48)); hh = h0 * rng.choice((.5, .65, .8, 1.0))
        rows.append((x, bw, hh)); x += bw
    for x, bw, hh in rows:
        top = by - 28 - hh
        cv.rect(x, top, x + bw, by - 27, wall + (255,))
        cv.rect(x + bw - 5, top, x + bw, by - 27, shade + (255,))
        cv.rect(x, top, x + bw, top + 2, light + (255,))
        for wx in range(x + 4, x + bw - 7, 9):                     # windows and Maltese balconies
            for wy in range(int(top) + 6, by - 34, 11):
                cv.rect(wx, wy, wx + 4, wy + 6, dark + (255,))
                if rng.random() < .25: cv.rect(wx - 1, wy - 1, wx + 5, wy + 7, roof + (255,)); cv.rect(wx, wy, wx + 4, wy + 6, dark + (255,))
    return rows

def dome(cv, cx, by, r, wall, shade, light, dark, spires=True):
    cv.rect(cx - r * 1.3, by - r * 1.4, cx + r * 1.3, by, wall + (255,))
    cv.rect(cx + r * .9, by - r * 1.4, cx + r * 1.3, by, shade + (255,))
    cv.rect(cx - r * .9, by - r * 2.0, cx + r * .9, by - r * 1.4, wall + (255,))
    cv.ell(cx - r * .9, by - r * 2.9, cx + r * .9, by - r * 1.2, wall + (255,))
    cv.ell(cx - r * .9, by - r * 2.9, cx + r * .2, by - r * 1.6, light + (255,))
    cv.rect(cx - r * .14, by - r * 3.4, cx + r * .14, by - r * 2.8, wall + (255,))
    cv.ell(cx - r * .2, by - r * 3.55, cx + r * .2, by - r * 3.3, light + (255,))
    for k in range(-2, 3): cv.rect(cx + k * r * .35 - 1.5, by - r * 1.95, cx + k * r * .35 + 1.5, by - r * 1.55, dark + (255,))
    if spires:
        for sx_ in (cx - r * 1.6, cx + r * 1.6):
            cv.rect(sx_ - r * .22, by - r * 2.6, sx_ + r * .22, by, wall + (255,))
            cv.poly([(sx_ - r * .26, by - r * 2.6), (sx_, by - r * 3.4), (sx_ + r * .26, by - r * 2.6)], shade + (255,))

def ensign_frames(n=2, w=36, h=20, kind='white', pole=(30, 30, 36)):
    """waving flags: 'white' = White Ensign, 'union' = Union Flag, 'malta' = George Cross flag"""
    out = []
    for k in range(n):
        cv = Canvas(w + 4, h + 12)
        cv.rect(0, 0, 2, h + 12, pole + (255,))
        def wv(x, y): return (2 + x, 1 + y + 1.6 * math.sin(x / w * 5 + k * 2.4) * (x / w))
        def P(pts, c): cv.poly([wv(x, y) for x, y in pts], c + (255,))
        def R(x0, y0, x1, y1, c):
            st = max(2, int((x1 - x0) / 4))
            top = [wv(x0 + (x1 - x0) * j / st, y0) for j in range(st + 1)]
            bot = [wv(x1 - (x1 - x0) * j / st, y1) for j in range(st + 1)]
            cv.poly(top + bot, c + (255,))
        if kind == 'malta':
            R(0, 0, w / 2, h, (245, 245, 240)); R(w / 2, 0, w, h, (200, 20, 30))
            R(2, 2, 7, 7, (170, 170, 180))
        else:
            R(0, 0, w, h, (240, 240, 236) if kind == 'white' else (20, 36, 120))
            if kind == 'white':
                R(w * .42, 0, w * .58, h, (200, 20, 30)); R(0, h * .4, w, h * .6, (200, 20, 30))
                R(0, 0, w * .4, h * .5, (20, 36, 120)); R(0, h * .2, w * .4, h * .3, (240, 240, 236)); R(w * .17, 0, w * .23, h * .5, (240, 240, 236))
                R(0, h * .23, w * .4, h * .27, (200, 20, 30)); R(w * .185, 0, w * .215, h * .5, (200, 20, 30))
            else:
                for a, b in (((0, 0), (w, h)), ((0, h), (w, 0))):
                    pts = [a, b]
                    cv.line([wv(*a), wv(*b)], (240, 240, 236, 255), 4); cv.line([wv(*a), wv(*b)], (200, 20, 30, 255), 1.5)
                R(w * .4, 0, w * .6, h, (240, 240, 236)); R(0, h * .35, w, h * .65, (240, 240, 236))
                R(w * .45, 0, w * .55, h, (200, 20, 30)); R(0, h * .42, w, h * .58, (200, 20, 30))
        out.append(cv.img())
    return out

def gull_frames(s=1.0, col=(250, 250, 250), dark=(90, 90, 100)):
    out = []
    for k in range(3):
        cv = Canvas(int(30 * s) + 2, int(14 * s) + 2)
        up = (-5, 0, 4)[k] * s
        cx, cy = 15 * s, 8 * s
        cv.line([(cx - 13 * s, cy + up), (cx - 5 * s, cy - 2 * s + up * .3), (cx, cy)], col + (255,), 1.6 * s)
        cv.line([(cx + 13 * s, cy + up), (cx + 5 * s, cy - 2 * s + up * .3), (cx, cy)], col + (255,), 1.6 * s)
        cv.line([(cx - 13 * s, cy + up), (cx - 10 * s, cy + up * .8)], dark + (255,), 1.6 * s)
        cv.line([(cx + 13 * s, cy + up), (cx + 10 * s, cy + up * .8)], dark + (255,), 1.6 * s)
        cv.ell(cx - 2.5 * s, cy - 1.2 * s, cx + 3 * s, cy + 1.6 * s, col + (255,))
        out.append(cv.img())
    return out

def flash_frame(w=40, h=24, col=(255, 200, 80), core=(255, 255, 230)):
    cv = Canvas(w, h)
    cv.poly([(0, h * .5), (w * .45, h * .1), (w * .6, h * .35), (w, h * .45), (w * .62, h * .62), (w * .5, h * .95)], col + (255,))
    cv.ell(w * .1, h * .3, w * .55, h * .72, core + (255,))
    return cv.img()

def shell_frame(col=(255, 220, 140)):
    cv = Canvas(18, 6); cv.line([(1, 3), (16, 3)], col + (255,), 2.4); cv.line([(10, 3), (17, 3)], (255, 255, 240, 255), 1.4)
    return cv.img()

def sink_frames(kind, L, body, rim, n=6, ang=26, drop=56, face=1, lights=None):
    """a ship going down by the stern: rotated and lowered, cut at the waterline"""
    base = Image.new('RGBA', (int(L + 60), int(L * .5 + 70)), (0, 0, 0, 0))
    w, h = base.size; wl = h - 30
    cv = Canvas(w, h); warship(cv, 30, wl, L, body + (255,), rim + (255,), kind, face)
    ship = cv.img()
    out = []
    for k in range(n):
        t = k / (n - 1)
        a = ang * t * t
        im = ship.rotate(a * (1 if face > 0 else -1), resample=Image.BICUBIC, center=(30 + L * (.15 if face > 0 else .85), wl))
        fr = Image.new('RGBA', (w, h), (0, 0, 0, 0)); fr.alpha_composite(im, (0, int(drop * t * t)))
        arr = np.asarray(fr).copy(); arr[wl + 2:] = 0
        fr = Image.fromarray(arr, 'RGBA')
        c2 = Canvas(w, h)
        rb = random.Random(k)
        for j in range(int(10 * t)):                  # the water boils round her stern
            x = 30 + L * ((.05 + .4 * rb.random()) if face > 0 else (.55 + .4 * rb.random()))
            c2.ell(x - 4, wl - 1, x + 4, wl + 1.5, (150, 160, 184, 255) if j % 2 else (96, 106, 136, 255))
        fr.alpha_composite(c2.img())
        out.append(fr)
    return out, wl

def tank_frames(s, body, light, dark, kind='crusader', face=1, n=2):
    out = []
    for k in range(n):
        w, h = int(92 * s), int(46 * s)
        cv = Canvas(w, h)
        def q(pts): return [((x if face > 0 else 90 - x) * s + 1, y * s) for x, y in pts]
        P = lambda pts, c: cv.poly(q(pts), c + (255,))
        P([(4, 30), (10, 22), (82, 22), (88, 30), (82, 40), (10, 40)], dark)                   # tracks
        for j in range(7):
            x = 14 + j * 10.5
            (a, b), (c, d) = q([(x - 4.5, 26)])[0], q([(x + 4.5, 37)])[0]
            cv.ell(min(a, c), b, max(a, c), d, body + (255,))
            cv.ell(min(a, c) + 2 * s, b + 2 * s, max(a, c) - 2 * s, d - 2 * s, dark + (255,))
        for j in range(16):
            x = 8 + j * 5 + (k * 2.5)
            P([(x, 39), (x + 2, 39), (x + 2, 41), (x, 41)], light)
        P([(6, 22), (14, 14), (78, 14), (88, 22)], body)                                        # hull
        P([(14, 14), (78, 14), (78, 16), (14, 16)], light)
        if kind == 'crusader':
            P([(30, 14), (34, 4), (62, 4), (66, 14)], body); P([(34, 4), (62, 4), (61, 6), (35, 6)], light)
            P([(62, 7), (90, 6), (90, 8.5), (62, 9.5)], dark)
        else:                                                                                    # Sherman / Grant
            P([(28, 14), (34, 2), (60, 2), (66, 14)], body); P([(34, 2), (60, 2), (59, 4), (35, 4)], light)
            P([(60, 6), (92, 5), (92, 8), (60, 9)], dark)
        P([(46, 2), (50, 2), (50, -2), (46, -2)] if kind != 'crusader' else [(44, 4), (48, 4), (48, 1), (44, 1)], dark)
        out.append(cv.img())
    return out

def walker_frames(n, s, body, light, dark, spacing=22, hands_up=False, rifle=False, nfr=2, seed=1):
    """a file of n soldiers walking right"""
    rng = random.Random(seed)
    out = []
    ph = [rng.random() for _ in range(n)]
    for k in range(nfr):
        w, h = int(spacing * n * s + 20 * s), int(40 * s)
        cv = Canvas(w, h)
        for i in range(n):
            x = (8 + i * spacing) * s; st = ((k + int(ph[i] * 2)) & 1)
            b = lambda pts: [(x + a * s, c * s) for a, c in pts]
            leg = 4 if st else -3
            cv.line(b([(4, 26), (4 + leg, 38)]), dark + (255,), 2.6 * s); cv.line(b([(5, 26), (5 - leg, 38)]), dark + (255,), 2.6 * s)
            cv.poly(b([(0, 27), (1, 12), (8, 12), (9, 27)]), body + (255,))
            cv.poly(b([(1, 12), (8, 12), (8, 14), (1, 14)]), light + (255,))
            cv.ell(*b([(1.5, 3)])[0], *b([(7.5, 11)])[0], (190, 150, 120, 255))
            cv.ell(*b([(0.5, 2)])[0], *b([(8.5, 6.5)])[0], dark + (255,))                     # cap / helmet
            if hands_up:
                cv.line(b([(1, 13), (-1, 1)]), body + (255,), 2.2 * s); cv.line(b([(8, 13), (10, 1)]), body + (255,), 2.2 * s)
            else:
                sw = 3 if st else -3
                cv.line(b([(2, 14), (2 + sw, 24)]), body + (255,), 2.2 * s)
                if rifle: cv.line(b([(6, 22), (14, 6)]), dark + (255,), 1.6 * s)
        out.append(cv.img())
    return out

def plane_frames(kind, s, body, light, dark, face=1, n=2, dive=0, torp=False):
    """side views: 'ju88', 'sm79', 'stuka', 'hurricane' (nose right if face 1), with a prop blur"""
    out = []
    for k in range(n):
        w, h = int(112 * s) + 6, int(50 * s) + 6
        cv = Canvas(w, h)
        ca, sa = math.cos(math.radians(dive)), math.sin(math.radians(dive))
        def q(pts):
            r = []
            for x, y in pts:
                x -= 54; y -= 22
                x, y = x * ca - y * sa, x * sa + y * ca
                x += 54; y += 22
                r.append((3 + (x if face > 0 else 108 - x) * s, 3 + y * s))
            return r
        P = lambda pts, c: cv.poly(q(pts), c + (255,))
        L_ = lambda pts, c, wd: cv.line(q(pts), c + (255,), wd * s)
        if kind == 'stuka':
            P([(6, 12), (16, 10), (22, 22), (8, 24)], body); P([(2, 22), (24, 21), (24, 24), (2, 25)], dark)
            P([(8, 22), (40, 18), (78, 17), (94, 20), (96, 26), (80, 30), (40, 28), (10, 26)], body)
            L_([(10, 22), (40, 18.5), (78, 17.5)], light, 1.1)
            P([(48, 14), (72, 13), (74, 18), (48, 19)], (120, 150, 170)); L_([(54, 13.5), (54, 18.5)], dark, .6); L_([(62, 13.2), (62, 18.3)], dark, .6)
            P([(52, 26), (66, 26), (60, 32), (72, 38), (68, 40), (54, 30)], dark)         # gull wing
            P([(70, 30), (74, 30), (76, 42), (70, 42)], body); P([(66, 41), (80, 41), (80, 45), (66, 45)], dark)   # spatted gear
            P([(90, 19), (98, 20), (98, 27), (90, 28)], dark)
            if dive: P([(40, 30), (52, 30), (52, 34), (40, 34)], dark)                  # the bomb under the belly
        elif kind == 'hurricane':
            P([(4, 10), (14, 8), (20, 20), (6, 22)], body); P([(0, 20), (22, 19), (22, 23), (0, 23)], dark)
            P([(6, 20), (36, 17), (70, 16), (92, 18), (96, 24), (88, 28), (40, 28), (8, 24)], body)
            L_([(8, 20), (36, 17.5), (70, 16.5), (90, 18)], light, 1.1)
            P([(50, 12), (64, 12), (68, 17), (48, 17)], (130, 160, 180)); L_([(57, 12), (57, 17)], dark, .5)
            P([(44, 24), (78, 23), (80, 28), (46, 29)], dark)
            P([(64, 28), (66, 28), (64, 38), (62, 38)], dark)
            cv.ell(*q([(59, 36)])[0], *q([(67, 42)])[0], dark + (255,))
            cv.ell(*q([(22, 18)])[0], *q([(30, 25)])[0], (40, 60, 150, 255)); cv.ell(*q([(24, 19.5)])[0], *q([(28, 23.5)])[0], (200, 30, 30, 255))
        else:                                                                         # twin-engined bombers
            tri3 = kind == 'sm79'
            P([(2, 6), (14, 4), (20, 18), (4, 20)], body); P([(0, 19), (26, 18), (26, 22), (0, 23)], dark)
            P([(4, 19), (30, 16), (70, 14), (96, 16), (104, 22), (96, 28), (60, 30), (20, 26), (6, 23)], body)
            L_([(6, 19), (30, 16.5), (70, 14.5), (96, 16.5)], light, 1.2)
            if tri3: P([(56, 10), (68, 10), (72, 14), (54, 15)], dark); P([(96, 16), (106, 17), (106, 27), (96, 28)], dark)   # the hump, nose engine
            else: P([(86, 13), (100, 15), (104, 21), (92, 21)], (120, 150, 170))                                          # glazed nose
            P([(40, 22), (80, 21), (82, 27), (42, 28)], dark)                                                             # wing
            P([(62, 20), (82, 20), (86, 28), (64, 29)], body); L_([(62, 20.5), (82, 20.5)], light, 1)                     # engine nacelle
            if torp: L_([(40, 33), (74, 32)], (150, 150, 150), 3.4)
        if kind != 'stuka' or True:
            px = 99 if kind in ('stuka',) else 97 if kind == 'hurricane' else (108 if kind == 'sm79' else 88)
            if kind == 'ju88': px = 88
            if k == 0: L_([(px, 10), (px, 36)], (170, 170, 176), 1.4)
            else: L_([(px, 18), (px, 28)], (170, 170, 176), 2.0)
        out.append(cv.img())
    return out

def burst_frames(col, n=5, r=54, seed=1):
    """a firework: a bright core, rays spreading, sparks falling"""
    rng = random.Random(seed)
    rays = [(2 * math.pi * j / 36 + rng.uniform(-.06, .06), rng.uniform(.75, 1.05)) for j in range(36)]
    out = []
    for k in range(n):
        t = k / (n - 1)
        cv = Canvas(2 * r + 8, 2 * r + 20)
        cx, cy = r + 4, r + 4
        if k == 0:
            cv.ell(cx - 7, cy - 7, cx + 7, cy + 7, (255, 255, 230, 255))
        for a, m in rays:
            rr0, rr1 = r * m * max(0, t - .35) * 1.2, r * m * (.35 + .65 * t)
            dy = 10 * t * t
            x0, y0 = cx + math.cos(a) * rr0, cy + math.sin(a) * rr0 + dy * .4
            x1, y1 = cx + math.cos(a) * rr1, cy + math.sin(a) * rr1 + dy
            if k < n - 1: cv.line([(x0, y0), (x1, y1)], col + (255,), 2.6 if k < 3 else 1.6)
            if 1 <= k < n - 2: cv.line([(x1 - (x1 - x0) * .3, y1 - (y1 - y0) * .3), (x1, y1)], (255, 255, 230, 255), 1.4)
            if k >= 1: cv.ell(x1 - 1.6, y1 - 1.6, x1 + 1.6, y1 + 1.6, (255, 255, 235, 255) if k < 3 else col + (255,))
        out.append(cv.img())
    return out


def scene_taranto():
    s = Scene(0)
    rng = random.Random(2)
    img = vgrad(H, W, [(0, (4, 6, 40)), (.25, (10, 18, 66)), (.45, (26, 42, 96)), (.53, (58, 74, 120))])
    img += noise(H, W, 2.2, 1)
    stars(img, 140, 150, 7)
    moon(img, 108, 52, 20)
    clouds(img, [(30, 84, 120, 12), (196, 40, 90, 9), (410, 66, 150, 13), (560, 30, 70, 8), (300, 110, 80, 7)],
           (120, 132, 168), (28, 38, 76), 3)
    # searchlights from the harbour defences (baked, soft)
    def beams(d):
        for x0, ang, wd in ((300, -1.15, 14), (540, -1.95, 12), (612, -1.7, 10)):
            L = 300
            x1, y1 = x0 + math.cos(ang) * L, 182 + math.sin(ang) * L
            px, py = math.cos(ang + math.pi / 2), math.sin(ang + math.pi / 2)
            d.polygon([(x0 - 2, 182), (x0 + 2, 182), (x1 + px * wd, y1 + py * wd), (x1 - px * wd, y1 - py * wd)], fill=(150, 160, 190, 70))
    soft_layer(img, beams, 4)
    # the far shore: Mar Piccolo hills
    def hills(d):
        pts = [(0, 186)] + [(x, 170 - 8 * math.sin(x / 70) - 5 * math.sin(x / 23 + 1)) for x in range(0, 641, 8)] + [(640, 186)]
        d.polygon(pts, fill=(22, 30, 62, 255))
    soft_layer(img, hills, .6)
    cv = Canvas(W, H, (0, 0, 0, 0))
    # the old town and the Aragonese castle on the left
    town = (18, 24, 52, 255)
    x = 150
    while x < 640:
        bw = rng.choice((14, 18, 22, 28, 34)); h = rng.choice((8, 10, 13, 16, 20))
        cv.rect(x, 184 - h, x + bw, 190, town)
        if rng.random() < .25: cv.rect(x + bw // 3, 184 - h - 7, x + bw // 3 + 4, 184 - h, town)
        if rng.random() < .12: cv.poly([(x, 184 - h), (x + bw / 2, 184 - h - 6), (x + bw, 184 - h)], town)
        x += bw
    cv.ell(206, 150, 232, 172, town); cv.rect(218, 140, 220, 152, town)                  # cathedral dome, lantern
    cast = (14, 18, 42, 255)
    for cx in (24, 66, 110):                                                              # round towers
        cv.rect(cx - 15, 150, cx + 15, 192, cast); cv.ell(cx - 16, 144, cx + 16, 156, cast)
        for k in range(-12, 13, 8): cv.rect(cx + k, 140, cx + k + 5, 147, cast)
    cv.rect(24, 158, 110, 192, cast)
    for k in range(24, 110, 9): cv.rect(k, 152, k + 5, 159, cast)
    cv.rect(118, 178, 168, 194, (12, 16, 36, 255))                                        # the swing bridge
    # barrage balloons
    for bx, by in ((262, 104), (392, 92), (520, 100), (600, 118)):
        cv.ell(bx - 18, by - 7, bx + 18, by + 7, (70, 78, 108, 255)); cv.ell(bx - 16, by - 7, bx + 14, by - 1, (98, 106, 136, 255))
        cv.poly([(bx - 14, by), (bx - 27, by - 8), (bx - 25, by), (bx - 27, by + 8)], (58, 64, 92, 255))
        cv.line([(bx, by + 6), (bx + 10, 186)], (40, 48, 80, 255), .6)
    over = np.asarray(cv.img()).astype(float)
    al = over[:, :, 3:4] / 255
    img = img * (1 - al) + over[:, :, :3] * al
    # the water of Mar Grande
    sea = vgrad(H - 190, W, [(0, (28, 42, 86)), (.3, (16, 26, 64)), (1, (4, 8, 26))])
    img[190:] = sea + noise(H - 190, W, 2.5, 4)
    glint = np.zeros((H, W), np.uint8)
    water_glints(glint, rng, 108, 194, H, 10, 70, 2.2)
    for y in range(194, H, 3):                                                            # reflected searchlights
        for x0 in (300, 540):
            if rng.random() < .5: glint[y, x0 + rng.randint(-6, 6): x0 + rng.randint(-6, 6) + 6] = 2
    ripples(img, 194, H, [(44, 60, 104), (8, 14, 40), (60, 76, 120)], rng, 900)
    # the anchored fleet, moonlit edges
    cv = Canvas(W, H, (0, 0, 0, 0))
    cv.rect(150, 190, 300, 194, (12, 14, 30, 255))                                       # breakwater
    warship(cv, 168, 202, 150, (10, 11, 26, 255), (60, 70, 104, 255), 'ca', 1)
    warship(cv, 300, 214, 230, (5, 6, 14, 255), (74, 86, 124, 255), 'bb', -1)
    warship(cv, 452, 236, 290, (0, 0, 0, 255), (90, 102, 138, 255), 'bb', -1)
    over = np.asarray(cv.img()).astype(float)
    al = over[:, :, 3:4] / 255
    img = img * (1 - al) + over[:, :, :3] * al
    for y0, x0, x1 in ((236, 452, 742), (214, 300, 530)):                                # reflections under the hulls
        img[y0:y0 + 10, x0:min(W, x1)] *= .55
    s.background(img, glint, ((255, 250, 205), (52, 70, 118)))
    # sprites
    s.sprite('far', [swordfish(.42, k, False, (26, 28, 44), (90, 98, 130), (8, 8, 16)) for k in (0, 1)])
    s.sprite('sf', [swordfish(1.2, k) for k in (0, 1)])
    s.sprite('sf2', [swordfish(1.2, k, False) for k in (0, 1)])
    t = Canvas(44, 8); t.line([(2, 4), (40, 4)], (150, 156, 170, 255), 3.5); t.line([(4, 3), (38, 3)], (220, 224, 230, 255), 1); s.sprite('torp', [t.img()])
    wk = []
    for k in range(2):
        c = Canvas(84, 8)
        for j in range(0, 84, 7):
            sh = 150 + j                                # brighter towards the torpedo
            c.ell(j + 3 * k, 3 + (j // 7 & 1), j + 4 + 3 * k, 5 + (j // 7 & 1), (min(255, sh // 2 + 40), min(255, sh // 2 + 60), min(255, sh // 2 + 90), 255))
        wk.append(c.img())
    s.sprite('wake', wk)
    s.sprite('boom', boom_frames(1.3, dark=(18, 18, 28), lit=(112, 112, 128)))
    s.sprite('spl', boom_frames(.5, 6, 8, True))
    s.sprite('fire', fire_frames(52, 46))
    s.sprite('smoke', smoke_frames(col=(30, 30, 40), lit=(110, 110, 126)))
    s.sprite('trac', [tracer(60, (255, 220, 90))]); s.sprite('trac2', [tracer(60, (255, 120, 80))])
    s.sprite('puff', puff_frames(col=(30, 30, 38), lit=(96, 96, 112)))
    T = ('TARANTO, 1940. NOVEMBER 11.', 'TARANTO, 11 NOVEMBER 1940')
    s.text(0, T, ['SWORDFISH GÉPEK SZÁLLNAK FEL ÉJJEL', 'AZ ILLUSTRIOUS REPÜLŐGÉP-HORDOZÓRÓL.'],
           ['BY NIGHT, SWORDFISH AIRCRAFT TAKE OFF', 'FROM THE CARRIER ILLUSTRIOUS.'])
    s.cycle(0, .14)
    for i, (x, y) in enumerate(((-50, 56), (-100, 70), (-160, 50), (-210, 64))):
        s.act(.1, i, 'far', x, y, 96, 1.2, 12)
    s.snd(.2, 'PLANE')
    flak = ((3.0, 300, 150), (3.4, 540, 150), (3.9, 380, 140), (4.6, 600, 150), (5.6, 330, 150), (6.4, 560, 146),
            (9.4, 250, 140), (10.6, 590, 150), (11.6, 400, 146), (12.4, 520, 150))
    for i, (t, x, y) in enumerate(flak):
        sl = 4 + i % 3
        s.act(t, sl, 'trac' if i % 2 else 'trac2', x, y, -30 if i % 2 else 26, -150); s.kill(t + .7, sl)
        s.act(t + .7, 7 + i % 3, 'puff', x + (-22 if i % 2 else 18), y - 104, 0, 4, 6, 1); s.snd(t, 'MG', (i % 3) - 1)
    s.text(4.7, T, ['AZ OLASZ CSATAFLOTTA A KIKÖTŐBEN', 'HORGONYOZ. A TORPEDÓK CÉLBA TARTANAK.'],
           ['THE ITALIAN BATTLE FLEET LIES AT ANCHOR', 'IN THE HARBOUR. TORPEDOES AWAY!'])
    def attack(t, sl, x1, y0, tx, ty, sb, fx, fy):
        dt = (x1 + 130) / 190
        s.act(t, sl, 'sf', -130, y0, 190, 0, 14); s.snd(t, 'PLANE')
        s.act(t + dt, sl, 'sf2', x1, y0, 190, -40, 14)
        s.act(t + dt, sl + 1, 'torp', x1 + 40, y0 + 44, 170, 90)
        d2 = (ty - (y0 + 44)) / 90
        s.kill(t + dt + d2, sl + 1)
        s.act(t + dt + d2, 15, 'spl', x1 + 40 + 170 * d2 - 10, ty - 50, 0, 0, 12, 1); s.snd(t + dt + d2, 'SPLASH')
        x2 = x1 + 70 + 170 * d2; d3 = (tx - x2) / 110
        s.act(t + dt + d2 + .1, sl + 1, 'wake', x2 - 20, ty, 110, 0, 8)
        hh = t + dt + d2 + .1 + d3
        s.kill(hh, sl + 1); s.kill(max(hh, t + dt + 3.0), sl)
        s.act(hh, 14, 'boom', tx - 97, ty - 188, 0, 0, 10, 1); s.snd(hh, 'BOOM')
        s.flash(hh, (110, 70, 40), .2)
        s.act(hh + .35, sb, 'fire', fx, fy, 0, 0, 10)
        s.act(hh + .6, sb - 2, 'smoke', fx - 2, fy - 80, 0, 0, 4)
    attack(4.9, 10, 60, 150, 470, 238, 3, 470, 196)
    attack(7.4, 12, 120, 166, 380, 218, 2, 372, 180)
    s.text(9.6, T, ['REGGELRE HÁROM CSATAHAJÓ SÉRÜLT MEG.', 'MOST A TENGERALATTJÁRÓKON A SOR.'],
           ['THREE BATTLESHIPS HAVE BEEN HIT.', 'NOW IT IS THE SUBMARINES\' TURN.'])
    s.end(14.4)
    return s


def over_a(img, cv):
    """like over(); returns the alpha (h x w) for texturing what was drawn"""
    o = np.asarray(cv.img()).astype(float)
    al = o[:, :, 3:4] / 255
    img[:] = img * (1 - al) + o[:, :, :3] * al
    return al[:, :, 0]

def texture(img, al, amp, seed, scale=3):
    """stone / plaster grain where al > 0: fractal noise, stronger in the fine scale"""
    h, w = al.shape
    n = fbm(h, w, seed, 5, 40) - .5
    img += (n * amp * 2 + np.random.default_rng(seed).normal(0, amp * .35, (h, w)))[:, :, None] * al[:, :, None]

def cumulus(img, x, y, w, h, seed, lit=(255, 255, 255), dark=(178, 190, 214), soft=1.2):
    """a fair-weather cloud from shaded puffs (smoke_render), flat-bottomed, soft-edged"""
    rng = random.Random(seed)
    blobs = []
    for j in range(int(w / 6) + 6):
        f = rng.random()
        bx = w * (.1 + .8 * f)
        top = h * (.2 + .55 * abs(f - .5) * 1.6)
        r = h * rng.uniform(.16, .3) * (1.25 - abs(f - .5))
        blobs.append((bx, rng.uniform(top + r * .7, h * .74), r))
    im = smoke_render(int(w), int(h), blobs, seed, 0, 0, 0, dark, lit, light=(-.3, -.95))
    a = np.asarray(im).astype(float); a[:, :, :3] = np.minimum(255, a[:, :, :3] * 1.12 + 10); im = Image.fromarray(a.astype(np.uint8), 'RGBA')
    a = np.asarray(im).astype(float)
    a[int(h * .78):, :, 3] = 0                          # the flat base
    al = np.asarray(Image.fromarray(a[:, :, 3].astype(np.uint8), 'L').filter(ImageFilter.GaussianBlur(soft))).astype(float) / 255
    x0, y0 = int(x), int(y)
    x1, y1 = min(W, x0 + int(w)), min(H, y0 + int(h))
    sub = img[y0:y1, max(0, x0):x1]
    aa = al[:y1 - y0, max(0, -x0):max(0, -x0) + sub.shape[1], None]
    cc = a[:y1 - y0, max(0, -x0):max(0, -x0) + sub.shape[1], :3]
    img[y0:y1, max(0, x0):x1] = sub * (1 - aa) + cc * aa

def shade_sprite(im, top=1.12, bottom=.78, grain=4, seed=1):
    """light from above on a sprite: brighter top, darker bottom, a little paint grain"""
    a = np.asarray(im).astype(float)
    h = a.shape[0]
    g = np.linspace(top, bottom, h)[:, None, None]
    a[:, :, :3] = a[:, :, :3] * g + np.random.default_rng(seed).normal(0, grain, a[:, :, :3].shape)
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')

def valletta2(img, by, rng, wall, shade, light, dark, roof, h0=48, seed=1, far=None):
    """Valletta from the water: a far row of houses, the near row with closed balconies,
    roof huts and shadows, over an angled bastion of dressed stone"""
    far = far or tuple(int(c * .82 + 40) for c in wall)
    cv = Canvas(W, H)
    x = -10
    while x < W:                                               # far row (lighter, hazy)
        bw = rng.choice((26, 34, 42, 56)); hh = h0 * rng.uniform(.9, 1.5)
        top = by - 30 - hh
        cv.rect(x, top, x + bw, by - 28, far + (255,))
        cv.rect(x + bw - 6, top, x + bw, by - 28, tuple(int(c * .86) for c in far) + (255,))
        for wx in range(int(x) + 5, int(x + bw) - 8, 10):
            for wy in range(int(top) + 6, by - 40, 12): cv.rect(wx, wy, wx + 3, wy + 5, tuple(int(c * .6) for c in far) + (255,))
        x += bw
    al = over_a(img, cv); texture(img, al, 5, seed)
    cv = Canvas(W, H)
    x = -6
    gal = [(58, 110, 66), (150, 40, 34), (40, 70, 130), (60, 100, 60)]
    while x < W:                                               # near row
        bw = rng.choice((22, 30, 36, 44, 50)); hh = h0 * rng.uniform(.45, 1.0)
        top = by - 28 - hh
        cv.rect(x, top, x + bw, by - 26, wall + (255,))
        cv.rect(x + bw - 5, top, x + bw, by - 26, shade + (255,))
        cv.rect(x - 1, top - 2, x + bw + 1, top + 1, light + (255,))              # cornice
        if rng.random() < .35: cv.rect(x + 4, top - 8, x + 14, top - 2, wall + (255,)); cv.rect(x + 11, top - 8, x + 14, top - 2, shade + (255,))
        if rng.random() < .3: cv.rect(x + bw - 14, top - 6, x + bw - 6, top, (120, 120, 126, 255))   # water tank
        g = rng.choice(gal)
        for wy in range(int(top) + 6, by - 36, 12):
            for wx in range(int(x) + 4, int(x + bw) - 8, 10):
                if rng.random() < .22:
                    cv.rect(wx - 2, wy - 1, wx + 7, wy + 9, g + (255,)); cv.rect(wx - 2, wy + 9, wx + 7, wy + 10, tuple(int(c * .5) for c in g) + (255,))
                    cv.rect(wx, wy + 1, wx + 2, wy + 7, (220, 230, 236, 255)); cv.rect(wx + 3, wy + 1, wx + 5, wy + 7, (220, 230, 236, 255))
                else:
                    cv.rect(wx, wy, wx + 4, wy + 7, dark + (255,)); cv.rect(wx - 1, wy, wx, wy + 7, g + (255,)); cv.rect(wx + 4, wy, wx + 5, wy + 7, g + (255,))
        x += bw
    al = over_a(img, cv); texture(img, al, 6, seed + 1)
    cv = Canvas(W, H)                                          # the bastion: plain face, angled salients
    cv.poly([(0, by), (0, by - 28), (W, by - 30), (W, by)], tuple(int(c * .92) for c in wall) + (255,))
    for x in range(-20, W, 150):
        cv.poly([(x, by), (x + 14, by - 30), (x + 70, by - 30), (x + 84, by)], wall + (255,))          # lit left face
        cv.poly([(x + 70, by - 30), (x + 84, by), (x + 96, by), (x + 82, by - 29)], shade + (255,))
        cv.poly([(x + 14, by - 30), (x + 70, by - 30), (x + 70, by - 27), (x + 14, by - 27)], light + (255,))
        cv.rect(x + 62, by - 40, x + 70, by - 30, wall + (255,)); cv.ell(x + 60, by - 45, x + 72, by - 37, light + (255,))
    cv.poly([(0, by - 30), (W, by - 32), (W, by - 29), (0, by - 27)], light + (255,))
    al = over_a(img, cv); texture(img, al, 7, seed + 2)
    for y in range(by - 24, by, 5):
        img[y, :] = img[y, :] * .93


def night_sky(seed, moonxy, cloudspec, horizon, top=(4, 6, 40), mid=(12, 20, 70), low=(50, 64, 112)):
    img = vgrad(H, W, [(0, top), (horizon / H * .55, mid), (horizon / H, low), (1, low)])
    img += noise(H, W, 2.0, seed)
    stars(img, 150, int(horizon * .8), seed + 3)
    moon(img, moonxy[0], moonxy[1], moonxy[2])
    clouds(img, cloudspec, (120, 132, 168), (26, 34, 72), seed + 1)
    return img

def scene_kerkennah():
    s = Scene(0)
    rng = random.Random(12)
    HZ = 174
    img = night_sky(12, (560, 46, 18), [(40, 46, 130, 11), (250, 74, 160, 12), (450, 62, 120, 10), (0, 104, 120, 9)], HZ)
    def shoals(d):
        d.polygon([(0, HZ + 1), (0, HZ - 6), (90, HZ - 8), (200, HZ - 4), (270, HZ + 1)], fill=(10, 14, 40, 255))
    soft_layer(img, shoals, .6)
    sea_band(img, HZ, [(0, (30, 44, 90)), (.25, (14, 24, 66)), (1, (4, 8, 26))], rng, [(40, 56, 100), (6, 10, 34), (56, 72, 116)], 1000)
    glint = np.zeros((H, W), np.uint8)
    water_glints(glint, rng, 560, HZ + 3, H, 8, 70, 2.0)
    cv = Canvas(W, H)
    K, R = (6, 7, 20, 255), (64, 76, 118, 255)
    warship(cv, 236, 188, 96, K, R, 'merchant', -1)
    warship(cv, 520, 190, 112, K, R, 'merchant', -1)
    warship(cv, 352, 184, 86, K, R, 'dd', -1)
    warship(cv, 120, 181, 70, (12, 14, 32, 255), (44, 54, 92, 255), 'merchant', -1)
    over(img, cv)
    for x0, L, y0 in ((236, 96, 188), (520, 112, 190), (352, 86, 184)): img[y0:y0 + 5, x0:x0 + L] *= .6
    s.background(img, glint, ((255, 250, 205), (46, 62, 112)))
    body, rim, foam = (2, 3, 10), (82, 94, 134), (92, 104, 138)
    s.sprite('dd', [ship_sprite('dd', 210, body, rim, 1, foam)])
    s.sprite('dd2', [ship_sprite('dd', 250, body, rim, 1, foam)])
    s.sprite('dd2s', [ship_sprite('dd', 250, body, rim, 1, None)])
    sk, swl = sink_frames('merchant', 150, (4, 5, 16), (70, 82, 124), 6, 24, 70, -1)
    s.sprite('sink', sk)
    s.sprite('fl', [flash_frame(30, 18)])
    s.sprite('sh', [shell_frame()])
    s.sprite('boom', boom_frames(.9, dark=(18, 18, 28), lit=(110, 110, 128), seed=5))
    s.sprite('bigboom', boom_frames(1.2, dark=(18, 18, 28), lit=(110, 110, 128), seed=9))
    s.sprite('spl', boom_frames(.45, 6, 8, True))
    s.sprite('fire', fire_frames(40, 36, seed=3))
    s.sprite('fire2', fire_frames(56, 48, seed=6))
    s.sprite('smoke', smoke_frames(56, 96, col=(28, 28, 38), lit=(100, 100, 118), seed=4))
    T = ('KERKENNAH, 1941. ÁPRILIS 16.', 'KERKENNAH, 16 APRIL 1941')
    s.text(0, T, ['MÁLTÁRÓL NÉGY BRIT ROMBOLÓ FUT KI', 'EGY TENGELYKONVOJ NYOMÁBAN.'],
           ['FOUR BRITISH DESTROYERS LEAVE MALTA', 'TO HUNT AN AXIS CONVOY.'])
    s.cycle(0, .16)
    sky_ = 220 - swl
    s.act(.04, 2, 'sink', 380, sky_)
    # the destroyers: waterlines 262 and 312
    h1 = int(210 * .42 + 16); h2 = int(250 * .42 + 16)
    y1, y2 = 262 - (h1 - 8), 314 - (h2 - 8)
    s.act(.1, 6, 'dd', -236, y1, 34); s.act(.1, 7, 'dd2', -500, y2, 44)
    xa = lambda t: -236 + 34 * t + 12 + 210 * .78           # forward gun of the first
    xb = lambda t: -500 + 44 * t + 12 + 250 * .78
    def shot(t, gx, gy, tx, ty, hit, sl):
        s.act(t, 10 + sl, 'fl', gx, gy - 9); s.kill(t + .14, 10 + sl); s.snd(t, 'GUN')
        d = .5
        s.act(t + .06, 12 + sl, 'sh', gx + 6, gy - 3, (tx - gx - 6) / d, (ty - gy) / d); s.kill(t + .06 + d, 12 + sl)
        if hit:
            s.act(t + .06 + d, 8 + sl, 'boom', tx - 68, ty - 132, 0, 0, 10, 1); s.snd(t + .06 + d, 'BOOM')
            s.flash(t + .06 + d, (120, 80, 50), .14)
        else:
            s.act(t + .06 + d, 8 + sl, 'spl', tx - 27, ty - 48, 0, 0, 10, 1); s.snd(t + .06 + d, 'SPLASH')
    s.text(4.6, T, ['HAJNALI KÉT ÓRAKOR CSAPNAK LE:', 'ÖT SZÁLLÍTÓ, HÁROM ROMBOLÓ A CÉL.'],
           ['THEY STRIKE AT TWO IN THE MORNING:', 'FIVE TRANSPORTS, THREE DESTROYERS.'])
    shot(4.7, xa(4.7), 242, 470, 196, 0, 0)
    shot(5.5, xa(5.5), 242, 296, 186, 1, 1); s.act(6.3, 0, 'fire', 272, 152, 0, 0, 10); s.act(6.6, 4, 'smoke', 266, 70, 0, 0, 5)
    shot(6.6, xa(6.6), 242, 476, 200, 1, 0); s.act(7.4, 3, 'fire2', 450, 160, 0, 0, 10)
    shot(7.5, xa(7.5), 242, 572, 190, 1, 1); s.act(8.3, 1, 'fire', 556, 156, 0, 0, 10)
    s.act(8.6, 2, 'sink', 380, sky_, 0, 0, 1.25, 2); s.kill(9.8, 3); s.snd(8.8, 'CREAK')
    shot(8.8, xb(8.8), 290, 400, 184, 1, 0)
    s.text(9.8, T, ['A KONVOJ MEGSEMMISÜL, DE A MOHAWK', 'IS ODAVÉSZ. A VADÁSZAT FOLYTATÓDIK.'],
           ['THE CONVOY IS WIPED OUT, BUT MOHAWK', 'IS LOST TOO. THE HUNT GOES ON.'])
    X = -500 + 44 * 10.8
    s.act(10.8, 7, 'dd2s', X, y2)                          # Mohawk stops: torpedoed by the destroyer Tarigo
    s.act(10.8, 14, 'bigboom', X + 12 + 250 * .22 - 90, 314 - 176, 0, 0, 10, 1); s.snd(10.8, 'TORP')
    s.flash(10.8, (150, 90, 60), .18)
    s.act(11.3, 15, 'fire2', X + 12 + 250 * .2 - 28, 314 - 46, 0, 0, 10)
    s.act(11.6, 5, 'smoke', X + 12 + 250 * .2 - 28, 314 - 140, 0, 0, 5)
    s.snd(12.4, 'CREAK')
    s.end(14.6)
    return s


def day_sky(seed, horizon, top=(52, 112, 210), mid=(120, 176, 236), low=(206, 222, 236)):
    img = vgrad(H, W, [(0, top), (horizon / H * .6, mid), (horizon / H, low), (1, low)])
    return img + noise(H, W, 1.6, seed)

def crowd(cv, y0, y1, rng, x0=0, x1=W, cols=None):
    """people on a quay or a bastion: rows of heads and coats, a hat here and there"""
    cols = cols or [(40, 44, 96), (230, 228, 216), (160, 40, 40), (90, 62, 44), (52, 70, 52), (200, 180, 120), (30, 30, 36)]
    for row, yb in enumerate(range(y0, y1, 6)):
        x = x0 + rng.randint(-3, 3)
        while x < x1:
            c = rng.choice(cols); w = rng.randint(7, 10)
            cv.rect(x, yb - 9, x + w, yb + 6, c + (255,))
            cv.rect(x + w - 2, yb - 9, x + w, yb + 6, tuple(int(v * .7) for v in c) + (255,))
            skin = rng.choice(((236, 190, 150), (210, 160, 120), (170, 120, 90)))
            cv.ell(x + 1.5, yb - 16, x + w - 1.5, yb - 8, skin + (255,))
            if rng.random() < .4: cv.rect(x + .5, yb - 17, x + w - .5, yb - 14, rng.choice(((30, 30, 36), (90, 70, 50), (220, 220, 210))) + (255,))
            x += w + rng.randint(0, 3)

def waver_frames(n_people=3, s=1.0, seed=3):
    rng = random.Random(seed)
    ppl = [(rng.choice([(40, 44, 96), (230, 228, 216), (160, 40, 40), (90, 62, 44)]), rng.choice(((236, 190, 150), (210, 160, 120))),
            rng.random() < .5) for _ in range(n_people)]
    out = []
    for k in range(2):
        cv = Canvas(int(18 * n_people * s) + 6, int(34 * s))
        for i, (c, skin, hanky) in enumerate(ppl):
            x = 3 + i * 18 * s; up = (k + i) & 1
            cv.rect(x, 14 * s, x + 10 * s, 34 * s, c + (255,))
            cv.ell(x + 1.5 * s, 6 * s, x + 8.5 * s, 14 * s, skin + (255,))
            ax = x + (9 * s); ay = 15 * s
            hx, hy = (ax + 6 * s, 1 * s) if up else (ax + 9 * s, 7 * s)
            cv.line([(ax, ay), (hx, hy)], c + (255,), 2.4 * s)
            cv.ell(hx - 1.6 * s, hy - 1.6 * s, hx + 1.6 * s, hy + 1.6 * s, skin + (255,))
            if hanky: cv.rect(hx - 1 * s, hy - 6 * s, hx + 4 * s, hy - 1 * s, (250, 250, 250, 255))
        out.append(cv.img())
    return out

def scene_forcek():
    s = Scene(1)
    rng = random.Random(5)
    HZ = 200
    img = day_sky(5, 150)
    for k, (x, y, w, h) in enumerate(((30, 30, 170, 60), (290, 14, 220, 70), (520, 46, 140, 52))): cumulus(img, x, y, w, h, 30 + k)
    wall, shade, light, dark, roof = (226, 194, 130), (168, 132, 84), (252, 232, 176), (84, 66, 58), (60, 110, 70)
    valletta2(img, HZ, rng, wall, shade, light, dark, roof, 48, 7)
    cv = Canvas(W, H)
    dome(cv, 330, HZ - 40, 22, wall, shade, light, dark)
    dome(cv, 120, HZ - 50, 12, wall, shade, light, dark, False)
    cv.rect(596, HZ - 120, 612, HZ - 40, wall + (255,)); cv.rect(607, HZ - 120, 612, HZ - 40, shade + (255,))   # a belfry
    cv.poly([(594, HZ - 120), (604, HZ - 138), (614, HZ - 120)], shade + (255,))
    al = over_a(img, cv); texture(img, al, 6, 9)
    sea_band(img, HZ, [(0, (60, 130, 186)), (.4, (28, 96, 170)), (1, (12, 62, 140))], rng, [(86, 156, 206), (16, 72, 150), (120, 180, 220)], 1300, 6)
    for y in range(HZ, HZ + 26):                                       # the town mirrored in the water
        img[y] = img[y] * .78 + img[2 * HZ - y - 30] * .22
    glint = np.zeros((H, W), np.uint8)
    glint_band(glint, rng, HZ + 4, 312, 3)
    cv = Canvas(W, H)
    QY = 315
    cv.rect(0, QY, W, H, (176, 146, 96, 255)); cv.rect(0, QY, W, QY + 3, (244, 216, 156, 255))
    for x in range(0, W, 46): cv.rect(x, QY + 3, x + 2, H, (128, 100, 66, 255))
    for x in range(20, W, 160):                                         # bollards
        cv.rect(x, QY - 5, x + 8, QY + 1, (50, 46, 46, 255)); cv.ell(x - 1, QY - 8, x + 9, QY - 3, (70, 66, 66, 255))
    crowd(cv, QY + 16, H + 8, rng)
    al = over_a(img, cv); texture(img, al, 5, 11)
    s.background(img, glint, ((255, 255, 236), (70, 146, 204)))
    body, rim, foam = (112, 118, 132), (196, 202, 212), (240, 244, 248)
    s.sprite('ca', [ship_sprite('ca', 250, body, rim, 1, foam)])
    s.sprite('dd', [ship_sprite('dd', 180, body, rim, 1, foam)])
    s.sprite('gull', gull_frames(1.2))
    s.sprite('union', ensign_frames(2, 40, 22, 'union'))
    s.sprite('ens', ensign_frames(2, 40, 22, 'white'))
    s.sprite('wave', waver_frames(3, 1.0, 3)); s.sprite('wave2', waver_frames(4, 1.0, 8))
    T = ('MÁLTA, 1941. OKTÓBER 21.', 'MALTA, 21 OCTOBER 1941')
    s.text(0, T, ['BEFUT A FORCE K: AZ AURORA, A PENELOPE,', 'A LANCE ÉS A LIVELY.'],
           ['FORCE K ARRIVES: AURORA, PENELOPE,', 'LANCE AND LIVELY.'])
    s.cycle(0, .2)
    s.act(.04, 0, 'union', 60, HZ - 112, 0, 0, 5); s.act(.12, 1, 'ens', 560, HZ - 104, 0, 0, 4)
    hd = int(180 * .42 + 16); hc = int(250 * .42 + 16)
    yd, yc = 287 - (hd - 8), 300 - (hc - 8)
    s.act(.04, 2, 'dd', 88, yd, 56); s.act(10.6, 3, 'dd', -210, yd, 60)
    s.act(.1, 4, 'ca', -290, yc, 56); s.act(5.4, 5, 'ca', -290, yc + 2, 56)
    for i, (x, y, v) in enumerate(((-40, 56, 52), (-104, 78, 56), (660, 40, -44))):
        s.act(.2 + i * .1, 9 + i, 'gull', x, y, v, 1, 5 - i)
    for i, x in enumerate((30, 190, 350, 500)):
        s.act(.1 + i * .06, 12 + i, 'wave' if i % 2 else 'wave2', x, QY + 2, 0, 0, 4 + i % 2)
    for t in (1.4, 6.4, 11.4): s.snd(t, 'BELL')
    s.text(4.8, T, ['KÉT CIRKÁLÓ, KÉT ROMBOLÓ. A CÉLJUK A', 'LÍBIAI UTÁNPÓTLÁS ELVÁGÁSA.'],
           ['TWO CRUISERS, TWO DESTROYERS. THEIR JOB:', 'TO CUT THE SUPPLY LINE TO LIBYA.'])
    s.text(9.8, T, ['A FLOTTILLA TÖBBÉ NINCS EGYEDÜL', 'A TENGEREN.'], ['THE FLOTILLA IS NO LONGER ALONE', 'AT SEA.'])
    s.end(14.6)
    return s


def smoke_column(img, x, ybase, height, width, seed, dark=(54, 50, 58), lit=(150, 140, 146), lean=40):
    """a tall standing smoke plume baked into a picture (a burning town)"""
    w, h = int(width * 3 + abs(lean) + 20), int(height)
    rng = random.Random(seed)
    blobs = []
    for j in range(int(height / 7)):
        f = j / (height / 7)
        r = width * (.35 + .9 * f) * rng.uniform(.8, 1.2) / 2
        blobs.append((w * .3 + lean * f * f + rng.uniform(-4, 4) * (1 + 2 * f), h - 4 - f * (h - r - 4), r))
    im = smoke_render(w, h, blobs, seed, 0, 0, 0, dark, lit)
    a = np.asarray(im).astype(float)
    al = np.asarray(Image.fromarray(a[:, :, 3].astype(np.uint8), 'L').filter(ImageFilter.GaussianBlur(.8))).astype(float)[:, :, None] / 255
    x0, y0 = int(x - w * .3), int(ybase - h)
    xs0, ys0 = max(0, x0), max(0, y0)
    xs1, ys1 = min(W, x0 + w), min(H, y0 + h)
    img[ys0:ys1, xs0:xs1] = img[ys0:ys1, xs0:xs1] * (1 - al[ys0 - y0:ys1 - y0, xs0 - x0:xs1 - x0]) + a[ys0 - y0:ys1 - y0, xs0 - x0:xs1 - x0, :3] * al[ys0 - y0:ys1 - y0, xs0 - x0:xs1 - x0]

def scene_siege():
    s = Scene(2)
    rng = random.Random(21)
    HZ = 241
    img = vgrad(H, W, [(0, (70, 80, 120)), (.3, (128, 118, 130)), (.5, (206, 150, 110)), (1, (206, 150, 110))]) + noise(H, W, 1.8, 21)
    for k, (x, y, w, h) in enumerate(((10, 30, 220, 56), (330, 16, 240, 60), (190, 70, 170, 40))):
        cumulus(img, x, y, w, h, 60 + k, (176, 162, 160), (92, 88, 106))
    wall, shade, light, dark, roof = (196, 156, 104), (118, 86, 60), (236, 200, 144), (60, 44, 44), (110, 70, 50)
    valletta2(img, HZ, rng, wall, shade, light, dark, roof, 44, 23)
    cv = Canvas(W, H)
    dome(cv, 420, HZ - 36, 18, wall, shade, light, dark)
    for x, w_ in ((190, 54), (486, 60)):                                  # bombed-out houses
        cv.poly([(x, HZ - 28), (x, HZ - 70), (x + 10, HZ - 60), (x + 18, HZ - 84), (x + 30, HZ - 58), (x + 40, HZ - 66), (x + w_, HZ - 46), (x + w_, HZ - 28)], (120, 90, 64, 255))
        for wx, wy in ((x + 8, HZ - 54), (x + 28, HZ - 48), (x + 40, HZ - 44)): cv.rect(wx, wy, wx + 7, wy + 9, (34, 24, 26, 255))
        for j in range(10): cv.ell(x - 6 + j * 7, HZ - 34 - rng.random() * 4, x + 4 + j * 7, HZ - 26, (140, 110, 80, 255))   # rubble
    al = over_a(img, cv); texture(img, al, 7, 24)
    smoke_column(img, 160, HZ - 50, 190, 46, 3, lean=60)
    smoke_column(img, 500, HZ - 44, 220, 52, 4, lean=80)
    sea_band(img, HZ, [(0, (78, 96, 112)), (.4, (44, 64, 92)), (1, (24, 36, 60))], rng, [(104, 114, 124), (30, 44, 70), (130, 130, 136)], 900, 25)
    glint = np.zeros((H, W), np.uint8)
    glint_band(glint, rng, HZ + 4, H, 1.2, 240, W)
    # the gun pit in front: sandbags, a 3.7-inch AA gun and its crew
    cv = Canvas(W, H)
    def Y(y): return y * H / 304
    cv.poly([(0, H), (0, Y(250)), (60, Y(244)), (170, Y(244)), (210, Y(262)), (240, H)], (74, 60, 46, 255))
    for row in range(3):
        for j in range(18):
            x = j * 13 - 4 + (row & 1) * 6; y = Y(248) + row * 7 + rng.randint(-1, 1)
            if x > 205 + row * 6: continue
            cv.ell(x - 1, y - 5, x + 15, y + 5, (122, 100, 70, 255)); cv.ell(x + 1, y - 4, x + 11, y - 1, (160, 136, 98, 255))
    K, KL = (32, 34, 30, 255), (84, 88, 74, 255)
    cv.poly([(92, Y(252)), (100, Y(232)), (138, Y(232)), (146, Y(252))], K)        # mounting
    cv.poly([(104, Y(236)), (112, Y(214)), (136, Y(222)), (128, Y(240))], K)
    cv.line([(118, Y(226)), (182, Y(180))], K, 7); cv.line([(122, Y(222)), (182, Y(179))], KL, 1.5)   # barrel
    cv.line([(176, Y(184)), (188, Y(176))], K, 10)                                  # muzzle
    for x, y in ((66, Y(228)), (82, Y(232)), (152, Y(230))):                         # crew in tin hats
        cv.rect(x, y, x + 12, y + 26, (70, 66, 46, 255)); cv.rect(x + 9, y, x + 12, y + 26, (50, 46, 32, 255))
        cv.ell(x + 2, y - 9, x + 10, y + 1, (200, 150, 110, 255)); cv.ell(x - 3, y - 11, x + 15, y - 5, (60, 64, 50, 255))
    al = over_a(img, cv); texture(img, al, 6, 26)
    s.background(img, glint, ((236, 222, 200), (64, 86, 112)))
    B, BL, BD = (52, 54, 58), (120, 124, 130), (20, 20, 24)
    s.sprite('ju', plane_frames('ju88', .8, B, BL, BD))
    s.sprite('st', plane_frames('stuka', .75, B, BL, BD, 1, 2, 38))
    s.sprite('st2', plane_frames('stuka', .75, B, BL, BD, 1, 2, -18))
    bc = Canvas(10, 18); bc.ell(1, 1, 9, 15, (30, 30, 34, 255)); bc.rect(3, 13, 7, 18, (60, 60, 64, 255)); s.sprite('bomb', [bc.img()])
    s.sprite('boom', boom_frames(1.0, seed=6))
    s.sprite('fire', fire_frames(44, 40, seed=12))
    s.sprite('puff', puff_frames(col=(56, 52, 56), lit=(150, 144, 146)))
    s.sprite('mz', [flash_frame(44, 30)])
    s.sprite('spl', boom_frames(.5, 6, 8, True))
    T = ('MÁLTA, 1942. FEBRUÁR', 'MALTA, FEBRUARY 1942')
    s.text(0, T, ['A LUFTWAFFE SZICÍLIÁBÓL TÁMAD. CSAK', 'JANUÁRBAN 263 LÉGITÁMADÁS ÉRTE MÁLTÁT.'],
           ['THE LUFTWAFFE STRIKES FROM SICILY:', '263 AIR RAIDS ON MALTA IN JANUARY ALONE.'])
    s.cycle(0, .2); s.snd(.2, 'KLAXON')
    s.act(.05, 14, 'fire', 450, HZ - 74, 0, 0, 10)
    for i, (x, y) in enumerate(((-64, 20), (-130, 40), (-190, 16))): s.act(.1, i, 'ju', x, y, 76, .8, 12)
    s.snd(.6, 'PLANE')
    def gun(t, x, y):
        s.act(t, 13, 'mz', 176, Y(180) - 22); s.kill(t + .12, 13); s.snd(t, 'GUN', -60)
        s.act(t + .5, 11 + int(t * 2) % 2, 'puff', x, y, 4, 3, 6, 1)
    for t, x, y in ((1.6, 80, 44), (2.6, 240, 20), (3.6, 176, 60), (5.0, 368, 50), (6.4, 280, 24), (7.8, 440, 70), (9.2, 320, 56), (10.8, 480, 28), (12.4, 400, 56)):
        gun(t, x, y)
    def bomb(t, x, y0, ty, sl, water=0):
        d = (ty - y0) / 144
        s.act(t, sl, 'bomb', x, y0, 36, 144); s.kill(t + d, sl); X = x + 36 * d
        if water:
            s.act(t + d, sl, 'spl', X - 27, ty - 48, 0, 0, 10, 1); s.snd(t + d, 'SPLASH')
        else:
            s.act(t + d, sl, 'boom', X - 75, ty - 146, 0, 0, 10, 1); s.snd(t + d, 'BOMB'); s.flash(t + d, (120, 90, 50), .12)
    bomb(3.0, 176, 44, HZ - 40, 4); bomb(3.5, 248, 46, 270, 5, 1); bomb(4.2, 336, 42, HZ - 42, 6)
    s.act(5.3, 15, 'fire', 352, HZ - 66, 0, 0, 10)
    s.text(4.8, T, ['A LÉGVÉDELEM ÉJJEL-NAPPAL TÜZEL,', 'DE A KIKÖTŐ IS ÉG.'], ['THE GUNS FIRE DAY AND NIGHT,', 'BUT THE HARBOUR IS BURNING.'])
    for t, x, sl, ty, w_ in ((5.6, 160, 8, HZ - 40, 0), (7.4, 336, 9, 290, 1), (9.0, 56, 8, HZ - 44, 0)):
        s.act(t, sl, 'st', x, 0, 104, 74); s.snd(t, 'PLANE')
        s.act(t + 1.35, sl, 'st2', x + 140, 100, 176, -46); s.kill(t + 3.4, sl)
        bomb(t + 1.35, x + 168, 144, ty, 4 + sl - 8, w_)
    s.act(9.6, 7, 'fire', 160, HZ - 70, 0, 0, 10)
    s.text(9.8, T, ['A SZIGET KITART.', 'ÖN ÚJRA KIFUT.'], ['THE ISLAND HOLDS OUT.', 'YOU PUT TO SEA AGAIN.'])
    s.end(14.4)
    return s


def scene_convoys():
    s = Scene(2)
    rng = random.Random(8)
    HZ = 162
    img = day_sky(8, HZ, (40, 104, 214), (110, 172, 238), (212, 226, 236))
    for k, (x, y, w, h) in enumerate(((0, 50, 190, 56), (250, 20, 230, 66), (480, 64, 170, 52))): cumulus(img, x, y, w, h, 80 + k)
    sea_band(img, HZ, [(0, (76, 150, 198)), (.3, (28, 102, 176)), (1, (10, 60, 140))], rng, [(96, 166, 212), (14, 74, 150), (130, 190, 226)], 1600, 9)
    glint = np.zeros((H, W), np.uint8)
    glint_band(glint, rng, HZ + 3, H, 2.6)
    cv = Canvas(W, H)
    for x, L, kn in ((24, 76, 'merchant'), (150, 64, 'tan'), (540, 70, 'merchant'), (420, 40, 'dd')):
        warship(cv, x, HZ + 7, L, (96, 112, 136, 255), (150, 166, 184, 255), kn, 1)
    over(img, cv)
    s.background(img, glint, ((255, 255, 236), (64, 146, 204)))
    body, rim, foam = (104, 110, 124), (186, 192, 204), (240, 244, 248)
    s.sprite('mer', [ship_sprite('merchant', 150, (52, 50, 54), (150, 146, 140), 1, foam, upper=(214, 204, 180))])
    s.sprite('tan', [ship_sprite('tan', 220, (46, 48, 54), (150, 150, 156), 1, foam, upper=(200, 196, 186))])
    s.sprite('dd', [ship_sprite('dd', 160, body, rim, 1, foam)])
    s.sprite('sm', plane_frames('sm79', .95, (128, 124, 92), (200, 196, 160), (50, 50, 40), -1, 2, 0, True))
    s.sprite('far', [plane_frames('ju88', .36, (60, 66, 84), (110, 120, 140), (40, 44, 60), -1, 1)[0]])
    s.sprite('fleet', [ship_sprite('bb', 110, (92, 104, 126), (130, 142, 162), -1, None)])
    s.sprite('spl', boom_frames(.6, 6, 8, True))
    s.sprite('boom', boom_frames(.8, seed=7))
    s.sprite('puff', puff_frames(col=(56, 54, 60), lit=(160, 156, 160)))
    s.sprite('fire', fire_frames(36, 32, seed=14))
    s.sprite('smoke', smoke_frames(50, 90, col=(46, 44, 50), lit=(150, 146, 150), seed=8))
    s.sprite('gf', [flash_frame(26, 12, (255, 190, 80))])
    T = ('FÖLDKÖZI-TENGER, 1942. JÚNIUS', 'MEDITERRANEAN, JUNE 1942')
    s.text(0, T, ['MÁLTA ÉHEZIK. KÉT KONVOJ INDUL:', 'GIBRALTÁRBÓL ÉS ALEXANDRIÁBÓL.'],
           ['MALTA IS STARVING. TWO CONVOYS SAIL:', 'FROM GIBRALTAR AND FROM ALEXANDRIA.'])
    s.cycle(0, .2)
    hm, ht, hd = int(150 * .42 + 16), int(220 * .42 + 16), int(160 * .42 + 16)
    s.act(.05, 3, 'mer', 250, 214 - (hm - 8), 6.4); s.act(.05, 5, 'tan', 20, 280 - (ht - 8), 9.6); s.act(.05, 7, 'dd', 330, 334 - (hd - 8), 13.6)
    s.snd(.4, 'BELL')
    s.text(4.8, T, ['OLASZ ÉS NÉMET GÉPEK TÁMADNAK,', 'AZ OLASZ CSATAFLOTTA IS KIFUT.'],
           ['ITALIAN AND GERMAN AIRCRAFT ATTACK, AND', 'THE ITALIAN BATTLE FLEET PUTS TO SEA.'])
    for i, (x, y) in enumerate(((648, 30), (704, 50), (760, 26))): s.act(3.4, i, 'far', x, y, -88)
    for t, x, y in ((4.4, 520, 26), (5.0, 432, 56), (5.8, 384, 20), (6.6, 280, 52), (7.6, 200, 30), (9.0, 120, 46)):
        s.act(t, 9 + int(t * 5) % 2, 'puff', x, y, 4, 3, 6, 1); s.snd(t, 'GUN')
    for t, x, y, sl in ((5.9, 200, 200, 11), (6.3, 264, 262, 12), (6.9, 520, 236, 11), (8.6, 80, 290, 12)):
        s.act(t, sl, 'spl', x - 36, y - 60, 0, 0, 10, 1); s.snd(t, 'SPLASH')
    s.act(6.2, 13, 'sm', 660, 96, -176, 1.4, 14); s.snd(6.2, 'PLANE'); s.act(8.3, 14, 'sm', 660, 118, -192, -3, 14); s.snd(8.3, 'PLANE')
    X = 250 + 6.4 * 7.9 + 12 + 150 * .45
    s.act(7.9, 15, 'boom', X - 60, 214 - 112, 6.4, 0, 10, 1); s.snd(7.9, 'BOOM'); s.flash(7.9, (150, 120, 80), .12)
    s.act(8.3, 4, 'fire', X - 18 + 6.4 * .4, 214 - 32, 6.4, 0, 10)
    s.act(8.8, 6, 'smoke', X - 22 + 6.4 * .9, 214 - 118, 6.4, 0, 5)
    s.text(9.8, T, ['HA A FLOTTA ELÉRI A KONVOJT, VÉGE.', 'VALAKINEK MEG KELL TALÁLNIA.'],
           ['IF THE FLEET REACHES THE CONVOY, IT IS', 'OVER. SOMEBODY HAS TO FIND IT.'])
    hf = int(110 * .42 + 16)
    for i, x in enumerate((640, 744)): s.act(9.6, i, 'fleet', x, HZ + 4 - (hf - 8) - i, -40)
    for t, i in ((11.6, 0), (12.3, 1), (13.0, 0), (13.6, 1)):
        s.act(t, 2, 'gf', (640, 744)[i] - 40 * (t - 9.6) - 12, HZ - 24); s.kill(t + .16, 2); s.snd(t, 'FAR')
    s.act(12.6, 11, 'spl', 436, 160, 0, 0, 10, 1); s.act(13.3, 12, 'spl', 244, 120, 0, 0, 10, 1)
    s.end(14.6)
    return s


def scene_alamein():
    s = Scene(2)
    rng = random.Random(31)
    HZ = 213
    img = vgrad(H, W, [(0, (4, 4, 40)), (.3, (14, 14, 70)), (.5, (44, 34, 84)), (.6, (96, 60, 84)), (1, (96, 60, 84))]) + noise(H, W, 1.8, 31)
    stars(img, 170, 170, 33)
    moon(img, 90, 50, 20)
    clouds(img, [(200, 60, 140, 8), (420, 90, 160, 9)], (90, 84, 120), (24, 20, 50), 32)
    def ridge(d):
        d.polygon([(0, HZ + 1), (0, HZ - 9), (120, HZ - 16), (260, HZ - 6), (400, HZ - 18), (560, HZ - 8), (640, HZ - 14), (640, HZ + 1)], fill=(26, 20, 46, 255))
    soft_layer(img, ridge, .6)
    img[HZ:] = vgrad(H - HZ, W, [(0, (90, 64, 70)), (.4, (70, 50, 54)), (1, (30, 22, 30))]) + noise(H - HZ, W, 3, 34)
    cv = Canvas(W, H)
    for y in range(HZ + 4, H, 5):
        for _ in range(8):
            x = rng.randrange(W); w_ = rng.randrange(20, 100) * (y - HZ + 20) / 120
            cv.ell(x, y, x + w_, y + 2.5, rng.choice(((118, 88, 82, 140), (46, 32, 40, 160))))
    for _ in range(40):                                                        # camel-thorn scrub
        x, y = rng.randrange(W), rng.randrange(HZ + 6, H - 4); z = (y - HZ) / 60 + .5
        for a in range(5):
            cv.line([(x, y), (x + (a - 2) * 3 * z, y - (4 + rng.random() * 4) * z)], (24, 18, 26, 255), .9)
    al = over_a(img, cv)
    cv = Canvas(W, H)
    K, HL = (6, 5, 10, 255), (120, 90, 88, 255)
    guns = ((70, 286, 1.05), (270, 306, 1.25), (470, 334, 1.5))
    def man(q, x, pose, K, HL):
        """a gunner in silhouette; pose 0 standing, 1 kneeling, 2 carrying a shell"""
        if pose == 1:
            cv.poly(q([(x - 3, 0), (x + 9, 0), (x + 10, -8), (x + 2, -10)]), K)                 # bent legs
            cv.poly(q([(x - 1, -9), (x + 7, -10), (x + 6, -24), (x - 2, -22)]), K)              # torso
            hy = -24
        else:
            cv.poly(q([(x - 1, 0), (x + 2, 0), (x + 3, -14), (x + 6, 0), (x + 9, 0), (x + 7, -16)]), K)   # legs
            cv.poly(q([(x - 1, -15), (x + 8, -15), (x + 8, -30), (x, -30)]), K)                   # torso
            hy = -30
        cv.ell(*q([(x + .5, hy - 8)])[0], *q([(x + 7, hy + 1)])[0], K)                           # head
        cv.ell(*q([(x - 3, hy - 9)])[0], *q([(x + 11, hy - 4.5)])[0], K)                         # tin hat brim
        cv.poly(q([(x - 3, hy - 6.5), (x + 11, hy - 7), (x + 11, hy - 5.5), (x - 3, hy - 5)]), HL)  # moonlit brim
        if pose == 2:
            cv.line(q([(x + 7, hy + 6), (x + 16, hy + 2)]), K, 2.4 * q([(1, 0)])[0][0] / max(1, q([(1, 0)])[0][0]))
            cv.poly(q([(x + 12, hy - 1), (x + 24, hy - 3), (x + 24, hy + 1), (x + 12, hy + 3)]), (60, 50, 46, 255))
        else:
            cv.line(q([(x + 7, hy + 6), (x + 12, hy + 14)]), K, 2.2)
    for gx, gy, g in guns:                                                    # 25-pounders and their crews, against the flashes
        q = lambda pts: [(gx + a * g, gy + b * g) for a, b in pts]
        cv.ell(*q([(-26, -4)])[0], *q([(30, 5)])[0], (40, 30, 36, 255))            # firing platform
        cv.poly(q([(-70, 2), (-8, -10), (-4, -4), (-68, 6)]), K)                    # box trail
        cv.poly(q([(-74, 0), (-66, 0), (-66, 6), (-74, 6)]), K)
        cv.poly(q([(4, -30), (12, -30), (16, -2), (6, -2)]), K)                     # shield
        cv.poly(q([(5, -30), (12, -30), (12, -28), (5, -28)]), HL)
        cv.line(q([(-6, -14), (58, -34)]), K, 5 * g)                                # barrel
        cv.line(q([(-4, -17), (56, -36)]), HL, .9 * g)
        cv.poly(q([(54, -38), (62, -40), (64, -32), (56, -30)]), K)                 # muzzle brake
        for wx in (-6, 6):                                                          # the two wheels
            cv.ell(*q([(wx - 12, -22)])[0], *q([(wx + 12, 2)])[0], K)
            cv.ell(*q([(wx - 9, -19)])[0], *q([(wx + 9, -1)])[0], (34, 26, 30, 255))
            cv.ell(*q([(wx - 3, -13)])[0], *q([(wx + 3, -7)])[0], K)
            cv.line(q([(wx - 10, -18), (wx - 6, -21)]), HL, 1)
        man(q, -36, 1, K, HL); man(q, -58, 2, K, HL); man(q, 22, 0, K, HL)
        for j in range(3): cv.poly(q([(-96 - 10 * j, -6), (-88 - 10 * j, -6), (-88 - 10 * j, 2), (-96 - 10 * j, 2)]), (52, 42, 40, 255))   # shell boxes
    over(img, cv)
    s.background(img)
    for i, (gx, gy, g) in enumerate(guns):
        fr = []
        for k in range(3):
            w_, h_ = int(70 * g), int(44 * g)
            c = Canvas(w_, h_); z = (1, .75, .45)[k]
            c.poly([(0, h_ * .7), (w_ * .5 * z, h_ * .1), (w_ * .62 * z, h_ * .35), (w_ * z, h_ * .2), (w_ * .75 * z, h_ * .5), (w_ * .95 * z, h_ * .8), (w_ * .45 * z, h_ * .82)],
                   ((255, 180, 60), (240, 90, 20), (150, 50, 20))[k] + (255,))
            c.ell(2, h_ * .32, w_ * .5 * z, h_ * .82, ((255, 255, 220), (255, 200, 90), (220, 110, 40))[k] + (255,))
            fr.append(c.img())
        s.sprite('mz%d' % i, fr)
    hb = []
    for k in range(4):
        c = Canvas(64, 30); r = (8, 22, 16, 10)[k]
        c.poly([(32 - r, 30), (32 - r * .6, 30 - r * .7), (32, 30 - r), (32 + r * .7, 30 - r * .6), (32 + r, 30)], ((255, 250, 220), (255, 170, 60), (190, 70, 30), (90, 50, 50))[k] + (255,))
        hb.append(c.img())
    s.sprite('hb', hb)
    s.sprite('tank', tank_frames(.8, (20, 16, 24), (80, 62, 66), (6, 6, 10), 'crusader'))
    s.sprite('tank2', tank_frames(.9, (18, 14, 22), (76, 58, 62), (6, 6, 10), 'grant'))
    s.sprite('inf', walker_frames(4, .8, (16, 12, 18), (70, 54, 58), (6, 6, 10), 22, False, True))
    T = ('EL ALAMEIN, 1942. OKTÓBER 23.', 'EL ALAMEIN, 23 OCTOBER 1942')
    s.text(0, T, ['21 ÓRA 40. A SIVATAGI ÉJSZAKÁBAN', 'EGYSZERRE SZÓLAL MEG AZ ÖSSZES ÁGYÚ.'],
           ['9.40 P.M. IN THE DESERT NIGHT', 'ALL THE GUNS OPEN FIRE AT ONCE.'])
    t = 1.6; n = 0
    pos = [(gx + 62 * g, gy - 36 * g - 22 * g) for gx, gy, g in guns]
    while t < 13.2:
        i = (0, 2, 1)[n % 3]
        s.act(t, 12 + i, 'mz%d' % i, pos[i][0], pos[i][1], 0, 0, 12, 1); s.snd(t, 'GUN' if n % 2 else 'BOMB')
        if n % 2 == 0: s.flash(t, (160, 90, 50), .12)
        s.act(t + .3, 0 + n % 4, 'hb', rng.randrange(10, 600), HZ - 30, 0, 0, 9, 1)
        if n % 2: s.act(t + .4, 4 + n % 3, 'hb', rng.randrange(10, 600), HZ - 28, 0, 0, 8, 1)
        t += (.54, .38, .62)[n % 3]; n += 1
    s.text(4.8, T, ['MONTGOMERY 8. HADSEREGE TÁMAD.', 'ROMMELNEK ÜZEMANYAG KELL ÉS LŐSZER.'],
           ["MONTGOMERY'S 8TH ARMY ATTACKS.", 'ROMMEL NEEDS FUEL AND AMMUNITION.'])
    s.act(4.9, 8, 'tank', -80, HZ - 18, 50, 0, 8); s.act(6.8, 9, 'tank2', -90, HZ - 12, 50, 0, 8)
    s.act(8.4, 10, 'inf', -90, HZ + 2, 30, 0, 5); s.act(9.8, 11, 'inf', -90, HZ - 6, 30, 0, 5)
    s.snd(5.2, 'FAR'); s.snd(7.2, 'FAR')
    s.text(9.8, T, ['AMIT MI ELSÜLLYESZTÜNK, AZ SOHA', 'NEM ÉR EL A FRONTIG.'], ['WHAT WE SINK', 'NEVER REACHES THE FRONT.'])
    s.end(14.4)
    return s


def palm(cv, x, y, h, rng):
    trunk = (110, 82, 58, 255); dk = (78, 56, 40, 255)
    pts = [(x - 4, y), (x + 1, y - h * .5), (x + 3 + h * .06, y - h), (x + 7 + h * .06, y - h), (x + 6, y - h * .5), (x + 4, y)]
    cv.poly(pts, trunk)
    for j in range(int(h / 6)): cv.line([(x - 3 + j * .25, y - j * 6), (x + 5 + j * .3, y - j * 6 - 1)], dk, .8)
    cx, cy = x + 5 + h * .06, y - h - 2
    for a in range(0, 360, 30):
        ca, sa = math.cos(math.radians(a)), math.sin(math.radians(a))
        L = rng.uniform(30, 44)
        col = (46, 112, 58, 255) if a % 60 else (30, 82, 46, 255)
        tip = (cx + ca * L, cy + abs(sa) * 6 + (14 if abs(ca) > .5 else 4) + sa * 5)
        mid = (cx + ca * L * .55, cy - 6 + sa * 6)
        cv.poly([(cx, cy), mid, tip, (mid[0], mid[1] + 5)], col)
    cv.ell(cx - 4, cy - 2, cx + 4, cy + 5, (120, 80, 40, 255))

def scene_tunis():
    s = Scene(1)
    rng = random.Random(17)
    HZ = 139
    img = day_sky(17, HZ, (52, 120, 220), (130, 186, 236), (228, 222, 204))
    cumulus(img, 410, 14, 200, 56, 91); cumulus(img, 20, 40, 150, 44, 92)
    def mtn(d):
        d.polygon([(0, HZ + 2), (0, HZ - 14), (90, HZ - 32), (150, HZ - 54), (200, HZ - 28), (270, HZ - 40), (330, HZ - 18), (420, HZ - 10), (420, HZ + 2)], fill=(128, 128, 160, 255))
        d.polygon([(150, HZ - 54), (200, HZ - 28), (180, HZ - 14), (140, HZ - 22)], fill=(100, 100, 142, 255))
    soft_layer(img, mtn, .7)
    img[HZ:HZ + 36] = vgrad(36, W, [(0, (70, 154, 204)), (1, (34, 112, 180))]) + noise(36, W, 2, 18)   # the bay
    glint = np.zeros((H, W), np.uint8)
    glint_band(glint, rng, HZ + 2, HZ + 34, 2.4, 0, 300)
    # the white town
    cv = Canvas(W, H)
    WT, SH, DK = (246, 242, 228), (186, 180, 184), (70, 70, 90)
    x = 250
    while x < W:
        bw = rng.choice((30, 38, 50)); hh = rng.choice((26, 34, 44, 52))
        cv.rect(x, 181 - hh, x + bw, 190, WT + (255,)); cv.rect(x + bw - 8, 181 - hh, x + bw, 190, SH + (255,))
        cv.rect(x - 1, 181 - hh, x + bw + 1, 183 - hh, (255, 255, 255, 255))
        for wx in range(x + 6, x + bw - 12, 11):
            for wy in range(188 - hh, 172, 12):
                cv.rect(wx, wy, wx + 4, wy + 6, rng.choice((DK, (40, 90, 160))) + (255,))
        x += bw + rng.choice((-4, 0, 4))
    for mx, h_ in ((340, 110), (520, 122)):                                    # minarets
        cv.rect(mx, 186 - h_, mx + 22, 186, (236, 216, 172, 255)); cv.rect(mx + 16, 186 - h_, mx + 22, 186, (180, 150, 120, 255))
        cv.rect(mx - 4, 186 - h_, mx + 26, 190 - h_, WT + (255,)); cv.rect(mx + 6, 170 - h_, mx + 16, 186 - h_, WT + (255,))
        cv.poly([(mx + 4, 170 - h_), (mx + 11, 158 - h_), (mx + 18, 170 - h_)], (60, 130, 90, 255))
        for wy in (196 - h_, 212 - h_): cv.rect(mx + 8, wy, mx + 12, wy + 8, DK + (255,))
    cv.ell(410, 106, 462, 150, (232, 232, 226, 255)); cv.ell(414, 108, 440, 134, (255, 255, 250, 255)); cv.rect(410, 130, 462, 186, WT + (255,))
    cv.rect(434, 96, 438, 108, (200, 160, 60, 255))
    al = over_a(img, cv); texture(img, al, 4, 19)
    img[174:] = vgrad(H - 174, W, [(0, (216, 182, 128)), (.5, (200, 160, 106)), (1, (160, 122, 80))]) + noise(H - 174, W, 3, 20)
    cv = Canvas(W, H)
    cv.poly([(0, H), (0, 262), (W, 238), (W, 296), (0, 336)], (182, 148, 102, 255))       # the road
    cv.poly([(0, 262), (W, 238), (W, 240), (0, 264)], (150, 118, 80, 255))
    for y in range(180, H, 6):
        for _ in range(6):
            x = rng.randrange(W); w_ = rng.randrange(16, 70)
            cv.ell(x, y, x + w_, y + 3, rng.choice(((236, 202, 148, 150), (150, 116, 76, 150))))
    for px_, py, h_ in ((36, 250, 120), (92, 228, 86), (606, 250, 110)): palm(cv, px_, py, h_, rng)
    al = over_a(img, cv)
    s.background(img, glint, ((250, 255, 240), (60, 150, 205)))
    s.sprite('tank', tank_frames(1.15, (150, 140, 104), (204, 196, 160), (60, 56, 44), 'grant'))
    s.sprite('pow', walker_frames(5, 1.05, (150, 140, 100), (190, 180, 140), (60, 56, 40), 21, False, False, seed=2))
    s.sprite('powf', walker_frames(4, 1.05, (150, 140, 100), (190, 180, 140), (60, 56, 40), 21, True, False, seed=5))
    s.sprite('tommy', walker_frames(1, 1.1, (120, 110, 70), (170, 160, 120), (50, 50, 34), 24, False, True, seed=7))
    s.sprite('smoke', smoke_frames(60, 110, col=(48, 46, 52), lit=(160, 154, 156), seed=17))
    s.sprite('fire', fire_frames(34, 28, seed=18))
    s.sprite('boat', [ship_sprite('merchant', 70, (60, 58, 62), (160, 156, 150), -1, (240, 244, 248), upper=(214, 206, 186))])
    s.sprite('flag', ensign_frames(2, 36, 20, 'union'))
    s.sprite('hur', [plane_frames('hurricane', .55, (84, 90, 70), (150, 156, 130), (40, 44, 34))[k] for k in (0, 1)])
    T = ('TUNISZ, 1943. MÁJUS', 'TUNIS, MAY 1943')
    s.text(0, T, ['MÁJUS 7-ÉN ELESIK TUNISZ. AFRIKÁBAN', 'VÉGE FELÉ JÁR A HÁBORÚ.'],
           ['TUNIS FALLS ON 7 MAY. THE WAR', 'IN AFRICA IS NEARING ITS END.'])
    s.cycle(0, .2)
    s.act(.04, 0, 'smoke', 264, 30, 0, 0, 5); s.act(.04, 1, 'fire', 274, 116, 0, 0, 10); s.act(.04, 2, 'flag', 526, 186 - 122 - 30, 0, 0, 5)
    s.act(.1, 6, 'tank', -120, 196, 60, -.8, 8); s.act(2.6, 7, 'tank', -120, 206, 60, -.8, 8); s.snd(.4, 'FAR'); s.snd(3.4, 'FAR')
    s.text(4.8, T, ['A TENGELY CSAPATAI A TENGERHEZ', 'SZORULVA TESZIK LE A FEGYVERT.'],
           ['WITH THEIR BACKS TO THE SEA, THE AXIS', 'TROOPS LAY DOWN THEIR ARMS.'])
    s.act(5.0, 9, 'powf', -100, 256, 34, -.5, 5); s.act(5.0, 10, 'pow', -220, 262, 34, -.5, 5); s.act(5.0, 11, 'pow', -340, 266, 34, -.5, 4)
    s.act(5.4, 12, 'tommy', -40, 276, 34, -.5, 5)
    for i, (x, y) in enumerate(((-56, 24), (-112, 44), (-176, 20))): s.act(6.2, 3 + i, 'hur', x, y, 120)
    s.snd(6.2, 'PLANE')
    s.text(9.8, T, ['AKI TUD, HAJÓN MENEKÜL SZICÍLIÁBA.', 'ŐKET KELL MEGÁLLÍTANI.'], ['WHOEVER CAN FLEES BY SHIP TO SICILY.', 'THEY MUST BE STOPPED.'])
    hb = int(70 * .42 + 16)
    s.act(9.4, 14, 'boat', 176, HZ + 18 - (hb - 8), -18); s.act(9.4, 15, 'boat', 80, HZ + 26 - (hb - 8), -18); s.snd(10.2, 'BELL')
    s.end(14.4)
    return s


def usub(L, body=(40, 44, 52), rim=(150, 154, 168), crew=True):
    """a U-class submarine coming home, bow to the right: crew on the casing, the Jolly Roger up"""
    k = L / 200.0
    w, h = int(L + 30), int(L * .42 + 20)
    cv = Canvas(w, h)
    wl = h - 10
    def q(pts): return [(12 + a * k, wl - b * k) for a, b in pts]
    P = lambda pts, c: cv.poly(q(pts), c + (255,))
    P([(2, 1), (10, 6), (40, 7.5), (170, 7.5), (198, 5), (200, 1), (196, -1), (6, -1)], body)          # hull above water
    P([(10, 6), (40, 7.5), (170, 7.5), (198, 5), (198, 6), (170, 8.8), (40, 8.8), (10, 7.2)], rim)
    P([(84, 7.5), (88, 26), (118, 26), (124, 7.5)], body)                                               # conning tower
    P([(88, 26), (118, 26), (117, 24.5), (89, 24.5)], rim)
    P([(108, 26), (109, 44), (111, 44), (111, 26)], body); P([(100, 26), (101, 38), (102.5, 38), (102.5, 26)], body)   # periscopes
    P([(126, 8), (130, 13), (144, 14), (144, 12.5), (132, 11), (130, 8)], body)                       # the 3-inch gun
    for x in range(30, 180, 12): P([(x, 7.5), (x + 1, 7.5), (x + 1, 8.6), (x, 8.6)], body)             # casing slots
    # Jolly Roger on the periscope, White Ensign aft
    jr = [(111, 44), (130, 44), (130, 34), (111, 34)]
    P(jr, (16, 16, 18))
    (sx_, sy_), = q([(118.5, 40)])
    cv.ell(sx_ - 2.2 * k, sy_ - 2 * k, sx_ + 2.2 * k, sy_ + 1.8 * k, (240, 240, 236, 255))
    cv.line(q([(115, 36), (122, 41)]), (240, 240, 236, 255), .9 * k); cv.line(q([(115, 41), (122, 36)]), (240, 240, 236, 255), .9 * k)
    for j in range(3): P([(123 + j * 2.2, 37), (124.4 + j * 2.2, 37), (124.4 + j * 2.2, 42), (123 + j * 2.2, 42)], (230, 40, 40))   # kill bars
    P([(14, 7), (15, 26), (16, 26), (16, 7)], body)
    ens = ensign_frames(1, int(16 * k), int(9 * k), 'white')[0]
    cv.im.alpha_composite(ens.resize((ens.width * SS, ens.height * SS)), (int((12 + 16 * k) * SS), int((wl - 26 * k) * SS)))
    if crew:
        for x in list(range(30, 80, 9)) + list(range(136, 176, 9)) + [92, 99, 106]:
            base = 26 if 88 < x < 118 else 7.5
            (bx, by), = q([(x, base)])
            cv.rect(bx - 1.6 * k, by - 8 * k, bx + 1.6 * k, by, (26, 30, 60, 255))
            cv.ell(bx - 1.4 * k, by - 11 * k, bx + 1.4 * k, by - 8 * k, (224, 180, 140, 255))
            cv.rect(bx - 1.7 * k, by - 12 * k, bx + 1.7 * k, by - 10.6 * k, (245, 245, 245, 255))
    im = cv.img()
    c2 = Canvas(w, h)                                                                               # bow wave
    c2.poly([(12 + 186 * k, wl), (12 + 204 * k, wl - 2 * k), (12 + 206 * k, wl + 2), (12 + 170 * k, wl + 2)], (236, 220, 200, 255))
    c2.poly([(12 + 4 * k, wl + .5), (12 + 196 * k, wl + .5), (12 + 196 * k, wl + 1.8), (12 + 4 * k, wl + 1.8)], (220, 200, 180, 255))
    im.alpha_composite(c2.img())
    return im

def scene_home():
    s = Scene(255)
    rng = random.Random(6)
    HZ = 232
    img = vgrad(H, W, [(0, (24, 30, 80)), (.25, (70, 60, 110)), (.45, (200, 110, 90)), (.62, (250, 170, 90)), (1, (250, 170, 90))]) + noise(H, W, 1.6, 6)
    stars(img, 40, 50, 61)
    for k, (x, y, w, h) in enumerate(((40, 60, 160, 30), (380, 44, 200, 34))):
        cumulus(img, x, y, w, h, 120 + k, (255, 190, 140), (120, 80, 110), 1.6)
    wall, shade, light, dark, roof = (236, 176, 116), (150, 96, 70), (255, 214, 150), (70, 44, 46), (60, 100, 70)
    valletta2(img, HZ - 14, rng, wall, shade, light, dark, roof, 50, 63)
    cv = Canvas(W, H)
    dome(cv, 360, HZ - 56, 24, wall, shade, light, dark)
    cv.rect(140, HZ - 150, 158, HZ - 56, wall + (255,)); cv.rect(152, HZ - 150, 158, HZ - 56, shade + (255,))
    cv.poly([(138, HZ - 150), (149, HZ - 170), (160, HZ - 150)], shade + (255,))
    for wx in range(36, 640, 60):                                                       # strings of lights
        for j in range(10):
            x = wx + j * 6; y = HZ - 46 + 6 * math.sin(j / 9 * math.pi)
            cv.ell(x - 1.4, y - 1.4, x + 1.4, y + 1.4, rng.choice(((255, 240, 160), (255, 120, 100), (160, 220, 255))) + (255,))
    crowd(cv, HZ - 36, HZ - 22, rng, cols=[(30, 34, 70), (220, 214, 200), (150, 40, 40), (80, 56, 40), (40, 56, 40), (200, 170, 110)])
    al = over_a(img, cv); texture(img, al, 5, 64)
    sea_band(img, HZ, [(0, (110, 90, 120)), (.3, (40, 56, 120)), (1, (14, 26, 80))], rng, [(200, 130, 100), (20, 34, 90), (120, 90, 130)], 1300, 65)
    for y in range(HZ, HZ + 30):
        img[y] = img[y] * .75 + img[2 * HZ - y - 14] * .25
    glint = np.zeros((H, W), np.uint8)
    glint_band(glint, rng, HZ + 3, H, 2.6)
    s.background(img, glint, ((255, 180, 70), (30, 66, 150)))
    s.sprite('sub', [usub(340)])
    for n, c in ((1, (255, 200, 80)), (2, (255, 70, 70)), (3, (240, 240, 255)), (4, (110, 220, 140))):
        s.sprite('b%d' % n, burst_frames(c, 6, 56, n))
    rk = Canvas(6, 16); rk.rect(2, 0, 4, 6, (255, 255, 220, 255)); rk.rect(2, 6, 4, 16, (255, 150, 60, 255)); s.sprite('rk', [rk.img()])
    s.sprite('wave', waver_frames(3, .9, 21)); s.sprite('wave2', waver_frames(4, .9, 22))
    s.sprite('union', ensign_frames(2, 40, 22, 'union')); s.sprite('malta', ensign_frames(2, 36, 22, 'malta'))
    T = ('MÁLTA, 1944', 'MALTA, 1944')
    s.text(0, T, ['A HMS UNDERTOW UTOLJÁRA FUT BE', 'A GRAND HARBOURBA.'], ['HMS UNDERTOW ENTERS GRAND HARBOUR', 'FOR THE LAST TIME.'])
    s.cycle(0, .18)
    s.act(.04, 0, 'union', 150, HZ - 196, 0, 0, 5); s.act(.08, 1, 'malta', 560, HZ - 120, 0, 0, 4)
    for i, x in enumerate((24, 150, 290, 430, 560)): s.act(.05 + i * .06, 2 + i % 2, 'wave' if i % 2 else 'wave2', x, HZ - 50, 0, 0, 3 + i % 3) if i < 2 else None
    for i, x in enumerate((290, 430, 560)): s.act(.1 + i * .07, 12 + i, 'wave' if i % 2 else 'wave2', x, HZ - 50, 0, 0, 3 + i % 3)
    hs = int(340 * .42 + 20)
    s.act(.1, 10, 'sub', -360, 306 - (hs - 10), 68); s.move(7.4, 10, 36, 0); s.move(8.6, 10, 16, 0); s.move(9.6, 10, 0, 0)
    s.snd(.6, 'BELL'); s.snd(1.4, 'BELL')
    shots = ((1.6, 120, 14, 1), (2.8, 416, 5, 2), (4.0, 256, 23, 3), (5.2, 56, 7, 4), (6.0, 472, 19, 1), (7.2, 200, 7, 3), (8.2, 352, 19, 2),
             (9.0, 80, 14, 4), (9.8, 480, 7, 3), (10.4, 264, 9, 1), (11.0, 384, 23, 2), (11.6, 104, 19, 3), (12.2, 440, 9, 4), (12.8, 224, 12, 2), (13.4, 56, 7, 1))
    for i, (t, x, y, n) in enumerate(shots):
        z = 4 + i % 4 + (2 if i % 4 >= 2 else 0) - (2 if i % 4 >= 2 else 0)
        z = (4, 5, 6, 7)[i % 4] if (4, 5, 6, 7)[i % 4] != 6 else 8
        cx_, cy_ = x + 60, y + 60
        s.act(t - .55, z, 'rk', cx_ - 3, HZ - 60, 0, -(HZ - 60 - cy_) / .5); s.kill(t - .04, z)
        s.act(t, z, 'b%d' % n, cx_ - 60, cy_ - 60, 0, 6, 6, 1); s.snd(t, 'FAR' if i % 2 else 'BOMB')
    s.text(4.8, T, ['A 10. FLOTTILLA TÖBB MINT 400 EZER', 'TONNA HAJÓTERET KÜLDÖTT A MÉLYBE.'],
           ['THE 10TH FLOTILLA HAS SENT OVER 400,000', 'TONS OF SHIPPING TO THE BOTTOM.'])
    s.text(10.0, T, ['A BÁSTYÁKON AZ EGÉSZ VÁROS ÜNNEPEL.', 'ISTEN HOZTA ITTHON, KAPITÁNY!'],
           ['THE WHOLE CITY CHEERS FROM THE BASTIONS.', 'WELCOME HOME, CAPTAIN!'])
    s.end(15.4)
    return s


SCENE_FUNCS = [scene_taranto, scene_kerkennah, scene_forcek, scene_siege, scene_convoys, scene_alamein, scene_tunis, scene_home]

def main():
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    os.makedirs(os.path.join(ROOT, 'docs', 'cine'), exist_ok=True)
    only = os.environ.get('CINE_ONLY')          # preview one scene only (no THEDEEP.CIN)
    blobs = []
    for i, fn in enumerate(SCENE_FUNCS):
        if only is not None and int(only) != i: continue
        sc = fn().build()
        blobs.append(sc.blob())
        for k, t in enumerate((1.0, 6.2, 8.8, 12.5)):
            sc.preview(t).save(os.path.join(ROOT, 'docs', 'cine', 'cine%d_%d.png' % (i, k)))
        print('scene %d: %d frames, %d events, %d KB' % (i, len(sc.frames), len(sc.ev), len(blobs[-1]) // 1024))
    if only is not None: return
    o = bytearray(b'TDCIN1' + struct.pack('<H', len(blobs)))
    off = len(o) + 4 * len(blobs)
    for b in blobs: o += struct.pack('<I', off); off += len(b)
    for b in blobs: o += b
    open(os.path.join(ROOT, 'data', 'THEDEEP.CIN'), 'wb').write(o)
    print('THEDEEP.CIN', len(o) // 1024, 'KB')

if __name__ == '__main__':
    main()
