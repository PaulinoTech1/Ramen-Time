# Work-PC build procedure: Ramen Time visual re-haul integration window

Date: 2026-11-10. Window: 17:00-18:00 EST. Base: main HEAD 10db7c0f.
Scope: build only. No Pixel install, no commit, no push.
Status: CONSOLIDATED FROM BRIEFED FACTS AND FILES IN THIS COPY. Nothing in
this document was run on the work PC as part of writing it.

## How to read this document

- A claim marked VERIFIED comes from a file in this repo copy. The source
  file is named next to the claim.
- A claim marked UNVERIFIED could not be verified from any file in this
  copy. Its source is given in parentheses (briefed fact, or coordinator
  log, neither of which is a file in this copy). Treat UNVERIFIED claims as
  things to confirm on the work PC before relying on them.
- No command, path, or result in this document was invented. Where the
  brief and a file disagree, the disagreement is listed in section 5 and
  the file wins until the coordinator rules otherwise.
- This document does not authorize any install to the Pixel. A Pixel
  install needs Boss's word, separately, in the moment.

## 0. Ground rules and stop conditions

1. Work only in a staged copy under
   `C:\Users\muse-build\ramen-workers\<name>\`. UNVERIFIED (briefed fact,
   not a file). The coordinator log names the integration staging directory
   as `C:\Users\muse-build\ramen-workers\integrated\`. UNVERIFIED
   (coordinator log 2026-11-10, not a file in this copy).
2. Never touch `C:\Users\dalex\AndroidStudioProjects\Ramen Time`.
   UNVERIFIED as a path (briefed fact, not a file; the string `dalex` does
   not appear in docs/pixel-main-reconciliation.md,
   docs/merge-cfbe49fd.md, or docs/build.md in this copy). VERIFIED in
   substance: docs/pixel-main-reconciliation.md records that the work PC
   holds an uncommitted working tree with Codex PC build-setup changes
   (`app/build.gradle.kts` package identity, `README.md`, `docs/build.md`,
   `tools/build-controller-diagnostics.ps1`, `docs/pixel-pc-build.md`,
   `pixel-build.properties`) and that a `git checkout -- .` on the PC
   would discard them, so commit or save them first.
3. Never install to the Pixel in this window. VERIFIED:
   docs/pixel-main-reconciliation.md (do not install the main-branch
   candidate over the Pixel game until the merge lands and the original
   signing key is available) and docs/build.md (never uninstall or clear
   personal app data as a shortcut; check connection and follow the
   approved device workflow before any future install).
4. The original signing key is the home PC's debug keystore (alias
   `androiddebugkey`, Android debug password convention). VERIFIED:
   docs/pixel-main-reconciliation.md. It is not on the work PC, not in
   GitHub, and cannot be recovered from the Pixel APK. A candidate signed
   with any other key cannot update v0.1.13 in place. Do not paste the
   keystore or any password in chat, do not send the file to an agent, and
   do not commit it.
5. Stop and escalate to the coordinator if any VERIFY step in section 4
   fails, if the build produces a different package identity than the one
   recorded before the build, or if an SSH call drops mid-command (see
   section 3). Do not retry a dropped command blindly.
6. `docs/pixel-pc-build.md` and `pixel-build.properties` are cited as
   sources in docs/pixel-main-reconciliation.md but are NOT present in
   this copy (checked 2026-11-10; both paths missing). Their contents
   could not be checked while writing this document. If the coordinator
   has them, confirm the staging, SDK, and version facts against them
   before the window.

## 1. Host build procedure

Purpose: prove the integrated tree compiles and the full host regression
passes on the work PC before the Android build runs.

### 1.1 Toolchain

VERIFIED from files in this copy (Windows host side):

- MSVC host runners, C++20, `/W4 /WX /O2`. Source: tools/verify-gameplay.ps1
  (host-environment record) and docs/build.md.
- CMake 3.22.1 and Ninja bundled with the Android SDK:
  `cmake/3.22.1/bin/cmake.exe` and `cmake/3.22.1/bin/ninja.exe` under the
  SDK root. Source: tools/build-native.ps1.
- NDK r29, version 29.0.14206865, Android Clang 21.0.0. Source:
  docs/native-tool-install.md and tools/build-native-direct.ps1.
- Host test runners are `.cmd` files run as `cmd /c tests\run-<name>.cmd`.
  Source: docs/build.md and tools/verify-gameplay.ps1.

UNVERIFIED (coordinator log 2026-11-10, not a file in this copy):

- Work-PC host toolchain: llvm-mingw clang 23.1.5, ninja 1.13.2, SDK
  cmake 3.22.1.
- A trial host build is running, staged under
  `C:\Users\muse-build\ramen-workers\trial`. Corroborated after this
  document was drafted: main-agent memory records the trial host build
  COMPILED 284/284 targets on the work PC 2026-11-10, ctest 141/141 green,
  profile_bench OK. The trial tree was pre-renderer main, hence 141 not
  142, and the work PC is now a verified second host-build machine.
  Source: MEMORY.md update, not a file in this copy. The trial build's
  commands are still not in any file in this copy.

### 1.2 Host build commands

VERIFIED (Linux/VM form, from tools/build-and-test.sh in this copy):

```bash
./tools/build-and-test.sh [--clean]
```

What that script does, in order: `cmake -S <root> -B <root>/build
-DCMAKE_BUILD_TYPE=Release`; `cmake --build <root>/build -j<NPROC>`;
`ctest --test-dir <root>/build -j<NPROC> --output-on-failure`; then
`<root>/build/profile_bench`. The script's gate is ALL ctest suites green
plus the profile_bench determinism check. The script states the gate as
142 suites. VERIFIED: tools/build-and-test.sh and a count of 142
`add_test` entries in CMakeLists.txt in this copy.

UNVERIFIED: the exact cmake/ninja command lines for the work-PC host
build (llvm-mingw based). No file in this copy contains them, so this
document does not print them. The coordinator must supply them from the
trial build record at the window, or run the Windows host verification
below instead.

VERIFIED (Windows form, from tools/verify-gameplay.ps1 in this copy):

```powershell
powershell -File tools/verify-gameplay.ps1 -Label <label>
```

That wrapper runs the Gradle tasks in section 2.2, then every `cmd /c
tests\run-<runner>.cmd` runner, then the host profile bench, and writes
redacted logs plus exit codes under a new `docs/evidence/<label>-<timestamp>/`
directory. It never installs or cleans. Note: the wrapper's runner list
in this copy ends at `render-cost`; integrated suites added by the
visual re-haul are not in it until the coordinator applies their
registration. Do not treat a wrapper pass as proof the new suites ran
unless their runners are in the list.

### 1.3 What success looks like (host)

- `cmake --build` exits 0 with no errors. VERIFIED procedure:
  tools/build-and-test.sh.
- `ctest` reports every suite passed. VERIFIED base gate: 142 suites in
  this copy. UNVERIFIED for the integrated tree: the coordinator log
  expects 142 + 19 new suites = 161 if all original-stream suites land,
  plus landed backfill suites. Confirm the expected count from the
  integration plan before the window; do not declare green on 142 if the
  integrated tree registers more.
- `profile_bench` exits 0. VERIFIED: tools/build-and-test.sh.
- Known in-copy caveat: `HudTextChecks.java` references a missing
  `HudText.combatCue(int, int)`. VERIFIED: docs/pixel-main-reconciliation.md.
  The `:app:assembleDebug` build passes despite it, but unit-test
  compilation fails on it. If `:app:testDebugUnitTest` fails on that
  symbol, that is the known defect, not a new regression. Record it; do
  not fix it in the window without the coordinator's word.

### 1.4 Known failure: CMake/Ninja native configure stall

VERIFIED: docs/native-tool-install.md records as UNRESOLVED that CMake
configure via tools/build-native.ps1 stalled at compiler ABI detection
(it compiled the compiler-identification object but did not finish its
Ninja probe). The document states explicitly that this is not a
successful CMake build. Consequence for the window: do not claim the
CMake/Ninja native path is proven on the work PC. If the host build uses
tools/build-native.ps1 and stalls the same way, stop, preserve the log,
and escalate; do not force it to pass. The direct-compile fallback that
did pass is tools/build-native-direct.ps1 (NDK clang++ direct compile of
native.cpp to `.tools/libramentime.so`). VERIFIED:
tools/build-native-direct.ps1 and docs/native-tool-install.md. A compiled
shared library is not a playable game; that document says so directly.

## 2. Android build procedure

Purpose: produce one signed-or-unsigned debug APK from the integrated
tree, verify its signature, and report its path, size, and identity.
No install in this window.

### 2.1 Staging

1. Stage the integrated tree under
   `C:\Users\muse-build\ramen-workers\integrated\`. UNVERIFIED
   (coordinator log 2026-11-10, not a file in this copy).
2. `local.properties` sets `sdk.dir` to the muse-build SDK copy.
   UNVERIFIED (briefed fact, not a file; no `local.properties` exists in
   this copy and no file in this copy records the muse-build SDK path
   `C:\Users\muse-build\Android\Sdk`). Corroborated after this document
   was drafted: main-agent memory records the M14 work-PC build, where
   muse-build had no read on the dalex project path so JDK ZipFS close
   failed on jars, and the workarounds in place are an SDK under
   muse-build with buildDir redirected. Source: MEMORY.md update, not a
   file in this copy. Confirm the file exists in the
   staged copy and that the path it names exists on the work PC before
   running Gradle. The in-copy SDK reference is
   `$env:LOCALAPPDATA/Android/Sdk` (tools/build-native-direct.ps1,
   tools/build-native.ps1 default parameter), which is the dalex-side
   default, not the muse-build copy. Do not assume the two are the same.
3. The build directory is redirected by
   `C:\Users\muse-build\.gradle\init.d\redirect-build-dir.gradle`.
   UNVERIFIED (briefed fact, not a file). Corroborated in substance by
   the M14 note above (buildDir redirected, MEMORY.md, not a file in this
   copy). Confirm the init script exists
   on the work PC before the build; if it does not, the build output goes
   to the default location and the APK path in section 2.3 must be
   re-checked, not assumed.
4. Verify the staged copy is the integrated tree (confirm the integration
   commit or file list with the coordinator) before building. A build of
   the wrong tree is wasted time in a one-hour window.

### 2.2 Toolchain and Gradle command

VERIFIED from files in this copy:

- Gradle 9.6.0. Source: gradle/wrapper/gradle-wrapper.properties
  (`gradle-9.6.0-bin.zip`).
- AGP 9.5.0. Source: build.gradle.kts
  (`id("com.android.application") version "9.5.0"`).
- Android Studio JBR OpenJDK 25. Source: docs/build.md and
  tools/verify-gameplay.ps1 (`$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'`).
  The briefed quoted form `set "JAVA_HOME=..."` is the cmd-shell form;
  it does not appear in any file in this copy, which uses the PowerShell
  `$env:JAVA_HOME` form. UNVERIFIED as a command (briefed fact, not a
  file). Use the PowerShell form when running from PowerShell, and confirm
  the cmd form with the coordinator before using it from cmd. See
  section 5.
