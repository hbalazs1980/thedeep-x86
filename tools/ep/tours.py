# Tutorial tours (exec'd from gen.py): the first time a view appears in the
# tutorial, the game freezes and shows its parts one by one: a blinking XOR
# frame around the part and a short text.  Engine: src/tourc.asm (overlay,
# loaded over tx_block), stub/trigger: src/tour.asm.
# Per tour: frame segment (0 = both view buffers), text segment (0 = both view
# buffers), text box (x byte, y, width bytes, height), title colour, line
# colour, footer (HU, EN), max line length, units.
# Unit: frame (x byte, width bytes, y, height; width 0 = no frame),
# title (HU, EN), lines [(HU, EN), ...].
SEG_PN_ = 0xFD
VIEWBOX = (0, 22, 80, 104)       # text over the view (panel tour)
PANBOX = (0, 0, 80, 104)         # text over the panel (view tours)
CHARTBOX = (0, 96, 48, 96)       # text over the lower chart (chart tour)
FOOT = ('. SPACE: TOVÁBB   ESC: KIHAGY', '. SPACE: NEXT   ESC: SKIP')
FOOT_S = ('. SPACE TOVÁBB', '. SPACE: NEXT')
LABEL_ROW = (0, 80, 9, 13)

TOURS = [
 # 0: the cabin panel (start of the tutorial, bridge view)
 (SEG_PN_, 0, VIEWBOX, 2, 1, FOOT, 38, [
  ((0, 14, 0, 64), ('MÉLYSÉGMÉRŐ', 'DEPTH GAUGE'), [
    ('A GERINC MÉLYSÉGE (FELSZÍNEN 4 M),', 'KEEL DEPTH (4 M ON THE SURFACE);'),
    ('0-250 M-IG; A PONTOS ÉRTÉK ALATTA', 'BELOW IT THE EXACT VALUE'),
    ('AZ ABLAKBAN MÉTERBEN. 100 M-TŐL PIROS:', 'IN METRES. RED FROM 100 M: THE HULL'),
    ('ITT MÁR SÉRÜL A HAJÓTEST, 150 M ALATT', 'IS DAMAGED THERE AND IMPLODES BELOW'),
    ('ÖSSZEROPPAN. PERISZKÓPMÉLYSÉG: 14 M.', '150 M. PERISCOPE DEPTH: 14 M.')]),
  ((14, 14, 0, 64), ('SEBESSÉGMÉRŐ', 'SPEED GAUGE'), [
    ('A SEBESSÉG CSOMÓBAN (0-20), ALATTA', 'SPEED IN KNOTS (0-20), THE EXACT'),
    ('A PONTOS ÉRTÉK. A FELSZÍNEN KB. 11,', 'VALUE BELOW. ABOUT 11 KN SURFACED,'),
    ('VÍZ ALATT KB. 9 CSOMÓ A LEGTÖBB.', 'ABOUT 9 KN SUBMERGED AT MOST.')]),
  ((28, 14, 0, 64), ('IRÁNYTŰ', 'COMPASS'), [
    ('A MUTATÓ A HAJÓ ORRIRÁNYA, A PIROS', 'THE NEEDLE IS THE BOAT\'S HEADING,'),
    ('HÁROMSZÖG AZ ÉSZAK. ALATTA FOKBAN:', 'THE RED TRIANGLE IS NORTH. BELOW IN'),
    ('0 = ÉSZAK, 90 = KELET, 180 = DÉL.', 'DEGREES: 0 NORTH, 90 EAST, 180 SOUTH.'),
    ('KORMÁNY: ◄ ► NYILAK.', 'RUDDER: ◄ ► ARROWS.')]),
  ((42, 14, 0, 64), ('GÉPTÁVÍRÓ', 'ENGINE TELEGRAPH'), [
    ('A GÉPPARANCS: PIROS = HÁTRA, 0 ÁLLJ,', 'ENGINE ORDER: RED = ASTERN, 0 STOP,'),
    ('1 LASSÚ, 2 FÉL, 3 TELJES. ALATTA A', '1 SLOW, 2 HALF, 3 FULL. ITS NAME IS'),
    ('NEVE OLVASHATÓ. Q: ELŐRE, A: HÁTRA.', 'SHOWN BELOW. Q: AHEAD, A: BACK.')]),
  ((0, 28, 64, 24), ('AKKU, LEVEGŐ, OXIGÉN', 'BATTERY, AIR, OXYGEN'), [
    ('AKKU: A VILLANYMOTOR ÁRAMA, A DÍZEL', 'BATT: POWER FOR THE ELECTRIC MOTOR,'),
    ('TÖLTI A FELSZÍNEN. LEVEGŐ: SŰRÍTETT', 'THE DIESEL CHARGES IT. AIR: COMPRESSED'),
    ('LEVEGŐ A KIFÚVÁSHOZ. OXIGÉN: A LEGÉNY-', 'AIR TO BLOW THE TANKS. OXYGEN: FOR'),
    ('SÉGNEK, A FELSZÍNEN FRISSÜL.', 'THE CREW, RENEWED ON THE SURFACE.')]),
  ((28, 28, 64, 24), ('OLAJ, BALLASZT, SÉRÜLÉS', 'FUEL, BALLAST, DAMAGE'), [
    ('OLAJ: DÍZELÜZEMANYAG. BALLASZT: VÍZ A', 'FUEL: DIESEL OIL. BALLAST: WATER IN'),
    ('BALLASZTTARTÁLYOKBAN (TÖBB = NEHEZEBB,', 'THE BALLAST TANKS (MORE = HEAVIER,'),
    ('MERÜL). SÉRÜL.: A SÉRÜLÉS MÉRTÉKE.', 'SHE DIVES). DAMAGE: HOW BADLY HIT.'),
    ('KEVÉS VAGY SOK: PIROSRA VÁLT.', 'LOW OR HIGH: THE TUBE TURNS RED.')]),
  ((0, 22, 88, 8), ('TORPEDÓK', 'TORPEDOES'), [
    ('A 4 ORRCSŐ LÁMPÁJA: SÁRGA TÖLTVE,', 'THE 4 BOW TUBES: YELLOW LOADED,'),
    ('PIROS TÖLT, SÖTÉT ÜRES. UTÁNA A FUTÁSI', 'RED RELOADING, DARK EMPTY. THEN THE'),
    ('MÉLYSÉG (S/M) ÉS A TARTALÉKOK SZÁMA.', 'RUNNING DEPTH (S/D) AND THE RESERVE.'),
    ('SPACE: TORPEDÓ, F: MÉLYSÉG.', 'SPACE: FIRE, F: DEPTH.')]),
  ((24, 32, 88, 8), ('KORMÁNY ÉS IDŐ', 'RUDDER AND TIME'), [
    ('KORM: A KORMÁNY ÁLLÁSA, ◄◄ BALRA,', 'HELM: THE RUDDER, ◄◄ LEFT, ►► RIGHT.'),
    ('►► JOBBRA. IDŐ: AZ IDŐGYORSÍTÁS', 'TIME: THE TIME WARP (X1 ... X32),'),
    ('(X1 ... X32), A T BILLENTYŰ VÁLTJA.', 'THE T KEY CHANGES IT.')]),
  ((0, 58, 96, 8), ('MOTOR ÉS GÉPEK', 'ENGINES AND MACHINES'), [
    ('DÍZEL / VILL: MELYIK MOTOR MEGY (E).', 'DIESEL / ELEC: WHICH MOTOR RUNS (E).'),
    ('A DÍZEL CSAK A FELSZÍNEN MEGY! KOMPR:', 'THE DIESEL ONLY RUNS ON THE SURFACE!'),
    ('KOMPRESSZOR (C). PERI: A PERISZKÓP', 'COMPR: COMPRESSOR (C). PERI: THE'),
    ('FENT VAN (P).', 'PERISCOPE IS UP (P).')]),
  ((56, 24, 0, 104), ('TÉRKÉPASZTAL', 'CHART TABLE'), [
    ('KÖZÉPEN A HAJÓD, PIROS AZ ELLENSÉG,', 'YOUR BOAT IN THE CENTRE, RED: ENEMY,'),
    ('KERETBEN A CÉLPONT, ZÖLDESSZÜRKE A', 'FRAMED: TARGET, GREY-GREEN: FRIENDLY.'),
    ('TÁRS. ALUL A LÉPTÉK: 3 / 12 KM /', 'BELOW: THE SCALE, 3 / 12 KM / WHOLE'),
    ('TELJES (M). TAB: NAGY TÉRKÉP.', 'AREA (M). TAB: FULL CHART.')]),
  ((0, 0, 0, 0), ('ÜZENETSOR ÉS ÁLLAPOTSOR', 'MESSAGE LINE AND STATUS LINE'), [
    ('A LEGALSÓ SOR AZ ÜZENETSOR: JELENTÉSEK', 'THE BOTTOM LINE: REPORTS, RADIO AND'),
    ('ÉS A KÖVETKEZŐ FELADAT. A LEGFELSŐ SOR', 'THE NEXT TASK. THE TOP LINE: DAY,'),
    ('A NAP, AZ IDŐ ÉS A SÜLLYESZTETT', 'TIME AND TONNAGE SUNK. H: TASK AND'),
    ('TONNA. H: FELADAT ÉS TIPP, K: GOMBOK.', 'HINT, K: KEYS.')]),
 ]),
 # 1: the bridge view
 (0, SEG_PN_, PANBOX, 3, 2, FOOT, 38, [
  (LABEL_ROW, ('A NÉZET FELIRATAI', 'THE VIEW LABELS'), [
    ('HÍD: A FELSZÍNEN A HÍDRÓL NÉZEL.', 'BRIDGE: YOU LOOK FROM THE BRIDGE.'),
    ('KÖZÉPEN A NÉZÉSI IRÁNY FOKBAN, JOBBRA', 'CENTRE: WHERE YOU LOOK, IN DEGREES;'),
    ('A NAGYÍTÁS (X1 / X4, N). A FELSŐ', 'RIGHT: ZOOM (X1 / X4, N). THE DOTS'),
    ('PONTSOR 45 FOKONKÉNTI OSZTÁS.', 'ABOVE MARK EVERY 45 DEGREES.')]),
  ((0, 80, 38, 30), ('LÁTÓHATÁR', 'HORIZON'), [
    ('ITT LÁTOD A HAJÓKAT, A PARTOT, A', 'HERE YOU SEE SHIPS, THE COAST, THE'),
    ('VILÁGÍTÓTORNYOKAT. AZ ÉG ÉS A TENGER', 'LIGHTHOUSES. THE SKY AND SEA CHANGE'),
    ('SZÍNE A NAPSZAKKAL VÁLTOZIK.', 'COLOUR WITH THE TIME OF DAY.')]),
  ((38, 4, 20, 100), ('CÉLVONAL', 'AIMING LINE'), [
    ('ELŐRE NÉZVE AZ ORR: A TORPEDÓ IRÁNYA.', 'AHEAD IT IS THE BOW: THE TORPEDO WAY.'),
    ('Z / X: KÖRBENÉZÉS A HAJÓ FORDÍTÁSA', 'Z / X: LOOK ROUND WITHOUT TURNING'),
    ('NÉLKÜL, R: ÚJRA ELŐRE.', 'THE BOAT, R: AHEAD AGAIN.'),
    ('B: BINOKULÁR (4-SZERES).', 'B: BINOCULARS (4X).')]),
  ((0, 80, 119, 9), ('A HÍD MELLVÉDJE', 'BRIDGE SCREEN'), [
    ('A TORONY ELEJE: EBBŐL TUDOD, HOGY A', 'THE FRONT OF THE TOWER: YOU ARE ON'),
    ('HÍDON ÁLLSZ. V: KÜLSŐ NÉZET.', 'THE BRIDGE. V: OUTSIDE VIEW.')]),
 ]),
 # 2: binoculars
 (0, SEG_PN_, PANBOX, 3, 2, FOOT, 38, [
  ((10, 60, 20, 100), ('BINOKULÁR', 'BINOCULARS'), [
    ('4-SZERES NAGYÍTÁS A HÍDRÓL (AZ IGAZI', '4X MAGNIFICATION FROM THE BRIDGE (THE'),
    ('7X50-ES VOLT). CSAK A FELSZÍNEN!', 'REAL ONE WAS 7X50). SURFACE ONLY!'),
    ('Z / X: FORGATÁS, R: ELŐRE, B: LE.', 'Z / X: TURN, R: AHEAD, B: DOWN.')]),
  (LABEL_ROW, ('IRÁNY', 'BEARING'), [
    ('A NÉZÉSI IRÁNY FOKBAN: ÍGY TUDOD', 'WHERE YOU LOOK, IN DEGREES: READ THE'),
    ('LEOLVASNI, MERRE VAN A HAJÓ.', 'BEARING OF A SHIP HERE.')]),
 ]),
 # 3: full chart
 (SEG_PN_, SEG_PN_, CHARTBOX, 3, 2, FOOT_S, 23, [
  ((0, 49, 0, 96), ('TELJES TÉRKÉP', 'FULL CHART'), [
    ('FEHÉR FOLT: A HAJÓD,', 'WHITE BLOB: YOUR BOAT,'),
    ('PIROS: ELLENSÉG, FEHÉR', 'RED: ENEMY, WHITE BOX:'),
    ('KERET: CÉLPONT, HOMOK-', 'TARGET, SAND RING:'),
    ('GYŰRŰ: TÁRS. FEHÉR ÜRES', 'FRIENDLY, EMPTY WHITE'),
    ('NÉGYZET: ŐRJÁRATI PONT.', 'SQUARE: PATROL POINT.'),
    ('TERÜLET 64, RÁCS 8 KM.', 'AREA 64, GRID 8 KM.')]),
  ((50, 30, 0, 102), ('IRÁNYTŰ', 'COMPASS'), [
    ('A TŰ A HAJÓ ORRIRÁNYA.', 'NEEDLE: YOUR HEADING.'),
    ('É = ÉSZAK, FELÜL.', 'N = NORTH, AT THE TOP.')]),
  ((53, 27, 103, 41), ('ADATOK', 'DATA'), [
    ('NAGYÍTÁS, IDŐ ÉS IDŐ-', 'ZOOM, TIME AND TIME'),
    ('GYORSÍTÁS, SEBESSÉG,', 'WARP, SPEED, DEPTH,'),
    ('MÉLYSÉG, IRÁNY.', 'HEADING.')]),
  ((53, 27, 151, 41), ('TÉRKÉP GOMBJAI', 'CHART KEYS'), [
    ('NYILAK: MOZGATÁS.', 'ARROWS: SCROLL.'),
    ('O / I / U: SAJÁT HAJÓ,', 'O / I / U: OWN BOAT,'),
    ('CÉLPONT, TÁRS. ENTER:', 'TARGET, FRIENDLY.'),
    ('KÖZÉPRE ÉS KÖVETI.', 'ENTER: CENTRE + FOLLOW.')]),
  ((0, 80, 192, 8), ('NAGYÍTÁS ÉS VISSZA', 'ZOOM IN AND OUT'), [
    ('N: X1 ► X2 ► X4 ► X1,', 'N: X1 ► X2 ► X4 ► X1,'),
    ('X4 UTÁN VISSZA AZ EGÉSZ', 'AFTER X4 BACK TO THE'),
    ('TERÜLETRE. T: IDŐGYOR-', 'WHOLE AREA. T: TIME'),
    ('SÍTÁS, TAB/ESC: VISSZA.', 'WARP, TAB/ESC: BACK.')]),
 ]),
 # 4: outside view
 (0, SEG_PN_, PANBOX, 3, 2, FOOT, 38, [
  ((0, 30, 2, 12), ('KÜLSŐ NÉZET', 'OUTSIDE VIEW'), [
    ('A HAJÓT OLDALRÓL LÁTOD, MELLETTE A', 'YOU SEE THE BOAT FROM THE SIDE, WITH'),
    ('MÉLYSÉG MÉTERBEN. V: VISSZA.', 'THE DEPTH IN METRES. V: BACK.')]),
  ((0, 80, 49, 6), ('VÍZFELSZÍN', 'SURFACE'), [
    ('A FEHÉR VONAL A VÍZ SZÍNE. MERÜLÉSKOR', 'THE WHITE LINE IS THE SURFACE. WHEN'),
    ('A HAJÓ LESÜLLYED ALÁ, 22 M ALATT A', 'YOU DIVE THE BOAT SINKS BELOW IT;'),
    ('KÉP KÖVETI, ÉS A VÍZ SÖTÉTEDIK.', 'BELOW 22 M THE PICTURE FOLLOWS HER.')]),
  ((10, 12, 40, 24), ('CSAVARVÍZ', 'PROPELLER WASH'), [
    ('A HAB A GÉPTÁVÍRÓTÓL FÜGG: ÁLLJ-NÁL', 'THE FOAM DEPENDS ON THE TELEGRAPH:'),
    ('NINCS, TELJES-NÉL HOSSZÚ CSÍK.', 'NONE AT STOP, A LONG TRAIL AT FULL.')]),
 ]),
 # 5: periscope
 (0, SEG_PN_, PANBOX, 3, 2, FOOT, 38, [
  (LABEL_ROW, ('PERISZKÓP', 'PERISCOPE'), [
    ('PERISZKÓPMÉLYSÉGBEN (14 M FÖLÖTT),', 'AT PERISCOPE DEPTH (ABOVE 14 M)'),
    ('FELEMELT PERISZKÓPPAL. A FELIRATBAN A', 'WITH THE PERISCOPE UP. THE LABEL SHOWS'),
    ('NÉZÉSI IRÁNY, A MÉLYSÉG ÉS A NAGYÍTÁS.', 'BEARING, DEPTH AND ZOOM.')]),
  ((25, 30, 50, 12), ('CÉLKERESZT', 'CROSSHAIR'), [
    ('A VÍZSZINTES VONALAK A HORIZONT, A', 'THE SIDE LINES MARK THE HORIZON, THE'),
    ('FÜGGŐLEGES (R: ELŐRE) AZ ORR. N: X4,', 'UPRIGHT ONE (R: AHEAD) THE BOW.'),
    ('Z / X: FORGATÁS, P: LE (ÉSZREVEHETŐ!).', 'N: X4, Z / X: TURN, P: DOWN.')]),
 ]),
 # 6: hydrophone
 (0, SEG_PN_, PANBOX, 3, 2, FOOT, 38, [
  (LABEL_ROW, ('HIDROFON', 'HYDROPHONE'), [
    ('VÍZ ALATT CSAK HALLASZ, NEM LÁTSZ.', 'UNDER WATER YOU HEAR, YOU CANNOT SEE.'),
    ('JOBBRA A PILLANATNYI MÉLYSÉG.', 'RIGHT: THE CURRENT DEPTH.')]),
  ((0, 80, 26, 78), ('CSÍKOK', 'BARS'), [
    ('MINDEN CSÍK EGY HAJÓ: MAGASABB =', 'EACH BAR IS A SHIP: TALLER = CLOSER.'),
    ('KÖZELEBB. ZÖLD: TEHERHAJÓ, FÉNYES:', 'GREEN: MERCHANT, BRIGHT: DESTROYER.'),
    ('ROMBOLÓ. 9 KM-EN TÚL CSEND.', 'NOTHING BEYOND 9 KM.')]),
  ((36, 8, 95, 17), ('KÖZÉPSŐ JEL ÉS SKÁLA', 'CENTRE MARK AND SCALE'), [
    ('KÖZÉPEN AZ ORRIRÁNYOD, A JELEK', 'CENTRE: YOUR HEADING, MARKS EVERY'),
    ('45 FOKONKÉNT, A SZÉLEKEN HÁTUL.', '45 DEGREES, ASTERN AT THE EDGES.')]),
 ]),
]

# the panel tour is too long for one overlay: split in two (0 chains into 1)
_p = TOURS[0]
TOURS[0:1] = [_p[:7] + (_p[7][:6],), _p[:7] + (_p[7][6:],)]
_FIRST = {1: 7}

def _tour_bins():
    for tid, (fseg, tseg, box, tc, lc, foot, maxl, units) in enumerate(TOURS):
        for li, lang in enumerate(('hu', 'en')):
            b = [fseg, tseg] + list(box) + [tc, lc, _FIRST.get(tid, 1)]
            b += enc(foot[li]) + [0]
            for frame, title, lines in units:
                b += list(frame)
                assert len(title[li]) <= maxl, (tid, title[li])
                b += enc(title[li]) + [0]
                for l in lines:
                    assert len(l[li]) <= maxl, (tid, len(l[li]), l[li])
                    b += enc(l[li]) + [0]
                b += [0]
            b += [0xFF]
            wbin('tour%d_%s.bin' % (tid, lang), b)
            yield len(b)
TOUR_MAX = max(_tour_bins())
w('tours.inc', ['TOUR_MAX equ %d' % TOUR_MAX])
