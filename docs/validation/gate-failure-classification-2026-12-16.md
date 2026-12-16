# Host gate failure classification, 2026-12-16 (plan Task 0.2, step 4)

Source: `host-build/gate-ctest.log` from the final gate run on `finish/0.2-baseline` (50 of 553 suites failed; see `docs/validation/finish-baseline-2026-12-16.md`).

## Categories

- **INT** (intentional candidate): a commit on `main` announces the behaviour change, and the failing suite pins the old behaviour. Fix = re-pin, via its own PR that quotes the commit, and needs the owner's "accepted" (plan 4.2).
- **BAL** (balance change, not announced): a commit changed boss or party scaling without saying so. Owner must decide if the new numbers are right (plan 4.2). Not re-pinned here.
- **SAVE** (save or checkpoint validation changed): owner decision, never changed by an agent (plan 0.1).
- **GOLDEN** (replay or digest): owner decision; golden files are never re-recorded by an agent (plan 0.1).
- **REG** (regression candidate): the suite fails on behaviour a commit did not announce as intended. Fix the game, do not re-pin.
- **PERF** (host perf ceiling): needs a profile run before any decision.
- **UNV** (unverified): no failure message captured, or the attribution in parallel ctest output is ambiguous. Needs a single-suite run to classify.

## Method and caveats

1. Failure messages come from `gate-ctest.log`. ctest ran in parallel, so a few messages may belong to a neighbouring suite. Those suites are marked UNV, not INT.
2. For each suite, the last commit touching its test file was recorded. Candidate source commits came from `git show --stat` on commits after `e7dff245`: `46c833ce` (eat shop orders immediately, checkpoint bounds 400→440), `cf2b1ae3` (side-quest failability), `9935d934` (cooling settles to simmer), `35ca6b2f` (117-file sync, boss/party scaling changed), `df8df6ec` (draw existing models without copying).
3. **Not verified:** each INT row assumes the announced change is the cause. That is confirmed only by a single-suite run on the commit before the announced change. Not done in this pass.
4. `story_npc_bodies` never compiled on MSVC before the D-G1 fix, so its failure may be pre-existing rather than new.
5. The bench checksum (3062 vs 2796) and `tensor_g5_nextgen` digest are linked. Commit `e7dff245` says "Boss approved bench 2796", so the change came after that commit. Likely sources: `46c833ce` and `35ca6b2f`. Owner decision.

## Summary

| Category | Count | Next action |
|---|---|---|
| INT | 21 | Confirm each by a single-suite run, then re-pin in its own PR quoting the commit (owner accepts) |
| BAL | 5 | Owner decides the party/boss scaling numbers |
| SAVE | 1 | Owner decides the checkpoint bounds (`46c833ce`) |
| GOLDEN | 3 | Owner decides; no re-record by an agent |
| REG | 3 | Fix the game (`pressure_challenge` may be unwinnable; `draw_result` semantics) |
| PERF | 2 | Profile `perf_depth3/4` (also exit 0xc0000409) |
| UNV | 15 | Single-suite runs: done, all reproduce (see below) |

## Per-suite table

