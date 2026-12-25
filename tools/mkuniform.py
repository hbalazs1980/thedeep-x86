#!/usr/bin/env python3
"""Two painted pictures for the PC pages (640 x 304, rendered at 2x):
 - the service record: the captain's reefer jacket on its hanger against the
   panelled wardroom wall; sleeve lace by rank (patches: midshipman's white
   collar patches, then 1..4 rings with the executive curl, the thin ring of a
   lieutenant-commander) and the five decorations (ribbon + medal sprites,
   transparent), all with one palette;
 - the boat lost: dawn over a grey sea, an oil slick with its sheen, debris
   and a life ring drifting, air still bubbling up."""
import os, sys, math
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mkofficer as MO
from mkofficer import (W, H, XS, YS, fbm, vnoise, col, blend, smoothstep, ell, poly_mask, line_mask, fblur)

NAVY = (28, 32, 58)
GOLD = (222, 176, 66)
CX = 640
CUFF_Y = 470                 # top of the cuff band (2x)
SLEEVES = (-1, 1)


def sleeve_x(side, y):
    """centre of a sleeve at height y (it hangs a little outwards)"""
    return CX + side * (430 + 0.10 * (y - 120))      # wide apart: the medals fit on the breast (his wish)


def sleeve_pts(side):
    """outline of a hanging sleeve"""
    top = 110
    pts = [(sleeve_x(side, y) - side * 90, y) for y in (top, H)]
    return pts + [(sleeve_x(side, H) + side * 80, H), (sleeve_x(side, top) + side * 60, top)]


def wall(img):
    # dark oak panelling with mouldings, warm lamp light from above left
    n = fbm(W, H, 50, 5)
    grain = 0.93 + 0.07 * np.sin(YS / 3.0 + 9 * vnoise(W, H, 40, 6))
    light = 0.55 + 0.45 * np.exp(-(((XS - 380) / 700) ** 2 + ((YS - 0) / 500) ** 2))
    img[:] = col((78, 50, 30)) * (light * grain * (0.9 + 0.15 * n))[..., None]
    for x0 in range(-40, W, 320):
        fr = ((np.abs(XS - x0) < 10) | (np.abs(XS - x0 - 300) < 0)).astype(float)
        blend(img, fr, col((50, 30, 18)), 0.8)
        blend(img, ((XS > x0 + 26) & (XS < x0 + 30)).astype(float), col((140, 96, 60)), 0.6)
    blend(img, ((YS > 40) & (YS < 46)).astype(float), col((140, 96, 60)), 0.5)


def hanger(img):
    blend(img, line_mask([(CX, -10), (CX, 34), (CX - 12, 46)], 6, 1), col((170, 170, 176)), 1)
    blend(img, line_mask([(CX - 330, 118), (CX, 56), (CX + 330, 118)], 18, 2), col((120, 74, 40)), 1)


def jacket(img):
    sy = 120
    body = poly_mask([(CX - 150, 60), (CX - 440, 110), (CX - 470, 200), (CX - 440, H), (CX + 440, H), (CX + 470, 200),
                      (CX + 440, 110), (CX + 150, 60)], 2)
    jl = 0.5 + 0.5 * smoothstep(CX - 400, CX + 400, XS) * 0.6 + 0.3 * np.exp(-((XS - CX + 120) / 300) ** 2)
    cloth = col(NAVY) * (0.6 + 0.6 * jl)[..., None] * (0.9 + 0.14 * fbm(W, H, 4, 91, 3))[..., None]
    blend(img, body, cloth, 1)
    # inside: the shirt is not there, the lining (dark silk) and the collar
    vneck = poly_mask([(CX - 110, 60), (CX + 110, 60), (CX + 20, 330), (CX - 20, 330)], 1.5)
    blend(img, vneck, col((44, 38, 56)) * (0.55 + 0.45 * smoothstep(60, 330, YS))[..., None], 1)
    for side in (-1, 1):
        lap = poly_mask([(CX + side * 112, 58), (CX + side * 200, 110), (CX + side * 150, 190), (CX + side * 40, 380),
                         (CX + side * 22, 330)], 1.5)
        blend(img, lap, col((34, 40, 72)) * (0.8 if side < 0 else 1.1), 1)
        blend(img, line_mask([(CX + side * 198, 110), (CX + side * 150, 190), (CX + side * 42, 378)], 2.5, 0.8), col((64, 74, 116)), 0.8)
        blend(img, line_mask([(CX + side * 112, 58), (CX + side * 200, 110)], 3, 1), col((14, 16, 30)), 0.6)
    # gilt buttons, double-breasted: 3 x 2
    for row in range(3):
        for side in (-1, 1):
            bx, by = CX + side * 76, 400 + row * 70
            blend(img, ell(bx, by, 11, 11), col((140, 100, 36)), 1)
            blend(img, ell(bx - 2, by - 2, 8, 8), col((226, 184, 84)), 1)
            blend(img, ell(bx - 3, by - 4, 3, 2.4), col((255, 244, 200)), 1)
            blend(img, line_mask([(bx - 4, by + 1), (bx + 4, by + 1)], 1.5, 0.4), col((120, 86, 30)), 0.8)
    # breast pocket welt (left breast, our right) under the ribbons
    blend(img, line_mask([(CX + 124, 446), (CX + 324, 442)], 4, 1), col((14, 16, 30)), 0.7)
    # sleeves hanging at the sides
    for side in SLEEVES:
        sl = poly_mask(sleeve_pts(side), 2)
        shade = 0.55 + 0.6 * smoothstep(sleeve_x(side, YS) - 90, sleeve_x(side, YS) + 90, XS) * (1 if side > 0 else 0.6)
        blend(img, sl, col(NAVY) * shade[..., None] * (0.9 + 0.14 * fbm(W, H, 4, 92, 3))[..., None], 1)
        # seam with the body and folds at the elbow
        top = 110
        blend(img, line_mask([(sleeve_x(side, top) - side * 90, top), (sleeve_x(side, H) - side * 90, H)], 6, 3), col((8, 10, 22)), 0.6)
        blend(img, line_mask([(CX + side * 196, 108), (CX + side * 430, 84), (CX + side * 514, 150)], 4, 3), col((70, 80, 124)), 0.35)
        for k in range(3):
            y = 300 + k * 26
            blend(img, line_mask([(sleeve_x(side, y) - 60, y), (sleeve_x(side, y) + 50, y + 14)], 3, 3), col((10, 12, 26)), 0.4)


