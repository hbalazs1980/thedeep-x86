# PC (486 DOS) texts that replace the Enterprise ones in the manual: HU / EN
CH2 = {'hu': '''<h2>2. Indítás és rendszerkövetelmény</h2>
<p><b>Rendszerkövetelmény:</b> 486-os PC (486DX vagy jobb, ajánlott 486DX2-66), legalább <b>8 MB RAM</b>, VESA-képes SVGA kártya
<b>640×480, 256 szín</b> móddal (VESA 101h), MS-DOS 6.x vagy DR-DOS 5 (vagy újabb). Hangkártya: <b>Sound Blaster 16, AWE32 vagy AWE64</b>
(16 bites sztereó, 22 kHz); régebbi Sound Blasteren 8 bites monó hanggal szól. Hangkártya nélkül is fut, csak néma.
Joystick (game port) nem kötelező.</p>
<p><b>VLB és lineáris képmemória.</b> Ha a videokártya VESA 2.0-s és tud lineáris képmemóriát (LFB, a VLB- és PCI-kártyák többsége
tudja, szükség esetén UNIVBE-vel), a játék a teljes képet egyben másolja át a kártyára: ez a leggyorsabb. Ha nem, a régi, ablakos
(bankváltós) módon rajzol, ami lassabb, de minden VESA kártyán működik. A játék csak a megváltozott sorokat viszi át a kártyára.</p>
<p><b>Hang.</b> A játék a <kbd>BLASTER</kbd> környezeti változóból olvassa a kártya címét, megszakítását és DMA csatornáit
(az AWE64 telepítője beállítja az AUTOEXEC.BAT-ban), például:</p>
<p style="margin-left:16pt"><kbd>SET BLASTER=A220 I5 D1 H5 T6</kbd></p>
<p>A <kbd>H</kbd> (16 bites DMA) megadásakor 16 bites sztereó hang szól. Ha nincs <kbd>BLASTER</kbd> változó, a játék hang nélkül indul.</p>
<p><b>Memória.</b> A játék 32 bites védett módban fut a mellékelt <b>HDPMI32</b> DPMI-szerverrel (a HX DOS Extender része, ingyenes).
EMM386 vagy más memóriakezelő mellett is fut. 8 MB-os gépen kb. 6,5 MB szabad kiterjesztett (XMS) memória kell: nagy SMARTDRV-gyorsítótárat (pl. 2 MB) ne tölts be, 256 KB elég (a mintafájlok így állítják be). A nagy képek, a térkép táblája és a hangok a játék mellett lévő fájlokból jönnek, a memóriában csak az van, ami éppen kell. Az X4-es égbolt-panoráma (kb. 0,9 MB) a küldetés elején, az X1-essel együtt készül el.</p>
<p>A játék fájljai (mind ugyanabban a könyvtárban, 8.3-as nevekkel):</p>
<table><tr><th style="width:26%">Fájl</th><th>Mi ez</th></tr>
<tr><td><b>THEDEEP.BAT</b></td><td>Az indító: elindítja a DPMI-szervert, majd a játékot.</td></tr>
<tr><td><b>THEDEEP.EXE</b></td><td>A program (32 bites, DJGPP).</td></tr>
<tr><td><b>HDPMI32.EXE</b></td><td>DPMI-szerver (HX DOS Extender, Japheth / Andreas Grech, ingyenes).</td></tr>
<tr><td><b>THEDEEP.SND</b></td><td>A hangok és zenék mintái (kb. 2,5 MB).</td></tr>
<tr><td><b>THEDEEP.SEA</b></td><td>A tenger hullámtextúrája.</td></tr>
<tr><td><b>THEDEEP.PIC</b></td><td>A festett képek (címkép, eligazítás, egyenruha, kiképzés, finálé): mindig csak az éppen látható van a memóriában.</td></tr>
<tr><td><b>THEDEEP.MAP</b></td><td>A TAB térkép előre kiszámolt szárazföld- és mélységtáblája (2 MB). A játék nem tölti be: rajzoláskor a szükséges sorokat olvassa belőle.</td></tr>
<tr><td>THEDEEP1.SAV … THEDEEP5.SAV</td><td>A mentett játékállások (F1). Az első mentéskor jönnek létre.</td></tr>
<tr><td>THEDEEP.CAR</td><td>A karrier állása és hadinaplója. Magától mentődik: új karrier indításakor, minden sikeres küldetés után és karrier közben minden <kbd>F1</kbd> mentéskor. Ha a karriert, a dicsőséglistát vagy az automatikus mentést nem lehet kiírni (írásvédett vagy betelt lemez), a játék megáll: „A MENTÉS NEM SIKERÜLT!”, a <kbd>SPACE</kbd> újra próbálja (közben levehető az írásvédelem, vagy helyet csinálhatsz), az <kbd>ESC</kbd> mentés nélkül megy tovább. Az <kbd>F1</kbd> mentés hibáját az üzenetsor írja ki.</td></tr>
<tr><td>THEDEEP.HOF</td><td>A dicsőséglista (öt legjobb karrier).</td></tr>
<tr><td>THEDEEP.KEY, THEDEEP.CFG</td><td>Az átdefiniált billentyűk és a menü beállításai (nyelv, nehézség, irányítás, zene, segítségek).</td></tr>
</table>
<p>Telepítés: másold a fájlokat egy könyvtárba (pl. <kbd>C:\\THEDEEP</kbd>), lépj be, és indítsd:</p>
<p style="margin-left:16pt"><kbd>CD \\THEDEEP</kbd><br><kbd>THEDEEP</kbd></p>
<p>A lemez legyen írható, különben a mentés nem működik. A főmenü <b>KILÉPÉS</b> pontja visszaad a DOS-ba.</p>
<p><b>Minta CONFIG.SYS és AUTOEXEC.BAT.</b> Az <kbd>INDITO\\MSDOS6</kbd> és az <kbd>INDITO\\DRDOS5</kbd> könyvtárban egy-egy kész
indítófájl-pár van egy AWE64-es 486-oshoz. Ne másold rá vakon a sajátodra: vesd össze vele, és az útvonalakat (<kbd>C:\\DOS</kbd>,
<kbd>C:\\DRDOS</kbd>, <kbd>C:\\CTCM</kbd>, <kbd>C:\\SB16</kbd>) igazítsd a gépedhez. Az MS-DOS 6-os változat induláskor menüt ad:
<b>THE DEEP</b> (csak HIMEM, EMM386 nélkül, a leggyorsabb, és rögtön indul a játék) vagy <b>Normál</b> (EMM386 és felső memória a többi
programhoz). A DR-DOS 5-ös változat memóriakezelő nélkül indul, ilyenkor a HDPMI32 maga kapcsol védett módba. Az EMM386.SYS sora
benne van, de ki van kapcsolva (REM). Mindkettő tartalmazza az AWE64 beállítását: CTCM (Plug and Play), <kbd>BLASTER</kbd>
és <kbd>SOUND</kbd> változó, DIAGNOSE, AWEUTIL, MIXERSET.</p>
<p><b>Ha gond van:</b> <kbd>SET THEDEEP_NOLFB=1</kbd> kikapcsolja a lineáris képmemóriát (ha a kép hibás), <kbd>SET THEDEEP_NOSOUND=1</kbd>
a hangot, <kbd>SET THEDEEP_NOJOY=1</kbd> a joystick keresését. Kilépéskor a játék kiírja, milyen videó- és hangmódot használt.</p>
''', 'en': '''<h2>2. Starting and requirements</h2>
<p><b>Requirements:</b> a 486 PC (486DX or better, 486DX2-66 recommended), at least <b>8 MB RAM</b>, a VESA SVGA card with the
<b>640×480, 256 colour</b> mode (VESA 101h), MS-DOS 6.x or DR-DOS 5 (or later). Sound: <b>Sound Blaster 16, AWE32 or AWE64</b>
(16-bit stereo, 22 kHz); older Sound Blasters play 8-bit mono. Without a sound card the game runs silently.
A joystick (game port) is optional.</p>
<p><b>VLB and the linear frame buffer.</b> If the video card is VESA 2.0 and offers a linear frame buffer (LFB; most VLB and PCI cards
do, with UNIVBE if needed), the game copies the picture to the card in one go: the fastest way. Otherwise it uses the older windowed
(bank switching) access, slower but working on every VESA card. Only the rows that changed are sent to the card.</p>
<p><b>Sound.</b> The game reads the card's address, IRQ and DMA channels from the <kbd>BLASTER</kbd> environment variable
(the AWE64 setup puts it in AUTOEXEC.BAT), for example:</p>
<p style="margin-left:16pt"><kbd>SET BLASTER=A220 I5 D1 H5 T6</kbd></p>
<p>With <kbd>H</kbd> (16-bit DMA) given, the sound is 16-bit stereo. Without a <kbd>BLASTER</kbd> variable the game starts silent.</p>
<p><b>Memory.</b> The game runs in 32-bit protected mode with the included <b>HDPMI32</b> DPMI server (part of the free HX DOS Extender).
It also runs beside EMM386 and other memory managers. On an 8 MB PC it needs about 6.5 MB of free extended (XMS) memory: do not load a big SMARTDRV cache (e.g. 2 MB), 256 KB is enough (the sample boot files set it so). The big pictures, the chart table and the sounds come from the files beside the game; only what is needed at the moment is kept in memory. The X4 sky panorama (about 0.9 MB) is built at the start of a mission, together with the X1 one.</p>
<p>The game's files (all in the same directory, 8.3 names):</p>
<table><tr><th style="width:26%">File</th><th>What it is</th></tr>
<tr><td><b>THEDEEP.BAT</b></td><td>The starter: loads the DPMI server, then the game.</td></tr>
<tr><td><b>THEDEEP.EXE</b></td><td>The program (32-bit, DJGPP).</td></tr>
<tr><td><b>HDPMI32.EXE</b></td><td>DPMI server (HX DOS Extender, free).</td></tr>
<tr><td><b>THEDEEP.SND</b></td><td>The sound and music samples (about 2.5 MB).</td></tr>
<tr><td><b>THEDEEP.SEA</b></td><td>The sea wave texture.</td></tr>
<tr><td><b>THEDEEP.PIC</b></td><td>The painted pictures (title, briefing, uniform, training, finale): only the one on screen is kept in memory.</td></tr>
<tr><td><b>THEDEEP.MAP</b></td><td>The precomputed land and depth table of the TAB chart (2 MB). The game does not load it: it reads the rows it needs while drawing.</td></tr>
<tr><td>THEDEEP1.SAV … THEDEEP5.SAV</td><td>Saved games (F1), created at the first save.</td></tr>
<tr><td>THEDEEP.CAR</td><td>The career and its patrol log. Saved by itself: at a new career, after every successful mission and at every <kbd>F1</kbd> save during a career. If the career, the hall of fame or the automatic save cannot be written (write-protected or full disk), the game stops: "SAVING FAILED!", <kbd>SPACE</kbd> tries again (meanwhile you can remove the write protection or make room), <kbd>ESC</kbd> goes on without saving. A failed <kbd>F1</kbd> save is reported on the message line.</td></tr>
<tr><td>THEDEEP.HOF</td><td>The hall of fame (the five best careers).</td></tr>
<tr><td>THEDEEP.KEY, THEDEEP.CFG</td><td>Redefined keys and the menu settings (language, difficulty, controls, music, aids).</td></tr>
</table>
<p>Installing: copy the files into a directory (e.g. <kbd>C:\\THEDEEP</kbd>), change to it and start:</p>
<p style="margin-left:16pt"><kbd>CD \\THEDEEP</kbd><br><kbd>THEDEEP</kbd></p>
<p>The disk must be writable, or saving will not work. <b>EXIT GAME</b> in the main menu returns to DOS.</p>
<p><b>Sample CONFIG.SYS and AUTOEXEC.BAT.</b> The <kbd>INDITO\\MSDOS6</kbd> and <kbd>INDITO\\DRDOS5</kbd> directories hold a ready pair
of boot files for a 486 with an AWE64. Compare them with yours rather than copying them over blindly, and fix the paths (<kbd>C:\\DOS</kbd>,
<kbd>C:\\DRDOS</kbd>, <kbd>C:\\CTCM</kbd>, <kbd>C:\\SB16</kbd>) to match your PC. The MS-DOS 6 version shows a boot menu: <b>THE DEEP</b>
(HIMEM only, no EMM386: the fastest, and the game starts at once) or <b>Normal</b> (EMM386 and upper memory for your other programs).
The DR-DOS 5 version boots without a memory manager, so HDPMI32 switches to protected mode itself. Its EMM386.SYS line is there but switched
off (REM). Both set up the AWE64: CTCM (Plug and Play), the <kbd>BLASTER</kbd> and <kbd>SOUND</kbd> variables, DIAGNOSE, AWEUTIL, MIXERSET.</p>
<p><b>Troubleshooting:</b> <kbd>SET THEDEEP_NOLFB=1</kbd> turns the linear frame buffer off (if the picture is wrong), <kbd>SET THEDEEP_NOSOUND=1</kbd>
the sound, <kbd>SET THEDEEP_NOJOY=1</kbd> the joystick detection. On exit the game prints the video and sound mode it used.</p>
'''}

