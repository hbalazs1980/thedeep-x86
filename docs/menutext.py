# PC main menu (6 items), the paged SETTINGS menu and the SAVED GAMES / CAREER submenu (BUILD 42)
import re

HU_MAIN = '''<table><tr><th style="width:32%%">Főmenü</th><th>Funkció</th></tr>
<tr><td>KARRIER FOLYTATÁSA</td><td>Csak akkor látszik (legfelül, kijelölve), ha van folytatható karrier: azonnal a következő karrierküldetés eligazításával indul.</td></tr>
<tr><td>ÚJ JÁTÉK</td><td>A játékmód választása (4. fejezet). Itt a KARRIER (35 KÜLDETÉS) mindig <b>új</b> karriert kezd; ha már van karrier, előbb rákérdez („MENTÉS NÉLKÜL A MOSTANI KARRIER ELVÉSZ!”: ÚJ KARRIER INDÍTÁSA / VISSZA). Ha a mostanit meg akarod tartani, előbb mentsd el a JÁTÉKÁLLÁS / KARRIER menüben.</td></tr>
<tr><td>JÁTÉKÁLLÁS / KARRIER</td><td>Almenü: <b>JÁTÉKÁLLÁS BETÖLTÉSE</b> és <b>JÁTÉKÁLLÁS MENTÉSE</b> az öt mentési hely egyikéről, illetve egyikére. A menüben mentett játékállás a karriert menti (lásd lent, Mentés és betöltés).</td></tr>
<tr><td>NAPLÓ ÉS DICSŐSÉGLISTA</td><td>A karrier hadinaplója és az öt legjobb karrier (4. fejezet).</td></tr>
<tr><td>ZUBBONYOM</td><td>A mentett karrier egyenruhája bármikor, a rangjelzéssel és a kitüntetésekkel, induló zenével. Karrier nélkül a „CSAK KARRIER ESETÉN ELÉRHETŐ” üzenet jelenik meg. SPACE vagy ESC: vissza.</td></tr>
<tr><td>BEÁLLÍTÁSOK</td><td>Három oldalas almenü: nehézség, nyelv, irányítás, billentyűk átdefiniálása, zene, játékzene, égbolt, szonárcsippanás, célzási segéd, térképjelölések (lásd lent).</td></tr>
<tr><td>KILÉPÉS A JÁTÉKBÓL</td><td>Vissza a DOS-ba.</td></tr>
</table>
<h3>Beállítások: kényelmi segítségek és valósághű játék</h3>
<p>A főmenü <b>BEÁLLÍTÁSOK</b> pontja egy <b>három oldalas</b> almenüt nyit; a fejléc mutatja, hányadik oldalon vagy („BEÁLLÍTÁSOK 1/3”). A <kbd>↑</kbd> <kbd>↓</kbd> választ, a <kbd>SPACE</kbd>/<kbd>ENTER</kbd> átkapcsolja a kijelölt pontot (BE ↔ KI, illetve a következő értékre), a <b>KÖVETKEZŐ OLDAL</b> és az <b>ELŐZŐ OLDAL</b> lapoz, a <b>VISSZA</b> vagy az <kbd>ESC</kbd> bármelyik oldalról visszavisz a főmenübe. A beállítás azonnal érvényes, egy elkezdett küldetésre is, és a játék megjegyzi (THEDEEP.CFG).</p>
<table><tr><th style="width:32%%">Pont</th><th>Mit kapcsol</th></tr>
<tr><td colspan="2"><b>1. oldal: játékmenet</b></td></tr>
<tr><td>NEHÉZSÉG</td><td>Könnyű / normál / nehéz (lásd lent).</td></tr>
<tr><td>NYELV</td><td>Magyar / angol. Minden szöveg, a küldetések és az eligazítások is átváltanak.</td></tr>
<tr><td>IRÁNYÍTÁS</td><td>Csak billentyűzet / billentyűzet + joystick (game port).</td></tr>
<tr><td>BILLENTYŰK ÁTDEFINIÁLÁSA</td><td>Bármelyik játékbeli funkció tetszőleges billentyűre tehető (lásd lent).</td></tr>
<tr><td colspan="2"><b>2. oldal: hang és kép</b></td></tr>
'''
EN_MAIN = '''<table><tr><th style="width:32%%">Main menu</th><th>Function</th></tr>
<tr><td>CONTINUE CAREER</td><td>Only shown (at the top, selected) when there is a career to continue: it goes straight to the briefing of the next career mission.</td></tr>
<tr><td>NEW GAME</td><td>Choose a game mode (chapter 4). CAREER (35 MISSIONS) here always starts a <b>new</b> career; if there is one already, it asks first ("THE CURRENT CAREER IS LOST IF NOT SAVED!": START A NEW CAREER / BACK). To keep the current one, save it first in the SAVED GAMES / CAREER menu.</td></tr>
<tr><td>SAVED GAMES / CAREER</td><td>Submenu: <b>LOAD SAVED GAME</b> and <b>SAVE GAME</b>, from or to one of the five save slots. A game saved in the menu saves the career (see below, Saving and loading).</td></tr>
<tr><td>LOG AND HALL OF FAME</td><td>The patrol log of your career and the five best careers (chapter 4).</td></tr>
<tr><td>MY UNIFORM</td><td>The uniform of the saved career at any time, with the rank lace and the decorations, to a march. Without a career it shows ONLY AVAILABLE IN A CAREER. SPACE or ESC: back.</td></tr>
<tr><td>SETTINGS</td><td>A three-page submenu: difficulty, language, controls, redefine keys, music, game music, sky, sonar ping, aiming aid, chart contacts (see below).</td></tr>
<tr><td>EXIT GAME</td><td>Back to DOS.</td></tr>
</table>
<h3>Settings: convenience aids and realistic play</h3>
<p>The <b>SETTINGS</b> item of the main menu opens a <b>three-page</b> submenu; the heading shows the page ("SETTINGS 1/3"). <kbd>↑</kbd> <kbd>↓</kbd> select, <kbd>SPACE</kbd>/<kbd>ENTER</kbd> toggles the selected item (ON ↔ OFF, or the next value), <b>NEXT PAGE</b> and <b>PREVIOUS PAGE</b> turn the pages, <b>BACK</b> or <kbd>ESC</kbd> returns to the main menu from any page. A change takes effect at once, also in a mission already started, and the game remembers it (THEDEEP.CFG).</p>
<table><tr><th style="width:32%%">Item</th><th>What it switches</th></tr>
<tr><td colspan="2"><b>Page 1: gameplay</b></td></tr>
<tr><td>DIFFICULTY</td><td>Easy / normal / hard (see below).</td></tr>
<tr><td>LANGUAGE</td><td>English / Hungarian. All texts switch, including missions and briefings.</td></tr>
<tr><td>CONTROLS</td><td>Keyboard only / keyboard + joystick (game port).</td></tr>
<tr><td>REDEFINE KEYS</td><td>Put any game function on any key (see below).</td></tr>
<tr><td colspan="2"><b>Page 2: sound and picture</b></td></tr>
'''
HU_CAR = ('''<p><b>Mentés és betöltés a főmenüből: a karrier.</b> A főmenü <b>JÁTÉKÁLLÁS / KARRIER</b> almenüjében a <b>JÁTÉKÁLLÁS MENTÉSE</b> a menüben nincs küldetés, ezért ott a mentés <b>a karriert menti</b>: a kapitány nevét, a következő küldetést, a rangot, a kitüntetéseket, az összes BRT-t és hajót, valamint a hadinaplót. A hely ugyanúgy választható az öt mentési hely közül, mint játék közben; a felülírt helyen lévő régi mentés elveszik. Az ilyen hely felirata „KARRIER (MENTÉS A FŐMENÜBŐL)  KÜLDETÉS: n”, alatta „KARRIER: név”. Ha nincs folyamatban karrier (nem indítottál és nem töltöttél be egyet sem, vagy a karrier véget ért), a „CSAK AKTÍV KARRIER ESETÉN LEHETSÉGES” üzenet jelenik meg, és a mentési lap meg sem nyílik.
A <b>JÁTÉKÁLLÁS BETÖLTÉSE</b> attól függően folytat, hol mentettél: a küldetés közben (<kbd>F1</kbd>) mentett állásnál <b>a küldetést folytatja</b> ott, ahol abbahagytad; a menüben mentett karriernél a karriert teszi az aktuálissá (felülírja vele a THEDEEP.CAR fájlt), és <b>a főmenüben maradsz</b> („KARRIER BETÖLTVE”); innen a főmenü KARRIER FOLYTATÁSA pontja viszi tovább, a NAPLÓ és a ZUBBONYOM is ezt a kapitányt mutatja. Játék közben az <kbd>F2</kbd> csak küldetés közben mentett állást tölt be.</p>
''')
EN_CAR = ('''<p><b>Saving and loading in the main menu: the career.</b> In the <b>SAVED GAMES / CAREER</b> submenu of the main menu there is no mission, so <b>SAVE GAME</b> there <b>saves the career</b>: the captain's name, the next mission, rank, decorations, total GRT and ships, and the patrol log. You choose the slot from the five save slots just like in the game; the old save in that slot is lost. Such a slot reads "CAREER (SAVED FROM THE MENU)  MISSION: n" and below it "CAREER: name". If no career is in progress (you have neither started nor loaded one, or it has ended), the message ONLY POSSIBLE WITH AN ACTIVE CAREER appears and the slot page does not open.
<b>LOAD SAVED GAME</b> goes on according to where you saved: a game saved during a mission (<kbd>F1</kbd>) <b>continues the mission</b> where you left it; a career saved in the menu becomes the current career (it is written over THEDEEP.CAR) and <b>you stay in the main menu</b> ("CAREER LOADED"); from there CONTINUE CAREER at the top of the main menu goes on, and the LOG and MY UNIFORM show this captain too. <kbd>F2</kbd> in the game only loads games saved during a mission.</p>
''')

def order(s, keys):
    """the settings rows in the order of the PC pages; a key without a row = a page heading"""
    rows = {}
    for k in keys:
        m = re.search(r'<tr><td>%s: (?:BE / KI|ON / OFF)</td>.*?</tr>\n' % re.escape(k), s, re.S)
        if m: rows[k] = m.group(0)
    first = min(s.index(r) for r in rows.values())
    for r in rows.values(): s = s.replace(r, '')
    new = ''.join(rows.get(k, '<tr><td colspan="2"><b>%s</b></td></tr>\n' % k) for k in keys)
    return s[:first] + new + s[first:]

