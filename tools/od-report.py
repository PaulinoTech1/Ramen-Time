"""Summarize and compare real Overdrive evidence; unavailable is never zero."""
import argparse
import json
import math
import pathlib
import re
import statistics

def distribution(values):
    if not values:
        return None
    if any(not math.isfinite(v) or v < 0 for v in values):
        raise ValueError('Invalid timing sample')
    v = sorted(values)
    return dict(count=len(v), mean=statistics.mean(v), median=statistics.median(v),
                p95=v[math.ceil(.95*len(v))-1], p99=v[math.ceil(.99*len(v))-1], maximum=v[-1])

def summarize(folder):
    folder = pathlib.Path(folder)
    status=folder/'status.json'
    if status.exists() and json.loads(status.read_text()).get('status')!='complete': raise ValueError('Incomplete or failed benchmark')
    rows = json.loads((folder/'frames.json').read_text())
    if not rows:
        raise ValueError('No game-renderer samples; interrupted/unexecuted runs cannot pass')
    for row in rows:
        for key in ('cpu_mean_ms','cpu_p95_ms','cpu_p99_ms','draws_mean','upload_bytes_mean'):
            if not math.isfinite(row[key]) or row[key]<0:
                raise ValueError('Invalid recorded metric: '+key)
    raw = (folder/'stream.log').read_text(errors='replace')
    times = []
    for line in raw.splitlines():
        if 'RamenTimes' in line and '{' in line:
            times.extend(json.loads(line[line.index('{'):])['cpu_ms'])
    cpu = distribution(times)
    if not cpu:
        cpu = {'mean': statistics.mean(r['cpu_mean_ms'] for r in rows), 'p95': None, 'p99': None,
               'note': 'Legacy capture has only block summaries; global percentiles unavailable'}
    keys = ['draws_mean', 'uploads_mean', 'upload_bytes_mean', 'program_calls_mean', 'vao_calls_mean',
            'buffer_calls_mean', 'texture_calls_mean', 'fbo_calls_mean', 'build_mean_ms', 'pack_mean_ms', 'box_mean_ms']
    counts = {k: statistics.mean(r[k] for r in rows) for k in keys}
    for key in ('allocations_mean','allocated_bytes_mean','uniform_calls_mean','state_skips_mean'):
        readings=[r[key] for r in rows if key in r]
        counts[key]=statistics.mean(readings) if readings else None
    groups=[r['draws_by_group'] for r in rows if 'draws_by_group' in r]
    counts['draws_by_group_mean']=[(statistics.mean(vals) if (vals:=[r[i] for r in groups if i<len(r)]) else None) for i in range(9)] if groups else None  # index 8: shadow-depth draws (renderer R0); older captures have 8 entries
    gpu_n = sum(r['gpu_samples'] for r in rows)
    gpu = sum(r['gpu_span_mean_ms']*r['gpu_samples'] for r in rows)/gpu_n if gpu_n else None
    memory = []
    for file in folder.glob('memory*.txt'):
        match = re.search(r'TOTAL PSS:\s*(\d+)', file.read_text(errors='replace'))
        if match and int(match[1])>0: memory.append(int(match[1]))
    thermal = json.loads((folder/'thermal.json').read_text())
    fps = None
    presented = folder/'presentation.json'
    if presented.exists():
        pairs = json.loads(presented.read_text()).get('interval_pairs_ns', [])
        if pairs:
            intervals = [(b-a)/1e6 for a,b in pairs]
            fps = dict(interval_ms=distribution(intervals), average_fps=1000/statistics.mean(intervals),
                       scope='Intervals observed in SurfaceFlinger snapshots; capture coverage may be incomplete')
    error = any(token in raw for token in ['FATAL EXCEPTION', 'Fatal signal', 'render failure:', 'Optimized renderer failed:'])
    error = error or any(int(x) for x in re.findall(r'gl_error=(\d+)', raw))
    result = dict(capture_complete=status.exists() and json.loads(status.read_text()).get('status')=='complete',cpu_submission_ms=cpu, gpu_span_ms=gpu, gpu_samples=gpu_n, counters=counts,
                  presented=fps, pss_kib=distribution(memory),
                  thermal_max=max((s['status'] for s in thermal if s['status'] is not None), default=None),
                  targets=sorted({(r['width'],r['height']) for r in rows}), modes=sorted({r['mode'] for r in rows}),
                  scenes=sorted({r['scene'] for r in rows}), rendering_errors=bool(error),
                  limits=['CPU submission includes driver waiting; not GPU execution.', 'GPU timing unavailable when extension/counter/results are unusable.',
                          'Synthetic fixtures are not human gameplay acceptance.', 'Missing metrics are not estimates.'])
    meta = folder/'metadata.json'
    if meta.exists(): result['metadata'] = json.loads(meta.read_text())
    return result

def compare(base, candidate, tolerance=.10):
    if not base.get('capture_complete') or not candidate.get('capture_complete'):
        return dict(status='incomparable',reason='Complete uninterrupted capture not established',failures=[])
    if base['scenes'] != candidate['scenes'] or base['targets'] != candidate['targets']:
        return dict(status='incomparable', reason='Scene/resolution mismatch', failures=[])
    failures = []
    if candidate['rendering_errors']: failures.append('rendering errors or renderer fallback')
    metrics = {'CPU mean': (base['cpu_submission_ms']['mean'],candidate['cpu_submission_ms']['mean']),
               'CPU P99': (base['cpu_submission_ms'].get('p99'),candidate['cpu_submission_ms'].get('p99')),
               'GPU span': (base['gpu_span_ms'],candidate['gpu_span_ms'])}
    for key in ('draws_mean','upload_bytes_mean'):
        metrics[key]=(base.get('counters',{}).get(key),candidate.get('counters',{}).get(key))
    if base.get('presented') and candidate.get('presented'):
        metrics['Presented interval P99']=(base['presented']['interval_ms']['p99'],candidate['presented']['interval_ms']['p99'])
    if base.get('pss_kib') and candidate.get('pss_kib'):
        metrics['Memory PSS max']=(base['pss_kib']['maximum'],candidate['pss_kib']['maximum'])
    for name,(old,new) in metrics.items():
        if any(v is not None and (not math.isfinite(v) or v<0) for v in (old,new)):
            failures.append(name+' has invalid data')
            continue
        if old is not None and new is not None and old > 0 and new > old*(1+tolerance):
            failures.append(name+' regressed beyond tolerance')
    return dict(status='fail' if failures else 'pass', failures=failures, tolerance=tolerance,
                unavailable=[name for name,pair in metrics.items() if None in pair],
                note='A regression check, not proof of overall readiness. Compare matching environment/instrumentation.')

def main():
    p=argparse.ArgumentParser();p.add_argument('baseline');p.add_argument('candidate',nargs='?');p.add_argument('--out',default='docs/evidence/od/comparison.json');a=p.parse_args()
    result={'baseline':summarize(a.baseline)}
    if a.candidate:
        result['candidate']=summarize(a.candidate);result['gate']=compare(result['baseline'],result['candidate'])
    target=pathlib.Path(a.out);target.parent.mkdir(parents=True,exist_ok=True);target.write_text(json.dumps(result,indent=2)+'\n')
    print(json.dumps(result,indent=2))
    if result.get('gate',{}).get('status') in ('fail','incomparable'): raise SystemExit(1)

if __name__=='__main__': main()
