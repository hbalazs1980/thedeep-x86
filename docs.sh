#!/bin/sh
# THE DEEP x86: a magyar és az angol kézikönyv PDF-ben.
# A képernyőképeket a valódi játékkód készíti (build/thedeep_host, ablak nélkül,
# docs/shots.py), majd a docs/mkmanual.py az EP128-as kézikönyvből (docs/ep)
# és a PC-s fejezetekből (docs/pctext.py) összerakja a HTML-t, a böngésző PDF-be nyomtatja.
#
# Használat a forrás gyökeréből:   ./docs.sh [kimeneti mappa]     (alapból build/docs)
# Kell: python3 + numpy + pillow (a ./build.sh telepíti), Chromium vagy Google Chrome.
#   Manjaro: sudo pacman -S chromium      (más böngésző: BROWSER=... ./docs.sh)
# THEDEEP_NOSHOTS=1: a képernyőképek újrakészítése kimarad (ha a docs/shots már kész).
set -eu
cd "$(dirname "$0")"
OUT=$(realpath -m "${1:-build/docs}")
mkdir -p "$OUT"
BROWSER=${BROWSER:-}
if [ -z "$BROWSER" ]; then
  for b in chromium chromium-browser google-chrome google-chrome-stable; do
    command -v $b >/dev/null 2>&1 && BROWSER=$b && break
  done
fi
[ -n "$BROWSER" ] || { echo "Chromium vagy Google Chrome kell (vagy BROWSER=...)"; exit 1; }
export BROWSER

echo "== 1/3 Host tesztfuttató =="
touch src/menu.c
make DJGPP="${DJGPP:-/opt/djgpp}" build/thedeep_host data/THEDEEP.SEA data/THEDEEP.SND data/THEDEEP.MAP data/THEDEEP.PIC

echo "== 2/3 Képernyőképek (docs/shots, pár perc) =="
[ "${THEDEEP_NOSHOTS:-0}" = 1 ] || python3 docs/shots.py

echo "== 3/3 Kézikönyvek =="
python3 docs/mkmanual.py
cp docs/out/THEDEEP_PC_kezikonyv.pdf docs/out/THEDEEP_PC_manual.pdf "$OUT/"
ls -l "$OUT"/*.pdf
