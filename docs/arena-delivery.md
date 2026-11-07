# Native arena delivery - 2026-11-07

## Assessment

High confidence: a native ARM64 arena APK builds through the SDK/NDK bootstrap, installs and renders on the physical Pixel 10 Pro XL. Device renderer string: OpenGL ES 3, PowerVR D-Series DXT-48-1536. No Vulkan or Tensor performance claim follows from that string.

Host tests pass for the four-slot simulation and assignment policy. Two controllers are physically enumerated, but independent controller movement/throwing and gameplay-triggered haptic isolation have NOT been demonstrated in this arena yet. Earlier owner-confirmed standard rumble and join tests remain separate evidence.

## Contract and assumptions

Goal: a small shared arena with independently controlled players, renewable eggs, pooled throwing, target damage and per-player feedback. This is target practice, not the complete Golden Chicken or Worcester Public Market opening.

| Assumption | Status | Consequence / validation |
|---|---|---|
| Reported X/Y and Z/RZ map to movement and aim | Reported ranges verified; live use pending | User must move both sticks on both controllers; axis action remapping is follow-up |
| SDK-only native packaging is acceptable during Gradle diagnosis | Explicitly documented bootstrap | Native source/toolchain remain ARM64 C++; restore full Gradle/CMake workflow before release |
| One shared fixed camera fits bounded arena | Device rendering inspected | Shared camera follows no city; wider world needs framing changes |

Right stick aims in this fixed-camera prototype; camera orbit is not implemented. Eggs refill automatically while standing on each player's pad; Square interaction and charged R2 throws are future work. No new dependencies or runtime permissions beyond existing VIBRATE.

## Changes

Created:
- `gameplay/arena.h`: four player records, independent positions/velocity/health/inventory/facing, connection gating, 64 owned projectiles, renewable supplies, swept target collision and event flags.
- `tests/arena_tests.cpp`, `tests/run-arena.cmd`: deterministic host checks.
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`: lifecycle, one render thread, batched input/snapshot JNI, HUD, controls and player-addressed feedback.
- `tools/build-native-direct.ps1`: pinned NDK compile/link bootstrap.

Modified:
- `app/src/main/cpp/native.cpp`: JNI arena entrypoints and original box-based placeholder market, numbered players, target, projectiles, shared oblique camera and per-face brightness. Retains legacy single-player entrypoints for MainActivity compatibility; active lobby launches GameActivity.
- `ControllerActivity.java`: START NATIVE ARENA transfers identities, device IDs, ambiguity state, dead zone and feedback settings.
- `Controllers.java`: joystick-only motion filtering prevents the composite controller's touchpad/mouse events from overwriting stick values.
- Both Android manifests: internal landscape GameActivity; diagnostic module declares ES3 requirement.
- `tools/build-controller-diagnostics.ps1`: `-IncludeNative` compiles and packages the native library; default remains diagnostics-only.
- `CMakeLists.txt`: registers host arena tests.
- Current architecture/build/README/handoff/known-issues documentation updated.

Artifact: `artifacts/ramen-time-arena-debug.apk`. Debug application ID remains `com.ramentime.controllers` to reuse the installed controller test application; it is not a production release.

## Verification

PASS: `cmd /c tests\run-arena.cmd` (MSVC /W4 /WX). Checks independent movement/inventories/events, disconnect freeze, renewable ammo, defeat without upgrades, pool exhaustion without ammo consumption, repeated four-player simulation, finite input handling, bounds and swept collision. Source-level four-player tests do not prove four physical controllers.

PASS: 18 pure Java assignment checks (`arena-assignment-tests.log`).

PASS: `powershell -File tools/build-controller-diagnostics.ps1 -IncludeNative` (`arena-sdk-build.log`). Uses installed NDK r29 29.0.14206865 / Clang 21, API 29 ARM64, C++20, warnings-as-errors, stack protection, static C++ runtime, RELRO/NOW and 16KB max-page alignment; Java --release 17; API37 headers; build-tools36 d8/aapt2/zipalign/apksigner. APK signature verification passed. Java reports deprecated window-inset API usage (needed by current API29-compatible layout implementation); apksigner emits JDK25 native-access warnings. Neither warning was hidden or treated as successful production readiness.

PASS: ADB install (`arena-install.log`), lobby launch (`arena-launch.log`) and actual GameActivity native scene (`arena-scene-ui.xml`, `arena-scene.png`). JNI and GLSurfaceView shader/resource initialization ran on physical Pixel.

PASS: device touch smoke test (ADB-generated touch events, not physical controller input): spawn and renewable pickup (`arena-touch-ui.xml`); move off supply, aim toward target, throw; target health 100 -> 90 and inventory 8 -> 7 (`arena-hit-ui.xml`). Screenshot inspected and initial camera-depth floor occlusion corrected before this result. Touch-slot publication was also corrected after live neutral controller events initially cleared it.

PASS, limited: native Activity resumed after opening Android Settings and navigating back; same process-local player remained rendered (`arena-before-pause-ui.xml`, `arena-after-pause-ui.xml`). No settings changed. This is not process-death restoration or exhaustive GPU recovery proof. A separate HOME/explicit-launcher test returned to lobby; do not cite that as preservation of the active game screen.

FAILED/CORRECTED: initial integrated compile found Egg type name collision with legacy simulation; arena projectile renamed ArenaEgg. Full final native build passed afterward. An initial host script invocation with forward slash failed on cmd; rerun using documented backslash path passed.

UNRESOLVED: CMake ABI detection stalls. Ninja dry-run succeeds. A different preinstalled Visual Studio Ninja and a PTY run also stalled at the same stage; probes were stopped. Compiler tests were not forced or skipped, and full Gradle/CMake success is not claimed. Direct compiler bootstrap remains the working path.

NOT TESTED: independent two-controller arena movement, simultaneous throws, R1 mapping on both physical pads, controller disconnect/reclaim during native gameplay, physical event feedback isolation, three/four physical controllers, external display, sustained 30 FPS, latency, thermal behavior, memory leaks, rotation recreation, process death or low-memory recovery.

## Controls and continuation

Join in lobby with Cross, then START NATIVE ARENA. Cross can also join/reclaim an unambiguous reserved identity within the arena. Left stick moves, right stick aims, R1 throws, Options toggles pause. Touch fallback: drag left half to move P1, tap right half to throw (when P1 has no assigned controller). Number of white markers identifies players independently of color.

Pads regenerate inventory up to 8. Target has 100 HP, ten damage per hit, no health floor and no AI. Target defeat only tips over the practice model; no campaign ending or Domain unlock. Reentering arena starts a fresh session. Player collision, dodging, poison, grabbing, soy progression, save/load and boss phases are not implemented.

Next acceptance gate: owner joins both wired DualSense controllers and verifies movement, right-stick aim, simultaneous R1 throws and isolated event rumble. Keep four physical-controller tests deferred until hardware is available.
