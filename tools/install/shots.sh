#!/bin/sh
# tools/install/shots.sh INSTALL.EXE OUTDIR: the installer's screens for the manual (DOSBox, no window),
# OUTDIR/telepito_<hu|en>_<1..6>.png.  Needs dosbox.
set -eu
EXE=$(readlink -f "$1"); OUT=$(readlink -f "$2")
HERE=$(dirname "$(readlink -f "$0")")
T=$(mktemp -d)
mkdir -p "$T/c" "$T/d" "$OUT"
cp "$EXE" "$T/d/INSTALL.EXE"
for L in hu en; do
  rm -rf "$T/c/THEDEEP"
  { [ $L = en ] && printf 'DOWN\r\n'
    for n in 1 2 3 4 5; do printf 'SHOT:D:\\S%s.BIN\r\nENTER\r\n' $n; done
    printf 'SHOT:D:\\S6.BIN\r\nDOWN\r\nENTER\r\n'; } > "$T/d/K.TXT"
  cat > "$T/i.conf" <<CONF
[dosbox]
memsize=8
machine=svga_s3
[cpu]
cycles=max
[sblaster]
sbtype=sb16
[autoexec]
mount c $T/c
mount d $T/d
d:
INSTALL.EXE /K:D:\\K.TXT
exit
CONF
  SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy timeout 600 dosbox -conf "$T/i.conf" >/dev/null 2>&1
  for n in 1 2 3 4 5 6; do python3 "$HERE/render.py" "$OUT/telepito_${L}_$n.png" "$T/d/S$n.BIN"; done
done
rm -rf "$T"
ls "$OUT"/telepito_*
