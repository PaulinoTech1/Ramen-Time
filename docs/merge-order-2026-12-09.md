# Merge order for PRs #58-#115 (autonomous run, 2026-12-09)

Prepared 2026-12-09 ~13:08 EST, refreshed ~14:35 EST (#77-#86), refreshed
again ~15:55 EST after Boss merged #55, #56, and the #57 collider union
(#88-#96), refreshed a third time ~18:05 EST for #98-#115. This refresh
supersedes PR #97, PR #87, and PR #76; close all three unmerged in favor
of this document (Boss's hand). Source: GitHub API read of every open PR
(files, patches, bodies) plus the run log at
`~/workspace/goals/ramen-time-complete-game/files/autonomous-run-2026-12-09.md`.
Live main re-verified at refresh time: `b5561e05` (merge of PR #57; #55
merged at `8868ee8d`, #56 at `1b3e6f1d`, union commit `38581535` on the
#57 branch). Open: 58 PRs, #58-#115, of which #76, #87, and #97 are the
superseded doc-only PRs, leaving 55 code PRs in the order below. Bases:
#58-#90 on `5fc7522d` (pre-merge main), #91 and #92 on `1b3e6f1d`
(#55/#56 in, #57 not), #93-#115 on `b5561e05` (current main, mergeable
clean individually). Every PR claims checksum 3521 held. Clean against
main individually says nothing about merging them against each other;
this document is about that second problem, plus rebasing the pre-merge
bases over #55-#57.

The boss-roster-depth-2 train landed as PR #115 during this refresh and
is included (step 49, immediately after #82; its phase/memory lines in
`boss_dialogue.h` old 94 and `session.h` ambient/intro sites union with
#82's wipe/rematch/chef lines, keep both sets). Any PR landing after
#115 needs the same treatment: slot by phase, re-check overlaps, update
the suite arithmetic.

## Already merged: #55, #56, #57 and the collider union outcome

Boss merged #55 (autosave checkpoints) and #56 (dressing-prop collision,
144 colliders), then ordered #57 merged; the union was resolved on the #57
branch (merge commit `38581535`) and merged as main `b5561e05`. Outcome:
**163 colliders** in `kPropColliders`. #56 entries win on overlap; #57-only
props imposed except street-sign posts and the Bancroft Tower miniature
(#56's proven exemptions kept) and the tasting-counter side discs (pin
pocket, caught by playability_fixes). Wedge escape, arrival push-clear,
and #55's crossedGate autosave all kept. Gates on the union: prop_collision
479, prop_collision_audit 185 (BFS reachability included), gate_transition
7652, traversability 126, playability_fixes 25, world 4,006,214,
boss_shops 258, session_integration 687, jni_contract 162, checksum 3521.
Main suite count is now 337 (334 + autosave_trigger, prop_collision,
prop_collision_audit).

Where the union changes later merges:

- **#65 arena/edges/water**: arena colliders are derived from drawn shop
  boxes, independent of the world table; but #65's `world.h` hunks and its
  area-edge geometry rebase onto the 163 table, and its traversability
  claims were measured against 28 colliders. Re-run traversability,
  gate_transition, and prop_collision_audit after #65; edge boxes at
  district bounds must not double-block gate mouths the union already
  guards.
- **#80 scooter / #83 interiors**: `world.h` hunks (#80 at old 431 near
  `resolvePropCollision`, plus 1137/1154; #83 at old 285, adjacent to the
  table) rebase onto final geometry, as sequenced before. #80's 448
  full-speed prop approaches were measured against 28 colliders; re-run
  scooter_traversal against 163 (tunneling and coast-into-return-gate
  checks are the ones that can move).
- **#89 Wave 2 scenes**: Shrewsbury/Elm Park scene props are opaque
  outside walk bounds by the Norwich contract, so they owe no colliders;
  but the union imposed dressing colliders in those districts from the
  old generic detail. After #89, verify no 163-table collider now sits
  inside a scene prop or blocks a scene gatepost lane, and re-run
  wave2_scenes, prop_collision, and traversability together.
- **#68 companion formation** resolves prop colliders: fountain crossing
  re-verify is now against the final 163 table (already sequenced after).
- **#75 pets** trigger-disc clearance reads world constants; discs
  unchanged by the union, no action beyond its normal legs.

## The hazards that are not mechanical

1. **GameActivity.java line endings (#58, #67, #74; #84 and #92 are
   CRLF-clean; #55 already merged).** Main's file is CRLF (2,824 CRLF lines, verified by blob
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
   or they become re-apply work too: #84 audio cues (+15/-4), #92 haptics
   (+1 line beside the BossDefeated edge), and from the #98-#114 wave
   #98 touch controls (+43/-17, 15 hunks), #101 fight readability
   (+2/-2), #109 audio depth 2 (+24/-2), #111 profile persistence
   (+47/-47 across 47 decode sites), #112 controller depth (+15/-24),
   and #114 weather depth 2 (+1/-1 pause line), all CRLF preserved
   byte-exact per their bodies. Slotting all of them in Phase A before
   #58 makes them plain mechanical merges and the flip then carries
   them; #114 is the exception sequenced in Phase C for its weather
   content, so its one-line pause hunk becomes a trivial re-apply onto
   the LF file. Within the CRLF-clean set, #98 and #112 share pause
   header anchors (old 1420, 1528, 1540, 1554: touch-bar wording versus
   pad-family labels; union keeps both, headers name the touch bar for
   touch slots and the live pad labels otherwise), and #98's old 1098
   hunk sits beside #114's 1095. #81's Java string edits are in
   ControllerActivity/Controllers/HudText, not GameActivity, and are
   small diffs; no ending hazard. #99, #111, and #112 also touch
   ControllerActivity.java (small diffs, endings preserved) against
   #58's slot dialog and #67's focus marker; #99 and #112 both rewrite
   LobbyRows heading lines (old 9-10; union keeps #99's crew/Second
   Wind truth with #112's pad-family join wording).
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
3. **Collider table union: RESOLVED, merged.** See the union outcome
   above (163 colliders, main `b5561e05`). The remaining work is the
   re-verification listed there for #65, #80, #83, and #89, whose
   geometry was measured against the pre-union world.
4. **Text presentation's scattered `session.h` (#81 x almost everything,
   #81 x #82/#93 in `boss_dialogue.h`, victory-banner tail stack).** #81 changes 59 hunks across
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
   announcements), #82 (wipe/victory lines), #91 (mastery tier-up
   announcements, which ride a live banner), #94 (halfway clause appended
   to the victory banner), #95 (bounty claim line appended to the
   victory banner), #104 (sparring reward and modifier summary), #106
   (cap-honest milestone awards), #107 (hand-built quest completion
   banner), and #110 (district shop result actuals): #81's
   routine-yields rule was proven against main's banners, not theirs.
   The victory-banner tail is now a five-way append site (#70 grant
   naming, #82 chef reaction, #94 halfway clause, #95 bounty line, #104
   sparring reward/modifier summary on sparring wins only); union keeps
   all clauses in that order and re-runs the banner legs. #108 guidance
   depth 2 and #102/#103/#114 also rewrite guide-head and arrival lines
   in `session.h` (old 959-1504, 2011, 2389, 2530, 2576), so #81's dwell
   hunks rebase over those settled lines; sequence #81 after them, as
   below.

