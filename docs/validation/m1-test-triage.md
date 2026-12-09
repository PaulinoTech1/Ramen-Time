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
- `tether`, `traversability`: they encode "a lone player can't reach a gate while the party stays behind". The radius went from 6 to 8 in `4607abd`, so one player can now pull the party through a gate, and `gameplay/tether.h`'s comment still describes the old rule. Waiting on decision 2. Superseded on that last clause, 2026-12-09, `game/main` `9db8128`: the comment and `tests/tether_tests.cpp` already describe radius 8.0 and the `travel()` refusal. The suite was not re-run for this note. A two-player party can still be pulled through. See the section at the bottom.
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

Checked again 2026-12-09 on `game/main` `9db8128`. The section below is the list to use. It corrects two facts in the list above: the tether comment already describes radius 8.0, and printing each cross-street once saves 6 lines, not about 10. That section records no suite pass/fail.

## Needs a device look
- The Norwich Street scene still models its west end as closed ("closing vista", threshold) although gameplay now has a gate to Elm Park there. Same question for Kelley Square's new south gate. Check both read as passable on screen. The 2026-12-09 section has the stand-here checklist for these two, plus the Canal curb, the Fifth Bowl cards, and the prop-slide feel.

## Owner decisions checked 2026-12-09

Checked on `game/main` `9db8128`, in a separate worktree. Options only. Nothing here chooses for the owner, and nothing here is a ctest result. The map figures are from a one-file host probe that includes `gameplay/world_map.h` and calls `mapText`. Another agent owns `gameplay/world.h`, `gameplay/scenes/kelley_scene.h`, and the named guidance, map, boss, and campaign suites. Those files were not edited.

Branches from this pass, unmerged:

- `agent2/map-trim-compare` prints each cross-street once. Comparison only. https://github.com/PaulinoTech1/Ramen-Time/pull/35
- `agent2/drop-stale-kelley-header` deletes `tests/kelley_scene.h`. https://github.com/PaulinoTech1/Ramen-Time/pull/34
- `agent2/owner-decisions-2026-12-09` is this note. https://github.com/PaulinoTech1/Ramen-Time/pull/36

### 1. Map length

On `9db8128`, before the trim:

| Fixture | Lines | Characters |
|---|---:|---:|
| Long sweep (the `text_focus` shape: every area, one area visited or all of them, every destination, bosses discovered and not defeated, empty historical map) | 63 | 3,204 (a sibling case is 63 / 3,191) |
| Full map (the `fight_hud` shape: all 12 areas visited, every boss discovered and defeated, Susano discovered, destination Norwich, no historical map) | 47 | 2,556 |

The caps in the tests are still 55 lines and 2,600 characters (`text_focus`) and 40 lines (`fight_hud`). The comments beside those checks still say "measured 50" and "measured 2346", which are the 10-area figures. Those test files were not changed.

Six roads are printed under both ends when both districts have been visited: Highland (Elm south, Common north), Main (Common south, Kelley north), Green Street and Franklin Street (Portland south, Southbridge north), Shrewsbury Street the road (Market south, Lake north), Foster (Canal south, Norwich north), Grafton (Kelley south, Shrewsbury north). Dropping the second copy saves 6 lines and 531 characters. It does not save about 10.

`agent2/map-trim-compare` prints the line only under the south owner. Each of those links has exactly one south owner, so the north copy is the same road. Remeasured on that branch, same probe: the long sweep is 57 lines and 2,673 characters, and the full map is 41 lines and 2,025 characters. Each street name appears once (`saved_lines=0` on a second pass that drops a repeated street). Norwich is listed before Canal on the map, so "drop whichever line comes second" would have kept Norwich's Foster sentence and this branch keeps Canal's. Those two sentences are the same length, and the measured totals match.

Still over both caps: 57 is 2 over 55, 2,673 is 73 over 2,600, and 41 is 1 over 40.

Options:

1. Leave both copies. Raise the caps to at least 63 lines / 3,204 characters and 47 lines.
2. Take the comparison branch, and still raise the caps, to at least 57 lines / 2,673 characters and 41 lines.
3. Cut something else (the historical "undiscovered sites" lines, the Norwich filming line, or the beaten-boss lines). Not designed here.

