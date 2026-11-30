#!/usr/bin/env python3
"""rtpadd: virtual gamepad daemon for the Ramen Time device session (2026-11-26).

One `adb shell hid -` process per pad keeps that pad registered on the phone
(uhid); closing its stdin unregisters it. Commands arrive as text lines on
127.0.0.1:47123 (see rtpad.py) and run to completion before the reply.

Pad layout (generic HID gamepad, Linux hid-input -> Android Generic.kl):
  bytes 0-1: 16 buttons  Button N -> BTN_GAMEPAD+(N-1)
     bit0 BUTTON_A Cross/Confirm   bit1 BUTTON_B Circle/Dodge   bit3 BUTTON_X Square/Collect
     bit4 BUTTON_Y Triangle/Soy    bit6 L1 Guard   bit7 R1 Throw   bit8 L2 Explore
     bit9 R2 Charge   bit10 Select/Create   bit11 Start/Pause   bit12 Mode   bit13 L3   bit14 R3 Lock on
  byte 2: hat (D-pad) 0..7 clockwise from up, 8 = centred (null)
  bytes 3-6: X, Y (left stick), Z, Rz (right/aim stick), 0..255 centred 128
"""
import json, os, random, socketserver, subprocess, threading, time

ADB = os.path.join(os.environ["LOCALAPPDATA"], "Android", "Sdk", "platform-tools", "adb.exe")
PORT = 47123
EVID = r"C:\Users\Public\ramen-time-evidence\ramen-time-2026-11-30-hwval-97f16fd3\shots"
LOGF = open(os.path.join(EVID, "..", "pads", "rtpadd.log"), "a", buffering=1)

DESC = [5, 1, 9, 5, 161, 1,
        5, 9, 25, 1, 41, 16, 21, 0, 37, 1, 117, 1, 149, 16, 129, 2,
        5, 1, 9, 57, 21, 0, 37, 7, 53, 0, 70, 59, 1, 101, 20, 117, 4, 149, 1, 129, 66,
        101, 0, 117, 4, 149, 1, 129, 3,
        5, 1, 9, 48, 9, 49, 9, 50, 9, 53, 21, 0, 38, 255, 0, 53, 0, 69, 0, 117, 8, 149, 4, 129, 2,
        192]
BTN = {"cross": 0, "x": 0, "confirm": 0, "a": 0, "circle": 1, "o": 1, "dodge": 1, "b": 1, "c": 2,
       "square": 3, "sq": 3, "collect": 3, "triangle": 4, "tri": 4, "soy": 4, "z": 5,
       "l1": 6, "guard": 6, "r1": 7, "throw": 7, "l2": 8, "explore": 8, "r2": 9, "charge": 9,
       "select": 10, "create": 10, "start": 11, "options": 11, "pause": 11, "mode": 12, "ps": 12,
       "l3": 13, "r3": 14, "lockon": 14}
HAT = {"up": 0, "ur": 1, "right": 2, "dr": 3, "down": 4, "dl": 5, "left": 6, "ul": 7, "none": 8}


def log(msg):
    t = time.time()
    LOGF.write(f"{time.strftime('%H:%M:%S', time.localtime(t))}.{int(t * 1000) % 1000:03d} {msg}\n")


def axis(v):
    return max(0, min(255, int(round(128 + 127 * float(v)))))


class Pad:
    def __init__(self, n):
        self.n = n
        self.buttons, self.hat, self.ax = 0, 8, [128, 128, 128, 128]
        self.lock = threading.Lock()
        self.proc = subprocess.Popen([ADB, "shell", "hid", "-"], stdin=subprocess.PIPE, stdout=LOGF, stderr=LOGF)
        self._send({"id": 1, "command": "register", "name": f"RT Pad {n}", "vid": 0x1209, "pid": 0x0100 + n,
                    "bus": "usb", "descriptor": DESC})
        self._send({"id": 1, "command": "delay", "duration": 300})
        self.report()
        log(f"pad {n} registered (pid 0x{0x0100 + n:04x})")

    def _send(self, obj):
        self.proc.stdin.write((json.dumps(obj) + "\n").encode())
        self.proc.stdin.flush()

    def report(self):
        # Focus guard: while any other app has focus, every report is forced neutral, so no
        # press, D-pad or stick can reach the dialer, a message app or anything else.
        with self.lock:
            if not focus_ok.is_set():
                self.buttons, self.hat, self.ax = 0, 8, [128, 128, 128, 128]
            rep = [self.buttons & 255, self.buttons >> 8, self.hat & 15] + self.ax
            self._send({"id": 1, "command": "report", "report": rep})

    def set_btn(self, name, down):
        bit = 1 << BTN[name]
        with self.lock:
            self.buttons = (self.buttons | bit) if down else (self.buttons & ~bit)
        self.report()

    def neutral(self):
        with self.lock:
            self.buttons, self.hat, self.ax = 0, 8, [128, 128, 128, 128]
        self.report()

    def close(self):
        try:
            self.neutral()
            self.proc.stdin.close()
            self.proc.wait(timeout=8)
        except Exception as e:  # noqa: BLE001
            log(f"pad {self.n} close error {e!r}")
            self.proc.kill()
        log(f"pad {self.n} unregistered")


