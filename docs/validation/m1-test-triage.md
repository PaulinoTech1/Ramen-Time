# M1: triage of the failing host suites (playable-by-Dec-30 plan)

Started 2026-12-08 on `playable-path-1`, which builds on PR #16 (`refinement-prep-2026-12-07`). Plan: `docs/plans/playable-by-dec30.md`.

## Method
1. **When did each suite break?** Built and ran only the failing suites at 20 commits back to Nov 17, to bracket each suite's first failing commit.
2. **What exactly fails?** Compiled "keep going" copies of each suite, with `require()` set to continue instead of exiting, to list every failing check rather than just the first.
3. **Is it a bug or a stale test?** For each failure, printed what the game now produces and judged whether that's right for a player. Deliberate behavior changes get the test updated. Anything wrong for a player gets the game fixed.

## Status: 37 → 28 failing suites (0 new failures)
Fixed so far: `story`, `signal`, `r1_journal_story`, `r1_journal_stage`, `r4_journal` (17,772 checks), `r1_derivation`, `canal_retreat`, `r2_bridge`, `world`. `worcester_wave2` was updated to the corrected story rule.

## Real bugs found and fixed
| Bug | What a player saw | Fix |
|---|---|---|
| **Story choices before the story** | Wave 2 (`32890c9`) halved every story quest's choice clock but left the beats where they were. Perfect Pressure offered its choice on visit 2 and its beats 2–3 never showed. A third of the quests offered a choice before their own first beat: The Stolen Broth's at visit 7 with beats at 10–12; The Last Bowl of Worcester's at 17 with beats at 30–33. | `storyBranchClock` is back to "the visit after the last beat". `worcester_wave2_tests` now checks that rule for every story quest. |
| **"The engineers asks."** | The story choice header used "asks" for the six plural NPCs (activists, debate teams, delivery riders, engineers, four friends, protesters). Four tests had pinned the wrong wording. | Verb agreement in `storyBranchBlockText`; a new check in `counter_story_branch_tests` covers every branching quest. |

The campaign probe (`full_campaign_run_tests`) still finishes, 14/14 seals → THE FIFTH BOWL with `issues=0`. With the restored timing, two Market story choices are now pending at the Golden Rematch spot. The probe now answers them with Confirm before starting the rematch, as a human would. A human sees each choice on screen, and nothing gets stuck.

## Checked and not bugs (deliberate changes; tests to update)
| Change | Commit | Suites |
|---|---|---|
| A Confirm press at a guarded gate starts the guard's fight ("The Kettle Warden blocks the east gate! Defeat it to pass.") instead of doing nothing | `4607abd` | `session_integration` |
| Gate cooldown after travel lowered from 30 to 15 ticks, still with a fresh-press requirement | `4607abd` | `fight_end_travel`, `qf_map_navigation` |
| Tether radius raised from 6 to 8 (10·(n−1)/n for large parties) | `4607abd` | `tether`, `traversability_tests`, `exploration_guide` (clamp) |
| Canal District gained a south exit (Foster Street to Norwich Street), so it is no longer a sealed pocket and the "A boss waits just inside" warning correctly drops. Routes to Norwich now run east via the Canal. | 12-district world | `guard_aware_routes`, `guidance_fixes`, `r1_guidance_map`, `r1_m4_guidance`, `r2_active`, `r3_handoff`, `wayfinding_tests` |
| The 3D wayfinding arrow stays on through all 14 seals, not just until the first | `kWayfindingArrowSealLimit` | `wayfinding_tests` |
| Victory banners now open with the boss's line, followed by the progress line ("…is beaten. Seals 1/14." / "…the gate it guarded stands open."), and last 320 ticks | Wave 2 | `guidance_fixes` |
| 12 areas: longer map, new gates (Kelley south, Norwich west and north), more streaming chunks, a wider soak tour | Wave 2 / walking space | `fight_hud`, `text_focus`, `r1_m5`, `r1_m4_markers`, `kelley_scene_tests`, `norwich_scene_tests`, `seamless_loading`, `long_duration_soak` |
| Golden replay hashes recorded before many intentional simulation changes | since before Nov 17 | `replay`, `qa_lab`: re-baseline at the end of M1 |

Still to examine: `winter`, `profile_routing`, `r1_resolver`, and the Shrewsbury trading-floor Broker prompt in `exploration_guide`.

## Batch 2 (2026-12-08, branch `m1-tests-batch-2`): 28 → 25 failing
Reproduced first: a clean MSVC/Ninja build of all 320 ctest suites on `playable-path-1` gave the same 28 failures.

