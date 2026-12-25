"""Chapter 27: the four features of EP BUILD 299 (his wish 2026-12-25 "Mindet csinald meg ... A hajok bemutato
reszben legyen a parti loveg es a skunerek is (valos kep, jatekbeli kep)"): schooners, escorts in pairs,
the supply balance, the newspaper; and the schooner and the shore battery in chapter 13."""

def ch13(hu):
    """the schooner and the shore battery among the enemy's ships (chapter 13): the drawing and the game"""
    if hu:
        return '''<h3>Vitorlás szkúnerek és parti ütegek</h3>
<table><tr><th style="width:22%">Típus</th><th style="width:36%">Valóságban</th><th>A játékban</th></tr>
<tr><td><b>Vitorlás szkúner</b> (motoros vitorlás)</td><td>100–300 BRT-s, kétárbocos part menti hajók. Élelmet, üzemanyagot, lőszert vittek Szicília, Lampedusa és Tunézia kikötői között. A brit tengeralattjárók torpedót nem pazaroltak rájuk: felszínre emelkedtek, és a fedélzeti ágyúval állították meg őket, a legénységnek időt adva a csónakokba szállásra. Néhányat <b>csapdahajónak</b> szereltek fel: a ponyva alatt löveg lapult.</td><td>100–300 BRT, 35 m, 5 csomó. Csavarja nincs: a hidrofon nem hallja, a radar csak 4 km-ről látja. A torpedó <b>alatta fut el</b> (2–3 m merülés): csak az ágyú. Az első találat megállítja, 3 süllyeszti el; a csapdahajó leleplezi az ágyúját, visszalő, és 4 találat kell neki. 27. fejezet.</td></tr>
<tr><td><b>Parti üteg</b></td><td>Az olasz part menti ütegek 76–152 mm-es lövegei betonmellvéd mögül védték a kikötőket, hidakat és tárolókat. Távmérővel céloztak, és a felszínen lövő tengeralattjárót hamar belőtték.</td><td>Mészkőfokon, betonmellvéd mögött három löveg és egy távmérőállás, minden parti célpont mellett 180 m-rel jobbra. 5 km-en belül lő a felszínen álló hajóra, 8 másodpercenként (26. fejezet). Nem süllyeszthető el: merülj, vagy menj távolabb.</td></tr>
</table>
<figure class="ship"><img src="img/ships/schooner.svg" style="width:40%">
<figcaption><b>Olasz vitorlás szkúner</b> (kb. 200 BRT): két árboc gaffvitorlákkal, orrárbóc, kis fedélzeti házak. A csapdahajón az orrfedélzeten löveg.</figcaption></figure>
<figure class="half"><img src="img/k_schooner_hu_v.png"> <img src="img/k_qship_hu_v.png">
<figcaption><b>Szkúner a játékban</b>, 1,5 km-ről, X4: balra ártalmatlan, jobbra csapdahajó a leleplezett ágyújával az orrán.</figcaption></figure>
<figure class="ship"><img src="img/ships/battery.svg" style="width:70%">
<figcaption><b>Olasz parti üteg</b>: betonmellvéd, lövegek pajzzsal, távmérőállás.</figcaption></figure>
<figure class="ig"><img src="img/k_battery_hu_v.png">
<figcaption><b>Parti üteg a játékban</b> a szicíliai vasúti viadukt mellett, 1,3 km-ről, X4.</figcaption></figure>
'''
    return '''<h3>Sailing schooners and shore batteries</h3>
<table><tr><th style="width:22%">Type</th><th style="width:36%">In reality</th><th>In the game</th></tr>
<tr><td><b>Sailing schooner</b> (auxiliary schooner)</td><td>Two-masted coasters of 100–300 GRT. They carried food, fuel and ammunition between the ports of Sicily, Lampedusa and Tunisia. British submarines did not waste torpedoes on them: they surfaced and stopped them with the deck gun, giving the crew time to take to the boats. Some were fitted out as <b>Q-ships</b>: a gun hidden under a tarpaulin.</td><td>100–300 GRT, 35 m, 5 knots. No screw: the hydrophone never hears her, the radar sees her only within 4 km. Torpedoes <b>run under her</b> (2–3 m draught): it is the gun. The first hit stops her, 3 sink her; a Q-ship unmasks her gun, fires back and takes 4 hits. Chapter 27.</td></tr>
<tr><td><b>Shore battery</b></td><td>Italian coastal batteries of 76–152 mm guns guarded ports, bridges and depots from behind concrete parapets. They aimed with rangefinders and soon had the range of a submarine firing on the surface.</td><td>On a limestone headland, three guns behind a concrete parapet and a rangefinder post, beside every coast target, 180 m to its right. It fires at a surfaced boat within 5 km every 8 seconds (chapter 26). It cannot be sunk: dive, or get away.</td></tr>
</table>
<figure class="ship"><img src="img/ships/schooner.svg" style="width:40%">
<figcaption><b>Italian sailing schooner</b> (about 200 GRT): two masts with gaff sails, a bowsprit, small deckhouses. The Q-ship has a gun on the foredeck.</figcaption></figure>
<figure class="half"><img src="img/k_schooner_en_v.png"> <img src="img/k_qship_en_v.png">
<figcaption><b>Schooner in the game</b>, 1.5 km, X4: left a harmless one, right a Q-ship with her gun unmasked on the bow.</figcaption></figure>
<figure class="ship"><img src="img/ships/battery.svg" style="width:70%">
<figcaption><b>Italian shore battery</b>: concrete parapet, guns with shields, a rangefinder post.</figcaption></figure>
<figure class="ig"><img src="img/k_battery_en_v.png">
<figcaption><b>Shore battery in the game</b> beside the Sicilian railway viaduct, 1.3 km, X4.</figcaption></figure>
'''

