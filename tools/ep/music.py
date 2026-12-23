# exec'd from gen.py: tunes (original compositions + Chopin's funeral march motif, public domain)
NAMES = {'C': 0, 'C#': 1, 'DB': 1, 'D': 2, 'D#': 3, 'EB': 3, 'E': 4, 'F': 5, 'F#': 6, 'GB': 6, 'G': 7,
         'G#': 8, 'AB': 8, 'A': 9, 'A#': 10, 'BB': 10, 'B': 11}
def note_idx(t):
    t = t.upper()
    o = int(t[-1]); n = NAMES[t[:-1]]
    return (o - 2) * 12 + n + 1           # 1 = C2
LEN = {'w': 16, 'h.': 12, 'h': 8, 'q.': 6, 'q': 4, 'e.': 3, 'e': 2, 's': 1}
def seq(txt, unit):
    out = []
    for tok in txt.split():
        n, l = tok.split('/')
        d = LEN[l] * unit
        out += [0 if n == 'r' else note_idx(n), d]
    return out
notes = []
for i in range(60):
    f = 65.406 * 2 ** (i / 12.0)
    notes.append(int(round(125000.0 / f)) - 1)
TUNES = {
 'title': (6, 40, 28, True,
   'D4/q. F#4/e A4/q A4/q B4/e A4/e G4/e F#4/e E4/h E4/q. G4/e B4/q B4/q C#5/e B4/e A4/e G4/e F#4/h '
   'A4/q D5/q C#5/e B4/e A4/q G4/q B4/q A4/e G4/e F#4/q E4/e F#4/e G4/e A4/e B4/q C#5/q D5/h. r/q',
   'D3/q A2/q D3/q A2/q A2/q E3/q A2/q E3/q A2/q E3/q A2/q E3/q D3/q A2/q D3/q A2/q '
   'D3/q A2/q D3/q A2/q G2/q D3/q G2/q D3/q A2/q E3/q A2/q E3/q D3/q A2/q D3/h'),
 'victory': (5, 44, 30, True,
   'G4/e G4/e G4/e C5/h. E5/q D5/e C5/e D5/h G4/q r/q C5/q E5/q G5/q. E5/e C5/q D5/q C5/h '
   'A4/q. B4/e C5/q A4/q G4/q E5/q D5/h C5/q E5/q D5/q B4/q C5/w',
   'C3/h G2/h C3/h G2/h G2/h D3/h C3/h G2/h F2/h C3/h G2/h G2/h C3/h G2/h C3/w'),
 'funeral': (7, 40, 30, True,
   'BB3/q BB3/e. BB3/s BB3/h DB4/e. C4/s C4/e. BB3/s BB3/e. A3/s BB3/h '
   'BB3/q BB3/e. BB3/s BB3/h DB4/e. C4/s C4/e. BB3/s BB3/e. A3/s BB3/h',
   'BB2/q F2/q BB2/q F2/q BB2/q F2/q BB2/q F2/q BB2/q F2/q BB2/q F2/q BB2/q F2/q BB2/q F2/q'),
 'brief': (5, 44, 30, True,
   'C4/e. F4/s F4/q A4/e. F4/s C5/q F5/q. E5/e D5/q C5/q BB4/e. A4/s G4/q A4/q BB4/q C5/h. r/q '
   'C5/e. D5/s C5/q A4/q F4/q G4/e. A4/s BB4/q G4/q E4/q F4/e. G4/s A4/q BB4/q C5/q '
   'D5/e. E5/s F5/q C5/q A4/q BB4/q G4/q E4/q G4/q F4/h F4/q r/q',
   'F2/q C3/q F2/q C3/q F2/q C3/q BB2/q F2/q C3/q G2/q C3/q G2/q C3/q G2/q C3/q E2/q '
   'F2/q C3/q F2/q C3/q C3/q G2/q C3/q G2/q F2/q C3/q F2/q C3/q BB2/q F2/q BB2/q F2/q '
   'C3/q G2/q C3/q G2/q F2/q C3/q F2/h'),
 'finale': (5, 46, 32, True,
   'C5/q. G4/e C5/q E5/q G5/h. E5/q F5/q E5/q D5/q C5/q D5/h G4/h '
   'A4/q. B4/e C5/q A4/q G4/q E5/q D5/h C5/q B4/q A4/q B4/q C5/h. r/q '
   'E5/q. F5/e G5/q E5/q C6/h. G5/q A5/q G5/q F5/q E5/q D5/h. G4/q '
   'C5/q E5/q G5/q C6/q B5/q A5/q G5/q F5/q E5/q D5/q G5/q B4/q C5/w r/w',
   'C3/h G2/h C3/h E3/h F2/h C3/h G2/h D3/h F2/h C3/h C3/h G2/h F2/h G2/h C3/h G2/h '
   'C3/h E3/h A2/h E3/h F2/h C3/h G2/h D3/h C3/h E3/h F2/h D3/h G2/h G2/h C3/w r/w'),
 'sad': (8, 36, 26, False,
   'A4/q G4/q F4/q E4/q D4/h C#4/h D4/w', 'D3/h A2/h BB2/h A2/h D2/w'),
}
lines = ['mus_notes:'] + dwrow(notes)
for name, (unit, v1, v2, loop, m, b) in TUNES.items():
    end = [0xFF] if loop else [0xFE]
    lines += ['tune_%s:' % name, '    db %d,%d' % (v1, v2), '    dw .m, .b',
              '.m:'] + dbrow(seq(m, unit) + end, 16) + ['.b:'] + dbrow(seq(b, unit) + end, 16)
