"""Chapter 22: chart marks.  Symbol pictures are cut from the 'legend' shot
(THEDEEP_LEGEND: every mark drawn by the game's own chart code in a 4 x 5 grid
of 110 x 88 cells) and the 'panelmap' shot (the small chart table)."""
from PIL import Image

CX0, CY0, W, H = 8, 20, 110, 88

# cell, crop width (cells), HU name, HU text, EN name, EN text, aid (1 = only with CHART CONTACTS)
TAB = [
    (0, 1, 'Saját hajó', 'Fehér hajójel, előtte fekete vonal: a haladási irány. A térkép követi, ha nem tologatod.',
     'Own boat', 'White ship symbol with a black line ahead: the course. The chart follows it unless you move the chart.', 0),
    (1, 1, 'Ellenséges hajó', 'Piros hajójel fekete kontúrral, orra a haladási irányba mutat. Teherhajó, tanker, csapatszállító, hadihajó.',
     'Enemy ship', 'Red ship symbol with a black outline, its bow pointing along its course. Freighter, tanker, troopship or warship.', 0),
    (2, 1, 'Kísérőhajó', 'Hosszabb, keskenyebb piros jel: romboló, torpedónaszád, korvett. Vízibombát dob.',
     'Escort', 'Longer, slimmer red symbol: destroyer, torpedo boat or corvette. It drops depth charges.', 0),
    (3, 1, 'Célpont', 'Fehér keret a hajó körül: a küldetés célpontja.',
     'Target', 'White frame around the ship: the target of the mission.', 0),
    (4, 1, 'Vadászik ránk', 'Piros gyűrű a hajó körül: ez a hajó észrevett és üldöz minket (általában kísérő).',
     'Hunting us', 'Red ring around the ship: it has detected us and is hunting us (usually an escort).', 1),
    (5, 1, 'Süllyedő hajó', 'Szürke hajójel: eltalált, süllyedő hajó (a vízen alig látszik).',
     'Sinking ship', 'Grey ship symbol: a hit, sinking ship (faint on the water).', 0),
    (6, 1, 'Kórházhajó', 'Fehér négyzet piros kereszttel. Nem szabad megtámadni!',
     'Hospital ship', 'White square with a red cross. Do not attack it!', 0),
    (7, 1, 'Szövetséges', 'Homokszínű gyűrűben sötétzöld hajójel: brit tengeralattjáró vagy a K kötelék. Mindig látszik.',
     'Ally', 'Dark green ship symbol in a sand ring: a British submarine or Force K. Always shown.', 0),
    (8, 1, 'Repülőgép', 'Piros repülőgép-kereszt a repülési irányban, ha már észrevetted.',
     'Aircraft', 'Red aircraft cross along its flight path, once you have spotted it.', 1),
    (9, 1, 'Saját torpedó', 'Sárga teli kör fekete szegéllyel, mögötte fehér nyomsáv a futás irányával szemben. Kör, hogy ne lehessen hajónak nézni. Homokszínű, ha a hidrofonos elkóborolt torpedót jelentett.',
     'Own torpedo', 'Yellow filled disc with a dark rim, a white wake behind it. A disc, so it cannot be taken for a ship. Sand-coloured once the hydrophone operator has reported it running wild.', 1),
    (10, 1, 'Ellenséges torpedó', 'Piros teli kör fehér nyomsávval: ránk lőtt torpedó (olasz tengeralattjáró). Fordulj el tőle vagy merülj mélyre!',
     'Enemy torpedo', 'Red filled disc with a white wake: a torpedo fired at us (Italian submarine). Turn away or dive deep!', 1),
    (11, 1, 'Járőrpont', 'Fehér gyűrű: a parancsban kijelölt járőrpont (karrierben). 2 km-en belül eltűnik.',
     'Patrol point', 'White ring: the patrol point from your orders (career). It disappears within 2 km.', 0),
    (12, 1, 'Találkozási pont', 'Gyűrű ponttal: különleges küldetés (mentés, partraszállás) helyszíne.',
     'Meeting point', 'Ring with a dot: the place of a special mission (rescue, landing).', 0),
    (13, 2, 'Kikötő (Valletta)', 'Fekete-fehér móló sárga fénnyel. TÉRKÉPJELÖLÉSEK mellett mellette a távolsága és iránya.',
     'Harbour (Valletta)', 'Black and white mole with a yellow light. With CHART CONTACTS on, its distance and bearing beside it.', 0),
    (14, 2, 'Aknazár', 'Pirossal sraffozott terület szaggatott kerettel, horgonyzott aknák jelével, a nevével és az aknák mélységével (pl. 0-20 M: ennél mélyebben biztonságos).',
     'Minefield', 'Red-hatched area in a dashed border, with moored mine symbols, its name and the depth of the mines (e.g. 0-20 M: safe below that).', 0),
    (17, 1, 'Világítótorony', 'Fehér kereszt piros középpel: valódi világítótorony helye. Mindig látszik, nappal is, nagyítástól függetlenül (a valódi tengerészeti térképeken is rajta vannak).',
     'Lighthouse', 'White cross with a red centre: the place of a real lighthouse. Always shown, by day too, at every zoom (real sea charts show them too).', 0),
    (18, 1, 'Nézési irány', 'Piros pontsor a saját hajótól: merre nézel a hídon, a periszkópban vagy a távcsőben. A fekete vonal a haladási irány.',
     'View direction', 'Red dotted line from your own boat: where you look on the bridge, in the periscope or the binoculars. The black line is the course.', 1),
    (16, 1, 'Kijelölés', 'Fehér sarkok: a kiválasztott hajó (I = következő ellenség, U = következő szövetséges, O = saját hajó).',
     'Selection', 'White corners: the selected ship (I = next enemy, U = next ally, O = own boat).', 0),
]

