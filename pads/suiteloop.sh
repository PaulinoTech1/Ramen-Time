#!/usr/bin/env bash
# suiteloop.sh TAG: one Boss Suite fight already selected (READY). P1 X, then 4 charge bots in 30 s slices; after each slice
# read the UI: stop at 'Boss Suite Results' and print the result line. Max 4 slices.
T=$1; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; L=$N/actions.log
lg(){ echo "$(date +%T.%N | cut -c1-12) $T $*" >> $L; }
$P "p1 press cross 90" >/dev/null; lg "P1 X fight"; sleep 1.5
for s in 1 2 3 4; do python -I $N/pads/rtbot.py 1-4 30 charge >/dev/null 2>&1; lg "bots slice $s end"
  timeout 40 $P "ui $T-chk" >/dev/null; r=$(grep -o -E "text=\"The Golden Chicken - [^\"]*\"" $N/shots/$T-chk.xml 2>/dev/null | sed 's/&#10;/ | /g')
  if [ -n "$r" ]; then echo "$r" | cut -c1-200; lg "RESULT $(echo "$r" | cut -c7-160)"; exit 0; fi
done; lg "no Results after 4 slices"; echo "no result"
