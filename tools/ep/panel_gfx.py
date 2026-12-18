# Cabin instrument panel: pre-rendered static background (exec'd from gen.py)
# Panel: 320 x 104 pixels, 4 colours, uniform palette:
#   0 = steel, 1 = cream (dial face / lit lamp), 2 = black, 3 = red
PW, PH = 320, 104
P_STEEL, P_CREAM, P_BLACK, P_RED = 0, 1, 2, 3
PANEL_PAL = [nick(3, 4, 1), nick(7, 6, 2), nick(0, 0, 0), nick(7, 1, 0)]
BORDER_COL = nick(1, 2, 1)

TINY = {
    '0': ["###", "#.#", "#.#", "#.#", "###"], '1': [".#.", "##.", ".#.", ".#.", "###"],
    '2': ["###", "..#", "###", "#..", "###"], '3': ["###", "..#", ".##", "..#", "###"],
    '4': ["#.#", "#.#", "###", "..#", "..#"], '5': ["###", "#..", "###", "..#", "###"],
    '6': ["###", "#..", "###", "#.#", "###"], '7': ["###", "..#", ".#.", ".#.", ".#."],
    '8': ["###", "#.#", "###", "#.#", "###"], '9': ["###", "#.#", "###", "..#", "###"],
    'H': ["#.#", "#.#", "###", "#.#", "#.#"], 'K': ["#.#", "##.", "#..", "##.", "#.#"],
    'D': ["##.", "#.#", "#.#", "#.#", "##."], 'N': ["#..#", "##.#", "#.##", "#..#", "#..#"],
    'Y': ["#.#", "#.#", ".#.", ".#.", ".#."],
    '<': ["..#", ".##", "###", ".##", "..#"],
}

pimg = [[P_STEEL] * PW for _ in range(PH)]

def pp(x, y, c):
    if 0 <= x < PW and 0 <= y < PH:
        pimg[y][x] = c

def prect(x0, y0, x1, y1, c):          # inclusive
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            pp(x, y, c)

def pdisc(cx, cy, r, c):
    for y in range(int(cy - r - 1), int(cy + r + 2)):
        for x in range(int(cx - r - 1), int(cx + r + 2)):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                pp(x, y, c)

def ptext(x, y, s, c, bg=None):
    for ch in s:
        rows = glyph_rows(ch)
        for j in range(8):
            for i in range(8):
                if rows[j] & (0x80 >> i):
                    pp(x + i, y + j, c)
                elif bg is not None:
                    pp(x + i, y + j, bg)
        x += 8

def ptiny(x, y, s, c):
    for ch in s:
        g = TINY[ch]
        for j, row in enumerate(g):
            for i, v in enumerate(row):
                if v == '#':
                    pp(x + i, y + j, c)
        x += len(g[0]) + 1

def tiny_w(s):
    return sum(len(TINY[ch][0]) + 1 for ch in s) - 1

def rivet(x, y):
    pp(x, y, P_CREAM); pp(x + 1, y, P_STEEL)
    pp(x, y + 1, P_STEEL); pp(x + 1, y + 1, P_BLACK)

def polar(cx, cy, ang_b, r):           # byte angle: 0 = up, clockwise, 256/turn
    a = ang_b * 2 * math.pi / 256
    return cx + r * math.sin(a), cy - r * math.cos(a)

def pline(x0, y0, x1, y1, c):
    n = int(max(abs(x1 - x0), abs(y1 - y0))) + 1
    for k in range(n + 1):
        t = k / n
        pp(int(round(x0 + (x1 - x0) * t)), int(round(y0 + (y1 - y0) * t)), c)

# ---- plate seams and rivets
for x in range(PW):
    pp(x, 0, P_BLACK)
for x in (0, 223):
    pass
DIAL_CY = 28
DIAL_X = [28, 84, 140, 196]
DIAL_R = 23
# vertical seam between dial plate and chart
for y in range(PH):
    pp(222, y, P_BLACK)
# horizontal seam between dial plate and lower plate
for x in range(0, 222):
    pp(x, 64 - 1, P_BLACK)
for x in (4, 54, 110, 166, 216):
    rivet(x, 3); rivet(x, 58)
for x in (4, 110, 216):
    rivet(x, 99)

# ---- dials
def dial(cx, scale):
    pdisc(cx, DIAL_CY, DIAL_R + 2.6, P_BLACK)
    pdisc(cx, DIAL_CY, DIAL_R + 1.4, P_STEEL)
    pdisc(cx, DIAL_CY, DIAL_R + 0.5, P_BLACK)
    pdisc(cx, DIAL_CY, DIAL_R - 0.5, P_CREAM)
    for ang, length, col in scale['ticks']:
        x0, y0 = polar(cx, DIAL_CY, ang, DIAL_R - 1.5)
        x1, y1 = polar(cx, DIAL_CY, ang, DIAL_R - 1.5 - length)
        pline(x0, y0, x1, y1, col)
    for ang, txt, col, rr in scale.get('labels', []):
        x, y = polar(cx, DIAL_CY, ang, rr)
        if txt in ('É',):
            ptext(int(round(x - 4)), int(round(y - 4)), txt, col)
        else:
            ptiny(int(round(x - tiny_w(txt) / 2.0)), int(round(y - 2.5)), txt, col)

