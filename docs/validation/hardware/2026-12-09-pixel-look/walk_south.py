"""Hold a virtual pad's stick south on the external monitor and shoot two frames."""
import os, subprocess as sp, time
from pathlib import Path

adb = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
serial = "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"
base = [adb, "-s", serial]
out = Path(__file__).resolve().parent
phys = "4639601891589404417"
desc = [5,1,9,5,161,1,5,9,25,1,41,16,21,0,37,1,117,1,149,16,129,2,5,1,9,48,9,49,21,129,37,127,117,8,149,2,129,2,192,
        5,1,9,4,161,1,5,9,25,1,41,1,21,0,37,1,117,1,149,1,129,2,117,3,149,1,129,3,
        5,1,9,57,21,0,37,7,117,4,149,1,129,66,192]
HAT_NULL = 15
hid = sp.Popen(base + ["shell", "-T", "hid", "-"], stdin=sp.PIPE, text=True)

def event(**v):
    import json
    hid.stdin.write(json.dumps(v) + "\n")
    hid.stdin.flush()

def report(b=0, x=0, y=0):
    event(id=1, command="report", report=[b, 0, x % 256, y % 256, HAT_NULL << 4])

def shot(name):
    data = sp.check_output(base + ["exec-out", "screencap", "-p", "-d", phys], timeout=30)
    i = data.find(b"\x89PNG\r\n\x1a\n")
    (out / name).write_bytes(data[i:] if i >= 0 else data)
    print("shot", name, (out / name).stat().st_size)

try:
    event(id=1, command="register", name="RT Look Pad", vid=4660, pid=16386, bus="usb", descriptor=desc)
    time.sleep(1.5)
    report(1); time.sleep(0.12); report(0); time.sleep(0.4)
    t0 = time.time()
    while time.time() - t0 < 8.0:
        report(0, 0, 127)
        time.sleep(0.05)
    report()
    time.sleep(0.4)
    shot("11-south-gate.png")
finally:
    try:
        report()
        hid.stdin.close()
    except Exception:
        pass
    hid.wait(timeout=5)
    print("hid closed")
