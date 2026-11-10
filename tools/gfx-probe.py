"""Bounded render-only Pixel probe. No New Game and no campaign simulation.

Run with a connected Pixel and a build supporting the gfxProbe diagnostic
intent. The probe disables game saves; finally the process is stopped so
the diagnostic cannot keep rendering indefinitely.
"""
import json
import hashlib
import shlex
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
mode = int(sys.argv[5]) if len(sys.argv) > 5 else 2
if mode not in (0,1,2) or scene not in range(16): raise SystemExit('mode must be 0..2 and scene 0..15')
if not 10 <= duration <= 3600 or not re.fullmatch(r'[a-z0-9-]+', label):
    raise SystemExit('Use a short label and a duration of 10..3600 seconds')
adb = str(pathlib.Path.home() / 'AppData/Local/Android/Sdk/platform-tools/adb.exe')
root = pathlib.Path(__file__).resolve().parent.parent
out = root / 'docs/evidence/gfx' / label
if out.exists() and any(out.iterdir()): raise SystemExit('Choose a new label; existing evidence is never overwritten')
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
         '--ez', 'gfxProbe', 'true', '--ei', 'gfxProbeScene', str(scene), '--ei', 'gfxMode', str(mode))
    for attempt in range(3):
        time.sleep(.5)
        call('shell', 'uiautomator', 'dump', '/sdcard/rt.xml')
        root = ET.fromstring(call('exec-out', 'cat', '/sdcard/rt.xml'))
        button = next((n for n in root.iter('node')
                       if n.get('package') == 'com.ramentime.controllers'
                       and n.get('text') == 'Continue game'), None)
        if button is None:
            raise RuntimeError('Continue game button not found in UI dump; the game may not be at the Continue screen')
        foreground=call('shell','dumpsys','activity','activities').decode(errors='replace')
        if not re.search(r'(?:mResumedActivity:|topResumedActivity=).*com.ramentime.game.controllers.ControllerActivity',foreground): raise RuntimeError('Lobby lost foreground before tap')
        x1, y1, x2, y2 = map(int, re.findall(r'\d+', button.get('bounds')))
        call('shell', 'input', 'tap', str((x1+x2)//2), str((y1+y2)//2))
        time.sleep(.5)
        activity=call('shell','dumpsys','activity','activities').decode(errors='replace')
        if re.search(r'(?:mResumedActivity:|topResumedActivity=).*com.ramentime.game.controllers.GameActivity',activity): break
    else: raise RuntimeError('Game did not become foreground; do not measure another app')
    installed=call('shell','pm','path','com.ramentime.controllers').decode().strip().removeprefix('package:')
    apk_hash=call('shell','sha256sum',shlex.quote(installed)).decode().split()[0]
    layer_list=call('shell','dumpsys','SurfaceFlinger','--list').decode(errors='replace')
    layer_match=re.search(r'SurfaceView\[com\.ramentime\.controllers/[^\]]+\]\(BLAST\)#\d+',layer_list)
    layer=layer_match[0] if layer_match else None
    pairs=set()
    pid = call('shell', 'pidof', 'com.ramentime.controllers').decode().strip()
    log_file = (out / 'stream.log').open('wb')
    logger = subprocess.Popen([adb, '-s', serial, 'logcat', '--pid='+pid, '-v', 'threadtime', '-s', 'RamenFrame:I', 'RamenTimes:I', 'RamenGfx:I', 'RamenThermal:I', 'RamenProbe:I', 'RamenTime:I', 'AndroidRuntime:E', 'libc:F'], stdout=log_file, stderr=subprocess.STDOUT)
    started = time.monotonic()
    samples = []
    thermal_stop=False
    next_thermal=0
    last_foreground_check=0
    while time.monotonic()-started < duration:
        elapsed=time.monotonic()-started
        if elapsed-last_foreground_check>=5:
            activity=call('shell','dumpsys','activity','activities').decode(errors='replace')
            if not re.search(r'(?:mResumedActivity:|topResumedActivity=).*com.ramentime.game.controllers.GameActivity',activity):
                raise RuntimeError('Foreground changed; benchmark interrupted')
            last_foreground_check=elapsed
        if layer:
            latency=call('shell','dumpsys SurfaceFlinger --latency '+shlex.quote(layer)).decode(errors='replace')
            values=[]
            for line in latency.splitlines():
                fields=line.split()
                if len(fields)==3 and all(x.isdigit() for x in fields):
                    value=int(fields[1])
                    if 0<value<2**63-1: values.append(value)
            values=sorted(set(values))
            pairs.update(zip(values,values[1:]))
            (out/'presentation.json').write_text(json.dumps(dict(layer=layer,interval_pairs_ns=sorted(pairs)),indent=2))
        if elapsed<next_thermal:
            time.sleep(min(1,max(0,duration-elapsed)))
            continue
        next_thermal=elapsed+10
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
            thermal_stop=True
            break
        time.sleep(min(1, max(0, duration-(time.monotonic()-started))))
    final_activity=call('shell','dumpsys','activity','activities').decode(errors='replace')
    if not re.search(r'(?:mResumedActivity:|topResumedActivity=).*com.ramentime.game.controllers.GameActivity',final_activity): raise RuntimeError('Foreground changed before final capture')
    if call('shell','pidof','com.ramentime.controllers').decode().strip()!=pid: raise RuntimeError('Game process changed during capture')
    log = call('logcat', '-d', '--pid='+pid)
    (out / 'app.log').write_bytes(log)
    (out / 'scene.png').write_bytes(call('exec-out', 'screencap', '-p'))
    (out / 'memory.txt').write_bytes(call('shell', 'dumpsys', 'meminfo', 'com.ramentime.controllers'))
    logger.terminate(); logger.wait(timeout=5); log_file.close()
    records=[]
    for line in (out/'stream.log').read_text(errors='replace').splitlines():
        if 'RamenFrame' in line and '{' in line: records.append(json.loads(line[line.index('{'):]))
    (out/'frames.json').write_text(json.dumps(records,indent=2))
    (out/'metadata.json').write_text(json.dumps(dict(requested_duration_seconds=duration,duration_seconds=time.monotonic()-started,scene=scene,mode=mode,simulation='synthetic active combat' if scene==8 else 'frozen rendering fixture',apk_sha256=apk_hash,source='Dirty source; exact snapshot is embedded as rt-build.json in the APK',snapshot_resolution=records[-1]['height'] if records else None),indent=2))
    (out/'package.txt').write_bytes(call('shell','dumpsys','package','com.ramentime.controllers'))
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
    (out/'status.json').write_text(json.dumps(dict(status='thermal_stop' if thermal_stop else 'complete')))
except Exception as error:
    (out/'status.json').write_text(json.dumps(dict(status='failed',reason=str(error))))
    raise
finally:
    if 'logger' in locals() and logger.poll() is None: logger.terminate(); logger.wait(timeout=5)
    if 'log_file' in locals() and not log_file.closed: log_file.close()
    call('shell', 'am', 'force-stop', 'com.ramentime.controllers')
