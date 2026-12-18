# exec'd from gen.py: 16-colour pictures (160 x 152, 19 bands of 8 lines with own 8-colour palette)
# uniform.bin: bitmap 12160 + palettes 152 + medal sprites 4 x (5 bytes x 14 lines)
# sunk.bin:    bitmap 12160 + palettes 152
import math, random

PW, PH, NB = 160, 152, 19

def enc16(a, b):
    v = 0
    for k, bit in enumerate((7, 3, 5, 1)):
        if a >> k & 1: v |= 1 << bit
    for k, bit in enumerate((6, 2, 4, 0)):
        if b >> k & 1: v |= 1 << bit
    return v

C16 = [enc16(c, c) for c in range(16)]

# logical colours
COL = {
 'navy': nick(0, 0, 1), 'navyd': nick(0, 0, 0), 'gold': nick(7, 6, 0), 'wood': nick(3, 1, 0),
 'woodd': nick(2, 1, 0), 'white': nick(7, 7, 3), 'black': nick(0, 0, 0), 'grey': nick(4, 4, 2),
 'red': nick(6, 0, 0), 'dkblue': nick(0, 1, 2), 'ltblue': nick(3, 5, 3), 'sand': nick(6, 5, 1),
 'bronze': nick(5, 3, 0), 'silver': nick(5, 5, 2), 'dkgrey': nick(2, 2, 1), 'navym': nick(1, 1, 1),
}
# band palettes by role
P_GEN = ['navy', 'navyd', 'gold', 'wood', 'woodd', 'white', 'black', 'grey']
P_RIB = ['navy', 'navyd', 'gold', 'red', 'dkblue', 'white', 'ltblue', 'sand']
P_MED = ['navy', 'navyd', 'gold', 'bronze', 'silver', 'white', 'red', 'dkgrey']
RIB_BAND, RIB_X, RIB_Y = 6, 47, 48           # x in bytes, y in lines

