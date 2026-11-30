#!/usr/bin/env python3
"""rtbot: fight bots driven through rtpadd (one thread per pad).

usage: rtbot.py PADS SECONDS [mode]
  PADS  e.g. 1-12 or 1,2,3
  mode  hold   (default) stand near the own pad: re-lock R3 every 3.3 s, spam Throw (R1),
               Collect (Square), occasional dodge (Circle + stick), small steps
        charge same, but throws are R2 charges held ~1.1 s and released together
        still  only R3 + R1 + Square, never Circle and never the stick (charge-stack friendly)
        chargestill  R2 charges ~1.1 s + R1 + Square, never Circle and never the stick (2026-11-30)
Stops early when the file STOP exists next to this script.
"""
import math, os, random, socket, sys, threading, time

HERE = os.path.dirname(os.path.abspath(__file__))
STOP = os.path.join(HERE, "STOP")


def send(line):
    s = socket.create_connection(("127.0.0.1", 47123), timeout=60)
    s.sendall((line + "\n").encode())
    buf = b""
    while not buf.endswith(b"OK\n"):
        c = s.recv(4096)
        if not c:
            break
        buf += c
    s.close()
    return buf.decode()


def parse(tok):
    if "-" in tok:
        a, b = tok.split("-")
        return list(range(int(a), int(b) + 1))
    return [int(x) for x in tok.split(",")]


def run(n, secs, mode):
    rnd = random.Random(n * 7919 + int(time.time()))
    end = time.time() + secs
    next_lock = 0.0
    while time.time() < end and not os.path.exists(STOP):
        now = time.time()
        if now >= next_lock:
            send(f"p{n} press r3 80")
            next_lock = now + 3.3
        r = rnd.random()
        if mode == "anchor":  # never Circle (Results: Circle = leave), never the stick (stay by the supply pile)
            if r < 0.5:
                send(f"p{n} press r1 60")
            elif r < 0.85:
                send(f"p{n} press square 60")
            else:
                send(f"p{n} down l1; wait 400; p{n} up l1")
            time.sleep(rnd.uniform(0.10, 0.18))
            continue
        if mode == "chargestill":  # charged throws + R1 + Square; never Circle, never the stick (Results-safe)
            if r < 0.5:
                send(f"p{n} down r2; wait 1100; p{n} up r2")
            elif r < 0.75:
                send(f"p{n} press r1 60")
            else:
                send(f"p{n} press square 60")
            time.sleep(rnd.uniform(0.10, 0.18))
            continue
        if mode == "charge" and r < 0.5:
            send(f"p{n} down r2; wait 1100; p{n} up r2")
        elif r < 0.55:
            send(f"p{n} press r1 60")
        elif r < 0.85 or mode == "still":
            send(f"p{n} press square 60")
        elif r < 0.93:
            a = rnd.uniform(0, 2 * math.pi)
            send(f"p{n} stick {math.cos(a):.2f} {math.sin(a):.2f}; p{n} press circle 70; p{n} stick 0 0")
        else:
            a = rnd.uniform(0, 2 * math.pi)
            send(f"p{n} stick {0.6 * math.cos(a):.2f} {0.6 * math.sin(a):.2f} 200")
        time.sleep(rnd.uniform(0.10, 0.18))
    send(f"p{n} neutral")


if __name__ == "__main__":
    pads, secs = parse(sys.argv[1]), float(sys.argv[2])
    mode = sys.argv[3] if len(sys.argv) > 3 else "hold"
    if os.path.exists(STOP):
        os.remove(STOP)
    th = [threading.Thread(target=run, args=(n, secs, mode)) for n in pads]
    for t in th:
        t.start()
    for t in th:
        t.join()
    print(f"rtbot done pads={pads} mode={mode}")
