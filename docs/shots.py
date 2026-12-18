#!/usr/bin/env python3
"""Screenshots for the manual, rendered with the host build (build/thedeep_host).
docs/shots.py [name ...]  -> docs/shots/<name>_<lang>.png  (HU = 0, EN = 1)"""
import os, subprocess, sys
from PIL import Image
ROOT = os.path.dirname(os.path.abspath(__file__)) + '/..'
OUT = ROOT + '/docs/shots'
SC = '10 0 0 32000 40000 0 10 8'          # scene: hour zoom sea x y head depth ships
def scene(s=SC, **kw):
    d = {'THEDEEP_SCENE': s, 'THEDEEP_SCENEPLAY': '1'}
    d.update(kw); return d
SHOTS = {
  # name: (env, script)  'shot' marks the picture
  'splash':   ({}, 'wait 60;shot'),
  'menu':     ({}, 'wait 40;press SPACE;wait 40;shot'),
}
def run(name, env, script, lang):
    scr = '/tmp/doc_%s.scr' % name
    ppm = '/tmp/doc_%s.ppm' % name
    lines = [(('shot ' + ppm) if l.strip() == 'shot' else l.strip()) for l in script.split(';')]
    open(scr, 'w').write('\n'.join(lines + ['quit']) + '\n')
    e = dict(os.environ, SDL_AUDIODRIVER='dummy', SDL_VIDEODRIVER='dummy', THEDEEP_SCRIPT=scr, THEDEEP_LANG=str(lang))
    e.update(env)
    if os.path.exists(ppm): os.remove(ppm)
    subprocess.run(['./thedeep_host'], cwd=ROOT + '/build', env=e, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)
    if not os.path.exists(ppm): print('FAIL', name, lang); return
    Image.open(ppm).save('%s/%s_%s.png' % (OUT, name, 'hu' if lang == 0 else 'en'))
    os.remove(ppm); os.remove(scr)
if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    names = sys.argv[1:] or list(SHOTS)
    for n in names:
        env, script = SHOTS[n][:2]
        for lang in (0, 1): run(n, env, script, lang)
        print('ok', n)
