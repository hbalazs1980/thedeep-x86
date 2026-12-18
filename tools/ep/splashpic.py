# exec'd from gen.py (after trainpic.py): opening screen picture, 160 x 152, 19 bands of
# 8 colours.  A night convoy battle off Sicily: a tanker blazing after a torpedo hit, an
# Italian destroyer firing star shells and sweeping its searchlight, shell splashes, and
# HMS UNDERTOW at periscope depth in the foreground.
# Drawn at 640 x 304 (one picture pixel = 4 x 2), reduced, then each band is cut to 8 colours.
from PIL import Image as _Im, ImageDraw as _Dr
import math as _m, random as _r
_r.seed(1941)

FC = {  # name: (r 0..7, g 0..7, b 0..3)
 'sky0': (0, 0, 1), 'sky1': (1, 0, 1), 'sky2': (2, 0, 1), 'sky3': (4, 1, 1), 'sky4': (6, 2, 0),
 'black': (0, 0, 0), 'white': (7, 7, 3), 'yel': (7, 7, 0), 'ora': (7, 4, 0), 'red': (6, 1, 0),
 'dred': (3, 0, 0), 'smoke': (1, 1, 1), 'smoke2': (2, 2, 1), 'beam': (3, 3, 2), 'beam2': (2, 2, 1),
 'sea0': (0, 0, 1), 'sea1': (0, 1, 1), 'seaR': (4, 1, 0), 'seaY': (7, 5, 1), 'foam': (5, 6, 3),
 'uw0': (0, 1, 2), 'uw1': (0, 0, 2), 'hull': (1, 1, 1), 'hullh': (2, 2, 2), 'star': (6, 6, 2),
}
_rgb = {k: (v[0] * 255 // 7, v[1] * 255 // 7, v[2] * 255 // 3) for k, v in FC.items()}
_names = list(FC)
_idx = {n: i for i, n in enumerate(_names)}
W2, H2 = 640, 304
im = _Im.new('P', (W2, H2), _idx['sky0'])
im.putpalette(sum((list(_rgb[n]) for n in _names), []) + [0] * (768 - 3 * len(_names)))
d = _Dr.Draw(im)
def F(n): return _idx[n]
HZ = 150                        # horizon row
UW = 206                        # surface row of the foreground (cut-away under water)

# night sky, glowing red towards the burning horizon
bands = [(0, 'sky0'), (44, 'sky1'), (84, 'sky2'), (116, 'sky3'), (138, 'sky4')]
for i, (y0, c) in enumerate(bands):
    y1 = bands[i + 1][0] if i + 1 < len(bands) else HZ
    d.rectangle([0, y0, W2, y1], fill=F(c))
for i in range(1, len(bands)):                     # dithered band edges
    y0, prev = bands[i][0], bands[i - 1][1]
    for x in range(0, W2, 8):
        d.rectangle([x + (y0 // 4 % 2) * 4, y0, x + 3 + (y0 // 4 % 2) * 4, y0 + 3], fill=F(prev))
for _ in range(40):                                 # stars
    x, y = _r.randrange(W2), _r.randrange(0, 80)
    d.rectangle([x, y, x + 3, y + 1], fill=F('star'))

# star shells hanging under their parachutes
for sx, sy, r in ((150, 40, 10), (560, 28, 8)):
    d.ellipse([sx - r * 3, sy - r * 2, sx + r * 3, sy + r * 2], fill=F('sky3'))
    d.ellipse([sx - r * 2, sy - r, sx + r * 2, sy + r], fill=F('ora'))
    d.ellipse([sx - r, sy - r // 2, sx + r, sy + r // 2], fill=F('yel'))
    d.rectangle([sx - 2, sy - 2, sx + 2, sy + 2], fill=F('white'))
    d.line([(sx, sy - r), (sx, sy - r - 12)], fill=F('beam'), width=1)

# smoke column of the burning tanker, drifting right
TX = 200
for k in range(14):
    cx = TX + 10 + k * 12 + int(8 * _m.sin(k))
    cy = HZ - 30 - k * 9
    rw = 20 + k * 3
    d.ellipse([cx - rw, cy - rw // 2, cx + rw, cy + rw // 2], fill=F('smoke2' if k % 3 else 'smoke'))
for k in range(10):
    cx = TX + 4 + k * 10
    cy = HZ - 26 - k * 8
    d.ellipse([cx - 12 - k, cy - 6, cx + 12 + k, cy + 6], fill=F('smoke'))

# searchlight beam from the destroyer, sweeping up to the left
DX, DY = 532, 142
d.polygon([(DX - 6, DY - 34), (380, 0), (470, 0)], fill=F('beam2'))
d.polygon([(DX - 6, DY - 34), (410, 0), (440, 0)], fill=F('beam'))

# the tanker: bridge amidships, engine aft, broken-backed, burning
d.polygon([(70, HZ + 2), (78, HZ - 12), (300, HZ - 12), (320, HZ - 18), (330, HZ + 2)], fill=F('black'))
d.rectangle([168, HZ - 26, 200, HZ - 12], fill=F('black'))      # bridge
d.rectangle([270, HZ - 30, 300, HZ - 12], fill=F('black'))      # engine house
d.rectangle([284, HZ - 44, 292, HZ - 30], fill=F('black'))      # funnel
d.line([(110, HZ - 12), (110, HZ - 40)], fill=F('black'), width=3)
d.line([(240, HZ - 12), (240, HZ - 38)], fill=F('black'), width=3)
# fire: big flames over the forward tanks and the burning oil on the water
for k, (fx, fw, fh) in enumerate(((120, 34, 48), (150, 26, 64), (205, 30, 56), (232, 22, 40), (95, 18, 30))):
    d.polygon([(fx - fw, HZ - 10), (fx - fw // 2, HZ - 10 - fh * 2 // 3), (fx - 4, HZ - 10 - fh // 2),
               (fx, HZ - 10 - fh), (fx + 6, HZ - 10 - fh * 2 // 3), (fx + fw // 2, HZ - 10 - fh // 2), (fx + fw, HZ - 10)], fill=F('red'))
    d.polygon([(fx - fw * 2 // 3, HZ - 10), (fx - 4, HZ - 10 - fh * 2 // 3), (fx + 4, HZ - 10 - fh // 2),
               (fx + fw * 2 // 3, HZ - 10)], fill=F('ora'))
    d.polygon([(fx - fw // 3, HZ - 10), (fx, HZ - 10 - fh // 2), (fx + fw // 3, HZ - 10)], fill=F('yel'))
# explosion flash at the waterline, where the torpedo hit
d.ellipse([136, HZ - 22, 196, HZ + 8], fill=F('yel'))
d.ellipse([150, HZ - 16, 182, HZ + 2], fill=F('white'))

# the destroyer, bow to the left, firing her forward guns
X0 = 440
def _r2(x0, y0, x1, y1, c='black'):
    d.rectangle([X0 + x0, y0, X0 + x1, y1], fill=F(c))
d.polygon([(X0, HZ), (X0 + 12, HZ - 12), (X0 + 170, HZ - 12), (X0 + 188, HZ - 7), (X0 + 196, HZ)], fill=F('black'))
_r2(46, HZ - 26, 72, HZ - 12); _r2(52, HZ - 34, 66, HZ - 26)          # bridge
_r2(86, HZ - 30, 96, HZ - 12); _r2(110, HZ - 28, 120, HZ - 12)        # funnels
d.line([(X0 + 80, HZ - 12), (X0 + 80, HZ - 50)], fill=F('black'), width=3)   # mast
_r2(22, HZ - 18, 36, HZ - 12)                                         # forward gun
d.line([(X0 + 22, HZ - 17), (X0 + 6, HZ - 22)], fill=F('black'), width=2)
_r2(150, HZ - 18, 164, HZ - 12)                                       # after gun
d.ellipse([X0 - 14, HZ - 32, X0 + 10, HZ - 14], fill=F('ora'))          # muzzle flash
d.ellipse([X0 - 8, HZ - 28, X0 + 4, HZ - 18], fill=F('yel'))
d.polygon([(X0 - 8, HZ + 2), (X0 + 4, HZ - 6), (X0 + 16, HZ + 2)], fill=F('foam'))   # bow wave
d.rectangle([X0 + 89, HZ - 37, X0 + 95, HZ - 33], fill=F('white'))     # searchlight

# sea: dark, with the fire's glitter and shell splashes
d.rectangle([0, HZ, W2, UW], fill=F('sea0'))
for y in range(HZ + 4, UW, 6):
    for x in range((y * 37) % 56, W2, 56):
        d.rectangle([x, y, x + 18, y + 1], fill=F('sea1'))
for y in range(HZ + 2, UW, 4):                     # reflection of the fire
    gw = 30 + (y - HZ)
    x = 165 + ((y * 13) % 23) - 11
    d.rectangle([x - gw // 2, y, x + gw // 2, y + 1], fill=F('seaR'))
    if y < HZ + 30:
        d.rectangle([x - gw // 5, y, x + gw // 5, y + 1], fill=F('seaY'))
for sx, sh in ((350, 34), (372, 22), (250, 18)):   # shell splashes
    d.polygon([(sx - 8, HZ + 10), (sx - 3, HZ + 10 - sh), (sx, HZ + 6 - sh - 4), (sx + 3, HZ + 10 - sh), (sx + 8, HZ + 10)], fill=F('foam'))
    d.rectangle([sx - 12, HZ + 9, sx + 12, HZ + 11], fill=F('white'))

# foreground: cut-away under the surface, HMS UNDERTOW at periscope depth
d.rectangle([0, UW, W2, H2], fill=F('uw0'))
for y in range(UW + 40, H2, 2):
    for x in range((y * 7) % 4, W2, 4):
        if (x + y) % 8 < 4 + (y - UW - 40) // 12:
            d.point((x, y), fill=F('uw1'))
for x in range(0, W2, 16):                          # wavy surface line
    d.rectangle([x, UW - 1 + (x // 16) % 2, x + 10, UW + (x // 16) % 2], fill=F('foam'))
# the boat (bow to the left), tower ~3 m under
hull = [(28, 262), (50, 256), (120, 250), (570, 250), (600, 262), (560, 276), (60, 276)]
d.polygon(hull, fill=F('hull'))
d.rectangle([100, 248, 564, 252], fill=F('hullh'))
d.polygon([(276, 250), (290, 222), (376, 222), (390, 250)], fill=F('hull'))   # conning tower
d.rectangle([292, 222, 374, 225], fill=F('hullh'))
d.rectangle([335, UW - 18, 340, 222], fill=F('hullh'))                        # periscope up
d.rectangle([334, UW - 22, 344, UW - 16], fill=F('hull'))
d.polygon([(336, UW - 4), (322, UW + 2), (346, UW + 2)], fill=F('foam'))      # its feather
d.rectangle([600, 258, 620, 266], fill=F('hull'))                             # screw / rudder
d.rectangle([150, 238, 170, 250], fill=F('hull')); d.rectangle([128, 240, 150, 243], fill=F('hull'))  # 12-pdr
# a falling depth charge? no: the escort has not found us yet. Fish and silence below.
for fx, fy in ((140, 296), (470, 292), (520, 298)):
    d.ellipse([fx - 6, fy - 2, fx + 6, fy + 2], fill=F('uw1'))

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
# build id (Balázs 2026-12-18): commit count + short hash of the commit the build
# was made from; '+' = uncommitted changes in the tree. `git show <hash>` finds it.
import subprocess as _sp
def _git(*a):
    try:
        return _sp.run(('git',) + a, cwd=os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                       capture_output=True, text=True).stdout.strip()
    except OSError:
        return ''
_bn, _bh = _git('rev-list', '--count', 'HEAD'), _git('rev-parse', '--short=7', 'HEAD')
_bd = '+' if _git('status', '--porcelain', '--untracked-files=no') else ''
BUILD_ID = ('BUILD %s %s%s' % (_bn, _bh, _bd)).upper() if _bh else 'BUILD ?'
# drawn into the picture, top right (his wish), 3 x 5 picture-pixel glyphs
_F35 = {'0':'111101101101111','1':'010110010010111','2':'111001111100111','3':'111001111001111',
 '4':'101101111001001','5':'111100111001111','6':'111100111101111','7':'111001001001001',
 '8':'111101111101111','9':'111101111001111','A':'010101111101101','B':'110101110101110',
 'C':'011100100100011','D':'110101101101110','E':'111100110100111','F':'111100110100100',
 'U':'101101101101111','I':'111010010010111','L':'100100100100111','+':'000010111010000',' ':'000000000000000','?':'111001011000010'}
_bx = PW - 2 - (4 * len(BUILD_ID) - 1)
for _i, _ch in enumerate(BUILD_ID.replace('  ', ' ')):
    for _k, _bit in enumerate(_F35[_ch]):
        if _bit == '1':
            fin[1 + _k // 3][_bx + 4 * _i + _k % 3] = 'white'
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
wbin('splashpic.bin', fbytes + fpals)
_pv = _Im.new('RGB', (PW * 4, PH * 2))
_pp = _pv.load()
for y in range(PH * 2):
    for x in range(PW * 4):
        _pp[x, y] = _rgb[fin[y // 2][x // 4]]
_pv.save(os.path.join(OUT, 'splashpic_preview.png'))
# texts under the picture (encoded here: the overlay has no code3 text block)
SPL = [('THE DEEP', 'THE DEEP'), ('TENGERALATTJÁRÓ-SZIMULÁTOR', 'SUBMARINE SIMULATOR'),
       ('MÁLTA, 1940-1944', 'MALTA, 1940-1944'), ('NYOMD MEG A SPACE-T!', 'PRESS SPACE!')]

_sl = ['spl_tab:'] + ['    dw spl_%d_0, spl_%d_1' % (i, i) for i in range(len(SPL))]
for i, pair in enumerate(SPL):
    for j, s in enumerate(pair):
        _sl.append('spl_%d_%d: db %s,0' % (i, j, ','.join(str(c) for c in enc(s))))
w('splash.inc', _sl)

# free patrol setup menu (src/fpmenu.asm, DAT overlay fpm): labels and values, HU/EN
FPM = [
    (('IDŐJÁRÁS: ', 'WEATHER: '), [('VÉLETLEN', 'RANDOM'), ('DERÜLT', 'CLEAR'), ('KÖD', 'FOG'),
                                     ('BORÚS', 'OVERCAST'), ('ESŐ', 'RAIN'), ('VIHAR', 'GALE')]),
    (('NAPSZAK: ', 'TIME OF DAY: '), [('HAJNAL, 05:00', 'DAWN, 05:00'), ('NAPPAL, 10:00', 'DAY, 10:00'),
                                       ('ALKONY, 18:00', 'DUSK, 18:00'), ('ÉJSZAKA, 23:00', 'NIGHT, 23:00'),
                                       ('VÉLETLEN', 'RANDOM')]),
    (('ELLENSÉGES HAJÓK: ', 'ENEMY SHIPS: '), [('EGYRE TÖBB', 'MORE AND MORE'), ('2', '2'), ('3', '3'),
                                                ('5', '5'), ('6', '6'), ('8', '8')]),
    (('KÓRHÁZHAJÓ: ', 'HOSPITAL SHIP: '), [('VÉLETLEN', 'RANDOM'), ('VAN', 'YES'), ('NINCS', 'NO')]),
    (('BARÁTI HAJÓK: ', 'FRIENDLY SHIPS: '), [('NINCS', 'NONE'), ('1 TENGERALATTJÁRÓ', '1 SUBMARINE'),
                                               ('2 TENGERALATTJÁRÓ', '2 SUBMARINES'), ('3 TENGERALATTJÁRÓ', '3 SUBMARINES'),
                                               ('FORCE K', 'FORCE K'), ('3 TENG. + FORCE K', '3 SUBS + FORCE K')]),
    (('FELDERÍTŐ REPÜLŐ: ', 'SCOUT PLANES: '), [('NINCS', 'NONE'), ('KB. 1 / ÓRA', 'ABOUT 1 / HOUR'), ('KB. 2 / ÓRA', 'ABOUT 2 / HOUR'),
                                                 ('KB. 4 / ÓRA', 'ABOUT 4 / HOUR'), ('KB. 8 / ÓRA', 'ABOUT 8 / HOUR')]),
    (('BOMBÁZÓ: ', 'BOMBERS: '), [('NINCS', 'NONE'), ('KB. 1 / ÓRA', 'ABOUT 1 / HOUR'), ('KB. 2 / ÓRA', 'ABOUT 2 / HOUR'),
                                   ('KB. 4 / ÓRA', 'ABOUT 4 / HOUR'), ('KB. 8 / ÓRA', 'ABOUT 8 / HOUR')]),
    (('OLASZ TENGERALATTJÁRÓ: ', 'ITALIAN SUBMARINES: '), [('NINCS', 'NONE'), ('1', '1'), ('2', '2')]),
]
_fl = ['FP_ITEMS equ %d' % len(FPM), 'fp_n: db ' + ','.join(str(len(v)) for _, v in FPM),
       'fp_lt: dw ' + ', '.join('fpl_%d_%d' % (i, j) for i in range(len(FPM)) for j in range(2)),
       'fp_vt: dw ' + ', '.join('fpv_%d' % i for i in range(len(FPM)))]
for i, (lab, vals) in enumerate(FPM):
    for j in range(2):
        assert len(lab[j]) + max(len(v[j]) for v in vals) <= 39, lab
        _fl.append('fpl_%d_%d: db %s,0' % (i, j, ','.join(str(c) for c in enc(lab[j]))))
    _fl.append('fpv_%d: dw ' % i + ', '.join('fpv_%d_%d_%d' % (i, k, j) for k in range(len(vals)) for j in range(2)))
    for k, v in enumerate(vals):
        for j in range(2):
            _fl.append('fpv_%d_%d_%d: db %s,0' % (i, k, j, ','.join(str(c) for c in enc(v[j]))))
_fl.append('fp_st: dw fps_0, fps_1')
for j, s in enumerate(('INDULÁS', 'START')):
    _fl.append('fps_%d: db %s,0' % (j, ','.join(str(c) for c in enc(s))))
w('fpm.inc', _fl)