def gauge_ang(v, vmax_ang_units):       # helper not used
    return 0

# depth: 0..250 m, a = 160 + d*197/256
def depth_ang(d): return (160 + d * 197 / 256.0) % 256
depth_ticks = []
for d in range(0, 251, 10):
    major = d % 50 == 0
    col = P_RED if d >= 100 else P_BLACK
    depth_ticks.append((depth_ang(d), 5 if major else 2, col))
for d in range(100, 251, 2):
    depth_ticks.append((depth_ang(d), 1, P_RED))
dial(DIAL_X[0], {'ticks': depth_ticks,
                  'labels': [(depth_ang(d), str(d // 10), P_RED if d >= 100 else P_BLACK, 12.5)
                             for d in range(0, 251, 50)]})
# speed: 0..15 kn (U-class max ~11 kn; Balázs 2026-12-16), a = 160 + kn*13 (panel.asm ps_speed)
def spd_ang(k): return (160 + k * 13) % 256
spd_ticks = [(spd_ang(k), 5 if k % 5 == 0 else 2, P_BLACK) for k in range(0, 16)]
dial(DIAL_X[1], {'ticks': spd_ticks,
                  'labels': [(spd_ang(k), str(k), P_BLACK, 12.5) for k in (0, 5, 10, 15)]})
# compass
cmp_ticks = [(a * 256 / 36.0, 5 if a % 9 == 0 else (3 if a % 3 == 0 else 1), P_RED if a == 0 else P_BLACK)
             for a in range(36)]
dial(DIAL_X[2], {'ticks': cmp_ticks,
                  'labels': []})
for k in range(5):      # red north pointer triangle
    for i in range(-k, k + 1):
        pp(DIAL_X[2] + i, DIAL_CY - 17 + k, P_RED)
# telegraph: positions 0..4 (back, stop, slow, half, full)
TEL_ANG = [(-71) % 256, (-36) % 256, 0, 36, 71]
tel_ticks = []
for i, a in enumerate(TEL_ANG):
    tel_ticks.append((a, 6, P_RED if i == 0 else P_BLACK))
for i in range(4):
    tel_ticks.append(((TEL_ANG[i] + (TEL_ANG[i + 1] - TEL_ANG[i]) % 256 / 2.0) % 256, 2, P_BLACK))
dial(DIAL_X[3], {'ticks': tel_ticks,
                  'labels': [(TEL_ANG[0], '<', P_RED, 13), (TEL_ANG[1], '0', P_BLACK, 13),
                             (TEL_ANG[2], '1', P_BLACK, 13), (TEL_ANG[3], '2', P_BLACK, 13),
                             (TEL_ANG[4], '3', P_BLACK, 13)]})
# counter windows (black, digits printed by the game: text row 5, 3 chars)
for i in range(3):
    cx = DIAL_X[i]
    prect(cx - 13, 40, cx + 12, 47, P_BLACK)
# telegraph: red half-disc for astern zone already via tick; hub
# label plates on text row 7 (y 56..63): black plates, cream text
for c0, c1 in ((0, 6), (7, 13), (14, 20), (22, 27)):     # label plates on text row 7
    prect(c0 * 8 + 1, 55, c1 * 8 + 6, 63, P_BLACK)

# ---- tube gauges (rows 8..10)
TUBE_IN_W = 56
TUBES = [(8, 0, 'AKKU'), (9, 0, 'LEVEGŐ'), (10, 0, 'OXIGÉN'),
         (8, 1, 'OLAJ'), (9, 1, 'TANK'), (10, 1, 'SÉRÜL.')]
TUBE_X = [52, 164]   # labels: cols 0..5 / 14..19 (printed by the game)
for row, colm, lab in TUBES:
    y = row * 8
    x0 = TUBE_X[colm]
    prect(x0 - 2, y + 1, x0 + TUBE_IN_W + 1, y + 6, P_BLACK)
    pp(x0 - 2, y + 1, P_STEEL); pp(x0 - 2, y + 6, P_STEEL)
    pp(x0 + TUBE_IN_W + 1, y + 1, P_STEEL); pp(x0 + TUBE_IN_W + 1, y + 6, P_STEEL)
    for k in range(1, 4):
        pp(x0 + k * TUBE_IN_W // 4, y + 7, P_BLACK)

# ---- lamps rows 11..12
def lamp(col, row):
    x, y = col * 8, row * 8
    pdisc(x + 3.5, y + 3.5, 3.6, P_BLACK)
for k in range(4):
    lamp(5 + k, 11)
prect(9 * 8, 88, 11 * 8 - 1, 95, P_BLACK)       # reserve window cols 9..10
prect(17 * 8 - 1, 88, 22 * 8, 95, P_BLACK)      # rudder window cols 17..21
prect(26 * 8 - 1, 88, 28 * 8 - 3, 95, P_BLACK)  # time scale window cols 26..27
for lc in (6, 12, 19, 25):
    lamp(lc, 12)

# ---- chart table (x 224..319, y 0..95)
MAPX0 = 224
prect(MAPX0, 0, 319, 95, P_CREAM)
for x in range(MAPX0, 320):
    pp(x, 0, P_BLACK); pp(x, 95, P_BLACK)
for y in range(96):
    pp(MAPX0, y, P_BLACK); pp(319, y, P_BLACK)
for gx in range(MAPX0 + 16, 319, 16):
    for y in range(2, 94, 2):
        pp(gx, y, P_STEEL)
for gy in range(16, 95, 16):
    for x in range(MAPX0 + 2, 318, 2):
        pp(x, gy, P_STEEL)
# compass rose hint in chart corner
for k in range(4):      # north arrow on the chart
    for i in range(-k, k + 1):
        pp(MAPX0 + 6 + i, 3 + k, P_RED)
prect(MAPX0 + 6, 7, MAPX0 + 6, 10, P_RED)
prect(29 * 8 - 1, 96, 319, 103, P_BLACK)          # scale window under chart

# ---- encode to Nick 4-colour bytes and RLE
pbytes = []
for y in range(PH):
    for bx in range(PW // 4):
        b = 0
        for p in range(4):
            c = pimg[y][bx * 4 + p]
            if c & 1: b |= 0x80 >> p
            if c & 2: b |= 0x08 >> p
        pbytes.append(b)

def rle(data):
    out, i, n = [], 0, len(data)
    lit = []
    def flush():
        while lit:
            chunk = lit[:128]
            del lit[:128]
            out.append(len(chunk) - 1)
            out.extend(chunk)
    while i < n:
        j = i
        while j < n and data[j] == data[i] and j - i < 130:
            j += 1
        if j - i >= 3:
            flush()
            out.append(0x80 | (j - i - 3))
            out.append(data[i])
            i = j
        else:
            lit.append(data[i])
            i += 1
    flush()
    return out

prle = rle(pbytes)
w('panelgfx.inc', ['PANEL_RAW equ %d' % len(pbytes)])
wbin('panel.bin', pbytes)

# preview
def nick_rgb(v):
    r = ((v >> 0) & 1) * 4 + ((v >> 3) & 1) * 2 + ((v >> 6) & 1)
    g = ((v >> 1) & 1) * 4 + ((v >> 4) & 1) * 2 + ((v >> 7) & 1)
    b = ((v >> 2) & 1) * 2 + ((v >> 5) & 1)
    return (r * 255 // 7, g * 255 // 7, b * 255 // 3)
prev = Image.new('RGB', (PW, PH))
for y in range(PH):
    for x in range(PW):
        prev.putpixel((x, y), nick_rgb(PANEL_PAL[pimg[y][x]]))
prev.resize((PW * 2, PH * 2), Image.NEAREST).save(os.path.join(OUT, 'panel_preview.png'))
print('panel gfx: raw %d bytes, rle %d bytes' % (len(pbytes), len(prle)))

# ---- extra panel row 13 (radar / echo sounder lamps) + the 2-line gaps between
# text rows 7..12 (LPT entries, see gen.py).  Loaded into SEG_VA (FC) at 0x3C00
# (= "panel row 24" when FC is mapped): 8 lines row 13, 2 lines chart gap,
# 2 lines plain steel gap.  One file per language (labels).
def _enc(img):
    out = []
    for row in img:
        for bx in range(0, PW, 4):
            b = 0
            for p in range(4):
                c = row[bx + p]
                if c & 1: b |= 0x80 >> p
                if c & 2: b |= 0x08 >> p
            out.append(b)
    return out
PROW_LAMPS = (6, 25)        # lamp columns (radar.asm rad_lamps)
for _tag, _lbl in (('hu', ((0, 'RADAR'), (13, 'MÉLYSÉGMÉRŐ'))), ('en', ((0, 'RADAR'), (12, 'ECHO SOUNDER')))):
    _save, _saveh = pimg, PH
    PH = 12
    pimg = [[P_STEEL] * PW for _ in range(PH)]
    for _c, _s in _lbl:
        ptext(_c * 8, 0, _s, P_BLACK)
    for _c in PROW_LAMPS:
        pdisc(_c * 8 + 3.5, 3.5, 3.6, P_BLACK)
    for _y in (8, 9):                       # chart gap: chart background continues
        for _x in range(MAPX0, 320):
            pimg[_y][_x] = P_CREAM
        pimg[_y][MAPX0] = pimg[_y][319] = P_BLACK
    for _gx in range(MAPX0 + 16, 319, 16):
        pimg[8][_gx] = P_STEEL
    wbin('prow_%s.bin' % _tag, _enc(pimg))
    pimg, PH = _save, _saveh