- NDK 29.0.14206865, CMake 3.22.1, compileSdk 37, minSdk 29, targetSdk 37,
  build-tools 36.0.0. Source: app/build.gradle.kts, docs/build.md,
  docs/native-tool-install.md.
- Full official Gradle task list (VERIFIED, tools/verify-gameplay.ps1
  and docs/build.md):

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
.\gradlew.bat :app:assembleDebug :app:assembleDebugAndroidTest :app:testDebugUnitTest :app:lintDebug :controller-diagnostics:assembleDebug --console=plain
```

- Minimum task for the window, if time is short (VERIFIED task name,
  docs/build.md and docs/pixel-main-reconciliation.md):

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
.\gradlew.bat :app:assembleDebug --console=plain
```

Run the full list if the window allows; run the minimum only if the
coordinator explicitly trades the unit-test and lint signal for time.
Record which one was run.

### 2.3 APK identity: the second-app trap

Read this before reporting any version number.

VERIFIED: app/build.gradle.kts in this copy sets
`namespace = "com.ramentime.game"`, `applicationId = "com.ramentime.game"`,
`versionCode = 1`, `versionName = "0.1.0"`. docs/build.md states the
ordinary app Gradle APK has a different identity and would create a
second app, and that the Pixel game is `com.ramentime.controllers`.

