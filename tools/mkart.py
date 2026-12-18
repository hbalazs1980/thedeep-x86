#!/usr/bin/env python3
"""Painted full-resolution pictures for the PC version (640 x 304), rendered with soft
light: gradients, glows, smoke, reflections, then Floyd-Steinberg dithered to 224 colours.
Ships come from the manual's side-profile geometry (tools/ep/shipsvg.py)."""
import os, math, random
from PIL import Image, ImageDraw, ImageFilter, ImageChops
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SS = 2
W, H = 640 * SS, 304 * SS
R = random.Random(1941)

g = {'__name__': 'shipsvg', '__file__': os.path.join(ROOT, 'tools', 'ep', 'shipsvg.py')}
src = open(g['__file__']).read()
exec(compile(src[:src.index('\nfor f in (uclass')], 'shipsvg.py', 'exec'), g)
SHIPS = {}
g['Ship'].svg = lambda self, name, sl, label='': SHIPS.__setitem__(name, self)
for f in ('uclass', 'arethusa', 'dido', 'spica', 'freighter', 'tanker', 'hospital'):
    g[f]()
g['ldestroyer']('ldd'); g['ldestroyer']('soldati', italian=True)

def lerp(a, b, t): return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(len(a)))
def vgrad(im, y0, y1, stops):
    d = ImageDraw.Draw(im)
    for y in range(y0, y1):
        t = (y - y0) / max(1, y1 - y0 - 1)
        for i in range(len(stops) - 1):
            if stops[i][0] <= t <= stops[i + 1][0]:
                u = (t - stops[i][0]) / max(1e-6, stops[i + 1][0] - stops[i][0])
                d.line([(0, y), (W, y)], fill=lerp(stops[i][1], stops[i + 1][1], u))
                break
def glow(im, cx, cy, r, col, strength=1.0):
    lay = Image.new('RGB', im.size, (0, 0, 0))
    d = ImageDraw.Draw(lay)
    for k in range(12, 0, -1):
        rr = r * k / 12
        c = tuple(int(v * strength * (1 - k / 13) ** 1.6) for v in col)
        d.ellipse([cx - rr, cy - rr * 0.8, cx + rr, cy + rr * 0.8], fill=c)
    lay = lay.filter(ImageFilter.GaussianBlur(r / 6))
    return ImageChops.add(im, lay)
def ship(im, name, x, wl, length_px, col_hull, col_sup, flip=False, lit=None):
    s = SHIPS[name]
    pts = [p for it in s.items for p in it[1]]
    x0 = min(p[0] for p in pts); x1 = max(p[0] for p in pts)
    k = length_px / (x1 - x0)
    def T(p):
        px = (p[0] - x0) * k
        if flip: px = length_px - px
        return (x + px, wl - p[1] * k)
    d = ImageDraw.Draw(im)
    for it in s.items:
        if it[0] == 'poly':
            c = col_hull if it[2] in (g['HULL'], '#f4f4f0') else col_sup
            if it[2] in (g['DARK'], '#111', '#3a2a22'): c = tuple(int(v * 0.6) for v in col_hull)
            d.polygon([T(p) for p in it[1]], fill=c)
    for it in s.items:
        if it[0] == 'line':
            d.line([T(p) for p in it[1]], fill=tuple(int(v * 0.7) for v in col_hull), width=max(1, int(it[3] * k)))
    return k, x0, T

def vnoise(w, h, scale, seed):
    rs = np.random.default_rng(seed)
    gw, gh = int(w / scale) + 3, int(h / scale) + 3
    gr = rs.uniform(0, 1, (gh, gw))
    ys, xs = np.mgrid[0:h, 0:w] / scale
    x0, y0 = xs.astype(int), ys.astype(int)
    fx, fy = xs - x0, ys - y0
    fx, fy = fx * fx * (3 - 2 * fx), fy * fy * (3 - 2 * fy)
    a = gr[y0, x0] * (1 - fx) + gr[y0, x0 + 1] * fx
    b = gr[y0 + 1, x0] * (1 - fx) + gr[y0 + 1, x0 + 1] * fx
    return a * (1 - fy) + b * fy