The comparison branch does not edit `text_focus_tests.cpp`, `fight_hud_tests.cpp`, or `r1_guidance_map_tests.cpp`. Those checks pin the old text and the old caps, so they disagree with the branch. Merging the branch alone does not make the map fit.

### 2. Replay golden hashes

Two different pins. Do not move them together.

- `replay` and `qa_lab` compare `tests/replays/opening_fight_600.replay`. Last touch is `1d6cdf7` (2026-11-20), message "replay identical", after the Scorched Earth retune. `qa_lab` pins the size at 210,436 bytes. Regenerate only after a Boss-approved behavior change, with `replay_tests --capture tests/replays/opening_fight_600.replay`, then copy that file to `app/src/main/assets/replays/opening_fight_600.replay` (that is how the 2026-11-19 retune was recorded). Rule: `docs/validation/replay-format.md`.
- `HOST_BENCH_CHECKSUM` in `tools/gate-report.py` is already 3521, moved from 3329 with a Boss ack on 2026-12-09 for the gate-transition batch. A moved checksum fails the report until the Boss accepts it, with a bisect. That pin is not the replay file.

No re-baseline commit was prepared. The capture was not run. The play-solo worktree is mid-edit, a capture build would share the CPU with that work, and a golden taken before those edits land would have to be thrown out. Hashes were not invented.

Commits after `1d6cdf7` that touch the fight or the session. None of these is shown to have moved the opening-fight hash. Map-only commits are left off the list. The strongest candidate is the one that changes the opening fight itself.

- `8cdec95` (2026-12-08) hardens the opening Golden Chicken: Wing Sweep, hard Black Hole pull, Arena Cluck.
- `4e88574` arena mechanics, `f50d5b9` co-op combat math, `8e9d8b8` boss stagger, `eb4fe25` shop-fight arena differentials, `d564ca8` two-press challenge start, `e256d95` gate-fight HUD, `7176506` cohesion and the Practice Rooster.
- `4607abd` (gate encounters) and `7f5832b` (tether stall) change exploration. They move the opening-fight hash only if that 600-tick fresh fight reads them.

The owner approves a capture on a tree that already contains the landed simulation. Then the re-baseline is a separate commit, still unmerged until that approval.

### 3. Co-op tether

On `9db8128` the premise in the task list is already done in source. `gameplay/tether.h` documents radius 8.0, the `travel()` refusal while `tetherHeld`, and the 2026-12-07 decision to keep 8.0 and fix the guard. `tests/tether_tests.cpp` expects 8.0. That suite was not run for this note.

What is still open: a pair is not clamped out of a gate. The widest two-player spread reaches 7.0, inside the 8.0 radius, so the mover is not tether-held and `travel()` takes the whole party. A party of about four, with the others at (-5, 0), stalls a lone runner at x = 5.67. That point is inside the east gate disc, and `tetherHeld` makes Confirm refuse the crossing.

Options:

1. Keep 8.0 and the current guard. Pairs can pull. A clamped larger party cannot cross on Confirm.
2. Require every present player near the gate before `travel()` (or shrink the radius, or refuse travel unless every participant is in the gate disc). That stops the pull-through. It can bring back the stall that made the first quest unreachable when idle slots anchored the centroid. The 2026-12-05 fix was that idle slots must not anchor.

### 4. Story pacing

Leave `quest_records.h` alone until a delta is chosen. `storyBranchClock` is the visit after the last beat. Quest 23, The Last Bowl of Worcester, has Visit beats at 30, 31, 32, and 33, so the choice falls on the next visit. `32890c9` halved only the choice, and the choice showed up before the beats. That was reverted. Halving choices again repeats the bug.

Shifting the whole timeline earlier means one delta, subtracted from every Visit threshold of a quest, with the choice left at last-beat-plus-one. Inside one quest the Visit thresholds have to stay strictly increasing. The story shows one pending quest at a time. Several quests already share visit numbers: 1-3, 4-6, 10-12, 13-14, 16-18, 20-21, 23-25, 27-28.

