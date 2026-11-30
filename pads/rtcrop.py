#!/usr/bin/env python3
"""rtcrop: one raw screencap -> full evidence PNG + a cropped (optionally decimated) PNG.

usage: rtcrop.py NAME [x0 y0 x1 y1 [step]]
  writes EVID/NAME.png (full frame) and, with a box, EVID/crops/NAME-crop.png
  default box: the boss HUD panel of the landscape fight screen.
"""
import os, struct, subprocess, sys, zlib

ADB = os.path.join(os.environ["LOCALAPPDATA"], "Android", "Sdk", "platform-tools", "adb.exe")
EVID = r"C:\Users\Public\ramen-time-evidence\ramen-time-2026-11-30-hwval-fe463ceb/shots"


def png(path, w, h, rows):
    def chunk(t, d):
        return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xffffffff)
    data = zlib.compress(b"".join(b"\x00" + r for r in rows), 6)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0))
                + chunk(b"IDAT", data) + chunk(b"IEND", b""))


def main():
    name = sys.argv[1]
    box = [int(v) for v in sys.argv[2:6]] if len(sys.argv) >= 6 else [760, 20, 1800, 470]
    step = int(sys.argv[6]) if len(sys.argv) >= 7 else 1
    raw = subprocess.run([ADB, "exec-out", "screencap"], capture_output=True, timeout=30).stdout
    w, h = struct.unpack("<II", raw[:8])
    hdr = 16 if len(raw) - 16 == w * h * 4 else 12
    px = raw[hdr:hdr + w * h * 4]
    png(os.path.join(EVID, name + ".png"), w, h, [px[y * w * 4:(y + 1) * w * 4] for y in range(h)])
    x0, y0, x1, y1 = box[0], box[1], min(box[2], w), min(box[3], h)
    rows = []
    for y in range(y0, y1, step):
        row = px[(y * w + x0) * 4:(y * w + x1) * 4]
        if step > 1:
            row = b"".join(row[i:i + 4] for i in range(0, len(row), 4 * step))
        rows.append(row)
    os.makedirs(os.path.join(EVID, "crops"), exist_ok=True)
    out = os.path.join(EVID, "crops", name + "-crop.png")
    png(out, len(rows[0]) // 4, len(rows), rows)
    print(f"{name}: full {w}x{h}, crop {len(rows[0]) // 4}x{len(rows)} -> {out}")


if __name__ == "__main__":
    main()
