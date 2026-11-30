#!/usr/bin/env python3
"""rawcrop: Android raw screencap file -> cropped/zoomed RGBA PNG.
usage: rawcrop.py IN.raw OUT.png x0 y0 x1 y1 [zoom]"""
import os, struct, sys, zlib

b = open(sys.argv[1], "rb").read()
w, h = struct.unpack("<II", b[:8])
hdr = 16 if len(b) - 16 == w * h * 4 else 12
px = b[hdr:]
x0, y0, x1, y1 = (int(v) for v in sys.argv[3:7])
z = int(sys.argv[7]) if len(sys.argv) > 7 else 1
rows = []
for y in range(y0, min(y1, h)):
    seg = px[(y * w + x0) * 4:(y * w + min(x1, w)) * 4]
    if z > 1:
        seg = b"".join(seg[i:i + 4] * z for i in range(0, len(seg), 4))
    rows.extend([seg] * z)


def chunk(t, d):
    return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)


ow = len(rows[0]) // 4
open(sys.argv[2], "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", ow, len(rows), 8, 6, 0, 0, 0))
                              + chunk(b"IDAT", zlib.compress(b"".join(b"\x00" + r for r in rows), 6)) + chunk(b"IEND", b""))
print(f"{os.path.basename(sys.argv[2])}: {ow}x{len(rows)} from {w}x{h}")
