"""N-pad Boss Suite frame-pacing bench (1-12 virtual HID pads).

Same capture as ramen-wave2-bench.py (12 pads, 2026-12-06) with two changes:
  * pad count and output label are arguments, so 1- and 4-player runs use
    the identical method as the 12-player runs;
  * a focus guard: refuses to start unless the phone is awake, unlocked and
    showing the launcher or Ramen Time, and aborts (all pads neutral) the
    moment anything other than Ramen Time takes focus mid-run.
Usage: python -I ramen-npad-bench.py PADS LABEL
"""
import os, json, subprocess as sp, time, re, pathlib, sys, xml.etree.ElementTree as ET

N = int(sys.argv[1]); LABEL = sys.argv[2]
assert 1 <= N <= 12
adb = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
serial = "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"
base = [adb, "-s", serial]
pkg = "com.ramentime.game"
activity = pkg + "/.controllers.ControllerActivity"


def cmd(*args):
    return sp.check_output(base + list(args), timeout=15)


def focus():
    w = cmd("shell", "dumpsys", "window").decode(errors="replace")
    f = re.search(r"mCurrentFocus=Window\{\S+ \S+ ([^}]*)\}", w)
    awake = "mWakefulness=Awake" in cmd("shell", "dumpsys", "power").decode(errors="replace")
    return (f[1] if f else "null"), awake, "isKeyguardShowing=true" in w


cur, awake, locked = focus()
if not awake or locked or not (pkg in cur or "launcher" in cur.lower()):
    sys.exit(f"REFUSED: phone busy or locked (focus={cur} awake={awake} keyguard={locked})")
if cmd("shell", "ps", "-A").decode().count("atlas.test"):
    sys.exit("REFUSED: Atlas instrumentation is running")

out = pathlib.Path(r"C:\Users\Public\ramen-time-evidence") / time.strftime(f"{LABEL}-{N}pad-%Y%m%d-%H%M%S")
out.mkdir(parents=True)


def save(name, *args):
    data = cmd(*args)
    (out / name).write_bytes(data)
    return data.decode(errors="replace")


def ui(name):
    cmd("shell", "uiautomator", "dump", "/data/local/tmp/rt-npad-ui.xml")
    return ET.fromstring(save(name, "exec-out", "cat", "/data/local/tmp/rt-npad-ui.xml"))


