# Merge order for PRs #56-#86 (autonomous run, 2026-12-09)

Prepared 2026-12-09 ~13:08 EST for Boss's return; refreshed ~14:35 EST to
cover PRs #77-#86. This refresh supersedes PR #76, which documented
#55-#75 only; close #76 unmerged in favor of this document. Source:
GitHub API read of every open PR (files, patches, bodies) plus the run log
at `~/workspace/goals/ramen-time-complete-game/files/autonomous-run-2026-12-09.md`.
Live main verified at refresh time: `5fc7522d`. All 30 PRs (#56-#86,
excluding doc-only #76) base on `5fc7522d`, each is a single commit except
#60 (13 commits), and GitHub reports every one mergeable/clean against
main individually. That clean status says nothing about merging them
against each other; this document is about that second problem.

The map/pointer legibility train had not landed as of the refresh (no PR
past #86). When it lands it will base on `5fc7522d` like the rest; slot it
in Phase C near #63/#80 (guidance/traversal) and re-check `session.h`,
`world.h`, and CMakeLists overlaps before merging. Any PR landing after
#86 needs the same treatment: slot by phase, re-check overlaps, update the
suite arithmetic.

## The hazards that are not mechanical

1. **GameActivity.java line endings (#58, #67, #74; #84 and #55 are
   CRLF-clean).** Main's file is CRLF (2,824 CRLF lines, verified by blob
   read). Each of #58, #67, and #74 rewrote the whole file to LF, so each
   diff reads +2,8xx/-2,824 while the semantic change is small (#58 net
   +42 lines, #67 net +13, #74 net +1). Whichever merges first flips the
   file to LF; the other two will then conflict on effectively every line
   if merged as branches. Do not merge the second and third as branches.
   Instead re-apply their semantic hunks onto the LF file: extract with a
   whitespace-insensitive diff of branch versus `5fc7522d`, apply, and
   verify the result compiles and the Java checks pass. Recommendation:
   accept the one-time LF flip (merge #58 first of the three, largest
   semantic change and the save-format foundation), re-apply #67 then
   #74. Restoring CRLF afterward is possible but buys nothing and
   re-churns 2,824 lines. This is a Boss decision only in the sense that
   the file's endings change permanently; no behavior rides on it. Two
   CRLF-clean PRs touch the same file and must merge **before** the flip
   or they become re-apply work too: #55 (small CRLF hunk, merge first
   overall) and #84 audio cues (+15/-4, CRLF preserved byte-exact; its
   own body suggests Phase C with re-apply, but slotting it in Phase A
   before #58 makes it a plain mechanical merge and the flip then carries
   it). #81's Java string edits are in ControllerActivity/Controllers/
   HudText, not GameActivity, and are small diffs; no ending hazard.
2. **Duplicate `TruffleTyrant::visibleZones()` (#59 x #64).** Both PRs add
   a member function with the same name and signature to
   `gameplay/bosses/truffle_tyrant.h`, at different locations (old lines
   210 and 142), so the textual merge is clean and the build then fails on
   the duplicate definition. Union: keep #64's version (it is the superset:
   `attackSpoiled` early-out and aroma dissipating check; same radii 3.5 /
   3.0 / 1.5) and delete #59's. Bellringer is complementary, not duplicate:
   #59 adds a `visibleZones()` adapter over `visibleZone()`, #64 changes
   `visibleZone()` so the wave telegraph draws at max radius. Keep both,
   then re-run the archetype balance legs, because the instrument will now
   see the Bellringer telegraph ring #59's matrix did not have. Also fix
   the stale comment #59 adds in `session.h` ("Bellringer and Truffle
   Tyrant expose no zones yet") during the union.
