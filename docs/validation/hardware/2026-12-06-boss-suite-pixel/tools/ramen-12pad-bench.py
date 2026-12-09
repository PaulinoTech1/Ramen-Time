import argparse, os, json, subprocess as sp, time, re, pathlib, sys, xml.etree.ElementTree as ET
_ap = argparse.ArgumentParser()
_ap.add_argument("--chaos", choices=["JITTER", "STORM", "CHURN"], default=None,
                 help="seeded chaos profile to run after the 12-pad join check (ramen_chaos.py)")
_ap.add_argument("--seed", type=int, default=20261207, help="chaos seed (printed and logged)")
_ap.add_argument("--chaos-ticks", type=int, default=120, help="chaos events to send")
_chaos_args = _ap.parse_args()
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
adb = os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe")
serial = "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"
base=[adb,"-s",serial]
out=pathlib.Path(r"C:\Users\Public\ramen-time-evidence")/time.strftime("12pad-%Y%m%d-%H%M%S")
out.mkdir(parents=True)
def cmd(*args):
    return sp.check_output(base+list(args),timeout=15)
def save(name,*args):
    data=cmd(*args)
    (out/name).write_bytes(data)
    return data.decode(errors="replace")
def ui(name):
    cmd("shell","uiautomator","dump","/data/local/tmp/rt-12pad-ui.xml")
    return ET.fromstring(save(name,"exec-out","cat","/data/local/tmp/rt-12pad-ui.xml"))
def tap(root,label):
    node=next(n for n in root.iter("node") if n.get("text")==label)
    x,y,xx,yy=map(int,re.findall(r"\d+",node.get("bounds")))
    cmd("shell","input","tap",str((x+xx)//2),str((y+yy)//2))
desc=[5,1,9,5,161,1,5,9,25,1,41,16,21,0,37,1,117,1,149,16,129,2,5,1,9,48,9,49,21,129,37,127,117,8,149,2,129,2,192]
def event(**value):
    hid.stdin.write(json.dumps(value)+"\n")
    hid.stdin.flush()
def report(i,b=0,x=0,y=0):
    event(id=i,command="report",report=[b,0,x%256,y%256])
def press(i,b):
    report(i,b);time.sleep(.10);report(i)
print(out,flush=True)
pkg="com.ramentime.game"
activity=pkg+"/.controllers.ControllerActivity"
start=lambda: cmd("shell","am","start","-W","-n",activity,"--ez","perfProfile","true")
save("package.txt","shell","dumpsys","package",pkg)
cmd("shell","input","keyevent","HOME")
with (out/"hid.log").open("wb") as log:
    hid=sp.Popen(base+["shell","-T","hid","-"],stdin=sp.PIPE,stdout=log,stderr=log,text=True)
    try:
        for i in range(1,13):
            event(id=i,command="register",name=f"RT Benchmark Pad {i:02}",vid=4660,pid=16384+i,bus="usb",descriptor=desc)
        time.sleep(3)
        nodes=save("input-nodes.txt","shell","getevent","-p")
        if len(re.findall(r'name:\s+"RT Benchmark Pad \d+"',nodes))!=12: raise RuntimeError("12 HID input nodes not present")
        with (out/"getevent.txt").open("wb") as raw:
            ev=sp.Popen(base+["shell","getevent","-lt"],stdout=raw,stderr=raw)
            try:
                time.sleep(.5)
                for i in range(1,13): press(i,1)
                time.sleep(.5)
            finally:
                ev.terminate(); ev.wait()
        data=(out/"getevent.txt").read_text()
        if len(re.findall(r"BTN_(?:GAMEPAD|SOUTH|A)\s+DOWN",data))!=12 or len(re.findall(r"BTN_(?:GAMEPAD|SOUTH|A)\s+UP",data))!=12: raise RuntimeError("Confirm press/release not verified on all 12 pads")
        cmd("shell","am","force-stop",pkg)
        start()
        time.sleep(2)
        for i in range(1,13):
            press(i,1);time.sleep(.25)
        root=ui("lobby.xml")
        for n in root.iter("node"):
            if "Player 12" in n.get("text",""): print(n.get("text"),flush=True)
        tap(root,"BOSS SUITE")
        time.sleep(5)
        save("suite.png","exec-out","screencap","-p")
        save("suite-log.txt","logcat","-d","-t","300","-v","brief","-s","RamenPerf:I","RamenGpu:I","RamenFrame:I")
        control=out/"control.txt"
        print("ready",flush=True)
        if _chaos_args.chaos:
            import ramen_chaos
            _evs = ramen_chaos.chaos_events(_chaos_args.chaos, _chaos_args.seed, _chaos_args.chaos_ticks)
            print(ramen_chaos.describe(_chaos_args.chaos, _chaos_args.seed, _chaos_args.chaos_ticks), flush=True)
            (out/"chaos.json").write_text(json.dumps({"profile": _chaos_args.chaos, "seed": _chaos_args.seed, "events": _evs}, indent=1))
            for _ev in _evs:
                if _ev.get("dropped"):
                    time.sleep(.20); continue
                if _ev.get("connect") is True:
                    event(id=_ev["pad"], command="register", name=f"RT Benchmark Pad {_ev['pad']:02}", vid=4660, pid=16384+_ev["pad"], bus="usb", descriptor=desc)
                    time.sleep(.20); continue
                _r = ramen_chaos.to_bench_report(_ev)
                event(id=_ev["pad"], command="report", report=_r)
                time.sleep(.20)
            for _i in range(1, 13): report(_i)
            print("chaos done", flush=True)
        last=""
        deadline=time.monotonic()+600
        while time.monotonic()<deadline:
            if control.exists():
                val=control.read_text().strip()
                if val!=last:
                    last=val
                    if val=="quit": break
                    if val=="confirm": press(1,1)
                    if val=="down": report(1,y=110);time.sleep(.18);report(1)
                    if val.startswith("fight"):
                        _,seconds,*rest=val.split()
                        end=time.monotonic()+int(seconds)
                        stamp=time.strftime("%H-%M-%S")
                        trace=sp.Popen(base+["logcat","-T","1","-v","brief","-s","RamenPerf:I","RamenGpu:I","RamenFrame:I","RamenProfile:I"],stdout=(out/f"{stamp}-frames.log").open("wb"))
                        try:
                            ticks=0
                            while time.monotonic()<end:
                                for i in range(1,13): report(i,1 if ticks%4==0 else 0,45 if (i+ticks//6)%2 else -45,(-50 if (i//2+ticks//6)%2 else 50))
                                if ticks%35==0:
                                    save(f"{stamp}-{ticks:04}-thermal.txt","shell","dumpsys","thermalservice")
                                    save(f"{stamp}-{ticks:04}-cpu.txt","shell","cat","/proc/stat")
                                    save(f"{stamp}-{ticks:04}-battery.txt","shell","dumpsys","battery")
                                    save(f"{stamp}-{ticks:04}-screen.png","exec-out","screencap","-p")
                                ticks+=1;time.sleep(.20)
                        finally:
                            for i in range(1,13): report(i)
                            trace.terminate();trace.wait()
                        print("capture done",stamp,flush=True)
            time.sleep(.25)
    finally:
        hid.stdin.close()
        try: hid.wait(timeout=4)
        except sp.TimeoutExpired: hid.terminate()
        cmd("shell","rm","-f","/data/local/tmp/rt-12pad-ui.xml")

