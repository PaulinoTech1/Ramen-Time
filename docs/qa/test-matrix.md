# Quality Fortress: Test Matrix

## Systems

Combat, boss state machines, player input, co-op multiplayer, progression,
XP, equipment, ingredients, synergies, technique mastery, quests, NPC memory,
world traversal, cinematics, weather, restaurants, Technocopia, historical
discoveries, public art, Domain Expansion, save persistence, Android
lifecycle, audio, haptics, UI.

## Priority combinations and status

| Combination | Status | Evidence |
|---|---|---|
| XP + quest completion + save | HOST_TESTED | qf_xp_integrity (two bosses, Technocopia level-up, save/reload) |
| Controller disconnect + charge + pause | HOST_TESTED | qf_input_race (cancel, disconnect, release, pause sequence) |
| Guard + charge + cancel | HOST_TESTED | qf_input_cancel (deferred release, guard cancel, revive interrupted by cancel) |
| Save corruption + restore | HOST_TESTED | qf_save_fuzz (RTLEVEL/RTBOSS/RTDOMAIN/RTARENA) |
| Save migration + restore | HOST_TESTED | qf_cross_system (v1/v5/v6 RTWORLD loads, new areas unvisited, bad versions rejected) |
| Golden Chicken Phase 2 + performance | HOST_ONLY | qf_perf_checkpoint PERF-04; device BLOCKED |
| Bowl Builder + text scale + controller nav | HOST_TESTED | qf_accessibility (content passes; P2 closed in code by D11, device verification owed) |
| Attack registry + presentation descriptions | HOST_TESTED | qf_attack_coverage (validBossRegistry, enum density 0..19, category/damage bounds); Java attacks[] pinned by the regional_presentation tripwire; C++-authoritative-descriptions refactor queued (MAKE IT WORK section 20) |
| Map navigation + tenth area | HOST_TESTED | qf_map_navigation (gate chain Market to lake, destination routing, shallows trigger, quiet shallows after victory) |
| Regional boss + HUD data | HOST_TESTED | qf_cross_system (end-to-end Rail fight: intro, live HUD fields, victory, seal) |
| Late join + XP | HOST_TESTED | qf_cross_system (presence masks decide who is paid) |
| Domain + revive | HOST_TESTED | rail_conductor_tests (one press never both revives and spends) + qf_cross_system (a fresh press after the revive spends) |
| Regional fight + recreation | HOST_TESTED | qf_cross_system (D4 ruling: the fight is not in the save, the attempt restarts, committed progression survives) |
| Victory + save, no duplicate | HOST_TESTED | qf_cross_system (restoring twice grants nothing twice; defeated bosses refuse) |
| Level-up + ingredient unlock + equip | HOST_TESTED | qf_cross_system (Ramen.exe to 10 grants Thin Alkaline Noodles; equipping raises egg speed) |
| Pig mechanics + presentation | HOST_TESTED | qf_cross_system (heat/emulsion advance through Session-driven fights; HUD fields track) + chashu_heat_tests + tonkotsu_emulsion_tests |
| NPC memory + story progression + restore | HOST_TESTED | qf_cross_system (HelpedRepair recorded by grantTechnocopiaRewards survives save/load); npc_memory_tests (651 checks: AttendedPerformance wired to the Stuggle VIBE CHECK, performance line before the repeat line) |
| Susano victory + achievement + world continuation | HOST_TESTED | qf_cross_system (THE FIFTH BOWL, crownless bowl grants all 29 ingredients, exploration continues) |
| Cooking + counter + save | HOST_TESTED | cooking_tests (first bowl, heat boundaries, RTCOOK, no double XP; Phase 2 roles, input isolation, shared heat, disconnect handoff, no duplicate XP) |
| Perfect Pressure + pressure broth | HOST_TESTED | pressure_challenge_tests (quality model, modal, Session challenge success/retry/dodge; Phase 4 broth grant, wider heat band, pressure-bowl cook, 6-bit RTCOOK mask) |
| First customer quest + RTCUST | HOST_TESTED | customer_tests (order, clarification, serve evaluation, RTCUST, Session Talk/cook/serve flow, no duplicate service XP) |
| Great Ramen Debate (Phase 5) | HOST_TESTED | debate_tests (101 checks: modal nav/position/support, correct-support bijection, collapse + deferral + retry, all three endings, Dialectic granted once, Session 7-visit flow; Phase 10 adds Not now as a fourth Position option, a clean deferral) |
| The Ramen That Saved the Restaurant (Phase 6) | HOST_TESTED | restaurant_quest_tests (102 checks: modal chain, Recovery gate, Closure, deferral, event-gating, Session cooking-records-entry flow) |
| First competition, the Last Bowl (Phase 8) | HOST_TESTED | competition_tests (162 checks: judging math, engineer bowl loses, modal chain, praise gate, re-cook, event-gating, Session cooking-judges-entry flow) |
| Super Bowl Ramen Festival (Phase 9) | HOST_TESTED | festival_tests (59 checks: hub, tasting, chicken and director, amateur competition, Session cooking-judges-entry flow) |
| The shop at 2:13 AM (Phase 9, Part XVIII) | HOST_TESTED | late_night_tests (74 checks: clock gate 133-180, modal chain, wrong-hour not-here (the not-here confirm leaves), storyStep integration, event-gating, Session clock-shop-bowl-branch flow) |
| Phase 10 validation (Polish) | HOST_TESTED | debate_tests + story_tests (debate Not now +25 checks; RTQUEST marks[13]/[15]/[23] round-trip); audit doc docs/qa/phase10-validation.md |
| Chalk Comb (Fourteen Seals M3) | HOST_TESTED | chalk_comb_tests (67 checks: registry timing/damage match, state machine, Triangle Inequality lane discharge at tick 60, Non-Euclidean Detour loop grab (0 damage, no control inversion), Proof by Contradiction false step safe + true steps discharge at tick 30, encounter HP scaling + killing egg, Worcester Common geometry-hall trigger, axiom seal + RTBOSS round-trip, cinematic registry) |
| Lattice Bantam (Fourteen Seals M4) | HOST_TESTED | lattice_bantam_tests (65 checks: registry timing/damage match, state machine, Load-Bearing Error sagging beam collapse at tick 60, Kinematic Chain sweep in x, Tolerance Stack overlap of two zones discharges at tick 45 (single zone safe), encounter HP scaling + killing egg, Norwich Street machine-shop trigger, lattice seal + RTBOSS round-trip, cinematic registry) |
| Blizzard Broody (Fourteen Seals M5) | HOST_TESTED | blizzard_broody_tests (68 checks: registry timing/damage match, state machine, Snowpack discharge at tick 60, Whiteout Pursuit chases the target + a warm zone melts it (no damage, pursuit ends), Ice Shear line discharge at tick 45, encounter HP scaling + killing egg, Worcester Common Elm Park snowfield trigger + the 1850 convention marker still reads, winter seal + RTBOSS round-trip, cinematic registry) |
| Orchard Hen (Fourteen Seals M6) | HOST_TESTED | orchard_hen_tests (64 checks: registry timing/damage match, state machine, Root Claim three zones discharge at tick 45 (no gap on the line, step off it), Harvest Cycle zone ripens 1 to 2.5 + discharges at tick 45, Seed Exchange three LCG zones discharge at tick 45, encounter HP scaling + killing egg, Quinsigamond Lake orchard trigger + the lake shallows still start the Brine Matriarch, harvest seal + RTBOSS round-trip, cinematic registry) |
| Chimney Rooster (Fourteen Seals M7) | HOST_TESTED | chimney_rooster_tests (67 checks: registry timing/damage match, state machine, Soot Curtain wall sweeps in x (10 dmg, once per sweep), Chimney Draft zone discharges at tick 45 + shoves (12 dmg), Flue Reversal discharges OUTSIDE at tick 45 (18 dmg; inside is safe), encounter HP scaling + killing egg, Southbridge Street chimneyworks trigger + Miss Ramen still works, soot seal + RTBOSS round-trip, cinematic registry) |
| Bellringer (Fourteen Seals M8) | HOST_TESTED | bellringer_tests (68 checks: registry timing/damage match, state machine, Bell Interference ring expands 0 to 6 (18 dmg, once per ring; inside and outside are safe), Tolling Silence zone discharges at tick 45 (0 dmg) + shoves, Resonant Floor large zone discharges at tick 45 (15 dmg), encounter HP scaling + killing egg, Worcester Common bell tower trigger + the geometry hall still starts the Chalk Comb, resonance seal + RTBOSS round-trip, cinematic registry) |
| Archivist Chick (Fourteen Seals M9) | HOST_TESTED | archivist_chick_tests (67 checks: registry timing/damage match, state machine, Recorded Footsteps zone fixed at the telegraph position discharges at tick 45 (18 dmg; moving away is safe), Margin Note zone discharges at tick 45 (0 dmg) + shoves, Revised Edition zone revises at tick 30 to the target's current position + discharges at tick 45 (12 dmg), encounter HP scaling + killing egg, Kelley Square library stacks trigger + the pork house still starts the Chashu Emperor, archive seal + RTBOSS round-trip, cinematic registry) |
| Broth Broker (Fourteen Seals M10) | HOST_TESTED | broth_broker_tests (66 checks: registry timing/damage match, state machine, Margin Call zone discharges at tick 45 (15 dmg; outside it is safe), Volatility Halt zone discharges at tick 45 (0 dmg) + stuns, Liquidity Crisis zone discharges at tick 45 (0 dmg) + shoves, encounter HP scaling + killing egg, Market trading floor trigger + the counter still works, broker seal + RTBOSS round-trip, cinematic registry) |
| Lantern Fowl (Fourteen Seals M11) | HOST_TESTED | lantern_fowl_tests (64 checks: registry timing/damage match, state machine, Lantern Judgment zone discharges at tick 45 (20 dmg; outside it is safe), Extinguished Path line discharges at tick 45 (10 dmg; off the line and behind the Fowl are safe), Final Illumination large zone discharges at tick 45 (25 dmg; outside it is safe), encounter HP scaling + killing egg, Portland Street lantern house trigger + the ledger office and the Salisbury Mansion marker still work, lantern seal + RTBOSS round-trip, cinematic registry) |
| Fourteen Seals M12 Integration | HOST_TESTED | fourteen_seals_integration_tests (246 checks: the registry holds fourteen regionals in sweep order, one Session defeats all fourteen through their world triggers (seal count 1 to 14, nextSealBoss advances, campaign milestones at 1/7/14, Golden rematch opens only at 14 seals, Convergence and Susano gate stay closed, beaten boss cannot be re-challenged, RTBOSS round-trips the full fourteen-seal record), the world text goes quiet everywhere when all fourteen seals are won (Market, Portland Street, Worcester Common, Kelley Square)) |
| Fourteen Seals M13 Campaign | HOST_TESTED | fourteen_seals_campaign_tests (145 checks: one Session plays the whole endgame chain through the real triggers and fights (fourteen seals, final Golden rematch first win, Ramen Convergence seven bowls, final Golden rematch again with the Domain spent, Susano choice offer then accept, Susano fight victory unlocks THE FIFTH BOWL and shows the ending line), RTBOSS + RTQUEST + RTCONVERGE + RTDOMAIN round-trip the full playthrough state) |
| Cross-system rewards (Phase 9, Part XXII) | HOST_TESTED | festival_tests (Chashu Emperor defeat grants emperor_chashu, ingredient 28, idempotent; Tonkotsu Titan does not grant it) |
| Phase-one fireballs + checkpoint save | HOST_TESTED | fireball_tests (10014 checks: weighted target choice, steering at ages 20/40, 120-tick life, swept collision, RTARENA roundtrip) |
| Counter menu input + shortcuts | HOST_TESTED | counter_input_tests (17 checks: counter panel navigation, shortcuts, Session counter flow) |
| Wide market arena geometry | HOST_TESTED | market_space_tests (38 checks: market half-widths, bounds, checkpoint roundtrip) |
| Visuals + display scaling | HOST_TESTED | visuals_tests (8841 checks: decorative geometry bounds, vertex layout, preset/aspect behavior) |
| Reward grants + autosave signal | HOST_TESTED | reward_save_tests (8 checks: grant paths signal CampaignProgress revision) |
| Boss feedback + telegraph rings | HOST_TESTED | boss_feedback_tests (204 checks: telegraph rings, ground-impact cues, combat text) |
| Resize + HUD | HOST_TESTED (host leg) | display_scaling_tests + qf_cross_system scale independence (full arena visible at every quality); the 59-float native snapshot layout is IMPLEMENTED_UNVERIFIED, Pixel only |
| Combat + multiplayer + cinematics | NOT_STARTED | needs QTE + 4-player cinematic fixtures |
| Equipment + synergy + boss damage | NOT_STARTED | covered in part by progression/combat suites |
| Weather + district transition + rendering | NOT_STARTED | indoor rule covered by environment/weather suites; transition FPS is device work |
| Historical discovery + map + save | NOT_STARTED | historical suites cover discovery; cross-system save leg owed |
| Menu input + controller reassignment + Android resume | NOT_STARTED | device work; host part is qf_input_race |
| Casting interruption + local game | BLOCKED | BLOCKED_DEVICE_UNAVAILABLE: no casting infrastructure; DM-09..DM-14 not built |
| GL context loss + asset reload + world streaming | BLOCKED | BLOCKED_DEVICE_UNAVAILABLE: surface lifecycle is Android-only |

## Invariants (nonnegotiable)

```text
1 <= player_level <= 50
0 <= attribute_value <= 20
0 <= player_health <= maximum_health
0 <= regional_seal_count <= 14
0 <= active_player_count <= 4
no negative inventory quantities
no duplicated unique rewards (one seal per boss, one first-clear XP per encounter)
no impossible equipment indices (validated by validLoadout)
no nonfinite positions or velocities
no unbounded effect pools (hazards 4 slots, rain 96 streaks, eggs bounded)
no progression bypass (gates are record-checked, not flag-checked)
```

## State-machine transitions under test

COMBAT -> VICTORY (qf_xp_integrity, qf_cross_system), COMBAT -> PARTY WIPE
(existing boss suites), EXPLORATION -> BOSS ENCOUNTER (regional world tests,
qf_map_navigation), SAVE -> RESTORE (qf_save_fuzz, qf_cross_system migration),
LEVEL UP -> REWARD GRANT (qf_xp_integrity, qf_cross_system equip leg),
BOSS DEFEATED -> SEAL AWARDED (qf_xp_integrity, qf_cross_system). PAUSED ->
BACKGROUND -> RESUME and GL CONTEXT LOSS are device work,
BLOCKED_DEVICE_UNAVAILABLE.

## Visual re-haul suites (2026-11-10, added, host-targeted only)

Base gate: 142 ctest suites (tools/build-and-test.sh, 142 add_test lines in
CMakeLists.txt). The re-haul adds 19 new suites plus 4 backfill suites; the expected gate total
after integration is 165 (base 142 + 19 original-stream suites + 4 backfill suites: b03 area_dialogue,
b02 susano_cinematics, c02 market_interior, d06 area_dialogue_more). (Corrected 2026-11-10 by d02: b11 stated 15
suites and 157 because it read the coordinator log before w03, w09, w10, and w14 were logged. Corrected again
2026-11-10 at checkpoint 3 by g05: an earlier 166 figure counted c03 street_connectivity as new, but it was
already on main 10db7c0f, test plus run-street-connectivity.cmd plus ps1 runner plus CMake block, byte-identical
to the c03 copy, so it is part of the base 142, not a new suite.) Checkpoint 1 ran 9/9 targeted ctest PASS and
checkpoint 2 ran 14/14 PASS on the integrated tree; the checkpoint 3 targeted regression was still running when
the coordinator log was last read, and no full regression has run yet. No suite below has run on a device.
Device status for every item: IMPLEMENTED_UNVERIFIED.

| Suite (ctest name) | Checks | Files | Runner |
|---|---|---|---|
| visual_test_util_tests | 51 | tests/visual_test_util.h, tests/visual_test_util_tests.cpp | visual-test-util |
| vistas | 421 | gameplay/vistas.h, tests/vistas_tests.cpp | vistas |
| polish_kit_tests | 839 | gameplay/polish_kit.h, tests/polish_kit_tests.cpp | polish-kit |
| canal_scene | 1909 | gameplay/scenes/canal_scene.h, tests/canal_scene_tests.cpp | canal-scene |
| boss_models_a | 468 | gameplay/bosses/regional_models_a.h, tests/boss_models_a_tests.cpp | boss-models-a |
| atmosphere_tests | 9339 | gameplay/atmosphere.h, tests/atmosphere_tests.cpp | atmosphere |
| portland_scene | 529 | gameplay/scenes/portland_scene.h, tests/portland_scene_tests.cpp | portland-scene |
| lake_scene_tests | 1521 | gameplay/scenes/lake_scene.h, tests/lake_scene_tests.cpp | lake-scene |
| street_kit_tests | 485 | gameplay/street_kit.h, tests/street_kit_tests.cpp | street-kit |
| southbridge_scene_tests | 677 | gameplay/scenes/southbridge_scene.h, tests/southbridge_scene_tests.cpp | southbridge-scene |
| norwich_scene_tests | 135 | gameplay/scenes/norwich_scene.h, tests/norwich_scene_tests.cpp | norwich-scene |
| boss_models_b_tests | 521 | gameplay/bosses/regional_models_b.h, tests/boss_models_b_tests.cpp | boss-models-b |
| pedestrians | 720354 | gameplay/pedestrians.h, tests/pedestrians_tests.cpp | pedestrians |
| boss_models_c | 130 | gameplay/bosses/regional_models_c.h, tests/boss_models_c_tests.cpp | boss-models-c |
| market_scene | 159 | gameplay/scenes/market_scene.h, tests/market_scene_tests.cpp | market-scene |
| player_models | 144 | gameplay/models.h (modified), tests/player_models_tests.cpp | player-models |
| kelley_scene | 932 | gameplay/scenes/kelley_scene.h, tests/kelley_scene_tests.cpp | kelley-scene |
| common_scene | 2549 | gameplay/scenes/common_scene.h, tests/common_scene_tests.cpp | common-scene |
| technocopia_scene | 429 | gameplay/scenes/technocopia_scene.h, tests/technocopia_scene_tests.cpp | technocopia-scene |
| area_dialogue | 1088 | gameplay/area_dialogue.h, tests/area_dialogue_tests.cpp | area-dialogue |
| susano_cinematics | 107 | tests/susano_cinematics_tests.cpp, gameplay/cinematic.h, tests/cinematic_tests.cpp, tests/regional_cinematic_tests.cpp (Susano additions) | susano-cinematics |
| market_interior | 2814 | gameplay/scenes/market_interior.h, tests/market_interior_tests.cpp | market-interior |
| area_dialogue_more | 2255 | gameplay/area_dialogue_more.h, tests/area_dialogue_more_tests.cpp | area-dialogue-more |

Extended, not new: render_cost, 3152 checks (was 2844, +308), tests/render_cost_tests.cpp, runner render-cost. The scene/model section was added by stream 21; the kit harness section is the in-flight renderer work. The three-way merge (renderer kit harness, w21 scene section, w03 maxPlayer update) landed at checkpoint 2 via d03; the w03 snippet updates were applied at checkpoint 1.

New checks total: 748,163 (corrected 2026-11-10 at checkpoint 3 by g05; the earlier 748,225 counted c03
street_connectivity, 62 checks already in the base 142). Components: 741,592 from the 19 new suites; 308 from
the render-cost extension (2844 to 3152 after the d03 3-way merge); 6,263 from the 4 backfill suites
(area_dialogue 1088, susano_cinematics 106 net, market_interior 2814, area_dialogue_more 2255). The components sum
to 748,163, which is the gate figure. Coordinator correction (2026-11-10): g05's draft summed the backfills as
6,264 using susano_cinematics gross 107; the correct net is 106, because b02 also moved cinematic_tests from 38
to 37 checks (net minus 1). The one-check gap in the draft is thereby resolved; it was g05's gross-vs-net slip,
not an error in the coordinator log. Note also that 748,163 sums worker-reported counts including vistas at 421
(pre-dedupe); the integrated tree's vistas suite is 346 after the e01 dedupe, so the expected total at the final
regression is 748,088. The pedestrians suite dominates (720354 checks, including a 2000-tick clearance sweep
in all 8 outdoor areas).

Notes and open items, per the coordinator log:

- Vistas: 6 distant markers (Bancroft Tower, Mechanics Hall, Union Station, Elm Park, Green Hill Park, AAS), 1008 tris total, 421 checks in the worker copy. Checkpoint 2 e01 dedupe removed Union Station from the integrated tree (w11 keeps it): 5 markers, 864 tris, 346 checks. The table above keeps the pre-dedupe worker-copy count. vistas.h includes procedural_textures.h from the in-flight renderer work; confirm that header lands in the integrated tree or the compile fails.
- Atmosphere: the binary is named atmosphere, not atmosphere_tests. Checkpoint 3 decision: the shader patch (docs/atmosphere-shader-unlanded.patch) is UNLANDED, pending stream 1 review; the patch header says DO NOT APPLY WITHOUT STREAM 1 (SHADERS) REVIEW. Atmosphere lands as header plus tests plus registration only. No gfx.h, game.vert, or native.cpp atmosphere wiring was applied, because without the patch there is no API to pass per-frame values through, and the patch shader-body hunks use atmosphereTint, atmosphereBrightness, and fogColour identifiers whose uniform declarations are not in the patch text, so landing it blind risks a device-only shader compile failure. The computation runs in host tests (9339 checks) but has no visual effect until stream 1 reviews and lands the shader hunk plus Vulkan plumbing. Telegraph rings stay untinted while ground is tinted, which keeps shipped-path night red contrast above 3.5.
- Pedestrians: the binary is pedestrians_tests, the ctest name is pedestrians. Cap 4 per outdoor area, 0 in Technocopia interiors, deterministic from (area, day), transient, never saved. The crowd does NOT call AmbientPedestrian::step(); stepPedestrian reimplements the same pause/speed behaviour with clearance checks. Checkpoint 3 landed the wiring and registration: session.h includes pedestrians.h with PedestrianCrowd pedestrians and int pedestrianDay fields plus a step call after npcs.step (rebuild on area or day change, then stepPedestrianCrowd), and native.cpp draws the crowd model before the player-walker loop. No save-format change and no new RT record.
- Polish kit: 2088/2200 tris. Checkpoint 3 decision D4: ALL polish merged, overrun accepted. Market hall plus polish is 4068 tris in w07 accounting vs the 2500 planning target (5040 dry static with dress). No selective merge of the full polish fits: the drop tile-seams-plus-shadow-discs option reaches only 3600, still over by 1100. Merged into drawCachedWetHall, the drawMarketHall dry static, and the graphicsMode<2 else branch via a mergedMarketStatic() helper. The w21 harness guards buildMarketHallModel directly (684, untouched), so no harness change was needed.
- Market scene: shell 1296 + props 480 = 1776 tris. Combined with polish it exceeds the 2500 hall target; the overrun is accepted per D4 at checkpoint 3. Ctest market_scene, runner market-scene, confirmed from the integrated tree at checkpoint 1.
- Player models (w03, added by d02 correction): buildPlayerModel rewritten with articulated walk/idle/dodge/charge poses, per-player secondary apron colours, facing rotation, dodge crouch, and charge lean; 144 checks. No native.cpp wiring is needed (buildPlayerModel is already called). The new code uses the 7-arg ModelPart form and actor_pose.h tags from the in-flight renderer work, so it requires the upgraded ModelPart at integration. Ctest player_models, runner player-models, confirmed at checkpoint 1; all 5 w03 snippets (actor_pose.h, gfx.h shader, actor_pose_tests.cpp, models_tests.cpp, render_cost maxPlayer) were applied at checkpoint 1.
- Kelley Square scene (w09, added by d02 correction): 2576 tris / 208 parts total, three-decker 216 tris / 18 parts; 932 checks. Ctest kelley_scene_tests, runner kelley-scene, confirmed at checkpoint 2.
- Common scene (w10, added by d02 correction): fountain + City Hall 1068 tris (budget 1200), paths + monuments + trees 2004 (budget 2500), Convergence disc 264 (budget 400), combined 3072; 2549 checks. Ctest common_scene, runner common-scene, confirmed at checkpoint 2. Coordinator decision: prefer the one-slot alternative (buildCommonSceneModel into slot 0) to match the material_kit.h scheme.
- Technocopia scene (w14, added by d02 correction): 429 checks. No Technocopia floor 6 interior photo existed; the interior is authored. Ctest technocopia_scene_tests, runner technocopia-scene, confirmed at checkpoint 2.
- Canal scene: 3368/3500 tris (132 spare, TIGHT); micro-props 356/400. No lock count anywhere in the scene or tests, so the 48 vs 49 canal locks fact conflict is still open. The new blue stone inlay crosses the old blue paving strip at (2.4,-2); review the overlap before landing.
- Lake scene: 1120/2300 tris. Checkpoint 2 decision C8: lake-first ordering landed as the empty branch in the merged drawDistrict dispatch, so generic dressing does not run on the lake. Red execute ring is weak on luminance alone (1.32 clear, 1.67 rain), distinguished by RGB distance (0.72) and the preceding amber telegraph; asserted as measured values, not a 3:1 claim.
- Southbridge scene: 1108/3000 tris. Checkpoint 2 decision C5 added the uniform graphicsMode>=2 fallback, matching Canal, Portland, and Lake.
- Norwich scene: 1800 tris with film stand / 1764 without, under 2000. Checkpoint 2 decision C6: the coordinator wrote the cached variant (NorwichStreet case in buildAreaSceneModel, keyed like every other area). The south wall facade-boundary exemption is CONFIRMED (south wall z~4.8 outside walk bounds, no interact, cannot swallow the machine-shop trigger).
- Street kit: 15 builders, demo 956/1100 tris. buildBladeSign already exists in material_kit.h, so the kit uses buildStreetBladeSign / buildStreetBladeSignTall. No integration action needed. Registration landed at checkpoint 3 (CMake, ps1 runner street-kit, run-street-kit.cmd).
- Backfill suites (checkpoints 2 and 3): area_dialogue (b03, 1088 checks, 21 speakers, 63 lines, walk-up only, no persistence); susano_cinematics (b02, 107 checks; M18 unblocked now that the Susano stages exist; checkpoint 2 also verified cinematic 37 and regional_cinematic 62); market_interior (c02, 2814 checks; counter triple merge with the w07 props in both branches); area_dialogue_more (d06, 2255 checks, 10 areas, 17 speakers, 51 lines, walk-up only, no persistence; checkpoint 3 fix-up derives kB03SpeakerNames from ramen::kAreaSpeakers, and the re-run of both dialogue suites was still pending when the coordinator log was last read).
- Street-connectivity correction (checkpoint 3): c03 street_connectivity is not a new suite. It was already on main 10db7c0f (test plus .cmd plus ps1 runner plus CMake block), byte-identical to the c03 copy, and part of the base 142. The earlier 166 gate figure and 748,225 check total both counted it as new; the corrected figures are 165 suites and 748,163 checks.
- Visual test utils: header-only helpers (modelTriangles, sameModel, assertModelWithinBudget, assertNoPropInTrigger, assertClearOfGates, assertDistinctPalettes, assertDeterministic). Other suites named in docs/visual-test-matrix.md (18 visual suites) are naming proposals, not established facts; the boss A/B/C split is not assigned in that matrix.

Reference docs landing at integration (not in this copy yet): docs/visual-test-matrix.md (w22) and docs/qa/visual-rehaul-qa.md (w23, per-area QA notes, PERF checklist all IMPLEMENTED_UNVERIFIED), docs/visual/render-budgets.md (w21, all budgets, PERF-01..20).
