#!/usr/bin/env python3
"""Detailed ship sprites for the PC version, drawn from the manual's side-profile
geometry (tools/ep/shipsvg.py: hulls, superstructures, funnels, guns, masts in metres).
Each kind fills a 512 x 128 box (bow to the LEFT, waterline on the bottom row).
Palette classes (shaded per time of day by view.c):
176..181 hull (light..dark), 182..187 superstructure (light..dark),
188 lit window / light, 189 red cross, 190 hospital white, 191 hospital green."""
import os, math
from PIL import Image, ImageDraw
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(ROOT, 'src', 'gen')
W, H, SS = 512, 128, 4
KINDS = ('freighter', 'tanker', 'destroyer', 'torpboat', 'allysub', 'cruiser', 'ldd', 'hosp', 'allysub', 'dido', 'schooner', 'qschooner')

g = {'__name__': 'shipsvg', '__file__': os.path.join(ROOT, 'tools', 'ep', 'shipsvg.py')}
src = open(g['__file__']).read()
src = src[:src.index('\nfor f in (uclass')]
exec(compile(src, 'shipsvg.py', 'exec'), g)
Ship = g['Ship']
captured = {}
def _cap(self, name, scale_len, label=''):
    captured[name] = self
Ship.svg = _cap
for f in ('uclass', 'arethusa', 'dido', 'spica', 'freighter', 'tanker', 'hospital'):
    g[f]()
g['ldestroyer']('ldd')
g['ldestroyer']('soldati', italian=True)
def schooner(name, armed=False):
    '''two-masted Italian coasting schooner (EP 299): 35 m, gaff sails, a clipper bow with a bowsprit;
    the Q-ship has a 76 mm gun unmasked on the foredeck'''
    s = Ship(35, 2.0, 2.6)
    s.hull(bow_rake=5.0, stern_over=2.4, sheer_bow=1.2, sheer_stern=0.7, cruiser_stern=False)
    d = s.deck
    s.items.append(('line', [(39.5, d(35) + 1.0), (46.0, d(35) + 2.2)], g['DARK'], 0.35))           # bowsprit
    s.box(15.0, 20.0, 1.7, col=g['DECK'])                                                         # deckhouse
    s.box(4.0, 7.5, 1.4, col=g['DECK'])                                                           # after cabin
    b = d(12)
    s.items.append(('poly', [(12.6, b + 2.4), (12.6, b + 16.5), (1.0, b + 20.5), (-1.4, b + 2.6)], g['DECK']))   # mainsail
    s.items.append(('poly', [(12.6, b + 17.4), (12.6, b + 22.8), (2.2, b + 20.9)], g['DECK']))                   # main topsail
    s.items.append(('poly', [(24.6, b + 2.6), (24.6, b + 15.0), (14.4, b + 18.4), (13.8, b + 2.7)], g['DECK']))  # foresail
    s.items.append(('poly', [(25.4, b + 3.0), (25.4, b + 17.5), (37.5, b + 2.0)], g['DECK']))                    # forestaysail
    s.items.append(('poly', [(26.0, b + 18.6), (45.0, b + 2.6), (39.0, b + 2.3)], g['DECK']))                    # jib
    s.mast(12.6, 23.5, base=b, rake=0.6)
    s.mast(24.6, 21.0, base=b, rake=0.6)
    s.items.append(('line', [(24.0, b + 21.0), (12.0, b + 23.5)], g['DARK'], 0.15))               # triatic stay
    s.items.append(('line', [(24.0, b + 21.0), (46.0, d(35) + 2.2)], g['DARK'], 0.15))            # fore stay
    s.items.append(('line', [(12.0, b + 23.5), (-2.0, d(0) + 0.5)], g['DARK'], 0.15))             # backstay
    if armed:
        s.box(28.6, 33.4, 0.9, col=g['DARK'])                                                     # the dropped screen
        s.gun(31.0, size=1.1, base=d(31) + 0.9, facing=1)
    captured[name] = s
schooner('schooner')
schooner('qschooner', armed=True)
SRC = {'schooner': 'schooner', 'qschooner': 'qschooner', 'freighter': 'freighter', 'tanker': 'tanker', 'destroyer': 'soldati', 'torpboat': 'spica',
       'allysub': 'uclass', 'cruiser': 'arethusa', 'ldd': 'ldd', 'hosp': 'hospital', 'dido': 'dido'}
HULLC, SUPC, DARKC, DECKC = g['HULL'], g['SUP'], g['DARK'], g['DECK']

# class ids in the work image
C_HULL, C_SUP, C_DARK, C_DECK, C_FUN, C_WHITE, C_GREEN, C_RED, C_HWHITE2 = range(1, 10)
def cls_of(col):
    col = col.lower()
    return {HULLC: C_HULL, SUPC: C_SUP, DARKC: C_DARK, DECKC: C_DECK, '#111': C_DARK, '#3a2a22': C_FUN,
            '#f4f4f0': C_WHITE, '#2e8b3a': C_GREEN, '#c8102e': C_RED, '#d8d8d0': C_HWHITE2}.get(col, C_SUP)

