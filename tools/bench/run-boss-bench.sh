#!/bin/bash
# run-boss-bench.sh - build boss_build_bench.cpp with the engine's flags (NDK clang) and run it on the attached phone.
# Uses /data/local/tmp only; never touches an installed app.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd -W)"; export MSYS_NO_PATHCONV=1
ADB="${ADB:-$LOCALAPPDATA/Android/Sdk/platform-tools/adb.exe}"
CXX="$LOCALAPPDATA/Android/Sdk/ndk/29.0.14206865/toolchains/llvm/prebuilt/windows-x86_64/bin/clang++.exe"
OUT="$ROOT/build/boss_build_bench"; mkdir -p "$ROOT/build"
"$CXX" --target=aarch64-linux-android29 -std=c++20 -O2 -flto=thin -mtune=cortex-x4 -static-libstdc++ -fPIE -pie -I "$ROOT" "$ROOT/tools/bench/boss_build_bench.cpp" -o "$OUT"
"$ADB" push "$OUT" /data/local/tmp/boss_build_bench >/dev/null
"$ADB" shell chmod 755 /data/local/tmp/boss_build_bench
"$ADB" shell /data/local/tmp/boss_build_bench