VERIFIED: docs/pixel-main-reconciliation.md records the Pixel game as
`com.ramentime.controllers`, code 13, name 0.1.13, and the 2026-11-09 main
candidate as code 14, name 0.1.14, 8,894,787 bytes unsigned. That code 14
identity came from uncommitted work-PC changes to app/build.gradle.kts,
not from main. A clean main checkout builds code 1 / 0.1.0 as
`com.ramentime.game`.

Consequence: `:app:assembleDebug` from the integrated tree produces a
second app (`com.ramentime.game`), not an update to the Pixel game. That
is the expected outcome for this window. Precedent: main-agent memory
records the M14 build (main 10db7c0f) as `:app:assembleDebug` BUILD
SUCCESSFUL with APK `com.ramentime.game` v0.1.0 installed as a second app
on Pixel 58270DLCQ004Q8, launched with no crash in first seconds. Source:
MEMORY.md update, not a file in this copy. The update path to the Pixel
game is different: tools/prepare-pixel-update.ps1 with the original
signing keystore, which builds via tools/build-controller-diagnostics.ps1
targeting `com.ramentime.controllers`. VERIFIED:
docs/pixel-update-integration.md and tools/prepare-pixel-update.ps1. Do
not run that path in this window, and do not report the Gradle APK as a
Pixel update.

