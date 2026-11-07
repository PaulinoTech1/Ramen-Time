# Flight, ammunition and cooperative support delivery

2026-11-07. Latest artifact: [ramen-time-session-debug.apk](../artifacts/ramen-time-session-debug.apk). APK SHA256: session-apk-hash.txt. Native ARM64 build installed on the Pixel and rendered successfully. Final arena is paused; press Cross to join/resume and restart the fight if desired. Current slots are unassigned after cold-restart testing.

## Assessment and contract

High confidence: inspected implementation, focused host checks, APK compilation/signature verification, installation, visible flight and stocked-supply screenshot, pause/settings UI checks. Unknown: new cooperative feel, human counterplay throughout a complete fight, new per-player feedback isolation and hardware reconnect acceptance. Earlier owner acceptance applies to controls and practice victory, not the expanded encounter.

Goal: satisfy more ammunition and flying chicken requests, then make a useful bounded cooperative improvement while the owner is away. Preserve accepted input controls, deterministic fixed-step gameplay, two-player hardware scope with four slots, offline operation and Android protections. No later phases/open-world expansion or premature Domain unlock.

| Assumption | Status | Consequence / validation |
|---|---|---|
| Keep the existing XZ combat model for this increment | Explicit design choice | Aerial hit heights are assisted presentation; full3D collision is deferred, tested planar flight hits remain possible |
| Existing Cross confirm can serve as hold-to-revive in combat | Implemented, host tested; physical test pending | Verify accidental activation and readability with both owners' controllers |
| Four-player simulation tests stand in only for software coverage | Verified limit | No claim of four physical controllers or hub compatibility |
| Short stationary rounds provide only smoke evidence | Verified limit | Longer representative cooperative profiling remains necessary |

## Changes

- Start12 eggs, cap24; eight permanent refill piles give3 eggs every15 ticks. No finite ammunition exhaustion.
- Flight state with takeoff, bounded translation, wing motion, shadow and landing between attack cycles. Airborne boss stays damageable.
- Correct swept hit projection to use the moving boss center. The off-center regression failed before correction; it now passes. See flight-hit-regression-before.log.
- Grounded circle separation for players/boss with bounded wall handling; dodge and airborne boss do not obstruct.
- Hold Cross near downed teammates for1.5 seconds to restore50HP/minimum6eggs; one second of damage protection. Interruption, two-helper and no-self-rescue cases tested.
- Private preference persistence; rumble enabled separate from intensity; arena returns controller assignment state to lobby.
- Pause/focus loss clears actions/feedback and switches rendering to on demand. Compact HUD retains attack warnings and revive progress.
- Bounded callback/JNI timing instrumentation and repeatable device smoke driver.

## Exact implementation files

Created: gameplay/collision.h; tests/cooperative_tests.cpp; tests/run-cooperative.cmd; app/src/main/java/com/ramentime/game/controllers/FrameTiming.java; tests/FrameTimingTest.java; tools/device-session-smoke.py.

Modified: gameplay/arena.h; gameplay/bosses/golden_chicken.h; app/src/main/cpp/native.cpp; app/src/main/java/com/ramentime/game/controllers/GameActivity.java, Controllers.java, ControllerActivity.java, Feedback.java, AndroidFeedback.java; tests/arena_tests.cpp; tests/boss_tests.cpp; CMakeLists.txt. Test runner tests/run-boss.cmd is retained with the boss checks.

Documentation updated: README.md; docs/architecture.md; docs/performance.md; docs/game_design.md; docs/controllers.md; docs/known_issues.md; docs/agent_handoff.md. Created this report, docs/session-device-summary.md and the exact session evidence files listed in session-files.txt. Build artifacts: artifacts/ramen-time-session-debug.apk; updated aliases ramen-time-arena-debug.apk and ramen-time-phase1-debug.apk. Prior controls and pre-session Phase I baseline APKs retained. Intermediate .tools outputs are local build/test artifacts. No source-control commit or push performed.

Project structure remains app(Java/JNI/rendering), gameplay(pure simulation/boss/collision), tests, tools, artifacts and docs. No new framework/dependency or permissions.

## Build and verification

Toolchain used: installed NDK29.0.14206865/Clang21, SDK37 android.jar, SDK build-tools36.0.0, Android Studio JBR25 (javac --release17), MSVC2022 host compiler. CMake3.22.1 is installed but not a successful build path. Gradle9.6/AGP9.5 source configuration remains unresolved; direct pinned NDK/SDK bootstrap works. Native C++20 warnings treated as errors, stack protector, RELRO/NOW and16KiB ELF page alignment retained. Java compatibility API deprecation and JDK signing-tool warnings were not hidden.

```powershell
$env:JAVA_HOME='C:\Program Files\Android\Android Studio\jbr'
powershell -File tools/build-controller-diagnostics.ps1 -IncludeNative
cmd /c tests\run-arena.cmd
cmd /c tests\run-boss.cmd
cmd /c tests\run-cooperative.cmd
& "$env:JAVA_HOME/bin/javac.exe" --release 17 -d .tools/controller-tests app/src/main/java/com/ramentime/game/controllers/Assignments.java app/src/main/java/com/ramentime/game/controllers/FrameTiming.java tests/ControllerAssignmentsTest.java tests/FrameTimingTest.java
& "$env:JAVA_HOME/bin/java.exe" -cp .tools/controller-tests ControllerAssignmentsTest
& "$env:JAVA_HOME/bin/java.exe" -cp .tools/controller-tests FrameTimingTest
```

PASS: arena tests; boss ammo/flight/geometry/damage/seed/cleanup tests; cooperative revive/collision tests and60000 randomized four-slot ticks with periodic resets/same-compiler repeatability; timing tests;18 assignment checks. These are software tests, not hardware acceptance. PASS: native bootstrap build/signature v3 verification; adb install -r; launch; observed flight/24-egg HUD; short automated device rounds; settings flags persisted across cold restarts and restored; lobby return/re-entry; final paused HUD. Logs: session-{arena,boss,cooperative,timing,assignment}-tests.log, session-build.log, session-install.log, session-launch.log and session-settings-test.log.

FAILED then corrected: off-center swept hit regression. BLOCKED: private preferences run-as read because package is not debuggable; UI evidence used, no protection bypass. Prior Gradle/CMake issues remain unresolved. NOT RUN: sanitizer, complete human fight victory, physical new-revive/flight/collision acceptance, new-controller assignment roundtrip, rumble isolation, input/haptic latency, three/four controllers, external-display acceptance, long-duration leak/thermal benchmark.

Device smoke ran192.938 host seconds including overhead; see session-device-summary.md for exact6000 retained callback observations, memory and endpoint thermal readings with scope limits. No sustained displayFPS or performance improvement claim.

## Residual scope and next milestone

Egg height/flight are assisted primitive presentation; hits are planar. No table cover, full animation/audio, authentic market, later phases, poison, grabbing, save, world streaming or campaign ending. New prototype victory grants no Domain. Prior accepted control APK remains available for rollback. Next: two-player owner acceptance of refill availability, flight hits, body collision, hold-Cross revive, reconnect and independent feedback. Resolve observed issues before Phoenix Flower.