5. **Arena damage-site union (#91 x #92, both after #59/#64/#65).** #91
   synergy scaling and #92 guard-block bit touch the same damage sites:
   `arena.h` hunks at old 205/207, 553, 588/590, 637/639 and
   `boss_encounter.h` at 179/181. Neither is a duplicate; every site must
   keep both the synergy-scaled magnitude and the guard-block event bit.
   A textual merge that drops one side compiles clean and silently loses
   either synergy scaling or the guard haptic, so verify per site and
   re-run haptic_events, player_build_depth, arena, and
   player_archetypes. #91 is identity at 100% synergy, so the #59 band
   and checksum must not move; if archetypes move, a synergy source is
   leaking into the baseline build. #104 endgame doors joins this union
   from Phase C: its Extra Spicy dealt/taken latch touches `arena.h`
   old 184, 204, 495, 553, 587, 636 and `boss_encounter.h` old 150, 178,
   the same sites. Every site must end with all three factors composed
   (synergy magnitude, guard-block bit, modifier percent, identity
   100/100 when unarmed) and endgame_doors plus the hazard-5 legs
   re-run; #96 Heat is a fourth factor at the boss_encounter sites,
   identity at tier 0.

6. **Duplicated daily fixes (#95 x #96).** The festival/daily and
   Kaedama/secrets trains ran concurrently on the same base and both fixed
   the same dead promises: daily chalkboard display (native.cpp old 3488
   versus 3482, same counter block), broth special paying +13 XP once per
   day (`daily_special.h` old 51, session cooking sites 3189/3221), bounty
   claim announced in the victory banner (session 5123/6411), WooBox XP
   named (session 507). Amounts agree; the implementations are parallel,
   not complementary. Merge #95 first (it also restricts the bounty pool
   and fixes festival wording), then rebase #96 keeping only its Kaedama
   offer/arm, Heat scaling (`arena.h` 179, `arena_mechanics.h` 130,
   `boss_encounter.h` 43/81/107/179, session 157/486/2867/4307/5131/6638,
   `restaurant.h`), and secret-content pins; drop its duplicated daily
   hunks as already applied. Verify one chalkboard append, one broth
   payment, one bounty line, and re-run festival_daily, kaedama_secrets,
   kaedama_and_dailies, restaurant, and cooking. Heat is identity at
   tier 0, so checksum and the #59 band must not move; Heat sites in
   boss_encounter.h union with #91 synergy and #92 guard bit per hazard 5.

7. **Cue-kind append collision (#84 x #109).** Both audio PRs append
   enum kinds immediately after ARENA_CLUCK in `CueMixer.java`: #84 adds
   10 (CHARGE_READY through MENU_CANCEL, 39 kinds total, count pinned in
   CueMixerChecks), #109 adds 6 (PLAYER_JOIN through SAVE_FAILED) plus
   throttle changes and gain staging. Union keeps both sets in either
   order (45 kinds), updates the count pin to 45, keeps #109's throttle
   table and first-offer gate fix, and re-runs CueMixerChecks including
   the pairwise-distinct recipe sweep over all 45. Dropping one set
   compiles only if its CuePlayer methods and GameActivity call sites go
   with it; do not let a textual union silently lose a set. #109's
   unlock chime and #84's level-up cue can both fire on one banner;
   that is recorded behavior, verify it reads as one event on glass.

8. **Guide-head derivation stack (#63/#94/#102/#103/#108/#114).** Six
   PRs rewrite adjacent guide, objective, arrival, and clock lines in
   `session.h`. #108's `effectiveObjectiveArea()` is the derivation the
   others must compose with, not duplicate: #102's rain-aware arrival
   line (old 2576, beside #62/#68 banner), #103's away line (old 2011,
   beside #78's away helpers), #114's forecast clock line (old 2530).
   Sequence as below (#63, #108, #94 early Phase C; #102 after #62;
   #114 after #78; #103 before #79) and re-run exploration_guide,
   guidance_fixes, guidance_depth2, district_ambient2, npc_schedules,
   and weather_depth2 together after the last of them; objective, map,
   scooter pointer, and arrow must agree in the 96-state sweep.

Everything else is mechanical: same-file overlaps at disjoint line ranges,
CMakeLists suite registrations at shared anchors, and test-pin updates.
Smaller same-anchor pairs to watch: #78 x #79 both insert helpers in
`southbridge_npcs.h` at old line 41 and `worcester_npcs.h` at 58-66
(away lines versus recognition codas; keep both, #78 first); #80 x #83 in
`session.h` (2868 vs 2811, scooter pointer versus interiors guide footer;
complementary, #80 first); #60 x #90 both rewrite the `opening.h`
entrance final beat (old line 197; union keeps #60's collect/throw/dodge
clause plus #90's charge clause, and the `voice_text.h` mirrors to match);
#79 x #95 both sweep em dashes in `counter_regulars.h` (#79 four lines,
#95 all eight; merge #79 first, #95's counter-regular hunks then drop or
shrink to the remainder, keep #95's chalkboard/WooBox sweeps); #93 x #95
in `complete_game_cohesion.h` (old 63/74 versus 135, disjoint; shop-count
and passport totals must read 12 after both); #88 x #89 in `native.cpp`
(drawMap at old 1327 versus scene dispatch at 56/807, disjoint). From
the #98-#114 wave: #100 x #68 in `companions.h` (zone avoidance and
triage over #68's assignment; keep #68 single-downed cover plus #100
multi-downed split) and `session.h` old 168 beside #59/#64 accessors;
#102 x #78 in `living_events.h` (rain parameter over night variants;
keep one night set, drop the other, per #102's own note); #103 x
#78/#79 in the NPC headers (away derivation single-homed in
`world_clock.h`; #78's away helpers and #79's codas keep, #103's
presence steps read the same derivation); #105 x #86 in `mastery.h`
(new bonus-text function at old 82 versus canonicality fix, disjoint),
#105 x #91 in `bowl_builder.h` (mastery progress line versus synergy
line, disjoint), #105 x #106/#95/#96 in `restaurant.h` (eat label/result
versus affordability and daily sites); #106 x #93/#95/#104 in
`complete_game_cohesion.h` and `ramen_shops.h` (cap-honest awards over
shop totals 12; #104's cohesion hunk at old 264 is disjoint);
#107 x #77 in `story_quests.h` (branch-finality notes over reordered
evidence; keep both) and #107 x #63/#88 in `quest_markers.h`;
#110 x #83/#106 in `session.h`/`ramen_shops.h`/`miss_ramen_interior.h`
(return-visit and result-actual lines over door prompts and
affordability labels); #113 x #88 in `world_map.h` (legend/kind labels
over schematic geometry; destination-here stated in both, keep one)
and #113 x #107/#108 in shared test pins (`r1_guidance_map`,
`r1_m4_markers`); #114 x #78 in `weather.h` (forecast derivation over
ground-wetness wording, already adopted) and #114 removes
`districtAtmosphereNote` from `living_chatter.h` against #62's chatter
additions (removal wins, the function had zero callers); #98 x #112 in
`PromptLabels.java`/`HudText.java` (touch names versus pad-family
labels; a prompt names the input the player actually has); #99 x #112
in `LobbyRows.java` (see hazard 1).

## Recommended merge order (55 code PRs)

One list: #66, #86, #59, #64, #65, #91, #73, #84, #109, #92, #98, #101,
#111, #112, #58, #67, #74, #99, #68, #100, #71, #75, #69, #107, #70, #106,
#85, #60, #90, #63, #108, #94, #80, #83, #110, #61, #93, #62, #102, #89,
#88, #113, #78, #114, #103, #79, #77, #82, #115, #95, #96, #105, #104,
#81, #72.

Phase A, foundations, defect fixes, and every CRLF-clean GameActivity PR
before the #58 LF flip (steps 1-18). After Phase A: full ctest, checksum
spot check, Android/native compile leg (native.cpp changes in #58, #64,
#65 are not host-compiled), Java checks.

1. **#66** archetype soak. Test-only plus the instrument aim fix; landing
   the soak suite early gives every later merge a regression net. #59
   contains the identical aim fix in `player_archetypes_tests.cpp`, so
   #59's rebase drops that hunk as already applied. Soak asserts a
   43-record restore; re-run it after #58.
2. **#86** save/load soak. `mastery.h` canonicality plus corruption
   matrix; touches nothing else in the stack. Landing it before #58 puts
   the fail-closed proof under the save-format extension. Re-run
   save_load_soak after #58 (record count 43 to 44; its 47-record surface
   and RTMASTERY residual pin must still hold). The hashed RTMASTERY v3
   is a Boss format decision and is not in this PR.
3. **#59** archetype balance (instrument, poison expiry, Rolling Roast).
4. **#64** fight-feel, with the Truffle `visibleZones()` union (hazard 2).
5. **#65** arena shop collision, area edges, water. After #59/#64 so the
   balance re-measure runs on the final fight shape. Rebase `world.h`
   onto the merged 163-collider table and re-run player_archetypes,
   arena_lethality, traversability, gate_transition, and
   prop_collision_audit (union outcome note above); per-pattern solidity
   is the dial if it feels too strong on glass (Boss call, does not block
   the merge).
6. **#91** player build depth (synergy effectiveness actually scales).
   After #59/#64/#65 per its own slot note: identity at 100% synergy, so
   re-run player_archetypes, culinary, and progression_integration and
   confirm the band and checksum did not move. `arena.h`/`boss_encounter.h`
   hunks set up the #92/#104 damage-site union (hazard 5); `bowl_builder.h`
   synergy line versus #85/#105 text is disjoint.
7. **#73** co-op party flow (mid-fight join/leave defects, order authority).
   `session.h` step() head and pendingBossChallenge sites.
8. **#84** audio cues. Java only, CRLF-clean; must land before the #58
   LF flip (hazard 1) to stay mechanical. No new C++ suite; Java leg was
   not run on the VM, so run CueMixerChecks here. Its chef-chime wiring
   pins the order-arm line; re-check that pin after #61 changes shop
   greetings in Phase C.
9. **#109** audio depth 2. Immediately after #84 with the cue-kind append
   union (hazard 7): 45 kinds, count pin updated, #109 throttle table
   and gain staging kept. CRLF-clean GameActivity, before the flip.
   Autosave-failure toast/cue here is the visual twin #111's corrupt-
   record notices compose with; run CueMixerChecks, AudioRoutePolicyChecks.
10. **#92** haptics audit (guard-block bit, defeat haptic, repeat
    suppression). GameActivity +1 line CRLF-clean, before the flip.
    Arena damage sites union with #91 (hazard 5): verify every
    guard-halving site keeps both the synergy magnitude and the guard
    bit. No new C++ suite (haptic_events extended); run
    HapticRouterChecks here. Base is `1b3e6f1d`, rebase over #57 first.
