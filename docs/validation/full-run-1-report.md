# FULL-RUN-1 Completion Report: a finishable run, New Game to THE FIFTH BOWL

- **Date:** 2026-12-07 (overnight batch approved by Boss 2026-12-07 01:00)
- **Base:** `game/main` @ `494472e` (PLAY-SOLO-1 Phase 4)
- **Work:** Batches A–E by the Antigravity agent (Gemini). Batch F (device verification, this report, push) was finished by Claude after the first agent ran out of context.
- **Branches (stacked, each a fast-forward of the one before):**
  - `full-run-phase-1` (`668b832`): Batch A. `tests/full_campaign_run_tests.cpp`, an end-to-end probe from New Game through all 14 seals, the Golden rematch, the Susano gate, the Susano Chicken and the 3 optional pigs.
  - `full-run-phase-2` (`61ff314`): Batch B. Fixes the Market west-gate soft-lock and adds the 12-area World Map schematic.
  - `full-run-phase-3` (`4fd8b40`): Batch C. Crew AI evades fireballs, the Black Hole, hazard pools and flame; crew revive each other; crew can throw during the Domain.
  - `full-run-phase-4` (`9a2ec38`): Batch D. Fixes the Fifth Bowl ending banner, adds the Campaign Complete summary, adds 7-phase save/resume tests.
  - `full-run-phase-5` (`4ff2ce5`): Batch E. Updates `fourteen_seals_campaign_tests` for the D-5 boss moves and the Brine trigger.
  - `full-run-phase-6` (HEAD): Batch F. External-monitor device evidence, the verification script, and this report.
- **Installed on the Pixel 10 Pro XL:** `0.1.70-fullrun` (`versionCode=70`, `com.ramentime.game` / `RT_2`, debug, arm64, `-Wall -Wextra -Werror` build succeeded).

---

## 1. What changed for the player

1. **Golden rematch soft-lock fixed (`session.h`).** After the 14th seal, the repeatable Golden Chicken rematch trigger at the Market overlapped the west gate. A party standing at that gate started the rematch instead of walking to Worcester Common for the Convergence. The three rematch trigger sites, plus the prompt site, now also require `!world.nearGate(i)`.
2. **12-area World Map schematic (`native.cpp drawMap`).** The 10 outdoor districts now sit west to east at 1.6 spacing with 0.24 gaps, including Elm Park and Shrewsbury Street. The two Technocopia floors hang below Portland Street on a spur. Before this, boxes overlapped and z-fought.
3. **Crew AI holds up in the late game (`companions.h`).** Crew sidestep or dodge fireballs, the Black Hole, ash and poison pools, and Amaterasu flame, even while moving to revive a downed human. They revive downed crew when no threat is active, and they can throw during the Domain with an empty inventory. The companion damage cap (35% of boss HP) and the humans-only boss HP scaling are unchanged.
4. **THE FIFTH BOWL ending is no longer clobbered (`session.h`).** The Susano outro used to overwrite `ambientText` on the tick Susano died, wiping the secret-ending banner. The outro now prepends to the banner and keeps its fade.
5. **Campaign Complete summary (`gameplay/ending_summary.h`, new).** This is derived only, with zero new save fields. Once Susano is defeated it appears at the top of the Character sheet: who finished (solo, solo + crew, or party, worded by `PartyView`), seals, pigs, districts visited, days, lead level, and boss victories.

## 2. Measured run (host, scripted bot policy, not a human)

`full_campaign_run_tests` uses 1 human plus Crew ON (Theo and Wren) and walks real gates and triggers, with no state construction:

| Segment | Result | Sim time | Revives |
|---|---|---:|---:|
| Opening Golden Chicken (3 phases) | WIN | 50.1 s | 0 |
| Seals 1–14 (Kettle Warden … Lantern Fowl, 400–900 HP, Lv2→Lv5) | **14/14 WIN** | 12.8–37.9 s each | 0 |
| Seal 8 Blizzard Broody @ **Elm Park**, Seal 13 Broth Broker @ **Shrewsbury Street** | WIN | 22.6 s / 33.3 s | 0 |
| Final Golden rematch (1200 HP, Domain spent) | WIN | 24.6 s | 0 |
| Susano Chicken (2000 HP, 5 stages, reached stage 5) | WIN | 87.4 s | 1 |
| Optional pigs (Chashu Emperor, Tonkotsu Titan, Truffle Tyrant) | 3/3 WIN | 17.4–24.8 s | 0 |
| **Whole campaign** | `issues=0`, phase `Complete`, THE FIFTH BOWL shown | 844.9 s total sim | 1 |

The summary reports **Districts 10/12**. I checked this rather than trusting it: the visited mask is `0xf9f`. Everything is visited except Technocopia Lobby and Technocopia Research, the optional indoor floors the bot never enters. Elm Park and Shrewsbury Street are both visited, so the count is correct.

## 3. Gates actually executed