pads = {}
bots = {}
bot_stop = threading.Event()
focus_ok = threading.Event()  # set only while Ramen Time's window has input focus and the keyguard is down
GAME_PKG = "com.ramentime.controllers/"
STOPF = os.path.join(os.path.dirname(os.path.abspath(__file__)), "STOP")


def focus_watch():
    """Poll window focus on the phone (~3 Hz). Leaving Ramen Time neutralises every pad, stops the bots
    and writes STOP (rtbot quits on it); input resumes only after focus returns AND STOP is removed by hand."""
    cmd = "while true; do dumpsys window | grep -E 'mCurrentFocus=|isKeyguardShowing=' | tr '\\n' ' '; echo; sleep 0.25; done"
    while True:
        proc = subprocess.Popen([ADB, "shell", cmd], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL, text=True)
        for line in proc.stdout:
            ok = GAME_PKG in line and "isKeyguardShowing=true" not in line
            if ok and not os.path.exists(STOPF):
                if not focus_ok.is_set():
                    log(f"FOCUS ok: {line.strip()[:160]}")
                focus_ok.set()
            elif focus_ok.is_set() or not ok:
                if focus_ok.is_set():
                    focus_ok.clear()
                    log(f"FOCUS LOST -> all pads neutral, bots stopped: {line.strip()[:160]}")
                    bot_stop.set()
                    if not ok and "ScreenshotUI" not in line and "mCurrentFocus=null" not in line:  # screenshot / activity switch only pause
                        open(STOPF, "w").close()
                    for p in list(pads.values()):
                        p.neutral()
        proc.wait()
        focus_ok.clear()
        log("FOCUS watcher adb ended; input blocked until it reconnects")
        time.sleep(1)


def targets(tok):
    if tok == "all":
        return sorted(pads)
    tok = tok.lstrip("p")
    if "-" in tok:
        a, b = tok.split("-")
        return list(range(int(a), int(b) + 1))
    if "," in tok:
        return [int(x) for x in tok.split(",")]
    return [int(tok)]


def act(n, verb, args):
    p = pads[n]
    if verb == "press":
        ms = int(args[1]) if len(args) > 1 else 90
        p.set_btn(args[0], True); time.sleep(ms / 1000); p.set_btn(args[0], False)
    elif verb == "down":
        p.set_btn(args[0], True)
    elif verb == "up":
        p.set_btn(args[0], False)
    elif verb == "hat":
        with p.lock:
            p.hat = HAT[args[0]]
        p.report()
        if len(args) > 1:
            time.sleep(int(args[1]) / 1000)
            with p.lock:
                p.hat = 8
            p.report()
    elif verb in ("stick", "aim"):
        i = 0 if verb == "stick" else 2
        with p.lock:
            p.ax[i], p.ax[i + 1] = axis(args[0]), axis(args[1])
        p.report()
        if len(args) > 2:
            time.sleep(int(args[2]) / 1000)
            with p.lock:
                p.ax[i], p.ax[i + 1] = 128, 128
            p.report()
    elif verb == "neutral":
        p.neutral()
    else:
        raise ValueError(f"unknown verb {verb}")


