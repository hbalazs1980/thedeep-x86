#!/usr/bin/env python3
"""Press photos for the newspaper page after a patrol (EP 299 "MALTA DISPATCH"): six grey scenes drawn
from the game's own ship sprites (tools/mkships.py), in 16 newsprint greys under a fine 45-degree
screen, 4 bits a pixel.  Output: src/gen/news.h / news.c.
  0 oil on the water (boat lost)   1 smoke over the coast   2 a merchantman going down
  3 a warship broken in two        4 a submarine in Grand Harbour   5 a submarine on patrol"""
import os, math, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(ROOT, 'src', 'gen')
W, H = 288, 184

# the ship sprites: run mkships.py up to its output loop, then render single kinds
src = open(os.path.join(ROOT, 'tools', 'mkships.py')).read()
src = src[:src.index('\nout, ws, hs = [], [], []')]
g = {'__name__': 'mkships', '__file__': os.path.join(ROOT, 'tools', 'mkships.py')}
exec(compile(src, 'mkships.py', 'exec'), g)
GREY = {**{176 + i: 120 - i * 18 for i in range(6)}, **{182 + i: 215 - i * 18 for i in range(6)},
        188: 230, 189: 90, 190: 235, 191: 90, 253: 140, 254: 190, 255: 60}

def sprite(kind):
    """-> RGBA-like (grey, alpha) image of a ship, bow to the left"""
    s, im, k, x1, ytop = g['render'](kind)
    data, w, h = g['shade'](kind, s, im, k, x1, ytop)
    a = np.frombuffer(bytes(data), np.uint8).reshape(g['H'], g['W'])[:h, :w]
    grey = np.vectorize(lambda v: GREY.get(int(v), 128))(a).astype(np.uint8)
    alpha = (a > 0).astype(np.uint8) * 255
    return Image.merge('LA', (Image.fromarray(grey), Image.fromarray(alpha)))

def sky_sea(hor, sky0=230, sky1=205, sea0=165, sea1=120, seed=1):
    rnd = random.Random(seed)
    im = Image.new('L', (W, H))
    d = ImageDraw.Draw(im)
    for y in range(H):
        if y < hor:
            t = y / max(1, hor)
            d.line([(0, y), (W, y)], fill=int(sky0 + (sky1 - sky0) * t))
        else:
            t = (y - hor) / max(1, H - hor)
            d.line([(0, y), (W, y)], fill=int(sea0 + (sea1 - sea0) * t))
    for i in range(260):                        # wavelets, longer and wider towards us
        y = rnd.uniform(hor + 2, H)
        t = (y - hor) / (H - hor)
        x = rnd.uniform(0, W); L = 3 + t * 16
        d.line([(x, y), (x + L, y)], fill=int(sea1 + 50 + rnd.uniform(-10, 20)), width=1)
        d.line([(x + 1, y + 1), (x + L - 1, y + 1)], fill=int(sea1 - 15), width=1)
    return im

def clouds(im, n, y0, y1, seed=2, shade=225):
    rnd = random.Random(seed)
    lay = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(lay)
    for i in range(n):
        cx, cy = rnd.uniform(-20, W + 20), rnd.uniform(y0, y1)
        for j in range(9):
            r = rnd.uniform(6, 16)
            ox, oy = cx + rnd.uniform(-22, 22), cy + rnd.uniform(-5, 4)
            d.ellipse([ox - r * 1.4, oy - r * 0.8, ox + r * 1.4, oy + r * 0.5], fill=255)
    lay = lay.filter(ImageFilter.GaussianBlur(3))
    im.paste(Image.new('L', (W, H), shade), (0, 0), lay)

def smoke(im, x, y, h, w0, w1, seed=3, dark=40, lean=0.5):
    rnd = random.Random(seed)
    lay = Image.new('L', (W, H), 0)
    d = ImageDraw.Draw(lay)
    n = int(h / 3)
    for i in range(n):
        t = i / n
        r = w0 + (w1 - w0) * t
        cx = x + lean * h * t * t + rnd.uniform(-3, 3) * (1 + t * 3)
        cy = y - h * t
        d.ellipse([cx - r, cy - r * 0.8, cx + r, cy + r * 0.8], fill=int(255 * (1 - 0.5 * t)))
    lay = lay.filter(ImageFilter.GaussianBlur(2.5))
    tone = Image.new('L', (W, H))
    for yy in range(H):                          # darker at the root, lighter where it spreads
        ImageDraw.Draw(tone).line([(0, yy), (W, yy)], fill=int(dark + (y - yy) / max(1, h) * 70) if yy < y else dark)
    im.paste(tone, (0, 0), lay)

