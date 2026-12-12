#!/usr/bin/env bash
# Relaunch hwtest, continue the save, open Pause > Settings > Field Manual and skip to lesson N (1-21).
# Usage: tools/to_lesson.sh N   (run from the tools folder, hwd.py running, pad 1 registered)
set -u
N=$1
H(){ python -I hwc.py "$1"; }
H "launch full; sleep 3; press 1 A; sleep 1; press 1 A; sleep 2; key KEYCODE_ENTER; sleep 9; press 1 START; sleep 1" >/dev/null
for i in 1 2 3 4 5; do H "dpad 1 D 1; sleep 0.35" >/dev/null; done
H "press 1 A; sleep 1" >/dev/null
for i in $(seq 1 12); do H "dpad 1 D 1; sleep 0.35" >/dev/null; done
sel=$(H "uia r2/sel.xml" | tr -d '\r' | grep -c "Field Manual")
H "press 1 A; sleep 2" >/dev/null
for i in $(seq 1 30); do
  L=$(H "uia r2/s.xml" | grep -oE "Lesson [0-9]+ of 21: [^&]*" | head -1); echo "$L"
  cur=$(echo "$L" | grep -oE "^Lesson [0-9]+" | grep -oE "[0-9]+")
  [ -z "$cur" ] && { echo "not in manual"; exit 1; }
  [ "$cur" -ge "$N" ] && exit 0
  if H "uia r2/s.xml" | grep -q "words only"; then H "press 1 A; sleep 1.2" >/dev/null
  else H "hold 1 L1 1; hold 1 L2 1; sleep 1.8; hold 1 L1 0; hold 1 L2 0; sleep 1.0" >/dev/null; fi
done
