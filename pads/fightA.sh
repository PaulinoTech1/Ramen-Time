#!/usr/bin/env bash
# fightA.sh TAG FRAMES: counter rematch (P1 cursor on Challenge). P4 empties eggs (NO EGGS), P1 parks next to P2 and holds
# Cross (auto-revive within 1.75 u while still), P3 dodges with the hold bot. On-device raw burst throughout.
T=$1; F=${2:-60}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed"
( "$ADB" shell "sh /data/local/tmp/rtburst.sh $F" >/dev/null 2>&1; lg "burst done" ) &
sleep 1.0
( lg "P4 throw stream 30x/170ms"; s="p4 press r1 50"; for i in $(seq 1 29); do s="$s; wait 170; p4 press r1 50"; done; $P "$s" >/dev/null; lg "P4 throw stream end" ) &
( lg "P3 hold-bot 18 s"; python -I $N/pads/rtbot.py 3 18 hold >/dev/null 2>&1; lg "P3 bot end" ) &
$P "p1 stick 1 0 700; wait 250" >/dev/null; lg "P1 parked by P2; P1 holds Cross"; $P "p1 down cross" >/dev/null
sleep 16; $P "p1 up cross" >/dev/null; lg "P1 Cross released"
wait; lg "script end"