### 2.4 Signature verification

VERIFIED apksigner forms in this copy (both are for APKs built by the
diagnostics/update path, not for the plain Gradle APK):

- `apksigner.bat verify --verbose <apk>`. Source:
  tools/build-controller-diagnostics.ps1.
- `apksigner.bat verify --print-certs <apk>`. Source:
  tools/prepare-pixel-update.ps1 (used to compare the candidate cert
  against the installed APK cert).

No file in this copy records an apksigner verify step for
`app/build/outputs/apk/debug/app-debug.apk`. UNVERIFIED: the exact verify
invocation for the Gradle APK in this window. The coordinator must
confirm it at the window; the `--print-certs` form is the one to use if
the signing certificate needs to be compared against the Pixel baseline
(`ebe76e91...732a`, VERIFIED: docs/pixel-main-reconciliation.md). Record
the full verify output. A verify failure is a failed build, not a warning
to note and continue.

### 2.5 APK size and identity reporting

Report all of the following for the built APK, in the window log:

1. Full path to the APK. VERIFIED default Gradle output location:
   `app/build/outputs/apk/debug/app-debug.apk` (docs/build.md). If the
   build-dir redirect init script (section 2.1, UNVERIFIED) is in effect,
   the path differs; report the actual path found, not the default.
2. Size in bytes. VERIFIED practice: docs/pixel-main-reconciliation.md
   records the 2026-11-09 candidate as 8,894,787 bytes unsigned. Report
   the integrated APK the same way, in bytes, and state whether it is
   signed or unsigned.
3. SHA-256 hash. VERIFIED tool: `Get-FileHash -Algorithm SHA256` is used
   in tools/verify-gameplay.ps1 (source fingerprint). Report the full hash.
4. Package, version code, and version name, read from the built APK (not
   from the source file). The expected values for a clean main checkout
   are `com.ramentime.game`, 1, 0.1.0 (VERIFIED: app/build.gradle.kts).
   If the built APK reports anything else, stop and confirm with the
   coordinator before reporting success; the identity change may be an
   uncommitted PC change, not the integrated tree.
