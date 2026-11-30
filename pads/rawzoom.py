#!/usr/bin/env python3
"""rawzoom: crop a box from one or more raw screencaps and nearest-neighbour zoom them, stacked vertically.
usage: rawzoom.py OUT.png ZOOM x0 y0 x1 y1 f.raw [f.raw ...]   (same box for every frame)"""
import struct, sys, zlib
out, z = sys.argv[1], int(sys.argv[2]); x0, y0, x1, y1 = (int(v) for v in sys.argv[3:7]); files = sys.argv[7:]
img = []
for f in files:
    b = open(f, "rb").read(); w, h = struct.unpack("<II", b[:8]); hdr = 16 if len(b) - 16 == w * h * 4 else 12
    for y in range(y0, y1):
        r = b[hdr + (y * w + x0) * 4: hdr + (y * w + x1) * 4]; line = bytearray()
        for x in range(0, len(r), 4): line += bytes(r[x:x + 3]) * z
        img += [bytes(line)] * z
    img += [b"\xff" * ((x1 - x0) * z * 3)] * 6
W = (x1 - x0) * z; H = len(img)
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
open(out, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(b"".join(b"\x00" + r for r in img), 6)) + chunk(b"IEND", b""))
print(out, W, H)
