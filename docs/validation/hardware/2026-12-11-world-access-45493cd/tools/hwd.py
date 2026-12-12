"""Hardware-cert driver daemon: two virtual USB HID gamepads (P1/P2) + screenshot/logcat helpers.

Pixel 10 Pro XL, external 1080p HDMI, com.ramentime.hwtest (0.1.86-hwtest-45493cd), copied from 2026-12-07-hwcert-58eddb6.
Run:   python -I hwd.py            (listens on 127.0.0.1:47231)
Drive: python -I hwc.py "launch perf; shot t00.png; press 1 A; stick 1 0 -110 1.5"
"""
import json, os, pathlib, re, socket, subprocess as sp, threading, time

OUT = pathlib.Path(__file__).resolve().parent.parent
SERIAL = "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"
ADB = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
BASE = [ADB, "-s", SERIAL]
PKG = "com.ramentime.hwtest"
ACT = PKG + "/com.ramentime.game.controllers.ControllerActivity"
OTHERS = ["com.ramentime.game", "com.ramentime.complete", "com.ramentime.controllers"]

# Linux gamepad usage order: 1=A 2=B 3=C 4=X 5=Y 6=Z 7=L1 8=R1 | 9=L2 10=R2 11=SELECT 12=START 13=MODE 14=L3 15=R3
BTN = {"A": (0, 1), "B": (0, 2), "X": (0, 8), "Y": (0, 16), "L1": (0, 64), "R1": (0, 128),
       "L2": (1, 1), "R2": (1, 2), "SELECT": (1, 4), "START": (1, 8), "L3": (1, 32), "R3": (1, 64)}
HAT = {"N": 0, "U": 0, "R": 2, "D": 4, "L": 6, "0": 15}
DESC = [5,1,9,5,161,1,5,9,25,1,41,16,21,0,37,1,117,1,149,16,129,2,5,1,9,48,9,49,21,129,37,127,117,8,149,2,129,2,192,
        5,1,9,4,161,1,5,9,25,1,41,1,21,0,37,1,117,1,149,1,129,2,117,3,149,1,129,3,
        5,1,9,57,21,0,37,7,117,4,149,1,129,66,192]


def adb(*a, timeout=30):
    return sp.check_output(BASE + list(a), timeout=timeout)


def displays():
    d = adb("shell", "dumpsys", "display").decode(errors="replace")
    m = re.search(r"DisplayViewport\{type=EXTERNAL, valid=true, isActive=true, displayId=(\d+), uniqueId='local:(\d+)'", d)
    if not m:
        raise RuntimeError("no active EXTERNAL display")
    return int(m.group(1)), m.group(2)


EXT, PHYS = displays()


class Pad:
    def __init__(self, pid, name):
        self.pid = pid
        self.log = (OUT / f"hid-p{pid}.log").open("ab")
        self.proc = sp.Popen(BASE + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, stdout=self.log, stderr=self.log)
        self.b = [0, 0]; self.x = 0; self.y = 0; self.mp = 0; self.hat = 15
        self.ev(command="register", name=name, vid=4660, pid=16386 + pid - 1, bus="usb", descriptor=DESC)

    def ev(self, **v):
        v["id"] = 1
        self.proc.stdin.write((json.dumps(v) + "\n").encode("ascii")); self.proc.stdin.flush()

    def send(self):
        self.ev(command="report", report=[self.b[0], self.b[1], self.x % 256, self.y % 256, self.mp | (self.hat << 4)])

    def neutral(self):
        self.b = [0, 0]; self.x = self.y = self.mp = 0; self.hat = 15; self.send()


pads = {}
lock = threading.Lock()
logf = (OUT / "driver.log").open("a", encoding="utf-8")


def say(s):
    line = time.strftime("%H:%M:%S ") + s
    logf.write(line + "\n"); logf.flush(); print(line, flush=True)
    return line


def shot(name):
    data = adb("exec-out", "screencap", "-p", "-d", PHYS, timeout=40)
    i = data.find(b"\x89PNG\r\n\x1a\n")
    (OUT / name).write_bytes(data[i:] if i > 0 else data)
    return f"shot {name}"


def focus():
    w = adb("shell", "dumpsys", "window").decode(errors="replace")
    return re.findall(r"mCurrentFocus=Window\{\S+ \S+ ([^}]*)\}", w)


