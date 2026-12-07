"""LIVING-WORCESTER-2 external-monitor hardware verification, Pixel 10 Pro XL, 0.1.71-livingworcester.

Usage: python -I lw2_verify.py boss|map
  boss: Lobby -> BOSS SUITE (verifying Chashu Emperor @ Kelley Square) -> Susano Chicken + Crew ON, perfProfile=true, ~14s play + RamenPerf logcat.
  map:  Crew OFF -> New game -> opening (verifying Liquid-Glass HUD) -> solo wipe -> Geno -> Market exploring -> 12-area World Map -> HOME.
"""
import json, os, pathlib, re, subprocess as sp, sys, time

OUT_DIR = pathlib.Path(r"C:\Users\dalex\AndroidStudioProjects\Ramen Time\docs\validation\hardware\2026-12-07-living-worcester-2")
OUT_DIR.mkdir(parents=True, exist_ok=True)
adb = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
base = [adb, "-s", "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"]
pkg = "com.ramentime.game"
activity = pkg + "/.controllers.ControllerActivity"
MODE = sys.argv[1] if len(sys.argv) > 1 else "boss"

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
hid = sp.Popen(base + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, stdout=log, stderr=log)
def event(**v):
    hid.stdin.write((json.dumps(v) + "\n").encode("ascii")); hid.stdin.flush()
def report(b=0, x=0, y=0, mp=0, hat=HAT_NULL):
    event(id=1, command="report", report=[b, 0, x % 256, y % 256, mp | (hat << 4)])
def pad_right():
    report(hat=HAT_RIGHT); time.sleep(0.12); report(); time.sleep(0.35)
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
    report(0, 0, -110); time.sleep(0.25); report(); time.sleep(0.45)
    shot("b02-boss-suite-susano-selected.png")
    press(1, 0.15); time.sleep(1.5); guard()
    shot("b03-susano-crew-start.png")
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
    key_ext("KEYCODE_DPAD_DOWN", 2); key_ext("KEYCODE_ENTER", 1, 0.4)
    shot("m00-lobby-crew-off.png")
    key_ext("KEYCODE_DPAD_UP", 1); key_ext("KEYCODE_ENTER", 1, 0.9)
    key_ext("KEYCODE_DPAD_DOWN", 1, 0.25); key_ext("KEYCODE_DPAD_RIGHT", 2, 0.25); key_ext("KEYCODE_ENTER", 1, 2.5)
    if not game_running():
        key_ext("KEYCODE_DPAD_RIGHT", 1, 0.25); key_ext("KEYCODE_ENTER", 1, 2.5)
    if not game_running():
        shot("m-debug-dialog.png"); raise RuntimeError("New game did not open GameActivity")
    cmd("shell", "input", "-d", str(EXT), "tap", "960", "540"); time.sleep(0.5); guard()
    for _ in range(3):
        time.sleep(1.7); press(1); time.sleep(0.45)
    report(0, 110, 0); time.sleep(0.95); report(0, 0, -110); time.sleep(3.2); report(); time.sleep(0.6)
    report(0, 35, -110); time.sleep(3.2); report(); time.sleep(0.4); press(1); time.sleep(0.6)
    shot("m01-counter-liquid-glass.png")
    for _ in range(9):
        guard(); time.sleep(0.55); press(1); time.sleep(0.35)
    for i in range(30):
        guard(); time.sleep(0.8)
        if i == 15: shot("m02-opening-fight.png")
    shot("m03-geno-scene.png")
    press(1, 0.15); time.sleep(1.2)
    for k in range(4):
        shot(f"m04-post-geno-{k}.png"); press(1, 0.15); time.sleep(1.0)
    guard(); shot("m05-market-exploring.png")
    press_map(); time.sleep(0.8)
    shot("m06-world-map-open.png")
    for a in range(3):
        pad_right()
        shot(f"m07-map-dest-{a:02d}.png")
    press_map(); time.sleep(0.5); shot("m08-map-closed.png")
    logs = cmd("logcat", "-d", "-s", "RamenPerf:I", "RamenGfx:I", "RamenTime:I", "AndroidRuntime:E").decode(errors="replace")
    (OUT_DIR / "logcat-map-pass.txt").write_text(logs, encoding="utf-8")

try:
    event(id=1, command="register", name="LW2VerifyPad", vid=4660, pid=16386, bus="usb", descriptor=desc)
    time.sleep(2.5)
    if MODE == "boss": boss_pass()
    elif MODE == "map": map_pass()
    else: sys.exit(f"unknown mode {MODE}")
finally:
    try: report(); hid.stdin.close(); hid.wait(timeout=3)
    except Exception: hid.kill()
    log.close()
    try:
        cmd("shell", "am", "force-stop", pkg)
        cmd("shell", "input", "-d", str(EXT), "keyevent", "KEYCODE_HOME")
        cmd("shell", "input", "-d", "0", "keyevent", "KEYCODE_HOME")
    except Exception:
        pass
print(f"DONE {MODE}", flush=True)
