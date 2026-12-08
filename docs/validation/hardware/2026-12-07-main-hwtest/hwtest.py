"""Hardware stress test of GitHub main (0.1.73-main) on the Pixel 10 Pro XL, external HDMI monitor.

Usage: python -I hwtest.py soak|crew [seconds]
  soak: Lobby -> BOSS SUITE -> Susano Chicken (Crew ON, perfProfile) and keep fighting for N seconds
        (default 480). Every 60 s: thermal status, battery temp, PSS memory, game pid, screenshot.
        Then a lifecycle check: HOME on the external display, 8 s in the background, relaunch,
        confirm the same process resumed and is still drawing.
  crew: Crew ON -> New game -> opening dialogue -> opening Golden Chicken fight, standing still so the
        player is knocked down, with screenshots of the HUD (Theo/Wren, 600/600) and the crew revive.

Input is a virtual USB HID pad (hid -), not a human. Aborts if the game loses focus, the phone
locks or sleeps, thermal status reaches SEVERE (3), or battery temperature exceeds 45 C.
Report = [btn1-8, btn9-16, x, y, map | hat<<4] (hat 0-7, 15 = centred).
"""
import json, os, pathlib, re, subprocess as sp, sys, time

OUT_DIR = pathlib.Path(__file__).resolve().parent
adb = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
base = [adb, "-s", "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"]
pkg = "com.ramentime.game"
activity = pkg + "/.controllers.ControllerActivity"
MODE = sys.argv[1] if len(sys.argv) > 1 else "soak"
SOAK_S = int(sys.argv[2]) if len(sys.argv) > 2 else 480
MAX_BATT_C = 45.0

def cmd(*args, timeout=25):
    return sp.check_output(base + list(args), timeout=timeout)

def sh(*args):
    return cmd("shell", *args).decode(errors="replace")

def log(msg):
    line = time.strftime("%H:%M:%S ") + msg
    print(line, flush=True)
    with (OUT_DIR / f"run-{MODE}.log").open("a", encoding="utf-8") as f:
        f.write(line + "\n")

VIEWPORT = r"DisplayViewport\{type=EXTERNAL, valid=true, isActive=(\w+), displayId=(\d+), uniqueId='local:(\d+)'"
m = re.search(VIEWPORT, sh("dumpsys", "display"))
if m and m.group(1) != "true":   # HDMI display group asleep: wake that display, not a hard-coded id
    sp.call(base + ["shell", "input", "-d", m.group(2), "keyevent", "WAKEUP"]); time.sleep(2.5)
    m = re.search(VIEWPORT, sh("dumpsys", "display"))
if m and m.group(1) != "true":
    m = None
if not m:
    sys.exit("REFUSED: no active EXTERNAL display")
EXT, PHYS = int(m.group(2)), m.group(3)
VERSION = re.search(r"versionName=(\S+)", sh("dumpsys", "package", pkg)).group(1)
log(f"external displayId={EXT} phys={PHYS} version={VERSION}")

def focus_info():
    w = sh("dumpsys", "window")
    focuses = re.findall(r"mCurrentFocus=Window\{\S+ \S+ ([^}]*)\}", w)
    awake = "mWakefulness=Awake" in sh("dumpsys", "power")
    return focuses, awake, "isKeyguardShowing=true" in w

def game_pid():   # "" when the game is not running (pidof exits 1)
    return sp.run(base + ["shell", "pidof", pkg], capture_output=True, timeout=25).stdout.decode().strip()

def health():
    therm = sh("dumpsys", "thermalservice")
    status = int(re.search(r"Thermal Status: (\d+)", therm).group(1))
    skin = [round(float(v), 1) for v in re.findall(r"Temperature\{mValue=([\d.]+), mType=3, mName=VIRTUAL-SKIN", therm)]
    batt = int(re.search(r"temperature: (\d+)", sh("dumpsys", "battery")).group(1)) / 10
    level = int(re.search(r"level: (\d+)", sh("dumpsys", "battery")).group(1))
    mem = sh("dumpsys", "meminfo", pkg)
    pss = re.search(r"TOTAL PSS:\s+(\d+)", mem) or re.search(r"TOTAL\s+(\d+)", mem)
    pid = game_pid()
    return {"thermal_status": status, "skin_c": skin, "batt_c": batt,
            "batt_level": level, "pss_kb": int(pss.group(1)) if pss else None, "pid": pid}