PC_COL_HU = """<p>A PC-s térkép minden jelet a saját alakjával és színével rajzol; a jelek kinagyított képe és részletes leírása a <b>22. fejezetben</b> (Térképjelölések) van.</p>
<table><tr><th style="width:24%">Mi</th><th style="width:38%">Teljes térkép (TAB)</th><th>Térképasztal a kabinban</th></tr>
<tr><td><b>Saját hajó</b></td><td>fehér hajójel, előtte fekete orrirány-vonal</td><td>fekete pont, rövid irányvonallal</td></tr>
<tr><td><b>Ellenséges kereskedelmi hajó</b> (teherhajó, tanker)</td><td>piros hajójel fekete kontúrral, orra a haladási irányba</td><td>kis piros négyzet</td></tr>
<tr><td><b>Ellenséges hadihajó</b> (romboló, torpedónaszád)</td><td>hosszabb, keskenyebb piros hajójel</td><td>nagyobb piros négyzet</td></tr>
<tr><td><b>A küldetés célpontja</b></td><td>a piros jel <b>fehér keretben</b></td><td>a piros jel <b>fekete keretben</b></td></tr>
<tr><td><b>Szövetséges egység</b> (társ tengeralattjáró, Force K)</td><td>homokszínű gyűrűben sötétzöld hajójel</td><td>sötétzöld négyzet</td></tr>
<tr><td>Süllyedő hajó</td><td><b>szürke hajójel</b>, keret nélkül (akkor is, ha célpont volt)</td><td>apró szürke pont</td></tr>
<tr><td><b>Minket bemérő / ránk vadászó hajó</b></td><td>a jele körül <b>piros gyűrű</b> (kikapcsolható)</td><td>– (nem látszik)</td></tr>
<tr><td>Kikötő (Málta)</td><td>fekete-fehér móló sárga fénnyel</td><td>kis fekete négyzet</td></tr>
<tr><td><b>Őrjárati pont</b> (karrier, amíg 2 km-re meg nem közelíted)</td><td>fehér gyűrű</td><td>– (nem látszik)</td></tr>
<tr><td><b>Aknazár</b></td><td>pirossal sraffozott terület szaggatott kerettel, aknajelekkel, névvel és mélységgel</td><td>– (nem látszik)</td></tr>
<tr><td><b>Találkozási pont</b> (különleges küldetés)</td><td>fehér gyűrű, közepén fehér pont</td><td>– (nem látszik)</td></tr>
<tr><td><b>Kórházhajó</b> (13. fejezet)</td><td>fehér négyzet <b>piros kereszttel</b></td><td>piros kereszt</td></tr>
<tr><td><b>Repülőgép</b> (felfedezés után)</td><td>piros repülőgép-kereszt a repülési irányban (kikapcsolható)</td><td>rövid vízszintes piros vonás (kikapcsolható)</td></tr>
<tr><td><b>Saját / ellenséges torpedó</b></td><td>sárga / piros teli kör fehér nyomsávval (kikapcsolható)</td><td>kis sárga / piros teli kör (kikapcsolható)</td></tr>
<tr><td>Szárazföld</td><td>homok- és barna árnyalatok magasság szerint, sötét partvonal; a tengeren mélységi szintvonalak</td><td>az egész terület léptékben homokszínű foltok</td></tr></table>"""
PC_COL_EN = """<p>The PC chart draws every mark with its own shape and colour; enlarged pictures and full descriptions of the marks are in <b>chapter 22</b> (Chart marks).</p>
<table><tr><th style="width:24%">What</th><th style="width:38%">Full chart (TAB)</th><th>Chart table in the cabin</th></tr>
<tr><td><b>Your boat</b></td><td>white ship symbol with a black heading line ahead</td><td>black dot with a short heading line</td></tr>
<tr><td><b>Enemy merchant</b> (freighter, tanker)</td><td>red ship symbol with a black outline, bow along its course</td><td>small red square</td></tr>
<tr><td><b>Enemy warship</b> (destroyer, torpedo boat)</td><td>longer, slimmer red ship symbol</td><td>bigger red square</td></tr>
<tr><td><b>Mission target</b></td><td>the red mark in a <b>white frame</b></td><td>the red mark in a <b>black frame</b></td></tr>
<tr><td><b>Friendly unit</b> (allied submarine, Force K)</td><td>dark green ship symbol in a sand ring</td><td>dark green square</td></tr>
<tr><td>Sinking ship</td><td><b>grey ship symbol</b>, no frame (even if it was a target)</td><td>tiny grey dot</td></tr>
<tr><td><b>Ship that has detected / is hunting you</b></td><td><b>red ring</b> round its mark (can be switched off)</td><td>– (not shown)</td></tr>
<tr><td>Harbour (Malta)</td><td>black and white mole with a yellow light</td><td>small black square</td></tr>
<tr><td><b>Patrol point</b> (career, until you are within 2 km)</td><td>white ring</td><td>– (not shown)</td></tr>
<tr><td><b>Minefield</b></td><td>red-hatched area in a dashed border, with mine symbols, name and depth</td><td>– (not shown)</td></tr>
<tr><td><b>Meeting point</b> (special mission)</td><td>white ring with a white dot</td><td>– (not shown)</td></tr>
<tr><td><b>Hospital ship</b> (chapter 13)</td><td>white square with a <b>red cross</b></td><td>red cross</td></tr>
<tr><td><b>Aircraft</b> (once spotted)</td><td>red aircraft cross along its flight path (can be switched off)</td><td>short horizontal red bar (can be switched off)</td></tr>
<tr><td><b>Own / enemy torpedo</b></td><td>yellow / red filled disc with a white wake (can be switched off)</td><td>small yellow / red disc (can be switched off)</td></tr>
<tr><td>Land</td><td>sand and brown shades by height, dark coastline; depth contours at sea</td><td>sand patches at the whole-area scale</td></tr></table>"""


