"""Ship recognition: a section at the end of chapter 13 (his wish 2026-12-25: "a hajófelismerő
könyv a kézikönyv egy fejezete lehetne ... miért nem azt a részt bővítjük?").  Structure as the
EP manual (BUILD 297); pictures, ranges and marks measured on the PC (docs/shots.py rc_*)."""

CSS = ('figure.quad img { width: 49%; } table.recog td { vertical-align: middle; } '
       'table.recog img { width: 100%; border: none; } p.cap { font-size: 90%; }')

T = {'merchant': 1, 'tanker': 2, 'destroyer': 3, 'torpboat': 4, 'esub': 9, 'hospital': 8, 'cruiser': 6, 'dido': 10, 'allydd': 7, 'allysub': 5, 'schooner': 11}

HU_ROWS = [
    ('merchant', '<b>Teherhajó</b><br>a felépítmény és az alacsony, vastag kémény <b>középen</b>; elöl és hátul egy-egy árboc <b>rakodódarukkal</b>, magasra húzott orr.', '4200–5700 BRT', '1', '8', '3,6 km'),
    ('tanker', '<b>Tartályhajó</b><br>a kémény és a gépház-felépítmény <b>egészen hátul</b>, középen kis hídsziget; köztük és elöl hosszú, <b>alacsony fedélzet</b> futóhíddal. Rakodódaru nincs.', '7800–9300 BRT', '2 sekély vagy 1 mély', '8', '4,2 km'),
    ('destroyer', '<b>Romboló</b><br><b>egy vastag kémény</b> a hajó közepén, előtte magas, lépcsős híd <b>kereszt alakú árboccal</b>; elöl és hátul lövegek. Hosszú, alacsony test.', '1700 t', '1 (csak sekély)', '5', '2,6 km'),
    ('torpboat', '<b>Torpedónaszád</b><br>a romboló kicsinyített mása: ugyanaz az elrendezés, de <b>kétharmad akkora</b>, a teste laposabb.', '700 t', '1 (csak sekély)', '3', '1,7 km'),
    ('esub', '<b>Olasz tengeralattjáró (felszínen)</b><br>vékony, sötét test a vízen, középen a <b>torony</b> periszkóppal, a toronytól az orrig és a farig pontozott <b>drótkötél</b>.', '900 t', '1 (csak a felszínen)', '3', '1,6 km'),
    ('schooner', '<b>Vitorlás szkúner</b><br>kicsi, alacsony test, <b>két árboc nagy vitorlákkal</b>, kémény nincs. Ha az orrfedélzeten löveg látszik: <b>csapdahajó</b>, visszalő (27. fejezet).', '100–300 BRT', '– (alatta fut el)', '3 (csapdahajó 4)', '1,2 km'),
    ('hospital', '<b>Kórházhajó – TILOS!</b><br><b>fehér</b>, magas utasszállító, oldalán <b>zöld sáv</b> piros keresztekkel, kereszt a kéményen is. Éjjel ki van világítva.', '–', '<b>ne lőj!</b>', '–', '4,6 km'),
    ('cruiser', '<b>Force K cirkáló (1943-ig)</b><br>nagy test, <b>két ferde kémény</b>, előttük tömbszerű híd, elöl és hátul lövegtornyok.', '–', 'saját', '–', '4,4 km'),
    ('dido', '<b>Force K cirkáló (1943-tól)</b><br>ugyanakkora, de a két kémény <b>egyenes</b>, a hídon magas árboc.', '–', 'saját', '–', '4,4 km'),
    ('allydd', '<b>Brit romboló</b><br>egy kémény, a híd felett <b>egyenes rúdárboc</b> (az olaszé kereszt alakú), a test hosszabb és egyenes vonalú.', '–', 'saját', '–', '2,9 km'),
    ('allysub', '<b>Társ tengeralattjáró</b><br>szinte <b>ugyanolyan</b>, mint az olasz: a toronyból két vékony árboc áll ki. A térképen homokszínű gyűrű jelöli.', '–', 'saját', '–', '1,6 km'),
]
EN_ROWS = [
    ('merchant', '<b>Merchant</b><br>superstructure and a low, thick funnel <b>amidships</b>; a mast with <b>derricks</b> fore and aft, a raised bow.', '4200–5700 GRT', '1', '8', '3.6 km'),
    ('tanker', '<b>Tanker</b><br>funnel and engine house <b>right aft</b>, a small bridge island amidships; long, <b>low decks</b> with a catwalk between them and forward. No derricks.', '7800–9300 GRT', '2 shallow or 1 deep', '8', '4.2 km'),
    ('destroyer', '<b>Destroyer</b><br><b>one thick funnel</b> amidships, ahead of it a tall stepped bridge with a <b>cross-shaped mast</b>; guns fore and aft. Long, low hull.', '1700 t', '1 (shallow only)', '5', '2.6 km'),
    ('torpboat', '<b>Torpedo boat</b><br>a scaled-down destroyer: the same layout, but <b>two thirds the size</b>, with a flatter hull.', '700 t', '1 (shallow only)', '3', '1.7 km'),
    ('esub', '<b>Italian submarine (surfaced)</b><br>a thin dark hull on the water, the <b>conning tower</b> with the periscope amidships, a dotted <b>jumping wire</b> from the tower to bow and stern.', '900 t', '1 (surfaced only)', '3', '1.6 km'),
    ('schooner', '<b>Sailing schooner</b><br>a small, low hull, <b>two masts with big sails</b>, no funnel. A gun on her foredeck: a <b>Q-ship</b> that fires back (chapter 27).', '100–300 GRT', '– (they run under)', '3 (Q-ship 4)', '1.2 km'),
    ('hospital', '<b>Hospital ship – DO NOT FIRE!</b><br>a <b>white</b>, tall liner with a <b>green band</b> and red crosses on her side, a cross on the funnel too. Lit up at night.', '–', '<b>hold fire!</b>', '–', '4.6 km'),
    ('cruiser', '<b>Force K cruiser (until 1943)</b><br>a big hull, <b>two raked funnels</b>, a blocky bridge ahead of them, turrets fore and aft.', '–', 'own side', '–', '4.4 km'),
    ('dido', '<b>Force K cruiser (from 1943)</b><br>the same size, but both funnels <b>upright</b> and a tall mast on the bridge.', '–', 'own side', '–', '4.4 km'),
    ('allydd', '<b>British destroyer</b><br>one funnel, a <b>plain pole mast</b> above the bridge (the Italian one is cross-shaped), a longer, straight-lined hull.', '–', 'own side', '–', '2.9 km'),
    ('allysub', '<b>Companion submarine</b><br>almost <b>the same</b> as the Italian: two thin masts stand up from the tower. The chart marks her with a sand ring.', '–', 'own side', '–', '1.6 km'),
]

