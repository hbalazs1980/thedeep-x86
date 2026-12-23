#!/usr/bin/env python3
"""Sound effects and music instruments for the PC version, synthesized offline
(numpy): 22050 Hz, 16-bit mono.  Output: data/THEDEEP.SND
 header 'TDSND1', u16 count; per entry: u32 length, u32 loop start (0xFFFFFFFF none),
 u16 base pitch * 16 (Hz, instruments), then length int16 samples."""
import os, struct, math
import numpy as np
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SR = 22050
rng = np.random.default_rng(1941)

def t(sec): return np.arange(int(sec * SR)) / SR
def noise(sec): return rng.uniform(-1, 1, int(sec * SR))
def lp(x, fc):
    """one-pole low pass; fc scalar or array (Hz)"""
    fc = np.broadcast_to(np.asarray(fc, dtype=float), x.shape)
    a = 1 - np.exp(-2 * np.pi * fc / SR)
    y = np.empty_like(x); s = 0.0
    for i in range(len(x)):
        s += a[i] * (x[i] - s); y[i] = s
    return y
def lp2(x, fc): return lp(lp(x, fc), fc)
def hp(x, fc): return x - lp(x, fc)
def bp(x, lo, hi): return lp2(hp(x, lo), hi)
def env_exp(n, tau): return np.exp(-np.arange(n) / (tau * SR))
def adsr(n, a=0.01, d=0.1, s=0.7, r=0.1):
    e = np.ones(n) * s
    na, nd, nr = int(a * SR), int(d * SR), int(r * SR)
    e[:na] = np.linspace(0, 1, na) if na else e[:na]
    e[na:na + nd] = np.linspace(1, s, len(e[na:na + nd]))
    if nr: e[-nr:] *= np.linspace(1, 0, len(e[-nr:]))
    return e
def reverb(x, wet=0.3, size=1.0, tail=1.5):
    out = np.concatenate([x, np.zeros(int(tail * SR))])
    y = out.copy()
    for d, g in ((0.0297, 0.75), (0.0371, 0.72), (0.0411, 0.70), (0.0437, 0.68)):
        n = int(d * size * SR); buf = out.copy()
        for k in range(1, int(tail / (d * size)) + 1):
            if k * n >= len(out): break
            buf[k * n:] += out[:-k * n] * g ** k
        y += buf * wet / 4
    return y
def norm(x, peak=0.9):
    m = np.max(np.abs(x)) or 1
    return x / m * peak
def fade(x, sec=0.02):
    n = min(len(x), int(sec * SR)); x = x.copy(); x[-n:] *= np.linspace(1, 0, n); return x
def osc_saw(f, n, ph=0.0):
    p = np.cumsum(np.broadcast_to(np.asarray(f, float), (n,)) / SR) + ph
    return 2 * (p % 1) - 1
def sine(f, n):
    p = np.cumsum(np.broadcast_to(np.asarray(f, float), (n,)) / SR)
    return np.sin(2 * np.pi * p)

S = {}
# ---------------------------------------------------------------- effects (FX_* order)
def ping():          # ASDIC: clean ping, slight downward glide, long underwater tail
    n = int(0.35 * SR); f = 1180 * (1 - 0.02 * np.linspace(0, 1, n))
    x = sine(f, n) * env_exp(n, 0.12) * np.minimum(1, np.arange(n) / 80)
    return norm(reverb(x, 0.55, 1.6, 1.6))
def torp():          # launch: air impulse, hiss, clank, then the propeller whine
    n = int(1.6 * SR); tt = np.arange(n) / SR
    thump = sine(55 + 40 * np.exp(-tt * 8), n) * env_exp(n, 0.12)
    hiss = lp(noise(1.6), 3000) * env_exp(n, 0.35) * 0.6
    clank = np.zeros(n); k = int(0.05 * SR)
    clank[k:k + 2000] = sine(np.full(2000, 620.0), 2000) * env_exp(2000, 0.02) * 0.5
    whine = sine(380 + 60 * np.minimum(1, tt), n) * np.clip((tt - 0.3) * 2, 0, 1) * env_exp(n, 0.9) * 0.15
    return norm(thump + hiss + clank + whine)