### Host C++ (MSVC 19.41 Release, `build-host`), re-run by Claude on 2026-12-07 at HEAD
- `full_campaign_run`: PASS (above).
- `campaign_save_resume`: **40/40** (save, reload and continue across all 7 `ObjectivePhase` boundaries).
- `fourteen_seals_campaign`: **145/145** (was failing on main).
- `secret_ending`: **44/44** (was failing on main).
- `world_map`: **85/85** (was failing on main).
- `golden_rematch`: 113/113. `companions`: 334/334. `solo_path`: PASS (crew wins 6/6, Wave 2 mismatches 0).
- `party_text_sweep`: PASS (611 unit checks + 1,422 count-1 strings, 0 group-address violations, 0 token leaks).
- `profile_bench`: **`HOST_BENCH_CHECKSUM=3329`**, unchanged, so 4–12 player combat is bit-identical.
- **Full suite** (`ctest -C Release -j 8 --timeout 300 -E '^restaurant$'`): **277/312 pass, 35 fail.**
  - **0 new regressions.** All 35 failures are in main's pre-existing failing set (39 of 310 at `494472e`, recorded in `play-solo-1-report.md`). This batch fixed 4 of them: `fourteen_seals_campaign`, `world_map`, `secret_ending` and `turtle_boy`.
  - The 35 still-red suites (`world`, `exploration_guide`, `wayfinding_tests`, `guard_aware_routes`, the `r1_*`/`r2_*`/`r3_*`/`r4_*` guidance and journal pins, `replay`, `qa_lab`, `long_duration_soak`, …) still need a separate triage pass. This batch did not touch them.

### Android
- `assembleDebug` arm64 with `-Werror`: BUILD SUCCESSFUL. `adb install -r`: Success (`versionName=0.1.70-fullrun`).
- No Java sources changed in this batch. The Java gate is unchanged from main.

### Device: Pixel 10 Pro XL on the external HDMI monitor (1920×1080, displayId 15)
Evidence: `docs/validation/hardware/2026-12-07-fullrun-after/`, script `fullrun_verify.py` in the same folder. Input came from a virtual USB HID pad (`hid -`), **not a human and not a DualSense**.

| Pass | What was checked | Result |
|---|---|---|
| Boss Suite → Susano + Crew ON, `perfProfile` | All 20 suite rows listed, including Elm Park (Blizzard Broody) and Shrewsbury Street (Broth Broker, Chashu Emperor). Selected "The Susano Chicken - Hidden arena - 5 stages" (`b02`). Fight ran with `P1 · Theo(NPC) · Wren(NPC)`, Stage 1 of 5, boss 1604/2000 at 0:20.8 (`b04`). | **PASS** |
| Frame pacing during that fight | Three 600-frame windows: `callbackHz` **59.98 / 59.98 / 59.99**, callback p50 16.66–16.71 ms, p95 17.3–24.2 ms, max 29.3 ms. `gl_error=0`, no `AndroidRuntime` errors. | **PASS (60 Hz)** |
| Crew OFF → New game → opening → solo wipe → Geno | The Geno lesson speaks to one human ("You're cooked … Level up, then come back"), with the west-gate → Portland → Southbridge route to Miss Ramen (`m05`). | **PASS** |
| World Map on device (pad Map button, `KEYCODE_BUTTON_1`) | The map opens over the Market. The text list has 12 rows. The schematic shows 10 outdoor boxes plus 2 Technocopia boxes, with **no overlap or z-fighting**. "Seals: 0/14", first destination hint "take the west gate" (`m06`). Hat-right changes the destination (the hint clears). The map closes again on Map (`m08`). | **PASS** |
| Elm Park / Shrewsbury names on the device map | Not visible: on a fresh save every non-Market district is "??? (unvisited)" by design. Names and positions are verified on host only (`world_map_tests` 85/85). | **NOT DEVICE-VERIFIED** |

Notes on the device harness:
- The leftover Batch F script pressed HID button mask 8 for "Map", which is Triangle/`BUTTON_X`, not Map. The Map default is `KEYCODE_BUTTON_1` (`Controllers.DEFAULT_KEYS`). The new script adds a second HID Joystick collection whose button 1 arrives as `BTN_JOYSTICK` (0x120), which `Generic.kl` maps to `BUTTON_1`, on the same input device and so the same player slot. It also adds a hat switch, because map cycling is owner-pad only and `input keyevent` comes from a different device. Both were confirmed with `getevent` before the run.
- The external display group was asleep (HDMI `state OFF`) when Batch F resumed. It was woken with `input -d 15 keyevent WAKEUP`. The phone was unlocked and awake throughout, and the focus guard never tripped. The app was force-stopped and both displays were returned to HOME at the end.
- The map pass starts **New game**, so the save on the Pixel now holds a fresh opening-wipe state, the same as the PLAY-SOLO-1 device passes. The app data backup from 2026-12-06 is still at `ramen-device-backups/pre-play-solo-2026-12-06.tar`.

## 4. Limitations and risks

- **No human has played the full run.** Every win above is the scripted bot (`full_campaign_run_tests`) or a 14-second virtual-pad session. Real difficulty, readability of the late districts, and time-to-finish for a person are unmeasured. The next step is `boss-solo-playtest-sheet.md` on the DualSense.
- **35 host suites are still red** (all pre-existing). Some of them, the guidance, wayfinding and journal pins, sit near the routing this batch touched. They were red before and their first failing assertion is unchanged, but they are not guarding regressions until they are triaged.
- The Campaign Complete summary was verified in host output only. Getting a device save past Susano would take a constructed save, and this batch adds no save tooling.
- Crew AI changes are tuned against the bot. Crew-to-crew revive could pull a companion away from the boss in cases the probe does not cover. The damage cap and the humans-only HP scaling still bound the effect.

## 5. Invariants held

- Save format: **unchanged** (the summary is derived; `campaign_save_resume` 40/40).
- JNI frame contract: **unchanged** (`jni_contract` passes; only the `characterText` string content grew).
- `HOST_BENCH_CHECKSUM=3329`, flags OFF: **unchanged**.
- 4–12 player combat: untouched (all companion code is gated on the crew mask).
