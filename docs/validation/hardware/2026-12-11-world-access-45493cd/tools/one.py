"""One closed-loop crossing attempt: python -I one.py <side:-1|1|-2|2> <label> [beaten:none|all]"""
import pathlib, sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import route2
from world_model import GUARDS

side = int(sys.argv[1]); label = sys.argv[2]
route2.BEATEN = {g[2] for g in GUARDS} if (len(sys.argv) > 3 and sys.argv[3] == "all") else set()
route2.BROKEN = set()
p = route2.pos(); print("start", p)
with (route2.OUT / f"route2-{label}.jsonl").open("a", encoding="utf-8") as log:
    route2.attempt(p["area"], side, log, label)