Worked examples, not a recommended number:

- Subtract 10 from every story quest. The gaps between quests stay as they are, and more beats land on the early visits that already have quests.
- Subtract 10 only from quests whose first beat is 20 or later. Last Bowl moves to 20-23. The quests that start at 20-21 move to 10-11, on top of The Stolen Broth and The Medicinal Bowl.
- Subtract 16 from Last Bowl alone. Its first beat lands on visit 14, which already has The Listening Bowl and Fourth Egg Syndrome.

## Playability proposals, 2026-12-09

Investigated in source. Not landed. The sentences below are pinned by suites the other agent is editing, so a fix belongs on its own branch after those suites settle. `gameplay/world.h` was not edited.

### 5. The unvisited-destination hint ignores guards

`firstHopGateText` calls `mapRoute`, which is a guard-blind breadth-first search. Neighbors enqueue in `AreaId` order, and the first discovery wins. From Portland Street to the unvisited lake, both walks are two outdoor edges (26 units). The search tries Market (index 0, east, the Rail Conductor) before Southbridge (index 7, south, no guard). The F8 line in `mapText` therefore says to take the east gate, and it does not mention the guard. The south hop would read "Take the south gate via Green Street and Franklin Street", and it would not name the lake. `objectiveRoute` is guard-aware, and for the map it only searches `world.visited`, so an unvisited destination falls through to this hint.

Proposed rule: for that hint, if any route whose length is at most the guard-blind shortest starts with an unguarded hop (`hopOriginGuard` is `Count`), use that hop. Equal length counts. If every equal-length first hop is guarded, keep the hop and add the same discovered-or-generic guard sentence the visited route already uses. Do not name an unvisited area.

Tests for a new file, not for the suites that pin today's sentence:

- Portland, lake unvisited, Rail Conductor alive: the hint names the south gate.
- Rail Conductor defeated: either first hop is acceptable.
- A destination whose only equal-length route is guarded still names that guard.

### 6. Broth Walker anchor on Portland Street

`spawnAnchor` for Portland is (5, 2). That point is the rail-platform boss trigger and the solid prop "rail platform marker" (radius 0.45). `resolvePropCollision` adds the player radius 0.32. An exact center is pushed south, to (5, 2.77). Walt stands at (6.5, 3.5) with talk radius 2. The distance from (5, 2.77) to Walt is about 1.67, so the pushed point is inside his disc. It is also 0.77 from the Rail Conductor trigger center, inside that radius-2 disc.

Recommendation: move the anchor, leave the prop. The prop is the stand-in on the boss trigger, from the 2026-12-08 playtest that objects should not be walk-through. The visual metal strip in `portland_scene.h` is already up near z = 9.98, not at (5, 2). Moving the collider off (5, 2) would edit `world.h`, and a walker spawned on (5, 2) would still be standing on the boss disc.

A candidate that clears the radius-2 discs checked by hand, not on a device: (1.5, 4.0). About 4.0 from the rail trigger, about 5.0 from Walt, about 3.0 from the WooBox at (4.2, 5.2). The WooBox radius was not confirmed. This is one spot that clears those discs, not a surveyed spawn.

### 7. "Take the south gate via Shrewsbury Street"

Market's south neighbor is the lake, and `southStreet` is "Shrewsbury Street". The shortest walk from the Market to the Shrewsbury Street district is Market, lake, Shrewsbury. `firstHopGateText` returns "Take the south gate via Shrewsbury Street". East and west hops do not append a street name. North and south do. A player can read that as the south gate entering the Shrewsbury Street district. The south gate enters the lake. The district is one hop further east, or north from Kelley via Grafton Street.

Proposed wording, only when the via-street equals the destination's short name: drop the via clause, or say the road is not the district. One shape: "Take the south gate along Shrewsbury Street. The Shrewsbury Street district is past the next area." Do not rename `kAreas.southStreet`. That string is also the map's cross-street line, and it has to stay the real road name. Own branch. Different topic from the trim.

