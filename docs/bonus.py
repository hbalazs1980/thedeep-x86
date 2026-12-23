"""Chapter 23: bonus tasks and the bonus-only decorations (EP design 2026-12-21)."""
from PIL import Image

TASKS = [  # mission, HU name, EN name, HU task, EN task, HU condition, EN condition
    (5, 'ÉJSZAKAI TÁMADÁS', 'NIGHT ATTACK', 'SÜLLYESZD EL A KÍSÉRŐT IS!', 'SINK THE ESCORT TOO!',
     'a fő feladat után 1 romboló vagy torpedónaszád elsüllyed', 'after the main task 1 destroyer or torpedo boat sinks'),
    (7, 'CSAPATSZÁLLÍTÓK', 'TROOP TRANSPORTS', 'EGY SZÁLLÍTÓ SE ÉRJEN CÉLBA!', 'LET NO TRANSPORT GET THROUGH!',
     'mind a 4 kereskedelmi hajó elsüllyed (az egész küldetésben)', 'all 4 merchant ships sink (over the whole mission)'),
    (9, 'A 10. FLOTTILLA', 'THE TENTH FLOTILLA', 'SÜLLYESZD EL A TENGERALATTJÁRÓT!', 'SINK THE ITALIAN SUBMARINE!',
     '1 olasz tengeralattjáró elsüllyed (az egész küldetésben)', '1 Italian submarine sinks (over the whole mission)'),
    (12, 'A DUISBURG-KONVOJ', 'THE DUISBURG CONVOY', 'SÜLLYESSZ EL EGY KÍSÉRŐT!', 'SINK AN ESCORT!',
     'a fő feladat után 1 romboló vagy torpedónaszád elsüllyed (ahogy az Upholder a Libecciót)', 'after the main task 1 destroyer or torpedo boat sinks (as Upholder sank Libeccio)'),
    (17, 'SZIRTI VIZEKEN', 'AFTER SIRTE', 'LŐJ LE EGY REPÜLŐGÉPET!', 'SHOOT DOWN AN AIRCRAFT!',
     'a fő feladat után 1 repülőgép lezuhan a Lewis-géppuskától', 'after the main task 1 aircraft falls to the Lewis gun'),
    (20, 'BENGÁZI KONVOJOK', 'BENGHAZI CONVOYS', 'SÜLLYESSZ EL MÉG KÉT HAJÓT!', 'SINK TWO MORE SHIPS!',
     'a fő feladat után még 2 hajó elsüllyed, bármilyen típus', 'after the main task 2 more ships sink, of any type'),
    (23, 'PEDESTAL', 'PEDESTAL', 'ÉRJ HAZA LEGFELJEBB 25 % KÁRRAL!', 'HOME WITH AT MOST 25 % DAMAGE!',
     'kikötés Máltán legfeljebb 25% összsérüléssel (SÉRÜL. cső)', 'docking in Malta with at most 25% total damage (DAMAGE tube)'),
    (27, 'FÁKLYA', 'TORCH', 'SÜLLYESSZ EL KÉT KÍSÉRŐT!', 'SINK TWO ESCORTS!',
     'a fő feladat után 2 romboló vagy torpedónaszád elsüllyed', 'after the main task 2 destroyers or torpedo boats sink'),
    (30, 'BIZERTA', 'BIZERTA', 'ÉRJ HAZA 6 ÓRÁN BELÜL!', 'BE HOME WITHIN 6 HOURS!',
     'kikötés Máltán a bónusz bejelentése után 6 játékórán belül; ha letelt, MEGHIÚSULT', 'docking in Malta within 6 game hours of the bonus announcement; once that is over, FAILED'),
    (33, 'HUSKY', 'HUSKY', 'SÜLLYESSZ EL EGY KÍSÉRŐT!', 'SINK AN ESCORT!',
     'a fő feladat (a partraszállás biztosítása) után 1 romboló vagy torpedónaszád elsüllyed', 'after the main task (covering the landing) 1 destroyer or torpedo boat sinks'),
]
MEDALS = [  # HU, EN, HU when, EN when, ribbon HU, ribbon EN
    ('BRIT BIRODALOM RENDJE (OBE)', 'ORDER OF THE BRITISH EMPIRE', '5 teljesített bónuszfeladat', '5 bonus tasks completed',
     'rózsaszín szalag gyöngyszürke szegéllyel és középcsíkkal (katonai tagozat); aranyozott kereszt, közepén piros gyűrű', 'rose pink ribbon with pearl grey edges and centre stripe (military division); gilt cross with a red ring in the middle'),
    ('GÖRÖG HÁBORÚS KERESZT', 'GREEK WAR CROSS', 'az első teljesített bónuszfeladat, bármelyik', 'the first bonus task completed, any of them',
     'kék szalag két fehér csíkkal; ezüst kereszt keresztbe tett kardokkal', 'blue ribbon with two white stripes; silver cross with crossed swords'),
    ('LENGYEL VITÉZSÉGI KERESZT', 'POLISH CROSS OF VALOUR', 'a 12. küldetés bónusza (a lengyel Sokół 1941 végén a máltai flottillában szolgált)', 'the bonus of mission 12 (the Polish Sokół served in the Malta flotilla in late 1941)',
     'karmazsin szalag két fehér csíkkal; vastag bronz kereszt, közepén ezüst sas', 'crimson ribbon with two white stripes; thick bronze cross with a silver eagle in the middle'),
    ('FRANCIA HADIKERESZT (PÁLMA)', 'CROIX DE GUERRE WITH PALM', 'a 27. küldetés (Fáklya, Észak-Afrika) bónusza', 'the bonus of mission 27 (Torch, North Africa)',
     'zöld-piros csíkos szalag bronz pálmával; bronz talpas kereszt keresztbe tett kardokkal', 'green and red striped ribbon with a bronze palm; bronze cross pattée with crossed swords'),
    ('AMERIKAI ÉRDEMLÉGIÓ', 'LEGION OF MERIT (USA)', 'a 33. küldetés (Husky, Szicília) bónusza', 'the bonus of mission 33 (Husky, Sicily)',
     'bíbor szalag fehér szegéllyel; fehér zománcos, piros szegélyű ötágú csillag arany közepű', 'purple-red ribbon with white edges; white enamel five-armed star with a red rim and a gold centre'),
    ('DSO HARMADSZOR (SZALAGSÁV)', 'SECOND BAR TO THE DSO', 'mind a 10 bónuszfeladat', 'all 10 bonus tasks',
     'második arany sáv a DSO szalagján (új érem nem jár)', 'a second gold bar on the DSO ribbon (no new medal)'),
]