5. The apksigner verify result (section 2.4) and the signing certificate
   SHA-256 if `--print-certs` was used. Compare it against the Pixel
   baseline `ebe76e91...732a` (VERIFIED:
   docs/pixel-main-reconciliation.md). A mismatch against that baseline
   means the APK cannot update v0.1.13 in place; that is expected for a
   muse-build-signed build and is not by itself a failure, but it must be
   stated, not left implicit.

### 2.6 What success looks like (Android)

- `BUILD SUCCESSFUL` from Gradle with exit code 0. VERIFIED procedure:
  docs/build.md.
- The APK exists at the reported path, with size and SHA-256 recorded.
- apksigner verify passes (section 2.4).
- Identity reported as built, with the second-app consequence stated
  (section 2.3).
- No install attempted. No `adb install`, no uninstall, no data clear.
  VERIFIED stop rule: docs/pixel-main-reconciliation.md and docs/build.md.

## 3. SSH quirks

All five items in this section are UNVERIFIED (briefed facts, not files).
No file in this copy mentions SSH, StrictHostKeyChecking, remote shell
behavior, or service restarts. The work PC is identified in
docs/pixel-main-reconciliation.md as `paulinopower1`, Tailscale
100.89.136.8 (VERIFIED), and the SSH user in the brief is `muse-build`
(UNVERIFIED, briefed fact, not a file).

1. The remote shell is cmd, not PowerShell and not bash. UNVERIFIED
   (briefed fact). Consequence: use cmd syntax on the remote side
   (`set "VAR=value"`, `&` chains as briefed), not PowerShell `$env:`
   syntax and not Unix pipes, unless the coordinator confirms otherwise.
   The PowerShell forms in section 2.2 are for a local PowerShell session
   on the work PC, not for a remote cmd shell.
2. Commands are chained with `&`. UNVERIFIED (briefed fact). Consequence:
   keep each remote invocation short and single-purpose so a failure in
   one step does not silently carry into the next.
3. There is no remote `head`, `tail`, or `grep`. UNVERIFIED (briefed
   fact). Consequence: do not pipe remote output through those tools.
   Read full logs back, or use the remote shell's own output handling as
   the coordinator directs. Do not invent a remote filtering command.
4. SSH uses `-o StrictHostKeyChecking=accept-new`. UNVERIFIED (briefed
   fact). Consequence: the first connection to a new host key is accepted
   and recorded. Confirm the host key fingerprint with the coordinator on
   first connect; do not override a changed-key warning.
5. Service restarts can interrupt calls while remote side effects
   complete. UNVERIFIED (briefed fact). Consequence: a dropped or failed
   call does NOT prove the remote command did not run. After any dropped
   call, re-check state on the work PC (build directory contents, APK
   path, log tail as the coordinator directs) before re-running anything.
   Never re-run a build or install step blindly after an interruption;
   a second run over a half-finished first run wastes the window and can
   corrupt the output.

## 4. Checklist for the final window (17:00-18:00 EST)

Work the list top to bottom. Each VERIFY step must pass before the next
build step starts. Record the result of every step in the window log.

### 4.1 Before the window (coordinator, before 17:00)