def bot(n, secs, lockon):
    """Fight helper: lock on, then throw / collect / dodge / move at random."""
    end = time.time() + secs
    rnd = random.Random(n * 7919)
    try:
        if lockon:
            act(n, "press", ["r3", "80"])
        while time.time() < end and not bot_stop.is_set() and n in pads:
            r = rnd.random()
            if r < 0.40:
                act(n, "press", ["r1", "70"])
            elif r < 0.55:
                act(n, "press", ["square", "70"])
            elif r < 0.63:
                act(n, "press", ["circle", "70"])
            else:
                ang = rnd.uniform(0, 6.283)
                import math
                act(n, "stick", [f"{math.cos(ang):.2f}", f"{math.sin(ang):.2f}", str(rnd.randint(250, 700))])
            time.sleep(rnd.uniform(0.08, 0.25))
    finally:
        if n in pads:
            pads[n].neutral()
        bots.pop(n, None)


def adb_shot(name):
    path = os.path.join(EVID, name + ".png")
    with open(path, "wb") as f:
        subprocess.run([ADB, "exec-out", "screencap", "-p"], stdout=f, timeout=30)
    return path


def adb_ui(name):
    path = os.path.join(EVID, name + ".xml")
    r = subprocess.run([ADB, "shell", "uiautomator", "dump", "/sdcard/rt-ui.xml"], capture_output=True, text=True, timeout=60)
    with open(path, "wb") as f:
        subprocess.run([ADB, "exec-out", "cat", "/sdcard/rt-ui.xml"], stdout=f, timeout=30)
    subprocess.run([ADB, "shell", "rm", "-f", "/sdcard/rt-ui.xml"], timeout=30)
    return path + " (" + (r.stdout.strip() or r.stderr.strip()) + ")"


def run_stmt(stmt):
    tok = stmt.split()
    if not tok:
        return ""
    cmd = tok[0]
    if cmd == "reg":
        out = []
        for n in targets(tok[1]):
            if n not in pads:
                pads[n] = Pad(n)
                out.append(str(n))
        time.sleep(1.0)
        return "registered " + ",".join(out)
    if cmd == "unreg":
        out = []
        for n in targets(tok[1]):
            if n in pads:
                pads.pop(n).close()
                out.append(str(n))
        return "unregistered " + ",".join(out)
    if cmd == "wait":
        time.sleep(int(tok[1]) / 1000)
        return ""
    if cmd == "shot":
        return "shot " + adb_shot(tok[1])
    if cmd == "ui":
        return "ui " + adb_ui(tok[1])
    if cmd == "status":
        return f"pads={sorted(pads)} bots={sorted(bots)} focus_ok={focus_ok.is_set()}"
    if cmd == "bot":
        secs = float(tok[2])
        lockon = len(tok) < 4 or tok[3] != "nolock"
        bot_stop.clear()
        for n in targets(tok[1]):
            if n in pads and n not in bots:
                t = threading.Thread(target=bot, args=(n, secs, lockon), daemon=True)
                bots[n] = t
                t.start()
        return f"bots running {sorted(bots)} for {secs}s"
    if cmd == "botstop":
        bot_stop.set()
        for t in list(bots.values()):
            t.join(timeout=3)
        return "bots stopped"
    if cmd == "botwait":
        for t in list(bots.values()):
            t.join()
        return "bots done"
    # pad statement: <target> <verb> args...
    ns = targets(cmd)
    verb, args = tok[1], tok[2:]
    if len(ns) == 1:
        act(ns[0], verb, args)
    else:
        th = [threading.Thread(target=act, args=(n, verb, args)) for n in ns]
        for t in th:
            t.start()
        for t in th:
            t.join()
    return ""


class Handler(socketserver.StreamRequestHandler):
    def handle(self):
        line = self.rfile.readline().decode().strip()
        log(f"CMD {line}")
        out = []
        try:
            for stmt in line.split(";"):
                r = run_stmt(stmt.strip())
                if r:
                    out.append(r)
            if line.strip() == "quit":
                pass
        except Exception as e:  # noqa: BLE001
            out.append(f"ERROR {e!r}")
            log(f"ERROR {e!r}")
        self.wfile.write(("\n".join(out) + "\nOK\n").encode())


class Server(socketserver.ThreadingTCPServer):
    allow_reuse_address = True
    daemon_threads = True


if __name__ == "__main__":
    log("rtpadd start")
    threading.Thread(target=focus_watch, daemon=True).start()
    srv = Server(("127.0.0.1", PORT), Handler)
    try:
        srv.serve_forever()
    finally:
        for n in list(pads):
            pads.pop(n).close()
        log("rtpadd exit")
