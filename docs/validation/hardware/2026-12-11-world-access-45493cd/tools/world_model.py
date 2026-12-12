"""Host-side model of the street graph, gate guards and arrival points.

Mirrors gameplay/world.h (kAreas, arrivalFormation) and gameplay/world_map.h
(kGateGuards) at commit 45493cd4, so a device run can be compared against
what the code says should happen. Side codes follow the game: -1 west,
1 east, -2 south, 2 north.
"""

AREAS = {
    # name: (west, east, south, north, short HUD name)
    "Market": ("Portland", "Canal", "Lake", None),
    "Canal": ("Market", "Kelley", "Norwich", None),
    "Kelley": ("Canal", "Southbridge", "Shrewsbury", "Common"),
    "Common": ("Norwich", "Portland", "Kelley", "ElmPark"),
    "Portland": ("Common", "Market", "Southbridge", None),
    "Southbridge": ("Kelley", "Lake", None, "Portland"),
    "Norwich": ("ElmPark", "Common", None, "Canal"),
    "Lake": ("Southbridge", "Shrewsbury", None, "Market"),
    "Shrewsbury": ("Lake", None, None, "Kelley"),
    "ElmPark": (None, "Norwich", "Common", None),
}
# Distinctive words of each area's full name (kAreas[].name), for HUD matching.
HUD_NAME = {
    "Market": "Worcester Public Ramen Market",
    "Canal": "Canal Ramen District",
    "Kelley": "Kelley Square",
    "Common": "Worcester Common",
    "Portland": "Portland Street",
    "Southbridge": "Southbridge Street",
    "Norwich": "Norwich Street",
    "Lake": "Quinsigamond Lake",
    "Shrewsbury": "Shrewsbury Street",
    "ElmPark": "Elm Park",
}
SIDES = {-1: 0, 1: 1, -2: 2, 2: 3}
SIDE_WORD = {-1: "west", 1: "east", -2: "south", 2: "north"}
GUARDS = [  # (area, side, boss) in kGateGuards order
    ("Canal", 1, "Kettle Warden"),
    ("Portland", -1, "Census Hen"),
    ("Common", 1, "Glassbeak"),
    ("Portland", 1, "Rail Conductor"),
    ("Common", -2, "Chalk Comb"),
    ("Portland", -1, "Lantern Fowl"),
    ("Kelley", -1, "Chashu Emperor"),
    ("Canal", -1, "Tonkotsu Titan"),
    ("Common", -1, "Truffle Tyrant"),
]


def dest(area, side):
    return AREAS[area][SIDES[side]]


def gate_pos(side):
    return {-1: (-6.0, 0.0), 1: (6.0, 0.0), -2: (0.0, 8.78), 2: (0.0, -8.78)}[side]


def arrival_p1(side_travelled):
    """P1 (formation slot 0) after crossing a gate on side_travelled."""
    s = side_travelled
    if s in (2, -2):
        gate = 8.78 if s == 2 else -8.78  # crossing north lands at the new area's south gate
        return (-0.9, gate + (2.75 if gate < 0 else -2.75))
    gate = 6.0 if s == -1 else -6.0  # crossing west lands at the new area's east gate
    return (gate + (2.75 if gate < 0 else -2.75), -0.9)


def blocked(area, side, beaten):
    return any(a == area and s == side and b not in beaten for a, s, b in GUARDS)


def reachable(start, beaten):
    seen, todo = {start}, [start]
    while todo:
        a = todo.pop()
        for s in SIDES:
            d = dest(a, s)
            if d and not blocked(a, s, beaten) and d not in seen:
                seen.add(d); todo.append(d)
    return seen


def directed_crossings():
    return [(a, s, dest(a, s)) for a in AREAS for s in SIDES if dest(a, s)]


if __name__ == "__main__":
    allb = {g[2] for g in GUARDS}
    print("directed crossings:", len(directed_crossings()))
    print("fresh campaign reachable from Market:", sorted(reachable("Market", set())))
    print("blocked (fresh):", [(a, SIDE_WORD[s], d) for a, s, d in directed_crossings() if blocked(a, s, set())])
    print("all guards beaten reachable:", len(reachable("Market", allb)))