3. **Collider table union (#56 x #57).** Both expand `kPropColliders` in
   `gameplay/world.h` from 28 (#56 to 144, #57 to 172) with hunks on the
   same lines (341, 352, 370, and `resolvePropCollision` at 403/412).
   This is a true union, not a pick-one: the tables overlap heavily
   (WooBoxes, plaques, Technocopia furniture, gate arch posts) but the
   exemption calls differ. #56 exempts with proof: Elm Park footbridge
   deck, Kelley peanut islands, Bancroft Tower miniature (a collider pushes
   the examiner into the Truffle Tyrant disc), Technocopia lobby wall
   outlet, and street-sign posts (0.43 from a gate arch post; the two discs
   form a pin pocket). #57 imposes sign posts and four boss-spot counters,
   exempts Kelley peanuts and the Common bench, and adds arrival-slot
   push-clear plus wedge-escape. Recommendation: merge #57 first (larger
   table, native counter drawing, arrival push, wedge escape), then rebase
   #56 and union by keeping #57's additions plus #56's proven exemptions
   (sign posts, Bancroft miniature, footbridge, outlet) and its geometry
   hall radius change (0.45 to 0.3) and arrival-clearance radius caps.
   Final collider count is whatever the union produces; do not target 144
   or 172. Re-run both prop suites plus gate_transition and traversability
   on the union, and re-run the #57 reachability probe (168/168) since the
   union table is new geometry. #80 and #83 also touch `world.h` (#83 at
   old line 285, adjacent to the table; #80 at 431, near
   `resolvePropCollision`, plus 1137/1154); both are sequenced after the
   union so they rebase onto final geometry.
4. **Text presentation's scattered `session.h` (#81 x almost everything,
   and #81 x #82 in `boss_dialogue.h`).** #81 changes 59 hunks across
   `session.h` (length-based banner dwell at 75 sites plus em-dash sweep),
   landing near #75 (2482 vs 2491), #80 (2868 vs 2889), #68/#73 presence
   (5179/5192 vs 5127/5218), #73 order sites (5642 vs 5571-5627), #69
   (6124), #79 (6329 vs 6331), #75 again (6449 vs 6440/6450), and #73
   (6523 vs 6497-6560). None is a semantic union, but merging #81 early
   makes every later `session.h` rebase churn. Sequence #81 near the end
   of Phase C, after the session-heavy PRs have settled. In
   `boss_dialogue.h`, #81's em-dash hunks (old lines 13/41/82) overlap
   #82's rewrite (hunks at 1 and 80, +123/-36), and #82 already removed
   em dashes from boss dialogue; merge #82 first and expect #81's
   boss_dialogue hunks to drop as already applied, keeping only its dwell
   and priority changes. #81 deliberately excluded the em dashes in #72's
   and #79's files, so those PRs carry their own fixes and no double-apply
   arises there. After #81 lands, re-verify banner priority against the
   banners added by #68 (callouts), #69/#70 (completion/transaction
   announcements), and #82 (wipe/victory lines): #81's routine-yields rule
   was proven against main's banners, not theirs.