def place(im, spr, x, y, scale, angle=0.0, crop=None, sink=False, under=0):
    """sprite with its waterline centre at (x, y); crop = (x0, x1) fraction of its length to keep;
    sink: what comes below y goes under the water"""
    bg = im.copy()
    if crop:
        w = spr.size[0]
        spr = spr.crop((int(w * crop[0]), 0, int(w * crop[1]), spr.size[1]))
    s = spr.resize((max(1, int(spr.size[0] * scale)), max(1, int(spr.size[1] * scale))), Image.LANCZOS)
    if angle:
        s = s.rotate(angle, resample=Image.BICUBIC, expand=True)
    grey, a = s.split()
    im.paste(grey, (int(x - s.size[0] / 2), int(y - s.size[1] + (s.size[1] * 0.02 if not angle else under))), a)
    if sink:
        im.paste(bg.crop((0, int(y) + 1, W, H)), (0, int(y) + 1))

def waterline(im, hor, y, x0, x1, c=120):
    d = ImageDraw.Draw(im)
    for xx in range(int(x0), int(x1)):
        d.point((xx, y + (xx % 3 == 0)), fill=c)

def scene(n):
    if n == 0:      # oil on the water: an empty grey sea, a slick, debris and a lifebuoy
        im = sky_sea(52, 200, 180, 150, 115, seed=10)
        clouds(im, 9, 4, 40, seed=11, shade=140)
        d = ImageDraw.Draw(im)
        rnd = random.Random(12)
        lay = Image.new('L', (W, H), 0)
        dl = ImageDraw.Draw(lay)
        for i in range(40):
            cx, cy = rnd.gauss(150, 60), rnd.gauss(120, 18)
            r = rnd.uniform(6, 22)
            dl.ellipse([cx - r * 2, cy - r * 0.35, cx + r * 2, cy + r * 0.35], fill=255)
        lay = lay.filter(ImageFilter.GaussianBlur(3))
        im.paste(Image.new('L', (W, H), 35), (0, 0), lay.point(lambda v: v * 0.8))
        for i in range(14):
            x, y = rnd.uniform(40, 260), rnd.uniform(95, 170)
            d.rectangle([x, y, x + rnd.uniform(3, 10), y + 2], fill=rnd.choice([30, 180]))
        d.ellipse([196, 140, 220, 150], outline=235, width=3)
        d.arc([196, 140, 220, 150], 200, 240, fill=40, width=3)
        return im
    if n == 1:      # smoke over the coast: hills, a viaduct with its middle span down, a column of smoke
        im = sky_sea(110, 225, 200, 160, 120, seed=20)
        d = ImageDraw.Draw(im)
        pts = [(0, 80)] + [(x, 80 - 22 * math.sin(x / 50.0) - 10 * math.sin(x / 13.0 + 1)) for x in range(0, W + 1, 4)] + [(W, 112), (0, 112)]
        d.polygon(pts, fill=95)
        d.polygon([(0, 112), (0, 96)] + [(x, 96 - 6 * math.sin(x / 20.0)) for x in range(0, W + 1, 4)] + [(W, 112)], fill=70)
        deck = 70
        for i in range(7):
            x = 40 + i * 32
            if i in (3,):
                continue
            d.rectangle([x - 4, deck, x + 4, 108], fill=150)
            d.rectangle([x + 3, deck, x + 4, 108], fill=110)
        d.rectangle([30, deck - 4, 130, deck], fill=165)
        d.rectangle([162, deck - 4, 270, deck], fill=165)
        d.polygon([(130, deck - 4), (138, deck + 10), (134, deck + 12), (126, deck)], fill=120)
        d.polygon([(162, deck - 4), (150, deck + 16), (155, deck + 18), (166, deck)], fill=120)
        for i in range(5):
            x = 32 + i * 32
            if i in (3,):
                continue
            d.arc([x - 2, deck + 2, x + 30, deck + 30], 180, 360, fill=110, width=2)
        smoke(im, 146, 104, 100, 7, 34, seed=21, dark=30, lean=0.4)
        d = ImageDraw.Draw(im)
        fr = random.Random(22)
        for i in range(12):                                # flames at the root
            x, y, r = 146 + fr.uniform(-9, 9), 101 + fr.uniform(-5, 4), fr.uniform(1.5, 3.5)
            d.ellipse([x - r, y - r * 1.4, x + r, y + r], fill=245)
        return im
    if n == 2:      # a merchantman going down by the stern, burning
        im = sky_sea(96, 230, 205, 165, 120, seed=30)
        clouds(im, 7, 6, 60, seed=31)
        place(im, sprite('freighter'), 150, 124, 0.5, angle=-10, sink=True, under=16)
        smoke(im, 140, 96, 90, 6, 30, seed=32, dark=35, lean=-0.6)
        d = ImageDraw.Draw(im)
        fr = random.Random(33)
        for i in range(14):                                # fire in the hold
            x, y, r = 140 + fr.uniform(-10, 10), 96 + fr.uniform(-4, 3), fr.uniform(1.5, 3.2)
            d.ellipse([x - r, y - r * 1.5, x + r, y + r], fill=fr.choice([235, 250]))
        waterline(im, 96, 120, 40, 260)
        return im
    if n == 3:      # a warship broken in two: bow up, stern under
        im = sky_sea(100, 225, 200, 160, 120, seed=40)
        clouds(im, 8, 6, 60, seed=41, shade=200)
        spr = sprite('destroyer')
        place(im, spr, 96, 134, 0.42, angle=-26, crop=(0.0, 0.48), sink=True, under=22)
        place(im, spr, 206, 132, 0.42, angle=16, crop=(0.55, 1.0), sink=True, under=14)
        smoke(im, 150, 118, 70, 5, 24, seed=42, dark=50, lean=0.3)
        waterline(im, 100, 124, 30, 270)
        return im
    if n == 4:      # a submarine coming home to Grand Harbour: bastions and a dome behind her
        im = sky_sea(112, 230, 210, 165, 130, seed=50)
        d = ImageDraw.Draw(im)
        d.polygon([(0, 112), (0, 70), (40, 70), (46, 62), (90, 62), (96, 74), (150, 74), (150, 60), (205, 60), (205, 76), (288, 76), (288, 112)], fill=140)
        d.pieslice([160, 38, 194, 72], 180, 360, fill=140)  # the dome of the Carmelite church
        d.rectangle([174, 26, 180, 40], fill=140)          # its lantern
        d.rectangle([238, 40, 246, 76], fill=150)          # a belfry
        d.polygon([(0, 112), (0, 92), (288, 98), (288, 112)], fill=115)   # the bastion wall
        for x in range(8, 288, 22):
            d.rectangle([x, 80, x + 4, 86], fill=70)       # windows
        place(im, sprite('allysub'), 150, 150, 0.42)
        waterline(im, 112, 150, 60, 240, c=150)
        return im
    # 5: a submarine on patrol, a long swell, gulls
    im = sky_sea(84, 230, 205, 165, 120, seed=60)
    clouds(im, 10, 4, 70, seed=61)
    place(im, sprite('allysub'), 146, 142, 0.56)
    waterline(im, 84, 140, 20, 280, c=170)
    d = ImageDraw.Draw(im)
    for x, y in ((60, 30), (75, 22), (230, 40)):
        d.line([(x - 5, y), (x, y + 2), (x + 5, y)], fill=60, width=1)
    return im

