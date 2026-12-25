"""Chapter 28: what changed, features by version (his wish 2026-12-25 "A kezikonyvbe keruljon egy verzionkenti funkciolista").
Same layout as the EP and Amiga manuals: last chapter, a table, newest on top, the PC's own BUILD numbers
(build id = commit count), small builds of a day joined into one row, player-visible features and important fixes only."""

# (builds, date, [(hu, en), ...])
ROWS = [
    ('203–206', '2026. 12. 25.', [
        ('Minden felettünk elhaladó hajó a saját, periszkópból és a hajófelismerő könyvből ismert képével látszik a külső nézetben, a felszínen járó tengeralattjárók is; a nagy hajók kicsit kisebbek, hogy kémény és árboc beférjen, a süllyedő hajó elmerül (7.)', 'Every ship passing over us shows in the outside view with her own picture, the one from the periscope and the ship book, submarines on the surface too; big ships a little smaller so funnel and masts fit, a sinking ship goes down (7)'),
    ]),
    ('201–202', '2026. 12. 25.', [
        ('A felettünk elhaladó szkúner saját rajzot kap a külső nézetben: fatest, tőkesúly, árbocok, vitorlák (7.)', 'A schooner passing over us has a picture of her own in the outside view: wooden hull, keel, masts, sails (7)'),
    ]),
    ('199–200', '2026. 12. 25.', [
        ('A teljesített különleges bevetés a listán marad, halványan, de nem választható ki újra (4.)', 'A completed special operation stays on the list, dimmed, but cannot be chosen again (4)'),
    ]),
    ('197–198', '2026. 12. 25.', [
        ('A különleges bevetések a KARRIER FOLYTATÁSA alá kerültek: következő karrierküldetés, különleges bevetések, vissza (3., 4.)', 'The special operations moved under CONTINUE CAREER: next career mission, special operations, back (3, 4)'),
    ]),
    ('195–196', '2026. 12. 25.', [
        ('A zubbony ujján a rangcsíkok nem lógnak túl az ujj szélén, egyik rangnál sem', 'The rank lace no longer sticks out past the edge of the jacket sleeve, at any rank'),
    ]),
    ('189–194', '2026. 12. 25.', [
        ('TORPEDÓHIBÁK: BE / KI kapcsoló a beállításokban (alapból BE); feleannyi csütörtök és elkóborolt torpedó (3., 10.)', 'TORPEDO FAULTS: ON / OFF switch in the settings (ON by default); half as many duds and torpedoes running wild (3, 10)'),
        ('Elkóborolt torpedó: kb. 250 m után piros jelzés, csengő, X1 idő, sor a rádiónaplóban, homokszínű jel a térképen (10.)', 'Torpedo running wild: after about 250 m a red message, the bell, time at X1, a line in the radio log, a sand-coloured mark on the chart (10)'),
    ]),
    ('184–188', '2026. 12. 25.', [
        ('Különleges bevetések: hat önálló küldetés futó karrier mellett: fényképezés periszkópon át, aknarakás, emberi torpedók, rajtaütés a háló mögötti kikötőben (4.)', 'Special operations: six missions of their own beside a running career: periscope photography, minelaying, human torpedoes, a raid on a harbour behind its net (4)'),
        ('Saját kitüntetések a zubbony jobb mellén, pánt a másodikért, arany tengeralattjáró mind a hatért; tőr a kalózlobogón (4.)', 'Decorations of their own on the right breast of the jacket, a bar for the second, the gold submarine for all six; a dagger on the Jolly Roger (4)'),
        ('A zubbony lapján a sorok nem csúsznak egymásra', 'The lines of the jacket page no longer run into each other'),
    ]),
    ('183', '2026. 12. 25.', [
        ('Gyorsabb felhős ég a periszkópban X4 nagyításnál: felhős időben kb. 17 %-kal több kép másodpercenként', 'Faster cloudy sky in the periscope at X4: about 17 % more pictures a second in cloudy weather'),
    ]),
    ('179–180', '2026. 12. 25.', [
        ('Újság: új főcímek két sor hírrel, letisztult számtáblázat, hirdetmény, ahol nincs mérleg (27.)', 'Newspaper: new headlines with two lines of story, a cleaner table of figures, a notice where there is no balance (27)'),
        ('A csapdahajó első lövése 8–16 másodperccel a leleplezés után jön (27.)', 'The Q-ship fires her first shot 8–16 seconds after unmasking (27)'),
        ('A 7., 10., 13., 19. és 24. küldetés eligazítása nem mondja meg a kísérők számát, mert a mérleg változtathat rajta (27.)', 'The briefings of missions 7, 10, 13, 19 and 24 do not give the number of escorts, as the balance can change it (27)'),
        ('A szkúner és a parti üteg rajza a hajós fejezetben az Enterprise 128-as kézikönyvével azonos (13.)', 'The schooner and shore battery drawings in the ships chapter match the Enterprise 128 manual (13)'),
    ]),
    ('171–177', '2026. 12. 25.', [
        ('Vitorlás szkúnerek és álcázott, visszalövő csapdahajók (13., 27.)', 'Sailing schooners and disguised Q-ships that fire back (13, 27)'),
        ('Nehéz fokozaton a kísérők párban vadásznak: az egyik hallgatózik, a másik csendben támad (27.)', 'On hard, escorts hunt in pairs: one listens, the other attacks silently (27)'),
        ('Utánpótlás-mérleg a karrierben: a sikereid szerint több vagy kevesebb kísérő jön (27.)', 'Supply balance in the career: your successes decide how many escorts come (27)'),
        ('Újságcímlap a küldetés után, korabeli sajtófotóval (27.)', 'Newspaper front page after a mission, with a period press photo (27)'),
        ('A parti üteg új, részletes rajza; a szkúner és az üteg a hajós fejezetben (13.)', 'New detailed shore battery picture; schooner and battery in the ships chapter (13)'),
        ('Ez a verziónkénti lista (28.)', 'This list of features by version (28)'),
    ]),
    ('164–170', '2026. 12. 25.', [
        ('Torpedóirányzó a 8, 9, 0 billentyűkkel (26.)', 'Torpedo director on keys 8, 9, 0 (26)'),
        ('Parti célpontok: viaduktok, üzemanyagraktár, éjszakai vonatok, parti üteg (26.)', 'Coast targets: viaducts, fuel depot, night trains, shore battery (26)'),
        ('Fenékre fekvés: csendben a tengerfenéken (26.)', 'Lying on the bottom: silent on the seabed (26)'),
        ('Tapasztalt legénység: gyorsabb újratöltés, javítás, jobb hidrofon a karrier előrehaladtával (26.)', 'Experienced crew: faster reload and repair, better hydrophone as the career goes on (26)'),
    ]),
    ('160–163', '2026. 12. 25.', [
        ('Torpedóelemzés a visszajátszás után, találati arány a kalózlobogón (25.)', 'Torpedo analysis after the replay, hit rate on the Jolly Roger (25)'),
        ('Hajófelismerő rész a hajós fejezetben (13.)', 'Ship recognition section in the ships chapter (13)'),
        ('Javítás: üres útvonal nem rontja el a mentést', 'Fix: an empty route no longer spoils a save'),
    ]),
    ('156–159', '2026. 12. 25.', [
        ('Változó időjárás küldetés közben (17.)', 'Changing weather during a mission (17)'),
    ]),
    ('149–155', '2026. 12. 24.', [
        ('Az őrjárat visszajátszása a térképen (25.)', 'Replay of the patrol on the chart (25)'),
        ('Négybetűs küldetéskód a véletlen küldetésekhez (25.)', 'Four-letter code for random missions (25)'),
        ('Kalózlobogóm a HALADÁS menüben (25.)', 'My Jolly Roger in the PROGRESS menu (25)'),
        ('Rádióüzenet a bónusz teljesüléséről és a konvoj eltűnéséről', 'Radio messages when a bonus is done and when the convoy is gone'),
        ('Fekete éjszakai tenger sötétkék ég alatt (17.)', 'Black night sea under a dark blue sky (17)'),
    ]),
    ('142–148', '2026. 12. 24.', [
        ('Mélységi teszt: a leckékben nem lehet kifogyni a fegyverből', 'Deep test: you cannot run out of weapons in the lessons'),
        ('Hibaoldal, ha a mentés nem sikerül; célszám a 18. küldetésben', 'Error page when a save fails; goal number in mission 18'),
        ('Az eső csak az ég és a tenger előtt esik', 'Rain falls only in front of the sky and the sea'),
    ]),
    ('123–141', '2026. 12. 23.', [
        ('Egyfájlos DOS-telepítő: INSTALL.EXE (2.)', 'One-file DOS installer: INSTALL.EXE (2)'),
        ('Valódi világítótornyok saját fényjellel éjszaka (22.)', 'Real lighthouses with their own light character at night (22)'),
        ('Célszám a H lapon; a bónuszhajók célpontkeretet kapnak (23.)', 'Goal number on the H page; bonus ships get target frames (23)'),
        ('A végzetesen talált hajó azonnal beszámít', 'A fatally hit ship counts at once'),
        ('Közeli hajó csavarzaja víz alatt (20.); saját sérülések a külső nézetben (11.)', 'Screw noise of a nearby ship under water (20); own damage in the outside view (11)'),
        ('A torpedó robbanása és a tűz a valódi becsapódási ponton', 'Torpedo explosion and fire at the real impact point'),
    ]),
    ('111–122', '2026. 12. 23.', [
        ('Nyolc animált történelmi átvezető a karrierben (24.)', 'Eight animated history scenes in the career (24)'),
        ('Éjszakai légitámadás a kikötőre: helyben maradó, elhalványuló robbanások', 'Night air raid on the harbour: bursts stay in place and fade'),
        ('Mélységi teszt javításai', 'Deep test fixes'),
    ]),
    ('105–110', '2026. 12. 23.', [
        ('Hat küldetészene, felváltva (20.)', 'Six mission tunes in turn (20)'),
        ('A rádiónapló a légiriasztásokat is megőrzi', 'The radio log also keeps the air raid alarms'),
        ('Nincs mélységvándorlás hullámzásban; időkorlát a fő feladat előtt is', 'No depth drift in a swell; time limit before the objective too'),
        ('A kísérős bónusznál a korábban elsüllyesztett kísérő is számít (23.)', 'Escorts sunk earlier count for escort bonus tasks (23)'),
    ]),
    ('91–104', '2026. 12. 22.', [
        ('Rádiónapló a H lapon (8.)', 'Radio log on the H page (8)'),
        ('Időgyorsítás körbe: X32 után X1 (17.)', 'Time warp goes round: X1 after X32 (17)'),
        ('A repülőgépek 12 km-ről jönnek, azonnali riasztás', 'Aircraft come from 12 km, alarm at once'),
        ('Semleges ballasztsáv a piros jel körül; eső a hídon és a periszkópban', 'Neutral ballast band round the red mark; rain on the bridge and in the periscope'),
        ('A küldetés a kikötéskor azonnal véget ér', 'A mission ends as soon as you are docked'),
    ]),
    ('72–90', '2026. 12. 21.', [
        ('A torpedó mindig az orr irányába indul (10.); HALADÁS menü', 'The torpedo always leaves along the bow (10); PROGRESS menu'),
        ('A Grand Harbour méretarányos látképe', 'Grand Harbour skyline to scale'),
        ('Távcső két átfedő körben; acélkék hajnali tenger', 'Binoculars in two overlapping circles; steel-blue dawn sea'),
        ('Felettünk elhaladó hajó a külső nézetben; az O vált célpontot', 'A ship passing over us in the outside view; O changes target'),
        ('Nézési irány a kabin térképasztalán', 'View direction on the cabin chart table'),
    ]),
    ('62–71', '2026. 12. 21.', [
        ('Tíz bónuszfeladat és hat különleges kitüntetés (23.)', 'Ten bonus tasks and six special decorations (23)'),
        ('A kitüntetések az egyenruhán, külön sorokban', 'Decorations on the uniform in their own rows'),
        ('Új karrier csak megerősítés után', 'A new career only after a confirmation'),
    ]),
    ('39–61', '2026. 12. 19–20.', [
        ('AZ EGYENRUHÁM menüpont; mentett játékok és karrier almenü; háromlapos beállítások (3.)', 'MY UNIFORM menu item; saved games and career submenu; three-page settings (3)'),
        ('Saját és ellenséges torpedók a térképeken (7., 22.)', 'Own and enemy torpedoes on the charts (7, 22)'),
        ('Sérült torpedótér: több rendellenes torpedó', 'Damaged torpedo room: more erratic torpedoes'),
        ('Automatikus karriermentés győzelem után; kikötő-távolság a hídon', 'Automatic career save after a win; dock distance on the bridge'),
        ('Részletes felhők; KARRIER FOLYTATÁSA a főmenü tetején', 'Detailed clouds; CONTINUE CAREER on top of the main menu'),
    ]),
    ('32–38', '2026. 12. 19.', [
        ('Minta CONFIG.SYS és AUTOEXEC.BAT AWE64-hez (2.)', 'Sample CONFIG.SYS and AUTOEXEC.BAT for the AWE64 (2)'),
        ('25-ször gyorsabb térkép; 8 MB memóriában is elfér', 'Chart 25 times faster; fits in 8 MB of memory'),
        ('Gazdagabb zenekar', 'Richer orchestra'),
    ]),
    ('1–31', '2026. 12. 18.', [
        ('Az első PC-s változat: 640×480-as, 256 színű VESA-grafika, SB16/AWE64 hang', 'The first PC version: 640×480 VESA graphics in 256 colours, SB16/AWE64 sound'),
        ('Híd, periszkóp, kabin, hidrofon, radar, TAB térkép, külső nézet', 'Bridge, periscope, cabin, hydrophone, radar, TAB chart, outside view'),
        ('Repülőgépek, szövetséges egységek és rádió, eligazító tiszt', 'Aircraft, allied units and radio, briefing officer'),
        ('Karrier, tíz lecke, véletlen küldetés, joystick, kézikönyv', 'Career, ten lessons, random mission, joystick, manual'),
    ]),
]

