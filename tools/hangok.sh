#!/bin/sh
# THE DEEP x86: az összes zene és hangeffekt MP3-ba, a valódi játékkódból.
# A host tesztfuttató (build/thedeep_host) ugyanazzal a keverővel és zenei
# szekvenszerrel szól, mint a Sound Blasteres DOS-os játék; ablak nélkül fut,
# a hangot WAV-ba írja (THEDEEP_WAV), az ffmpeg ebből MP3-at készít.
#
# Használat a forrás gyökeréből:   sh tools/hangok.sh [kimeneti mappa]
#   alapból ./hangok és ./hangok.zip      (~1 perc)
# Kell: gcc, make, python3 + numpy (a ./build.sh telepíti), ffmpeg, zip.
#   Manjaro: sudo pacman -S ffmpeg zip
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT=$(realpath -m "${1:-$ROOT/hangok}")
WORK="$ROOT/build/hangok"
command -v ffmpeg >/dev/null || { echo "ffmpeg kell (Manjaro: sudo pacman -S ffmpeg)"; exit 1; }

echo "== 1/3 Host tesztfuttató =="
cd "$ROOT"
make DJGPP="${DJGPP:-/opt/djgpp}" build/thedeep_host data/THEDEEP.SND

echo "== 2/3 Felvétel (WAV) =="
rm -rf "$WORK"; mkdir -p "$WORK" "$OUT"
n=0
while read -r line; do
  [ -n "$line" ] || continue
  name=${line##* }; what=${line% *}
  (cd build && SDL_AUDIODRIVER=dummy SDL_VIDEODRIVER=dummy THEDEEP_SNDONE="$what" THEDEEP_WAV="$WORK/$name.wav" ./thedeep_host >/dev/null 2>&1)
  [ -s "$WORK/$name.wav" ] || { echo "Nem készült el: $name"; exit 1; }
  n=$((n + 1))
done <<'LIST'
t 0 zene_01_cimkep
t 4 zene_02_eligazitas
t 1 zene_03_orjarat
t 2 zene_04_gyozelem
t 6 zene_05_kudarc
t 3 zene_06_gyaszindulo
t 5 zene_07_karrier_finale
g 1 zene_08_csendes_melyseg
g 2 zene_09_orjarat_indulo
g 3 zene_10_vadaszat
g 4 zene_11_hajnal
g 5 zene_12_malta
f 0 3 fx_01_asdic_ping
f 1 4 fx_02_torpedo_kilovese
f 2 5 fx_03_robbanas_talalat
f 8 5 fx_04_tavoli_robbanas
f 5 6 fx_05_melysegi_bomba
f 3 4 fx_06_merulesi_kurt
f 9 4 fx_07_riado_csengo
f 4 1 fx_08_menu_csippanas
f 6 4 fx_09_hajotest_nyikorgas
f 7 3 fx_10_becsapodas_vizbe
f 10 3 fx_11_fedelzeti_loveg
f 11 3 fx_12_geppuska
f 12 6 fx_13_repulogep
f 13 5 fx_14_bomba
f 14 5 fx_15_vihar_hullam
f 15 5 fx_16_vihar_szelsuvitas
f 16 4 fx_17_aknakabel_surlodas
f 17 3 fx_18_aknakabel_csikorgas
f 18 3 fx_19_szonar_csippanas
e 1 8 fx_20_dizelmotor
e 0 8 fx_21_villanymotor
LIST

echo "== 3/3 MP3: $OUT =="
for w in "$WORK"/*.wav; do
  b=$(basename "$w" .wav)
  ffmpeg -nostdin -y -loglevel error -i "$w" -codec:a libmp3lame -qscale:a 2 "$OUT/$b.mp3"
done
rm -f "$OUT.zip"; (cd "$OUT" && zip -q -9 "$OUT.zip" *.mp3)
echo "$n hang: $OUT  +  $OUT.zip"