def render(kind):
    s = captured[SRC[kind]]
    pts = [p for it in s.items for p in it[1]]
    x0 = min(p[0] for p in pts) - 0.5; x1 = max(p[0] for p in pts) + 0.5
    ytop = max(p[1] for p in pts) + 0.3
    k = min((W - 2) / (x1 - x0), (H - 1) / ytop)          # pixels per metre
    w = int(math.ceil((x1 - x0) * k)) + 1
    h = min(H, int(math.ceil(ytop * k - 1e-6)) + 1)
    def T(p, f=1):  # bow to the left: mirror x
        return ((x1 - p[0]) * k * f, (ytop - p[1]) * k * f)
    big = Image.new('P', (w * SS, h * SS), 0)
    d = ImageDraw.Draw(big)
    for it in s.items:
        if it[0] == 'poly':
            d.polygon([T(p, SS) for p in it[1]], fill=cls_of(it[2]))
    sm = big.resize((w, h), Image.NEAREST)  # placeholder, replaced by majority below
    bp = big.load(); out = Image.new('P', (w, h), 0); op = out.load()
    for y in range(h):
        for x in range(w):
            cnt = {}
            for yy in range(SS):
                for xx in range(SS):
                    c = bp[x * SS + xx, y * SS + yy]
                    cnt[c] = cnt.get(c, 0) + 1
            best = max(cnt.items(), key=lambda kv: (kv[1] if kv[0] else kv[1] - 3, kv[0]))
            op[x, y] = best[0] if (best[0] and best[1] >= 5) or (cnt.get(0, 0) < 10) else 0
            if not op[x, y]:
                nz = [(n, c) for c, n in cnt.items() if c]
                if nz and sum(n for n, _ in nz) >= 6:
                    op[x, y] = max(nz)[1]
    d2 = ImageDraw.Draw(out)
    for it in s.items:     # masts, rigging, barrels at the final size, at least 1 px
        if it[0] == 'line':
            wd = max(1, int(round(it[3] * k)))
            d2.line([T(p) for p in it[1]], fill=C_DARK, width=wd)
    return s, out, k, x1, ytop

