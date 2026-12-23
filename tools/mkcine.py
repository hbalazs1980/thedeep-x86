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
  u32 bg_len, bg RLE (count, colour) 640 x 352,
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
        if water:
            g = min(1, t * 2.2) * (1 - max(0, t - .6))
            for j in range(34):
                a = rng.uniform(-.5, .5); r = H_ * g * (.35 + .65 * rng.random())
                x = cx + a * r * .7; y = by - r
                q = (3 + 5 * rng.random()) * scale * (1 - t * .5)
                c = (235, 240, 250, 255) if j % 3 else (150, 170, 200, 255)
                cv.ell(x - q * 1.4, y - q, x + q * 1.4, y + q, c)
                if t < .7: cv.line([(cx + a * 10, by), (x, y)], (220, 228, 240, 255), 2.5 * scale)
            out.append(cv.img()); continue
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
        pimg = Image.new('P', (1, 1)); pimg.putpalette(pal + [0] * (768 - len(pal)))
        bgq = np.asarray(to_img(s.bg).quantize(palette=pimg, dither=Image.Dither.FLOYDSTEINBERG)).astype(np.int32) + PBASE
        bgq[s.glint == 1] = GLA; bgq[s.glint == 2] = GLB
        frames = []
        for a in sp:
            rgb = Image.fromarray(a[:, :, :3].copy(), 'RGB').quantize(palette=pimg, dither=Image.Dither.NONE)
            idx = np.asarray(rgb).astype(np.int32) + PBASE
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
        o += struct.pack('<I', len(rle)) + rle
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


SCENE_FUNCS = [scene_taranto]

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