def press(im):
    """newsprint: a little sharper and harder, then 16 grey levels with a 45-degree screen of +-half a
    level laid over them, so that it reads as a printed photo at full size -> values 0 (ink) .. 15 (paper)"""
    im = im.filter(ImageFilter.UnsharpMask(radius=1.5, percent=80, threshold=2))
    a = np.asarray(im, np.float32) / 255.0
    a = np.clip((a - 0.08) / 0.86, 0, 1) ** 1.15
    yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
    scr = (np.cos((xx + yy) * math.pi / 2.5) + np.cos((xx - yy) * math.pi / 2.5)) * 0.25
    return np.clip(np.round(a * 15 + scr), 0, 15).astype(np.uint8)

out = []
prev = Image.new('L', (W * 3, H * 2), 255)
for n in range(6):
    im = scene(n)
    if os.environ.get('NEWS_GREY'): im.save('/tmp/news_grey%d.png' % n)
    b = press(im)
    prev.paste(Image.fromarray(b * 17), ((n % 3) * W, (n // 3) * H))
    out.append(((b[:, 0::2] << 4) | b[:, 1::2]).tobytes())
os.makedirs(os.path.join(ROOT, 'build'), exist_ok=True)
prev.save(os.path.join(ROOT, 'build', 'news_preview.png'))
hh = ['/* generated by tools/mknews.py: press photos for the newspaper page, 4 bits a pixel (0 ink .. 15 paper, high nibble first) */',
      '#define NEWS_W %d' % W, '#define NEWS_H %d' % H, '#define NEWS_N %d' % len(out),
      'extern const unsigned char news_pix[NEWS_N][NEWS_W / 2 * NEWS_H];']
cc = ['#include "news.h"', 'const unsigned char news_pix[NEWS_N][NEWS_W / 2 * NEWS_H] = {']
for d in out:
    cc.append('{' + ','.join(map(str, d)) + '},')
cc.append('};')
open(os.path.join(GEN, 'news.h'), 'w').write('\n'.join(hh) + '\n')
open(os.path.join(GEN, 'news.c'), 'w').write('\n'.join(cc) + '\n')
print('news photos', len(out))
