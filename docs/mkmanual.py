#!/usr/bin/env python3
"""The PC manual (HU/EN) from the Enterprise manual (docs/ep): PC chapters and texts (pctext.py),
PC screenshots (docs/shots, figs.py).  Writes docs/out/manual_<lang>.html + img/, then PDF with Chrome."""
import menutext
import legend, bonus, os, re, shutil, subprocess, sys
from PIL import Image
D = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, D)
from figs import F
import pctext as T
import install
KEPEK = os.environ.get('KEPEK', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'img', 'kepek'))
OUT = D + '/out'

def key(name):
    n = re.sub(r'(?<![a-z])(hu|en)(?![a-z])', '', name)
    n = re.sub(r'_\.', '.', n)
    return n

def look(n):
    for k in (n, n.replace('__', '_')):
        if k in F:
            v = F[k]
            return F[v] if isinstance(v, str) else v, True
    return None, False

def image(ref, lang):
    """-> file name in out/img"""
    if ref.startswith('k:'):
        src, dst = KEPEK + '/' + ref[2:], ref[2:]
        shutil.copy(src, OUT + '/img/' + dst)
        return dst
    crop = ref.startswith('v:')
    name = ref[2:] if crop else ref
    src = '%s/shots/%s_%s.png' % (D, name, lang)
    dst = '%s_%s%s.png' % (name, lang, '_v' if crop else '')
    im = Image.open(src).convert('RGB')
    if crop: im = im.crop((110, 66, 530, 150)).resize((840, 168), Image.LANCZOS)   # the ship in the periscope
    elif name.startswith('ds'):   # one D page section of the boat (bow tower battery engine stern hull), metres from the stern post
        m0, m1 = ((44, 61), (25, 38), (34, 48), (10, 27), (-4, 13), (-4, 61))[int(name[2])]
        im = im.crop((146 + 6 * m0, 70, 146 + 6 * m1, 160))
        im = im.resize((im.width * 2, im.height * 2), Image.LANCZOS)
    elif name.startswith('rc_id_'): im = im.crop((145, 62, 455, 142)).resize((930, 240), Image.LANCZOS)   # ship recognition: one ship side-on
    elif name.startswith('rc_'): im = im.crop((20, 40, 620, 190))                                      # ship recognition: range, angle, night
    elif name.startswith('dmg'): im = im.crop((60, 40, 580, 200)).resize((1040, 320), Image.LANCZOS)   # the boat in the outside view
    elif name.startswith('u_r'): im = im.crop((90, 220, 210, 298)).resize((240, 156), Image.LANCZOS)   # the sleeve lace
    im.save(OUT + '/img/' + dst)
    return dst

def figures(s, lang):
    word = 'ábra' if lang == 'hu' else 'Figure'
    def fig(m):
        block = m.group(0)
        srcs = re.findall(r'src="img/([^"]*)"', block)
        if not srcs: return block
        if srcs[0].startswith('ships/'): return block                       # drawings stay
        v, found = look(key(srcs[0]))
        if not v: return ''
        imgs, hu, en = v
        cap = re.search(r'<figcaption>(.*?)</figcaption>', block, re.S)
        lab = ''
        if cap:
            t = re.sub('<[^>]+>', '', cap.group(1))
            mm = re.match(r'\s*(\d+(?:/?[a-z])?\. ábra)' if lang == 'hu' else r'\s*(Figure \d+(?:/?[a-z])?)', t)
            if mm: lab = mm.group(1) + ' – '
        files = [image(r, lang) for r in imgs]
        cls = 'ig' if imgs[0].startswith('v:') else 'half' if len(files) == 2 else 'gal3' if len(files) > 2 else ''
        html = ''.join('<img src="img/%s">' % f for f in files)
        return '<figure%s>%s<figcaption>%s%s</figcaption></figure>' % (' class="%s"' % cls if cls else '', html, lab, hu if lang == 'hu' else en)
    s = re.sub(r'<figure.*?</figure>', fig, s, flags=re.S)
    s = re.sub(r'<div class="gal">.*?</div>\s*</div>', '', s, flags=re.S)     # the EP per-mission uniform gallery
    return s

def section(s, num, new):
    i = re.search(r'<h2[^>]*>%d\. ' % num, s).start()
    m = re.compile(r'<h2|</body>').search(s, i + 10)
    return s[:i] + new + s[m.start():]

def sub(s, old, new, regex=False):
    n = len(re.findall(old, s, re.S)) if regex else s.count(old)
    if n == 0: print('  NOT FOUND:', old[:70])
    return re.sub(old, new, s, flags=re.S) if regex else s.replace(old, new)