def lace_band(img, side, y, h, curl=False):
    """one gold ring round the sleeve at height y (thickness h)"""
    x0, x1 = sleeve_x(side, y) - 88, sleeve_x(side, y) + 80
    m = ((XS > x0) & (XS < x1) & (YS > y) & (YS < y + h)).astype(float)
    m = np.minimum(m, poly_mask([(x0, y - 4), (x1, y - 8), (x1, y + h + 8), (x0, y + h + 4)], 0.8))
    m = np.minimum(m, poly_mask(sleeve_pts(side), 0.8))      # never past the edge of the sleeve (his note 2026-12-25)
    shade = 0.6 + 0.6 * smoothstep(x0, x1, XS) * (1 if side > 0 else 0.7)
    weave = 0.9 + 0.1 * np.sin(XS * 1.7 + YS * 0.4)
    gold = col(GOLD) * (shade * weave * (0.85 + 0.3 * smoothstep(y + h, y, YS)))[..., None]
    blend(img, m, gold, 1)
    blend(img, np.minimum(((XS > x0) & (XS < x1) & (np.abs(YS - y - 1) < 1.2)).astype(float), poly_mask(sleeve_pts(side), 0.8)), col((255, 232, 160)), 0.6)
    if curl:      # the executive curl: a loop on the outer side of the top ring
        cx = sleeve_x(side, y) + side * 30 - 10
        ring = ell(cx, y - 14, 18, 14) - ell(cx, y - 14, 18 - h, 14 - h)
        blend(img, np.clip(ring, 0, 1) * (YS < y + 1), gold, 1)


RINGS = {1: [(0, 9)], 2: [(0, 9), (26, 9)], 3: [(0, 9), (22, 5), (40, 9)], 4: [(0, 9), (26, 9), (52, 9)],
         5: [(0, 9), (26, 9), (52, 9), (78, 9)]}


def rank_variant(img, rank):
    if rank == 0:     # midshipman: white patches on the collar
        for side in (-1, 1):
            p = poly_mask([(CX + side * 132, 70), (CX + side * 176, 96), (CX + side * 160, 118), (CX + side * 120, 92)], 1)
            blend(img, p, col((236, 236, 230)) * (0.8 if side < 0 else 1.0), 1)
            blend(img, ell(CX + side * 150, 92, 4, 4), col((200, 160, 60)), 1)
        return
    for side in SLEEVES:
        rings = RINGS[rank]
        base = CUFF_Y + 90
        for i, (dy, h) in enumerate(rings):
            lace_band(img, side, base - dy - h, h, curl=(i == len(rings) - 1))


# decorations in order of precedence: (bit, ribbon stripes, medal kind)
RIBBONS = {
    'vc': [(150, 24, 30)] * 5,
    'dso': [(30, 40, 110), (170, 24, 30), (170, 24, 30), (170, 24, 30), (30, 40, 110)],
    'dsc': [(20, 26, 80), (20, 26, 80), (236, 236, 236), (20, 26, 80), (20, 26, 80)],
    'star': [(30, 40, 120), (30, 40, 120), (190, 30, 30), (100, 150, 220), (100, 150, 220)],
    'afr': [(210, 190, 140), (30, 40, 120), (190, 30, 30), (100, 150, 220), (210, 190, 140)],
}
MEDALS = [('vc', 0x40, 0x00), ('dso', 0x10, 0x20), ('dsc', 0x04, 0x08), ('star', 0x01, 0x80), ('afr', 0x02, 0x00)]
RIB_X, RIB_Y = CX + 118, 210        # first ribbon (2x), step RIB_STEP: all five between the buttons and the sleeve
RIB_W, RIB_H, RIB_STEP = 40, 22, 46
MED_K = 0.8                         # medal size