### 8. Recovery errand from Norwich Street

From Norwich Street to Southbridge Street (Miss Ramen), no fully unguarded walk exists while those bosses are alive. The guard-blind first hop is north via Foster: Norwich, Canal, Kelley, Southbridge. Canal's index is tried before the Common. With guarded hops forbidden, `objectiveRoute` cannot reach Southbridge. Canal's exits are the Tonkotsu Titan (west) and the Kettle Warden (east). The Common's exits toward Southbridge are Glassbeak (east) and Chalk Comb (south). Elm Park does not lead there. With guarded hops allowed, the first hop is still Norwich to Canal, and that hop's origin guard is `Count`. The recovery text therefore says to take the north gate via Foster Street, and it does not say Collect. The next hop is the Warden.

The walk that stays unguarded at every hop is Collect back to the Market, west to Portland (the Market's west gate is not a gate guard; the Golden Rematch does not guard it), then south to Southbridge. The recovery comment says the west route is unguarded at every hop so the errand never funnels the party into a boss. From Norwich that is not what the text does. A later comment records the first-hop-only choice on purpose, with later guards named on arrival.

Option: when the chosen route uses a guarded hop and no fully unguarded route exists, use the Collect sentence already written for the Canal case ("Press Square (Collect) to return to the Market, then take the west gate to Portland Street and the south gate."). `session.h` and the post-defeat and guidance tests were not edited.

### 9. Late-night story modal (quest 13)

The modal opens at the Market whenever quest 13 is pending, at any hour. The 2:13 AM check is inside the modal. `storyStep` returns before the world steps, so the Golden Rematch disc at (-5, -2) cannot start while the modal is up. The Market story text is what gets drawn, so the player should see the shop, the hour, and the Confirm footer ("Left stick up/down: choose | Cross/R1: decide.").

Dodge does not dismiss quest 13. That function returns before the generic dodge handler, and the footer does not mention Dodge. "Go at 2:13 AM" while the shop is closed takes two Confirms. "Not now" takes one. An idle of 1,200 ticks (20 seconds) with no progress, and a hard cap of 3,600 ticks (60 seconds), also close it and defer it to the next Market visit. The world is not held until the player acts.

While the modal is up, the rematch prompt is not on screen. After it closes, the same Market visit does not reopen it, so the rematch can be used. The confusing moment is standing on the rematch spot while a 2:13 AM menu is consuming Confirm.

Optional, not landed: let Dodge dismiss quest 13 the way later story steps do, and say so in the footer. Or default the closed-shop row to "Not now", or add "Confirm again to leave" on the empty-street line. `docs/validation/solo-baseline-2026-12-06.md` (H-2) notes that entering the Market can stack Fortune Encounter, quest 12, then quest 13. That stack was not re-checked on this pass.

## Cleanup, 2026-12-09

### 10. `tests/kelley_scene.h`

Deleted on `agent2/drop-stale-kelley-header`. No translation unit includes it. `tests/kelley_scene_tests.cpp` includes `gameplay/scenes/kelley_scene.h`, and that is what the app builds. The deleted copy still had gates at x = +/-6.5 and a north gate at z = -9.28. The live constants are x = +/-6 and north z = -8.78.

The live header's opening comment still cites the old +/-6.5 and -9.28, and that file has no south-gate constant. Left untouched. The other agent has the scene file.

### 11. MSVC C4566 in `gameplay/boss_shops.h`

Closed with no edit. The file is pure ASCII, 17,313 bytes, 0 bytes outside ASCII. The Geno shop lines (the Golden Chicken line and the Susano Chicken line) contain the source escapes `\u00b7` and `\u014d`, which is the character the warning names. A project build was not run, so this does not say the MSVC build is warning-free. It says the source no longer contains a raw o-macron.

### 12. GCC-only built-ins

Closed with no edit. `tests/` has no `__builtin_`. `gameplay/` has two `__builtin_prefetch` calls, both inside `#if RAMEN_HAS_NEON`, in `gameplay/tensor_g5_engine.h`. `RAMEN_HAS_NEON` is 1 only for ARM NEON or aarch64, so an MSVC x64 compile does not see those lines. `<bit>` has no prefetch. Nothing else under `tests/` or `gameplay/` calls a GCC built-in.

### 13. Line endings

`core.autocrlf` is `true`. `.gitattributes` has no global text rule. It marks `*.replay` as `-text`, and it forces LF on the controller-studio presets and the Java fixtures. `git ls-files --eol` on the files checked (`.gitattributes`, this note, `boss_shops.h`, `tether.h`, `world.h`, `tests/kelley_scene.h`) is index LF, worktree CRLF, attribute empty. That is the "LF will be replaced by CRLF" warning: the index stores LF, and checkout converts to CRLF.

Do not add `* text=auto eol=lf`, and do not `git add --renormalize`, while the other worktree is dirty. A checkout change would rewrite `world.h`, the Kelley scene, and the suites that agent is editing, and the next commit of those files would be a line-ending diff.

Policy: on Windows, set `core.autocrlf` to `input` (or `false`) so the worktree stays LF, matching the index, and leave `.gitattributes` as it is until that other work has merged. A later attributes commit, if one is wanted, should be that file alone and should not renormalize the files the other agent owns. Until then, the warning on the next commit of those files is expected.

## Pixel checklists, 2026-12-09

No Pixel on this pass. Look only. A look here is not a pass.

### 15. Norwich west end, Kelley south gate

Norwich. Gameplay's west gate to Elm Park is at x = -6. The scene comments still call the west end a closed threshold ("A threshold, not a gate: the west endpoint stays closed"). The alley box sits around (-6, 0.03, -9.83), with a recessed opening and a stone jamb. Stand at the west end. It should read as a gate toward Elm Park, not as a closed alley.

Kelley. Gameplay's south gate to Shrewsbury Street is at z = +8.78, via Grafton Street. The live scene has no south-gate constant. South crates and signs sit near z 9.68 to 10.28, outside the walk bound (z max 9.28). Stand at the south end. It should read as an opening, not as a wall. The header comment in the live scene still cites gates at +/-6.5 and north z = -9.28. The constants in that same file are +/-6 and north z = -8.78. Do not edit that file from this pass.

### 16. Canal south granite curb

The Foster Street gate is at (0, 8.78), radius 1.45, into Norwich. The south curbs are two boxes centered at x = +/-3.75, z = 10.03, half-extents 3.25 by 0.06 by 0.06. The visual gap on x = 0 is 1.0 wide (inner edges at +/-0.5). The curb is outside the walk bound, and the gate disc reaches about z = 10.23, so the disc overlaps the curb in z. These curbs are not gameplay colliders. From the Canal's south gate, see whether the curb reads as blocking the gate plate or leaves a clear gap. The Portland pattern was a sidewalk split around the gate plate.

### 17. Fifth Bowl epilogue

Four cards. Confirm advances. Dodge on cards 1 to 3 returns to Worcester immediately. Card 4 says Confirm or Dodge steps back into Worcester.

1. "THE FIFTH BOWL — EPILOGUE (1/4)". Footer: "Press Confirm: next | Dodge: return to Worcester".
2. "WOOSTAH ROLL CALL (2/4)". Same footer. Seals, pigs, districts, ledger, WooBoxes, regulars, cycle.
3. "FOR KURU KURU RAMEN & THE 508 (3/4)".
4. "POST-GAME UNLOCKED (4/4)". Crownless Bowl, open-world sparring (Guard L1 + Confirm), Daily 508 specials, Kaedama NG+. Footer: "Press Confirm or Dodge to step back into Worcester."

Check that each card fits, and that Dodge does not stick on a card or on the ending.

### 18. Prop-collision slide (PR #32)

Burnside Fountain is a radius-1.25 collider at Worcester Common (0, 0), on the east-west path. The Kelley library stacks are a radius-0.45 collider at (3, -3). On a controller, walk straight into the fountain and into the stacks, and walk diagonally into the stacks. That diagonal is the case that pinned walkers. Expect to slide around. Do not edit `world.h` to retest this.