def explosion(sec=3.0, bright=6000, sub=38, crack=True):
    n = int(sec * SR); tt = np.arange(n) / SR
    fc = 200 + bright * np.exp(-tt * 3)
    body = lp2(noise(sec), fc) * env_exp(n, sec / 4)
    s = sine(sub * (1 + 0.6 * np.exp(-tt * 6)), n) * env_exp(n, sec / 5) * 1.2
    x = body * 1.5 + s
    if crack:
        c = noise(sec) * (rng.uniform(0, 1, n) > 0.995) * env_exp(n, 0.6) * 0.8
        x += lp(c, 4000)
    x[:int(0.004 * SR)] *= np.linspace(0, 1, int(0.004 * SR))
    return norm(np.tanh(x * 1.5))
def far():
    return norm(lp2(explosion(2.8, 900, 30, False), 600)) * 0.8
def klaxon():        # "aa-oo-gah": two blasts of a buzzing horn
    out = []
    for _ in range(2):
        n = int(0.55 * SR); f = np.linspace(260, 400, n) ** 1.0
        x = osc_saw(f, n) + 0.5 * osc_saw(f * 2.01, n)
        x = bp(x, 200, 2500) * adsr(n, 0.03, 0.05, 0.9, 0.06)
        out += [x, np.zeros(int(0.15 * SR))]
    return norm(reverb(np.concatenate(out), 0.2, 0.6, 0.4))
def bell():          # electric alarm bell: hammer strikes on a gong
    n = int(1.0 * SR); x = np.zeros(n)
    partials = [(1, 1), (2.76, 0.6), (5.4, 0.4), (8.9, 0.25)]
    tone = sum(a * sine(np.full(n, 1450.0 * p), n) for p, a in partials)
    for k in range(0, n, int(SR / 22)):
        m = min(n - k, int(0.15 * SR)); x[k:k + m] += tone[:m] * env_exp(m, 0.05)
    return norm(x * env_exp(n, 2.0))
def beep():
    n = int(0.07 * SR); x = np.sign(sine(np.full(n, 1000.0), n)) * 0.6 + sine(np.full(n, 2000.0), n) * 0.2
    return norm(lp(x, 4000) * adsr(n, 0.003, 0.02, 0.7, 0.02)) * 0.6
def dchg():          # depth charge felt through the hull: deep whump and rumble
    x = explosion(3.5, 700, 32, False)
    x = lp2(x, 900)
    n = len(x); tt = np.arange(n) / SR
    rattle = lp(noise(3.5), 2500) * (rng.uniform(0, 1, n) > 0.97) * env_exp(n, 0.8) * 0.4
    return norm(np.tanh((x + rattle) * 1.4))
def creak():         # hull groaning under pressure
    n = int(2.2 * SR); tt = np.arange(n) / SR
    f = 70 + 40 * np.sin(tt * 1.7) + 25 * np.sin(tt * 5.3) + 10 * rng.standard_normal(n).cumsum() / 300
    x = osc_saw(f, n) * (0.6 + 0.4 * np.sin(tt * 23))
    x = bp(x, 60, 900) * np.sin(np.pi * tt / tt[-1]) ** 0.7
    stick = (rng.uniform(0, 1, n) > 0.9993) * 1.0
    x += lp(stick * noise(2.2) * 4, 1500)
    return norm(reverb(x, 0.3, 1.3, 0.8))
def splash():
    n = int(1.1 * SR); tt = np.arange(n) / SR
    x = bp(noise(1.1), 300, 2500 + 4000 * np.exp(-tt * 5)) * env_exp(n, 0.25)
    x += lp(noise(1.1), 500) * env_exp(n, 0.4) * 0.8
    return norm(x)
def gun():           # 12-pounder: sharp crack and a boom rolling over the water
    n = int(1.6 * SR); tt = np.arange(n) / SR
    crack = hp(noise(1.6), 800) * env_exp(n, 0.012) * 2
    boom = lp2(noise(1.6), 150 + 2500 * np.exp(-tt * 20)) * env_exp(n, 0.25) * 2
    sub = sine(60 * (1 + np.exp(-tt * 15)), n) * env_exp(n, 0.15)
    return norm(reverb(np.tanh(crack + boom + sub), 0.25, 2.2, 1.0))
