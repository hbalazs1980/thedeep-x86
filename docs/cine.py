"""Manual chapter 24: the animated history scenes (EP BUILD 276 design, PC graphics)."""
SC = [  # mission before which it plays, HU name, EN name, HU what, EN what
    (1, 'Taranto, 1940. november 11.', 'Taranto, 11 November 1940',
     'Éjszakai Swordfish-támadás az olasz csataflotta ellen a tarantói kikötőben: légvédelmi tűz, torpedók, két találat, égő csatahajók.',
     'The night Swordfish attack on the Italian battle fleet in Taranto harbour: flak, torpedoes, two hits, battleships on fire.'),
    (6, 'Kerkennah, 1941. április 16.', 'Kerkennah, 16 April 1941',
     'Négy brit romboló éjjel szétlövi a tengelykonvojt; egy szállító elsüllyed, a Mohawkot torpedó éri.',
     'Four British destroyers shoot up the Axis convoy by night; a transport goes down, Mohawk is torpedoed.'),
    (11, 'Málta, 1941. október 21.', 'Malta, 21 October 1941',
     'A Force K két cirkálója és két rombolója befut a Grand Harbourba; a rakparton integető tömeg, sirályok, zászlók.',
     'The two cruisers and two destroyers of Force K steam into Grand Harbour; a waving crowd on the quay, gulls, flags.'),
    (16, 'Málta, 1942. február', 'Malta, February 1942',
     'Légitámadás Valletta ellen: Ju 88-asok és zuhanóbombázók, a 3,7 hüvelykes légvédelmi ágyú tüzel, a kikötő ég.',
     'An air raid on Valletta: Ju 88s and dive bombers, the 3.7-inch AA gun firing, the harbour burning.'),
    (21, 'Földközi-tenger, 1942. június', 'Mediterranean, June 1942',
     'A máltai konvoj a nyílt tengeren: bombázók, torpedóvetők, egy találat, a láthatáron feltűnik az olasz csataflotta.',
     'The Malta convoy at sea: bombers, torpedo planes, a hit, and the Italian battle fleet appearing on the horizon.'),
    (26, 'El Alamein, 1942. október 23.', 'El Alamein, 23 October 1942',
     'Este 21.40-kor egyszerre szólal meg a brit tüzérség; harckocsik és gyalogság indul a sivatagi éjszakában.',
     'At 9.40 p.m. the British guns all open fire at once; tanks and infantry move off in the desert night.'),
    (31, 'Tunisz, 1943. május', 'Tunis, May 1943',
     'Tunisz eleste: brit harckocsik, foglyok menete, a hajókon menekülők Szicília felé.',
     'The fall of Tunis: British tanks, a column of prisoners, the last ships fleeing towards Sicily.'),
    (35, 'Málta, 1944', 'Malta, 1944',
     'Hazatérés: a hajód utoljára fut be a Grand Harbourba, a bástyákon ünneplő város, tűzijáték.',
     'Homecoming: your boat enters Grand Harbour for the last time, the city cheering on the bastions, fireworks.'),
]