def body(hu):
    L = 'hu' if hu else 'en'
    img = lambda n: '<img src="img/rc_%s_%s.png">' % (n, L)
    rows = HU_ROWS if hu else EN_ROWS
    hdr = (('Körvonal', 'Erről ismered fel', 'Méret', 'Torpedó', 'Löveg-találat', 'Betölti a szálat') if hu else
           ('Outline', 'How to tell her', 'Size', 'Torpedoes', 'Gun hits', 'Fills the line at'))
    t = '<table class="recog"><tr>' + ''.join('<th style="width:%s">%s</th>' % (w, h) for w, h in zip(('27%', '33%', '11%', '11%', '8%', '10%'), hdr)) + '</tr>\n'
    for n, txt, size, tp, gun, rng in rows:
        t += '<tr><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td><td>%s</td></tr>\n' % (img('id_' + n), txt, size, tp, gun, rng)
    t += '</table>\n'
    quad = lambda names, cap: '<figure class="quad">' + ' '.join(img(n) for n in names) + '<figcaption>%s</figcaption></figure>\n' % cap
    if hu:
        return ('<h3>Hajófelismerő könyv</h3>\n'
                '<p><b>A valóságban.</b> A brit tengeralattjárókon ott volt a hajófelismerő könyv: a parancsnok a periszkópban látott körvonalat ezzel azonosította, és innen vette a hajó hosszát és árbocmagasságát is a távolság becsléséhez. Csak másodpercei voltak rá, mert a felemelt periszkópot észrevehették. Ebben a részben ugyanezt kapod a játék hajóihoz.</p>\n'
                '<p><b>Így ismerd fel, sorrendben:</b></p>\n<ol>\n'
                '<li><b>Fehér-e?</b> A fehér, zöld sávos, piros keresztes hajó kórházhajó: hagyd békén.</li>\n'
                '<li><b>Hol a kémény?</b> Egészen hátul: tartályhajó. Középen, nagy felépítményen, daruk között: teherhajó. Középen, keskeny, alacsony testen, lövegek között: hadihajó.</li>\n'
                '<li><b>Mi van a fedélzeten?</b> Rakodódaruk: teherhajó. Hosszú, üres fedélzet: tartályhajó. Lövegek: hadihajó.</li>\n'
                '<li><b>Hány kémény?</b> Kettő: a Force K cirkálója, tehát barát. Egy: romboló vagy torpedónaszád (vagy a brit romboló: nézd meg az árbocot).</li>\n'
                '<li><b>Mekkora?</b> A torpedónaszád ugyanakkora távolságból kétharmad akkora, mint a romboló.</li>\n</ol>\n'
                + t +
                '<p class="cap">Minden kép 2,5 km-ről, X4 nagyítással, oldalról készült, ezért a méretek összevethetők. <b>Torpedó, löveg:</b> ennyi találat süllyeszti el. <b>Betölti a szálat:</b> oldalról nézve ilyen messziről ér a hajó a periszkóp vízszintes célzóvonalának bal végétől a jobb végéig (X4).</p>\n'
                '<p>A saját torpedóid a brit hajókon áthaladnak, és a célzási segéd ▼ jele sem áll rájuk; a térképen a barátokat homokszínű gyűrű jelöli (22. fejezet).</p>\n'
                '<h4>Milyen messze van?</h4>\n'
                '<p>A periszkóp vízszintes célzóvonala (a látóhatáron, a függőleges vonal két oldalán) X4 nagyításban mérőléc. Ha a hajót oldalról látod, a táblázat utolsó oszlopa megmondja, milyen messziről ér végig rajta. Innen egyszerű arány: ha csak a <b>felét</b> tölti ki, <b>kétszer</b> olyan messze van, ha a negyedét, négyszer. Egy teherhajó tehát 3,6 km-en végigér a vonalon, 7,2 km-en a feléig. A torpedó 4,5 km-t fut, de 1–2 km-ről lőve sokkal biztosabb.</p>\n'
                + quad(['dist_1', 'dist_2', 'dist_4', 'dist_6'], 'Ugyanaz a teherhajó 1, 2, 4 és 6 km-ről, X4 nagyítással.') +
                '<h4>Merre megy?</h4>\n'
                '<p>Az számít, mekkora szögben látod a hajót. <b>Oldalról</b> a leghosszabb: ilyenkor a legkönnyebb eltalálni. Ha <b>feléd vagy tőled</b> megy, összenyomódik, és a torpedó könnyen elmegy mellette. A romboló és a torpedónaszád ilyenkor rád fordult: merülj. Hogy merre az orra, a felépítményből látod: a tartályhajó kéménye mindig <b>hátul</b> van, a hadihajókon a magas híd a kémény <b>előtt</b>, a teherhajón az orr magasabb a farnál.</p>\n'
                + quad(['ang_merchant_0', 'ang_merchant_30', 'ang_merchant_60', 'ang_merchant_90', 'ang_destroyer_0', 'ang_destroyer_30', 'ang_destroyer_60', 'ang_destroyer_90'],
                       'Teherhajó (fent) és romboló (lent) 2,5 km-ről: szemből (0°), 30°, 60° és oldalról (90°).') +
                '<p>A torpedóelemzés (25. fejezet) SZÖG oszlopa ugyanezt a szöget adja meg minden lövésedhez.</p>\n'
                '<h4>Éjjel</h4>\n'
                '<p>Éjjel csak a körvonal marad, sötéten a sötétkék ég előtt, a felépítményen néhány halvány ablakkal. A kémény helye és a daruk ilyenkor is elárulják a típust. A kórházhajó ki van világítva.</p>\n'
                + quad(['night_merchant', 'night_tanker', 'night_destroyer', 'night_hospital'], 'Éjjel, 2,5 km-ről: teherhajó, tartályhajó, romboló és a kivilágított kórházhajó.') +
                '<h4>Könnyű összetéveszteni</h4>\n'
                '<table><tr><th style="width:34%">Pár</th><th>A különbség</th></tr>\n'
                '<tr><td>Teherhajó és tartályhajó</td><td>Középen a kémény, daruk vannak rajta: teherhajó. Hátul a kémény, üres a fedélzet: tartályhajó, két sekély torpedó kell neki.</td></tr>\n'
                '<tr><td>Olasz és brit romboló</td><td>Az olasz árboca kereszt alakú, a britté egyenes rúd. A brit a Force K cirkálójával együtt fut ki.</td></tr>\n'
                '<tr><td>Közeli torpedónaszád és távoli romboló</td><td>A naszád teste laposabb. Hasonlítsd a mellette haladó teherhajóhoz: a romboló kétharmada a teherhajónak, a naszád nem sokkal több a felénél.</td></tr>\n'
                '<tr><td>A két Force K cirkáló</td><td>Mindkettő barát. 1943-ig ferde, utána egyenes kéménnyel jár.</td></tr>\n'
                '<tr><td>Olasz és társ tengeralattjáró</td><td>A körvonaluk majdnem egyforma. Nézd meg a teljes térképen (<kbd>TAB</kbd>), és figyeld a ▼ jelet: szövetségesre sosem áll rá.</td></tr></table>\n')
    return ('<h3>Ship recognition book</h3>\n'
            '<p><b>In reality.</b> British submarines carried a ship recognition book: the captain matched the outline he saw in the periscope against it, and took the ship\'s length and mast height from it to judge the range. He had only seconds, because a raised periscope could be spotted. This section gives you the same for the ships of the game.</p>\n'
            '<p><b>Tell them apart in this order:</b></p>\n<ol>\n'
            '<li><b>Is she white?</b> A white ship with a green band and red crosses is a hospital ship: leave her alone.</li>\n'
            '<li><b>Where is the funnel?</b> Right aft: a tanker. Amidships on a big superstructure between derricks: a merchant. Amidships on a narrow, low hull between guns: a warship.</li>\n'
            '<li><b>What is on deck?</b> Derricks: a merchant. A long, empty deck: a tanker. Guns: a warship.</li>\n'
            '<li><b>How many funnels?</b> Two: the Force K cruiser, a friend. One: a destroyer or torpedo boat (or the British destroyer: look at the mast).</li>\n'
            '<li><b>How big?</b> At the same range a torpedo boat is two thirds the size of a destroyer.</li>\n</ol>\n'
            + t +
            '<p class="cap">All pictures from 2.5 km, X4 zoom, side-on, so the sizes compare. <b>Torpedoes, gun hits:</b> this many hits sink her. <b>Fills the line at:</b> seen side-on, from this range the ship reaches from the left end of the periscope\'s horizontal aiming line to the right end (X4).</p>\n'
            '<p>Your own torpedoes pass through British ships, and the aiming aid\'s ▼ never marks them; the chart shows friends with a sand ring (chapter 22).</p>\n'
            '<h4>How far is she?</h4>\n'
            '<p>The periscope\'s horizontal aiming line (on the horizon, either side of the vertical line) is a ruler at X4. Seen side-on, the last column of the table gives the range at which the ship spans it. From there it is a simple ratio: if she fills only <b>half</b> of it, she is <b>twice</b> as far; a quarter, four times. A merchant spans the line at 3.6 km, half of it at 7.2 km. A torpedo runs 4.5 km, but from 1-2 km it is far surer.</p>\n'
            + quad(['dist_1', 'dist_2', 'dist_4', 'dist_6'], 'The same merchant from 1, 2, 4 and 6 km, X4 zoom.') +
            '<h4>Which way is she going?</h4>\n'
            '<p>What matters is the angle you see her at. <b>Side-on</b> she is longest: the easiest to hit. Coming <b>towards you or going away</b> she is squeezed and a torpedo easily misses. A destroyer or torpedo boat seen like that has turned towards you: dive. Her superstructure shows which way her bow points: a tanker\'s funnel is always <b>aft</b>, on warships the tall bridge is <b>ahead</b> of the funnel, and a merchant\'s bow stands higher than her stern.</p>\n'
            + quad(['ang_merchant_0', 'ang_merchant_30', 'ang_merchant_60', 'ang_merchant_90', 'ang_destroyer_0', 'ang_destroyer_30', 'ang_destroyer_60', 'ang_destroyer_90'],
                   'Merchant (top) and destroyer (bottom) from 2.5 km: bow-on (0°), 30°, 60° and side-on (90°).') +
            '<p>The ANGLE column of the torpedo analysis (chapter 25) gives the same angle for each of your shots.</p>\n'
            '<h4>At night</h4>\n'
            '<p>At night only the outline is left, dark against the dark blue sky, with a few faint windows in the superstructure. The funnel\'s place and the derricks still give the type away. The hospital ship is lit up.</p>\n'
            + quad(['night_merchant', 'night_tanker', 'night_destroyer', 'night_hospital'], 'At night from 2.5 km: merchant, tanker, destroyer and the lit hospital ship.') +
            '<h4>Easily mistaken</h4>\n'
            '<table><tr><th style="width:34%">Pair</th><th>The difference</th></tr>\n'
            '<tr><td>Merchant and tanker</td><td>Funnel amidships and derricks: a merchant. Funnel aft and an empty deck: a tanker, which needs two shallow torpedoes.</td></tr>\n'
            '<tr><td>Italian and British destroyer</td><td>The Italian mast is cross-shaped, the British one a plain pole. The British destroyer sails with the Force K cruiser.</td></tr>\n'
            '<tr><td>A near torpedo boat and a far destroyer</td><td>The torpedo boat\'s hull is flatter. Compare her with a merchant beside her: a destroyer is two thirds of the merchant, a torpedo boat not much more than half.</td></tr>\n'
            '<tr><td>The two Force K cruisers</td><td>Both are friends. Until 1943 she has raked funnels, after that upright ones.</td></tr>\n'
            '<tr><td>Italian and companion submarine</td><td>Their outlines are nearly the same. Check the full chart (<kbd>TAB</kbd>) and watch the ▼: it never marks a friend.</td></tr></table>\n')

def apply(s, hu, sub):
    s = sub(s, '</style>', CSS + '\n</style>')
    return sub(s, '<h2 class="brk">14. ', body(hu) + '<h2 class="brk">14. ')

def images():
    n = ['id_' + k for k in T] + ['dist_%d' % d for d in (1, 2, 4, 6)]
    n += ['ang_%s_%d' % (s, a) for s in ('merchant', 'destroyer') for a in (0, 30, 60, 90)]
    n += ['night_' + k for k in ('merchant', 'tanker', 'destroyer', 'hospital')]
    return ['rc_' + k for k in n]
