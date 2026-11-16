"""Summarise RamenGpu (GPU completion timeline) windows from probe logs.

Usage: python tools/perf/gpu_timeline_summary.py LOG [LOG ...]

Each RamenGpu line is one 120-frame window (gameplay/gpu_timeline.h). The
first window after launch includes start-up frames, so it is skipped when
a log has more than one. Per log this prints the mean of the window means,
the worst window p95/p99 and the overall max, plus the present-interval
coverage. Load-scaling runs (gfxGpuLoad > 1) also print scene_pass per
load unit, which should match the load-1 scene_pass if the fence timing
is sound.
"""
import json
import re
import sys

LINE = re.compile(r"RamenGpu\(\s*\d+\): (\{.*\})\s*$")


def windows(path):
    out = []
    with open(path, encoding="utf-8", errors="replace") as f:
        for line in f:
            m = LINE.search(line)
            if m and '"busy_ms"' in m.group(1):
                out.append(json.loads(m.group(1)))
    return out[1:] if len(out) > 1 else out


def mean(values):
    values = [v for v in values if v >= 0]
    return sum(values) / len(values) if values else -1


def summarise(path):
    ws = windows(path)
    if not ws:
        return f"{path}: no RamenGpu windows"
    first = ws[0]
    load = first["load"]
    resolved = sum(w["resolved"] for w in ws)
    unresolved = sum(w["unresolved"] for w in ws)
    busy = mean([w["busy_ms"]["mean"] for w in ws])
    busy_p99 = max(w["busy_ms"]["p99"] for w in ws)
    busy_max = max(w["busy_ms"]["max"] for w in ws)
    passes = {name: mean([w["pass_ms"][name]["mean"] for w in ws]) for name in ("shadow", "scene_pass", "present_pass")}
    pi = [w["present_interval_ms"] for w in ws]
    intervals = sum(p["n"] for p in pi)
    over = sum(p["over_1_5_vsync"] for p in pi)
    p99 = max(p["p99"] for p in pi)
    pmax = max(p["max"] for p in pi)
    complete = mean([w["complete_after_submit_ms"]["mean"] for w in ws])
    row = (f"scene {first['scene']} load {load}: {len(ws)} windows, {resolved} frames resolved, {unresolved} unresolved | "
           f"GPU busy mean {busy:.3f} ms (worst p99 {busy_p99:.3f}, max {busy_max:.3f}) | "
           f"shadow {passes['shadow']:.3f}  scene {passes['scene_pass']:.3f}  present {passes['present_pass']:.3f} ms | "
           f"complete after submit {complete:.3f} ms | present intervals {intervals}, worst p99 {p99:.3f}, max {pmax:.3f}, >25 ms {over}")
    if load > 1:
        row += f" | scene per load unit {passes['scene_pass'] / load:.3f} ms"
    return row


if __name__ == "__main__":
    for p in sys.argv[1:]:
        print(summarise(p))