11. **#98** touch controls. CRLF-clean GameActivity (15 hunks), before
    the flip. Touch pause bar shares the controller activation path
    #67's menus and #74's scaling later re-apply over; PromptLabels/
    HudText touch names set up the #112 pad-family union. No new C++
    suite; run HudTextChecks, MenuControlsChecks, PauseNavigationChecks.
12. **#101** fight readability 2. CRLF-clean GameActivity +2/-2, before
    the flip. Low-HP token marker is the visual twin of #109's LOW_HP
    cue; ENRAGED naming composes with #64 callouts. No new C++ suite;
    run FightHudPolicyChecks. Poison/charge party tokens need snapshot
    fields: Boss decision, recorded not built.
13. **#111** profile/persistence. Before #58 so the flush-on-bind fix and
    corrupt-record notices sit under the save-format extension; re-run
    profile_persistence and save legs after #58 (44 records). CRLF-clean
    GameActivity decode sites, before the flip. ControllerActivity hunk
    (old 369) unions with #99/#112 lobby lines.
14. **#112** controller depth. CRLF-clean GameActivity, before the flip;
    pause-header anchors union with #98 (hazard 1), PromptLabels union
    with #98/#74 (touch names versus pad-family labels), LobbyRows union
    with #99. No new C++ suite; run ControllerDepthChecks and the
    mapping/profile Java legs. Map-button default is a Boss decision,
    recorded not changed.
15. **#58** save slots + shop checkpoints. Save-format extension (43 to 44
    records, RTSLOT), five new JNI entry points, GameActivity LF flip
    (hazard 1) carrying steps 8-14. After this merge re-run save_migration,
    save_integrity, campaign_save_resume, save_slots, archetype_soak,
    save_load_soak, and profile_persistence (record count changed), and
    the Java leg.
16. **#67** menus/settings. Re-apply GameActivity semantic hunks onto LF
    (hazard 1), preserving #98's touch pause bar and #112's pad labels in
    the same headers; ControllerActivity `button()` focus marker is
    disjoint from #58's slot dialog and #99/#111/#112 lobby lines. After
    merge, extend the menu-mashing proof over slot-select overwrite
    confirm, which #67 explicitly did not cover.
17. **#74** accessibility sweep 2. Re-apply GameActivity `applyUiScale`
    hunks onto LF, preserving #98 touch-bar scaling. Run
    PromptLabelsChecks here (pad-family labels from #112 plus touch
    names from #98).
18. **#99** title/lobby. After #67/#74 so lobby heading, profile
    announcements, and dialog focus compose with final menu behavior;
    LobbyRows union with #112 (hazard 1), ControllerActivity union with
    #58/#67/#111. No new C++ suite; run LobbyRowsChecks,
    CharacterSelectChecks.

Phase B, systems refinement (steps 19-27). After Phase B: full ctest,
checksum spot check.

19. **#68** companion/crew. Formation resolves prop colliders, now the
    final 163 table; re-verify the fountain crossing. `session.h` hunks
    at showArrivalBanner (2581) and step() callout poll (5192); the 5192
    region overlaps #73's presence sync (5179/5192), keep both. The banner
    region conflicts again with #62/#102 in Phase C.
20. **#100** companion AI depth 2. Immediately after #68: zone avoidance
    reads #59/#64 `visibleZones()` (19/19 bosses once both landed),
    revive triage keeps #68 single-downed cover plus multi-downed split,
    cap projection and low-HP retreat compose with #91 synergy identity.
    Re-run companion_ai_depth2, companions, player_archetypes; checksum
    and the #59 band must not move.
21. **#71** host performance audit. Budget pins were measured on main
    without #65's area edges; if perf_budget fails after those merges,
    that is the pin doing its job: update the pin consciously with the new
    counts, do not delete it. #89 later adds two scene rows to the same
    table. `session.h` separationFigures region (1598) is disjoint.
22. **#75** cats/street pets. After #73 so pet routing is verified against
    the order-authority change (a pet press must never complete an order).
23. **#69** quest/errand depth (completion announcements).
24. **#107** quest depth 2. After #69 (hand-built completion banner versus
    story banner, no double announcement) and before #77 (story_quests
    branch notes under reordered debate evidence). Branch-finality text
    must survive #81's dwell pass. chosenAt widening is a Boss save
    decision, recorded not built.
25. **#70** economy/shop loop. After #69/#107 (announcement overlap
    recorded, not duplicated). Includes the seal-count defect fix
    (`countDefeatedSeals` off by one, Golden counted as a seal); re-run
    complete_game_cohesion, economy_loop, and the guidance legs, since
    seal counting feeds act pacing, summaries, and #94's milestone clause.
    Its `ramen_shops.h`/`complete_game_cohesion.h` hunks set up #93/#106.
26. **#106** economy depth 2. Immediately after #70: pre-commitment
    affordability over #70's after-the-fact announcements, cap-honest
    awards over the cohesion totals #93/#95 later extend to 12 shops.
    Ledger pins (122 guaranteed, 45 full spend) must still hold after
    #93/#95/#104 income lands; re-run economy_depth2 at Phase C end.
