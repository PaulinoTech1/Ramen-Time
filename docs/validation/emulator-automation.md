# Android emulator automation (P3, validation Tier 2)

Disposable-emulator smoke runs for Ramen Time. No Pixel contact of any
kind: every adb command targets an emulator serial, the target must prove
it is the emulator before any install, and a run never kills, reuses, or
talks to an emulator it did not start. The scripts live in
`tools/qa/emulator/`; the in-process render/JNI check is the
instrumentation test under `app/src/androidTest/` (see its known
limitation below: it cannot execute on the x86_64 QA emulator).

## What emulator evidence means (read first)

The QA AVD is a GENERIC x86_64 profile, not a Pixel 10 Pro XL profile,
and it renders through SwiftShader (software). Emulator runs prove
Android integration only: install, launch, lifecycle, rotation,
background/restore, and the absence of crashes. They NEVER prove Pixel
performance, thermals, TPU behavior, or feel, and every evidence file
says so. A passing emulator run moves a feature to EMULATOR VALIDATED
at most, never to PIXEL VALIDATED.

Hard boundary, verified 2026-11-15: the game is arm64-v8a only
(`lib/arm64-v8a/libramentime.so` is the only native library in the APK)
and the QA emulator is x86_64, so GameActivity CANNOT load its native
library on this emulator. The smoke run proves the launcher activity
(ControllerActivity) lifecycle only; it never starts GameActivity and
proves nothing about JNI, rendering, or gameplay. The instrumentation
test exists to prove JNI/render, but it crashes at process start on the
x86_64 emulator for exactly this reason (see Demonstration). Do not
claim emulator JNI/render validation until one of the follow-ups in
Gaps lands (arm64 emulator image, or a debug x86_64 ABI build).

## Phase A audit (2026-11-15, read-only, three passes)

Verified by direct SSH checks from muse-build on both PCs. Nothing was
installed and no AVD was created during the audit.

### Work PC (PAULINOPOWER1, 100.89.136.8) — VIABLE, install needed

- muse-build SDK `C:\Users\muse-build\Android\Sdk`: platform-tools
  37.0.1 (adb 1.0.41), build-tools 36.0.0, platforms android-37.0, NDK
  29.0.14206865, cmake 3.22.1. No emulator package, no system-images,
  no cmdline-tools (no sdkmanager/avdmanager).
- dalex SDK `C:\Users\dalex\AppData\Local\Android\Sdk` (readable by
  muse-build; binaries only, never project files): emulator 37.2.13.0
  (build 16740729) with qemu-system-x86_64, system image
  `android-37.0/google_apis_playstore/x86_64`, build-tools 36.0.0, NDK
  29.0.14206865, cmake 3.22.1, platforms android-37.0, android-sdk-license
  accepted. No cmdline-tools here either. NOTE: the dalex NDK clang++
  cannot execute as muse-build (permission denied despite the file ACL);
  builds must use the muse-build SDK (see How to run). The dalex
  emulator binary DOES execute.
- Hypervisor: `emulator -accel-check` reports "WHPX(10.0.26300) is
  installed and usable." Hyper-V binaries present, vmcompute Running,
  WSL default version 2.
- Java: default `java` is 1.8.0_503 (fails Gradle 9.6). JBR 25.0.4 at
  `C:\Program Files\Android\Android Studio\jbr` is the build JDK.
  Gradle 9.6.0 wrapper distribution already downloaded.
- No AVDs for muse-build at audit time (`~/.android/avd` absent;
  `emulator -list-avds` empty). Disk free ~161 GB.
- muse-build debug keystore exists at `~/.android/debug.keystore`
  (SHA-256 `BAEA7EDF...`, the work-PC debug key, valid to 2054). See the
  signing rule below.
- A Gradle init script at `~/.gradle/init.d/redirect-build-dir.gradle`
  redirects every project's build directory to
  `C:\Users\muse-build\gradle-build\<project>`; the QA APK lands at
  `C:\Users\muse-build\gradle-build\app\outputs\apk\debug\app-debug.apk`,
  NOT under the staged tree. This is pre-existing PC-local state, not
  something P3 installed.

### Home PC (PS5KILLER, 100.73.67.109) — install required, not done

- muse-build SDK `C:\Users\muse-build.PS5KILLER\Android\Sdk`: cmdline-tools
  latest (sdkmanager works), platform-tools 37.0.1, build-tools 37.0.0,
  platforms android-37.0, NDK 29.0.14206865. NO emulator package, NO
  system-images, NO AVDs (avdmanager lists none).
- Hypervisor state UNVERIFIED: no emulator binary exists to run
  `-accel-check`, and the Windows feature queries need elevation (denied
  in the sshd context). Indirect indicators are positive
  (winhvplatform.dll + vmcompute present, WSL default version 2), but
  only a booted emulator settles it.
