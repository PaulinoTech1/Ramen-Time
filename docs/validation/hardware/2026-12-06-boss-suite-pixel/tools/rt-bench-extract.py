"""Extract Boss Suite bench runs into one JSON dataset.

Usage: python -I rt-bench-extract.py OUT.json RUN_DIR[=fightA:prefixA,fightB:prefixB] ...
Each RUN_DIR holds <prefix>-frames.log plus <prefix>-NNNN-{thermal,cpu,appcpu}.txt
captures (ramen-wave2-bench.py / ramen-npad-bench.py layout). The first
RamenFrame/RamenGpu window of every log is dropped (it straddles the fight
start), matching ramen-wave2-summary.py.
"""
import json, pathlib, re, statistics as st, sys


def windows(text, tag):
    return [json.loads(v) for v in re.findall(r"I/" + tag + r"\(\s*\d+\): (\{.*\})", text)][1:]


def thermal(path):
    th = path.read_text(errors="replace")
    cur = th.split("Current temperatures from HAL:")[-1].split("Current cooling devices from HAL:")[0]
    vals = {n: round(float(v), 1) for v, n in re.findall(r"mValue=([0-9.]+), mType=-?\d+, mName=([^,}]+), mStatus=", cur)
            if n in ("BIG", "BIG_MID", "MID", "LITTLE", "battery", "VIRTUAL-SKIN", "soc_therm")}
    m = re.search(r"Thermal Status: (\d+)", th)
    return int(m[1]) if m else None, vals


def fight(run, prefix):
    log = (run / f"{prefix}-frames.log").read_text(errors="replace")
    perf = [dict(hz=float(a), p99=float(b), mx=float(c), players=int(d)) for a, b, c, d in
            re.findall(r"callbackHz=(\d+\.\d+) callback_ms p50=\S+ p95=\S+ p99=(\S+) max=(\S+).*players=(\d+)", log)]
    players = max((p["players"] for p in perf), default=0)
    f = [w for w in windows(log, "RamenFrame") if w["players"] == players]
    g = windows(log, "RamenGpu")
    pres = [w["present_interval_ms"] for w in g if w["present_interval_ms"]["n"] > 0]
    r = dict(players=players, frame_windows=len(f), frames=sum(w["samples"] for w in f))
    r["callback_hz"] = [p["hz"] for p in perf if p["players"] == players]
    r["callback_ms_p99_worst"] = max((p["p99"] for p in perf if p["players"] == players), default=None)
    r["callback_ms_max"] = max((p["mx"] for p in perf if p["players"] == players), default=None)
    if f:
        r["scene_cpu_ms"] = dict(mean=round(st.mean(w["scene_cpu_ms"]["mean"] for w in f), 3),
                                 p95_worst=max(w["scene_cpu_ms"]["p95"] for w in f),
                                 p99_worst=max(w["scene_cpu_ms"]["p99"] for w in f),
                                 max=max(w["scene_cpu_ms"]["max"] for w in f))
        r["submit_cpu_ms_mean"] = round(st.mean(w["cpu_mean_ms"] for w in f), 3)
        r["sim_ms_mean"] = round(st.mean(w["sim_ms"]["mean"] for w in f), 4)
        r["draws_mean"] = round(st.mean(w["draws_mean"] for w in f), 2)
        r["upload_kib_mean"] = round(st.mean(w["upload_bytes_mean"] for w in f) / 1024, 1)
        r["render_size"] = sorted({f"{w['width']}x{w['height']}" for w in f})
    if g:
        r["gpu_busy_ms"] = dict(mean=round(st.mean(w["busy_ms"]["mean"] for w in g), 3),
                                p99_worst=max(w["busy_ms"]["p99"] for w in g),
                                max=max(w["busy_ms"]["max"] for w in g))
        r["gpu_unresolved"] = sum(w["unresolved"] for w in g)
    if pres:
        r["present_interval_ms"] = dict(n=sum(w["n"] for w in pres), p50_median=st.median(w["p50"] for w in pres),
                                        p99_worst=max(w["p99"] for w in pres), max=max(w["max"] for w in pres),
                                        over_1_5_vsync=sum(w["over_1_5_vsync"] for w in pres))
    th = [thermal(p) for p in sorted(run.glob(f"{prefix}-*-thermal.txt"))]
    if th:
        r["thermal_status_max"] = max(s for s, _ in th)
        r["thermal_c_start"], r["thermal_c_end"] = th[0][1], th[-1][1]
    cpu = sorted(run.glob(f"{prefix}-*-cpu.txt"))
    if len(cpu) > 1:
        def stat(p):
            v = list(map(int, p.read_text().splitlines()[0].split()[1:9]))
            return sum(v), sum(v) - v[3] - v[4]
        a, b = stat(cpu[0]), stat(cpu[-1])
        r["device_cpu_pct"] = round(100 * (b[1] - a[1]) / (b[0] - a[0]), 1)
    app = sorted(run.glob(f"{prefix}-*-appcpu.txt"))
    if len(app) > 1:
        def ticks(p):
            v = p.read_text().split(") ", 1)[1].split()
            return int(v[11]) + int(v[12])
        dt = app[-1].stat().st_mtime - app[0].stat().st_mtime
        if dt > 0:
            r["app_cpu_pct_of_one_core"] = round((ticks(app[-1]) - ticks(app[0])) / dt, 1)
    return r


def package(run):
    t = (run / "package.txt").read_text(errors="replace")
    g = lambda k: (re.search(k + r"=(\S+)", t) or [None, None])[1]
    return dict(versionCode=g("versionCode"), versionName=g("versionName"), lastUpdateTime=re.search(r"lastUpdateTime=([^\r\n]+)", t)[1])


out = pathlib.Path(sys.argv[1])
data = []
for arg in sys.argv[2:]:
    d, _, spec = arg.partition("=")
    run = pathlib.Path(d)
    pairs = [s.split(":") for s in spec.split(",")] if spec else [("kettle", "kettle"), ("blizzard", "blizzard")]
    data.append(dict(run=run.name, build=package(run), fights={name: fight(run, pre) for name, pre in pairs}))
out.write_text(json.dumps(data, indent=1))
print(out)
