#!/usr/bin/env python3
"""pngdiff: count differing pixels between two same-size RGBA PNGs (as written by rtcrop) inside a box.
usage: pngdiff.py A.png B.png [x0 y0 x1 y1]"""
import struct, sys, zlib
def read(p):
    b = open(p, "rb").read(); i = 8; idat = b""; w = h = 0
    while i < len(b):
        n, = struct.unpack(">I", b[i:i+4]); t = b[i+4:i+8]; d = b[i+8:i+8+n]; i += 12 + n
        if t == b"IHDR": w, h = struct.unpack(">II", d[:8])
        elif t == b"IDAT": idat += d
    raw = zlib.decompress(idat); s = w * 4; rows = []; prev = bytearray(s)
    for y in range(h):
        f = raw[y*(s+1)]; line = bytearray(raw[y*(s+1)+1:(y+1)*(s+1)])
        for x in range(s):
            a = line[x-4] if x >= 4 else 0; up = prev[x]; c = prev[x-4] if x >= 4 else 0
            if f == 1: line[x] = (line[x] + a) & 255
            elif f == 2: line[x] = (line[x] + up) & 255
            elif f == 3: line[x] = (line[x] + (a + up) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(up - c), abs(a - c), abs(a + up - 2*c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        rows.append(bytes(line)); prev = line
    return w, h, rows
wa, ha, A = read(sys.argv[1]); wb, hb, B = read(sys.argv[2])
x0, y0, x1, y1 = [int(v) for v in sys.argv[3:7]] if len(sys.argv) >= 7 else (0, 0, min(wa, wb), min(ha, hb))
diff = tot = 0
for y in range(y0, y1):
    for x in range(x0, x1):
        tot += 1
        pa = A[y][x*4:x*4+3]; pb = B[y][x*4:x*4+3]
        if max(abs(pa[k] - pb[k]) for k in range(3)) > 24: diff += 1
print(f"{diff}/{tot} px differ ({100*diff/tot:.1f}%)")