def apply(s, hu, sub):
    if hu:
        return sub(s, '27. Szkúnerek, rombolópárok, utánpótlás-mérleg, újság\n', '27. Szkúnerek, rombolópárok, utánpótlás-mérleg, újság<br>28. Mi változott? Funkciók verziónként\n')
    return sub(s, '27. Schooners, escorts in pairs, supply balance, newspaper\n', '27. Schooners, escorts in pairs, supply balance, newspaper<br>28. What changed? Features by version\n')

def chapter(hu):
    rows = []
    for b, d, items in ROWS:
        if not hu:
            d = d.replace('2026. 12. ', 'Dec ').replace('.', '') + ', 2026'
        li = ''.join('<li>%s</li>' % (h if hu else e) for h, e in items)
        rows.append('<tr><td><b>BUILD %s</b><br>%s</td><td><ul style="margin:0">%s</ul></td></tr>' % (b, d, li))
    if hu:
        head = '''<h2 class="brk">28. Mi változott? Funkciók verziónként</h2>
<p>A PC-s változat kiadásai, a legújabb van felül. Egy nap kisebb kiadásai egy sorban állnak; a táblázat a játékban látható újdonságokat és a fontosabb javításokat sorolja. A szám a tétel végén a fejezet, ahol bővebben olvashatsz róla. A BUILD szám a nyitókép jobb felső sarkában látszik. Az Enterprise 128-as és az Amiga-változat saját számozást használ.</p>
<table><tr><th style="width:20%">Verzió</th><th>Új funkciók</th></tr>'''
    else:
        head = '''<h2 class="brk">28. What changed? Features by version</h2>
<p>The releases of the PC version, newest on top. Smaller releases of a day share one row; the table lists what you can see in the game and the more important fixes. The number after an item is the chapter that tells more. The BUILD number is shown at the top right of the opening picture. The Enterprise 128 and Amiga versions have their own numbering.</p>
<table><tr><th style="width:20%">Version</th><th>New features</th></tr>'''
    return head + '\n'.join(rows) + '</table>\n'
