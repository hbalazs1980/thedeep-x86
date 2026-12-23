@ECHO OFF
REM THE DEEP - minta AUTOEXEC.BAT DR-DOS 5.0-hoz
PROMPT $P$G
PATH C:\DRDOS;C:\
SET TEMP=C:\DRDOS

REM --- AWE64 (ISA PnP): a Creative CTCM allitja be a kartyat ---
REM Ha a gep BIOS-a PnP-s es mar beallitja a kartyat, a CTCM sor elhagyhato.
SET CTCM=C:\CTCM
C:\CTCM\CTCM.EXE
SET BLASTER=A220 I5 D1 H5 P330 E620 T6
SET SOUND=C:\SB16
C:\SB16\DIAGNOSE /S
C:\SB16\AWEUTIL /S
C:\SB16\MIXERSET /P /Q

REM --- Lemezgyorsitotar: ha a DR-DOS-od telepitoje mar beirta a
REM --- SUPERPCK sort, hagyd meg a sajatodat. A jateknak nem kell.

REM --- A jatek azonnali inditasa (ha kell, torold a REM-eket) ---
REM C:
REM CD \THEDEEP
REM CALL THEDEEP.BAT
