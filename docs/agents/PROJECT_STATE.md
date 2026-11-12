# PROJECT_STATE.md — Ramen Time

**Last updated:** 2026-11-11 ~06:50 EST
**Baseline:** main `ccac6ecf` (D7 canal overlap fix)
**Baseline regression:** 170/170, HOST_BENCH_CHECKSUM=2626 (re-baselined 2026-11-12, Boss-approved; was 3422 at the 2026-11-11 ~02:51 EST verification)

## Repository

- **Remote:** PaulinoTech1/Ramen-Time (private). Branch `main`.
- **Local VM clone:** `~/workspace/ramen-time`. **NO `.git` directory.** Push tool uses `.github-sync.json`: base_commit `ccac6ecfbf687d237f8cfc31c8d1179bc8b46879`, base_tree `624acd87107b07c18e6bc2c458d267314393a220`. Push command: `PYTHONPATH=/opt/muse/skills/custom-connector-setup/bin python3 ~/workspace/custom-connectors/custom.legacy-github/bin/github-api.py push --branch main --message "<msg>" ~/workspace/ramen-time`. Before every push, park `build/` outside the repo (`mv build ~/workspace/ramen-time-build-aside`), push, restore.
- **Other branch:** `pixel-10-pro-xl-development` (last observed 5cace13e, v0.1.24). Main is the integration baseline. Do not assume a newer version number means a branch is more complete.
- **Uncommitted changes in `~/workspace/ramen-time` (verified 2026-11-11 ~06:50 EST, by mtime after the 02:51 baseline):**
  - `app/src/main/java/com/ramentime/game/controllers/GameActivity.java` (conversation-trap fix: touch DODGE / BACK button)
  - `gameplay/restaurant.h` (conversation-trap fix: dodge exit, line 119)
  - `gameplay/session.h` (conversation-trap fix: backToCounter branches, line 1057)
  - `tests/counter_input_tests.cpp` (conversation-trap fix: new checks; 23 checks passed)
  - `docs/automation/muse-week/` (9 ledger files, created 2026-11-11 ~06:05 EST)
  - Everything else matches base_commit `ccac6ecf` as far as mtime shows. No git available to diff; treat this list as verified-by-mtime, not verified-by-diff.

## Architecture (VERIFIED by inspection 2026-11-11)

- **Language/stack:** C++20 native engine, OpenGL ES 3, Kotlin/Java + JNI, Gradle wrapper for Android builds. CMake at repo root (`CMakeLists.txt`: 170 `add_test`, 171 `add_executable`).
- **Engine:** `gameplay/` at repo root, 102 headers plus `gameplay/bosses/` (22 boss headers) and `gameplay/scenes/` (10 scene headers). Key files:
  - `gameplay/session.h` — session state machine, counter, modals, backToCounter, save/load.
  - `gameplay/simulation.h` — simulation stepping.
  - `gameplay/world.h` — 10 playable areas, area transitions, gates.
  - `gameplay/restaurant.h` — counter, meals, Restaurant::step.
  - `gameplay/cooking.h`, `gameplay/bowl_builder.h`, `gameplay/customer.h`, `gameplay/festival.h`, `gameplay/pressure_challenge.h`, `gameplay/story_quests.h`, `gameplay/debate.h`, `gameplay/competition.h`, `gameplay/cats.h`, `gameplay/late_night.h` — modal systems (all close on Input.dodge).
  - `gameplay/pedestrians.h` — pedestrian cap kMaxPedestriansPerArea=4.
  - `gameplay/npc_models.h` — per-NPC articulated models.
  - `gameplay/models.h` — buildPlayerModel (showHealth flag).
  - `gameplay/progression.h`, `gameplay/quests.h`, `gameplay/campaign.h`, `gameplay/convergence.h` — progression, 14 seals, Domain.
  - `gameplay/bosses/` — Golden Chicken, 14 regional bosses, 3 pig bosses, Susano.
  - `gameplay/scenes/` — Canal, Common, Kelley, Lake, Market interior, Market, Norwich, Portland, Southbridge, Technocopia scenes.
  - `gameplay/material_kit.h`, `gameplay/procedural_textures.h`, `gameplay/atmosphere.h` — renderer support (atmosphere computation runs in host tests, no visual effect; its shader patch was refused, see DECISIONS.md).
  - `gameplay/profiler.h`, `gameplay/render_cost_tests.cpp` — profiling and render-cost harness.
- **Renderer:** `app/src/main/cpp/native.cpp` (JNI boundary: `Java_com_ramentime_game_MainActivity_frame/initialize/resize`, `Java_com_ramentime_game_controllers_GameActivity_backToCounter`, `begin*Restore`, `beginExploration`, etc.). `app/src/main/cpp/vk_game.cpp` (Vulkan path). Fixed oblique viewpoint, no view matrix, CameraFrame tilt .8/.55.
- **Android:** `app/src/main/java/com/ramentime/game/MainActivity.kt` (entry), `app/src/main/java/com/ramentime/game/controllers/` — GameActivity.java (touch UI, input pending[] per player base actor*11: +0 x, +1 z, +2 aimX, +3 aimZ, +4 fire, +5 connected, +6 dodge, +7 charge), ControllerActivity.java, Controllers.java, GameHudView.java, HudText.java, plus MenuControls, PauseMenu, RenderBudget, FrameTiming, MusicController. `app/src/test/java/.../MusicPolicyTest.java` (JVM test).
- **Build config:** `app/build.gradle.kts`: namespace `com.ramentime.game`, applicationId `com.ramentime.controllers`, versionCode 20, versionName `0.1.20`. Signing: build REQUIRES `ramenDebugKeystore` gradle property or `RAMEN_DEBUG_KEYSTORE` env var; refuses to generate one.
- **Tests:** `tests/` has 291 entries (test .cpp files, run-*.cmd runners, .py scripts, subdirs fake/, java/, quality_fortress/). 170 CTest suites. Host tests run with `bash tools/build-and-test.sh` from repo root (~13-23 min full clean build). Build OOM hazard: parallel cmake builds of session.h-heavy targets OOM-kill the compiler on this VM (6 GB shared memory); use `-j 2` for targeted builds. Never pipe ctest through `tail` (masks exit code). Never run `build-and-test.sh --clean` from inside `build/`.
- **7-day work ledger:** `docs/automation/muse-week/` (STATUS.md, WORK_QUEUE.md, DECISIONS.md, BLOCKERS.md, TEST_RESULTS.md, DEVICE_RESULTS.md, PERFORMANCE.md, HANDOFF.md, WEEKLY_REPORT.md). Muse's ledger; Grok reads it, does not edit it.

