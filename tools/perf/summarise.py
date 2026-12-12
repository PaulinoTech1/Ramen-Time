"""Summarise frame windows from tools/perf/capture.sh or a RamenPerf log."""

import argparse
import codecs
import json
from math import ceil, isfinite
from pathlib import Path
import re


def read_log(path):
    data = Path(path).read_bytes()
    encoding = "utf-16" if data.startswith((codecs.BOM_UTF16_LE, codecs.BOM_UTF16_BE)) else "utf-8-sig"
    return data.decode(encoding, errors="replace")


def summarise_vulkan(lines):
    submissions = {}
    presents = {}
    for line in lines:
        if 'RamenVkFrame' not in line or 'event=' not in line:
            continue
        process = re.search(r'RamenVkFrame\(\s*(\d+)\)', line)
        fields = dict(field.split('=', 1) for field in line[line.index('event='):].split() if '=' in field)
        try:
            key = (process.group(1) if process else '', int(fields['swapchain']), int(fields['frame']))
            if fields['event'] == 'gpu':
                submissions[key] = (float(fields['gpu_ms']), int(fields['submit_clock_hz']))
            elif fields['event'] == 'present':
                presents[key] = int(fields['actual_present_ns'])
        except (KeyError, ValueError):
            continue
    if not (submissions or presents):
        return

    def span(values):
        if not values:
            return 'unsampled'
        values = sorted(values)
        return 'p50 %.3f p99 %.3f max %.3f' % (
            values[ceil(0.50 * len(values)) - 1], values[ceil(0.99 * len(values)) - 1], values[-1])

    elapsed = [ms for ms, _ in submissions.values() if ms > 0 and isfinite(ms)]
    intervals = []
    for (process, swapchain, frame), actual_ns in presents.items():
        previous_ns = presents.get((process, swapchain, frame - 1), 0)
        if 0 < previous_ns < actual_ns:
            intervals.append((actual_ns - previous_ns) / 1e6)
    joined = len(submissions.keys() & presents.keys())
    clock_samples = sum(hz > 0 for _, hz in submissions.values())
    print(f'Vulkan FIFO submissions={len(submissions)} actual_presents={len(presents)} '
          f'matched_frames={joined} submit_clock_samples={clock_samples}')
    print(f'Vulkan gpu_ms samples={len(elapsed)} {span(elapsed)}')
    print(f'Vulkan present_interval_ms consecutive_samples={len(intervals)} {span(intervals)} '
          f'over_25ms={sum(ms > 25 for ms in intervals)}')


def summarize_frames(frames):
    if not frames:
        print("no RamenFrame windows")
        return

    def span(name):
        got = [f[name] for f in frames if isinstance(f.get(name), dict)]
        if not got:
            return "unsampled"
        return "mean %.2f p95 %.2f p99 %.2f max %.2f" % (
            sum(g["mean"] for g in got) / len(got),
            max(g["p95"] for g in got),
            max(g["p99"] for g in got),
            max(g["max"] for g in got),
        )

    def mean(name):
        return sum(f[name] for f in frames) / len(frames)

    print("windows=%d frames=%d players=%s target=%sx%s" % (
        len(frames), 120 * len(frames), frames[-1].get("players", "?"),
        frames[-1]["width"], frames[-1]["height"],
    ))
    for name in ("sim_ms", "scene_cpu_ms", "present_wait_ms"):
        print("%-16s %s" % (name, span(name)))
    print("build_ms mean %.3f | pack_ms mean %.3f | box_ms mean %.3f | draws %.1f | uploads %.1f | upload bytes %.0f | native allocations %.1f" % (
        mean("build_mean_ms"), mean("pack_mean_ms"), mean("box_mean_ms"),
        mean("draws_mean"), mean("uploads_mean"), mean("upload_bytes_mean"),
        mean("allocations_mean"),
    ))


def summarize_perf(perf):
    if not perf:
        print("no RamenPerf windows")
        return

    def values(key, pattern=r"[0-9]+(?:\.[0-9]+)?", cast=float):
        regex = re.compile(rf"(?<!\S){key}=({pattern})(?!\S)")
        return [cast(match[1]) for line in perf if (match := regex.search(line))]

    def worst(span, field):
        # Timing fields belong to the immediately preceding named span.
        regex = re.compile(rf"(?<!\S){span}(?:\s+\w+=\S+)*?\s+{field}=([0-9.]+)(?!\S)")
        samples = [float(match[1]) for line in perf if (match := regex.search(line))]
        return max(samples) if samples else "unsampled"

    hz = values("callbackHz")
    print("callback windows=%d | callbackHz min %s | callback_ms worst p50 %s p95 %s p99 %s max %s" % (
        len(perf), min(hz) if hz else "unsampled",
        worst("callback_ms", "p50"), worst("callback_ms", "p95"),
        worst("callback_ms", "p99"), worst("callback_ms", "max"),
    ))
    print("java_pre_ms worst p95 %s max %s | java_post_ms worst p95 %s max %s" % (
        worst("java_pre_ms", "p95"), worst("java_pre_ms", "max"),
        worst("java_post_ms", "p95"), worst("java_post_ms", "max"),
    ))
    allocs = values("alloc_bytes_per_frame")
    gcs = values("gc_count", r"\d+", int)
    positive = sum(gc > 0 for gc in gcs)
    print("alloc_bytes_per_frame mean %s | GC sampled windows %d/%d | windows with GC %s | collections in sampled windows %s" % (
        "%.0f" % (sum(allocs) / len(allocs)) if allocs else "unsampled",
        len(gcs), len(perf), positive if gcs else "unsampled", sum(gcs) if gcs else "unsampled",
    ))


def main(path):
    text = read_log(path)
    lines = text.splitlines()
    if lines and lines[0].startswith("#"):
        print(lines[0])
    frames = []
    perf = []
    for line in lines:
        if "RamenFrame" in line and "{" in line:
            try:
                frames.append(json.loads(line[line.index("{"):]))
            except ValueError:
                pass
        if "RamenPerf" in line and "n=" in line:
            perf.append(line[line.index("n="):])
    summarise_vulkan(lines)
    summarize_frames(frames)
    summarize_perf(perf)
    errors = [line for line in lines if "FATAL" in line or re.search(r"\bgl_error=[1-9]\d*\b", line)]
    print(f"errors: {len(errors)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    main(parser.parse_args().log)