Everything else is mechanical: same-file overlaps at disjoint line ranges,
CMakeLists suite registrations at shared anchors, and test-pin updates.
Two smaller same-anchor pairs to watch: #78 x #79 both insert helpers in
`southbridge_npcs.h` at old line 41 and `worcester_npcs.h` at 58-66
(away lines versus recognition codas; keep both, #78 first), and #80 x
#83 in `session.h` (2868 vs 2811, scooter pointer versus interiors guide
footer; complementary, #80 first).

## Adjacent PR #55 (not in the #56-#86 stack, but merge it first)

#55 `fix/autosave-checkpoints-2026-12-09` @ `756b3a53` was already open
before the autonomous run: gate crossings and retreat now autosave, quest
and hospital records clear after restore. 5 files, checksum 3521 claimed,
host 335/335, emulator-verified. It touches `world.h` travel() at old line
1086, the exact insertion point #57 uses for arrival-slot push-clear; both
insert different blocks after `walkers=arrivalFormation(...)`, so expect a
small textual conflict there and keep both blocks. It also touches
GameActivity.java (CRLF hunk) and `session.h` (retreat, old line 4496,
disjoint from the stack). Merge #55 before #57, before #84, and before
#58. #86's audit confirms the quest/hospital clearing gap is #55's and
was not duplicated.

## Recommended merge order

Phase A, foundations and defect fixes. After Phase A: full ctest, checksum
spot check, Android/native compile leg (native.cpp changes in #57, #58,
#64, #65 are not host-compiled), Java checks.

1. **#55** autosave checkpoints (adjacent, see above).
2. **#66** archetype soak. Test-only plus the instrument aim fix; landing
   the soak suite early gives every later merge a regression net. Note
   #59 contains the identical aim fix in `player_archetypes_tests.cpp`
   (same `bossX()` lines), so #59's rebase drops that hunk as already
   applied. Soak asserts a 43-record restore; re-run it after #58.
3. **#86** save/load soak. `mastery.h` canonicality plus corruption
   matrix; touches nothing else in the stack. Landing it before #58 puts
   the fail-closed proof under the save-format extension. Re-run
   save_load_soak after #58 (record count 43 to 44; its 47-record surface
   and RTMASTERY residual pin must still hold). The hashed RTMASTERY v3
   is a Boss format decision and is not in this PR.
4. **#57** prop collision audit (172 colliders, native counters).
5. **#56** dressing-prop collision, rebased as the collider union (hazard 3).
6. **#59** archetype balance (instrument, poison expiry, Rolling Roast).
7. **#64** fight-feel, with the Truffle `visibleZones()` union (hazard 2).
8. **#65** arena shop collision, area edges, water. After #59/#64 so the
   balance re-measure runs on the final fight shape: #65 already reports
   archetypes 446,940 checks green and differential-heavy arenas fighting
   differently for a blind policy. Re-run player_archetypes and
   arena_lethality after this merge; per-pattern solidity is the dial if
   it feels too strong on glass (Boss call, does not block the merge).
9. **#73** co-op party flow (mid-fight join/leave defects, order authority).
   `session.h` step() head and pendingBossChallenge sites.
10. **#84** audio cues. Java only, CRLF-clean; must land before the #58
    LF flip (hazard 1) to stay mechanical. No new C++ suite; Java leg was
    not run on the VM, so run CueMixerChecks here. Its chef-chime wiring
    pins the order-arm line; re-check that pin after #61 changes shop
    greetings in Phase C.
11. **#58** save slots + shop checkpoints. Save-format extension (43 to 44
    records, RTSLOT), five new JNI entry points, GameActivity LF flip
    (hazard 1). After this merge re-run save_migration, save_integrity,
    campaign_save_resume, save_slots, archetype_soak and save_load_soak
    (record count changed), and the Java leg.
12. **#67** menus/settings. Re-apply GameActivity semantic hunks onto LF
    (hazard 1); ControllerActivity `button()` focus marker is disjoint
    from #58's slot dialog. After merge, the menu-mashing proof must be
    extended over slot-select overwrite confirm, which #67 explicitly did
    not cover because #58 was not in main.
13. **#74** accessibility sweep 2. Re-apply GameActivity `applyUiScale`
    hunks onto LF. Java leg was not run for #74 (no javac on VM); run
    PromptLabelsChecks here.

Phase B, systems refinement. After Phase B: full ctest, checksum spot check.

14. **#68** companion/crew. Formation now resolves prop colliders, so it
    must land after the #56/#57 union; re-verify the fountain crossing.
    `session.h` hunks at showArrivalBanner (2581) and step() callout poll
    (5192); the 5192 region overlaps #73's presence sync (5179/5192), keep
    both. The banner region will conflict again with #62 in Phase C.
15. **#71** host performance audit. Budget pins were measured on main
    without #65's area edges and #57's native counters; if perf_budget
    fails after those merges, that is the pin doing its job: update the
    pin consciously with the new counts, do not delete it. `session.h`
    separationFigures region (1598) is disjoint from the stack.
16. **#75** cats/street pets. After #73 so pet routing is verified against
    the order-authority change (a pet press must never complete an order).
17. **#69** quest/errand depth (completion announcements).
18. **#70** economy/shop loop. After #69 (quest announcement overlap was
    recorded, not duplicated). Includes the seal-count defect fix
    (`countDefeatedSeals` off by one, Golden counted as a seal); re-run
    complete_game_cohesion, economy_loop, and the guidance legs, since
    seal counting feeds act pacing and summaries.
19. **#85** journal/inventory clarity. After #70 so the journal's
    counts-only seal line derives from fixed seal counting.
    `pause_menu.h` is disjoint from #67's Java PauseMenu; the native.cpp
    one-line opt-in (old line 3304) is disjoint from #57/#65. Re-run
    journal_inventory and text_focus (sheet bounds were re-measured).