def fbm(w, h, scale, seed, oct=5):
    v, a, tot = 0, 1.0, 0
    for o in range(oct):
        v = v + vnoise(w, h, scale / 2 ** o, seed + o) * a; tot += a; a *= 0.5
    return v / tot
def fire_layer(w, h, seed):
    """intensity 0..1 of a fire w x h: tall turbulent tongues, hottest at the base"""
    hs = max(4, h // 3)
    n = fbm(w, hs, 9 * SS, seed)                 # noise stretched upwards: flame tongues
    n = np.asarray(Image.fromarray((n * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)) / 255.0
    n2 = fbm(w, h, 24 * SS, seed + 5, 3)
    ys = np.linspace(0, 1, h)[:, None]          # 1 at the base (bottom row)
    xs = np.linspace(-1, 1, w)[None, :]
    shape = np.clip(1 - np.abs(xs) ** 1.5, 0, 1)
    i = (n * 0.75 + n2 * 0.25) * 1.5 * shape - (1 - ys) ** 1.3 * 0.62 + ys ** 3 * 0.3 * shape - 0.15
    return np.clip(i * 1.6, 0, 1)
FIRE_MAP = [(0.0, (0, 0, 0)), (0.25, (90, 10, 0)), (0.45, (210, 50, 0)), (0.62, (255, 130, 10)), (0.8, (255, 215, 70)), (1.0, (255, 255, 220))]
def cmap(i, stops):
    out = np.zeros(i.shape + (3,))
    for k in range(len(stops) - 1):
        t0, c0 = stops[k]; t1, c1 = stops[k + 1]
        m = (i >= t0) & (i <= t1)
        u = ((i - t0) / (t1 - t0))[m][:, None]
        out[m] = np.array(c0) * (1 - u) + np.array(c1) * u
    return out
def fire(im, cx, base, w, h, seed):
    i = fire_layer(int(w), int(h), seed)
    rgb = cmap(i, FIRE_MAP)
    a = np.clip((i - 0.22) * 4, 0, 1)
    arr = np.asarray(im).astype(float)
    x0, y0 = int(cx - w / 2), int(base - h)
    sub = arr[y0:y0 + int(h), x0:x0 + int(w)]
    sub[:] = sub * (1 - a[..., None]) + np.maximum(sub, rgb) * a[..., None]
    im = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
    return glow(im, cx, base - h * 0.3, w * 0.8, (255, 110, 20), 0.6)
def smoke_col(im, x, base, w, h, drift, seed):
    """a dark smoke column rising from x, leaning with the wind, lit orange from below"""
    hh, ww = int(h), int(w + abs(drift) + w)
    n = fbm(ww, hh, 30 * SS, seed)
    ys = np.linspace(0, 1, hh)[:, None]        # 1 at the bottom row
    xs = np.arange(ww)[None, :]
    cxl = w + drift * (1 - ys)                   # centre line drifts with height
    width = w * 0.45 + w * 1.6 * (1 - ys)
    d = np.abs(xs - cxl) / width
    a = np.clip((1 - d) * 2.2 + (n - 0.5) * 2.0, 0, 1) * np.clip((ys + 0.1) * 1.5, 0, 1) ** 0.4 * 0.95
    lit = np.clip(ys - 0.55, 0, 1) * 2.2
    col = np.stack([16 + 150 * lit + 26 * n, 13 + 55 * lit + 20 * n, 14 + 8 * lit + 18 * n], -1)
    arr = np.asarray(im).astype(float)
    X0, Y0 = int(x - w), int(base - h)
    X1, Y1 = min(arr.shape[1], X0 + ww), min(arr.shape[0], Y0 + hh)
    sx0, sy0 = max(0, -X0), max(0, -Y0)
    sub = arr[max(0, Y0):Y1, max(0, X0):X1]
    aa = a[sy0:sy0 + sub.shape[0], sx0:sx0 + sub.shape[1]][..., None]
    cc = col[sy0:sy0 + sub.shape[0], sx0:sx0 + sub.shape[1]]
    sub[:] = sub * (1 - aa) + cc * aa
    return Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))

