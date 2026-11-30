#!/usr/bin/env bash
# fightE.sh TAG FRAMES: counter rematch (P1 cursor on Challenge), telemetry ON, raw burst.
# Arena pads x -4.5/-1.5/1.5/4.5 (P1..P4), walk ~4 u/s. Sequence: all lock on (R3); P4 SOLO charge 1.3 s;
# P2 walks left 0.55 s to ~-3.7 (touching P1 <=1.0), still, P1+P2 R2 together 1.3 s (2-stack);
# P3 walks left 1.12 s to ~-3.0, still, P1-P3 R2 together 1.3 s (3-stack); then P1 holds Cross 30 s (revive helper; P2/P3 within 1.75).
T=$1; F=${2:-100}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed (P1 Cross Challenge)"
( "$ADB" shell "sh /data/local/tmp/rtburst2.sh $F 0.1" >/dev/null 2>&1; lg "burst done" ) &
sleep 1.2
$P "p1-4 press r3 80" >/dev/null; lg "P1-4 lock on (R3)"
$P "p4 down r2" >/dev/null; lg "P4 SOLO charge down"; sleep 1.3; $P "p4 up r2" >/dev/null; lg "P4 SOLO charge released"
$P "p2 stick -1 0 550" >/dev/null; lg "P2 walked left 0.55 s"; sleep 0.4
$P "p1-2 down r2" >/dev/null; lg "cs2: P1+P2 R2 down together"; sleep 1.3; $P "p1-2 up r2" >/dev/null; lg "cs2 released"
sleep 0.6; $P "p3 stick -1 0 1120" >/dev/null; lg "P3 walked left 1.12 s"; sleep 0.4
$P "p1-3 down r2" >/dev/null; lg "cs3: P1-P3 R2 down together"; sleep 1.3; $P "p1-3 up r2" >/dev/null; lg "cs3 released"
sleep 0.3; $P "p1 down cross" >/dev/null; lg "P1 holds Cross (revive helper, P2 ~0.8 u, P3 ~1.5 u away)"; sleep 30; $P "p1 up cross" >/dev/null; lg "P1 Cross released"
wait; lg "script end"
