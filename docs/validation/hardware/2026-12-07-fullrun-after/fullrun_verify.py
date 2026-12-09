"""FULL-RUN-1 Batch F external-monitor verification, Pixel 10 Pro XL, 0.1.70-fullrun.

Usage: python -I fullrun_verify.py boss|map [--chaos PROFILE --seed N]
  boss: Lobby -> BOSS SUITE -> Susano Chicken with Crew ON, perfProfile on, ~14 s of play + logcat.
  map:  Crew OFF -> New game -> opening -> solo wipe -> Geno -> Market exploring -> Map (BUTTON_1)
        -> cycle the destination through all 12 areas, one screenshot each.
  --chaos JITTER|STORM|CHURN --seed N: run the boss fight (boss pass) or
        the pre-map movement (map pass) on the seeded ramen_chaos.py event
        stream instead of the fixed inputs. The profile and seed print
        and are logged to chaos-<mode>.json; the 12-step map cycling stays
        deterministic in every mode.

The virtual pad is a USB HID gamepad (16 buttons + X/Y) with a second Joystick
collection holding one button: Linux maps it to BTN_JOYSTICK (0x120), which
Generic.kl maps to KEYCODE_BUTTON_1, the default "Map" binding
(Controllers.DEFAULT_KEYS). Report = [btn1-8, btn9-16, x, y, map | hat<<4] (hat 0-7, 15 = centred).
"""
import json, os, pathlib, re, subprocess as sp, sys, time

OUT_DIR = pathlib.Path(r"C:\Users\PS5Killer\AndroidStudioProjects\Ramen-Time-play-solo\docs\validation\hardware\2026-12-07-fullrun-after")
OUT_DIR.mkdir(parents=True, exist_ok=True)
adb = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
base = [adb, "-s", "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"]
pkg = "com.ramentime.game"
activity = pkg + "/.controllers.ControllerActivity"
MODE = sys.argv[1] if len(sys.argv) > 1 else "boss"
CHAOS_PROFILE = None
CHAOS_SEED = 20261207
_args = sys.argv[2:]
_i = 0
while _i < len(_args):
    if _args[_i] == "--chaos" and _i + 1 < len(_args):
        CHAOS_PROFILE = _args[_i + 1].upper(); _i += 2
    elif _args[_i] == "--seed" and _i + 1 < len(_args):
        CHAOS_SEED = int(_args[_i + 1]); _i += 2
    else:
        _i += 1
CHAOS_EVENTS = []
if CHAOS_PROFILE:
    if CHAOS_PROFILE not in ("JITTER", "STORM", "CHURN"):
        sys.exit("REFUSED: unknown chaos profile %r" % CHAOS_PROFILE)
    sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent.parent / "2026-12-06-boss-suite-pixel" / "tools"))
    import ramen_chaos
    CHAOS_EVENTS = ramen_chaos.chaos_events(CHAOS_PROFILE, CHAOS_SEED, 120)
    print(ramen_chaos.describe(CHAOS_PROFILE, CHAOS_SEED, 120), flush=True)
    (OUT_DIR / ("chaos-%s.json" % MODE)).write_text(json.dumps(
        {"profile": CHAOS_PROFILE, "seed": CHAOS_SEED, "events": CHAOS_EVENTS}, indent=1))

def cmd(*args, timeout=25):
    return sp.check_output(base + list(args), timeout=timeout)

disp = cmd("shell", "dumpsys", "display").decode(errors="replace")
m = re.search(r"DisplayViewport\{type=EXTERNAL, valid=true, isActive=true, displayId=(\d+), uniqueId='local:(\d+)'", disp)
if not m:
    sys.exit("REFUSED: no active EXTERNAL display")
EXT, PHYS = int(m.group(1)), m.group(2)
print(f"external displayId={EXT} phys={PHYS}", flush=True)

def focus_info():
    w = cmd("shell", "dumpsys", "window").decode(errors="replace")
    focuses = re.findall(r"mCurrentFocus=Window\{\S+ \S+ ([^}]*)\}", w)
    awake = "mWakefulness=Awake" in cmd("shell", "dumpsys", "power").decode(errors="replace")
    return focuses, awake, "isKeyguardShowing=true" in w