- [ ] VERIFY: integrated tree is staged under
      `C:\Users\muse-build\ramen-workers\integrated\` and matches the
      integration file list. UNVERIFIED path (coordinator log).
- [ ] VERIFY: `local.properties` exists in the staged copy, `sdk.dir`
      names an existing SDK on the work PC. UNVERIFIED (briefed fact).
- [ ] VERIFY: `C:\Users\muse-build\.gradle\init.d\redirect-build-dir.gradle`
      exists on the work PC, or the APK path in section 2.5 is re-checked.
      UNVERIFIED (briefed fact).
- [ ] VERIFY: the expected ctest suite count for the integrated tree is
      written down (base 142 VERIFIED in this copy; integrated total per
      the integration plan, UNVERIFIED in this copy). Do not declare
      green against the wrong total.
- [ ] VERIFY: the expected APK identity for the integrated build is
      written down (clean main: `com.ramentime.game`, 1, 0.1.0, VERIFIED
      in this copy; anything else needs the coordinator's note).
- [ ] VERIFY: the exact host-build cmake/ninja command lines for the
      work PC are on hand, or the decision to use
      tools/verify-gameplay.ps1 instead is recorded. UNVERIFIED commands
      (no file in this copy contains them).
- [ ] VERIFY: SSH to the work PC works and the host key is confirmed.
      UNVERIFIED (briefed fact; see section 3, item 4).

### 4.2 Host build (17:00-17:30 target)

- [ ] RUN: host build from section 1.2 (work-PC command lines as
      supplied by the coordinator, or `tools/verify-gameplay.ps1`).
- [ ] VERIFY: build exit code is 0. Record the log location.
- [ ] VERIFY: ctest reports every suite passed against the expected
      count from 4.1. Record passed/failed counts, not just "green".
- [ ] VERIFY: `profile_bench` exits 0 (Linux form) or the host bench
      step in tools/verify-gameplay.ps1 exits 0 (Windows form).
- [ ] VERIFY: if `:app:testDebugUnitTest` fails only on the known
      `HudText.combatCue` defect (section 1.3), record it as the known
      defect. Any other failure is a real failure; stop and escalate.
- [ ] VERIFY: if tools/build-native.ps1 stalls at CMake ABI detection,
      stop, preserve the log, escalate. Do not force it (section 1.4).

### 4.3 Android build (17:30-17:50 target)

- [ ] VERIFY: `local.properties` and the build-dir redirect are still as
      confirmed in 4.1 (re-check after the host build; a host build must
      not have moved them).
- [ ] RUN: the Gradle command from section 2.2 (full list preferred,
      minimum `:app:assembleDebug` only on the coordinator's explicit
      call). Record which list was run.
- [ ] VERIFY: Gradle reports `BUILD SUCCESSFUL`, exit code 0.
- [ ] VERIFY: the APK exists at the reported path. Record path, size in
      bytes, and SHA-256 (section 2.5).
- [ ] VERIFY: apksigner verify passes; record the full output and the
      certificate SHA-256 if `--print-certs` was used (section 2.4).
- [ ] VERIFY: package, version code, and version name read from the
      built APK match the expected identity from 4.1. If they do not,
      stop and confirm with the coordinator.
- [ ] VERIFY: no install was attempted. No `adb install`, no uninstall,
      no data clear, no device launch as part of this window.

### 4.4 Close-out (17:50-18:00)

- [ ] VERIFY: window log contains, for both builds: commands run, exit
      codes, log locations, APK path/size/SHA-256, apksigner result,
      APK identity, and any UNVERIFIED claim that was confirmed or
      refuted on the work PC.
- [ ] VERIFY: every UNVERIFIED claim in this document that the window
      settled is written down with what was actually found, so the next
      run of this procedure does not re-guess it.
- [ ] VERIFY: the staged integrated tree is left intact for the
      coordinator. No cleanup, no commit, no push from this window.
- [ ] REPORT: host result, Android result, APK path/size/hash/identity,
      apksigner result, and any failed VERIFY step, to the coordinator.
      A failed VERIFY step is reported as a failure with its evidence,
      not smoothed over.

## 5. Disagreements between the brief and the files in this copy

1. JAVA_HOME syntax. The brief gives the quoted cmd form
   `set "JAVA_HOME=..."`. Every file in this copy uses the PowerShell
   form `$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'`
   (docs/build.md, tools/verify-gameplay.ps1, docs/nightmare-playtest-checklist.md,
   docs/session-delivery.md, README.md). The two forms belong to
   different shells, so this is a shell mismatch, not a value mismatch.
   The cmd form is UNVERIFIED in this copy. Confirm before using it.
2. APK identity. The briefed integration build is `:app:assembleDebug`.
   In this copy that task builds `com.ramentime.game`, code 1, name
   0.1.0 (app/build.gradle.kts), while the Pixel game is
   `com.ramentime.controllers`, code 13, name 0.1.13, and the 2026-11-09
   candidate was code 14, name 0.1.14 only because of uncommitted
   work-PC changes (docs/pixel-main-reconciliation.md). A clean main
   checkout does not produce code 14. The integration build must confirm
   which identity it actually produces (section 2.3).
