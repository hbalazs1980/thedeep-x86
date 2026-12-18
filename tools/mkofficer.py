#!/usr/bin/env python3
"""The briefing officer for the PC version: a painted 640 x 304 picture of the
flotilla's staff officer in the briefing room (limestone walls, the arched
window on Marsamxett harbour and the bastions, the wall chart of the patrol
area drawn from the game's own land map, the desk with orders, lamp and
signal pad).  The face is modelled as a height field and lit by the window,
the uniform is a Royal Navy reefer with gold lace, ribbons and the peaked cap.
Also renders the talking mouth (half / open) and the blink, quantized with
the same 220-colour palette, as patches.  An invented officer, no real person.
Output: render() for mkpics.py, patches() -> list of (x, y, w, h, bytes)."""
import os, math, io, contextlib
import numpy as np
from PIL import Image, ImageFilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 1280, 608                      # rendered at twice the size
S = 2


def land_grid():
    src = open(os.path.join(ROOT, 'tools', 'ep', 'land.py'), encoding='utf-8').read()
    src = src[:src.index('# convoy lanes')]
    g = {'__name__': 'landgen'}
    with contextlib.redirect_stdout(io.StringIO()):
        exec(compile(src, 'land.py', 'exec'), g)
    return np.array(g['grid'])


def vnoise(w, h, sc, seed):
    rng = np.random.default_rng(seed)
    gw, gh = int(w / sc) + 3, int(h / sc) + 3
    g = rng.random((gh, gw))
    ys, xs = np.mgrid[0:h, 0:w] / sc
    x0, y0 = xs.astype(int), ys.astype(int)
    fx, fy = xs - x0, ys - y0
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    a, b, c, d = g[y0, x0], g[y0, x0 + 1], g[y0 + 1, x0], g[y0 + 1, x0 + 1]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def fbm(w, h, sc, seed, oc=4):
    r, amp, tot = np.zeros((h, w)), 1.0, 0.0
    for i in range(oc):
        r += vnoise(w, h, sc / (2 ** i), seed + i) * amp
        tot += amp
        amp *= 0.5
    return r / tot


def fblur(a, r):
    """gaussian-like blur: three box passes along each axis"""
    r = int(r)
    out = a.astype(float)
    for ax in (0, 1):
        for _ in range(3):
            c = np.cumsum(np.pad(out, [(r + 1, r) if i == ax else (0, 0) for i in range(2)], mode='edge'), axis=ax)
            hi = np.take(c, range(2 * r + 1, c.shape[ax]), axis=ax)
            lo = np.take(c, range(0, c.shape[ax] - 2 * r - 1), axis=ax)
            out = (hi - lo) / (2 * r + 1)
    return out


def col(c):
    return np.array(c, dtype=float)


def blend(img, mask, c, a=1.0):
    """paint colour c (rgb or HxWx3 array) where mask (0..1) says, alpha a"""
    m = np.clip(mask * a, 0, 1)[..., None]
    img[:] = img * (1 - m) + np.asarray(c, dtype=float) * m


def smoothstep(e0, e1, x):
    t = np.clip((x - e0) / (e1 - e0), 0, 1)
    return t * t * (3 - 2 * t)


YS, XS = np.mgrid[0:H, 0:W].astype(float)


def ell(cx, cy, rx, ry, soft=1.5):
    d = np.sqrt(((XS - cx) / rx) ** 2 + ((YS - cy) / ry) ** 2)
    return smoothstep(1 + soft / min(rx, ry), 1 - soft / min(rx, ry), d)


def poly_mask(pts, soft=1.0):
    im = Image.new('L', (W, H), 0)
    from PIL import ImageDraw
    ImageDraw.Draw(im).polygon([(x, y) for x, y in pts], fill=255)
    m = np.asarray(im, dtype=float) / 255
    if soft:
        m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(soft)), dtype=float) / 255
    return m


def line_mask(pts, width, soft=0.8):
    im = Image.new('L', (W, H), 0)
    from PIL import ImageDraw
    ImageDraw.Draw(im).line([(x, y) for x, y in pts], fill=255, width=int(width), joint='curve')
    m = np.asarray(im, dtype=float) / 255
    if soft:
        m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(soft)), dtype=float) / 255
    return m


# ---------------------------------------------------------------- the room
def room(img):
    # limestone wall: warm, blocky courses, lit from the window on the right
    n = fbm(W, H, 90, 3)
    fine = fbm(W, H, 9, 7, 3)
    light = 0.55 + 0.45 * smoothstep(200, 1250, XS) - 0.12 * (YS / H)
    base = col((196, 170, 124))
    img[:] = base * (light * (0.86 + 0.18 * n + 0.08 * fine))[..., None]
    # block joints
    course = (YS % 96) < 3
    off = ((YS // 96) % 2) * 80
    joint = ((XS + off) % 160) < 3
    m = (course | joint).astype(float)
    m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(0.8)), dtype=float) / 255
    img[:] = img * (1 - 0.22 * m[..., None])
    # a dado of dark green paint below
    blend(img, smoothstep(468, 474, YS), col((44, 62, 52)) * (0.6 + 0.4 * light)[..., None], 1.0)
    blend(img, ((YS > 466) & (YS < 472)).astype(float), col((120, 100, 70)), 0.9)


