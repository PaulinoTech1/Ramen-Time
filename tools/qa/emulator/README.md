# Emulator QA automation (validation Tier 2, P3)

Disposable-emulator smoke runs. No Pixel contact of any kind: every adb
command targets an emulator serial, the target must prove it is the
emulator (QEMU property + x86_64 ABI) before any install, and the run
refuses to reuse an emulator it did not start.

## Scripts

- `new-ramen-qa-avd.ps1` — creates the `ramen_qa_api36` AVD by writing the
  AVD directory + `.ini` files directly (no avdmanager exists on the work
  PC). Writes only under the AVD home, only this AVD's own paths.
  Refuses to overwrite an existing AVD unless `-Force` is given. The
  image must be the `google_apis` (userdebug) image: playstore images
  cannot authorize adb headless (see the doc).
- `run-emulator-smoke.ps1` — boots the AVD headless with wiped userdata,
  installs a debug APK, and runs: launch, rotation survival, background +
  restore, permission-state capture, logcat crash scan. Captures
  game-only screenshots from the emulator framebuffer. Tears the
  emulator down in all cases. Writes one JSON evidence file + logs under
  `docs/evidence/emulator-<timestamp>/`. Exits 0 only if every phase
  passes.

## How to run (work PC)

```powershell
# 1. Create the AVD once (emulator binary from the dalex SDK, system
#    image from the muse-build SDK; writes only to muse-build's AVD home).
.\new-ramen-qa-avd.ps1 -SdkRoot 'C:\Users\dalex\AppData\Local\Android\Sdk' `
  -ImageSdkRoot 'C:\Users\muse-build\Android\Sdk' -AvdName ramen_qa_api36

# 2. Build the QA APK from a staged tree (never the dalex project).
#    JBR 25 is required: the work PC default Java 8 fails Gradle 9.6.
#    ANDROID_HOME must be the muse-build SDK (the dalex NDK cannot
#    execute as muse-build). Tasks must be :app-qualified (see the doc:
#    :controller-diagnostics does not compile on main).
$env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
$env:ANDROID_HOME = 'C:\Users\muse-build\Android\Sdk'
.\gradlew.bat --no-daemon :app:assembleDebug :app:assembleDebugAndroidTest `
  -PramenDebugKeystore="$env:USERPROFILE\.android\debug.keystore"
# APK: C:\Users\muse-build\gradle-build\app\outputs\apk\debug\app-debug.apk
# (a pre-existing Gradle init script redirects the build directory).

# 3. Run the smoke suite against the built APK.
.\run-emulator-smoke.ps1 -SdkRoot 'C:\Users\dalex\AppData\Local\Android\Sdk' `
  -ImageSdkRoot 'C:\Users\muse-build\Android\Sdk' `
  -AdbExe 'C:\Users\muse-build\Android\Sdk\platform-tools\adb.exe' `
  -ApkPath 'C:\Users\muse-build\gradle-build\app\outputs\apk\debug\app-debug.apk'
```

The APK is signed with muse-build's own pre-existing debug keystore
(SHA-256 `BAEA7EDF...`, the work-PC debug key). It is NEVER the Pixel
signing key (`8F69835B...`), no key is generated, and no keystore is
copied anywhere. See `docs/validation/emulator-automation.md` for the
signing separation rule and the full audit.

## What emulator evidence means

The AVD is a GENERIC x86_64 profile, not a Pixel 10 Pro XL profile, and
it renders through SwiftShader. Emulator runs prove Android integration
only: install, launch, lifecycle, rotation, background/restore, and the
absence of crashes. They never prove Pixel performance, thermals, TPU
behavior, or feel, and every evidence file says so.

Hard boundary: the game is arm64-v8a only and the emulator is x86_64,
so GameActivity cannot load its native library here. The smoke run
proves the launcher activity only. The instrumentation test
(`app/src/androidTest/.../SmokeLaunchTest.java`) compiles but crashes
at process start on this emulator for exactly that reason; it is
committed as a known-unrunnable-on-x86_64 check until an arm64 image
or a debug x86_64 ABI build exists. See the doc's Demonstration
section for the recorded runs.
