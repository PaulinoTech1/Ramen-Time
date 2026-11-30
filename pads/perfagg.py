#!/usr/bin/env python3
"""perfagg: summarise RamenPerf windows (n=600 frame callbacks each) from a logcat capture.
Window percentiles cannot be merged into exact session percentiles, so this reports their
distribution: median / worst of each window statistic, plus every window over budget."""
import re, statistics, sys

pat = re.compile(r"^(\S+ \S+).*RamenPerf[^:]*: n=(\d+) callbackHz=([\d.]+) callback_ms p50=([\d.]+) p95=([\d.]+) p99=([\d.]+) max=([\d.]+)"
                 r".*?JNI_submission_ms p50=([\d.]+) p95=([\d.]+) p99=([\d.]+).*?players=(\d+)")
rows = []
for line in open(sys.argv[1], encoding="utf-8", errors="replace"):
    m = pat.search(line)
    if m:
        t, n, hz, p50, p95, p99, mx, j50, j95, j99, players = m.groups()
        rows.append(dict(t=t, n=int(n), hz=float(hz), p50=float(p50), p95=float(p95), p99=float(p99), max=float(mx),
                         j50=float(j50), j95=float(j95), j99=float(j99), players=int(players)))
if not rows:
    sys.exit("no RamenPerf windows")
frames = sum(r["n"] for r in rows)
print(f"windows={len(rows)} frames={frames} first={rows[0]['t']} last={rows[-1]['t']} players={sorted({r['players'] for r in rows})}")
for k in ("hz", "p50", "p95", "p99", "max", "j50", "j95", "j99"):
    v = [r[k] for r in rows]
    print(f"{k:>4}: median={statistics.median(v):.3f} min={min(v):.3f} worst={max(v):.3f}")
budget = 1000 / 60
late = [r for r in rows if r["p95"] > budget * 1.25]
print(f"windows with callback p95 > {budget * 1.25:.1f} ms (1.25x the 16.67 ms budget): {len(late)}/{len(rows)}")
spikes = [r for r in rows if r["max"] > 50]
print(f"windows with a single callback > 50 ms: {len(spikes)}/{len(rows)}  worst max={max(r['max'] for r in rows):.1f} ms")