3. CMake/Ninja native path. Any reading of the brief that treats the
   CMake/Ninja native build as proven on the work PC is contradicted by
   docs/native-tool-install.md, which records the CMake configure stall
   as UNRESOLVED and states it is not a successful CMake build
   (section 1.4).
4. Missing cited sources. docs/pixel-main-reconciliation.md cites
   `docs/pixel-pc-build.md` and `pixel-build.properties` as the records
   of the work-PC build setup, the v0.1.13 baseline, and the reserved
   v0.1.14 code and name. Neither file exists in this copy. The briefed
   facts that would have come from them (muse-build SDK copy path,
   redirect-build-dir init script, local.properties contents, staging
   layout) are therefore all UNVERIFIED here.
5. Host toolchain. The briefed work-PC host toolchain (llvm-mingw clang
   23.1.5, ninja 1.13.2, SDK cmake 3.22.1, trial under
   `ramen-workers\trial`) comes from the coordinator log only. Files in
   this copy record different host tooling: MSVC host runners
   (tools/verify-gameplay.ps1), g++ on the VM (tools/build-and-test.sh),
   and SDK-bundled CMake 3.22.1 / Ninja 1.10.2-era tooling
   (docs/native-tool-install.md records Ninja 1.10.2; tools/build-native.ps1
   uses the SDK cmake/ninja). The llvm-mingw toolchain is UNVERIFIED in
   this copy, and no file here gives its cmake/ninja command lines.

## Sources

VERIFIED (files in this copy, read 2026-11-10):

- docs/pixel-main-reconciliation.md (2026-11-09)
- docs/merge-cfbe49fd.md (2026-11-09)
- docs/build.md
- docs/pixel-update-integration.md (2026-11-08)
- docs/native-tool-install.md (2026-11-07)
- docs/nightmare-playtest-checklist.md, docs/session-delivery.md, README.md
  (JAVA_HOME PowerShell form)
- build.gradle.kts (AGP 9.5.0), app/build.gradle.kts (NDK, CMake, SDK,
  identity), gradle/wrapper/gradle-wrapper.properties (Gradle 9.6.0)
- tools/build-and-test.sh (host gate, 142 suites), CMakeLists.txt (142
  add_test entries, counted)
- tools/verify-gameplay.ps1 (Gradle task list, runners, evidence layout,
  Get-FileHash fingerprint)
- tools/build-native.ps1, tools/build-native-direct.ps1,
  tools/build-controller-diagnostics.ps1, tools/prepare-pixel-update.ps1

UNVERIFIED (briefed facts or coordinator log, not files in this copy):

- muse-build SDK copy at `C:\Users\muse-build\Android\Sdk`
- `C:\Users\muse-build\.gradle\init.d\redirect-build-dir.gradle`
- staging under `C:\Users\muse-build\ramen-workers\<name>\` and
  `...\integrated\`; trial under `...\trial`

Corroborated during this task by a MEMORY.md update (not a file in this
copy, received after the first draft): trial host build compiled 284/284
targets on the work PC 2026-11-10, ctest 141/141 green, profile_bench OK
(trial tree was pre-renderer main, hence 141 not 142); M14
`:app:assembleDebug` BUILD SUCCESSFUL with `com.ramentime.game` v0.1.0
installed as a second app on Pixel 58270DLCQ004Q8; SDK under muse-build
and buildDir redirected are the in-place workarounds for muse-build
having no read on the dalex project path (JDK ZipFS close failure). The
underlying paths and commands are still not verified from any file in
this copy.
- `local.properties` `sdk.dir` contents
- quoted `set "JAVA_HOME=..."` cmd syntax
- llvm-mingw clang 23.1.5, ninja 1.13.2, SDK cmake 3.22.1 (host toolchain)
- trial host build status and commands
- SSH user `muse-build`; all five SSH quirks in section 3
- the `C:\Users\dalex\AndroidStudioProjects\Ramen Time` path string
- the exact apksigner verify invocation for the plain Gradle APK
- the integrated-tree ctest suite total (161 expected per coordinator log)
