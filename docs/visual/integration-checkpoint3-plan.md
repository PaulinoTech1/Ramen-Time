# Integration checkpoint 3 plan (streams 17-24 + landed backfills)

Status: written 2026-11-10 by worker e02 (backfill, checkpoint-3 integration plan).
Base: main HEAD 10db7c0f. Target window: 15:30-17:00 EST Tue 2026-11-10.
Scope: plan and inventory only. No merge, no commit, no push. No em dashes in this file.

## 0. Sources and a scope warning

- b12's checkpoint-1 plan and d01's checkpoint-2 plan were NOT finished at
  plan time. Neither copy contains an integration-checkpoint plan file
  (checked: `find b12 d01 -name "*checkpoint*"` returns only pre-existing
  base files such as gameplay/checkpoint.h and tests/checkpoint_tests.cpp).
  This plan therefore works from the coordinator log
  (~/workspace/ramen-time-workers/coordinator-log.md), the schedule
  (~/workspace/ramen-time-visual-rehaul/schedule-2026-11-10.md), the d02
  corrected docs, and direct verification of the worker copies.
- SCHEDULE VS BRIEF TENSION, read first. The schedule puts streams 17-20
  (pedestrians, NPC prep, street kit, atmosphere) in the 14:00-15:30
  checkpoint-2 block, and puts Technocopia (14), Norwich (15), and vistas
  (16) in the 15:30-17:00 checkpoint-3 block. This task brief assigns
  streams 17-24 to checkpoint 3. Until the b12/d01 plans land, nobody can
  say which streams checkpoints 1 and 2 actually merged. The merge order
  in section 5 is written so the coordinator checks, at merge time, whether
  each of streams 17-20 is already in the integrated tree; anything already
  merged is skipped, not redone. Likewise, if streams 14-16 are still
  unmerged when checkpoint 3 starts, they must be picked up here (they are
  listed in section 4 as checkpoint-2 scope, with a pickup note).
- VERIFICATION METHOD. Every file, line count, and check count below was
  verified by e02 against the actual worker copies (ls, wc, diff, and
  fresh targeted g++ builds run to /tmp/e02_* binaries), not copied from
  the log alone. Mismatches found are in section 8. All re-runs below were
  exit 0 unless stated otherwise.

## 1. Third-wave inventory: streams 17-24

No third-wave worker applied registration or wiring in place. In every
w17-w24 copy, CMakeLists.txt, app/src/main/cpp/native.cpp, and
gameplay/session.h are byte-identical to the e02 base, and no new
run-*.cmd file was created (only the base run-render-cost.cmd is present).
Registration and wiring snippets exist as text only, in headers, test
files, or the coordinator log. The coordinator applies them centrally.

### Stream 17, w17, city-life pedestrians: DONE, re-verified by e02

- Files: gameplay/pedestrians.h (307 lines), tests/pedestrians_tests.cpp
  (182 lines).
- Content: PedestrianCrowd, kMaxPedestriansPerArea = 4 per outdoor area,
  0 in Technocopia interiors, 8 looks (accessory 0-7: none, cap,
  wide-brim hat, scarf, hood, apron, satchel, tall hat), deterministic
  from (area, day), transient, never saved. Clearance: lane |z| < 1.2
  clear; sidewalk bands z [-2.8,-2.0] and [2.0,2.8]; 2.0 from all 38
  keep-out spots; 1.3 from gate centres; outside central circle r = 1.5;
  out of Market counter zone z < -2.9.
- Checks: pedestrians checks=720354 PASS (e02 re-run, targeted g++ build,
  includes the 2000-tick clearance sweep in all 8 outdoor areas).
- Registration: CMake after worcester_npcs block,
  add_test(NAME pedestrians COMMAND pedestrians_tests),
  run-pedestrians.cmd, runner 'pedestrians', verify-gameplay.ps1 append
  after 'worcester-npcs'. NOTE: ctest name is pedestrians (binary
  pedestrians_tests).
- Wiring (session.h + native.cpp, coordinator applies): session.h gains
  the pedestrians.h include plus PedestrianCrowd pedestrians and
  pedestrianDay fields; step once per tick in the exploring branch after
  npcs.step, rebuilt with makePedestrianCrowd(world.area, clock.day) on
  area entry and when the day changes; draw in drawDistrict with
  buildPedestrianCrowdModel through drawModel before the player-walker
  loop, tick source session.clock.minuteOfDay*60+session.clock.tickInMinute.
- Deliberate deviation (flagged by w17): the crowd does NOT call
  AmbientPedestrian::step(); stepPedestrian reimplements the same
  pause/speed behaviour with clearance checks. No worcester_npcs.h change
  needed.
- Caveats: native.cpp draw snippet not compiled on host (needs Android /
  GLES toolchain); no device draw check; run-pedestrians.cmd not executed.

### Stream 18, w18, NPC design + prep: DONE, docs + unlanded patch only

- Files: docs/world-first-slice-design.md (304 lines),
  docs/world-first-slice-unlanded.patch (553 lines). No code changes, no
  save changes.
- Content: Route A design (NpcId 9-11: BusDriverOnBreak, Taxonomist,
  SilentRegular; kNpcCount 9 to 12; event bits ForgotOrder /
  ClassifiedBroth / AcknowledgedRegular; RTNPC v3 12x9, RTNPCMEM v2
  21 subjects). The patch migrates RTNPCMEM to v2 as well, a bigger save
  change than the coordinator log first assumed.
- Integration: copy the design doc as-is. DO NOT LAND THE PATCH. It is
  gated on Boss's RTNPC v3 route decision. b09 extends this prep (see
  section 2).

### Stream 19, w19, street furniture + signage kit: DONE, re-verified by e02

- Files: gameplay/street_kit.h (400 lines, 21,221 bytes),
  tests/street_kit_tests.cpp (233 lines, 16,350 bytes).