def shrink(mx, my):
    """draw the next shapes MED_K times smaller round (mx, my)"""
    MO.XS, MO.YS = mx + (XS - mx) / MED_K, my + (YS - my) / MED_K


def unshrink():
    MO.XS, MO.YS = XS, YS


def medal(img, kind, x):
    """ribbon + medal at slot position x (2x pixels)"""
    st = RIBBONS[kind]
    for i, c in enumerate(st):
        blend(img, ((XS >= x + i * RIB_W / 5) & (XS < x + (i + 1) * RIB_W / 5 + 0.5) & (YS > RIB_Y) & (YS < RIB_Y + RIB_H + 34)).astype(float)
              * smoothstep(RIB_Y + RIB_H + 34, RIB_Y + RIB_H + 26, YS), col(c) * 0.92, 1)
    blend(img, ((XS >= x) & (XS < x + RIB_W) & (np.abs(YS - RIB_Y - 1) < 1.5)).astype(float), col((255, 255, 255)), 0.25)
    mx, my = x + RIB_W / 2, RIB_Y + RIB_H + 50
    shrink(mx, my)
    if kind == 'vc':          # bronze cross pattee
        c = col((150, 104, 50))
        for a in range(4):
            ang = a * math.pi / 2
            p = [(mx, my), (mx + 26 * math.cos(ang - 0.42), my + 26 * math.sin(ang - 0.42)),
                 (mx + 26 * math.cos(ang + 0.42), my + 26 * math.sin(ang + 0.42))]
            blend(img, poly_mask(p, 1), c, 1)
        blend(img, ell(mx, my, 8, 8), col((180, 130, 70)), 1)
    elif kind == 'dso':       # gold and white enamel cross with the crown
        for a in range(4):
            ang = a * math.pi / 2 + math.pi / 4
            p = [(mx, my), (mx + 26 * math.cos(ang - 0.35), my + 26 * math.sin(ang - 0.35)),
                 (mx + 26 * math.cos(ang + 0.35), my + 26 * math.sin(ang + 0.35))]
            blend(img, poly_mask(p, 1), col((240, 240, 236)), 1)
            blend(img, line_mask(p + [p[0]], 2, 0.6), col(GOLD), 1)
        blend(img, ell(mx, my, 9, 9), col((30, 120, 60)), 1)
        blend(img, ell(mx, my, 6, 6), col(GOLD), 1)
    elif kind == 'dsc':       # plain silver cross
        for a in range(4):
            ang = a * math.pi / 2
            blend(img, line_mask([(mx, my), (mx + 24 * math.cos(ang), my + 24 * math.sin(ang))], 11, 1), col((200, 204, 210)), 1)
        blend(img, ell(mx, my, 7, 7), col((236, 240, 244)), 1)
    else:                      # bronze stars of the campaign
        r0, r1 = 26, 11
        p = [(mx + (r0 if k % 2 == 0 else r1) * math.sin(k * math.pi / 6), my - (r0 if k % 2 == 0 else r1) * math.cos(k * math.pi / 6)) for k in range(12)]
        blend(img, poly_mask(p, 1), col((176, 128, 60)), 1)
        blend(img, ell(mx, my, 9, 9), col((210, 160, 80)), 1)
    blend(img, ell(mx - 6, my - 8, 5, 4), col((255, 240, 200)), 0.5)
    unshrink()


# bonus-only decorations (EP design 2026-12-21): a second row of ribbon bars above the medals
RIB2 = {
    'greek': [(30, 70, 170)] * 2 + [(236, 236, 236)] + [(30, 70, 170)] + [(236, 236, 236)] + [(30, 70, 170)] * 2,
    'polish': [(170, 24, 40), (236, 236, 236)] + [(170, 24, 40)] * 3 + [(236, 236, 236), (170, 24, 40)],
    'croix': [(40, 120, 60), (180, 30, 30), (40, 120, 60), (180, 30, 30), (40, 120, 60), (180, 30, 30), (40, 120, 60)],
    'lom': [(236, 236, 236)] + [(120, 20, 50)] * 5 + [(236, 236, 236)],
    'obe': [(190, 190, 198)] + [(240, 110, 160)] * 2 + [(190, 190, 198)] + [(240, 110, 160)] * 2 + [(190, 190, 198)],
}
RIB2_ORDER = ['greek', 'polish', 'croix', 'lom', 'obe']     # = bonus_medals() bits 0..4
RIB2_SHOW = ['obe', 'greek', 'polish', 'croix', 'lom']      # left to right on the jacket (EP 228)
RIB2_Y, RIB2_H, RIB2_STEP = RIB_Y - 30, 18, RIB_W + 6