def ship_shaded(im, name, x, wl, length_px, top, bot, flip=False, rim=None):
    """ship polygons filled with a vertical light gradient (top colour at the deck,
    bottom at the keel), optional rim light along the upper edges"""
    mask = Image.new('L', im.size, 0)
    k, x0, T = ship(mask, name, x, wl, length_px, (255,), (255,), flip)
    s = SHIPS[name]
    ys = [T(p)[1] for it in s.items for p in it[1]]
    y0, y1 = int(min(ys)), int(max(ys)) + 1
    grad = Image.new('RGB', im.size, bot)
    d = ImageDraw.Draw(grad)
    for y in range(y0, y1):
        t = (y - y0) / max(1, y1 - y0)
        d.line([(0, y), (W, y)], fill=lerp(top, bot, t ** 0.8))
    im.paste(grad, (0, 0), mask)
    if rim:
        edge = mask.filter(ImageFilter.FIND_EDGES)
        up = ImageChops.subtract(edge, ImageChops.offset(mask, 0, 2))
        rimimg = Image.new('RGB', im.size, rim)
        im.paste(rimimg, (0, 0), up.point(lambda v: 160 if v > 60 else 0))
    return im

def flames(im, cx, base, w, h, n=60):
    lay = Image.new('RGB', im.size, (0, 0, 0)); d = ImageDraw.Draw(lay)
    for i in range(n):
        x = cx + R.uniform(-w / 2, w / 2)
        hh = h * R.uniform(0.3, 1.0) * (1 - abs(x - cx) / w)
        ww = R.uniform(6, 16) * SS
        for k, col in ((1.0, (200, 40, 0)), (0.75, (255, 120, 10)), (0.45, (255, 210, 60)), (0.2, (255, 250, 200))):
            d.polygon([(x - ww * k, base), (x + R.uniform(-4, 4) * SS, base - hh * k), (x + ww * k, base)], fill=col)
    soft = lay.filter(ImageFilter.GaussianBlur(3 * SS))
    im.paste(ImageChops.lighter(im, lay), (0, 0))
    return ImageChops.add(im, soft.point(lambda v: v // 2))

def smoke(im, x, y, n, drift):
    lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); d = ImageDraw.Draw(lay)
    for i in range(n):
        t = i / n
        cx = x + drift * t * W * 0.35 + R.uniform(-10, 10) * SS * (1 + t * 3)
        cy = y - t * H * 0.55
        r = (14 + 70 * t) * SS * R.uniform(0.7, 1.2)
        glowc = int(140 * (1 - t) ** 3)
        c = (40 + glowc, 30 + glowc // 3, 28, int(170 * (1 - t * 0.6)))
        d.ellipse([cx - r, cy - r * 0.7, cx + r, cy + r * 0.7], fill=c)
    lay = lay.filter(ImageFilter.GaussianBlur(6 * SS))
    base = im.convert('RGBA'); base.alpha_composite(lay)
    return base.convert('RGB')

def beam(im, x0, y0, x1, y1, w1, a=60):
    lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); d = ImageDraw.Draw(lay)
    ang = math.atan2(y1 - y0, x1 - x0); nx, ny = -math.sin(ang), math.cos(ang)
    d.polygon([(x0, y0), (x1 + nx * w1, y1 + ny * w1), (x1 - nx * w1, y1 - ny * w1)], fill=(220, 225, 255, a))
    lay = lay.filter(ImageFilter.GaussianBlur(5 * SS))
    b = im.convert('RGBA'); b.alpha_composite(lay); return b.convert('RGB')

def splash(im, x, base, h):
    lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); d = ImageDraw.Draw(lay)
    for i in range(30):
        xx = x + R.gauss(0, 5 * SS); hh = h * R.uniform(0.4, 1)
        d.line([(xx, base), (xx + R.uniform(-6, 6) * SS, base - hh)], fill=(230, 235, 245, 150), width=3 * SS)
    d.ellipse([x - 22 * SS, base - 8 * SS, x + 22 * SS, base + 4 * SS], fill=(220, 230, 240, 120))
    lay = lay.filter(ImageFilter.GaussianBlur(2 * SS))
    b = im.convert('RGBA'); b.alpha_composite(lay); return b.convert('RGB')