def run(c):
    p = c.split(); op = p[0].lower()
    if op == "launch":
        for o in OTHERS: adb("shell", "am", "force-stop", o)
        adb("shell", "am", "force-stop", PKG); adb("logcat", "-c")
        a = ["shell", "am", "start", "-W", "--display", str(EXT), "-n", ACT]
        if "perf" in p[1:]: a += ["--ez", "perfProfile", "true"]
        if "full" in p[1:]: a += ["--windowingMode", "1"]
        adb(*a); time.sleep(2.5)
        return "launched " + PKG + f" on display {EXT}"
    if op == "clear":
        adb("shell", "pm", "clear", PKG); return "cleared app data"
    if op == "pads":  # pads N  -> register N virtual pads
        n = int(p[1])
        for i in range(1, n + 1):
            if i not in pads: pads[i] = Pad(i, f"HWCertPad{i}"); time.sleep(1.5)
        return f"pads {sorted(pads)}"
    if op == "press":  # press <pad> <BTN> [dur]
        pad = pads[int(p[1])]; r, bit = BTN[p[2].upper()]; dur = float(p[3]) if len(p) > 3 else 0.12
        pad.b[r] |= bit; pad.send(); time.sleep(dur); pad.b[r] &= ~bit; pad.send(); time.sleep(0.2)
        return f"press p{pad.pid} {p[2]}"
    if op == "hold":  # hold <pad> <BTN> 1|0
        pad = pads[int(p[1])]; r, bit = BTN[p[2].upper()]
        if p[3] == "1": pad.b[r] |= bit
        else: pad.b[r] &= ~bit
        pad.send(); return f"hold p{pad.pid} {p[2]}={p[3]}"
    if op == "map":
        pad = pads[int(p[1])]; pad.mp = 1; pad.send(); time.sleep(0.12); pad.mp = 0; pad.send(); time.sleep(0.25)
        return "map"
    if op == "dpad":  # dpad <pad> U|D|L|R [n]
        pad = pads[int(p[1])]; n = int(p[3]) if len(p) > 3 else 1
        for _ in range(n):
            pad.hat = HAT[p[2].upper()]; pad.send(); time.sleep(0.12); pad.hat = 15; pad.send(); time.sleep(0.3)
        return f"dpad p{pad.pid} {p[2]} x{n}"
    if op == "stick":  # stick <pad> x y [dur]   (-127..127; y negative = up)
        pad = pads[int(p[1])]; pad.x = int(p[2]); pad.y = int(p[3]); pad.send()
        if len(p) > 4:
            time.sleep(float(p[4])); pad.x = pad.y = 0; pad.send()
        return f"stick p{pad.pid} {p[2]},{p[3]}"
    if op == "neutral":
        for pad in pads.values(): pad.neutral()
        return "neutral"
    if op == "key":  # key KEYCODE_X [n]
        n = int(p[2]) if len(p) > 2 else 1
        for _ in range(n): adb("shell", "input", "-d", str(EXT), "keyevent", p[1]); time.sleep(0.25)
        return f"key {p[1]} x{n}"
    if op == "tap":
        adb("shell", "input", "-d", str(EXT), "tap", p[1], p[2]); return "tap"
    if op == "sleep":
        time.sleep(float(p[1])); return "slept " + p[1]
    if op == "shot":
        return shot(p[1])
    if op == "focus":
        return "focus " + repr(focus())
    if op == "logcat":  # logcat <file> -> dump tagged logcat (no clear)
        t = adb("logcat", "-d", "-v", "time", "-s", "RamenPerf:I", "RamenGfx:I", "RamenTime:I", "RamenInput:I",
                "AndroidRuntime:E", timeout=60).decode(errors="replace")
        (OUT / p[1]).write_text(t, encoding="utf-8"); return f"logcat {p[1]} {len(t)} bytes"
    if op == "grep":  # grep <regex>  -> last 15 matching lines from full logcat
        t = adb("logcat", "-d", "-v", "time", timeout=60).decode(errors="replace")
        rx = re.compile(" ".join(p[1:]))
        hits = [l for l in t.splitlines() if rx.search(l)]
        return "\n".join(hits[-15:]) or "(no matches)"
    if op == "uia":  # uiautomator dump of external display
        adb("shell", "uiautomator", "dump", "--display", str(EXT), "/sdcard/hw_ui.xml", timeout=40)
        x = adb("shell", "cat", "/sdcard/hw_ui.xml").decode(errors="replace")
        (OUT / p[1]).write_text(x, encoding="utf-8")
        return "\n".join(re.findall(r'text="([^"]+)"', x))[:3000]
    if op == "therm":
        b = adb("shell", "dumpsys", "battery").decode(errors="replace")
        lv = re.search(r"level: (\d+)", b).group(1); tp = int(re.search(r"temperature: (\d+)", b).group(1)) / 10
        th = adb("shell", "dumpsys", "thermalservice").decode(errors="replace")
        st = re.search(r"Thermal Status: (\d+)", th)
        skin = re.findall(r"mName=(VIRTUAL-SKIN|skin\w*|SKIN\w*), mType=\d+, mStatus=\d+, mValue=([\d.]+)|"
                          r"mValue=([\d.]+), mType=3, mName=(\w+)", th)
        return f"battery={lv}% batt_temp={tp}C thermal_status={st.group(1) if st else '?'} skin={skin[:4]}"
    if op == "rec":  # rec <seconds> <name.mp4>  -> blocking HDMI screenrecord, pulled into OUT
        sp.run(BASE + ["shell", "screenrecord", "--display-id", PHYS, "--time-limit", p[1], "/sdcard/hw_rec.mp4"], timeout=int(p[1]) + 20)
        adb("pull", "/sdcard/hw_rec.mp4", str(OUT / p[2]), timeout=60); return f"rec {p[2]}"
    raise ValueError("unknown op " + op)


def handle(conn):
    with conn:
        data = b""
        while not data.endswith(b"\n"):
            chunk = conn.recv(65536)
            if not chunk: break
            data += chunk
        out = []
        with lock:
            for c in data.decode().strip().split(";"):
                c = c.strip()
                if not c: continue
                try: out.append(say(run(c)))
                except Exception as e: out.append(say(f"ERROR {c}: {e!r}"))
        try: conn.sendall(("\n".join(out) + "\n").encode())
        except OSError: say("client went away before the reply")  # a killed client must not take the pads down


say(f"daemon up: external displayId={EXT} phys={PHYS}")
srv = socket.socket(); srv.setsockopt(socket.SOL_SOCKET, socket.SO_EXCLUSIVEADDRUSE, 1)
srv.bind(("127.0.0.1", 47231)); srv.listen(4)
try:
    while True:
        c, _ = srv.accept(); handle(c)
finally:
    for pad in pads.values():
        try: pad.neutral(); pad.proc.stdin.close()
        except Exception: pass
