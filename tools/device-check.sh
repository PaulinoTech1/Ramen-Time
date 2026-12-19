#!/bin/bash
# device-check.sh - build RT_2, install it over the Pixel install (data kept), run the instrumented tests.
#   bash tools/device-check.sh <versionCode> <versionName>
# Never uninstalls RT_2 or touches com.ramentime.controllers. Prints the replay checkpoint hashes:
# identical hashes across engine builds mean they play the game identically.
# Gate rule (fail-closed): the device gate passes ONLY when the instrumentation run
#   (a) exits 0, (b) prints INSTRUMENTATION_CODE: -1, and (c) prints OK (5 tests)
#   with no FAILURES line. The completion code alone proves nothing about test
#   results: -1 is Activity.RESULT_OK and appears even when tests fail, so it
#   proves the runner finished, while the OK line with the exact count proves the
#   tests passed. EXPECTED_TESTS must equal the @Test count across
#   app/src/androidTest (GameHudViewTest: 1, SmokeLaunchTest: 1,
#   ReplayDeterminismTest: 1, NpcTpuBrainDeviceTest: 2). Update it
#   when a test is added or removed; a mismatch fails the gate loudly.
set -euo pipefail
CODE="$1"; NAME="$2"
EXPECTED_TESTS=5
ROOT="$(cd "$(dirname "$0")/.." && pwd)"; cd "$ROOT"
export MSYS_NO_PATHCONV=1
ADB="${ADB:-$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe}"
export JAVA_HOME="${JAVA_HOME:-C:/Program Files/Android/Android Studio/jbr}"
KEY="${RAMEN_DEBUG_KEYSTORE:-$USERPROFILE/.android/debug.keystore}"
./gradlew.bat :app:assembleDebug :app:assembleDebugAndroidTest --console=plain -q \
  "-PramenDebugKeystore=$KEY" -PramenApplicationId=com.ramentime.game -PramenAppLabel=RT_2 \
  "-PramenVersionCode=$CODE" "-PramenVersionName=$NAME"
"$ADB" install -r app/build/outputs/apk/debug/app-debug.apk
"$ADB" install -r app/build/outputs/apk/androidTest/debug/app-debug-androidTest.apk
"$ADB" logcat -c
INSTRUMENT_OUT="$(mktemp)"
trap 'rm -f "$INSTRUMENT_OUT"' EXIT
if ! "$ADB" shell am instrument -w -r com.ramentime.game.test/androidx.test.runner.AndroidJUnitRunner >"$INSTRUMENT_OUT" 2>&1; then
  echo "device-check: FAIL: instrumentation command exited nonzero; output:" >&2
  cat "$INSTRUMENT_OUT" >&2
  exit 1
fi
# Display only: the filtered view for the operator. The gate verdict is the three
# checks below, never this grep.
grep -E "^OK|FAILURES|Tests run|INSTRUMENTATION_STATUS: stack" "$INSTRUMENT_OUT" || true
if ! grep -Fq "INSTRUMENTATION_CODE: -1" "$INSTRUMENT_OUT"; then
  echo "device-check: FAIL: instrumentation did not complete (no INSTRUMENTATION_CODE: -1); output:" >&2
  cat "$INSTRUMENT_OUT" >&2
  exit 1
fi
if grep -Fq "FAILURES" "$INSTRUMENT_OUT"; then
  echo "device-check: FAIL: instrumentation reported FAILURES; output:" >&2
  cat "$INSTRUMENT_OUT" >&2
  exit 1
fi
if ! grep -Fq "OK ($EXPECTED_TESTS tests)" "$INSTRUMENT_OUT"; then
  echo "device-check: FAIL: expected 'OK ($EXPECTED_TESTS tests)' in instrumentation output; output:" >&2
  cat "$INSTRUMENT_OUT" >&2
  exit 1
fi
"$ADB" logcat -d -s RamenReplay:I | grep -E "hashes=|bench" | tail -2
"$ADB" shell dumpsys package com.ramentime.game | grep -m1 versionName
