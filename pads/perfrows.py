#!/usr/bin/env python3
"""perfrows: one line per RamenPerf window (10 s, n=600 callbacks) from a logcat capture, optional time range.
usage: perfrows.py LOGCAT [HH:MM:SS_from] [HH:MM:SS_to]"""
import re, sys
pat = re.compile(r"^\S+ (\S+) .*RamenPerf: n=(\d+) callbackHz=([\d.]+) callback_ms p50=([\d.]+) p95=([\d.]+) p99=([\d.]+) max=([\d.]+) "
                 r"JNI_submission_ms p50=([\d.]+) p95=([\d.]+) p99=([\d.]+).*?gc_count=(\d+) bossState=(\d+) players=(\d+)")
a = sys.argv[2] if len(sys.argv) > 2 else "00"; b = sys.argv[3] if len(sys.argv) > 3 else "99"
for line in open(sys.argv[1], encoding="utf-8", errors="replace"):
    m = pat.search(line)
    if m and a <= m.group(1)[:8] <= b:
        t, n, hz, p50, p95, p99, mx, j50, j95, j99, gc, bs, pl = m.groups()
        print(f"{t} hz={hz} cb p50={p50} p95={p95} p99={p99} max={mx} | jni p50={j50} p95={j95} p99={j99} | gc={gc} boss={bs} pl={pl}")
