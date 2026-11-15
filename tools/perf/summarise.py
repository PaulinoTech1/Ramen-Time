"""Summarises one tools/perf/capture.sh log: one row of frame figures in milliseconds.

Spans come from the RamenFrame windows (120 frames each): the mean is the mean of window means, p95 and p99 are the
worst window's, max is the worst frame. Callback and Java figures come from the RamenPerf windows (600 frames each).
"""
import json, re, sys

def main(path):
    text = open(path, encoding='utf-8', errors='replace').read()
    frames = []
    for line in text.splitlines():
        if 'RamenFrame' in line and '{' in line:
            try: frames.append(json.loads(line[line.index('{'):]))
            except ValueError: pass
    header = text.splitlines()[0] if text.startswith('#') else ''
    print(header)
    if not frames:
        print('no RamenFrame windows'); return
    def span(name):
        got = [f[name] for f in frames if isinstance(f.get(name), dict)]
        if not got: return 'unsampled'
        return 'mean %.2f p95 %.2f p99 %.2f max %.2f' % (sum(g['mean'] for g in got) / len(got), max(g['p95'] for g in got), max(g['p99'] for g in got), max(g['max'] for g in got))
    def mean(name): return sum(f[name] for f in frames) / len(frames)
    print('windows=%d frames=%d players=%s target=%sx%s' % (len(frames), 120 * len(frames), frames[-1].get('players', '?'), frames[-1]['width'], frames[-1]['height']))
    for name in ('sim_ms', 'scene_cpu_ms', 'present_wait_ms'): print('%-16s %s' % (name, span(name)))
    print('build_ms mean %.3f | pack_ms mean %.3f | box_ms mean %.3f | draws %.1f | uploads %.1f | upload bytes %.0f | native allocations %.1f' % (
        mean('build_mean_ms'), mean('pack_mean_ms'), mean('box_mean_ms'), mean('draws_mean'), mean('uploads_mean'), mean('upload_bytes_mean'), mean('allocations_mean')))
    perf = [l[l.index('n='):] for l in text.splitlines() if 'RamenPerf' in l and 'n=' in l]
    def worst(key, field):
        vals = [float(m.group(1)) for l in perf for m in [re.search(key + r'.*?' + field + r'=([0-9.]+)', l)] if m]
        return max(vals) if vals else None
    if perf:
        print('callback windows=%d | callback_ms worst p95 %s p99 %s max %s | java_pre_ms worst p95 %s max %s | java_post_ms worst p95 %s max %s' % (
            len(perf), worst('callback_ms', 'p95'), worst('callback_ms', 'p99'), worst('callback_ms', 'max'),
            worst('java_pre_ms', 'p95'), worst('java_pre_ms', 'max'), worst('java_post_ms', 'p95'), worst('java_post_ms', 'max')))
        allocs = [float(m.group(1)) for l in perf for m in [re.search(r'alloc_bytes_per_frame=([0-9.]+)', l)] if m]
        gcs = [int(m.group(1)) for l in perf for m in [re.search(r'gc_count=(\d+)', l)] if m]
        print('alloc_bytes_per_frame mean %s | collections in capture %s' % ('%.0f' % (sum(allocs) / len(allocs)) if allocs else 'unsampled', sum(gcs) if gcs else ('0' if allocs else 'unsampled')))
    else:
        print('no RamenPerf windows (the probe pauses the callback timer)')
    errors = [l for l in text.splitlines() if 'gl_error=' in l and 'gl_error=0' not in l or 'FATAL' in l]
    print('errors: %d' % len(errors))

if __name__ == '__main__':
    main(sys.argv[1])
