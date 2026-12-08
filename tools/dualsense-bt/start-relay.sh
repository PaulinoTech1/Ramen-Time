#!/usr/bin/env bash
# Start the in-game Bluetooth trigger relay (BtTriggerRelay) as the adb shell
# user, for phones without Shizuku. The relay runs until reboot or until killed.
#   tools/dualsense-bt/start-relay.sh [package]      default package: com.ramentime.game
#   tools/dualsense-bt/start-relay.sh stop
# Pass -s <serial> to adb via ANDROID_SERIAL when several devices are attached.
set -euo pipefail
export MSYS_NO_PATHCONV=1
cls=com.ramentime.game.controllers.BtTriggerRelay
if [ "${1:-}" = stop ]; then
  adb shell "pkill -f $cls || true"
  echo "relay stopped"; exit 0
fi
pkg="${1:-com.ramentime.game}"
adb shell "pkill -f $cls || true"
adb shell "APK=\$(pm path $pkg | head -1 | cut -d: -f2); [ -n \"\$APK\" ] || { echo 'package $pkg not installed'; exit 1; }; CLASSPATH=\$APK nohup app_process / $cls >/dev/null 2>&1 &"
sleep 2
adb shell "logcat -d -s RamenBtRelay | tail -3"