def shade(kind, s, im, k, x1, ytop):
    w, h = im.size
    px = im.load()
    data = bytearray(W * H)
    wl = h - 1                                            # waterline row
    deck_rows = {}
    for x in range(w):                                    # top of the hull per column
        for y in range(h):
            if px[x, y] in (C_HULL, C_WHITE):
                deck_rows[x] = y
                break
    htop = sorted(deck_rows.values())[len(deck_rows) // 2] if deck_rows else 0   # main deck row
    if kind == 'hosp': htop = wl - int(5.3 * k)          # its white houses would count as the hull: the deck from the drawing
    for y in range(h):
        for x in range(w):
            c = px[x, y]
            if not c:
                continue
            up = px[x, y - 1] if y else 0
            left = px[x - 1, y] if x else 0
            right = px[x + 1, y] if x + 1 < w else 0
            if c == C_HULL:
                top = deck_rows.get(x, y)
                t = max(0, (y - htop)) / max(1, wl - htop)
                v = 176 + min(5, 1 + int(t * 4.99))
                if y == top: v = 176                      # sunlit deck edge
                if y >= wl - max(1, int(0.8 * k)): v = 181 # boot topping
            elif c in (C_SUP, C_DECK):
                v = 182 + min(5, int(y / h * 4))
                if up == 0 or (up not in (C_SUP, C_DECK)): v = 182          # lit roof
                elif right in (0, C_DARK) or right == C_HULL: v = min(187, v + 2)  # shadow side
                if c == C_DECK: v = 182
            elif c == C_DARK:
                v = 181
            elif c == C_FUN:
                v = 180 if left else 181
            elif c in (C_WHITE, C_HWHITE2):
                # hospital white in three shades (190 lit, 254 mid, 253 shadow): sunlit roofs and
                # deck edges, the hull darker towards the waterline, shadow sides of the houses
                v = 190
                if c == C_HWHITE2: v = 254                                   # boats in their davits
                elif up not in (C_WHITE, C_HWHITE2): v = 190                 # lit roof / deck edge
                elif y > htop:
                    t = (y - htop) / max(1, wl - htop)
                    v = 190 if t < 0.35 else 254 if t < 0.8 else 253
                elif right in (0, C_DARK) or right not in (C_WHITE, C_HWHITE2, C_GREEN, C_RED): v = 253
                elif up in (C_WHITE,) and px[x, max(0, y - 3)] not in (C_WHITE, C_HWHITE2): v = 254   # under the roof edge
            elif c == C_GREEN:
                v = 191
            else:
                v = 189
            data[y * W + x] = v
    # windows: rows of dark panes on the superstructure (lit = 188 for merchants at night)
    if kind in ('freighter', 'tanker', 'hosp', 'cruiser', 'dido', 'ldd', 'destroyer', 'torpboat'):
        step = max(3, int(1.6 * k))
        for y in range(2, h - 2):
            for x in range(1, w - 1):
                i = y * W + x
                if data[i] in (182, 183, 184, 185) and px[x, y - 2] in (C_SUP, C_WHITE) and px[x, y + 2] in (C_SUP, C_WHITE) \
                        and (y % max(4, int(2.6 * k))) == 1 and (x % step) == 0:
                    data[i] = 188 if kind in ('freighter', 'tanker') else 187
        if kind == 'hosp':
            # every tier of the white houses: a shadow under its roof edge, then a row of windows
            # (the promenade decks of the old liner: dark panes, lit at night), the boats grey
            wh = max(2, int(1.1 * k)); gap = max(2, int(0.9 * k)); pitch = max(3, int(1.5 * k))
            for x in range(1, w - 1):
                for y in range(1, h - 2):
                    if px[x, y] == C_WHITE and px[x, y - 1] not in (C_WHITE, C_HWHITE2) and y < htop:
                        if data[(y + 1) * W + x] in (190, 254): data[(y + 1) * W + x] = 253
            tier = 2.6 * k                                   # the houses are 2.4 .. 2.8 m tiers above the deck
            for x in range(1, w - 1):
                for y in range(max(1, int(htop - 3.2 * tier)), htop - 1):     # not up the funnel
                    d = (htop - y) % tier
                    if px[x, y] == C_WHITE and px[x, y + 1] == C_WHITE and px[x, y - 1] == C_WHITE and tier * 0.35 <= d < tier * 0.35 + wh \
                            and data[y * W + x] in (190, 254) and (x % pitch) < pitch - 1:
                        data[y * W + x] = 255
    # portholes along merchant / hospital hulls
    if kind in ('freighter', 'tanker', 'hosp'):
        step = max(4, int(3 * k))
        for x in range(4, w - 4, step):
            top = deck_rows.get(x)
            if top is None: continue
            y = top + max(2, int(1.2 * k))
            if y < wl - 3 and data[y * W + x] in range(176, 182):
                data[y * W + x] = 181 if kind != 'hosp' else 255
    return data, w, h

out, ws, hs = [], [], []
prev = Image.new('RGB', (W, H * len(KINDS)), (90, 130, 190))
pal = {**{176 + i: (200 - i * 28,) * 3 for i in range(6)}, **{182 + i: (230 - i * 22,) * 3 for i in range(6)},
       188: (255, 230, 140), 189: (210, 20, 20), 190: (240, 240, 235), 191: (40, 130, 50)}
for n, kind in enumerate(KINDS):
    s, im, k, x1, ytop = render(kind)
    data, w, h = shade(kind, s, im, k, x1, ytop)
    # bottom-align in the 512 x 128 box
    box = bytearray(W * H)
    for y in range(h):
        box[(H - h + y) * W:(H - h + y) * W + W] = data[y * W:(y + 1) * W]
    out.append(bytes(box)); ws.append(w); hs.append(h)
    for y in range(H):
        for x in range(W):
            v = box[y * W + x]
            if v: prev.putpixel((x, n * H + y), pal.get(v, {253: (150, 152, 160), 254: (205, 206, 210), 255: (60, 64, 80)}.get(v, (255, 0, 255))))
prev.save(os.path.join(ROOT, 'build', 'ships_vga_preview.png'))
hh = ['/* generated by tools/mkships.py: detailed ship side views (bow left, waterline at the bottom) */',
      '#define SPR_W %d' % W, '#define SPR_H %d' % H, '#define SPR_N %d' % len(KINDS),
      'extern const unsigned char spr_data[SPR_N][SPR_W * SPR_H];',
      'extern const short spr_w[SPR_N], spr_h[SPR_N];']
cc = ['#include "sprites.h"', 'const short spr_w[SPR_N] = {%s};' % ','.join(map(str, ws)),
      'const short spr_h[SPR_N] = {%s};' % ','.join(map(str, hs)),
      'const unsigned char spr_data[SPR_N][SPR_W * SPR_H] = {']
for d in out:
    cc.append('{' + ','.join(map(str, d)) + '},')
cc.append('};')
open(os.path.join(GEN, 'sprites.h'), 'w').write('\n'.join(hh) + '\n')
open(os.path.join(GEN, 'sprites.c'), 'w').write('\n'.join(cc) + '\n')
print('ships', list(zip(KINDS, ws, hs)))