| Suite | Category | Evidence | Confidence |
|---|---|---|---|
| counter_input | UNV | no message captured; touches counter ordering (likely 46c833ce) | low |
| coop_depth2 | UNV | ambiguous attribution in parallel ctest output | low |
| restaurant | INT | 46c833ce "Eat ramen shop orders immediately": order flow changed; test pins old order-then-eat | high |
| voice | UNV | "challenge: title speaks"; last test change 821f4d47 | low |
| fight_hud | UNV | HUD line-length/compact assertions; touched by no announced change | low |
| text_focus | UNV | counter view 4600-char pin (measured 4199); copy | low |
| text_depth3 | UNV | HUD compact pin; copy | low |
| twelve_player | SAVE | "meal saves at version 4": save/meal version; 46c833ce changed checkpoint validator bounds | medium |
| debate_depth2 | INT | cf2b1ae3 "fair failability to side quests" changed debate.h; test pins old finality line | medium |
| storm-delivery | INT | cf2b1ae3 changed storm_delivery.h; "cold" brief text | medium |
| fourth-egg-quest | INT | cf2b1ae3 changed fourth_egg_march.h; fallback appears after march | medium |
| alley-chairman | INT | cf2b1ae3 changed alley_chairman.h; debrief ending text | medium |
| pressure_challenge | REG | cf2b1ae3 changed pressure_challenge.h; "optimal parameters score 100 and succeed" fails: possible unwinnable challenge | medium |
| miss_ramen_interior | INT | 46c833ce changed miss_ramen_interior.h; cursor sequence order/eat changed | high |
| miss_ramen_visit | INT | 46c833ce; ordering #812 tray count | high |
| susano | BAL | 35ca6b2f party HP step (boss_scaling.h) changed player scaling; "+500 per extra player" pin | medium |
| interiors_depth4 | INT | 46c833ce; eat label | high |
| interiors_depth5 | INT | 46c833ce; order label | high |
| interiors_depth6 | INT | 46c833ce; counter joiner order after release | high |
| balance_depth3 | BAL | 12P aggressive TTK band; 35ca6b2f boss_scaling change | medium |
| balance_depth4 | BAL | same as balance_depth3 | medium |
| balance_depth5 | BAL | Golden crew-off outlier; boss scaling | medium |
| session_integration | INT | 46c833ce; #812 costs 4 tickets, fills tray | high |
| cooking | INT | 9935d934 "cooling settles to a simmer instead of cold" changed cooking.h; temperature clamp pin | medium |
| cooking_depth | INT | 46c833ce; eat action fullness label | medium |
| perf_depth3 | PERF | "fight tick allocation ceiling" fails; perf ceiling pin on host | low |
| perf_depth4 | PERF | same as perf_depth3 | low |
| draw_result | REG | df8df6ec "draw existing models without copying": moved-out Model expected intact | medium |
| post_defeat_errand | INT | 46c833ce; ordering #812 puts it on the tray | medium |
| gate_transition_tests | UNV | gate prompt names Collect; copy | low |
| traversability_tests | UNV | Southbridge return guidance names Collect; copy | low |
| gateless_tier_a | UNV | 12-player seam crossing carries full party; no announced change | low |
| replay | GOLDEN | opening_fight_600 diverges at tick 60; bb1c9a79 recaptured golden, later commits changed gameplay | high |
| qa_lab | GOLDEN | host run matches golden hashes | high |
| domain_show | REG | crashes with SegFault when run alone (ctest "Exception: SegFault"); not an assertion | high |
| story_npc_bodies | UNV | first run on MSVC (file never compiled before the D-G1 fix); "branch encourages the counter" pin | low |
| guidance_depth3 | UNV | full-party guide objective; copy | low |
| r1_journal_stage | UNV | next-step pointer (teach batch M7); copy | low |
| tour_beat_interrupt | INT | 46c833ce; #812 works after final beat | medium |
| counter_rest | INT | 46c833ce; ordering after rest | medium |
| tensor_g5_nextgen | GOLDEN | digest == 3060 check fails; tied to bench checksum | medium |
| companions | BAL | Kettle Warden HP 700 vs 1000 with 3 humans; 35ca6b2f party HP step | high |
| human_path_audit | UNV | human path audit FAIL; no message | low |
| economy_depth2 | INT | 46c833ce; order label states full tray | medium |
| economy_loop | INT | 46c833ce; counter order names item | medium |
| economy_depth4 | INT | 46c833ce; eat label too full | medium |
| economy_depth5 | INT | 46c833ce; eat label with bowl gain | medium |
| economy_depth6 | INT | 46c833ce; corrupt tray orders nothing | medium |
| tutorial_refinement | UNV | D7 fix HUD compact (<=9 lines); copy | low |
| living_worcester_phase_e3 | UNV | reader journal derivation steps; copy | low |

## Single-suite confirmation (run 2026-12-16)

All 37 INT and UNV suites were run alone with `ctest -R "^<name>$"` under `tests\vsdev.cmd`, one at a time. Logs: `.superpowers/sdd/2026-12-16-finished-product/single/`.

- **37 of 37 fail when run alone**, so none of the failures came from parallel output mixing.
- `domain_show` crashes with a SegFault, so it moves from UNV to REG (crash, P1 by plan default).
- The INT rows are still inferences from commit messages. They are not yet tied to a specific line change.
- Runner note: the batch script printed `%errorlevel%` literally, so exit codes were not captured. Results were read from each suite's log.
