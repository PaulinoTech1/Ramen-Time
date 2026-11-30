#!/usr/bin/env bash
# fightG.sh TAG FRAMES HOLD: revive attempt. P1 walks right 0.55 s to ~-2.3 (0.8 from P2 at -1.5) and holds Cross for HOLD s
# from ~2 s in; P2 idle; P3+P4 hold bots (decoys, throw/dodge) from their pads. Burst in background (not waited on by inputs).
T=$1; F=${2:-90}; H=${3:-30}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed (P1 Cross Challenge)"
( "$ADB" shell "sh /data/local/tmp/rtburst2.sh $F 0.1" >/dev/null 2>&1; lg "burst done" ) & BURST=$!
sleep 1.2; $P "p3-4 press r3 80" >/dev/null; lg "P3-4 lock on"
( python -I $N/pads/rtbot.py 3-4 $((H-4)) hold >/dev/null 2>&1; lg "P3-4 decoy bots end" ) & BOTS=$!
$P "p1 stick 1 0 550" >/dev/null; lg "P1 walked right 0.55 s (to ~-2.3)"; sleep 0.3
$P "p1 down cross" >/dev/null; lg "P1 holds Cross next to P2 (revive helper)"; sleep $H; $P "p1 up cross" >/dev/null; lg "P1 Cross released"
wait $BOTS; wait $BURST; lg "script end"
