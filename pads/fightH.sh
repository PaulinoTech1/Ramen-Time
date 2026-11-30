#!/usr/bin/env bash
# fightH.sh TAG FRAMES: revive on the first DOWN. Everyone idle on their pads (P3 at x 1.5 has been the first downed in
# fights D-F). The on-device watcher (rtwatch.sh) streams frame lines; on FIRE (hint line appears), P4 (x 4.5) walks left
# 0.45 s to ~2.7 (within 1.75 of P3's pad) and holds Cross 5 s with the stick still, then again after 1 s.
T=$1; F=${2:-90}; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; L=/c/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb/actions.log
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 120" >/dev/null; lg "start pressed (P1 Cross Challenge); all idle"
"$ADB" shell "sh /data/local/tmp/rtwatch.sh $F 300" | while read -r line; do
  echo "$line" >> $N/logs/$T-watch.txt
  case "$line" in FIRE*) lg "watcher FIRE (hint line on glass)"
    ( $P "p4 stick -1 0 450" >/dev/null; lg "P4 walked left 0.45 s"; $P "wait 150; p4 down cross" >/dev/null; lg "P4 holds Cross"; sleep 5; $P "p4 up cross" >/dev/null; lg "P4 Cross released"; sleep 1; $P "p4 down cross" >/dev/null; lg "P4 holds Cross (2)"; sleep 5; $P "p4 up cross" >/dev/null; lg "P4 Cross released (2)" ) & ;;
  esac
done
wait; lg "script end"
