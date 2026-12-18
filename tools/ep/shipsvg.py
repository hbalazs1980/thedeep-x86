#!/usr/bin/env python3
"""Side-profile drawings of the game's ship types for the manual (SVG).
Lengths in metres; x from the stern (0) to the bow (L); y = height above
the waterline (m).  Drawn to a common scale per figure width."""
import os

OUT = os.path.join(os.path.dirname(__file__), '..', 'docs', 'img', 'ships')
HULL = '#5b6670'; SUP = '#8a96a0'; DARK = '#2c3338'; WATER = '#2f5d8a'
DECK = '#b9c2c9'


class Ship:
    def __init__(self, L, freeboard, draft):
        self.L, self.fb, self.dr = L, freeboard, draft
        self.items = []

    def hull(self, bow_rake=4.0, stern_over=2.0, sheer_bow=2.0, sheer_stern=0.5,
             fc_len=0.0, fc_h=0.0, cruiser_stern=True, col=HULL):
        L, fb, dr = self.L, self.fb, self.dr
        top_b = fb + sheer_bow
        pts = [(0 - stern_over, fb + sheer_stern)]
        if fc_len:  # forecastle step
            x0 = L - fc_len
            pts += [(x0, fb + sheer_stern * 0.3), (x0, fb + fc_h), (L + bow_rake, top_b + fc_h)]
            bow_top = top_b + fc_h
        else:
            pts += [(L * 0.5, fb), (L + bow_rake, top_b)]
            bow_top = top_b
        pts += [(L, -dr * 0.2), (L - 3, -dr), (6, -dr)]
        if cruiser_stern:
            pts += [(0, -dr * 0.4), (0 - stern_over, 0.3)]
        else:
            pts += [(2, -dr * 0.3), (0 - stern_over, fb * 0.5)]
        self.items.append(('poly', pts, col))
        self.deck = lambda x: fb + (fc_h if fc_len and x > L - fc_len else 0)
        return self

    def box(self, x0, x1, h, base=None, col=SUP, slope=0.0):
        b = self.deck((x0 + x1) / 2) if base is None else base
        self.items.append(('poly', [(x0, b), (x0 + slope, b + h), (x1 - slope * 0.3, b + h), (x1, b)], col))
        return self

    def funnel(self, x, w, h, base=None, rake=1.0, col=DARK):
        b = self.deck(x) if base is None else base
        self.items.append(('poly', [(x - w / 2, b), (x - w / 2 - rake, b + h), (x + w / 2 - rake, b + h), (x + w / 2, b)], col))
        self.items.append(('poly', [(x - w / 2 - rake, b + h - 0.8), (x - w / 2 - rake, b + h), (x + w / 2 - rake, b + h), (x + w / 2 - rake, b + h - 0.8)], '#111'))
        return self

    def mast(self, x, h, base=None, yard=0.0, rake=0.5):
        b = self.deck(x) if base is None else base
        self.items.append(('line', [(x, b), (x - rake, b + h)], DARK, 0.5))
        if yard:
            yy = b + h * 0.8
            self.items.append(('line', [(x - rake * 0.8 - yard, yy), (x - rake * 0.8 + yard, yy)], DARK, 0.35))
        return self

    def gun(self, x, size=1.0, base=None, facing=1, barrel=None):
        b = self.deck(x) if base is None else base
        w, h = 3.2 * size, 1.6 * size
        self.items.append(('poly', [(x - w / 2, b), (x - w / 2, b + h * 0.8), (x - w / 2 + 0.6 * size, b + h), (x + w / 2, b + h), (x + w / 2, b)], SUP))
        bl = barrel if barrel else 4.5 * size
        bx = x + facing * w / 2
        self.items.append(('line', [(bx, b + h * 0.55), (bx + facing * bl, b + h * 0.7)], DARK, 0.45 * size))
        return self

    def tubes(self, x, n=3, base=None):
        b = self.deck(x) if base is None else base
        self.items.append(('poly', [(x - 3, b + 0.4), (x - 3, b + 1.3), (x + 3, b + 1.3), (x + 3, b + 0.4)], DARK))
        return self

    def boats(self, x, base=None):
        b = self.deck(x) if base is None else base
        self.items.append(('poly', [(x - 3, b + 2.2), (x - 2.5, b + 3.0), (x + 2.5, b + 3.0), (x + 3, b + 2.2)], DECK))
        return self

    def svg(self, name, scale_len, label=''):
        # scale: every drawing uses the same px per metre for one figure family
        pad = 6
        xs = [p[0] for it in self.items for p in it[1]]
        ys = [p[1] for it in self.items for p in it[1]]
        x0, x1 = min(xs) - pad, max(xs) + pad
        y0, y1 = min(ys) - 1, max(ys) + 3
        k = 640 / scale_len
        W = (x1 - x0) * k
        H = (y1 - y0) * k
        T = lambda p: '%.1f,%.1f' % ((p[0] - x0) * k, (y1 - p[1]) * k)
        o = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d">' % (W, H, W, H)]
        o.append('<rect x="0" y="0" width="%d" height="%.1f" fill="#eef3f7"/>' % (W, y1 * k))
        for it in self.items:
            if it[0] == 'poly':
                o.append('<polygon points="%s" fill="%s" stroke="#1d2226" stroke-width="0.8"/>' % (' '.join(T(p) for p in it[1]), it[2]))
        for it in self.items:
            if it[0] == 'line':
                o.append('<line x1="%s" y1="%s" x2="%s" y2="%s" stroke="%s" stroke-width="%.1f" stroke-linecap="round"/>' % (
                    *T(it[1][0]).split(','), *T(it[1][1]).split(','), it[2], max(1.0, it[3] * k)))
        o.append('<rect x="0" y="%.1f" width="%d" height="%.1f" fill="%s" fill-opacity="0.72"/>' % (y1 * k, W, H, WATER))
        o.append('<line x1="0" y1="%.1f" x2="%d" y2="%.1f" stroke="#9cc3e6" stroke-width="1.5"/>' % (y1 * k, W, y1 * k))
        # scale bar 10 m
        o.append('<g font-family="DejaVu Sans,Arial" font-size="11" fill="#fff"><line x1="8" y1="%.1f" x2="%.1f" y2="%.1f" stroke="#fff" stroke-width="2"/>'
                 '<text x="%.1f" y="%.1f">10 m</text></g>' % (H - 8, 8 + 10 * k, H - 8, 12 + 10 * k, H - 4))
        o.append('</svg>')
        with open(os.path.join(OUT, name + '.svg'), 'w') as f:
            f.write('\n'.join(o))


