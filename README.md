# THE DEEP – PC 486 DOS változat

Valós idejű tengeralattjáró-szimulátor: a Királyi Haditengerészet HMS UNDERTOW nevű U-osztályú tengeralattjárója Máltáról, 1940–1944.
Az Enterprise 128-as THE DEEP teljes átirata 486-os PC-re: ugyanaz a 35 küldetéses karrier 10 bónuszfeladattal, kadéttól sorhajókapitányig 13 kitüntetéssel, a kiképzés és a szabad őrjárat,
új, részletes **640×480-as, 256 színű VGA grafikával** és **Sound Blaster** hanggal.
A karriert nyolc rajzolt, mozgó **történelmi átvezető** köti össze (Tarantótól a hazatérésig, zenével; átugorható, kikapcsolható, az ELŐREHALADÁS menüben újranézhető).

## Rendszerkövetelmény

| | |
|---|---|
| Gép | 486DX vagy jobb, ajánlott 486DX2-66 |
| Memória | legalább 8 MB RAM |
| Videó | VESA SVGA kártya 640×480×256 móddal (VESA 101h); VESA 2.0 lineáris képmemóriával (VLB/PCI) a leggyorsabb |
| Hang | Sound Blaster 16 / AWE32 / AWE64 (16 bites sztereó); régebbi SB-n 8 bites monó; nélküle néma |
| Rendszer | MS-DOS 6.x vagy DR-DOS 5 (vagy újabb) |
| Irányítás | billentyűzet; joystick (game port) választható |

## Telepítés és indítás

1. Csomagold ki a `THEDEEP.ZIP`-et egy könyvtárba, pl. `C:\THEDEEP` (vagy másold át a `THEDEEP` mappa fájljait).
2. A hangkártyához legyen beállítva a `BLASTER` változó (az AWE64 telepítője beírja az AUTOEXEC.BAT-ba), pl. `SET BLASTER=A220 I5 D1 H5 T6`.
3. Indítás: `CD \THEDEEP`, majd `THEDEEP` (a `THEDEEP.BAT` elindítja a HDPMI32 DPMI-szervert és a játékot).

Kilépés: játék közben `ESC` = szünet, `M` = főmenü, majd **KILÉPÉS A JÁTÉKBÓL**. A lemez legyen írható (mentés, karrier, beállítások).