PANEL = [
    ('Saját hajó', 'fekete pont, rövid vonal a haladási irányba', 'Own boat', 'black dot, a short line along the course', 0),
    ('Ellenséges hajó', 'piros négyzet (kísérőnél nagyobb)', 'Enemy ship', 'red square (bigger for an escort)', 0),
    ('Célpont', 'fekete keret a négyzet körül', 'Target', 'black frame around the square', 0),
    ('Szövetséges', 'sötétzöld négyzet', 'Ally', 'dark green square', 0),
    ('Süllyedő hajó', 'kis szürke pont', 'Sinking ship', 'small grey dot', 0),
    ('Kórházhajó', 'piros kereszt', 'Hospital ship', 'red cross', 0),
    ('Kikötő', 'kis fekete négyzet', 'Harbour', 'small black square', 0),
    ('Repülőgép', 'rövid vízszintes piros vonás, ha már észrevetted', 'Aircraft', 'short horizontal red bar, once spotted', 1),
    ('Saját torpedó', 'kis sárga teli kör sötét szegéllyel (homokszínű: elkóborolt)', 'Own torpedo', 'small yellow disc with a dark rim (sand: running wild)', 1),
    ('Ellenséges torpedó', 'kis piros teli kör sötét szegéllyel', 'Enemy torpedo', 'small red disc with a dark rim', 1),
    ('Észak', 'piros nyíl a bal felső sarokban', 'North', 'red arrow in the top left corner', 0),
    ('Lépték', 'a térkép szélessége km-ben alul; az M billentyű vált: 2 km, 11 km, az egész terület (szárazfölddel)', 'Scale', 'the width of the chart in km at the bottom; the M key switches: 2 km, 11 km, the whole area (with land)', 0),
]


LH = [('Giordan', 'Gozo', '1853', '1 / 8', 'M'), ('St Elmo hullámtörő', 'Grand Harbour', '1908', '1 / 2', 'M'), ('Ricasoli hullámtörő', 'Grand Harbour', '1908', '1 / 2', 'M'), ('Delimara', 'Málta, délkelet', '1855', '1 / 15', 'M'), ('Capo Grecale', 'Lampedusa', '1855', '1 / 5', 'T'), ('Lampione', 'Lampione szigete', '1935', '2 / 10', 'T'), ('Punta Beppe Tuccio', 'Linosa', '1890', '4 / 20', 'T'), ('Capo Rossello', 'Szicília', '1859', '2 / 10', 'T'), ('San Giacomo', 'Szicília, Licata', '1895', '1 / 5', 'T'), ('Scoglitti', 'Szicília', '1900-as évek', '3 / 10', 'T'), ('Capo Scaramia', 'Szicília, Punta Secca', '1859', '2 / 8', 'T')]