def ribbon_bar(img, kind, x):
    st = RIB2[kind]
    n = len(st)
    for i, c in enumerate(st):
        blend(img, ((XS >= x + i * RIB_W / n) & (XS < x + (i + 1) * RIB_W / n + 0.5) & (YS > RIB2_Y) & (YS < RIB2_Y + RIB2_H)).astype(float), col(c) * 0.92, 1)
    blend(img, ((XS >= x) & (XS < x + RIB_W) & (np.abs(YS - RIB2_Y - 1) < 1.5)).astype(float), col((255, 255, 255)), 0.25)
    if kind == 'croix':        # the bronze palm
        blend(img, ell(x + RIB_W / 2, RIB2_Y + RIB2_H / 2, 9, 4), col((176, 128, 60)), 1)


# the bonus-only medals (his choice 2026-12-21: medals too, not only ribbons): a second
# row on the left breast below the regular medals, each on a short drop of its ribbon
MED2_Y = RIB_Y + 112


def medal2(img, kind, x):
    st = RIB2[kind]
    n = len(st)
    y0, rh = MED2_Y, RIB_H + 34       # the same ribbon drop as the regular medals
    for i, c in enumerate(st):
        blend(img, ((XS >= x + i * RIB_W / n) & (XS < x + (i + 1) * RIB_W / n + 0.5) & (YS > y0) & (YS < y0 + rh)).astype(float)
              * smoothstep(y0 + rh, y0 + rh - 8, YS), col(c) * 0.92, 1)
    blend(img, ((XS >= x) & (XS < x + RIB_W) & (np.abs(YS - y0 - 1) < 1.5)).astype(float), col((255, 255, 255)), 0.25)
    if kind == 'croix':        # the bronze palm on the ribbon
        blend(img, ell(x + RIB_W / 2, y0 + 14, 9, 4), col((176, 128, 60)), 1)
    mx, my = x + RIB_W / 2, y0 + RIB_H + 50
    shrink(mx, my)
    bronze, light = col((160, 112, 56)), col((206, 158, 86))
    if kind == 'greek':        # silver cross with crossed swords (EP 228)
        silver, sl = col((196, 200, 208)), col((236, 240, 244))
        for a in range(4):
            ang = a * math.pi / 2
            blend(img, line_mask([(mx, my), (mx + 23 * math.cos(ang), my + 23 * math.sin(ang))], 10, 1), silver, 1)
        for a in (math.pi / 4, 3 * math.pi / 4):
            blend(img, line_mask([(mx - 22 * math.cos(a), my - 22 * math.sin(a)), (mx + 22 * math.cos(a), my + 22 * math.sin(a))], 3, 0.6), col((150, 154, 162)), 1)
        blend(img, ell(mx, my, 7, 7), sl, 1)
    elif kind == 'polish':     # thick bronze cross, a silver eagle in the middle (EP 228)
        for a in range(4):
            ang = a * math.pi / 2
            blend(img, line_mask([(mx, my), (mx + 21 * math.cos(ang), my + 21 * math.sin(ang))], 15, 1), bronze, 1)
            blend(img, ell(mx + 21 * math.cos(ang), my + 21 * math.sin(ang), 8, 8), bronze, 1)
        blend(img, ell(mx, my, 9, 9), col((200, 204, 212)), 1)
        blend(img, poly_mask([(mx - 7, my - 3), (mx + 7, my - 3), (mx + 3, my + 2), (mx, my + 7), (mx - 3, my + 2)], 0.8), col((120, 124, 134)), 1)
    elif kind == 'croix':      # bronze cross pattee with crossed swords
        for a in range(4):
            ang = a * math.pi / 2
            p = [(mx, my), (mx + 25 * math.cos(ang - 0.38), my + 25 * math.sin(ang - 0.38)),
                 (mx + 25 * math.cos(ang + 0.38), my + 25 * math.sin(ang + 0.38))]
            blend(img, poly_mask(p, 1), bronze, 1)
        for a in (math.pi / 4, 3 * math.pi / 4):
            blend(img, line_mask([(mx - 24 * math.cos(a), my - 24 * math.sin(a)), (mx + 24 * math.cos(a), my + 24 * math.sin(a))], 3, 0.6), light, 1)
        blend(img, ell(mx, my, 8, 8), light, 1)
    elif kind == 'lom':        # white enamel five-armed star, red rim, gold centre (EP 228)
        r0, r1 = 26, 11
        p = [(mx + (r0 if k % 2 == 0 else r1) * math.sin(k * math.pi / 5), my - (r0 if k % 2 == 0 else r1) * math.cos(k * math.pi / 5)) for k in range(10)]
        blend(img, poly_mask(p, 1), col((180, 30, 40)), 1)
        p = [(mx + ((r0 - 5) if k % 2 == 0 else (r1 - 2)) * math.sin(k * math.pi / 5), my - ((r0 - 5) if k % 2 == 0 else (r1 - 2)) * math.cos(k * math.pi / 5)) for k in range(10)]
        blend(img, poly_mask(p, 1), col((242, 242, 238)), 1)
        blend(img, ell(mx, my, 6, 6), col(GOLD), 1)
    else:                      # OBE: gilt cross, a red ring in the middle (EP 228)
        for a in range(4):
            ang = a * math.pi / 2
            p = [(mx, my), (mx + 25 * math.cos(ang - 0.45), my + 25 * math.sin(ang - 0.45)),
                 (mx + 25 * math.cos(ang + 0.45), my + 25 * math.sin(ang + 0.45))]
            blend(img, poly_mask(p, 1), col((226, 184, 74)), 1)
            blend(img, line_mask(p + [p[0]], 2, 0.6), col((170, 128, 40)), 1)
        blend(img, ell(mx, my, 9, 9), col((180, 30, 40)), 1)
        blend(img, ell(mx, my, 5, 5), col(GOLD), 1)
    blend(img, ell(mx - 6, my - 8, 5, 4), col((255, 240, 200)), 0.5)
    unshrink()


