"""Special operations (EP BUILD 303, his wish 2026-12-25 "Mind a 4-et, de ezekhez uj kuldetesek is kellenenek",
card "Külön menüpont: KÜLÖNLEGES BEVETÉSEK", "csak élő karrier esetén ... különleges medált ... minden újdonság a
kézikönyvben, screenshotokkal ... kép egy teljesen fullos zubbonyról"): new sections at the end of chapter 4,
the menu rows, the Jolly Roger's dagger."""


def images():
    return ['sp_mode', 'sp_menu', 'sp_orders', 'sp_photo', 'sp_phold', 'sp_mines', 'sp_mhit', 'sp_harb', 'sp_char',
            'sp_chelp', 'sp_help', 'sp_news', 'sp_news6', 'sp_award', 'sp_bar', 'sp_full']


def sections(hu):
    if hu:
        return '''<h3>Különleges bevetések</h3>
<p>Hat önálló küldetés a karrier mellett, saját kitüntetésekért. A <b>KÜLÖNLEGES BEVETÉSEK</b> a főmenü <b>KARRIER FOLYTATÁSA</b> pontja alatt van, így <b>csak akkor érhető el, ha fut egy karrier</b> (van THEDEEP.CAR, és a 35. küldetés még nincs meg). Az almenü sorai: KÖVETKEZŐ KARRIERKÜLDETÉS, KÜLÖNLEGES BEVETÉSEK, VISSZA (a főmenübe). A pont a hat bevetés listáját nyitja; a már teljesítettek mellett „TELJESÍTVE” áll. Egy teljesített bevetés újra játszható, de kitüntetést csak egyszer ér.</p>
<figure class="half"><img src="img/sp_mode_hu.png"> <img src="img/sp_menu_hu.png"><figcaption>Balra: a KARRIER FOLYTATÁSA almenüje. Jobbra: a hat bevetés, kettő már teljesítve.</figcaption></figure>
<ul>
<li><b>A karriert nem érinti:</b> a bevetés nem ad tonnát, nem lépteti a küldetésszámot, nem változtat a legénységen és az utánpótlás-mérlegen. A kudarc sem kerül semmibe. A bevetés közben is lehet menteni és betölteni (<kbd>F1</kbd>, <kbd>F2</kbd>).</li>
<li><b>A jel a karrierbe kerül:</b> a sikeres bevetés után a játék újra beolvassa a karriert, és csak akkor írja bele a jelet, ha még ugyanaz a karrier fut (nem indítottál közben újat). Az újság után a zubbony lapja mutatja az új kitüntetést.</li>
<li><b>Egy billentyű:</b> az <kbd>ENTER</kbd> fényképez, aknát rak vagy indítja a búvárokat. A <kbd>H</kbd> lap megmutatja a feladatot, az állást és a MOST: sorban a következő lépést.</li>
<li><b>Mindig derült idő</b>, kórházhajó, parti célpont és szkúner nincs.</li>
</ul>
<table><tr><th style="width:24%">Bevetés</th><th style="width:16%">Indulás, idő</th><th>Feladat</th></tr>
<tr><td>1. A KONVOJ ARCKÉPE<br>(1941. február)</td><td>08:00, 14 óra</td><td>Fényképezz le 3 teherhajót egy konvojból (2 kísérő), és térj vissza.</td></tr>
<tr><td>2. AKNAZÁR<br>(1941. október)</td><td>02:00, 18 óra</td><td>Rakj aknát egy konvoj útjába; 2 hajó fusson rá. 4 torpedó van a hajón.</td></tr>
<tr><td>3. KIKÖTŐ A LENCSEVÉGEN<br>(1942. december)</td><td>07:00, 14 óra</td><td>Fényképezd le a kikötőben horgonyzó 4 hajót.</td></tr>
<tr><td>4. EMBERI TORPEDÓK<br>(1943. január)</td><td>21:00, 14 óra</td><td>Juttasd be a búvárokat (Chariot emberi torpedók) a kikötőbe.</td></tr>
<tr><td>5. ZÁR A KIKÖTŐ ELŐTT<br>(1943. március)</td><td>01:00, 20 óra</td><td>Aknazár a kikötőből kifutó konvoj útjába; 2 hajó fusson rá.</td></tr>
<tr><td>6. BENT A KIKÖTŐBEN<br>(1943. június)</td><td>01:00, 14 óra</td><td>Menj be a háló kapuján, süllyessz el 2 hajót a 4-ből, és gyere ki.</td></tr>
</table>
<figure><img src="img/sp_orders_hu.png" style="width:70%"><figcaption>A 2. bevetés parancsa: a feladat sorában a billentyű is ott van.</figcaption></figure>
<h4>Fényképezés (1. és 3.)</h4>
<p>A periszkóp (vagy a híd) közepére állított <b>teherhajót</b> az <kbd>ENTER</kbd> fényképezi le. Jó kép csak akkor készül, ha a hajó 4°-on belül van a kép közepén, <b>nappal</b>, legfeljebb <b>1000 m</b>-ről, nagyítással (X4) <b>3000 m</b>-ről, és legalább <b>30°</b>-kal oldalról látszik (nem orrból vagy farból). Minden hajó csak egyszer számít. Filmkorlát nincs. Ha valami nem jó, az üzenetsor megmondja: „TÚL MESSZE: 1 KM, NAGYÍTÁSSAL 3 KM”, „OLDALRÓL FÉNYKÉPEZD LE!”, „SÖTÉT VAN A FÉNYKÉPHEZ”, „ERRŐL A HAJÓRÓL MÁR VAN KÉP”, „NINCS TEHERHAJÓ A KÉP KÖZEPÉN”. A jó képnél: „FÉNYKÉP KÉSZ: 1/3”.</p>
<p>Amíg a képek nincsenek meg, <b>nem támadhatsz</b>: egy kilőtt torpedó vagy ágyúlövés azonnal kudarc („TÁMADÁS A FÉNYKÉPEK ELŐTT”). Ha felfedeznek, az nem kudarc, csak a kísérők vadászni kezdenek. A 3. bevetésben a hajók a háló mögött horgonyoznak, ezért 1,3 km-nél közelebb nem jutsz: nagyítással kell fényképezni.</p>
<figure class="half"><img src="img/sp_photo_hu.png"> <img src="img/sp_phold_hu.png"><figcaption>Balra: a kikötő hajója X4 nagyítással, mögötte a kikötőváros; „FÉNYKÉP KÉSZ: 1/4”. Jobbra: torpedó a képek előtt: a küldetés elbukott.</figcaption></figure>
<h4>Aknarakás (2. és 5.)</h4>
<p>8 akna van a hajón (a tartaléktorpedók helyén). Az <kbd>ENTER</kbd> egy aknát tesz le ott, ahol a hajó áll, legfeljebb <b>30 m</b> mélységben; két akna között 60 másodpercnek el kell telnie („A KÖVETKEZŐ AKNÁT MÉG KÉSZÍTIK”). Az akna <b>10 perc múlva élesedik</b>; utána minden hajó, amely 120 m-en belülre ér, aknára fut (a kísérők is számítanak). Vigyázz: a <b>saját hajód</b> is aknára fut, ha egy éles akna 60 m-én belülre ér. A konvoj egyenes úton halad, nem cikkcakkozik; útját a térképen 3 km-enként fehér pontok mutatják. A 2. bevetésben az út északról délre fut (x = 40 km), az 5.-ben a kikötőből vezet kifelé 170° felé. Ha egy konvoj elment, 15 perccel később jön a következő.</p>
<figure class="half"><img src="img/sp_mines_hu.png"> <img src="img/sp_mhit_hu.png"><figcaption>Balra: a konvoj útja fehér pontokkal, rajta a lerakott aknák (sárga: még nem éles, piros: éles). Jobbra: hajó futott az aknára.</figcaption></figure>
<h4>Az ellenséges kikötő (3., 4. és 6.)</h4>
<p>A kikötő a körzet északnyugati sarkában van, a szicíliai parton. Négy hajó horgonyoz benne. A bejáratot <b>tengeralattjáró-háló</b> zárja: kelet–nyugati irányban 6,1 és 13,3 km között, a 9 km-es vonalon, és a keleti végén észak felé a partig. A térképen szaggatott fekete vonal. A háló <b>kapuja</b> (9,6–10,2 km) <b>csak a 6. bevetésben</b> van nyitva. Ha a hajó a hálónak ütközik, megáll, és riasztja az őröket („HÁLÓ! NEM JUTUNK ÁT, RIASZTOTTAK!”); hátramenettel szabadulsz. A torpedó is fennakad a hálón („A TORPEDÓ A HÁLÓBA FUTOTT”).</p>
<p>A háló előtt két torpedónaszád őrjáratozik a 9,7 km-es vonalon, mindkettő a maga felén, 16 percenként fordulva. <b>Amíg nem riasztották őket</b> (torpedó, háló, robbanás), és nem vadásznak, <b>1024 m-nél távolabbról semmit sem vesznek észre</b>. A kikötőváros a horizonton ugyanolyan házsor, mint a Grand Harbour.</p>
<figure><img src="img/sp_harb_hu.png" style="width:70%"><figcaption>A 6. bevetés térképe: a háló a kapuval, mögötte a négy horgonyzó hajó, előtte a két őr.</figcaption></figure>
<h4>Emberi torpedók (4.)</h4>
<p>Éjjel, a felszínen, <b>álló</b> hajóval, a kapu helyétől (9,9 km; 9 km) <b>1–4 km</b>-re nyomd meg az <kbd>ENTER</kbd>-t: „A TORPEDÓK VÍZRE SZÁLLNAK: 5 PERC”. Ha közben elindulsz vagy merülsz, a vízre szállás megszakad. Utána a búvárok elindulnak („40 PERC”), te rejtőzz el. 40 perc múlva felrobbannak a töltetek: 2 hajó elsüllyed, a feladat teljesült, az őrök riadót kapnak („ROBBANÁSOK A KIKÖTŐBEN! VÁRD ŐKET!”). A búvárokat a térképen jelölt körön belül (500 m) <b>3 percig állva a felszínen</b> veheted fel („MIND A NÉGY BÚVÁR A FEDÉLZETEN!”). Ha 50 percen belül nem jön össze, a búvárok elvesznek, de a bevetés így is sikeres.</p>
<figure class="half"><img src="img/sp_char_hu.png"> <img src="img/sp_chelp_hu.png"><figcaption>Balra: a vízre szállás éjjel. Jobbra: a <kbd>H</kbd> lap, amíg a búvárok dolgoznak.</figcaption></figure>
<h4>Rajtaütés a kikötőben (6.)</h4>
<p>Menj be a háló kapuján, süllyessz el 2 hajót a négy közül, gyere ki ugyanott, és térj haza. A <kbd>H</kbd> lap MOST: sora szerint: „MENJ BE A HÁLÓ KAPUJÁN”, bent „BENT VAGY: SÜLLYESZTS, ÉS KIFELÉ!”.</p>
<figure class="half"><img src="img/sp_help_hu.png"> <img src="img/sp_news6_hu.png"><figcaption>Balra: a <kbd>H</kbd> lap a 6. bevetésben. Jobbra: az újság a rajtaütés után.</figcaption></figure>
<h4>Újság, kitüntetések</h4>
<p>A sikeres bevetés után a Máltai Hírlap saját címmel ír róla („AKNÁRA FUTOTT A KONVOJ”, „KÉPEK AZ ELLENSÉGRŐL”, „RAJTAÜTÉS A KIKÖTŐBEN”). Az első teljesítés után a zubbony lapja az új kitüntetést mutatja („KITÜNTETÉS: GYÖRGY-ÉREM”), és a „KÜLÖNLEGES BEVETÉS: n / 6” sort. A különleges kitüntetések a zubbony <b>jobb mellére</b> kerülnek (a képen balra); a második azonos fajtájú bevetésért fehér pánt jár a szalagra („+ PÁNT”). A kalózlobogón minden teljesített bevetés egy tőr.</p>
<table><tr><th>Bevetés</th><th>Kitüntetés</th><th>Szalag és érem</th></tr>
<tr><td>Fényképezés (1., 3.)</td><td>HOLLAND BRONZKERESZT</td><td>narancs szalag kék középcsíkkal, bronz kereszt</td></tr>
<tr><td>Aknarakás (2., 5.)</td><td>GYÖRGY-ÉREM</td><td>piros szalag öt keskeny kék csíkkal, kerek ezüstérem</td></tr>
<tr><td>Kikötő (4., 6.)</td><td>FRANCIA BECSÜLETREND</td><td>piros szalag, fehér zománccsillag arany közepével</td></tr>
<tr><td>Mind a hat</td><td>ARANY TENGERALATTJÁRÓ</td><td>a szalagok fölött; a játék saját jelvénye, a valóságban nem létezett</td></tr>
</table>
<figure class="half"><img src="img/sp_news_hu.png"> <img src="img/sp_award_hu.png"><figcaption>Balra: az újság az aknazár után. Jobbra: a György-érem a jobb mellen.</figcaption></figure>
<figure><img src="img/sp_bar_hu.png" style="width:70%"><figcaption>Négy bevetés (1., 3., 4., 6.) után: a Holland bronzkereszt és a Francia becsületrend, mindkettő pánttal; a lap alján az épp kapott pánt („+ PÁNT”).</figcaption></figure>
<figure><img src="img/sp_full_hu.png"><figcaption><b>A teljes zubbony:</b> a legmagasabb rang (sorhajókapitány) és minden kitüntetés: balra fent az arany tengeralattjáró a három különleges kitüntetés fölött, pánttal; jobbra a rendes szalagok és érmek a pántokkal és a tölgyfalevéllel, alattuk a bónuszfeladatok öt kitüntetése (23. fejezet).</figcaption></figure>
'''
    return '''<h3>Special operations</h3>
<p>Six missions of their own beside the career, for decorations of their own. <b>SPECIAL OPERATIONS</b> sits under <b>CONTINUE CAREER</b> in the main menu, so it is <b>there only while a career is running</b> (THEDEEP.CAR exists and mission 35 is not done yet). The submenu lines are NEXT CAREER MISSION, SPECIAL OPERATIONS, BACK (to the main menu). It opens the list of the six; those done are marked "DONE". A done operation can be played again, but it is decorated only once.</p>
<figure class="half"><img src="img/sp_mode_en.png"> <img src="img/sp_menu_en.png"><figcaption>Left: the submenu of CONTINUE CAREER. Right: the six operations, two of them done.</figcaption></figure>
<ul>
<li><b>The career is not touched:</b> an operation gives no tonnage, does not move the mission number, changes neither the crew nor the supply balance. A failure costs nothing either. You can save and load during an operation (<kbd>F1</kbd>, <kbd>F2</kbd>).</li>
<li><b>The mark goes into the career:</b> after a successful operation the game reads the career again and writes the mark only if it is still the same career (you have not started a new one meanwhile). After the newspaper the jacket page shows the new decoration.</li>
<li><b>One key:</b> <kbd>ENTER</kbd> takes a picture, lays a mine or launches the divers. The <kbd>H</kbd> page shows the task, the progress and on the NOW: line the next step.</li>
<li><b>Always clear weather</b>; no hospital ship, coast targets or schooners.</li>
</ul>
<table><tr><th style="width:24%">Operation</th><th style="width:16%">Start, time</th><th>Task</th></tr>
<tr><td>1. PORTRAIT OF A CONVOY<br>(February 1941)</td><td>08:00, 14 hours</td><td>Photograph 3 merchant ships of a convoy (2 escorts) and return.</td></tr>
<tr><td>2. THE MINE BARRIER<br>(October 1941)</td><td>02:00, 18 hours</td><td>Lay mines across the route of a convoy; 2 ships must hit them. 4 torpedoes on board.</td></tr>
<tr><td>3. HARBOUR IN FOCUS<br>(December 1942)</td><td>07:00, 14 hours</td><td>Photograph the 4 ships at anchor in the harbour.</td></tr>
<tr><td>4. HUMAN TORPEDOES<br>(January 1943)</td><td>21:00, 14 hours</td><td>Get the divers (Chariot human torpedoes) into the harbour.</td></tr>
<tr><td>5. BLOCKADE BY MINES<br>(March 1943)</td><td>01:00, 20 hours</td><td>Mines across the route of a convoy leaving the harbour; 2 ships must hit them.</td></tr>
<tr><td>6. INSIDE THE HARBOUR<br>(June 1943)</td><td>01:00, 14 hours</td><td>Go in through the gate of the net, sink 2 of the 4 ships, come out.</td></tr>
</table>
<figure><img src="img/sp_orders_en.png" style="width:70%"><figcaption>The orders of operation 2: the task line names the key too.</figcaption></figure>
<h4>Photography (1 and 3)</h4>
<p><kbd>ENTER</kbd> photographs the <b>merchant ship</b> in the middle of the periscope (or bridge) view. A good picture needs the ship within 4° of the middle, <b>daylight</b>, at most <b>1000 m</b>, with zoom (X4) <b>3000 m</b>, and at least <b>30°</b> off her bow and stern. Each ship counts once. There is no film limit. When something is wrong the message line says so: "TOO FAR: 1 KM, WITH ZOOM 3 KM", "TAKE HER FROM THE SIDE!", "TOO DARK FOR A PICTURE", "YOU HAVE THIS SHIP ALREADY", "NO MERCHANT IN THE MIDDLE". A good one: "PICTURE TAKEN: 1/3".</p>
<p>Until the pictures are done you <b>must not attack</b>: a torpedo or a gun round fails the mission at once ("ATTACK BEFORE THE PICTURES"). Being detected is not a failure, the escorts just start hunting. In operation 3 the ships lie behind the net, so you cannot get closer than 1.3 km: use the zoom.</p>
<figure class="half"><img src="img/sp_photo_en.png"> <img src="img/sp_phold_en.png"><figcaption>Left: a ship in the harbour at X4, the town behind her; "PICTURE TAKEN: 1/4". Right: a torpedo before the pictures: the mission is lost.</figcaption></figure>
<h4>Minelaying (2 and 5)</h4>
<p>The boat carries 8 mines (in the place of the spare torpedoes). <kbd>ENTER</kbd> lays one where the boat is, at most <b>30 m</b> deep; 60 seconds must pass between two ("THE NEXT MINE IS NOT READY YET"). A mine is <b>live after 10 minutes</b>; then every ship that comes within 120 m hits it (escorts count). Careful: <b>your own boat</b> hits a live mine within 60 m too. The convoy keeps to a straight route without zigzags; the chart shows it with white dots every 3 km. In operation 2 it runs north to south (x = 40 km), in operation 5 it leads out of the harbour towards 170°. When a convoy is gone the next one comes 15 minutes later.</p>
<figure class="half"><img src="img/sp_mines_en.png"> <img src="img/sp_mhit_en.png"><figcaption>Left: the route of the convoy in white dots, the mines on it (yellow: not live yet, red: live). Right: a ship has hit a mine.</figcaption></figure>
<h4>The enemy harbour (3, 4 and 6)</h4>
<p>The harbour lies in the north-western corner of the area, on the Sicilian coast. Four ships lie at anchor in it. An <b>anti-submarine net</b> closes it: east to west from 6.1 to 13.3 km on the 9 km line, and from its eastern end north to the shore. On the chart it is a dashed black line. Its <b>gate</b> (9.6–10.2 km) is open <b>only in operation 6</b>. A boat that runs into the net stops and the guards are warned ("THE NET! NO WAY, THEY ARE WARNED!"); go astern to get free. Torpedoes stop in the net too ("THE TORPEDO RAN INTO THE NET").</p>
<p>Two torpedo boats patrol the 9.7 km line in front of the net, each on her own half, turning every 16 minutes. <b>Until they are warned</b> (a torpedo, the net, an explosion) or are hunting, they <b>notice nothing beyond 1024 m</b>. The town on the horizon is the same row of buildings as Grand Harbour's.</p>
<figure><img src="img/sp_harb_en.png" style="width:70%"><figcaption>The chart of operation 6: the net with its gate, the four ships at anchor behind it, the two guards in front.</figcaption></figure>
<h4>Human torpedoes (4)</h4>
<p>At night, on the surface, <b>stopped</b>, <b>1–4 km</b> from the gate point (9.9 km; 9 km) press <kbd>ENTER</kbd>: "LAUNCHING THE CHARIOTS: 5 MINUTES". Moving or diving meanwhile stops the launch. Then the divers are away ("40 MINUTES"): hide. After 40 minutes the charges go off: 2 ships sink, the task is done, the guards are warned ("EXPLOSIONS IN THE HARBOUR! WAIT!"). Pick the divers up by staying <b>stopped on the surface for 3 minutes</b> inside the ring on the chart (500 m) ("ALL FOUR DIVERS ARE ON BOARD!"). If that does not happen within 50 minutes, the divers are lost, but the operation is still a success.</p>
<figure class="half"><img src="img/sp_char_en.png"> <img src="img/sp_chelp_en.png"><figcaption>Left: launching at night. Right: the <kbd>H</kbd> page while the divers work.</figcaption></figure>
<h4>The raid inside the harbour (6)</h4>
<p>Go in through the gate of the net, sink 2 of the four ships, come out the same way and go home. The NOW: line of the <kbd>H</kbd> page: "GO IN THROUGH THE GATE OF THE NET", inside "YOU ARE INSIDE: SINK THEM, GET OUT".</p>
<figure class="half"><img src="img/sp_help_en.png"> <img src="img/sp_news6_en.png"><figcaption>Left: the <kbd>H</kbd> page in operation 6. Right: the paper after the raid.</figcaption></figure>
<h4>Newspaper, decorations</h4>
<p>After a successful operation the Malta Gazette has a headline of its own ("CONVOY RUNS ONTO MINES", "THE ENEMY IN PICTURES", "HARBOUR RAIDED"). After the first success the jacket page shows the new decoration ("AWARDED: GEORGE MEDAL") and the line "SPECIAL OPERATIONS: n / 6". The special decorations go on the <b>right breast</b> of the jacket (left in the picture); a second operation of the same kind adds a white bar to the ribbon ("+ BAR"). On the Jolly Roger every operation done is a dagger.</p>
<table><tr><th>Operation</th><th>Decoration</th><th>Ribbon and medal</th></tr>
<tr><td>Photography (1, 3)</td><td>DUTCH BRONZE CROSS</td><td>orange ribbon with a blue middle stripe, bronze cross</td></tr>
<tr><td>Minelaying (2, 5)</td><td>GEORGE MEDAL</td><td>red ribbon with five narrow blue stripes, round silver medal</td></tr>
<tr><td>Harbour (4, 6)</td><td>LEGION OF HONOUR</td><td>red ribbon, white enamel star with a gold centre</td></tr>
<tr><td>All six</td><td>GOLD SUBMARINE BADGE</td><td>above the ribbons; the game's own badge, it did not exist in reality</td></tr>
</table>
<figure class="half"><img src="img/sp_news_en.png"> <img src="img/sp_award_en.png"><figcaption>Left: the paper after the mine barrier. Right: the George Medal on the right breast.</figcaption></figure>
<figure><img src="img/sp_bar_en.png" style="width:70%"><figcaption>After four operations (1, 3, 4, 6): the Dutch Bronze Cross and the Legion of Honour, both with a bar; at the bottom the bar just awarded ("+ BAR").</figcaption></figure>
<figure><img src="img/sp_full_en.png"><figcaption><b>The complete jacket:</b> the highest rank (captain) and every decoration: top left the gold submarine above the three special decorations with their bars; right the regular ribbons and medals with their bars and the oak leaf, below them the five decorations of the bonus tasks (chapter 23).</figcaption></figure>
'''


