"""Persistent virtual USB pad for the live com.ramentime.game on the HDMI display.

Does not launch, force-stop, clear, or tap. One process keeps adb hid stdin open
until this process exits. Drive it with:

  py -3 pad_session.py "pads 1; press 1 A; shot 13-pad-joined.png"

Listens on 127.0.0.1:47233. Target: Windows PowerShell host, Python 3.14, adb
from the Android SDK. The Pixel serial and package are fixed for this device.
"""
import json, os, pathlib, re, socket, subprocess as sp, sys, threading, time

OUT = pathlib.Path(__file__).resolve().parent
SERIAL = "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"
ADB = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
BASE = [ADB, "-s", SERIAL]
PORT = 47233
BTN = {"A": (0, 1), "B": (0, 2), "X": (0, 8), "Y": (0, 16), "L1": (0, 64), "R1": (0, 128),
       "L2": (1, 1), "R2": (1, 2), "SELECT": (1, 4), "START": (1, 8), "L3": (1, 32), "R3": (1, 64)}
HAT = {"N": 0, "U": 0, "R": 2, "D": 4, "L": 6, "0": 15}
DESC = [5, 1, 9, 5, 161, 1, 5, 9, 25, 1, 41, 16, 21, 0, 37, 1, 117, 1, 149, 16, 129, 2, 5, 1, 9, 48, 9, 49, 21, 129, 37, 127, 117, 8, 149, 2, 129, 2, 192,
        5, 1, 9, 4, 161, 1, 5, 9, 25, 1, 41, 1, 21, 0, 37, 1, 117, 1, 149, 1, 129, 2, 117, 3, 149, 1, 129, 3,
        5, 1, 9, 57, 21, 0, 37, 7, 117, 4, 149, 1, 129, 66, 192]


def adb(*args, timeout=30):
    return sp.check_output(BASE + list(args), timeout=timeout)


def displays():
    d = adb("shell", "dumpsys", "display").decode(errors="replace")
    m = re.search(r"DisplayViewport\{type=EXTERNAL, valid=true, isActive=true, displayId=(\d+), uniqueId='local:(\d+)'", d)
    if not m:
        raise RuntimeError("no active EXTERNAL display")
    return int(m.group(1)), m.group(2)


class Pad:
    def __init__(self, pid, name):
        self.pid = pid
        self.log = (OUT / f"hid-p{pid}.log").open("ab")
        self.proc = sp.Popen(BASE + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, stdout=self.log, stderr=self.log)
        self.b = [0, 0]
        self.x = 0
        self.y = 0
        self.mp = 0
        self.hat = 15
        self.ev(command="register", name=name, vid=4660, pid=16386 + pid - 1, bus="usb", descriptor=DESC)

    def ev(self, **v):
        if self.proc.poll() is not None:
            raise RuntimeError(f"hid process for pad {self.pid} exited {self.proc.returncode}")
        v["id"] = 1
        self.proc.stdin.write((json.dumps(v) + "\n").encode("ascii"))
        self.proc.stdin.flush()

    def send(self):
        self.ev(command="report", report=[self.b[0], self.b[1], self.x % 256, self.y % 256, self.mp | (self.hat << 4)])

    def neutral(self):
        self.b = [0, 0]
        self.x = self.y = self.mp = 0
        self.hat = 15
        self.send()


pads = {}
lock = threading.Lock()
logf = (OUT / "pad-driver.log").open("a", encoding="utf-8")


def say(s):
    line = time.strftime("%H:%M:%S ") + s
    logf.write(line + "\n")
    logf.flush()
    print(line, flush=True)
    return line


def shot(name):
    _ext, phys = displays()
    data = adb("exec-out", "screencap", "-p", "-d", phys, timeout=40)
    i = data.find(b"\x89PNG\r\n\x1a\n")
    path = OUT / name
    path.write_bytes(data[i:] if i >= 0 else data)
    return f"shot {name} {path.stat().st_size}"


def focus():
    w = adb("shell", "dumpsys", "window").decode(errors="replace")
    hits = re.findall(r"mCurrentFocus=Window\{[^}]*\}", w)
    return "focus " + " | ".join(hits[:6])


