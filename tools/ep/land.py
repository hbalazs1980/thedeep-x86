#!/usr/bin/env python3
"""Coastline / island map for THE DEEP.

The patrol area is 64 x 64 km (x east, y south, metres 0..64000; 32 km before 2026-12, the
map was simply scaled x2).  The land map has 64 x 64 cells of 1024 m, 2 bits per cell: 0 sea, 1 low land, 2 hills,
3 mountains.  Writes src/gen/land.inc (grid + horizon feature table) and
build/land_preview.png.

Geography (compressed to fit the 64 km square, like a game chart):
  south-west corner  MALTA with Grand Harbour on its east coast, GOZO to the north
  north-west corner  the SICILIAN coast with its mountains
  south-east         LAMPEDUSA (long, low) and LINOSA (small volcanic cone)
  north-east         open sea (convoy route from Messina)
Convoys cross the middle of the area (16..48 km from the edge), the land stays
outside their lanes; ships and torpedoes that run into land are stopped.
"""
import os
N = 64
CELL = 1024
grid = [[0] * N for _ in range(N)]


def put(x, y, v):
    if 0 <= x < N and 0 <= y < N and v > grid[y][x]:
        grid[y][x] = v


def ellipse(cx, cy, rx, ry, v, rough=0.0, seed=1):
    import math
    for y in range(N):
        for x in range(N):
            dx = (x + 0.5 - cx) / rx
            dy = (y + 0.5 - cy) / ry
            a = math.atan2(dy, dx)
            r = 1.0 + rough * math.sin(a * 5 + seed) * math.cos(a * 3 + seed * 2)
            if dx * dx + dy * dy <= r * r:
                put(x, y, v)


# --- Malta (south-west corner): Grand Harbour is an inlet on the east coast,
#     its entrance at cell (7, 59); the dock (harbour point) at cell (4, 59)
ellipse(1.0, 59.5, 7.0, 6.5, 1, 0.10, 1)
ellipse(-0.5, 60.0, 4.5, 4.0, 2, 0.15, 2)          # Dingli heights
for x in range(4, 10):
    for y in (58, 59, 60):
        grid[y][x] = 0                              # Grand Harbour
# --- Gozo and Comino
ellipse(0.8, 50.0, 3.0, 1.6, 1, 0.12, 3)
ellipse(0.5, 50.0, 1.7, 1.0, 2, 0.1, 4)
put(5, 52, 1)
# --- Sicily (north-west corner): coast with hills and mountains inland
ellipse(3.0, -4.0, 13.5, 13.0, 1, 0.10, 5)
ellipse(2.0, -4.5, 10.0, 9.5, 2, 0.15, 6)
ellipse(1.5, -3.5, 6.5, 6.5, 3, 0.10, 7)            # the mountains
# --- Lampedusa (south-east): long and low, Linosa: small volcanic cone
ellipse(57.5, 56.0, 5.5, 1.9, 1, 0.12, 8)
ellipse(52.5, 48.5, 1.4, 1.4, 2, 0.0, 9)
put(52, 48, 3)
# --- a rocky islet (Lampione) west of Lampedusa
put(50, 56, 1)

# harbour approach and mission start points must be sea
for (x, y) in [(4, 59), (5, 59), (4, 58), (5, 58), (4, 60), (5, 60), (6, 59), (10, 59)]:
    grid[y][x] = 0
starts_128 = [(16, 238), (47, 203), (62, 156), (78, 140), (94, 125), (110, 94), (234, 24),
              (125, 109), (156, 62), (141, 109), (242, 31), (234, 117), (125, 78), (141, 78),
              (125, 125), (94, 156), (94, 109), (234, 20), (40, 200)]
for sx, sy in starts_128:
    cx, cy = sx * 256 // CELL, sy * 256 // CELL
    assert grid[cy][cx] == 0, ('start on land', sx, sy)
