#!/usr/bin/env bash
# fightF.sh TAG FRAMES: solo baseline then 2-stack, then revive attempt with a decoy.
# P1-4 lock on; P4 (x 4.5, alone) 3 SOLO full charges (1.3 s hold, 1.4 s apart); P1 walks right 0.55 s to ~-2.3 (0.8 from P2 at -1.5),
# still; 2x P1+P2 stacked full charges; then P1 holds Cross 28 s next to P2 while P3 runs the hold bot (decoy) and P4 idles.
T=$1; F=${2:-100}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed (P1 Cross Challenge)"
( "$ADB" shell "sh /data/local/tmp/rtburst2.sh $F 0.1" >/dev/null 2>&1; lg "burst done" ) &
sleep 1.2; $P "p1-4 press r3 80" >/dev/null; lg "P1-4 lock on (R3)"; sleep 0.5
( $P "p1 stick 1 0 550" >/dev/null; lg "P1 walked right 0.55 s (to ~-2.3)" ) &
for k in 1 2 3; do $P "p4 down r2" >/dev/null; lg "P4 SOLO charge $k down"; sleep 1.3; $P "p4 up r2" >/dev/null; lg "P4 SOLO charge $k released"; sleep 1.4; done
wait
for k in 1 2; do $P "p1-2 down r2" >/dev/null; lg "cs2-$k: P1+P2 R2 down together"; sleep 1.3; $P "p1-2 up r2" >/dev/null; lg "cs2-$k released"; sleep 1.4; done
( python -I $N/pads/rtbot.py 3 26 hold >/dev/null 2>&1; lg "P3 decoy bot end" ) &
$P "p1 down cross" >/dev/null; lg "P1 holds Cross next to P2 (revive helper); P3 decoy bot 26 s"; sleep 28; $P "p1 up cross" >/dev/null; lg "P1 Cross released"
wait; lg "script end"