def tap(root, label, name="lobby-scroll"):
    # In landscape the lobby ScrollView hides the lower buttons: scroll until
    # the label is on screen (portrait shows them all at once).
    for attempt in range(6):
        node = next((n for n in root.iter("node") if n.get("text") == label), None)
        if node is not None:
            x, y, xx, yy = map(int, re.findall(r"\d+", node.get("bounds")))
            cmd("shell", "input", "tap", str((x + xx) // 2), str((y + yy) // 2))
            return
        size = re.findall(r"\d+", next(root.iter("node")).get("bounds"))
        w, h = int(size[2]), int(size[3])
        cmd("shell", "input", "swipe", str(w // 2), str(h * 3 // 4), str(w // 2), str(h // 4), "400")
        time.sleep(.8)
        root = ui(f"{name}-{attempt}.xml")
    raise RuntimeError(f"{label!r} not found in the lobby")


desc = [5,1,9,5,161,1,5,9,25,1,41,16,21,0,37,1,117,1,149,16,129,2,5,1,9,48,9,49,21,129,37,127,117,8,149,2,129,2,192]


def event(**value):
    hid.stdin.write(json.dumps(value) + "\n")
    hid.stdin.flush()


def report(i, b=0, x=0, y=0):
    event(id=i, command="report", report=[b, 0, x % 256, y % 256])


def neutral():
    for i in range(1, N + 1):
        report(i)


def press(i, b):
    report(i, b); time.sleep(.10); report(i)


def guard():
    cur, awake, locked = focus()
    if pkg not in cur or not awake or locked:
        neutral()
        raise RuntimeError(f"ABORT: focus left Ramen Time ({cur}, awake={awake}, keyguard={locked})")


print(out, flush=True)
save("package.txt", "shell", "dumpsys", "package", pkg)
cmd("shell", "input", "keyevent", "HOME")
with (out / "hid.log").open("wb") as log:
    hid = sp.Popen(base + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, stdout=log, stderr=log, text=True)
    try:
        for i in range(1, N + 1):
            event(id=i, command="register", name=f"RT Benchmark Pad {i:02}", vid=4660, pid=16384 + i, bus="usb", descriptor=desc)
        time.sleep(3)
        nodes = save("input-nodes.txt", "shell", "getevent", "-p")
        if len(re.findall(r'name:\s+"RT Benchmark Pad \d+"', nodes)) != N:
            raise RuntimeError(f"{N} HID input nodes not present")
        cmd("shell", "am", "force-stop", pkg)
        cmd("shell", "am", "start", "-W", "-n", activity, "--ez", "perfProfile", "true")
        time.sleep(2)
        for i in range(1, N + 1):
            press(i, 1); time.sleep(.25)
        root = ui("lobby.xml")
        text = "".join(n.get("text", "") for n in root.iter("node"))
        if not all(f"Player {i}: Ready" in text for i in range(1, N + 1)):
            raise RuntimeError(f"{N} pads not ready in lobby")
        tap(root, "BOSS SUITE")
        time.sleep(5)
        save("suite.png", "exec-out", "screencap", "-p")

        def active():
            return save("activity.txt", "shell", "dumpsys", "activity", "activities").split("topResumedActivity=")[-1].splitlines()[0]
        if ".controllers.ControllerActivity" in active():
            tap(ui("lobby-retry.xml"), "BOSS SUITE")
            time.sleep(3)
        if ".controllers.GameActivity" not in active():
            raise RuntimeError("Boss Suite did not launch")
        save("boss-select.png", "exec-out", "screencap", "-p")
        pid = cmd("shell", "pidof", pkg).decode().strip()

        def run(label):
            guard()
            press(1, 1)
            time.sleep(2)
            trace_file = (out / f"{label}-frames.log").open("wb")
            trace = sp.Popen(base + ["logcat", "-T", "1", "-v", "brief", "-s", "RamenPerf:I", "RamenGpu:I", "RamenFrame:I", "RamenProfile:I"], stdout=trace_file)
            end = time.monotonic() + 55
            ticks = 0
            try:
                while time.monotonic() < end:
                    for i in range(1, N + 1):
                        report(i, 1 if ticks % 4 == 0 else 0, 45 if (i + ticks // 6) % 2 else -45, (-50 if (i // 2 + ticks // 6) % 2 else 50))
                    if ticks % 35 == 0:
                        guard()
                        prefix = f"{label}-{ticks:04}"
                        save(prefix + "-thermal.txt", "shell", "dumpsys", "thermalservice")
                        save(prefix + "-cpu.txt", "shell", "cat", "/proc/stat")
                        save(prefix + "-appcpu.txt", "shell", "cat", f"/proc/{pid}/stat")
                        save(prefix + "-battery.txt", "shell", "dumpsys", "battery")
                        save(prefix + "-screen.png", "exec-out", "screencap", "-p")
                    ticks += 1
                    time.sleep(.20)
            finally:
                neutral()
                trace.terminate(); trace.wait(); trace_file.close()
            print("capture done", label, flush=True)

        run("kettle")
        guard()
        cmd("shell", "input", "tap", "2223", "118")
        time.sleep(.65)

        def down(n):
            for _ in range(n):
                report(1, y=110); time.sleep(.18); report(1); time.sleep(.50)
        down(4)
        press(1, 1)
        time.sleep(.7)

        # Step to The Blizzard Broody by reading the selected "›" row; blind
        # counts drop presses (1-pad run 2026-12-06 21:34 landed on Chalk Comb).
        def selected(tag):
            text = "\n".join(n.get("text", "") for n in ui(f"select-{tag}.xml").iter("node"))
            rows = [l.strip() for l in text.splitlines() if l.strip().startswith("›")]
            return rows[0] if rows else ""
        for step in range(16):
            row = selected(step)
            if "Blizzard Broody" in row:
                break
            if not row:
                raise RuntimeError("Boss Suite selection row not readable")
            down(1)
        else:
            raise RuntimeError(f"could not reach The Blizzard Broody (last row: {row!r})")
        save("blizzard-select.png", "exec-out", "screencap", "-p")
        run("blizzard")
    finally:
        try:
            neutral()
        except Exception:
            pass
        hid.stdin.close()
        try:
            hid.wait(timeout=4)
        except sp.TimeoutExpired:
            hid.terminate()
        cmd("shell", "input", "keyevent", "HOME")
        cmd("shell", "rm", "-f", "/data/local/tmp/rt-npad-ui.xml")
        save("input-after.txt", "shell", "getevent", "-p")
