"""Chapter 26: the four features of EP BUILD 298 (his wish 2026-12-25 "Mindet csinald meg"):
own torpedo director, targets on the coast, lying on the bottom, experienced crew."""

def apply(s, hu, sub):
    if hu:
        s = sub(s, 'Visszajátszás, torpedóelemzés, küldetéskód, kalózlobogó\n', 'Visszajátszás, torpedóelemzés, küldetéskód, kalózlobogó<br>26. Torpedóirányzó, parti célpontok, fenékre fekvés, legénység\n')
        s = sub(s, '<tr><td><kbd>SPACE</kbd></td><td>Torpedó, mindig', '<tr><td><kbd>8</kbd> <kbd>9</kbd> <kbd>0</kbd></td><td>Saját torpedóirányzó (periszkóp, híd): <kbd>8</kbd> a következő mező (TÍPUS, SZÖG, TÁVOLSÁG, SEBESSÉG, kész, ki), <kbd>9</kbd> kevesebb, <kbd>0</kbd> több (nyomva tartva ismétel). 26. fejezet.</td></tr>\n<tr><td><kbd>SPACE</kbd></td><td>Torpedó, mindig')
    else:
        s = sub(s, 'Replay, torpedo analysis, mission code, Jolly Roger\n', 'Replay, torpedo analysis, mission code, Jolly Roger<br>26. Torpedo director, coast targets, lying on the bottom, crew\n')
        s = sub(s, '<tr><td><kbd>SPACE</kbd></td><td>Torpedo, always', '<tr><td><kbd>8</kbd> <kbd>9</kbd> <kbd>0</kbd></td><td>Own torpedo director (periscope, bridge): <kbd>8</kbd> next field (TYPE, ANGLE, RANGE, SPEED, ready, off), <kbd>9</kbd> less, <kbd>0</kbd> more (held: repeats). Chapter 26.</td></tr>\n<tr><td><kbd>SPACE</kbd></td><td>Torpedo, always')
    return s

