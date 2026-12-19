@ECHO OFF
REM THE DEEP - minta AUTOEXEC.BAT MS-DOS 6.x-hez (a CONFIG.SYS menujevel)
PROMPT $P$G
PATH C:\DOS;C:\
SET TEMP=C:\DOS

REM --- AWE64 (ISA PnP): a Creative CTCM allitja be a kartyat ---
REM Ha a gep BIOS-a PnP-s es mar beallitja a kartyat, a CTCM sor elhagyhato.
SET CTCM=C:\CTCM
C:\CTCM\CTCM.EXE
SET BLASTER=A220 I5 D1 H5 P330 E620 T6
SET SOUND=C:\SB16
C:\SB16\DIAGNOSE /S
C:\SB16\AWEUTIL /S
C:\SB16\MIXERSET /P /Q

REM --- Magyar billentyuzet (ha kell; a jatek sajat kiosztast is tud) ---
REM KEYB HU,,C:\DOS\KEYBOARD.SYS

GOTO %CONFIG%

:THEDEEP
REM Rogton a jatek indul; KILEPES utan a DOS-ba ter vissza.
REM 8 MB-on kicsi lemezgyorsitotar: a jateknak kb. 6,5 MB szabad XMS kell.
C:\DOS\SMARTDRV.EXE 256 0
C:
CD \THEDEEP
CALL THEDEEP.BAT
GOTO END

:NORMAL
LH C:\DOS\SMARTDRV.EXE 2048
LH C:\DOS\DOSKEY.COM
GOTO END

:END