S = 160  # metres across the 640 px width for warships (same scale)


def uclass():
    s = Ship(58, 1.6, 3.8)
    L = 58
    # pressure hull / casing: low, rounded bow, flat stern
    s.items.append(('poly', [(-1, 0.6), (4, 1.6), (L - 6, 1.6), (L, 1.2), (L + 1.5, 0.4), (L, -1.0), (L - 4, -3.0), (6, -3.0), (0, -1.5)], HULL))
    s.deck = lambda x: 1.6
    # conning tower with bridge
    s.items.append(('poly', [(27, 1.6), (27.5, 5.2), (31, 5.4), (34.5, 5.0), (36, 1.6)], SUP))
    s.items.append(('poly', [(31, 5.4), (31.2, 7.0), (33.4, 7.0), (33.6, 5.2)], SUP))
    s.mast(32, 9.5, base=5.4, rake=0.1)          # periscopes
    s.mast(30.5, 8.0, base=5.4, rake=0.1)
    s.gun(38.5, 1.15, facing=1, barrel=3.6)       # 12-pounder forward of the tower
    # Lewis gun on its bridge pillar (only shipped for action): dashed
    s.items.append(('line', [(33.9, 5.3), (33.9, 6.4)], DARK, 0.18))
    s.items.append(('line', [(33.0, 6.4), (35.6, 6.9)], DARK, 0.22))
    s.items.append(('poly', [(32.9, 6.55), (32.9, 6.95), (33.9, 6.95), (33.9, 6.55)], DARK))
    s.items.append(('line', [(4, 1.6), (27, 6.5)], DARK, 0.15))   # jumping wire
    s.items.append(('line', [(36, 6.5), (L - 1, 1.6)], DARK, 0.15))
    s.svg('uclass', 90)


