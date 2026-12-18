# exec'd from gen.py (after pics.py): career finale picture, 160 x 152, 19 bands of 8 colours
# Evening in Grand Harbour, Malta: HMS UNDERTOW moored at the quay flying the Jolly Roger,
# crew on deck, cheering crowd, Valletta's bastions and dome, fireworks and signal flares.
# Drawn at 640 x 304 (one picture pixel = 4 x 2), reduced, then each band is cut to 8 colours.
from PIL import Image as _Im, ImageDraw as _Dr
import math as _m, random as _r

FC = {  # name: (r 0..7, g 0..7, b 0..3)
 'sky0': (0, 0, 1), 'sky1': (1, 0, 2), 'sky2': (3, 1, 2), 'sky3': (6, 2, 1), 'sky4': (7, 4, 1),
 'sand': (6, 5, 1), 'sandd': (4, 3, 0), 'sandl': (7, 6, 2), 'win': (7, 6, 0), 'dome': (5, 4, 1),
 'stone': (3, 3, 1), 'stoned': (2, 2, 1), 'hull': (1, 1, 1), 'hullh': (3, 3, 2), 'black': (0, 0, 0),
 'white': (7, 7, 3), 'red': (6, 0, 0), 'gold': (7, 6, 0), 'green': (2, 7, 1), 'blue': (1, 2, 3),
 'navy': (0, 0, 2), 'skin': (7, 5, 2), 'wat0': (0, 1, 2), 'wat1': (0, 0, 1), 'refl': (7, 4, 0),
}
_rgb = {k: (v[0] * 255 // 7, v[1] * 255 // 7, v[2] * 255 // 3) for k, v in FC.items()}
_names = list(FC)
_idx = {n: i for i, n in enumerate(_names)}
W2, H2 = 640, 304
im = _Im.new('P', (W2, H2), _idx['sky0'])
im.putpalette(sum((list(_rgb[n]) for n in _names), []) + [0] * (768 - 3 * len(_names)))
d = _Dr.Draw(im)
def F(n): return _idx[n]

# sky: evening gradient
bands = [(0, 'sky0'), (40, 'sky1'), (80, 'sky2'), (112, 'sky3'), (136, 'sky4')]
for i, (y0, c) in enumerate(bands):
    y1 = bands[i + 1][0] if i + 1 < len(bands) else 170
    d.rectangle([0, y0, W2, y1], fill=F(c))
# dithered seams between the sky bands
for y0, c in bands[1:]:
    prev = bands[bands.index((y0, c)) - 1][1]
    for x in range(0, W2, 8):
        d.rectangle([x, y0, x + 3, y0 + 3], fill=F(prev))
# stars
_r.seed(3)
for i in range(40):
    x, y = _r.randrange(W2), _r.randrange(0, 60)
    d.rectangle([x, y, x + 3, y + 1], fill=F('white'))
# fireworks
def burst(cx, cy, r, col, n=14):
    for k in range(n):
        a = 2 * _m.pi * k / n
        for t in (0.35, 0.55, 0.75, 0.95):
            x = cx + r * t * _m.cos(a) * 1.0
            y = cy + r * t * _m.sin(a) * 0.5
            d.rectangle([x - 3, y - 1, x + 3, y + 1], fill=F(col))
    d.rectangle([cx - 4, cy - 2, cx + 4, cy + 2], fill=F('white'))
burst(120, 40, 90, 'gold'); burst(500, 30, 80, 'red'); burst(330, 70, 60, 'green', 12); burst(210, 96, 44, 'white', 10)
# a falling signal flare trail
for y in range(20, 100, 6):
    d.rectangle([250 + y // 6, y, 252 + y // 6, y + 2], fill=F('gold'))

# Valletta: bastion wall, buildings, dome and belfries
d.polygon([(0, 150), (60, 140), (640, 140), (640, 200), (0, 200)], fill=F('sandd'))
for x in range(0, W2, 64):                       # wall courses
    d.rectangle([x, 168, x + 60, 170], fill=F('sand'))
d.rectangle([0, 180, W2, 200], fill=F('sand'))
_r.seed(11)
x = 0
while x < W2:
    bw = _r.choice((36, 44, 52, 60)); h = _r.choice((24, 32, 40, 48))
    d.rectangle([x, 140 - h, x + bw - 4, 140], fill=F(_r.choice(('sand', 'sandl', 'sand'))))
    for wx in range(x + 6, x + bw - 10, 12):       # lit windows
        for wy in range(140 - h + 6, 136, 10):
            if _r.random() < 0.55:
                d.rectangle([wx, wy, wx + 4, wy + 4], fill=F('win'))
    x += bw
# dome with lantern, two belfries
d.ellipse([330, 58, 410, 118], fill=F('dome'))
d.rectangle([330, 88, 410, 120], fill=F('sand'))
d.rectangle([364, 44, 376, 60], fill=F('dome')); d.rectangle([368, 36, 372, 44], fill=F('white'))
for bx in (290, 430):
    d.rectangle([bx, 70, bx + 24, 120], fill=F('sandl'))
    d.rectangle([bx + 8, 80, bx + 16, 92], fill=F('black'))
    d.polygon([(bx - 2, 70), (bx + 12, 54), (bx + 26, 70)], fill=F('dome'))
# Union flag and Malta flag on the bastion
d.line([(80, 60), (80, 112)], fill=F('white'), width=2)
d.rectangle([82, 60, 122, 80], fill=F('blue')); d.line([(82, 60), (122, 80)], fill=F('white'), width=4)
d.line([(82, 80), (122, 60)], fill=F('white'), width=4); d.rectangle([98, 60, 106, 80], fill=F('white'))
d.rectangle([82, 68, 122, 72], fill=F('red')); d.rectangle([100, 60, 104, 80], fill=F('red'))
d.line([(560, 64), (560, 112)], fill=F('white'), width=2)
d.rectangle([562, 64, 581, 84], fill=F('white')); d.rectangle([582, 64, 602, 84], fill=F('red'))

# quay with the cheering crowd
d.rectangle([0, 200, W2, 222], fill=F('stone'))
d.rectangle([0, 220, W2, 224], fill=F('stoned'))
_r.seed(5)
for px in range(8, W2, 14):
    c = _r.choice(('navy', 'white', 'red', 'blue', 'sandd', 'navy'))
    up = _r.random() < 0.5
    d.rectangle([px, 202, px + 8, 214], fill=F(c))            # body
    d.rectangle([px + 2, 196, px + 6, 201], fill=F('skin'))    # head
    if up:                                                    # waving arm / cap in the air
        d.rectangle([px + 8, 188, px + 10, 200], fill=F('skin'))
        if _r.random() < 0.4:
            d.rectangle([px + 7, 184, px + 12, 187], fill=F('white'))

# water
d.rectangle([0, 224, W2, H2], fill=F('wat0'))
for y in range(232, H2, 8):
    for x in range((y * 37) % 48, W2, 48):
        d.rectangle([x, y, x + 20, y + 1], fill=F('wat1'))
# reflections of the fireworks and windows
for x in (120, 330, 500):
    for y in range(240, H2, 10):
        d.rectangle([x - 12 + (y % 20), y, x + 4 + (y % 20), y + 2], fill=F('refl'))

# the submarine, moored alongside
hull = [(60, 250), (90, 238), (540, 236), (592, 242), (604, 250), (560, 270), (96, 270)]
d.polygon(hull, fill=F('hull'))
d.rectangle([96, 236, 560, 240], fill=F('hullh'))                        # casing
d.polygon([(272, 238), (288, 168), (368, 168), (380, 238)], fill=F('hull'))  # conning tower
d.rectangle([290, 170, 366, 174], fill=F('hullh'))
d.rectangle([318, 100, 322, 170], fill=F('hullh'))                        # periscopes
d.rectangle([342, 122, 346, 170], fill=F('hullh'))
d.rectangle([216, 226, 246, 236], fill=F('hull')); d.rectangle([246, 228, 272, 231], fill=F('hull'))  # 12-pdr
d.rectangle([150, 252, 520, 254], fill=F('hullh'))                        # waterline glint
# Jolly Roger at the periscope: skull and crossbones, white bars for the ships sunk
d.rectangle([258, 102, 316, 132], fill=F('black'))
d.ellipse([266, 104, 284, 116], fill=F('white')); d.rectangle([270, 114, 280, 119], fill=F('white'))
d.rectangle([270, 108, 273, 111], fill=F('black')); d.rectangle([277, 108, 280, 111], fill=F('black'))
d.line([(264, 120), (288, 130)], fill=F('white'), width=3); d.line([(264, 130), (288, 120)], fill=F('white'), width=3)
for k in range(4):
    d.rectangle([294 + k * 5, 106, 296 + k * 5, 128], fill=F('white'))
# White Ensign at the stern
d.line([(560, 238), (560, 194)], fill=F('white'), width=2)
d.rectangle([562, 194, 606, 218], fill=F('white'))
d.rectangle([582, 194, 586, 218], fill=F('red')); d.rectangle([562, 204, 606, 208], fill=F('red'))
d.rectangle([562, 194, 580, 204], fill=F('blue'))
# bunting from bow to periscope to stern
def bunting(p0, p1, n):
    cols = ('red', 'white', 'blue', 'gold')
    for k in range(n + 1):
        t = k / n
        x = p0[0] + (p1[0] - p0[0]) * t
        y = p0[1] + (p1[1] - p0[1]) * t + 16 * _m.sin(_m.pi * t)
        d.polygon([(x - 4, y), (x + 4, y), (x, y + 8)], fill=F(cols[k % 4]))
bunting((92, 236), (318, 102), 16)
bunting((346, 124), (560, 196), 13)
# crew on the casing and the bridge
for cx in list(range(110, 262, 20)) + list(range(392, 540, 20)):
    d.rectangle([cx, 220, cx + 8, 236], fill=F('navy'))
    d.rectangle([cx + 2, 213, cx + 6, 219], fill=F('skin'))
    d.rectangle([cx + 1, 209, cx + 7, 212], fill=F('white'))
    if cx % 40 == 10:
        d.rectangle([cx + 8, 204, cx + 10, 216], fill=F('skin'))
for cx in (294, 352):
    d.rectangle([cx, 156, cx + 8, 168], fill=F('navy'))
    d.rectangle([cx + 2, 149, cx + 6, 155], fill=F('skin'))
    d.rectangle([cx + 1, 146, cx + 7, 148], fill=F('white'))
d.rectangle([326, 150, 336, 168], fill=F('navy'))          # the captain, waving his cap
d.rectangle([328, 142, 334, 149], fill=F('skin'))
d.rectangle([336, 130, 338, 146], fill=F('skin')); d.rectangle([333, 126, 341, 129], fill=F('white'))
# mooring lines
d.line([(92, 240), (50, 222)], fill=F('sandl'), width=2); d.line([(580, 240), (620, 222)], fill=F('sandl'), width=2)

# reduce: one picture pixel = 4 x 2; take the most common colour of each 4 x 2 block
src = im.load()
fin = [[None] * PW for _ in range(PH)]
for y in range(PH):
    for x in range(PW):
        cnt = {}
        for yy in (2 * y, 2 * y + 1):
            for xx in range(4 * x, 4 * x + 4):
                c = src[xx, yy]; cnt[c] = cnt.get(c, 0) + 1
        fin[y][x] = _names[max(cnt, key=lambda c: (cnt[c], -c))]
# at most 8 colours per band: map the rarest onto the nearest kept colour
def _dist(a, b):
    return sum((p - q) ** 2 for p, q in zip(_rgb[a], _rgb[b]))
fband = []
for b in range(NB):
    cnt = {}
    for y in range(b * 8, b * 8 + 8):
        for c in fin[y]:
            cnt[c] = cnt.get(c, 0) + 1
    keep = sorted(cnt, key=lambda c: -cnt[c])[:8]
    for y in range(b * 8, b * 8 + 8):
        for x in range(PW):
            if fin[y][x] not in keep:
                fin[y][x] = min(keep, key=lambda k: _dist(k, fin[y][x]))
    fband.append(keep + [keep[0]] * (8 - len(keep)))
for n, v in FC.items():
    COL[n] = nick(*v)
fbytes, fpals = render(fin, fband)
wbin('finale.bin', fbytes + fpals)
# preview (4 x 2 pixels) for checking
_pv = _Im.new('RGB', (PW * 4, PH * 2))
_pp = _pv.load()
for y in range(PH * 2):
    for x in range(PW * 4):
        _pp[x, y] = _rgb[fin[y // 2][x // 4]]
_pv.save(os.path.join(OUT, 'finale_preview.png'))
