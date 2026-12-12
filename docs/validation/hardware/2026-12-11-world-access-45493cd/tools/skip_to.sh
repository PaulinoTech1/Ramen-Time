#!/usr/bin/env bash
# Inside the Field Manual: advance to lesson N (skip with L1+L2; words-only pages take A).
N=$1; H(){ python -I hwc.py "$1"; }
for i in $(seq 1 30); do
  T=$(H "uia r2/s.xml"); L=$(echo "$T" | grep -oE "Lesson [0-9]+ of 21: [^&]*" | head -1); echo "$L"
  cur=$(echo "$L" | grep -oE "^Lesson [0-9]+" | grep -oE "[0-9]+"); [ -z "$cur" ] && { echo "not in manual"; exit 1; }
  [ "$cur" -ge "$N" ] && exit 0
  if echo "$T" | grep -q "words only"; then H "press 1 A; sleep 1.2" >/dev/null
  else H "hold 1 L1 1; hold 1 L2 1; sleep 1.8; hold 1 L1 0; hold 1 L2 0; sleep 1.0" >/dev/null; fi
done