def chapter(hu):
    if hu:
        return '''<h2 class="brk">26. Torpedóirányzó, parti célpontok, fenékre fekvés, legénység</h2>
<p>Négy új lehetőség. A kiképzés leckéiben egyik sincs, minden más játékmódban mind megvan; új beállítás vagy menüpont nem kell hozzájuk.</p>
<h3>Saját torpedóirányzó</h3>
<p>A valóságban a parancsnok becsülte meg a cél típusát, szögét, távolságát és sebességét, és ebből számolták ki, mennyivel kell elé lőni. A periszkópban és a hídon (binokulárban, az irányzékokban és a külső nézetben nem) ezt te is megteheted. A ▼ célzási segéd ettől függetlenül ugyanúgy működik, ha be van kapcsolva.</p>
<ul>
<li><kbd>8</kbd> a következő mező: ki → TÍPUS → SZÖG → TÁVOLSÁG → SEBESSÉG → kész → ki. <kbd>9</kbd> csökkenti, <kbd>0</kbd> növeli az értéket (nyomva tartva ismétel). Az értékek megmaradnak, amíg a játék fut; új küldetés kikapcsolt irányzóval indul. Először: teherhajó, 90° jobbra, 2400 m, 8 csomó.</li>
<li><b>TÍPUS:</b> teherhajó, tartályhajó, romboló, torpedónaszád, tengeralattjáró; a típus a szokásos sebességét is beállítja (8, 8, 9, 9, 10 csomó). <b>SZÖG:</b> 10°-onként; 0 = felénk jön, 90 = oldalról látjuk, 180 = távolodik; a JOBBRA/BALRA azt mondja, merre halad. <b>TÁVOLSÁG:</b> 400–6000 m, 200-asával. <b>SEBESSÉG:</b> 0–35 csomó.</li>
<li>Típus, szög és távolság beállítása közben két sárga függőleges jel áll a látóhatáron a nézet közepe körül, pontosan olyan messze egymástól, amilyen hosszúnak az a hajó abból a távolságból és szögből látszana. Ha a jelek ráillenek a hajóra, jó a becslés (a 13. fejezet hajófelismerő könyve segít).</li>
<li>Sebességnél és a kész állásban egy <b>kapu</b> (két rövid oszlop a látóhatár fölött) mutatja, hol kell lennie a hajó közepének a lövés pillanatában: a hajó irányától számítva az előtartással (sin előtartás = hajósebesség / 45 × sin szög) a mozgásával szemben. A kapu csak akkor látszik, ha a nézetbe esik. Amikor a hajó közepe a két oszlop közé ér, lőj. Kész állásban az alsó sor: „ELŐTARTÁS 10°  FUTÁS 103 S” (a torpedó 100 m-t 4,32 másodperc alatt fut), 4600 m-től „TÚL MESSZE: 4,5 KM-T FUT”.</li>
<li>Ha sebesség vagy kész állásban lősz, a torpedóelemzés (25. fejezet) a lista alatt megmutatja a becslésedet és a valóságot a kapuhoz legközelebbi látható ellenséges hajóra (20°-on belül): „BECSLÉS: 80° JOBBRA 2400 M 9 CS”, alatta „VALÓS: …”. Mindig az utolsó ilyen lövést. A mentés megőrzi.</li>
</ul>
<figure class="half"><img src="img/tdticks_hu.png"> <img src="img/tdgate_hu.png"><figcaption>Balra: a távolság beállítása, a két jel egy 2500 m-es teherhajóra illik (X4). Jobbra: kész állás X1-ben, a kapu a nézet bal oldalán; a hajónak oda kell érnie.</figcaption></figure>
<figure><img src="img/tdpage_hu.png" style="width:70%"><figcaption>A torpedóelemzés alján a becslés és a valóság.</figcaption></figure>
<h3>Parti célpontok</h3>
<p>A brit tengeralattjárók fedélzeti ágyúval vasúti hidakat, vonatokat és parti tárolókat is lőttek. A játékban négy ilyen célpont van: három <b>vasúti viadukt</b> Szicília partján és egy <b>üzemanyagtároló</b> Lampedusa északi partján. A teljes térképen (<kbd>TAB</kbd>) mindig piros téglalap jelöli őket.</p>
<ul>
<li>Ha először látod meg (a hídról vagy a periszkópból, legfeljebb a látótávolság másfélszereséről, de 7 km-nél nem messzebbről), az üzenetsor jelzi: „VASÚTI HÍD A PARTON: 270°” vagy „ÜZEMANYAGTÁROLÓ A PARTON: …” (sípszó).</li>
<li>A viadukt 270 m hosszú, a pályája 32 m magasan fut hét pilléren; a tároló három, 24–32 m magas tartály. Mindegyik mellett, 180 m-rel jobbra egy <b>parti üteg</b> áll.</li>
<li>Csak a fedélzeti ágyúval (12 fontos) lőhető: ha nincs hajó a célvonalon, és a célpont 4°-on belül van, az irányzék távolságát kell jól beállítani (tűrés 60 m + a távolság 1/16-a), a találat esélye ugyanaz, mint hajónál. A viadukthoz 6, a tárolóhoz 4 találat kell: „TALÁLAT A HÍDON!”, „A HÍD LEOMLOTT!”, „TALÁLAT A TÁROLÓN!”, „A TÁROLÓ LÁNGOKBAN ÁLL!”. A leomlott hídnak hiányzik a középső íve, a romok égnek és füstölnek.</li>
<li><b>Lőszervonat:</b> éjjel (21:30 és 5:00 között) időnként vonat áll a viadukton (tizenhat percenként két percig, hidanként más időben). Egy perccel előtte az üzenetsor szól, ha már láttad azt a hidat: „VONAT KÖZELEDIK A HÍDHOZ!”. Ha a hidat akkor találod el, amikor a vonat rajta van: „A LŐSZERVONAT FELROBBANT!”, ez két találat a hídon és egy célpont; abban a küldetésben oda több vonat nem jön.</li>
<li><b>A parti üteg</b> a legközelebbi célponttól 5 km-en belül a felszínen álló hajóra lő, 8 másodpercenként. Nappal 4 km-en belül magától tüzet nyit, egyébként csak a lövésed után 30 percig. Az első lövése mindig mellé megy („PARTI ÜTEG LŐ RÁNK! MERÜLJ, VAGY EL!”, az időgyorsítás kikapcsol), utána nappal kb. 10 %, éjjel kb. 5 % eséllyel talál, és a toronyban 18 % sérülést okoz (könnyű fokozaton 9 %, nehézen 27 %). Merülj, vagy menj távolabb.</li>
<li>Tonnatartalmat nem ér. A kiértékelés lapja külön sorban számolja („PARTI CÉLPONTOK: 2”), karrierben a kalózlobogó KÜLÖN AKCIÓ számához adódik (sikertelen küldetésben is). Minden küldetés ép célpontokkal indul; a játékállás mentése megőrzi az állapotukat.</li>
</ul>
<figure class="half"><img src="img/ctday_hu.png"> <img src="img/ctdead_hu.png"><figcaption>Balra: vasúti viadukt Szicília partján 3 km-ről, binokulárral; jobbra mellette a parti üteg. Jobbra: a leomlott híd ég.</figcaption></figure>
<figure class="half"><img src="img/ctnight_hu.png"> <img src="img/ctdepot_hu.png"><figcaption>Balra: éjjel lőszervonat áll a hídon. Jobbra: az üzemanyagtároló Lampedusán.</figcaption></figure>
<figure class="half"><img src="img/ctmap_hu.png"> <img src="img/ctdeb_hu.png"><figcaption>Balra: a piros téglalap a térképen. Jobbra: a kiértékelés PARTI CÉLPONTOK sora.</figcaption></figure>
<h3>Fenékre fekvés</h3>
<p>Sekély vízben a valóságban is lefeküdtek a tengerfenékre: minden gép leállt, és a hajó csendben kivárta, amíg a rombolók elmentek.</p>
<ul>
<li>A hajó lefekszik, ha minden teljesül: a gerinc a fenéken van, legalább 15 m mélyen; a ballaszt nehéz (a mutató legalább 148/255, a semleges jel fölött); 1 csomónál lassabb; a géptávíró STOP; villanymotor; a mélységmérő ki. Üzenet: „A FENÉKEN FEKSZÜNK. CSEND A HAJÓN.” Ilyenkor a kísérők hidrofonja és ASDIC-ja csak a szokásos távolság <b>negyedéről</b> hall meg (80 m alatt ennek is a fele).</li>
<li>Ha a gépet elindítod, vagy a mélységmérőt bekapcsolod, miközben a ballaszt még nehéz, a hajó a fenéken ragad és zajt csap: „FÚJD KI A BALLASZTOT (S): FENÉKEN ÜLSZ” vagy „ZAJ A HAJÓN: MEGHALLHATNAK!”; a sebesség 0 marad, és a csend védelme elvész. Vissza STOP-ra és csendbe: újra csendben fekszel.</li>
<li>Felszállni a ballaszt kifújásával (<kbd>S</kbd>) lehet: „ELEMELKEDTÜNK A FENÉKRŐL.”</li>
<li>Az oxigén, az akkumulátor, a nyomásálló mélység (100 m) és a javítás ugyanúgy működik; az oxigén közben is fogy. 1 m/s alatti sebességgel leülni nem okoz sérülést.</li>
</ul>
<figure><img src="img/bottom_hu.png" style="width:70%"><figcaption>A fenéken, 32 m-en: a gépet elindítva a hajó a fenéken ragad.</figcaption></figure>
<h3>Fejlődő legénység</h3>
<p>Karrierben a legénység a megnyert küldetésekkel egyre tapasztaltabb lesz. A többi játékmódban a legénység kezdő.</p>
<table><tr><th>Megnyert küldetés</th><th>Szint</th><th>Újratöltés</th><th>Javítás a tengeren</th><th>Hidrofon</th></tr>
<tr><td>0–4</td><td>KEZDŐ</td><td>180 s</td><td>120 s / %</td><td>7,0 km</td></tr>
<tr><td>5–11</td><td>GYAKORLOTT</td><td>160 s</td><td>105 s / %</td><td>7,7 km</td></tr>
<tr><td>12–21</td><td>TAPASZTALT</td><td>140 s</td><td>90 s / %</td><td>8,4 km</td></tr>
<tr><td>22–</td><td>VETERÁN</td><td>120 s</td><td>75 s / %</td><td>9,1 km</td></tr></table>
<p>A szintet a ZUBBONYOM lap mutatja („LEGÉNYSÉG: TAPASZTALT”). Az első küldetésben, amelyben a legénység jobb szintre lépett, az első másodpercben az üzenetsor jelzi: „A LEGÉNYSÉG TAPASZTALTABB LETT!”. Egy korábbi karrier rögtön a megfelelő szinten folytatódik; az elveszett hajó nem változtat rajta.</p>
<figure><img src="img/uniform_hu.png" style="width:70%"><figcaption>A ZUBBONYOM lap: 12 küldetés után a legénység tapasztalt.</figcaption></figure>
'''
    return '''<h2 class="brk">26. Torpedo director, coast targets, lying on the bottom, crew</h2>
<p>Four new possibilities. None of them is in the training lessons; every other game mode has them all, and they need no new setting or menu item.</p>
<h3>Own torpedo director</h3>
<p>In reality the captain estimated the target's type, angle, range and speed, and from these they worked out how far ahead to aim. In the periscope and on the bridge (not in the binoculars, the gun sights or the outside view) you can do the same. The ▼ aiming aid works as before, if it is on.</p>
<ul>
<li><kbd>8</kbd> moves to the next field: off → TYPE → ANGLE → RANGE → SPEED → ready → off. <kbd>9</kbd> lowers, <kbd>0</kbd> raises the value (held: repeats). The values are kept while the game runs; a new mission starts with the director off. At first: freighter, 90° right, 2400 m, 8 knots.</li>
<li><b>TYPE:</b> freighter, tanker, destroyer, torpedo boat, submarine; choosing one also sets her usual speed (8, 8, 9, 9, 10 knots). <b>ANGLE:</b> in 10° steps; 0 = coming at us, 90 = seen side-on, 180 = going away; RIGHT/LEFT says which way she moves. <b>RANGE:</b> 400–6000 m in steps of 200. <b>SPEED:</b> 0–35 knots.</li>
<li>While you set type, angle and range, two yellow vertical ticks stand on the horizon round the middle of the view, exactly as far apart as that ship would look long at that range and angle. When the ticks fit the ship, your estimate is right (chapter 13's ship recognition book helps).</li>
<li>At SPEED and ready a <b>gate</b> (two short posts above the horizon) shows where the middle of the ship must be at the moment you fire: off the boat's heading by the lead (sin lead = her speed / 45 × sin angle), against her movement. The gate shows only when it falls in the view. When her middle comes between the posts, fire. In the ready state the bottom line reads "LEAD 10°  RUN 103 S" (the torpedo runs 100 m in 4.32 seconds), from 4600 m "TOO FAR: IT RUNS 4.5 KM".</li>
<li>If you fire at SPEED or ready, the torpedo analysis (chapter 25) shows under the list your estimate and the truth for the visible enemy ship nearest to the gate (within 20°): "ESTIMATE: 80° RIGHT 2400 M 9 KN", below it "ACTUAL: ...". Always the last such shot. A save keeps it.</li>
</ul>
<figure class="half"><img src="img/tdticks_en.png"> <img src="img/tdgate_en.png"><figcaption>Left: setting the range, the two ticks fit a freighter at 2500 m (X4). Right: ready at X1, the gate on the left of the view; the ship has to get there.</figcaption></figure>
<figure><img src="img/tdpage_en.png" style="width:70%"><figcaption>The estimate and the truth at the foot of the torpedo analysis.</figcaption></figure>
<h3>Targets on the coast</h3>
<p>British submarines also used their deck gun on railway bridges, trains and coastal depots. The game has four such targets: three <b>railway viaducts</b> on the coast of Sicily and a <b>fuel depot</b> on Lampedusa's north coast. The full chart (<kbd>TAB</kbd>) always marks them with a red bar.</p>
<ul>
<li>The first time you see one (from the bridge or the periscope, at most one and a half times the visibility, never beyond 7 km), the message line says so: "RAILWAY BRIDGE ON THE COAST: 270°" or "FUEL DEPOT ON THE COAST: ..." (beep).</li>
<li>A viaduct is 270 m long with its track 32 m up on seven piers; the depot is three tanks 24–32 m high. Beside each, 180 m to the right, stands a <b>shore battery</b>.</li>
<li>Only the deck gun (12-pounder) can hit them: with no ship on the line and the target within 4°, set the sight's range right (tolerance 60 m + 1/16 of the range); the chance of a hit is the same as at a ship. A viaduct takes 6 hits, the depot 4: "A HIT ON THE BRIDGE!", "THE BRIDGE IS DOWN!", "A HIT ON THE DEPOT!", "THE DEPOT IS ON FIRE!". A fallen bridge has lost its middle span, and the wreck burns and smokes.</li>
<li><b>Ammunition train:</b> at night (21:30 to 05:00) a train stands on a viaduct now and then (two minutes in sixteen, at another time for each bridge). A minute before, the message line tells you, if you have already seen that bridge: "A TRAIN IS COMING TO THE BRIDGE!". Hit the bridge while the train is on it: "THE AMMUNITION TRAIN BLEW UP!", two hits on the bridge and one target; no more trains come there in that mission.</li>
<li><b>The shore battery</b> fires at a surfaced boat within 5 km of the nearest target, every 8 seconds. By day it opens fire by itself within 4 km, otherwise only for 30 minutes after your shot. Its first round always misses ("A SHORE BATTERY! DIVE OR GET AWAY!", time acceleration stops); then it hits about 10 % of the time by day, about 5 % at night, with 18 % damage to the tower (9 % on easy, 27 % on hard). Dive, or get further away.</li>
<li>No tonnage. The debriefing counts them on a line of their own ("COAST TARGETS: 2"); in a career they are added to the SPECIAL ACTION count of the Jolly Roger (in a failed mission too). Every mission starts with the targets whole; a saved game keeps their state.</li>
</ul>
<figure class="half"><img src="img/ctday_en.png"> <img src="img/ctdead_en.png"><figcaption>Left: a railway viaduct on the coast of Sicily from 3 km, binoculars; the shore battery on its right. Right: the fallen bridge burns.</figcaption></figure>
<figure class="half"><img src="img/ctnight_en.png"> <img src="img/ctdepot_en.png"><figcaption>Left: at night an ammunition train stands on the bridge. Right: the fuel depot on Lampedusa.</figcaption></figure>
<figure class="half"><img src="img/ctmap_en.png"> <img src="img/ctdeb_en.png"><figcaption>Left: the red bar on the chart. Right: the COAST TARGETS line of the debriefing.</figcaption></figure>
<h3>Lying on the bottom</h3>
<p>In shallow water real boats lay on the seabed: every machine stopped, and the boat waited in silence until the destroyers went away.</p>
<ul>
<li>The boat settles when all of these hold: the keel is on the bottom, 15 m deep or more; the ballast is heavy (the gauge at 148/255 or more, above the neutral mark); below 1 knot; the telegraph at STOP; electric motor; the echo sounder off. Message: "ON THE BOTTOM. SILENCE IN THE BOAT." The escorts' hydrophones and ASDIC then hear you only from a <b>quarter</b> of the usual range (below 80 m half of that again).</li>
<li>If you start the motor or switch on the echo sounder while the ballast is still heavy, the boat is stuck on the bottom and makes a noise: "BLOW THE BALLAST (S): ON THE BOTTOM" or "NOISE IN THE BOAT: THEY MAY HEAR US!"; the speed stays 0 and the protection of silence is lost. Back to STOP and quiet: you lie silent again.</li>
<li>To get off, blow the ballast (<kbd>S</kbd>): "WE ARE OFF THE BOTTOM."</li>
<li>Oxygen, battery, the crush depth (100 m) and repairs work as before; the oxygen keeps going down. Settling below 1 m/s does no damage.</li>
</ul>
<figure><img src="img/bottom_en.png" style="width:70%"><figcaption>On the bottom at 32 m: with the motor started, the boat is stuck.</figcaption></figure>
<h3>Experienced crew</h3>
<p>In a career the crew gains experience with the missions won. In the other game modes the crew is green.</p>
<table><tr><th>Missions won</th><th>Level</th><th>Reload</th><th>Repair at sea</th><th>Hydrophone</th></tr>
<tr><td>0–4</td><td>GREEN</td><td>180 s</td><td>120 s / %</td><td>7.0 km</td></tr>
<tr><td>5–11</td><td>TRAINED</td><td>160 s</td><td>105 s / %</td><td>7.7 km</td></tr>
<tr><td>12–21</td><td>SEASONED</td><td>140 s</td><td>90 s / %</td><td>8.4 km</td></tr>
<tr><td>22–</td><td>VETERAN</td><td>120 s</td><td>75 s / %</td><td>9.1 km</td></tr></table>
<p>MY UNIFORM shows the level ("CREW: SEASONED"). In the first mission at a better level, the message line says so in the first second: "THE CREW HAS GAINED EXPERIENCE!". An earlier career goes on at its level at once; a lost boat does not change it.</p>
<figure><img src="img/uniform_en.png" style="width:70%"><figcaption>MY UNIFORM: after 12 missions the crew is seasoned.</figcaption></figure>
'''
