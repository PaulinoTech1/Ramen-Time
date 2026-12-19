"""Summarize app evidence without turning advertised support into execution proof."""
import argparse
import hashlib
import json
import math
import pathlib
import statistics

VERIFIED = 'Verified and functional'
ADVERTISED = 'Advertised but not tested'
UNSUPPORTED = 'Unsupported by the current driver'
UNKNOWN = 'Unknown pending investigation'
INACCESSIBLE = 'Inaccessible without privileged access'

def classification(value, exercised=False):
    if value is None:
        return UNKNOWN
    if not value:
        return UNSUPPORTED
    return VERIFIED if exercised else ADVERTISED

def stats(values):
    if not values or any(not math.isfinite(x) or x <= 0 for x in values):
        raise ValueError('Need positive finite measured intervals')
    ordered = sorted(values)
    percentile = lambda p: ordered[max(0, math.ceil(p * len(ordered)) - 1)]
    return {'samples': len(values), 'mean_ms': statistics.mean(values),
            'median_ms': statistics.median(values), 'p95_ms': percentile(.95),
            'p99_ms': percentile(.99), 'max_ms': max(values)}

def presentation(records):
    seen = set()
    for r in records:
        if r['id'] in seen or r['actual_ns'] <= 0:
            raise ValueError('Duplicate presentation ID or unavailable timestamp')
        seen.add(r['id'])
    records = sorted(records, key=lambda r: r['id'])
    # Missing IDs are not a frame interval. Preserve the gap count explicitly.
    intervals = [(b['actual_ns'] - a['actual_ns']) / 1e6 for a, b in zip(records, records[1:]) if b['id'] == a['id'] + 1]
    result = stats(intervals)
    result['missing_id_gaps'] = sum(b['id'] != a['id'] + 1 for a, b in zip(records, records[1:]))
    result['average_fps'] = 1000 / result['mean_ms']
    slowest = sorted(intervals, reverse=True)[:max(1, math.ceil(len(intervals) * .01))]
    result['one_percent_low_fps'] = 1000 / statistics.mean(slowest)
    result['jank_over_25ms_percent'] = 100 * sum(v > 25 for v in intervals) / len(intervals)
    result['definitions'] = 'Nearest-rank P95/P99; 1% low = 1000 / mean slowest ceil(1%) intervals; jank = intervals >25ms; only consecutive IDs.'
    return result