27. **#85** journal/inventory clarity. After #70 so the journal's
    counts-only seal line derives from fixed seal counting.
    `pause_menu.h` is disjoint from #67's Java PauseMenu; the native.cpp
    one-line opt-in (old line 3304) is disjoint from #65/#88/#95/#114.
    Re-run journal_inventory and text_focus (sheet bounds re-measured;
    #107/#113 later move text_focus pins again).

Phase C, content and text (steps 28-55). After Phase C: full ctest,
checksum spot check, full campaign run, then Boss device pass.

28. **#60** first-hours polish (13 commits, display text and pins).
29. **#90** opening hour re-verification. Immediately after #60: both
    rewrite the `opening.h` entrance final beat; union keeps #60's
    collect/throw/dodge clause plus #90's charge clause, `voice_text.h`
    mirrors to match. CMake registration joins the 1052 anchor group.
30. **#63** guidance hardening. After #60/#90 so guidance pins settle once;
    `guidance_fixes_tests.cpp` hunks are disjoint (#60 line 275, #63
    line 196).
31. **#108** guidance depth 2. Immediately after #63 (hazard 8):
    `effectiveObjectiveArea()` becomes the single derivation map,
    scooter, and arrow read; #94/#102/#103/#114 lines compose with it.
    Shared test pins with #113 (`r1_guidance_map`) settle at #113.
32. **#94** midgame pacing (halfway milestone, long-leg route naming).
    After #63/#108 (objective/banner lines) and #70 (seal counting feeds
    the milestone); based on current main, so its `session.h` hunks
    rebase over Phase A/B session changes. Victory banner tail joins
    the append stack (hazard 4). CMake anchor 858, shared with #108.
33. **#80** scooter/traversal. After #63/#94 and #68; `world.h` hunks
    rebase onto the 163-collider table and scooter_traversal re-runs
    against it (union outcome note). exploration_guide pin updated for
    same-district pointer wording; #108 pointer derivation must agree.
34. **#83** interiors depth. After #80 (scooter indoor refusal is #80's;
    #83's guide footer complements it) and onto the collider union
    (`world.h` old line 285). Door prompts mirror routing guards including
    the gate rule; re-run interiors_depth and walkup_speakers.
35. **#110** interiors depth 2. Immediately after #83: Miss Ramen menu
    controls, Betty return visits, district shop result actuals over
    #106 affordability labels. CMake anchor 638, shared with #83.
36. **#61** in-world detail A (shop greetings, lore 20 to 24 speakers).
    `boss_shops.h` greetings versus #65 colliders adjacent, and versus
    #93's pig prompt/arm lines at old 240: keep all, re-run boss_shops.
    After this merge, re-check #84's order-arm chef-chime pin.
37. **#93** optional pig bosses depth. After #61 (prompt/arm optional
    clause composes with final greetings) and #70/#106 (`ramen_shops.h`
    shops 10 to 12 appended indices, cohesion totals 12; old-save
    tasted-mask bits keep meaning). `boss_dialogue.h` old line 65
    (Truffle outro) lands before #82's rewrite, so #82 rebases over it;
    wave2_expansion shop-count pin 10 to 12 must survive.
38. **#62** district identity. Arrival banner atmosphere line conflicts
    textually with #68's banner note (session.h 2579 vs 2581); union keeps
    name, objective, optional micro-event, atmosphere, and the companion
    callout only when the banner is free. `world.h` hunks (27, 1252) are
    disjoint from the collider table. Canal locks stay 49 in-world; the
    NPS 48 report is a Boss decision that does not block this merge.
39. **#102** district ambient 2. Immediately after #62 (hazard 8):
    rain-aware living events over #78's night variants (keep one night
    set), arrival line composes with the #62/#68 banner union. CMake
    anchor 1052 group.
40. **#89** district visual identity (Wave 2 scenes for Shrewsbury/Elm
    Park). After #62 (district identity) and #71 (perf_budget table gains
    the two scene rows; update pins consciously). `district_look.h`
    palette hunks versus #65 area edges nearby; native.cpp include plus
    dispatch (old 56/807) disjoint from #88 drawMap and #114 counter
    weather line. Verify no 163-table collider sits inside a scene prop
    or gatepost lane (union outcome note); re-run wave2_scenes,
    district_look, prop_collision, traversability, perf_budget.
41. **#88** map legibility. `world_map.h` geometry single-homed, native
    drawMap consumes it (old 1327, disjoint from #89 dispatch and #95
    counter block). Boss markers count discovered only, so no undiscovered
    leak; canal count untouched. CMake anchor 437, beside #85's 434.
42. **#113** map depth 2. Immediately after #88: legend, boss-kind
    labels, destination marking over schematic geometry;
    destination-here stated in both, keep one. CMake anchor 437 shared
    with #88. Worst-case map 67 lines/3595 chars must stay inside
    text_focus caps after #107's bound change.
43. **#78** weather/time-of-day. After #62/#102 so atmosphere and
    living-event text settle in one pass. NPC away-line helpers in
    `worcester_npcs.h` (66) and `southbridge_npcs.h` (41) set up the
    #103/#79 unions. Pedestrian density by hour stays Boss-gated.
44. **#114** weather depth 2. Immediately after #78: forecast derivation
    over ground-wetness wording, dead `districtAtmosphereNote` removal
    against #62 chatter, guide clock line composes with #108 (hazard 8).
    Its one-line GameActivity pause hunk re-applies onto the LF file
    (hazard 1 exception). CMake anchor 124, shared with #78.
45. **#103** NPC schedules. After #78/#114 (hazard 8): away line with
    return hour from the single `world_clock.h` derivation; #78 away
    helpers keep, presence steps read the same derivation. CMake
    anchor 545.
46. **#79** named NPC depth. After #78/#103 (keep all helper sets in the
    NPC headers) and after #61 (Wave 2 prompt chain versus talk wiring).
    Recognition codas derive from persisted familiarity; no save change.
    Its `counter_regulars.h` em-dash sweep sets up #95. Re-run
    named_npc_depth, walkup_speakers, worcester_npcs, npc_schedules.
47. **#77** debate/story texture. `debate.h` is unique to this PR;
    `story_quests.h` pins union with #107 branch notes (keep both). No
    lore duplication: #61/#72 own the speaker and coda additions.
48. **#82** boss roster depth. After #61/#93 so chef-reaction speaker
    prefixes compose from final shop specs (including the Chef Bruno
    rename and the pig venues), and before #81 (hazard 4). Its
    `boss_dialogue.h` rewrite rebases over #93's outro line; keep the
    conceded-tasting-room wording. CMake registration joins the 867 group.
49. **#115** boss roster depth 2. Immediately after #82: phase/enrage
    announcements and per-boss attempt memory compose with #82's wipe,
    rematch, and chef lines (keep both line sets in `boss_dialogue.h`);
    ENRAGED announcement composes with #101's boss-line naming. Wipe-tail
    defeatCount/bestPhase recording must survive #104's sparring latch
    and #81's banner dwell. CMake anchor 578.
50. **#95** festival/daily content depth. After #82 (victory banner tail:
    bounty line appends after grant, chef, and halfway clauses, hazard
    4), after #79 (counter-regular em-dash hunks shrink to the remainder),
    and after #93/#106 (cohesion totals read 12, cap-honest awards).
    Native counter chalkboard block (old 3488) disjoint from
    #85/#88/#114. serveDailyCounterRegular wiring remains Boss's design
    call, recorded not changed.
51. **#96** Kaedama/secrets depth. Immediately after #95 with the
    duplicated-daily union (hazard 6): keep Kaedama counter offer/arm,
    Heat scaling, and secret pins; drop duplicated chalkboard/broth/
    bounty/WooBox hunks. Completion ledger totals in its body read 10
    shops; after #93 they must read 12. Arena-path Golden rematch taking
    no Heat is recorded, not changed. CMake anchor 1040.