def arethusa():
    s = Ship(154, 6.5, 4.8).hull(bow_rake=6, stern_over=2, sheer_bow=2.5, fc_len=112, fc_h=2.4)
    s.gun(20, 1.35, facing=-1); s.gun(30, 1.35, base=s.deck(30) + 2.2, facing=-1)
    s.box(26, 34, 2.2)
    s.box(48, 92, 3.0, base=6.5 + 2.4)
    s.box(92, 108, 6.5, base=8.9, slope=1)        # bridge
    s.box(96, 104, 3.0, base=15.4)
    s.gun(118, 1.35, base=8.9 + 2.2, facing=1); s.box(114, 122, 2.2, base=8.9)
    s.gun(127, 1.35, facing=1)
    s.funnel(66, 5, 10, base=11.9); s.funnel(80, 5, 10, base=11.9)
    s.mast(100, 22, base=18.4, yard=4, rake=1.2); s.mast(52, 16, base=11.9, yard=3, rake=1)
    s.boats(58, base=11.9); s.boats(88, base=11.9)
    s.tubes(42, base=6.5 + 2.4)
    s.svg('arethusa', S)


def dido():
    s = Ship(156, 6.5, 4.6).hull(bow_rake=6, stern_over=2, sheer_bow=2.5, fc_len=110, fc_h=2.4)
    for x, f, b in ((16, -1, 0), (26, -1, 2.2)):
        s.gun(x, 1.15, base=s.deck(x) + b, facing=f)
    s.box(22, 30, 2.2)
    s.box(50, 96, 3.0, base=8.9)
    for x, b, f in ((112, 2.2, 1), (121, 4.4, 1), (130, 0, 1)):
        s.gun(x, 1.15, base=8.9 + b if x < 128 else None, facing=f)
    s.box(108, 116, 2.2, base=8.9); s.box(117, 125, 4.4, base=8.9)
    s.box(96, 108, 7, base=8.9, slope=1); s.box(99, 106, 3, base=15.9)
    s.funnel(66, 4.5, 9, base=11.9, rake=0); s.funnel(80, 4.5, 9, base=11.9, rake=0)
    s.mast(102, 18, base=18.9, yard=4, rake=0.8); s.mast(58, 14, base=11.9, yard=3, rake=0.6)
    s.boats(88, base=11.9)
    s.svg('dido', S)


def ldestroyer(name='ldd', italian=False):
    L = 110 if not italian else 107
    s = Ship(L, 4.0, 3.6).hull(bow_rake=4, stern_over=1.5, sheer_bow=2.5, fc_len=40, fc_h=2.3)
    if italian:  # Soldati: twin 120 mm fore and aft, single funnel, tripod
        s.gun(10, 1.1, facing=-1); s.gun(19, 1.1, base=s.deck(19) + 1.8, facing=-1); s.box(16, 22, 1.8)
        s.gun(L - 12, 1.1, facing=1); s.gun(L - 21, 1.1, base=6.3 + 1.8, facing=1); s.box(L - 24, L - 18, 1.8, base=6.3)
        s.box(L - 38, L - 27, 5.5, base=6.3, slope=1); s.box(L - 36, L - 30, 2.5, base=11.8)
        s.funnel(52, 5, 7.5, base=4.0, rake=0.5)
        s.tubes(40); s.tubes(64)
        s.mast(L - 32, 14, base=14.3, yard=3, rake=0.5)
        s.box(26, 32, 1.5)
    else:        # L-class: twin 4.7in A, B, X, single raked funnel
        s.gun(L - 12, 1.15, facing=1); s.gun(L - 21, 1.15, base=6.3 + 1.8, facing=1); s.box(L - 24, L - 18, 1.8, base=6.3)
        s.box(L - 37, L - 26, 5.5, base=6.3, slope=1); s.box(L - 35, L - 29, 2.5, base=11.8)
        s.gun(18, 1.15, base=4.0 + 1.6, facing=-1); s.box(14, 22, 1.6)
        s.funnel(58, 5.5, 7, base=4.0, rake=1.0)
        s.tubes(44); s.tubes(34)
        s.mast(L - 31, 13, base=14.3, yard=3, rake=0.6)
    s.svg(name, S)