def apply(s, hu, sub):
    # own torpedoes on the charts, part of the chart aid (his wish, BUILD 47)
    if hu:
        s = sub(s, '(ez a kabin kis térképasztalán is).</td></tr>', '(ez a kabin kis térképasztalán is), továbbá a <b>saját, futó torpedóid</b>: sárga teli kör fehér nyomsávval, a futás irányában (a kis térképasztalon kis sárga teli kör). Kikapcsolva a torpedókat sem látod a térképen, csak a periszkópban a nyomsávjukat.</td></tr>')
        s = sub(s, '<div class="note"><b>Valósághű játék:</b>', '<figure><img src="img/torpmap_hu.png" style="width:60%"><figcaption>A TÉRKÉPJELÖLÉSEK segítség: a kilőtt saját torpedó a teljes térképen (X8), sárga teli kör fehér nyomsávval, úton a teherhajó felé. A térkép alján a saját hajó.</figcaption></figure>\n<div class="note"><b>Valósághű játék:</b>', )
    else:
        s = sub(s, '(this one also on the small chart table in the cabin).</td></tr>', '(this one also on the small chart table in the cabin), and your <b>own running torpedoes</b>: a yellow filled disc with a white wake, along the run (a small yellow disc on the small chart table). When it is off you do not see the torpedoes on the chart either, only their tracks in the periscope.</td></tr>')
        s = sub(s, '<div class="note"><b>Realistic play:</b>', '<figure><img src="img/torpmap_en.png" style="width:60%"><figcaption>The CHART CONTACTS aid: an own torpedo just fired, on the full chart (X8), a yellow filled disc with a white wake, running towards the freighter. Your boat at the bottom.</figcaption></figure>\n<div class="note"><b>Realistic play:</b>')
    # the panel label is BALLASZT / BALLAST (his wish, BUILD 43)
    if hu:
        s = sub(s, 'akku–levegő–oxigén, olaj–tank–sérülés', 'akku–levegő–oxigén, olaj–ballaszt–sérülés')
        s = sub(s, 'Sekély beállításnál viharos tengeren gyakoribb: tengerállapotonként további kb. 3%.</li>', 'Sekély beállításnál viharos tengeren gyakoribb: tengerállapotonként további kb. 3%. A <b>sérült torpedótér</b> (D lap, ORR – TORPEDÓTÉR, CSÖVEK) is növeli az esélyét: minden hiányzó 10% kb. +1%, így 50%-on kb. +5%, teljesen tönkrement torpedótérrel kb. +10%. A dokkban javíttasd ki. Az alapesély a <b>nehézségtől</b> is függ: könnyű szinten kb. 1,6%, normálon kb. 3%, nehéz szinten kb. 4,7%.</li>')
        s = sub(s, '<td>másfélszeres</td></tr>\n</table>', '<td>másfélszeres</td></tr>\n<tr><td>Rendellenesen futó torpedó (alapesély)</td><td>kb. 1,6%</td><td>kb. 3%</td><td>kb. 4,7%</td></tr>\n</table>')
        s = sub(s, 'Apró piros pont: torpedó.', 'Kis sárga kör: saját futó torpedó (csak a TÉRKÉPJELÖLÉSEK segítséggel).')
        s = sub(s, 'A térképen piros pontként követheted.', 'Ha a TÉRKÉPJELÖLÉSEK segítség be van kapcsolva (alapból igen), a térképen is követheted: a teljes térképen (<kbd>TAB</kbd>) sárga teli kör fehér nyomsávval, a kis térképasztalon kis sárga teli kör; így a rendellenesen futó torpedó kanyargását is látod.')
        s = sub(s, 'bárhol jár éppen a hajó; ez az irány a hajódtól számít.', 'bárhol jár éppen a hajó; ez az irány a hajódtól számít. '
                '<b>Felderítő jelentések:</b> amíg a konvojt meg nem találod (egyik hajóját sem látod vagy hallod, és a konvoj sem fedezett fel), '
                'a máltai felderítő repülők <b>30 játékpercenként</b> újra jelentik, merre és milyen messze van („FELDERÍTŐ GÉP: KONVOJ, IRÁNY 042°, 12 KM”). '
                'Minden jelentés megállítja az időgyorsítást, és a H lap RÁDIÓ sora mindig a legutóbbit mutatja. A kiképzés leckéiben nincs ismételt jelentés.')
        s = sub(s, 'fújd vissza a TANK-ot a piros jelig', 'fújd vissza a BALLASZTOT a piros jelig')
        s = sub(s, '(a TANK cső közepéhez)', '(a BALLASZT cső közepéhez)')
        s = sub(s, 'a TANK cső csíkja', 'a BALLASZT cső csíkja')
        s = sub(s, '<b>TANK</b>: a ballaszttartályok', '<b>BALLASZT</b>: a ballaszttartályok')
    else:
        s = sub(s, 'fuel–tanks–damage', 'fuel–ballast–damage')
        s = sub(s, 'Set shallow in a rough sea it happens more often: about 3% more for each sea state.</li>', 'Set shallow in a rough sea it happens more often: about 3% more for each sea state. A <b>damaged torpedo room</b> (D page, BOW – TORPEDO ROOM, TUBES) raises the chance too: about 1% more for every 10% missing, so about 5% more at 50% and about 10% more with the room wrecked. Have it repaired in dock. The base chance also depends on the <b>difficulty</b>: about 1.6% on easy, about 3% on normal, about 4.7% on hard.</li>')
        s = sub(s, '<td>one and a half</td></tr>\n</table>', '<td>one and a half</td></tr>\n<tr><td>Erratic torpedo (base chance)</td><td>about 1.6%</td><td>about 3%</td><td>about 4.7%</td></tr>\n</table>')
        s = sub(s, 'Tiny red dot: torpedo.', 'Small yellow disc: your own running torpedo (only with the CHART CONTACTS aid).')
        s = sub(s, 'You can follow them on the chart as red dots.', 'With the CHART CONTACTS aid on (the default) you can follow them on the chart too: on the full chart (<kbd>TAB</kbd>) a yellow filled disc with a white wake, on the small chart table a small yellow disc; so you also see an erratic runner weave.')
        s = sub(s, 'wherever the boat is at that moment; the bearing is from your boat.', 'wherever the boat is at that moment; the bearing is from your boat. '
                '<b>Recce reports:</b> until you find the convoy (you neither see nor hear any of its ships, and it has not detected you), '
                "Malta's reconnaissance planes report again <b>every 30 game minutes</b> where it is and how far (\"RECCE PLANE: CONVOY, BEARING 042°, 12 KM\"). "
                'Each report stops the time warp, and the RADIO line of the H page always shows the latest one. Training lessons have no repeated reports.')
        s = sub(s, 'blow the TANKS back to the red mark', 'blow the BALLAST back to the red mark')
        s = sub(s, '(the middle of the TANKS tube)', '(the middle of the BALLAST tube)')
        s = sub(s, 'the TANKS bar', 'the BALLAST bar')
        s = sub(s, '<b>TANKS</b>: how full', '<b>BALLAST</b>: how full')
    if hu:
        s = sub(s, r'<table><tr><th style="width:32%%">Főmenü</th>.*?<tr><td>ZENE: BE / KI</td>', HU_MAIN + '<tr><td>ZENE: BE / KI</td>', True)
        s = order(s, ['ZENE', 'JÁTÉKZENE', 'ÉGBOLT RAJZA', 'SZONÁRCSIPPANÁS', '3. oldal: kényelmi segítségek', 'CÉLZÁSI SEGÉD', 'TÉRKÉPJELÖLÉSEK'])
        s = sub(s, 'Csak a küldetés közbeni zenét a lenti JÁTÉKZENE pont', 'Csak a küldetés közbeni zenét a JÁTÉKZENE pont')
        s = sub(s, '<p>A főmenü <b>JÁTÉKÁLLÁS BETÖLTÉSE</b> pontja ugyanezt az oldalt nyitja meg.', '<p>A főmenü <b>JÁTÉKÁLLÁS / KARRIER → JÁTÉKÁLLÁS BETÖLTÉSE</b> pontja ugyanezt az oldalt nyitja meg.')
        s = sub(s, 'felülírja vele a THEDEEP.CAR és a THEDEEP.LOG fájlt', 'felülírja vele a THEDEEP.CAR fájlt (a PC-n ez a hadinaplót is tartalmazza)')
        s = sub(s, r'(A küldetések száma 35-re nőtt.*?hadinaplót is újrakezdi\)\.</p>\n)', r'\1' + HU_CAR.replace('\\', '\\\\'), True)
    else:
        s = sub(s, r'<table><tr><th style="width:32%%">Main menu</th>.*?<tr><td>MUSIC: ON / OFF</td>', EN_MAIN + '<tr><td>MUSIC: ON / OFF</td>', True)
        s = order(s, ['MUSIC', 'GAME MUSIC', 'SKY GRAPHICS', 'SONAR PING', 'Page 3: convenience aids', 'AIMING AID', 'CHART CONTACTS'])
        s = sub(s, '<p>The <b>LOAD SAVED GAME</b> item of the main menu opens the same page.', '<p>The <b>SAVED GAMES / CAREER → LOAD SAVED GAME</b> item of the main menu opens the same page.')
        s = sub(s, 'it writes it over THEDEEP.CAR and THEDEEP.LOG', 'it writes it over THEDEEP.CAR (on the PC this also holds the patrol log)')
        s = sub(s, r'(There are now 35 missions in a new order.*?restarts the patrol log\)\.</p>\n)', r'\1' + EN_CAR.replace('\\', '\\\\'), True)
    # BUILD 51: time warp down, dock distance on the bridge, automatic career save
    if hu:
        s = sub(s, 'Fontos eseménynél magától visszaáll X1-re.</td></tr>', 'X32 után körbe, újra X1. Fontos eseménynél magától visszaáll X1-re.</td></tr>\n<tr><td><kbd>BACKSPACE</kbd></td><td>Időgyorsítás visszafelé, lépésenként: X32 → X16 → X8 → X4 → X1, X1-ről pedig körbe, egyből X32-re. A billentyű átdefiniálható (IDŐ LASSÍTÁSA).</td></tr>')
        s = sub(s, '(ez a kabin kis térképasztalán is), továbbá', '(ez a kabin kis térképasztalán is), a nézet feliratsorában (híd, távcső, periszkóp; periszkópmélységben vagy feljebb) az X1/X4 előtt a dokk távolsága és iránya sárgával („D:3,2 KM 271°”, 1 km alatt méterben: „D:196 M 227°”), továbbá')
        s = sub(s, '<p>A főmenü <b>JÁTÉKÁLLÁS / KARRIER → JÁTÉKÁLLÁS BETÖLTÉSE</b>', '<p><b>Automatikus mentés.</b> Minden sikeres karrierküldetés után a játék magától elmenti a karriert az egyik mentési helyre (úgy, mint a főmenüs JÁTÉKÁLLÁS MENTÉSE): oda, ahol már ennek a kapitánynak egy így mentett karrierje van, különben az első szabad helyre. Ha mind az öt hely foglalt, a mentési lap nyílik meg („AUTOMATIKUS MENTÉS: VÁLASSZ HELYET!”): válassz egy felülírható helyet, vagy <kbd>ESC</kbd>-kel hagyd ki ezt a mentést. Az üzenetsor jelzi, melyik helyre ment.</p>\n<p>A főmenü <b>JÁTÉKÁLLÁS / KARRIER → JÁTÉKÁLLÁS BETÖLTÉSE</b>')
    else:
        s = sub(s, 'Drops back to X1 by itself when something important happens.</td></tr>', 'After X32 it goes round to X1 again. Drops back to X1 by itself when something important happens.</td></tr>\n<tr><td><kbd>BACKSPACE</kbd></td><td>Time acceleration back down, step by step: X32 → X16 → X8 → X4 → X1, and from X1 round to X32 at once. The key can be redefined (TIME WARP DOWN).</td></tr>')
        s = sub(s, '(this one also on the small chart table in the cabin), and', '(this one also on the small chart table in the cabin), the dock\'s distance and bearing in yellow in the label row of the view, before X1/X4 (bridge, binoculars, periscope; at periscope depth or above: "D:3.2 KM 271°", below 1 km in metres: "D:196 M 227°"), and')
        s = sub(s, '<p>The <b>SAVED GAMES / CAREER → LOAD SAVED GAME</b>', '<p><b>Automatic save.</b> After every won career mission the game saves the career by itself into a save slot (like SAVE GAME in the main menu): into the slot that already holds this captain\'s career save, else into the first free slot. If all five slots are taken, the slot page opens ("AUTOMATIC SAVE: CHOOSE A SLOT"): choose a slot to overwrite, or skip this save with <kbd>ESC</kbd>. The message line tells which slot was used.</p>\n<p>The <b>SAVED GAMES / CAREER → LOAD SAVED GAME</b>')
    # BUILD 55: detailed clouds (his wish)
    if hu:
        s = sub(s, '<td>A felhők, a nap, a hold és a csillagok (kikapcsolva kicsit gyorsabb a játék, lásd a 17. fejezetet).</td>', '<td>A felhők, a nap, a hold és a csillagok (kikapcsolva kicsit gyorsabb a játék, lásd a 17. fejezetet). A PC-n a felhők kidolgozottak: a napfény felőli oldalukon világos, alul árnyékos, karfiolszerű gomolyfelhők; jó időben magasan fátyolfelhők; viharban és ködben alacsony, szürke, borult felhőtakaró, amely a látóhatár felé egybemosódik; a látóhatáron távoli, kisebb felhőhalmok. Az égboltot a játék a küldetés elején egyszer építi fel (486DX2-66-on kb. 1,4 mp), ezért játék közben nem akad meg; csak akkor épül újra, ha küldetés közben az időjárás megváltozik.</td>')
    else:
        s = sub(s, '<td>Clouds, sun, moon and stars (off makes the game a little faster, see chapter 17).</td>', '<td>Clouds, sun, moon and stars (off makes the game a little faster, see chapter 17). On the PC the clouds are detailed: cauliflower-like cumulus, bright on the sunlit side and shaded below; high cirrus veils in fair weather; a low grey overcast deck in gales and fog that blurs into the horizon; and small distant heaps along the horizon. The sky is built once at the start of a mission (about 1.4 s on a 486DX2-66), so there is no hitch during play; it is only rebuilt when the weather changes during a mission.</td>')
    # BUILD 56: enemy torpedoes on the charts, red (his wish via the EP thread)
    if hu:
        s = sub(s, '(a kis térképasztalon kis sárga teli kör). Kikapcsolva a torpedókat sem látod', '(a kis térképasztalon kis sárga teli kör), valamint az <b>ellenség által rád lőtt torpedók</b> pirosan: piros teli kör fehér nyomsávval (a kis térképasztalon kis piros teli kör). Kikapcsolva a torpedókat sem látod')
        s = sub(s, 'úton a teherhajó felé. A térkép alján a saját hajó.</figcaption></figure>', 'úton a teherhajó felé. A térkép alján a saját hajó.</figcaption></figure>\n<figure><img src="img/etorpmap_hu.png" style="width:60%"><figcaption>Ugyanez, amikor egy olasz tengeralattjáró is torpedót lőtt ránk: a piros torpedó balról fut a hajónk felé, a sárga a saját torpedónk.</figcaption></figure>')
    else:
        s = sub(s, '(a small yellow disc on the small chart table). When it is off', '(a small yellow disc on the small chart table), and the <b>torpedoes the enemy fires at you</b> in red: a red filled disc with a white wake (a small red disc on the small chart table). When it is off')
        s = sub(s, 'running towards the freighter. Your boat at the bottom.</figcaption></figure>', 'running towards the freighter. Your boat at the bottom.</figcaption></figure>\n<figure><img src="img/etorpmap_en.png" style="width:60%"><figcaption>The same when an Italian submarine has also fired at us: the red torpedo runs in from the left towards our boat, the yellow one is our own.</figcaption></figure>')
    # BUILD 57: chapter 22, chart marks (his wish)
    import legend
    if hu:
        s = sub(s, '21. A technológia és a kihívások\n', '21. A technológia és a kihívások<br>22. Térképjelölések\n')
    else:
        s = sub(s, '21. Technology and challenges\n', '21. Technology and challenges<br>22. Chart marks\n')
    s = sub(s, '</body>', legend.chapter(hu) + '</body>')
    # BUILD 58: the chart colour table of chapter 7 as on the PC (EP 223 found the old one wrong about sinking ships)
    if hu:
        s = sub(s, r'<p>A teljes térkép egyszerre csak 4 színt tud.*?</table>', PC_COL_HU, True)
        s = sub(s, 'fehér üres négyzet', 'fehér gyűrű')
        s = sub(s, ' (21/e. ábra)', ' (22. fejezet)')
        s = sub(s, 'Fehér hajótest, két <b>vörös kereszt</b> az oldalán és egy a kéményen.\nA periszkópkép soronként csak 4 színt tud, ezért a játék a keresztek soraiban menet közben átszínezi a palettát: ha egy másik hajó ugyanazokban a sorokban látszik, annak a felépítménye is vöröses lesz. Éjjel kivilágítva', 'Fehér hajótest, oldalán a korabeli széles <b>zöld sáv</b>, rajta <b>vörös keresztek</b>. Éjjel az ablaksorai világítanak, kivilágítva')
        s = sub(s, ', 21/d. ábra)', ', 22. fejezet)')
    else:
        s = sub(s, r'<p>The full chart can show only 4 colours at once.*?</table>', PC_COL_EN, True)
        s = sub(s, 'empty white square', 'white ring')
        s = sub(s, 'Figure 21/d)', 'chapter 22)')
        s = sub(s, 'White hull, two <b>red crosses</b> on the side and one on the funnel.\nThe periscope view has only 4 colours per line, so the game switches the palette on the fly in the rows of the crosses: if another ship shows in the same rows, its superstructure turns reddish too. At night it is lit', 'White hull with the broad <b>green band</b> of the period along its side and <b>red crosses</b> on it. At night its rows of windows are lit; it is lit')
        s = sub(s, '(Figure 21/e)', '(chapter 22)')
    # BUILD 61: CONTINUE CAREER in the main menu, NEW GAME -> CAREER = new career with a confirmation (like EP 225)
    if hu:
        s = sub(s, 'A játékbeli idő ennél sokkal több (időgyorsítás).</td></tr>', 'A játékbeli idő ennél sokkal több (időgyorsítás). Ez a pont mindig <b>új karriert</b> kezd a parancsnok nevének beírásával; ha már van karrier, a játék előbb figyelmeztet: „MENTÉS NÉLKÜL A MOSTANI KARRIER ELVÉSZ!”, és csak az ÚJ KARRIER INDÍTÁSA pont indítja az újat (VISSZA: marad a régi). A mentett karrier később a JÁTÉKÁLLÁS / KARRIER menüből betölthető. A meglévő karriert a főmenü legfelső pontja, a <b>KARRIER FOLYTATÁSA</b> viszi tovább.</td></tr>')
        s = sub(s, '<h3>Beállítások: kényelmi segítségek és valósághű játék</h3>', '<figure class="half"><img src="img/menucar_hu.png"> <img src="img/cconfirm_hu.png"><figcaption>Balra: a főmenü, ha van folytatható karrier: legfelül, kijelölve a KARRIER FOLYTATÁSA. Jobbra: ÚJ JÁTÉK → KARRIER (35 KÜLDETÉS) meglévő karrier mellett: figyelmeztet, hogy mentés nélkül a mostani karrier elvész, és megerősítést kér.</figcaption></figure>\n<h3>Beállítások: kényelmi segítségek és valósághű játék</h3>')
    else:
        s = sub(s, 'Game time is much longer (time acceleration).</td></tr>', 'Game time is much longer (time acceleration). This item always starts a <b>new career</b>, with the commander\'s name; if there is one already, the game warns first: "THE CURRENT CAREER IS LOST IF NOT SAVED!", and only START A NEW CAREER starts the new one (BACK: the old one stays). A saved career can be loaded later in the SAVED GAMES / CAREER menu. The current career is carried on by the top item of the main menu, <b>CONTINUE CAREER</b>.</td></tr>')
        s = sub(s, '<h3>Settings: convenience aids and realistic play</h3>', '<figure class="half"><img src="img/menucar_en.png"> <img src="img/cconfirm_en.png"><figcaption>Left: the main menu when there is a career to continue: CONTINUE CAREER at the top, selected. Right: NEW GAME → CAREER (35 MISSIONS) with a career already running: it warns that an unsaved career is lost and asks first.</figcaption></figure>\n<h3>Settings: convenience aids and realistic play</h3>')
    # BUILD 62: chapter 23, bonus tasks and the bonus-only decorations (EP design 2026-12-21)
    import bonus
    if hu:
        s = sub(s, '<br>22. Térképjelölések\n', '<br>22. Térképjelölések<br>23. Bónuszfeladatok és különleges kitüntetések\n')
    else:
        s = sub(s, '<br>22. Chart marks\n', '<br>22. Chart marks<br>23. Bonus tasks and special decorations\n')
    if hu:
        s = sub(s, '<h3>Kitüntetések</h3>\n', '<h3>Kitüntetések</h3>\n<p>Ezeken felül hat <b>különleges kitüntetés</b> csak a bónuszfeladatokért jár (5. küldetéstől, nem mindegyikben); ezek szalagja és érme a rendes szalagok és érmek alatt, a 3. és a 4. sorban látszik (23. fejezet).</p>\n')
    else:
        s = sub(s, '<h3>Decorations</h3>\n', '<h3>Decorations</h3>\n<p>On top of these, six <b>special decorations</b> are earned only with bonus tasks (from mission 5, not in every mission); their ribbons and medals show below the regular ribbons and medals, in rows 3 and 4 (chapter 23).</p>\n')
    s = sub(s, '</body>', bonus.chapter(hu) + '</body>')
    # BUILD 74: main menu as EP 238: ELŐREHALADÁS submenu (log + jacket), JÁTÉKÁLLÁS label
    if hu:
        s = sub(s, re.compile(r'<tr><td>NAPLÓ ÉS DICSŐSÉGLISTA</td>.*?</tr>\n<tr><td>ZUBBONYOM</td>.*?</tr>\n', re.S).search(s).group(0) if re.search(r'<tr><td>NAPLÓ ÉS DICSŐSÉGLISTA</td>.*?</tr>\n<tr><td>ZUBBONYOM</td>.*?</tr>\n', s, re.S) else 'NOT-THERE',
                '<tr><td>ELŐREHALADÁS</td><td>Csak akkor látszik, ha van karrier. Almenü: <b>NAPLÓ ÉS DICSŐSÉGLISTA</b> (a karrier hadinaplója és az öt legjobb karrier, 4. fejezet), <b>ZUBBONYOM</b> (a karrier egyenruhája a rangjelzéssel és a kitüntetésekkel, induló zenével) és <b>VISSZA</b>. Az ESC is a főmenübe visz vissza.</td></tr>\n')
        s = s.replace('JÁTÉKÁLLÁS / KARRIER', 'JÁTÉKÁLLÁS')
        s = sub(s, '<h3>Beállítások: kényelmi segítségek és valósághű játék</h3>', '<figure class="half"><img src="img/menu_hu.png"> <img src="img/progress_hu.png"><figcaption>Balra: a főmenü karrier nélkül (4 pont). Jobbra: karrier mellett az ELŐREHALADÁS almenü.</figcaption></figure>\n<h3>Beállítások: kényelmi segítségek és valósághű játék</h3>')
    else:
        s = sub(s, re.search(r'<tr><td>LOG AND HALL OF FAME</td>.*?</tr>\n<tr><td>MY UNIFORM</td>.*?</tr>\n', s, re.S).group(0) if re.search(r'<tr><td>LOG AND HALL OF FAME</td>.*?</tr>\n<tr><td>MY UNIFORM</td>.*?</tr>\n', s, re.S) else 'NOT-THERE',
                '<tr><td>PROGRESS</td><td>Only shown when there is a career. Submenu: <b>LOG AND HALL OF FAME</b> (the patrol log of your career and the five best careers, chapter 4), <b>MY UNIFORM</b> (the career\'s uniform with the rank lace and the decorations, to a march) and <b>BACK</b>. ESC also takes you back to the main menu.</td></tr>\n')
        s = s.replace('SAVED GAMES / CAREER', 'SAVED GAMES')
        s = sub(s, '<h3>Settings: convenience aids and realistic play</h3>', '<figure class="half"><img src="img/menu_en.png"> <img src="img/progress_en.png"><figcaption>Left: the main menu without a career (4 items). Right: with a career, the PROGRESS submenu.</figcaption></figure>\n<h3>Settings: convenience aids and realistic play</h3>')
    # BUILD 76: binoculars = one picture in two overlapping circles, a lying 8 (his wish, like the EP)
    if hu:
        s = sub(s, 'binokulárral két körben', 'binokulárral két egymásba érő körben (fekvő 8-as alak, egyetlen kép)')
    else:
        s = sub(s, 'with binoculars in two circles', 'with binoculars in two overlapping circles (a lying 8, one picture)')
    # BUILD 75: Grand Harbour from the sea, to scale (EP 239)
    if hu:
        s = sub(s, '<h3>Indulás a dokkból</h3>', '<h3>A Grand Harbour a tengerről</h3>\n<p>Hazafelé a kikötő sziluettje mutatja az utat. Balról jobbra: a <b>Fort Ricasoli</b> hosszú, alacsony fala, a hullámtörő világítótornya, majd a <b>bejárat</b>, amelyen át mélyen bent a <b>Fort St Angelo</b> látszik (halványabban, mert messzebb van). Utána a Szent Elmo-világítótorony és a <b>Fort St Elmo</b> bástyája, végül <b>Valletta</b> a bástyáin: házsorok ablakokkal, a karmelita templom kupolája, a Szent Pál-templom karcsú tornya és a Szent János-társkatedrális két harangtornya. A rajz valódi arányokon alapul (kb. 860 m széles), a hegyekhez hasonlóan magasítva, hogy messziről is látsszon. A kikötőjel (TAB térkép, DOKK felirat) a bejárat közepén van: arra tarts.</p>\n<figure><img src="img/harbx1_hu.png" style="width:70%"><figcaption>A Grand Harbour 2,4 km-ről a hídról (X1): balra Ricasoli és a bejárat, jobbra Valletta.</figcaption></figure>\n<figure class="half"><img src="img/harbl_hu.png"> <img src="img/harbr_hu.png"><figcaption>Ugyanez binokulárral (X4). Balra: Fort Ricasoli fala a lőrésekkel, a hullámtörő világítótornya, a bejáraton át a Fort St Angelo. Jobbra: Valletta a bástyákon, a Szent Pál-templom tornyával és a társkatedrális harangtornyaival.</figcaption></figure>\n<h3>Indulás a dokkból</h3>')
    else:
        s = sub(s, '<h3>Sailing from the dock</h3>', '<h3>Grand Harbour from the sea</h3>\n<p>On the way home the harbour\'s skyline shows you the way. From left to right: the long low wall of <b>Fort Ricasoli</b>, the breakwater light, then the <b>entrance</b>, with <b>Fort St Angelo</b> seen deep inside (paler, as it is further away). Then the St Elmo light and the bastion of <b>Fort St Elmo</b>, and finally <b>Valletta</b> on its bastions: rows of houses with windows, the dome of the Carmelite church, the slender spire of St Paul\'s and the two belfries of St John\'s Co-Cathedral. The drawing is based on the real proportions (about 860 m wide), heightened like the hills so that it reads from afar. The harbour mark (TAB chart, DOCK label) is in the middle of the entrance: head for it.</p>\n<figure><img src="img/harbx1_en.png" style="width:70%"><figcaption>Grand Harbour from 2.4 km on the bridge (X1): Ricasoli and the entrance on the left, Valletta on the right.</figcaption></figure>\n<figure class="half"><img src="img/harbl_en.png"> <img src="img/harbr_en.png"><figcaption>The same through the binoculars (X4). Left: Fort Ricasoli\'s wall with its embrasures, the breakwater light, Fort St Angelo through the entrance. Right: Valletta on its bastions, with St Paul\'s spire and the co-cathedral\'s belfries.</figcaption></figure>\n<h3>Sailing from the dock</h3>')
    # BUILD 74: the torpedo always leaves along the bow (his choice, EP 238); replaces the drift note
    if hu:
        s = sub(s, 'periszkópmélységben a <b>periszkóp irányába</b> indul, mélyebben a hajó orrirányába.', 'periszkópmélységben is mindig a <b>hajó orrirányába</b> indul, bármerre nézel; lövéskor a nézet magától előre fordul, hogy lásd a torpedót.')
        s = sub(s, '<li>Mozgó célpontnál célozz elé: a torpedónak idő kell, amíg odaér.</li>\n</ul>\n', '<li>Mozgó célpontnál célozz elé: a torpedónak idő kell, amíg odaér.</li>\n</ul>\n<h3>A torpedó mindig az orr felé indul</h3>\n<p>A HMS UNDERTOW torpedócsövei az orrban vannak, és a valóságban sem lehetett a torpedót oldalra irányítani: a parancsnok a <b>hajót fordította</b> a lövéshez. A játékban is így van: a torpedó (és a sortűz legyezője) mindig az orr irányába indul, akkor is, ha a periszkóppal vagy a hídon oldalra nézel. Lövéskor a nézet magától előre fordul. Előre nézve (<kbd>R</kbd>) a periszkóp függőleges vonala maga az orr: fordítsd úgy a hajót, hogy a cél (vagy bekapcsolt célzási segédnél a sárga ▼) a vonalra érjen, vagy várd meg, amíg odaér, és akkor lőj. A löveg és a géppuska továbbra is a nézettel fordul.</p>\n')
        s = sub(s, 'azaz a periszkóp vonalát a sárga ▼ jel alá fordítsd, 10. fejezet), <kbd>SPACE</kbd> torpedó (a periszkóp irányába megy)', 'azaz előre nézve fordítsd a hajót, hogy a sárga ▼ a vonalra érjen, 10. fejezet), <kbd>SPACE</kbd> torpedó (mindig az orr felé megy)')
        s = sub(s, 'egy kis sárga <b>▼</b> jel mutatja azt az irányt, ahová a periszkóp függőleges vonalát kell állítanod a lövéshez.', 'egy kis sárga <b>▼</b> jel mutatja azt az irányt, ahová a torpedót indítani kell. Előre nézve (<kbd>R</kbd>) a függőleges vonal az orr: a hajót kell úgy fordítanod, hogy a ▼ a vonalra érjen.')
        s = sub(s, '2 torpedónál a nézési irányban és mellette jobbra', '2 torpedónál az orr irányában és mellette jobbra')
    else:
        s = sub(s, 'runs in the <b>periscope direction</b>; deeper, along the boat’s heading.', 'always runs along the <b>boat’s heading</b>, wherever you look; when you fire, the view swings ahead so that you can watch it.')
        s = sub(s, '<li>Lead a moving target: the torpedo needs time to get there.</li>\n</ul>\n', '<li>Lead a moving target: the torpedo needs time to get there.</li>\n</ul>\n<h3>The torpedo always leaves along the bow</h3>\n<p>HMS UNDERTOW\'s tubes are in the bow, and in reality a torpedo could not be sent off to the side either: the captain <b>turned the boat</b> to fire. The game works the same way: the torpedo (and the salvo\'s fan) always leaves along the bow, even if you look to the side through the periscope or from the bridge. When you fire, the view swings ahead. Looking ahead (<kbd>R</kbd>) the periscope\'s vertical line is the bow itself: turn the boat until the target (or, with the aiming aid on, the yellow ▼) is on the line, or wait until it gets there, and fire. The gun and the machine gun still turn with the view.</p>\n')
        s = sub(s, 'i.e. turn the periscope line under the yellow ▼, chapter 10), <kbd>SPACE</kbd> torpedo (it runs where the periscope looks)', 'i.e. looking ahead, turn the boat until the yellow ▼ is on the line, chapter 10), <kbd>SPACE</kbd> torpedo (it always runs along the bow)')
        s = sub(s, "shows where to put the periscope's vertical line to fire.", "shows the direction the torpedo has to be fired in. Looking ahead (<kbd>R</kbd>) the vertical line is the bow: turn the boat until the ▼ is on the line.")
        s = sub(s, 'with 2, one along the view and one just to the right', 'with 2, one along the bow and one just to the right')
    # BUILD 77: EP 240: shorter Hungarian labels, the 63-element harbour (Floriana, dockyard crane)
    if hu:
        for a, b in (('KILÉPÉS A JÁTÉKBÓL', 'KILÉPÉS'), ('BILLENTYŰK ÁTDEFINIÁLÁSA', 'BILLENTYŰK'),
                     ('JÁTÉKÁLLÁS BETÖLTÉSE', 'BETÖLTÉS'), ('JÁTÉKÁLLÁS MENTÉSE', 'MENTÉS'),
                     ('NYOMD MEG AZ ÚJ BILLENTYŰT!', 'NYOMJ ÚJ BILLENTYŰT!'),
                     ('T IDŐGYORSÍTÁS', 'T GYORSÍT'), ('F1 MENTÉS  F2 BETÖLTÉS', 'F1 MENT  F2 BETÖLT')):
            s = s.replace(a, b)
        s = sub(s, 'két harangtornya. A rajz valódi arányokon alapul (kb. 860 m széles)', 'két harangtornya, utána <b>Floriana</b> házai, a jobb szélen pedig a hajógyár darujának gémje. A rajz valódi arányokon alapul (63 elem, kb. 1,6 km széles)')
    else:
        s = sub(s, "two belfries of St John's Co-Cathedral. The drawing is based on the real proportions (about 860 m wide)", "two belfries of St John's Co-Cathedral, then the houses of <b>Floriana</b> and, at the right-hand end, the jib of the dockyard crane. The drawing is based on the real proportions (63 elements, about 1.6 km wide)")
    # BUILD 78: EP 242: steel-blue dawn/dusk sea, the aiming mark smooth and sticky
    if hu:
        s = sub(s, '<li>Ha a cél irányt vagy sebességet vált (cikcakk, riadó), a jel azonnal követi; a már kilőtt torpedó viszont nem.</li>', '<li>A jel egy hajón marad: ha a periszkópot elfordítod, csak akkor ugrik át a másikra, ha az már jóval közelebb van a kép közepéhez (az eddigi célpont szöge feleannyinak számít). Így konvojban sem ugrál két hajó között.</li>\n<li>Ha a cél irányt vagy sebességet vált (cikcakk, riadó), a jel azonnal követi, egyenletesen, ugrálás nélkül (a sebességet tizedcsomónál finomabban számolja); a már kilőtt torpedó viszont nem.</li>')
        s = sub(s, 'négyszer akkorának.</p>', 'négyszer akkorának.</p>\n<p><b>A tenger hajnalban és alkonyatkor</b> nem élénk kék: a látóhatár alatt tompa acélkék sáv tükrözi a derengő eget, lejjebb sötét tengerkék, türkiz vagy szürke csík nélkül. Napközben (kb. 9 és 16 óra között) a tenger a megszokott nappali kék.</p>\n<figure class="half"><img src="img/seadawn_hu.png"> <img src="img/seadusk_hu.png"><figcaption>A tenger a hídról hajnalban (06:42, balra) és alkonyatkor (18:30, jobbra): acélkék sáv a látóhatár alatt, alatta sötét tengerkék.</figcaption></figure>')
    else:
        s = sub(s, '<li>If the target changes course or speed (zigzag, alarm) the mark follows at once; a torpedo already fired does not.</li>', '<li>The mark stays on one ship: when you turn the periscope it moves to another only when that one is clearly nearer to the centre of the view (the current target\'s angle counts half). So it does not hop between two ships of a convoy.</li>\n<li>If the target changes course or speed (zigzag, alarm) the mark follows at once, smoothly and without jumps (it works with the speed to a fraction of a knot); a torpedo already fired does not.</li>')
        s = sub(s, "four times larger.</p>", "four times larger.</p>\n<p><b>The sea at dawn and dusk</b> is not bright blue: under the horizon a muted steel-blue band reflects the twilight sky, below it dark navy, with no teal or grey stripe. By day (about 9 to 16 hours) the sea is the usual daytime blue.</p>\n<figure class=\"half\"><img src=\"img/seadawn_en.png\"> <img src=\"img/seadusk_en.png\"><figcaption>The sea from the bridge at dawn (06:42, left) and at dusk (18:30, right): a steel-blue band under the horizon, dark navy below.</figcaption></figure>")
    # BUILD 79: EP 243: a ship passing over us in the outside view, O = next target for the aiming mark
    if hu:
        s = sub(s, '<tr><td><kbd>V</kbd></td><td>Külső nézet be/ki</td></tr>', '<tr><td><kbd>V</kbd></td><td>Külső nézet be/ki</td></tr>\n<tr><td><kbd>O</kbd></td><td>Célpontváltás a célzási segédnél (fix billentyű)</td></tr>')
        s = sub(s, '<li>A jel egy hajón marad:', '<li><b>Célpontváltás: <kbd>O</kbd>.</b> Ha több hajó is a látómező közepe körül van (kb. 28°-on belül), az <kbd>O</kbd> a következőre teszi a jelet, körbe. A kiválasztott hajón marad, amíg az ablakban van; ha kimegy, a jel ismét a középhez legközelebbit keresi. Az <kbd>O</kbd> fix billentyű, nem definiálható át.</li>\n<li>A jel egy hajón marad:')
        s = sub(s, '<figcaption>19. ábra – Külső nézet (V): a felszínen és 27 m mélyen.</figcaption></figure>', '<figcaption>19. ábra – Külső nézet (V): a felszínen és 27 m mélyen.</figcaption></figure>\n<p><b>Felettünk elhaladó hajó.</b> Ha egy felszíni hajó 160 m-en belül van, a külső nézetben is látszik: sötét hajótest a felszínen, kb. 3 m-rel a víz fölé és 5 m-rel alá érve, orral a haladási iránya felé (a mi orrunk jobbra van). A helyzete a hossztengelyünk mentén a valódi helyzete; ferdén nézve rövidebbnek látszik, és minél messzebb van oldalt, annál inkább beleolvad a vízbe. Ha mozog, a csavarja forog, mögötte buborékok. Ha a hajótestek összeérnének (a mélységmérő a gerincünk mélységét mutatja, a periszkóptartó teteje 10,8 m-rel feljebb van, ezért 15,8 m-nél sekélyebben egy pont fölöttünk áthaladó hajó eléri), az ütközés: „ÜTKÖZÉS!”, sérülés, és a hajó 16 m-re nyomódik le. Ennél sekélyebben a külső nézet csak azt a hajót mutatja, amelyik éppen nekünk ütközik, így egy mellettünk elhaladó hajó sem tűnik úgy, mintha nekünk jönne. Mélyebben minden 160 m-en belüli hajó látszik, és a felettünk elhaladó hajó alatt hézag marad. A kép függőlegesen is valódi léptékű (méterenként hat képsor): a jobb szélén lévő mélységskálán leolvasható, hogy a hajó gerince 5 m-en, a mi gerincünk a mélységmérő értékén van.</p>\n<figure><img src="img/extship_hu.png" style="width:70%"><figcaption>Teherhajó halad el felettünk, a hajónk 19 m mélyen van: a jobb szélen a mélységskála.</figcaption></figure>')
    else:
        s = sub(s, '<tr><td><kbd>V</kbd></td><td>Outside view on/off</td></tr>', '<tr><td><kbd>V</kbd></td><td>Outside view on/off</td></tr>\n<tr><td><kbd>O</kbd></td><td>Next target for the aiming aid (fixed key)</td></tr>')
        s = sub(s, '<li>The mark stays on one ship:', '<li><b>Switching targets: <kbd>O</kbd>.</b> When several ships are around the centre of the view (within about 28°), <kbd>O</kbd> moves the mark to the next one, round. It stays on the chosen ship while she is in the window; when she leaves it, the mark looks for the one nearest the centre again. <kbd>O</kbd> is a fixed key and cannot be redefined.</li>\n<li>The mark stays on one ship:')
        s = sub(s, '<figcaption>Figure 19 – Outside view (V): on the surface and at 27 m.</figcaption></figure>', '<figcaption>Figure 19 – Outside view (V): on the surface and at 27 m.</figcaption></figure>\n<p><b>A ship passing over us.</b> When a surface ship is within 160 m, she shows in the outside view too: a dark hull on the surface, about 3 m above the water and 5 m below it, her bow towards where she is going (our bow is to the right). Her position along our axis is her real position; seen at an angle she looks shorter, and the further off to the side she is, the more she fades into the water. When she is under way her screw turns, with bubbles behind it. If the hulls would touch (the depth gauge shows our keel depth and the top of our standards is 10.8 m higher, so shallower than 15.8 m a ship passing right over us reaches it), that is a collision: \u201cCOLLISION!\u201d, damage, and the boat is pushed down to 16 m. Shallower than that the outside view shows only the ship that is hitting us, so a ship passing beside us never looks as if she were running into us. Deeper, every ship within 160 m shows, and there is a gap under a ship passing over us. The picture is true to scale vertically too (six picture rows per metre): the depth scale on the right edge shows her keel at 5 m and ours at the depth gauge reading.</p>\n<figure><img src="img/extship_en.png" style="width:70%"><figcaption>A freighter passing over us, our boat at 19 m, the depth scale on the right.</figcaption></figure>')
    # BUILD 81: outside view true to scale vertically (keel at the gauge depth), depth scale
    if hu:
        s = sub(s, 'a hajó pedig méterenként három képsorral kerül lejjebb', 'a hajó pedig méterenként hat képsorral kerül lejjebb (a jobb szélen mélységskála, 5 m-enként számozva)')
        s = sub(s, 'a torony teteje kb. 7,4 m-rel feljebb van.', 'a periszkóptartó teteje 10,8 m-rel feljebb van.')
    else:
        s = sub(s, 'the boat moves down three picture rows per metre', 'the boat moves down six picture rows per metre (a depth scale on the right edge, numbered every 5 m)')
        s = sub(s, 'the top of the tower is about 7.4 m higher.', 'the top of the standards is 10.8 m higher.')
    # BUILD 83: the passing ship drawn in detail (his wish in the EP thread)
    if hu:
        s = sub(s, '<figure><img src="img/extship_hu.png" style="width:70%"><figcaption>Teherhajó halad el felettünk, a hajónk 19 m mélyen van: a jobb szélen a mélységskála.</figcaption></figure>', '<p>A hajó részletesen látszik: a víz alatt lemezsorok és illesztések, a vízvonalnál sötét sáv, a hajófenék oldalán a kölcsönhajlat-gerinc, hátul a kormánylapát és a forgó négyszárnyú csavar. A víz fölött a hajóablakok sora, az orrnál a horgonyláncnyílás és a horgony, fölötte a felépítmény típus szerint: teherhajón a középső hídház ablakokkal és mentőcsónakokkal, a kémény fekete sávval (menet közben füstöl), két árboc rakodódaruval és merevítőkötelekkel; tankhajón a híd elöl, a gépház és a kémény hátul, a fedélzeten járópalló; rombolón alacsony test, elöl a híd, két kémény, ágyúk, torpedócsövek és egy árboc; kórházhajón fehér test zöld sávval és vörös keresztekkel. Mélyebben a felépítmény teteje kicsúszik a kép tetején, mert a lépték valódi.</p>\n<figure class="half"><img src="img/extship_hu.png"> <img src="img/extdd_hu.png"><figcaption>Felettünk elhaladó teherhajó (balra) és romboló (jobbra), a hajónk 17 m mélyen; a jobb szélen a mélységskála.</figcaption></figure>')
    else:
        s = sub(s, '<figure><img src="img/extship_en.png" style="width:70%"><figcaption>A freighter passing over us, our boat at 19 m, the depth scale on the right.</figcaption></figure>', '<p>The ship is drawn in detail: under water the strakes and plate seams, a dark band at the waterline, the bilge keel along her side, the rudder and the turning four-bladed screw aft. Above the water a row of portholes, the hawse pipe and anchor at the bow, and above them the superstructure by type: a freighter has her bridge house amidships with windows and lifeboats, the funnel with its black top (smoking when under way), two masts with derricks and stays; a tanker her bridge forward and the engine house and funnel aft, with a catwalk along the deck; a destroyer a low hull, the bridge forward, two funnels, guns, torpedo tubes and a mast; a hospital ship a white hull with a green band and red crosses. When you are deeper the top of the superstructure goes out of the top of the picture, as the scale is true.</p>\n<figure class="half"><img src="img/extship_en.png"> <img src="img/extdd_en.png"><figcaption>A freighter (left) and a destroyer (right) passing over us, our boat at 17 m; the depth scale on the right.</figcaption></figure>')
    # BUILD 84: EP 247: top dot row every 1/64 circle, hydrophone detection ranges
    if hu:
        s = sub(s, 'A felső pontsor 45°-os osztás.', 'A felső pontsor osztása kb. 5,6° (a kör 1/64-e), és a nézettel együtt mozog.')
        s = sub(s, 'A gyors haladás zajos: lassan haladva nehezebb meghallani.</li>', 'A gyors haladás zajos: lassan haladva nehezebb meghallani. Víz alatt (15 m alatt, vagy behúzott periszkóppal) a kísérők hidrofonja kb. <b>350 m + 160 m minden csomód után</b> hall meg; ha már vadászik rád (aktív ASDIC), +700 m. Bekapcsolt mélységmérővel +2,5 km, viharban kevesebb, 80 m alatt a fele. Torpedókilövés után egy ideig 5 km-ről is tudják, hol vagy. A tapasztaltabb ellenség (a küldetés és a nehézség szerint) szintenként kb. 25%-kal messzebbről hall.</li>')
    else:
        s = sub(s, 'The row of dots at the top marks every 45°.', 'The row of dots at the top marks every 1/64 of the circle (about 5.6°) and moves with the view.')
        s = sub(s, 'Running fast is noisy: moving slowly makes you harder to hear.</li>', 'Running fast is noisy: moving slowly makes you harder to hear. Under water (below 15 m, or with the periscope down) the escorts\' hydrophones hear you from about <b>350 m + 160 m for every knot</b>; once one is hunting you (active ASDIC), +700 m. With the echo sounder on +2.5 km, less in a storm, half below 80 m. For a while after you fire a torpedo they know where you are from 5 km. A more skilled enemy (by mission and difficulty) hears about 25 % farther per level.</li>')
    # BUILD 86: EP 250: a neutral band round the ballast mark
    if hu:
        s = sub(s, 'ha a csík odáig ér, a hajó lebeg.', 'ha a csík vége a jelen van (a jel körüli, mindkét oldalon kb. 7 képpontnyi sávban), a hajó lebeg, és tartja a mélységét. (A valóságban ezt a finom kiegyensúlyozást a kiegyenlítő tankokkal a legénység végezte.)')
    else:
        s = sub(s, 'with the bar there, the boat hovers.', 'with the end of the bar on the mark (within about seven pixels either side), the boat hovers and holds her depth. (In reality the crew did this fine balancing with the trim tanks.)')
    # BUILD 88: the view direction on the cabin chart (his wish in the EP thread, EP 253)
    if hu:
        s = sub(s, '<td>fekete pont, rövid vonal a haladási irányba</td>', '<td>fekete pont, rövid vonal a haladási irányba; ha a hídon vagy a periszkóppal máshová nézel, szaggatott piros vonal mutatja, merre nézel (ez csak bekapcsolt TÉRKÉPJELÖLÉSEK-kel)</td>')
        s = sub(s, '<td>fekete pont, rövid irányvonallal</td>', '<td>fekete pont, rövid irányvonallal; szaggatott piros vonal: merre nézel (TÉRKÉPJELÖLÉSEK)</td>')
    else:
        s = sub(s, '<td>black dot, a short line along the course</td>', '<td>black dot, a short line along the course; when you look elsewhere from the bridge or through the periscope, a dashed red line shows where you are looking (only with CHART CONTACTS on)</td>')
        s = sub(s, '<td>black dot with a short heading line</td>', '<td>black dot with a short heading line; dashed red line: where you are looking (CHART CONTACTS)</td>')
    # BUILD 90: no torpedo lead mark in the gun and Lewis sights (his wish, EP 255)
    if hu:
        s = sub(s, 'A periszkópban egy kis sárga ▼ jel mutatja, hová kell célozni, hogy a torpedó eltalálja a hajót (10. fejezet).', 'A hídon és a periszkópban egy kis sárga ▼ jel mutatja, hová kell célozni, hogy a torpedó eltalálja a hajót (10. fejezet). A löveg- és a géppuska-irányzékban nincs ▼, mert onnan nem lehet torpedót lőni.')
        s = sub(s, '<li><b>Célpontváltás: <kbd>O</kbd>.</b>', '<li>A ▼ csak a hídon és a periszkópban látszik; a löveg- és a géppuska-irányzékban nincs, mert ott a <kbd>SPACE</kbd> a löveget, illetve a géppuskát süti el, torpedót onnan nem lehet indítani.</li>\n<li><b>Célpontváltás: <kbd>O</kbd>.</b>')
    else:
        s = sub(s, 'A small yellow ▼ mark in the periscope shows where to aim so that the torpedo hits the ship (chapter 10).', 'On the bridge and in the periscope a small yellow ▼ mark shows where to aim so that the torpedo hits the ship (chapter 10). The gun and machine-gun sights have no ▼, as no torpedo can be fired from there.')
        s = sub(s, '<li><b>Switching targets: <kbd>O</kbd>.</b>', '<li>The ▼ shows only on the bridge and in the periscope; the gun and machine-gun sights have none, as there <kbd>SPACE</kbd> fires the gun or the machine gun and no torpedo can be fired.</li>\n<li><b>Switching targets: <kbd>O</kbd>.</b>')
    # BUILD 92/93: plane comes from 12 km, alarm at once (EP 256/258); difficulty kept in THEDEEP.CFG
    if hu:
        s = sub(s, '(9 km-ről; 6 km-nél szól a riasztó', '(12 km-ről; a riasztó rögtön szól')
        s = sub(s, 'Repülőgépet vettünk észre 6 km-en belül;', 'Repülőgépet vettünk észre 12 km-en belül;')
        s = sub(s, 'jóval azelőtt, hogy szemmel (6 km) észrevennéd.', 'jóval azelőtt, hogy szemmel (12 km) észrevennéd.')
        s = sub(s, '(6 km-en belül, a riasztás után)', '(12 km-en belül, a riasztás után)')
        s = sub(s, 'Az átdefiniált billentyűk és a menü beállításai (nyelv, nehézség, irányítás, zene, segítségek).', 'Az átdefiniált billentyűk és a menü beállításai (nyelv, nehézség, irányítás, zene, segítségek). A nehézség is itt marad meg a következő indításra; nem a karrierbe vagy a játékállásba mentődik, hanem mindig a beállított szint érvényes.')
    else:
        s = sub(s, '(from 9 km; at 6 km the alarm sounds', '(from 12 km; the alarm sounds at once')
        s = sub(s, 'An aircraft spotted within 6 km;', 'An aircraft spotted within 12 km;')
        s = sub(s, 'long before you could spot it by eye (6 km).', 'long before you could spot it by eye (12 km).')
        s = sub(s, '(within 6 km, after the alarm)', '(within 12 km, after the alarm)')
        s = sub(s, 'Redefined keys and the menu settings (language, difficulty, controls, music, aids).', 'Redefined keys and the menu settings (language, difficulty, controls, music, aids). The difficulty is kept here for the next start too; it is not saved into the career or a saved game, the level set in the menu always applies.')
    # BUILD 93: every W tap floods (EP 258)
    if hu:
        s = sub(s, '<td>Ballaszt: elárasztás (merülés) / kifúvás sűrített levegővel (emelkedés)</td>', '<td>Ballaszt: elárasztás (merülés) / kifúvás sűrített levegővel (emelkedés). A <kbd>W</kbd> minden rövid lenyomása számít (kb. 1,6% vizet enged be), nyomva tartva folyamatosan áraszt, a gép sebességétől függetlenül.</td>')
    else:
        s = sub(s, '<td>Ballast: flood (dive) / blow with compressed air (surface)</td>', '<td>Ballast: flood (dive) / blow with compressed air (surface). Every short tap of <kbd>W</kbd> counts (it lets in about 1.6 % water); held down it floods steadily, whatever the speed of the computer.</td>')
    # BUILD 96: rain streaks drawn (like the EP and the Amiga)
    h = '<h3>Időjárás: hullámzás, borús ég, eső és köd</h3>' if hu else re.search(r'<h3>Weather[^<]*</h3>', s).group(0) if re.search(r'<h3>Weather[^<]*</h3>', s) else 'NOPE'
    i = s.find(h)
    if i < 0: print('NOT FOUND weather h3')
    else:
        j = s.find('</table>', i) + len('</table>')
        fig = ('\n<figure class="half"><img src="img/rain_hu.png"> <img src="img/rainn_hu.png"><figcaption>Eső a hídról nappal (balra) és éjjel (jobbra): rövid, ferde esőcsíkok, nappal világosszürkék, éjjel halványak.</figcaption></figure>' if hu else
               '\n<figure class="half"><img src="img/rain_en.png"> <img src="img/rainn_en.png"><figcaption>Rain from the bridge by day (left) and at night (right): short slanting streaks, light grey by day, dim at night.</figcaption></figure>')
        s = s[:j] + fig + s[j:]
    # BUILD 97: EP 263 "A KONVOJ KÍSÉRŐI" (they are not your escort)
    if hu:
        s = sub(s, 'a kísérő rombolók száma', 'az ellenséges konvoj kísérő rombolóinak száma (A KONVOJ KÍSÉRŐI; ezek nem a te kísérőid)')
    else:
        s = sub(s, 'the number of escorting destroyers', 'the number of destroyers escorting the enemy convoy (CONVOY ESCORTS; they are not escorting you)')
    # BUILD 98: EP 265 reconnaissance: no attack before the report
    if hu:
        s = sub(s, '<li><b>Felderítés:</b> találd meg a konvojt, és kövesd 6 km-en belül 15 percig.</li>',
                '<li><b>Felderítés:</b> találd meg a konvojt, és kövesd 6 km-en belül 15 percig. <b>Amíg a jelentés el nem megy, tilos támadni</b> (lásd lent, <b>Felderítés: támadás csak a jelentés után</b>).</li>')
        s = sub(s, '(felderítésben: <b>„KÖVESD A KONVOJT 6 KM-EN BELÜL!”</b>)', '(felderítésben: <b>„KÖVESD 6 KM-EN BELÜL, NE LŐJ!”</b>, mert a jelentésig tilos támadni)')
        rc = '<p><b>Felderítés: támadás csak a jelentés után.</b> A felderítő küldetésekben (3. Szemek a tengeren, 16. A flotta nyomában, 21. Vigorous hadművelet, és a véletlen felderítő küldetések) a főhadiszállásnak a konvoj útvonala kell. Egy elsietett támadás riadóztatná a konvojt: irányt váltana, és a jelentés hiábavaló lenne. Ezért a szabály: <b>amíg a jelentés el nem megy, nem szabad támadni</b>. Ha addig torpedód eltalál egy hajót, vagy elsüllyesztesz egyet (löveggel is), vagy a támadási jelre (rádió <kbd>2</kbd>) egy társhajó támad, a konvoj riadót fúj, és <b>a küldetés azonnal sikertelen</b>. A jelentés akkor megy el, amikor egy teherhajó összesen 15 játékpercig volt 6 km-en belül. Utána szabadon támadhatsz, az elsüllyesztett tonna is beszámít.</p>\n<p>A játék végig kiírja, hol tartasz:</p>\n<ul>\n<li>az eligazítás FELADAT lapján piros sor: „A JELENTÉSIG TILOS TÁMADNI!”;</li>\n<li>amikor meglátod a konvojt, az üzenetsoron: „FELADAT: KÖVESD 6 KM-EN BELÜL, NE LŐJ!”;</li>\n<li>az első percben, amikor egy teherhajó 6 km-en belül van: „KÖVESD 15 PERCIG, ADDIG TILOS TÁMADNI!”;</li>\n<li>a <kbd>H</kbd> lapon a feladat („KONVOJ 6 KM-EN BELÜL 15 PERCIG: KÖVESD!”), alatta pirossal „A JELENTÉS ELŐTT TILOS TÁMADNI!”, az ÁLLÁS sorban pedig az eltelt percek („3 / 15 PERC”);</li>\n<li>a 15. perc után előbb „FELADAT KÉSZ! VISSZA A KIKÖTŐBE!”, egy játékperccel később „JELENTÉS ELMENT! MOSTANTÓL TÁMADHATSZ.”, a <kbd>H</kbd> lapon pedig sárgán „JELENTÉS ELMENT: SZABAD TÁMADNI!”;</li>\n<li>ha túl korán támadtál: „TÁMADTÁL A JELENTÉS ELŐTT: KUDARC!”, majd a KÜLDETÉS SIKERTELEN lapon „TÁMADÁS A JELENTÉS ELŐTT”. A küldetés a <kbd>SPACE</kbd>-szel újrakezdhető.</li>\n</ul>\n'
        fg = ('<figure class="half"><img src="img/rcnord_hu.png"> <img src="img/rcnh1_hu.png"><figcaption>Felderítés. Balra: a 3. küldetés eligazítása, a FELADAT alatt pirossal „A JELENTÉSIG TILOS TÁMADNI!”. Jobbra: a <kbd>H</kbd> lap a jelentés előtt: „A JELENTÉS ELŐTT TILOS TÁMADNI!”, ÁLLÁS: 1 / 15 PERC.</figcaption></figure>\n'
              '<figure class="half"><img src="img/rcnmsg_hu.png"> <img src="img/rcnh2_hu.png"><figcaption>Balra: az első perc 6 km-en belül, alul „KÖVESD 15 PERCIG, ADDIG TILOS TÁMADNI!”. Jobbra: a jelentés után a <kbd>H</kbd> lapon sárgán „JELENTÉS ELMENT: SZABAD TÁMADNI!”.</figcaption></figure>\n'
              '<figure><img src="img/rcnfail_hu.png" style="width:50%"><figcaption>Támadás a jelentés előtt: a küldetés sikertelen.</figcaption></figure>\n')
        h = '<h3>Különleges küldetések</h3>'
    else:
        s = sub(s, '<li><b>Reconnaissance:</b> find the convoy and shadow it within 6 km for 15 minutes.</li>',
                '<li><b>Reconnaissance:</b> find the convoy and shadow it within 6 km for 15 minutes. <b>No attack until the report is sent</b> (see <b>Reconnaissance: attack only after the report</b> below).</li>')
        s = sub(s, '(in reconnaissance: <b>“SHADOW THE CONVOY WITHIN 6 KM!”</b>)', '(in reconnaissance: <b>“SHADOW WITHIN 6 KM, HOLD FIRE!”</b>, because there is no attacking before the report)')
        rc = '<p><b>Reconnaissance: attack only after the report.</b> In reconnaissance missions (3 Eyes At Sea, 16 Shadowing The Fleet, 21 Operation Vigorous, and random reconnaissance missions) HQ needs the convoy\'s route. A hasty attack would alarm the convoy: it would change course and the report would be worthless. So the rule is: <b>no attack until the report is sent</b>. If before that your torpedo hits a ship, you sink one (with the gun too), or a friendly boat attacks on your attack signal (radio <kbd>2</kbd>), the convoy raises the alarm and <b>the mission fails at once</b>. The report goes out when a merchant has been within 6 km for 15 game minutes in all. After that you may attack freely, and the tonnage you sink counts.</p>\n<p>The game tells you where you stand all the time:</p>\n<ul>\n<li>on the briefing\'s OBJECTIVE page a red line: "NO ATTACK BEFORE THE REPORT!";</li>\n<li>when you sight the convoy, the message line: "TASK: SHADOW WITHIN 6 KM, HOLD FIRE!";</li>\n<li>in the first minute with a merchant within 6 km: "SHADOW IT 15 MIN, NO ATTACK UNTIL THEN!";</li>\n<li>on the <kbd>H</kbd> page the task ("SHADOW THE CONVOY 15 MIN WITHIN 6 KM!"), under it in red "NO ATTACK BEFORE THE REPORT IS SENT!", and the minutes so far in the PROGRESS line ("3 / 15 MIN");</li>\n<li>after the 15th minute first "OBJECTIVE DONE! BACK TO HARBOUR!", one game minute later "REPORT SENT! YOU MAY ATTACK NOW.", and on the <kbd>H</kbd> page in yellow "REPORT SENT: YOU MAY ATTACK NOW!";</li>\n<li>if you attacked too early: "YOU ATTACKED BEFORE THE REPORT: FAILED!", then "ATTACK BEFORE THE REPORT" on the MISSION FAILED page. <kbd>SPACE</kbd> starts the mission again.</li>\n</ul>\n'
        fg = ('<figure class="half"><img src="img/rcnord_en.png"> <img src="img/rcnh1_en.png"><figcaption>Reconnaissance. Left: the briefing of mission 3, under the OBJECTIVE in red "NO ATTACK BEFORE THE REPORT!". Right: the <kbd>H</kbd> page before the report: "NO ATTACK BEFORE THE REPORT IS SENT!", PROGRESS: 1 / 15 MIN.</figcaption></figure>\n'
              '<figure class="half"><img src="img/rcnmsg_en.png"> <img src="img/rcnh2_en.png"><figcaption>Left: the first minute within 6 km, at the bottom "SHADOW IT 15 MIN, NO ATTACK UNTIL THEN!". Right: after the report the <kbd>H</kbd> page says in yellow "REPORT SENT: YOU MAY ATTACK NOW!".</figcaption></figure>\n'
              '<figure><img src="img/rcnfail_en.png" style="width:50%"><figcaption>An attack before the report: the mission has failed.</figcaption></figure>\n')
        h = re.search(r'<h3>Special missions</h3>|<h3>Special [^<]*</h3>', s)
        h = h.group(0) if h else 'NOPE'
    i = s.find(h)
    if i < 0: print('NOT FOUND special missions h3')
    else: s = s[:i] + rc + fg + s[i:]
    # BUILD 99: the radio log on the H page (EP wish: every radio message, newest first, paged)
    if hu:
        i = s.find('<p><b>Az utolsó konvojjelentés.</b>')
        rp = ('<p><b>Rádiónapló.</b> A rádióüzenetek csak rövid ideig látszanak az üzenetsoron. Hogy később is meglegyenek, a <kbd>H</kbd> lap alján, a RÁDIÓ: felirat alatt ott van <b>az összes rádióüzenet</b> a küldetés elejétől, az idejével együtt, <b>a legújabb legfelül</b>: a konvojjelentések („08:20 KONVOJ A KÖRZETBEN, IRÁNY 355°”), a felderítő gép jelentései, a társhajók és Málta üzenetei, a saját jelentésed és a támadási jel, a repülőgép-riasztások („SM.79 BOMBÁZÓ! GYORSMERÜLÉS?”) és a légitámadások hírei (bombák a kikötőre vagy egy társhajóra, elsüllyedt társhajó, visszaforduló hidroplán, a Force K lelőtte a gépet), valamint a bónuszfeladat. A napló a kiképzés <kbd>H</kbd> lapján is látszik. Ha nem fér ki egy lapra, a RÁDIÓ: sor jobb szélén az oldalszám látszik („1/3 ▲▼”), és a <kbd>▲</kbd> <kbd>▼</kbd> (vagy a <kbd>PgUp</kbd> <kbd>PgDn</kbd>) nyilakkal lapozhatsz. A napló a legutóbbi 32 üzenetet őrzi meg. Az irányokat a jelentés pillanatában mérték a hajódtól, és a konvoj azóta haladt; ha messzire mentél, igazítsd hozzá. A napló a játékállás mentésébe (<kbd>F1</kbd>) is bekerül; a korábbi mentések is betölthetők, azokban a napló üresen indul.</p>\n'
              '<figure><img src="img/radlog2_hu.png" style="width:60%"><figcaption>A rádiónapló második oldala (2/3), a <kbd>▼</kbd> lenyomása után: régebbi üzenetek.</figcaption></figure>')
    else:
        i = s.find('<p><b>The last convoy report.</b>')
        rp = ('<p><b>Radio log.</b> Radio messages are shown only briefly on the message line. So that you still have them later, the bottom of the <kbd>H</kbd> page lists <b>every radio message</b> since the start of the mission under RADIO:, with its time, <b>newest on top</b>: the convoy reports ("08:20 CONVOY IN THE AREA, BEARING 355°"), the recce plane reports, the messages of friendly boats and Malta, your own report and attack signal, the aircraft alarms ("SM.79 BOMBER! CRASH DIVE?") and the air raid news (bombs on the harbour or a friendly boat, a friendly boat sunk, a floatplane turning back, Force K shooting the plane down), and the bonus task. The log is shown on the <kbd>H</kbd> page in training too. If they do not fit on one page, the page number is shown at the right of the RADIO: line ("1/3 ▲▼"), and the <kbd>▲</kbd> <kbd>▼</kbd> arrows (or <kbd>PgUp</kbd> <kbd>PgDn</kbd>) turn the pages. The log keeps the last 32 messages. Bearings were taken from your boat at the time of each report, and the convoy has moved on since; if you have gone far, allow for it. The log is also kept in a saved game (<kbd>F1</kbd>); older saves still load, with an empty log.</p>\n'
              '<figure><img src="img/radlog2_en.png" style="width:60%"><figcaption>The second page of the radio log (2/3), after pressing <kbd>▼</kbd>: older messages.</figcaption></figure>')
    if i < 0: print('NOT FOUND last convoy report')
    else:
        j = s.find('</p>', i) + 4
        s = s[:i] + rp + s[j:]
    # BUILD 107: six in-mission tunes (EP 271)
    if hu:
        s = sub(s, '<td>A küldetés közbeni halk háttérdallam. Kikapcsolva', '<td>A küldetés közbeni halk háttérdallamok (hat váltakozó dallam, lásd a Zene bekezdést). Kikapcsolva')
        s = sub(s, 'küldetés közben halk, ismétlődő háttérdallam;', 'küldetés közben halk háttérdallamok: <b>hat különböző</b> (a régi őrjárati dallam, „Csendes mélység”, „Őrjárat-induló”, „Vadászat”, „Hajnal” és „Málta”), mindegyik saját hangszereléssel (vonósok, fuvola, rézfúvók, pizzicato nagybőgő, üstdob); minden küldetés a következővel indul, és egy dallam kétszeri lejátszása után küldetés közben is a következő jön;')
    else:
        s = sub(s, '<td>The quiet background theme during missions. When it is off', '<td>The quiet background tunes during missions (six tunes taking turns, see the Music paragraph). When it is off')
        s = sub(s, 'a quiet repeating theme during the mission;', 'quiet background tunes during the mission: <b>six different ones</b> (the old patrol tune, "Silent Depth", "Patrol March", "The Hunt", "Dawn" and "Malta"), each with its own instruments (strings, flute, brass, pizzicato double bass, timpani); every mission starts with the next one, and after a tune has played twice the next one follows during the mission too;')
    # BUILD 111: history scenes (EP 276), chapter 24
    import cine
    if hu:
        s = sub(s, '<br>23. Bónuszfeladatok és különleges kitüntetések\n', '<br>23. Bónuszfeladatok és különleges kitüntetések<br>24. Történelmi átvezetők\n')
        s = sub(s, '<tr><td>SZONÁRCSIPPANÁS: BE / KI</td>', '<tr><td>TÖRTÉNELEM: BE / KI</td><td>A karrier nyolc rajzolt, mozgó történelmi jelenete (1., 6., 11. ... 31. küldetés előtt és a 35. után, 24. fejezet). Kikapcsolva nem jönnek; az ELŐREHALADÁS → TÖRTÉNELEM pontban így is újranézhetők.</td></tr>\n<tr><td>SZONÁRCSIPPANÁS: BE / KI</td>')
        s = sub(s, '<b>ZUBBONYOM</b> (a karrier egyenruhája a rangjelzéssel és a kitüntetésekkel, induló zenével) és <b>VISSZA</b>.', '<b>ZUBBONYOM</b> (a karrier egyenruhája a rangjelzéssel és a kitüntetésekkel, induló zenével), <b>TÖRTÉNELEM</b> (a már elért történelmi jelenetek újranézése, 24. fejezet) és <b>VISSZA</b>.')
    else:
        s = sub(s, '<br>23. Bonus tasks and special decorations\n', '<br>23. Bonus tasks and special decorations<br>24. History scenes\n')
        s = sub(s, '<tr><td>SONAR PING: ON / OFF</td>', '<tr><td>HISTORY: ON / OFF</td><td>The eight drawn, animated history scenes of the career (before missions 1, 6, 11 ... 31 and after 35, chapter 24). When off they do not play; PROGRESS → HISTORY still replays them.</td></tr>\n<tr><td>SONAR PING: ON / OFF</td>')
        s = sub(s, '<b>MY UNIFORM</b> (the career\'s uniform with the rank lace and the decorations, to a march) and <b>BACK</b>.', '<b>MY UNIFORM</b> (the career\'s uniform with the rank lace and the decorations, to a march), <b>HISTORY</b> (replay the history scenes reached so far, chapter 24) and <b>BACK</b>.')
    # BUILD 127: EP 286: goal number on the H page, no target frames once the objective is done
    if hu:
        s = sub(s, 'tankeres küldetésben csak a tartályhajók, hadihajós küldetésben a kísérők.\n', 'tankeres küldetésben csak a tartályhajók, hadihajós küldetésben a kísérők. Hogy hányat kell elsüllyeszteni, azt a <kbd>H</kbd> lap első sora írja ki (például „SÜLLYESSZ EL KÍSÉRŐ HADIHAJÓT: 1”). Ha a fő feladat teljesült, a megmaradt hajókról lekerül a célpontkeret a TAB térképen és a térképasztalon is; a rád vadászó hajó piros gyűrűje megmarad. Ha bónuszfeladat jön, a kihirdetése után a hozzá tartozó hajók kapnak keretet (az 5., 12., 27. és 33. küldetésben a kísérők, a 7.-ben a kereskedelmi hajók, a 9.-ben az olasz tengeralattjáró, a 20.-ban minden ellenséges hajó; a 17., 23. és 30. küldetésben nincs jelölhető hajó), és a keret lekerül, amint a bónusz teljesült. Egy hajó már a végzetes találatkor beszámít a feladatba, nem csak amikor elmerült; a „KERESD MEG A KONVOJT” szakasz pedig véget ér, amint a konvoj bármelyik hajóját látod, hallod, vagy rád vadászik 9 km-en belül.\n')
    else:
        s = sub(s, 'in tanker missions only the tankers, in warship missions the escorts.\n', 'in tanker missions only the tankers, in warship missions the escorts. How many you have to sink is on the first line of the <kbd>H</kbd> page (for example "SINK ESCORTING WARSHIPS: 1"). Once the main objective is done, the remaining ships lose the target frame on the TAB chart and on the chart table; the red ring of a ship hunting you stays. When a bonus task comes, after it is announced the ships it is about get the frame (the escorts in missions 5, 12, 27 and 33, the merchant ships in mission 7, the Italian submarine in mission 9, every enemy ship in mission 20; missions 17, 23 and 30 have no ship to mark), and the frame goes once the bonus is done. A ship counts towards the objective from the fatal hit, not only once she is gone; and the "FIND THE CONVOY" phase ends as soon as any ship of the convoy is seen, heard or hunting you within 9 km.\n')
    # BUILD 133: own damage in the outside view, screw noise (his wishes 2026-12-23, rules shared with the EP)
    if hu: s = sub(s, '<h3>A radar (Y): Type 291W</h3>', '<h3>Sérülések a külső nézetben</h3>\n<p>A <kbd>D</kbd> lap hat része a hajó oldalán, a maga helyén látszik: hátul a tat (kormány, csavarok), utána a géptér, középen a torony, előtte az akkumulátortér, elöl az orr; a nyomásálló test sérülései az egész hosszon. <b>75 % alatt</b> horpadások és lekopott festék, <b>50 % alatt</b> tépett szélű lyuk: víz alatt buborék száll fel belőle, a felszínen vékony füst. <b>25 % alatt</b> nagy lyuk, és lemezek hiányoznak a körvonalból: az orr csonkká válik, a torony teteje leszakad, a kormány cafatokban lóg, a sérült csavar rövidebb és billeg. Javításkor ugyanezeken a határokon tűnnek el a nyomok.</p>\n<figure class="half"><img src="img/dmg1_hu.png"> <img src="img/dmg2_hu.png"><figcaption>Balra: 55-70 %, horpadások és kopott festék. Jobbra: 30-45 %, tépett lyukak, a felszín felett vékony füsttel.</figcaption></figure>\n<figure class="half"><img src="img/dmg3_hu.png"> <img src="img/dmg4_hu.png"><figcaption>Balra: ugyanez 24 m-en, a lyukakból buborék száll fel. Jobbra: orr, torony és tat 25 % alatt, hiányzó lemezekkel.</figcaption></figure>\n<h3>Csavarzaj a mélyben</h3>\n<p>Merülve (a gerinc 6 m-nél mélyebben) hidrofon nélkül is hallod a hajócsavarokat, minden víz alatti nézetben, a hidrofonon is, időgyorsítás közben is (a teljes képernyős lapokon nem). A legközelebbi mozgó hajót hallod 1500 m-en belül: ellenséget, szövetségest, teherhajót és kórházhajót is, tengeralattjárót nem; álló vagy süllyedő hajónak nincs csavarzaja. A hang lineárisan erősödik: közvetlenül fölötted 100 %, 1500 m-en kb. 18 %, és onnan szól, ahol a hajó van (balról, jobbról vagy középről, mint az ASDIC-csipogás). A kísérők, rombolók és a cirkáló csavarja gyors, sziszegő suhogás, másodpercenként a sebességük harmadának megfelelő ütemmel (24 csomónál 8); a teher-, tartály- és kórházhajóé lassú, mély dübörgés, a sebesség negyedével (8 csomónál 2). Így a hangból is tudod, mi jár feletted, és milyen gyorsan.</p>\n' + '<h3>A radar (Y): Type 291W</h3>')
    else: s = sub(s, '<h3>The radar (Y): Type 291W</h3>', '<h3>Damage in the outside view</h3>\n<p>The six sections of the <kbd>D</kbd> page show on the side of the boat, each in its own place: aft the stern (rudder, screws), then the engine room, the tower in the middle, the battery room forward of it, the bow at the front; damage to the pressure hull along the whole length. <b>Below 75 %</b> dents and scraped paint, <b>below 50 %</b> a hole with torn edges: under water bubbles rise from it, on the surface a thin smoke. <b>Below 25 %</b> a big hole and plates missing from the outline: the bow is eaten away, the top of the tower torn off, the rudder hangs in shreds, the damaged screw is shorter and wobbles. Repair takes the marks back at the same limits.</p>\n<figure class="half"><img src="img/dmg1_en.png"> <img src="img/dmg2_en.png"><figcaption>Left: 55-70 %, dents and scraped paint. Right: 30-45 %, torn holes with a thin smoke above the water.</figcaption></figure>\n<figure class="half"><img src="img/dmg3_en.png"> <img src="img/dmg4_en.png"><figcaption>Left: the same at 24 m, bubbles rising from the holes. Right: bow, tower and stern below 25 %, with plates missing.</figcaption></figure>\n<h3>Screw noise from the deep</h3>\n<p>Submerged (keel deeper than 6 m) you hear the screws without the hydrophone, in every underwater view, the hydrophone too, also with time warp (not on the full-screen pages). You hear the nearest moving ship within 1500 m: enemy, ally, merchant and hospital ship too, submarines not; a ship that is stopped or sinking makes no screw noise. The sound grows linearly: 100 % right above you, about 18 % at 1500 m, and it comes from where the ship is (left, right or centre, like the ASDIC pings). The screws of escorts, destroyers and the cruiser are a fast, hissing swish, beating a third of their speed in knots per second (8 at 24 knots); merchants, tankers and the hospital ship a slow, deep thud, a quarter of their speed (2 at 8 knots). So the sound tells you what is passing over you, and how fast.</p>\n' + '<h3>The radar (Y): Type 291W</h3>')
    if hu: s = sub(s, '<tr><td><b>Halk, egyenletes zümmögés</b></td>', '<tr><td><b>Suhogó, sziszegő vagy mély, dübörgő ütemes zaj</b> (merülve, a hajó irányából)</td><td>Egy <b>hajó csavarja</b> 1500 m-en belül (lásd „Csavarzaj a mélyben” a Nézetek és a térkép fejezetben): gyors, sziszegő = kísérő, romboló vagy cirkáló; lassú, mély = teher-, tartály- vagy kórházhajó. Minél közelebb van, annál hangosabb; az ütem a sebességével gyorsul.</td></tr>\n<tr><td><b>Halk, egyenletes zümmögés</b></td>')
    else: s = sub(s, '<tr><td><b>Quiet, steady hum</b></td>', '<tr><td><b>A swishing, hissing or deep, thudding beat</b> (submerged, from the ship\'s side)</td><td>A <b>ship\'s screws</b> within 1500 m (see "Screw noise from the deep" in the Views and the chart chapter): fast and hissing = escort, destroyer or cruiser; slow and deep = merchant, tanker or hospital ship. The nearer, the louder; the beat quickens with her speed.</td></tr>\n<tr><td><b>Quiet, steady hum</b></td>')
    s = sub(s, '</body>', cine.chapter(hu) + '</body>')
    return s
