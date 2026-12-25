"""Torpedo failures (his choice 2026-12-25 "Kapcsoló, és ritkább hibák", default on): the switch on page 3 of
SETTINGS, half the duds and erratic runs, plainly told; the rows in chapter 3 and the torpedo section."""


def apply(s, hu, sub):
    if hu:
        s = sub(s, 'csak a periszkópban a nyomsávjukat.</td></tr>',
                'csak a periszkópban a nyomsávjukat.</td></tr>\n<tr><td>TORPEDÓHIBÁK: BE / KI</td><td>Alapból BE: a torpedók néha nem robbannak, vagy rendellenesen futnak, mint a háborúban (10. fejezet). KI: nincs csütörtök és rendellenes futás (a sérült torpedótér is csak bekapcsolt hibáknál ront rajtuk); a mély futási mélység továbbra is működik. A beállítás a THEDEEP.CFG-be kerül.</td></tr>')
        s = sub(s, '<li>Kb. 10%-uk nem robban („A TORPEDÓ NEM ROBBANT!”).</li>',
                '<li><b>Torpedóhibák</b> (a BEÁLLÍTÁSOK 3. oldalán a TORPEDÓHIBÁK: BE / KI, alapból BE; kikapcsolva egyik sincs): kb. 5%-uk nem robban, pirosan jelzi az üzenetsor: „A TORPEDÓ NEM ROBBANT!”.</li>')
        s = sub(s, 'Kb. 3%-uk <b>rendellenesen fut</b>', 'Normál szinten kb. 1,6%-uk <b>rendellenesen fut</b>')
        s = sub(s, 'A hidrofonos jelenti\n(„HIDROFON: A TORPEDÓ RENDELLENESEN FUT!”). Sekély beállításnál viharos tengeren gyakoribb: tengerállapotonként további kb. 3%.',
                'Kb. 250 m futás után a hidrofonos észreveszi és pirosan jelenti, riasztó csengővel; az időgyorsítás X1-re áll\n(„HIDROFON: ELKÓBOROLT A TORPEDÓ!”). A sor a H lap rádiónaplójába is bekerül, és a torpedó jele a térképen homokszínűre vált. Sekély beállításnál viharos tengeren gyakoribb: tengerállapotonként további kb. 1,6%.')
        s = sub(s, 'könnyű szinten kb. 1,6%, normálon kb. 3%, nehéz szinten kb. 4,7%.</li>', 'könnyű szinten kb. 0,8%, normálon kb. 1,6%, nehéz szinten kb. 2,3%.</li>')
        s = sub(s, '<li>Mozgó célpontnál célozz elé: a torpedónak idő kell, amíg odaér.</li>\n</ul>', '<li>Mozgó célpontnál célozz elé: a torpedónak idő kell, amíg odaér.</li>\n</ul>\n<figure class="half"><img src="img/tfwild_hu.png"> <img src="img/tfchart_hu.png"><figcaption>Elkóborolt torpedó. Balra: a hidrofonos piros jelzése az üzenetsorban. Jobbra: a térképen a torpedó homokszínű, a jó torpedó sárga maradna.</figcaption></figure>')
        s = sub(s, 'minden hiányzó 10% kb. +1%, így 50%-on kb. +5%, teljesen tönkrement torpedótérrel kb. +10%.', 'minden hiányzó 10% kb. +0,5%, így 50%-on kb. +2,5%, teljesen tönkrement torpedótérrel kb. +5%.')
    else:
        s = sub(s, 'only their tracks in the periscope.</td></tr>',
                'only their tracks in the periscope.</td></tr>\n<tr><td>TORPEDO FAULTS: ON / OFF</td><td>ON by default: now and then a torpedo does not explode or runs wild, as in the war (chapter 10). OFF: no duds and no erratic runs (a damaged torpedo room too spoils them only with faults on); the deep running depth still works. Kept in THEDEEP.CFG.</td></tr>')
        s = sub(s, '<li>About 10% are duds (“THE TORPEDO DID NOT EXPLODE!”).</li>',
                '<li><b>Torpedo faults</b> (TORPEDO FAULTS: ON / OFF on page 3 of SETTINGS, ON by default; when off there are none): about 5% are duds, told in red on the message line: “THE TORPEDO DID NOT EXPLODE!”.</li>')
        s = sub(s, 'About 3% are <b>erratic runners</b>', 'On normal about 1.6% are <b>erratic runners</b>')
        s = sub(s, 'The hydrophone operator reports it\n("HYDROPHONE: THE TORPEDO IS RUNNING WILD!"). Set shallow in a rough sea it happens more often: about 3% more for each sea state.',
                'After about 250 m the hydrophone operator notices it and reports it in red, the alarm bell rings and time warp drops to X1\n("HYDROPHONE: TORPEDO RUNS WILD!"). The line also goes into the radio log of the H page, and the torpedo turns sand-coloured on the chart. Set shallow in a rough sea it happens more often: about 1.6% more for each sea state.')
        s = sub(s, 'about 1.6% on easy, about 3% on normal, about 4.7% on hard.</li>', 'about 0.8% on easy, about 1.6% on normal, about 2.3% on hard.</li>')
        s = sub(s, '<li>Lead a moving target: the torpedo needs time to get there.</li>\n</ul>', '<li>Lead a moving target: the torpedo needs time to get there.</li>\n</ul>\n<figure class="half"><img src="img/tfwild_en.png"> <img src="img/tfchart_en.png"><figcaption>A torpedo running wild. Left: the hydrophone operator\'s red report on the message line. Right: on the chart the torpedo is sand-coloured; a sound one would stay yellow.</figcaption></figure>')
        s = sub(s, 'about 1% more for every 10% missing, so about 5% more at 50% and about 10% more with the room wrecked.', 'about 0.5% more for every 10% missing, so about 2.5% more at 50% and about 5% more with the room wrecked.')
    return s