def run(c):
    p = c.split()
    op = p[0].lower()
    if op in ("launch", "clear", "tap", "key"):
        raise ValueError("refused " + op)
    if op == "pads":
        n = int(p[1])
        for i in range(1, n + 1):
            if i not in pads:
                pads[i] = Pad(i, "RT Look Pad" if i == 1 else f"RT Look Pad {i}")
                time.sleep(1.5)
        return f"pads {sorted(pads)}"
    if op == "press":
        pad = pads[int(p[1])]
        r, bit = BTN[p[2].upper()]
        dur = float(p[3]) if len(p) > 3 else 0.12
        pad.b[r] |= bit
        pad.send()
        time.sleep(dur)
        pad.b[r] &= ~bit
        pad.send()
        time.sleep(0.25)
        return f"press p{pad.pid} {p[2]}"
    if op == "stick":
        pad = pads[int(p[1])]
        pad.x = int(p[2])
        pad.y = int(p[3])
        dur = float(p[4]) if len(p) > 4 else 0.0
        t0 = time.time()
        pad.send()
        while time.time() - t0 < dur:
            time.sleep(0.05)
            pad.send()
        if dur > 0:
            pad.x = pad.y = 0
            pad.send()
        return f"stick p{pad.pid} {p[2]},{p[3]} {dur}"
    if op == "map":
        pad = pads[int(p[1])]
        pad.mp = 1
        pad.send()
        time.sleep(0.12)
        pad.mp = 0
        pad.send()
        time.sleep(0.3)
        return "map"
    if op == "neutral":
        for pad in pads.values():
            pad.neutral()
        return "neutral"
    if op == "sleep":
        time.sleep(float(p[1]))
        return "slept " + p[1]
    if op == "shot":
        return shot(p[1])
    if op == "focus":
        return focus()
    if op == "uia":
        ext, _phys = displays()
        adb("shell", "uiautomator", "dump", "--display", str(ext), "/sdcard/hw_ui.xml", timeout=40)
        x = adb("shell", "cat", "/sdcard/hw_ui.xml").decode(errors="replace")
        (OUT / p[1]).write_text(x, encoding="utf-8")
        texts = re.findall(r'text="([^"]+)"', x)
        return " | ".join(t for t in texts if t.strip())[:4000] or "(no text)"
    raise ValueError("unknown op " + op)


def handle(conn):
    with conn:
        data = b""
        while not data.endswith(b"\n"):
            chunk = conn.recv(65536)
            if not chunk:
                break
            data += chunk
        out = []
        with lock:
            for c in data.decode().strip().split(";"):
                c = c.strip()
                if not c:
                    continue
                try:
                    out.append(say(run(c)))
                except Exception as e:
                    out.append(say(f"ERROR {c}: {e!r}"))
        conn.sendall(("\n".join(out) + "\n").encode())


def serve():
    ext, phys = displays()
    say(f"daemon up: external displayId={ext} phys={phys} port={PORT}")
    srv = socket.socket()
    srv.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
    srv.bind(("127.0.0.1", PORT))
    srv.listen(4)
    try:
        while True:
            c, _ = srv.accept()
            handle(c)
    finally:
        for pad in pads.values():
            try:
                pad.neutral()
                pad.proc.stdin.close()
            except Exception:
                pass


def client(cmd):
    s = socket.create_connection(("127.0.0.1", PORT), timeout=180)
    s.sendall((cmd.strip() + "\n").encode())
    buf = b""
    while not buf.endswith(b"\n"):
        chunk = s.recv(65536)
        if not chunk:
            break
        buf += chunk
    sys.stdout.write(buf.decode(errors="replace"))
    if not buf:
        raise SystemExit("empty reply")


if __name__ == "__main__":
    if len(sys.argv) >= 2 and sys.argv[1] == "--serve":
        serve()
    elif len(sys.argv) >= 2:
        client(" ".join(sys.argv[1:]))
    else:
        raise SystemExit("usage: pad_session.py --serve | pad_session.py \"command; command\"")