def build_config(report, screen):
    if 'error' in report['vulkan'] or 'error' in report['benchmark'] or 'error' in screen:
        raise ValueError('Cannot summarize a failed native run')
    if not report['benchmark'].get('readback_verified'):
        raise ValueError('No rendered-pixel verification')
    platform = report['platform_before']
    if platform['model'] != 'Pixel 10 Pro XL' or platform['soc'] != 'Tensor G5':
        raise ValueError('Wrong target hardware')
    d = report['vulkan']['devices'][0]
    features = {k: v for group in d['features'].values() if isinstance(group, dict) for k, v in group.items()}
    extensions = set(d['extensions'])
    f = {}
    def add(name, value, tested=False, source=None):
        f[name] = {'classification': classification(value, tested), 'reported_support': value, 'evidence': source or 'ordinary-app Vulkan physical-device query'}
    for name in ('shaderFloat16', 'shaderInt8', 'drawIndirectCount', 'descriptorIndexing', 'bufferDeviceAddress', 'timelineSemaphore', 'synchronization2', 'dynamicRendering', 'dynamicRenderingLocalRead', 'pipelineStatisticsQuery', 'sparseBinding', 'multiDrawIndirect'):
        add(name, features.get(name))
    for name, value in d['features'].get('fragment_shading_rate', {}).items():
        add('fragment_shading_rate_' + name, value)
    add('subpass_merge_feedback', d['features'].get('subpass_merge_feedback'))
    add('GPU_timestamp_render_pass', True, True, '120 offscreen draws with VkQueryPool timestamps and pixel readback')
    add('FIFO_presentation', screen.get('submitted', 0) > 0, True, 'onscreen swapchain submissions and captured triangle')
    add('GOOGLE_display_timing', screen.get('google_display_timing_enabled'), bool(screen.get('presentation_records')), 'vkGetPastPresentationTimingGOOGLE returned actual presentation timestamps')
    for block in ('4x4', '6x6', '8x8'):
        entry = next((v for v in d['formats_nonzero'] if v['name'] == 'VK_FORMAT_ASTC_' + block + '_UNORM_BLOCK'), None)
        add('ASTC_' + block + '_sampled_image', bool(entry and entry['optimal'] & 1))
    add('lazy_memory_type', any(x['flags'] & 16 for x in d['memory_types']))
    add('memory_budget_extension', 'VK_EXT_memory_budget' in extensions)
    add('TPU_inference', None, source='No LiteRT-LM runtime or model execution in this diagnostic')
    add('thermal_status', platform.get('thermal_status') is not None, True, 'Android PowerManager current status and listener')
    add('thermal_headroom', platform.get('thermal_headroom') is not None, platform.get('thermal_headroom') is not None, 'Android PowerManager, rate limited to one query per 10 seconds')
    f['performance_hint_session'] = {'classification': UNKNOWN, 'service_present': platform.get('performance_hint_service_present'), 'evidence': 'Service lookup only; no hint session performance experiment'}
    f['CPU_cache_sysfs'] = {'classification': UNKNOWN, 'evidence': 'Paths unavailable to app; errors retained in raw report. Not proof privileged access would expose them.'}
    cores = []
    for i in range(8):
        c = platform['cpu']['cpu' + str(i)]
        cores.append({'cpu': i, **{k: c[k].get('value') for k in ('cpuinfo_max_freq', 'scaling_cur_freq', 'capacity', 'related_cpus')}})
    return {'schema': 1, 'captured_utc': report['utc'], 'scope': 'Connected stock Pixel; ordinary-app queries and short triangle smoke tests. No game optimization enabled.',
            'device': {k: platform[k] for k in ('model', 'soc', 'android', 'sdk', 'fingerprint', 'kernel')},
            'vulkan': {k: d[k] for k in ('name', 'api', 'driver_raw', 'driver_name', 'driver_info', 'vendor_id', 'device_id', 'limits', 'queues', 'memory_heaps', 'memory_types')},
            'extensions': sorted(extensions), 'features': f,
            'core_feature_inventory': {group: {name: {'supported': value, 'classification': classification(value)} for name, value in values.items()} for group, values in d['features'].items() if isinstance(values, dict)},
            'format_inventory': [{**entry, 'sampled_optimal_classification': classification(bool(entry['optimal'] & 1))} for entry in d['formats_nonzero']],
            'cpu_snapshots': cores,
            'display_modes': platform['display_modes'], 'active_display_mode': platform['active_display_mode'],
            'memory_snapshot': platform['memory'], 'thermal_status': platform['thermal_status'],
            'offscreen_gpu_ms': stats([s['gpu_ms'] for s in report['benchmark']['gpu_samples'] if not s['warmup']]),
            'onscreen_gpu_ms': stats([s['gpu_ms'] for s in screen['gpu_samples'] if not s['warmup']]),
            'onscreen_presentation': presentation(screen['presentation_records']) if screen.get('presentation_records') else None,
            'ray_tracing': {'enabled': False, 'reason': 'Removed from project scope by user; no RT implementation planned'},
            'sustained_60fps_verified': False, 'tpu_execution_verified': False,
            'measurement_limits': ['Five-second triangle only; no improvement comparison.', 'GPU timestamp includes queue wait at acquire semaphore in onscreen test; it is not isolated shader time.', 'No GPU bandwidth/utilization or energy counter collected.', 'Ambient temperature and case state unknown; charging device.', 'No 5/15/30/60-minute representative Vulkan workload.', 'Process PSS sampled before rendering is not peak usage.', 'Memory heaps share system resources and are not an app allocation entitlement.']}

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--evidence', type=pathlib.Path, default=pathlib.Path('docs/evidence/hw'))
    args = parser.parse_args()
    source = args.evidence / 'app.json'
    screen = args.evidence / 'screen.json'
    result = build_config(json.loads(source.read_text(encoding='utf-8-sig')), json.loads(screen.read_text(encoding='utf-8-sig')))
    result['evidence_sha256'] = {p.name: hashlib.sha256(p.read_bytes()).hexdigest() for p in (source, screen)}
    output = pathlib.Path('config/pixel10proxl_capabilities.json')
    output.parent.mkdir(exist_ok=True)
    output.write_text(json.dumps(result, indent=2) + '\n', encoding='utf-8')
    print(json.dumps({k: result[k] for k in ('captured_utc', 'offscreen_gpu_ms', 'onscreen_gpu_ms', 'onscreen_presentation')}, indent=2))

if __name__ == '__main__':
    main()
