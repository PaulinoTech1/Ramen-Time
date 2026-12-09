"""Vulkan-primary hardware test (0.1.80-vulkan-49a8518) on the Pixel 10 Pro XL, external HDMI monitor.

Usage: python -I hwtest.py all|vk-suite|gl-suite|vk-campaign|gl-campaign|vk-lifecycle [seconds]

Records system usage only (no temperatures; the phone is charged and actively cooled):
  every 5 s   system CPU busy % (all cores and per core), game-process CPU %, CPU cluster clocks,
              GPU clock and GPU frequency residency (devfreq trans_stat), game threads
  every 20 s  game memory (dumpsys meminfo: PSS, native heap, graphics)
  per phase   SurfaceFlinger timestats for the game layer (presented fps, missed/janky frames)
              and the game's own RamenPerf frame-timing windows (perfProfile)

Input is a virtual USB HID pad (hid -), not a human. Backend A/B uses debug.ramen.vulkan_backend:
cleared (empty) = the new default (Vulkan), 0 = forced OpenGL ES. Aborts if the game loses focus,
the phone sleeps or locks, or thermal status reaches SEVERE (a safety stop, not a measurement).
"""
import json, os, pathlib, re, statistics, subprocess as sp, sys, threading, time

OUT = pathlib.Path(__file__).resolve().parent
adb = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
base = [adb, "-s", "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"]
pkg = "com.ramentime.game"
lobby = pkg + "/.controllers.ControllerActivity"
MODE = sys.argv[1] if len(sys.argv) > 1 else "all"
SUITE_S = int(sys.argv[2]) if len(sys.argv) > 2 else 300
CAMPAIGN_S = 150
SAMPLE_S = 5.0
GPU = "/sys/class/devfreq/34f00000.gpu0"

def cmd(*a, timeout=30):
    return sp.check_output(base + list(a), timeout=timeout)

def sh(*a, timeout=30):
    return cmd("shell", *a, timeout=timeout).decode(errors="replace")

def log(msg):
    line = time.strftime("%H:%M:%S ") + msg
    print(line, flush=True)
    with (OUT / "run.log").open("a", encoding="utf-8") as f:
        f.write(line + "\n")

VIEWPORT = r"DisplayViewport\{type=EXTERNAL, valid=true, isActive=(\w+), displayId=(\d+), uniqueId='local:(\d+)'"
m = re.search(VIEWPORT, sh("dumpsys", "display"))
if m and m.group(1) != "true":
    sp.call(base + ["shell", "input", "-d", m.group(2), "keyevent", "WAKEUP"]); time.sleep(2.5)
    m = re.search(VIEWPORT, sh("dumpsys", "display"))
if not m or m.group(1) != "true":
    sys.exit("REFUSED: no active EXTERNAL display")
EXT, PHYS = int(m.group(2)), m.group(3)
VERSION = re.search(r"versionName=(\S+)", sh("dumpsys", "package", pkg)).group(1)
log(f"external displayId={EXT} phys={PHYS} version={VERSION}")

# ---------------------------------------------------------------- input (virtual HID pad)
desc = [5,1,9,5,161,1,5,9,25,1,41,16,21,0,37,1,117,1,149,16,129,2,5,1,9,48,9,49,21,129,37,127,117,8,149,2,129,2,192,
        5,1,9,4,161,1,5,9,25,1,41,1,21,0,37,1,117,1,149,1,129,2,117,3,149,1,129,3,
        5,1,9,57,21,0,37,7,117,4,149,1,129,66,192]
HAT_NULL = 15
hidlog = (OUT / "hid.log").open("wb")
hid = sp.Popen(base + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, stdout=hidlog, stderr=hidlog, text=True)
def event(**v):
    hid.stdin.write(json.dumps(v) + "\n"); hid.stdin.flush()
def report(b=0, x=0, y=0, mp=0, hat=HAT_NULL):
    event(id=1, command="report", report=[b, 0, x % 256, y % 256, mp | (hat << 4)])
def press(b, dur=0.12):
    report(b); time.sleep(dur); report(0); time.sleep(0.18)
def key(code, n=1, delay=0.25):
    for _ in range(n):
        sh("input", "-d", str(EXT), "keyevent", code); time.sleep(delay)