def mg():            # Lewis gun burst, ~9 rounds per second... (575 rpm)
    n = int(1.0 * SR); x = np.zeros(n); shot = gun()[:int(0.09 * SR)] * env_exp(int(0.09 * SR), 0.02)
    shot = hp(shot, 400)
    for k in range(9):
        p = int(k * SR / 9.6); m = min(len(shot), n - p); x[p:p + m] += shot[:m] * (0.9 + 0.1 * rng.uniform())
    return norm(reverb(x, 0.2, 1.0, 0.4))
def plane():         # engine drone (loop): radial engines beating
    n = SR * 2
    f1, f2 = 92.0, 95.0
    x = osc_saw(np.full(n, f1), n) + osc_saw(np.full(n, f2), n) * 0.8 + 0.3 * osc_saw(np.full(n, f1 * 2.5), n)
    x = lp2(x, 1200) * (0.8 + 0.2 * sine(np.full(n, 3.0), n))
    return norm(x) * 0.8
def bomb():          # falling whistle then the explosion
    n = int(1.4 * SR); f = np.linspace(1800, 700, n)
    w = sine(f, n) * np.linspace(0.2, 1, n) * 0.4
    return norm(np.concatenate([w, explosion(2.8, 5000, 40)]))
def wave():          # breaking wave / wash
    n = int(2.4 * SR); tt = np.arange(n) / SR
    e = np.sin(np.pi * tt / tt[-1]) ** 2
    return norm(lp2(noise(2.4), 400 + 2500 * e) * e)
def wind():          # gale howling in the rigging
    n = int(2.6 * SR); tt = np.arange(n) / SR
    f = 500 + 300 * np.sin(tt * 1.4) + 150 * np.sin(tt * 3.7)
    x = bp(noise(2.6), f * 0.7, f * 1.3) * 2 + lp(noise(2.6), 300) * 0.5
    return norm(x * np.sin(np.pi * tt / tt[-1]) ** 0.5)
def rasp():          # mine cable scraping along the hull
    n = int(1.6 * SR); tt = np.arange(n) / SR
    pulses = (np.sin(2 * np.pi * (18 + 6 * np.sin(tt * 2)) * tt) > 0.6).astype(float)
    x = bp(noise(1.6), 300, 3000) * (0.3 + pulses) * np.sin(np.pi * tt / tt[-1])
    return norm(reverb(x, 0.25, 1.4, 0.6))
def squeal():
    n = int(1.0 * SR); tt = np.arange(n) / SR
    f = 1700 + 120 * np.sin(tt * 37) + 60 * rng.standard_normal(n).cumsum() / 400
    x = sine(f, n) * np.sin(np.pi * tt / tt[-1]) * (0.7 + 0.3 * np.sin(tt * 90))
    return norm(reverb(x, 0.3, 1.4, 0.6)) * 0.7
def sonar():         # enemy hydrophone/sonar ping, distant
    n = int(0.25 * SR); x = sine(np.full(n, 2150.0), n) * env_exp(n, 0.06)
    return norm(lp(reverb(x, 0.6, 2.0, 1.2), 3000)) * 0.6
FX = [ping, torp, lambda: explosion(), klaxon, beep, dchg, creak, splash, far, bell, gun, mg, plane,
      bomb, wave, wind, rasp, squeal, sonar]
# loops for the engines
def diesel():        # 4-stroke diesel at ~380 rpm, 2 s loop
    n = SR * 2; x = np.zeros(n); per = n // 16
    for k in range(16):
        m = per; e = env_exp(m, 0.03)
        x[k * per:k * per + m] += lp(noise(m / SR), 700) * e * (1.0 if k % 2 == 0 else 0.7)
    x += osc_saw(np.full(n, 32.0), n) * 0.25
    return norm(lp(x, 1500))
def electric():      # electric motors: hum and whine, 1 s loop
    n = SR
    x = sine(np.full(n, 100.0), n) * 0.5 + sine(np.full(n, 50.0), n) * 0.4 + sine(np.full(n, 600.0), n) * 0.08 \
        + lp(noise(1.0), 200) * 0.2
    return norm(x) * 0.7