- Java: default `java` 17.0.6; JBR 25.0.4 present. No `.gradle` wrapper
  distribution downloaded yet. No muse-build debug keystore. Disk free
  ~397 GB.
- Install plan (free components only, when a PS5Killer emulator is
  wanted; NOT executed by P3): from the muse-build SDK with sdkmanager,
  install `emulator` and
  `system-images;android-36;google_apis;x86_64` (the userdebug image;
  see the image section below for why the playstore image is unusable
  headless), accept the license, record the installed package versions,
  then run `emulator -accel-check` and create the QA AVD with
  `new-ramen-qa-avd.ps1 -SdkRoot` pointing at the PS5Killer SDK. Do not
  assume WHPX works until the accel check says so. A debug keystore
  must exist before any APK build there (the build fails loudly without
  one; never copy a keystore from another PC via a shared folder).

### System image: why google_apis API 36 (decided by experiment)

The only API 37 image on the work PC is the playstore image in the
dalex SDK. It CANNOT serve headless automation: it is a user build
whose adbd requires on-screen key authorization, and a fresh
`-wipe-data` boot leaves adb `unauthorized` with no dialog to accept
(verified 2026-11-15; `-prop ro.adb.secure=0` does NOT override the
user build's setting). An AVD pointing at it (`ramen_qa_api37`) was
created during P3 and is documented here as a dead end; it is not used
by any script default.

The QA image is therefore `system-images;android-36;google_apis;x86_64`
revision 7 (userdebug: adbd accepts the host key with no dialog). API 36
rather than 37 because the public stable repository indexes top out at
android-36 for every tag (verified 2026-11-15 across the android,
google_apis, and google_apis_playstore indexes); no API 37 google_apis
image is published there. When one ships, re-run AVD creation with
`-ImageSysdir`/`-Target` for it; the scripts take both as parameters.
The app targets SDK 37 and runs on API 36 with API 36 behavior; the
evidence JSON records the exact image, so the level difference is never
hidden.

Install record (work PC, muse-build SDK, free component, 2026-11-15):
package `system-images;android-36;google_apis;x86_64` rev 7, archive
`x86_64-36_r07.zip`, 1,895,447,397 bytes, SHA-1
`c6bf44bdcd885bb902b4ba752d111a073ad7a817` (matches the repository
index), SHA-256
`b1bb0769d0bed7698e61f203d7dc9bf6e7c37cd01a39d0d8788a11186bc78160`,
installed to
`C:\Users\muse-build\Android\Sdk\system-images\android-36\google_apis\x86_64`
(28 files, verified). No sdkmanager exists on the work PC, so the
package was fetched directly from Google's repository index
(`sys-img/google_apis/sys-img2-1.xml`) and verified by size + index
checksum before extraction. Where sdkmanager exists (PS5Killer), use
sdkmanager instead of a manual download.

### Why the AVD is created manually

Neither SDK on the work PC ships cmdline-tools, so no avdmanager exists
there. The AVD file format (one `.ini` + one `.avd/config.ini` under the
AVD home) is the emulator's own layout, so `new-ramen-qa-avd.ps1` writes
it directly and verifies with `emulator -list-avds`. The AVD lives in
muse-build's own AVD home and is named `ramen_qa_api36`, clearly a
Ramen Time QA AVD. No pre-existing AVD is touched: the script refuses to
overwrite, and `-Force` removes only this AVD's own files.

## AVD specification

Generic x86_64, API 36, `google_apis` (userdebug) image,
`PlayStore.enabled=false` (keeps Play Store provisioning out of a
disposable boot), 1080x2400 @ 420dpi, 4 cores, 4 GB RAM, 6 GB data
partition, SwiftShader rendering (`swiftshader_indirect`). Every run
boots with `-wipe-data -no-snapshot-load -no-snapshot-save`: the AVD
directory persists, the userdata image is recreated every run, so runs
are disposable and reproducible. The full key list is in
`new-ramen-qa-avd.ps1` (single source of truth for the config). The
smoke script passes the image directory explicitly via `-sysdir` so the
emulator binary and the system image may live in different SDKs.

## Signing separation rule (non-negotiable)

Emulator QA APKs are signed with muse-build's own pre-existing debug
keystore (`~/.android/debug.keystore`, SHA-256 `BAEA7EDF...`, the
work-PC debug key). That key is NOT the Pixel signing key (SHA-256
`8F69835B...`, dalex's debug keystore, unreadable from muse-build and
never copied anywhere). No key is generated by P3, no keystore is
copied, and the build configuration is unchanged: the keystore path is
supplied per-build via `-PramenDebugKeystore`. An emulator APK signed
with the QA key can never conflict with the Pixel install (different
device; the Pixel build also carries a different applicationId). If the
QA keystore is ever missing, the build fails loudly by design; do not
substitute the Pixel key.

## How to run (work PC)

```powershell
# 1. Create the AVD once (emulator binary from the dalex SDK, system
#    image from the muse-build SDK; writes only to muse-build's AVD home).
.\tools\qa\emulator\new-ramen-qa-avd.ps1 -SdkRoot 'C:\Users\dalex\AppData\Local\Android\Sdk' `
  -ImageSdkRoot 'C:\Users\muse-build\Android\Sdk' -AvdName ramen_qa_api36

# 2. Build the QA APK from a STAGED tree (never the dalex project).
#    ANDROID_HOME MUST be the muse-build SDK: the dalex NDK clang++
#    cannot execute as muse-build. Tasks MUST be :app-qualified:
#    unqualified assembleDebug also builds :controller-diagnostics,
#    which cannot compile on main (pre-existing defect, see below).
$env:JAVA_HOME = 'C:\Program Files\Android\Android Studio\jbr'
$env:ANDROID_HOME = 'C:\Users\muse-build\Android\Sdk'
.\gradlew.bat --no-daemon :app:assembleDebug :app:assembleDebugAndroidTest `
  -PramenDebugKeystore="$env:USERPROFILE\.android\debug.keystore"
# APK: C:\Users\muse-build\gradle-build\app\outputs\apk\debug\app-debug.apk
# (build-dir redirect; see the audit section above).

# 3. Smoke run (boots, installs, checks, tears down; evidence under
#    docs/evidence/emulator-<timestamp>/ in the staged tree).
.\tools\qa\emulator\run-emulator-smoke.ps1 -SdkRoot 'C:\Users\dalex\AppData\Local\Android\Sdk' `
  -ImageSdkRoot 'C:\Users\muse-build\Android\Sdk' `
  -AdbExe 'C:\Users\muse-build\Android\Sdk\platform-tools\adb.exe' `
  -ApkPath 'C:\Users\muse-build\gradle-build\app\outputs\apk\debug\app-debug.apk'

# 4. Instrumentation test (needs a separately booted QA emulator; the
#    smoke script tears its emulator down. EXPECTED TO FAIL on the
#    x86_64 emulator: see Demonstration. It compiles; it cannot run
#    GameActivity there.)
.\gradlew.bat --no-daemon :app:connectedDebugAndroidTest `
  -PramenDebugKeystore="$env:USERPROFILE\.android\debug.keystore"
```

The smoke script's safety guards (enforced in code, not convention):
every device adb command uses `-s emulator-<Port>`; the run refuses to
start if that serial is already listed; after boot the target must show
`ro.kernel.qemu=1` and an x86_64 ABI or the run aborts before install;
no uninstall, push, shell write, or `adb root` exists in the script;
screenshots come only from the emulator framebuffer. The phases are:
environment, launch, install, launch, rotation, background/restore,
permission-state capture (recorded, not judged), logcat crash scan,
teardown (always runs, kills only the emulator this run started).

### Pre-existing build defects found by P3 (not fixed here, except one)

- `gameplay/session.h` carried a `-Wlogical-op-parentheses` warning
  that failed the `-Werror` NDK/Gradle build, so NO APK was buildable
  from main via any repo-supported path. P3 bundles the one-line fix
  LOUDLY (parentheses making the existing `&&`-over-`||` precedence
  explicit; zero semantics change; see the DECISIONS.md entry, flagged
  for Boss's review/overrule). Without it this automation could never
  have run.
- `:controller-diagnostics` cannot compile on main: it shares the app
  controller sources but declares none of the three wireless
  dependencies, so `org.java_websocket.*` is missing from its
  classpath. This breaks unqualified `assembleDebug` and
  `verify-gameplay.ps1`'s task list. REPORTED, NOT fixed by P3 (out of
  scope; the fix is adding the same three pins to
  `controller-diagnostics/build.gradle.kts`). The procedure above works
  around it with qualified tasks.

## Instrumentation test

`SmokeLaunchTest` launches GameActivity with the `gfxProbe` extras
(render-only probe scene: never steps or saves campaign state) and
asserts RESUMED + a non-empty UiAutomation screenshot. GameActivity is
not exported, so the adb script cannot start it directly; the
instrumentation test is the in-process complement that WOULD prove the
JNI load + GLES setup. It needs
`androidx.test.ext:junit:1.2.1` (test-only dependency) and
`testInstrumentationRunner` in `app/build.gradle.kts`; neither changes
production behavior. The test asserts nothing about frame rate. It
compiles (`assembleDebugAndroidTest` green) but cannot execute on the
x86_64 QA emulator: see Demonstration.

## Demonstration (2026-11-15, work PC, PAULINOPOWER1)

Smoke run `docs/evidence/emulator-20261115-142320/`: PASS, 9/9 phases
(environment, launch, install, launch, rotation, background_restore,
permission_states, crash_scan, teardown). Emulator 37.2.13.0, AVD
`ramen_qa_api36`, image
`system-images\android-36\google_apis\x86_64\`, APK SHA-256
`8E3BA4A078932BCF66AA3F0AC9B1851D5FE91E72007D594B03EBE8644DF4F286`
(10,782,428 bytes, debug-signed with the QA key, built from this
push's tree). Evidence: `emulator-evidence.json` (verdict + phase
details + environment labels), three framebuffer screenshots
(`01-launcher.png`, `02-rotated.png`, `03-restored.png`), install log,
AVD config, dumpsys package capture, emulator stdout/stderr, and the
full logcat (5 MB) the crash scan ran over. What it proves: the
launcher activity installs, resumes, survives rotation and
background/restore, and produces no `FATAL EXCEPTION` mentioning the
package. What it does NOT prove: anything about GameActivity, JNI,
rendering, or gameplay (never started; cannot start on x86_64).

Instrumentation run `docs/evidence/instrumentation-20261115-1431/`:
FAIL, honestly recorded. JUnit XML: 1 test, 1 failure, 0.000 s:
"Test run failed to complete. Instrumentation run failed due to
Process crashed." Cause, verified: the APK ships only
`lib/arm64-v8a/libramentime.so`; GameActivity's native load has no
x86_64 library to load, so the process dies at startup. This is a
property of the build (arm64-only) meeting the emulator (x86_64), not
a game defect: the same APK runs on the arm64 Pixel. Follow-ups: run
the test on an arm64 emulator image (slow on x86 hosts; untested), or
add an x86_64 ABI to debug builds (build-config decision, not made
by P3). Until one lands, the instrumentation test is committed as a
compiling, documented, KNOWN-UNRUNNABLE-on-x86_64 check; do not report
it as passing.

## Replay files (P2 contract, what P3 does and does not do)

P3 consumes `.replay` files as the input language ONLY where smoke
checks drive gameplay. This push's checks drive lifecycle/UI, not
gameplay, so no replay is consumed here; the replay-driven gameplay
bridge (record emulator inputs into RAMENREPLAY v1, verify with
`verifyReplay`) is defined future work, not shipped. When it lands it
must honor the P2 contract in `docs/validation/replay-format.md`:
emulator-vs-emulator hash comparison only until float-text equivalence
between the emulator build and the host toolchain is proven; the exact
`REPLAY*` line format is preserved in evidence logs; emulator-only
state (frame timing, thermal, GPU) is never part of a replay hash and
is recorded separately. No part of P3 extends the replay hash surface.
Note the replay bridge ALSO needs GameActivity to run on the emulator,
so it is gated on the same arm64 follow-up as the instrumentation test.

## Gaps (honest, not hidden)

- GameActivity/JNI/render CANNOT run on the x86_64 QA emulator
  (arm64-only .so). This is the top gap: Tier 2 validates
  launcher/lifecycle only until an arm64 image or a debug x86_64 ABI
  build exists.
- Permission-flow UI driving is NOT scripted: the smoke run captures
  grant states via dumpsys but does not drive the app's permission
  dialogs. Driving them needs UI Automator work (future).
- No replay-driven gameplay on the emulator yet (see above; gated on
  the arm64 follow-up).
- No presented-frame timing exists anywhere (P0 finding); the emulator
  run measures no frame times at all.
- First boot of a wiped AVD is slow (minutes under SwiftShader); the
  boot timeout is 420 s by default and the run fails loudly past it.
- The PS5Killer emulator path is install-gated (see the audit above).
- `connectedDebugAndroidTest` needs a separately booted emulator; the
  smoke script does not orchestrate it (deliberate: one tool, one job).
- `:controller-diagnostics` does not compile on main (see above);
  unqualified Gradle builds fail until its dependencies are added.

## What P4 (passive Pixel telemetry) needs from this

- Tier 2 is real but BOUNDED: launcher/lifecycle integration is
  emulator-validated; JNI/render/gameplay is NOT emulator-validated
  (see the arm64 gap). P4 must not claim the emulator proves the JNI
  path; Pixel telemetry remains the only JNI/render evidence until the
  follow-up lands.
- The evidence JSON shape (`emulator-evidence.json`) is the manifest
  draft's `emulator` section plus environment labels; P4's telemetry
  records should reuse the same labeling discipline (context + build +
  evidence paths, never a blended status).
- The QA AVD is the standing emulator target for P4's pre-device
  checks; telemetry code must first pass the smoke run here before any
  Pixel opt-in build is cut. Telemetry code that touches GameActivity
  or JNI cannot be pre-validated on this emulator; say so in its
  evidence.