w('music.inc', lines)

# in-mission tunes (2026-12-23, Balázs: "Lehetne több zene is küldetések
# közben"): one at a time in tune_buf (convrep.asm), each its own DAT entry
# tuneN, assembled at tune_buf (main.asm includes gen/gtunes.inc at the end).
# Each tune: both channels 128 units long (8 bars of 4/4), so they loop
# together.  Original compositions.
GAME_TUNES = [
 # 0: the old patrol tune (D minor)
 (8, 13, 10,
   'D4/h. F4/q E4/h A3/h BB3/h. A3/q A3/w D4/h. F4/q G4/h F4/h E4/h. C#4/q D4/w r/w r/w',
   'D2/w A2/w G2/w A2/w D2/w BB2/w A2/w D2/w r/w r/w'),
 # 1: "Csendes mélység" (A minor, slow)
 (8, 13, 10,
   'A3/h C4/q E4/q D4/h. C4/q B3/h G3/h A3/w E4/h. D4/q C4/h B3/h A3/h. G#3/q A3/w r/w',
   'A2/w F2/w G2/w A2/w C3/w E2/w F2/h E2/h A2/w r/w'),
 # 2: "Őrjárat" (E minor, march)
 (6, 13, 10,
   'E4/q E4/e F#4/e G4/q B4/q A4/q. G4/e F#4/h E4/q G4/q B4/q E5/q D5/h B4/h '
   'C5/q B4/q A4/q G4/q F#4/q. G4/e A4/h G4/q F#4/q E4/q D#4/q E4/h. r/q',
   'E2/q B2/q E2/q B2/q D2/q A2/q D2/q A2/q E2/q B2/q E2/q B2/q G2/q D3/q G2/q B2/q '
   'A2/q E3/q A2/q E3/q D2/q A2/q D2/q A2/q C3/q G2/q B2/q B2/q E2/h r/h'),
 # 3: "Vadászat" (C minor, tense)
 (5, 13, 11,
   'C4/q. EB4/e G4/h F4/q EB4/q D4/h C4/q. D4/e EB4/q F4/q G4/w '
   'AB4/q. G4/e F4/q EB4/q D4/q EB4/q F4/q D4/q C4/w r/w',
   'C2/q G2/q C3/q G2/q C2/q G2/q C3/q G2/q AB2/q EB3/q AB2/q EB3/q G2/q D3/q G2/q D3/q '
   'F2/q C3/q F2/q C3/q G2/q D3/q G2/q B2/q C2/q G2/q C3/q G2/q C2/h r/h'),
 # 4: "Hajnal" (G major, lyrical)
 (7, 13, 10,
   'D4/q G4/q B4/h A4/q G4/q E4/h D4/q E4/q G4/q A4/q B4/w C5/h. B4/q A4/h G4/h '
   'E4/q F#4/q G4/q A4/q G4/w',
   'G2/h D3/h C3/h G2/h G2/h C3/h G2/h D3/h A2/h E3/h D3/h G2/h C3/h D3/h G2/w'),
 # 5: "Málta" (D minor, shanty)
 (5, 13, 10,
   'D4/e E4/e F4/q F4/e E4/e D4/q C4/e D4/e E4/q A3/h D4/e E4/e F4/q G4/e F4/e E4/q '
   'D4/q C#4/q D4/h F4/e G4/e A4/q A4/e G4/e F4/q E4/e F4/e G4/q C4/h D4/e E4/e F4/q E4/q C#4/q D4/w',
   'D2/q A2/q D2/q A2/q C2/q G2/q A2/h D2/q A2/q BB2/q F2/q A2/q E2/q D2/h '
   'F2/q C3/q F2/q C3/q C2/q G2/q C2/h BB2/q F2/q A2/q E2/q D2/h D2/h'),
]
gl = ['NGT equ %d' % len(GAME_TUNES)]
for i, (unit, v1, v2, m, b) in enumerate(GAME_TUNES):
    sm, sb = seq(m, unit), seq(b, unit)
    if i:
        assert sum(sm[1::2]) == sum(sb[1::2]), (i, sum(sm[1::2]) // unit, sum(sb[1::2]) // unit)
    gl += ['        ORG tune_buf', 'gt%d:' % i, '    db %d,%d' % (v1, v2), '    dw .m, .b', '.m:'] + dbrow(sm + [0xFF], 16) + \
          ['.b:'] + dbrow(sb + [0xFF], 16) + ['gt%d_end:' % i,
          '        SAVEBIN "../build/dat/tune%d.bin",gt%d,gt%d_end-gt%d' % (i, i, i, i),
          '        ASSERT gt%d_end-gt%d <= TUNE_SZ' % (i, i)]
w('gtunes.inc', gl)
