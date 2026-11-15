#!/bin/bash
# Captures frame statistics from the side-by-side test package on the attached Pixel.
#   tools/perf/capture.sh <label> <seconds> probe <scene>   graphics probe fixture (scene 8 is a live 4-player fight; others are frozen)
#   tools/perf/capture.sh <label> <seconds> live            the saved game, entered with "Continue game", PROFILE switched on
# Writes docs/evidence/perf/<date>/<label>.log and prints its summary row. Graphics mode 2, UPSCALE off.
set -u
ADB="${ADB:-$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe}"; export MSYS_NO_PATHCONV=1
P="${RAMEN_PACKAGE:-com.ramentime.upscaletest}"; A="$P/com.ramentime.game.controllers.ControllerActivity"
LABEL="$1"; SECONDS_TO_RUN="$2"; KIND="${3:-live}"; SCENE="${4:-0}"
HERE="$(cd "$(dirname "$0")" && pwd)"; OUT="$HERE/../../docs/evidence/perf/$(date +%Y%m%d)"; mkdir -p "$OUT"
tap_text() { # taps the first on-screen node whose text equals $1; returns 1 if absent
 "$ADB" shell uiautomator dump /sdcard/rt-ui.xml >/dev/null 2>&1
 xy=$("$ADB" exec-out cat /sdcard/rt-ui.xml | python -c "
import sys,re
for n in re.findall(r'<node [^>]*>',sys.stdin.read()):
    if 'text=\"$1\"' in n:
        a=list(map(int,re.findall(r'\d+',re.search(r'bounds=\"([^\"]*)\"',n)[1]))); print((a[0]+a[2])//2,(a[1]+a[3])//2); break
")
 [ -n "$xy" ] || return 1; "$ADB" shell input tap $xy
}
in_game() { "$ADB" shell dumpsys activity activities | grep -m1 topResumedActivity | grep -q GameActivity; }
"$ADB" shell am force-stop "$P"
if [ "$KIND" = probe ]; then "$ADB" shell am start -W -n "$A" --ez gfxProbe true --ei gfxProbeScene "$SCENE" --ei gfxMode 2 --ei gfxUpscale 0 >/dev/null
else "$ADB" shell am start -W -n "$A" >/dev/null; fi
sleep 2
for try in 1 2 3; do in_game && break; "$ADB" shell input swipe 1200 900 1200 200 300; sleep 1; tap_text "Continue game"; sleep 3; done
in_game || { echo "could not enter the game"; exit 1; }
if [ "$KIND" = live ]; then sleep 2; tap_text "PROFILE" || tap_text "PROFILE OFF" || { echo "PROFILE button not found"; exit 1; }; fi
THERMAL_START=$("$ADB" shell dumpsys thermalservice | grep -m1 'Thermal Status' | grep -o '[0-9]*')
sleep 5; "$ADB" logcat -c; sleep "$SECONDS_TO_RUN"
{ echo "# label=$LABEL kind=$KIND scene=$SCENE seconds=$SECONDS_TO_RUN thermal_start=$THERMAL_START thermal_end=$("$ADB" shell dumpsys thermalservice | grep -m1 'Thermal Status' | grep -o '[0-9]*') commit=$(git -C "$HERE" rev-parse --short HEAD)"
  "$ADB" logcat -d -v brief -s RamenFrame:I RamenPerf:I RamenGfx:I AndroidRuntime:E libc:F; } > "$OUT/$LABEL.log"
"$ADB" shell input keyevent HOME; "$ADB" shell am force-stop "$P"
python "$(cygpath -w "$HERE/summarise.py" 2>/dev/null || echo "$HERE/summarise.py")" "$(cygpath -w "$OUT/$LABEL.log" 2>/dev/null || echo "$OUT/$LABEL.log")"
