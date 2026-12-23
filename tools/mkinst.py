#!/usr/bin/env python3
"""tools/mkinst.py STUB.EXE OUT.EXE BUILD_ID DIR: THE DEEP's one-file DOS installer.
Appends every file under DIR (deflate, level 9) to the 16-bit installer program
(tools/install), then the directory and a trailer:
  entry  = name[32] (DOS path with backslashes, NUL padded), u32 offset, packed size, size, CRC-32
  trailer = "TDINST01", u32 directory offset, u32 count, build id[32]"""
import os, struct, sys, zlib

stub, out, bid, root = sys.argv[1:5]
data = bytearray(open(stub, 'rb').read())
files = []
for d, dirs, fs in os.walk(root):
    dirs.sort()
    for f in sorted(fs):
        p = os.path.join(d, f)
        files.append((os.path.relpath(p, root).replace('/', '\\'), p))
# the game EXE last: the files before it stay byte-identical from release to release (smaller git history)
files.sort(key=lambda x: (x[0].upper() == 'THEDEEP.EXE', x[0].count('\\'), x[0]))
ents = []
for name, p in files:
    assert len(name) < 32, name
    raw = open(p, 'rb').read()
    c = zlib.compressobj(9, zlib.DEFLATED, -15, 9)
    z = c.compress(raw) + c.flush()
    ents.append(struct.pack('<32sIIII', name.encode('ascii'), len(data), len(z), len(raw), zlib.crc32(raw) & 0xFFFFFFFF))
    data += z
doff = len(data)
for e in ents:
    data += e
data += b'TDINST01' + struct.pack('<II', doff, len(ents)) + bid.encode('ascii')[:31].ljust(32, b'\0')
open(out, 'wb').write(data)
print('%s: %d files, %d bytes' % (out, len(ents), len(data)))