52. **#105** cooking depth. After #91/#95/#96: mastery progress line
    composes with synergy text, broth-special payment from #95 is the
    one that pays, eat labels compose with #106 affordability.
    Calibrated/precision tare pairing is a Boss decision, recorded not
    offered. CMake anchor 684.
53. **#104** endgame doors. After #95/#96/#105 and before #81 so banner
    priority re-verification includes sparring reward lines (hazard 4).
    Extra Spicy latch composes with #91 synergy, #92 guard bit, #96 Heat
    at every arena damage site (hazard 5); identity 100/100 unarmed,
    checksum and band must not move. CMake anchor 1055, shared with #106.
54. **#81** text presentation. Near-last by design (hazard 4): dwell and
    priority changes rebase over settled `session.h` including
    #102/#103/#107/#108/#110/#114 lines; boss_dialogue em-dash hunks drop
    as already applied by #82 (and #93's outro). Re-verify banner
    priority against #68/#69/#70/#82/#91/#94/#95/#104/#106/#107/#110
    banners and run text_presentation, text_focus, voice. Java string
    edits need the Java leg.
55. **#72** endgame polish, last. `ajitama_lore.h` completion coda is
    per-opinion, so it covers #61's 24 speakers once both land; textual
    overlap at the lore table tail (128-146 vs 133-148) unions by keeping
    the 24-entry table plus the coda functions. `r1_guidance_map_tests.cpp`
    pin unions with #108/#113. Re-run endgame_polish, ajitama_lore,
    fourteen_seals_campaign, full_campaign_run (14/14, issues=0), and
    economy_depth2 ledger pins on the final tree.