def make(D, OUT, lang):
    im = Image.open('%s/shots/bnribbon_%s.png' % (D, lang)).convert('RGB').crop((372, 98, 500, 216))
    im.resize((im.width * 3, im.height * 3), Image.NEAREST).save('%s/img/bnribz_%s.png' % (OUT, lang))


def chapter(hu):
    L = 'hu' if hu else 'en'
    t = ''.join('<tr><td>%d. %s</td><td><b>%s</b></td><td>%s</td></tr>\n' % (m, hn if hu else en, ht if hu else et, hc if hu else ec)
                for m, hn, en, ht, et, hc, ec in TASKS)
    md = ''.join('<tr><td><b>%s</b></td><td>%s</td><td>%s</td></tr>\n' % (a if hu else b, c if hu else d, e if hu else f)
                 for a, b, c, d, e, f in MEDALS)
    if hu:
        return '''<h2 class="brk">23. Bónuszfeladatok és különleges kitüntetések</h2>
<p>A karrier tíz küldetésében, az 5.-től kezdve, van egy <b>nem kötelező bónuszfeladat</b>. Hogy mi az, csak a fő feladat teljesítése után derül ki. Ezekért a feladatokért hat új kitüntetés jár, amelyeket <b>csak bónuszfeladattal</b> lehet megszerezni.</p>
<ol>
<li>Az eligazítás parancslapjának utolsó sora jelzi, ha a küldetésben bónusz lesz: „+ NEM KÖTELEZŐ BÓNUSZFELADAT VÁRHATÓ”. A feladatot még nem árulja el.</li>
<li>A fő feladat teljesül („FELADAT TELJESÍTVE! VISSZA A KIKÖTŐBE!”), és egy játékperc múlva rádióüzenet hozza a bónuszt, például: „BÓNUSZ: SÜLLYESZD EL A KÍSÉRŐT IS!” A hosszabb üzeneteket az üzenetsor kisebb betűvel írja ki.</li>
<li>Innen a fő feladat már nem veszhet el. A bónuszt a máltai kikötésig bármikor teljesítheted, külön időkorlát nincs, csak a küldetés időkerete. Teljesüléskor nincs külön üzenet: a H lap mutatja élőben. A kísérős feladatoknál (5., 12., 27. és 33. küldetés) a bejelentés előtt elsüllyesztett kísérő is beszámít.</li>
<li>Bónuszos küldetésben a <kbd>H</kbd> lap alján új sor mutatja: „BÓNUSZFELADAT: ” és a feladat, alatta az állapota: A FŐ FELADAT UTÁN (még nem jött meg), FOLYAMATBAN, TELJESÍTVE vagy MEGHIÚSULT (a 30. küldetésben, ha letelt a 6 óra).</li>
<li>A kikötés után a kiértékelés a bónuszfeladatot, alatta azt, hogy sikerült-e: TELJESÍTVE vagy NEM TELJESÜLT. A zubbony lapján megjelenik az új kitüntetés („KITÜNTETÉS: …”), és az első teljesített bónusz után a „BÓNUSZFELADATOK: n/10” sor.</li>
</ol>
<p>Aki nem törődik a bónusszal, annak semmi sem változik: hazamegy, és a küldetés ugyanúgy sikeres. A rendes rangok és kitüntetések továbbra is a fő feladatokért járnak. Ha a bónusz közben elsüllyednek, az a szokásos veszteség, a küldetést újra kell kezdeni. A bónusz csak a megnyert küldetéssel együtt számít. A teljesített bónuszt a hadinapló a küldetés sorában, a próbák száma után sárga <b>B</b> betűvel jelzi.</p>
<figure class="half"><img src="img/bnorders_hu.png"> <img src="img/bnradio_hu.png"><figcaption>Balra: az 5. küldetés parancsa, alul „+ NEM KÖTELEZŐ BÓNUSZFELADAT VÁRHATÓ”. Jobbra: a fő feladat után az üzenetsorban a bónusz: „BÓNUSZ: SÜLLYESZD EL A KÍSÉRŐT IS!”</figcaption></figure>
<figure class="half"><img src="img/bnhpage_hu.png"> <img src="img/bndone_hu.png"><figcaption>A H lap alján a bónusz sora: balra FOLYAMATBAN, jobbra a kísérő elsüllyesztése után TELJESÍTVE.</figcaption></figure>
<figure class="half"><img src="img/bndebr_hu.png"> <img src="img/bnuni_hu.png"><figcaption>Balra: a kiértékelés alján a bónuszfeladat és TELJESÍTVE. Jobbra: a zubbony lapja: „BÓNUSZFELADATOK: 1/10”, és az 5. küldetés rendes kitüntetése mellett az első bónuszért járó Görög háborús kereszt. A zubbonyon a rendes szalagok és érmek alatt, a harmadik sorban a szalagja, a negyedikben az érme látszik.</figcaption></figure>
<h3>A tíz bónuszfeladat</h3>
<table><tr><th style="width:24%">Küldetés</th><th style="width:30%">Bónuszfeladat</th><th>Mikor teljesül</th></tr>
''' + t + '''</table>
<p>A számolós feladatoknál a fő feladat utáni süllyedések számítanak (5., 12., 17., 20., 27., 33.). Kivétel a 7. és a 9.: ott az egész küldetés számít, így a fő feladat előtt elsüllyesztett hajó is. A 23. és a 30. feladat a kikötéskor dől el; a 30. 6 órája a bónusz bejelentésétől számít. A társak (szövetséges egységek) süllyesztései nem számítanak.</p>
<h3>A hat különleges kitüntetés</h3>
<p>Négyet egy-egy konkrét bónuszért, kettőt a teljesített bónuszok számáért kapsz. Mindegyiknek van történelmi alapja: szövetséges államok valóban adtak ilyet a Földközi-tengeren harcoló brit tiszteknek, a DSO második szalagsávját pedig a legjobb máltai parancsnokok kapták meg. Egy küldetés után egyszerre több is járhat, például a 12. küldetés után, ha ez az első bónuszod, a Görög és a Lengyel kereszt.</p>
<table><tr><th style="width:30%">Kitüntetés</th><th style="width:36%">Mikor jár</th><th>Szalag és érem</th></tr>
''' + md + '''</table>
<figure><img src="img/bnribz_hu.png" style="width:55%"><figcaption>A zubbony kitüntetései mind a tíz bónusszal (háromszoros nagyítás): 1. sor a rendes kitüntetések szalagjai, 2. sor a rendes érmek, 3. sor a bónuszkitüntetések szalagjai (OBE, görög, lengyel, francia, amerikai), 4. sor a bónuszérmek. A DSO szalagján a két arany sáv a harmadik DSO jelvénye.</figcaption></figure>
<p>A bónusz nem kényelmi segítség, hanem nehezebb, választható feladat, ezért a BEÁLLÍTÁSOK-ban nincs kapcsolója.</p>
'''
    return '''<h2 class="brk">23. Bonus tasks and special decorations</h2>
<p>Ten career missions, from the 5th on, have an <b>optional bonus task</b>. What it is only comes out once the main task is done. Six new decorations go with these tasks, and they can <b>only be won with bonus tasks</b>.</p>
<ol>
<li>The last line of the orders page tells you when the mission has a bonus: "+ AN OPTIONAL BONUS TASK WILL FOLLOW". It does not give the task away yet.</li>
<li>The main task is done ("OBJECTIVE DONE! RETURN TO HARBOUR!"), and a game minute later a radio message brings the bonus, for example: "BONUS: SINK THE ESCORT TOO!" Long messages are written in a smaller font on the message line.</li>
<li>From now on the main task cannot be lost. You can complete the bonus any time before you dock in Malta; there is no separate time limit, only the mission's own. There is no separate message when it is done: the H page shows it live. In the escort tasks (missions 5, 12, 27 and 33) escorts sunk before the announcement count too.</li>
<li>In a bonus mission a new line at the bottom of the <kbd>H</kbd> page shows "BONUS TASK: " and the task, below it its state: AFTER THE OBJECTIVE (not told yet), IN PROGRESS, DONE or FAILED (in mission 30 once the 6 hours are over).</li>
<li>After docking the debriefing shows the bonus task and below it whether you made it: DONE or NOT DONE. The jacket page shows the new decoration ("AWARDED: …"), and after the first bonus completed the line "BONUS TASKS: n/10".</li>
</ol>
<p>If you ignore the bonus nothing changes: you go home and the mission is just as successful. The regular ranks and decorations are still given for the main tasks. Being sunk during the bonus is the usual loss, and the mission has to be played again. A bonus only counts together with the won mission. The patrol log marks a completed bonus with a yellow <b>B</b> after the number of attempts in the mission's row.</p>
<figure class="half"><img src="img/bnorders_en.png"> <img src="img/bnradio_en.png"><figcaption>Left: the orders for mission 5, "+ AN OPTIONAL BONUS TASK WILL FOLLOW" at the bottom. Right: after the main task the bonus on the message line: "BONUS: SINK THE ESCORT TOO!"</figcaption></figure>
<figure class="half"><img src="img/bnhpage_en.png"> <img src="img/bndone_en.png"><figcaption>The bonus line at the bottom of the H page: left IN PROGRESS, right DONE after the escort has been sunk.</figcaption></figure>
<figure class="half"><img src="img/bndebr_en.png"> <img src="img/bnuni_en.png"><figcaption>Left: the bonus task and DONE at the bottom of the debriefing. Right: the jacket page: "BONUS TASKS: 1/10", and beside the regular decoration of mission 5 the Greek War Cross for the first bonus. On the jacket it sits below the regular ribbons and medals: its ribbon in the third row, its medal in the fourth.</figcaption></figure>
<h3>The ten bonus tasks</h3>
<table><tr><th style="width:24%">Mission</th><th style="width:30%">Bonus task</th><th>When it is done</th></tr>
''' + t + '''</table>
<p>For the counting tasks the sinkings after the main task count (5, 12, 17, 20, 27, 33). Missions 7 and 9 are the exception: there the whole mission counts, so a ship sunk before the main task counts too. Tasks 23 and 30 are decided when you dock; the 6 hours of task 30 run from the bonus announcement. Sinkings by friendly units do not count.</p>
<h3>The six special decorations</h3>
<p>Four are given for one particular bonus each, two for the number of bonus tasks completed. Each has a historical basis: allied states really gave such awards to British officers fighting in the Mediterranean, and the best Malta commanders received the second bar to the DSO. More than one can come after a single mission, for example the Greek and the Polish cross after mission 12 if it is your first bonus.</p>
<table><tr><th style="width:30%">Decoration</th><th style="width:36%">When it is given</th><th>Ribbon and medal</th></tr>
''' + md + '''</table>
<figure><img src="img/bnribz_en.png" style="width:55%"><figcaption>The jacket's decorations with all ten bonuses (three times enlarged): row 1 the regular ribbons, row 2 the regular medals, row 3 the bonus ribbons (OBE, Greek, Polish, French, American), row 4 the bonus medals. The two gold bars on the DSO ribbon are the second bar.</figcaption></figure>
<p>The bonus is not a convenience aid but a harder, optional task, so it has no switch in SETTINGS.</p>
'''