Phase C, content and text. After Phase C: full ctest, checksum spot check,
full campaign run, then Boss device pass.

20. **#60** first-hours polish (13 commits, display text and pins).
21. **#63** guidance hardening. After #60 so guidance pins settle once;
    `guidance_fixes_tests.cpp` hunks are disjoint (#60 line 275, #63
    line 196).
22. **#80** scooter/traversal. After #63 and #68 per its own slot note;
    `world.h` hunks rebase onto the collider union (hazard 3 note).
    exploration_guide pin updated for same-district pointer wording.
23. **#83** interiors depth. After #80 (scooter indoor refusal is #80's;
    #83's guide footer complements it) and after the collider union
    (`world.h` old line 285). Door prompts mirror routing guards including
    the gate rule; re-run interiors_depth and walkup_speakers.
24. **#61** in-world detail A (shop greetings, lore 20 to 24 speakers).
    `boss_shops.h` greetings versus #65 colliders: hunks at 31-116/249
    versus 235, adjacent; keep both, re-run boss_shops. After this merge,
    re-check #84's order-arm chef-chime pin.
25. **#62** district identity. Arrival banner atmosphere line conflicts
    textually with #68's banner note (session.h 2579 vs 2581); union keeps
    name, objective, optional micro-event, atmosphere, and the companion
    callout only when the banner is free. `world.h` hunks (27, 1252) are
    disjoint from the collider union. Canal locks stay 49 in-world; the
    NPS 48 report is a Boss decision that does not block this merge.
26. **#78** weather/time-of-day. After #62 so atmosphere and living-event
    text settle in one pass. NPC away-line helpers in `worcester_npcs.h`
    (66) and `southbridge_npcs.h` (41) set up the #79 same-anchor pair.
    Pedestrian density by hour stays Boss-gated and untouched.