- Content: 15 builders (post/hanging lanterns, market/shopfront awnings,
  blade/wall signs with abstract pale-bar lettering only, benches,
  planters, crosswalk strips, bollards, utility pole base); demo
  956/1100 tris. Placement helper for scene streams:
  streetValidatePlacement() + streetPropRadius() +
  streetFacadeOutsideWalkBounds(); rules radius 2.0 + prop radius
  triggers, 0.3 + prop radius gates, 2.4 lane clear, walk bounds.
- Checks: street_kit tests: 485 checks passed (e02 re-run).
- Registration: CMake street_kit_tests, add_test(NAME street_kit_tests
  COMMAND street_kit_tests), run-street-kit.cmd, runner 'street-kit'.
  Include note: tests need both -I . and -I gameplay.
- Wiring: none needed beyond the per-area combined static model pattern;
  scene streams consume the kit. Awnings dip up to 0.3 below mount origin,
  place at y >= 1.1. Name collision already fixed by w19:
  buildBladeSign already exists in material_kit.h:452; the kit uses
  buildStreetBladeSign / buildStreetBladeSignTall. No integration action.
- Caveats: no device check; no grayscale / red-green-deficiency check;
  real scene placement audit belongs to scene streams.

### Stream 20, w20, lighting + atmosphere: DONE, re-verified by e02

- Files: gameplay/atmosphere.h (315 lines, 16,204 bytes),
  tests/atmosphere_tests.cpp (188 lines, 11,781 bytes),
  docs/atmosphere-shader-unlanded.patch (109 lines, 6,119 bytes, UNLANDED).
- Content: time-of-day tint, 9 keyframes over minuteOfDay, wet sheen,
  rain params, fog, contrast; computeAtmosphere() one-frame. Key design
  finding: telegraph rings stay UNTINTED (legacy box path) while ground
  is tinted; both-tinted red contrast fell to 1.28 at 00:00, shipped-path
  night red contrast above 3.5. Tests assert the shipped path every minute.
- Checks: atmosphere_tests: 9339 checks passed (e02 re-run).
- Registration: CMake add_executable(atmosphere tests/atmosphere_tests.cpp),
  add_test(NAME atmosphere_tests COMMAND atmosphere), run-atmosphere.cmd,
  runner 'atmosphere', ctest name atmosphere_tests. NOTE: executable is
  named atmosphere, not atmosphere_tests.
- Wiring (coordinator applies; patch is for stream 1, NOT for the
  coordinator to apply blind): native.cpp include + once per frame,
  after gpu.indoor is set, compute
  ramen::computeAtmosphere(session.clock, session.weather,
  session.world.area) and pass frame.time.tint, frame.time.brightness,
  and frame.fogCol to the new uniforms through GpuScene::uniforms().
  The patch adds to gfx.h Locations: atmosphereTint, atmosphereBrightness,
  fogColour; game.vert lit model path only (tint times brightness, then
  mix toward fogColour by distance fog, 0 below 8 world units, rising to
  0.35 at 20); game.frag unchanged; legacy box / telegraph / rain and
  contact-shadow discs unchanged. Vulkan push-constant plumbing is
  stream 1's decision; the patch does not attempt it. No session.h /
  world.h change needed.
- LOG VS PATCH MISMATCH (section 8, item 5): the coordinator log says
  the wiring includes "gfx.h GpuScene storage (atmosphereTint,
  atmosphereBrightness, atmosphereFogColour)". The patch as read by e02
  adds Locations fields and uniforms() plumbing only; it adds no GpuScene
  storage fields, and its uniforms() hunk sets neutral midday defaults
  (1,1,1 / 1 / .55,.60,.68) pending per-frame values from native.cpp.
  If the coordinator wants stored GpuScene fields, that is a new edit,
  not in the patch.
- Caveats: patch unlanded and uncompiled against real shaders; wiring /
  registration not applied; no device check (telegraph / HUD readability
  noon / dusk / night, clear / rain, interiors dry).

### Stream 21, w21, render-cost harness + performance budgets: DONE, re-verified by e02

- Files: tests/render_cost_tests.cpp EXTENDED (509 lines; base file is
  273 lines), docs/visual/render-budgets.md ADDED (360 lines).
- Content: scene/model section added after the kit harness section
  (pure addition, lines 45-159 in the w21 file); 23 per-slot budgets +
  10 per-area caps (sum 30500, total binds at 25000); synthetic area
  total 23988 under 25000; floor 6 and Southbridge sub-budget sums exceed
  area totals (area total binds); cache slots 6/6 occupied (counter 0,
  hall 1, players 2-5), facade swap decision OPEN; worst dynamic flush
  7392 verts inside 8190 scratch.
- Checks: render_cost: 3126 checks passed (e02 re-run; was 2844, +282).
- Registration: already present in base (CMake render_cost_tests,
  run-render-cost.cmd, verify-gameplay.ps1 'render-cost'); nothing to
  land, coordinator confirms the lines survive integration.
- MERGE CONFLICT (the checkpoint-3 merge): tests/render_cost_tests.cpp
  is touched by BOTH the in-flight renderer agent (kit harness, in main
  clone) and w21 (scene section). Must diff and merge; do not overwrite
  either. The d03 prototype resolves this three ways (see section 2).
- Caveats: synthetic totals are a standalone proof, not real geometry;
  real scene counts wired at integration. All device items
  IMPLEMENTED_UNVERIFIED.

### Stream 22, w22, shared test utilities + test matrix: DONE, re-verified by e02

- Files: tests/visual_test_util.h (150 lines, header-only helper),
  tests/visual_test_util_tests.cpp (139 lines),
  docs/visual-test-matrix.md (114 lines, 18 visual suites).
- Helper: modelTriangles, sameModel, assertModelWithinBudget,
  assertNoPropInTrigger, assertClearOfGates, assertDistinctPalettes,
  assertDeterministic; kTriggerRadius / kGateClearance / kMinLaneWidth.
- Checks: visual-test-util: 51 checks passed (e02 re-run).
- Registration: CMake add_executable(visual_test_util_tests ...),
  runner 'visual-test-util', run-visual-test-util.cmd (follows
  run-visuals.cmd pattern; NOT run on Windows), ctest name
  visual_test_util_tests. Runner / .cmd / CMake not executed here;
  coordinator applies at integration.
