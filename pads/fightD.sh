#!/usr/bin/env bash
# fightD.sh TAG FRAMES HOLD: counter rematch (P1 cursor on Challenge). P4 empties eggs (NO EGGS), P1 stands still on its
# pad holding Cross for HOLD s (auto-revive of P2, 1.2 u away, within the 1.75 u revive radius), P2/P3 idle.
# On-device raw burst (burst2.sh, ~3 fps) throughout. Telemetry ON for RamenFrame.
T=$1; F=${2:-120}; H=${3:-40}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed (P1 Cross Challenge)"
( "$ADB" shell "sh /data/local/tmp/rtburst2.sh $F 0.15" >/dev/null 2>&1; lg "burst done" ) &
sleep 1.5
( lg "P4 throw stream 30x/170ms"; s="p4 press r1 50"; for i in $(seq 1 29); do s="$s; wait 170; p4 press r1 50"; done; $P "$s" >/dev/null; lg "P4 throw stream end" ) &
$P "p1 down cross" >/dev/null; lg "P1 holds Cross on pad (revive helper), P2/P3 idle"
sleep $H; $P "p1 up cross" >/dev/null; lg "P1 Cross released"
wait; lg "script end"
