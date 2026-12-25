"""Second half of mkdata.py: strings, generic export of the EP .inc tables."""
import os, re

def enc_list(G, s):
    return G['enc'](s)

def cbytes(b):
    out = ''
    for x in b:
        if x < 32 or x > 126 or chr(x) in '"\\?':
            out += '\\%03o' % x
        else:
            out += chr(x)
    return out

def export_strings(G, write):
    """All (label, HU, EN) texts -> enum S_<label> + two tables of EP-coded strings."""
    groups = []
    for name in ('STRINGS', 'TUT', 'ECH', 'YS', 'SLS', 'TMS', 'SUBD_TXT'):
        groups += list(G.get(name, []))
    for ov in G['OVS'].values():
        groups += ov
    groups += [('bo_sub', 'SÜLLYESSZ EL TENGERALATTJÁRÓT:', 'SINK SUBMARINES:'),
               ('bo_esb', 'OLASZ TENGERALATTJÁRÓ A KÖRZETBEN!', 'ITALIAN SUBMARINE IN THE AREA!'),
               ('s_muni', 'ZUBBONYOM', 'MY UNIFORM'),
               ('s_unoc', 'CSAK KARRIER ESETÉN ELÉRHETŐ', 'ONLY AVAILABLE IN A CAREER'),
               ('s_msav', 'JÁTÉKÁLLÁS', 'SAVED GAMES'),
               ('s_mprog', 'ELŐREHALADÁS', 'PROGRESS'),
               ('y_cin', 'TÖRTÉNELEM: ', 'HISTORY: '),                 # history scenes (EP 276)
               ('o_cin', 'TÖRTÉNELEM', 'HISTORY'),
               ('c_n0', 'TARANTO, 1940. NOVEMBER', 'TARANTO, NOVEMBER 1940'),
               ('c_n1', 'KERKENNAH, 1941. ÁPRILIS', 'KERKENNAH, APRIL 1941'),
               ('c_n2', 'FORCE K, 1941. OKTÓBER', 'FORCE K, OCTOBER 1941'),
               ('c_n3', 'MÁLTA OSTROMA, 1942. FEBRUÁR', 'SIEGE OF MALTA, FEBRUARY 1942'),
               ('c_n4', 'KONVOJOK, 1942. JÚNIUS', 'THE CONVOYS, JUNE 1942'),
               ('c_n5', 'EL ALAMEIN, 1942. OKTÓBER', 'EL ALAMEIN, OCTOBER 1942'),
               ('c_n6', 'TUNISZ, 1943. MÁJUS', 'TUNIS, MAY 1943'),
               ('c_n7', 'HAZATÉRÉS, 1944', 'HOMECOMING, 1944'),
               ('s_mgsav', 'MENTÉS', 'SAVE GAME'),
               ('s_mprev', 'ELŐZŐ OLDAL', 'PREVIOUS PAGE'),
               ('s_mnext', 'KÖVETKEZŐ OLDAL', 'NEXT PAGE'),
               ('s_set1', 'BEÁLLÍTÁSOK  1/3', 'SETTINGS  1/3'),
               ('s_set2', 'BEÁLLÍTÁSOK  2/3', 'SETTINGS  2/3'),
               ('s_set3', 'BEÁLLÍTÁSOK  3/3', 'SETTINGS  3/3'),
               ('y_cslot', 'KARRIER (MENTÉS A FŐMENÜBŐL)', 'CAREER (SAVED FROM THE MENU)'),
               ('s_csaved', 'A KARRIER ELMENTVE', 'CAREER SAVED'),
               ('s_cldd', 'KARRIER BETÖLTVE', 'CAREER LOADED'),
               ('m_scout', 'FELDERÍTŐ GÉP: KONVOJ, IRÁNY', 'RECCE PLANE: CONVOY, BEARING'),
               ('s_autot', 'AUTOMATIKUS MENTÉS: VÁLASSZ HELYET!', 'AUTOMATIC SAVE: CHOOSE A SLOT'),
               ('s_autof', 'NINCS SZABAD HELY. ESC: MOST NEM MENT.', 'NO FREE SLOT. ESC: DO NOT SAVE NOW.'),
               ('s_autook', 'A KARRIER AUTOMATIKUSAN ELMENTVE, HELY: ', 'CAREER SAVED AUTOMATICALLY, SLOT: '),
               ('s_dock', 'D:', 'D:'),
               ('s_noact', 'CSAK AKTÍV KARRIER ESETÉN LEHETSÉGES', 'ONLY POSSIBLE WITH AN ACTIVE CAREER'),
               ('s_cyes', 'ÚJ KARRIER INDÍTÁSA', 'START A NEW CAREER'),
               ('s_saverr', 'A MENTÉS NEM SIKERÜLT!', 'SAVING FAILED!'),
               ('s_saverr2', 'ÍRÁSVÉDETT VAGY BETELT A LEMEZ?', 'DISK WRITE-PROTECTED OR FULL?'),
               ('s_saverr3', 'SPACE: ÚJRA   ESC: MENTÉS NÉLKÜL', 'SPACE: TRY AGAIN   ESC: WITHOUT SAVING'),
               ('h_o8a', 'SÜLLYESSZ EL ', 'SINK '),
               ('h_o8b', ' OLASZ TENGERALATTJÁRÓT!', ' ITALIAN SUBMARINES!'),
               ('s_cwarn', 'MENTÉS NÉLKÜL A MOSTANI KARRIER ELVÉSZ!', 'THE CURRENT CAREER IS LOST IF NOT SAVED!'),
               # bonus tasks and the bonus-only decorations (EP design 2026-12-21; final texts from the EP build)
               ('bt_0', 'SÜLLYESZD EL A KÍSÉRŐT IS!', 'SINK THE ESCORT TOO!'),
               ('bt_1', 'EGY SZÁLLÍTÓ SE ÉRJEN CÉLBA!', 'LET NO TRANSPORT GET THROUGH!'),
               ('bt_2', 'SÜLLYESZD EL A TENGERALATTJÁRÓT!', 'SINK THE ITALIAN SUBMARINE!'),
               ('bt_3', 'SÜLLYESSZ EL EGY KÍSÉRŐT!', 'SINK AN ESCORT!'),
               ('bt_4', 'LŐJ LE EGY REPÜLŐGÉPET!', 'SHOOT DOWN AN AIRCRAFT!'),
               ('bt_5', 'SÜLLYESSZ EL MÉG KÉT HAJÓT!', 'SINK TWO MORE SHIPS!'),
               ('bt_6', 'ÉRJ HAZA LEGFELJEBB 25 % KÁRRAL!', 'HOME WITH AT MOST 25 % DAMAGE!'),
               ('bt_7', 'SÜLLYESSZ EL KÉT KÍSÉRŐT!', 'SINK TWO ESCORTS!'),
               ('bt_8', 'ÉRJ HAZA 6 ÓRÁN BELÜL!', 'BE HOME WITHIN 6 HOURS!'),
               ('bt_9', 'SÜLLYESSZ EL EGY KÍSÉRŐT!', 'SINK AN ESCORT!'),
               ('bm_0', 'GÖRÖG HÁBORÚS KERESZT', 'GREEK WAR CROSS'),
               ('bm_1', 'LENGYEL VITÉZSÉGI KERESZT', 'POLISH CROSS OF VALOUR'),
               ('bm_2', 'FRANCIA HADIKERESZT (PÁLMA)', 'CROIX DE GUERRE WITH PALM'),
               ('bm_3', 'AMERIKAI ÉRDEMLÉGIÓ', 'LEGION OF MERIT (USA)'),
               ('bm_4', 'BRIT BIRODALOM RENDJE (OBE)', 'ORDER OF THE BRITISH EMPIRE'),
               ('bm_5', 'DSO HARMADSZOR (SZALAGSÁV)', 'SECOND BAR TO THE DSO'),
               ('b_rad', 'BÓNUSZ: ', 'BONUS: '),
               ('b_aft', 'A FŐ FELADAT UTÁN', 'AFTER THE OBJECTIVE'),
               ('b_exp', '+ NEM KÖTELEZŐ BÓNUSZFELADAT VÁRHATÓ', '+ AN OPTIONAL BONUS TASK WILL FOLLOW'),
               ('b_hpg', 'BÓNUSZFELADAT: ', 'BONUS TASK: '),
               ('b_run', 'FOLYAMATBAN', 'IN PROGRESS'),
               ('b_done', 'TELJESÍTVE', 'DONE'),
               ('b_fail', 'MEGHIÚSULT', 'FAILED'),
               ('b_dno', 'NEM TELJESÜLT', 'NOT DONE'),
               ('b_cnt', 'BÓNUSZFELADATOK: ', 'BONUS TASKS: '),
               # his wishes 2026-12-24 (EP rules): radio messages, replay, mission code, Jolly Roger
               ('r_bdone', 'BÓNUSZFELADAT TELJESÍTVE!', 'BONUS TASK DONE!'),
               ('r_cgone', 'A KONVOJ ELHAGYTA A KÖRZETET', 'THE CONVOY HAS LEFT THE AREA'),
               ('rp_title', 'AZ ÚTVONALAD', 'YOUR ROUTE'),
               ('rp_k1', 'UTUNK', 'OUR TRACK'),
               ('rp_k2', 'TORPEDÓ KILŐVE', 'TORPEDO FIRED'),
               ('rp_k3', 'KERESKEDŐ SÜLLYEDT', 'MERCHANT SUNK'),
               ('rp_k4', 'HADIHAJÓ SÜLLYEDT', 'WARSHIP SUNK'),
               ('rp_k5', 'LELŐTT REPÜLŐ', 'PLANE SHOT DOWN'),
               ('rp_k6', 'TALÁLAT ÉRT', 'DAMAGE TAKEN'),
               ('rp_k7', 'FŐ FELADAT KÉSZ', 'MAIN TASK DONE'),
               ('rp_k8', 'BÓNUSZ KÉSZ', 'BONUS DONE'),
               ('rp_time', 'ELTELT: ', 'ELAPSED: '),
               ('rp_keys', 'SPACE: A VÉGÉRE   R: ÚJRA', 'SPACE: TO THE END   R: AGAIN'),
               ('rp_keys2', 'SPACE: TOVÁBB   R: ÚJRA', 'SPACE: CONTINUE   R: AGAIN'),
               ('rp_fkey', 'R: ÚTVONAL ÉS TORPEDÓK', 'R: ROUTE AND TORPEDOES'),
               ('mc_title', 'VÉLETLEN KÜLDETÉS', 'RANDOM MISSION'),
               ('mc_code', 'KÜLDETÉSKÓD:', 'MISSION CODE:'),
               ('mc_help1', 'ÍRJ BE MÁS KÓDOT, HA ISMERT', 'TYPE ANOTHER CODE IF YOU HAVE ONE'),
               ('mc_help2', 'KÜLDETÉST AKARSZ ÚJRA JÁTSZANI.', 'TO PLAY A KNOWN MISSION AGAIN.'),
               ('mc_keys', 'SPACE: INDULÁS   ESC: VISSZA', 'SPACE: START   ESC: BACK'),
               ('mc_bad', 'NINCS ILYEN KÓD!', 'NO SUCH CODE!'),
               ('mc_lab', 'KÓD: ', 'CODE: '),
               ('wx_u1', 'ÉLÉNKÜL A SZÉL: ENYHE HULLÁMZÁS', 'THE WIND PICKS UP: SLIGHT SEA'),
               ('wx_u2', 'ERŐSÖDIK A HULLÁMZÁS', 'THE SEA IS GETTING ROUGH'),
               ('wx_u3', 'KITÖRT A VIHAR!', 'A GALE IS BLOWING!'),
               ('wx_d2', 'ELÜLT A VIHAR, ERŐS A HULLÁMZÁS', 'THE GALE IS OVER, THE SEA IS ROUGH'),
               ('wx_d1', 'GYENGÜL A HULLÁMZÁS', 'THE SEA IS GOING DOWN'),
               ('wx_d0', 'LECSENDESEDETT A TENGER', 'THE SEA IS CALM NOW'),
               ('wx_s1', 'BEBORULT AZ ÉG', 'THE SKY HAS CLOUDED OVER'),
               ('wx_s2', 'ELEREDT AZ ESŐ', 'IT HAS STARTED TO RAIN'),
               ('wx_s3', 'ELÁLLT AZ ESŐ', 'THE RAIN HAS STOPPED'),
               ('wx_s4', 'KITISZTULT AZ ÉG', 'THE SKY HAS CLEARED'),
               ('wx_s5', 'KÖD SZÁLLT LE', 'FOG HAS COME DOWN'),
               ('wx_s6', 'FELSZÁLLT A KÖD', 'THE FOG HAS LIFTED'),
               ('tq_t', 'TORPEDÓELEMZÉS', 'TORPEDO ANALYSIS'),
               ('tq_f', 'TORPEDÓK: ', 'TORPEDOES: '),
               ('tq_h', '   TALÁLAT: ', '   HITS: '),
               ('tq_c', '    CÉLPONT           FUTÁS   SZÖG', '    TARGET              RUN  ANGLE'),
               ('tq_k', 'KARRIER: ', 'CAREER: '),
               ('tq_n1', 'TEHERHAJÓ', 'MERCHANT'),
               ('tq_n2', 'TARTÁLYHAJÓ', 'TANKER'),
               ('tq_n3', 'ROMBOLÓ', 'DESTROYER'),
               ('tq_n4', 'TORPEDÓNASZÁD', 'TORPEDO BOAT'),
               ('tq_n8', 'KÓRHÁZHAJÓ', 'HOSPITAL SHIP'),
               ('tq_n9', 'TENGERALATTJÁRÓ', 'SUBMARINE'),
               ('tq_o0', 'MÉG FUTOTT A VÉGÉN', 'STILL RUNNING AT THE END'),
               ('tq_o1', 'TALÁLT, A HAJÓ ÚSZVA MARADT', 'HIT, SHE STAYED AFLOAT'),
               ('tq_o2', 'ELTALÁLTA, DE NEM ROBBANT', 'STRUCK HER, DID NOT EXPLODE'),
               ('tq_o3', 'MELLÉ: ', 'MISSED: '),
               ('tq_o4', 'MELLÉ: NEM VOLT HAJÓ A KÖZELÉBEN', 'MISSED: NO SHIP WAS NEAR'),
               ('tq_o5', 'PARTRA FUTOTT', 'RAN ASHORE'),
               ('tq_o6', 'ÁTFUTOTT A HAJÓ ALATT', 'RAN UNDER THE SHIP'),
               ('tq_o7', 'TALÁLT, A HAJÓ ELSÜLLYEDT', 'HIT AND SUNK'),
               ('tq_o8', 'MELLÉ: RENDELLENESEN FUTOTT', 'MISSED: IT RAN WILD'),
               ('tq_s0', ' M-REL AZ ORRA ELŐTT', ' M AHEAD OF HER BOW'),
               ('tq_s1', ' M-REL A FARA MÖGÖTT', ' M ASTERN OF HER'),
               ('tq_s2', ' M-RE MELLETTE', ' M ALONGSIDE'),
               ('jr_hit', 'TALÁLAT %', 'HIT RATE %'),
               ('cr_l0', 'KEZDŐ', 'GREEN'),
               ('cr_l1', 'GYAKORLOTT', 'TRAINED'),
               ('cr_l2', 'TAPASZTALT', 'SEASONED'),
               ('cr_l3', 'VETERÁN', 'VETERAN'),
               ('cr_lbl', 'LEGÉNYSÉG: ', 'CREW: '),
               ('cr_up', 'A LEGÉNYSÉG TAPASZTALTABB LETT!', 'THE CREW HAS GAINED EXPERIENCE!'),
               ('bt_on', 'A FENÉKEN FEKSZÜNK. CSEND A HAJÓN.', 'ON THE BOTTOM. SILENCE IN THE BOAT.'),
               ('bt_tel', 'FÚJD KI A BALLASZTOT (S): FENÉKEN ÜLSZ', 'BLOW THE BALLAST (S): ON THE BOTTOM'),
               ('bt_noise', 'ZAJ A HAJÓN: MEGHALLHATNAK!', 'NOISE IN THE BOAT: THEY MAY HEAR US!'),
               ('bt_off', 'ELEMELKEDTÜNK A FENÉKRŐL.', 'WE ARE OFF THE BOTTOM.'),
               ('td_tl', '9/0 TÍPUS: ', '9/0 TYPE: '),
               ('td_t1', 'TEHERHAJÓ', 'FREIGHTER'),
               ('td_t2', 'TARTÁLYHAJÓ', 'TANKER'),
               ('td_t3', 'ROMBOLÓ', 'DESTROYER'),
               ('td_t4', 'TORPEDÓNASZÁD', 'TORPEDO BOAT'),
               ('td_t5', 'TENGERALATTJÁRÓ', 'SUBMARINE'),
               ('td_al', '9/0 SZÖG: ', '9/0 ANGLE: '),
               ('td_r', ' JOBBRA', ' RIGHT'),
               ('td_l', ' BALRA', ' LEFT'),
               ('td_rl', '9/0 TÁVOLSÁG: ', '9/0 RANGE: '),
               ('td_sl', '9/0 SEBESSÉG: ', '9/0 SPEED: '),
               ('td_kn', ' CS', ' KN'),
               ('td_ld', 'ELŐTARTÁS ', 'LEAD '),
               ('td_ru', '  FUTÁS ', '  RUN '),
               ('td_far', 'TÚL MESSZE: 4,5 KM-T FUT', 'TOO FAR: IT RUNS 4.5 KM'),
               ('td_est', 'BECSLÉS:  ', 'ESTIMATE:  '),
               ('td_act', 'VALÓS:  ', 'ACTUAL:  '),
               ('ct_sbr', 'VASÚTI HÍD A PARTON: ', 'RAILWAY BRIDGE ON THE COAST: '),
               ('ct_sdep', 'ÜZEMANYAGTÁROLÓ A PARTON: ', 'FUEL DEPOT ON THE COAST: '),
               ('ct_train', 'VONAT KÖZELEDIK A HÍDHOZ!', 'A TRAIN IS COMING TO THE BRIDGE!'),
               ('ct_bat', 'PARTI ÜTEG LŐ RÁNK! MERÜLJ, VAGY EL!', 'A SHORE BATTERY! DIVE OR GET AWAY!'),
               ('ct_hbr', 'TALÁLAT A HÍDON!', 'A HIT ON THE BRIDGE!'),
               ('ct_hdep', 'TALÁLAT A TÁROLÓN!', 'A HIT ON THE DEPOT!'),
               ('ct_dbr', 'A HÍD LEOMLOTT!', 'THE BRIDGE IS DOWN!'),
               ('ct_ddep', 'A TÁROLÓ LÁNGOKBAN ÁLL!', 'THE DEPOT IS ON FIRE!'),
               ('ct_tboom', 'A LŐSZERVONAT FELROBBANT!', 'THE AMMUNITION TRAIN BLEW UP!'),
               ('ct_deb', 'PARTI CÉLPONTOK:', 'COAST TARGETS:'),
               ('k_td', '8/9/0     TORPEDÓIRÁNYÍTÓ: MEZŐ, -, +', '8/9/0     TORPEDO DIRECTOR: FIELD, -, +'),
               ('sc_seen', 'VITORLÁS SZKÚNER, IRÁNY ', 'SAILING SCHOONER, BEARING '),
               ('sc_gun', 'CSAPDA! A SZKÚNER ÁGYÚVAL LŐ RÁNK!', 'A TRAP! THE SCHOONER HAS A GUN!'),
               ('sc_stop', 'A SZKÚNER MEGÁLLT, CSÓNAKBA SZÁLLNAK.', 'THE SCHOONER STOPS, CREW IN THE BOATS.'),
               ('sc_under', 'A TORPEDÓ ÁTFUTOTT A SZKÚNER ALATT', 'THE TORPEDO RAN UNDER THE SCHOONER'),
               ('nw_town', 'VALLETTA', 'VALLETTA'),
               ('nw_price', 'ÁRA: 1 PENNY', 'ONE PENNY'),
               ('nw_c0', 'OLAJFOLT A VÍZEN. (ARCHÍV FELVÉTEL)', 'OIL ON THE WATER. (ARCHIVE PICTURE)'),
               ('nw_c1', 'FÜST A SZICÍLIAI PARTON', 'SMOKE OVER THE SICILIAN COAST'),
               ('nw_c2', 'SÜLLYEDŐ ELLENSÉGES TEHERHAJÓ', 'AN ENEMY MERCHANTMAN GOING DOWN'),
               ('nw_c3', 'KETTÉTÖRT HADIHAJÓ', 'A WARSHIP BROKEN IN TWO'),
               ('nw_c4', 'HAZATÉRŐ TENGERALATTJÁRÓ A GRAND HARBOURBAN', 'A SUBMARINE COMING HOME TO GRAND HARBOUR'),
               ('nw_c5', 'ŐRJÁRATON A FÖLDKÖZI-TENGEREN', 'ON PATROL IN THE MEDITERRANEAN'),
               ('pr_two', 'KETTEN VADÁSZNAK RÁNK, ÖSSZEHANGOLTAN!', 'TWO ESCORTS HUNT US TOGETHER!'),
               ('nw_name', 'M Á L T A I   H Í R L A P', 'M A L T A   D I S P A T C H'),
               ('nw_h0', 'EGY TENGERALATTJÁRÓNK NEM TÉRT VISSZA', 'ONE OF OUR SUBMARINES IS MISSING'),
               ('nw_a0', 'A HMS UNDERTOW NEM TÉRT VISSZA,', 'HMS UNDERTOW IS OVERDUE AND MUST'),
               ('nw_b0', 'ELVESZETTNEK KELL TEKINTENI.', 'BE PRESUMED LOST.'),
               ('nw_h1', 'TENGERALATTJÁRÓNK A PARTOT LŐTTE', 'SUBMARINE SHELLS ENEMY COAST'),
               ('nw_a1', 'LÖVEGTŰZ ÉRT EGY PARTI CÉLPONTOT.', 'GUNFIRE HIT A TARGET ON THE SHORE.'),
               ('nw_b1', 'A HAJÓ EZUTÁN NYOMTALANUL ELTŰNT.', 'THE BOAT THEN VANISHED.'),
               ('nw_h2', 'SZÉTVERT KONVOJ A TENGEREN', 'ENEMY CONVOY SMASHED'),
               ('nw_a2', 'EGYETLEN HAJÓNK EGYETLEN ÚTJÁN', 'ONE BOAT, ONE PATROL: SEVERAL'),
               ('nw_b2', 'TÖBB TEHERHAJÓT SÜLLYESZTETT EL.', 'SUPPLY SHIPS SENT TO THE BOTTOM.'),
               ('nw_h3', 'ELSÜLLYEDT EGY OLASZ TENGERALATTJÁRÓ', 'ITALIAN SUBMARINE SUNK'),
               ('nw_a3', 'TENGERALATTJÁRÓ GYŐZÖTT', 'SUBMARINE BEATS SUBMARINE'),
               ('nw_b3', 'TENGERALATTJÁRÓ FELETT.', 'IN THE MEDITERRANEAN.'),
               ('nw_h4', 'ELSÜLLYEDT EGY OLASZ HADIHAJÓ', 'ITALIAN WARSHIP SUNK'),
               ('nw_a4', 'A KÍSÉRETBŐL VESZTETT HAJÓT', 'THE ITALIAN NAVY LOST'),
               ('nw_b4', 'AZ OLASZ FLOTTA.', 'ONE OF ITS ESCORTS.'),
               ('nw_h5', 'SIKERES AKCIÓ AZ ELLENSÉG PARTJÁN', 'BOLD ACTION ON ENEMY COAST'),
               ('nw_a5', 'EMBEREINK PARTRA SZÁLLTAK, A HAJÓ', 'OUR MEN WENT ASHORE AND THE BOAT'),
               ('nw_b5', 'PEDIG VISSZATÉRT A TENGERRE.', 'SLIPPED BACK TO SEA.'),
               ('nw_h6', 'KIMENTETTÜK A LEZUHANT REPÜLŐKET!', 'AIRMEN SAVED FROM THE SEA!'),
               ('nw_a6', 'A GUMICSÓNAKBAN SODRÓDÓKAT', 'THE CREW IN THE DINGHY WAS PICKED UP'),
               ('nw_b6', 'TENGERALATTJÁRÓ VETTE FEL.', 'BY A SUBMARINE.'),
               ('nw_h7', 'FELDERÍTETTÜK AZ ELLENSÉG KONVOJÁT', 'ENEMY CONVOY SIGHTED'),
               ('nw_a7', 'A JELENTÉS IDŐBEN MEGÉRKEZETT:', 'THE REPORT CAME IN TIME:'),
               ('nw_b7', 'TUDJUK, MERRE TARTANAK.', 'WE KNOW WHERE THEY ARE HEADING.'),
               ('nw_h8', 'ÁTTÖRT A BLOKÁDON!', 'THROUGH THE BLOCKADE!'),
               ('nw_a8', 'TENGERALATTJÁRÓ ÉRKEZETT MÁLTÁRA.', 'A SUBMARINE HAS REACHED MALTA.'),
               ('nw_b8', 'A SZIGET KITART!', 'THE ISLAND HOLDS OUT!'),
               ('nw_h9', 'ÚJABB CSAPÁS AZ UTÁNPÓTLÁSRA', 'ANOTHER BLOW TO AXIS SUPPLIES'),
               ('nw_a9', 'TEHERHAJÓT VESZTETT AZ ELLENSÉG', 'THE ENEMY HAS LOST SHIPPING'),
               ('nw_b9', 'AZ AFRIKAI ÚTVONALON.', 'ON THE ROUTE TO AFRICA.'),
               ('nw_h10', 'NYUGTALAN VIZEK MÁLTA KÖRÜL', 'UNEASY WATERS AROUND MALTA'),
               ('nw_a10', 'A VISSZATÉRT TENGERALATTJÁRÓ', 'THE BOAT THAT CAME HOME'),
               ('nw_b10', 'NEM JELENTETT SÜLLYESZTÉST.', 'REPORTED NO SINKINGS.'),
               ('nw_s0', 'SÜLLYESZTÉST', 'NO SINKINGS'),
               ('nw_s0b', 'NEM JELENTETTEK', 'REPORTED'),
               ('nw_s1', 'ELSÜLLYESZTVE:', 'SUNK:'),
               ('nw_s2', ' HAJÓ', ' SHIP(S)'),
               ('nw_s3', ' TONNA', ' TONS'),
               ('nw_s4', 'REPÜLŐ:', 'AIRCRAFT:'),
               ('nw_s5', 'PARTI CÉL:', 'ON SHORE:'),
               ('nw_s6', 'NÉV: CENZÚRÁZVA', 'NAME: CENSORED'),
               ('nw_l', 'CÉLBA ÉRT UTÁNPÓTLÁS: ', 'SUPPLIES THAT ARRIVE: '),
               ('nw_e0', 'ERŐSÖDIK AZ ELLENSÉG: NEHEZEBB ÚT JÖN', 'THE ENEMY GROWS: A HARDER TRIP AHEAD'),
               ('nw_e1', 'AZ ELLENSÉG EREJE NEM VÁLTOZOTT', 'ENEMY STRENGTH IS UNCHANGED'),
               ('nw_e2', 'FOGY AZ OLAJUK: KÖNNYEBB ÚT JÖN', 'THEY LACK FUEL: AN EASIER TRIP AHEAD'),
               ('nw_f1', 'TAKARÉKOSKODJUNK A PETRÓLEUMMAL!', 'SAVE KEROSENE!'),
               ('nw_f2', 'LÉGIRIADÓ ESETÉN: ÓVÓHELYRE!', 'AIR RAID: GO TO THE SHELTER!'),
               ('sp_menu', 'KÜLÖNLEGES BEVETÉSEK', 'SPECIAL OPERATIONS'),
               ('sp_nocar', 'CSAK FUTÓ KARRIERREL!', 'ONLY WITH A RUNNING CAREER!'),
               ('sp_done', 'KÉSZ', 'DONE'),
               ('sp_t1', 'A KONVOJ ARCKÉPE', 'PORTRAIT OF A CONVOY'),
               ('sp_t2', 'AKNAZÁR', 'THE MINE BARRIER'),
               ('sp_t3', 'KIKÖTŐ A LENCSEVÉGEN', 'HARBOUR IN FOCUS'),
               ('sp_t4', 'EMBERI TORPEDÓK', 'HUMAN TORPEDOES'),
               ('sp_t5', 'ZÁR A KIKÖTŐ ELŐTT', 'BLOCKADE BY MINES'),
               ('sp_t6', 'BENT A KIKÖTŐBEN', 'INSIDE THE HARBOUR'),
               ('sp_d1', '1941. FEBRUÁR', 'FEBRUARY 1941'),
               ('sp_d2', '1941. OKTÓBER', 'OCTOBER 1941'),
               ('sp_d3', '1942. DECEMBER', 'DECEMBER 1942'),
               ('sp_d4', '1943. JANUÁR', 'JANUARY 1943'),
               ('sp_d5', '1943. MÁRCIUS', 'MARCH 1943'),
               ('sp_d6', '1943. JÚNIUS', 'JUNE 1943'),
               ('sp_b1', 'A FELDERÍTŐK ÚJ HAJÓKAT LÁTTAK A KONVOJOKBAN. FÉNYKÉPEZZEN LE HÁROM KÜLÖNBÖZŐ TEHERHAJÓT A PERISZKÓPON ÁT, OLDALRÓL ÉS KÖZELRŐL (ENTER), ÉS NE VEGYÉK ÉSZRE! UTÁNA TÉRJEN VISSZA MÁLTÁRA.', 'THE RECONNAISSANCE HAS SEEN NEW SHIPS IN THE CONVOYS. PHOTOGRAPH THREE DIFFERENT MERCHANT SHIPS THROUGH THE PERISCOPE, FROM THE SIDE AND CLOSE (ENTER), AND DO NOT BE SEEN! THEN RETURN TO MALTA.'),
               ('sp_b2', 'TORPEDÓ HELYETT NYOLC AKNÁT VISZ. A KONVOJOK ÚTVONALA A TÉRKÉPEN FEHÉR VONAL: TEGYE RÁ AZ AKNÁKAT (ENTER, 4-30 M), KÉT HAJÓNAK RÁ KELL FUTNIA. TÍZ PERC MÚLVA ÉLESEK, ÖNRE IS!', 'YOU CARRY EIGHT MINES INSTEAD OF TORPEDOES. THE CONVOY LANE IS A WHITE LINE ON THE CHART: LAY THE MINES ON IT (ENTER, 4-30 M); TWO SHIPS MUST RUN ON THEM. THEY ARE LIVE AFTER TEN MINUTES, FOR YOU TOO!'),
               ('sp_b3', 'A KIKÖTŐBEN NÉGY HAJÓ HORGONYOZ. FÉNYKÉPEZZE LE MIND A NÉGYET A HÁLÓ ELŐL (ENTER). KÉT TORPEDÓNASZÁD ŐRZI A BEJÁRATOT, AZ AKNAMEZŐ KELETRE VAN. NE VEGYÉK ÉSZRE!', 'FOUR SHIPS LIE AT ANCHOR IN THE HARBOUR. PHOTOGRAPH ALL FOUR FROM OUTSIDE THE NET (ENTER). TWO TORPEDO BOATS GUARD THE ENTRANCE, THE MINEFIELD LIES TO THE EAST. DO NOT BE SEEN!'),
               ('sp_b4', 'KÉT EMBERI TORPEDÓT VISZ A FEDÉLZETEN. ÉJJEL, A FELSZÍNEN, ÁLLÓ HAJÓVAL, A HÁLÓ RÉSÉTŐL 1-3,5 KM-RE ENGEDJE EL ŐKET (ENTER). A ROBBANÁS UTÁN VÁRJA MEG A KEZELŐKET A KÖRBEN!', 'YOU CARRY TWO CHARIOTS. AT NIGHT, ON THE SURFACE AND STOPPED, 1-3.5 KM FROM THE GAP IN THE NET, LAUNCH THEM (ENTER). AFTER THE BLAST PICK UP THE CREWS IN THE RING!'),
               ('sp_b5', 'EGY KONVOJ HAMAROSAN KIFUT A KIKÖTŐBŐL. TEGYEN NYOLC AKNÁT AZ ÚTJÁBA A BEJÁRAT ELŐTT (ENTER, 4-30 M), KÉT HAJÓNAK RÁ KELL FUTNIA. AZ ŐRHAJÓK ÉBEREK.', 'A CONVOY WILL SOON LEAVE THE HARBOUR. LAY EIGHT MINES IN ITS WAY OFF THE ENTRANCE (ENTER, 4-30 M); TWO SHIPS MUST RUN ON THEM. THE GUARDS ARE ALERT.'),
               ('sp_b6', 'A HÁLÓN DÉLEN EGY RÉS VAN. OSONJON BE RAJTA, SÜLLYESSZEN EL KÉT HORGONYZÓ HAJÓT, ÉS JUSSON KI ÉPEN! A HÁLÓBAN A TORPEDÓ IS MEGAKAD.', 'THERE IS A GAP IN THE NET ON ITS SOUTH SIDE. CREEP IN THROUGH IT, SINK TWO SHIPS AT ANCHOR AND GET OUT AGAIN! A TORPEDO ALSO STOPS IN THE NET.'),
               ('sp_o1', 'FÉNYKÉPEZZ LE TEHERHAJÓT', 'PHOTOGRAPH MERCHANT SHIPS'),
               ('sp_o2', 'AKNÁRA FUTOTT HAJÓ', 'SHIPS LOST ON YOUR MINES'),
               ('sp_o3', 'FÉNYKÉPEZZ LE HORGONYZÓ HAJÓT', 'PHOTOGRAPH ANCHORED SHIPS'),
               ('sp_o4', 'INDÍTSD EL AZ EMBERI TORPEDÓKAT', 'LAUNCH THE HUMAN TORPEDOES'),
               ('sp_o6', 'SÜLLYESSZ EL HORGONYZÓ HAJÓT', 'SINK SHIPS AT ANCHOR'),
               ('sp_net', 'HÁLÓBA AKADTUNK! HÁTRAMENET!', 'CAUGHT IN THE NET! GO ASTERN!'),
               ('sp_tnet', 'A TORPEDÓ A HÁLÓBA FUTOTT', 'THE TORPEDO RAN INTO THE NET'),
               ('sp_nofilm', 'ELFOGYOTT A FILM', 'NO FILM LEFT'),
               ('sp_noview', 'NINCS KILÁTÁS: PERISZKÓP VAGY HÍD KELL', 'NO VIEW: PERISCOPE OR BRIDGE NEEDED'),
               ('sp_mid', 'FÉNYKÉP: NINCS CÉLHAJÓ A KÖZÉPEN', 'PHOTO: NO TARGET IN THE MIDDLE'),
               ('sp_dark', 'FÉNYKÉP: TÚL SÖTÉT', 'PHOTO: TOO DARK'),
               ('sp_far', 'FÉNYKÉP: TÚL MESSZE', 'PHOTO: TOO FAR'),
               ('sp_angle', 'FÉNYKÉP: ROSSZ SZÖG, OLDALRÓL KELL', 'PHOTO: BAD ANGLE, TAKE HER SIDE'),
               ('sp_have', 'FÉNYKÉP: EZ A HAJÓ MÁR MEGVAN', 'PHOTO: ALREADY HAVE HER'),
               ('sp_ok', 'JÓ FÉNYKÉP!', 'A GOOD PHOTO!'),
               ('sp_seen', 'ÉSZREVETTEK! A FELDERÍTÉS MEGHIÚSULT', 'WE WERE SEEN! THE RECONNAISSANCE HAS FAILED'),
               ('sp_nomine', 'NINCS TÖBB AKNA', 'NO MINES LEFT'),
               ('sp_mdep', 'AKNA: 4-30 M MÉLYEN LEHET', 'MINE: ONLY AT 4-30 M'),
               ('sp_mwait', 'AKNA: A KÖVETKEZŐ EGY PERC MÚLVA', 'MINE: THE NEXT ONE IN A MINUTE'),
               ('sp_mlaid', 'AKNA KIHELYEZVE', 'MINE LAID'),
               ('sp_mhit', 'HAJÓ AKNÁRA FUTOTT', 'A SHIP HAS STRUCK A MINE'),
               ('sp_mown', 'SAJÁT AKNÁNKRA FUTOTTUNK!', 'WE STRUCK OUR OWN MINE!'),
               ('sp_chdone', 'AZ EMBERI TORPEDÓK MÁR ÚTON VANNAK', 'THE CHARIOTS ARE ALREADY OUT'),
               ('sp_chcond', 'ÉJJEL, FELSZÍNEN, ÁLLVA LEHET', 'ONLY AT NIGHT, SURFACED, STOPPED'),
               ('sp_chdist', 'A HÁLÓ RÉSÉTŐL 1-3,5 KM-RE LEHET', 'ONLY 1-3.5 KM FROM THE GAP'),
               ('sp_chwork', 'AZ EMBERI TORPEDÓK INDULÁSRA KÉSZÜLNEK', 'THE CHARIOTS ARE BEING MADE READY'),
               ('sp_chgo', 'AZ EMBERI TORPEDÓK ELINDULTAK', 'THE CHARIOTS HAVE LEFT'),
               ('sp_chboom', 'ROBBANÁSOK A KIKÖTŐBEN!', 'EXPLOSIONS IN THE HARBOUR!'),
               ('sp_chback', 'A KEZELŐK A FEDÉLZETEN', 'THE CREWS ARE ABOARD'),
               ('sp_chlost', 'A KEZELŐK NEM JÖTTEK VISSZA', 'THE CREWS DID NOT COME BACK'),
               ('sp_film', 'FILM: ', 'FILM: '),
               ('sp_minel', 'AKNA: ', 'MINES: '),
               ('jr_menu', 'KALÓZLOBOGÓM', 'MY JOLLY ROGER'),
               ('jr_k1', 'TEHERHAJÓ', 'MERCHANTS'),
               ('jr_k2', 'HADIHAJÓ', 'WARSHIPS'),
               ('jr_k3', 'REPÜLŐGÉP', 'AIRCRAFT'),
               ('jr_k4', 'KÜLÖN AKCIÓ', 'ACTIONS'),
               ('jr_k5', 'BÓNUSZFELADAT', 'BONUS TASKS')]
    pc = {'s_ctrl0': ('IRÁNYÍTÁS: BILLENTYŰZET', 'CONTROLS: KEYBOARD ONLY'),          # the PC has one game port
          's_ctrl1': ('IRÁNYÍTÁS: BILL. + JOYSTICK', 'CONTROLS: KEYB. + JOYSTICK'),
          'k_8': ('TAB       NAGY TÉRKÉP   T/BKSP IDŐ +/-', 'TAB       FULL CHART    T/BKSP WARP +/-')}
    groups = [(lab,) + pc[lab] if lab in pc else (lab, hu, en) for lab, hu, en in groups]
    for i, (hu, en) in enumerate(list(G['KEY_ACTS']) + [('IDŐ LASSÍTÁSA', 'TIME WARP DOWN'), ('AKNA/FOTÓ/TORPEDÓK', 'MINE/PHOTO/CHARIOTS')]):
        groups.append(('ka_%d' % i, hu, en))
    seen, items = set(), []
    for lab, hu, en in groups:
        if lab in seen:
            continue
        seen.add(lab)
        items.append((lab, hu, en))
    keyfix = G['_keyfix']
    h = ['/* generated by tools/mkdata.py: texts from the EP128 tools/gen.py (EP font codes) */',
         'enum {']
    h += ['    S_%s,' % lab for lab, _, _ in items] + ['    S_COUNT', '};', 'extern const char *const str_tab[2][S_COUNT];']
    c = ['#include "strs.h"', 'const char *const str_tab[2][S_COUNT] = {']
    for li in (1, 2):
        c.append('{')
        for it in items:
            c.append('"%s",' % cbytes(keyfix(enc_list(G, it[li]))))
        c.append('},')
    c.append('};')
    write('strs.h', '\n'.join(h) + '\n')
    write('strs.c', '\n'.join(c) + '\n')
    return items