def make(D, OUT, lang):
    im = Image.open('%s/shots/legend_%s.png' % (D, lang)).convert('RGB')
    for c, span, *_ in TAB:
        x, y = CX0 + (c & 3) * W, CY0 + (c >> 2) * H
        cx, cy = x + W // 2, y + H // 2
        if c == 14: sym = im.crop((x + 2, y + 2, x + 2 * W - 2, y + H - 2))       # the minefield, 2 cells
        elif c == 13: sym = im.crop((cx - 55, cy - 16, cx + 54, cy + 16))       # harbour + its label
        else: sym = im.crop((cx - 34, cy - 22, cx + 34, cy + 22))
        sym.resize((sym.width * 2, sym.height * 2), Image.NEAREST).save('%s/img/leg%02d_%s.png' % (OUT, c, lang))
    pm = Image.open('%s/shots/panelmap_%s.png' % (D, lang)).convert('RGB').crop((444, 244, 640, 478))
    pm.resize((pm.width * 2, pm.height * 2), Image.NEAREST).save('%s/img/legpanel_%s.png' % (OUT, lang))


def lights(hu):
    L = 'hu' if hu else 'en'
    en_place = {'Málta, délkelet': 'Malta, south-east', 'Lampione szigete': 'Lampione islet', 'Szicília': 'Sicily', 'Szicília, Licata': 'Sicily, Licata', 'Szicília, Punta Secca': 'Sicily, Punta Secca'}
    rows = ''.join('<tr><td><b>%s</b></td><td>%s</td><td>%s</td><td style="text-align:center">%s</td><td>%s</td></tr>\n' % (
        n if hu or 'hullámtörő' not in n else n.replace('hullámtörő', 'breakwater'), p if hu else en_place.get(p, p),
        b if hu else b.replace('1900-as évek', 'early 1900s'), f, ('Málta' if hu else 'Malta') if sd == 'M' else ('tengely' if hu else 'Axis')) for n, p, b, f, sd in LH)
    if hu:
        return '''<h3>Világítótornyok</h3>
<p>A partokon a valóságban is létező világítótornyok állnak. Éjjel villognak, és 22 km-ről látszanak (ködben csak addig, ameddig a part).
A háború alatt elsötétítés volt: a <b>máltai</b> tornyok csak akkor égnek, amikor a hajó Málta közelében, hazafelé jár (12,75 km-től nyugatra és 47,75 km-től délre), a <b>tengelyhatalmak</b> tornyai pedig akkor, amikor a konvojuk úton van.
Minden torony a maga jellegével villog: <i>n</i> villanás (1 mp fény, 1 mp sötét), aztán sötét a periódus végéig, így a villogásból is meg lehet ismerni, melyik torony az, és merre jársz. A fény mindig a parton áll, a part sziluettje tiszta éjjel 16 km-ig kirajzolódik alatta. A TAB térképen minden torony helye fehér kereszt piros középpel.</p>
<table><tr><th>Torony</th><th>Hely</th><th>Épült</th><th>Villanás / mp</th><th>Kié</th></tr>
''' + rows + '''</table>
<figure class="half"><img src="img/lhnight_hu.png"> <img src="img/lhbino_hu.png"><figcaption>Balra: éjjel a hídról a Grand Harbour felé, a két hullámtörő fénye. Jobbra: ugyanez távcsővel.</figcaption></figure>
<figure class="half"><img src="img/lhgozo_hu.png"> <img src="img/lhmap_hu.png"><figcaption>Balra: a gozói Giordan fénye a domb tetején, távcsővel. Jobbra: a TAB térkép (X2) a tornyok jelével; a saját hajó előtt a piros pontsor a nézési irány (itt 40 fokkal balra az orrtól), a fekete vonal a haladási irány.</figcaption></figure>
<figure><img src="img/lhmap1_hu.png" style="width:60%"><figcaption>A teljes térkép (X1) a tizenegy világítótorony jelével: Gozo és Málta, Lampedusa, Lampione, Linosa és a szicíliai part.</figcaption></figure>
'''
    return '''<h3>Lighthouses</h3>
<p>The coasts have the lighthouses that really stood there. At night they flash and can be seen from 22 km (in fog only as far as the coast).
In wartime the lights were blacked out: the <b>Maltese</b> lights only burn when the boat is near Malta coming home (west of 12.75 km, south of 47.75 km), the <b>Axis</b> lights while their convoy is at sea.
Every light flashes with its own character: <i>n</i> flashes (1 s light, 1 s dark), then dark until the end of the period, so the flashing also tells you which light it is and where you are. A light always stands on the shore; on a clear night the outline of the coast shows beneath it from 16 km. On the TAB chart every lighthouse is a white cross with a red centre.</p>
<table><tr><th>Light</th><th>Place</th><th>Built</th><th>Flashes / s</th><th>Side</th></tr>
''' + rows + '''</table>
<figure class="half"><img src="img/lhnight_en.png"> <img src="img/lhbino_en.png"><figcaption>Left: at night from the bridge towards Grand Harbour, the two breakwater lights. Right: the same through the binoculars.</figcaption></figure>
<figure class="half"><img src="img/lhgozo_en.png"> <img src="img/lhmap_en.png"><figcaption>Left: Giordan light on Gozo on its hilltop, binoculars. Right: the TAB chart (X2) with the lighthouse marks; the red dots ahead of your own boat are the view direction (here 40 degrees to port of the bow), the black line is the course.</figcaption></figure>
<figure><img src="img/lhmap1_en.png" style="width:60%"><figcaption>The whole chart (X1) with the marks of the eleven lighthouses: Gozo and Malta, Lampedusa, Lampione, Linosa and the Sicilian coast.</figcaption></figure>
'''


