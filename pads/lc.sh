#!/usr/bin/env bash
# lc.sh launch|cont|home-kill|force|read [n] : HW-1 lifecycle helpers (hwtest, one pad)
E="C:/Users/Public/ramen-time-evidence/ramen-time-hw1b-0.1.123"
ADB="$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe"; P="python -I $E/pads/rtpad.py"
A=com.ramentime.hwtest/com.ramentime.game.controllers.ControllerActivity
case "$1" in
 launch) "$ADB" shell am start -W -n $A --ez perfProfile true | grep -E "Status|TotalTime"; sleep 3; rm -f "$E/pads/STOP"; sleep 1
         $P "1 press cross 100" >/dev/null; sleep 1.5;;            # rejoin P1 (fresh process has no reserved slot)
 cont)   $P "1 press cross 100" >/dev/null; sleep 1.5                # Continue game
         bash "$E/pads/step.sh" "" 600 >/dev/null
         sel=$(grep -o '<node[^>]*selected="true"[^>]*>' "$E/shots/step.xml" | grep -o 'text="[^"]*"')
         if [ -z "$sel" ]; then bash "$E/pads/step.sh" "1 hat down 120" 800 >/dev/null; sel=$(grep -o '<node[^>]*selected="true"[^>]*>' "$E/shots/step.xml" | grep -o 'text="[^"]*"'); echo "(slot list had no focus; one D-pad press)"; fi
         echo "slot selected: $sel"; case "$sel" in *"Slot 1"*) ;; *) echo "SLOT 1 NOT SELECTED, stop"; exit 1;; esac
         $P "1 press cross 100" >/dev/null; sleep 6; rm -f "$E/pads/STOP"
         "$ADB" shell "dumpsys window | grep mCurrentFocus=";;
 home-kill) "$ADB" shell input keyevent KEYCODE_HOME; sleep 10; "$ADB" shell am kill com.ramentime.hwtest; sleep 1
         echo "pid after kill: $("$ADB" shell pidof com.ramentime.hwtest)";;
 force)  "$ADB" shell am force-stop com.ramentime.hwtest; sleep 1; echo "pid after force-stop: $("$ADB" shell pidof com.ramentime.hwtest)";;
 read)   bash "$E/pads/prompts.sh" "" 700 "${2:-14}";;
esac
