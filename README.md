# THE DEEP – PC 486 DOS változat

Valós idejű tengeralattjáró-szimulátor: a Királyi Haditengerészet HMS UNDERTOW nevű U-osztályú tengeralattjárója Máltáról, 1940–1944.
Az Enterprise 128-as THE DEEP teljes átirata 486-os PC-re: ugyanaz a 35 küldetés, a karrier, a kiképzés és a szabad őrjárat,
új, részletes **640×480-as, 256 színű VGA grafikával** és **Sound Blaster** hanggal.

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

Ha gond van: `SET THEDEEP_NOLFB=1` (hibás kép), `SET THEDEEP_NOSOUND=1` (hang nélkül), `SET THEDEEP_NOJOY=1` (joystick nélkül).
Kilépéskor a játék kiírja, milyen videó- és hangmódot használt.

## A csomag tartalma

| Fájl | Mi ez |
|---|---|
| `THEDEEP.ZIP` | A játék egyben, DOS-ra másolható |
| `THEDEEP/` | Ugyanez kicsomagolva: `THEDEEP.BAT`, `THEDEEP.EXE`, `HDPMI32.EXE` (+ `HDPMI.TXT`), `THEDEEP.SND`, `THEDEEP.SEA`, `OLVASS.TXT` (a kézikönyv PDF-jei a ZIP mellett vannak, DOS alatt úgysem olvashatók) |
| `THEDEEP_PC_kezikonyv.pdf` | Magyar kézikönyv (21 fejezet, PC-s képernyőképekkel) |
| `THEDEEP_PC_manual.pdf` | English manual |
| `thedeep-x86.bundle` | A teljes forrás git bundle-ként: `git clone thedeep-x86.bundle thedeep-x86` |
| `kepek/` | Képernyőképek a fejlesztés közben |

## Leggyakoribb billentyűk

`Q`/`A` gyorsabb/lassabb, `←` `→` kormány (finom, fokozatos), `↑` `↓` emelkedés/merülés, `W`/`S` elárasztás/kifúvás, `P` periszkóp,
`SPACE` torpedó, `G` löveg, `J` géppuska, `B` binokulár, `V` külső nézet, `TAB` térkép, `N` nagyítás, `T` időgyorsítás,
`H` feladat és tipp, `K` billentyűk, `D` sérülések, `L` mélységmérő, `F1`/`F2` mentés/betöltés, `F3` zene, `F12` képernyőkép, `ESC` szünet.
A billentyűk a főmenüben átdefiniálhatók. Részletesen: kézikönyv, 8. fejezet.

## Fordítás a forrásból

Linuxon: DJGPP keresztfordító (`/opt/djgpp`, GCC 12), Python 3 + numpy + Pillow. `make` elkészíti a `build/THEDEEP.EXE`-t és a
Linuxos tesztváltozatot (`build/thedeep_host`, SDL nélkül, szkriptből vezérelhető). A kézikönyv: `python3 docs/shots.py` (képek), majd
`python3 docs/mkmanual.py` (HTML + PDF, Google Chrome kell). A csomag: `tools/package.sh <célkönyvtár>`.

---

# THE DEEP – PC 486 DOS version (English)

A real-time submarine simulator: HMS UNDERTOW, a Royal Navy U-class submarine, from Malta, 1940–1944. A complete port of the
Enterprise 128 game to the 486 PC with new, detailed 640×480 256-colour VGA graphics and Sound Blaster sound.

**Needs:** 486DX (DX2-66 recommended), 8 MB RAM, VESA SVGA 640×480×256, MS-DOS 6 / DR-DOS 5, optional Sound Blaster 16 / AWE (`BLASTER` variable) and game port joystick.
**Start:** unzip `THEDEEP.ZIP` into a directory and run `THEDEEP.BAT`. Manual: `THEDEEP_PC_manual.pdf`.

HDPMI32 is part of the HX DOS Extender by Japheth (Andreas Grech), freeware.
