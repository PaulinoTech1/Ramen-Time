# Host gate baseline, 2026-12-16 (Task 0.2)

Plan: docs/superpowers/plans/2026-12-16-finished-product.md
Commit: c4836b92 (branch finish/0.2-baseline, cut from origin/main c4836b92 plus the fix below)
Machine: Windows host, MSVC, `tools\run-host-gate.cmd` (2026-12-16 run, final).

## Result

| Item | Expected (plan) | Got |
|---|---|---|
| Build | all targets compile | PASS: 680/680 targets |
| ctest | 0 failed of 553 | **FAIL: 50 failed of 553 (91% passed)** |
| HOST_BENCH_CHECKSUM | 2796 | **3062** (stop-and-ask event, plan 0.1) |
| NDK leg | PASS | PASS (`NDK_LEG_RESULT=PASS`) |
| Gate | RESULT: PASS | **RESULT: FAIL (ctest)** |

Suites in ctest: 553. Failed suites are listed below (from gate-ctest.log).

## Failing suites (not yet classified)

- 9 - counter_input (Failed)
- 25 - coop_depth2 (Failed)
- 35 - restaurant (Failed)
- 68 - voice (Failed)
- 70 - fight_hud (Failed)
- 71 - text_focus (Failed)
- 74 - text_depth3 (Failed)
- 109 - twelve_player (Failed)
- 130 - debate_depth2 (Failed)
- 134 - storm-delivery (Failed)
- 136 - fourth-egg-quest (Failed)
- 147 - alley-chairman (Failed)
- 171 - pressure_challenge (Failed)
- 223 - miss_ramen_interior (Failed)
- 224 - miss_ramen_visit (Failed)
- 241 - susano (Failed)
- 249 - interiors_depth4 (Failed)
- 250 - interiors_depth5 (Failed)
- 251 - interiors_depth6 (Failed)
- 312 - balance_depth3 (Failed)
- 313 - balance_depth4 (Failed)
- 314 - balance_depth5 (Failed)
- 330 - session_integration (Failed)
- 345 - cooking (Failed)
- 346 - cooking_depth (Failed)
- 361 - perf_depth3 (Exit code 0xc0000409
- 362 - perf_depth4 (Exit code 0xc0000409
- 374 - draw_result (Failed)
- 389 - post_defeat_errand (Failed)
- 392 - gate_transition_tests (Failed)
- 394 - traversability_tests (Failed)
- 395 - gateless_tier_a (Failed)
- 396 - replay (Failed)
- 398 - qa_lab (Failed)
- 410 - domain_show (SEGFAULT)
- 422 - story_npc_bodies (Failed)
- 425 - guidance_depth3 (Failed)
- 452 - r1_journal_stage (Failed)
- 466 - tour_beat_interrupt (Failed)
- 469 - counter_rest (Failed)
- 498 - tensor_g5_nextgen (Failed)
- 502 - companions (Failed)
- 510 - human_path_audit (Failed)
- 532 - economy_depth2 (Failed)
- 533 - economy_loop (Failed)
- 534 - economy_depth4 (Failed)
- 535 - economy_depth5 (Failed)
- 536 - economy_depth6 (Failed)
- 537 - tutorial_refinement (Failed)
- 553 - living_worcester_phase_e3 (Failed)

Two perf suites (perf_depth3, perf_depth4) exit with 0xc0000409 (stack buffer overrun), not a test assertion.

## Defects recorded

- **D-G1 (P1, fixed in this branch):** `tests/story_npc_bodies_tests.cpp:241` and `tests/boss_shop_visit_tests.cpp:201` used GCC/Clang `__builtin_ctz`; MSVC reports C3861. Replaced with `std::countr_zero` (C++20 `<bit>`). Both targets compile under `tests\vsdev.cmd`. RED: the MSVC compile error; GREEN: both targets build.

## Not done in Task 0.2

- The 50 failing suites are **not classified** (plan step 4: `git log -S` per suite, intentional change or regression, one `D-G<n>` ledger row each). Each needs an owner-facing decision or a fix through Appendix A.
- Checksum 3062 vs 2796: **owner decision required** (plan 0.1 says stop and ask). Not re-pinned.
- Job cap: `NUMBER_OF_PROCESSORS` does not limit the gate's parallelism (the header still says 16 jobs). This caused the memory pressure during the runs.