Minta indítófájlok AWE64-es 486-oshoz: `INDITO\MSDOS6\` (CONFIG.SYS menüvel: THE DEEP = csak HIMEM, rögtön indul a játék;
Normál = EMM386 + felső memória) és `INDITO\DRDOS5\` (memóriakezelő nélkül, az EMM386.SYS sora REM-mel kikapcsolva). Mindkettő
beállítja az AWE64-et (CTCM, `BLASTER`, `SOUND`, DIAGNOSE, AWEUTIL, MIXERSET). Az útvonalakat igazítsd a gépedhez.

Ha gond van: `SET THEDEEP_NOLFB=1` (hibás kép), `SET THEDEEP_NOSOUND=1` (hang nélkül), `SET THEDEEP_NOJOY=1` (joystick nélkül).
Kilépéskor a játék kiírja, milyen videó- és hangmódot használt.

## Telepítés a git bundle kész játékából (`kesz/THEDEEP`)

A bundle-ben a lefordított, azonnal futtatható játék is benne van, fordítani nem kell. A mappa ugyanazokat a fájlokat tartalmazza, mint a `THEDEEP.ZIP`
(kb. 10 MB, minden fájlnév DOS-os 8.3-as, nagybetűs).

1. Klónozd a bundle-t egy Linuxos (vagy bármilyen gites) gépen: `git clone thedeep-x86.bundle thedeep-x86`.
   Új kiadásnál elég a meglévő klónban: `git pull` (az új bundle-t ugyanarra a helyre másolva).
2. Másold át a `thedeep-x86/kesz/THEDEEP` mappát **teljes tartalmával** (az `INDITO` almappával együtt) a 486-os gépre, pl. `C:\THEDEEP` alá.
   A 10 MB nem fér egy hajlékonylemezre: a legegyszerűbb a merevlemez vagy CF-kártya átrakása, hálózat, vagy LapLink / null-modem kábel.
   Hajlékonylemezzel (4 db 1,44 MB-os lemez): Linuxon `cd thedeep-x86/kesz && zip -9 -r THEDEEP.ZIP THEDEEP && split -b 1400k -d -a 3 THEDEEP.ZIP THEDEEP.`;
   a darabokat (`THEDEEP.000`, `THEDEEP.001`, …) lemezenként másold át a 486-osra egy könyvtárba, ott egyesítsd:
   `COPY /B THEDEEP.000+THEDEEP.001+THEDEEP.002+THEDEEP.003 THEDEEP.ZIP`, majd a `C:\` gyökerében csomagold ki (`PKUNZIP -d THEDEEP.ZIP` vagy InfoZIP `UNZIP`): ebből lesz a `C:\THEDEEP` mappa.
3. A `C:\THEDEEP` mappa legyen írható (ide kerül a mentés, a karrier és a beállítás).
4. A hangkártyához legyen beállítva a `BLASTER` változó (lásd fent), majd: `CD \THEDEEP` és `THEDEEP`.
5. DOSBoxban: `mount c thedeep-x86/kesz` után `C:`, `CD THEDEEP`, `THEDEEP`. A DOSBox ebbe a mappába írja a mentéseket is: ha a klónt tisztán akarod tartani
   (a `git pull` miatt), előbb másold a mappát máshová, és azt csatold fel.

A kész játék mindig a bundle-lel együtt kiadott változat: a nyitóképen látható build-azonosító (pl. `BUILD 119 F729382`) a forráskód commitját nevezi meg,
amelyből készült.

## A csomag tartalma

| Fájl | Mi ez |
|---|---|
| `THEDEEP.ZIP` | A játék egyben, DOS-ra másolható |
| `THEDEEP/` | Ugyanez kicsomagolva: `THEDEEP.BAT`, `THEDEEP.EXE`, `HDPMI32.EXE` (+ `HDPMI.TXT`), `THEDEEP.SND`, `THEDEEP.SEA`, `THEDEEP.MAP`, `THEDEEP.PIC`, `THEDEEP.CIN` (a történelmi átvezetők), `OLVASS.TXT`, `INDITO\` (minta CONFIG.SYS + AUTOEXEC.BAT MS-DOS 6-hoz és DR-DOS 5-höz) (a kézikönyv PDF-jei a ZIP mellett vannak, DOS alatt úgysem olvashatók) |
| `THEDEEP_PC_kezikonyv.pdf` | Magyar kézikönyv (24 fejezet, PC-s képernyőképekkel) |
| `THEDEEP_PC_manual.pdf` | English manual |
| `thedeep-x86.bundle` | A teljes forrás git bundle-ként: `git clone thedeep-x86.bundle thedeep-x86`. Benne van a kész, lefordított játék is: `kesz/THEDEEP/` (fordítás nélkül DOS-ra másolható, `THEDEEP.BAT`) |
| `kepek/` | Képernyőképek a fejlesztés közben; `atvezetok_mind_pc.mp4`: a nyolc történelmi átvezető egyben |

## Leggyakoribb billentyűk

`Q`/`A` gyorsabb/lassabb, `←` `→` kormány (finom, fokozatos), `↑` `↓` emelkedés/merülés, `W`/`S` elárasztás/kifúvás, `P` periszkóp,
`SPACE` torpedó, `G` löveg, `J` géppuska, `B` binokulár, `V` külső nézet, `TAB` térkép, `N` nagyítás, `T` időgyorsítás, `BACKSPACE` lassítás,
`H` feladat és tipp, `K` billentyűk, `D` sérülések, `L` mélységmérő, `F1`/`F2` mentés/betöltés, `F3` zene, `F12` képernyőkép, `ESC` szünet.
A billentyűk a főmenü BEÁLLÍTÁSOK menüjében (1. oldal) átdefiniálhatók. Mentés és betöltés a főmenüből is: JÁTÉKÁLLÁS / KARRIER (a menüben mentett állás a karriert menti). Sikeres karrierküldetés után a játék magától is ment. Részletesen: kézikönyv, 8. fejezet.

## Fordítás a forrásból

Linuxon (Manjaro, Arch, Debian, Ubuntu), a forrás gyökeréből. A git bundle-ből így lesz forrás: `git clone thedeep-x86.bundle thedeep-x86`. Fordítani nem kötelező: a klónban a `kesz/THEDEEP/` mappa a kész játék (ugyanaz, mint a `THEDEEP.ZIP` tartalma), egyenesen a PC-re másolható.

| Parancs | Mit csinál |
|---|---|
| `./build.sh` | Telepíti a csomagokat (pacman / apt-get, sudo), első futáskor letölti a DJGPP keresztfordítót (GCC 12.2, `~/src/djgpp`), lefordítja a `build/THEDEEP.EXE`-t és a Linuxos tesztváltozatot (`build/thedeep_host`), és összerakja a futtatható játékmappát: `build/THEDEEP/` + `build/THEDEEP.ZIP`. |
| `./docs.sh [mappa]` | A magyar és az angol kézikönyv PDF-ben (alapból `build/docs`). A képernyőképeket a valódi játékkód készíti ablak nélkül. Chromium vagy Google Chrome kell (`sudo pacman -S chromium`). |
| `sh tools/hangok.sh [mappa]` | Az összes zene és hangeffekt MP3-ba (alapból `./hangok` + `hangok.zip`), a játék saját keverőjével, ugyanúgy, ahogy a Sound Blasteren szól. ffmpeg kell. |
| `tools/package.sh <mappa>` | A kiadás: játékmappa, ZIP, kézikönyvek, README és bundle; a kész játékot `kesz/THEDEEP/` alá is commitolja. Csak commitolt állapotból fut, hogy a build-azonosító a commitot mutassa. |

Kapcsolók: `THEDEEP_NOPKG=1` (nincs csomagtelepítés), `DJGPP=/út` (meglévő DJGPP), `BROWSER=...` (más böngésző), `THEDEEP_NOSHOTS=1`
(a docs.sh nem készíti újra a képeket). A `build/THEDEEP` mappát DOSBoxban is elindíthatod: `mount c build/THEDEEP`, majd `THEDEEP.BAT`.

---

# THE DEEP – PC 486 DOS version (English)

A real-time submarine simulator: HMS UNDERTOW, a Royal Navy U-class submarine, from Malta, 1940–1944. A complete port of the
Enterprise 128 game to the 486 PC with new, detailed 640×480 256-colour VGA graphics and Sound Blaster sound.

**Needs:** 486DX (DX2-66 recommended), 8 MB RAM, VESA SVGA 640×480×256, MS-DOS 6 / DR-DOS 5, optional Sound Blaster 16 / AWE (`BLASTER` variable) and game port joystick.
**Start:** unzip `THEDEEP.ZIP` into a directory and run `THEDEEP.BAT`. Sample boot files for an AWE64 486: `INDITO\MSDOS6\`, `INDITO\DRDOS5\` (CONFIG.SYS + AUTOEXEC.BAT). Manual: `THEDEEP_PC_manual.pdf`. The git bundle also holds the prebuilt game in `kesz/THEDEEP/` (no build needed): `git clone thedeep-x86.bundle thedeep-x86`
(later `git pull`), copy the whole `thedeep-x86/kesz/THEDEEP` folder (about 10 MB, with `INDITO`) to e.g. `C:\THEDEEP` on the 486 (hard disk/CF swap, network
or LapLink; for floppies: `zip -9 -r THEDEEP.ZIP THEDEEP && split -b 1400k -d -a 3 THEDEEP.ZIP THEDEEP.`, then under DOS
`COPY /B THEDEEP.000+THEDEEP.001+THEDEEP.002+THEDEEP.003 THEDEEP.ZIP` and `PKUNZIP -d THEDEEP.ZIP`), keep it writable, set `BLASTER`, run `THEDEEP.BAT`. In DOSBox: `mount c thedeep-x86/kesz`, `C:`, `CD THEDEEP`, `THEDEEP` (saves go into that folder;
copy it elsewhere first to keep the clone clean for `git pull`).

HDPMI32 is part of the HX DOS Extender by Japheth (Andreas Grech), freeware.

**Building (Linux):** `./build.sh` (packages, DJGPP download on first run, game folder `build/THEDEEP/` + ZIP), `./docs.sh [dir]`
(HU/EN manual PDFs, needs Chromium or Chrome), `sh tools/hangok.sh [dir]` (all music and effects as MP3 through the game's own mixer, needs ffmpeg).
