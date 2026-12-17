#!/bin/bash
# Captures frame statistics from the side-by-side test package on the attached Pixel.
#   tools/perf/capture.sh <label> <seconds> probe <scene>   graphics probe fixture (scene 8 is a live 4-player fight; others are frozen)
#   tools/perf/capture.sh <label> <seconds> live            the saved game, entered with "Continue game", profiling switched on by the perfProfile launch extra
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
tap_prefix() { # taps the first node whose text starts with $1 (the Continue save-slot dialog row, e.g. "Slot 1 - Seals 3/14 - Day 2")
 "$ADB" shell uiautomator dump /sdcard/rt-ui.xml >/dev/null 2>&1
 xy=$("$ADB" exec-out cat /sdcard/rt-ui.xml | python -c "
import sys,re
for n in re.findall(r'<node [^>]*>',sys.stdin.read()):
    m=re.search(r'text=\"([^\"]*)\"',n)
    if m and m[1].startswith('$1'):
        a=list(map(int,re.findall(r'\d+',re.search(r'bounds=\"([^\"]*)\"',n)[1]))); print((a[0]+a[2])//2,(a[1]+a[3])//2); break
")
 [ -n "$xy" ] || return 1; "$ADB" shell input tap $xy
}
in_game() { "$ADB" shell dumpsys activity activities | grep -m1 topResumedActivity | grep -q GameActivity; }
"$ADB" shell am force-stop "$P"
if [ "$KIND" = probe ]; then "$ADB" shell am start -W -n "$A" --ez gfxProbe true --ei gfxProbeScene "$SCENE" --ei gfxMode 2 --ei gfxUpscale 0 >/dev/null
else "$ADB" shell am start -W -n "$A" --ez perfProfile true >/dev/null; fi
sleep 2
for try in 1 2 3; do in_game && break; "$ADB" shell input swipe 1200 900 1200 200 300; sleep 1; { tap_text "Continue game" || tap_text "&gt; Continue game"; }; sleep 2; tap_prefix "Slot 1 - Seals"; sleep 3; done
in_game || { echo "could not enter the game"; exit 1; }
THERMAL_START=$("$ADB" shell dumpsys thermalservice | grep -m1 'Thermal Status' | grep -o '[0-9]*')
sleep 5
CAPTURE_SINCE=$("$ADB" shell "date '+%m-%d %H:%M:%S.%3N'" | tr -d '\r')
[ -n "$CAPTURE_SINCE" ] || { echo 'could not read the device clock'; exit 1; }
RAW_LOG=$(mktemp "$OUT/.frame-capture.XXXXXX") || exit 1
# Stream frame records instead of relying on the device's circular log buffer.
"$ADB" logcat -T "$CAPTURE_SINCE" -v brief -s RamenFrame:I RamenPerf:I RamenGfx:I RamenVkFrame:I AndroidRuntime:E libc:F > "$RAW_LOG" &
CAPTURE_PID=$!
cleanup_capture() {
 if [ -n "$CAPTURE_PID" ]; then
  kill "$CAPTURE_PID" 2>/dev/null
  wait "$CAPTURE_PID" 2>/dev/null
 fi
 rm -f -- "$RAW_LOG"
}
trap cleanup_capture EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
sleep "$SECONDS_TO_RUN"
CAPTURE_COMPLETE=1
if ! kill "$CAPTURE_PID" 2>/dev/null; then
 echo 'logcat exited before the end of the capture' >&2
 CAPTURE_COMPLETE=0
fi
wait "$CAPTURE_PID" 2>/dev/null
CAPTURE_PID=''
{ echo "# label=$LABEL kind=$KIND scene=$SCENE seconds=$SECONDS_TO_RUN stream_complete=$CAPTURE_COMPLETE thermal_start=$THERMAL_START thermal_end=$("$ADB" shell dumpsys thermalservice | grep -m1 'Thermal Status' | grep -o '[0-9]*') commit=$(cd "$HERE" && git rev-parse --short HEAD)"
  cat "$RAW_LOG"; } > "$OUT/$LABEL.log"
"$ADB" shell input keyevent HOME; "$ADB" shell am force-stop "$P"
python "$(cygpath -w "$HERE/summarise.py" 2>/dev/null || echo "$HERE/summarise.py")" "$(cygpath -w "$OUT/$LABEL.log" 2>/dev/null || echo "$OUT/$LABEL.log")"
SUMMARY_STATUS=$?
[ "$CAPTURE_COMPLETE" -eq 1 ] || exit 1
exit "$SUMMARY_STATUS"