def shot(name):
    data = cmd("exec-out", "screencap", "-d", PHYS, "-p")
    i = data.find(b"\x89PNG\r\n\x1a\n")
    (OUT_DIR / name).write_bytes(data[i:] if i > 0 else data)
    log("  shot " + name)

def key_ext(code, n=1, delay=0.22):
    for _ in range(n):
        sh("input", "-d", str(EXT), "keyevent", code); time.sleep(delay)

def game_running():
    return ".controllers.GameActivity" in sh("dumpsys", "activity", "activities")

desc = [5,1,9,5,161,1,5,9,25,1,41,16,21,0,37,1,117,1,149,16,129,2,5,1,9,48,9,49,21,129,37,127,117,8,149,2,129,2,192,
        5,1,9,4,161,1,5,9,25,1,41,1,21,0,37,1,117,1,149,1,129,2,117,3,149,1,129,3,
        5,1,9,57,21,0,37,7,117,4,149,1,129,66,192]
HAT_NULL = 15

hidlog = (OUT_DIR / f"hid-{MODE}.log").open("wb")
hid = sp.Popen(base + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, stdout=hidlog, stderr=hidlog, text=True)
def event(**v):
    hid.stdin.write(json.dumps(v) + "\n"); hid.stdin.flush()
def report(b=0, x=0, y=0, mp=0, hat=HAT_NULL):
    event(id=1, command="report", report=[b, 0, x % 256, y % 256, mp | (hat << 4)])
def press(b, dur=0.12):
    report(b); time.sleep(dur); report(0); time.sleep(0.18)
def guard():
    f, aw, lk = focus_info()
    if not aw or lk or not any(pkg in x for x in f):
        report(); raise RuntimeError(f"ABORT: lost focus focuses={f} awake={aw} locked={lk}")

def check_heat(h):
    if h["thermal_status"] >= 3 or h["batt_c"] > MAX_BATT_C:
        report(); raise RuntimeError(f"ABORT: heat limit {h}")

def launch_lobby(perf=False):
    cmd("logcat", "-c")
    cmd("shell", "am", "force-stop", pkg)
    a = ["shell", "am", "start", "-W", "--display", str(EXT), "-n", activity]
    if perf: a += ["--ez", "perfProfile", "true"]
    cmd(*a); time.sleep(2.2)
    sh("input", "-d", str(EXT), "tap", "100", "40"); time.sleep(0.4)
    guard(); press(1); time.sleep(0.6)

STREAMS = []
LOG_TAGS = ["RamenPerf:I", "RamenGfx:I", "RamenTime:I", "AndroidRuntime:E", "libc:F", "DEBUG:F", "*:S"]

def start_stream(name):
    """Stream filtered logcat to a file for the whole pass (the ring buffer only holds ~15 s here)."""
    cmd("logcat", "-c")
    f = (OUT_DIR / name).open("wb")
    STREAMS.append((sp.Popen(base + ["logcat", "-v", "time", *LOG_TAGS], stdout=f, stderr=sp.STDOUT), f))
    return STREAMS[-1]

def stop_stream(stream):
    proc, f = stream
    if f.closed: return
    proc.terminate()
    try: proc.wait(timeout=5)
    except sp.TimeoutExpired: proc.kill()
    f.close()
    log(f"logcat {pathlib.Path(f.name).name}: {pathlib.Path(f.name).stat().st_size} bytes")