def apply(s, hu, sub):
    if hu:
        s = sub(s, 'hogy ugyanazt a küldetést újra játszd (25. fejezet).</td></tr>',
                'hogy ugyanazt a küldetést újra játszd (25. fejezet).</td></tr>\n<tr><td>KÜLÖNLEGES BEVETÉSEK</td><td>Csak futó karrier mellett látszik: hat önálló bevetés (fényképezés, aknarakás, rajtaütés a kikötőben) saját kitüntetésekért; a karriert nem érinti (lásd lent).</td></tr>')
        s = sub(s, '<tr><td>Tőr</td><td>Különleges akció: partraszállás vagy mentés', '<tr><td>Tőr</td><td>Különleges akció: partraszállás, mentés, parti célpont vagy teljesített különleges bevetés (4. fejezet)')
        s = sub(s, '<figure><img src="img/name_hu.png"><figcaption>14. ábra – A parancsnok nevének megadása új karrier indításakor.</figcaption></figure>',
                '<figure><img src="img/name_hu.png"><figcaption>14. ábra – A parancsnok nevének megadása új karrier indításakor.</figcaption></figure>\n' + sections(hu))
    else:
        s = sub(s, 'to play the same mission again (chapter 25).</td></tr>',
                'to play the same mission again (chapter 25).</td></tr>\n<tr><td>SPECIAL OPERATIONS</td><td>Only while a career is running: six operations of their own (photography, minelaying, raids on a harbour) for decorations of their own; the career is not touched (see below).</td></tr>')
        s = sub(s, '<tr><td>Dagger</td><td>A special action: landing party or rescue', '<tr><td>Dagger</td><td>A special action: landing party, rescue, coast target or a special operation done (chapter 4)')
        s = sub(s, '<figure><img src="img/name_en.png"><figcaption>Figure 14 – Entering the commander’s name when starting a new career.</figcaption></figure>',
                '<figure><img src="img/name_en.png"><figcaption>Figure 14 – Entering the commander’s name when starting a new career.</figcaption></figure>\n' + sections(hu))
    return s