CH19 = {'hu': '''<h2>19. Technikai megjegyzések</h2>
<ul>
<li>A kép 640×480 képpont, 256 szín (VESA 101h). A tenger textúrája a THEDEEP.SEA fájlból jön (FFT-vel számolt hullámmező, több felbontásban), soronként perspektivikusan, assembly rutinnal rajzolva.</li>
<li>Viharban a hullámok magasabbak, a hajók és a saját hajónk is a hullámzásnak megfelelően billegnek és bólintanak.</li>
<li>A kormány finom: a gomb nyomva tartására a lapát fokozatosan tér ki, elengedve visszaáll középre, és a hajó minden képkockában fordul, nem lépcsőzetesen.</li>
<li>A hajók és repülők helyzetét a játék képkockánként interpolálja, ezért egyenletesen mozognak.</li>
<li>Csak a megváltozott képsorok kerülnek át a videokártyára; a műszerfal, az állapotsor és az üzenetsor csak változáskor rajzolódik újra.</li>
<li><b>Sebesség</b> (DOSBox, 486DX2-66-nak megfelelő beállítással mérve): viharban, 15 hajóval, folyamatos fordulás közben kb. 27 kép/s X1-en; ebből 4 égő hajóval kb. 22 kép/s; a máltai partnál körbeforgó periszkóppal kb. 26 kép/s X1-en és 15 kép/s X4-en. Nyugodt tengeren 35 kép/s felett.</li>
<li>A hangok 22 kHz-es minták, a zene és a hanghatások szoftveresen keverve, sztereóban, a forrásuk irányából szólnak (SB16/AWE). A zenekar hangszerei kidolgozott minták: nyolcpultos vonóskar vonózajjal és testrezonanciával, háromszólamú rézfúvós szekció ajakbeállással, fuvola fúvászajjal, pengetett nagybőgő, üstdob a membrán felhangjaival, pergődob és cintányér; mindegyik kis termi zengetéssel. A memóriában 8 bites μ-law formában vannak (feleannyi hely), lejátszáskor 16 bitesre bővülnek.</li>
<li><kbd>F12</kbd>: képernyőkép (SHOT000.BMP, SHOT001.BMP …) a játék könyvtárába. <kbd>F3</kbd>: zene ki/be.</li>
</ul>
''', 'en': '''<h2>19. Technical notes</h2>
<ul>
<li>The picture is 640×480 pixels, 256 colours (VESA 101h). The sea texture comes from THEDEEP.SEA (an FFT wave field at several resolutions), drawn row by row in perspective by an assembly routine.</li>
<li>In a storm the waves are higher, and the ships and our own boat roll and pitch with the swell.</li>
<li>The rudder is fine-grained: held, the blade swings out gradually; released, it returns amidships, and the boat turns every frame, not in steps.</li>
<li>Ships and planes are interpolated every frame, so they move smoothly.</li>
<li>Only the rows that changed go to the video card; the panel, the status line and the message line are redrawn only when they change.</li>
<li><b>Speed</b> (DOSBox set to a 486DX2-66): in a storm with 15 ships while turning about 27 frames/s at X1; with 4 of them burning about 22; at the Maltese coast with the periscope turning about 26 at X1 and 15 at X4. In calm seas above 35.</li>
<li>Sounds are 22 kHz samples; music and effects are mixed in software, in stereo, from the direction of their source (SB16/AWE). The orchestra uses detailed instrument samples: an eight-desk string section with bow noise and body resonances, a three-player brass section with lip scoops, a breathy flute, plucked double bass, timpani with the membrane overtones, snare drum and cymbal, each with a small hall reverb. In memory they are kept as 8-bit mu-law (half the space) and expanded to 16 bits when played.</li>
<li><kbd>F12</kbd>: screenshot (SHOT000.BMP, SHOT001.BMP …) into the game directory. <kbd>F3</kbd>: music on/off.</li>
</ul>
'''}

