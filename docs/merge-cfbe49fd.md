# Merge: cfbe49fd Pixel GLES renderer optimization onto main

Date: 2026-11-09. Base: main 29c1795d (reconciliation doc). Source:
pixel-10-pro-xl-development head cfbe49fd4f710867744b6373e0eeb62936e5cda4
("Optimize Pixel GLES renderer and update Worcester story flow"), parent
84cc89a4802a6dcf554944098a9e9c0d2e07016b (PR #2 branch head).

## Why this merge

Boss, 2026-11-09 17:39 EST: prepare Ramen Time for the merger, apply the
optimized rendering to the new content made today (M10-M13, Fourteen Seals
integration and campaign, reconciliation doc). The Pixel v0.1.13 renderer
optimization (GPU-resident geometry, bounded buffer streaming, profiling)
was the reason v0.1.14 was rejected as a replacement; this merge puts that
optimization on top of the current main content instead.

## Method

Three-way merge with base 84cc89a4, using blob-SHA comparison of the three
trees (no local git history; this clone has no .git directory).

- Files both sides changed since base: 9 (conflict set).
- Files only cfbe49fd changed: 69, of which 52 were taken; 17 lab/ files
  were deliberately excluded (see below).
- Files only main changed: 93, kept as-is.
- Files deleted by cfbe49fd: none.

Line-ending trap: cfbe49fd's files are CRLF, main's are LF, so a naive
diff shows every line in native.cpp and session.h as changed. After
normalizing CRLF to LF, the real change sets are small (session.h 30
lines, native.cpp 136 lines, CMakeLists.txt 14 lines). Merged files keep
main's LF convention, except tools/build-controller-diagnostics.ps1, which
is CRLF on main and stays CRLF.

## The 9 conflict files

Six merged cleanly with diff3: CMakeLists.txt, native.cpp,
gameplay/restaurant.h, gameplay/world.h, tests/restaurant_tests.cpp,
tools/check-host.py.

Three needed hand resolution:

1. gameplay/session.h: cfbe49fd's openingDefeatGuidance() (Geno repeats the
   defeat guidance on each loss until the chicken is beaten; removes the
   genoGreetingPending field) combined with main's beginExploration guard
   including festival.open() (Phase 9). Both kept.
2. tools/build-controller-diagnostics.ps1: cfbe49fd's versionCode 13 /
   versionName 0.1.13 (Pixel identity alignment) and the rt-build.json
   source-snapshot embedding block, plus main's comment block documenting
   the single version source. Both kept.
3. tools/gfx-probe.py: cfbe49fd's 3-attempt retry loop, gfxMode argument,
   and logcat streaming (RamenFrame/RamenTimes/RamenGfx/RamenThermal/
   RamenProbe tags) combined with main's None-safe Continue-button lookup
   and its clear RuntimeError. Both kept.

## What came across (52 files)

Renderer: app/src/main/cpp/boxes.h, fixture.h, game.frag, game.vert,
gfx.h, gl_stats.h, gpu_clock.h, stream.h, vk_game.cpp, vk_game.h.
Gameplay: gameplay/actor_pose.h, box_instance.h, and one-line story
tweaks in cats.h, conversations.h, fortune.h, narrative.h, weather.h,
winter_romance.h, worcester_npcs.h (Geno title, Kuru Kuru standing,
"(fictional)" removed from the counter menu and the help text, defeat
text "You're cooked").
Java: GameActivity.java (renderFallback recovery, setGraphicsMode native
method, gfxProbe mode, defeat text) and ControllerActivity.java.
Config/docs: config/pixel10proxl_capabilities.json, docs/geno.md,
docs/hardware/* (driver limitations, hardware inventory, progress, TPU
and Vulkan capabilities), docs/narrative_canon.md, docs/overdrive.md,
README.md (hardware lab note), .gitignore (__pycache__/, *.pyc).
Tools: build-hw.ps1, build-native-direct.ps1, frame-diff.ps1,
game-shaders.py, gen-vk.py, hw-probe.py, hw-report.py, hw-stop.py,
od-report.py, controller-diagnostics/build.gradle.kts (13 / 0.1.13).
Tests: actor_pose_tests.cpp, box_instance_tests.cpp, gl_state_tests.cpp,
stream_tests.cpp, tests/fake/GLES3/gl3.h, tests/fake/android/log.h,
geno_tests.cpp, winter_tests.cpp, hw_test.py, od_report_test.py.

## Deliberately excluded: lab/ (17 files)

The PR #2 review direction was to remove lab/ entirely (unreferenced
Vulkan headers, ~1.5 MB). Bringing it in with this merge would contradict
that review. lab/ is not referenced by the renderer code, the build, or
any test, so excluding it changes nothing that runs. Boss can restore it
if he wants the lab sources on main.

## Test registration (completed by this merge)

cfbe49fd registered its 4 new suites only in CMakeLists.txt. This merge
adds the other three registration parts per repo convention:
tests/run-gl-state.cmd, run-stream.cmd, run-box-instance.cmd,
run-actor-pose.cmd (gl_state and stream get /I tests\fake for the fake
GLES3/android headers), verify-gameplay.ps1 runner list entries, and the
build-and-test.sh gate count (137 to 141).

## Verification

Full clean host build + regression, 2026-11-09: ALL GREEN, 141/141 ctest
suites, checksum 2576. The 4 new suites are ctest #1-4 (gl_state, stream,
box_instance, actor_pose). The merged native.cpp keeps the M12/M13
worldText JNI arguments; the merged session.h keeps all 14 regional boss
variants and the campaign chain; the merged GameActivity.java does not
touch the worldText call (single int mask), so the JNI boundary is
unchanged.

ANDROID_BUILD / DEVICE_VERIFICATION: IMPLEMENTED_UNVERIFIED. No JDK,
Android SDK, NDK, or adb exists on this VM, and native.cpp /
GameActivity.java are not host-compiled. The merged renderer code
compiles for Android only on a machine with the NDK. Device verification
is M14, still pending Boss at the home PC.

## What is next

1. Pull main on the home PC (shared debug keystore now in place per the
   reconciliation plan).
2. Build :app:assembleDebug and install the update on the Pixel
   (v0.1.13 saves preserved by the shared keystore).
3. Playtest: the 14 seals, Golden rematch, Convergence, Domain, Susano,
   and confirm the renderer optimization holds (frame times via
   RamenProbe/gfx-probe, no regression vs the v0.1.13 baseline).
4. M15 polish follows from playtest findings.