def game_pid():
    return sp.run(base + ["shell", "pidof", pkg], capture_output=True, timeout=30).stdout.decode().strip()

def guard():
    w = sh("dumpsys", "window")
    focuses = re.findall(r"mCurrentFocus=Window\{\S+ \S+ ([^}]*)\}", w)
    awake = "mWakefulness=Awake" in sh("dumpsys", "power")
    if not awake or "isKeyguardShowing=true" in w or not any(pkg in f for f in focuses):
        report(); raise RuntimeError(f"ABORT: lost focus focuses={focuses} awake={awake}")
    status = int(re.search(r"Thermal Status: (\d+)", sh("dumpsys", "thermalservice")).group(1))
    if status >= 3:
        report(); raise RuntimeError(f"ABORT: thermal status {status} (safety stop)")

def shot(name):
    data = cmd("exec-out", "screencap", "-d", PHYS, "-p")
    i = data.find(b"\x89PNG\r\n\x1a\n")
    (OUT / name).write_bytes(data[i:] if i > 0 else data)
    log("  shot " + name)

def game_running():
    return ".controllers.GameActivity" in sh("dumpsys", "activity", "activities")

# ---------------------------------------------------------------- system usage sampler
def parse_trans(text):
    res = {}
    for line in text.splitlines():
        mm = re.match(r"\s*\*?\s*(\d+):\s+(.*)", line)
        if mm:
            nums = mm.group(2).split()
            if nums: res[int(mm.group(1))] = int(nums[-1])
    return res

def cpu_lines(text):
    out = {}
    for line in text.splitlines():
        if line.startswith("cpu"):
            p = line.split(); v = list(map(int, p[1:8]))
            idle = v[3] + v[4]
            out[p[0]] = (sum(v), idle)
    return out