def shot(name):
    data = cmd("exec-out", "screencap", "-d", PHYS, "-p")
    i = data.find(b"\x89PNG\r\n\x1a\n")
    (OUT_DIR / name).write_bytes(data[i:] if i > 0 else data)
    print("  shot", name, flush=True)

def key_ext(code, n=1, delay=0.22):
    for _ in range(n):
        cmd("shell", "input", "-d", str(EXT), "keyevent", code); time.sleep(delay)

def game_running():
    return ".controllers.GameActivity" in cmd("shell", "dumpsys", "activity", "activities").decode(errors="replace")

desc = [5,1,9,5,161,1,5,9,25,1,41,16,21,0,37,1,117,1,149,16,129,2,5,1,9,48,9,49,21,129,37,127,117,8,149,2,129,2,192,
        5,1,9,4,161,1,5,9,25,1,41,1,21,0,37,1,117,1,149,1,129,2,117,3,149,1,129,3,
        5,1,9,57,21,0,37,7,117,4,149,1,129,66,192]
HAT_NULL, HAT_RIGHT = 15, 2

log = (OUT_DIR / f"hid-{MODE}.log").open("wb")
hid = sp.Popen(base + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, stdout=log, stderr=log, text=True)
def event(**v):
    hid.stdin.write(json.dumps(v) + "\n"); hid.stdin.flush()
def report(b=0, x=0, y=0, mp=0, hat=HAT_NULL):
    event(id=1, command="report", report=[b, 0, x % 256, y % 256, mp | (hat << 4)])
def pad_right():
    report(hat=HAT_RIGHT); time.sleep(0.12); report(); time.sleep(0.4)
def press(b, dur=0.12):
    report(b); time.sleep(dur); report(0); time.sleep(0.18)
def press_map():
    report(mp=1); time.sleep(0.12); report(); time.sleep(0.25)
def guard():
    f, aw, lk = focus_info()
    if not aw or lk or not any(pkg in x for x in f):
        report(); raise RuntimeError(f"ABORT: lost focus focuses={f} awake={aw} locked={lk}")

def launch_lobby(perf=False):
    cmd("logcat", "-c")
    cmd("shell", "am", "force-stop", pkg)
    a = ["shell", "am", "start", "-W", "--display", str(EXT), "-n", activity]
    if perf: a += ["--ez", "perfProfile", "true"]
    cmd(*a); time.sleep(2.2)
    cmd("shell", "input", "-d", str(EXT), "tap", "100", "40"); time.sleep(0.4)
    guard(); press(1); time.sleep(0.6)

