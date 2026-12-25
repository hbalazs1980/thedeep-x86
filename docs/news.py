"""Manual chapter 25: patrol replay, mission code, Jolly Roger, two radio messages
(his wishes 2026-12-24; rules shared with the Enterprise 128 and the Amiga)."""

def apply(s, hu, sub):
    # BUILD 154: black night sea (EP 294)
    if hu:
        s = sub(s, '<p>Az <b>éjszakai küldetéseket</b>', '<p><b>Éjszakai tenger.</b> 21:30 és 4:30 között a tenger fekete, felette sötétkék az ég: így a látóhatár jól kivehető, és a hajók sötét sziluettként rajzolódnak ki az ég előtt. 21:00-kor és 4:30-kor félúton jár az átmenet. A csillagok, a Hold, a parti fények, a világítótornyok, a tüzek és a kivilágított kórházhajó ugyanúgy látszanak, mint eddig; világítólövedék fényében és éjszakai ködben a régi színek maradnak.</p>\n<figure class="half"><img src="img/bsea_hu.png"> <img src="img/bsea2_hu.png"><figcaption>Balra: 21:00, az átmenet közepén, a konvoj sötét sziluettjei. Jobbra: 23:30, fekete tenger sötétkék ég alatt.</figcaption></figure>\n<p>Az <b>éjszakai küldetéseket</b>')
    else:
        s = sub(s, '<p>The briefing marks <b>night missions</b>', '<p><b>Night sea.</b> From 21:30 to 04:30 the sea is black under a dark blue sky: the horizon shows clearly and ships stand out as dark shapes against the sky. At 21:00 and 04:30 the change is half way. Stars, moon, shore lights, lighthouses, fires and the lit hospital ship show as before; under a star shell and in night fog the old colours stay.</p>\n<figure class="half"><img src="img/bsea_en.png"> <img src="img/bsea2_en.png"><figcaption>Left: 21:00, half way, the dark shapes of the convoy. Right: 23:30, black sea under a dark blue sky.</figcaption></figure>\n<p>The briefing marks <b>night missions</b>')
    # BUILD 157: changing weather (EP 296)
    if hu:
        s = sub(s, 'a felszínen lassabb a hajó (9. fejezet).</td></tr>', 'a felszínen lassabb a hajó (9. fejezet). Megadott időjárás végig ugyanaz marad; a VÉLETLEN küldetés közben változik (17. fejezet).</td></tr>')
        s = sub(s, '<p><b>Éjszakai tenger.</b>', '<p><b>Változó időjárás.</b> Az időjárás küldetés közben is változik. Az első alkalom 90 perccel az indulás után jön, utána 60-187 percenként. Egyszerre mindig csak egy dolog változik, egy fokozatot: a tenger (sima → enyhe hullámzás → erős hullámzás → vihar és vissza) vagy az ég (tiszta ↔ borult ↔ eső, tiszta ↔ köd). Köd csak sima vagy enyhén hullámzó tengeren száll le, viharban az ég mindig borult. Egy nap alatt átlagosan nyolcszor változik, és összességében ugyanolyan gyakori marad a sima tenger és a vihar, mint induláskor (a sima tenger kb. 40 %, a vihar kb. 10 %). A változást az üzenetsor jelzi (például „ÉLÉNKÜL A SZÉL: ENYHE HULLÁMZÁS”, „KITÖRT A VIHAR!”, „ELEREDT AZ ESŐ”, „KÖD SZÁLLT LE”, „KITISZTULT AZ ÉG”). Az időgyorsítás nem áll le, és a rádiónaplóba nem kerül; az aktuális időjárást a <kbd>H</kbd> lap IDŐJÁRÁS sora mutatja. A változás minden következménye azonnal él: a látótávolság, a repülők, a hullámzás, az eső, a köd, a felhők (a felhős ég képkockánként néhány ezredmásodperc alatt épül át, így a játék egy 486-oson sem áll meg). Nem változik az időjárás a kiképzésben, a karrier első küldetésében és a szabad őrjáratban, ha ott megadott (nem véletlen) időjárást választottál. A véletlen küldetésben a küldetéskód az időjárás változásait is rögzíti, így ugyanaz a kód végig ugyanazt az időjárást adja. A mentés megőrzi, mikor jön a következő változás.</p>\n<figure class="half"><img src="img/wxa_hu.png"> <img src="img/wxb_hu.png"><figcaption>Balra: borult ég. Jobbra: egy perccel később kitört a vihar (az üzenetsoron „KITÖRT A VIHAR!”).</figcaption></figure>\n<p><b>Éjszakai tenger.</b>')
    else:
        s = sub(s, 'the boat is slower on the surface (chapter 9).</td></tr>', 'the boat is slower on the surface (chapter 9). A chosen weather stays to the end; RANDOM changes during the mission (chapter 17).</td></tr>')
        s = sub(s, '<p><b>Night sea.</b>', '<p><b>Changing weather.</b> The weather also changes during a mission. The first time comes 90 minutes after the start, then every 60-187 minutes. Only one thing changes at a time, by one step: the sea (calm → slight → rough → gale and back) or the sky (clear ↔ overcast ↔ rain, clear ↔ fog). Fog comes down only on a calm or slight sea, and in a gale the sky is always overcast. On average it changes eight times a day, and overall calm seas and gales stay as common as at the start (a calm sea about 40 %, a gale about 10 %). The message line tells you of a change (for example "THE WIND PICKS UP: SLIGHT SEA", "A GALE IS BLOWING!", "IT HAS STARTED TO RAIN", "FOG HAS COME DOWN", "THE SKY HAS CLEARED"). Time acceleration keeps running and it does not go into the radio log; the WEATHER line of the <kbd>H</kbd> page shows the current weather. Everything that follows from the change works at once: visibility, aircraft, the swell, rain, fog, clouds (a cloudy sky is rebuilt a few milliseconds a frame, so the game does not stop even on a 486). The weather does not change in training, in the first career mission, and in a free patrol where you chose a set (not random) weather. In a random mission the mission code also fixes the weather changes, so the same code gives the same weather to the end. A save keeps when the next change is due.</p>\n<figure class="half"><img src="img/wxa_en.png"> <img src="img/wxb_en.png"><figcaption>Left: an overcast sky. Right: a minute later a gale is blowing ("A GALE IS BLOWING!" on the message line).</figcaption></figure>\n<p><b>Night sea.</b>')
    if hu:
        s = sub(s, '<br>24. Történelmi átvezetők\n', '<br>24. Történelmi átvezetők<br>25. Visszajátszás, torpedóelemzés, küldetéskód, kalózlobogó\n')
        s = sub(s, '<tr><td>VÉLETLEN KÜLDETÉS</td><td>Egy véletlenszerűen összeállított feladat (célpont, kíséret, napszak, időkeret).</td></tr>',
                '<tr><td>VÉLETLEN KÜLDETÉS</td><td>Egy véletlenszerűen összeállított feladat (célpont, kíséret, napszak, időkeret). Előbb a küldetéskód lapja jön: egy friss, négyjegyű kódot kapsz, de beírhatsz egy korábbit is, hogy ugyanazt a küldetést újra játszd (25. fejezet).</td></tr>')
        s = sub(s, '<b>TÖRTÉNELEM</b> (a már elért történelmi jelenetek újranézése, 24. fejezet) és <b>VISSZA</b>.',
                '<b>KALÓZLOBOGÓM</b> (a karrier eredményei a tengeralattjárósok kalózlobogóján, 25. fejezet), <b>TÖRTÉNELEM</b> (a már elért történelmi jelenetek újranézése, 24. fejezet) és <b>VISSZA</b>.')
    else:
        s = sub(s, '<br>24. History scenes\n', '<br>24. History scenes<br>25. Replay, torpedo analysis, mission code, Jolly Roger\n')
        s = sub(s, '<tr><td>RANDOM MISSION</td><td>A randomly assembled task (target, escort, time of day, time limit).</td></tr>',
                '<tr><td>RANDOM MISSION</td><td>A randomly assembled task (target, escort, time of day, time limit). First comes the mission code page: you get a fresh four-character code, or you type an earlier one to play the same mission again (chapter 25).</td></tr>')
        s = sub(s, '<b>HISTORY</b> (replay the history scenes reached so far, chapter 24) and <b>BACK</b>.',
                '<b>MY JOLLY ROGER</b> (the career\'s record on a submariner\'s Jolly Roger, chapter 25), <b>HISTORY</b> (replay the history scenes reached so far, chapter 24) and <b>BACK</b>.')
    return s

