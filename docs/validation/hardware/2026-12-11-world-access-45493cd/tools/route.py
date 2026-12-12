"""Drive every directed gate crossing on the device and record what happens.

Needs hwd.py running (one virtual pad registered, game in exploration).
Movement is dead reckoning: P1's position is known after every crossing
(arrival formation slot 0) and is assumed to be at the gate after a refused
crossing. The stick is held straight at the target gate, the way the
human-traversal sweep drives, then pushed outward along the gate axis so P1
ends inside the gate mouth. Confirm (A) crosses. The HUD's first line names
the area; uiautomator reads it.

  python -I route.py <label> <beaten-boss-list-or-none> [start_x start_z]
Writes route-<label>.jsonl (one record per attempt) next to the evidence.
"""
import json, math, pathlib, re, socket, sys, time
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))  # -I drops the script dir
from world_model import AREAS, HUD_NAME, SIDES, SIDE_WORD, GUARDS, dest, gate_pos, arrival_p1, blocked

OUT = pathlib.Path(__file__).resolve().parent.parent
SPEED = 3.6  # world units / s walking (kWalkSpeedPerTick 0.06 at 60 Hz)


def hw(cmd, timeout=900):
    s = socket.create_connection(("127.0.0.1", 47231), timeout=timeout)
    s.sendall((cmd + "\n").encode())
    buf = b""
    while not buf.endswith(b"\n"):
        d = s.recv(65536)
        if not d: break
        buf += d
    return buf.decode(errors="replace")


def hud_once():
    txt = hw("uia hud-last.xml")
    lines = [l.split(" ", 1)[1] if re.match(r"^\d\d:\d\d:\d\d ", l) else l for l in txt.splitlines()]
    return "\n".join(lines)


def hud(tries=4):
    """HUD text; a crew bark can replace the status line for a few
    seconds, so re-read until the area is named (or give up)."""
    t = hud_once()
    for _ in range(tries - 1):
        if area_of(t): break
        hw("sleep 2.5"); t = hud_once()
    return t


def area_of(text):
    """Area from the HUD: the arrival banner ("Now entering X") or the
    status line ("WALKING  ·  X"). "Next:" lines name other districts, so
    only those two phrases count."""
    m = re.search(r"Now entering ([^.\n&]+)", text)
    lines = text.splitlines()
    cands = [m.group(1)] if m else []
    cands += [l for l in lines[:2] if "WALKING" in l or "SCOOTER" in l or "RIDING" in l]
    for c in cands:
        for k, name in HUD_NAME.items():
            if name in c:
                return k
    return None


def walk(frm, to, extra=0.0):
    dx, dz = to[0] - frm[0], to[1] - frm[1]
    d = math.hypot(dx, dz)
    if d < 0.05: return
    sx, sz = round(127 * dx / d), round(127 * dz / d)
    hw(f"stick 1 {sx} {sz} {d / SPEED + 0.15 + extra:.2f}")


def push_out(side, secs=0.45):
    v = {-1: (-127, 0), 1: (127, 0), -2: (0, 127), 2: (0, -127)}[side]
    hw(f"stick 1 {v[0]} {v[1]} {secs}")


def attempt(area, pos, side, log, tag):
    target = gate_pos(side)
    walk(pos, target)
    push_out(side)
    hw("sleep 1.2")
    after = hud()
    before = after
    now = area_of(after)
    pressed = False
    if now == area and not blocked(area, side, BEATEN):
        # Open gate but no walk-in crossing: the prompt asks for Confirm (G-054).
        hw("press 1 A"); hw("sleep 2.5"); pressed = True
        after = hud(); now = area_of(after)
    expect_dest = dest(area, side)
    rec = {"t": time.strftime("%H:%M:%S"), "from": area, "side": SIDE_WORD[side], "to": expect_dest,
           "model_blocked": blocked(area, side, BEATEN), "hud_area_after": now, "confirm_pressed": pressed,
           "gate_prompt": next((l for l in re.split(r"\n|&#10;", before) if "LOCKED GATE" in l or "guards the" in l or (" gate" in l and "Press" in l and "go" in l)), None)}
    if now == expect_dest:
        rec["result"] = "crossed"
        newpos = arrival_p1(side)
    elif now == area:
        rec["result"] = "refused" if rec["model_blocked"] else "stayed"
        newpos = target
    else:
        rec["result"] = "unknown"; newpos = target
    rec["ok"] = (rec["result"] == "refused") if rec["model_blocked"] else (rec["result"] == "crossed")
    if not rec["ok"]:
        shot = f"fail-{tag}.png"; hw("shot " + shot); rec["shot"] = shot
        rec["hud_before"] = before[:600]; rec["hud_after"] = after[:600]
    log.write(json.dumps(rec) + "\n"); log.flush()
    print(json.dumps({k: rec[k] for k in ("from", "side", "to", "result", "ok")}), flush=True)
    return (now if now in AREAS else area), newpos, rec


def route_to(src, goal):
    """Shortest open path src->goal as a list of sides."""
    prev, todo = {src: None}, [src]
    while todo:
        a = todo.pop(0)
        if a == goal: break
        for s in SIDES:
            d = dest(a, s)
            if d and not blocked(a, s, BEATEN) and d not in prev:
                prev[d] = (a, s); todo.append(d)
    if goal not in prev: return None
    path, cur = [], goal
    while prev[cur]:
        a, s = prev[cur]; path.append(s); cur = a
    return path[::-1]


if __name__ == "__main__":
    label = sys.argv[1]
    BEATEN = set() if sys.argv[2] == "none" else ({g[2] for g in GUARDS} if sys.argv[2] == "all" else set(sys.argv[2].split(",")))
    pos = (float(sys.argv[3]), float(sys.argv[4])) if len(sys.argv) > 4 else (-1.8, 1.5)
    log = (OUT / f"route-{label}.jsonl").open("a", encoding="utf-8")
    area = area_of(hud())
    print("start area", area, "pos", pos, flush=True)
    todo = {(a, s) for a in AREAS for s in SIDES if dest(a, s)}
    n = 0; misses = 0
    while todo and misses < 6:
        mine = [s for (a, s) in todo if a == area]
        if mine:
            # Prefer refused crossings first (they keep us here), then open ones.
            mine.sort(key=lambda s: (not blocked(area, s, BEATEN), s))
            s = mine[0]
        else:
            goals = sorted({a for (a, _) in todo}, key=lambda g: len(route_to(area, g) or [0] * 99))
            path = route_to(area, goals[0])
            if not path: print("no open route to", goals); break
            s = path[0]
        n += 1
        new_area, pos, rec = attempt(area, pos, s, log, f"{label}-{n:02d}")
        if (area, s) in todo and rec["ok"]: todo.discard((area, s))
        if not rec["ok"]:
            misses += 1
            if rec["result"] in ("stayed", "unknown"):
                todo.discard((area, s))  # recorded as a failure; do not loop on it
        area = new_area
    print("remaining untested:", sorted(todo), flush=True)
