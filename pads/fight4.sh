#!/usr/bin/env bash
T=$1; F=${2:-60}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed"
( "$ADB" shell "sh /data/local/tmp/rtburst.sh $F" >/dev/null 2>&1; lg "burst done" ) &
sleep 1.0
( lg "P4 throw stream 24x/180ms"; s="p4 press r1 50"; for i in $(seq 1 23); do s="$s; wait 180; p4 press r1 50"; done; $P "$s" >/dev/null; lg "P4 throw stream end" ) &
$P "p1 stick -0.6 0.8 500; p2 stick 0 1 600; p3 stick 1 -0.3 500" >/dev/null; lg "P1-P3 spread"
( python -I $N/pads/rtbot.py 1-3 25 hold >/dev/null 2>&1; lg "bots end" ) &
wait; lg "script end"
