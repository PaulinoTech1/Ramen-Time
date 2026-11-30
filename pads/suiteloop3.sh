#!/usr/bin/env bash
# suiteloop3.sh TAG SECS: as suiteloop2 but P1-P3 chargestill and P4 presses Circle every ~0.15 s (QTE responder).
# (orig) suiteloop2.sh TAG SECS: Boss Suite fight already selected (READY). P1 X; 4 charge bots for SECS; the on-device watcher
# (rtwatch2.sh) streams the fight-title pixel count; after 2 consecutive frames with count < 50 (fight HUD gone), the host
# writes pads/STOP (daemon forces all pads neutral, bots stop), reads the Results card, removes STOP.
T=$1; SECS=${2:-90}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-97f16fd3; P="python -I $N/pads/rtpad.py"; L=$N/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 90" >/dev/null; lg "P1 X fight"; sleep 1.0
python -I $N/pads/rtbot.py 1-3 $SECS chargestill >/dev/null 2>&1 & BOT=$!
( end=$((SECONDS+SECS)); while [ $SECONDS -lt $end ] && [ ! -f $N/pads/STOP ]; do $P "p4 press circle 60; wait 90" >/dev/null; done ) & MASH=$!
z=0; seen=0
"$ADB" shell "sh /data/local/tmp/rtwatch2.sh 150" | while read -r i t c; do
  echo "$i $t $c" >> $N/logs/$T-watch.txt
  [ "$c" -gt 500 ] 2>/dev/null && seen=1
  if [ $seen -eq 1 ] && { [ $z -ge 1 ] || [ "$c" -lt 50 ]; } 2>/dev/null; then z=$((z+1)); else z=0; fi
  if [ $z -eq 1 ]; then touch $N/pads/STOP; lg "fight HUD gone (frame $i $t): STOP written; capturing 12 more frames"; fi
  if [ $z -ge 13 ]; then "$ADB" shell "pkill -f rtwatch2.sh" >/dev/null 2>&1; break; fi
done
kill $BOT $MASH 2>/dev/null; wait $BOT $MASH 2>/dev/null; sleep 1.5
rm -f $N/pads/STOP; sleep 1; timeout 40 $P "ui $T-res" >/dev/null
r=$(grep -o -E "text=\"The Golden Chicken - [^\"]*\"" $N/shots/$T-res.xml 2>/dev/null | sed 's/&#10;/ | /g'); echo "${r:-no result}" | cut -c1-220; lg "RESULT $(echo "${r:-none}" | cut -c7-170)"