class Sampler(threading.Thread):
    def __init__(self, phase, pid):
        super().__init__(daemon=True)
        self.phase, self.pid, self.stop_ev = phase, pid, threading.Event()
        self.samples, self.mem, self.threads, self.errors = [], [], [], 0

    def raw(self):
        script = (f"cat /proc/stat; echo @@; cat /proc/{self.pid}/stat; echo @@; "
                  "for p in /sys/devices/system/cpu/cpufreq/policy*; do echo ${p##*/} $(cat $p/scaling_cur_freq); done; echo @@; "
                  f"cat {GPU}/cur_freq; echo @@; cat {GPU}/trans_stat")
        return sh(script).split("@@")

    def run(self):
        prev = None; t0 = time.monotonic(); n = 0
        clk = 100.0   # USER_HZ
        while not self.stop_ev.is_set():
            try:
                tw = time.monotonic(); parts = self.raw()
                cpus = cpu_lines(parts[0])
                ps = parts[1].split(")")[-1].split()
                proc = int(ps[11]) + int(ps[12]); nthreads = int(ps[17])
                freqs = dict(l.split() for l in parts[2].strip().splitlines())
                gpu_now = int(parts[3].strip()); trans = parse_trans(parts[4])
                if prev:
                    dt = tw - prev["t"]
                    busy = {k: round(100.0 * (1 - (v[1] - prev["cpus"][k][1]) / max(1, v[0] - prev["cpus"][k][0])), 1)
                            for k, v in cpus.items() if k in prev["cpus"]}
                    dres = {f: trans.get(f, 0) - prev["trans"].get(f, 0) for f in trans}
                    tot = sum(max(0, v) for v in dres.values())
                    gpu_avg = round(sum(f * max(0, v) for f, v in dres.items()) / tot / 1e6) if tot else None
                    top_f = max(trans) if trans else 0
                    self.samples.append({
                        "t": round(tw - t0, 1),
                        "sys_cpu_pct": busy.get("cpu"),
                        "core_pct": [busy.get(f"cpu{i}") for i in range(8)],
                        "game_cpu_pct_of_one_core": round(100.0 * (proc - prev["proc"]) / clk / dt, 1),
                        "game_threads": nthreads,
                        "cpu_mhz": {k: int(v) // 1000 for k, v in freqs.items()},
                        "gpu_mhz_now": gpu_now // 1_000_000,
                        "gpu_mhz_avg": gpu_avg,
                        "gpu_pct_time_at_max": round(100.0 * max(0, dres.get(top_f, 0)) / tot, 1) if tot else None,
                    })
                prev = {"t": tw, "cpus": cpus, "proc": proc, "trans": trans}
                if n % 4 == 0: self.mem.append(dict(t=round(tw - t0, 1), **meminfo()))
                if n % 12 == 6: self.threads.append({"t": round(tw - t0, 1), "top": top_threads(self.pid)})
                n += 1
            except Exception as e:   # a missed sample is recorded, not fatal
                self.errors += 1
                if self.errors < 5: log(f"  sampler error: {e!r}")
            self.stop_ev.wait(max(0.0, SAMPLE_S - (time.monotonic() - tw)))

def meminfo():
    t = sh("dumpsys", "meminfo", pkg)
    def row(label):
        mm = re.search(r"^\s*" + re.escape(label) + r"\s+(\d+)", t, re.M)
        return int(mm.group(1)) if mm else None
    tp = re.search(r"TOTAL PSS:\s+(\d+)", t); tr = re.search(r"TOTAL RSS:\s+(\d+)", t)
    return {"pss_kb": int(tp.group(1)) if tp else None, "rss_kb": int(tr.group(1)) if tr else None,
            "native_heap_kb": row("Native Heap"), "graphics_kb": row("Graphics:"),
            "gl_mtrack_kb": row("GL mtrack"), "egl_mtrack_kb": row("EGL mtrack"), "gfx_dev_kb": row("Gfx dev")}

def top_threads(pid):
    t = sh("top", "-H", "-b", "-n", "1", "-d", "1", "-p", str(pid), "-o", "TID,%CPU,CMD")
    rows = []
    for line in t.splitlines():
        p = line.split(None, 2)
        if len(p) == 3 and p[0].isdigit():
            try: rows.append((float(p[1]), p[2].strip()))
            except ValueError: pass
    rows.sort(reverse=True)
    return [f"{n} {c:.0f}%" for c, n in rows[:6]]

def timestats_dump():
    t = sh("dumpsys", "SurfaceFlinger", "--timestats", "-dump", timeout=60)
    blocks = re.split(r"\n(?=layerName = )", t)
    best = None
    for b in blocks:
        if "ramentime" not in b: continue
        tf = re.search(r"totalFrames = (\d+)", b)
        if tf and (best is None or int(tf.group(1)) > best[0]): best = (int(tf.group(1)), b)
    if not best: return {"error": "no game layer in timestats"}
    b = best[1]
    get = lambda k: (re.search(re.escape(k) + r" = ([\d.]+)", b) or [None, None])[1]
    present = re.search(r"present2present histogram is as below:\n(.*?)\n", b)
    return {"layer": re.search(r"layerName = (.*)", b).group(1)[:90], "totalFrames": get("totalFrames"),
            "droppedFrames": get("droppedFrames"), "jankyFrames": get("jankyFrames"), "lateAcquireFrames": get("lateAcquireFrames"),
            "averageFPS": get("averageFPS"), "present2present_hist_ms": present.group(1).strip() if present else None}

PERF = re.compile(r"callbackHz=([\d.]+) callback_ms p50=([\d.]+) p95=([\d.]+) p99=([\d.]+) max=([\d.]+) JNI_submission_ms p50=([\d.]+) p95=([\d.]+) p99=([\d.]+)")

# ---------------------------------------------------------------- phases
def set_backend(vulkan):
    sh("setprop", "debug.ramen.vulkan_backend", "''" if vulkan else "0")
    sp.call(base + ["shell", "run-as", pkg, "rm", "-f", "shared_prefs/renderer.xml"])   # harness force-stops must not trip the crash guard

def launch(perf):
    cmd("shell", "am", "force-stop", pkg); time.sleep(1.0)
    a = ["shell", "am", "start", "-W", "--display", str(EXT), "-n", lobby]
    if perf: a += ["--ez", "perfProfile", "true"]
    cmd(*a); time.sleep(2.2)
    sh("input", "-d", str(EXT), "tap", "960", "900"); time.sleep(0.4)   # focus the window (blank lobby area)
    press(1); time.sleep(0.6)                                            # the pad joins as P1

def enter_suite():
    key("KEYCODE_DPAD_DOWN", 5); key("KEYCODE_ENTER", 1, 0.5)            # Extras & Arcade
    key("KEYCODE_DPAD_DOWN", 2); key("KEYCODE_ENTER", 1, 3.0)            # BOSS SUITE
    if not game_running(): shot("debug-suite.png"); raise RuntimeError("Boss Suite did not open")
    sh("input", "-d", str(EXT), "tap", "960", "900"); time.sleep(0.5); guard()
    report(0, 0, -110); time.sleep(0.25); report(); time.sleep(0.45)    # wrap to the last row: Susano
    press(1, 0.15); time.sleep(1.5); guard()

def enter_campaign():
    key("KEYCODE_ENTER", 1, 4.0)                                         # Continue game (focused first)
    if not game_running(): shot("debug-campaign.png"); raise RuntimeError("Continue did not open the game")
    sh("input", "-d", str(EXT), "tap", "960", "900"); time.sleep(0.5); guard()
    press(1); time.sleep(0.8)   # Continue opens on the pause menu with Resume focused: X resumes play

def backend_lines():
    t = cmd("logcat", "-d", "-v", "time", "RamenGfx:I", "RamenTime:I", "AndroidRuntime:E", "libc:F", "DEBUG:F", "*:S").decode(errors="replace")
    return [l for l in t.splitlines() if re.search(r"Render backend|Vulkan|Renderer:|FATAL|signal \d+|falling back", l)]

def measure(phase, seconds, drive, shots_every=60):
    sp.call(base + ["shell", "dumpsys", "SurfaceFlinger", "--timestats", "-enable", "-clear"], stdout=sp.DEVNULL)
    cmd("logcat", "-c")
    pid = game_pid(); log(f"[{phase}] pid={pid} measuring {seconds}s")
    perf_f = (OUT / f"{phase}-logcat.txt").open("wb")
    lc = sp.Popen(base + ["logcat", "-v", "time", "RamenPerf:I", "RamenGfx:I", "RamenTime:I", "AndroidRuntime:E", "libc:F", "DEBUG:F", "*:S"], stdout=perf_f, stderr=sp.STDOUT)
    s = Sampler(phase, pid); s.start()
    t0 = time.monotonic(); tick = 0; next_shot = 0
    try:
        while (el := time.monotonic() - t0) < seconds:
            if tick % 16 == 0: guard()
            drive(tick); time.sleep(0.25); tick += 1
            if el >= next_shot: shot(f"{phase}-{int(next_shot):03d}s.png"); next_shot += shots_every
            if game_pid() != pid if tick % 40 == 0 else False: raise RuntimeError("ABORT: game process changed")
    finally:
        report(); s.stop_ev.set(); s.join(timeout=15)
        lc.terminate(); lc.wait(timeout=5); perf_f.close()
    ts = timestats_dump()
    perf = [tuple(map(float, mm.groups())) for mm in PERF.finditer((OUT / f"{phase}-logcat.txt").read_text(errors="replace"))]
    result = {"phase": phase, "seconds": seconds, "pid": pid, "samples": s.samples, "memory": s.mem,
              "threads": s.threads, "sampler_errors": s.errors, "timestats": ts, "ramenperf_windows": perf}
    (OUT / f"{phase}.json").write_text(json.dumps(result, indent=1), encoding="utf-8")
    log(f"[{phase}] {summary_line(result)}")
    return result

def drive_fight(tick):
    btn = 1 if tick % 3 == 0 else (2 if tick % 11 == 0 else 0)
    report(btn, 75 if (tick // 6) % 2 == 0 else -75, -35 if (tick // 9) % 2 == 0 else 35)

def drive_walk(tick):   # stick only: walk a slow square, no Confirm (never starts a boss challenge)
    d = (tick // 24) % 4
    report(0, (90, 0, -90, 0)[d], (0, -90, 0, 90)[d])

def summary_line(r):
    sm = r["samples"]
    if not sm: return "no samples"
    mean = lambda k: round(statistics.mean(x[k] for x in sm if x.get(k) is not None), 1)
    mem = r["memory"][-1] if r["memory"] else {}
    hz = [p[0] for p in r["ramenperf_windows"]]
    return (f"sysCPU={mean('sys_cpu_pct')}% gameCPU={mean('game_cpu_pct_of_one_core')}%/core "
            f"GPU avg={mean('gpu_mhz_avg')}MHz atMax={mean('gpu_pct_time_at_max')}% "
            f"PSS={mem.get('pss_kb')}kB gfx={mem.get('graphics_kb')}kB "
            f"SF fps={r['timestats'].get('averageFPS')} janky={r['timestats'].get('jankyFrames')} dropped={r['timestats'].get('droppedFrames')}/{r['timestats'].get('totalFrames')} "
            f"perf callbackHz={round(statistics.mean(hz),1) if hz else '-'}")

def suite_phase(vulkan):
    name = "vk-suite" if vulkan else "gl-suite"
    log(f"=== {name}"); set_backend(vulkan); launch(perf=True); shot(f"{name}-lobby.png")
    cmd("logcat", "-c"); enter_suite(); shot(f"{name}-fight-start.png")
    lines = backend_lines(); log("  backend: " + " | ".join(l[19:120] for l in lines))
    r = measure(name, SUITE_S, drive_fight); r["backend_log"] = lines
    (OUT / f"{name}.json").write_text(json.dumps(r, indent=1), encoding="utf-8")
    cmd("shell", "am", "force-stop", pkg); time.sleep(1.0)

def campaign_phase(vulkan):
    name = "vk-campaign" if vulkan else "gl-campaign"
    log(f"=== {name}"); set_backend(vulkan); launch(perf=True)
    cmd("logcat", "-c"); enter_campaign(); shot(f"{name}-start.png")
    lines = backend_lines(); log("  backend: " + " | ".join(l[19:120] for l in lines))
    r = measure(name, CAMPAIGN_S, drive_walk, shots_every=30); r["backend_log"] = lines
    (OUT / f"{name}.json").write_text(json.dumps(r, indent=1), encoding="utf-8")
    cmd("shell", "am", "force-stop", pkg); time.sleep(1.0)

def lifecycle_phase():
    """Vulkan surface teardown and recreation: HOME, 8 s in the background, back through the taskbar icon."""
    name = "vk-lifecycle"; log(f"=== {name}"); set_backend(True); launch(perf=False); enter_suite()
    for t in range(40): drive_fight(t); time.sleep(0.25)
    report(); shot(f"{name}-0-before-home.png")
    cmd("logcat", "-c"); pid0 = game_pid()
    key("KEYCODE_HOME", 1, 8.0)
    log(f"  after HOME pid={game_pid()!r} (was {pid0})")
    sh("input", "-d", str(EXT), "tap", "1077", "1060"); time.sleep(3.5)   # the game's taskbar icon, as a person would
    shot(f"{name}-1-after-resume.png")
    for t in range(40): drive_fight(t); time.sleep(0.25)
    report(); shot(f"{name}-2-playing.png")
    lines = backend_lines()
    res = {"pid_before": pid0, "pid_after": game_pid(), "game_running": game_running(), "backend_log_after_resume": lines}
    log(f"  lifecycle {json.dumps(res)[:400]}")
    (OUT / f"{name}.json").write_text(json.dumps(res, indent=1), encoding="utf-8")
    cmd("shell", "am", "force-stop", pkg); time.sleep(1.0)

PHASES = {"vk-suite": lambda: suite_phase(True), "gl-suite": lambda: suite_phase(False),
          "vk-campaign": lambda: campaign_phase(True), "gl-campaign": lambda: campaign_phase(False),
          "vk-lifecycle": lifecycle_phase}
try:
    event(id=1, command="register", name="RT HW Pad", vid=4660, pid=16386, bus="usb", descriptor=desc)
    time.sleep(2.5)
    for p in (PHASES if MODE == "all" else [MODE]):
        try: PHASES[p]()
        except RuntimeError as e:
            log(f"[{p}] FAILED: {e}")
            sp.call(base + ["shell", "am", "force-stop", pkg]); time.sleep(1.0)
    log("DONE " + MODE)
finally:
    try: report()
    except Exception: pass
    try: hid.stdin.close(); hid.wait(timeout=5)
    except Exception: pass
    sp.call(base + ["shell", "setprop", "debug.ramen.vulkan_backend", "''"])   # leave the device on the default (Vulkan)
    sp.call(base + ["shell", "am", "force-stop", pkg])
    sp.call(base + ["shell", "input", "-d", str(EXT), "keyevent", "HOME"])