NUM = re.compile(r'^(0x[0-9a-fA-F]+|\$[0-9a-fA-F]+|-?[0-9]+|%[01]+)$')

def val(tok):
    tok = tok.strip()
    if NUM.match(tok):
        if tok.startswith('0x'): return int(tok, 16)
        if tok.startswith('$'): return int(tok[1:], 16)
        if tok.startswith('%'): return int(tok[1:], 2)
        return int(tok)
    return None

def export_incs(EP, write, files):
    """Parse generated sjasmplus includes into byte blobs with label offsets."""
    out_h = ['/* generated by tools/mkdata.py from the EP128 build/src/gen/ *.inc files */', '#include <stdint.h>']
    out_c = ['#include "incdata.h"']
    consts = {}
    for fn in files:
        path = os.path.join(EP, 'src', 'gen', fn)
        base = fn.replace('.inc', '')
        lines = open(path, encoding='utf-8').read().split('\n')
        labels, blob, fixups = {}, [], []
        cur = None
        for ln in lines:
            ln = ln.split(';')[0].rstrip()
            if not ln.strip():
                continue
            m = re.match(r'^([A-Za-z_][\w]*)\s+equ\s+(.*)$', ln.strip())
            if m:
                v = val(m.group(2))
                if v is None:
                    try:
                        v = int(eval(m.group(2), {}, dict(consts)))
                    except Exception:
                        v = None
                if v is not None:
                    consts[m.group(1)] = v
                continue
            rest = ln.strip()
            m = re.match(r'^(\.?[A-Za-z_][\w]*):?\s*(.*)$', ln) if not ln[0].isspace() else None
            if m and m.group(1).lower() not in ('db', 'dw', 'ds'):
                lab = m.group(1)
                if lab.startswith('.'):
                    lab = cur + '_' + lab[1:]
                else:
                    cur = lab
                labels[lab] = len(blob)
                rest = m.group(2).strip()
                if not rest:
                    continue
            stmts, q, buf = [], None, ''
            for ch in rest:
                if q:
                    buf += ch
                    if ch == q: q = None
                elif ch in '"\'':
                    q = ch; buf += ch
                elif ch == ':':
                    stmts.append(buf.strip()); buf = ''
                else:
                    buf += ch
            stmts.append(buf.strip())
            for rest in stmts:
                if rest.upper().startswith('ALIGN'):
                    continue  # stmt
                mm = re.match(r'^(db|dw|ds|defb|defw|defs)\s+(.*)$', rest, re.I)
                if not mm:
                    continue  # stmt
                kind, args = mm.group(1).lower(), mm.group(2)
                if kind in ('ds', 'defs'):
                    a = [x.strip() for x in args.split(',')]
                    n = val(a[0])
                    if n is None: n = int(eval(a[0], {}, consts))
                    fill = val(a[1]) if len(a) > 1 else 0
                    blob += [fill] * n
                    continue  # stmt
                for tok in [x.strip() for x in re.findall(r"'[^']*'|\"[^\"]*\"|[^,]+", args) if x.strip()]:
                    if tok.startswith('"') or tok.startswith("'"):
                        blob += [ord(ch) for ch in tok[1:-1]]
                        continue  # stmt
                    v = val(tok)
                    if v is None:
                        t2 = tok
                        if t2.startswith('.'):
                            t2 = cur + '_' + t2[1:]
                        if kind in ('dw', 'defw'):
                            fixups.append((len(blob), t2))
                            blob += [0, 0]
                            continue  # stmt
                        try:
                            v = int(eval(t2, {}, consts))
                        except Exception:
                            v = 0
                    if kind in ('dw', 'defw'):
                        blob += [v & 255, (v >> 8) & 255]
                    else:
                        blob.append(v & 255)
        for pos, lab in fixups:
            v = labels.get(lab)
            if v is None:
                try:
                    v = int(eval(lab, {}, consts))
                except Exception:
                    v = 0
            blob[pos] = v & 255
            blob[pos + 1] = (v >> 8) & 255
        out_h.append('extern const uint8_t inc_%s[%d];' % (base, max(1, len(blob))))
        for lab, off in labels.items():
            out_h.append('#define L_%s (inc_%s + %d)' % (lab, base, off))
        rows = []
        for i in range(0, len(blob), 32):
            rows.append(','.join(str(x) for x in blob[i:i + 32]))
        out_c.append('const uint8_t inc_%s[%d] = {\n%s\n};' % (base, max(1, len(blob)), ',\n'.join(rows) or '0'))
    for k, v in sorted(consts.items()):
        out_h.append('#define EQ_%s %d' % (k, v))
    write('incdata.h', '\n'.join(out_h) + '\n')
    write('incdata.c', '\n'.join(out_c) + '\n')


