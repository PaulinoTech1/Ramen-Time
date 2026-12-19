"""Bounded background-cancellation regression; touches only the hardware lab."""
import argparse
import json
import os
import pathlib
import re
import subprocess
import time
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser()
parser.add_argument('--serial', required=True)
args = parser.parse_args()
adb = pathlib.Path(os.environ['LOCALAPPDATA']) / 'Android/Sdk/platform-tools/adb.exe'
out = pathlib.Path('docs/evidence/hw')

def call(*parts):
    return subprocess.check_output([str(adb), '-s', args.serial, *map(str, parts)], timeout=30).decode(errors='replace')

call('shell', 'am', 'force-stop', 'com.ramentime.hw')
call('shell', 'am', 'start', '-W', '-n', 'com.ramentime.hw/.LabActivity')
call('shell', 'uiautomator', 'dump', '/sdcard/rt-lab-stop.xml')
call('pull', '/sdcard/rt-lab-stop.xml', out / 'stop-ui.xml')
node = next(n for n in ET.parse(out / 'stop-ui.xml').iter('node') if 'RUN ONSCREEN VULKAN TRIANGLE' in n.get('text', ''))
x1, y1, x2, y2 = map(int, re.findall(r'\d+', node.attrib['bounds']))
call('shell', 'input', 'tap', (x1+x2)//2, (y1+y2)//2)
time.sleep(.8)
call('shell', 'input', 'keyevent', 'KEYCODE_HOME')
time.sleep(2)
call('pull', '/sdcard/Android/data/com.ramentime.hw/files/screen.json', out / 'cancel.json')
report = json.loads((out / 'cancel.json').read_text(encoding='utf-8'))
assert report.get('cancelled') is True, report.get('error', 'cancellation not observed')
assert 0 < report['submitted'] < 300, report['submitted']
call('shell', 'am', 'force-stop', 'com.ramentime.hw')
print('PASS: backgrounding cancelled rendering after', report['submitted'], 'submissions; lab stopped.')
