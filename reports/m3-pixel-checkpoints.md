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
