# exec'd from gen.py (after finale.py): KIKÉPZÉS (training) end picture, 160 x 152, 19 bands
# of 8 colours.  A bright morning off Malta: HMS UNDERTOW under way on the surface, the crew
# on the bridge, the "BZ" (well done) flag hoist on the periscope standard, gulls.
# Drawn at 640 x 304 (one picture pixel = 4 x 2), reduced, then each band is cut to 8 colours.
from PIL import Image as _Im, ImageDraw as _Dr
import math as _m, random as _r

FC = {  # name: (r 0..7, g 0..7, b 0..3)
 'sky0': (1, 3, 3), 'sky1': (2, 4, 3), 'sky2': (3, 5, 3), 'sky3': (5, 6, 3), 'sky4': (7, 7, 2),
 'sand': (6, 5, 1), 'sandd': (4, 3, 0), 'sandl': (7, 6, 2), 'win': (7, 6, 0), 'dome': (5, 4, 1),
 'stone': (3, 3, 1), 'stoned': (2, 2, 1), 'hull': (1, 1, 1), 'hullh': (3, 3, 2), 'black': (0, 0, 0),
 'white': (7, 7, 3), 'red': (6, 0, 0), 'gold': (7, 6, 0), 'green': (2, 7, 1), 'blue': (1, 2, 3),
 'navy': (0, 0, 2), 'skin': (7, 5, 2), 'wat0': (0, 2, 2), 'wat1': (0, 1, 2), 'refl': (7, 7, 2), 'foam': (6, 7, 3), 'yel': (7, 7, 0),
}
_rgb = {k: (v[0] * 255 // 7, v[1] * 255 // 7, v[2] * 255 // 3) for k, v in FC.items()}
_names = list(FC)
_idx = {n: i for i, n in enumerate(_names)}
W2, H2 = 640, 304
im = _Im.new('P', (W2, H2), _idx['sky0'])
im.putpalette(sum((list(_rgb[n]) for n in _names), []) + [0] * (768 - 3 * len(_names)))
d = _Dr.Draw(im)
def F(n): return _idx[n]


# sky: morning gradient, light towards the horizon
bands = [(0, 'sky0'), (36, 'sky1'), (72, 'sky2'), (104, 'sky3'), (128, 'sky4')]
for i, (y0, c) in enumerate(bands):
    y1 = bands[i + 1][0] if i + 1 < len(bands) else 150
    d.rectangle([0, y0, W2, y1], fill=F(c))
for y0, c in bands[1:]:
    prev = bands[bands.index((y0, c)) - 1][1]
    for x in range(0, W2, 8):
        d.rectangle([x, y0, x + 3, y0 + 3], fill=F(prev))
# the sun, low in the east, and its glitter path
d.ellipse([500, 96, 560, 136], fill=F('yel'))
d.ellipse([510, 102, 550, 130], fill=F('white'))
# a few clouds
for cx, cy, cw in ((120, 40, 90), (300, 24, 70), (420, 60, 60)):
    d.ellipse([cx - cw, cy - 10, cx + cw, cy + 10], fill=F('white'))
    d.ellipse([cx - cw // 2, cy - 20, cx + cw // 3, cy + 4], fill=F('white'))
# Malta on the horizon: low hills, Valletta's dome
d.polygon([(0, 150), (0, 128), (40, 124), (90, 128), (150, 120), (210, 130), (260, 140), (300, 150)], fill=F('sandd'))
d.rectangle([60, 116, 130, 128], fill=F('sand'))
d.ellipse([84, 104, 104, 120], fill=F('dome')); d.rectangle([92, 98, 96, 106], fill=F('sand'))
d.rectangle([140, 112, 146, 124], fill=F('sandl'))   # lighthouse
# sea
d.rectangle([0, 150, W2, H2], fill=F('wat0'))
for y in range(156, H2, 8):
    for x in range((y * 37) % 48, W2, 48):
        d.rectangle([x, y, x + 20, y + 1], fill=F('wat1'))
for y in range(152, 300, 6):                       # glitter under the sun
    gw = 8 + (y - 150) // 4
    x = 530 + ((y * 13) % 17) - 8
    d.rectangle([x - gw // 2, y, x + gw // 2, y + 1], fill=F("refl"))
# the submarine under way (bow to the left)
hull = [(70, 246), (96, 232), (520, 232), (580, 238), (596, 246), (560, 262), (110, 262)]
d.polygon(hull, fill=F('hull'))
d.rectangle([100, 230, 540, 234], fill=F('hullh'))
d.polygon([(262, 234), (278, 164), (358, 164), (372, 234)], fill=F('hull'))   # conning tower
d.rectangle([280, 166, 356, 170], fill=F('hullh'))
d.rectangle([308, 92, 312, 166], fill=F('hullh'))                             # periscope standard
d.rectangle([332, 116, 336, 166], fill=F('hullh'))
d.rectangle([206, 222, 236, 232], fill=F('hull')); d.rectangle([180, 224, 206, 227], fill=F('hull'))  # 12-pdr forward
# bow wave and wake
d.polygon([(64, 248), (40, 256), (70, 252), (96, 258)], fill=F('foam'))
for k in range(8):
    d.rectangle([40 - k * 4, 250 + k * 2, 60 - k * 2, 251 + k * 2], fill=F('foam'))
for x in range(600, W2, 10):
    d.rectangle([x, 246 + (x % 20) // 4, x + 6, 248 + (x % 20) // 4], fill=F('foam'))
d.rectangle([120, 262, 560, 264], fill=F('foam'))
# signal hoist "BZ" (well done) from the periscope standard to the bow
# B: red swallow-tailed burgee; Z: four triangles (yellow, black, red, blue)
d.line([(310, 92), (96, 230)], fill=F('white'), width=1)
bx, by = 250, 131
d.polygon([(bx, by), (bx + 26, by), (bx + 18, by + 9), (bx + 26, by + 18), (bx, by + 18)], fill=F('red'))
zx, zy = 210, 157
d.polygon([(zx, zy), (zx + 24, zy), (zx + 12, zy + 9)], fill=F('yel'))
d.polygon([(zx, zy), (zx + 12, zy + 9), (zx, zy + 18)], fill=F('black'))
d.polygon([(zx, zy + 18), (zx + 12, zy + 9), (zx + 24, zy + 18)], fill=F('red'))
d.polygon([(zx + 24, zy), (zx + 12, zy + 9), (zx + 24, zy + 18)], fill=F('blue'))
# White Ensign at the stern
d.line([(540, 232), (540, 188)], fill=F('white'), width=2)
d.rectangle([542, 188, 586, 212], fill=F('white'))
d.rectangle([562, 188, 566, 212], fill=F('red')); d.rectangle([542, 198, 586, 202], fill=F('red'))
d.rectangle([542, 188, 560, 198], fill=F('blue'))
# crew on the bridge: officers saluting, lookouts
for cx in (284, 304, 324, 344):
    d.rectangle([cx, 150, cx + 8, 164], fill=F('navy'))
    d.rectangle([cx + 2, 143, cx + 6, 149], fill=F('skin'))
    d.rectangle([cx + 1, 140, cx + 7, 142], fill=F('white'))
    d.rectangle([cx + 7, 140, cx + 10, 146], fill=F('skin'))        # salute
# seagulls
for gx, gy in ((150, 70), (190, 86), (420, 100), (460, 80), (600, 50)):
    d.line([(gx - 10, gy - 4), (gx, gy)], fill=F('white'), width=2)
    d.line([(gx, gy), (gx + 10, gy - 4)], fill=F('white'), width=2)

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
wbin('trainpic.bin', fbytes + fpals)
# preview (4 x 2 pixels) for checking
_pv = _Im.new('RGB', (PW * 4, PH * 2))
_pp = _pv.load()
for y in range(PH * 2):
    for x in range(PW * 4):
        _pp[x, y] = _rgb[fin[y // 2][x // 4]]
_pv.save(os.path.join(OUT, 'trainpic_preview.png'))
