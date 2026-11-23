# RT_2 device APK - current build/install path (2026-11-23, APK leg)

The device game is RT_2: package `com.ramentime.game`, label `RT_2`,
versionCode 26, versionName `0.1.26`. Build it with the `:app` Gradle
module from the gated tree:

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
.\gradlew.bat :app:assembleDebug :app:assembleDebugAndroidTest :app:testDebugUnitTest :app:lintDebug :controller-diagnostics:assembleDebug --console=plain -PramenDebugKeystore=$env:USERPROFILE\.android\debug.keystore -PramenApplicationId=com.ramentime.game -PramenAppLabel=RT_2 -PramenVersionCode=26 -PramenVersionName=0.1.26
```

Verify the built APK's identity with `aapt2 dump badging` before any
install: package `com.ramentime.game`, versionCode 26, versionName
`0.1.26`, label `RT_2`, launcher
`com.ramentime.game.controllers.ControllerActivity` (`.GameActivity` is
NOT the launcher). Defaults in `app/build.gradle.kts` stay 20 / `0.1.20`;
the device build always passes the overrides above (main keeps defaults,
overrides are build-time - Nov 17 decision).

## Signing fork - read before installing (Boss-gated)

The installed RT_2 is signed with Boss's key, certificate SHA-256
`8f69835b...9604`. The work-PC fallback keystore
(`$env:USERPROFILE\.android\debug.keystore`) signs with a different
certificate, SHA-256 `baea7edf...1921a9a` (verified from the Batch pacing
APK's v2 signature block). A train-built APK therefore CANNOT update the
installed RT_2 in place (`adb install -r` fails on the signature
mismatch). In-place update needs Boss's hand: move the `8f69835b` key
PC-to-PC, or build/sign the APK himself. A fresh install (uninstall RT_2
first) would wipe the campaign save and also needs his word. Until then
the APK leg's output is a verified build, not an installable update.
No keystore is created by this path; a plain (no-keystore) run still
fails on the designed signing gate, by design.

## Install (Boss's hand only)

```powershell
adb -s <device serial> install -r <apk path>
adb -s <device serial> shell am start -n com.ramentime.game/com.ramentime.game.controllers.ControllerActivity
```

Never uninstall RT_2, clear its data, or start a New Game as a shortcut.
After install, pull the installed APK and confirm its SHA-256 matches
the candidate before playing (the pattern in
tools/prepare-pixel-update.ps1). Device work is parked; no install is
part of verification.

## Historical: Existing Pixel game update path (2026-11-08)

Use tools/prepare-pixel-update.ps1 with the device serial and existing signing key. See [current integration report](pixel-update-integration.md). This targets com.ramentime.controllers (the ORIGINAL app, never to be touched) and builds the controller-diagnostics APK; it is the Nov 8 path, NOT the RT_2 path above. Retargeting that script to RT_2 + `:app:assembleDebug` is follow-up work for when device work resumes. Older build records below are historical.

## Pixel installation verified - 2026-11-08

Built synced d189698 with local compile/JNI/camera repairs and legacy-empty RTWINTER1 migration fix. Installed APK `artifacts/ramen-time-d189698-installed-20261108-054018-debug.apk` over existing com.ramentime.controllers; native game rendered and remains paused. Seven targeted suites passed (winter21258 checks),155 native bindings verified. No controllers currently detected; no full gameplay/performance acceptance. Exact local logs, source backups, patch and report: `docs/evidence/pixel-build-20261108-052726` (ignored/private). These source repairs and the Pixel installation record are included in this update. Preserve them when reconciling future repository changes.

## Current restricted-session build (2026-11-07)

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
powershell -File tools/build-controller-diagnostics.ps1 -IncludeNative
cmd /c tests\run-walkin.cmd
```

This successful bootstrap compiles current Java/C++ and packages ARM64, existing licensed assets/music and signature verification into .tools/diagnostics/controller-diagnostics-debug.apk. Package is com.ramentime.controllers. Installed tool versions used: NDK29.0.14206865, SDK platform37, build-tools36.0.0, JBR25/javac17 target, MSVC2022 host runners. CMake3.22.1 is installed; this session did not pass a Gradle/CMake build.

Wrapper baseline failed writing ~/.gradle wrapper lock. Invoking installed Gradle9.6.0 with workspace GRADLE_USER_HOME and a local copy of cached dependencies still failed offline resolution of AGP9.5.0. Original versions/settings were preserved; logs retained. Historical Gradle success below does not override these current-session failures. No new dependencies downloaded or security changes made. Bootstrap -0 ogg is required for MediaPlayer asset file descriptors; the initially incorrect compression option failed and was corrected using aapt2 help.

