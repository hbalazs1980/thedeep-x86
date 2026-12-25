"""Torpedo failures (his choice 2026-12-25 "Kapcsoló, és ritkább hibák", default on): the switch on page 3 of
SETTINGS, half the duds and erratic runs, plainly told; the rows in chapter 3 and the torpedo section."""


def apply(s, hu, sub):
    if hu:
        s = sub(s, 'csak a periszkópban a nyomsávjukat.</td></tr>',
                'csak a periszkópban a nyomsávjukat.</td></tr>\n<tr><td>TORPEDÓHIBÁK: BE / KI</td><td>Alapból BE: a torpedók néha nem robbannak, vagy rendellenesen futnak, mint a háborúban (10. fejezet). KI: minden torpedó hibátlan (a sérült torpedótér is csak bekapcsolt hibáknál ront rajtuk). A beállítás a THEDEEP.CFG-be kerül.</td></tr>')
        s = sub(s, '<li>Kb. 10%-uk nem robban („A TORPEDÓ NEM ROBBANT!”).</li>',
                '<li><b>Torpedóhibák</b> (a BEÁLLÍTÁSOK 3. oldalán a TORPEDÓHIBÁK: BE / KI, alapból BE; kikapcsolva egyik sincs): kb. 5%-uk nem robban, pirosan jelzi az üzenetsor: „A TORPEDÓ NEM ROBBANT!”.</li>')
        s = sub(s, 'Kb. 3%-uk <b>rendellenesen fut</b>', 'Normál szinten kb. 1,5%-uk <b>rendellenesen fut</b>')
        s = sub(s, 'A hidrofonos jelenti\n(„HIDROFON: A TORPEDÓ RENDELLENESEN FUT!”). Sekély beállításnál viharos tengeren gyakoribb: tengerállapotonként további kb. 3%.',
                'A hidrofonos jelenti, pirosan, riasztó csengővel, és az időgyorsítás kikapcsol\n(„HIDROFON: A TORPEDÓ RENDELLENESEN FUT!”). Sekély beállításnál viharos tengeren gyakoribb: tengerállapotonként további kb. 1,5%.')
        s = sub(s, 'könnyű szinten kb. 1,6%, normálon kb. 3%, nehéz szinten kb. 4,7%.</li>', 'könnyű szinten kb. 0,8%, normálon kb. 1,5%, nehéz szinten kb. 2,3%.</li>')
    else:
        s = sub(s, 'only their tracks in the periscope.</td></tr>',
                'only their tracks in the periscope.</td></tr>\n<tr><td>TORPEDO FAILURES: ON / OFF</td><td>ON by default: now and then a torpedo does not explode or runs wild, as in the war (chapter 10). OFF: every torpedo is sound (a damaged torpedo room too spoils them only with failures on). Kept in THEDEEP.CFG.</td></tr>')
        s = sub(s, '<li>About 10% are duds (“THE TORPEDO DID NOT EXPLODE!”).</li>',
                '<li><b>Torpedo failures</b> (TORPEDO FAILURES: ON / OFF on page 3 of SETTINGS, ON by default; when off there are none): about 5% are duds, told in red on the message line: “THE TORPEDO DID NOT EXPLODE!”.</li>')
        s = sub(s, 'About 3% are <b>erratic runners</b>', 'On normal about 1.5% are <b>erratic runners</b>')
        s = sub(s, 'The hydrophone operator reports it\n("HYDROPHONE: THE TORPEDO IS RUNNING WILD!"). Set shallow in a rough sea it happens more often: about 3% more for each sea state.',
                'The hydrophone operator reports it in red, the alarm bell rings and time acceleration stops\n("HYDROPHONE: THE TORPEDO IS RUNNING WILD!"). Set shallow in a rough sea it happens more often: about 1.5% more for each sea state.')
        s = sub(s, 'about 1.6% on easy, about 3% on normal, about 4.7% on hard.</li>', 'about 0.8% on easy, about 1.5% on normal, about 2.3% on hard.</li>')
    return s