# screw noise heard through the hull (one blade beat each; the game retriggers them at the beat rate)
def screw_fast():    # escort: bright, hissing swish of a fast screw, cavitation crackle
    n = int(0.11 * SR); tt = np.arange(n) / SR
    e = np.minimum(1, tt / 0.006) * env_exp(n, 0.028)
    hiss = bp(noise(0.11), 1400, 5200) * e
    crack = (rng.uniform(0, 1, n) > 0.985) * rng.uniform(-1, 1, n) * e * 1.4
    chop = sine(np.full(n, 140.0), n) * env_exp(n, 0.02) * 0.35
    return norm(lp(hiss + crack, 7000) + chop) * 0.85
def screw_slow():    # merchant: deep, slow thud of a big slow screw
    n = int(0.34 * SR); tt = np.arange(n) / SR
    e = np.minimum(1, tt / 0.015) * env_exp(n, 0.09)
    thud = sine(42 - 10 * tt / tt[-1], n) * e + sine(np.full(n, 84.0), n) * e * 0.3
    rumble = lp2(noise(0.34), 260) * e * 2.0
    swish = bp(noise(0.34), 400, 1400) * env_exp(n, 0.05) * 0.15
    return norm(thud + rumble + swish)

# ---------------------------------------------------------------- instruments (base C4 = 261.63 Hz)
C4 = 261.6256
def additive(f0, sec, amps, vib=5.0, vdepth=0.004, att=0.03, rel_tau=None, detune=0.0):
    n = int(sec * SR); tt = np.arange(n) / SR
    f = f0 * (1 + vdepth * np.sin(2 * np.pi * vib * tt) * np.clip(tt * 3, 0, 1))
    x = np.zeros(n)
    for h, a in enumerate(amps, 1):
        if h * f0 > SR / 2.2: break
        x += a * sine(f * h, n)
        if detune: x += a * 0.7 * sine(f * h * (1 + detune), n)
    e = np.minimum(1, tt / att)
    if rel_tau: e *= np.exp(-tt / rel_tau)
    return x * e
def fft_eq(x, peaks=(), lo=None, hi=None):
    """static filtering in the frequency domain: resonant peaks (f, gain, width Hz), gentle low/high cut"""
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1 / SR); g = np.ones_like(f)
    for fc, gain, w in peaks: g += gain * np.exp(-((f - fc) / w) ** 2)
    if lo: g *= 1 / (1 + (lo / np.maximum(f, 1)) ** 4)
    if hi: g *= 1 / (1 + (f / hi) ** 4)
    return np.fft.irfft(X * g, len(x))
def room(x, wet=0.18):
    """a small hall baked into the sample (the mixer has no reverb: costs nothing on the 486)"""
    return reverb(x, wet, 1.3, 0.9)[:len(x)]
def section(f0, sec, amps, players, spread, vib, vdepth, att, seed, bright=None):
    """an ensemble: several players, each slightly out of tune with its own vibrato and attack"""
    r = np.random.default_rng(seed); n = int(sec * SR); tt = np.arange(n) / SR; x = np.zeros(n)
    for k in range(players):
        det = 1 + spread * (k - (players - 1) / 2) / max(1, players - 1) + r.normal(0, spread / 4)
        v = vib * (1 + r.normal(0, 0.08)); ph = r.uniform(0, 2 * np.pi)
        f = f0 * det * (1 + vdepth * np.sin(2 * np.pi * v * tt + ph) * np.clip((tt - 0.15) * 2, 0, 1))
        p = np.cumsum(f / SR); y = np.zeros(n)
        for h, a in enumerate(amps, 1):
            if h * f0 > SR / 2.3: break
            y += a * np.sin(2 * np.pi * h * p + r.uniform(0, 6.28))
        a0 = att * (1 + r.uniform(-0.3, 0.3)); delay = r.uniform(0, 0.02)
        x += y * np.clip((tt - delay) / a0, 0, 1)
    return x / players
def brass():         # horn/trombone section: lip scoop on the attack, brighter when loud, breath
    n = int(2.8 * SR); tt = np.arange(n) / SR
    amps = [1, .85, .75, .62, .5, .4, .31, .24, .18, .13, .09, .06, .04]
    x = section(C4, 2.8, amps, 3, 0.006, 5.2, 0.004, 0.045, 11)
    scoop = np.interp(tt, [0, 0.05, 2.8], [0.97, 1.0, 1.0])            # pitch rises into the note
    x = np.interp(np.cumsum(scoop) - scoop[0], np.arange(n), x)
    env = np.interp(tt, [0, 0.06, 0.25, 2.8], [0, 1.0, 0.82, 0.75])
    bright = np.array(lp(x, 900 + 3800 * env))                          # brightness follows loudness
    breath = bp(noise(2.8), 800, 3000) * 0.02 * env
    y = fft_eq(bright * env + breath, peaks=((1200, 0.6, 500), (2600, 0.3, 700)), lo=90)
    return norm(room(y))