def render(img, bandpal):
    """img: PH rows of PW logical colour names -> bitmap bytes + palette bytes"""
    out, pals = [], []
    for y in range(PH):
        pal = bandpal[y // 8]
        idx = {n: i for i, n in enumerate(pal)}
        row = img[y]
        for x in range(0, PW, 2):
            a, b = row[x], row[x + 1]
            if a not in idx or b not in idx:
                raise ValueError('colour %s/%s not in band %d palette' % (a, b, y // 8))
            out.append(enc16(idx[a], idx[b]))
    for b in range(NB):
        pals += [COL[n] for n in bandpal[b]]
    return out, pals

def canvas(c):
    return [[c] * PW for _ in range(PH)]

def rect(img, x0, y0, x1, y1, c):
    for y in range(max(0, y0), min(PH, y1)):
        for x in range(max(0, x0), min(PW, x1)):
            img[y][x] = c

def poly(img, pts, c):
    ys = [p[1] for p in pts]
    for y in range(max(0, int(min(ys))), min(PH, int(max(ys)) + 1)):
        xs = []
        n = len(pts)
        for i in range(n):
            (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
            if (y0 <= y + 0.5 < y1) or (y1 <= y + 0.5 < y0):
                xs.append(x0 + (y + 0.5 - y0) * (x1 - x0) / (y1 - y0))
        xs.sort()
        for i in range(0, len(xs) - 1, 2):
            for x in range(max(0, int(round(xs[i]))), min(PW, int(round(xs[i + 1])))):
                img[y][x] = c

def disc(img, cx, cy, r, c):
    for y in range(int(cy - r), int(cy + r) + 1):
        for x in range(int(cx - r), int(cx + r) + 1):
            if 0 <= x < PW and 0 <= y < PH and (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                img[y][x] = c

# ---------------------------------------------------------------- uniform (reefer jacket)
u = canvas('wood')
for y in range(PH):                       # panelled cabin wall
    for x in range(PW):
        if x % 40 in (0, 1) or y in (30, 31):
            u[y][x] = 'woodd'
# jacket body with shoulders and sleeves
poly(u, [(30, 14), (62, 6), (98, 6), (130, 14), (152, 26), (160, 38), (160, 152), (0, 152), (0, 38), (8, 26)], 'navy')
# sleeve seams / arm separation
for y in range(40, PH):
    for x in (28, 29, 131, 132):
        u[y][x] = 'navyd'
# shirt V and tie
poly(u, [(64, 6), (96, 6), (80, 46)], 'white')
poly(u, [(77, 8), (83, 8), (84, 14), (82, 40), (80, 44), (78, 40), (76, 14)], 'black')
rect(u, 76, 6, 84, 10, 'black')
# lapels
poly(u, [(62, 6), (80, 46), (72, 54), (54, 20)], 'navyd')
poly(u, [(98, 6), (80, 46), (88, 54), (106, 20)], 'navyd')
poly(u, [(63, 9), (78, 44), (72, 50), (57, 21)], 'navy')
poly(u, [(97, 9), (82, 44), (88, 50), (103, 21)], 'navy')
# front edge (double-breasted overlap)
for y in range(54, PH):
    u[y][88] = 'navyd'
# buttons: 2 columns x 3 rows
for by in (64, 88, 112):
    for bx in (66, 98):
        disc(u, bx, by, 2.6, 'gold')
# pocket flaps
rect(u, 40, 108, 66, 110, 'navyd')
rect(u, 96, 108, 122, 110, 'navyd')
# breast pocket line under the medals (right side as seen)
rect(u, 94, 76, 142, 77, 'navyd')
# cuffs (sleeve ends) - plain, rank rings drawn at runtime
rect(u, 2, 146, 28, 152, 'navyd')
rect(u, 133, 146, 158, 152, 'navyd')
bandpal = [P_GEN] * NB
bandpal[RIB_BAND] = P_RIB
bandpal[RIB_BAND + 1] = P_MED
bandpal[RIB_BAND + 2] = P_MED
ubytes, upals = render(u, bandpal)

# medal sprites: 10 x 14 px (5 bytes), medal band palette indices; 0 = navy (jacket)
MI = {n: i for i, n in enumerate(P_MED)}
def sprite(rows):
    out = []
    for r in rows:
        r = (r + '.' * 10)[:10]
        cs = []
        for ch in r:
            cs.append({'.': MI['navy'], 'b': MI['bronze'], 's': MI['silver'], 'w': MI['white'],
                       'g': MI['gold'], 'r': MI['red'], 'd': MI['dkgrey']}[ch])
        out += [enc16(cs[i], cs[i + 1]) for i in range(0, 10, 2)]
    return out
SPR_VC = sprite(['....bb....', '....bb....', '..bbbbbb..', '.bbbbbbbb.', 'bbbbddbbbb', 'bbbddddbbb',
                 'bbbbddbbbb', '.bbbbbbbb.', '..bbbbbb..', '...bbbb...', '....bb....', '..........', '..........', '..........'])
SPR_DSO = sprite(['....gg....', '..wwggww..', '.wwwggwww.', 'wwwwggwwww', 'wggggggggw', 'wggrrrrggw',
                  'wggrrrrggw', 'wggggggggw', 'wwwwggwwww', '.wwwggwww.', '..wwggww..', '....gg....', '..........', '..........'])
SPR_DSC = sprite(['..........', 'ss......ss', 'sss....sss', '.ssssssss.', '..ssddss..', '..sdssds..',
                  '..sdssds..', '..ssddss..', '.ssssssss.', 'sss....sss', 'ss......ss', '..........', '..........', '..........'])
SPR_STAR = sprite(['....bb....', '....bb....', 'bbbbbbbbbb', '.bbbbbbbb.', '..bbddbb..', '..bdbbdb..',
                   '..bbddbb..', '.bbbbbbbb.', 'bbbbbbbbbb', '....bb....', '....bb....', '..........', '..........', '..........'])
wbin('uniform.bin', ubytes + upals + SPR_VC + SPR_DSO + SPR_DSC + SPR_STAR)

# ---------------------------------------------------------------- sunk submarine on the seabed
WAT = ['w0', 'w1', 'w2', 'w3']
COL.update({'w0': nick(0, 2, 2), 'w1': nick(0, 1, 2), 'w2': nick(0, 1, 1), 'w3': nick(0, 0, 1),
            'seab': nick(3, 3, 1), 'seabd': nick(2, 2, 0), 'hull': nick(1, 1, 0), 'hullh': nick(2, 2, 1),
            'bub': nick(3, 5, 3), 'rust': nick(3, 1, 0)})
s = canvas('w0')
for y in range(PH):
    wc = WAT[min(3, y * 4 // 110)]
    for x in range(PW):
        s[y][x] = wc
# light rays
for y in range(0, 90):
    for k in (30, 75, 120):
        x = k + y // 3
        if 0 <= x < PW and (y // 2) % 3 != 0:
            s[y][x] = WAT[max(0, min(3, y * 4 // 110) - 1)]
# seabed
for x in range(PW):
    h = 120 + int(6 * math.sin(x / 13.0) + 3 * math.sin(x / 5.0))
    for y in range(h, PH):
        s[y][x] = 'seab' if (x * 7 + y * 3) % 11 else 'seabd'
# hull lying tilted, bow buried
ang = -0.12
def rot(px, py):
    cx, cy = 80, 118
    return (cx + (px - cx) * math.cos(ang) - (py - cy) * math.sin(ang),
            cy + (px - cx) * math.sin(ang) + (py - cy) * math.cos(ang))
hull = [rot(x, y) for x, y in [(14, 118), (24, 110), (130, 108), (150, 114), (146, 122), (20, 124)]]
poly(s, hull, 'hull')
poly(s, [rot(x, y) for x, y in [(66, 108), (70, 96), (94, 96), (98, 108)]], 'hull')        # conning tower
poly(s, [rot(x, y) for x, y in [(74, 96), (76, 82), (78, 82), (78, 96)]], 'hull')          # periscope standard
poly(s, [rot(x, y) for x, y in [(40, 108), (42, 104), (52, 104), (53, 108)]], 'hull')      # gun
for x0 in range(26, 130, 6):
    px, py = rot(x0, 111)
    s[int(py)][int(px)] = 'hullh'
poly(s, [rot(x, y) for x, y in [(100, 110), (108, 110), (110, 116), (102, 117)]], 'rust')  # breach
random.seed(7)
for i in range(40):
    bx = 100 + random.randint(-6, 10)
    by = random.randint(5, 104)
    if s[by][bx] in WAT:
        s[by][bx] = 'bub'
sband = []
for b in range(NB):
    used = []
    for y in range(b * 8, b * 8 + 8):
        for c in s[y]:
            if c not in used:
                used.append(c)
    assert len(used) <= 8, (b, used)
    sband.append(used + [used[0]] * (8 - len(used)))
sbytes, spals = render(s, sband)
wbin('sunk.bin', sbytes + spals)


# ---------------------------------------------------------------- briefing officer (160 x 80, 10 bands)
OW, OH, ONB = 160, 80, 10
COL.update({'wall': nick(2, 3, 1), 'walld': nick(1, 2, 1), 'skin': nick(7, 5, 2), 'skind': nick(5, 3, 1),
            'sea': nick(1, 3, 3), 'land': nick(6, 5, 1), 'hair': nick(2, 1, 0), 'mouth': nick(3, 0, 0)})
o = [['wall'] * OW for _ in range(OH)]
def orect(x0, y0, x1, y1, c):
    for y in range(max(0, y0), min(OH, y1)):
        for x in range(max(0, x0), min(OW, x1)):
            o[y][x] = c
def opoly(pts, c):
    ys = [p[1] for p in pts]
    for y in range(max(0, int(min(ys))), min(OH, int(max(ys)) + 1)):
        xs = []
        n = len(pts)
        for i in range(n):
            (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
            if (y0 <= y + 0.5 < y1) or (y1 <= y + 0.5 < y0):
                xs.append(x0 + (y + 0.5 - y0) * (x1 - x0) / (y1 - y0))
        xs.sort()
        for i in range(0, len(xs) - 1, 2):
            for x in range(max(0, int(round(xs[i]))), min(OW, int(round(xs[i + 1])))):
                o[y][x] = c
def oell(cx, cy, rx, ry, c):
    for y in range(OH):
        for x in range(OW):
            if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1:
                o[y][x] = c
# wall planking
# wall chart of the central Mediterranean (right side)
orect(76, 6, 156, 70, 'navyd')
orect(78, 8, 154, 68, 'sea')
opoly([(84, 10), (92, 9), (93, 22), (90, 30), (84, 28)], 'land')                                # Sardinia
opoly([(104, 8), (154, 8), (154, 20), (140, 24), (134, 30), (130, 36), (126, 34), (128, 26), (122, 18), (112, 12)], 'land')  # Italy
opoly([(106, 32), (128, 30), (124, 42)], 'land')                                             # Sicily
opoly([(78, 36), (90, 34), (98, 38), (100, 46), (98, 54), (108, 60), (126, 60), (140, 64), (154, 62), (154, 68), (78, 68)], 'land')  # Tunisia/Libya
orect(119, 45, 121, 47, 'red')                                                                 # Malta
for y in range(12, 60, 4):                                                                     # convoy route
    x = 128 - (y - 12) // 2 if y < 40 else 114 - (y - 40) // 4
    o[y][x] = 'white'
    o[y + 1][x] = 'white'
# officer: shoulders / jacket
opoly([(4, 80), (8, 60), (22, 52), (40, 50), (58, 52), (72, 60), (76, 80)], 'navy')
opoly([(32, 50), (48, 50), (40, 66)], 'white')                 # shirt
opoly([(38, 52), (42, 52), (43, 62), (40, 66), (37, 62)], 'black')   # tie
opoly([(30, 50), (40, 66), (35, 72), (24, 54)], 'navyd')       # lapels
opoly([(50, 50), (40, 66), (45, 72), (56, 54)], 'navyd')
for by in (70, 77):
    for bx in (31, 49):
        for dy in (-1, 0, 1):
            for dx in (-1, 0, 1):
                o[by + dy][bx + dx] = 'gold'
# neck, face
orect(35, 42, 46, 52, 'skind')
oell(40, 33, 10, 13, 'skin')
for y in range(26, 44):                    # shaded right cheek
    for x in range(46, 51):
        if o[y][x] == 'skin':
            o[y][x] = 'skind'
orect(29, 30, 31, 37, 'skind'); orect(49, 30, 51, 37, 'skind')   # ears
# eyes, brows, nose
orect(34, 30, 38, 31, 'black'); orect(42, 30, 46, 31, 'black')
orect(35, 32, 37, 33, 'black'); orect(43, 32, 45, 33, 'black')
orect(40, 33, 41, 37, 'skind')
# moustache
orect(36, 38, 45, 39, 'black')
# cap: crown, band, peak, badge
opoly([(26, 22), (30, 12), (40, 9), (50, 12), (55, 22)], 'white')
orect(28, 20, 53, 25, 'black')
opoly([(28, 25), (53, 25), (50, 28), (31, 28)], 'black')
orect(38, 19, 43, 24, 'gold'); o[18][40] = 'gold'; o[18][41] = 'gold'
# pointer from the hand to Malta
for i in range(0, 44):
    x = 76 + i; y = 64 - (i * 17) // 44
    o[y][x] = 'navyd'
oell(74, 66, 4, 3, 'skin')
oband = []
for b in range(ONB):
    used = []
    for y in range(b * 8, b * 8 + 8):
        for c in o[y]:
            if c not in used:
                used.append(c)
    assert len(used) <= 8, (b, used)
    oband.append(used + [used[0]] * (8 - len(used)))
obytes, opals = [], []
for y in range(OH):
    idx = {n: i for i, n in enumerate(oband[y // 8])}
    for x in range(0, OW, 2):
        obytes.append(enc16(idx[o[y][x]], idx[o[y][x + 1]]))
for b in range(ONB):
    opals += [COL[n] for n in oband[b]]
# mouth sprites: x 36..45 (bytes 18..22), lines 40..43; closed / open
MOUTH_Y, MOUTH_X = 40, 18
def mouth(open_):
    m = [row[:] for row in o[MOUTH_Y:MOUTH_Y + 4]]
    if open_:
        for y in range(1, 4):
            for x in range(38, 44 if y < 3 else 43):
                if not (y == 3 and x in (38, 43)):
                    m[y][x] = 'navyd'
    else:
        for x in range(38, 44):
            m[1][x] = 'skind'
    out = []
    for y in range(4):
        idx = {n: i for i, n in enumerate(oband[(MOUTH_Y + y) // 8])}
        out += [enc16(idx[m[y][x]], idx[m[y][x + 1]]) for x in range(36, 46, 2)]
    return out
# draw the closed mouth into the picture itself too
mc = mouth(False)
for y in range(4):
    for i in range(5):
        obytes[(MOUTH_Y + y) * 80 + MOUTH_X + i] = mc[y * 5 + i]
wbin('officer.bin', obytes + opals + mc + mouth(True))
OFF_INC = ['OFF_BYTES equ %d' % (OW // 2 * OH), 'OFF_BANDS equ %d' % ONB,
           'MOUTH_ADR equ %d' % (MOUTH_Y * 80 + MOUTH_X)]
w('pics.inc', ['PIC_BYTES equ %d' % (PW // 2 * PH), 'PIC_BANDS equ %d' % NB, 'RIB_X equ %d' % RIB_X,
               'RIB_Y equ %d' % RIB_Y, ] + OFF_INC + ['tbl_c16:'] + dbrow(C16, 16))