def splashpic():
    HZ, UW = 150 * SS, 206 * SS
    im = Image.new('RGB', (W, H))
    vgrad(im, 0, HZ, [(0, (4, 6, 24)), (0.45, (22, 14, 52)), (0.75, (90, 30, 50)), (0.92, (190, 70, 40)), (1, (230, 120, 50))])
    d = ImageDraw.Draw(im)
    for i in range(160):                       # stars, brighter high up
        x, y = R.uniform(0, W), R.uniform(0, HZ * 0.6)
        b = int(R.uniform(80, 255) * (1 - y / (HZ * 0.7)))
        d.point((x, y), fill=(b, b, min(255, b + 20)))
        if b > 200: d.point((x + 1, y), fill=(b // 2, b // 2, b // 2))
    # Sicilian coast far away
    pts = [(0, HZ)]
    for x in range(0, W + 1, 8):
        pts.append((x, HZ - (6 + 5 * math.sin(x / 70) + 3 * math.sin(x / 23) + (14 if 860 * SS // 2 < x < 1100 * SS // 2 else 0) * math.sin((x - 430 * SS) / 240 * math.pi) ** 2) * SS))
    pts.append((W, HZ)); d.polygon(pts, fill=(60, 26, 40))
    # sea
    vgrad(im, HZ, UW, [(0, (70, 30, 40)), (0.3, (26, 20, 40)), (1, (8, 12, 30))])
    # star shells
    for sx, sy, r in ((150 * SS, 40 * SS, 70 * SS), (560 * SS, 28 * SS, 55 * SS)):
        im = glow(im, sx, sy, r * 2.2, (255, 160, 60), 0.9)
        im = glow(im, sx, sy, r * 0.5, (255, 250, 210), 1.4)
        d = ImageDraw.Draw(im); d.line([(sx, sy - 6 * SS), (sx + 3 * SS, sy - 22 * SS)], fill=(200, 190, 170), width=SS)
        d.ellipse([sx - 7 * SS, sy - 30 * SS, sx + 13 * SS, sy - 20 * SS], outline=(180, 170, 150))
    # tanker, broken-backed, burning
    TX = 140 * SS
    im = smoke_col(im, TX + 95 * SS, HZ - 10 * SS, 70 * SS, 150 * SS, 230 * SS, 7)
    im = fire(im, TX + 95 * SS, HZ + 2 * SS, 190 * SS, 80 * SS, 3)          # behind the hull
    ship(im, 'tanker', TX, HZ + 2 * SS, 220 * SS, (14, 10, 12), (26, 20, 22))
    im = fire(im, TX + 70 * SS, HZ + 3 * SS, 120 * SS, 36 * SS, 11)         # on deck, in front
    im = fire(im, TX + 150 * SS, HZ + 4 * SS, 90 * SS, 16 * SS, 13)         # burning oil on the water
    # Italian destroyer firing, searchlight
    DX = 400 * SS
    ship(im, 'soldati', DX, HZ + 1 * SS, 200 * SS, (14, 14, 20), (26, 26, 34), flip=True)
    im = beam(im, DX + 60 * SS, HZ - 34 * SS, DX - 140 * SS, 10 * SS, 50 * SS, 34)
    im = glow(im, DX + 22 * SS, HZ - 12 * SS, 14 * SS, (255, 200, 100), 1.2)
    im = glow(im, DX + 60 * SS, HZ - 34 * SS, 12 * SS, (230, 235, 255), 1.6)
    for x, h in ((250 * SS, 34 * SS), (350 * SS, 48 * SS), (372 * SS, 30 * SS)):
        im = splash(im, x, HZ + 6 * SS, h)
    # reflections of the fire and the shells on the water
    d = ImageDraw.Draw(im)
    for y in range(HZ + 2, UW, 2):
        t = (y - HZ) / (UW - HZ)
        for cx, wd, col in ((TX + 90 * SS, 130 * SS, (255, 150, 50)), (150 * SS, 40 * SS, (255, 200, 120)), (560 * SS, 30 * SS, (255, 200, 120))):
            n = int(10 * (1 - t))
            for _ in range(n):
                x = cx + R.gauss(0, wd * (0.4 + t))
                l = R.uniform(4, 22) * SS
                b = (1 - t) ** 1.5
                d.line([(x - l, y), (x + l, y)], fill=lerp((10, 14, 30), col, b * R.uniform(0.4, 1)), width=1)
    for y in range(HZ + 4, UW, 5 * SS // 2):     # dark wave lines
        for _ in range(40):
            x = R.uniform(0, W); l = R.uniform(10, 40) * SS * (y - HZ) / (UW - HZ)
            d.line([(x, y), (x + l, y)], fill=(6, 8, 22), width=1)
    # surface line and the cut-away under water
    vgrad(im, UW, H, [(0, (14, 50, 70)), (0.5, (6, 26, 48)), (1, (2, 8, 22))])
    lay = Image.new('RGBA', im.size, (0, 0, 0, 0)); dl = ImageDraw.Draw(lay)
    for i in range(14):                           # light rays from the fire above
        x = R.uniform(0, W); w = R.uniform(10, 40) * SS
        dl.polygon([(x, UW), (x + w, UW), (x + w * 3 - 60 * SS, H), (x - 60 * SS, H)], fill=(255, 140, 60, 18))
    lay = lay.filter(ImageFilter.GaussianBlur(4 * SS))
    b = im.convert('RGBA'); b.alpha_composite(lay); im = b.convert('RGB')
    d = ImageDraw.Draw(im)
    for x in range(0, W, 3):
        y = UW + 2 * SS * math.sin(x / (14 * SS)) + SS * math.sin(x / (5 * SS))
        d.line([(x, y - SS), (x + 3, y - SS)], fill=(160, 120, 100), width=SS)
    # HMS UNDERTOW at periscope depth, bow left
    im = ship_shaded(im, 'uclass', 70 * SS, UW + 40 * SS, 500 * SS, (96, 110, 118), (14, 22, 30), flip=True, rim=(190, 140, 110))
    hl = Image.new('RGBA', im.size, (0, 0, 0, 0)); dh = ImageDraw.Draw(hl)
    dh.rectangle([0, UW + 10 * SS, W, UW + 26 * SS], fill=(255, 160, 90, 22))   # light on the upper hull
    hl = hl.filter(ImageFilter.GaussianBlur(6 * SS))
    b = im.convert('RGBA'); b.alpha_composite(hl); im = b.convert('RGB')
    d = ImageDraw.Draw(im)
    for i in range(50):                           # bubbles, plankton
        x, y = R.uniform(0, W), R.uniform(UW + 10, H)
        r = R.uniform(0.5, 2) * SS
        d.ellipse([x - r, y - r, x + r, y + r], outline=(70, 120, 140))
    for i in range(7):                            # a shoal of small fish
        x, y = 540 * SS + R.uniform(-30, 30) * SS, 280 * SS + R.uniform(-10, 10) * SS
        d.polygon([(x, y), (x + 8 * SS, y - 2 * SS), (x + 10 * SS, y), (x + 8 * SS, y + 2 * SS)], fill=(30, 60, 70))
    return im

def finish(im):
    im = im.resize((640, 304), Image.LANCZOS)
    pal = im.quantize(220, method=Image.Quantize.MEDIANCUT)
    pl = pal.getpalette()[:220 * 3]
    pl += [0] * (220 * 3 - len(pl))
    pal.putpalette(pl + pl[:32 * 3])            # 256 entries, or dark colours dither into 220..255
    q = im.quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG)
    a = np.asarray(q).copy()
    a[a >= 220] -= 220
    q = Image.fromarray(a.astype(np.uint8), 'P')
    q.putpalette(pl)
    return im, q

PICS = {'splash': splashpic}
if __name__ == '__main__':
    for n, f in PICS.items():
        im, q = finish(f())
        im.save('/tmp/art_%s.png' % n); q.convert('RGB').save('/tmp/art_%s_q.png' % n)
        print(n)