def build(lang):
    s = open('%s/ep/manual_%s.html' % (D, lang)).read()
    hu = lang == 'hu'
    shutil.copytree(D + '/ep/img/ships', OUT + '/img/ships', dirs_exist_ok=True)
    s = section(s, 2, T.CH2[lang])
    s = section(s, 19, T.CH19[lang])
    s = section(s, 21, T.CH21[lang])
    i = s.index('<h3>Joystick</h3>'); j = s.index('<h', i + 5)
    j2 = s.index('<h2', i)
    s = s[:i] + T.JOY[lang] + s[min(j, j2):]
    os.makedirs(OUT + '/img/uni', exist_ok=True)
    for r in range(6):                       # the small rank pictures of the rank table: the PC sleeve lace
        Image.open('%s/shots/u_r%d_%s.png' % (D, r, lang)).convert('RGB').crop((90, 220, 210, 298)).save(OUT + '/img/uni/rank%d.png' % r)
    s = figures(s, lang)
    # the cover: the PC opening picture
    shutil.copy('%s/shots/splash_%s.png' % (D, lang), OUT + '/img/cover_%s.png' % lang)
    s = re.sub(r'<div class="cover">.*?</div>', '<div class="cover"><img src="img/cover_%s.png" style="width:170mm;border:0">'
               '<h1>THE DEEP</h1><div class="sub">%s</div><div class="small">PC 486 · VGA 640×480 · Sound Blaster<br>MS-DOS 6 / DR-DOS 5</div></div>'
               % (lang, 'Használati útmutató' if hu else 'Manual'), s, count=1, flags=re.S)
    s = sub(s, '<title>THE DEEP', '<title>THE DEEP PC')
    s = menutext.apply(s, hu, sub)
    s = install.apply(s, hu, sub)
    for n in range(1, 7): image('k:telepito_%s_%d.png' % (lang, n), lang)
    image('torpmap', lang)
    image('etorpmap', lang)
    image('legend', lang)
    for k in ('lhnight', 'lhbino', 'lhgozo', 'lhmap', 'lhmap1', 'dmg1', 'dmg2', 'dmg3', 'dmg4'): image(k, lang)
    for z in range(6):
        for l in (70, 40, 15): image('ds%d_%d' % (z, l), lang)
    image('menucar', lang)
    image('cconfirm', lang)
    image('progress', lang)
    for k in ('harbx1', 'harbl', 'harbr', 'seadawn', 'seadusk', 'extship', 'extdd', 'rain', 'rainn', 'rcnord', 'rcnh1', 'rcnh2', 'rcnmsg', 'rcnfail', 'radlog2'): image(k, lang)
    image('menu', lang)
    for k in ('bnorders', 'bnradio', 'bnhpage', 'bndone', 'bndebr', 'bnuni'): image(k, lang)
    for k in ['set2', 'history'] + ['cine%d' % i for i in range(8)]: image(k, lang)
    import recog
    for k in recog.images(): image(k, lang)
    for k in ('replay1', 'replay2', 'mcode', 'mcbad', 'mcorders', 'jolly', 'cgone', 'bsea', 'bsea2', 'wxa', 'wxb', 'tqhit', 'tqpage', 'tqfail', 'tdticks', 'tdgate', 'tdpage', 'bottom', 'ctday', 'ctdead', 'ctnight', 'ctdepot', 'ctmap', 'ctdeb', 'uniform'): image(k, lang)
    import news3
    for k in news3.images(): image(k, lang)
    import specops
    for k in specops.images(): image(k, lang)
    bonus.make(D, OUT, lang)
    legend.make(D, OUT, lang)
    if hu:
        s = sub(s, 'valós idejű tengeralattjáró-szimulátor Enterprise-ra.', 'valós idejű tengeralattjáró-szimulátor 486-os PC-re (MS-DOS), az Enterprise 128-as eredeti teljes átirata.')
        s = sub(s, r'<p class="note"><b>Gyors kezdés:</b>.*?</p>', '<p class="note"><b>Gyors kezdés:</b> a főmenü ÚJ JÁTÉK → KIKÉPZÉS pontjában tíz lecke vezet végig a hajó kezelésén, a merüléstől a torpedótámadásig. Játék közben a <kbd>H</kbd> mindig megmondja a következő lépést, a <kbd>K</kbd> a billentyűket.</p>', True)
        s = sub(s, '<kbd>ESC</kbd> vagy <kbd>STOP</kbd>', '<kbd>ESC</kbd>')
        s = sub(s, 'az <kbd>ESC</kbd> vagy a <kbd>STOP</kbd> megállítja', 'az <kbd>ESC</kbd> megállítja')
        s = sub(s, '= vissza az IS-BASIC-be.', '= vissza a DOS-ba.')
        s = sub(s, 'Mentés közben a játék egy pillanatra visszaadja a gépet az EXOS-nak, ezért a kép egy rövid időre megállhat.', '')
        s = sub(s, 'Kormány: koppintás = 1 fok balra / jobbra, nyomva tartva teljes kormány', 'Kormány: nyomva tartva a lapát fokozatosan kitér (rövid koppintás = kis kitérés), elengedve visszaáll középre; a hajó egyenletesen, finoman fordul')
        s = sub(s, r'<b>A gép teljesítményének határa:</b>.*?\(kb\. 67-szeres\)\.', '', True)
        s = sub(s, 'az <kbd>ERASE</kbd> vagy a <kbd>DEL</kbd>', 'a <kbd>BACKSPACE</kbd> vagy a <kbd>DEL</kbd>')
        s = sub(s, '<b>Piros keret (riadó):</b> a képernyő kerete kb. 3 másodpercig pirosan villog, közben szól a vészcsengő, és', '<b>Riadó:</b> kb. 3 másodpercig szól a vészcsengő, és')
        s = sub(s, 'oda, ahonnan a játékot betöltötted (SD-kártyán ugyanabba a könyvtárba)', 'a játék könyvtárába')
    else:
        s = sub(s, 'real-time submarine simulator for the Enterprise.', 'real-time submarine simulator for the 486 PC (MS-DOS), a complete port of the Enterprise 128 original.')
        s = sub(s, r'<p class="note"><b>Quick start:</b>.*?</p>', '<p class="note"><b>Quick start:</b> NEW GAME → TRAINING in the main menu has ten lessons that take you through handling the boat, from diving to a torpedo attack. In the game <kbd>H</kbd> always tells you the next step, <kbd>K</kbd> shows the keys.</p>', True)
        s = sub(s, '<kbd>ESC</kbd> or <kbd>STOP</kbd>', '<kbd>ESC</kbd>')
        s = sub(s, '= back to IS-BASIC.', '= back to DOS.')
        s = sub(s, 'While saving, the game briefly hands the machine back to EXOS, so the picture may stop for a moment.', '')
        s = sub(s, 'Rudder: tap = 1 degree left / right, held = full rudder', 'Rudder: held, the blade swings out gradually (a short tap = a small angle); released, it returns amidships; the boat turns smoothly')
        s = sub(s, r"<b>The machine's limit:</b>.*?\(about 67 times\)\.", '', True)
        s = sub(s, '<kbd>ERASE</kbd> or <kbd>DEL</kbd>', '<kbd>BACKSPACE</kbd> or <kbd>DEL</kbd>')
        s = sub(s, '<b>Red border (alarm):</b> the screen border flashes red for about 3 seconds, the alarm bell rings, and', '<b>Alarm:</b> the alarm bell rings for about 3 seconds and')
        s = sub(s, 'where you loaded the game from (on the SD card: the same directory)', 'in the game directory')
    s = s.replace('</style>', 'figure.gal3 img { width: 15%; margin: 0.3%; } figure.gal3 img:last-child { width: 60%; } figure.ig img { width: 80%; } figure > img:only-of-type { width: 78%; }\n</style>', 1)
    left = sorted(set(re.findall(r'(?:EXOS|IS-BASIC|Enterprise-on|SD.kárty|SD card)', s)))
    if left: print('  EP words left:', left)
    open('%s/manual_%s.html' % (OUT, lang), 'w').write(s)

def pdf(lang, name):
    subprocess.run([os.environ.get('BROWSER', 'google-chrome'), '--headless', '--no-sandbox', '--disable-gpu', '--no-pdf-header-footer',
                    '--print-to-pdf=' + name, 'file://%s/manual_%s.html' % (OUT, lang)],
                   stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, timeout=300)

if __name__ == '__main__':
    os.makedirs(OUT + '/img', exist_ok=True)
    for lang in ('hu', 'en'):
        print(lang); build(lang)
        pdf(lang, '%s/THEDEEP_PC_kezikonyv.pdf' % OUT if lang == 'hu' else '%s/THEDEEP_PC_manual.pdf' % OUT)
