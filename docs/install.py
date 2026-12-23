# Manual: installing with INSTALL.EXE (HU/EN), with the installer's screens (docs/img/kepek/telepito_*.png,
# made by tools/install/shots.sh).  Inserted into chapter 2 before the "copy the files" paragraph.

def fig(lang, a, b, cap):
    return '<figure class="half"><img src="img/telepito_%s_%d.png"> <img src="img/telepito_%s_%d.png"><figcaption>%s</figcaption></figure>\n' % (lang, a, lang, b, cap)

HU = '''<h3>Telepítés a telepítővel (INSTALL.EXE)</h3>
<p>Az <b>INSTALL.EXE</b> egyetlen DOS-os program, benne van a teljes játék. A kiadás mellett található, a forrás git bundle-jének
klónjában pedig a <kbd>kesz\\INSTALL.EXE</kbd> helyen, így fordítani semmit sem kell. Önmagában fut (16 bites program, DPMI-szerver
nem kell hozzá), MS-DOS 5-től és DR-DOS 5-től felfelé, DOSBoxban is. Másold a gépre (kb. 5 MB), és indítsd el: <kbd>INSTALL</kbd>.
A lépések között az <kbd>ENTER</kbd> visz tovább, az <kbd>ESC</kbd> vissza.</p>
''' + fig('hu', 1, 2, 'Balra: a nyelv választása (ez lesz a játék nyelve is). Jobbra: a gép vizsgálata.') + '''
<p><b>A gép vizsgálata.</b> A telepítő megnézi a szabad memóriát (8 MB RAM kell, kb. 6 MB szabad XMS), a VESA 640×480×256-os módot és
azt, hogy a kártya tud-e lineáris képmemóriát, a Sound Blastert, a joystickot és a DOS változatát. A hangkártyát a <kbd>BLASTER</kbd>
változóból olvassa; ha az nincs, maga keresi meg a 220h–280h címen, és SB16-on vagy AWE-n a kártya keverőjéből a megszakítást és a
DMA-csatornákat is kiolvassa. Zöld pipa: rendben; sárga felkiáltójel: nem kötelező (például nincs joystick); piros x: hiányzik, a játék
csak a pótlása után fut (telepíteni így is lehet).</p>
''' + fig('hu', 3, 4, 'Balra: a célkönyvtár. Jobbra: a beállítások.') + '''
<p><b>Célkönyvtár.</b> Alapból <kbd>C:\\THEDEEP</kbd>; DOS-os 8.3-as nevek kellenek. A telepítő ellenőrzi, hogy a meghajtó létezik-e,
és van-e rajta elég hely (kb. 10 MB). Ha a könyvtárban már van THE DEEP, <b>frissít</b>: a mentett játékállások, a karrier, a
dicsőségtábla és az átdefiniált billentyűk megmaradnak, a korábbi beállítások lesznek az alapértékek.</p>
<p><b>Beállítások.</b> <kbd>FEL</kbd>/<kbd>LE</kbd> választ, <kbd>BALRA</kbd>/<kbd>JOBBRA</kbd> módosít, a sor alatt rövid magyarázat áll.</p>
<table><tr><th style="width:26%">Sor</th><th>Mit állít</th></tr>
<tr><td>Hang</td><td>Sound Blaster vagy nincs (a játék némán fut).</td></tr>
<tr><td>BLASTER</td><td>A kártya címe, megszakítása és DMA-csatornái (<kbd>ENTER</kbd>: szerkesztés), pl. <kbd>A220 I5 D1 H5 T6</kbd>. A felismert érték áll benne.</td></tr>
<tr><td>Billentyűzet</td><td>Magyar (QWERTZ) vagy amerikai (QWERTY) kiosztás a játékban.</td></tr>
<tr><td>Irányítás</td><td>Billentyűzet, vagy billentyűzet és joystick (lásd: Joystick).</td></tr>
<tr><td>Nehézség</td><td>Könnyű, normál vagy nehéz; később a BEÁLLÍTÁSOK menüben is állítható.</td></tr>
<tr><td>Képmemória</td><td>Lineáris (gyors, VESA 2.0) vagy bankváltós (lassabb, de minden VESA kártyán megy). Hibás kép esetén a bankváltóst válaszd.</td></tr>
</table>
''' + fig('hu', 5, 6, 'Balra: összegzés a telepítés előtt. Jobbra: kész, a játék rögtön indítható.') + '''
<p><b>Telepítés.</b> A telepítő kicsomagolja a fájlokat (mindegyiket CRC-vel ellenőrzi, sérült telepítőt jelez), majd megírja a géphez
illő <b>THEDEEP.CFG</b>-t (nyelv, nehézség, irányítás, billentyűzet) és <b>THEDEEP.BAT</b>-ot: ez beállítja a <kbd>BLASTER</kbd> változót,
és ha kell, a <kbd>THEDEEP_NOSOUND</kbd>, <kbd>THEDEEP_NOJOY</kbd>, <kbd>THEDEEP_NOLFB</kbd> kapcsolót, amelyeket a játék után vissza is töröl.
A CONFIG.SYS-hez és az AUTOEXEC.BAT-hoz nem nyúl (mintájuk az INDITO könyvtárban van, lásd lent). A végén az <b>Indítás most</b> rögtön
elindítja a játékot; később <kbd>CD \\THEDEEP</kbd>, majd <kbd>THEDEEP</kbd>.</p>
<p><b>Hajlékonylemezen</b> (4 db 1,44 MB-os lemez): Linuxon <kbd>split -b 1400k -d -a 3 INSTALL.EXE INSTALL.</kbd>, a darabokat
(INSTALL.000 … INSTALL.003) egy könyvtárba másolva a 486-oson: <kbd>COPY /B INSTALL.000+INSTALL.001+INSTALL.002+INSTALL.003 INSTALL.EXE</kbd>,
majd <kbd>INSTALL</kbd>.</p>
<h3>Telepítés kézzel</h3>
'''

