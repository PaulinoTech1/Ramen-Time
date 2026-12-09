# M3 Pixel checkpoint validation

**Result:** 5 of 5 exported M2 checkpoints continued on the Pixel 10 Pro XL handheld display (Android 17). The baseline was merged main at 410dcd4. The application was the isolated debug package com.ramentime.m3audit. RT_2 kept its application identity and data.

| Checkpoint | Observed on Continue |
| --- | --- |
| After opening | Worcester Public Ramen Market. 0/14 seals. Objective points east toward the Canal District. |
| Seal 3 | Worcester Common. 3/14 seals. Objective points to Union Station on Portland Street. |
| Seal 7 | Norwich Street. 7/14 seals. Objective points west to Elm Park. |
| Seal 14 | Portland Street. All 14 seals collected. Objective points to the final Golden Chicken rematch in the Market. |
| Before Susano | Worcester Public Ramen Market. A dismissible story prompt appeared first. The campaign objective then showed the open secret gate at Worcester Common and the west gate instruction. |

## Lobby day regression

The original before-Susano checkpoint displayed Day 2128672742 even though its RTCLOCK day was 1. The lobby parsed the header checksum as the day. ControllerActivity now reads the day from the version 1 payload. The save format and native loader are unchanged.

On audit build 0.1.20-m3-audit.2, the same input checkpoint showed Day 1 and continued. Backgrounding through Android wrote an allocated campaign ID. The boss and Domain records persisted byte for byte, and the world still recorded the Market. After a force-stop, Continue from that Android-written save again showed Day 1 and reached the open-secret-gate objective. The filtered logs for the audit processes showed no restore rejection or fatal exception. Gradle assembleDebug and all 8 debug unit tests passed.

Local evidence is in build-host/m3-pixel-evidence. The final screenshot is 07-fixed-susano-guidance.png. The audit app was left open at the pre-Susano state. This was a checkpoint smoke test. Owner play, controller feel, boss difficulty, the Susano fight, and the remaining hardware certification defects are pending.

## Act 1 handheld touch smoke

A separate fresh-campaign app (com.ramentime.m3act1, build 0.1.20-m3-act1) preserved the earlier checkpoint audit app and the RT_2 install. The fresh lobby rendered with a continuous dark background and no visible status bar in handheld portrait. This checks only that layout, not D2's original fullscreen 1080p and freeform cases.

Start new game opened the Market arrival. Touch input entered the Practice Rooster and completed Move and Face, Grab and Throw, and Dodge the Rattle. Step 4 then required holding Guard (L1). The touch action bar has no Guard control. The displayed warm-up skip requires L1+L2, which the touch bar also does not expose. The run stopped on step 4. Physical controller play from this point and the remainder of Act 1 were not run.

Local screenshots are in build-host/m3-act1-evidence. The Act 1 app was left open at step 4. The next device check is to complete the warm-up with a physical controller and confirm the transition back into the opening.

## Touch warm-up fix and Pixel retest

Build 0.1.20-m3-touch (com.ramentime.m3act1fix) adds touch Guard and Skip Warm-up controls during Practice Rooster. Both use the existing held inputs. The touch prompts name the on-screen controls.

On the Pixel handheld display, a 200 ms press on Skip Warm-up left Step 1 active. In that run, touch input advanced through the dodge lesson, holding Guard completed Step 4, and landing the final throws returned to the Market arrival with all five steps completed. In a separate scratch campaign, holding Skip Warm-up for 2.4 seconds also returned to the Market arrival. The tutorial buttons disappeared on both exits. The full Act 1 campaign and physical-controller play were not run during this retest.

Android assembleDebug, 8 Java debug unit tests, and the tutorial_refinement and jni_contract host suites passed. Screenshots are in build-host/m3-touch-evidence. The isolated touch test app was left open at the Market arrival.

## Owner playtest handoff

On the Pixel, **Ramen Time M3 Touch** is at the Market arrival after the warm-up. Continue from there to test the opening, the Golden Chicken outcome, and the route to Seal 1. For a clean controller warm-up pass, start a new campaign in that test app. Its package is com.ramentime.m3act1fix and its build is 0.1.20-m3-touch. **Ramen Time M3 Audit** holds the separate pre-Susano checkpoint. RT_2 remains the regular install.