def strings():       # string section: 8 desks, bow noise, body resonances
    n = int(2.8 * SR); tt = np.arange(n) / SR
    amps = [1 / h ** 0.9 for h in range(1, 16)]
    x = section(C4, 2.8, amps, 8, 0.012, 5.6, 0.005, 0.16, 23)
    bow = bp(noise(2.8), 2000, 6000) * 0.025 * np.clip(tt / 0.2, 0, 1)
    y = fft_eq(x + bow, peaks=((280, 0.8, 80), (450, 0.5, 120), (1000, 0.6, 250), (2600, 0.4, 600)), lo=120, hi=6500)
    return norm(room(y, 0.25))
def flute():         # flute: chiff on the attack, breathy tone, vibrato that comes in late
    n = int(2.8 * SR); tt = np.arange(n) / SR
    x = section(C4, 2.8, [1, .32, .12, .06, .03], 1, 0, 5.0, 0.007, 0.07, 5)
    chiff = bp(noise(2.8), 1500, 5000) * np.exp(-tt / 0.03) * 0.25
    breath = bp(noise(2.8), C4 * 0.8, C4 * 4) * 0.05
    return norm(room(x + chiff + breath, 0.22))
def pizz():          # plucked double bass: Karplus-Strong string, wooden body
    base = C4 / 2; n = int(2.0 * SR); per = int(round(SR / base))
    buf = np.random.default_rng(3).uniform(-1, 1, per); buf = np.convolve(buf, [0.25, 0.5, 0.25], 'same')
    y = np.empty(n); idx = 0
    for i in range(n):
        v = buf[idx]; nxt = buf[(idx + 1) % per]
        buf[idx] = 0.996 * 0.5 * (v + nxt); y[i] = v; idx = (idx + 1) % per
    y = fft_eq(y, peaks=((110, 1.0, 30), (220, 0.5, 60)), hi=1800)
    return norm(room(y * env_exp(n, 0.9), 0.15))
def timpani():       # kettle drum: inharmonic membrane modes, each with its own decay, pitch settles
    n = int(2.6 * SR); tt = np.arange(n) / SR; f0 = C4 / 2
    glide = 1 + 0.012 * np.exp(-tt / 0.08)
    x = np.zeros(n)
    for r, a, tau in ((1.0, 1.0, 0.9), (1.504, 0.55, 0.6), (1.742, 0.25, 0.45), (2.0, 0.35, 0.5), (2.245, 0.15, 0.35), (2.494, 0.12, 0.3)):
        x += a * sine(f0 * r * glide, n) * env_exp(n, tau)
    thump = lp(noise(2.6), 400) * env_exp(n, 0.03) * 0.8 + sine(np.full(n, f0 * 0.5), n) * env_exp(n, 0.06) * 0.4
    return norm(room(x + thump, 0.25))
def snare():         # field drum: stick, shell, snare wires rattling
    n = int(0.5 * SR); tt = np.arange(n) / SR
    wires = bp(noise(0.5), 2500, 8000) * env_exp(n, 0.11)
    shell = sine(np.full(n, 190.0), n) * env_exp(n, 0.04) * 0.7 + sine(np.full(n, 330.0), n) * env_exp(n, 0.03) * 0.3
    stick = hp(noise(0.5), 3000) * env_exp(n, 0.004) * 0.8
    return norm(room(wires + shell + stick, 0.2))
def cymbal():        # crash cymbal: many inharmonic partials and a noise wash
    n = int(2.4 * SR); tt = np.arange(n) / SR; r = np.random.default_rng(9); x = np.zeros(n)
    for k in range(40):
        f = r.uniform(3000, 9500); x += sine(np.full(n, f), n) * env_exp(n, r.uniform(0.4, 1.4)) * r.uniform(0.3, 1)
    x = x / 40 + hp(noise(2.4), 4000) * env_exp(n, 0.5) * 0.6
    return norm(room(x, 0.2)) * 0.7
