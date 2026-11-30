#!/usr/bin/env python3
"""telecontrast: grayscale readability of a boss telegraph in one raw screencap.

usage: telecontrast.py FRAME.raw x0 y0 x1 y1 COLOR
COLOR selects telegraph pixels: blue (light-blue lines), yellow, red, orange, white.
Inside the box, telegraph pixels are those matching COLOR; floor pixels are the
non-matching pixels at least 6 px from any telegraph pixel and darker than the
telegraph mean (so bodies/props in the box are mostly excluded by the median).
Reports WCAG relative luminance (sRGB linearised, Rec.709 weights) of the
telegraph mean and the floor median, and the contrast ratio (L1+0.05)/(L2+0.05).
"""
import statistics, struct, sys

PRED = {
    "blue": lambda r, g, b: b > 200 and g > 160 and r < 170,
    "yellow": lambda r, g, b: r > 210 and g > 160 and b < 90,
    "red": lambda r, g, b: r > 170 and g < 80 and b < 80,
    "orange": lambda r, g, b: r > 200 and 80 < g < 170 and b < 70,
    "white": lambda r, g, b: r > 220 and g > 220 and b > 220,
}


def lin(c):
    c /= 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def lum(r, g, b):
    return 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b)


def main():
    path = sys.argv[1]; x0, y0, x1, y1 = (int(v) for v in sys.argv[2:6]); pred = PRED[sys.argv[6]]
    b = open(path, "rb").read(); w, h = struct.unpack("<II", b[:8]); hdr = 16 if len(b) - 16 == w * h * 4 else 12
    px = {}
    for y in range(y0, y1):
        row = b[hdr + (y * w + x0) * 4: hdr + (y * w + x1) * 4]
        for i in range(0, len(row), 4):
            px[(x0 + i // 4, y)] = (row[i], row[i + 1], row[i + 2])
    tele = [p for p, c in px.items() if pred(*c)]
    if not tele:
        sys.exit("no telegraph pixels matched")
    near = set()
    for (x, y) in tele:
        for dx in range(-6, 7, 3):
            for dy in range(-6, 7, 3):
                near.add((x + dx, y + dy))
    tl = statistics.mean(lum(*px[p]) for p in tele)
    floor = [lum(*c) for p, c in px.items() if p not in near and not pred(*c)]
    floor = [v for v in floor if v < tl]
    fl = statistics.median(floor)
    hi, lo = max(tl, fl), min(tl, fl)
    print(f"{path.replace(chr(92), '/').split('/')[-1]} box {x0},{y0}-{x1},{y1} {sys.argv[6]}: telegraph px={len(tele)} L={tl:.4f}; "
          f"floor px={len(floor)} L={fl:.4f}; contrast {(hi + 0.05) / (lo + 0.05):.2f}:1")


if __name__ == "__main__":
    main()