EN = '''<h3>Installing with the installer (INSTALL.EXE)</h3>
<p><b>INSTALL.EXE</b> is a single DOS program with the whole game inside. It comes with the release, and in a clone of the source git
bundle it is at <kbd>kesz\\INSTALL.EXE</kbd>, so nothing has to be built. It runs on its own (a 16-bit program, no DPMI server needed),
on MS-DOS 5 / DR-DOS 5 and later, and in DOSBox. Copy it to the PC (about 5 MB) and run it: <kbd>INSTALL</kbd>. <kbd>ENTER</kbd> goes
to the next step, <kbd>ESC</kbd> back.</p>
''' + fig('en', 1, 2, 'Left: the language (also the game\'s language). Right: checking the machine.') + '''
<p><b>Checking the machine.</b> The installer looks at the free memory (8 MB RAM needed, about 6 MB free XMS), the VESA 640×480×256 mode
and whether the card has a linear frame buffer, the Sound Blaster, the joystick and the DOS version. It reads the sound card from the
<kbd>BLASTER</kbd> variable; without one it probes 220h–280h itself, and on an SB16 or AWE it reads the IRQ and DMA channels from the
card's mixer. Green tick: fine; yellow exclamation mark: optional (e.g. no joystick); red x: missing, the game runs only once it is
fixed (installing still works).</p>
''' + fig('en', 3, 4, 'Left: the target directory. Right: the settings.') + '''
<p><b>Target directory.</b> <kbd>C:\\THEDEEP</kbd> by default; DOS 8.3 names only. The installer checks that the drive exists and has
enough space (about 10 MB). If THE DEEP is already there, it is <b>updated</b>: saved games, career, hall of fame and redefined keys stay,
and the old settings become the defaults.</p>
<p><b>Settings.</b> <kbd>UP</kbd>/<kbd>DOWN</kbd> chooses, <kbd>LEFT</kbd>/<kbd>RIGHT</kbd> changes; a short help line is shown below.</p>
<table><tr><th style="width:26%">Row</th><th>What it sets</th></tr>
<tr><td>Sound</td><td>Sound Blaster or none (the game runs silent).</td></tr>
<tr><td>BLASTER</td><td>The card's address, IRQ and DMA channels (<kbd>ENTER</kbd>: edit), e.g. <kbd>A220 I5 D1 H5 T6</kbd>. The detected value is filled in.</td></tr>
<tr><td>Keyboard</td><td>Hungarian (QWERTZ) or US (QWERTY) layout in the game.</td></tr>
<tr><td>Controls</td><td>Keyboard, or keyboard and joystick (see Joystick).</td></tr>
<tr><td>Difficulty</td><td>Easy, normal or hard; can be changed later in SETTINGS.</td></tr>
<tr><td>Video memory</td><td>Linear (fast, VESA 2.0) or banked (slower, works on every VESA card). Choose banked if the picture is broken.</td></tr>
</table>
''' + fig('en', 5, 6, 'Left: the summary before installing. Right: done, the game can be started at once.') + '''
<p><b>Installing.</b> The installer unpacks the files (each checked by CRC; a damaged installer is reported), then writes
<b>THEDEEP.CFG</b> (language, difficulty, controls, keyboard) and <b>THEDEEP.BAT</b> for this machine: it sets the <kbd>BLASTER</kbd>
variable and, if needed, <kbd>THEDEEP_NOSOUND</kbd>, <kbd>THEDEEP_NOJOY</kbd>, <kbd>THEDEEP_NOLFB</kbd>, cleared again after the game.
CONFIG.SYS and AUTOEXEC.BAT are not touched (samples are in the INDITO directory, see below). At the end <b>Start the game now</b>
runs it; later <kbd>CD \\THEDEEP</kbd>, then <kbd>THEDEEP</kbd>.</p>
<p><b>On floppies</b> (4 disks of 1.44 MB): on Linux <kbd>split -b 1400k -d -a 3 INSTALL.EXE INSTALL.</kbd>; copy the parts
(INSTALL.000 … INSTALL.003) into one directory on the 486 and join them: <kbd>COPY /B INSTALL.000+INSTALL.001+INSTALL.002+INSTALL.003 INSTALL.EXE</kbd>,
then <kbd>INSTALL</kbd>.</p>
<h3>Installing by hand</h3>
'''

def apply(s, hu, sub):
    if hu: return sub(s, '<p>Telepítés: másold a fájlokat', HU + '<p>Telepítés kézzel: másold a fájlokat')
    return sub(s, '<p>Installing: copy the files', EN + '<p>Installing by hand: copy the files')
