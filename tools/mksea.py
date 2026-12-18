#!/usr/bin/env python3
"""THE DEEP x86 - sea surface texture -> data/THEDEEP.SEA

A tileable 512x512 ocean height field (FFT of a wind-wave spectrum, the
wind blowing towards the viewer, crests sharpened like a trochoid), turned
into a shade texture the renderer maps through a per-row colour table:

  0..191   light of the facet: 0 = facing the viewer (dark water body),
           191 = tilted away (reflects the bright horizon sky)
  192..255 a crest: 192 + its foam rank (0..63); the renderer shows foam
           above a rank that depends on the sea state, else a bright shade

Mip levels 512, 256, 128, 64 (light only, averaged) follow, for the far
rows (no shimmer at the horizon).  File: "TDSEA1" + 4 levels, row-major.
"""
import numpy as np, sys, os

N = 512
rng = np.random.default_rng(1940)

def spectrum_field(n, wind, peak, spread, seed_scale=1.0):
    kx = np.fft.fftfreq(n) * n          # cycles per tile
    ky = np.fft.fftfreq(n) * n
    KX, KY = np.meshgrid(kx, ky)
    k = np.hypot(KX, KY)
    k[0, 0] = 1
    ang = np.arctan2(KY, KX)
    # JONSWAP-like peaked spectrum around 'peak' cycles per tile
    s = np.exp(-1.25 * (peak / k) ** 4) / k ** 5.0
    d = np.maximum(np.cos(ang - wind), 0) ** spread + 0.04
    s *= d
    s[0, 0] = 0
    s[k > n * 0.2] = 0
    ph = rng.uniform(0, 2 * np.pi, (n, n))
    amp = np.sqrt(s) * rng.rayleigh(1.0, (n, n))
    f = amp * np.exp(1j * ph)
    h = np.real(np.fft.ifft2(f))
    return h / h.std()

# swell (long, regular, from ahead) + wind sea (shorter, more spread) + ripples
wind = np.pi / 2                                   # +y = towards the viewer
h = (spectrum_field(N, wind, 6.0, 12) * 1.0 +
     spectrum_field(N, wind + 0.35, 14.0, 6) * 0.45 +
     spectrum_field(N, wind - 0.6, 34.0, 3) * 0.10)
h /= h.std()
# trochoid-like crests: sharp tops, broad troughs
h = h + 0.22 * (h * h - 1)
h /= h.std()

# slopes (y grows towards the viewer in the texture: v decreases with distance
# in the renderer, so a slope rising towards +y faces away from the viewer)
gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * 0.5
gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * 0.5
curv = (np.roll(h, -1, 0) + np.roll(h, 1, 0) + np.roll(h, -1, 1) + np.roll(h, 1, 1) - 4 * h)

g = gy / (np.abs(gy).std() * 2.2)
# reflected sky: facets tilted away from us mirror the bright low sky
light = 0.5 + 0.42 * np.tanh(g * 1.6) - 0.06 * np.tanh(gx / (np.abs(gx).std() * 3))
light += 0.10 * np.tanh(h * 0.8)                      # crests catch more light
light -= 0.12 * np.tanh(curv / (np.abs(curv).std() * 2))  # crest tops brighter (curv < 0)
light = np.clip(light, 0, 1)

# crest rank for foam: high, sharp crests, broken up by streaky noise
streak = spectrum_field(N, wind, 30.0, 1) * 0.6 + spectrum_field(N, 0.0, 60.0, 1) * 0.4
crest = h * 0.75 - curv / curv.std() * 0.35 + streak * 0.45
def blur(a, r):
    k = np.fft.fftfreq(N)
    KX, KY = np.meshgrid(k, k)
    return np.real(np.fft.ifft2(np.fft.fft2(a) * np.exp(-(KX ** 2 + KY ** 2) * (2 * np.pi * r) ** 2 / 2)))
crest = blur(crest, 1.6)
q = np.quantile(crest, 0.88)
tex = np.round(light * 191).astype(np.int32)
m = (crest > q) & (light > 0.45)
rank = np.clip((crest - q) / (crest.max() - q), 0, 1)
rank = np.clip(np.round(np.sqrt(rank) * 63), 0, 63).astype(np.int32)
tex[m] = 192 + rank[m]
tex = tex.astype(np.uint8)

out = bytearray(b"TDSEA1")
out += tex.tobytes()
lt = light * 191
for lvl in (256, 128, 64):
    f = N // lvl
    lt2 = lt.reshape(lvl, f, lvl, f).mean(axis=(1, 3))
    out += np.round(lt2).astype(np.uint8).tobytes()

dst = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), "..", "data", "THEDEEP.SEA")
open(dst, "wb").write(out)
if "--preview" in sys.argv:
    from PIL import Image
    im = np.where(tex >= 192 + 40, 255, np.minimum(tex, 191).astype(np.int32) * 200 // 191).astype(np.uint8)
    Image.fromarray(im).save("build/sea_tex.png")
print("sea texture", len(out), "bytes ->", dst)