# convoy lanes: cross position 16000..48640 m must be clear 2400 m from every edge
for c in range(16000 // CELL, 48640 // CELL + 1):
    for e in (2400 // CELL, 62600 // CELL):
        assert grid[c][e] == 0 and grid[e][c] == 0, ('lane entry on land', c, e)

# horizon features: x m, y m, radius m, height m, shape (255 = peak, 120 = plateau)
FEAT = [
    (1000, 62700, 7000, 250, 70),     # Malta: four hills fitted to the land map (EP 289)
    (300, 58300, 7300, 215, 70),
    (4000, 55000, 3400, 150, 90),
    (4900, 63200, 3300, 120, 70),
    (800, 51200, 3000, 170, 120),     # Gozo
    (4000, 0, 12800, 600, 200),       # Sicily coast hills (K_w must stay < 65536)
    (1600, 0, 6400, 1100, 255),       # Sicilian mountains
    (58800, 57400, 5600, 130, 70),    # Lampedusa
    (54200, 49600, 1400, 190, 230),   # Linosa
    (10500, 3500, 5000, 260, 180),    # Sicily's eastern cape (EP 281)
]


# lighthouses (cell x, cell y, flash mask, phase, side): side 0 = Malta (lit for our
# boat coming home), 1 = Axis (lit while their convoy is at sea).  Wartime: dark otherwise.
LIGHTS = [
    (1, 49, 127, 0, 0),     # Giordan, Gozo
    (6, 57, 63, 20, 0),     # Fort St Elmo, Valletta
    (6, 61, 255, 90, 0),    # Delimara, Malta
    (62, 55, 127, 50, 1),   # Capo Grecale, Lampedusa
    (9, 6, 255, 160, 1),    # Sicilian coast light
]

# minefields: cell rectangle (x0, y0, x1, y1 inclusive), mines moored down to this depth (m),
# active from this career mission on (free and random patrols: all of them).
# A: Italian anti-submarine field off the Sicilian coast (deep), B: field in the
# approaches to Lampedusa (shallow), C: German/Italian mines laid off Malta in 1942
# (like the one that sank HMS OLYMPUS), clear of the swept channel to Grand Harbour.
MINES = [
    (12, 9, 20, 14, 60, 1),
    (44, 38, 51, 44, 25, 6),
    (13, 50, 15, 56, 40, 14),
    (13, 61, 15, 63, 40, 14),
]
for (x0, y0, x1, y1, d, m) in MINES:
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            assert grid[y][x] == 0, ('minefield on land', x, y)
    for sx, sy in starts_128:
        cx, cy = sx * 256 // CELL, sy * 256 // CELL
        assert not (x0 <= cx <= x1 and y0 <= cy <= y1), ('start in a minefield', sx, sy)

# seabed (echo sounder, land.asm floor_tick mirrors this): the depth grows with the
# distance r (cells, Chebyshev) to the nearest land cell, 20 m per cell, out to 8 cells;
# beyond that open sea 176..191 m.  BANKS cap it (shallow banks); a negative depth is
# a minimum instead (a deep basin: under minefield A one can pass below the mines).
FLOOR_R = 8
BANKS = [
    (12, 9, 20, 14, -85),    # deep water under the Sicilian minefield A (mines to 60 m)
    (43, 37, 52, 45, 48),    # Lampedusa approaches: a bank (minefield B, mines to 25 m)
]


def floor_hash(cx, cy):
    return ((cx * 7) ^ (cy * 13)) & 0xFF


def seabed(cx, cy):
    def land(x, y):
        return 0 <= x < N and 0 <= y < N and grid[y][x] > 0
    d = None
    for r in range(FLOOR_R + 1):
        if any(land(cx + dx, cy + dy) for dy in range(-r, r + 1) for dx in range(-r, r + 1)
               if max(abs(dx), abs(dy)) == r):
            d = 6 if r == 0 else r * 20 - 8 + (floor_hash(cx, cy) & 7)
            break
    if d is None:
        d = 176 + (floor_hash(cx, cy) & 15)
    for (x0, y0, x1, y1, bd) in BANKS:
        if x0 <= cx <= x1 and y0 <= cy <= y1:
            if bd < 0 and d < -bd:
                d = -bd + (floor_hash(cx, cy) & 7)
            elif 0 < bd < d:
                d = bd + (floor_hash(cx, cy) & 7)
    return d


for (x0, y0, x1, y1, d, m) in MINES:
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            assert seabed(x, y) >= d + 10, ('no room under minefield', x, y, d, seabed(x, y))


def emit(path):
    out = ['; generated by tools/land.py: 64 x 64 cells of 1024 m, 2 bits each (0 sea .. 3 mountain)',
           'land_map:']
    for y in range(N):
        row = []
        for x0 in range(0, N, 4):
            b = 0
            for k in range(4):
                b |= grid[y][x0 + k] << (2 * k)
            row.append('0x%02X' % b)
        out.append('        db ' + ','.join(row))
    out.append('; horizon features: x, y (m), K_w, K_h (= r, h * 326 / 64), shape')
    out.append('LAND_NF equ %d' % len(FEAT))
    out.append('land_feat:')
    for x, y, r, h, sh in FEAT:
        x = max(0, min(64000, x)); y = max(0, min(64000, y)) if y >= 0 else 0
        kw = r * 326 // 64
        kh = h * 326 // 64
        assert kw < 65536 and kh < 65536
        out.append('        dw %d,%d,%d,%d : db %d' % (x, y, kw, kh, sh))
    out.append('; lighthouses: x, y (m), flash mask, phase, side')
    out.append('LIGHT_N equ %d' % len(LIGHTS))
    out.append('light_tab:')
    for cx, cy, mask, ph, side in LIGHTS:
        assert grid[cy][cx] > 0, ('lighthouse in the sea', cx, cy)
        out.append('        dw %d,%d : db %d,%d,%d' % (cx * 1024 + 512, cy * 1024 + 512, mask, ph, side))
    out.append('; seabed banks: cell x0, y0, x1, y1, depth (m) cap, or 0x80 | minimum (land.asm floor_tick)')
    out.append('BANK_N equ %d' % len(BANKS))
    out.append('bank_tab:')
    for (x0, y0, x1, y1, d) in BANKS:
        out.append('        db %d,%d,%d,%d,%d' % (x0, y0, x1, y1, d if d > 0 else 0x80 | -d))
    out.append('; minefields: cell x0, y0, x1, y1, depth (m), first career mission (0-based like mis_no)')
    out.append('MINE_N equ %d' % len(MINES))
    out.append('mine_tab:')
    for (x0, y0, x1, y1, d, m) in MINES:
        out.append('        db %d,%d,%d,%d,%d,%d' % (x0, y0, x1, y1, d, m - 1))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    open(path, 'w').write('\n'.join(out) + '\n')


here = os.path.dirname(os.path.abspath(__file__))
emit(os.path.join(here, '..', 'src', 'gen', 'land.inc'))
try:
    from PIL import Image
    im = Image.new('RGB', (N * 4, N * 4))
    col = [(20, 50, 140), (200, 180, 120), (140, 120, 70), (90, 70, 50)]
    for y in range(N):
        for x in range(N):
            for i in range(4):
                for j in range(4):
                    im.putpixel((x * 4 + i, y * 4 + j), col[grid[y][x]])
    for (x0, y0, x1, y1, d, m) in MINES:
        for y in range(y0 * 4, y1 * 4 + 4, 2):
            for x in range(x0 * 4, x1 * 4 + 4, 2):
                im.putpixel((x, y), (230, 40, 40))
    for sx, sy in starts_128:
        im.putpixel((sx * 256 * 4 // CELL, sy * 256 * 4 // CELL), (255, 255, 0))
    os.makedirs(os.path.join(here, '..', 'build'), exist_ok=True)
    im.save(os.path.join(here, '..', 'build', 'land_preview.png'))
    dm = Image.new('RGB', (N * 4, N * 4))
    for y in range(N):
        for x in range(N):
            if grid[y][x]:
                c = col[grid[y][x]]
            else:
                v = seabed(x, y)
                c = (max(0, 200 - v), max(0, 230 - v), 255 - v // 2)
            for i in range(4):
                for j in range(4):
                    dm.putpixel((x * 4 + i, y * 4 + j), c)
    dm.save(os.path.join(here, '..', 'build', 'depth_preview.png'))
except ImportError:
    pass
