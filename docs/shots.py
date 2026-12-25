#!/usr/bin/env python3
"""Screenshots for the manual, rendered with the host build (build/thedeep_host).
docs/shots.py [name ...]  -> docs/shots/<name>_<lang>.png  (HU = 0, EN = 1)"""
import os, subprocess, sys
from PIL import Image
ROOT = os.path.dirname(os.path.abspath(__file__)) + '/..'
OUT = ROOT + '/docs/shots'
SC = '10 0 0 32000 40000 0 10 8'          # scene: hour zoom sea x y head depth ships
def still(s=SC, **kw):
    d = {'THEDEEP_SCENE': s}
    d.update(kw); return d
def scene(s=SC, **kw):
    d = {'THEDEEP_SCENE': s, 'THEDEEP_SCENEPLAY': '1'}
    d.update(kw); return d
SHOTS = {
  # name: (env, script)  'shot' marks the picture
  'splash':   ({}, 'wait 60;shot'),
  'menu':     ({}, 'wait 40;press SPACE;wait 40;shot'),
  'settings': ({}, 'wait 40;press SPACE;wait 30' + ';press DOWN;wait 4' * 2 + ';press ENTER;wait 30;shot'),
  'modes':    ({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 30;shot'),
  'fpmenu':   ({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 20;press DOWN;wait 4;press ENTER;wait 30;shot'),
  'trainmenu':({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 20;press ENTER;wait 30;shot'),
  'name':     ({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;press B;wait 3;press A;wait 3;press L;wait 3;press A;wait 3;press Y;wait 3;press S;wait 10;shot'),
  'slots':    ({}, 'wait 40;press SPACE;wait 30;press DOWN;wait 4;press ENTER;wait 20;press ENTER;wait 30;shot'),
  'menucar':  ({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;press B;wait 3;press A;wait 3;press L;wait 3;press A;wait 3;press Z;wait 3;press S;wait 10;press ENTER;wait 60' + ';press ESC;wait 30' * 4 + ';wait 20;shot'),
  'cconfirm': ({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;press B;wait 3;press A;wait 3;press L;wait 3;press A;wait 3;press Z;wait 3;press S;wait 10;press ENTER;wait 60' + ';press ESC;wait 30' * 4 + ';wait 20' + ';press DOWN;wait 4;press ENTER;wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;shot'),
  'savemenu': ({}, 'wait 40;press SPACE;wait 30;press DOWN;wait 4;press ENTER;wait 30;shot'),
  'settings2':({}, 'wait 40;press SPACE;wait 30' + ';press DOWN;wait 4' * 2 + ';press ENTER;wait 20' + ';press DOWN;wait 4' * 4 + ';press ENTER;wait 30;shot'),
  'settings3':({}, 'wait 40;press SPACE;wait 30' + ';press DOWN;wait 4' * 2 + ';press ENTER;wait 20' + ';press DOWN;wait 4' * 4 + ';press ENTER;wait 20' + ';press DOWN;wait 4' * 5 + ';press ENTER;wait 30;shot'),
  'keys':     ({'THEDEEP_PAGE': 'k'}, 'wait 30;press DOWN;wait 4;press ENTER;wait 10;shot'),
  'echo':     ({'THEDEEP_PAGE': 'e'}, 'wait 30;shot'),
  'officer':  ({'THEDEEP_BRIEF': '1'}, 'wait 160;shot'),
  'officer2': ({'THEDEEP_BRIEF': '1'}, 'wait 40;press SPACE;wait 20;shot'),
  'orders':   ({'THEDEEP_MISSION': '11'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;shot'),
  'radlog2':  ({'THEDEEP_MISSION': '2', 'THEDEEP_RLOG': '13'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 60;press H;wait 30;press DOWN;wait 20;shot'),
  'rcnord':   ({'THEDEEP_MISSION': '2'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;shot'),
  'rcnh1':    ({'THEDEEP_MISSION': '2', 'THEDEEP_RCNTEST': '2'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 60;press H;wait 30;shot'),
  'rcnh2':    ({'THEDEEP_MISSION': '2', 'THEDEEP_RCNTEST': '3'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 60;press H;wait 30;shot'),
  'rcnfail':  ({'THEDEEP_MISSION': '2', 'THEDEEP_RCNTEST': '1'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 3000;shot'),
  'rcnmsg':   ({'THEDEEP_MISSION': '2', 'THEDEEP_RCNTEST': '4'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 100;shot'),
  'bnorders': ({'THEDEEP_MISSION': '4'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;shot'),
  'bnradio':  ({'THEDEEP_MISSION': '4', 'THEDEEP_BTEST': '1'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 120;shot'),
  'bnhpage':  ({'THEDEEP_MISSION': '4', 'THEDEEP_BTEST': '1'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 60;press H;wait 30;shot'),
  'bndone':   ({'THEDEEP_MISSION': '4', 'THEDEEP_BTEST': '2'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 60;press H;wait 30;shot'),
  'bndebr':   ({'THEDEEP_MISSION': '4', 'THEDEEP_BTEST': '3'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 300;shot'),
  'bnuni':    ({'THEDEEP_MISSION': '4', 'THEDEEP_BTEST': '3'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 300;press SPACE;wait 60;shot'),
  'bnribbon': ({'THEDEEP_UNIFORM': '3 255 1023'}, 'wait 30;shot'),
  'uniform':  ({'THEDEEP_UNIFORM': '3 21'}, 'wait 40;shot'),
  'uniform5': ({'THEDEEP_UNIFORM': '5 255'}, 'wait 40;shot'),
  'debrief':  ({'THEDEEP_END': '1'}, 'wait 60;shot'),
  'lost':     ({'THEDEEP_END': '3'}, 'wait 60;shot'),
  'court':    ({'THEDEEP_END': '4'}, 'wait 60;shot'),
  'log':      ({'THEDEEP_LOG': '1'}, 'wait 40;shot'),
  # in the game: a scene of every kind of ship ahead, the game running
  'bridge':   (scene('10 1 1 32000 40000 0 0 8'), 'wait 30;shot'),
  'bridge1':  (scene('10 0 1 32000 40000 0 0 8'), 'wait 30;shot'),
  'bino':     (scene('10 0 1 32000 40000 0 0 8'), 'wait 20;press B;wait 30;shot'),
  'peri':     (scene('10 0 1 32000 40000 0 12 8'), 'wait 30;shot'),
  'peri4':    (scene('10 1 1 32000 40000 0 12 8'), 'wait 30;shot'),
  'hydro':    (scene('10 0 1 32000 40000 0 42 8'), 'wait 60;shot'),
  'ext':      (scene('10 0 1 32000 40000 0 0 8'), 'wait 20;press V;wait 30;shot'),
  # own damage in the outside view (THEDEEP_DMG = bow tower battery engine stern hull %)
  'ds0_70':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='70 100 100 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds0_40':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='40 100 100 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds0_15':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='15 100 100 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds1_70':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 70 100 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds1_40':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 40 100 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds1_15':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 15 100 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds2_70':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 70 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds2_40':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 40 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds2_15':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 15 100 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds3_70':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 70 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds3_40':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 40 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds3_15':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 15 100 100'), 'wait 20;press V;wait 30;shot'),
  'ds4_70':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 100 70 100'), 'wait 20;press V;wait 30;shot'),
  'ds4_40':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 100 40 100'), 'wait 20;press V;wait 30;shot'),
  'ds4_15':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 100 15 100'), 'wait 20;press V;wait 30;shot'),
  'ds5_70':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 100 100 70'), 'wait 20;press V;wait 30;shot'),
  'ds5_40':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 100 100 40'), 'wait 20;press V;wait 30;shot'),
  'ds5_15':   (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='100 100 100 100 100 15'), 'wait 20;press V;wait 30;shot'),
  'dmg1':     (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='70 60 65 55 70 60'), 'wait 20;press V;wait 30;shot'),
  'dmg2':     (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='40 35 45 30 40 45'), 'wait 20;press V;wait 30;shot'),
  'dmg3':     (scene('1000 0 1 32000 40000 0 24 0', THEDEEP_DMG='40 35 45 30 40 45'), 'wait 20;press V;wait 30;shot'),
  'dmg4':     (scene('1000 0 1 32000 40000 0 0 0', THEDEEP_DMG='15 15 60 60 10 60'), 'wait 20;press V;wait 30;shot'),
  'extdeep':  (scene('10 0 1 32000 40000 0 28 8'), 'wait 20;press V;wait 30;shot'),
  'extship':  (scene('10 0 1 32000 40000 0 20 8', THEDEEP_KIND='1 15 10', THEDEEP_NOAIR='1'), 'wait 20;press V;wait 30;shot'),
  'radar':    (scene('10 0 1 32000 40000 0 0 8'), 'wait 20;press Y;wait 10;press U;wait 80;shot'),
  'chart':    (scene('10 0 1 32000 40000 0 12 8'), 'wait 20;press TAB;wait 30;shot'),
  'chart2':   (scene('10 0 1 32000 40000 0 12 8'), 'wait 20;press TAB;wait 20;press N;wait 30;shot'),
  'torpmap':  (scene('10 0 1 32000 40000 0 12 8', THEDEEP_KIND='1 2500 64'), 'wait 20;press SPACE;wait 10;press SPACE;wait 1200;press TAB;wait 20;press N;wait 10;press N;wait 10;press N;wait 30;shot'),
  'lhnight':  (scene('2300 0 0 12000 61000 248 0 0', THEDEEP_LIGHTON='1'), 'wait 30;shot'),
  'lhbino':   (scene('2300 2 0 12000 61000 251 0 0', THEDEEP_LIGHTON='1'), 'wait 30;shot'),
  'lhgozo':   (scene('2300 2 0 8000 52000 280 0 0', THEDEEP_LIGHTON='1'), 'wait 30;shot'),
  'lhmap':    (scene('2300 0 0 12000 61000 248 0 0', THEDEEP_LIGHTON='1', THEDEEP_VIEW='-40'), 'wait 20;press TAB;wait 20;press N;wait 30;shot'),
  'lhmap1':   (scene('2300 0 0 30000 40000 248 0 0'), 'wait 20;press TAB;wait 30;shot'),
  'legend':   (scene('10 0 1 32000 40000 0 12 8', THEDEEP_LEGEND='1'), 'wait 20;press TAB;wait 20;press N;wait 10;press N;wait 10;press N;wait 30;shot'),
  'panelmap': (scene('10 0 1 32000 40000 0 12 8', THEDEEP_KIND='1 2500 64', THEDEEP_ETORP='3500 200'), 'wait 20;press SPACE;wait 10;press SPACE;wait 1200;shot'),
  'etorpmap': (scene('10 0 1 32000 40000 0 12 8', THEDEEP_KIND='1 2500 64', THEDEEP_ETORP='3500 200'), 'wait 20;press SPACE;wait 10;press SPACE;wait 1200;press TAB;wait 20;press N;wait 10;press N;wait 10;press N;wait 30;shot'),
  'chart4':   (scene('10 0 1 32000 40000 0 12 8'), 'wait 20;press TAB;wait 20;press N;wait 10;press N;wait 30;shot'),
  'help':     ({'THEDEEP_MISSION': '2', 'THEDEEP_RLOG': '13'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;press SPACE;wait 60;press H;wait 30;shot'),
  'kpage':    (scene('10 0 1 32000 40000 0 12 8'), 'wait 20;press K;wait 30;shot'),
  'dmg':      (scene('10 0 1 32000 40000 0 12 8'), 'wait 20;press D;wait 30;shot'),
  'gsight':   (scene('10 0 1 32000 40000 0 0 8'), 'wait 20;press G;wait 30;shot'),
  'msight':   (scene('10 0 1 32000 40000 0 0 8', THEDEEP_PLANE='2 900 0 300 1 180'), 'wait 20;press J;wait 30;shot'),
  'aim':      (scene('10 0 1 32000 40000 0 12 8'), 'wait 30;shot'),
  'extsc':    (scene('10 0 1 32000 40000 0 20 0', THEDEEP_SCHOONER='30 80 2', THEDEEP_NOAIR='1'), 'wait 80;press V;wait 30;shot'),
  'extsub':   (scene('10 0 1 32000 40000 0 20 8', THEDEEP_KIND='9 15 10', THEDEEP_NOAIR='1'), 'wait 20;press V;wait 30;shot'),
  'extdd':    (scene('10 0 1 32000 40000 0 20 8', THEDEEP_KIND='3 15 10', THEDEEP_NOAIR='1'), 'wait 20;press V;wait 30;shot'),
  'rain':     (scene('10 0 2 32000 40000 0 0 8', THEDEEP_FOG='3'), 'wait 30;shot'),
  'rainn':    (scene('2230 0 2 32000 40000 0 0 8', THEDEEP_FOG='3'), 'wait 30;shot'),
  'aimo':     (scene('10 0 1 32000 40000 0 12 8'), 'wait 30;press O;wait 5;shot'),
  'coast':    (scene('10 0 0 6000 58600 225 0 0'), 'wait 30;shot'),
  'harbour':  (scene('10 0 0 6000 58600 225 0 0'), 'wait 20;press B;wait 30;shot'),
  'fire':     (scene('16 1 1 32000 40000 0 12 8', THEDEEP_BURN='60'), 'wait 30;shot'),
  'storm':    (scene('15 0 3 32000 40000 0 12 8'), 'wait 30;shot'),
  'sunset':   (scene('19 0 1 32000 40000 270 12 8'), 'wait 30;shot'),
  'night':    (scene('23 1 1 32000 40000 0 12 8'), 'wait 30;shot'),
  'torphit':  (still('10 0 1 32000 40000 0 12 8', THEDEEP_SFX='30', THEDEEP_BENCH='6'), ''),
  'planes':   (still('10 1 1 32000 40000 0 12 8', THEDEEP_PLANE='1 1500 2 90 1 90', THEDEEP_BENCH='3'), ''),
  'mfall':    (still('10 1 1 32000 40000 0 12 8', THEDEEP_PLANE='2 1100 1 80 3 90', THEDEEP_BENCH='20'), ''),
  'k_freighter': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='1 1900 64', THEDEEP_BENCH='2'), ''),
  'k_tanker': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='2 2300 64', THEDEEP_BENCH='2'), ''),
  'k_destroyer': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='3 2000 64', THEDEEP_BENCH='2'), ''),
  'k_torpboat': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='4 1600 64', THEDEEP_BENCH='2'), ''),
  'k_allysub': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='5 900 64', THEDEEP_BENCH='2'), ''),
  'k_cruiser': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='6 3300 64', THEDEEP_BENCH='2'), ''),
  'k_dido': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='10 3300 64', THEDEEP_BENCH='2'), ''),
  'k_allydd': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='7 2000 64', THEDEEP_BENCH='2'), ''),
  'k_hosp': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='8 3000 64', THEDEEP_BENCH='2'), ''),
  'k_esub': (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='9 1300 64', THEDEEP_BENCH='2'), ''),
  'k_hospn': (still('23 1 0 32000 40000 0 12 0', THEDEEP_KIND='8 3000 64', THEDEEP_BENCH='2'), ''),
  'u_r0': ({'THEDEEP_UNIFORM': '0 0'}, 'wait 30;shot'),
  'u_r1': ({'THEDEEP_UNIFORM': '1 0'}, 'wait 30;shot'),
  'u_r2': ({'THEDEEP_UNIFORM': '2 0'}, 'wait 30;shot'),
  'u_r3': ({'THEDEEP_UNIFORM': '3 0'}, 'wait 30;shot'),
  'u_r4': ({'THEDEEP_UNIFORM': '4 0'}, 'wait 30;shot'),
  'u_r5': ({'THEDEEP_UNIFORM': '5 0'}, 'wait 30;shot'),
  'seadawn':  (still('642 0 1 30000 30000 90 0 0'), 'wait 30;shot'),
  'seadusk':  (still('1830 0 1 30000 30000 270 0 0'), 'wait 30;shot'),
  'harbx1':   (still('10 0 0 5800 59200 225 0 0'), 'wait 30;shot'),
  'harbl':    (still('10 2 0 5800 59200 220 0 0'), 'wait 30;shot'),
  'harbr':    (still('10 2 0 5800 59200 240 0 0'), 'wait 30;shot'),
  'progress': ({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;press B;wait 3;press A;wait 3;press L;wait 3;press A;wait 3;press Z;wait 3;press S;wait 10;press ENTER;wait 60' + ';press ESC;wait 30' * 4 + ';wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;shot'),
  'hof':      ({'THEDEEP_LOG': '1'}, 'wait 40;press SPACE;wait 30;shot'),
  'tfwild':   (scene('1000 1 0 32000 40000 0 12 0', THEDEEP_TFFORCE='2', THEDEEP_NOAIR='1'), 'wait 30;press SPACE;wait 330;shot'),
  'tfchart':  (scene('1000 1 0 32000 40000 0 12 0', THEDEEP_TFFORCE='2', THEDEEP_NOAIR='1'), 'wait 30;press SPACE;wait 330;press TAB;wait 10;press N;press N;press N;wait 20;shot'),
  'set3':     ({}, 'wait 40;press SPACE;wait 30' + ';press DOWN;wait 4' * 2 + ';press ENTER;wait 30' + ';press DOWN;wait 4' * 4 + ';press ENTER;wait 30' + ';press DOWN;wait 4' * 6 + ';press ENTER;wait 30;press DOWN;wait 4;press DOWN;wait 10;shot'),
  'set2':     ({}, 'wait 40;press SPACE;wait 30' + ';press DOWN;wait 4' * 2 + ';press ENTER;wait 30' + ';press DOWN;wait 4' * 4 + ';press ENTER;wait 30;shot'),
  'history':  ({}, 'wait 40;press SPACE;wait 30;press ENTER;wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;press B;wait 3;press A;wait 3;press L;wait 3;press A;wait 3;press Z;wait 3;press S;wait 10;press ENTER;wait 60' + ';press ESC;wait 30' * 4 + ';wait 20' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30' + ';press DOWN;wait 4' * 3 + ';press ENTER;wait 30;shot'),
}
for _k, _t in enumerate((8.6, 8.4, 8.0, 8.8, 8.2, 8.0, 7.6, 11.6)):     # the history scenes, one still each
    SHOTS['cine%d' % _k] = ({'THEDEEP_CINE': str(_k)}, 'wait %d;shot' % int(_t * 50))
# BUILD 150: patrol replay, mission code, Jolly Roger, convoy-left message (his wishes 2026-12-24)
_MC = 'wait 200;press ENTER;wait 60;press ENTER;wait 60;press DOWN;wait 10;press DOWN;wait 10;press ENTER;wait 60'
_SP = 'wait 100;press SPACE;wait 60;press SPACE;wait 60;press SPACE'
SHOTS.update({
  'jolly':    ({'THEDEEP_JOLLY': '23 7 4 2 5 64 21'}, 'wait 30;shot'),
  'replay1':  ({'THEDEEP_MISSION': '1', 'THEDEEP_RPDEMO': '1'}, _SP + ';wait 300;shot'),
  'replay2':  ({'THEDEEP_MISSION': '1', 'THEDEEP_RPDEMO': '1'}, _SP + ';wait 700;shot'),
  'mcode':    ({'THEDEEP_MCODE': '0x7777'}, _MC + ';shot'),
  'mcbad':    ({'THEDEEP_MCODE': '0x7777'}, _MC + ';press LEFT;press LEFT;press LEFT;wait 5' + ';press A;wait 5' * 4 + ';press SPACE;wait 20;shot'),
  'mcorders': ({'THEDEEP_MCODE': '0x7777'}, _MC + ';press SPACE;wait 100;press SPACE;wait 100;shot'),
  'cgone':    ({'THEDEEP_MISSION': '0', 'THEDEEP_CGONE': '1'}, 'wait 100;press SPACE;wait 60;press SPACE;wait 60;press SPACE;wait 60;press SPACE;wait 60;wait 100;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 5;hold T 3;wait 800' + ';press H;wait 20;press DOWN;wait 10;press DOWN;wait 10;shot'),
})
# BUILD 154: black night sea 21:30-04:30 (EP 294, his "Maradjon így. Ez jó")
SHOTS.update({
  'bsea':   (scene('2100 0 1 32000 40000 0 0 8'), 'wait 30;shot'),
  'bsea2':  (scene('2330 0 0 32000 30000 158 0 0'), 'wait 30;shot'),
})
# BUILD 157: changing weather (EP 296)
SHOTS.update({
  'wxa': ({'THEDEEP_MISSION': '4', 'THEDEEP_WXSET': '3 3 2'}, 'wait 100;press SPACE;wait 60;press SPACE;wait 60;press SPACE;wait 3500;shot'),
  'wxb': ({'THEDEEP_MISSION': '4', 'THEDEEP_WXSET': '3 3 2'}, 'wait 100;press SPACE;wait 60;press SPACE;wait 60;press SPACE;wait 4500;shot'),
})
# BUILD 161: torpedo analysis (EP 297): a made-up page of every outcome, a real hit, the fail page key
SHOTS.update({
  'tqpage': (scene('1100 0 0 32000 40000 0 10 1', THEDEEP_AUTOFAIL='2 5', THEDEEP_TQPAGE='1', THEDEEP_TQFAKE='8'), 'wait 30;shot'),
  'tqhit':  (scene('1100 0 0 32000 40000 0 10 1', THEDEEP_KIND='1 700 192 2 0', THEDEEP_AUTOFAIL='2 3300', THEDEEP_TQPAGE='1'),
             'wait 20;press SPACE;wait 60;press SPACE;wait 60;hold RIGHT 25;wait 10;press SPACE;wait 60;hold LEFT 50;wait 10;press SPACE;wait 3500;shot'),
  'tqfail': ({'THEDEEP_MISSION': '1', 'THEDEEP_AUTOFAIL': '2 3000'}, _SP + ';wait 3300;shot'),
})
# BUILD 161: ship recognition (manual ch. 13, his "miért nem azt a részt bővítjük?"): every type side-on at 2.5 km X4,
# a merchant at 1/2/4/6 km, merchant and destroyer at 0/30/60/90 degrees on the bow, night silhouettes
def _rc(t, d, h, hr='10'):
    return (still(hr + ' 1 0 32000 40000 0 12 0', THEDEEP_KIND='%d %d %d' % (t, d, h), THEDEEP_BENCH='2', THEDEEP_NOAIM='1'), '')
for _n, _t in (('merchant', 1), ('tanker', 2), ('destroyer', 3), ('torpboat', 4), ('allysub', 5), ('cruiser', 6), ('allydd', 7), ('hospital', 8), ('esub', 9), ('dido', 10)):
    SHOTS['rc_id_' + _n] = _rc(_t, 2500, 64)
for _d in (1, 2, 4, 6): SHOTS['rc_dist_%d' % _d] = _rc(1, _d * 1000, 64)
for _a, _h in ((0, 128), (30, 149), (60, 171), (90, 192)):
    SHOTS['rc_ang_merchant_%d' % _a] = _rc(1, 2500, _h)
    SHOTS['rc_ang_destroyer_%d' % _a] = _rc(3, 2500, _h)
for _n, _t in (('merchant', 1), ('tanker', 2), ('destroyer', 3), ('hospital', 8)): SHOTS['rc_night_' + _n] = _rc(_t, 2500, 64, '23')
SHOTS['rc_empty'] = (scene('1000 1 0 32000 40000 0 12 0', THEDEEP_NOAIM='1'), 'wait 30;shot')
SHOTS['rc_emptys'] = (still('10 1 0 32000 40000 0 12 0', THEDEEP_KIND='1 60000 64', THEDEEP_BENCH='2', THEDEEP_NOAIM='1'), '')
SHOTS['rc_id_schooner'] = (scene('1000 1 0 32000 40000 0 12 0', THEDEEP_SCHOONER='2500 0 0', THEDEEP_NOAIM='1'), 'wait 30;shot')   # EP 299
# BUILD 165: EP 298 four features: director, coast targets, bottom, crew
SHOTS.update({
  'tdticks': (scene('1000 1 0 32000 40000 0 12 0', THEDEEP_KIND='1 2500 64 100 8', THEDEEP_TDSET='3 0 90 2500 8', THEDEEP_NOAIM='1'), 'wait 40;shot'),
  'tdgate':  (scene('1000 0 0 32000 40000 0 12 0', THEDEEP_KIND='1 2500 64 100 8', THEDEEP_TDSET='5 0 90 2500 8', THEDEEP_NOAIM='1'), 'wait 40;shot'),
  'tdpage':  (scene('1000 1 0 32000 40000 0 12 0', THEDEEP_KIND='1 2500 64 100 8', THEDEEP_TDSET='5 0 80 2400 9', THEDEEP_AUTOFAIL='2 3300', THEDEEP_TQPAGE='1'), 'wait 20;press SPACE;wait 3500;shot'),
  'bottom':  (scene('1100 0 0 17900 3500 0 30 1', THEDEEP_TELE='1', THEDEEP_SPD='0', THEDEEP_BAL='200'), 'wait 600;press Q;wait 60;shot'),
  'ctday':   (scene('1000 2 0 15104 6400 0 0 0', THEDEEP_CTSET='0 1'), 'wait 60;shot'),
  'ctdead':  (scene('1000 2 0 15104 6400 0 0 0', THEDEEP_CTSET='1 1'), 'wait 60;shot'),
  'ctnight': (scene('2200 2 0 15104 6400 0 0 0', THEDEEP_CTSET='0 1'), 'wait 60;shot'),
  'ctdepot': (scene('1000 2 0 58624 58000 0 0 0', THEDEEP_CTSET='0 8'), 'wait 60;shot'),
  'ctmap':   (scene('1000 0 0 15104 6400 0 0 0'), 'wait 30;press TAB;wait 30;press N;wait 10;press N;wait 10;press N;wait 30;shot'),
  'ctdeb':   ({'THEDEEP_END': '1', 'THEDEEP_CTSET': '3 3'}, 'wait 40;shot'),
  # EP 299: the newspaper, schooners, the supply balance
  'news':    ({'THEDEEP_END': '5', 'THEDEEP_NEWSK': '2 1 1 0 1', 'THEDEEP_SUP': '42'}, 'wait 40;shot'),
  'newsct':  ({'THEDEEP_END': '5', 'THEDEEP_NEWSK': '0 0 0 0 0', 'THEDEEP_CTSET': '1 1', 'THEDEEP_SUP': '81'}, 'wait 40;shot'),
  'schooner': (scene('1000 2 0 32000 30000 0 0 0', THEDEEP_SCHOONER='1600 0 0'), 'wait 60;shot'),
  'qship':   (scene('1000 2 0 32000 30000 0 0 0', THEDEEP_SCHOONER='1200 0 2'), 'wait 200;shot'),
  'k_schooner': (scene('1000 1 0 32000 30000 0 12 0', THEDEEP_SCHOONER='1500 0 0'), 'wait 40;shot'),
  'k_qship': (scene('1000 1 0 32000 30000 0 12 0', THEDEEP_SCHOONER='1500 0 2'), 'wait 40;shot'),
  'k_battery': (scene('1000 1 0 15104 4700 8 12 0'), 'wait 40;shot'),
  'schmap':  (scene('1000 0 0 32000 30000 0 0 0', THEDEEP_SCHOONER='2500 40 0'), 'wait 40;press TAB;wait 20;press N;wait 10;press N;wait 30;shot'),
  'supord0': ({'THEDEEP_MISSION': '11', 'THEDEEP_SUP': '60'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;shot'),
  'supord1': ({'THEDEEP_MISSION': '11', 'THEDEEP_SUP': '85'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;shot'),
  'supord2': ({'THEDEEP_MISSION': '11', 'THEDEEP_SUP': '30'}, 'wait 30;press SPACE;wait 10;press SPACE;wait 30;shot'),
  'newslost': ({'THEDEEP_END': '6', 'THEDEEP_NEWSK': '1 0 0 0 0', 'THEDEEP_SUP': '63'}, 'wait 40;shot'),
})
# EP 303: the special operations (docs/specops.py)
_SB = 'wait 30;press SPACE;wait 20;press SPACE;wait 20;press SPACE;wait 80'
SHOTS.update({
  'sp_mode':   ({'THEDEEP_FAKECAR': '6 0'}, 'wait 200;press ENTER;wait 60;press ENTER;wait 60;press DOWN;wait 20;shot'),
  'sp_menu':   ({'THEDEEP_FAKECAR': '6 9'}, 'wait 200;press ENTER;wait 60;press ENTER;wait 60;press DOWN;wait 10;press ENTER;wait 40;press DOWN;wait 20;shot'),
  'sp_orders': ({'THEDEEP_SPEC': '2'}, 'wait 30;press SPACE;wait 20;press SPACE;wait 40;shot'),
  'sp_photo':  ({'THEDEEP_SPEC': '3', 'THEDEEP_NOAIR': '1', 'THEDEEP_SPPOS': '10300 9100 0 10 9 1'}, _SB + ';press P;wait 30;press N;wait 20;press ENTER;wait 30;shot'),
  'sp_phold':  ({'THEDEEP_SPEC': '1', 'THEDEEP_NOAIR': '1'}, _SB + ';press SPACE;wait 300;shot'),
  'sp_mines':  ({'THEDEEP_SPEC': '2', 'THEDEEP_NOAIR': '1', 'THEDEEP_SPMINES': '3', 'THEDEEP_SPPOS': '39600 9500 180 20 9 1'}, _SB + ';press ENTER;wait 30;press TAB;wait 30;press N;wait 10;press N;wait 10;press N;wait 30;shot'),
  'sp_mhit':   ({'THEDEEP_SPEC': '2', 'THEDEEP_NOAIR': '1', 'THEDEEP_WARP': '1', 'THEDEEP_SPMINES': '4', 'THEDEEP_SPPOS': '28000 20000 0 0 9 1'}, _SB + ';wait 5400;shot'),
  'sp_harb':   ({'THEDEEP_SPEC': '6', 'THEDEEP_NOAIR': '1', 'THEDEEP_SPPOS': '9900 10200 0 0 1 1'}, _SB + ';press TAB;wait 30;press N;wait 10;press N;wait 10;press N;wait 30;shot'),
  'sp_skyline': ({'THEDEEP_SPEC': '6', 'THEDEEP_NOAIR': '1', 'THEDEEP_SPPOS': '10300 9300 0 0 10 1'}, _SB + ';press B;wait 40;shot'),
  'sp_char':   ({'THEDEEP_SPEC': '4', 'THEDEEP_NOAIR': '1', 'THEDEEP_SPPOS': '9900 11000 0 0 21 1'}, _SB + ';press ENTER;wait 30;shot'),
  'sp_chelp':  ({'THEDEEP_SPEC': '4', 'THEDEEP_NOAIR': '1', 'THEDEEP_WARP': '1', 'THEDEEP_SPPOS': '9900 11000 0 0 21 1'}, _SB + ';press ENTER;wait 1200;press H;wait 30;shot'),
  'sp_help':   ({'THEDEEP_SPEC': '6', 'THEDEEP_NOAIR': '1'}, _SB + ';press H;wait 30;shot'),
  'sp_news':   ({'THEDEEP_END': '5', 'THEDEEP_SPNEWS': '2', 'THEDEEP_NEWSK': '1 1 0 0 0'}, 'wait 40;shot'),
  'sp_news6':  ({'THEDEEP_END': '5', 'THEDEEP_SPNEWS': '6', 'THEDEEP_NEWSK': '2 0 0 0 0'}, 'wait 40;shot'),
  'sp_award':  ({'THEDEEP_UNIFORM': '2 5 0 2 2'}, 'wait 40;shot'),
  'sp_bar':    ({'THEDEEP_UNIFORM': '3 21 0 45 6'}, 'wait 40;shot'),
  'sp_full':   ({'THEDEEP_UNIFORM': '5 255 1023 63 7'}, 'wait 40;shot'),
})
def run(name, env, script, lang):
    scr = '/tmp/doc_%s.scr' % name
    ppm = '/tmp/doc_%s.ppm' % name
    lines = [(('shot ' + ppm) if l.strip() == 'shot' else l.strip()) for l in script.split(';')]
    open(scr, 'w').write('\n'.join(lines + ['quit']) + '\n')
    e = dict(os.environ, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy', THEDEEP_SCRIPT=scr, THEDEEP_LANG=str(lang))
    e.update(env)
    if os.path.exists(ppm): os.remove(ppm)
    if 'THEDEEP_BENCH' in env:
        del e['THEDEEP_SCRIPT']
        if os.path.exists(ROOT + '/build/BENCH.BMP'): os.remove(ROOT + '/build/BENCH.BMP')
    subprocess.run(['./thedeep_host'], cwd=ROOT + '/build', env=e, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)
    if 'THEDEEP_BENCH' in env:                     # a still scene rendered n frames: BENCH.BMP
        Image.open(ROOT + '/build/BENCH.BMP').convert('RGB').save(ppm, 'PPM')
    if not os.path.exists(ppm): print('FAIL', name, lang); return
    Image.open(ppm).save('%s/%s_%s.png' % (OUT, name, 'hu' if lang == 0 else 'en'))
    os.remove(ppm); os.remove(scr)
    for f in ('BENCH.BMP', 'BENCH.TXT'):
        if os.path.exists(ROOT + '/build/' + f): os.remove(ROOT + '/build/' + f)
    for f in ('THEDEEP.CAR', 'THEDEEP.HOF', 'THEDEEP.LOG', 'THEDEEP.KEY', 'THEDEEP.CFG') + tuple('THEDEEP%d.SAV' % i for i in range(1, 6)):
        if os.path.exists(ROOT + '/build/' + f): os.remove(ROOT + '/build/' + f)
if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    names = sys.argv[1:] or list(SHOTS)
    for n in names:
        env, script = SHOTS[n][:2]
        for lang in (0, 1): run(n, env, script, lang)
        print('ok', n)
