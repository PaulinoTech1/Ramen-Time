#!/usr/bin/env python3
"""rawdec: Android raw screencap -> PNG of a box, decimated by STEP (nearest).
usage: rawdec.py IN.raw OUT.png x0 y0 x1 y1 STEP"""
import struct, sys, zlib
b = open(sys.argv[1], "rb").read()
w, h = struct.unpack("<II", b[:8]); hdr = 16 if len(b) - 16 == w * h * 4 else 12; px = b[hdr:]
x0, y0, x1, y1, s = (int(v) for v in sys.argv[3:8]); x1 = min(x1, w); y1 = min(y1, h)
rows = []
for y in range(y0, y1, s):
    seg = px[(y * w + x0) * 4:(y * w + x1) * 4]
    rows.append(b"".join(seg[i:i + 4] for i in range(0, len(seg), 4 * s)) if s > 1 else seg)
ow = len(rows[0]) // 4
def chunk(t, d): return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
open(sys.argv[2], "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", ow, len(rows), 8, 6, 0, 0, 0)) + chunk(b"IDAT", zlib.compress(b"".join(b"\x00" + r for r in rows), 6)) + chunk(b"IEND", b""))