def spica():
    L = 82
    s = Ship(L, 3.4, 2.8).hull(bow_rake=3, stern_over=1, sheer_bow=2.0, fc_len=26, fc_h=2.0)
    s.gun(L - 8, 0.9, facing=1)
    s.box(L - 23, L - 15, 4.5, base=5.4, slope=1)
    s.funnel(46, 4, 6, base=3.4, rake=0.5)
    s.gun(36, 0.9, base=3.4 + 1.5, facing=1); s.box(33, 39, 1.5)
    s.gun(8, 0.9, facing=-1)
    s.tubes(26); s.tubes(54)
    s.mast(L - 19, 11, base=9.9, yard=2, rake=0.4)
    s.svg('spica', S)


def freighter():
    L = 125
    s = Ship(L, 5.5, 7.0).hull(bow_rake=5, stern_over=3, sheer_bow=3.0, sheer_stern=1.0, fc_len=14, fc_h=2.4, cruiser_stern=False)
    s.box(4, 18, 2.6)                                 # poop
    s.box(52, 74, 3.0); s.box(56, 70, 2.8, base=8.5); s.box(58, 67, 2.4, base=11.3)  # midship house
    s.funnel(63, 5, 7, base=11.3, rake=1.5, col='#3a2a22')
    for x in (30, 92):                                # masts with derricks
        s.mast(x, 18, yard=0, rake=0.3)
        s.items.append(('line', [(x, s.deck(x) + 1), (x + (10 if x > 60 else -10), s.deck(x) + 7)], DARK, 0.3))
    for x0, x1 in ((22, 44), (80, 104)):
        s.box(x0, x1, 1.0, col=DECK)                  # hatches
    s.svg('freighter', 200)


def tanker():
    L = 150
    s = Ship(L, 4.5, 8.0).hull(bow_rake=5, stern_over=3, sheer_bow=2.5, sheer_stern=0.8, fc_len=10, fc_h=2.4, cruiser_stern=False)
    s.box(3, 26, 3.0); s.box(6, 22, 2.6, base=7.5)    # aft house
    s.funnel(12, 5.5, 6.5, base=10.1, rake=1, col='#3a2a22')
    s.box(88, 100, 2.8); s.box(90, 98, 3.0, base=7.3) # bridge island
    s.items.append(('line', [(26, 6.5), (88, 6.5)], DARK, 0.25))   # catwalk
    s.items.append(('line', [(100, 6.5), (L - 10, 7.5)], DARK, 0.25))
    s.mast(70, 14, rake=0.3); s.mast(122, 14, base=s.deck(122), rake=0.3)
    s.svg('tanker', 200)


def cross(s, x, y, a, col='#c8102e'):
    t = a / 3
    s.items.append(('poly', [(x - t / 2, y - a / 2), (x - t / 2, y + a / 2), (x + t / 2, y + a / 2), (x + t / 2, y - a / 2)], col))
    s.items.append(('poly', [(x - a / 2, y - t / 2), (x - a / 2, y + t / 2), (x + a / 2, y + t / 2), (x + a / 2, y - t / 2)], col))


