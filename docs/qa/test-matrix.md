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
