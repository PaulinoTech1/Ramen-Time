#!/usr/bin/env python3
"""stripecount: z-fight stripe detector for the Portland seam retest (2026-11-30).

usage: stripecount.py x0 y0 x1 y1 A.png [B.png ...]   (box in source pixels)

For each RGBA8 PNG (screencap -p), inside the box, counts:
  line1  pixels on a 1-px horizontal line: differs from the row above and the row
         below (sum |dRGB| > 30 each) while those two rows match (sum |dRGB| < 12)
  line2  pixels on a 2-px horizontal band: rows y and y+1 match, both differ from
         rows y-1 and y+2, and rows y-1 and y+2 match
  green  pixels with G > R+25 and G > B+15 (the Common's grass colour family)
Vertical rain streaks and single object edges do not count as lines; z-fighting
between two coplanar floors produces many short 1-2 px horizontal lines.
"""
import struct, sys, zlib


def read(p):
    b = open(p, "rb").read(); i = 8; idat = b""; w = h = 0
    while i < len(b):
        n, = struct.unpack(">I", b[i:i + 4]); t = b[i + 4:i + 8]; d = b[i + 8:i + 8 + n]; i += 12 + n
        if t == b"IHDR":
            w, h, depth, ctype = struct.unpack(">IIBB", d[:10])
            assert depth == 8 and ctype == 6, "RGBA8 only"
        elif t == b"IDAT":
            idat += d
    raw = zlib.decompress(idat); s = w * 4; rows = []; prev = bytearray(s)
    for y in range(h):
        f = raw[y * (s + 1)]; line = bytearray(raw[y * (s + 1) + 1:(y + 1) * (s + 1)])
        if f == 1:
            for x in range(4, s): line[x] = (line[x] + line[x - 4]) & 255
        elif f == 2:
            for x in range(s): line[x] = (line[x] + prev[x]) & 255
        elif f == 3:
            for x in range(s): line[x] = (line[x] + ((line[x - 4] if x >= 4 else 0) + prev[x]) // 2) & 255
        elif f == 4:
            for x in range(s):
                a = line[x - 4] if x >= 4 else 0; up = prev[x]; c = prev[x - 4] if x >= 4 else 0
                pa, pb, pc = abs(up - c), abs(a - c), abs(a + up - 2 * c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else up if pb <= pc else c)) & 255
        rows.append(bytes(line)); prev = line
    return w, h, rows


def d(r1, r2, x):
    return abs(r1[x] - r2[x]) + abs(r1[x + 1] - r2[x + 1]) + abs(r1[x + 2] - r2[x + 2])


def main():
    x0, y0, x1, y1 = (int(v) for v in sys.argv[1:5])
    print(f"box x{x0}-{x1} y{y0}-{y1} ({(x1 - x0) * (y1 - y0)} px)")
    print(f"{'frame':34s} {'line1':>7s} {'line2':>7s} {'green':>7s}")
    for path in sys.argv[5:]:
        w, h, R = read(path)
        l1 = l2 = g = 0
        for y in range(max(y0, 2), min(y1, h - 3)):
            a, b, c, e = R[y - 1], R[y], R[y + 1], R[y + 2]
            for px in range(x0, min(x1, w)):
                x = px * 4
                if b[x + 1] > b[x] + 25 and b[x + 1] > b[x + 2] + 15:
                    g += 1
                if d(a, b, x) > 30 and d(c, b, x) > 30 and d(a, c, x) < 12:
                    l1 += 1
                elif d(b, c, x) < 12 and d(a, b, x) > 30 and d(e, c, x) > 30 and d(a, e, x) < 12:
                    l2 += 1
        print(f"{path.replace(chr(92), '/').split('/')[-1]:34s} {l1:7d} {l2:7d} {g:7d}")


if __name__ == "__main__":
    main()