CH21 = {'hu': '''<h2 class="brk">21. A technológia és a kihívások</h2>
<p>Ez a fejezet a PC-s átirat hátterét mutatja be. A játékhoz nem kell elolvasni.</p>
<h3>Az eredeti: Enterprise 128</h3>
<p>A THE DEEP eredetileg Enterprise 128-ra készült, Z80 assemblyben (128 KB RAM, 4 színű periszkópkép soronkénti palettákkal).
A PC-s változat ennek a játéknak a teljes átirata: ugyanaz a 35 küldetés, ugyanazok a hajók, fegyverek, szabályok, a kiképzés és a karrier: 35 küldetéses karrier 10 bónuszfeladattal, kadéttól sorhajókapitányig 13 kitüntetéssel.
A szövegek, a küldetések, a térkép és a tengerfenék adatai közvetlenül az Enterprise-os forrásból készülnek, így a két változat tartalma egyezik.</p>
<h3>C és 32 bites védett mód</h3>
<p>A PC-s program C nyelven készült (DJGPP, GCC 12), 486-os processzorra optimalizálva, a legforróbb rajzoló részek assemblyben.
A HDPMI32 DPMI-szerver alatt 32 bites védett módban fut, így a teljes memória elérhető. Az időzítés a PC időzítőjéről (PIT) jön,
a billentyűzetet és a hangkártyát saját megszakításkezelő kezeli.</p>
<h3>Grafika: 640×480, 256 szín</h3>
<p>Minden kép újra készült, nagyobb felbontásban és részletesebben: a hajók a korabeli tervrajzokból rajzolt oldalnézetekből (több száz képpont hosszú, árnyalt sprite-ok),
a saját tengeralattjáró 3D modellből, a repülők térben forgatható modellek, az eligazító tiszt arca domborzati térképből árnyalt kép, mozgó szájjal és pislogással.
A tenger valódi hullámtextúra, a parti dombok és Valletta látképe a térkép adataiból rajzolódik.</p>
<h3>Sebesség a 486-oson</h3>
<p>A legnagyobb kihívás az volt, hogy a részletes kép nagy csatában is gyors maradjon egy 486-oson. Néhány szabály, amit a fejlesztés során betartottunk:
képpontonként nincs lebegőpontos művelet, szinusz, osztás vagy hatványozás (táblázatok és fixpontos számítás helyettük); a füstpamacsok előre kiszámolt
alakokból rajzolódnak; a szárazföld a legközelebbi résztől kifelé, takarás-figyeléssel készül, így minden képpont csak egyszer íródik;
a képernyőre csak a megváltozott sorok kerülnek. Minden változás után a sebességet DOSBoxban, 486DX2-66-nak megfelelő beállítással mértük.</p>
<h3>Hang: Sound Blaster</h3>
<p>A hangok és zenék számítógéppel szintetizált minták (THEDEEP.SND), a játék saját keverője szól több csatornán, sztereóban.
SB16/AWE kártyán 16 bites, auto-init DMA-val, régebbi Sound Blasteren 8 bites módban.</p>
<h3>Tesztelés</h3>
<p>A játék ugyanabból a forrásból Linuxon is lefordul egy teszt-változatra, amely szkriptből vezérelhető (billentyűk, várakozás, képernyőkép).
Ezzel készült a kézikönyv összes képe is. A DOS-os változatot DOSBoxban teszteltük, MS-DOS alatt, HDPMI32-vel, Sound Blaster 16 emulációval.</p>
<h3>A fejlesztés módja</h3>
<p>Az Enterprise-os változathoz hasonlóan a PC-s átiratot is Claude (az Anthropic mesterséges intelligenciája) írta, Balázs kérései és visszajelzései alapján.</p>
''', 'en': '''<h2 class="brk">21. Technology and challenges</h2>
<p>This chapter describes the background of the PC version. You do not need it to play.</p>
<h3>The original: Enterprise 128</h3>
<p>THE DEEP was first written for the Enterprise 128 in Z80 assembly (128 KB RAM, a 4-colour periscope picture with per-row palettes).
The PC version is a complete port of that game: the same 35 missions, ships, weapons, rules, training and career: a 35-mission career with 10 bonus tasks, from Midshipman to Captain with 13 decorations.
The texts, missions, chart and seabed data are generated straight from the Enterprise source, so both versions have the same content.</p>
<h3>C and 32-bit protected mode</h3>
<p>The PC program is written in C (DJGPP, GCC 12), optimised for the 486, with the hottest drawing code in assembly.
It runs in 32-bit protected mode under the HDPMI32 DPMI server, so all memory is available. Timing comes from the PC timer (PIT);
the keyboard and the sound card have their own interrupt handlers.</p>
<h3>Graphics: 640×480, 256 colours</h3>
<p>Every picture was made anew, at higher resolution and in more detail: the ships from side views drawn after period plans (shaded sprites hundreds of pixels long),
our own submarine from a 3D model, the planes as models turning in space, the briefing officer's face shaded from a height map, with a moving mouth and blinking eyes.
The sea is a real wave texture; the coastal hills and the Valletta skyline are drawn from the chart data.</p>
<h3>Speed on a 486</h3>
<p>The biggest challenge was keeping the detailed picture fast on a 486 even in a big battle. Rules kept during development:
no floating point, sine, division or powers per pixel (tables and fixed point instead); smoke puffs are drawn from precomputed shapes;
land is drawn from the nearest part outwards with coverage tracking, so every pixel is written once; only changed rows go to the screen.
After every change the speed was measured in DOSBox set to a 486DX2-66.</p>
<h3>Sound: Sound Blaster</h3>
<p>Sounds and music are computer-synthesised samples (THEDEEP.SND), played by the game's own multi-channel stereo mixer;
16-bit auto-init DMA on SB16/AWE cards, 8-bit on older Sound Blasters.</p>
<h3>Testing</h3>
<p>The same source also builds a Linux test version that can be driven by scripts (keys, waits, screenshots); every picture in this manual was made with it.
The DOS version was tested in DOSBox under MS-DOS with HDPMI32 and Sound Blaster 16 emulation.</p>
<h3>How it was made</h3>
<p>Like the Enterprise version, the PC port was written by Claude (Anthropic's AI), following Balázs's requests and feedback.</p>
'''}