- Caveats: other suites in the matrix are naming proposals, not
  established facts; boss A/B/C split not assigned in the matrix. The
  helper is consumed by other streams' tests at integration (their tests
  were written standalone, so no retro-fit needed unless they duplicate
  helpers). c05 extends this matrix with landed names (section 2).

### Stream 23, w23, visual QA evidence: DONE, docs only

- Files: docs/qa/visual-rehaul-qa.md (744 lines). No code, no build.
- Content: per-area before/after notes, all 10 areas; QA matrix adapted
  from PDF p.24, Pass/Fail blank (NOT RUN); device checklist, all 20 PERF
  checkpoints, everything IMPLEMENTED_UNVERIFIED; gaps / open decisions:
  48 vs 49 locks OPEN, 5 reference gaps, 6 cache-slot constraint open,
  RTNPC v3 gated on Boss.
- Caveats: "After" entries are contract-specified planned work, not
  verified builds (WRS_BRICK_A search in the w23 copy returns nothing).
  No device measurement. PDF sources S01-S30 not re-fetched.
- Integration: copy as-is (docs-only, no conflicts expected).

### Stream 24, w24, polish pass: DONE, re-verified by e02

- Files: gameplay/polish_kit.h (229 lines),
  tests/polish_kit_tests.cpp (176 lines).
- Content: stall framing, wood slats / panel, brass trim, lantern cap,
  tile seams, contact-shadow discs, combined buildMarketPolishModel
  2088/2200 tris.
- Checks: polish_kit tests: 839 checks passed (e02 re-run; plus CMake
  single-target verification 1/1 passed by w24, CMakeLists.txt restored,
  diff empty).
- Registration: CMake polish_kit_tests, run-polish-kit.cmd, runner
  'polish-kit'. Not applied here; coordinator applies.
- Wiring (coordinator applies): native.cpp drawMarketHall() /
  drawCachedWetHall(), merge the polish model into the hall model in both
  paths + the graphicsMode < 2 branch. Header note: merge it as the hall
  replacement or as the one combined static model for the Market slot,
  not on top of a full separate hall copy.
- Honest note: ModelPart carries RGB only, no alpha, so shadow discs are
  very dark flat cylinders, not true translucent discs; stated in header.
- INTEGRATION DECISION (budget, still open): merged polish (2088) + dry
  hall (684) = about 2772 tris, OVER the 2500 hall+stalls planning target
  in 03-scene-contract.md. Options: accept the overrun, or drop flat
  floor dressing (tile seams 228 + shadow discs 240 = 468) from the merged
  copy to reach about 2304. If the overrun is accepted, the w21 harness
  Market-hall budget assertion must be updated to match. Bench builder is
  standalone, no placement proposed.
- Caveats: no full build, no device check, no grayscale /
  red-green-deficiency check, no bench placement. Pre-existing
  -Wmisleading-indentation warnings in profiler.h / world.h (not w24's).

## 2. Backfill suites landed so far

Only b03, b02, d06, and c03 add ctest suites. Everything else landed in
this section is docs-only or check-only (+0 suites). c02 (market_interior)
has NOT landed: the c02 copy is byte-identical to the e02 base at plan
time (no new files, no diffs). d04 and d05 have empty docs/design/
directories only, nothing landed yet.

### b03 area_dialogue: DONE, re-verified by e02

- Files: gameplay/area_dialogue.h (173 lines, 21 speakers / 63 lines,
  3 speakers x 3 lines x 7 areas), tests/area_dialogue_tests.cpp
  (100 lines).
- Checks: area_dialogue checks=1088 PASS (e02 re-run).
- Registration: CMake area_dialogue_tests, add_test(NAME area_dialogue
  COMMAND area_dialogue_tests), runner 'area_dialogue' next to
  'dialogue'. No wiring exists yet (no NpcChats integration);
  coordinator work.
- Rules honored: walk-up ONLY, no persistence; no roster names reused
  (checked live against kNpcDefs); no whole-word "car"; Southbridge
  lines assert no year.
- Suite math: +1 suite, +1088 checks.

### b02 susano_cinematics (M18): LANDED IN COPY, re-verified by e02, coordinator confirmation pending

- Files changed (diff vs e02 base): gameplay/cinematic.h (SHARED file
  edit, not a new header) + tests/cinematic_tests.cpp +
  tests/regional_cinematic_tests.cpp + NEW tests/susano_cinematics_tests.cpp
  (175 lines). No coordinator log entry yet at plan time; files landed
  2026-11-10 ~11:36 EST, during this plan's verification window.
- Content: registry DATA ONLY. kCinematicDefs 21 to 27, kCameraTimelines
  4 to 6 (susano_reveal, susano_fifth_bowl added). Six Susano beats:
  entrance, four stage-transition beats, defeat beat. No Session code
  triggers them yet. The entrance carries the pre-wiring id
  "susano_entrance" (not "susano_chicken_intro") so regionalIntroDef
  keeps returning null and the fight still starts directly; the wiring
  milestone renames it and updates the Susano suites. The defeat beat is
  tied to the canon victory line, which lives in
  Session::recordSusanoVictory, not in the def.
- Checks (e02 re-run): susano-cinematics: 107 checks ALL GREEN (new
  suite); cinematic tests: 37 checks passed in b02 vs 38 in the e02
  base (net MINUS 1: two Susano-absence assertions replaced by one
  existence assertion); regional-cinematic: 62 checks in both copies
  (file differs only in registry-size assertions and the Susano intro
  wording). Net: +1 suite, +106 checks.
- Registration: NO registration snippet found in the new test file by
  e02 (no add_test / add_executable / runner text in
  susano_cinematics_tests.cpp). Coordinator writes it at integration
  (expected pattern: ctest name susano_cinematics, runner
  'susano-cinematics', following the cinematic_tests pattern; confirm
  against the existing cinematic registration block).
- Integration risk: cinematic.h is a shared file. Land it by applying
  the b02 diff to the integrated cinematic.h, not by wholesale copy
  unless the integrated file is otherwise untouched. Re-run cinematic,
  regional-cinematic, and susano-cinematics after the merge.

### d06 area_dialogue_more: LANDED IN COPY, re-verified by e02, coordinator confirmation pending

- Files: gameplay/area_dialogue_more.h (181 lines),
  tests/area_dialogue_more_tests.cpp (145 lines). Landed during this
  plan's verification window (no diff vs base at 11:36, files present
  on re-check minutes later).
