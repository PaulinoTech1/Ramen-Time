"""Collect bounded diagnostics from one explicitly selected Pixel, never the game."""
import argparse
import datetime
import json
import os
import pathlib
import subprocess
import time
import xml.etree.ElementTree as ET
import re

root = pathlib.Path(__file__).resolve().parent.parent
parser = argparse.ArgumentParser()
parser.add_argument('--serial', required=True)
parser.add_argument('--output', type=pathlib.Path, default=root / 'docs/evidence/hw')
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)
adb = pathlib.Path(os.environ['LOCALAPPDATA']) / 'Android/Sdk/platform-tools/adb.exe'

def call(*cmd):
    result = subprocess.run([str(adb), '-s', args.serial, *map(str, cmd)], capture_output=True, timeout=45)
    if result.returncode:
        raise RuntimeError(f'ADB {cmd[0]} failed: {result.stderr.decode(errors="replace")} {result.stdout.decode(errors="replace")}')
    return result.stdout.decode(errors='replace').strip()

def pull(remote, local):
    call('pull', remote, args.output / local)

def fresh_json(name, since):
    doc = json.loads((args.output / name).read_text(encoding='utf-8-sig'))
    if datetime.datetime.fromisoformat(doc['utc'].replace('Z', '+00:00')).timestamp() < since:
        raise RuntimeError('Stale app result: ' + name)
    if doc.get('error') or doc.get('vulkan', {}).get('error') or doc.get('benchmark', {}).get('error'):
        raise RuntimeError('Native failure: ' + name)
    return doc

if call('shell', 'getprop', 'ro.product.model') != 'Pixel 10 Pro XL' or call('shell', 'getprop', 'ro.soc.model') != 'Tensor G5':
    raise RuntimeError('Not the requested target')
before = call('shell', 'dumpsys', 'package', 'com.ramentime.controllers')
started = time.time()
call('install', '-r', root / '.tools/hw/hw.apk')
call('push', root / '.tools/hw/rt-caps', '/data/local/tmp/rt-caps')
call('shell', 'chmod', '700', '/data/local/tmp/rt-caps')
for suffix, command in [('cli', []), ('bench-cli', ['bench'])]:
    result = call('shell', '/data/local/tmp/rt-caps', *command)
    json.loads(result)
    (args.output / (suffix + '.json')).write_text(result + '\n')
call('shell', 'am', 'force-stop', 'com.ramentime.hw')
call('shell', 'am', 'start', '-W', '-n', 'com.ramentime.hw/.LabActivity')
call('shell', 'uiautomator', 'dump', '/sdcard/rt-lab.xml')
pull('/sdcard/rt-lab.xml', 'ui.xml')
pull('/sdcard/Android/data/com.ramentime.hw/files/report.json', 'app.json')
fresh_json('app.json', started)
button = next(n for n in ET.parse(args.output / 'ui.xml').iter('node') if 'RUN ONSCREEN VULKAN TRIANGLE' in n.get('text', ''))
x1, y1, x2, y2 = map(int, re.findall(r'\d+', button.attrib['bounds']))
screen_started = time.time()
call('shell', 'input', 'tap', (x1+x2)//2, (y1+y2)//2)
time.sleep(.5)
call('shell', 'screencap', '-p', '/sdcard/rt-lab.png')
pull('/sdcard/rt-lab.png', 'triangle.png')
time.sleep(6)
pull('/sdcard/Android/data/com.ramentime.hw/files/screen.json', 'screen.json')
screen = fresh_json('screen.json', screen_started)
if screen.get('cancelled') or screen.get('submitted') != 300:
    raise RuntimeError('Onscreen smoke test did not complete')
after = call('shell', 'dumpsys', 'package', 'com.ramentime.controllers')
identity = lambda text: [line.strip() for line in text.splitlines() if any(k in line for k in ('versionCode=', 'versionName=', 'firstInstallTime=', 'lastUpdateTime='))]
if identity(before) != identity(after):
    raise RuntimeError('Production package metadata changed unexpectedly')
environment = {key: call('shell', 'getprop', key) for key in ['ro.boot.verifiedbootstate', 'ro.boot.flash.locked', 'ro.boot.vbmeta.device_state']}
environment.update({'brightness_setting': call('shell', 'settings', 'get', 'system', 'screen_brightness'),
                    'brightness_mode': call('shell', 'settings', 'get', 'system', 'screen_brightness_mode'),
                    'ambient_c': None, 'case_installed': None, 'production_package': identity(after),
                    'note': 'No root, performance mode or thermal override requested. Brightness setting is not calibrated luminance.'})
(args.output / 'environment.json').write_text(json.dumps(environment, indent=2) + '\n')
print('App/CLI capability probes and 300-frame onscreen smoke test collected; production package metadata unchanged.')
