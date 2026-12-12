"""Closed-loop gate driver: steer P1 like a player, using the hwtest world trace.

The hwtest build logs `RamenWorld: area=<id> exploring=<0|1> p1=x,z p2=x,z
p3=x,z gate=<side> cooldown=<n>` every 6 frames when
`debug.ramen.worldtrace=1` (test-only instrumentation; gameplay unchanged).
The driver re-aims the left stick at the target gate about every 0.15 s,
the way a person corrects their stick, then pushes out through the gate
mouth. It records, per directed crossing: crossed / refused / stuck /
wrong-area, the time taken, how many corrections (side-steps) it needed,
and the trace around any problem.

  python -I route2.py <label> none|all|<boss,boss>
"""
import json, math, os, pathlib, re, socket, subprocess as sp, sys, time
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))  # -I drops the script dir
from world_model import AREAS, SIDES, SIDE_WORD, GUARDS, dest, gate_pos, blocked

OUT = pathlib.Path(__file__).resolve().parent.parent
ADB = [os.path.join(os.environ["LOCALAPPDATA"], "Android/Sdk/platform-tools/adb.exe"),
       "-s", "adb-58270DLCQ004Q8-3o5lJj._adb-tls-connect._tcp"]
AREA_ID = ["Market", "Canal", "Kelley", "Common", "Portland", "TechLobby", "TechResearch",
           "Southbridge", "Norwich", "Lake", "Shrewsbury", "ElmPark"]
RX = re.compile(r"(\d\d:\d\d:\d\d\.\d+).*RamenWorld: area=(\d+) exploring=(\d) p1=(-?[\d.]+),(-?[\d.]+) "
                r"p2=(-?[\d.]+),(-?[\d.]+) p3=(-?[\d.]+),(-?[\d.]+) gate=(-?\d+) cooldown=(\d+)")


def hw(cmd, timeout=900):
    s = socket.create_connection(("127.0.0.1", 47231), timeout=timeout)
    s.sendall((cmd + "\n").encode())
    buf = b""
    while not buf.endswith(b"\n"):
        d = s.recv(65536)
        if not d: break
        buf += d
    return buf.decode(errors="replace")


def pos():
    out = sp.run(ADB + ["logcat", "-d", "-t", "400", "-s", "RamenWorld:I"], capture_output=True, timeout=20).stdout.decode(errors="replace")
    ms = RX.findall(out)
    if not ms: return None
    m = ms[-1]
    return {"t": m[0], "area": AREA_ID[int(m[1])], "exploring": m[2] == "1", "x": float(m[3]), "z": float(m[4]),
            "p2": (float(m[5]), float(m[6])), "p3": (float(m[7]), float(m[8])), "gate": int(m[9]), "cool": int(m[10])}


def stick(x, z):
    hw(f"stick 1 {int(x)} {int(z)}")


def hud_text(tries=3):
    for i in range(tries):
        t = hw("uia hud-last.xml")
        if "LOCKED GATE" in t or "guards the" in t or "WALKING" in t: return t
        hw("sleep 2")
    return t


OUTWARD = {-1: (-127, 0), 1: (127, 0), -2: (0, 127), 2: (0, -127)}


