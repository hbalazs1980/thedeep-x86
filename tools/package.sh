#!/bin/sh
# tools/package.sh DEST: the release: game folder + ZIP + manuals + README + bundle.
# Order: commit first, then build (the build id names HEAD, no '+'), then package.
set -e
cd "$(dirname "$0")/.."
DEST=$1
git diff --quiet HEAD || { echo "uncommitted changes: commit first"; exit 1; }
touch src/menu.c; make build/THEDEEP.EXE
mkdir -p "$DEST/THEDEEP"
cp build/THEDEEP.EXE data/THEDEEP.SND data/THEDEEP.SEA data/THEDEEP.MAP data/THEDEEP.PIC data/THEDEEP.CIN dist/THEDEEP.BAT dist/HDPMI32.EXE dist/HDPMI.TXT dist/OLVASS.TXT "$DEST/THEDEEP/"
rm -rf "$DEST/THEDEEP/INDITO"; cp -r dist/INDITO "$DEST/THEDEEP/"
cp docs/out/THEDEEP_PC_kezikonyv.pdf docs/out/THEDEEP_PC_manual.pdf README.md "$DEST/"
rm -f "$DEST/THEDEEP.ZIP"; (cd "$DEST/THEDEEP" && zip -q -9 -r ../THEDEEP.ZIP *)
# the one-file DOS installer (tools/install, Open Watcom), also committed as kesz/INSTALL.EXE so that a clone of
# the bundle can be installed on the PC without building anything; its EXE names the code commit before it
N=$(git rev-list --count HEAD); H=$(git rev-parse --short=7 HEAD)
make build/INSTSTUB.EXE
python3 tools/mkinst.py build/INSTSTUB.EXE "$DEST/INSTALL.EXE" "BUILD $N $(echo $H | tr a-f A-F)" "$DEST/THEDEEP"
rm -rf kesz; mkdir -p kesz; cp "$DEST/INSTALL.EXE" kesz/INSTALL.EXE
git add -A -f kesz
git diff --cached --quiet || git commit -q -m "Prebuilt installer (kesz/INSTALL.EXE): BUILD $N $H

Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>
Claude-Session: https://claude.ai/code/session_018VJBvmf5vNuZ82eBQkMbaZ"
git bundle create "$DEST/thedeep-x86.bundle" --all
echo "packaged $N $H (bundle tip $(git rev-parse --short=7 HEAD))"
