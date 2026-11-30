#!/usr/bin/env python3
"""rawsheet: tile Android raw screencaps (decimated by STEP) into one RGB PNG contact sheet.

usage: rawsheet.py OUT.png STEP COLS f0.raw [f1.raw ...]
Frames are placed row-major in the order given; a 4-px white gutter separates tiles.
Optional env BOX="x0 y0 x1 y1" crops every frame to that source-pixel box first.
"""
import os, struct, sys, zlib


def load(path, step, box):
    b = open(path, "rb").read()
    w, h = struct.unpack("<II", b[:8])
    hdr = 16 if len(b) - 16 == w * h * 4 else 12
    x0, y0, x1, y1 = box if box else (0, 0, w, h)
    rows = []
    s4 = step * 4
    for y in range(y0, y1, step):
        row = b[hdr + (y * w + x0) * 4: hdr + (y * w + x1) * 4]
        r, g, bl = row[0::s4], row[1::s4], row[2::s4]
        out = bytearray(len(r) * 3)
        out[0::3], out[1::3], out[2::3] = r, g, bl
        rows.append(bytes(out))
    return rows


def main():
    out, step, cols, files = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), sys.argv[4:]
    box = tuple(int(v) for v in os.environ["BOX"].split()) if os.environ.get("BOX") else None
    tiles = [load(f, step, box) for f in files]
    th, tw = len(tiles[0]), len(tiles[0][0]) // 3
    g = 4
    nrows = (len(tiles) + cols - 1) // cols
    W, H = cols * (tw + g), nrows * (th + g)
    img = [bytearray(b"\xff" * (W * 3)) for _ in range(H)]
    for i, t in enumerate(tiles):
        ox, oy = (i % cols) * (tw + g), (i // cols) * (th + g)
        for y, row in enumerate(t):
            img[oy + y][ox * 3:ox * 3 + len(row)] = row

    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    raw = b"".join(b"\x00" + bytes(r) for r in img)
    with open(out, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))
    print(out, W, H, len(files))


if __name__ == "__main__":
    main()
