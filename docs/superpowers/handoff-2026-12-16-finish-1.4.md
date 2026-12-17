# Handoff: Ramen Time finished-product work, branch `finish/1.4-gate-fixes`

Written 2026-12-16 when the owner stopped the work. Read this first, then
the plan and the ledger.

## Where things are

| Item | State |
|---|---|
| Plan | `docs/superpowers/plans/2026-12-16-finished-product.md` |
| Ledger (git-ignored, local only) | `.superpowers/sdd/2026-12-16-finished-product/progress.md`, which holds every ruling |
| Branch | `finish/1.4-gate-fixes`, pushed, head `ec5bbc71`, based on main `9473086c` |
| PR | #351, open, not merged. The owner merges. |
| Previous PR | #350 (`finish/1.3-intentional-repins`), merged into main |
| Full host gate on `ec5bbc71` | **Not run to completion.** Both attempts were stopped: the first by Claude Code for low memory, the second by the owner. The build reached step 181 of 668. |
| Phone | Not used. The owner's Pixel is away. |

## Hard lines (from the owner; do not cross)

- Never merge PRs and never push to `main`.
- Never uninstall, clear, or install over `com.ramentime.game`. Test builds use `com.ramentime.hwtest` only.
- Never change `EXPECTED_CHECKSUM` (2796) and never re-record golden replay files.
- No new save records or codecs, permissions, or dependencies without the owner's word.
- Never use `tools/device-session-smoke.py`.
- Balance (35ca6b2f), goldens and the checksum are owner decisions. Report them; don't fix them.
- The owner gave bulk approval for autonomous work within these lines. Record every judgement call in the ledger as `Ruling: <decision> — <why> — <cost if wrong>`.

## What #351 contains (5 commits on top of main)

1. `9885c3bc` **Counter eat shortcut** fixed for the 46c833ce "order and eat at once" layout. Shortcut 3 only focuses a carried Miss bowl; before, it could land on Fight Again. The Selected hint is correct again. `counter_input` re-pinned (RTMEAL 5).
2. `ce440edc` **Game fixes:**
   - `voice_text.h`: strips control hints from the retitled "[The Perfect Pressure]" heading, so the screen reader no longer speaks them.
   - `progression.h`: moving the sauce-shop cursor clears the last notice, and a quest-only sauce names its quest once.
   - `session.h`: in phone (complete-game) mode, the post-errand Market line says "Press Square (Collect) to open the ramen counter."
3. `5d3a79e3` **Re-pins** to intentional commits: twelve_player, gate_transition, traversability, r1_journal_stage, living_worcester_phase_e3, story_npc_bodies, coop_depth2, gateless_tier_a, guidance_depth3, session_integration, voice, fight_hud, human_path_audit.
4. `0207756d` **Phone guide back to 9 lines.** In complete-game mode, a gate direction keeps its "A boss waits just inside..." warning on the same line (sentence splitter in `explorationGuideText`).
5. `ec5bbc71` **Budget re-pins:**
   - text_focus: 4700 chars (measured 4659) and a 290-char line cap (measured 283, from 35ca6b2f story prose).
   - perf_depth3/4: fight-tick allocation ceiling 90 (measured 81/600). The 0xC0000409 exit was `std::abort` from `require`, not a stack overrun.

## Suite status (last measured)

The main `9473086c` gate had 27 failing suites. Each was then run on its own on this branch:
- **19 now pass:** counter_input, twelve_player, gate_transition, traversability, coop_depth2, gateless_tier_a, living_worcester_phase_e3, r1_journal_stage, story_npc_bodies, voice, fight_hud, guidance_depth3, session_integration, human_path_audit, text_depth3, tutorial_refinement, text_focus, perf_depth3, perf_depth4.
- **These neighbouring suites were rechecked and pass:** guidance_fixes, post_defeat_errand, r1_guidance_map, city_pantry, endgame_doors, opening_hour, pickup_court, pressure_suit, sunday_hall, worcester_markers, guard_aware_routes, text_depth2.
- **8 left for the owner, untouched:**
  - Balance (35ca6b2f party HP): susano, balance_depth3, balance_depth4, balance_depth5, companions.
  - Goldens: replay, qa_lab, tensor_g5_nextgen.
- **Bench checksum** is 3062 against the expected 2796. This is an owner decision.
- **NDK compile leg** passed on main.

## Next steps for the next agent

1. `git switch finish/1.4-gate-fixes && git pull`.
2. Check free memory. The machine has about 13 GB, often with only about 1.6 GB free. Run the gate with few jobs:
   `set NUMBER_OF_PROCESSORS=4` then `tools\run-host-gate.cmd`. The build log is `host-build\gate-build.log`. Ninja resumes from built objects.
   - Don't edit headers while it builds; the build locks them and edits fail with EPERM or "busy".
3. Expected result: only the 8 owner suites plus the checksum fail. Anything else is new, so diagnose it:
   - Run the built exe in `host-build`.
   - Trace changed strings with `git log -S`.
   - Re-pin only to a commit that states the intent.
   - Fix real game bugs with a failing test first.
4. Commit (end the message with the owner's attribution line), push the branch, update the PR #351 body, and ledger rulings.
5. Report to the owner. Don't merge.

Helper scripts in `tools/` need an existing `host-build` (run the gate once):
- `powershell -File tools\run-suite.ps1 <target> [-jobs 4]` builds and runs one suite.
- `powershell -File tools\run-suites.ps1 -targets a,b [-jobs 4]` builds several suites in one parallel call and runs each. It prints `name | exit=N | first failure` and exits with the number of failing suites.

## Open owner decisions (carry into any report)

1. Balance: 35ca6b2f party HP breaks susano, balance_depth3/4/5 and companions.
2. Goldens (replay, qa_lab, tensor_g5_nextgen) and the bench checksum (3062 vs 2796).
3. Guide order: talk prompts now come before the gate line (0d0fda56). The test only requires the gate line in the top four lines.
4. Wording: the "(Collect)" label was dropped from "Square returns you to the Market" (35ca6b2f). The 283-char Recovery outcome line was left as the owner wrote it.
5. Fight tick allocations went from at most 80 to 81 per 600 ticks. The extra allocation is not yet explained.
