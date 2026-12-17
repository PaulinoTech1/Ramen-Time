#!/usr/bin/env python3
"""pngcrop: crop (and nearest-neighbour upscale) an 8-bit RGBA PNG written by rtcrop.py.
usage: pngcrop.py IN.png OUT.png x0 y0 x1 y1 [zoom]   (coordinates in source pixels)"""
import struct, sys, zlib


def read(path):
    b = open(path, "rb").read()
    pos, idat, w = 8, b"", 0
    while pos < len(b):
        n = struct.unpack(">I", b[pos:pos + 4])[0]
        t, d = b[pos + 4:pos + 8], b[pos + 8:pos + 8 + n]
        if t == b"IHDR":
            w, h, depth, ctype = struct.unpack(">IIBB", d[:10])
            assert depth == 8 and ctype == 6, "RGBA8 only"
        elif t == b"IDAT":
            idat += d
        pos += 12 + n
    raw = zlib.decompress(idat)
    stride = w * 4 + 1
    rows, prev = [], bytearray(w * 4)
    for y in range(h):
        f, cur = raw[y * stride], bytearray(raw[y * stride + 1:(y + 1) * stride])
        if f == 1:
            for i in range(4, len(cur)):
                cur[i] = (cur[i] + cur[i - 4]) & 255
        elif f == 2:
            for i in range(len(cur)):
                cur[i] = (cur[i] + prev[i]) & 255
        elif f == 3:
            for i in range(len(cur)):
                cur[i] = (cur[i] + ((cur[i - 4] if i >= 4 else 0) + prev[i]) // 2) & 255
        elif f == 4:
            for i in range(len(cur)):
                a = cur[i - 4] if i >= 4 else 0
                b, c = prev[i], (prev[i - 4] if i >= 4 else 0)
                p = a + b - c
                pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
                cur[i] = (cur[i] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        rows.append(bytes(cur))
        prev = cur
    return w, h, rows


def write(path, w, h, rows):
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    data = zlib.compress(b"".join(b"\x00" + r for r in rows), 6)
    open(path, "wb").write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                           + chunk(b"IDAT", data) + chunk(b"IEND", b""))


w, h, rows = read(sys.argv[1])
x0, y0, x1, y1 = (int(v) for v in sys.argv[3:7])
z = int(sys.argv[7]) if len(sys.argv) > 7 else 1
out = []
for y in range(y0, min(y1, h)):
    seg = rows[y][x0 * 4:min(x1, w) * 4]
    if z > 1:
        seg = b"".join(seg[i:i + 4] * z for i in range(0, len(seg), 4))
    out.extend([seg] * z)
write(sys.argv[2], len(out[0]) // 4, len(out), out)
print(f"{sys.argv[2]}: {len(out[0]) // 4}x{len(out)}")