def chapter(hu):
    if hu:
        return '''<h2 class="brk">25. Visszajátszás, torpedóelemzés, küldetéskód, kalózlobogó</h2>
<h3>Az útvonalad (visszajátszás)</h3>
<p>Küldetés közben a játék <b>minden játékpercben</b> feljegyzi a hajód helyét, és azt is, mi történt útközben. A küldetés végén a térkép <b>kb. 12 másodperc alatt lejátssza</b> az egész őrjáratot: pontozott vonal mutatja az utadat, a fehér pötty a hajódat, és sorban felbukkannak a jelek. Jobb oldalt a jelmagyarázat, alatta az <b>eltelt idő</b> és <b>a legutóbbi esemény</b> az idejével.</p>
<table><tr><th>Jel</th><th>Esemény</th></tr>
<tr><td>Pontozott sárga vonal</td><td>A hajód útja</td></tr>
<tr><td>Sárga pötty</td><td>Torpedót lőttél ki</td></tr>
<tr><td>Piros X</td><td>Általad elsüllyesztett kereskedelmi hajó (teher-, tartály-, csapatszállító hajó)</td></tr>
<tr><td>Piros X fehér körben</td><td>Általad elsüllyesztett hadihajó (romboló, torpedónaszád, tengeralattjáró)</td></tr>
<tr><td>Piros repülőgép-kereszt</td><td>Lelőtt repülőgép</td></tr>
<tr><td>Narancs csillag</td><td>Találat ért (vízibomba, bomba, lövedék; egy sorozat egy jel)</td></tr>
<tr><td>Zöld zászló</td><td>A fő feladat teljesült</td></tr>
<tr><td>Sárga csillag</td><td>A bónuszfeladat teljesült</td></tr></table>
<ul>
<li>A térkép magától akkorára nagyít, hogy az egész út elférjen rajta.</li>
<li>Lejátszás közben a <kbd>SPACE</kbd> a végére ugrik; a végén a <kbd>R</kbd> újra lejátssza, a <kbd>SPACE</kbd> továbbvisz.</li>
<li><b>Sikeres küldetés</b> után a kiértékelés lapja után jön magától. <b>Sikertelen vagy elveszett</b> küldetés lapján az alsó sorban „R: ÚTVONAL ÉS TORPEDÓK” áll: az <kbd>R</kbd> lejátssza, utána a torpedóelemzés jön (ha lőttél), végül visszakapod ugyanazt a lapot.</li>
<li>A kiképzés leckéiben nincs visszajátszás.</li>
<li>A pontok száma korlátozott (720): ha egy hosszú küldetésben megtelik, minden második pont kiesik, és onnantól kétpercenként jegyez, így bármilyen hosszú őrjárat elfér. Az Enterprise 128-as változat kevesebb pontot tárol, ugyanígy.</li>
<li>Az út és az események a játékállás mentésébe (<kbd>F1</kbd>) is bekerülnek; a régebbi mentések is betölthetők, azoknál az út a betöltés helyétől indul.</li>
</ul>
<figure class="half"><img src="img/replay1_hu.png"> <img src="img/replay2_hu.png"><figcaption>Balra: lejátszás közben (eltelt 3:53, a legutóbbi esemény egy elsüllyesztett hadihajó). Jobbra: a végén, a hazaúton lelőtt repülővel. (Bemutató őrjárat.)</figcaption></figure>
<h3>Torpedóelemzés</h3>
<p>A visszajátszás után a <b>TORPEDÓELEMZÉS</b> lapja megmutatja, mi lett a küldetés torpedóival. A játék minden kilőtt torpedót végigkövet: megjegyzi, melyik hajó került hozzá a <b>legközelebb</b> (510 m-en belül; barát, víz alatti tengeralattjáró és már süllyedő hajó nem számít), és abban a pillanatban mennyit futott, és mekkora szögben keresztezte a hajó útját.</p>
<ul>
<li>Felül a küldetés összesítése: <b>TORPEDÓK</b> (kilőtt) és <b>TALÁLAT</b> (felrobbant a hajón), százalékkal. Alul a <b>KARRIER</b> sor ugyanez a karrier minden kísérletéből, a sikertelenekből is (csak karrierben).</li>
<li>Soronként egy lövés, az utolsó nyolc (a számozás és az összesítés a nyolcon túl is számol). A sárga sor: a <b>célpont</b> típusa, a <b>futás</b> méterben (ennyit tett meg a torpedó a legközelebbi pontig) és a <b>szög</b> a torpedó és a hajó iránya között (0° = vele párhuzamosan, 90° = merőlegesen; 0–90°). Ha egy hajó sem jött 510 m-en belülre, ez a három üres.</li>
<li>Alatta az eredmény, a találat pirossal: „TALÁLT, A HAJÓ ELSÜLLYEDT”, „TALÁLT, A HAJÓ ÚSZVA MARADT”, „ELTALÁLTA, DE NEM ROBBANT” (csütörtök: csak kilőttnek számít), „PARTRA FUTOTT”, „ÁTFUTOTT A HAJÓ ALATT” (mélyre állítva egy kísérő alatt), „MELLÉ: RENDELLENESEN FUTOTT”, „MELLÉ: NEM VOLT HAJÓ A KÖZELÉBEN”, „MÉG FUTOTT A VÉGÉN”, vagy a tévesztés: „MELLÉ: 40 M-REL AZ ORRA ELŐTT”, „… A FARA MÖGÖTT”, „… MELLETTE”. A méter a legkisebb távolság a hajó fél hosszával csökkentve (teherhajó, tartályhajó, kórházhajó 70 m, romboló 45 m, torpedónaszád és tengeralattjáró 35 m), 10 m-re kerekítve; 30°-nál kisebb szögnél „mellette”, és ilyenkor nincs levonás. Elöl vagy hátul: amerre a torpedó a hajó orrához képest elhaladt.</li>
<li>Sikeres küldetés után magától jön, a sikertelen lapján az <kbd>R</kbd> hozza elő. A kiképzésben nincs, és ha nem lőttél torpedót, a lap kimarad.</li>
<li>A lövések a játékállás mentésébe, a karrier számai a THEDEEP.CAR fájlba és a mentésekbe kerülnek; egy korábbi karrier nulláról kezdi.</li>
<li>A SZÖG oszlopot a 13. fejezet hajófelismerő könyve („Merre megy?”) képekkel mutatja.</li>
</ul>
<figure class="half"><img src="img/tqhit_hu.png"> <img src="img/tqpage_hu.png"><figcaption>Balra: négy torpedó egy álló teherhajóra, két találat (a másik kettő még futott, amikor a küldetés véget ért). Jobbra: minden eredmény egy lapon (bemutató adatok).</figcaption></figure>
<figure><img src="img/tqfail_hu.png" style="width:70%"><figcaption>A sikertelen küldetés lapja: az <kbd>R</kbd> előbb az útvonalat, aztán a torpedókat mutatja.</figcaption></figure>
<h3>Küldetéskód (véletlen küldetés)</h3>
<p>A <b>VÉLETLEN KÜLDETÉS</b> előbb a <b>küldetéskód</b> lapját mutatja. A négy karakter (betűk és számok, a könnyen összetéveszthető I, O, 0 és 1 nélkül) <b>egyértelműen meghatározza a küldetést</b>: a feladatot, a napszakot, az időjárást és annak változásait, a konvojt és a kíséretet. A lap egy friss kódot ajánl; ha ezzel akarsz játszani, csak nyomd meg a <kbd>SPACE</kbd>-t.</p>
<ul>
<li>Ha egy korábbi küldetést akarsz újra játszani (vagy egy barátod kódját kipróbálni), <b>írd be a kódot</b>: a betű- és számbillentyűk beírják, a <kbd>◄</kbd> <kbd>►</kbd> és a <kbd>BACKSPACE</kbd> lép a négy mező között, a <kbd>▲</kbd> <kbd>▼</kbd> lapozza az aktuális karaktert.</li>
<li><kbd>SPACE</kbd>: indulás, <kbd>ESC</kbd>: vissza a játékmódokhoz. Elgépelt kódnál „NINCS ILYEN KÓD!” jelenik meg (a kód ellenőrző részt is tartalmaz).</li>
<li>A kód rajta van a hadműveleti parancson és a kiértékelésen is (KÓD: ... NEHÉZSÉG: ...), hogy feljegyezhesd. <b>A nehézség nincs a kódban</b>: ugyanazt a küldetést más nehézségen is játszhatod.</li>
<li>Ha újrakezdesz egy küldetést, ugyanazt a kódot kapod; a mentett játékállás is megőrzi.</li>
<li><b>A kódok nem vihetők át az Enterprise 128-as, a PC-s és az Amiga-változat között:</b> egy PC-s kód a PC-s változatban mindig ugyanazt a küldetést adja, a másik két gépen viszont más küldetést jelent, mert a gépek másképp építik fel a küldetést.</li>
</ul>
<figure class="half"><img src="img/mcode_hu.png"> <img src="img/mcbad_hu.png"><figcaption>Balra: a küldetéskód lapja egy friss kóddal. Jobbra: elgépelt kód.</figcaption></figure>
<figure><img src="img/mcorders_hu.png"><figcaption>A hadműveleti parancs fejlécében a kód és a nehézség.</figcaption></figure>
<h3>Kalózlobogóm</h3>
<p>A brit tengeralattjárók a háborúban <b>kalózlobogóval</b> (Jolly Roger) tértek haza egy sikeres őrjáratról, és minden sikerüket rávarrták. A főmenü <b>ELŐREHALADÁS → KALÓZLOBOGÓM</b> pontja a karriered lobogóját mutatja; a <b>megnyert karrierküldetések</b> eredményei kerülnek rá:</p>
<table><tr><th>Jel</th><th>Jelentése</th></tr>
<tr><td>Fehér csík (bal felső sarok)</td><td>Egy elsüllyesztett kereskedelmi hajó</td></tr>
<tr><td>Piros csík (jobb felső sarok)</td><td>Egy elsüllyesztett hadihajó (romboló, torpedónaszád, tengeralattjáró)</td></tr>
<tr><td>Kis repülőgép (alul)</td><td>Egy lelőtt repülőgép</td></tr>
<tr><td>Tőr</td><td>Különleges akció: partraszállás vagy mentés</td></tr>
<tr><td>Csillag</td><td>Teljesített bónuszfeladat</td></tr></table>
<p>Alul a jelmagyarázat a számokkal és a kapitány nevével, alatta a <b>TALÁLAT %</b>: a karrier összes kilőtt torpedójából hány százalék talált (lefelé kerekítve; a torpedóelemzés KARRIER sora ugyanez). Sok csíknál a csíkok kisebbek lesznek, hogy elférjenek. Az elveszett vagy sikertelen küldetés eredménye nem kerül fel a lobogóra. Az új adatok a THEDEEP.CAR fájlba és a mentésekbe kerülnek; egy korábbi karriernél a lobogót a játék a hadinaplóból rakja össze (a hadihajós küldetések hajói hadihajóként, a többiek kereskedelmi hajóként számítanak).</p>
<figure><img src="img/jolly_hu.png"><figcaption>Egy karrier lobogója: 23 kereskedelmi hajó, 7 hadihajó, 4 repülőgép, 2 különleges akció, 5 bónuszfeladat; 64 torpedóból 21 talált (32 %).</figcaption></figure>
<h3>Két új rádióüzenet</h3>
<ul>
<li><b>„RÁDIÓ: BÓNUSZFELADAT TELJESÍTVE!”</b> egyszer, amikor a kihirdetett bónuszfeladatot teljesítetted.</li>
<li><b>„RÁDIÓ: A KONVOJ ELHAGYTA A KÖRZETET”</b>, amikor egy jelentett konvoj utolsó, még úszó kereskedelmi hajója is kifutott a körzet szélén (nem ha elsüllyesztetted). Utána a régi konvojjelentés már nem érvényes. A kiképzésben nincs.</li>
</ul>
<p>Mindkettő az üzenetsoron jelenik meg, és bekerül a <kbd>H</kbd> lap rádiónaplójába is.</p>
<figure><img src="img/cgone_hu.png"><figcaption>A <kbd>H</kbd> lap rádiónaplója: 08:27 A KONVOJ ELHAGYTA A KÖRZETET.</figcaption></figure>
'''
    return '''<h2 class="brk">25. Replay, torpedo analysis, mission code, Jolly Roger</h2>
<h3>Your route (replay)</h3>
<p>During a mission the game notes where your boat is <b>every game minute</b>, and what happens on the way. At the end of the mission the chart <b>plays the whole patrol back in about 12 seconds</b>: a dotted line shows your track, the white dot your boat, and the marks come up one after the other. On the right the key, below it the <b>elapsed time</b> and <b>the last event</b> with its time.</p>
<table><tr><th>Mark</th><th>Event</th></tr>
<tr><td>Dotted yellow line</td><td>Your track</td></tr>
<tr><td>Yellow dot</td><td>You fired a torpedo</td></tr>
<tr><td>Red X</td><td>A merchant ship sunk by you (freighter, tanker, troopship)</td></tr>
<tr><td>Red X in a white circle</td><td>A warship sunk by you (destroyer, torpedo boat, submarine)</td></tr>
<tr><td>Red aircraft cross</td><td>A plane shot down</td></tr>
<tr><td>Orange star</td><td>You took damage (depth charges, bombs, shells; one mark for a pattern)</td></tr>
<tr><td>Green pennant</td><td>The main task was done</td></tr>
<tr><td>Yellow star</td><td>The bonus task was done</td></tr></table>
<ul>
<li>The chart zooms by itself so that the whole track fits.</li>
<li>While it plays, <kbd>SPACE</kbd> jumps to the end; at the end <kbd>R</kbd> plays it again and <kbd>SPACE</kbd> goes on.</li>
<li>After a <b>won mission</b> it follows the debriefing by itself. On the page of a <b>failed or lost</b> mission the bottom line reads "R: ROUTE AND TORPEDOES": <kbd>R</kbd> plays it, then comes the torpedo analysis (if you fired), and then you get the same page back.</li>
<li>The training lessons have no replay.</li>
<li>The number of points is limited (720): when a long mission fills them, every second point is dropped and from then on a point is noted every two minutes, so a patrol of any length fits. The Enterprise 128 version keeps fewer points, the same way.</li>
<li>The track and the events also go into a saved game (<kbd>F1</kbd>); older saves still load, and for them the track starts where you loaded.</li>
</ul>
<figure class="half"><img src="img/replay1_en.png"> <img src="img/replay2_en.png"><figcaption>Left: while it plays (3:53 elapsed, the last event a warship sunk). Right: at the end, with a plane shot down on the way home. (A demonstration patrol.)</figcaption></figure>
<h3>Torpedo analysis</h3>
<p>After the replay the <b>TORPEDO ANALYSIS</b> page shows what became of the mission's torpedoes. The game follows every torpedo you fire: it notes which ship came <b>nearest</b> to it (within 510 m; not friends, not submerged submarines, not ships already sinking), how far it had run at that moment and at what angle it crossed her course.</p>
<ul>
<li>At the top the mission's totals: <b>TORPEDOES</b> (fired) and <b>HITS</b> (exploded on a ship), with a percentage. At the bottom the <b>CAREER</b> line gives the same for every try of the career, failed ones too (career only).</li>
<li>One shot to a row, the last eight (numbers and totals keep counting beyond eight). The yellow line: the <b>target</b> type, the <b>run</b> in metres (how far the torpedo had gone at the nearest point) and the <b>angle</b> between the torpedo's and the ship's course (0° = parallel, 90° = square across; 0–90°). If no ship came within 510 m these three are blank.</li>
<li>Below it the outcome, a hit in red: "HIT AND SUNK", "HIT, SHE STAYED AFLOAT", "STRUCK HER, DID NOT EXPLODE" (a dud: it counts as fired only), "RAN ASHORE", "RAN UNDER THE SHIP" (set deep, under an escort), "MISSED: IT RAN WILD", "MISSED: NO SHIP WAS NEAR", "STILL RUNNING AT THE END", or the miss: "MISSED: 40 M AHEAD OF HER BOW", "... ASTERN OF HER", "... ALONGSIDE". The metres are the nearest pass less half her length (merchant, tanker, hospital ship 70 m, destroyer 45 m, torpedo boat and submarine 35 m), rounded to 10 m; below 30° it says "alongside" and nothing is taken off. Ahead or astern: the side of her bow the torpedo passed.</li>
<li>After a won mission it comes by itself; on the page of a failed one <kbd>R</kbd> brings it up. Not in training, and if you fired no torpedo the page is left out.</li>
<li>The shots go into a saved game, the career figures into THEDEEP.CAR and the saves; an earlier career starts from zero.</li>
<li>Chapter 13's ship recognition book ("Which way is she going?") shows the ANGLE column in pictures.</li>
</ul>
<figure class="half"><img src="img/tqhit_en.png"> <img src="img/tqpage_en.png"><figcaption>Left: four torpedoes at a stopped merchant, two hits (the other two were still running when the mission ended). Right: every outcome on one page (demonstration data).</figcaption></figure>
<figure><img src="img/tqfail_en.png" style="width:70%"><figcaption>The page of a failed mission: <kbd>R</kbd> shows the route first, then the torpedoes.</figcaption></figure>
<h3>Mission code (random mission)</h3>
<p><b>RANDOM MISSION</b> first shows the <b>mission code</b> page. The four characters (letters and digits, without the easily confused I, O, 0 and 1) <b>fix the mission completely</b>: the task, the time of day, the weather and how it changes, the convoy and its escort. The page offers a fresh code; to play it, just press <kbd>SPACE</kbd>.</p>
<ul>
<li>To play an earlier mission again (or try a friend's code), <b>type the code</b>: letter and digit keys enter it, <kbd>◄</kbd> <kbd>►</kbd> and <kbd>BACKSPACE</kbd> move between the four boxes, <kbd>▲</kbd> <kbd>▼</kbd> step the current character.</li>
<li><kbd>SPACE</kbd>: start, <kbd>ESC</kbd>: back to the game modes. A mistyped code shows "NO SUCH CODE!" (the code has a check part).</li>
<li>The code is also on the operation orders and on the debriefing (CODE: ... DIFFICULTY: ...), so you can note it down. <b>The difficulty is not in the code</b>: you can play the same mission at another difficulty.</li>
<li>If you start a mission again you get the same code; a saved game keeps it too.</li>
<li><b>Codes do not carry over between the Enterprise 128, PC and Amiga versions:</b> a PC code always gives the same mission in the PC version, but means a different mission on the other two machines, because they build the mission differently.</li>
</ul>
<figure class="half"><img src="img/mcode_en.png"> <img src="img/mcbad_en.png"><figcaption>Left: the mission code page with a fresh code. Right: a mistyped code.</figcaption></figure>
<figure><img src="img/mcorders_en.png"><figcaption>The code and the difficulty in the heading of the operation orders.</figcaption></figure>
<h3>My Jolly Roger</h3>
<p>British submarines in the war came home from a successful patrol flying a <b>Jolly Roger</b>, with every success sewn on it. <b>PROGRESS → MY JOLLY ROGER</b> in the main menu shows your career's flag; the results of the <b>won career missions</b> go on it:</p>
<table><tr><th>Mark</th><th>Meaning</th></tr>
<tr><td>White bar (top left)</td><td>A merchant ship sunk</td></tr>
<tr><td>Red bar (top right)</td><td>A warship sunk (destroyer, torpedo boat, submarine)</td></tr>
<tr><td>Small plane (at the foot)</td><td>A plane shot down</td></tr>
<tr><td>Dagger</td><td>A special action: landing party or rescue</td></tr>
<tr><td>Star</td><td>A bonus task done</td></tr></table>
<p>Below, the key with the numbers and the captain's name, and under it the <b>HIT RATE %</b>: how many per cent of all the career's torpedoes hit (rounded down; the same as the CAREER line of the torpedo analysis). With many bars the bars get smaller so that they fit. A lost or failed mission does not go on the flag. The new figures are kept in THEDEEP.CAR and in the saves; for an earlier career the game puts the flag together from the patrol log (the ships of warship missions count as warships, the others as merchants).</p>
<figure><img src="img/jolly_en.png"><figcaption>A career's flag: 23 merchant ships, 7 warships, 4 planes, 2 special actions, 5 bonus tasks; 21 hits from 64 torpedoes (32 %).</figcaption></figure>
<h3>Two new radio messages</h3>
<ul>
<li><b>"RADIO: BONUS TASK DONE!"</b> once, when you have done the announced bonus task.</li>
<li><b>"RADIO: THE CONVOY HAS LEFT THE AREA"</b> when the last merchant ship still afloat of a reported convoy has sailed over the edge of the area (not when you sank her). After that the old convoy report no longer holds. Not in training.</li>
</ul>
<p>Both appear on the message line and go into the radio log of the <kbd>H</kbd> page.</p>
<figure><img src="img/cgone_en.png"><figcaption>The radio log of the <kbd>H</kbd> page: 08:27 THE CONVOY HAS LEFT THE AREA.</figcaption></figure>
'''