def main(G, LAND, write, cstr, EP):
    export_strings(G, write)
    files = sorted(f for f in os.listdir(os.path.join(EP, 'src', 'gen')) if f.endswith('.inc'))
    export_incs(EP, write, files)
    global CHARS
    CHARS = G['CHARS']
    export_bins(EP, write)
    export_land(LAND, write)
    pass  # ships: tools/mkships.py (detailed VGA sprites)
    export_tod(G, write)

CHARS = ''
def export_bins(EP, write):
    d = os.path.join(EP, 'build', 'dat')
    h = ['#include <stdint.h>']
    c = ['#include "bins.h"']
    names = sorted(os.listdir(d))
    for fn in names:
        b = open(os.path.join(d, fn), 'rb').read()
        nm = fn.replace('.bin', '')
        if nm.startswith('br_'):                # briefings: EP font codes -> UTF-8
            b = b''.join(bytes([x]) if x < 32 or x == 0xFF else CHARS[x - 32].encode('utf-8') for x in b)
        h.append('extern const uint8_t bin_%s[%d];' % (nm, max(1, len(b))))
        rows = [','.join(str(x) for x in b[i:i + 32]) for i in range(0, len(b), 32)]
        c.append('const uint8_t bin_%s[%d] = {\n%s\n};' % (nm, max(1, len(b)), ',\n'.join(rows) or '0'))
    br = [n.replace('.bin', '') for n in names if n.startswith('br_')]
    h.append('#define N_BRIEF %d' % (len(br) // 2))
    h.append('extern const uint8_t *const brief_tab[2][%d];' % (len(br) // 2))
    c.append('const uint8_t *const brief_tab[2][%d] = {{%s},{%s}};' % (len(br) // 2,
             ','.join('bin_' + n for n in br if '_hu_' in n), ','.join('bin_' + n for n in br if '_en_' in n)))
    write('bins.h', '\n'.join(h) + '\n')
    write('bins.c', '\n'.join(c) + '\n')

def export_land(LAND, write):
    N = LAND['N']
    sb = [LAND['seabed'](x, y) for y in range(N) for x in range(N)]
    rows = [','.join(str(v) for v in sb[i:i + 32]) for i in range(0, len(sb), 32)]
    write('seabed.h', 'static const unsigned char seabed_tab[%d] = {\n%s\n};\n' % (len(sb), ',\n'.join(rows)))

SPR_KINDS = ('freighter', 'tanker', 'destroyer', 'torpboat', 'allysub', 'cruiser', 'ldd', 'hosp', 'allysub', 'dido')
SPR_S = 4
class _SD:
    """ImageDraw proxy that draws the 128x32 EP ship pictures at SPR_S x resolution."""
    def __init__(self, d):
        self.d = d
    def _p(self, pts):
        return [(x * SPR_S + SPR_S / 2 - 0.5, y * SPR_S + SPR_S / 2 - 0.5) for x, y in pts]
    def polygon(self, pts, fill=None):
        pts = list(pts)
        self.d.polygon(self._p(pts), fill=fill)
        self.d.line(self._p(pts + pts[:1]), fill=fill, width=SPR_S - 1)
    def rectangle(self, box, fill=None):
        x0, y0, x1, y1 = box
        self.d.rectangle([x0 * SPR_S, y0 * SPR_S, x1 * SPR_S + SPR_S - 1, y1 * SPR_S + SPR_S - 1], fill=fill)
    def line(self, pts, fill=None, width=1):
        self.d.line(self._p(pts), fill=fill, width=SPR_S - 1)
    def point(self, p, fill=None):
        x, y = p
        self.d.rectangle([x * SPR_S + 1, y * SPR_S + 1, x * SPR_S + SPR_S - 2, y * SPR_S + SPR_S - 2], fill=fill)

def export_ships(G, write):
    from PIL import Image, ImageDraw
    src = G['ship_img']
    gl = src.__globals__
    old_new, old_draw = gl['Image'].new, gl['ImageDraw'].Draw
    W, H = 128 * SPR_S, 32 * SPR_S
    out = []
    class _Img:
        pass
    for kind in SPR_KINDS:
        big = Image.new('P', (W, H), 0)
        class FakeImage:
            @staticmethod
            def new(mode, size, col=0):
                return big
        class FakeDraw:
            @staticmethod
            def Draw(im):
                return _SD(ImageDraw.Draw(big))
        gl['Image'], gl['ImageDraw'] = FakeImage, FakeDraw
        try:
            src(kind)
        finally:
            gl['Image'], gl['ImageDraw'] = Image, ImageDraw
        px = big.load()
        data = bytearray(W * H)
        hosp = kind == 'hosp'
        for y in range(H):
            for x in range(W):
                c = px[x, y]
                if not c:
                    continue
                if hosp:
                    v = {1: 191, 2: 189, 3: 190}[c]
                elif c == 1:
                    v = 176 + min(5, max(1, (y - 18 * SPR_S) * 6 // (14 * SPR_S))) if y >= 18 * SPR_S else 177
                elif c == 2:
                    # superstructure: lit top, shadow under, a darker vertical edge
                    v = 182 + min(5, y * 6 // H + (2 if (x + 1 < W and px[x + 1, y] != 2) else 0))
                else:
                    v = 188
                data[y * W + x] = v
        out.append(bytes(data))
    h = ['/* generated by tools/mkdata.py: ship side views, %dx the EP sprites */' % SPR_S,
         '#define SPR_W %d' % W, '#define SPR_H %d' % H, '#define SPR_N %d' % len(SPR_KINDS),
         'extern const unsigned char spr_data[SPR_N][SPR_W * SPR_H];']
    c = ['#include "sprites.h"', 'const unsigned char spr_data[SPR_N][SPR_W * SPR_H] = {']
    for d in out:
        # simple: emit as string literal chunks
        c.append('{' + ','.join(str(b) for b in d) + '},')
    c.append('};')
    write('sprites.h', '\n'.join(h) + '\n')
    write('sprites.c', '\n'.join(c) + '\n')
    # preview
    prev = Image.new('P', (W, H * len(out)))
    pal = [80, 120, 200] + [0] * 765
    for i in range(176, 182): pal[i*3:i*3+3] = [60 - (i-176)*8]*3
    for i in range(182, 188): pal[i*3:i*3+3] = [170 - (i-182)*18]*3
    pal[188*3:188*3+3] = [255, 240, 150]; pal[189*3:189*3+3] = [220, 20, 20]; pal[190*3:190*3+3] = [240]*3; pal[191*3:191*3+3] = [40, 90, 40]
    prev.putpalette(pal)
    for i, d in enumerate(out):
        prev.paste(Image.frombytes('P', (W, H), d), (0, H * i))
    prev.save(os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'build', 'ships_preview.png'))

def export_tod(G, write):
    keyat = G['keyat']
    sets = []
    for step in range(48):
        sets.append(keyat(step / 2.0))
    extra = [
        ((0.12, 0.12, 0.16), (0.60, 0.60, 0.48), (0.40, 0.40, 0.34), (0.02, 0.04, 0.10), (0.0, 0.0, 0.0), (0.30, 0.30, 0.30), (1.0, 1.0, 0.8)),
        ((0.05, 0.05, 0.12), (0.30, 0.30, 0.30), (0.20, 0.20, 0.22), (0.01, 0.02, 0.08), (0.0, 0.0, 0.0), (0.18, 0.18, 0.22), (1.0, 0.9, 0.6)),
        ((0.55, 0.57, 0.60), (0.80, 0.80, 0.80), (0.62, 0.64, 0.66), (0.20, 0.25, 0.30), (0.25, 0.25, 0.28), (0.50, 0.50, 0.52), (1.0, 1.0, 0.9)),
        ((0.06, 0.06, 0.08), (0.16, 0.16, 0.18), (0.10, 0.10, 0.12), (0.01, 0.02, 0.05), (0.0, 0.0, 0.0), (0.10, 0.10, 0.12), (0.9, 0.8, 0.4)),
        ((0.29, 0.29, 0.45), (0.58, 0.58, 0.80), (0.29, 0.29, 0.40), (0.03, 0.06, 0.14), (0.08, 0.08, 0.10), (0.43, 0.43, 0.67), (0.9, 0.9, 1.0))]
    sets += [list(e) for e in extra]
    rows = []
    for s in sets:
        rows.append('{' + ','.join('{%d,%d,%d}' % tuple(max(0, min(255, round(c * 255))) for c in col) for col in s) + '}')
    write('tod.h', '/* sky_top, sky_horizon, sea_horizon, sea_bottom, hull, superstructure, light (tools/ep/gen.py KEY) */\n'
          'static const unsigned char tod_tab[%d][7][3] = {\n%s\n};\n' % (len(sets), ',\n'.join(rows)))