INSTR = [brass, strings, flute, pizz, timpani, snare, cymbal]
IBASE = [C4, C4, C4, C4 / 2, C4 / 2, 0, 0]

entries = []
for f in FX: entries.append((fade(f()), None, 0))
entries.append((diesel(), 0, 0))       # FX_N + 0
entries.append((electric(), 0, 0))     # FX_N + 1
for f, b in zip(INSTR, IBASE): entries.append((fade(f(), 0.05), None, b))
entries.append((fade(screw_fast(), 0.01), None, 0))   # SMP_SCREWF
entries.append((fade(screw_slow(), 0.02), None, 0))   # SMP_SCREWS
os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
with open(os.path.join(ROOT, 'data', 'THEDEEP.SND'), 'wb') as fo:
    fo.write(b'TDSND1' + struct.pack('<H', len(entries)))
    for x, loop, base in entries:
        pcm = np.clip(np.round(x * 30000), -32767, 32767).astype('<i2')
        fo.write(struct.pack('<IIH', len(pcm), 0xFFFFFFFF if loop is None else loop, int(base * 16)))
        fo.write(pcm.tobytes())
print('sounds:', len(entries), os.path.getsize(os.path.join(ROOT, 'data', 'THEDEEP.SND')) // 1024, 'KB')

# ---------------------------------------------------------------- tunes -> src/gen/tunes.h
full = open(os.path.join(ROOT, 'tools', 'ep', 'music.py'), encoding='utf-8').read()
src = full[:full.index("lines = ['mus_notes:']")]
mg = {}
exec(src, mg)
# the in-mission tunes (EP 271): GAME_TUNES[0] is 'game', 1.. follow the TUNE_* list
gsrc = full[full.index('GAME_TUNES = ['):]
gsrc = gsrc[:gsrc.index('\n]\n') + 3]
exec(gsrc, mg)
for i, (unit, v1, v2, m, b) in enumerate(mg['GAME_TUNES']):
    mg['TUNES']['game' if i == 0 else 'game%d' % i] = (unit, v1, v2, True, m, b)
exec(open(os.path.join(ROOT, 'tools', 'cinetunes.py'), encoding='utf-8').read(), mg)    # the history-scene tunes
for i, (unit, v1, v2, m, b) in enumerate(mg['ZTUNES']):
    mg['TUNES']['cine%d' % i] = (unit, v1, v2, True, m, b)
order = ['title', 'game', 'victory', 'funeral', 'brief', 'finale', 'sad'] + ['game%d' % i for i in range(1, len(mg['GAME_TUNES']))] \
    + ['cine%d' % i for i in range(len(mg['ZTUNES']))]   # TUNE_* order, the other in-mission tunes, the scene tunes
h = ['/* generated by tools/mksounds.py from the EP tunes (tools/ep/music.py) */',
     '/* per tune: unit (frames per 1/16), loop, minor; then melody and bass: note (1 = C2, 0 = rest), length in frames; 255 = end */']
for name in order:
    unit, v1, v2, loop, m, b = mg['TUNES'][name]
    for part, txt in (('m', m), ('b', b)):
        sq = mg['seq'](txt, unit)
        h.append('static const unsigned short tune_%s_%s[] = {%s,255,0};' % (name, part, ','.join(map(str, sq))))
minor = {'game', 'funeral', 'sad', 'game1', 'game2', 'game3', 'game5', 'cine0', 'cine2'}   # game4 'Hajnal' is G major
h.append('static const struct { unsigned char unit, loop, minor; const unsigned short *m, *b; } tune_tab[%d] = {' % len(order))
for name in order:
    unit, v1, v2, loop, m, b = mg['TUNES'][name]
    h.append('  {%d, %d, %d, tune_%s_m, tune_%s_b},' % (unit, int(loop), int(name in minor), name, name))
h.append('};')
h.append('#define N_GTUNE %d' % len(mg['GAME_TUNES']))
h.append('#define N_CTUNE %d' % len(mg['ZTUNES']))
open(os.path.join(ROOT, 'src', 'gen', 'tunes.h'), 'w').write('\n'.join(h) + '\n')