def chapter(hu):
    L = 'hu' if hu else 'en'
    yes, no = ('igen', '–') if hu else ('yes', '–')
    rows = ''.join('<tr><td style="text-align:center"><img src="img/leg%02d_%s.png" style="height:%s"></td><td><b>%s</b><br>%s</td><td style="text-align:center">%s</td></tr>\n'
                   % (c, L, '24mm' if c == 14 else '11mm' if c == 13 else '13mm', (hn if hu else en), (ht if hu else et), yes if aid else no)
                   for c, span, hn, ht, en, et, aid in TAB)
    prow = ''.join('<tr><td><b>%s</b></td><td>%s</td><td style="text-align:center">%s</td></tr>\n'
                   % ((a if hu else c), (b if hu else d), yes if aid else no) for a, b, c, d, aid in PANEL)
    if hu:
        return '''<h2 class="brk">22. Térképjelölések</h2>
<p>Ez a fejezet egy helyen mutatja be a <b>TAB térkép</b> és a kabin <b>kis térképasztalának</b> minden jelét. A jelek képét a játék saját térképrajzoló kódja készítette, ugyanígy látod őket játék közben (a képek kétszeres nagyításúak). A <b>TÉRKÉPJELÖLÉSEK</b> oszlopban „igen” áll azoknál a jeleknél, amelyek csak a BEÁLLÍTÁSOK 3. oldalán bekapcsolt TÉRKÉPJELÖLÉSEK segítséggel látszanak.</p>
<h3>Mi kerül a térképre?</h3>
<ul>
<li>A <b>szövetségesek</b> mindig látszanak.</li>
<li>Kikapcsolt TÉRKÉPJELÖLÉSEK mellett csak azok az ellenséges hajók, amelyeket már <b>láttál</b> (periszkópban, hídról, távcsővel).</li>
<li>Bekapcsolva minden hajó, amely 9 km-en belül van (a hidrofon és a lokátor ennyit „hall”), és a lokátor távolabbi célpontjai a mérés után 3 percig.</li>
<li>Az elveszített (lemerült, nem látott) olasz tengeralattjáró nem látszik.</li>
</ul>
<h3>A TAB térkép jelei</h3>
<table><tr><th style="width:30%">Jel</th><th>Jelentés</th><th style="width:16%">TÉRKÉPJELÖLÉSEK</th></tr>
''' + rows + '''</table>
''' + lights(True) + '''<h3>A térkép háttere</h3>
<table><tr><th style="width:30%">Elem</th><th>Jelentés</th></tr>
<tr><td>Kék árnyalatok</td><td>Tenger: minél sötétebb, annál mélyebb. A vékony vonalak a mélységi szintvonalak (20, 50, 100, 150 m).</td></tr>
<tr><td>Homok- és barna színek</td><td>Szárazföld, magasság szerint árnyalva, északnyugatról megvilágítva. Sötét vonal: a partvonal. Itt zátonyra futhatsz.</td></tr>
<tr><td>Rácsvonalak, számok a szélén</td><td>Egy négyzet X1-nél 8 km, X2-nél 4, X4-nél 2, X8-nál 1 km. A számok a km-koordináták.</td></tr>
<tr><td>Iránytű (jobbra fent)</td><td>Piros mutató: a hajó iránya. Sötét mutató: a nézet (periszkóp) iránya.</td></tr>
<tr><td>Léptékvonal (jobbra lent)</td><td>Egy rácsnégyzet hossza km-ben.</td></tr>
</table>
<figure><img src="img/legend_hu.png" style="width:70%"><figcaption>Az összes TAB térképjel egy képen (a jelmagyarázat-tesztkép, X8 nagyítás).</figcaption></figure>
<h3>A kis térképasztal jelei</h3>
<p>A kabin jobb alsó sarkában lévő kis térkép egyszerűbb jeleket használ. Csak a már látott hajókat mutatja.</p>
<table><tr><th style="width:30%">Jel</th><th>Kinézet</th><th style="width:16%">TÉRKÉPJELÖLÉSEK</th></tr>
''' + prow + '''</table>
<figure><img src="img/legpanel_hu.png" style="width:45%"><figcaption>A kis térképasztal: középen a saját hajó, előtte a saját torpedó sárga köre, fent a célpont teherhajó kerettel, balra a ránk lőtt ellenséges torpedó piros köre.</figcaption></figure>
'''
    return '''<h2 class="brk">22. Chart marks</h2>
<p>This chapter shows every mark of the <b>TAB chart</b> and of the <b>small chart table</b> in the cabin in one place. The pictures were drawn by the game's own chart code, exactly as you see them in play (shown at double size). The <b>CHART CONTACTS</b> column says "yes" for the marks that are only shown with the CHART CONTACTS aid switched on (SETTINGS, page 3).</p>
<h3>What is shown on the chart?</h3>
<ul>
<li><b>Allies</b> are always shown.</li>
<li>With CHART CONTACTS off, only the enemy ships you have already <b>seen</b> (periscope, bridge, binoculars).</li>
<li>With it on, every ship within 9 km (what the hydrophone and the radar can pick up), and radar contacts further away for 3 minutes after the fix.</li>
<li>A lost Italian submarine (dived, not seen) is not shown.</li>
</ul>
<h3>Marks on the TAB chart</h3>
<table><tr><th style="width:30%">Mark</th><th>Meaning</th><th style="width:16%">CHART CONTACTS</th></tr>
''' + rows + '''</table>
''' + lights(False) + '''<h3>The chart background</h3>
<table><tr><th style="width:30%">Element</th><th>Meaning</th></tr>
<tr><td>Shades of blue</td><td>Sea: the darker, the deeper. Thin lines are the depth contours (20, 50, 100, 150 m).</td></tr>
<tr><td>Sand and brown</td><td>Land, shaded by height, lit from the north-west. Dark line: the coastline. You can run aground here.</td></tr>
<tr><td>Grid, numbers on the edge</td><td>One square is 8 km at X1, 4 at X2, 2 at X4, 1 km at X8. The numbers are km coordinates.</td></tr>
<tr><td>Compass rose (top right)</td><td>Red needle: the boat's heading. Dark needle: the view (periscope) direction.</td></tr>
<tr><td>Scale bar (bottom right)</td><td>The length of one grid square in km.</td></tr>
</table>
<figure><img src="img/legend_en.png" style="width:70%"><figcaption>All TAB chart marks in one picture (the legend test picture, X8 zoom).</figcaption></figure>
<h3>Marks on the small chart table</h3>
<p>The small chart in the bottom right corner of the cabin uses simpler marks. It shows only ships you have already seen.</p>
<table><tr><th style="width:30%">Mark</th><th>Looks like</th><th style="width:16%">CHART CONTACTS</th></tr>
''' + prow + '''</table>
<figure><img src="img/legpanel_en.png" style="width:45%"><figcaption>The small chart table: own boat in the middle, the yellow disc of our own torpedo ahead of it, the target freighter in its frame at the top, and on the left the red disc of an enemy torpedo fired at us.</figcaption></figure>
'''