# the decorations of the special operations (EP 303 FINAL): on the RIGHT breast (left in the picture),
# mirrored from the regular row; a white bar on the ribbon for the second of a kind (drawn by the game)
RIB3 = {
    'george': [(176, 24, 40), (40, 70, 160), (176, 24, 40), (40, 70, 160), (176, 24, 40), (40, 70, 160), (176, 24, 40), (40, 70, 160), (176, 24, 40), (40, 70, 160), (176, 24, 40)],
    'legion': [(190, 28, 36)] * 7,
    'nlbronze': [(236, 120, 30)] * 3 + [(40, 70, 160)] + [(236, 120, 30)] * 3,
}
RIB3_ORDER = ['nlbronze', 'george', 'legion']      # = the kinds: photo, mines, harbour
RIB3_SHOW = ['george', 'legion', 'nlbronze']       # from the middle outwards (British first)
RIB3_X = 2 * CX - RIB_X - RIB_W                    # the slot next to the buttons; more slots step to the left
SUB_XC = RIB3_X - RIB_STEP + RIB_W / 2             # the badge: over the middle of the three


def medal3(img, kind, x):
    st = RIB3[kind]
    n = len(st)
    y0, rh = RIB_Y, RIB_H + 34
    for i, c in enumerate(st):
        blend(img, ((XS >= x + i * RIB_W / n) & (XS < x + (i + 1) * RIB_W / n + 0.5) & (YS > y0) & (YS < y0 + rh)).astype(float)
              * smoothstep(y0 + rh, y0 + rh - 8, YS), col(c) * 0.92, 1)
    blend(img, ((XS >= x) & (XS < x + RIB_W) & (np.abs(YS - y0 - 1) < 1.5)).astype(float), col((255, 255, 255)), 0.25)
    mx, my = x + RIB_W / 2, y0 + RIB_H + 50
    shrink(mx, my)
    if kind == 'george':       # round silver medal: St George on horseback, the dragon under him
        blend(img, ell(mx, my, 24, 24), col((150, 154, 162)), 1)
        blend(img, ell(mx, my, 21, 21), col((206, 210, 218)), 1)
        blend(img, poly_mask([(mx - 12, my + 6), (mx + 10, my + 6), (mx + 13, my - 2), (mx + 6, my - 4), (mx - 6, my - 4), (mx - 13, my + 1)], 0.8), col((130, 134, 142)), 1)
        blend(img, line_mask([(mx - 2, my - 4), (mx - 1, my - 15)], 4, 0.6), col((130, 134, 142)), 1)
        blend(img, line_mask([(mx + 4, my - 14), (mx - 12, my + 12)], 2, 0.5), col((110, 114, 122)), 1)
        blend(img, ell(mx, my - 26, 4, 4), col((170, 174, 182)), 1)      # the suspender ring
    elif kind == 'legion':     # white enamel star of five double points, a gold centre, a green wreath, a crown loop
        for k in range(5):
            ang = k * 2 * math.pi / 5 - math.pi / 2
            for sgn in (-1, 1):
                a2 = ang + sgn * 0.13
                p = [(mx, my), (mx + 27 * math.cos(a2), my + 27 * math.sin(a2)), (mx + 20 * math.cos(ang), my + 20 * math.sin(ang))]
                blend(img, poly_mask(p, 1), col((246, 246, 242)), 1)
                blend(img, line_mask(p + [p[0]], 1.6, 0.5), col(GOLD), 1)
        blend(img, ell(mx, my, 13, 13), col((40, 120, 60)), 1)
        blend(img, ell(mx, my, 9, 9), col(GOLD), 1)
        blend(img, ell(mx, my, 5, 5), col((40, 60, 160)), 1)
        blend(img, ell(mx, my - 28, 6, 4), col(GOLD), 1)
    else:                      # Dutch Bronze Cross: a bronze cross pattee, the crowned lion in the middle
        bronze, light = col((160, 112, 56)), col((206, 158, 86))
        for a in range(4):
            ang = a * math.pi / 2
            p = [(mx, my), (mx + 25 * math.cos(ang - 0.42), my + 25 * math.sin(ang - 0.42)),
                 (mx + 25 * math.cos(ang + 0.42), my + 25 * math.sin(ang + 0.42))]
            blend(img, poly_mask(p, 1), bronze, 1)
        blend(img, ell(mx, my, 9, 9), light, 1)
        blend(img, poly_mask([(mx - 4, my + 5), (mx - 4, my - 3), (mx, my - 6), (mx + 4, my - 3), (mx + 4, my + 5)], 0.6), bronze, 1)
    blend(img, ell(mx - 6, my - 8, 5, 4), col((255, 240, 200)), 0.5)
    unshrink()


