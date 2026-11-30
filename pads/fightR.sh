#!/usr/bin/env bash
# fightR.sh TAG FRAMES (fightP with a 3 s intro wait and a longer move off the pad): campaign counter rematch, charge-stack cue on open floor (T6 readability).
# P1-4 lock on; P1 and P2 walk up (z-) 0.375 s off their pads (~1.5 u, clear of the spawn crates); P2 walks left 0.55 s
# (to ~0.8 from P1); 0.3 s still; P1+P2 R2 together 1.3 s, release; again after 1.4 s. Fast raw burst (no gap).
T=$1; F=${2:-40}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed (P1 Cross Challenge)"
( "$ADB" shell "sh /data/local/tmp/rtburst2.sh $F 0" >/dev/null 2>&1; lg "burst done" ) & BP=$!
sleep 3.0; $P "p1-4 press r3 80" >/dev/null; lg "P1-4 lock on"
$P "p1-2 stick 0 -1 600" >/dev/null; lg "P1+P2 walked up 0.6 s off pads"
$P "p2 stick -1 0 550" >/dev/null; lg "P2 walked left 0.55 s (to ~0.8 from P1)"; sleep 0.3
for k in 1 2; do $P "p1-2 down r2" >/dev/null; lg "cs2-$k: P1+P2 R2 down together"; sleep 1.3; $P "p1-2 up r2" >/dev/null; lg "cs2-$k released"; sleep 1.4; done
wait $BP; lg "script end"
