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