JOY = {'hu': '''<h3>Joystick</h3>
<p>A PC game portjára kötött joystick a menü IRÁNYÍTÁS pontjában kapcsolható be (BILL. + JOYSTICK). A játék induláskor megméri a középállást, ezért induláskor a kar legyen középen.</p>
<table><tr><th style="width:24%">Joystick</th><th>Funkció</th></tr>
<tr><td>Balra / jobbra</td><td>Kormány (finoman, mint a nyilak)</td></tr>
<tr><td>Fel / le</td><td>Mélységi kormány: emelkedés / merülés</td></tr>
<tr><td>Tűz nyomva + fel / le</td><td>Ballaszt kifúvása / elárasztása</td></tr>
<tr><td>Tűz (rövid megnyomás)</td><td>Torpedó, a gomb felengedésekor. A menükben és az eligazításon: elfogadás, továbblépés.</td></tr>
</table>
<p>A joystick a kormány, a mélységi kormány és a ballaszt átdefiniált billentyűit követi. A többi funkcióhoz (géptávíró, periszkóp, motor stb.) billentyű kell.</p>
''', 'en': '''<h3>Joystick</h3>
<p>A joystick on the PC game port is turned on in the CONTROLS item of the menu (KEYB. + JOYSTICK). The game measures the centre position at start-up, so keep the stick centred then.</p>
<table><tr><th style="width:24%">Joystick</th><th>Function</th></tr>
<tr><td>Left / right</td><td>Rudder (smooth, like the arrow keys)</td></tr>
<tr><td>Up / down</td><td>Hydroplanes: rise / dive</td></tr>
<tr><td>Fire held + up / down</td><td>Blow / flood the ballast</td></tr>
<tr><td>Fire (short press)</td><td>Torpedo, on release. In menus and briefings: accept, continue.</td></tr>
</table>
<p>The joystick follows the redefined keys of the rudder, hydroplanes and ballast. The other functions (telegraph, periscope, engine etc.) need keys.</p>
'''}
