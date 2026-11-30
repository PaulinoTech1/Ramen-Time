#!/usr/bin/env bash
# fight3.sh TAG FRAMES: rematch with on-device raw burst; parallel pad streams for charge-stack and P4 tokens.
T=$1; F=${2:-45}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"
lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed"
( "$ADB" shell "sh /data/local/tmp/rtburst.sh $F" >/dev/null 2>&1; lg "burst done" ) &
sleep 1.2
( lg "P4 stream: throw x16"; $P "p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 70; p4 press r1 50; wait 1500" >/dev/null; lg "P4 unreg"; $P "unreg 4" >/dev/null; sleep 2.5; $P "reg 4; wait 1200; p4 press l1 120" >/dev/null; lg "P4 re-reg + L1" ) &
lg "cs2: P2 move"; $P "p2 stick -1 0 800; wait 250" >/dev/null; lg "cs2: P1+P2 R2 down"; $P "p1-2 down r2; wait 1500; p1-2 up r2" >/dev/null; lg "cs2: released"
lg "cs3: P3 move"; $P "p3 stick -1 -0.09 1400; wait 250" >/dev/null; lg "cs3: P1-P3 R2 down"; $P "p1-3 down r2; wait 1500; p1-3 up r2" >/dev/null; lg "cs3: released"
wait; lg "script end"
