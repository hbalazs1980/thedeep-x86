#!/usr/bin/env python3
"""The two side-view drawings of EP BUILD 299 for chapter 13 (schooner, shore battery), drawn with the EP's own
drawing kit (tools/ep/shipsvg.py) in its style -> docs/ep/img/ships/schooner.svg, battery.svg.
The schooner has the same geometry as her game sprite (tools/mkships.py), the battery as coast.c draws it."""
import os
D = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(D, '..', 'tools', 'ep', 'shipsvg.py')).read()
src = src[:src.index('\nfor f in (uclass')]
g = {'__name__': 'shipsvg', '__file__': os.path.join(D, '..', 'tools', 'ep', 'shipsvg.py')}
exec(compile(src, 'shipsvg.py', 'exec'), g)
g['OUT'] = os.path.join(D, 'ep', 'img', 'ships')
Ship, DARK, SUP, DECK, HULL = g['Ship'], g['DARK'], g['SUP'], g['DECK'], g['HULL']
SAIL = '#e4ddc8'

def schooner():
    s = Ship(35, 2.0, 2.6)
    s.hull(bow_rake=5.0, stern_over=2.4, sheer_bow=1.2, sheer_stern=0.7, cruiser_stern=False, col='#5a4a3c')
    d = s.deck
    s.items.append(('line', [(39.5, d(35) + 1.0), (46.0, d(35) + 2.2)], DARK, 0.35))      # bowsprit
    s.box(15.0, 20.0, 1.7, col=DECK)
    s.box(4.0, 7.5, 1.4, col=DECK)
    b = d(12)
    s.items.append(('poly', [(12.6, b + 2.4), (12.6, b + 16.5), (1.0, b + 20.5), (-1.4, b + 2.6)], SAIL))
    s.items.append(('poly', [(12.6, b + 17.4), (12.6, b + 22.8), (2.2, b + 20.9)], SAIL))
    s.items.append(('poly', [(24.6, b + 2.6), (24.6, b + 15.0), (14.4, b + 18.4), (13.8, b + 2.7)], SAIL))
    s.items.append(('poly', [(25.4, b + 3.0), (25.4, b + 17.5), (37.5, b + 2.0)], SAIL))
    s.items.append(('poly', [(26.0, b + 18.6), (45.0, b + 2.6), (39.0, b + 2.3)], SAIL))
    s.mast(12.6, 23.5, base=b, rake=0.6)
    s.mast(24.6, 21.0, base=b, rake=0.6)
    s.items.append(('line', [(24.0, b + 21.0), (12.0, b + 23.5)], DARK, 0.15))
    s.items.append(('line', [(24.0, b + 21.0), (46.0, d(35) + 2.2)], DARK, 0.15))
    s.items.append(('line', [(12.0, b + 23.5), (-2.0, d(0) + 0.5)], DARK, 0.15))
    s.box(28.6, 33.4, 0.9, col=DARK)                                                       # the Q-ship's dropped screen
    s.gun(31.0, size=1.1, base=d(31) + 0.9, facing=1)
    s.svg('schooner', 60)

def battery():
    s = Ship(60, 0.0, 0.0)
    rock = '#c9b48c'
    s.items.append(('poly', [(-22, 0), (-10, 9), (70, 9), (82, 0)], rock))                 # the limestone headland
    s.items.append(('poly', [(-14, 3), (-8, 7), (4, 8), (-2, 4)], '#b09a72'))
    s.items.append(('poly', [(58, 2), (66, 7), (76, 3)], '#b09a72'))
    s.items.append(('poly', [(0, 9), (5, 15), (55, 15), (60, 9)], '#a3a8aa'))              # the concrete parapet
    s.items.append(('poly', [(5, 15), (5, 15.6), (55, 15.6), (55, 15)], '#c3c8ca'))
    for gx in (12, 30, 48):                                                                # 152 mm guns behind shields
        s.items.append(('poly', [(gx - 3, 15), (gx - 3, 17.8), (gx - 1.8, 18.5), (gx + 3, 18.5), (gx + 3, 15)], SUP))
        s.items.append(('line', [(gx - 3, 17.2), (gx - 12, 18.6)], DARK, 0.6))
    s.items.append(('poly', [(52, 15.6), (52, 24), (56, 24), (56, 15.6)], '#8f9598'))      # the rangefinder post
    s.items.append(('poly', [(50, 24), (50, 25.4), (58, 25.4), (58, 24)], DARK))
    s.items.append(('line', [(54, 25.4), (54, 30)], DARK, 0.2))                            # flagstaff
    s.items.append(('poly', [(54, 30), (54, 28.4), (57, 29.2)], '#2e8b3a'))                # the Italian flag, green part
    s.svg('battery', 110)

schooner()
battery()
print('svg ok')