def boss_pass():
    launch_lobby(perf=True)
    shot("b00-lobby.png")
    key_ext("KEYCODE_DPAD_DOWN", 5); key_ext("KEYCODE_ENTER", 1, 2.4)
    if not game_running():
        shot("b-debug-lobby.png"); raise RuntimeError("Boss Suite did not open GameActivity")
    cmd("shell", "input", "-d", str(EXT), "tap", "960", "540"); time.sleep(0.6); guard()
    shot("b01-boss-suite-select.png")
    report(0, 0, -110); time.sleep(0.25); report(); time.sleep(0.45)   # wrap row 0 -> last row
    shot("b02-boss-suite-susano-selected.png")
    press(1, 0.15); time.sleep(1.5); guard()
    shot("b03-susano-crew-start.png")
    if CHAOS_PROFILE:
        _pad1 = [e for e in CHAOS_EVENTS if e["pad"] == 1]
        for t in range(56):
            guard()
            ev = _pad1[t % len(_pad1)]
            if ev.get("dropped") or ev.get("connect") is False:
                report()
            else:
                report(ev["buttons"], ev["x"], ev["y"], ev["map"], ev["hat"])
            time.sleep(0.25)
            if t == 28: shot("b04-susano-crew-mid.png")
    else:
        for t in range(56):
            guard()
            btn = 1 if t % 3 == 0 else (2 if t % 11 == 0 else 0)
            report(btn, 75 if (t // 6) % 2 == 0 else -75, -35 if (t // 9) % 2 == 0 else 35)
            time.sleep(0.25)
            if t == 28: shot("b04-susano-crew-mid.png")
    report(); shot("b05-susano-crew-late.png")
    logs = cmd("logcat", "-d", "-s", "RamenPerf:I", "RamenGfx:I", "RamenTime:I", "AndroidRuntime:E").decode(errors="replace")
    (OUT_DIR / "logcat-susano-crew.txt").write_text(logs, encoding="utf-8")
    print(f"logcat {len(logs)} bytes", flush=True)

def map_pass():
    launch_lobby()
    key_ext("KEYCODE_DPAD_DOWN", 2); key_ext("KEYCODE_ENTER", 1, 0.4)   # Crew checkbox -> OFF
    shot("m00-lobby-crew-off.png")
    key_ext("KEYCODE_DPAD_UP", 1); key_ext("KEYCODE_ENTER", 1, 0.9)     # New game -> confirm dialog
    key_ext("KEYCODE_DPAD_DOWN", 1, 0.25); key_ext("KEYCODE_DPAD_RIGHT", 2, 0.25); key_ext("KEYCODE_ENTER", 1, 2.5)
    if not game_running():
        key_ext("KEYCODE_DPAD_RIGHT", 1, 0.25); key_ext("KEYCODE_ENTER", 1, 2.5)
    if not game_running():
        shot("m-debug-dialog.png"); raise RuntimeError("New game did not open GameActivity")
    cmd("shell", "input", "-d", str(EXT), "tap", "960", "540"); time.sleep(0.5); guard()
    for _ in range(3):
        time.sleep(1.7); press(1); time.sleep(0.45)
    if CHAOS_PROFILE:
        # Chaos applies to the movement phase only: the destination
        # cycling below stays deterministic (twelve pad_right presses).
        _pad1 = [e for e in CHAOS_EVENTS if e["pad"] == 1]
        for i in range(28):
            ev = _pad1[i % len(_pad1)]
            if ev.get("dropped") or ev.get("connect") is False:
                report()
            else:
                report(ev["buttons"], ev["x"], ev["y"], ev["map"], ev["hat"])
            time.sleep(0.25)
        report(); time.sleep(0.4); press(1); time.sleep(0.6)
    else:
        report(0, 110, 0); time.sleep(0.95); report(0, 0, -110); time.sleep(3.2); report(); time.sleep(0.6)
        report(0, 35, -110); time.sleep(3.2); report(); time.sleep(0.4); press(1); time.sleep(0.6)
    for _ in range(9):
        guard(); time.sleep(0.55); press(1); time.sleep(0.35)
    shot("m01-after-opening-dialogue.png")
    # Stand still: entrance + solo wipe, then the Geno scene.
    for i in range(30):
        guard(); time.sleep(0.8)
        if i == 15: shot("m02-opening-fight.png")
    shot("m03-geno-scene.png")
    press(1, 0.15); time.sleep(1.2)
    for k in range(4):   # page through any remaining Geno / recovery text
        shot(f"m04-post-geno-{k}.png"); press(1, 0.15); time.sleep(1.0)
    guard(); shot("m05-market-exploring.png")
    press_map(); time.sleep(0.8)
    shot("m06-world-map-open.png")
    for a in range(12):
        pad_right()   # destination cycles (mapDest+1)%12, owner pad only
        shot(f"m07-map-dest-{a:02d}.png")
    press_map(); time.sleep(0.5); shot("m08-map-closed.png")

try:
    event(id=1, command="register", name="RT Solo Pad 02", vid=4660, pid=16386, bus="usb", descriptor=desc)
    time.sleep(2.5)
    boss_pass() if MODE == "boss" else map_pass()
finally:
    try: report()
    except Exception: pass
    hid.stdin.close(); hid.wait(timeout=5)
    cmd("shell", "am", "force-stop", pkg)
    cmd("shell", "input", "-d", str(EXT), "keyevent", "HOME")
    cmd("shell", "input", "keyevent", "HOME")
print("DONE", MODE, flush=True)
