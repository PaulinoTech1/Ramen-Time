#!/usr/bin/env bash
# soak.sh END_HHMM: hands-off 4-player exploration soak. The party walks together in random directions (stick only:
# never X/Square/Circle), 1.0-1.8 s per leg. Every 60 s: thermal status, skin/battery temperature, battery level.
# Stops at END_HHMM, if pads/STOP appears (focus guard), or at thermal status >= 2.
END=$1; N=C:/Users/Public/ramen-time-evidence/ramen-time-2026-11-30-hwval-fe463ceb; P="python -I $N/pads/rtpad.py"; L=$N/actions.log; T=$N/logs/soak-thermal.txt
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; lg(){ echo "$(date +%T) soak $*" >> $L; }
lg "start (end $END)"; last=0
while [ "$(date +%H%M)" -lt "$END" ]; do
  [ -f $N/pads/STOP ] && { lg "STOP present (focus guard): soak ends"; break; }
  if [ $((SECONDS-last)) -ge 60 ]; then last=$SECONDS
    th=$("$ADB" shell "dumpsys thermalservice" 2>/dev/null | tr -d '\r'); st=$(echo "$th" | grep -m1 'Thermal Status' | grep -o '[0-9]*$')
    skin=$(echo "$th" | grep -m1 'mName=VIRTUAL-SKIN,' | grep -o 'mValue=[0-9.]*' | sed 's/mValue/skin/'); soc=$(echo "$th" | grep -m1 'mName=soc_therm,' | grep -o 'mValue=[0-9.]*' | sed 's/mValue/soc/')
    bat=$("$ADB" shell "dumpsys battery" 2>/dev/null | tr -d '\r' | grep -E ' level:| temperature:' | tr -s ' ' | tr '\n' ' ')
    echo "$(date +%T) status=$st $skin $soc $bat" >> $T
    [ -n "$st" ] && [ "$st" -ge 2 ] && { lg "thermal status $st: soak ends"; break; }
  fi
  a=$(python -I -c "import math,random; a=random.uniform(0,6.2832); print(f'{math.cos(a):.2f} {math.sin(a):.2f} {random.randint(1000,1800)}')")
  $P "p1-4 stick $a; wait 300" >/dev/null
done
lg "end"