def apply(s, hu, sub):
    if hu:
        s = sub(s, 'Torpedóirányzó, parti célpontok, fenékre fekvés, legénység\n', 'Torpedóirányzó, parti célpontok, fenékre fekvés, legénység<br>27. Szkúnerek, rombolópárok, utánpótlás-mérleg, újság\n')
        s = sub(s, '<h3>Olasz tengeralattjárók</h3>', ch13(hu) + '<h3>Olasz tengeralattjárók</h3>')
    else:
        s = sub(s, 'Torpedo director, coast targets, lying on the bottom, crew\n', 'Torpedo director, coast targets, lying on the bottom, crew<br>27. Schooners, escorts in pairs, supply balance, newspaper\n')
        s = sub(s, '<h3>Italian submarines</h3>', ch13(hu) + '<h3>Italian submarines</h3>')
    return s

def chapter(hu):
    if hu:
        return '''<h2 class="brk">27. Szkúnerek, rombolópárok, utánpótlás-mérleg, újság</h2>
<p>Négy újdonság, amely a 35 küldetést összefüggő hadjárattá teszi. Új beállítás vagy menüpont nem kell hozzájuk.</p>
<h3>Vitorlás szkúnerek</h3>
<p>A konvojok mellett kis vitorlások is jártak a partok mentén (a hajók fejezetében a rajzuk és a játékbeli képük). A kiképzés kivételével minden játékmódban felbukkanhatnak.</p>
<ul>
<li><b>Mikor jön:</b> az első 20 játékperc után, utána 40 percenként fele eséllyel, egyszerre legfeljebb egy, viharban soha. 10 km-re tőled tűnik fel, a víz fölött, Máltától északra (45 km-nél északabbra), és nagyjából feléd tart (±30°), aztán egyenesen megy tovább; 20 km-en túl eltűnik.</li>
<li><b>Hogyan találod meg:</b> csak látni lehet (híd, binokulár, periszkóp) és 4 km-en belül a radarral; csavarja nincs, ezért a hidrofon sosem hallja, és csavarzaja sincs. Amikor először meglátod: „VITORLÁS SZKÚNER, IRÁNY 045°” (sípszó, az időgyorsítás kikapcsol).</li>
<li><b>Hogyan süllyeszted el:</b> a torpedó alatta fut el („A TORPEDÓ ÁTFUTOTT A SZKÚNER ALATT”), csak a fedélzeti ágyú. Az első találat megállítja: „A SZKÚNER MEGÁLLT, CSÓNAKBA SZÁLLNAK.”. 3 találat süllyeszti el. 100–300 BRT-t ér, a pontszámba, a tonnába, a „süllyessz el n hajót” bónuszfeladatba és a kalózlobogó kereskedelmi hajói közé számít; a küldetés célpontja nem (nincs fehér kerete).</li>
<li><b>Csapdahajó:</b> könnyű fokozaton minden negyedik, normálon minden harmadik, nehézen minden második szkúner álcázott fegyveres hajó. Ha a felszínen 1800 m-en belülre érsz, vagy az első találatnál, leleplezi az ágyúját: „CSAPDA! A SZKÚNER ÁGYÚVAL LŐ RÁNK!”. Az első lövés 8–16 másodperccel később jön (addig elolvashatod az üzenetet), ettől kezdve 3000 m-ig 8 másodpercenként lő a felszínen álló hajóra, kb. 10 % eséllyel talál, és a toronyban 15 % sérülést okoz (könnyű fokozaton 6 %, nehézen 21 %). 4 találat kell neki. Merülni ellene is lehet.</li>
</ul>
<figure class="half"><img src="img/schooner_hu.png"> <img src="img/qship_hu.png"><figcaption>Balra: szkúner 1,6 km-ről, binokulárral, az üzenetsoron az első jelentés. Jobbra: a csapdahajó visszalő.</figcaption></figure>
<figure><img src="img/schmap_hu.png" style="width:70%"><figcaption>A szkúner a térképen piros jel, mint a többi ellenséges hajó.</figcaption></figure>
<h3>Összehangolt rombolótámadás (nehéz fokozat)</h3>
<p>A valóságban a brit és az olasz kísérők is párban vadásztak: az egyik hallgatózott, és a vezetése alatt a másik csendben, ASDIC nélkül futott rá a tengeralattjáróra, amely így nem hallotta, mikor jön a támadás.</p>
<ul>
<li>Nehéz fokozaton, ha legalább két kísérő vadászik rád 3 km-en belül, párba állnak: „KETTEN VADÁSZNAK RÁNK, ÖSSZEHANGOLTAN!” (vadászatonként egyszer).</li>
<li>A <b>hallgatózó</b> (a legfrissebb kapcsolatú) 8 csomóval kering a feltételezett helyed körül 256–768 m-re, és nem dob bombát.</li>
<li>A <b>támadó</b> ASDIC-csipogás nélkül fut rád a hallgatózó bemérése alapján, amely sokkal pontosabb, mint a saját volna: vadászsebességgel közeledik, 768 m-en belül 12 csomóra lassít, 60 m-ről kezdi a sorozatot, és másfélszer annyi bombát dob (romboló 9-et, torpedónaszád 6-ot). A sorozat után azonnal szerepet cserélnek.</li>
<li>A bemérés csak annyit ér, amennyit a hallgatózó kapcsolata: ha elveszti (olajcsel, fenékre fekvés, csendes lebegés mélyen), kb. 36 másodperc múlva a pár szétválik, és mindkettő a megszokott módon, egyedül vadászik.</li>
<li>Normál és könnyű fokozaton a kísérők a megszokott módon, külön-külön vadásznak.</li>
</ul>
<h3>Utánpótlás-mérleg (karrier)</h3>
<p>Málta legfontosabb feladata az volt, hogy elvágja a tengelyhatalmak észak-afrikai utánpótlását. A karrierben most számít, mennyi hajót süllyesztesz el: a mérleg azt mutatja, a tengely hadianyagának hány százaléka jutott át Líbiába.</p>
<ul>
<li>Az utolsó 4 megnyert karrierküldetésből számolódik (a harmadik megnyert küldetés előtt nincs hatása). Minden küldetésnek van egy elvárt eredménye: 3000 BRT, plusz tonnás feladatnál maga a cél, flottás feladatnál a cél fele, tartályhajós feladatnál darabonként 8000, kísérős feladatnál darabonként 1200 BRT. Az átjutott hányad = 100 % − 40 % × (a te tonnád / az elvárt), 20 és 100 % között.</li>
<li><b>75 % vagy több</b> (az ellenség erős): a következő küldetésben eggyel több kísérő (legfeljebb 4), és a kísérők ügyesebbek (gyorsabban észrevesznek, több a repülő). <b>50 % vagy kevesebb</b> (az ellenség gyengül): eggyel kevesebb kísérő (de legalább 1, és kísérős feladatnál legalább annyi, ahány a cél), ügyetlenebb kísérők. Közte: a küldetés olyan, mint a táblázatban. Csak kísérővel járó küldetésekre hat.</li>
<li>A változás a küldetés indításakor, már a hadműveleti parancsban látszik (KÍSÉRŐK száma); ismétléskor ugyanaz. Ezért a 7., 10., 13., 19. és 24. küldetés eligazítása már nem mondja meg, hány romboló kíséri a konvojt. Új mentett adat nincs, ezért egy korábbi karrier is azonnal mérleget kap.</li>
<li>A mérleg az újság alján látszik (lásd lent).</li>
</ul>
<h3>Újság a küldetés után</h3>
<p>A megnyert karrier- és véletlen küldetés után (a kiértékelés, a visszajátszás és a torpedóelemzés után, a kitüntetések előtt), és ha a hajó elveszett (az „újra” lap előtt), megjelenik a <b>MÁLTAI HÍRLAP</b> (kitalált lap) címoldala. Edzés, szabad őrjárat, lejárt idő és hadbíróság után nincs újság. <kbd>SPACE</kbd>, <kbd>ENTER</kbd> vagy <kbd>ESC</kbd>: tovább.</p>
<ul>
<li><b>A főcím</b> az első, amelyik illik: elveszett a hajó; parti célpont; 3 vagy több teher- vagy tartályhajó; olasz tengeralattjáró; olasz hadihajó; partraszállás; repülők mentése; felderítés; blokádáttörés; 1–2 kereskedelmi hajó (vagy csak szkúner); süllyesztés nélküli őrjárat. Alatta két sor a hírből és korabeli stílusú sajtófotó.</li>
<li><b>A számok:</b> elsüllyesztett hajók és tonna, lelőtt repülők, parti célpontok. „NÉV: CENZÚRÁZVA”: a hajó nevét a cenzúra nem engedi közölni, ahogy a háborúban is; csak a veszteségjelentés nevezi meg a HMS UNDERTOW-t.</li>
<li><b>Az utánpótlás-mérleg</b> karrierben, a harmadik megnyert küldetéstől: „CÉLBA ÉRT UTÁNPÓTLÁS”, sáv és egy mondat arról, mit jelent a következő küldetésre. Ahol nincs mérleg, ott egy korabeli hirdetmény áll a helyén.</li>
</ul>
<figure class="half"><img src="img/news_hu.png"> <img src="img/newsct_hu.png"><figcaption>Balra: szétvert konvoj, a mérleg 42 % (gyengülő ellenség). Jobbra: parti célpont, a mérleg 81 % (erősödő ellenség).</figcaption></figure>
<figure><img src="img/newslost_hu.png" style="width:70%"><figcaption>Ha a hajó elveszett: az Admiralitás közleménye.</figcaption></figure>
'''
    return '''<h2 class="brk">27. Schooners, escorts in pairs, supply balance, newspaper</h2>
<p>Four new features that make the 35 missions one campaign. They need no new setting or menu item.</p>
<h3>Sailing schooners</h3>
<p>Besides the convoys, small sailing ships worked along the coasts (their drawing and in-game picture are in the ships chapter). They may show up in every game mode but training.</p>
<ul>
<li><b>When:</b> after the first 20 game minutes, then every 40 minutes with an even chance, at most one at a time, never in a gale. She appears 10 km away, over water, north of Malta (north of 45 km), heading roughly towards you (±30°), then sails straight on; beyond 20 km she is gone.</li>
<li><b>Finding her:</b> only by sight (bridge, binoculars, periscope) and by radar within 4 km; she has no screw, so the hydrophone never hears her and she makes no screw noise. The first time you see her: "SAILING SCHOONER, BEARING 045°" (beep, time acceleration stops).</li>
<li><b>Sinking her:</b> torpedoes run under her ("THE TORPEDO RAN UNDER THE SCHOONER"), it is the deck gun. The first hit stops her: "THE SCHOONER STOPS, CREW IN THE BOATS.". 3 hits sink her. She is worth 100–300 GRT and counts for the score, the tonnage, the "sink n ships" bonus task and the merchant ships of the Jolly Roger; she is never a mission target (no white frame).</li>
<li><b>Q-ship:</b> one schooner in four on easy, one in three on normal, one in two on hard is an armed decoy. When you come within 1800 m on the surface, or at the first hit, she unmasks her gun: "A TRAP! THE SCHOONER HAS A GUN!". Her first shot comes 8–16 seconds later (time to read the message); from then on she fires at a surfaced boat every 8 seconds up to 3000 m, hits about 10 % of the time and does 15 % damage to the tower (6 % on easy, 21 % on hard). She takes 4 hits. You can dive away from her too.</li>
</ul>
<figure class="half"><img src="img/schooner_en.png"> <img src="img/qship_en.png"><figcaption>Left: a schooner at 1.6 km in the binoculars, the first report on the message line. Right: the Q-ship fires back.</figcaption></figure>
<figure><img src="img/schmap_en.png" style="width:70%"><figcaption>On the chart the schooner is a red mark, like the other enemy ships.</figcaption></figure>
<h3>Escorts in pairs (hard)</h3>
<p>In reality British and Italian escorts both hunted in pairs: one listened, and guided by her the other ran in silently, without ASDIC, so the submarine could not hear when the attack was coming.</p>
<ul>
<li>On hard, when at least two escorts hunt you within 3 km, they pair up: "TWO ESCORTS HUNT US TOGETHER!" (once a hunt).</li>
<li>The <b>listener</b> (the one with the freshest contact) circles your supposed position at 8 knots, 256–768 m off, and drops nothing.</li>
<li>The <b>attacker</b> runs in without ASDIC pings, steered by the listener's fix, which is much more exact than her own: she closes at hunting speed, slows to 12 knots inside 768 m, starts her pattern at 60 m and drops half as many charges again (a destroyer 9, a torpedo boat 6). Right after the pattern they change roles.</li>
<li>The fix is only as good as the listener's contact: if she loses it (oil decoy, lying on the bottom, hovering silently deep), after about 36 seconds the pair breaks up and both hunt alone in the usual way.</li>
<li>On normal and easy the escorts hunt one by one, as before.</li>
</ul>
<h3>Supply balance (career)</h3>
<p>Malta's main task was to cut the Axis supplies to North Africa. In a career it now matters how many ships you sink: the balance shows what percentage of the Axis war material got through to Libya.</p>
<ul>
<li>It is worked out from the last 4 career missions won (no effect before the third mission won). Every mission has an expected result: 3000 GRT, plus the goal itself in a tonnage task, half the goal in a fleet task, 8000 GRT per tanker of a tanker task, 1200 GRT per escort of an escort task. Supplies through = 100 % − 40 % × (your tonnage / the expected), between 20 and 100 %.</li>
<li><b>75 % or more</b> (the enemy is strong): the next mission has one escort more (at most 4) and sharper escorts (they detect sooner, more planes). <b>50 % or less</b> (the enemy is weakening): one escort fewer (at least 1, and in an escort task at least as many as the goal), duller escorts. In between: the mission as in the table. Only missions with escorts change.</li>
<li>The change is made when the mission starts, so the operation orders already show it (the ESCORTS count); a retry gives the same. That is why the briefings of missions 7, 10, 13, 19 and 24 no longer say how many destroyers guard the convoy. Nothing new is saved, so an earlier career gets its balance at once.</li>
<li>The balance shows at the foot of the newspaper (see below).</li>
</ul>
<h3>The newspaper after a mission</h3>
<p>After a won career or random mission (after the debriefing, the replay and the torpedo analysis, before the awards), and when the boat was lost (before the "try again" page), the front page of the <b>MALTA DISPATCH</b> (a fictitious paper) appears. No paper after training, free patrol, time-out or court martial. <kbd>SPACE</kbd>, <kbd>ENTER</kbd> or <kbd>ESC</kbd>: go on.</p>
<ul>
<li><b>The headline</b> is the first that fits: the boat lost; a coast target; 3 or more freighters or tankers; an Italian submarine; an Italian warship; a landing; airmen rescued; reconnaissance; a blockade run; 1–2 merchant ships (or only schooners); a patrol without sinkings. Under it two lines of the story and a press photo in the style of the time.</li>
<li><b>The figures:</b> ships sunk and tonnage, aircraft shot down, coast targets. "NAME: CENSORED": the censor does not allow the boat's name, as in the war; only the loss notice names HMS UNDERTOW.</li>
<li><b>The supply balance</b> in a career, from the third mission won: "SUPPLIES THAT ARRIVE", a bar and a sentence on what it means for the next mission. Where there is no balance, a wartime notice stands in its place.</li>
</ul>
<figure class="half"><img src="img/news_en.png"> <img src="img/newsct_en.png"><figcaption>Left: a convoy smashed, the balance at 42 % (a weakening enemy). Right: a coast target, the balance at 81 % (a growing enemy).</figcaption></figure>
<figure><img src="img/newslost_en.png" style="width:70%"><figcaption>When the boat was lost: the Admiralty's notice.</figcaption></figure>
'''

def images():
    return ['schooner', 'qship', 'schmap', 'news', 'newsct', 'newslost', 'v:k_schooner', 'v:k_qship', 'v:k_battery']