SUB_Y = RIB_Y - 34          # the gold submarine badge above the ribbons of the right breast


def sub_badge(img, xc):
    """the game's own badge for all six operations: a gold submarine over a wreath, a crown above"""
    g, d = col((232, 190, 80)), col((168, 124, 40))
    y = SUB_Y
    blend(img, ell(xc, y, 46, 7), g, 1)                               # the hull
    blend(img, poly_mask([(xc - 8, y - 4), (xc - 6, y - 15), (xc + 10, y - 15), (xc + 13, y - 4)], 1), g, 1)   # the conning tower
    blend(img, line_mask([(xc + 2, y - 15), (xc + 2, y - 24)], 2, 0.5), g, 1)   # the periscope
    blend(img, line_mask([(xc - 44, y + 1), (xc + 44, y + 1)], 1.4, 0.6), d, 1)
    for k in range(-4, 5):                                            # the laurel under her
        blend(img, ell(xc + k * 10, y + 10 + abs(k) * 0.8, 5, 2.6), d if k % 2 else g, 1)
    blend(img, ell(xc - 18, y - 2, 3, 3), col((255, 244, 210)), 0.6)


def bar(img, x):
    """a bar / rosette for a second award on the ribbon"""
    blend(img, ell(x + RIB_W / 2, RIB_Y + RIB_H / 2 + 2, 7, 6), col((232, 196, 90)), 1)


def uniform_scene(rank=None, medals=(), bars=(), ribs=(), meds2=(), meds3=(), badge=None):
    img = np.zeros((H, W, 3))
    wall(img)
    hanger(img)
    jacket(img)
    if rank is not None:
        rank_variant(img, rank)
    for k, (kind, x) in enumerate(medals):
        medal(img, kind, x)
    for x in bars:
        bar(img, x)
    for kind, x in ribs:
        ribbon_bar(img, kind, x)
    for kind, x in meds2:
        medal2(img, kind, x)
    for kind, x in meds3:
        medal3(img, kind, x)
    if badge is not None:
        sub_badge(img, badge)
    vg = 1 - 0.22 * (((XS - W / 2) / W) ** 2 + ((YS - H / 2) / H) ** 2) * 2.4
    img[:] = np.clip(img * vg[..., None], 0, 255)
    return img


def small(img):
    return Image.fromarray(img.astype(np.uint8)).resize((640, 304), Image.LANCZOS)


def quantizer(frames, n=220):
    sheet = Image.new('RGB', (640, 304 * len(frames)))
    for i, f in enumerate(frames):
        sheet.paste(f, (0, 304 * i))
    pal = sheet.quantize(n, method=Image.Quantize.MEDIANCUT)
    pl = pal.getpalette()[:n * 3]
    pl += [0] * (n * 3 - len(pl))
    pal.putpalette(pl + pl[:(256 - n) * 3])

    def qz(f, dither=True):
        q = f.quantize(palette=pal, dither=Image.Dither.FLOYDSTEINBERG if dither else Image.Dither.NONE)
        a = np.asarray(q).copy()
        a[a >= n] -= n
        return a
    return pl, qz