- Content: second walk-up speaker set. Every one of the seven
  roster-less areas has exactly 2 speakers, each roster area (Market,
  Canal, Kelley Square) has exactly 1 walk-up; 10 areas, 17 speakers,
  51 lines total. Walk-up only, no persistence. No speaker reuses a
  roster NPC name (derived from kNpcDefs) or a b03 speaker name.
- Checks: area_dialogue_more checks=2255 PASS (e02 re-run).
- POST-MERGE FIX-UP (stated in the d06 test header): the b03 names in
  d06 are listed, not derived, because b03's header lives in another
  worker copy. After the coordinator merges both headers into one tree,
  replace the list with a derivation over kAreaSpeakers from
  area_dialogue.h so a future b03 rename still guards the collision.
  Do this fix-up in the integrated tree, then re-run both dialogue suites.
- Registration: no snippet in the test header seen by e02; coordinator
  writes it (expected pattern: ctest name area_dialogue_more).
- Suite math: +1 suite, +2255 checks.

### c03 street_connectivity: LANDED IN COPY, re-verified by e02, coordinator confirmation pending

- Files: tests/street_connectivity_tests.cpp (159 lines) +
  tests/run-street-connectivity.cmd. Also present in the c03 copy:
  gameplay/scenes/ (all 9 scene headers), gameplay/polish_kit.h,
  gameplay/street_kit.h, gameplay/vistas.h. Those 12 files are
  BYTE-IDENTICAL to their source copies (canal w08, common w10, kelley
  w09, lake w13, market w07, norwich w15, portland w11, southbridge w12,
  technocopia w14, polish w24, street_kit w19, vistas w16); they are
  staging copies for c03's test, not new work. Do not treat them as
  separate deliveries.
- Content: Historical Worcester M8 cross-street links. Two verified
  links join the chain into loops: Main Street between Kelley Square and
  Worcester Common, and Green Street / Franklin Street between
  Southbridge Street and Portland Street. North / south gates walkable,
  route planning uses them, street text names them; a press at the
  Southbridge north gate travels instead of examining the Totality wall
  1.8 units away. No save-format change. No gameplay source file changed
  in the c03 copy; the test exercises existing code only.
- Checks: street connectivity checks=62 PASS (e02 re-run).
- Registration: no snippet found in the test file by e02; coordinator
  writes it (expected pattern: ctest name street_connectivity).
- Suite math: +1 suite IF the coordinator accepts it as a suite, +62 checks.

### Docs-only / check-only backfills landed (copy as-is, +0 suites)

- b06 performance-profile.md (793 lines, docs only). Re-ran all 9 scene
  suites read-only; counts match the log exactly. Scene-model sum
  19172/25000 (under by 5828); tightest honest combination with vistas +
  disc + polish 22532 (under by 2468). w21 synthetic total 23988 must NOT
  be quoted as the real total. Cache slots 6/6 occupied. Best measured
  14.653 ms mean submission (17759 samples, 301.7 s frozen fixture),
  18.68 ms headroom in that scene only. NEW FLAG carried forward:
  possible Portland Union Station duplication, w11 scene (180 tris) vs
  w16 vistas (144 tris); e01 investigates.
- b07 visual-rehaul-qa-round2.md (1011 lines, docs only).
- b04 shopfront-identities.md (354 lines, 49 shopfronts, 10/10 areas).
  Manifest error to fix at integration: greenhill-03.jpg is cited in
  reference/manifest.md but was NOT present in the reference folder listing.
- b05 engineering-medical-ramen.md (359 lines, PROPOSAL, 19 PROPOSAL /
  OPEN QUESTION markings, 10 open questions, needs Boss's word; medical
  stories were deliberately excluded in the opening pass).