def hospital():
    # Italian hospital ship (ex-liner, Arno / Po / California type): white
    # hull with the green band and red crosses of the Geneva Convention
    L = 135
    W = '#f4f4f0'
    s = Ship(L, 7.0, 6.5).hull(bow_rake=6, stern_over=4, sheer_bow=2.5, sheer_stern=1.0, cruiser_stern=True, col=W)
    s.items.append(('poly', [(-3.6, 2.8), (L + 3.6, 2.8), (L + 3.6, 4.4), (-3.6, 4.4)], '#2e8b3a'))   # green band mid-hull (Hague X art. 5: ~1.5 m)
    s.box(14, 112, 2.8, col=W); s.box(24, 100, 2.6, base=9.8, col=W); s.box(40, 86, 2.4, base=12.4, col=W)
    s.box(84, 92, 2.2, base=14.8, col=W)                      # bridge
    for x in range(28, 98, 6):                                # boats
        s.items.append(('poly', [(x - 2.2, 12.6), (x - 1.8, 13.5), (x + 1.8, 13.5), (x + 2.2, 12.6)], '#d8d8d0'))
    s.funnel(64, 8, 8, base=14.8, rake=1.5, col=W)
    cross(s, 63.3, 19.2, 4.2)
    for x in (30, 102):
        cross(s, x, 3.6, 4.6)                                 # hull crosses, centred on the band
    s.mast(20, 22, rake=0.4); s.mast(110, 24, base=s.deck(110), rake=0.4)
    s.svg('hospital', 200)


def cant():
    """CANT Z.506B Airone: three-engined Italian floatplane (19.2 m long,
    26.5 m span), the commonest patrol plane over the Malta convoys; shown
    afloat on its two floats, side view, nose to the right."""
    s = Ship(19.2, 0, 0)
    s.deck = lambda x: 0
    G = '#7d8a6a'; D = '#3d4537'
    for dx in (0.0, 0.25):                                   # the two floats
        s.items.append(('poly', [(2.6 + dx, -0.5), (2.6 + dx, 0.3), (6.0 + dx, 0.9), (13.6 + dx, 0.9), (15.4 + dx, 0.2), (13.0 + dx, -0.5)], G if dx else D))
    for x0, x1 in ((5.2, 6.4), (8.4, 8.0), (11.8, 10.4)):    # float struts
        s.items.append(('line', [(x0, 0.9), (x1, 3.3)], D, 0.12))
    s.items.append(('poly', [(6.0, 3.2), (6.2, 3.7), (10.8, 3.8), (11.2, 3.4), (10.6, 3.1)], D))   # wing (low, seen edge-on)
    # fuselage with the ventral gondola (bomb bay, gunner) under the wing
    s.items.append(('poly', [(0.4, 5.3), (4.0, 5.5), (12.5, 5.8), (16.5, 5.6), (18.2, 5.1), (18.4, 4.3), (16.0, 3.9),
                             (12.4, 3.8), (11.6, 3.2), (8.2, 3.2), (7.6, 3.8), (3.0, 4.6), (0.4, 5.0)], G))
    s.items.append(('poly', [(13.6, 5.8), (14.2, 6.4), (16.2, 6.3), (16.6, 5.7)], '#b9c2c9'))       # cockpit glazing
    s.items.append(('poly', [(17.8, 4.1), (17.8, 5.4), (19.2, 5.2), (19.4, 4.3)], D))               # nose engine
    s.items.append(('line', [(19.5, 3.1), (19.5, 6.5)], '#555', 0.08))                               # propeller disc
    s.items.append(('poly', [(12.8, 3.4), (12.9, 4.3), (16.4, 4.2), (16.7, 3.6)], D))               # wing engine
    s.items.append(('line', [(16.8, 2.4), (16.8, 5.2)], '#555', 0.08))
    s.items.append(('poly', [(0.1, 5.2), (-0.3, 7.6), (1.3, 7.7), (3.4, 5.5)], G))                  # fin and rudder
    s.items.append(('line', [(-0.4, 5.9), (3.2, 5.9)], D, 0.25))                                     # tailplane
    s.items.append(('poly', [(9.4, 5.7), (9.8, 6.4), (11.0, 6.4), (11.2, 5.8)], '#b9c2c9'))         # dorsal turret
    s.svg('cantz506', 40)


for f in (uclass, arethusa, dido, ldestroyer, spica, freighter, tanker, hospital, cant):
    f()
ldestroyer('soldati', italian=True)
print('ok')