## Target

- **Pixel 10 Pro XL**, Android 17 (SDK 37), ARM64, Tensor G5, PowerVR GPU. Sustained 30 FPS target, 33.33 ms frame budget. Game is offline-first, 1-4 player local co-op, wired DualSense controllers. Expected final size ~5 MB.

## Active workstreams (do NOT conflict)

1. **Conversation-trap fix (Muse, in `~/workspace/ramen-time`).** GameActivity touch dodge button, restaurant.h dodge exit (min 20 ticks), session.h backToCounter closes cooking/builder/festival/challenge, counter_input_tests 23 checks passed. Full regression running in background (proc_e4c5d8cfb90f, log `~/workspace/ramen-regression-2026-11-11-0643.log`); push to main (host-test gated) when green.
2. **25-NPC optimization (coordinator a36c8476, running but quiet ~1.5h).** Works in `~/workspace/ramen-time-25npc-workers/`, integrates into `.../integrated`, NO push. Target 25 simultaneously visible animated NPCs on Pixel 10 Pro XL (mesh caching, GPU instancing, LOD, culling, simulation scheduling, SoA, benchmarks A/B/C, stages 1-9). Device benchmarking blocked until Boss approves an install; never fabricate device numbers.
3. **Seamless world (coordinator c6e31e3b, running; 4 of 6 workers errored, 1 running, 1 completed).** Works in `~/workspace/ramen-time-seamless-workers/`, integrates into `.../integrated`, NO push. Walk-across area transitions (no button press at street gates), current + adjacent areas loaded, 4-player tether radius, more explorable. Must not touch NPC rendering or the conversation fix.

## Devices

- **Real Pixel 10 Pro XL (Boss's personal phone):** serial 58270DLCQ004Q8. Connected via Wi-Fi adb to home PC (ps5killer, 100.73.67.109). SSH as muse-build, key `~/.ssh/muse-paulinopower1`, ProxyCommand `python3 ~/workspace/tailscale-pc/ssh-proxy.py %h %p`, `-o StrictHostKeyChecking=accept-new`. adb binary at `C:\Users\muse-build.PS5KILLER\AppData\Local\Temp\pt\platform-tools\adb.exe` on the home PC. Apps: `com.ramentime.controllers` v0.1.26 (Boss's original, home-key signed, untouched); `com.ramentime.game` v0.1.20 (NPC-detail build, muse-build signed, label RT_2). Sunday playtests are Boss's hand. Do not require it for routine development. Keep-alive cron `pixel-keep-alive` runs every 15 min; remove at 8 AM EST or when Boss returns, and restore screen_off_timeout to 1800000 (currently set to max 2147483647).
- **Emulator (home PC):** emulator-5554, model `sdk_gphone16k_x86_64`, SDK 37, ABI x86_64, generic profile (NOT Pixel 10 Pro XL). Running on the home PC (Boss started it). For weekday functional testing only. NEVER report emulator results as physical Pixel performance, thermals, or TPU. ARM64 emulator image exists but is 5-10x slower via full QEMU emulation and does NOT close the hardware divergence (emulated CPU/GPU, no TPU, no thermals). Use x86_64 emulator with ARM translation for functional tests.
- **Work PC (paulinopower1, 100.89.136.8):** UNREACHABLE (likely powered off/asleep). Home PC is the current device host.

## Blockers

See `docs/agents/BLOCKERS.md` (and `docs/automation/muse-week/BLOCKERS.md` for Muse's ledger).

## Verified vs reported vs unknown

- **VERIFIED:** everything under "Architecture" above (inspected 2026-11-11); baseline regression 170/170 checksum 3422 (run 2026-11-11 ~02:51 EST); conversation-trap fix files and 23 counter-input checks passed (run 2026-11-11 ~06:08 EST); build.gradle.kts IDs; emulator model/SDK/ABI (queried 2026-11-11 ~06:13 EST); real Pixel connected and awake (queried 2026-11-11 ~06:12 EST); work PC unreachable (SSH fails 2026-11-11 ~05:00 EST).
- **REPORTED (not independently verified by this inspection):** 25-NPC and seamless coordinator status (from subagent list); the 06:02 EST Pixel unwakeable episode (from keep-alive worker report); PR #2/#3 merge history; the visual re-haul and renderer upgrade details; the Pixel v0.1.26/v0.1.20 app states.
- **UNKNOWN:** whether the full regression currently running will pass; whether the 25-NPC coordinator is stuck or inside a long tool call; whether the seamless coordinator will recover from its 4 errored workers; the exact emulator screen size and GPU emulation details; whether the home PC emulator can install and run the ARM64 APK via translation (not yet tested).
