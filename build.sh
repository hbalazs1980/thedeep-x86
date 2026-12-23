#!/bin/sh
# THE DEEP x86: a játék fordítása (DOS-os THEDEEP.EXE + a host tesztfuttató),
# és a futtatható játékmappa összerakása: build/THEDEEP/ (DOSBoxban vagy a
# 486-oson ezt kell elindítani: THEDEEP.BAT), és a telepítő: build/INSTALL.EXE (ha van Open Watcom).
#
# Használat a forrás gyökeréből:   ./build.sh
# Első futáskor letölti a DJGPP keresztfordítót (gcc 12.2, ~100 MB) ide:
#   ~/src/djgpp   (más hely: DJGPP=/út/a/djgpp ./build.sh; /opt/djgpp-t magától használja)
# Csomagok: Manjarón/Archon a pacman telepíti (sudo), Debianon/Ubuntun apt-get.
# THEDEEP_NOPKG=1: a csomagtelepítés kihagyása.
set -eu
cd "$(dirname "$0")"
URL=https://github.com/andrewwutw/build-djgpp/releases/download/v3.4/djgpp-linux64-gcc1220.tar.bz2

echo "== 1/5 Csomagok =="
if [ "${THEDEEP_NOPKG:-0}" != 1 ]; then
  if command -v pacman >/dev/null; then
    sudo pacman -S --needed base-devel git curl zip python python-numpy python-pillow
  elif command -v apt-get >/dev/null; then
    sudo apt-get install -y build-essential git curl zip bzip2 python3 python3-numpy python3-pil
  else
    echo "Ismeretlen disztribúció: telepítsd kézzel: gcc make git curl zip python3 numpy pillow; majd THEDEEP_NOPKG=1."
  fi
fi

echo "== 2/5 DJGPP keresztfordító =="
if [ -z "${DJGPP:-}" ]; then
  if [ -x /opt/djgpp/bin/i586-pc-msdosdjgpp-gcc ]; then DJGPP=/opt/djgpp; else DJGPP=$HOME/src/djgpp; fi
fi
if [ ! -x "$DJGPP/bin/i586-pc-msdosdjgpp-gcc" ]; then
  mkdir -p "$(dirname "$DJGPP")"
  tmp=$(mktemp -d)
  curl -fL -o "$tmp/djgpp.tar.bz2" "$URL"
  tar -xjf "$tmp/djgpp.tar.bz2" -C "$tmp"
  rm -rf "$DJGPP"; mv "$tmp/djgpp" "$DJGPP"; rm -rf "$tmp"
fi
echo "$DJGPP"

echo "== 3/5 Fordítás =="
# a generált adatok (src/gen, data/THEDEEP.SEA, data/THEDEEP.SND) a tools/*.py-ból készülnek, ha kell
mkdir -p data
touch src/menu.c        # a build-azonosító (BUILD n HASH) mindig a mostani commitot mutassa
make DJGPP="$DJGPP" -j"$(nproc 2>/dev/null || echo 2)"

echo "== 4/5 Játékmappa: build/THEDEEP =="
rm -rf build/THEDEEP; mkdir -p build/THEDEEP
cp build/THEDEEP.EXE data/THEDEEP.SND data/THEDEEP.SEA data/THEDEEP.MAP data/THEDEEP.PIC data/THEDEEP.CIN dist/THEDEEP.BAT dist/HDPMI32.EXE dist/HDPMI.TXT dist/OLVASS.TXT build/THEDEEP/
cp -r dist/INDITO build/THEDEEP/
(cd build/THEDEEP && rm -f ../THEDEEP.ZIP && zip -q -9 -r ../THEDEEP.ZIP *)
ls -l build/THEDEEP build/THEDEEP.ZIP
echo "== 5/5 Telepítő: build/INSTALL.EXE =="
# 16 bites DOS-program (Open Watcom). Nem kötelező: a kész telepítő benne van a bundle-ben (kesz/INSTALL.EXE).
# THEDEEP_OW=1: első alkalommal letölti az Open Watcomot (~160 MB) ide: ~/src/watcom (más hely: WATCOM=/út).
OWURL=https://github.com/open-watcom/open-watcom-v2/releases/download/Current-build/ow-snapshot.tar.xz
if [ -z "${WATCOM:-}" ]; then
  if [ -x /opt/watcom/binl64/wcl ]; then WATCOM=/opt/watcom; else WATCOM=$HOME/src/watcom; fi
fi
if [ ! -x "$WATCOM/binl64/wcl" ] && [ "${THEDEEP_OW:-0}" = 1 ]; then
  mkdir -p "$WATCOM"; tmp=$(mktemp -d)
  curl -fL -o "$tmp/ow.tar.xz" "$OWURL"
  tar -xJf "$tmp/ow.tar.xz" -C "$WATCOM"; rm -rf "$tmp"
fi
if [ -x "$WATCOM/binl64/wcl" ]; then
  make WATCOM="$WATCOM" build/INSTSTUB.EXE
  python3 tools/mkinst.py build/INSTSTUB.EXE build/INSTALL.EXE "BUILD $(git rev-list --count HEAD) $(git rev-parse --short=7 HEAD | tr a-f A-F)" build/THEDEEP
else
  echo "Nincs Open Watcom: a telepítőt kihagytam (THEDEEP_OW=1 ./build.sh letölti). A kész telepítő: kesz/INSTALL.EXE."
fi
case "$(git diff --quiet HEAD 2>/dev/null || echo dirty)" in
  dirty) echo "MEGJEGYZÉS: vannak nem commitolt változások, a build-azonosító végén '+' áll.";;
esac