Independent in the strong sense (no shared file beyond CMakeLists):
#66, #77, and #86. Every other PR shares `session.h`, `world.h`,
`native.cpp`, or a Java file. CMakeLists is touched by 46 of 55 PRs (all
but #59, #67, #84, #92, #98, #99, #101, #109, and #112); same-anchor
insertion groups are lines 124 (#78, #114), 269 (#111), 302 (#95, near
#77 at 293), 434/437 (#85, #88, #113), 545 (#103), 566 (#93), 578 (#115), 593 (#80),
617 (#64, #66, #73, #91), 629 (#89), 638 (#83, #110), 684 (#105), 723
(#86), 858 (#94, #108, beside the merged 861 group), 867 (#58, #61, #65,
#82), 960 (#107), 1028 (#100), 1040 (#96), 1052 (#60, #74, #90, #102),
and 1055 (#104, #106), with single insertions at 199 (#81) and 245
(#79). Those conflicts are mechanical: keep every suite registration,
confirm no duplicate suite name. Suite arithmetic, from evidence: main
CMakeLists at `b5561e05` carries 337 `add_test` registrations (blob read
at this refresh; 334 + #55/#56/#57 suites). The #58-#96 stack adds 33
new C++ suites (every PR except #59, #67, #84, #92) and #98-#114 adds 12
more (#100, #102, #103, #104, #105, #106, #107, #108, #110, #111, #113,
#114, #115; #98, #99, #101, #109, #112 are Java-only), so a fully merged
tree should report **383 suites** (337 + 33 + 13). If the count differs,
a registration was lost in a CMake union.

## Per-PR record

Checksum claim is 3521 held in every PR body. Legs claimed are the PR's own
report, not re-verified here. Confidence high on files/overlaps (API
patches), medium on legs (taken from PR bodies). #55/#56/#57 rows are
gone: merged, see the union outcome above. #98-#115 bases are all
`b5561e05` (current main).

| PR | Branch @ head | Files | Legs claimed | Overlaps that matter | Boss decides vs mechanical |
|---|---|---|---|---|---|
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
| #68 | companion-crew-refinement-2026-12-09 @77f53382 | 4: companions.h, session.h, CMakeLists, tests | New suite 58, companions 335, archetypes 404,431 | session.h 2581 vs #62 banner; 5192 vs #73 presence; behavior now against merged 163 table | Mechanical; callout timing on glass |
| #69 | quest-errand-depth-2026-12-09 @dad30ee9 | 3: session.h, CMakeLists, tests | New suite 228, 7 legs | session.h 4612/6124 disjoint; announcement overlap with #70 recorded; banner feeds #81 priority check | Quests 2/3 achievement grant stays Boss-gated (pre-existing); merge mechanical |
| #70 | economy-shop-loop-2026-12-09 @0826fa7b | 9: cohesion, miss_ramen, progression, ramen_shops, restaurant, session.h, tests | 12/12 legs, new suite 65, fail-before 46 | session.h 8 hunks, all disjoint from stack ranges; seal-count fix feeds guidance/summary and #85 journal line | serveDailyCounterRegular has no production caller; wiring is a design call, does not block |
| #71 | host-perf-audit-2026-12-09 @1c27787c | 5: session.h, npc_separation, docs/performance.md, CMakeLists, tests | 11 legs, new suite 97 | session.h 1598/1650 disjoint; budget pins vs #57/#65 scene growth | Norwich lo saves 2 percent, guidance text churn: recorded, not changed; merge mechanical, pin updates conscious |
| #72 | endgame-polish-2026-12-09 @296af4dd | 9: ajitama_lore, completion_ledger, ending_summary, fifth_bowl_epilogue, session.h, tests | 15/15 legs, new suite 81, campaign 14/14 | ajitama_lore vs #61; session.h 1315/3837; r1 pin vs #60 disjoint; its em dashes are its own fix, excluded from #81 | Mechanical; epilogue readability on glass |
| #73 | coop-party-flow-2026-12-09 @22c283d5 | 3: session.h, CMakeLists, tests | 14/14 legs, new suite 393,044, 20k-tick churn soak | session.h step() head 363/384, presence 5179/5192 vs #68, order sites 5642/5675, 6523/6533 near #70 6359-6384 and #75 6449 (disjoint, watch context) | Mechanical; announcement timing on glass |
| #74 | accessibility-sweep2-2026-12-09 @a3ef41ca | 6: GameActivity, PromptLabels, models.h, CMakeLists, tests | 9/9 C++ legs, new suite 17; Java leg not run | GameActivity LF (hazard 1); models.h unique | Poison dose width and disconnected dim recorded, not changed; merge mechanical after re-apply |
| #75 | cats-street-pets-2026-12-09 @e25b7f1a | 4: street_pets.h, session.h, CMakeLists, tests | 9/9 legs, new suite 920,095 | session.h 2482/6449, both near #81 dwell hunks; trigger discs read world.h constants; discs unchanged by union | Mechanical; pet names/coats on glass |
| #77 | debate-story-2026-12-09 @8e6cc58f | 5: debate.h, CMakeLists, debate/story tests | 7/7 legs, new suite 319 | debate.h unique; CMake 293; story pins disjoint from #69 | Mechanical; rebuttal length in modal on glass |
| #78 | weather-time-2026-12-09 @683a6507 | 8: atmosphere, living_events, session.h, southbridge/worcester npcs, weather, CMakeLists, tests | 15/15 legs, new suite 2,124; full ctest not run | NPC headers same-anchor vs #79 (41, 66); session.h 1999/2011 near #83 1945; CMake 124 | Pedestrian density batch 3 stays Boss-gated; Market dry-interior atmosphere latent note recorded; merge mechanical |
| #79 | named-npc-depth-2026-12-09 @5cc4a470 | 10: counter_regulars, session.h, southbridge/walkup/wave2/worcester npcs, CMakeLists, tests | 21/21 legs, new suite 1,515; full ctest not run | NPC headers vs #78; session.h 2465 near #75 2482, 6291/6329 near #81 6331; wave2 residents vs #61 wiring | Mechanical; recognition lines on glass |
| #80 | scooter-traversal-2026-12-09 @191525cf | 5: session.h, world.h, CMakeLists, tests | 15/15 legs, new suite 782; full ctest not run | world.h 431 near resolvePropCollision, 1137/1154; re-run vs 163 colliders; session.h 973/2868/4453/6591, 2868 near #83 2811 and #81 2889 | Mechanical; pointer wording and dismount feel on glass |
| #81 | text-presentation-2026-12-09 @a6e66726 | 16: text_presentation.h, session.h (59 hunks), boss_dialogue, 8 more headers, 3 Java string files, CMakeLists, tests | 13/13 legs, new suite 54; Java leg not run | Hazard 4: session.h everywhere; boss_dialogue vs #82; em-dash exclusions for #72/#79 files | Mechanical after sequencing; long-banner dwell feel on glass |
| #82 | boss-roster-depth-2026-12-09 @db1cfc32 | 4: boss_dialogue.h, session.h, CMakeLists, tests | 14/14 legs, new suite 473; full ctest not run | boss_dialogue vs #81 (hazard 4); session.h 535/1830/3221; chef prefixes depend on #61 shop specs; CMake 867 group | Mechanical; wipe line length in guide head on glass |
| #83 | interiors-depth-2026-12-09 @2a5f4352 | 6: hurricane_bettys_interior, session.h, world.h, CMakeLists, tests | 14/14 legs, new suite 48; full ctest not run | world.h 285/1332 vs merged 163 table and #62; session.h 1879-1945 near #82 1830/#78 1999, 2811 vs #80, 5932 vs #81 | Scooter-in-Market-hall policy recorded, left as-is; merge mechanical |
| #84 | audio-cues-2026-12-09 @8cebf3eb | 4 Java: CueMixer, CuePlayer, GameActivity, CueMixerChecks | C++ legs 5/5; Java leg not run; 36/36 recipes distinct | GameActivity CRLF-clean, must precede #58 flip with #92 (hazard 1); order-arm pin vs #61 greetings | Dead kinds pop/gate/rain/pet/scooter need snapshot/JNI change: Boss call, future work; per-character TTS vs C4 same-voice left for Boss; merge mechanical |
| #85 | journal-inventory-clarity-2026-12-09 @4aff642b | 5: pause_menu.h, native.cpp, CMakeLists, tests | 9/9 legs, new suite 102; full ctest not run | pause_menu.h vs #67 Java PauseMenu disjoint; native.cpp 3304 disjoint from #88/#95; CMake 434 | Mechanical; sheet legibility on glass |
| #86 | save-load-soak-2026-12-09 @bcf41f2f | 3: mastery.h, CMakeLists, tests | 8/8 legs, new suite 32,628; full ctest not run | mastery.h unique; CMake 723; re-run after #58 record-count change | RTMASTERY hashed v3 is a save-format change: Boss ack, does not block this merge |
| #87 | merge-order-refresh-2026-12-09 @cb1bccf9 | 1: docs/merge-order-2026-12-09.md | Doc only | Superseded by this refresh (same path) | Close unmerged in favor of this refresh; Boss's hand |
| #88 | map-legibility-2026-12-09 @e5c6d699 | 4: CMakeLists, native.cpp, world_map.h, tests | 17/17 legs, new suite 405; full ctest not run | native drawMap 1327 disjoint from #89/#95; CMake 437 near #85 434 | Canal count untouched (Boss call); spike/slab read on glass |
| #89 | district-visual-identity-2026-12-09 @a0644361 | 6: CMakeLists, native.cpp, district_look.h, wave2_scenes.h, 2 test files | 18/18 legs, new suite 190; full ctest not run | district_look vs #65; native dispatch 56/807 vs #88; scene props vs merged 163 colliders; perf_budget rows after #71 | Mechanical; native dispatch unverified on glass |
| #90 | opening-hour-2026-12-09 @bd1fecbb | 6: CMakeLists, opening.h, session.h, tutorial_boss.h, voice_text.h, tests | 13/13 legs, new suite 44; full ctest not run | opening.h entrance beat same line as #60 (union both clauses); voice mirrors vs #60; CMake 1052 group | Mechanical; prompt lengths on glass |
| #91 | player-build-progression-2026-12-09 @10f77821 | 11: arena.h, boss_encounter.h, bowl_builder.h, build.h, build_types.h, ingredients.h, session.h, CMakeLists, 3 test files | 30/30 legs, new suite 22; full ctest not run | arena damage sites vs #92 (hazard 5), vs #64/#65; base 1b3e6f1d, rebase over #57; CMake 617 group | Respec path absent: Boss design call (cost/location/limits), recorded not built, does not block |
| #92 | haptics-trigger-audit-2026-12-09 @c6d850cb | 11: 4 Java, arena.h, arena_mechanics.h, arena_props.h, boss_encounter.h, session.h, 2 test files | C++ legs 9/9, haptic_events 129; Java leg not run | GameActivity CRLF-clean before flip with #84 (hazard 1); arena sites vs #91 (hazard 5); base 1b3e6f1d | Dead haptic patterns need snapshot/JNI edge: Boss call, future work; guard/defeat feel on pad |
| #93 | pig-bosses-depth-2026-12-09 @a80cfed5 | 7: CMakeLists, boss_dialogue.h, boss_shops.h, complete_game_cohesion.h, ramen_shops.h, 2 test files | 17/17 legs, new suite 171; full ctest not run | boss_shops 240 vs #61 greetings; ramen_shops/cohesion vs #70, cohesion vs #95 disjoint; boss_dialogue 65 before #82; base b5561e05 | Solo-aggressive pig band is #59 instrument/tuning, not re-tuned; merge mechanical |
| #94 | midgame-pacing-2026-12-09 @8281825f | 4: CMakeLists, midgame_pacing.h, session.h, tests | 15/15 legs, new suite 38; full ctest not run | session.h objective/banner vs #63/#72/#81; victory tail stack (hazard 4); CMake 858; base b5561e05 | Difficulty sag recorded, no stat changes without Boss; merge mechanical |
| #95 | festival-daily-2026-12-09 @e837baaa | 9: CMakeLists, native.cpp, cohesion, counter_regulars, daily_special, festival, session.h, wooboxes, tests | 14/14 legs, new suite 104; full ctest not run | session.h victory tail vs #82/#94 (hazard 4); counter_regulars vs #79; cohesion vs #93; native 3488 disjoint; CMake 302; base b5561e05 | serveDailyCounterRegular wiring stays Boss design call (#70); merge mechanical |
| #96 | kaedama-secrets-2026-12-09 @6eb92b41 | 9: CMakeLists, native.cpp, arena.h, arena_mechanics.h, boss_encounter.h, daily_special.h, restaurant.h, session.h, tests | 17/17 legs, new suite 118; full ctest not run | Duplicated daily fixes vs #95 (hazard 6); Heat sites vs #91/#92; ledger shop total 10 vs #93's 12; CMake 1040; base b5561e05 | Golden arena rematch takes no Heat, recorded; merge mechanical after dedup |
| #97 | merge-order-refresh2-2026-12-09 @a114487b | 1: docs/merge-order-2026-12-09.md | Doc only | Superseded by this refresh (same path) | Close unmerged in favor of this refresh; Boss's hand |
| #98 | touch-controls-audit-2026-12-09 @26f81097 | 6 Java: GameActivity, GameHudView, HudText, MenuControls, 2 Java checks | HudText 66, MenuControls 86, PauseNavigation 367, PromptLabels 63, TextHide 38, jni 162; Android leg not run | GameActivity CRLF-clean before flip (hazard 1), pause anchors vs #112; PromptLabels/HudText vs #112/#74; MenuControls vs #67 | Mechanical; touch bar feel on glass. Touch-only play stays unsupported (Boss 2026-11-14) |
| #99 | title-lobby-2026-12-09 @ec854b08 | 3 Java: ControllerActivity, LobbyRows, LobbyRowsChecks | LobbyRows 76, CharacterSelect 54, jni 162; Android leg not run | LobbyRows vs #112 (hazard 1); ControllerActivity vs #58/#67/#111 | Mechanical; heading length at 12 players on glass |
| #100 | companion-ai-depth2-2026-12-09 @f8e2faa0 | 5: CMakeLists, companions.h, session.h, 2 test files | 10/10 legs, new suite 17, archetypes 404,431 | companions.h vs #68; session.h 168 vs #59/#64, 3162; zone reads depend on #59/#64; CMake 1028 | Mechanical; zone-escape feel on glass |
| #101 | fight-readability2-2026-12-09 @2832b593 | 5: FightHudPolicy, GameActivity, GameHudView, models.h, FightHudPolicyChecks | FightHudPolicy 206, HudText 64, HudFocus 71, C++ 3/3; Android leg not run | GameActivity CRLF-clean before flip; GameHudView vs #98; models.h vs #74 | Poison/charge party tokens need snapshot fields: Boss decision; merge mechanical |
| #102 | district-ambient2-2026-12-09 @a942fc16 | 4: CMakeLists, living_events.h, session.h, tests | 6/6 legs, new suite 1,647 | living_events vs #78 night variants (keep one set); session.h 2576 vs #62/#68 banner; CMake 1052 | Mechanical; rain lines on glass |
| #103 | npc-schedules-2026-12-09 @0840b562 | 6: CMakeLists, session.h, southbridge/worcester npcs, world_clock.h, tests | 7/7 legs, new suite 1,325 | NPC headers vs #78/#79; session.h 2011 vs #78; CMake 545 | Mechanical; away line at spot on glass |
| #104 | endgame-doors-2026-12-09 @f3ca5781 | 6: CMakeLists, arena.h, boss_encounter.h, cohesion, session.h, tests | 9/9 legs, new suite 24 | Arena damage sites vs #91/#92/#96 (hazard 5); victory tail vs #70/#82/#94/#95 (hazard 4); cohesion vs #93/#95/#106; CMake 1055 | Crownless Bowl present-players-only recorded; merge mechanical |
| #105 | cooking-depth-2026-12-09 @3656a638 | 7: CMakeLists, bowl_builder, cooking, mastery, restaurant, 2 test files | 19/19 legs, new suite 104 | mastery.h vs #86; bowl_builder vs #91; restaurant vs #95/#96/#106; CMake 684 | Calibrated/precision tare pairing: Boss decision, unoffered; merge mechanical |
| #106 | economy-depth2-2026-12-09 @d89d40b3 | 7: CMakeLists, cohesion, miss_ramen, progression, ramen_shops, restaurant, tests | 12/12 legs, new suite 49, ledger 122 vs 45 | cohesion/ramen_shops vs #70/#93/#95/#104; restaurant vs #105; miss_ramen vs #110; CMake 1055 | No price changes; merge mechanical, ledger re-pin at end |
| #107 | quest-depth2-2026-12-09 @977d8a51 | 10: CMakeLists, quest_markers, session.h, story_quests, 6 test files | 27/27 legs, new suite 364 | story_quests vs #77; quest_markers vs #63/#88; session.h banner vs #69; text_focus bound vs #85/#113; CMake 960 | chosenAt widening needs save decision: Boss call; merge mechanical |
| #108 | guidance-depth2-2026-12-09 @465a9f98 | 8: CMakeLists, session.h, 6 test files | 12/12 legs, new suite 366, 96-state sweep | session.h guide vs #63/#94/#102/#103/#114 (hazard 8); test pins vs #113; CMake 858 | Mechanical; low-HP heal line on glass |
| #109 | audio-depth2-2026-12-09 @7b156e02 | 4 Java: CueMixer, CuePlayer, GameActivity, CueMixerChecks | CueMixer 422, AudioRoute 32, PickupFeedback 40, jni 162; Android leg not run | Cue-kind append vs #84 (hazard 7, 45 kinds); GameActivity CRLF-clean before flip | Lobby join cues need CuePlayer lifecycle in ControllerActivity: Boss call; cue levels on glass |
| #110 | interiors-depth2-2026-12-09 @412f94f1 | 5: CMakeLists, miss_ramen_interior, ramen_shops, session.h, tests | 12/12 legs, new suite 35 | session.h vs #83/#106; ramen_shops vs #93/#106; CMake 638 shared with #83 | Mechanical; return-visit lines on glass |
| #111 | profile-persistence-2026-12-09 @1e046d16 | 5: CMakeLists, ControllerActivity, GameActivity, session.h, tests | 10/10 legs, new suite 45; Android leg not run | GameActivity CRLF-clean before flip; ControllerActivity vs #99/#112; re-run after #58; CMake 269 | Profile stats/preferences persist with no producer yet, recorded; merge mechanical |
| #112 | controller-depth-2026-12-09 @7d66c621 | 11 Java incl. new PadLabels, Assignments, Controllers, GameActivity, LobbyRows, MappingProfile, PromptLabels, 3 Java checks | ControllerDepth 47 new, 11 Java legs, jni 162; Android leg not run | GameActivity CRLF-clean before flip, pause anchors vs #98; LobbyRows vs #99; PromptLabels vs #74/#98 | Map defaults to BUTTON_1 with no printed label: Boss decision, remappable; merge mechanical |
| #113 | map-depth2-2026-12-09 @870f53a9 | 8: CMakeLists, world_map.h, 6 test files | 11/11 legs, new suite 19, map 67 lines/3595 chars | world_map vs #88 (destination-here keep one); test pins vs #107/#108; CMake 437 shared with #88 | Mechanical; legend legibility on glass |
| #114 | weather-depth2-2026-12-09 @53a56762 | 7: CMakeLists, native.cpp, GameActivity, living_chatter, session.h, weather.h, tests | 12/12 legs, new suite 4,231 | weather.h vs #78; living_chatter removal vs #62; session.h clock vs #108; GameActivity 1-line re-apply after flip; CMake 124 shared with #78 | NPC vocab rain/scooter contradiction and AtmosphereFrame no consumer recorded; merge mechanical |
| #115 | boss-roster-depth2-2026-12-09 @a1d6b1c7 | 5: CMakeLists, boss_dialogue.h, session.h, 2 test files | 11/11 legs, new suite 208 | boss_dialogue vs #82 (keep both line sets), session.h ambient/intro vs #81/#82/#104; CMake 578 | Mechanical; banner timing on glass. Golden outlier stays #59's record |

## Verification checklist per merge step

Every merge, no exceptions:

- Checksum spot check: `HOST_BENCH_CHECKSUM=3521`. Any move stops the
  stack for Boss ack (input buffering in #64 is the known candidate and is
  not in the PR).
- The PR's own new suite plus the legs its body claims, on the merged tree,
  not the branch tree.
- CMake suite count moves by exactly the number of new suites merged
  (main 337, target 383 at the end; #59, #67, #84, #92, #98, #99, #101,
  #109, and #112 add none).

Union and re-apply steps get extra legs:

- #65/#80/#83/#89 geometry rebase onto the merged 163-collider table:
  prop_collision, prop_collision_audit, gate_transition, traversability,
  scooter_traversal, interiors_depth, wave2_scenes, companions, tether,
  world, session_integration.
- #64 union: fight_feel, bellringer, truffle_trial, player_archetypes
  (balance matrix, Bellringer ring now visible to instrument), arena,
  boss_registry, companion_boss_challenge.
- #65: arena_shop_collision, player_archetypes, arena_lethality,
  boss_shops, district_look, traversability, gate_transition.
- #84/#109/#92/#98/#101/#111/#112: CueMixerChecks (45 kinds, count pin,
  distinctness sweep), HapticRouterChecks, ControllerDepthChecks,
  FightHudPolicyChecks, HudTextChecks, MenuControlsChecks, jni_contract,
  voice, haptic_events, profile_persistence; confirm every GameActivity
  diff is still its small CRLF hunk set before #58 flips endings, and
  pause headers carry both touch-bar wording (#98) and pad-family labels
  (#112).
- #91/#92 arena union: player_build_depth, haptic_events, arena,
  player_archetypes, culinary, progression_integration; verify every
  guard-halving site kept both synergy magnitude and guard bit (hazard 5).
  Repeat at #104 with endgame_doors: modifier latch composes as a third
  factor, identity 100/100 unarmed, Heat identity at tier 0.
- #58: save_slots, save_migration, save_integrity, campaign_save_resume,
  archetype_soak, save_load_soak, jni_contract, Java checks, Android
  compile.
- #67/#74 re-applies: PauseNavigationChecks, MenuControlsChecks,
  PromptLabelsChecks, Android compile; confirm GameActivity diff versus
  pre-merge main is only the semantic hunks (whitespace-insensitive diff
  empty beyond them) and #98 touch bar plus #112 pad labels survived.
  #99 after them: LobbyRowsChecks, CharacterSelectChecks.
- #68/#100: companion_refinement, companion_ai_depth2, companions,
  companion_boss_challenge, coop_party_flow (presence plus callouts
  together), player_archetypes (cap projection, band unchanged).
- #85: journal_inventory, pause_menu, text_focus, r1_journal legs.
- #80/#83: scooter_traversal, interiors_depth, traversability,
  gate_transition, exploration_guide, walkup_speakers (world.h rebased
  onto collider union).
- #61: boss_shops, inworld_detail_a; re-check #84 order-arm chef-chime pin.
- #62 banner union: district_identity, text_focus, exploration_guide,
  session_integration, companion_refinement.
- #78/#79 NPC union: weather_time, named_npc_depth, worcester_npcs,
  southbridge_npcs, walkup_speakers, wave2_expansion, ajitama_lore.
- #60/#90 opening union: opening_hour, opening, tutorial_refinement,
  voice, exploration_guide; entrance beat carries collect/throw/dodge
  plus charge, mirrors match.
- #93/#95/#96: pig_bosses_depth, festival_daily, kaedama_secrets,
  boss_shops, wave2_expansion (shop pin 12), complete_game_cohesion
  (totals 12), kaedama_and_dailies, restaurant, cooking; confirm exactly
  one chalkboard append, broth payment, and bounty line (hazard 6).
- #88/#89: map_legibility, wave2_scenes, district_look, perf_budget
  (two new scene rows), prop_collision, traversability.
- #107/#106: quest_depth2, story/debate legs, economy_depth2,
  complete_game_cohesion; branch-finality text present, no double
  completion banner, ledger pins hold.
- #108/#102/#114/#103 guide stack (hazard 8): guidance_depth2,
  exploration_guide, guidance_fixes, district_ambient2, weather_depth2,
  npc_schedules, named_npc_depth; objective, map, scooter, and arrow
  agree in the 96-state sweep, one night living-event set, away lines
  state return hours.
- #88/#113: map_legibility, map_depth2, world_map, text_focus;
  destination-here stated once, map inside line/char caps.
- #82/#115/#95/#96/#105/#104/#81: boss_roster_depth, boss_roster_depth2,
  festival_daily,
  kaedama_secrets, cooking_depth, endgame_doors, text_presentation,
  boss_shops, voice, party_text_sweep; confirm #81 boss_dialogue hunks
  dropped, not double-applied, victory-banner tail keeps grant, chef,
  halfway, bounty, and sparring clauses, exactly one daily chalkboard/
  broth/bounty effect (hazard 6), and banner priority holds against
  #68/#69/#70/#82/#91/#94/#95/#104/#106/#107/#110 lines.
- #72: endgame_polish, ajitama_lore, inworld_detail_a,
  fourteen_seals_campaign, full_campaign_run.

Phase gates: full ctest after Phase A (step 18), after Phase B (step 27),
and after Phase C (step 55), plus Android/native compile and Java checks
after Phase A. Nothing in the stack was device-verified; the on-glass list
is in each PR body and stays Boss's hardware pass after the merges. Save
format changes only in #58 (Boss-approved); JNI 156, snapshot 139, stride
13, 12 players, actorbatch OFF are claimed untouched by all 55 PRs, with
#58 adding five JNI entry points without changing the frame contract.

## Decisions for Boss, consolidated

Blocking a merge step:

1. GameActivity LF flip (#58/#67/#74): accept LF permanently (recommended)
   or restore CRLF after semantic merges. #84, #109, #92, #98, #101,
   #111, and #112 merge before the flip either way; #114's one-line hunk
   re-applies after it. (The collider exemption union that blocked steps
   in the previous refresh is resolved and merged: 163 colliders.)

Not blocking any merge, recorded for Boss's word:

2. Input buffering checksum re-baseline (#64): 3521 to 2749 or 3505.
3. Golden rematch balance outlier (#59): instrument lacks builds/Domain;
   tune or leave.
4. Canal locks 49 in-world versus NPS 48 (#62).
5. People collision soft-push (#65 recommendation) and arena per-pattern
   solidity dial if differential collision feels too strong on glass.
6. serveDailyCounterRegular wiring (#70): dead production path, design call.
7. RTMASTERY hashed v3 (#86): the only record without a payload hash;
   digit-to-digit payload flips (166 probed) are indistinguishable from a
   legitimate state. Closing it is a save-format change needing Boss ack;
   the residual is pinned by test, not hidden.
8. Dead audio kinds (#84) and dead haptic patterns (#92): pop/gate/rain/
   pet/scooter cues and ElectricExplosion/FireDamage/TeleportArrival/
   PlayerGrabbed/PoisonWarning/DomainExpansion patterns have no Java-side
   edge without a snapshot/JNI change; per-character TTS voices versus
   the C4 same-voice decision also left for Boss.
9. Pedestrian density by hour (#78): Boss-gated batch 3, untouched.
10. Respec path (#91): attribute allocation is one Confirm press and
    irreversible; whether Boss wants a respec (cost, location, limits) is
    a design call. Nothing built, does not block.
11. Calibrated/precision tare pairing (#105): the calibrated tares have
    no harmony pairing, so offering them makes them strictly worse on
    Balance; they stay unoffered until Boss decides their pairing or
    their reason to exist. Emperor Chashu is offered now.
12. Lobby join cues (#109): lobby joins stay silent because
    ControllerActivity has no CuePlayer lifecycle; wiring one is Boss's
    call. In-game join/leave/disconnect cues are in.
13. chosenAt widening (#107): the branch-choice visit counter caps at
    255, so a branch chosen after 255 counter visits never shows its
    result at the counter (the journal covers it permanently). Widening
    is a save-format change needing Boss ack.
14. Poison/charge party tokens (#101): the frozen 139-float snapshot
    carries no persistent poison/charge field for Java, so party-line
    tokens for them need a snapshot/JNI decision. Low-HP, downed, and
    disconnected tokens are in.
15. Map button default (#112): Map defaults to BUTTON_1, which has no
    printed label on most pads; it is remappable and now named
    "Button 1". A different default is Boss's call.
16. Smaller recorded items from #98-#114, none blocking: Crownless Bowl
    grant covers present players only (#104); profile sessions/playTicks
    and per-profile preferences persist with no producer/consumer yet
    (#111); NPC vocabulary claiming rain slows scooters contradicts the
    cosmetic-weather rule and AtmosphereFrame still has no native
    consumer (#114); no damage numbers exist, HP percent plus hit flash
    carry confirmation (#101).
17. Gate-less Tier A versus Tier B: still unchosen, not in this stack, do
    not start during merges.
18. Housekeeping: close #76, #87, and #97 unmerged in favor of this
    refresh (Boss's hand; stated in the PR body).
