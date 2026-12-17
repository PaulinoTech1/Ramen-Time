# Finish status (plan: docs/superpowers/plans/2026-12-16-finished-product.md)

Last updated: 2026-12-17 15:05 by Claude (Opus 5.5) on PS5KILLER
Next task: 4.1 OP-1 device prep (Sat Dec 19 evening: install the latest hwtest, fill the build line in OP-1-script.md); then OP-1 (Sun Dec 20, owner) and 3.3 HW-2 (Tue Dec 22, owner + monitor)
Blocked on: owner review of PRs #375-#380 (batch 2026-12-17); the HW-1b device pass did not run here (the Pixel is not at PS5KILLER); its rows are handed off for offsite testing on branch `hwval-0.1.123-batch` (exact APK, checkpoints, pads, README row sheet), else HW-2; owner decisions on balance (35ca6b2f), goldens and checksum

| Task | State | Branch / PR | Evidence | Date |
|---|---|---|---|---|
| 0.1 | DONE | #345 merged; decisions in finish/0.1-status-decisions | owner said "use the defaults" in chat 2026-12-16 | 2026-12-16 |
| 0.2 | DONE | #346 merged | HOST full gate on main 5288ad52: 545/553, the 8 owner suites fail, checksum 3062, NDK PASS | 2026-12-16 |
| 0.3 | DONE | finish/0.3-build-rc #354 | HOST: negative exit 1; hwtest passes with either PC's key; com.ramentime.game refused unless 8f69835b | 2026-12-16 |
| 0.4 | DONE | finish/0.4-doc-gate-numbers #355 | docs only | 2026-12-16 |
| 0.5 | DONE (java-gate still red: lint in BtTriggerRelay, Shizuku jar) | finish/0.5-virtual-gamepad #353 | HOST: virtual gamepad 3140, chaos 658, haptics 132, run-java-checks PASS | 2026-12-16 |
| 1.1 | DONE | finish/1.1-defect-audit #356 | docs/validation/defect-audit-2026-12-17.md | 2026-12-16 |
| 1.2 | DONE (nothing to do on host) | - | no OPEN P1 reproduces on the host; D7, D15 wait for HW-0 | 2026-12-16 |
| 1.3 | DONE | #357 (D12), #360 (D3 pin); batch 2026-12-17: #380 (D18), #377 (D9), #378 (D16) | HOST: PauseScrollPolicyChecks 65, MenusDepth4Checks 50; finish_d18 17 checks, finish_d16 9 checks, HudTextChecks 103; device checks in HW-2 | 2026-12-17 |
| 1.4 | DONE | finish/0.1-status-decisions; #379 (D19) | docs/release/1.0.0-known-issues.md (D17, D20 added 2026-12-17); HOST finish_d19 46 checks, AutosaveRetryChecks 29 | 2026-12-17 |
| 2.1 | DONE | finish/0.1-status-decisions | see "Optional entry points" below | 2026-12-16 |
| 2.2 | DONE (device load in HW-1) | finish/2.2-checkpoint-package #358 | checkpoints from 5288ad52, SHA-256s below | 2026-12-16 |
| 3.1 | DONE | finish/3.1-hw0-report #361 | PIXEL-HANDHELD, VIRTUAL-PAD, hwtest 0.1.122-prs352-360: S1-S8 PASS (S7 rule set to the shop-checkpoint design by the owner 2026-12-17; plan S7 and L6 updated in #361) | 2026-12-17 |
| 3.2 | DONE (with FAILs) | finish/3.2-hw1-report #363 | explore soak FAIL strict (2/90 windows <59.5); D9 FAIL (GC 16/20 fight windows); L1/L4/L6 PASS, L2/L3/L5 NOT_RUN, L7 moved to HW-3; checkpoint loads 5/5 PASS | 2026-12-17 |
| 3.3 | TODO | (HW-2, Tue Dec 22) | also carries the HW-1b rows that did not run 2026-12-17: T2 probe RamenPerf (#376), D18 Sal/Hannah paging then L2/L3, D16 Kettle Warden shop, D9 two Rail Conductor fights (DEC-6), D19 restore sequence, 15-min explore soak with no screenshots. Batch APK: hwtest 0.1.123-batch, SHA-256 37c7f1148228a1eb12bb145f1a0a16e95b09ad70ea2329ab3d28f3b7e83865b3 (local integration of #375-#380 on 483e8fad; HOST gate 552/560, the 8 owner suites, checksum 3062, NDK PASS) | - |
| 3.4 | TODO | (HW-3, Sat Dec 26) | - | - |
| 4.1 | IN_PROGRESS | OP-1 script #375 (finish/4.1-op1-script) | docs/validation/playtest/OP-1-script.md; build line filled in when the device is prepared Sat Dec 19; the switch to `02-seal-03` needs Claude in chat (adb) | 2026-12-17 |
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
| D9 | P2 | Cert: GC during play (DEC-6 bar) | FIX-IN-REVIEW (Java per-frame allocation cuts: HudText regex precompile, HUD setText only on change, stick-input boxing, per-device controller caches; HW-1's perfProfile HUD text likely inflated fight GC) | #377 | FAIL (HW-1); retest NOT_RUN(HW-1b, phone unreachable) -> HW-2 |
| D10 | P3 | Cert: ghost HUD backdrop | KNOWN-ISSUE (NEEDS-DEVICE) | - | NOT_RUN(HW-2) |
| D11 | P3 | Cert: double focus marker in Settings | FIXED-HOST (HudTextChecks) | - | NOT_RUN |
| D12 | P2 | Boss Suite touch bar covers Start fight (Dec 15 perf) | DONE | #357 | DONE (HW-1, touch) |
| D13 | P2 | run-virtual-gamepad.cmd compile failure (Dec 15) | FIXED-HOST | #353 | n/a (host) |
| D14 | P3 | Old install map showed Main Street (Dec 15) | DONE | - | DONE (HW-1, Common row) |
| D15 | P1 | South walk from Market does not reach Lake (Dec 15) | DONE | - | DONE (HW-0 S6) |
| D16 | P3 | HW-0: GATE LOCKED banner stays up inside the boss shop | FIXED-HOST (gatePromptLines silent while shopVisit.active; finish_d16) | #378 | NOT_RUN(HW-2) |
| D18 | P2 | HW-1: "A: more (n/m)" on NPC chats and shop doors does not page | FIXED-HOST (talk/order beside the line's own speaker claimed Confirm and reset the page; finish_d18. Hannah's "menu": after Glassbeak, Confirm orders the bowl; Guard+Confirm opens the rematch menu) | #380 | NOT_RUN(HW-2) |
| D19 | P3 | HW-1: boss-met quest line lost on a second restore | FIXED-HOST (L4 restored from the instance-state Bundle, the slot kept its pre-fight RTBOSS, L6 force-stop dropped the Bundle; Continue placement is now an autosave trigger, guarded after a rejected record; finish_d19, AutosaveRetryChecks) | #379 | NOT_RUN(HW-2) |
| D20 | P3 | HW-1: lobby buttons need two taps in touch play | KNOWN-ISSUE (in 1.0.0-known-issues.md) | - | seen HW-1 |
| D17 | P3 | HW-0: New game slot dialog needed a D-pad press before Confirm (seen once) | KNOWN-ISSUE (NEEDS-REPRO; in 1.0.0-known-issues.md) | - | seen HW-0 S3 |

## Tooling defects

| ID | Defect | State |
|---|---|---|
| T1 | `capture.sh live` could not enter the game (focused "> Continue game", slot dialog) | FIXED, #362 (merged) |
| T2 | `capture.sh probe` logged no `RamenPerf` | FIXED-HOST #376. Cause: the probe always runs paused and the frame-timing gate dropped paused frames (HW-1's note blamed `profiling=true`; that was wrong). `PerfCapturePolicy` + PerfCaptureChecks 10. Device check in HW-2 |

## Batch 2026-12-17

The owner asked for the next part of the plan as one batch with one approval ("one task at a time" set aside for it). Six units ran in parallel from base 483e8fad (baseline HOST gate 549/557, the 8 owner suites, checksum 3062, NDK PASS): #375 OP-1 script, #376 T2, #377 D9, #378 D16, #379 D19, #380 D18. Each code PR's full gate showed only the 8 owner suites and checksum 3062. The approval also counted as the day's DEC-5 "go" for one device pass (HW-1b); the Pixel never came back on wireless adb, so nothing ran on the device.
