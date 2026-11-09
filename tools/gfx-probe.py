"""Bounded render-only Pixel probe. No New Game and no campaign simulation.

Run with a connected Pixel and a build supporting the gfxProbe diagnostic
intent. The probe disables game saves; finally the process is stopped so
the diagnostic cannot keep rendering indefinitely.
"""
import json
import pathlib
import re
import subprocess
import sys
import time
import xml.etree.ElementTree as ET

if len(sys.argv) < 3:
    raise SystemExit('Usage: gfx-probe.py <serial> <label> [duration-seconds 10..600] [scene]')
serial, label = sys.argv[1:3]
duration = int(sys.argv[3]) if len(sys.argv) > 3 else 120
scene = int(sys.argv[4]) if len(sys.argv) > 4 else 0
if not 10 <= duration <= 600 or not re.fullmatch(r'[a-z0-9-]+', label):
    raise SystemExit('Use a short label and a duration of 10..600 seconds')
adb = str(pathlib.Path.home() / 'AppData/Local/Android/Sdk/platform-tools/adb.exe')
root = pathlib.Path(__file__).resolve().parent.parent
out = root / 'docs/evidence/gfx' / label
out.mkdir(parents=True, exist_ok=True)


def call(*args):
    r = subprocess.run([adb, '-s', serial, *args], capture_output=True, timeout=30)
    if r.returncode:
        raise RuntimeError(r.stderr.decode(errors='replace'))
    return r.stdout


try:
    call('shell', 'am', 'force-stop', 'com.ramentime.controllers')
    call('shell', 'am', 'start', '-W', '-n',
         'com.ramentime.controllers/com.ramentime.game.controllers.ControllerActivity',
         '--ez', 'gfxProbe', 'true', '--ei', 'gfxProbeScene', str(scene))
    call('shell', 'uiautomator', 'dump', '/sdcard/rt.xml')
    root = ET.fromstring(call('exec-out', 'cat', '/sdcard/rt.xml'))
    button = next((n for n in root.iter('node')
                   if n.get('package') == 'com.ramentime.controllers'
                   and n.get('text') == 'Continue game'), None)
    if button is None:
        raise RuntimeError('Continue game button not found in UI dump; the game may not be at the Continue screen')
    x1, y1, x2, y2 = map(int, re.findall(r'\d+', button.get('bounds')))
    call('shell', 'input', 'tap', str((x1+x2)//2), str((y1+y2)//2))
    started = time.monotonic()
    samples = []
    while time.monotonic()-started < duration:
        thermal = call('shell', 'dumpsys', 'thermalservice').decode(errors='replace')
        sample = dict(elapsed=time.monotonic()-started)
        status = re.search(r'Thermal Status: (\d+)', thermal)
        sample['status'] = int(status.group(1)) if status else None
        (out / ('thermal-'+str(len(samples))+'.txt')).write_text(thermal)
        current = thermal.split('Current temperatures from HAL:', 1)[-1]
        sample['temperatures'] = [dict(value=float(v), type=int(t), name=n)
                                  for v, t, n in re.findall(
                                      r'mValue=([-\d.]+), mType=(-?\d+), mName=([^,}]+)', current)]
        if len(samples)%6==0:
            (out / ('memory-'+str(len(samples))+'.txt')).write_bytes(call('shell','dumpsys','meminfo','com.ramentime.controllers'))
        samples.append(sample)
        (out / 'thermal.json').write_text(json.dumps(samples, indent=2))
        if sample['status'] is not None and sample['status'] >= 3:
            print('Stopped at severe thermal status', flush=True)
            break
        time.sleep(min(10, max(0, duration-(time.monotonic()-started))))
    pid = call('shell', 'pidof', 'com.ramentime.controllers').decode().strip()
    log = call('logcat', '-d', '--pid='+pid)
    (out / 'app.log').write_bytes(log)
    (out / 'scene.png').write_bytes(call('exec-out', 'screencap', '-p'))
    (out / 'memory.txt').write_bytes(call('shell', 'dumpsys', 'meminfo', 'com.ramentime.controllers'))
    reports = []
    for line in log.decode(errors='replace').splitlines():
        if 'RamenProbe' in line and '{' in line:
            reports.append(json.loads(line[line.index('{'):]))
    (out / 'profile.json').write_text(json.dumps(reports, indent=2))
    assert reports, 'No native rendering profiles captured'
    assert b'FATAL EXCEPTION' not in log and b'initialization FAILED' not in log
    errors=re.findall(rb'gl_error=(\d+)',log)
    assert all(int(e)==0 for e in errors), 'GL error captured'
    print(label, 'seconds', round(time.monotonic()-started, 1),
          'profile reports', len(reports), 'max thermal status',
          max((s['status'] for s in samples if s['status'] is not None), default=None))
finally:
    call('shell', 'am', 'force-stop', 'com.ramentime.controllers')
