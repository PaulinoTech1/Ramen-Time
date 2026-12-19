# Finish status (plan: docs/superpowers/plans/2026-12-16-finished-product.md)

Last updated: 2026-12-19 (base `7d16737`, Pixel playtest regression fixes)
Next task: 4.1 OP-1 device prep (Sat Dec 19 evening: install the latest hwtest, fill the build line in OP-1-script.md); then OP-1 (Sun Dec 20, owner) and 3.3 HW-2 (Tue Dec 22, owner + monitor)
Blocked on: HW-2 device verification (D9 GC retest after #462/#468/#472/#476/#477/#480/#481/#483-#489 & `7d16737`, D17 #460, D18 Sal/Hannah, D19 #379, D20 #392, L2/L3, HDMI D2/D10, clean-save S7); D21 host investigation (`hwtest-fresh-stuck.tar`) and D22 repro; HW-3 physical DualSense & L7 airplane mode; open PRs #482 (CI) and #490 (story quests); owner decisions on balance (35ca6b2f), goldens, checksum, DEC-2 warm-up window, and BtTriggerRelay lint

| Task | State | Branch / PR | Evidence | Date |
|---|---|---|---|---|
| 0.1 | DONE | #345 merged; decisions in finish/0.1-status-decisions | owner said "use the defaults" in chat 2026-12-16 | 2026-12-16 |
| 0.2 | DONE | #346 merged | HOST full gate on main 5288ad52: 545/553, the 8 owner suites fail, checksum 3062, NDK PASS | 2026-12-16 |
| 0.3 | DONE | finish/0.3-build-rc #354 | HOST: negative exit 1; hwtest passes with either PC's key; com.ramentime.game refused unless 8f69835b | 2026-12-16 |
| 0.4 | DONE | finish/0.4-doc-gate-numbers #355 | docs only | 2026-12-16 |
| 0.5 | DONE (java-gate still red: lint in BtTriggerRelay, Shizuku jar) | finish/0.5-virtual-gamepad #353 | HOST: virtual gamepad 3140, chaos 658, haptics 132, run-java-checks PASS | 2026-12-16 |
| 1.1 | DONE | finish/1.1-defect-audit #356 | docs/validation/defect-audit-2026-12-17.md | 2026-12-16 |
| 1.2 | DONE (nothing to do on host) | - | no OPEN P1 reproduces on the host; D7, D15 wait for HW-0 | 2026-12-16 |
| 1.3 | DONE (D18 reopen lead; D9 FAIL-DEVICE) | #357 (D12), #360 (D3 pin), #377 (D9), #378 (D16), #380 (D18), #460 (D17), #462 (D9) — all merged | HOST: PauseScrollPolicyChecks 65, MenusDepth4Checks 50, finish_d18 17, finish_d16 9, HudTextChecks 103; HW-1b: D16 PASS, D18 Sal FAIL / Hannah NOT_RUN, D9 FAIL (41% GC) | 2026-12-18 |
| 1.4 | DONE | finish/0.1-status-decisions; #379 (D19 merged), #392 (D20 `TouchTapPolicy` merged) | docs/release/1.0.0-known-issues.md (D17, D20 added 2026-12-17); HOST finish_d19 46, AutosaveRetryChecks 29; D21/D22 logged in HW-1b | 2026-12-18 |
| 2.1 | DONE | finish/0.1-status-decisions | see "Optional entry points" below | 2026-12-16 |
| 2.2 | DONE (device load in HW-1) | finish/2.2-checkpoint-package #358 | checkpoints from 5288ad52, SHA-256s below | 2026-12-16 |
| 3.1 | DONE | finish/3.1-hw0-report #361 | PIXEL-HANDHELD, VIRTUAL-PAD, hwtest 0.1.122-prs352-360: S1-S8 PASS (S7 rule set to the shop-checkpoint design by the owner 2026-12-17; plan S7 and L6 updated in #361) | 2026-12-17 |
| 3.2 | DONE (with FAILs; HW-1b/1c + traversal logged) | #363 (HW-1); `2026-12-17-HW-1b/report.md`, `2026-12-18-HW-1c/report.md`, `2026-12-18-traversal/report.md` | HW-1b (`0.1.124-main-2448da5`): T2 PASS (90 windows), D16 PASS, D18 Sal FAIL / Hannah NOT_RUN, D9 probe FAIL (GC 37/90 = 41%), explore soak FAIL strict (1/87 <59.5 Hz at 57.75 Hz / max 90.7 ms, thermal 0), S1-S5 PASS, S7 PARTIAL, checkpoints 3/3, D17 repro'd 3+, D21/D22 logged; D19/live D9/L2/L3 NOT_RUN. HW-1c (`0.1.125`, `84db9042`): 8P 10-min soak 61 windows (59.00–60.01 Hz, 11/61 <59.5 Hz, GC 39/61 = 64%, thermal 0, 31.2–31.9 °C); D21/BS1 captures recorded (pass criteria not established). Traversal (`0.1.130-slot-focus`, `8ec0e54a` + uncommitted edits): no unrecoverable trap confirmed in observed routes, northbound return unconfirmed, slot Confirm worked locally. | 2026-12-18 |
| 3.3 | TODO | (HW-2, Tue Dec 22) | carries remaining HW-1b/1c items: D18 Sal/Hannah paging then L2/L3, D9 two Rail Conductor fights + retest after #462/#468/#472/#476/#477/#480/#481/#483-#489 & `7d16737` (DEC-6), D19 restore sequence (#379), D17 slot focus (#460), D20 single-tap lobby (#392), clean-save S7, HDMI D2/D10, 15-min explore soak with no screenshots (T2 and D16 already PASS in HW-1b) | - |
| 3.4 | TODO | (HW-3, Sat Dec 26) | - | - |
| 4.1 | IN_PROGRESS | #375 merged (`01c9e95`) | docs/validation/playtest/OP-1-script.md; build line filled in when the device is prepared Sat Dec 19; the switch to `02-seal-03` needs Claude in chat (adb) | 2026-12-17 |
| 4.2 | TODO | - | - | - |
| 5.1 | TODO | (HW-4, Mon Dec 28) | - | - |
| 5.2 | TODO | (OP-4) | - | - |
| 6.1 | TODO | finish/6.1-release-docs | - | - |
| 6.2 | TODO | (in 6.1 PR) | - | - |
| 6.3 | TODO | (SHIP, Wed Dec 30) | - | - |
| 6.4 | TODO | - | - | - |

## Owner decisions (plan section 2)

| ID | Answer |
|---|---|
| DEC-1 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-2 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-3 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-4 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-5 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-6 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-7 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-8 | Default (owner, chat 2026-12-16: "use the defaults") |
| DEC-9 | Default (owner, chat 2026-12-16: "use the defaults") |

Owner answered in chat 2026-12-16: "use the defaults for the plan decisions", with batch approval for the agent to do the host work.

Still the owner's (not covered by the defaults; carried from the 1.4 handoff):
1. Balance: 35ca6b2f party HP breaks susano, balance_depth3/4/5, companions.
2. Goldens (replay, qa_lab, tensor_g5_nextgen) and the bench checksum (3062 vs 2796).
3. Guide order: talk prompts before the gate line (0d0fda56).
4. Wording: "(Collect)" dropped from the Market line (35ca6b2f); the 283-char Recovery line.
5. Fight-tick allocations 80 -> 81 per 600 ticks, unexplained.
6. Signing, decided 2026-12-16 (owner: "accept both keys, there are 2 working PCs"): hwtest builds may be signed 8f69835b (owner's PC) or 6c323ad9 (PS5KILLER); com.ramentime.game only 8f69835b (PR #354 and plan section 1). hwtest 0.1.121 on the Pixel is 6c323ad9; an hwtest from the owner's PC needs `adb uninstall com.ramentime.hwtest` first.
7. Java gate lint: 7 errors in BtTriggerRelay.java (BLUETOOTH_CONNECT not declared, blocked private API at target 37, API-31 calls with minSdk 29). Fixing needs a permission or reworking optional content.
8. Decided 2026-12-17: Task 6.3 installs 1.0.0 into the main profile (user 0); RT_2 0.1.119 sits only in the Private space (user 10) with no campaign. Plan Task 6.3 rewritten in #361.

## Checkpoints (Task 2.2)

From main 5288ad52, HOST, at `.tools/checkpoints-5288ad52` (git-ignored). Load with `--checkpoints` (PR #358).

| Act | SHA-256 |
|---|---|
| 01-after-opening | 1ce2a55426746e287e9685c226cf83a92c0c27fc7d3d58cdc707c6271a39ba48 |
| 02-seal-03 | 37b05ad5eea882f2499b0826daca7b4c80fa95013cd7878f537bb0c54d6fbb54 |
| 03-seal-07 | 273244cad7716eb596a9153fda5b940900cc841eee887468a35d09e04660f8c2 |
| 04-seal-14 | 8c45391eed097ae1d88d64f412d31068540840623db41c992796b6122af04910 |
| 05-before-susano | 40b24da46282f0babcb2fcffa36cf0cdbbf3ced51883f604bc25059116ee45ac |

## Optional entry points (Task 2.1, DEC-8: ship as-is)

| Entry point | Host coverage | Device row |
|---|---|---|
| Boss Suite | 11 suites (boss_suite_s0, boss_suite_loadout, boss_signature, ...) | HW-1: enter, start a fight, leave |
| Extras & Arcade | 13 suites (aaa_wave2_contract, economy_loop, ...) | HW-1: open each entry, back out |
| Kaedama NG+ | 29 suites (arena_depth5, boss_depth6, ...) | - |
| Festivals | 20 suites (cooking_depth3, coop_depth5, counter_input, ...) | - |
| Ramen Party (wireless) | WirelessLoadChecks.java only, not in a gate script | HW-1: open, cancel, no crash; offline (L7) shows a clear message |
| Bluetooth adaptive triggers | none (lint errors above) | HW-3 M4: record what is felt |

## Defect ledger

Certification defects D1–D11 come from `docs/validation/hardware-certification-58eddb6.md`. D12–D15 come from the Dec 15 reports. The Task 1.1 table's "DEC-1..DEC-9" rows are these D1–D9 (see ruling in the workspace ledger).

| ID | Sev | Source | State | Fix PR | Device-verified |
|---|---|---|---|---|---|
| D1 | P3 | Cert 58eddb6: drawer close loses focus | FIXED-UNPINNED (6bf03796) | - | NOT_RUN(HW-0) |
| D2 | P2 | Cert: title not full-screen on 1080p | NEEDS-DEVICE | - | NOT_RUN(needs HDMI, HW-2) |
| D3 | P2 | Cert: misleading New game warning | FIXED-HOST (6bf03796; LobbyRows policy + MenusDepth4Checks) | #360 | DONE (HW-0 2026-12-17) |
| D4 | P2 | Cert: target-hit callout never shown | FIXED-HOST (tutorial_refinement) | - | NOT_RUN(HW-0/OP-1) |
| D5 | P3 | Cert: rim accent tint overwritten | KNOWN-ISSUE (NEEDS-DEVICE) | - | NOT_RUN |
| D6 | P3 | Cert: combat card rim grey | Looks fixed on device (bronze rim, HW-0 S8) | - | PARTIAL (not colour-measured) |
| D7 | P1 | Cert: boss-fight HUD takes over screen (fixed e256d95) | DONE | - | DONE (HW-0 S8, Kettle Warden) |
| D8 | P2 | Cert: D-pad does not switch counter tabs | FIXED-HOST (6bf03796; MenuControlsChecks, complete_game_cohesion) | - | NOT_RUN(HW-0) |
| D9 | P2 | Cert: GC during play (DEC-6 bar <=25%) | FAIL-DEVICE (follow-up fixes merged: #462 HUD label cache, #466 per-device motion cache, #468 `cachedJString`, #472 `onTrimMemory`/`onLowMemory`, #475 egg pool 128, #476 `onSaveInstanceState` spill, #477 `VkPipelineCache`) | #377 (`0bed5da`), #462 (`18cf1e9`) | FAIL-DEVICE: HW-1 16/20 (80%), HW-1b probe 37/90 (41%), HW-1c 8P soak 39/61 (64%); retest pending HW-2 |
| D10 | P3 | Cert: ghost HUD backdrop | KNOWN-ISSUE (NEEDS-DEVICE) | - | NOT_RUN(HW-2) |
| D11 | P3 | Cert: double focus marker in Settings | FIXED-HOST (HudTextChecks) | - | NOT_RUN |
| D12 | P2 | Boss Suite touch bar covers Start fight (Dec 15 perf) | DONE | #357 | DONE (HW-1, touch) |
| D13 | P2 | run-virtual-gamepad.cmd compile failure (Dec 15) | FIXED-HOST | #353 | n/a (host) |
| D14 | P3 | Old install map showed Main Street (Dec 15) | DONE | - | DONE (HW-1, Common row) |
| D15 | P1 | South walk from Market does not reach Lake (Dec 15) | DONE | - | DONE (HW-0 S6) |
| D16 | P3 | HW-0: GATE LOCKED banner stays up inside the boss shop | DONE (`gatePromptLines` silent while `shopVisit.active`; `finish_d16`) | #378 (`5a37526`) | PASS (HW-1b 2026-12-17: banner at approach, absent inside pressure-house shop, back outside) |
| D18 | P2 | HW-1: "A: more (n/m)" on NPC chats and shop doors does not page | FAIL-DEVICE (reopen lead: `world.nearGate(i)` at `gameplay/session.h:8706` skips page-turn near a gate; unverified) | #380 (`b1f812d`) | FAIL Sal (HW-1b 2026-12-17: 2-page lines beside Portland west gate re-talked instead of page 2/2); Hannah NOT_RUN (Owen/Bram took Confirm) |
| D19 | P3 | HW-1: boss-met quest line lost on a second restore | FIX-MERGED (Continue placement autosave trigger; `finish_d19`, `AutosaveRetryChecks`) | #379 (`82140a4`) | NOT_RUN (HW-1b: Rail Conductor platform not reached) -> HW-2 |
| D20 | P3 | HW-1: lobby buttons need two taps in touch play | FIX-MERGED (`TouchTapPolicy` + `TouchTapChecks`) | #392 (`7a9ea4c`) | seen HW-1; device retest pending HW-2 |
| D17 | P3 | HW-0: New game slot dialog needed a D-pad press before Confirm (seen once) | FIX-MERGED (focus default row when pad connected + hat on `ListView`) | #460 (`16e5882`) | seen HW-0 S3 & HW-1b 3+ times (incl. Continue); local Confirm worked in `2026-12-18-traversal` (uncommitted `0.1.130-slot-focus`); retest #460 in HW-2 |
| D21 | P1-cand | HW-1b: first fresh-install New game placed party inside Market hall, unable to move (survived Return/force-stop/Continue) | OPEN (needs host repro of `hwtest-fresh-stuck.tar`) | - | seen once HW-1b (2 clean repeats normal); HW-1c walk captures recorded (pass criteria not established) |
| D22 | P3 | HW-1b: walking north toward Market Kuru Kuru counter moved P1 past back counter line out of view | OPEN (needs repro) | - | seen HW-1b (`D22-p1-past-north-wall.png`) |

## Tooling defects

| ID | Defect | State |
|---|---|---|
| T1 | `capture.sh live` could not enter the game (focused "> Continue game", slot dialog) | FIXED, #362 (merged) |
| T2 | `capture.sh probe` logged no `RamenPerf` | PASS — FIXED #376 (merged `87244b8`). `PerfCapturePolicy` + `PerfCaptureChecks` 10. Device-verified HW-1b (2026-12-17): `capture.sh hw1b-fight 900 probe 8` logged 90 `RamenPerf` windows (HW-1 had zero). |

## Batch 2026-12-17

All six batch PRs from base `483e8fad` are now merged to `main`: #375 (`01c9e95`, OP-1 script), #376 (`87244b8`, T2), #377 (`0bed5da`, D9), #378 (`5a37526`, D16), #379 (`82140a4`, D19), and #380 (`b1f812d`, D18). HW-1b subsequently ran on `com.ramentime.hwtest` `0.1.124-main-2448da5` (`2448da57`); see `docs/validation/hardware/2026-12-17-HW-1b/report.md`.

## Merged on `main` (through `7d16737`)

| PR / Commit | Merge SHA | Summary |
|---|---|---|
| #459 | `58d60d3` | CI: add GitHub Actions host-gate workflow running `tools/build-and-test.sh` |
| #460 | `16e5882` | D17: focus slot dialog default row when a pad is connected and handle hat on `ListView` |
| #461 | `9dd4a61` | Bowl Builder technique refusal names the level it needs |
| #462 | `18cf1e9` | D9: cache HUD labels on render thread to skip unchanged UI posts and `getText` copies |
| #463 | `97a48e2` | Crew members stop repeating one victory line all campaign |
| #464 | `10812ce` | W2-5: clear burn and garlic mark on boss phase transition |
| #465 | `e5714e9` | W2-1: route Back gesture/button to pause menu instead of finishing `GameActivity` |
| #466 | `812fa9b` | W2-2: per-device motion cache to avoid thrashing on alternating gamepads |
| #467 | `c18c9cc` | Final Golden win banner names the step that remains |
| #468 | `4711d67` | W2-7: cache remaining JNI text getters with `cachedJString` |
| #471 | `3c66b7a` | CI: use Ninja generator, cache `build/`, raise Host gate timeout to 60m |
| #472 | `42f2de8` | W2-3: release transient HUD and journal caches in `onTrimMemory`/`onLowMemory` |
| #475 | `ceb0913` | W2-6: widen Arena egg pool from 64 to 128 slots |
| #476 | `c5a96f2` | W2-4: spill oversized `onSaveInstanceState` records to app-private file |
| #477 | `9eee17e` | W2-8: add disk-backed `VkPipelineCache` |
| #478 | `63500e3` | Collapsed guide names what Confirm does: doors, seats, landmarks, plaques, spots |
| #479 | `6e85c1f` | Quest line keeps a two-sentence step whole |
| #480 | `9c224aa` | fix(android): preserve journal selection on trim/low-memory (PR #472 P2) |
| #481 | `5b0acae` | fix(`vk_renderer_v5`): fence reset ordering and `gpuClockFd` double-close safety |
| #483 | `6bdd23c` | fix(video): track `MediaPlayer` immediately and notify native on Vulkan (W3) |
| #484 | `96796f1` | fix(diagnostics): declare `CalibrationActivity` in manifest (W3) |
| #485 | `8ca63d6` | fix(audio): stop `CuePlayer` zero-write spin and back off retries (W3) |
| #486 | `a2a842b` | fix(controllers): guard template spinner index and cache USB device map (W3) |
| #487 | `4f238fa` | fix(jni): null-guard frame arrays and clear swallowed JNI exceptions (W3) |
| #488 | `743545e` | fix(companions): size `eggSnapshot` from `Arena::eggs` (W4) |
| #489 | `a964bf6` | fix(coop): guard `takeCallout` when ambient banner is active (W4) |
| Direct commit | `7d16737` | Fix Pixel playtest regressions: cutscenes, tutorial R3/counts, arena props, HUD hue, and NPC dialogue on fight start |

## Open PRs (not landed)

| PR | Branch | Summary |
|---|---|---|
| #482 | `fix/w3-host-gate-ccache-shard` | CI: add ccache and always-save build cache to Host gate (open, unmerged) |
| #490 | `fix/w4-5-story-quests-dead-branches` | Simplify market trigger handling in story quests (open, unmerged) |

## Queued / Blocked local patches (unpushed, not landed)

- No code patches counted as landed here. Unpushed local patches awaiting push or file-lock release remain outside the Merged section above.
- This `docs/validation/finish-status.md` update patch (base `7d16737`) is local/unpushed until pushed and merged via PR.
