#!/bin/bash
# device-check.sh - build RT_2, install it over the Pixel install (data kept), run the instrumented tests.
#   bash tools/device-check.sh <versionCode> <versionName>
# Never uninstalls RT_2 or touches com.ramentime.controllers. Prints the replay checkpoint hashes:
# identical hashes across engine builds mean they play the game identically.
set -euo pipefail
CODE="$1"; NAME="$2"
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
"$ADB" shell am instrument -w -r com.ramentime.game.test/androidx.test.runner.AndroidJUnitRunner | grep -E "^OK|FAILURES|Tests run|INSTRUMENTATION_STATUS: stack" || true
"$ADB" logcat -d -s RamenReplay:I | grep -E "hashes=|bench" | tail -2
"$ADB" shell dumpsys package com.ramentime.game | grep -m1 versionName