- b08 stockfish15-plan.md (405 lines, design only, needs Boss's word).
- b09 first-slice-implementation-prep.md (745 lines, PREP ONLY, gated;
  builds on w18; Route B fails world.md acceptance criterion 4).
- b10 m15-polish-backlog.md (541 lines, 49 items: P0 0, P1 18, P2 28,
  P3 3). CORRECTION at integration: b10 says the M14 playtest is
  Boss-blocked on the unapproved cfbe49fd merge; the merge IS done
  (dfe87e7e). The real blockers are the home-PC signing key and the
  in-place update decision.
- b11 docs update (4 docs modified). STALE, superseded by d02 below.
- c01 renderer-pipeline-check.md (160 lines) + gameplay/models_w03_check.h
  (202 lines, byte-identical copy of the w03 models.h, check input only).
  Verdict READY FOR INTEGRATION with two follow-ups: (1) render_cost
  hardcodes old player-model sizes; when w03 models.h lands, the 900 /
  3828 assertions fail until updated to 1620 / 6708 (resolved by the d03
  prototype, section 6); (2) atlas texture sampling is live on the GLES
  path but NOT yet on the Vulkan path; textured kit parts render flat
  there, which is the safe fallback, not a break. Do NOT copy
  models_w03_check.h into gameplay/ as a models.h; integration takes the
  w03 models.h, not the c01 copy.
- c04 guide-companion.md (645 lines, docs only, written from the
  coordinator log and material-kit.md).
- c05 visual-test-matrix.md (355 lines, docs only). Extends the w22
  matrix with landed names; states 142 + 19 = 161. Wording slip carried
  forward: "if all 20 land" where 19 new suites is meant (19 suites +
  the render-cost extension). Runner / naming notes: norwich binary
  norwich_scene_tests, ctest norwich_scene_tests (a rename to
  norwich_scene is floated, unconfirmed); atmosphere binary atmosphere,
  ctest atmosphere_tests; polish_kit ctest polish_kit or
  polish_kit_tests, unconfirmed; canal-scene and southbridge-scene both
  claim "after render-cost" in verify-gameplay.ps1; coordinator picks
  their relative order.
- d02 docs correction round 2 (4 docs: boss_catalog.md,
  development_status.md, qa/release-criteria.md, qa/test-matrix.md).
  Corrects b11's stale 157 gate count to 161 and the stale 737,820
  new-checks total to 741,874 (see section 6). Land the d02 versions,
  not the b11 versions.
- d03 render-cost-merged-prototype.cpp (511 lines, docs/visual/, prototype
  only, NOT a test file). The 3-way merge of tests/render_cost_tests.cpp:
  renderer kit harness (2844) + w21 scene section (+282, 3126) + w03
  snippet 5 (+26, 3152). See section 6 for the verified gate.

### Not landed, still running at plan time

- c02 market_interior: nothing in copy (no files, no diffs).
- d04 Medicinal Bowl quest design detail: empty docs/design/ only.
- d05 Stockfish house-engine interface design: empty docs/design/ only.
- b12 checkpoint-1 plan, d01 checkpoint-2 plan: not finished (section 0).
- b01 device verification prep: REFUSED, not re-spawned. Partial
  closure since the refusal: the trial host build on the work PC is now
  recorded as COMPILED 284/284 targets, ctest 141/141 green (pre-renderer
  main, hence 141 not 142), work PC a verified second host-build machine.
  The device-verification runbook itself is still undone; the parent must
  tell Boss this part cannot be helped with.

## 3. What checkpoints 1 and 2 should already have merged

Per the schedule, checkpoint 1 (12:30-14:00) merges streams 1-8 and
checkpoint 2 (14:00-15:30) merges the remaining scenes plus city life,
lighting, and street furniture. Per this task brief, checkpoint 3 covers
streams 17-24. The two scopes overlap at streams 17-20, so treat the
lists below as EXPECTED, and verify each item against the integrated tree
at merge time. Checkpoint 3 does not redo anything already merged.

Checkpoint 1 should already have merged (streams 1-8):

- Streams 1-2 (in-flight renderer agent): UVs on all primitives, ModelPart
  roughness / metalness / textureSlot (7-arg), 256x256 procedural atlas
  (8 tiles), PBR-lite shader + cheap contact AO, material kit
  (material_kit.h 706 lines), render-cost kit harness (2844 checks).
  Full clean host regression 142/142, checksum 2576, per the updated
  memory record. One transient flake (141/142 on an immediate re-run,
  uncaptured test name, green twice after); watch the next regression.
  GLES shader text + atlas GL upload + Vulkan changes are
  IMPLEMENTED_UNVERIFIED (device only).
- Stream 3 (w03): gameplay/models.h rewritten (articulated poses,
  per-player apron colours, facing rotation, dodge crouch, charge lean)
  + player_models_tests.cpp, 144 checks. Shared-file landing: replace
  models.h wholesale. No native.cpp wiring needed. DEPENDENCY: needs the
  in-flight 7-arg ModelPart. This landing is the gate for the d03
  render-cost merge (section 6): the merged render_cost file FAILS
  without it.
- Stream 4 (w04): regional_models_a.h + boss_models_a_tests.cpp,
  468 checks. Wiring merges into the single drawRegionalFight chain.
- Stream 5 (w05): regional_models_b.h + boss_models_b_tests.cpp,
  521 checks. Same merged dispatch.
- Stream 6 (w06): regional_models_c.h + boss_models_c_tests.cpp,
  130 checks. Same merged dispatch. Gate-count note from w06: base is
  142 suites.
- Stream 7 (w07): market_scene.h + market_scene_tests.cpp, 159 checks.
  Market budget tension: shell 1296 + props 480 = 1776; polish merge
  (2088) exceeds the 2500 hall target on its own (section 7).
- Stream 8 (w08): canal_scene.h + canal_scene_tests.cpp, 1909 checks.
  Scene 3368/3500 (132 spare, TIGHT). Overlap decision open: old blue
  strip vs new inlay at (2.4,-2).

Checkpoint 2 should already have merged (streams 9-16, plus city life /
lighting / street kit per the schedule block; see the section 0 tension):

- Stream 9 (w09): kelley_scene.h + kelley_scene_tests.cpp, 932 checks.
  Scene 2576 tris / 208 parts.
- Stream 10 (w10): common_scene.h + common_scene_tests.cpp, 2549 checks.
  Combined 3072 (fountain + City Hall 1068, paths etc. 2004, disc 264).
- Stream 11 (w11): portland_scene.h + portland_scene_tests.cpp,
  529 checks. Total 2136/3000. Union Station duplication flag open
  (w11 180 tris vs w16 vistas 144 tris; e01 investigates).
- Stream 12 (w12): southbridge_scene.h + southbridge_scene_tests.cpp,
  677 checks. Combined 1108/3000. GraphicsMode gate question open
  (section 8).
- Stream 13 (w13): lake_scene.h + lake_scene_tests.cpp, 1521 checks.
  Combined 1120/2300. Lake-first drawDistrict ordering (section 7).
- Stream 14 (w14): technocopia_scene.h + technocopia_scene_tests.cpp,
  429 checks. NOTE: the schedule lists Technocopia in the checkpoint-3
  block. If checkpoint 2 did not merge it, pick it up in checkpoint 3.
- Stream 15 (w15): norwich_scene.h + norwich_scene_tests.cpp,
  135 checks. Same pickup note as w14. Cached draw variant unwritten
  (coordinator writes it, section 7).
- Stream 16 (w16): vistas.h + vistas_tests.cpp, 421 checks. Same pickup
  note as w14. DEPENDENCY: vistas.h includes procedural_textures.h from
  streams 1-2; confirm that header is in the integrated tree or the
  compile fails.
- Streams 17-20 IF checkpoint 2 merged them per the schedule block
  (pedestrians, NPC prep, street kit, atmosphere): skip them in
  checkpoint 3 and verify only that their registration and wiring landed.
  If checkpoint 2 did not merge them, they are checkpoint-3 items in
  section 5.
- Backfills checkpoint 2 may already hold: b03 area_dialogue (if the
  coordinator landed it early), b04 / b05 / b08 / b09 / b10 / b11 docs.
  Verify, do not re-copy blindly; d02 supersedes b11.

## 4. Checkpoint-3 merge order

Order matters: helpers first, independent headers next, the render-cost
merge last among code (it gates on w03), docs last. Skip any item already
merged by checkpoints 1 or 2 (section 3).

1. w22 test utilities: copy tests/visual_test_util.h +
   tests/visual_test_util_tests.cpp + docs/visual-test-matrix.md; apply
   the CMake / runner / .cmd registration. No wiring. No conflicts.
2. w19 street kit: copy gameplay/street_kit.h + tests/street_kit_tests.cpp;
   apply registration (note the -I . and -I gameplay include paths).
   No wiring. Scene streams consume it at integration; no retro-fit.
3. w17 pedestrians: copy gameplay/pedestrians.h +
   tests/pedestrians_tests.cpp; apply registration; apply the session.h
   + native.cpp wiring in section 7. Verify no save-format change
   (transient only).
4. w20 atmosphere: copy gameplay/atmosphere.h + tests/atmosphere_tests.cpp;
   apply registration; apply the native.cpp per-frame wiring in
   section 7. Copy docs/atmosphere-shader-unlanded.patch as a reference
   document; DO NOT apply the patch. Hand it to stream 1 for shader
   review; the Vulkan plumbing decision is stream 1's.
5. w24 polish: copy gameplay/polish_kit.h + tests/polish_kit_tests.cpp;
   apply registration. HOLD the native.cpp wiring until the Market hall
   merge decision in section 7 is made (2772 vs 2500); wire the decided
   variant only.
6. w18 + w23 docs: copy docs/world-first-slice-design.md (DO NOT land the
   patch) and docs/qa/visual-rehaul-qa.md as-is.
7. w21 + d03 render-cost merge (LAST code merge): land the merged
   tests/render_cost_tests.cpp from the d03 prototype (511 lines), which
   is the w21 file plus the w03 snippet 5. GATE: w03 gameplay/models.h
   must already be in the integrated tree (checkpoint 1). Copy
   docs/visual/render-budgets.md. Confirm the base registration lines
   survive. Update docs/visual/material-kit.md:192 from 2844 to 3152.
   Then run the merged suite: expect 3152 checks, exit 0.
8. Backfill suites, in this order: b03 area_dialogue (copy both files,
   apply registration); d06 area_dialogue_more (copy both files, apply
   registration, then do the post-merge name-derivation fix-up and
   re-run both dialogue suites); b02 susano_cinematics (apply the
   cinematic.h diff, copy the three test files, write the registration,
   re-run cinematic + regional-cinematic + susano-cinematics); c03
   street_connectivity (copy the test + .cmd, write the registration;
   do NOT copy c03's 12 staging headers as deliveries, they are
   byte-identical to their sources).
9. Docs round: d02 corrected docs (4 files, supersede b11); b06
   performance-profile.md; b07 qa-round2.md; c04 guide-companion.md;
   c05 extended matrix; c01 renderer-pipeline-check.md (do NOT copy
   models_w03_check.h into gameplay/); b04, b05, b08, b09, b10 docs
   (apply the b10 M14 blocker correction and the b04 greenhill-03.jpg
   manifest fix at integration).
10. Pickup if still unmerged: w14 Technocopia, w15 Norwich (write the
    cached draw variant first), w16 vistas (confirm
    procedural_textures.h present). See section 3.
11. Targeted regression on the merged tree (staggered; VM is small, no
    simultaneous full clean builds). Then the work-PC host build per the
    e03 consolidated procedure. The full clean regression and Android
    build belong to the 17:00-18:00 final window, not to checkpoint 3.

## 5. Consolidated ctest total

Base gate verified by e02: 142 add_test lines in the e02 copy of
CMakeLists.txt; tools/build-and-test.sh says ALL 142 ctest suites.

- Original streams: 19 new suites (all except w18 docs-only, w21
  extends-existing, w23 docs-only). 142 + 19 = 161. (d02 corrected
  b11's stale 157; d02's table lists all 19 with counts.)
- Third-wave suites inside that 19: w17 pedestrians, w19 street_kit_tests,
  w20 atmosphere_tests, w22 visual_test_util_tests, w24 polish_kit_tests
  = 5. Checkpoint 3 adds no further original-stream suites.
- Backfill suites landed by plan time: b03 area_dialogue (+1) = 162;
  b02 susano_cinematics (+1) = 163; d06 area_dialogue_more (+1) = 164;
  c03 street_connectivity (+1, if accepted as a suite) = 165.
- c02 market_interior: +0 (not landed). d04, d05: +0. All docs-only
  backfills: +0.
- EXPECTED CHECKPOINT-3 GATE TOTAL: 164 ctest suites, or 165 if
  street_connectivity is accepted as a suite. If c03 is held back, 164.

New-checks totals (base grand total not recomputed here; the full
regression at 17:00-18:00 reports it):

- 19 new original suites: 741,592 checks (sum of the d02 table, verified
  by e02 arithmetic; pedestrians 720,354 dominates).
- Render-cost extension: +282 (2844 to 3126) = 741,874.
- Backfills: b03 +1088 = 742,962; b02 net +106 (107 new suite minus 1
  cinematic delta; regional +0) = 743,068; d06 +2255 = 745,323;
  c03 +62 = 745,385.
- Render-cost merged file (d03 prototype + w03 snippet 5): 3152 checks,
  +26 over the w21 file. With the merged file landed, the new-checks
  total is 745,411.
- EXPECTED NEW-CHECKS TOTAL AT CHECKPOINT 3: 745,385 with the w21
  render-cost file, or 745,411 with the d03 merged render-cost file.
  (d02's 742,962 figure already includes b03; do not add b03 twice.)

## 6. The render-cost merge, verified both directions by e02

- The d03 prototype (docs/visual/render-cost-merged-prototype.cpp,
  511 lines) is the w21 file plus w03 snippet 5: maxPlayerVerts is the
  max over all four players (1620 vertices), worstDynamic 6708,
  +26 checks from the flat-path per-part loops on the new player models.
  Total 3152 checks. It is the w21 file plus the w03 snippet, nothing
  else changed; no helpers or tests duplicated.
- e02 VERIFIED: compiled against the w03 header tree, the prototype
  passes 3152 checks, exit 0. Compiled in the d03 copy (old
  buildPlayerModel), it aborts at the 1620 assertion, exit 1.
  The prototype's own header states this landing gate; e02 confirms it.
- Consequence: land w03 gameplay/models.h (checkpoint 1) BEFORE the
  merged render_cost_tests.cpp. If checkpoint 1 did not land w03, the
  merged suite fails and checkpoint 3 must either land w03 first or
  defer the render-cost merge to the final window.
- Also update docs/visual/material-kit.md:192: it says 2844 checks; the
  correct count after the merge is 3152 (3126 for the w21 file alone).

## 7. Remaining wiring

### session.h pedestrian fields (w17)

- session.h gains the pedestrians.h include, a PedestrianCrowd
  pedestrians field, and pedestrianDay tracking fields. Step once per
  tick in the exploring branch after npcs.step; rebuild with
  makePedestrianCrowd(world.area, clock.day) on area entry and when the
  day changes. Draw in drawDistrict with buildPedestrianCrowdModel
  through drawModel before the player-walker loop, tick source
  session.clock.minuteOfDay*60+session.clock.tickInMinute. No
  save-format change (transient, never saved). The draw snippet was not
  compiled on host; it needs the Android / GLES toolchain or the work-PC
  host build to confirm.

### gfx.h atmosphere storage (w20)

- See section 1, stream 20, for the patch contents and the log-vs-patch
  mismatch. In short: the patch adds Locations fields
  (atmosphereTint, atmosphereBrightness, fogColour) and uniforms()
  plumbing with neutral midday defaults; native.cpp must supply
  per-frame values from computeAtmosphere() once per frame after
  gpu.indoor is set. The coordinator log also mentions a per-frame call
  "after gpu.camera line"; the patch says "after gpu.indoor is set".
  Reconcile the two anchor wordings at merge time; they may be the same
  call site. No GpuScene storage fields exist in the patch. The shader
  change is stream 1's to apply and review; the Vulkan push-constant
  decision is stream 1's. game.frag unchanged by design.

### drawRegionalFight merged dispatch (w04 + w05 + w06)

- Merge the three wiring snippets into ONE dispatch chain in
  drawRegionalFight: std::get_if per encounter type (w04: KettleWarden,
  Census Hen, Glassbeak, Rail Conductor, Brine Matriarch; w05: Chalk Comb,
  Lattice Bantam, Blizzard Broody, Orchard Hen, Chimney Rooster; w06:
  Bellringer, Archivist Chick, Broth Broker, Lantern Fowl, Chashu Emperor,
  Tonkotsu Titan, Truffle Tyrant), a single drewModel flag, a single
  fallback generic box (which still serves the Golden rematch and any
  unmodeled boss). Keep the state ring + health bar. Each snippet was
  type-checked in isolation only; the merged chain has never been compiled
  inside native.cpp. This merged dispatch is checkpoint-1 scope in
  principle (boss groups A/B/C are streams 4-6); if checkpoint 1 did not
  land it, checkpoint 3 must not assume it exists.

### Market hall polish merge decision (w24 + w07)

- Merge buildMarketPolishModel into the hall model in drawMarketHall()
  and drawCachedWetHall(), plus the graphicsMode < 2 branch, as the hall
  replacement or the one combined static model for the Market slot, not
  on top of a full separate hall copy.
- DECISION STILL OPEN: merged polish (2088) + dry hall (684) = about
  2772 tris vs the 2500 hall+stalls planning target. Accept the overrun
  (then update the w21 harness Market-hall budget assertion), or drop
  flat floor dressing (tile seams 228 + shadow discs 240 = 468) to reach
  about 2304. The w07 shell (1296) + props (480) = 1776 sits alongside
  this; b06 records Market 1776/3300 for the scene alone.
- Shadow discs are very dark flat cylinders (RGB only, no alpha), not
  true translucent discs; the decision should note that dropping them
  costs little visually.

### Merged drawDistrict dispatch (coordinator design, carried forward)

- Lake-first ordering (w13): the lake branch goes FIRST, immediately
  after the two ground boxes and before the Market if, so the generic
  non-Market else branch (blue canal trace, Kelley marker, Copper Spoon
  table) does NOT run on the lake. This ordering interacts with every
  other scene's wiring (Canal / Portland gate inside the else branch).
- Norwich cached variant: w15's snippet uses per-frame drawModel, NOT
  the cached slot-0 variant. The coordinator writes the cached variant
  at integration following the Canal / Portland pattern, and verifies
  slot-0 revision safety (read gfx.h cached() + material_kit.h slot
  scheme). Facade-boundary exemption to confirm: south wall at z about
  4.8 is 1.65 plan units from the machine shop trigger (3,3); wall is
  outside walk bounds per DistrictWorld::buildingZ and matches the kit
  reference layout. Wall has no interact so it cannot swallow the trigger.
- Southbridge: the w12 call site has NO graphicsMode >= 2 gate (unlike
  Canal / Portland / Lake, which fall back to drawModel below mode 2).
  Verify the cached path is valid in all graphics modes or add the
  fallback at integration. Generic district dressing still draws in
  Southbridge; removing it is a cross-area decision for the merged
  dispatch.

## 8. Open conflicts carried forward

1. render_cost_tests.cpp 3-way merge: resolved in prototype form by d03
   (section 6), gated on w03 models.h landing first. Count update to
   material-kit.md:192 (2844 to 3152) rides with it.
2. Cache-slot scheme: material_kit.h header comment states the scheme as
   decided (one combined model per area swapped into slot 0 outside
   Market, merged into hall in Market) while the harness treats it OPEN
   per 03-scene-contract.md. Coordinator decision needed. All 6 slots
   are occupied (0 counter, 1 wet hall, 2-5 players); no free slot for
   a per-area facade cache.
3. Market hall polish 2772 vs 2500 (section 7).
4. Portland Union Station duplication: w11 scene 180 tris vs w16 vistas
   144 tris. e01 investigates; do not merge both blindly.
5. Lake-first drawDistrict ordering vs other scenes' else-branch gating
   (section 7).
6. Norwich cached variant unwritten; slot-0 revision safety unverified.
7. Southbridge graphicsMode gate missing; generic dressing decision open.
8. Canal overlap: old blue paving strip and new inlay cross at (2.4,-2)
   at slightly different heights; review before landing. Inlay passes
   through trigger centres at z=-2 by design (flat paving, max height
   0.05, exempt from bounds audit like existing blue paving).
9. 48 vs 49 canal locks: UNRESOLVED. No lock count appears in any scene
   or test (w08 grep-verified: no 49, no standalone 48). Leave the count
   out; Boss decides.
10. w18 patch DO NOT LAND (RTNPC v3 gated on Boss). b09 notes Route B
    fails world.md acceptance criterion 4, and the RTNPCMEM v2 migration
    makes the save change bigger than first assumed.
11. w20 atmosphere patch unlanded; stream 1 review + Vulkan plumbing
    undecided. Telegraph-untinted design is deliberate (section 1).
12. c01 Vulkan gap: atlas sampling not live on the Vulkan path (flat
    fallback, safe, not a break).
13. ctest / binary / runner naming inconsistencies to settle at
    integration: atmosphere binary is atmosphere, ctest atmosphere_tests;
    polish_kit ctest polish_kit or polish_kit_tests unconfirmed;
    norwich rename floated (norwich_scene_tests to norwich_scene)
    unconfirmed; market_scene, player_models, kelley_scene,
    common_scene, technocopia_scene runners "to confirm at integration"
    (d02); canal-scene and southbridge-scene both claim "after
    render-cost" in verify-gameplay.ps1.
14. b04 manifest error: greenhill-03.jpg cited but missing from the
    reference folder listing.
15. b10 M14 blocker misstatement (section 2); correct at integration.
16. b01 refusal: device-verification runbook undone; trial-build status
    now partially closed by the recorded 284/284 + 141/141 work-PC result.
17. Schedule-vs-brief scope tension for checkpoints 2 and 3 (section 0).
18. d06 post-merge fix-up: replace the listed b03 names with a derivation
    over kAreaSpeakers, then re-run both dialogue suites.
19. b02 susano data is pre-wiring only (id susano_entrance); the wiring
    milestone renames it to susano_chicken_intro. No Session trigger yet.
20. No device check exists for ANY third-wave or backfill item. Every
    device status is IMPLEMENTED_UNVERIFIED. The Pixel work stays Boss's
    hand; no install without his word.

## 9. Mismatches found (e02 verification vs log / docs)

1. w17 pedestrians.h is 307 lines; the log says "~340 lines". Content
   verified (cap 4, 8 looks, clearance rules); the line count was an
   approximation. No functional impact.
2. b02 cinematic_tests is 37 checks in the b02 copy vs 38 in base
   (net -1). The log had no b02 entry (b02 was still running), so this
   is new information, not a log error. Net b02 checks are +106, not +107.
3. d03 prototype FAILS (exit 1) in its own copy and PASSES (3152, exit 0)
   only with w03 headers. e02 re-verified both directions. The prototype
   header documents this honestly; the failure is the documented landing
   gate, not a defect in the prototype.
4. c05 matrix wording: "if all 20 land" where 19 new suites is meant.
5. Log vs patch: the log's "gfx.h GpuScene storage" for w20 is not in the
   patch as read (Locations + uniforms only, section 1). Reconcile at merge.
6. c03's 12 staging headers are byte-identical copies, not deliveries.
   Only street_connectivity_tests.cpp + run-street-connectivity.cmd are
   new c03 content.
7. d06, c05, d03, and b02 landed AFTER the coordinator log's last entry
   (wave 4 spawn, ~11:37 EST). Their contents above come from direct
   file verification by e02, not from the log.
8. b11's 157 suites / 737,820 checks are stale (it read the log before
   w03, w09, w10, w14 were logged). d02 corrected to 161 / 741,874.
   Do not quote b11's numbers.
9. w22's matrix lists the other suites as naming proposals, not facts;
   c05's extension lists landed names. The d02 table (section 5) is the
   authoritative suite list for the gate count.

## 10. Caveats

- b12 and d01 plans unfinished at plan time: sections 3 and 4 are
  EXPECTED contents, not confirmed merges. The coordinator must confirm
  against the integrated tree and the b12/d01 plans when they land.
- b02, d06, c03, c05, d03 landed during this plan's verification window
  and have no coordinator log entry yet. Their "landed" status here means
  "files present in the worker copy and green on e02 re-run", not
  "coordinator-confirmed".
- All check counts above are targeted host g++ builds, not ctest runs and
  not the full regression. No suite has run through ctest or on a device.
  Registration snippets were verified as text only; no .cmd file was
  executed (Windows-only) and no CMake edit was applied by any worker.
- The VM is small (1.5 shared CPUs, 6 GB RAM). The pedestrians re-run
  (720,354 checks) alone took seconds, but a full clean build must stay
  staggered per the schedule.
- Shared /tmp is racy across workers (w06 already observed another
  worker overwriting /tmp/wiring_check.cpp). e02 used /tmp/e02_* names
  for all binaries and logs in this task.
- No em dashes in this file. No files outside ~/workspace/ramen-time-workers/e02
  were edited by e02. No commit, no push, no work-PC or Pixel contact.