def soak_pass():
    h0 = health(); log("health start " + json.dumps(h0)); check_heat(h0)
    launch_lobby(perf=True)
    shot("s00-lobby.png")
    key_ext("KEYCODE_DPAD_DOWN", 5); key_ext("KEYCODE_ENTER", 1, 2.4)
    if not game_running():
        shot("s-debug-lobby.png"); raise RuntimeError("Boss Suite did not open GameActivity")
    sh("input", "-d", str(EXT), "tap", "960", "540"); time.sleep(0.6); guard()
    report(0, 0, -110); time.sleep(0.25); report(); time.sleep(0.45)   # wrap row 0 -> last row (Susano)
    shot("s01-susano-selected.png")
    press(1, 0.15); time.sleep(1.5); guard()
    shot("s02-fight-start.png")
    stream = start_stream("logcat-soak.txt")
    pid0 = game_pid()
    samples = [dict(h0, t=0)]
    t0 = time.monotonic(); tick = 0; next_sample = 60
    while (el := time.monotonic() - t0) < SOAK_S:
        if tick % 8 == 0: guard()
        btn = 1 if tick % 3 == 0 else (2 if tick % 11 == 0 else 0)
        report(btn, 75 if (tick // 6) % 2 == 0 else -75, -35 if (tick // 9) % 2 == 0 else 35)
        time.sleep(0.25); tick += 1
        if el >= next_sample:
            h = health(); h["t"] = round(el); samples.append(h); log("health " + json.dumps(h))
            if h["pid"] != pid0: raise RuntimeError(f"ABORT: game process changed {pid0} -> {h['pid']}")
            check_heat(h)
            shot(f"s03-soak-{int(next_sample):04d}s.png"); next_sample += 60
    report(); shot("s04-soak-end.png")
    # Lifecycle: background on the external display, then bring the same task back.
    log("lifecycle: HOME")
    key_ext("KEYCODE_HOME", 1, 8.0)
    alive = game_pid()
    log(f"after HOME: pid={alive!r} (was {pid0})")
    # GameActivity is not exported: resume the existing task through the launcher intent.
    cmd("shell", "am", "start", "-W", "--display", str(EXT), "-a", "android.intent.action.MAIN",
        "-c", "android.intent.category.LAUNCHER", "-n", activity)
    time.sleep(3.0)
    sh("input", "-d", str(EXT), "tap", "960", "540"); time.sleep(0.5)
    resumed = game_pid()
    log(f"after relaunch: pid={resumed!r} game_running={game_running()}")
    for t in range(40):   # 10 s of input after resume
        report(1 if t % 3 == 0 else 0, 75 if (t // 6) % 2 == 0 else -75, 0); time.sleep(0.25)
    report(); shot("s05-after-resume.png")
    stop_stream(stream)
    h1 = health(); h1["t"] = "end"; samples.append(h1); log("health end " + json.dumps(h1))
    (OUT_DIR / "soak-samples.json").write_text(json.dumps({"pid_fight": pid0, "pid_after_home": alive,
        "pid_after_resume": resumed, "samples": samples}, indent=1), encoding="utf-8")

def crew_pass():
    launch_lobby()
    stream = start_stream("logcat-crew.txt")
    shot("c00-lobby.png")   # Crew checkbox should read checked (default ON)
    key_ext("KEYCODE_DPAD_DOWN", 1); key_ext("KEYCODE_ENTER", 1, 0.9)     # New game -> confirm dialog
    key_ext("KEYCODE_DPAD_DOWN", 1, 0.25); key_ext("KEYCODE_DPAD_RIGHT", 2, 0.25); key_ext("KEYCODE_ENTER", 1, 2.5)
    if not game_running():
        key_ext("KEYCODE_DPAD_RIGHT", 1, 0.25); key_ext("KEYCODE_ENTER", 1, 2.5)
    if not game_running():
        shot("c-debug-dialog.png"); raise RuntimeError("New game did not open GameActivity")
    sh("input", "-d", str(EXT), "tap", "960", "540"); time.sleep(0.5); guard()
    for _ in range(3):
        time.sleep(1.7); press(1); time.sleep(0.45)
    shot("c01-outside-market.png")
    report(0, 110, 0); time.sleep(0.95); report(0, 0, -110); time.sleep(3.2); report(); time.sleep(0.6)
    report(0, 35, -110); time.sleep(3.2); report(); time.sleep(0.4); press(1); time.sleep(0.6)
    for k in range(9):
        guard(); time.sleep(0.55)
        if k in (0, 3): shot(f"c02-counter-line-{k}.png")
        press(1); time.sleep(0.35)
    # Stand still through the entrance and the fight: the crew should revive the downed player.
    for i in range(36):
        guard(); time.sleep(1.0)
        if i % 4 == 0: shot(f"c03-opening-fight-{i:02d}.png")
    stop_stream(stream)


def events_dump(name):
    ev = cmd("logcat", "-d", "-b", "events", "-v", "time", timeout=60).decode(errors="replace")
    keep = [l for l in ev.splitlines() if re.search(r"wm_(create|destroy|restart|resume|pause|stop|relaunch|set_resumed|finish|task_moved|new_intent)|am_proc", l) and ("ramentime" in l or "am_proc" in l)]
    (OUT_DIR / name).write_text(chr(10).join(keep), encoding="utf-8")
    log(f"events {name}: {len(keep)} lines")
    for l in keep[-14:]: log("   " + l[:220])

def stack():
    acts = sh("dumpsys", "activity", "activities")
    return [l.strip()[:160] for l in acts.splitlines() if "ramentime" in l and ("Hist" in l or "topResumedActivity" in l)]

def start_susano(perf=True):
    launch_lobby(perf=perf)
    key_ext("KEYCODE_DPAD_DOWN", 5); key_ext("KEYCODE_ENTER", 1, 2.4)
    if not game_running():
        raise RuntimeError("Boss Suite did not open GameActivity")
    sh("input", "-d", str(EXT), "tap", "960", "540"); time.sleep(0.6); guard()
    report(0, 0, -110); time.sleep(0.25); report(); time.sleep(0.45)
    press(1, 0.15); time.sleep(1.5); guard()
    for t in range(60):   # 15 s of fighting
        report(1 if t % 3 == 0 else 0, 75 if (t // 6) % 2 == 0 else -75, 0); time.sleep(0.25)
    report()

def resume_pass():
    for how in ("launcher-intent", "taskbar-tap"):
        log(f"=== resume via {how}")
        start_susano()
        shot(f"r-{how}-0-before-home.png")
        log("stack before: " + json.dumps(stack()))
        cmd("logcat", "-b", "events", "-c")
        pid0 = game_pid()
        key_ext("KEYCODE_HOME", 1, 6.0)
        log("stack at home: " + json.dumps(stack()))
        if how == "launcher-intent":
            cmd("shell", "am", "start", "-W", "--display", str(EXT), "-a", "android.intent.action.MAIN",
                "-c", "android.intent.category.LAUNCHER", "-n", activity)
        else:   # the RT_2 icon in the external display's taskbar (bottom centre), as a person would
            sh("input", "-d", str(EXT), "tap", "1077", "1060")
        time.sleep(3.0)
        shot(f"r-{how}-1-after-resume.png")   # no input sent after resume
        log(f"pid {pid0} -> {game_pid()}; stack after: " + json.dumps(stack()))
        events_dump(f"events-{how}.txt")
        cmd("shell", "am", "force-stop", pkg); time.sleep(1.0)


def window_pass():
    for how in ("minimize-restore", "maximize"):
        log(f"=== window action: {how}")
        start_susano()
        shot(f"w-{how}-0-before.png")
        cmd("logcat", "-b", "events", "-c")
        pid0 = game_pid()
        if how == "minimize-restore":
            sh("input", "-d", str(EXT), "tap", "1550", "130"); time.sleep(10.0)   # caption-bar minimize
            log("stack minimized: " + json.dumps(stack()))
            shot(f"w-{how}-1-minimized.png")
            sh("input", "-d", str(EXT), "tap", "1077", "1060")                     # taskbar icon
        else:
            sh("input", "-d", str(EXT), "tap", "1589", "130")                      # caption-bar maximize
        time.sleep(3.0)
        shot(f"w-{how}-2-after.png")   # no pad input after the action
        log(f"pid {pid0} -> {game_pid()}; stack after: " + json.dumps(stack()))
        events_dump(f"events-{how}.txt")
        cmd("shell", "am", "force-stop", pkg); time.sleep(1.0)

try:
    event(id=1, command="register", name="RT HW Pad", vid=4660, pid=16386, bus="usb", descriptor=desc)
    time.sleep(2.5)
    {"soak": soak_pass, "crew": crew_pass, "resume": resume_pass, "window": window_pass}[MODE]()
    log("DONE " + MODE)
finally:
    try: report()
    except Exception: pass
    for st in STREAMS: stop_stream(st)
    hid.stdin.close(); hid.wait(timeout=5)
    sp.call(base + ["shell", "am", "force-stop", pkg])
    sp.call(base + ["shell", "input", "-d", str(EXT), "keyevent", "HOME"])
    sp.call(base + ["shell", "input", "keyevent", "HOME"])