The [five act checkpoints](m2-playtest-checkpoints.zip) are available for selective replay. Record the build, handheld or external display, controller or touch input, and the checkpoint or last action for each issue. The owner playtest covers campaign combat difficulty and control feel. The fullscreen and freeform title backdrop (D2), in-fight GC hitches (D9), and ghost HUD strip (D10) still need runs in their original hardware scenarios.

## Full host regression gate

The first full Release run passed 330 of 332 suites. The merged map comparison removed northbound cross-street descriptions, so street_connectivity could no longer find Main Street from Kelley Square and r1_guidance_map rejected the shorter map. The recorded owner decision in docs/agents/DECISIONS.md keeps both ends of each visited cross-street. Both listings were restored, with the map caps and existing tests retained.

The rebuilt suite passed all 332 tests, including those two regressions and the human-path audit. HOST_BENCH_CHECKSUM remained 3521. The updated Android APK (0.1.20-m3-touch.2, com.ramentime.m3act1fix) built and all 8 Java unit tests passed. It was saved locally as build-host/ramen-time-m3-touch.2.apk. This build was not installed on the Pixel.

## Rendering follow-up

| Finding | Software status | Owner retest |
| --- | --- | --- |
| D2, title backdrop | The merged lobby already gives the window, scroll container, and content the same backdrop and reapplies immersive mode on focus. The earlier Pixel handheld run showed a continuous backdrop. | Recheck the original 1080p fullscreen and freeform layouts, including the lower viewport and status bar. |
| D9, GC hitches | The HUD reuses player rows instead of rebuilding the view tree on every text change. The regular expressions used to parse the HUD are compiled once. An Android instrumentation test covers row reuse, downed-color reset, text formatting, and hiding unused rows. | Use the original opening fight and soak conditions. Record the sampled RamenPerf windows, gc_count, and frame spikes. The Pixel GC result remains unmeasured for this build. |
| D10, ghost HUD strip | The merged HUD scroll container already has a transparent background. The card itself owns the panel background. | Recheck the short exploration card and show/hide transitions on the original display. |

The new HUD view test and the existing renderer smoke test passed on the x86_64 Android emulator. All 332 host suites, 8 Java unit tests, and the standalone Java checks passed. The ARM64 build 0.1.20-m3-touch.3 is available locally as build-host/ramen-time-m3-touch.3.apk. It was not installed on the Pixel.

## Switching checkpoints for the owner playtest

Use the isolated **Ramen Time M3 Audit** debug app (com.ramentime.m3audit) for checkpoint replay. Exit to its lobby in the app first so the current campaign has been saved. From the repository root, choose the attached device serial and an act:

```powershell
$adb = "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe"
& $adb devices -l
python tools/load-m3-checkpoint.py --serial PIXEL_SERIAL_FROM_ADB --act 03-seal-07
```

The five act names are 01-after-opening, 02-seal-03, 03-seal-07, 04-seal-14, and 05-before-susano. The loader stops only the audit package, backs up its saved campaign to build-host/m3-checkpoint-backups, and verifies the replacement. It does not launch the app. Open **Ramen Time M3 Audit**, then select **Continue game**.

To put a previous audit save back, exit to the audit lobby and run the same command with --restore followed by the backup XML path instead of --act. The audit package's current file is backed up before a restore as well. The regular RT_2 app and the separate M3 Touch app use different packages.

Loader verification used the disposable x86_64 Android emulator. All five archive entries were written and read back byte for byte. A generated backup restored the original after-opening checkpoint, a malformed input left it intact, and Continue opened the restored campaign. The Pixel was not used for this loader test.

## Touch combat code batch

The Android touch controls now include Guard, Charge, Aim, and Lock-on in boss combat and Field Manual practice. Hold Guard to brace, hold and release Charge to throw, drag from Aim to set facing, and tap Lock-on to toggle the existing target lock. A cancelled charge is sent through the existing input cancellation path. Combat controls leave the screen during cinematic prompts or when a controller owns input. Practice Rooster retains its own Guard and Skip Warm-up controls.

The batch uses the existing Arena input slots. It changes neither campaign save records nor controller bindings. Field Manual text now names the touch controls. The build, automated suites, and Pixel verification are deferred to the test batch. Cover touch-only training and live combat, charge release versus cancellation, draining held inputs on pause and focus loss, and controller joins while touch controls are visible.