def chapter(hu):
    L = 'hu' if hu else 'en'
    rows = ''.join('<tr><td>%s</td><td><b>%s</b></td><td>%s</td></tr>\n' % (
        ('a 35. után' if m == 35 else 'a %d. előtt' % m) if hu else ('after 35' if m == 35 else 'before %d' % m), hn if hu else en, ht if hu else et)
        for m, hn, en, ht, et in SC)
    figs = ''.join('<figure class="half"><img src="img/cine%d_%s.png"> <img src="img/cine%d_%s.png"><figcaption>%s</figcaption></figure>\n' % (
        k, L, k + 1, L, (SC[k][1] if hu else SC[k][2]) + ' · ' + (SC[k + 1][1] if hu else SC[k + 1][2])) for k in range(0, 8, 2))
    if hu:
        return '''<h2 class="brk">24. Történelmi átvezetők</h2>
<p>A karrier hat év háborúját nyolc rövid, rajzolt és mozgó jelenet köti össze. Mindegyik 14-15 másodperces, saját zenéje és hangjai vannak, alul két-három rövid felirat mondja el, mi történt. A jelenetek a karrier 1., 6., 11., 16., 21., 26. és 31. küldetésének eligazítása előtt jönnek, a nyolcadik pedig a 35. küldetés után, a karrier záróképe előtt.</p>
<table><tr><th>Mikor</th><th>Jelenet</th><th>Mit látsz</th></tr>
''' + rows + '''</table>
<ul>
<li><kbd>SPACE</kbd>, <kbd>ENTER</kbd>, <kbd>ESC</kbd> vagy a botkormány tűzgombja átugorja a jelenetet.</li>
<li>Ha egy küldetés nem sikerül, és újrakezded, a jelenet nem jön újra. Új karrierben elölről látod őket.</li>
<li>A <b>BEÁLLÍTÁSOK</b> 2. oldalán a <b>TÖRTÉNELEM: BE / KI</b> kapcsolja ki vagy be őket. A beállítás a THEDEEP.CFG-be kerül.</li>
<li>A főmenü <b>ELŐREHALADÁS → TÖRTÉNELEM</b> pontjában a karrier által már elért jeleneteket bármikor újranézheted, kikapcsolt kapcsolónál is.</li>
<li>A szövegek és az események sorrendje az Enterprise 128-as változatéval egyezik; a PC a saját 640×480-as, 256 színes grafikájával rajzolja őket (festett háttér, mozgó hajók és repülők, árnyalt füst, lángok, villanások). A jelenetek a THEDEEP.CIN fájlban vannak, egy 486DX2-66-on is 50 képkocka/másodperccel futnak.</li>
<li>A történelmi háttér a 4. fejezetben olvasható. <b>Az utolsó jelenet kitalált:</b> a HMS Undertow, a te hajód, a játék szereplője; a 10. flottilla eredményei (több mint 400 ezer tonna) valósak.</li>
</ul>
<figure class="half"><img src="img/set2_hu.png"> <img src="img/history_hu.png"><figcaption>Balra: BEÁLLÍTÁSOK 2/3, TÖRTÉNELEM: BE. Jobbra: ELŐREHALADÁS → TÖRTÉNELEM, a karrier elején még csak a tarantói jelenet érhető el.</figcaption></figure>
''' + figs
    return '''<h2 class="brk">24. History scenes</h2>
<p>Eight short drawn and animated scenes link the six years of war in the career. Each lasts 14-15 seconds, has its own music and sounds, and two or three short captions tell what happened. They come before the briefing of career missions 1, 6, 11, 16, 21, 26 and 31, and the eighth after mission 35, before the closing picture of the career.</p>
<table><tr><th>When</th><th>Scene</th><th>What you see</th></tr>
''' + rows + '''</table>
<ul>
<li><kbd>SPACE</kbd>, <kbd>ENTER</kbd>, <kbd>ESC</kbd> or the joystick fire button skips the scene.</li>
<li>If a mission fails and you start it again, the scene does not come again. A new career shows them from the start.</li>
<li><b>HISTORY: ON / OFF</b> on page 2 of <b>SETTINGS</b> switches them off or on. The setting is kept in THEDEEP.CFG.</li>
<li><b>PROGRESS → HISTORY</b> in the main menu replays the scenes your career has reached, at any time, even with the switch off.</li>
<li>The captions and the order of events are those of the Enterprise 128 version; the PC draws them with its own 640×480, 256-colour graphics (painted backgrounds, moving ships and aircraft, shaded smoke, flames, flashes). The scenes are in THEDEEP.CIN and run at 50 frames a second on a 486DX2-66 too.</li>
<li>The historical background is in chapter 4. <b>The last scene is fictional:</b> HMS Undertow, your boat, belongs to the game; the record of the 10th Flotilla (over 400,000 tons) is real.</li>
</ul>
<figure class="half"><img src="img/set2_en.png"> <img src="img/history_en.png"><figcaption>Left: SETTINGS 2/3, HISTORY: ON. Right: PROGRESS → HISTORY; at the start of a career only the Taranto scene is there.</figcaption></figure>
''' + figs