# Android build (current)

Quick gate (all Java/Android checks in one command; exit 0 only if all pass):

```powershell
powershell -File tools/java-gate.ps1   # optional: -Keystore PATH
```

It runs the Gradle gate below, tests/run-controllers-compile.cmd and tests/run-virtual-gamepad.cmd.
Rules that keep it green:

- Signing: app/build.gradle.kts never generates a key. Pass -PramenDebugKeystore (or set RAMEN_DEBUG_KEYSTORE) to the existing Pixel debug key; on PS5Killer that is ~/.android/debug.keystore, the signer of RT_2.
- GameActivity is also compiled outside :app (:controller-diagnostics, run-controllers-compile.cmd, build-controller-diagnostics.ps1), where there is no com.ramentime.game.R. Never reference R from the controllers package; go through a small app-side class and give the diagnostics build a stand-in with the same API, as CutsceneVideos does (app/src/main/java/com/ramentime/game/ and controller-diagnostics/src/main/java/com/ramentime/game/).
- Controller sources for the non-Gradle builds come from tools/list-controller-sources.ps1 (the whole package), so new files need no list edits.
- tests/java/ is the Gradle unit-test source set (real android.jar). Files that need the fake-Android stubs go in tests/java-virtual/.

Official Gradle/CMake succeeds with the existing toolchain; historical bootstrap failures are not current instructions. Preserve app/build.gradle.kts repairs. Android only; no clean or install is part of verification.

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
.\gradlew.bat :app:assembleDebug :app:assembleDebugAndroidTest :app:testDebugUnitTest :app:lintDebug :controller-diagnostics:assembleDebug --console=plain -PramenDebugKeystore=$env:USERPROFILE\.android\debug.keystore
foreach($t in 'host','arena','boss','cooperative','phoenix','poltriumph','checkpoint','pickup','collision3d','opening','restaurant','upscale-manifest','upscale-selection','upscale-miss-policy','upscale-thermal-policy','upscale-gl'){ cmd /c "tests\run-$t.cmd" }
# Or run the evidence-preserving wrapper (optional -RerunTasks):
powershell -File tools/verify-gameplay.ps1 -Label restaurant
```

Toolchain: Gradle9.6/AGP9.5, Android Studio JBR25, SDK37, NDK29.0.14206865, CMake3.22.1; MSVC native host checks. Each verification gets a new docs/evidence directory with redacted logs, native exit codes, test XML, lint report and source hashes. Do not overwrite failure evidence. -RerunTasks forces execution without deleting build outputs.

Latest merged verification: docs/evidence/gameplay-final-20261107-014759/. All nine native runners pass, JUnit3/0 failures, lint0errors/32warnings. Earlier full forced build: evidence/gameplay-final-20261107-014640/ (115/115 tasks,15seconds). Latest incremental build:115tasks/3executed/1second.

App output: app/build/outputs/apk/debug/app-debug.apk (package com.ramentime.game; launcher com.ramentime.game.controllers.ControllerActivity). Current preserved copy: artifacts/ramen-time-merged-20261107-014929-debug.apk; SHA-256 in docs/evidence/gameplay-final-20261107-014759/app-debug-sha256.txt. Older ramen-time-gradle-poltriumph-debug.apk is stale relative to final integration. :controller-diagnostics is a separate diagnostics package, not the native game.

Android test APK assembly is NOT instrumented test execution. No device installed or tested in this integration session. Check connection and follow approved device workflow before any future install/connectedAndroidTest; never uninstall or clear personal app data as a shortcut.
Latest (2026-11-07 01:58 America/New_York): docs/evidence/opening-20261107-015812/ - ten native runners incl. opening, JUnit 3/0, lint 0/33. APK copy: artifacts/ramen-time-market-opening-20261107-015812-debug.apk.
Latest (2026-11-07 02:09 America/New_York): docs/evidence/restaurant-20261107-020907/ - eleven native runners incl. opening and restaurant, Gradle 115 tasks, JUnit 3/0, lint 0/34. APK copy: artifacts/ramen-time-restaurant-20261107-020907-debug.apk (SHA-256 F48FB563484A457C0557E0169096A19D5A977190259A448ADA49FCA6354A4798).
