# Ramen Time — AAA Wave 2 Validation Report

- **Branch:** `feat/aaa-wave2` (branched off `main` @ `36f03598c250cb0ee2d1605553c9beeccba52280`)
- **Worktree:** `C:\Users\dalex\AndroidStudioProjects\Ramen-Time-aaa-wave2`
- **Side-by-side Package:** `com.ramentime.aaa.wave2` (`0.1.73-aaa-wave2`, `versionCode=73`) — primary `com.ramentime.game` install untouched
- **Scope Guard:** Zero repo slimming (`gameplay/forge_bosses/`, `docs/validation/`, `*.mp4`, `*.tflite` intact)

## Implemented Wave 2 Slices (6–9 + Android Hooks)

| Slice | Key Deliverables |
|---|---|
| **Slice 6: Moving Tutorial Target & Party Attribution** | `gameplay/arena.h` (`targetMoves`, `targetReducedMotion`, figure-8 glide, R3 lock-on tracking, `lastTargetHitPlayer`, `lastTargetHitTicks`, `lastTargetHitCharged`, `targetHitCounts[12]`, `targetHitCallout()`), `gameplay/moves_tutorial.h` (`begin()` / `finish()`), `gameplay/tutorial_boss.h` (real 3D projectile hit detection + `lastHitPlayer`/`lastHitCallout()`), `gameplay/session.h` (`tutorialTargetHitBanner()` + `ambientText` callouts), `app/src/main/cpp/native.cpp` (live `(targetX, targetZ)` target post + player-color flash/ring/bar/badge + recoil wobble + sparks; Practice Rooster hit flash), `CueMixer.java` (`targetHitPcm`), `LiquidGlassDialoguePolicy.java` (`targetHitAccentArgb`). |
| **Slice 7: Boss Stagger & Broth Flow** | `gameplay/arena.h` (`bossStaggerMeter` -> 150-tick `bossStaggerTicks` with `+30%` damage), `gameplay/coop_actions.h` (`brothFlowMeter` -> 480-tick `brothFlowActive`), orbiting golden stagger stars in `native.cpp`, `CueMixer.staggerChimePcm()`, `staggerCueActive()` JNI. |
| **Slice 8: Living Worcester Micro-Events & Pet Recognition** | `gameplay/living_events.h` (Portland St, Shrewsbury St, Elm Park, Worcester Common, Quinsigamond Lake), `gameplay/street_pets.h` (`befriendedAreasMask` return-visit recognition), `Session::showArrivalBanner()`. |
| **Slice 9: Ajitama Accuracy Challenge, Emotes & Boss Modifiers** | `gameplay/target_challenge.h` (30s minigame, golden 3x windows, scaling speed, winner crown), `gameplay/coop_emotes.h` (`OverHere`, `NeedEggs`, `RamenTime`, `NiceDodge`), `gameplay/boss_modifiers.h` (`Standard`, `ExtraSpicy`, `DoubleSetup`, `SpeedBroth`), `startTargetChallenge()` & `cycleBossModifier()` JNI. |

## Verification Matrix (Strictly Labeled)

| Layer | Suite / Target | Result | Evidence |
|---|---|---|---|
| **`HOST_CPP`** | `aaa_wave2_contract_tests` | **PASS** | `ALL PASSED` (moving tutorial target + P1/P2 attribution, Practice Rooster hit attribution, boss stagger +30% + Broth Flow, living events + pet recognition, Ajitama Challenge 3x golden window, co-op emotes, boss modifiers) |
| **`HOST_CPP`** | `aaa_upgrade_contract_tests` | **PASS** | `ALL PASSED` |
| **`HOST_CPP`** | `overhaul_contract_tests` | **PASS** | `106 checks passed` |
| **`HOST_CPP`** | `profile_bench` | **PASS** | **`HOST_BENCH_CHECKSUM=3329`** (bit-identical) |
| **`HOST_JVM`** | `LiquidGlassDialogueChecks` | **PASS** | `11 checks passed` |
| **`HOST_JVM`** | `VoicePolicyChecks` | **PASS** | `86 checks passed` |
| **`HOST_JVM`** | `CueMixerChecks` | **PASS** | `344 checks passed` |
| **`ARM64_BUILD`** | `:app:assembleDebug` (`arm64-v8a`, `-Wall -Wextra -Werror`) | **PASS** | `BUILD SUCCESSFUL in 1m 37s` (`com.ramentime.aaa.wave2`, `0.1.73-aaa-wave2`, `versionCode=73`) |
| **`PIXEL_DEVICE`** | Pixel 10 Pro XL external 1080p HDMI (`displayId=22`, `V156F1` 1920x1080, PowerVR D-Series DXT-48-1536) | **PASS** | Side-by-side `com.ramentime.aaa.wave2` launched cleanly on `displayId=22`, driven via virtual USB HID pad (`vid=4660, pid=16386, bus=usb`). **`callbackHz=59.99` (`p50=16.656 ms`, `JNI p50=1.114 ms`), 0 crashes, 0 `gl_error`**. Verified live gliding practice target across screenshots (`w2_01` -> `w2_03`). (Note: 15-minute sustained thermal run was not executed in this pass.) |
