#!/usr/bin/env bash
# Lobby (any focus) -> Boss Suite -> tier ($1, default Maxed) -> boss row matching $2 (default Opening).
# Verifies each step from uiautomator dumps; exits non-zero if a step cannot be confirmed.
P="C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/pads"
E="/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/shots"
TIER="${1:-Maxed}"; ROW="${2:-Golden Chicken - Worcester Public Market - Opening}"
pad(){ python -I "$P/rtpad.py" "$1" >/dev/null; }
foc(){ pad "ui probe"; grep -o '<node[^>]*focused="true"[^>]*>' "$E/probe.xml" | grep -o 'text="[^"]*"' | head -1; }
sel(){ pad "ui probe"; grep -o 'text="Tier[^"]*' "$E/probe.xml" | sed 's/&#10;/\n/g' | grep -E '^text="Tier|›' | tr '\n' ' '; }
for i in $(seq 1 30); do [ "$(foc)" = 'text="Continue game"' ] && break; pad "p1 hat up 100; wait 200"; done
[ "$(foc)" = 'text="Continue game"' ] || { echo "FAIL: could not reach Continue game"; exit 1; }
for i in 1 2 3; do pad "p1 hat down 110; wait 280"; done
[ "$(foc)" = 'text="BOSS SUITE"' ] || { echo "FAIL: focus not on BOSS SUITE: $(foc)"; exit 1; }
pad "p1 press cross 90; wait 2500"
for t in 1 2 3 4; do case "$(sel)" in *"Tier: $TIER"*) break;; esac; pad "p1 stick 1 0 250; wait 500"; done
case "$(sel)" in *"Tier: $TIER"*) ;; *) echo "FAIL: tier not $TIER: $(sel)"; exit 1;; esac
for i in $(seq 1 25); do case "$(sel)" in *"› The $ROW"*) break;; esac; pad "p1 hat down 120; wait 350"; done
s="$(sel)"; case "$s" in *"› The $ROW"*) echo "READY: $s";; *) echo "FAIL: row not selected: $s"; exit 1;; esac
rm -f "$E/probe.xml"