def window(img):
    x0, x1, y0, y1 = 940, 1236, 40, 470
    cx, r = (x0 + x1) / 2, (x1 - x0) / 2
    inside = ((XS > x0) & (XS < x1) & (YS < y1) & ((YS > y0 + r) | (((XS - cx) ** 2 + (YS - (y0 + r)) ** 2) < r * r))).astype(float)
    # deep reveal of the thick wall
    rv = ((XS > x0 - 26) & (XS < x1 + 26) & (YS < y1 + 18) & ((YS > y0 + r) | (((XS - cx) ** 2 + (YS - (y0 + r)) ** 2) < (r + 26) ** 2))).astype(float)
    blend(img, rv, col((222, 200, 156)) * (0.75 + 0.25 * smoothstep(x0, x1, XS))[..., None], 1)
    # the view: sky, Valletta's bastions and buildings across the water
    sky = np.zeros((H, W, 3))
    t = np.clip((YS - y0) / (y1 - y0), 0, 1)[..., None]
    sky[:] = col((120, 170, 225)) * (1 - t) + col((215, 228, 238)) * t
    hz = 330
    skyline = np.zeros(W)
    rng = np.random.default_rng(11)
    x = x0 - 30
    while x < x1 + 30:
        w = rng.integers(14, 40)
        skyline[max(0, x):min(W, x + w)] = hz - rng.integers(40, 90)
        x += w
    bast = hz - 26 + 6 * np.sin(XS[0] / 37.0)
    town = (YS[:, :] > skyline[None, :]) & (YS < hz)
    lit = 0.8 + 0.2 * vnoise(W, H, 6, 5)
    sky[town] = (col((230, 206, 160)) * lit[..., None])[town]
    # windows / shadows on the buildings
    wm = town & (((XS.astype(int) // 6) % 3 == 0) & ((YS.astype(int) // 9) % 2 == 0))
    sky[wm] = sky[wm] * 0.62
    # the dome and a belfry
    dm = (((XS - 1120) / 34) ** 2 + ((YS - (hz - 92)) / 30) ** 2 < 1) & (YS < hz - 92) | ((abs(XS - 1120) < 34) & (YS >= hz - 92) & (YS < hz - 60))
    sky[dm] = col((200, 178, 140)) * (0.75 + 0.35 * smoothstep(1090, 1150, XS[dm]))[..., None]
    sp = (abs(XS - 1120) < 3) & (YS > hz - 140) & (YS < hz - 118)
    sky[sp] = col((90, 80, 70))
    bel = (abs(XS - 1010) < 12) & (YS > hz - 120) & (YS < hz - 60)
    sky[bel] = col((214, 190, 150))
    bm = (YS > bast[None, :]) & (YS < hz + 4)
    sky[bm] = (col((205, 182, 135)) * (0.85 + 0.15 * vnoise(W, H, 4, 9))[..., None])[bm]
    # the harbour water with glitter
    wt = YS >= hz + 4
    sea = col((40, 92, 138)) * (0.8 + 0.4 * ((YS - hz) / (y1 - hz)))[..., None]
    gl = (vnoise(W, H, 5, 21) * vnoise(W, H, 20, 22) > 0.62) & wt & ((YS.astype(int) % 5) < 2)
    sky[wt] = sea[wt]
    sky[gl] = col((230, 236, 240))
    blend(img, inside, sky, 1)
    # mullions and the frame (dark varnished wood), leaded panes
    fr = np.zeros((H, W))
    for xx in (x0 + 8, cx, x1 - 8):
        fr = np.maximum(fr, (abs(XS - xx) < 7) & (inside > 0))
    for yy in (y0 + r + 10, 260, 380):
        fr = np.maximum(fr, (abs(YS - yy) < 6) & (inside > 0))
    ring = (abs(np.sqrt((XS - cx) ** 2 + (YS - (y0 + r)) ** 2) - r) < 8) & (YS < y0 + r + 4)
    fr = np.maximum(fr, ring)
    fr = np.maximum(fr, (inside > 0) & ((abs(XS - x0) < 10) | (abs(XS - x1) < 10) | (abs(YS - y1) < 10)))
    blend(img, fr.astype(float), col((62, 44, 30)), 1)
    # light falling into the room from the window
    beam = smoothstep(500, 1000, XS) * smoothstep(620, 300, YS) * 0.10
    img[:] = np.clip(img * (1 + beam[..., None]), 0, 255)


def wall_chart(img, grid):
    x0, y0, w, h = 60, 46, 470, 360
    # frame and paper
    blend(img, ((XS > x0 - 14) & (XS < x0 + w + 14) & (YS > y0 - 14) & (YS < y0 + h + 14)).astype(float), col((70, 50, 34)), 1)
    blend(img, ((XS > x0 - 14) & (XS < x0 + w + 14) & (YS > y0 - 14) & (YS < y0 - 9)).astype(float), col((120, 92, 62)), 1)
    inner = ((XS >= x0) & (XS < x0 + w) & (YS >= y0) & (YS < y0 + h)).astype(float)
    # the central Mediterranean: Sicily, Malta, Tunisia and Libya (lon, lat)
    L0, L1, B0, B1 = 8.8, 17.0, 32.4, 38.6
    P = lambda pts: [(x0 + (lo - L0) / (L1 - L0) * w, y0 + (B1 - la) / (B1 - B0) * h) for lo, la in pts]
    sicily = [(12.4, 38.1), (13.3, 38.2), (14.0, 38.0), (15.1, 38.2), (15.6, 38.3), (15.3, 37.7), (15.1, 37.3), (15.2, 37.0),
              (15.1, 36.7), (14.5, 36.8), (14.1, 37.1), (13.4, 37.3), (12.6, 37.6), (12.4, 37.8)]
    calabria = [(15.6, 38.3), (15.7, 37.95), (16.1, 37.95), (16.6, 38.5), (17.2, 38.9), (17.2, 39.5), (15.8, 39.5), (15.9, 38.7)]
    malta = [(14.32, 35.99), (14.42, 35.95), (14.57, 35.84), (14.45, 35.80), (14.33, 35.86), (14.30, 35.93)]
    gozo = [(14.18, 36.07), (14.30, 36.04), (14.26, 36.01), (14.18, 36.03)]
    africa = [(8.0, 37.0), (9.2, 37.3), (10.2, 37.2), (10.4, 36.9), (11.05, 37.05), (10.9, 36.6), (10.5, 36.3), (10.6, 35.8),
              (11.1, 35.5), (11.0, 35.0), (10.4, 34.4), (10.0, 34.1), (10.4, 33.7), (11.1, 33.3), (11.5, 33.1), (12.5, 32.8),
              (13.2, 32.9), (14.2, 32.6), (15.2, 32.3), (15.4, 31.8), (17.5, 31.0), (17.5, 30.0), (8.0, 30.0)]
    small = [(11.95, 36.8, 0.09), (12.6, 35.5, 0.06), (11.2, 34.7, 0.12)]       # Pantelleria, Lampedusa, Kerkennah
    landm = np.zeros((H, W))
    for poly in (sicily, calabria, malta, gozo, africa):
        landm = np.maximum(landm, poly_mask(P(poly), 1.2))
    for lo, la, r in small:
        (px, py), = P([(lo, la)])
        landm = np.maximum(landm, ell(px, py, r / (L1 - L0) * w, r * 0.7 / (B1 - B0) * h + 1))
    paper = col((214, 222, 214)) * (0.92 + 0.08 * fbm(W, H, 40, 31))[..., None]
    shelf = fblur(landm, 10)
    chart = paper * (1 - 0.25 * np.clip(shelf * 2.5, 0, 1)[..., None]) + col((150, 190, 205)) * 0.25 * np.clip(shelf * 2.5, 0, 1)[..., None]
    chart = chart * (1 - landm[..., None]) + (col((212, 186, 134)) * (0.9 + 0.1 * fbm(W, H, 20, 33))[..., None]) * landm[..., None]
    coast = np.clip(1 - np.abs(landm - 0.5) * 3.2, 0, 1)
    chart = chart * (1 - 0.75 * coast[..., None]) + col((80, 66, 46)) * 0.75 * coast[..., None]
    gl = (((XS - x0) % (w / 8)) < 1.5) | (((YS - y0) % (h / 8)) < 1.5)
    chart[gl] = chart[gl] * 0.82
    blend(img, inner, chart, 1)
    # the Axis convoy route Naples - Tripoli in red, our patrol lines in blue
    route = P([(12.3, 38.7), (11.7, 37.5), (11.6, 36.1), (11.75, 34.6), (12.4, 33.6), (13.15, 32.95)])
    blend(img, line_mask(route, 4, 0.6) * inner, col((190, 30, 30)), 0.95)
    for px, py in route[1:-1]:
        blend(img, ell(px, py, 6, 6), col((200, 30, 30)), 1)
        blend(img, ell(px - 2, py - 2, 2.2, 2.2), col((255, 200, 200)), 1)
    for px, py in P([(12.2, 36.3), (12.4, 35.0), (12.9, 34.2), (13.6, 35.4)]):
        blend(img, ell(px, py, 6, 6), col((30, 60, 170)), 1)
        blend(img, ell(px - 2, py - 2, 2, 2), col((180, 200, 255)), 1)
    box = P([(11.9, 36.0), (13.2, 36.0), (13.2, 34.6), (11.9, 34.6), (11.9, 36.0)])
    blend(img, line_mask(box, 2, 0.5), col((40, 40, 120)), 0.8)
    (mx, my), = P([(14.4, 35.9)])
    blend(img, ell(mx, my, 9, 9) - ell(mx, my, 6, 6), col((30, 60, 170)), 1)      # Malta ringed
    # shadow of the frame on the wall
    sh = ((XS > x0 + w + 14) & (XS < x0 + w + 26) & (YS > y0 - 4) & (YS < y0 + h + 26)).astype(float)
    sh = np.maximum(sh, ((YS > y0 + h + 14) & (YS < y0 + h + 26) & (XS > x0 - 4) & (XS < x0 + w + 26)).astype(float))
    img[:] = img * (1 - 0.25 * sh[..., None])


# ---------------------------------------------------------------- the officer
FX, FY = 640, 214            # face centre (2x pixels): high enough that the reefer shows above the desk
FW, FHh = 96, 128            # face half width / half height


def face_height(mouth=0.0):
    """height field of the face; u right, v down, in face units"""
    u = (XS - FX) / FW
    v = (YS - FY) / FHh
    uc = -0.06                                   # turned a little to our left
    vv = (v - 0.02) / 1.0
    vp = np.clip(vv, 0, None)
    wlow = 0.84 * (1 - 0.30 * vp ** 1.6) * np.sqrt(np.clip(1 - (np.clip(vv - 0.62, 0, None) / 0.40) ** 2, 0, 1))
    whigh = 0.84 * np.sqrt(np.clip(1 - np.abs(vv) ** 2.6, 0, 1))
    wv = np.where(vv > 0, wlow, whigh)
    wv = np.maximum(wv, 0)
    inside = (np.abs(u) < wv) & (v > -1.05) & (v < 1.02)
    z = 0.72 * np.sqrt(np.clip(1 - (u / np.maximum(wv, 0.05)) ** 2, 0, 1)) * (1 - 0.12 * v * v)
    g = lambda a, b, su, sv: np.exp(-(((u - a) / su) ** 2 + ((v - b) / sv) ** 2))
    z += 0.06 * np.exp(-((v + 0.33) / 0.07) ** 2) * (np.abs(u - uc) < 0.62)            # brow ridge
    z -= 0.075 * (g(uc - 0.33, -0.17, 0.17, 0.085) + g(uc + 0.33, -0.17, 0.17, 0.085))  # eye sockets
    z += 0.05 * (g(uc - 0.45, 0.07, 0.16, 0.14) + g(uc + 0.45, 0.07, 0.16, 0.14))       # cheekbones
    nose_v = np.clip((v + 0.2) / 0.5, 0, 1)
    z += 0.11 * np.exp(-((u - uc - 0.01) / (0.075 + 0.05 * nose_v)) ** 2) * smoothstep(-0.3, -0.12, v) * smoothstep(0.40, 0.28, v) * (v < 0.33) * (0.45 + 0.55 * nose_v)
    z += 0.07 * g(uc, 0.27, 0.085, 0.07)                                               # tip
    z += 0.035 * (g(uc - 0.09, 0.3, 0.05, 0.04) + g(uc + 0.09, 0.3, 0.05, 0.04))       # wings of the nose
    z -= 0.012 * (np.exp(-((np.abs(u - uc) - 0.2 - 0.3 * (v - 0.3)) / 0.05) ** 2) * smoothstep(0.26, 0.36, v) * smoothstep(0.66, 0.5, v))   # nasolabial
    z += 0.025 * g(uc, 0.44, 0.04, 0.05)                                               # philtrum ridge
    z += 0.035 * g(uc, 0.50, 0.17, 0.035) + 0.045 * g(uc, 0.58 + mouth * 0.1, 0.15, 0.04)   # lips
    z += 0.05 * g(uc, 0.86, 0.17, 0.12)                                                # chin
    z -= 0.015 * g(uc, 0.72, 0.12, 0.04)                                               # under the lip
    return u, v, uc, z, inside


def shade_face(img, mouth=0.0, blink=False):
    u, v, uc, z, inside = face_height(mouth)
    gz_y, gz_x = np.gradient(z)
    k = 60.0
    n = np.dstack([-gz_x * k, -gz_y * k, np.ones_like(z)])
    n /= np.linalg.norm(n, axis=2, keepdims=True)
    L = np.array([0.78, -0.34, 0.52]); L /= np.linalg.norm(L)
    F = np.array([-0.6, -0.1, 0.8]); F /= np.linalg.norm(F)
    dif = np.clip((n * L).sum(2), 0, 1)
    fil = np.clip((n * F).sum(2), 0, 1)
    Hh = L + np.array([0, 0, 1.0]); Hh /= np.linalg.norm(Hh)
    spec = np.clip((n * Hh).sum(2), 0, 1) ** 28
    skin_l = col((240, 190, 156)); skin_d = col((96, 50, 40))
    t = np.clip(0.08 + 0.9 * dif + 0.18 * fil, 0, 1.15)
    sk = skin_d * (1 - np.clip(t, 0, 1))[..., None] + skin_l * np.clip(t, 0, 1)[..., None]
    sk += spec[..., None] * 34
    zz = np.where(inside, z, 0)
    shd = np.zeros_like(z)
    for d in range(2, 16, 2):
        sh_ = np.roll(np.roll(zz, -d, axis=1), int(d * 0.4), axis=0)
        shd = np.maximum(shd, smoothstep(0.0, 0.02, sh_ - zz - d * 0.009))
    sk = sk * (1 - 0.35 * shd[..., None])
    ao = np.clip(fblur(z, 9) - z, 0, None) * 4.5
    sk = sk * (1 - np.clip(ao, 0, 0.45))[..., None]
    nose_red = np.exp(-(((u - uc) / 0.12) ** 2 + ((v - 0.25) / 0.12) ** 2))
    sk = sk * (1 - 0.10 * nose_red[..., None]) + col((210, 100, 90)) * 0.10 * nose_red[..., None]
    sk = np.clip(sk, 0, 255)
    rosy = np.exp(-(((u - uc) ** 2 - 0.2) / 0.08) ** 2) * np.exp(-((v - 0.15) / 0.18) ** 2)
    sk = sk * (1 - 0.08 * rosy[..., None]) + col((200, 90, 80)) * 0.08 * rosy[..., None]
    beard = smoothstep(0.42, 0.75, v) * smoothstep(0.08, 0.2, np.abs(u - uc))                         # a clean shave, a shadow
    sk = sk * (1 - 0.07 * beard[..., None])
    sk += (vnoise(W, H, 2.2, 41) - 0.5)[..., None] * 10
    m = inside.astype(float)
    m = np.asarray(Image.fromarray((m * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.2)), dtype=float) / 255
    # hair at the temples, under the cap
    hair = np.zeros((H, W))
    for side in (-1, 1):
        hx = FX + side * FW * 0.8
        hair = np.maximum(hair, ell(hx, FY - 0.42 * FHh, 26, 50) * (YS < FY - 0.05 * FHh) * (YS > FY - 0.62 * FHh))
    hn = fbm(W, H, 3, 77, 2)
    blend(img, hair, col((58, 42, 32)) * (0.75 + 0.35 * fbm(W, H, 6, 78, 2))[..., None], 0.97)
    # grey at the temples: a man of forty
    blend(img, hair * smoothstep(0.62, 0.75, hn), col((140, 134, 126)), 0.35)
    # ears
    for side in (-1, 1):
        ex = FX + side * FW * 0.9 + (-6 if side < 0 else 4)
        em = ell(ex, FY + 2, 13, 30)
        el = 0.75 if side > 0 else 0.42
        blend(img, em, skin_d * (1 - el) + skin_l * el, 1)
        blend(img, ell(ex + side * 3, FY + 4, 6, 18), skin_d * 0.9, 0.55)
    blend(img, m, sk, 1)
    # eyes
    for side in (-1, 1):
        ex, ey = FX + (uc + side * 0.33) * FW, FY - 0.155 * FHh
        if blink:
            lid = ell(ex, ey, 20, 8)
            blend(img, lid, sk[int(ey) - 14, int(ex)] * 0.95, 1)
            blend(img, line_mask([(ex - 19, ey + 1), (ex, ey + 4), (ex + 19, ey + 1)], 2.5, 0.6), col((60, 34, 28)), 0.9)
            continue
        scl = ell(ex, ey, 17, 7.5, 1.2)
        blend(img, scl, col((228, 220, 210)) * (0.82 + 0.18 * (side > 0)), 1)
        blend(img, ell(ex + 1, ey, 7.5, 7.5) * scl, col((70, 96, 118)), 1)        # grey-blue iris
        blend(img, ell(ex + 1, ey, 3.6, 3.6) * scl, col((14, 14, 18)), 1)
        blend(img, ell(ex + 3.5, ey - 3, 1.8, 1.8), col((250, 250, 250)), 1)
        blend(img, line_mask([(ex - 19, ey + 1), (ex - 8, ey - 7), (ex + 8, ey - 7.5), (ex + 19, ey)], 3.2, 0.7), col((54, 30, 24)), 0.95)  # upper lid
        blend(img, line_mask([(ex - 15, ey + 5), (ex + 15, ey + 5)], 1.4, 0.7), col((120, 70, 60)), 0.5)
        blend(img, line_mask([(ex - 18, ey - 13), (ex + 16, ey - 14)], 2, 1.5), col((140, 80, 64)), 0.35)            # lid crease
    # eyebrows: dark brown hair strokes, arched
    rng = np.random.default_rng(5)
    for side in (-1, 1):
        bx = FX + (uc + side * 0.34) * FW
        for i in range(70):
            t = rng.random()
            x = bx - 26 + 52 * t
            y = FY - 0.35 * FHh - 10 * math.sin(math.pi * t) + rng.normal(0, 1.4) + (2 if side * (t - 0.5) > 0 else 0)
            blend(img, line_mask([(x, y + 2), (x + 5 * side, y - 1)], 1.6, 0.4), col((56, 38, 28)), 0.45)
    # nostrils, mouth line, lip colour
    for side in (-1, 1):
        blend(img, ell(FX + (uc + side * 0.07) * FW, FY + 0.335 * FHh, 4.5, 2.4), col((80, 40, 34)), 0.7)
    my = FY + (0.535 + mouth * 0.04) * FHh
    lips = ell(FX + uc * FW, my, 34, 9 + 6 * mouth)
    blend(img, lips * (YS < my + 1), col((150, 74, 70)), 0.55)
    blend(img, lips * (YS >= my + 1), col((190, 110, 100)), 0.5)
    blend(img, ell(FX + uc * FW + 6, my + 9 + 6 * mouth, 16, 3), col((240, 190, 170)), 0.35)
    if mouth > 0.05:
        blend(img, ell(FX + uc * FW, my + 2, 22, 2 + 9 * mouth), col((40, 14, 14)), 1)
        blend(img, ell(FX + uc * FW, my - 2 + 2 * mouth, 16, 2.2 + 1.5 * mouth) * ell(FX + uc * FW, my + 2, 22, 2 + 9 * mouth), col((222, 214, 200)), 0.9)
    else:
        blend(img, line_mask([(FX + uc * FW - 30, my + 1), (FX + uc * FW, my + 3), (FX + uc * FW + 30, my)], 2.6, 0.7), col((80, 36, 32)), 0.9)


def cap(img):
    cx = FX - 4
    pb = FY - 0.50 * FHh                         # lower edge of the peak
    kx, ky = 0.86, 0.74
    P = lambda x, y: (cx + x * kx, pb + (y - 142) * ky)
    crown = poly_mask([P(-150, 40), P(-120, -30), P(-40, -52), P(60, -52), P(130, -30), P(156, 40), P(120, 70), P(-116, 70)], 1.5)
    cl = 0.55 + 0.45 * smoothstep(cx - 160, cx + 160, XS) - 0.25 * smoothstep(P(0, -50)[1], P(0, 40)[1], YS)
    blend(img, crown, col((30, 36, 64)) * (0.6 + 0.6 * cl)[..., None] * (0.92 + 0.12 * fbm(W, H, 5, 61, 2))[..., None], 1)
    blend(img, line_mask([P(-140, 36), P(0, 26), P(146, 36)], 3, 1.0), col((80, 90, 130)), 0.6)
    band = poly_mask([P(-112, 62), P(118, 62), P(112, 104), P(-106, 104)], 1.0)
    blend(img, band, col((18, 18, 22)) * (0.8 + 0.4 * smoothstep(cx - 110, cx + 110, XS))[..., None], 1)
    # badge: gold oak-leaf wreath round a silver anchor, the crown above
    bx, by = P(2, 70)
    blend(img, ell(bx, by, 30, 26), col((14, 14, 18)), 1)
    rng = np.random.default_rng(8)
    for side in (-1, 1):
        for i in range(9):
            a = math.radians(250 - i * 19)
            px, py = bx + side * 21 * math.cos(a), by - 18 * math.sin(a)
            blend(img, ell(px, py, 4.2, 2.8), col((214, 168, 60)) * (0.8 + 0.4 * rng.random()), 1)
    blend(img, line_mask([(bx, by - 12), (bx, by + 13)], 3.4, 0.6), col((215, 215, 220)), 1)
    blend(img, line_mask([(bx - 8, by - 7), (bx + 8, by - 7)], 2.6, 0.6), col((215, 215, 220)), 1)
    blend(img, line_mask([(bx - 10, by + 6), (bx, by + 13), (bx + 10, by + 6)], 2.6, 0.6), col((215, 215, 220)), 1)
    blend(img, ell(bx, by - 30, 11, 8), col((226, 182, 70)), 1)
    blend(img, ell(bx - 3, by - 33, 2.5, 2.5), col((200, 30, 30)), 1)
    blend(img, ell(bx + 4, by - 32, 2.5, 2.5), col((30, 120, 60)), 1)
    peak = poly_mask([P(-108, 100), P(114, 100), P(92, 132), P(0, 142), P(-88, 130)], 1.2)
    blend(img, peak, col((12, 12, 14)), 1)
    blend(img, line_mask([P(-60, 110), P(10, 116), P(80, 110)], 3, 1.5) * peak, col((150, 150, 160)), 0.75)
    sh = poly_mask([(cx - 80, pb - 6), (cx + 84, pb - 8), (cx + 70, pb + 26), (cx - 66, pb + 24)], 9)
    img[:] = img * (1 - 0.32 * sh[..., None] * (1 - peak[..., None]))


def neck(img):
    skin_l = col((240, 190, 156)); skin_d = col((96, 50, 40))
    w = 46 + 10 * smoothstep(FY + 120, FY + 170, YS)
    nk = ((np.abs(XS - FX + 6) < w) & (YS > FY + 70) & (YS < FY + 190)).astype(float)
    nl = 0.22 + 0.45 * smoothstep(FX - 50, FX + 60, XS)
    nl = nl * (0.55 + 0.45 * smoothstep(FY + 112, FY + 160, YS))
    blend(img, nk, skin_d * (1 - nl)[..., None] + skin_l * nl[..., None], 1)


def uniform(img):
    cx = FX
    sl, sr = cx - 280, cx + 280                   # shoulders
    sy = FY + 150
    body = poly_mask([(cx - 82, sy - 30), (sl + 60, sy - 20), (sl, sy + 50), (sl - 30, H), (sr + 30, H), (sr, sy + 50), (sr - 60, sy - 20), (cx + 82, sy - 30)], 2)
    jl = 0.42 + 0.55 * smoothstep(sl, sr, XS) - 0.18 * smoothstep(sy, H, YS)
    cloth = col((34, 40, 76)) * (0.6 + 0.8 * jl)[..., None] * (0.9 + 0.14 * fbm(W, H, 4, 91, 3))[..., None]
    blend(img, body, cloth, 1)
    # the arms hanging beside the body, folds of the cloth
    for side in (-1, 1):
        seam = [(cx + side * 205, sy + 8), (cx + side * 196, sy + 90), (cx + side * 180, sy + 170), (cx + side * 170, H)]
        blend(img, line_mask(seam, 10, 6), col((8, 10, 22)), 0.55)
        hl = [(cx + side * 240, sy + 10), (cx + side * 262, sy + 60), (cx + side * 270, sy + 140)]
        blend(img, line_mask(hl, 16, 9), col((70, 80, 120)) * (1.0 if side > 0 else 0.6), 0.35)
        blend(img, line_mask([(cx + side * 120, sy + 230), (cx + side * 180, sy + 260)], 4, 3), col((8, 10, 22)), 0.4)
    # white shirt and collar, black tie
    shirt = poly_mask([(cx - 84, sy - 50), (cx + 84, sy - 50), (cx + 34, sy + 150), (cx - 34, sy + 150)], 1.2)
    blend(img, shirt, col((236, 236, 230)) * (0.8 + 0.25 * smoothstep(cx - 70, cx + 70, XS))[..., None], 1)
    for side in (-1, 1):
        blend(img, poly_mask([(cx, sy - 8), (cx + side * 76, sy - 46), (cx + side * 66, sy + 12)], 1), col((246, 246, 242)) * (0.85 if side < 0 else 1.0), 1)
    tie = poly_mask([(cx - 14, sy - 4), (cx + 14, sy - 4), (cx + 22, sy + 150), (cx - 20, sy + 150)], 1)
    blend(img, tie, col((16, 16, 20)) * (0.8 + 0.5 * smoothstep(cx - 20, cx + 20, XS))[..., None], 1)
    blend(img, ell(cx, sy, 16, 12), col((22, 22, 26)), 1)
    # lapels of the double-breasted reefer
    for side in (-1, 1):
        lap = poly_mask([(cx + side * 70, sy - 36), (cx + side * 170, sy + 10), (cx + side * 110, sy + 70), (cx + side * 40, sy + 200), (cx + side * 30, sy + 150)], 1.5)
        ll = 0.7 if side < 0 else 1.15
        blend(img, lap, col((42, 50, 90)) * ll, 1)
        blend(img, line_mask([(cx + side * 168, sy + 10), (cx + side * 110, sy + 70), (cx + side * 42, sy + 196)], 3, 0.8), col((96, 108, 160)) * ll, 0.9)
        blend(img, line_mask([(cx + side * 172, sy + 14), (cx + side * 114, sy + 74), (cx + side * 46, sy + 200)], 3, 1.2), col((10, 12, 26)), 0.6)
    # gilt buttons, two columns
    for row in range(3):
        for side in (-1, 1):
            bx, by = cx + side * 74, sy + 150 + row * 64
            blend(img, ell(bx, by, 10, 10), col((150, 110, 40)), 1)
            blend(img, ell(bx - 2, by - 2, 7, 7), col((222, 180, 80)), 1)
            blend(img, ell(bx - 3, by - 3, 2.5, 2.5), col((255, 240, 190)), 1)
    # medal ribbons on his left breast (our right): DSC, 1914-15 Star, ...
    rx, ry = cx + 130, sy + 92
    ribbons = [[(20, 30, 90), (240, 240, 240), (20, 30, 90)], [(200, 30, 40), (240, 240, 240), (20, 40, 140)], [(110, 60, 140), (240, 240, 240), (110, 60, 140)], [(30, 110, 60), (200, 40, 40), (30, 110, 60)]]
    for i, rb in enumerate(ribbons):
        for j, c in enumerate(rb):
            x0 = rx + i * 26 + j * 26 / 3
            blend(img, ((XS >= x0) & (XS < x0 + 26 / 3 + 0.5) & (YS > ry) & (YS < ry + 14)).astype(float), col(c) * 0.9, 1)
    blend(img, ((XS > rx - 2) & (XS < rx + 106) & (YS > ry + 13) & (YS < ry + 16)).astype(float), col((10, 10, 14)), 0.6)
    # shoulder seams
    for side in (-1, 1):
        blend(img, line_mask([(cx + side * 120, sy - 20), (cx + side * 260, sy + 20)], 2, 1.5), col((14, 16, 30)), 0.5)


def desk(img):
    top = 556
    d = (YS > top).astype(float)
    wood = col((92, 50, 30)) * (0.75 + 0.3 * vnoise(W, H, 40, 3) + 0.12 * np.sin(XS / 7 + 6 * vnoise(W, H, 60, 4)))[..., None]
    blend(img, d, wood * (0.8 + 0.3 * smoothstep(0, W, XS))[..., None], 1)
    blend(img, ((YS > top) & (YS < top + 5)).astype(float), col((170, 110, 70)), 0.9)
    # forearms on the desk: sleeves with lace (two and a half rings), hands
    for side in (-1, 1):
        ax = FX + side * 150
        arm = poly_mask([(ax - 120 * side, top - 60), (ax + 30 * side, top - 30), (ax + 60 * side, top + 60), (ax - 160 * side, top + 60)], 2)
        arm = poly_mask([(FX + side * 300, top - 40), (FX + side * 110, top + 0), (FX + side * 100, top + 70), (FX + side * 320, top + 70)], 2)
        al = 0.8 if side > 0 else 0.5
        blend(img, arm, col((26, 30, 54)) * (0.7 + 0.5 * al), 1)
        for k, (o, wd) in enumerate([(0, 9), (20, 5), (34, 9)]):
            x = FX + side * (130 + o)
            lace = poly_mask([(x, top - 2), (x + side * wd, top - 8), (x + side * (wd - 6), top + 70), (x - side * 6, top + 70)], 0.8)
            blend(img, lace, col((214, 170, 70)) * (0.8 + 0.35 * al), 1)
    # papers, signal pad and the orders under his hands
    papers = poly_mask([(FX - 210, top + 26), (FX + 150, top + 14), (FX + 170, top + 90), (FX - 200, top + 90)], 1)
    blend(img, papers, col((238, 232, 214)), 1)
    for i in range(5):
        blend(img, line_mask([(FX - 170, top + 38 + i * 9), (FX + 120, top + 30 + i * 9)], 1, 0.5) * papers, col((90, 90, 110)), 0.4)
    blend(img, poly_mask([(FX + 250, top + 30), (FX + 380, top + 26), (FX + 386, top + 90), (FX + 246, top + 90)], 1), col((220, 196, 160)), 1)
    blend(img, ell(FX + 316, top + 40, 40, 4), col((160, 40, 40)), 0.5)
    # hands folded on the orders: white cuffs, backs of the hands, fingers
    skl, skd = col((232, 182, 150)), col((120, 66, 52))
    for side in (-1, 1):
        blend(img, poly_mask([(FX + side * 128, top + 2), (FX + side * 100, top + 4), (FX + side * 96, top + 62), (FX + side * 126, top + 62)], 1), col((236, 236, 230)) * (0.75 if side < 0 else 1), 1)
    for side in (-1, 1):                        # his right hand (our left) under, left on top
        hx = FX + side * 52
        hl = (0.45 if side < 0 else 0.8) + 0.15 * smoothstep(hx - 40, hx + 40, XS)
        tone = skd * (1 - hl)[..., None] + skl * hl[..., None]
        blend(img, ell(hx, top + 36, 46, 26), tone, 1)
        for f in range(4):
            fy = top + 18 + f * 11
            x0, x1 = hx - side * 20, hx - side * (66 - abs(f - 1.5) * 6)
            fm = line_mask([(x0, fy), (x1, fy + 4)], 11, 1.2)
            blend(img, fm, tone, 1)
            blend(img, line_mask([(x0, fy + 6), (x1, fy + 9)], 1.3, 0.8), skd, 0.55)
            blend(img, ell(x1 + side * 2, fy + 3, 3, 3), col((236, 200, 180)), 0.6)
        blend(img, line_mask([(hx + side * 10, top + 20), (hx - side * 20, top + 14)], 10, 1.5), tone, 1)   # thumb
        blend(img, line_mask([(hx + side * 30, top + 24), (hx - side * 10, top + 18)], 1.2, 1.0), col((255, 225, 205)), 0.4)
    # brass lamp with a green shade on the left, its pool of light
    lx = 230
    blend(img, ell(lx, top + 70, 60, 10), col((120, 90, 40)), 1)
    blend(img, line_mask([(lx, top + 66), (lx + 10, top - 120)], 8, 1), col((176, 136, 60)), 1)
    shade = poly_mask([(lx - 70, top - 70), (lx + 80, top - 74), (lx + 50, top - 136), (lx - 40, top - 132)], 1.5)
    blend(img, shade, col((30, 96, 60)) * (0.7 + 0.5 * smoothstep(lx - 70, lx + 80, XS))[..., None], 1)
    blend(img, line_mask([(lx - 68, top - 70), (lx + 78, top - 74)], 3, 1), col((200, 170, 90)), 0.9)
    pool = ell(lx + 10, top + 40, 200, 40) * (YS > top)
    img[:] = np.clip(img * (1 + 0.35 * pool[..., None]), 0, 255)
    # an enamel mug
    blend(img, ((XS > 1040) & (XS < 1090) & (YS > top - 20) & (YS < top + 40)).astype(float), col((228, 228, 222)) * (0.7 + 0.4 * smoothstep(1040, 1090, XS))[..., None], 1)
    blend(img, ell(1065, top - 20, 25, 6), col((60, 40, 30)), 1)
    blend(img, ((XS > 1040) & (XS < 1090) & (YS > top + 30) & (YS < top + 40)).astype(float), col((30, 50, 110)), 1)


def officer_shadow(img):
    # his shadow on the wall behind, away from the window
    sh = poly_mask([(FX - 360, FY - 180), (FX - 40, FY - 210), (FX - 40, H), (FX - 420, H)], 40)
    img[:] = img * (1 - 0.28 * sh[..., None])


def scene(mouth=0.0, blink=False):
    img = np.zeros((H, W, 3))
    room(img)
    window(img)
    wall_chart(img, land_grid())
    officer_shadow(img)
    neck(img)
    uniform(img)
    shade_face(img, mouth, blink)
    cap(img)
    desk(img)
    # a soft vignette
    vg = 1 - 0.25 * (((XS - W / 2) / W) ** 2 + ((YS - H / 2) / H) ** 2) * 2.4
    img[:] = np.clip(img * vg[..., None], 0, 255)
    return Image.fromarray(img.astype(np.uint8)).resize((640, 304), Image.LANCZOS)


_cache = {}


def frames():
    if 'f' not in _cache:
        _cache["f"] = [scene(0.0)] + ([] if os.environ.get("ONE") else [scene(0.3), scene(0.6), scene(0.0, True)])
    return _cache['f']


def render():
    """-> (rgb picture, quantized picture, patches); one palette for all frames.
    patches: talking mouth half / open, blink: (x, y, w, h, palette indices)"""
    fr = frames()
    sheet = Image.new('RGB', (640, 304 * len(fr)))
    for i, f in enumerate(fr):
        sheet.paste(f, (0, 304 * i))
    pal = sheet.quantize(220, method=Image.Quantize.MEDIANCUT)
    pl = pal.getpalette()[:220 * 3]
    pal.putpalette(pl + pl[:32 * 3])            # 256 entries: 220.. repeat 0..31
    def qz(f):
        q = f.quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG)
        a = np.asarray(q).copy()
        a[a >= 220] -= 220
        q2 = Image.fromarray(a.astype(np.uint8), 'P')
        q2.putpalette(pl)
        return q2
    qs = [qz(f) for f in fr]
    base = np.asarray(fr[0], dtype=int)
    out = []
    for f, q in zip(fr[1:], qs[1:]):
        d = np.abs(np.asarray(f, dtype=int) - base).sum(2) > 24
        ys, xs = np.nonzero(d)
        y0, y1 = max(0, ys.min() - 2), min(304, ys.max() + 3)
        x0, x1 = max(0, xs.min() - 2), min(640, xs.max() + 3)
        a = np.asarray(q)[y0:y1, x0:x1]
        out.append((int(x0), int(y0), int(x1 - x0), int(y1 - y0), a.astype(np.uint8).tobytes()))
    return fr[0], qs[0], out


if __name__ == '__main__':
    for i, f in enumerate(frames()):
        f.save('/tmp/officer_%d.png' % i)
    print('ok')