27. **#79** named NPC depth. After #78 (keep both helper sets in the NPC
    headers) and after #61 (Wave 2 prompt chain versus talk wiring).
    Recognition codas derive from persisted familiarity; no save change.
    Re-run named_npc_depth, walkup_speakers, worcester_npcs (its pin
    update at tests line 57 must survive the #78 union).
28. **#77** debate/story texture. `debate.h` is unique to this PR;
    debate/story test pins updated for the new evidence order. No lore
    duplication: #61/#72 own the speaker and coda additions.
29. **#82** boss roster depth. After #61 so chef-reaction speaker prefixes
    compose from final shop specs (including the Chef Bruno rename), and
    before #81 (hazard 4). CMake registration joins the 867 anchor group.
30. **#81** text presentation. Near-last by design (hazard 4): dwell and
    priority changes rebase over settled `session.h`; boss_dialogue
    em-dash hunks drop as already applied by #82. Re-verify banner
    priority against #68/#69/#70/#82 banners and run text_presentation,
    text_focus, voice. Java string edits need the Java leg.
31. **#72** endgame polish, last. `ajitama_lore.h` completion coda is
    per-opinion, so it covers #61's 24 speakers once both land; textual
    overlap at the lore table tail (128-146 vs 133-148) unions by keeping
    the 24-entry table plus the coda functions. `r1_guidance_map_tests.cpp`
    pin is disjoint from #60's. Re-run endgame_polish, ajitama_lore,
    fourteen_seals_campaign, full_campaign_run (14/14, issues=0).

Independent in the strong sense (no shared file beyond CMakeLists):
#66, #77, and #86. Every other PR shares `session.h` (20 PRs), `world.h`
(6), `native.cpp` (5), or a Java file. CMakeLists is touched by 27 of 30
PRs (all but #59, #67, and #84); same-anchor insertion groups are lines
617 (#64, #66, #73), 861 (#56, #57), 867 (#58, #61, #65, #82), and
1052/1053 (#60, #74, plus #55), with single insertions at 124 (#78), 199
(#81), 245 (#79), 293 (#77), 434 (#85), 593 (#80), 638 (#83), and 723
(#86). Those conflicts are mechanical: keep every suite registration,
confirm no duplicate suite name. Suite arithmetic: main has 334 ctest
suites; the stack adds 27 new C++ suites (every PR except #59, #67, and
#84), so a fully merged tree should report 361 suites, 362 with #55. If
the count differs, a registration was lost in a CMake union.

## Per-PR record

Checksum claim is 3521 held in every PR body. Legs claimed are the PR's own
report, not re-verified here. Confidence high on files/overlaps (API
patches), medium on legs (taken from PR bodies).

| PR | Branch @ head | Files | Legs claimed | Overlaps that matter | Boss decides vs mechanical |
|---|---|---|---|---|---|
| #56 | dressing-prop-collision-2026-12-09 @2eff3881 | 3: CMakeLists, world.h, prop_collision tests | 11 legs green, new suite 446 | world.h collider table vs #57 (hazard 3); CMake 861 vs #57 | Exemption calls in union (sign posts etc.); rest mechanical |
| #57 | fix/prop-collision-audit-2026-12-09 @6f9e8682 | 4: CMakeLists, native.cpp, world.h, audit tests | 13 legs, new suite 185, reachability 168/168 | world.h vs #56; travel() vs #55; native.cpp 1659 near #65 1600 | People collision recorded, not in PR; merge mechanical |
| #58 | save-slots-checkpoints-2026-12-09 @1b5d9261 | 9 incl. save_slots.h, GameActivity, ControllerActivity, native.cpp, DECISIONS.md | save_slots 147, save_migration 565, save_integrity 27,548, 6 legs | GameActivity LF (hazard 1); ControllerActivity vs #67; session.h 22/4146 disjoint | Save format already Boss-approved 2026-12-09; slot UI unverified on glass |
| #59 | archetype-balance-2026-12-09 @c212c0ac | 9: arena.h, boss_registry, bellringer, chashu, truffle, session.h, 3 test files | 20/20 legs, all 19 bosses in band | Truffle visibleZones duplicate vs #64 (hazard 2); archetypes test vs #66 identical aim fix; arena.h vs #65 disjoint | Golden rematch outlier recorded; tuning it is Boss's call, not in PR, does not block |
| #60 | first-hours-polish-2026-12-09 @0ae2cb47 | 13, text and pins, first_hours tests | 11/11 legs, new suite 27 | session.h 1084/1171; guidance pins vs #63/#72 disjoint | Mechanical; prompt readability on glass |
| #61 | inworld-detail-a-2026-12-09 @06c62e68 | 6: ajitama_lore, boss_shops, session.h, tests | 13/13 legs, new suite 233 | ajitama_lore vs #72; boss_shops vs #65 adjacent; session.h 6389 one line; chef rename feeds #82 prefixes and #84 pin | Mechanical; greeting tone on glass |
| #62 | district-identity-2026-12-09 @f92bbfcd | 8 incl. district_identity.h, living_chatter, pedestrians, world.h, session.h | 10/10 legs, new suite 558 | session.h banner 2579 vs #68 2581; world.h disjoint | Canal 49 vs NPS 48: Boss decision, text stays 49, does not block |
| #63 | guidance-hardening-2026-12-09 @c8462c10 | 5: session.h, CMakeLists, 3 test files | 12/12 legs, new suite 13,368, 468 states | session.h 1259/1290 near #72 1315 (disjoint, watch context) | Mechanical |
| #64 | fight-feel-2026-12-09 @ce017f2b | 8 incl. telegraph_callout.h, bellringer, truffle, native.cpp, session.h | 9 legs, new suite 691, 81/81 telegraphs | Truffle duplicate vs #59 (hazard 2); session.h 168 vs #59 170 adjacent accessors, keep both; native.cpp vs #57/#65 disjoint | Input buffering reverted: checksum would move to 2749 (6-tick) or 3505 (12-tick). Ack a re-baseline and it lands as its own batch; does not block this merge |
| #65 | arena-shop-edges-water-2026-12-09 @26bc5264 | 9 incl. area_edges.h, arena.h, boss_encounter, boss_shops, district_look, world.h, native.cpp | 13/13 legs, new suite 3,251, archetypes 446,940 | arena.h vs #59 disjoint; boss_shops vs #61 adjacent; native.cpp 1600 near #57 1659 | People collision soft-push recommendation and per-pattern solidity dial: Boss calls, future work, do not block |
| #66 | archetype-soak-2026-12-09 @e6173c81 | 3: CMakeLists, soak tests, archetypes test | Full ctest 335/335 on its tree, soak 16,025,635 checks | archetypes test vs #59 (identical aim fix); CMake 617 vs #64/#73 | Mechanical; re-run after #58 (44 records) |
| #67 | menus-settings-refinement-2026-12-09 @b7f5ba2b | 6 Java: GameActivity, ControllerActivity, MenuControls, PauseMenu, 2 Java checks | PauseNavigation 1,190, MenuControls 69, 4 C++ legs; Android compile not run | GameActivity LF (hazard 1); ControllerActivity button() vs #58 slot dialog disjoint | Mechanical after re-apply; extend mashing proof over slot select; settings legibility on glass |
| #68 | companion-crew-refinement-2026-12-09 @77f53382 | 4: companions.h, session.h, CMakeLists, tests | New suite 58, companions 335, archetypes 404,431 | session.h 2581 vs #62 banner; 5192 vs #73 presence; behavior depends on collider union | Mechanical; callout timing on glass |
| #69 | quest-errand-depth-2026-12-09 @dad30ee9 | 3: session.h, CMakeLists, tests | New suite 228, 7 legs | session.h 4612/6124 disjoint; announcement overlap with #70 recorded; banner feeds #81 priority check | Quests 2/3 achievement grant stays Boss-gated (pre-existing); merge mechanical |
| #70 | economy-shop-loop-2026-12-09 @0826fa7b | 9: cohesion, miss_ramen, progression, ramen_shops, restaurant, session.h, tests | 12/12 legs, new suite 65, fail-before 46 | session.h 8 hunks, all disjoint from stack ranges; seal-count fix feeds guidance/summary and #85 journal line | serveDailyCounterRegular has no production caller; wiring is a design call, does not block |
| #71 | host-perf-audit-2026-12-09 @1c27787c | 5: session.h, npc_separation, docs/performance.md, CMakeLists, tests | 11 legs, new suite 97 | session.h 1598/1650 disjoint; budget pins vs #57/#65 scene growth | Norwich lo saves 2 percent, guidance text churn: recorded, not changed; merge mechanical, pin updates conscious |
| #72 | endgame-polish-2026-12-09 @296af4dd | 9: ajitama_lore, completion_ledger, ending_summary, fifth_bowl_epilogue, session.h, tests | 15/15 legs, new suite 81, campaign 14/14 | ajitama_lore vs #61; session.h 1315/3837; r1 pin vs #60 disjoint; its em dashes are its own fix, excluded from #81 | Mechanical; epilogue readability on glass |
| #73 | coop-party-flow-2026-12-09 @22c283d5 | 3: session.h, CMakeLists, tests | 14/14 legs, new suite 393,044, 20k-tick churn soak | session.h step() head 363/384, presence 5179/5192 vs #68, order sites 5642/5675, 6523/6533 near #70 6359-6384 and #75 6449 (disjoint, watch context) | Mechanical; announcement timing on glass |
| #74 | accessibility-sweep2-2026-12-09 @a3ef41ca | 6: GameActivity, PromptLabels, models.h, CMakeLists, tests | 9/9 C++ legs, new suite 17; Java leg not run | GameActivity LF (hazard 1); models.h unique | Poison dose width and disconnected dim recorded, not changed; merge mechanical after re-apply |
| #75 | cats-street-pets-2026-12-09 @e25b7f1a | 4: street_pets.h, session.h, CMakeLists, tests | 9/9 legs, new suite 920,095 | session.h 2482/6449, both near #81 dwell hunks; trigger discs read world.h constants from collider union era | Mechanical; pet names/coats on glass |
| #76 | merge-order-2026-12-09 @615846b0 | 1: docs/merge-order-2026-12-09.md | Doc only | Superseded by this refresh (same path) | Close unmerged in favor of the refresh PR; Boss's hand |
| #77 | debate-story-2026-12-09 @8e6cc58f | 5: debate.h, CMakeLists, debate/story tests | 7/7 legs, new suite 319 | debate.h unique; CMake 293; story pins disjoint from #69 | Mechanical; rebuttal length in modal on glass |
| #78 | weather-time-2026-12-09 @683a6507 | 8: atmosphere, living_events, session.h, southbridge/worcester npcs, weather, CMakeLists, tests | 15/15 legs, new suite 2,124; full ctest not run | NPC headers same-anchor vs #79 (41, 66); session.h 1999/2011 near #83 1945; CMake 124 | Pedestrian density batch 3 stays Boss-gated; Market dry-interior atmosphere latent note recorded; merge mechanical |
| #79 | named-npc-depth-2026-12-09 @5cc4a470 | 10: counter_regulars, session.h, southbridge/walkup/wave2/worcester npcs, CMakeLists, tests | 21/21 legs, new suite 1,515; full ctest not run | NPC headers vs #78; session.h 2465 near #75 2482, 6291/6329 near #81 6331; wave2 residents vs #61 wiring | Mechanical; recognition lines on glass |
| #80 | scooter-traversal-2026-12-09 @191525cf | 5: session.h, world.h, CMakeLists, tests | 15/15 legs, new suite 782; full ctest not run | world.h 431 near collider union, 1137/1154; session.h 973/2868/4453/6591, 2868 near #83 2811 and #81 2889 | Mechanical; pointer wording and dismount feel on glass |
| #81 | text-presentation-2026-12-09 @a6e66726 | 16: text_presentation.h, session.h (59 hunks), boss_dialogue, 8 more headers, 3 Java string files, CMakeLists, tests | 13/13 legs, new suite 54; Java leg not run | Hazard 4: session.h everywhere; boss_dialogue vs #82; em-dash exclusions for #72/#79 files | Mechanical after sequencing; long-banner dwell feel on glass |
| #82 | boss-roster-depth-2026-12-09 @db1cfc32 | 4: boss_dialogue.h, session.h, CMakeLists, tests | 14/14 legs, new suite 473; full ctest not run | boss_dialogue vs #81 (hazard 4); session.h 535/1830/3221; chef prefixes depend on #61 shop specs; CMake 867 group | Mechanical; wipe line length in guide head on glass |
| #83 | interiors-depth-2026-12-09 @2a5f4352 | 6: hurricane_bettys_interior, session.h, world.h, CMakeLists, tests | 14/14 legs, new suite 48; full ctest not run | world.h 285/1332 vs collider union and #62; session.h 1879-1945 near #82 1830/#78 1999, 2811 vs #80, 5932 vs #81 | Scooter-in-Market-hall policy recorded, left as-is; merge mechanical |
| #84 | audio-cues-2026-12-09 @8cebf3eb | 4 Java: CueMixer, CuePlayer, GameActivity, CueMixerChecks | C++ legs 5/5; Java leg not run; 36/36 recipes distinct | GameActivity CRLF-clean, must precede #58 flip (hazard 1); order-arm pin vs #61 greetings | Dead kinds pop/gate/rain/pet/scooter need snapshot/JNI change: Boss call, future work; per-character TTS vs C4 same-voice left for Boss; merge mechanical |
| #85 | journal-inventory-clarity-2026-12-09 @4aff642b | 5: pause_menu.h, native.cpp, CMakeLists, tests | 9/9 legs, new suite 102; full ctest not run | pause_menu.h vs #67 Java PauseMenu disjoint; native.cpp 3304 disjoint; CMake 434 | Mechanical; sheet legibility on glass |
| #86 | save-load-soak-2026-12-09 @bcf41f2f | 3: mastery.h, CMakeLists, tests | 8/8 legs, new suite 32,628; full ctest not run | mastery.h unique; CMake 723; re-run after #58 record-count change | RTMASTERY hashed v3 is a save-format change: Boss ack, does not block this merge |

## Verification checklist per merge step

Every merge, no exceptions:

- Checksum spot check: `HOST_BENCH_CHECKSUM=3521`. Any move stops the
  stack for Boss ack (input buffering in #64 is the known candidate and is
  not in the PR).
- The PR's own new suite plus the legs its body claims, on the merged tree,
  not the branch tree.
- CMake suite count moves by exactly the number of new suites merged
  (target 361 at the end, 362 with #55; #59, #67, and #84 add none).

Union and re-apply steps get extra legs:

- #56 union: prop_collision, prop_collision_audit, gate_transition,
  traversability, playability_fixes, companions, tether, world,
  session_integration; reachability probe 168/168 re-run.
- #64 union: fight_feel, bellringer, truffle_trial, player_archetypes
  (balance matrix, Bellringer ring now visible to instrument), arena,
  boss_registry, companion_boss_challenge.
- #65: arena_shop_collision, player_archetypes, arena_lethality,
  boss_shops, district_look, traversability, gate_transition.
- #84: CueMixerChecks, jni_contract, voice, haptic_events; confirm
  GameActivity diff is still the small CRLF hunk before #58 flips endings.
- #58: save_slots, save_migration, save_integrity, campaign_save_resume,
  archetype_soak, save_load_soak, jni_contract, Java checks, Android
  compile.
- #67/#74 re-applies: PauseNavigationChecks, MenuControlsChecks,
  PromptLabelsChecks, Android compile; confirm GameActivity diff versus
  pre-merge main is only the semantic hunks (whitespace-insensitive diff
  empty beyond them).
- #68: companion_refinement, companions, companion_boss_challenge,
  coop_party_flow (presence plus callouts together).
- #85: journal_inventory, pause_menu, text_focus, r1_journal legs.
- #80/#83: scooter_traversal, interiors_depth, traversability,
  gate_transition, exploration_guide, walkup_speakers (world.h rebased
  onto collider union).
- #61: boss_shops, inworld_detail_a; re-check #84 order-arm chef-chime pin.
- #62 banner union: district_identity, text_focus, exploration_guide,
  session_integration, companion_refinement.
- #78/#79 NPC union: weather_time, named_npc_depth, worcester_npcs,
  southbridge_npcs, walkup_speakers, wave2_expansion, ajitama_lore.
- #82/#81: boss_roster_depth, text_presentation, boss_shops, voice,
  party_text_sweep; confirm #81 boss_dialogue hunks dropped, not
  double-applied, and banner priority holds against #68/#69/#70/#82 lines.
- #72: endgame_polish, ajitama_lore, inworld_detail_a,
  fourteen_seals_campaign, full_campaign_run.

Phase gates: full ctest after Phase A (step 13), after Phase B (step 19),
and after Phase C (step 31), plus Android/native compile and Java checks
after Phase A. Nothing in the stack was device-verified; the on-glass list
is in each PR body and stays Boss's hardware pass after the merges. Save
format changes only in #58 (Boss-approved); JNI 156, snapshot 139, stride
13, 12 players, actorbatch OFF are claimed untouched by all 30 PRs, with
#58 adding five JNI entry points without changing the frame contract.

## Decisions for Boss, consolidated

Blocking a merge step:

1. Collider exemption union (#56 x #57): sign posts, Bancroft miniature,
   footbridge, outlet. Recommendation above keeps #56's proven exemptions.
2. GameActivity LF flip (#58/#67/#74): accept LF permanently (recommended)
   or restore CRLF after semantic merges. #84 and #55 merge before the
   flip either way.

Not blocking any merge, recorded for Boss's word:

3. Input buffering checksum re-baseline (#64): 3521 to 2749 or 3505.
4. Golden rematch balance outlier (#59): instrument lacks builds/Domain;
   tune or leave.
5. Canal locks 49 in-world versus NPS 48 (#62).
6. People collision soft-push (#65 recommendation) and arena per-pattern
   solidity dial if differential collision feels too strong on glass.
7. serveDailyCounterRegular wiring (#70): dead production path, design call.
8. RTMASTERY hashed v3 (#86): the only record without a payload hash;
   digit-to-digit payload flips (166 probed) are indistinguishable from a
   legitimate state. Closing it is a save-format change needing Boss ack;
   the residual is pinned by test, not hidden.
9. Dead audio kinds (#84): pop/gate/rain/pet/scooter cues have no
   Java-side edge without a snapshot/JNI change; per-character TTS voices
   versus the C4 same-voice decision also left for Boss.
10. Pedestrian density by hour (#78): Boss-gated batch 3, untouched.
11. Gate-less Tier A versus Tier B: still unchosen, not in this stack, do
    not start during merges.