def render_uniform():
    """-> rgb base, quantized base (P image), rank patches [6], medal sprites [5], gold index"""
    base = small(uniform_scene())
    ranks = [small(uniform_scene(r)) for r in range(6)]
    allm = small(uniform_scene(5, [(k, RIB_X + i * RIB_STEP) for i, (k, _, _) in enumerate(MEDALS)],
                               [RIB_X + i * RIB_STEP for i in range(4)]))
    meds = [small(uniform_scene(None, [(k, RIB_X)])) for k, _, _ in MEDALS]
    med2 = [small(uniform_scene(None, meds2=[(k, RIB_X)])) for k in RIB2_ORDER]
    all2 = small(uniform_scene(5, meds2=[(k, RIB_X + i * RIB_STEP) for i, k in enumerate(RIB2_SHOW)]))
    med3 = [small(uniform_scene(None, meds3=[(k, RIB3_X)])) for k in RIB3_ORDER]
    badge = small(uniform_scene(None, badge=SUB_XC))
    all3 = small(uniform_scene(5, meds3=[(k, RIB3_X - i * RIB_STEP) for i, k in enumerate(RIB3_SHOW)], badge=SUB_XC))
    # a swatch of the decorations tiled over a whole frame: their reds, blues and
    # whites get palette entries of their own instead of being merged into navy
    crop = allm.crop((RIB_X // 2 - 4, RIB_Y // 2 - 2, RIB_X // 2 + 5 * RIB_STEP // 2, RIB_Y // 2 + 60))
    crop3 = all2.crop((RIB_X // 2 - 4, MED2_Y // 2 - 2, RIB_X // 2 + 5 * RIB_STEP // 2, MED2_Y // 2 + 60))
    sw3 = Image.new('RGB', (640, 304))
    for yy in range(0, 304, crop3.height):
        for xx in range(0, 640, crop3.width):
            sw3.paste(crop3, (xx, yy))
    sw = Image.new('RGB', (640, 304))
    for yy in range(0, 304, crop.height):
        for xx in range(0, 640, crop.width):
            sw.paste(crop, (xx, yy))
    crop4 = all3.crop(((RIB3_X - 2 * RIB_STEP) // 2 - 4, SUB_Y // 2 - 16, RIB3_X // 2 + RIB_W // 2 + 4, RIB_Y // 2 + 60))
    sw4 = Image.new('RGB', (640, 304))
    for yy in range(0, 304, crop4.height):
        for xx in range(0, 640, crop4.width):
            sw4.paste(crop4, (xx, yy))
    pl, qz = quantizer([base] + ranks + [allm] + meds + [sw, sw, sw3, sw3, sw4, sw4])
    qb = qz(base)
    bA = np.asarray(base, dtype=int)
    rk = []
    for f in ranks:
        d = np.abs(np.asarray(f, dtype=int) - bA).sum(2) > 24
        ys, xs = np.nonzero(d)
        y0, y1, x0, x1 = max(0, ys.min() - 1), min(304, ys.max() + 2), max(0, xs.min() - 1), min(640, xs.max() + 2)
        rk.append((int(x0), int(y0), int(x1 - x0), int(y1 - y0), qz(f)[y0:y1, x0:x1].astype(np.uint8).tobytes()))
    md = []
    for f in meds:
        d = np.abs(np.asarray(f, dtype=int) - bA).sum(2) > 30
        ys, xs = np.nonzero(d)
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        q = qz(f, False)[y0:y1, x0:x1].astype(int) + 1        # 0 = transparent
        q[~d[y0:y1, x0:x1]] = 0
        md.append((int(x0), int(y0), int(x1 - x0), int(y1 - y0), q.astype(np.uint8).tobytes()))
    m2 = []
    for f in med2:
        d = np.abs(np.asarray(f, dtype=int) - bA).sum(2) > 30
        ys, xs = np.nonzero(d)
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        q = qz(f, False)[y0:y1, x0:x1].astype(int) + 1
        q[~d[y0:y1, x0:x1]] = 0
        m2.append((int(x0), int(y0), int(x1 - x0), int(y1 - y0), q.astype(np.uint8).tobytes()))
    render_uniform.meds2 = m2
    m3 = []
    for f in med3 + [badge]:
        d = np.abs(np.asarray(f, dtype=int) - bA).sum(2) > 30
        ys, xs = np.nonzero(d)
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        q = qz(f, False)[y0:y1, x0:x1].astype(int) + 1
        q[~d[y0:y1, x0:x1]] = 0
        m3.append((int(x0), int(y0), int(x1 - x0), int(y1 - y0), q.astype(np.uint8).tobytes()))
    render_uniform.meds3 = m3
    render_uniform.white = int(np.argmin(((np.array(pl[:660]).reshape(-1, 3) - np.array((244, 244, 244))) ** 2).sum(1)))
    p = np.array(pl[:660]).reshape(-1, 3)
    gold = int(np.argmin(((p - np.array((232, 196, 90))) ** 2).sum(1)))
    qimg = Image.fromarray(qb.astype(np.uint8), 'P')
    qimg.putpalette(pl)
    return base, qimg, rk, md, gold, RIB_STEP // 2


# ---------------------------------------------------------------- boat lost
def sunk_scene():
    img = np.zeros((H, W, 3))
    hz = 250
    t = np.clip(YS / hz, 0, 1)[..., None]
    sky = col((70, 74, 88)) * (1 - t) + col((196, 150, 120)) * t          # grey dawn, a pale glow low down
    cl = fbm(W, H, 120, 13)
    sky = sky * (0.8 + 0.3 * cl[..., None])
    glow = np.exp(-(((XS - 860) / 260) ** 2 + ((YS - hz) / 60) ** 2))
    sky += col((90, 50, 20)) * glow[..., None]
    img[:] = sky
    sea_t = np.clip((YS - hz) / (H - hz), 0, 1)
    # waves: streaks stretched along the horizon, finer towards it
    def streaks(sc, seed):
        n = vnoise(W // 6, H, sc, seed)
        return np.asarray(Image.fromarray((n * 255).astype(np.uint8)).resize((W, H), Image.BICUBIC), dtype=float) / 255
    waves = 0.55 * streaks(10, 41) + 0.45 * streaks(4, 43)
    sea = col((52, 62, 70)) * (1 - sea_t[..., None]) + col((20, 28, 34)) * sea_t[..., None]
    sea = sea * (0.8 + 0.4 * waves[..., None])
    path = np.exp(-((XS - 860) / (60 + 420 * sea_t)) ** 2)
    spark = path * smoothstep(0.6, 0.75, waves) * (1.1 - sea_t)
    sea += col((210, 150, 96)) * spark[..., None] * 0.9
    m = (YS >= hz).astype(float)
    blend(img, m, sea, 1)
    # the oil slick: one smooth dark sheet round the place she went down, a faint sheen at its rim
    sl = fbm(W, H, 90, 51, 3)
    dist = np.sqrt(((XS - 560) / 420) ** 2 + ((YS - 470) / 110) ** 2)
    slick = smoothstep(0.62, 0.48, dist + 0.5 * (sl - 0.5)) * (YS > hz + 20)
    calm = col((24, 28, 32)) * (0.9 + 0.2 * waves[..., None])
    blend(img, slick, calm, 0.75)
    edge = np.clip(slick * (1 - slick) * 4, 0, 1)
    hue = (XS * 0.01 + YS * 0.03 + 6 * sl) % 6
    rainbow = np.dstack([0.5 + 0.5 * np.cos(hue), 0.5 + 0.5 * np.cos(hue - 2.1), 0.5 + 0.5 * np.cos(hue + 2.1)]) * 70 + 50
    blend(img, edge, rainbow, 0.3)
    # bubbles still rising where she went down
    rng = np.random.default_rng(3)
    for i in range(70):
        bx, by = 560 + rng.normal(0, 40), 470 + rng.normal(0, 18)
        r = rng.uniform(2, 7)
        blend(img, ell(bx, by, r, r * 0.6) - ell(bx, by - 1, r * 0.6, r * 0.35), col((200, 210, 214)), 0.8)
    # debris: planks, a cork fender, papers, and the life ring
    for i in range(14):
        bx, by = rng.uniform(300, 900), rng.uniform(330, 580)
        a = rng.uniform(-0.6, 0.6)
        L = rng.uniform(20, 70) * (0.6 + (by - hz) / 400)
        blend(img, line_mask([(bx - L * math.cos(a), by - L * math.sin(a) * 0.3), (bx + L * math.cos(a), by + L * math.sin(a) * 0.3)],
                             rng.uniform(4, 9), 1), col((96, 70, 44)) * rng.uniform(0.6, 1.1), 1)
    lx, ly = 720, 520
    ring = ell(lx, ly, 70, 26) - ell(lx, ly, 40, 13)
    blend(img, np.clip(ring, 0, 1), col((230, 230, 222)), 1)
    for a in (0.5, 2.1, 3.7, 5.3):            # red bands of the life ring
        seg = np.clip(ring, 0, 1) * (np.abs(((np.arctan2((YS - ly) * 2.6, XS - lx) - a + math.pi) % (2 * math.pi)) - math.pi) < 0.32)
        blend(img, seg, col((190, 40, 30)), 1)
    blend(img, line_mask([(lx - 66, ly + 6), (lx, ly + 24), (lx + 66, ly + 6)], 4, 2), col((30, 36, 40)), 0.4)
    blend(img, line_mask([(lx + 60, ly - 4), (lx + 140, ly + 30), (lx + 200, ly + 20)], 3, 1), col((180, 170, 140)), 0.9)   # line
    vg = 1 - 0.3 * (((XS - W / 2) / W) ** 2 + ((YS - H / 2) / H) ** 2) * 2.4
    img[:] = np.clip(img * vg[..., None], 0, 255)
    return small(img)


if __name__ == '__main__':
    small(uniform_scene(5, [(k, RIB_X + i * RIB_STEP) for i, (k, _, _) in enumerate(MEDALS)], [RIB_X])).save('/tmp/unif.png')
    sunk_scene().save('/tmp/sunk.png')
    print('ok')
