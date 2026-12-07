#!/usr/bin/env bash
# Build the probe to a dex, push it, and run it as the adb shell user.
#   tools/dualsense-bt/run.sh <force 0..255> [send|set] [R2|L2]
# Needs: JAVA_HOME (JDK 17+), ANDROID_SDK (platforms/android-37.0, build-tools/36.0.0), adb on PATH.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
sdk="${ANDROID_SDK:-$LOCALAPPDATA/Android/Sdk}"
jar="$sdk/platforms/android-37.0/android.jar"
out="$(mktemp -d)"
"$JAVA_HOME/bin/javac" --release 17 -cp "$jar" -d "$out/cls" "$here/BtTrigger.java"
"$JAVA_HOME/bin/java" -cp "$sdk/build-tools/36.0.0/lib/d8.jar" com.android.tools.r8.D8 --min-api 31 --lib "$jar" --output "$out" $(find "$out/cls" -name '*.class')
MSYS_NO_PATHCONV=1 adb push "$out/classes.dex" /data/local/tmp/bt.dex >/dev/null
MSYS_NO_PATHCONV=1 adb shell "CLASSPATH=/data/local/tmp/bt.dex app_process / BtTrigger ${1:-200} ${2:-send} ${3:-R2}"
