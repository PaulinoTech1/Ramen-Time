#!/usr/bin/env bash
# fight.sh TAG: start the counter rematch (P1 cursor must be on Challenge) and run the scripted capture sequence.
T=$1; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; C="python -I $N/pads/rtcrop.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/actions.log
lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed"; sleep 1.6
$C $T-00 0 0 2404 1080 3 >/dev/null; lg "shot $T-00 overview"
$C $T-g1 700 560 1900 920 1 >/dev/null; lg "shot $T-g1 health bars"
$P "p2 stick -1 0 900; wait 300" >/dev/null; lg "cs2 R2 down P1+P2"; $P "p1-2 down r2; wait 300" >/dev/null
$C $T-cs2 500 480 1500 960 1 >/dev/null; lg "shot $T-cs2"; $P "p1-2 up r2" >/dev/null; lg "cs2 released"
$P "p3 stick -1 -0.09 1500; wait 300" >/dev/null; lg "cs3 R2 down P1-P3"; $P "p1-3 down r2; wait 300" >/dev/null
$C $T-cs3 500 480 1500 960 1 >/dev/null; lg "shot $T-cs3"; $P "p1-3 up r2" >/dev/null; lg "cs3 released"
$C $T-01 0 0 2404 1080 3 >/dev/null; lg "shot $T-01 overview"
lg "noeggs P1 throws x16"; $P "p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 80; p1 press r1 60; wait 200" >/dev/null
$C $T-hud-noeggs 0 0 2404 400 1 >/dev/null; lg "shot $T-hud-noeggs"
lg "disconnect pad 4"; $P "unreg 4" >/dev/null; sleep 0.8
$C $T-hud-disc 0 0 2404 400 1 >/dev/null; lg "shot $T-hud-disc"
$P "reg 4; wait 1200; p4 press l1 120; wait 600" >/dev/null; lg "pad 4 re-registered + L1"
$C $T-hud-rejoin 0 0 2404 400 1 >/dev/null; lg "shot $T-hud-rejoin"
lg "G2a charge scene: P1-4 hold R2 4.5 s"; $P "p1-4 down r2; wait 4500; p1-4 up r2" >/dev/null; lg "G2a charge scene end"
lg "bots hold 45 s"; (python -I $N/pads/rtbot.py 1-4 45 hold >/dev/null 2>&1 &)
for i in 1 2 3 4 5 6 7 8; do sleep 3; $C $T-b$i 0 0 2404 1080 2 >/dev/null; lg "shot $T-b$i"; done
lg "script end"
