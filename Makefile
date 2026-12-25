# THE DEEP x86 - build: make (DOS exe + host test runner)
DJGPP ?= /opt/djgpp
DCC = $(DJGPP)/bin/i586-pc-msdosdjgpp-gcc
CFLAGS = -O2 -Wall -Wno-unused-function -Isrc -DBUILD_ID='"$(BUILD_ID)"'
# BUILD <commit count> <hash>, '+' when the tree has changes: commit first, then build
BUILD_ID := BUILD $(shell git rev-list --count HEAD 2>/dev/null) $(shell git rev-parse --short=7 HEAD 2>/dev/null | tr a-f A-F)$(shell git diff --quiet HEAD 2>/dev/null || echo +)
GAME = $(filter-out src/plat_dos.c src/plat_host.c src/smoke.c,$(wildcard src/*.c)) $(wildcard src/gen/*.c)
all: build/THEDEEP.EXE build/thedeep_host data/THEDEEP.SEA data/THEDEEP.SND data/THEDEEP.MAP data/THEDEEP.PIC data/THEDEEP.CIN
data/THEDEEP.PIC: src/gen/pics.h
	@test -f $@ -a $@ -nt tools/mkpics.py || python3 tools/mkpics.py
data/THEDEEP.MAP: tools/mkmap.c src/chartgen.h src/gen/font.h
	@mkdir -p build data
	gcc -O2 -Isrc -o build/mkmap tools/mkmap.c src/gen/incdata.c -lm
	build/mkmap data/THEDEEP.MAP
data/THEDEEP.SND: tools/mksounds.py tools/ep/music.py tools/cinetunes.py
	python3 tools/mksounds.py
data/THEDEEP.SEA: tools/mksea.py
	python3 tools/mksea.py data/THEDEEP.SEA
src/gen/font.h: tools/mkdata.py tools/mkdata_more.py $(wildcard tools/ep/*.py)
	python3 tools/mkdata.py
src/gen/sprites.h: tools/mkships.py tools/ep/shipsvg.py
	python3 tools/mkships.py
src/gen/ownsub.h: tools/mkownsub.py
	python3 tools/mkownsub.py
src/gen/tours.h: tools/mktours.py tools/ep/tours.py
	python3 tools/mktours.py
src/gen/news.h: tools/mknews.py tools/mkships.py tools/ep/shipsvg.py
	python3 tools/mknews.py
src/gen/pics.h: tools/mkpics.py tools/mkofficer.py tools/mkart.py tools/mkuniform.py
	python3 tools/mkpics.py
build/thedeep_host: $(GAME) src/plat_host.c $(wildcard src/*.h) src/gen/font.h src/gen/sprites.h src/gen/pics.h src/gen/ownsub.h src/gen/tours.h src/gen/news.h
	@mkdir -p build
	gcc $(CFLAGS) -g -DHOST -o $@ $(GAME) src/plat_host.c -lm
build/THEDEEP.EXE: $(GAME) src/plat_dos.c $(wildcard src/*.h) src/gen/font.h src/gen/sprites.h src/gen/pics.h src/gen/ownsub.h src/gen/tours.h src/gen/news.h
	@mkdir -p build
	$(DCC) $(CFLAGS) -march=i486 -mtune=i486 -fomit-frame-pointer -o $@ $(GAME) src/plat_dos.c -lm
smoke:
	$(DCC) $(CFLAGS) -march=i486 -o build/SMOKE.EXE src/smoke.c src/gfx.c src/plat_dos.c
	gcc $(CFLAGS) -o build/smoke_host src/smoke.c src/gfx.c src/plat_host.c

data/THEDEEP.CIN: tools/mkcine.py
	python3 tools/mkcine.py

# the DOS installer program (16-bit, Open Watcom: WATCOM=/path); tools/mkinst.py appends the game to it
WATCOM ?= $(firstword $(wildcard /opt/watcom $(HOME)/src/watcom))
build/INSTSTUB.EXE: tools/install/install.c tools/install/inflate.c tools/install/inflate.h
	@mkdir -p build
	cd tools/install && WATCOM=$(WATCOM) INCLUDE=$(WATCOM)/h PATH=$(WATCOM)/binl64:$$PATH wcl -q -bt=dos -ml -0 -ox -w0 install.c inflate.c -fe=../../build/INSTSTUB.EXE && rm -f *.o