| Suite | Finding | Change |
|---|---|---|
| `winter` | Not a bug. The 20,000-tick soak reached the Canal 5 times (needs > 5) because open-gate ambushes pick the destination's undefeated boss, the Kettle Warden, and the soak's random input never confirms or dodges an ambush. The setup already beat the Tonkotsu Titan for the same reason. | Setup also beats the Kettle Warden: 7 Canal visits, story stage 0, 21,354 checks pass. |
| `profile_routing` | Stale. It pinned "exploring beats a held regional fight", the order the D7 HUD fix (`e256d95`) reversed on purpose. `regional` is reset on every victory, defeat and exit, so a held one is always a live fight. | Check flipped to the new rule. |
| `r1_resolver` | Not a bug. The pin said the F2 dedup branch was unreachable; the Chashu Emperor (district "Kelley Square", in the Kelley Square area) now reaches it, and the branch does the right thing ("waits in Kelley Square", never "Kelley Square, Kelley Square"). | Pin rewritten to check the output for every venue-less boss and that exactly one boss takes the branch. |
| `text_focus` | Arrival banners now carry a third, bracketed district micro-event line (a shipped feature); the fixtures only covered 10 of the 12 areas. | Banner rule allows the optional micro-event line; fixtures cover all 12 areas. **Still red** on the map cap (see decision 3). |
| `fight_hud` | Fixture visited only 10 areas. | Fixture visits all 12. **Still red** on the map cap (decision 3). |

Left red on purpose:
- `tether`, `traversability`: they encode "a lone player can't reach a gate while the party stays behind". The radius went from 6 to 8 in `4607abd`, so one player can now pull the party through a gate, and `gameplay/tether.h`'s comment still describes the old rule. Waiting on decision 2.
- `replay`, `qa_lab`: golden replay hashes; re-baselining needs the owner's word (see `tools/gate-report.py`).
- `kelley_scene`, `norwich_scene`: the scenes still model closed ends where gameplay now has gates (see "Needs a device look").

Next: `fight_end_travel` (15 checks; gate travel was reworked in `4607abd`, so this needs reading, not number swaps), `session_integration`, `qf_map_navigation`, `wayfinding`, `seamless_loading`, `long_duration_soak`, `district_look`, and the guidance suites.

## Batch 3 (2026-12-09, branch `m1-tests-green-2026-12-09`): all suites green
On main at `49f41bc` plus PR #32, a full MSVC Release ctest run gave 35 failures. Every one also failed on plain main, and the same 35 (plus 5 since fixed) failed at `2141914`. All 35 now pass: 331/331, HOST_BENCH_CHECKSUM 3521.

- Two-press boss challenge (`c651c69`): the 11 regional boss suites, `qf_map_navigation`, `regional_wipe_retry`, `counter_input`, `guidance_fixes` (Golden rematch) and `full_campaign_run` pressed once. Each now presses twice and checks that the first press only arms.
- Open-world gates (`4607abd`): area-graph, route, guidance and map pins re-pinned after checking every new string against the gate table (`guard_aware_routes`, `guard_guidance_both_routes`, `r1_guidance_map`, `r1_m4_*`, `r2_active`, `r3_handoff`, `kelley_scene`, `norwich_scene`, `district_look`, `fight_end_travel`, `long_duration_soak`). The B10 two-route wording now pins the Canal-to-Kelley board. No district can claim "There is no other way in" any more, and a sweep pins that.
- Other deliberate changes: victory banner outro and 320 ticks, Susano XP lines, the Fifth Bowl epilogue holding the world, story verb agreement in the `r1_m5` oracle, the solid rail platform marker in `npc_selection`.
- `full_campaign_run`: the probe walked to the rematch spot while the late-night story modal held the world. It now walks after answering or deferring the choice; New Game to THE FIFTH BOWL runs with `issues=0`.
- Owner decisions: map caps raised (decision 3); replay golden re-recorded (see docs/agents/DECISIONS.md).

Still owed: decisions 1 and 2 below, and the device look.

## Decisions for the owner
1. **Story pacing.** Restoring the authored timing means late story quests start late (for example, beats on visits 30–33). If you want less grinding, the safe way is to shift each quest's whole timeline earlier (beats and choice together). Halving only the choice caused the bug above.
2. **Co-op tether.** With the wider radius, one player can walk to a gate alone, and travel takes the whole party. In 2-player co-op, P1 can pull P2 into the next district. Keep it, or require the party near the gate?
3. **Map length.** With all 12 areas visited the pause map reaches 63 lines and 3,204 characters (caps: 55 lines and 2,600 characters in `text_focus`, 40 lines in `fight_hud`). It scrolls, so nothing is cut off. Trim it (each cross-street is listed under both ends, about 10 duplicate lines), or raise the caps?

## Needs a device look
- The Norwich Street scene still models its west end as closed ("closing vista", threshold) although gameplay now has a gate to Elm Park there. Same question for Kelley Square's new south gate. Check both read as passable on screen.