def attempt(area, side, log, tag):
    target = gate_pos(side); expect = dest(area, side); model_blocked = blocked(area, side, BEATEN)
    t0 = time.time(); best = 1e9; best_t = t0; corrections = 0; trace = []
    result = None; p = pos()
    while time.time() - t0 < 40:
        p = pos()
        if p is None: time.sleep(0.2); continue
        trace.append((round(time.time() - t0, 2), p["area"], p["x"], p["z"], p["gate"]))
        if p["area"] != area:
            result = "crossed" if p["area"] == expect else "wrong-area"; break
        if p["gate"] == side:
            # In the gate trigger: push out through the mouth, like a player would.
            stick(*OUTWARD[side]); t1 = time.time()
            while time.time() - t1 < 2.5:
                time.sleep(0.25); q = pos()
                if q and q["area"] != area:
                    p = q; result = "crossed" if q["area"] == expect else "wrong-area"; break
            if result: break
            stick(0, 0)
            if model_blocked: result = "refused"; break
            hw("press 1 A"); time.sleep(2.0); q = pos()  # G-054: Confirm crosses at a gate
            if q and q["area"] != area:
                p = q; result = ("crossed" if q["area"] == expect else "wrong-area") + "+confirm"; break
            result = "stayed-at-open-gate"; break
        dx, dz = target[0] - p["x"], target[1] - p["z"]; d = math.hypot(dx, dz)
        if d < best - 0.25: best, best_t = d, time.time()
        if time.time() - best_t > 2.5:
            # No progress for 2.5 s: a player would side-step and try again.
            corrections += 1
            if corrections > 6: result = "stuck"; break
            px, pz = (-dz / d, dx / d) if corrections % 2 else (dz / d, -dx / d)
            stick(127 * px, 127 * pz); time.sleep(0.5); best_t = time.time()
            continue
        stick(127 * dx / d, 127 * dz / d); time.sleep(0.15)
    stick(0, 0)
    if result is None: result = "timeout"
    ok = (result == "refused") if model_blocked else result.startswith("crossed")
    rec = {"t": time.strftime("%H:%M:%S"), "from": area, "side": SIDE_WORD[side], "to": expect, "model_blocked": model_blocked,
           "result": result, "ok": ok, "secs": round(time.time() - t0, 1), "corrections": corrections,
           "end": {k: p[k] for k in ("area", "x", "z", "gate")} if p else None}
    if model_blocked and result == "refused":
        t = hud_text()
        rec["locked_prompt"] = next((l.strip() for l in re.split(r"&#10;|\n", t) if "LOCKED GATE" in l or "guards the" in l), None)
    if not ok or corrections:
        shot = f"r2-{tag}.png"; hw("shot " + shot); rec["shot"] = shot; rec["trace_tail"] = trace[-25:]
    log.write(json.dumps(rec) + "\n"); log.flush()
    print(json.dumps({k: rec[k] for k in ("from", "side", "to", "result", "ok", "secs", "corrections")}), flush=True)
    return p["area"] if p else area, rec


def route_to(src, goal):
    prev, todo = {src: None}, [src]
    while todo:
        a = todo.pop(0)
        for s in SIDES:
            d = dest(a, s)
            if d and not blocked(a, s, BEATEN) and (a, s) not in BROKEN and d not in prev:
                prev[d] = (a, s); todo.append(d)
    if goal not in prev: return None
    path, cur = [], goal
    while prev[cur]:
        a, s = prev[cur]; path.append(s); cur = a
    return path[::-1]


if __name__ == "__main__":
    label = sys.argv[1]
    BEATEN = set() if sys.argv[2] == "none" else ({g[2] for g in GUARDS} if sys.argv[2] == "all" else set(sys.argv[2].split(",")))
    BROKEN = set()
    log = (OUT / f"route2-{label}.jsonl").open("a", encoding="utf-8")
    p = pos(); area = p["area"]
    print("start", p, flush=True)
    todo = {(a, s) for a in AREAS for s in SIDES if dest(a, s)}
    n = 0; fails = 0
    while todo and fails < 8:
        mine = sorted([s for (a, s) in todo if a == area], key=lambda s: (not blocked(area, s, BEATEN), s))
        if mine: s = mine[0]
        else:
            goals = sorted({a for (a, _) in todo}, key=lambda g: len(route_to(area, g) or [0] * 99))
            path = route_to(area, goals[0])
            if not path: print("no open route from", area, "to", goals, flush=True); break
            s = path[0]
        n += 1
        new_area, rec = attempt(area, s, log, f"{label}-{n:02d}")
        if rec["ok"]: todo.discard((area, s))
        else:
            fails += 1; todo.discard((area, s)); BROKEN.add((area, s))
        if new_area not in AREAS:  # interiors etc.: walk back is not modelled
            print("left the street graph:", new_area, flush=True); break
        area = new_area
    print("untested:", sorted(todo), flush=True)
