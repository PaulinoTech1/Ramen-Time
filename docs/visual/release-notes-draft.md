# Visual re-haul release notes

## DRAFT - NOT FOR PUBLICATION - DO NOT SHIP AS WRITTEN

Status: draft for the coordinator and Boss only, written 2026-11-10 ~11:45 EST
from the coordinator log (`~/workspace/ramen-time-workers/coordinator-log.md`)
and the corrected docs in the d02 worker copy (docs correction round 2).
Base: main HEAD 10db7c0f.

Nothing in this draft is decided unless it says so. Nothing in it has been
integrated, run as a full regression, built for Android as one tree, or run
on the Pixel. Every new visual item is IMPLEMENTED_UNVERIFIED on device
until a device run says otherwise. This file is a draft, not a published
release note, and it must be re-checked against the integrated tree before
any push or install.

Scope of this snapshot: streams 1-24 (w03-w24 plus the in-flight renderer
work, streams 1-2) and backfill results logged up to ~11:42 EST 2026-11-10.
Workers still running at that time (b02, b12, c02, c03, c05, d01, d03, d04,
d05, d06, e01, e02, e03) are NOT covered here. Their results, if landed,
change the gate count and the open-decision list below.

## What this release is

A graphics-only re-haul of Ramen Time. No gameplay changes. No sprinting;
movement stays walking plus dodging, with the eventual scooter unchanged.
The fixed oblique vantage point in native.cpp (no view matrix, CameraFrame
tilt .8/.55) is untouched. The target is stylized but faithful Worcester:
correct layout, shapes, palettes, and landmarks over photoreal detail.

Why it exists: the Sprint A audit found all 8 outdoor areas geometrically
identical (drawDistrict made 28 box() calls and zero drawModel calls) and
18 of 19 bosses the same amber/red box (only Golden Chicken had a real
model). AmbientPedestrian was designed but never stepped or drawn. This
re-haul replaces the boxes with real models, real scenes, real player
models, pedestrians, vistas, lighting, and a renderer that can carry them.

What does NOT change: gameplay systems, story, quests, bosses' mechanics,
save format (except the RTNPC v3 proposal, which is gated and NOT landed;
see open decision D2), and the fixed camera.

## What lands

### Renderer upgrade and material kit (streams 1-2, in-flight renderer agent)

- UVs on all primitives in mesh.h.
- ModelPart upgraded to a 7-field aggregate: mesh, RGB, roughness 0.85,
  metalness 0, textureSlot -1. This is the form w03 player models depend on.
- 256x256 procedural atlas (8 tiles) in procedural_textures.h.
- PBR-lite shader plus cheap contact AO; game.vert takes UV (location 5)
  and material (location 6).
- Material kit: 33 builders, reference-driven, in gameplay/material_kit.h
  (706 lines).
- Render-cost harness in tests/render_cost_tests.cpp: 2844 checks at the
  renderer landing, later extended to 3126 by stream 21 (see below).
- Host regression at renderer landing: full clean run 142/142, checksum
  2576. One transient flake was seen on an immediate re-run (141/142,
  uncaptured test name, green twice after). Watch the next regression.
- GLES shader text, atlas GL upload, and Vulkan changes are
  IMPLEMENTED_UNVERIFIED (device only). No device render has been checked.

### Player models (stream 3, w03)

- gameplay/models.h rewritten: buildPlayerModel is now articulated, with
  walk/idle/dodge/charge poses, per-player secondary apron colours, facing
  rotation, dodge crouch, and charge lean. Living models are 14-17 parts
  (June 14, Theo 15, Wren 16, Sol 17); max-status 1620 vertices; worst
  dynamic flush 6708, under the 8190 scratch bound. All parts use
  textureSlot -1 (flat path).
- tests/player_models_tests.cpp: 144 checks passed (targeted host g++ build,
  coordinator re-verified).
- No native.cpp wiring is needed; buildPlayerModel is already called.
- Landing is bigger than models.h: w03 breaks three existing suites and
  requires 5 snippets (see open decision D11 and Known issues). No idle
  breathing (no shader carrier) and no attack pose (no Player attack state).
  Vulkan game.vert has no resident-actor path; out of scope.

### Boss models, groups A, B, C (streams 4-6, w04-w06)

All 17 regional and pig bosses get real models. Golden Chicken keeps its
M8 model. Susano still draws the generic box.

- Group A (468 checks): Kettle Warden 24 parts, Census Hen 26, Glassbeak 22,
  Rail Conductor 25, Brine Matriarch 27. Per-model part budget 28. Each has
  head, eyes, beak, feet, and a telegraph wind-up pose, with distinct
  signature colours. One real bug found and fixed during verification
  (Rail flag pole 2.8 tall, changed to cylinder).
- Group B (521 checks): Chalk Comb 21, Lattice Bantam 23, Blizzard Broody
  19, Orchard Hen 20, Chimney Rooster 22. Part budget 24. Two real bugs
  found and fixed (boxMesh half-size vs full-size: Lattice bars 3.72 to
  0.93, Chalk ruler 1.8 to 0.7).
- Group C (130 checks): Bellringer 12, Archivist Chick 14, Broth Broker 13,
  Lantern Fowl 12, Chashu Emperor 21, Tonkotsu Titan 16, Truffle Tyrant 14.
  Part budget 24, 2000 tris each. Telegraph poses: bell swings, Lantern
  pupil widens 0.09 to 0.16. Pig bosses confirmed from the registry:
  Chashu Emperor, Tonkotsu Titan, Truffle Tyrant.
- Wiring for all three groups is one merged drawRegionalFight dispatch
  chain (std::get_if per encounter type, single drewModel flag, single
  fallback generic box for other bosses including the Golden rematch).
  The snippets are specified, not landed or compiled inside native.cpp.

### Area scenes: 9 scenes covering all 10 areas

| Scene | Stream | Checks | Size vs budget |
|---|---|---|---|
| Market (hall shell + 5 stalls, counter props) | w07 | 159 | shell 1296, props 480, total 1776 |
| Canal | w08 | 1909 | combined 3368/3500 (132 spare, TIGHT); micro-props 356/400 |
| Kelley Square | w09 | 932 | 2576 tris / 208 parts total; three-decker 216/300; shopfronts 1888/2000 (112 spare) |
| Common | w10 | 2549 | fountain + City Hall 1068/1200; paths + monuments + trees 2004/2500; Convergence disc 264/400; combined 3072/4100 |
| Portland Street | w11 | 529 | printers 1656/2000; station 180/400; dressing 300/600; total 2136/3000 |
| Southbridge Street | w12 | 677 | 1108/3000; 90 parts |
| Quinsigamond Lake | w13 | 1521 | water 168/1000; bank 700/800 (100 spare); brine 252/500; combined 1120/2300 |
| Technocopia (lobby + floor 6) | w14 | 429 | lobby 612/1800, props 132/300; floor 6 high 1472/3000, low 852 |
| Norwich Street | w15 | 135 | 1800 tris with film stand / 1764 without, under 2000 |

Scene notes:

- Market (w07): hall shell plus 5 stalls, counter props merged into the
  counter cache slot (no new slot). No tall south wall, no solid roof slab
  (fixed oblique camera). Sightlines checked.
- Canal (w08): 2 industrial facades north, storefront south, blue stone
  inlay at z=-2, pressure-house and lab dressing, 8 micro-prop kinds in 13
  placements. Provenance recorded in the header.
- Kelley (w09): peanut floor kit, shopfronts, three-decker. Sign gantry
  posts sit 0.34 from the north gate plate (0.04 margin). Stuggle Brother
  straight-line walks can cross low island wall edges visually (visual-only
  note; no prop collision exists in the game).
- Common (w10): fountain and City Hall, paths, monuments, trees,
  Convergence disc gated on convergenceAvailable(...) or
  session.convergence.complete.
- Portland (w11): Printers Building, 7 stories, 42 steel-sash windows in
  3 module variants (14/14/14), loading bay, Technocopia entrance at
  44 Portland St, Union Station vista silhouette (pale terra-cotta, 5 wide,
  pediment, twin towers, colonnade), ledger office and rail platform
  dressing. See open decision D10 for the Union Station duplication.
- Southbridge (w12): Miss Ramen plus lunch car 432 tris, Totality wall
  plus neon tower plus original geometric mural 316, Hurricane Betty's
  opaque/understated 204, chimneyworks 132. No trademarked George's
  wording or exact sign graphics (coloured bars and panels only). No year
  asserted (reference photos disagree). Mural rights tracked as an asset
  field (OriginalPlaceholder).
- Lake (w13): water in 4 depth-fade strips plus 5 ripple strips plus shore
  shelf, bank with gravel/timber/stones/reeds/buoys/opposite shore at
  z about 7.2, brine deck in the south-east corner. Water animation is UV
  offset only via lakeWaterStripOffset(tick), periodic over 500 ticks.
  No planar reflection, no GPU readback.
- Technocopia (w14): lobby and floor 6, 5 stations (electronics 144,
  fabrication 132, cooling 144, broth 320, notebook 180, each under 800).
  No Technocopia floor 6 interior photo existed; the interior is authored.
  Palette from Portland reference photos. See open decision D12: no station
  coordinate exists in world.h or technocopia.h, so w14 froze bench
  centres (x -6, -3, 0, 3, 6 at z=-3).
- Norwich (w15): 2 kit brick facades, stone band, service doors,
  fire-escape suggestion, wall lights, mail/notice slots, basement wells,
  sidewalk/curb seams, diagonal drainage, patched trench, sunlit band,
  alley threshold at the closed west end, AAS placard on a pedestal
  (true 185 Salisbury Street), optional film stand ("Temporary production
  notice, 2024 / Dead City ... struck. No set dressing remains; this is a
  normal street."). No subway, barricade, or NY signage. No Norwich photo
  of its own existed.

### Vistas (stream 16, w16)

- gameplay/vistas.h: 6 distant markers, background-only, walkable=false,
  trigger=false: Bancroft Tower, Mechanics Hall, Union Station, Elm Park,
  Green Hill Park, AAS. Total 1008 tris (Common 468, Portland 144,
  Market 276, Norwich 120).
- tests/vistas_tests.cpp: 421 checks passed.
- Provenance per vista recorded in vistas.h from the reference manifest.
- Wiring snippet specified (buildAreaVistaModel plus drawModel after the
  Market/non-Market if/else, before the details loop), not landed.
- Depends on procedural_textures.h from the in-flight renderer work; see
  open decision D14.

### Pedestrians (stream 17, w17)

- gameplay/pedestrians.h: PedestrianCrowd, step/draw, cap 4 per outdoor
  area, 0 in Technocopia interiors, 8 distinct looks via seeded shuffle,
  deterministic from (area, day), transient, never saved.
- tests/pedestrians_tests.cpp: 720354 checks passed, including a 2000-tick
  clearance sweep in all 8 outdoor areas.
- Clearance: lane |z| < 1.2 clear; sidewalk bands z [-2.8,-2.0] and
  [2.0,2.8]; 2.0 from all 38 keep-out spots (boss/landmark triggers plus
  roster NPC talk spots); 1.3 from gate centres; outside central circle
  r=1.5; out of the Market counter zone z < -2.9. A refused step picks a
  new same-band waypoint.
- Deliberate deviation, flagged by the worker: the crowd does NOT call
  AmbientPedestrian::step(). stepPedestrian reimplements the same
  pause/speed behaviour with clearance checks. The struct and generator
  are unchanged; no worcester_npcs.h change is needed. This is a design
  decision the coordinator should confirm, not a silent change.
- Wiring: session.h gains PedestrianCrowd pedestrians plus pedestrianDay
  fields, stepped in the exploring branch after npcs.step (rebuild on
  area/day change); native.cpp draws the crowd model before the
  player-walker loop. Session wiring was temp-patched and syntax-checked
  (-fsyntax-only SYNTAX_OK) then reverted; it is not landed. The session.h
  edit adds fields but no save-format change (transient, never saved).

### Street kit (stream 19, w19)

- gameplay/street_kit.h: 15 builders (post/hanging lanterns, market and
  shopfront awnings, blade/wall signs with abstract pale-bar lettering
  only, benches, planters, crosswalk strips, bollards, utility pole base).
  Demo 956/1100 tris.
- tests/street_kit_tests.cpp: 485 checks passed.
- Placement helper for scene streams: streetValidatePlacement() plus
  streetPropRadius() plus streetFacadeOutsideWalkBounds(). Rules: radius
  2.0 plus prop radius from triggers, 0.3 plus prop radius from gates,
  2.4 lane clear, walk bounds. No area trigger list is hardcoded.
- Name collision found and fixed: buildBladeSign already exists in
  material_kit.h:452, so the kit uses buildStreetBladeSign and
  buildStreetBladeSignTall. No integration action needed.
- Awnings dip up to 0.3 below their mount origin; place at y >= 1.1.

### Atmosphere and lighting (stream 20, w20)

- gameplay/atmosphere.h: time-of-day tint (9 keyframes over minuteOfDay),
  wet sheen, rain params, fog, contrast; computeAtmosphere() runs once
  per frame.
- tests/atmosphere_tests.cpp: 9339 checks passed.
- Key design finding: telegraph rings stay UNTINTED (legacy box path)
  while the ground is tinted. Tinting both dropped red contrast to 1.28
  at 00:00; the shipped path keeps night red contrast above 3.5. Tests
  assert the shipped path every minute.
- Shader patch docs/atmosphere-shader-unlanded.patch is UNLANDED and for
  stream 1: uniforms atmosphereTint/Brightness/fogColour in gfx.h plus
  game.vert lit-model path only. Legacy box/telegraph/rain and
  contact-shadow discs are unchanged; game.frag is unchanged. Vulkan
  push-constant plumbing is stream 1's decision. See open decision D13.

### Render-cost harness and performance budgets (stream 21, w21)

- tests/render_cost_tests.cpp extended with a self-contained scene/model
  section; the kit harness section is untouched. Checks: 2844 to 3126
  (+282).
- docs/visual/render-budgets.md: all budgets, frame budget, host vs
  device, PERF-01..20, open cache-slot decision.
- Harness: 23 per-slot budgets plus 10 per-area caps (sum 30500, total
  binds at 25000); synthetic area total 23988 under 25000; floor 6 and
  Southbridge sub-budget sums exceed area totals (area total binds);
  cache slots 6/6 occupied (counter 0, hall 1, players 2-5), facade swap
  decision open; worst dynamic flush 7392 verts inside the 8190 scratch.
- Real scene totals from b06 (not the synthetic total): scene-model sum
  19172/25000 (under by 5828); tightest honest combination with vistas,
  disc, and polish is 22532 (under by 2468). The w21 synthetic total
  23988 must NOT be quoted as the real total. Kit area models (12652) are
  an alternative accounting, not additive.
- Frame budget, host only: best measured 14.653 ms mean submission
  (17759 samples, 301.7 s frozen fixture), 18.68 ms headroom in that scene
  only. GPU time is unavailable. No new scene has any device run.
  Cold-start hitch 848.8 ms max first-use on record.
- Registration already exists in the base snapshot; nothing new to land
  for this suite, but the coordinator must confirm the lines survive
  integration.

### Shared test utilities and test matrix (stream 22, w22)

- tests/visual_test_util.h: header-only helpers (modelTriangles,
  sameModel, assertModelWithinBudget, assertNoPropInTrigger,
  assertClearOfGates, assertDistinctPalettes, assertDeterministic;
  kTriggerRadius, kGateClearance, kMinLaneWidth).
- tests/visual_test_util_tests.cpp: 51 checks passed.
- docs/visual-test-matrix.md: 18 visual suites with coverage, budget
  source, and registration status. Other suite names in that matrix are
  naming proposals, not established facts; the boss A/B/C split is not
  assigned in it.
- Registration snippet specified (CMake, runner visual-test-util,
  run-visual-test-util.cmd following the run-visuals.cmd pattern, not run
  on Windows). The helper is consumed by other streams' tests at
  integration; their tests were written standalone, so no retro-fit is
  needed unless they duplicate helpers.

### Visual QA evidence (stream 23, w23)

- docs/qa/visual-rehaul-qa.md, 744 lines, docs only, no code, no build.
- Per-area before/after notes for all 10 areas; QA matrix adapted from
  PDF p.24 with Pass/Fail blank (NOT RUN); device checklist with all 20
  PERF checkpoints, everything IMPLEMENTED_UNVERIFIED.
- Caveat: the "after" entries are contract-specified planned work, not
  verified builds. No device measurement. PDF sources S01-S30 were not
  re-fetched.
- Gaps and open decisions recorded: 48 vs 49 locks open, 5 reference
  gaps, 6 cache-slot constraint open, RTNPC v3 gated on Boss.

### Polish pass (stream 24, w24)

- gameplay/polish_kit.h: stall framing, wood slats/panel, brass trim,
  lantern cap, tile seams, contact-shadow discs, combined
  buildMarketPolishModel 2088/2200 tris.
- tests/polish_kit_tests.cpp: 839 checks passed (plus a CMake
  single-target verification 1/1 passed, then CMakeLists.txt restored
  with an empty diff).
- Honest note: ModelPart carries RGB only, no alpha, so shadow discs are
  very dark flat cylinders, not true translucent discs. Stated in the
  header.
- Wiring snippet specified (merge the polish model into the hall model in
  both drawMarketHall/drawCachedWetHall paths plus the graphicsMode < 2
  branch), not landed.
- Budget conflict: merged polish (2088) plus dry hall (684) is about 2772
  tris, OVER the 2500 hall+stalls planning target. See open decision D4.
  The bench builder is standalone; no placement is proposed.

### Backfill work that also lands (logged up to ~11:42 EST)

- b03 city-life dialogue: gameplay/area_dialogue.h (21 speakers, 63 lines,
  3 speakers x 3 lines x 7 areas) plus tests/area_dialogue_tests.cpp,
  1088 checks passed. Walk-up ONLY, no persistence (stated in the header
  and the report). No roster names reused (checked live against kNpcDefs).
  No whole-word "car". Southbridge lines assert no year. No wiring exists
  yet (no NpcChats integration); that is coordinator work. If landed, this
  is a 20th new suite and the gate total becomes 162.
- b04 shopfront identities: docs/visual/shopfront-identities.md, 354
  lines, 49 shopfronts, 10/10 areas, 4-5 ambient details per area.
  Docs only. All sign wording is original, no trademark verbatim,
  stand-ins marked Fictional, no cars, no lock count, no year for the
  lunch car or neon. Reference gap found: greenhill-03.jpg is cited in
  reference/manifest.md but was NOT present in the reference folder
  listing. Manifest error to fix at integration (see open item A5).
- b05 engineering/medical ramen design: docs/design/engineering-medical-
  ramen.md, 359 lines, PROPOSAL with 19 PROPOSAL/OPEN QUESTION markings
  and 10 open questions. Key finding: NO engineering/medical ramen design
  existed. Medical stories were DELIBERATELY excluded in the opening pass
  (narrative_canon.md:32,42,61); the proposal asks Boss to revisit that
  exclusion for the Medicinal Bowl alone. Medicinal Bowl is quest 10,
  Planned, reward Antivenom Shoyu (data only in soy.h:26). No hospital
  area exists in the world. Proposal only; needs Boss's word.
- b06 performance profile: docs/visual/performance-profile.md, 793 lines,
  docs only. Re-ran all 9 scene test suites read-only; counts match the
  coordinator log exactly. Budget status: every scene total is under its
  contract area total (see the scene table above). Includes a draw-call
  estimate method and a full work-PC measurement procedure. Note: the
  work-PC procedure is written from briefed facts; b01's refusal means
  the trial-build status it assumes is unverified.
- b07 visual QA round 2: docs/qa/visual-rehaul-qa-round2.md, 1011 lines,
  docs only. Covers all 10 areas plus cross-cutting work. Matrix: 41 items
  (HOST-VERIFIED 20, IMPLEMENTED_UNVERIFIED 18, NOT RUN 3,
  device-verified 0). Round 1 had 22 rows, all blank/NOT RUN. Open
  decisions D1-D11 carried forward.
- b08 Stockfish 15 plan: docs/design/stockfish15-plan.md, 405 lines,
  design only. No stockfish/chess code exists (grep re-verified); no UCI
  code; no doc spells out milestone 16, so the scope is a proposal.
  Recommendation: small built-in house engine behind a ChessEngine
  interface; prototype bundled classical-only Stockfish 15 only to measure
  stripped ARM64 size, adopt only if under about 1 MB and Boss accepts
  GPL terms. Full Stockfish plus NNUE is rejected (20-100 MB vs about
  5 MB APK). 7 open questions for Boss.
- b09 World.md slice prep: docs/world/first-slice-implementation-prep.md,
  745 lines, UNLANDED / PREP ONLY / GATED throughout. Builds on w18:
  Route A design (NpcId 9-11, event bits, RTNPC v3 12x9, RTNPCMEM v2 21
  subjects) plus the unlanded patch, 29 dialogue lines (15 w18 verbatim
  plus 14 new), full Route B spec, test plan, landing checklist. Route B
  fails world.md acceptance criterion 4 (Save/Continue preserves
  consequence) for all three characters. Prep only; needs Boss's route
  pick (see open decision D2).
- b10 M15 polish backlog: docs/qa/m15-polish-backlog.md, 541 lines,
  49 items (P0 0, P1 18, P2 28, P3 3; 28 need a device; 6 Boss-blocked).
  Docs only. HudTextChecks.java failure verified in-copy (combatCue called
  at lines 13, 14, 16, defined nowhere under app/). PERF-15 blocker flagged
  as possibly stale (predates M3-M13). Caution: b10's "M14 playtest
  Boss-blocked on the unapproved cfbe49fd merge" misstates the blocker;
  the merge IS done (dfe87e7e). The real blockers are the home-PC signing
  key plus the in-place update decision (see Boss decisions below).
- b11 docs update, superseded by d02: 4 docs modified
  (docs/boss_catalog.md, docs/qa/test-matrix.md,
  docs/development_status.md, docs/qa/release-criteria.md). b11's gate
  count (157, 15 suites) was stale; d02 corrected it. Use d02's versions.
- c01 renderer pipeline verification: docs/visual/renderer-pipeline-
  check.md, 160 lines. Verdict: READY FOR INTEGRATION, with two
  follow-ups (w03 actor_pose/gfx snippets must land with models.h;
  render_cost fails until updated to 1620/6708). mesh.h has UVs on all
  four primitive builders. ModelPart accepts w03's 7-arg call; w03
  dependency COMPATIBLE, compiles clean. procedural_textures.h compiles
  standalone. game.vert takes UV (location 5) and material (location 6).
  Base render_cost_tests.cpp: 2844 checks passed.
- c04 visual guide companion: docs/visual/guide-companion.md, 645 lines.
  Content not yet reviewed at log time; copy as-is pending content review
  at checkpoint 1.
- d02 docs correction round 2: the same 4 docs as b11, corrected. Gate
  count 161 (19 new suites), check totals 741874 before backfill suites
  (741592 plus 282 render-cost delta), 742962 including b03
  area_dialogue (1088). Consistent with the coordinator's own computation.
  Use d02's versions; they supersede b11's.
- w18 NPC design plus prep (stream 18): docs/world-first-slice-design.md
  (304 lines) plus docs/world-first-slice-unlanded.patch (553 lines,
  6 files, patch -p1). Docs and unlanded patch only; no code changes, no
  save changes. Design: NpcId 9-12 (BusDriverOnBreak, Taxonomist,
  SilentRegular), kNpcCount 12; Della Market 12-16 far seat (5.5,-2.5),
  Ilya Market 10-16 corner table (5.5,3.5), Anselm Market 7-9 far stool
  (-5.5,-3); four dialogue lines each, ordinary language, no Geno mention,
  no boast. Event bits ForgotOrder 1u<<8, ClassifiedBroth 1u<<9,
  AcknowledgedRegular 1u<<10. RTNPC v2 to v3: 9x6 to 12x9, loader accepts
  v1/v2/v3, size bound 2048 to 4096. RTNPCMEM v1 to v2: 3 subjects, 18 to
  21. Do NOT land the patch; it is gated on Boss's RTNPC v3 route
  decision (see open decision D2).

Not landed in this snapshot, and not part of this draft's "what lands":
M18 Susano cinematics (b02, still running), M15 device test plan (f01),
integration rehearsal (f03), Union Station dedupe analysis (e01),
checkpoint plans (d01, e02), work-PC build procedure (e03), Stockfish
house-engine interface (d05), Medicinal Bowl detail (d04), city-life
dialogue part 2 (d06), market interior (c02), and the renderer sibling
agent's final report (streams 1-2, still running at last check).

## Host-verified vs IMPLEMENTED_UNVERIFIED (device)

Host-verified means: a targeted host g++ build in one worker copy, exit 0,
with the check count stated. It does NOT mean a ctest run, a full
regression, an Android build, or a device run.

Host-verified (targeted builds only, per worker copy):

- All 19 new suites passed as targeted host g++ builds (see the gate table
  below). The pedestrians suite also passed a CMake temp registration plus
  ctest -R pedestrians 1/1 (test #124), reverted byte-identical.
  The street kit suite passed a CMake single-target check 1/1 (test #143),
  reverted byte-identical. The polish kit suite passed a CMake
  single-target verification 1/1, then CMakeLists.txt restored with an
  empty diff. The Kelley suite passed a CMake single-target check
  (test #75).
- Renderer landing: full clean host regression 142/142, checksum 2576,
  plus one transient 141/142 flake on an immediate re-run (see above).
- Work PC trial host build (pre-renderer main, hence 141 not 142):
  COMPILED 284/284 targets, ctest 141/141 green, profile_bench OK.
  The work PC is a verified second host-build machine. That trial tree
  was pre-renderer main, so it does not cover the re-haul.
- w18 patch scratch verification: worcester_npcs 1421, npc_memory 766,
  geno 35, historical_easter_eggs 266, all PASS (not re-verified by b09).
- c01 pipeline check: base render_cost_tests.cpp 2844 checks passed;
  ModelPart/w03 compatibility compiles clean.

IMPLEMENTED_UNVERIFIED (device) means: implemented in host code, never
run on the Pixel, never seen through the oblique renderer on glass.
Everything below is in this category, with no exceptions:

- Every new scene, vista, boss model, player model, pedestrian crowd,
  street prop, polish element, atmosphere tint, and shader change.
- All 20 PERF checkpoints in docs/qa/visual-rehaul-qa.md.
- GLES shader text, atlas GL upload, Vulkan changes.
- Telegraph and HUD readability at noon, dusk, and night, in clear and
  rain, and in interiors (dry).
- Oblique-camera readability, grayscale, and red-green deficiency checks
  for every scene (none done; lake contrast is analytic only, see D5).
- Frame times, GPU time, thermal behaviour, and cold-start behaviour on
  device for any new scene. Host frame numbers (14.653 ms mean submission
  in one frozen fixture) are not device numbers.
- MSVC cl path and Windows .cmd runners (untested on Windows).
- All wiring and CMake registration snippets: specified, not landed, not
  compiled in place for any new suite. The final integrated tree has had
  no full regression, no Android build, and no device run at all.

## Gate count change

| Stage | ctest suites | Checks noted |
|---|---|---|
| Before the re-haul (M13 era) | 141 | baseline |
| Renderer landing (streams 1-2) | 142 | render_cost 2844 checks; full clean host regression 142/142, checksum 2576 |
| After integration of streams 3-24 (expected) | 161 | 19 new suites, 741592 new checks; render_cost extended to 3126 (+282); total 741874 before backfill suites |
| Plus backfill b03 area_dialogue, if landed | 162 | plus 1088 checks; total 742962 |

The 19 new suites (ctest name, checks, runner):

| Suite | Checks | Runner |
|---|---|---|
| visual_test_util_tests | 51 | visual-test-util |
| vistas | 421 | vistas |
| polish_kit_tests | 839 | polish-kit |
| canal_scene | 1909 | canal-scene |
| boss_models_a | 468 | boss-models-a |
| atmosphere_tests | 9339 | atmosphere |
| portland_scene | 529 | portland-scene |
| lake_scene_tests | 1521 | lake-scene |
| street_kit_tests | 485 | street-kit |
| southbridge_scene_tests | 677 | southbridge-scene |
| norwich_scene_tests | 135 | norwich-scene |
| boss_models_b_tests | 521 | boss-models-b |
| pedestrians | 720354 | pedestrians |
| boss_models_c | 130 | boss-models-c |
| market_scene | 159 | market-scene (to confirm at integration) |
| player_models | 144 | player-models (to confirm at integration) |
| kelley_scene | 932 | kelley-scene (to confirm at integration) |
| common_scene | 2549 | common-scene (to confirm at integration) |
| technocopia_scene | 429 | technocopia-scene (to confirm at integration) |

Corrections, stated plainly because the earlier numbers were wrong:

- b11 stated 157 (15 new suites). That was stale: b11 read the log before
  w03, w09, w10, and w14 were logged. d02 corrected it to 161 (19 suites).
  b11's check total 737820 was likewise stale; add w03 144 plus w09 932
  plus w10 2549 plus w14 429 (4054) to get 741874 before backfill suites.
- The pedestrians suite dominates the check total (720354 checks).
- render_cost is extended, not new: 2844 to 3126 checks (+282).
- docs/visual/material-kit.md:192 still says render-cost has 2844 checks;
  it is now 3126. Update at integration (see open item A4).
- Ctest-name notes: atmosphere binary is named atmosphere, not
  atmosphere_tests; pedestrians binary is pedestrians_tests, ctest name
  is pedestrians; boss_models_a binary is boss_models_a_tests, ctest name
  is boss_models_a; player_models ctest name is player_models per the
  CMake snippet (prose said player_models_tests; the snippet governs).
- No full regression has run on the integrated tree yet. The 161 total is
  expected, not observed. Further backfill suites that land (b03
  area_dialogue, c02 market_interior, b02 susano_cinematics if they land)
  raise it further.

## Known issues

- No device verification exists for any of this work. See the
  IMPLEMENTED_UNVERIFIED section above.
- No full regression on the integrated tree. Wiring and registration are
  snippets, not landed code, for every new suite.
- Market hall budget overrun (see D4): polish plus hall is about 2772
  tris against a 2500 target; polish plus the w07 scene is 4068.
- Canal scene is tight: 3368/3500, 132 spare. Kelley shopfronts: 112
  spare. Lake bank kit: 100 spare. Brine Matriarch and Lattice Bantam:
  1 part spare each.
- Red execute ring is weak on luminance alone on the lake (see D5):
  1.32 clear, 1.67 rain. It is distinguished by RGB distance (0.72) and
  the preceding amber telegraph, but that is a measured-value assertion,
  not a 3:1 contrast claim.
- Shadow discs are not translucent: ModelPart carries RGB only, no alpha,
  so the polish kit's contact-shadow discs are very dark flat cylinders.
- w03 breaks three existing suites (see D11): models_tests (8-part
  assertion), actor_pose_tests (SIGABRT on cache-equivalence),
  render_cost_tests (900-vertex assertion). Updated versions were validated
  only in w03's /tmp scratch (actor_pose 69769, models 32, render_cost
  2870). The scratch is not in the repo.
- Shared /tmp race observed during the sprint: another worker overwrote
  /tmp/wiring_check.cpp mid-task. Workers must use unique /tmp names.
- HudTextChecks.java fails to compile (pre-existing, verified by b10):
  combatCue is called at lines 13, 14, 16 and defined nowhere under app/.
  Not caused by the re-haul, but it blocks a clean Java check.
- Pre-existing -Wmisleading-indentation warnings in profiler.h and
  world.h (not this worker's work).
- Canal inlay overlap (see A2): the new blue stone inlay crosses the old
  blue paving strip at (2.4,-2) at slightly different heights.
- Stuggle Brother straight-line walks can cross low island wall edges
  visually in Kelley Square (visual-only note; no prop collision exists).
- No grayscale or red-green deficiency check has been done for any scene.
- MSVC cl path and Windows .cmd runners are untested on Windows.
- The renderer landing had one transient host flake (141/142 on an
  immediate re-run, uncaptured test name, green twice after). Watch the
  next regression.
- b01 (device verification prep) was REFUSED on safety-policy grounds;
  do not retry, rephrase, or route around it. The device-verification
  runbook and trial-build status check remain undone. The 14:00-15:30
  first Android build and device verification prep in the schedule are
  now missing their prep worker. The integration Android build itself
  (staging plus Gradle assembleDebug) was briefed as coordinator work,
  not b01 work, and is not part of the refusal.

## Open decisions

Twelve core decisions (D1-D12) plus eight additional open items (A1-A8).
Total open items in this draft: 20. None is decided. Do not present any
of them as decided.

### Core decisions

D1. Canal locks: 48 vs 49. OPEN. The repo and Canal marker say 49 canal
locks; the PDF says NPS reports 48. The Canal scene asserts no lock count
either way (grep verified: no 49, no standalone 48). A fact decision is
still needed before any lock count is written into the game or the notes.

D2. RTNPC v3 route for the World.md first slice (Della, Ilya, Anselm).
OPEN, Boss decides. Option A (roster): land the w18 patch as written
(NpcId 9-11, event bits ForgotOrder/ClassifiedBroth/AcknowledgedRegular,
RTNPC v3 12x9, RTNPCMEM v2 21 subjects); consequences persist across
Continue. Option B (walk-up speakers): no save change, but consequences
do NOT persist across Continue, which fails world.md acceptance
criterion 4 for all three characters. Note the save change is bigger
than first assumed: w18's design migrates RTNPCMEM to v2 as well as
RTNPC to v3. The patch is UNLANDED and must NOT be landed until Boss
picks a route. b09 extends this prep; Mabel-as-subject is separate and
not in the patch.

D3. Cache-slot scheme. OPEN, coordinator decides at integration.
material_kit.h states the facade swap as decided (one combined model per
area swapped into slot 0 outside Market, merged into the hall in Market)
while the render-cost harness treats it OPEN per
03-scene-contract.md. All 6 cache slots are occupied (counter 0, wet
hall 1, players 2-5); there is no free slot for a per-area facade cache.
The facade swap decision is also open in the w21 harness.

D4. Market budget. OPEN, coordinator decides at checkpoint 1 or
integration. Merged polish (2088) plus dry hall (684) is about 2772 tris,
OVER the 2500 hall+stalls planning target in 03-scene-contract.md.
Options: accept the overrun, or drop flat floor dressing (tile seams 228
plus shadow discs 240, total 468) from the merged copy to reach about
2304. The same tension applies to the w07 scene: hall 684 plus scene
1296 is 1980 (under 2500), but adding polish 2088 gives 4068, so polish
CANNOT fully merge with the w07 scene under the 2500 target. Decide:
accept the overrun, selective merge, or separate toggle. If the overrun
is accepted, the w21 harness Market-hall budget assertion must be updated
to match.

D5. Red-ring contrast. OPEN. On the lake, the amber ring passes 3:1
(3.81 clear, 4.81 rain, including a deuteranopia simulation in code),
but the red execute ring is weak on luminance alone (1.32 clear, 1.67
rain). It is distinguished by RGB distance (0.72) and the preceding amber
telegraph; the tests assert measured values, not a 3:1 claim. The
contrast numbers are analytic (WCAG plus deuteranopia simulation in
code), not a rendered-frame check. Separately, the atmosphere work keeps
telegraph rings untinted while the ground is tinted, which keeps
shipped-path night red contrast above 3.5; tinting both dropped it to
1.28 at 00:00. No rendered-frame contrast check exists for any scene.

D6. render_cost 3-way merge. OPEN, d03 prototypes it, coordinator
merges. tests/render_cost_tests.cpp now has THREE versions: the renderer
kit harness (273 lines, in-flight streams 1-2, in the main clone), the
w21 scene/model section (509 lines, in the w21 copy), and the w03
maxPlayer update (max over 4 players, 1620 verts, worst dynamic flush
6708, validated only in /tmp scratch). Diff and merge at integration;
do NOT overwrite any version. The file is also touched by both the
renderer agent and w21, so the same rule applies to their two edits.

D7. drawDistrict dispatch (merged). OPEN, coordinator designs it at
integration. The lake branch must come FIRST, immediately after the two
ground boxes and before the Market if, so the generic non-Market else
branch (blue canal trace, Kelley marker, Copper Spoon table) does NOT
run on the lake. Every other scene's wiring gates inside that else
branch (Canal, Portland) or after the cross-street gate block
(Southbridge, Norwich, Common, Kelley), so the lake-first ordering
interacts with all of them. Technocopia takes an early branch that skips
floor, trace, marker, table, details, and gates indoors. Generic
district dressing still draws in Common and could collide with monuments
at z +/-4.3; suppressing it is a coordinator call at wiring time.
Generic dressing still draws in Southbridge; removing it was out of
scope for w12 and is now a cross-area integration decision. Kelley
skips the generic else branch via its own gate
(`else if(world.area!=KelleySquare)`).

D8. Southbridge graphicsMode gate. OPEN. w12's wiring snippet has NO
graphicsMode>=2 gate, unlike Canal, Portland, and Lake, which fall back
to drawModel below mode 2. Verify the cached path is valid in all
graphics modes, or add the fallback at integration.

D9. Norwich cached variant. OPEN, coordinator writes it at integration.
w15's wiring snippet uses per-frame drawModel, NOT the cached slot-0
variant. The cached variant needs a coordinator decision (revision keying
for shared slot 0, stale-cache collision risk). The coordinator writes
the cached variant following the Canal/Portland pattern and verifies
slot-0 revision safety (read gfx.h cached() plus the material_kit.h slot
scheme). The Norwich south-wall facade-boundary exemption also needs
coordinator confirmation: the south wall at z about 4.8 is 1.65 plan
units from the machine shop trigger (3,3); the wall is outside walk
bounds per DistrictWorld::buildingZ and matches the kit reference layout
(facades at +/-4.8 in every area), and it has no interact so it cannot
swallow the trigger. Confirm at integration.

D10. Union Station duplication. OPEN, e01 investigates. w11 Portland
scene includes a Union Station vista silhouette (180 tris) and w16
vistas includes Union Station as a distant marker (144 tris). Both may
draw the same building. Dedupe analysis is pending; do not assume either
copy is the one to keep.

D11. w03 breaking changes to existing tests. OPEN, coordinator applies
all 5 w03 snippets at landing; a partial landing breaks the build.
The new player model breaks models_tests (8-part assertion),
actor_pose_tests (SIGABRT on cache-equivalence), and render_cost_tests
(900-vertex assertion). Landing MUST apply: (1) actor_pose.h
actorPartTag/actorShade rewrite (tags 0-6); (2) gfx.h GLSL vertex shader
tag decode (RESIDENT_ACTORS block); (3) actor_pose_tests.cpp
shader-equivalent transform replacement; (4) models_tests.cpp
substitutions (8 to 14 parts, 11 to 17, 3 to 5 downed, part 6 to 12
health fill); (5) render_cost_tests.cpp maxPlayer replacement (max over
4 players, 1620 verts, worst dynamic flush 6708). Updated versions were
validated only in /tmp scratch (actor_pose 69769, models 32, render_cost
2870). The GLSL snippet was validated numerically only, not compiled on
GL. No ActorKey change is needed.

D12. Technocopia station coordinates frozen by w14. OPEN, coordinator
confirms. No station coordinate exists in world.h or technocopia.h, so
w14 froze bench centres at x -6, -3, 0, 3, 6 at z=-3. Confirm that choice
at integration; if Boss or the coordinator wants different stations,
the scene, its tests, and its wiring must change together.

### Additional open items

A1. Atmosphere shader patch unlanded. The patch
(docs/atmosphere-shader-unlanded.patch) is UNLANDED and uncompiled
against the real shaders. Hand it to stream 1's shader work and
coordinate so the uniforms (atmosphereTint/Brightness/fogColour) land
once, not twice. Wiring (native.cpp per-frame computeAtmosphere after
the gpu.camera line, plus gfx.h GpuScene storage) is specified, not
landed. Vulkan push-constant plumbing is stream 1's decision.

A2. Canal inlay overlap. The new blue stone inlay crosses the old blue
paving strip at (2.4,-2) at slightly different heights. Review the
overlap before landing. The generic else boxes stay under the Canal
snippet (Copper Spoon table, winter cat, old blue paving strip at x=2.4
remain). The inlay passes through trigger centres at z=-2 by design
(flat paving, max height 0.05, exempt from the bounds audit like the
existing blue paving).

A3. Common one-slot vs two-slot. The w10 wiring uses slots 0 AND 1 for
models A/B plus a gated disc via gpu.model, and offers
buildCommonSceneModel merged into slot 0 as the one-slot alternative.
Coordinator decision: prefer the one-slot alternative (buildCommonSceneModel
into slot 0) to match the material_kit.h scheme; c03 notified.

A4. Stale check count in docs. docs/visual/material-kit.md:192 still says
render-cost has 2844 checks; it is now 3126. Update at integration.

A5. Reference manifest gap. greenhill-03.jpg is cited in
reference/manifest.md but was NOT present in the reference folder listing
(found by b04). Manifest error to fix at integration. Related: w23 notes
5 reference gaps; w08 notes a Harding Street photo gap; w14 notes no
Technocopia floor 6 interior photo existed; w15 notes no Norwich photo
of its own. None of these gaps is resolved.

A6. Pedestrian deviation confirmation. The crowd does NOT call
AmbientPedestrian::step(); stepPedestrian reimplements the same
pause/speed behaviour with clearance checks. The coordinator should
confirm this deliberate deviation explicitly rather than landing it
silently.

A7. Polish bench placement. The w24 bench builder is standalone; no
placement is proposed. No bench placement, no grayscale check, and no
red-green deficiency check exist for the polish kit.

A8. Runner and ctest names to confirm at integration. Market scene,
player models, Kelley scene, Common scene, and Technocopia scene had
their registration and wiring snippets confirmed only in the late full
reports (w03, w07, w09, w10, w14); the coordinator log records the
standard pattern as "to confirm" for their runner names. Confirm each
from the worker files at integration (w03 ctest name is player_models
per its CMake snippet; w07 runner is market-scene; w09 runner is
kelley-scene; w10 runner is common-scene; w14 runner is
technocopia-scene). Also confirm the w07 run-market-scene.cmd, the w12
run-southbridge-scene.cmd (content given, file NOT created), and the w15
run-norwich-scene.cmd (content given, file NOT created).

## What Boss must decide before push or install

Three decisions are Boss's, not the coordinator's. Nothing below is
approved until he says so in the moment.

1. Push decision. No push until the integrated tree is verified: one
final full host regression green, the render_cost 3-way merge resolved,
all wiring and registration landed and compiled, and the Android build
done. The schedule plans a final push at 18:00 EST 2026-11-10, but that
time is a plan, not an approval. The tree is currently uncommitted and
unpushed, and it stays that way until Boss says push. Note the standing
billing rule: never make any change with billing implications without
his explicit in-the-moment word; nothing in this re-haul is a billing
change, but no paid tier, trial, or commitment is to be added as part of
it either.

2. In-place Pixel update: keystore plus identity decision. The M14
playtest blocker is NOT an unapproved merge; the cfbe49fd merge IS done
(dfe87e7e). The real blockers are the home-PC signing key and the
in-place update decision: the Pixel keeps v0.1.13 (Boss's word: the
v0.1.14 trade is not worth it, keep v0.1.13, saves intact, nothing
installed). An in-place update of the re-haul build onto the Pixel
requires the ONE shared debug keystore (home PC's), transferred PC-to-PC
only, with each machine's existing keystore backed up first, and the
app identity decision (second app com.ramentime.game vs in-place update
of the existing install). Boss decides both the keystore sharing and the
identity route before any install. No Android uninstall or data clear
happens without his authorization. The device-verification prep worker
(b01) was refused, so the runbook for this step remains undone; see
Known issues.

3. RTNPC v3 route. See open decision D2. Boss picks Option A (roster,
patch as written, consequences persist) or Option B (walk-up, no save
change, consequences lost on Continue). Until he picks, the w18 patch
stays unlanded and the first-slice NPCs (Della, Ilya, Anselm) stay
prep-only. This decision also gates the RTNPCMEM v2 migration, which is
part of the same patch.

Related decisions Boss has already made and this draft relies on (not
re-opened here): graphics-only scope; no sprinting; fixed oblique
vantage point untouched; stylized but faithful Worcester over photoreal;
work runs until 18:00 EST 2026-11-10 with backfill from the backlog;
OSINT legal references may be used directly as texture bases and palettes
for the private build (never sold, never on the Google Play Store),
with provenance per image in the manifest; if the game were ever
distributed, those textures would need re-sourcing.

## What is NOT in this release

- No gameplay changes, no new quests, no balance changes, no XP changes.
- No RTNPC v3 migration (gated, see D2).
- No Susano cinematics (b02 still running at snapshot time).
- No Stockfish 15 (proposal only, b08; 7 open questions for Boss).
- No Medicinal Bowl quest (proposal only, b05; Boss must revisit the
  deliberate medical-story exclusion first).
- No engineering/medical ramen design (proposal only, b05).
- No M15 polish backlog items (b10 lists 49 items; none is landed here).
- No device playtest of the 14 seals, Golden rematch, Convergence,
  Domain, or Susano (still pending from M14).
- No fix for HudTextChecks.java (pre-existing compile failure).
- No change to the Golden Chicken model (kept) or the Susano generic box
  (still a box).

## Sources used for this draft

- Coordinator log, ~/workspace/ramen-time-workers/coordinator-log.md,
  read 2026-11-10 ~11:38 EST, 330 lines, covering streams w03-w24 and
  backfills b01-b11, b06, b07, c01, c04, d02, and waves 3-5.
- d02 corrected docs (docs correction round 2, file-verified by the
  coordinator): docs/boss_catalog.md, docs/qa/test-matrix.md,
  docs/development_status.md, docs/qa/release-criteria.md. d02's
  versions supersede b11's; gate count 161, check totals 741874 before
  backfill suites and 742962 including b03 area_dialogue.
- Full reports for w18, w03, w07, w09, w10, w14 as logged by the
  coordinator ~11:38 EST.
- Base: main HEAD 10db7c0f. This draft was written in the f02 worker
  copy only; no other copy, the main clone, the work PC, or the Pixel
  was touched. No commit, no push.

## Draft checklist for the coordinator before publication

- [ ] Re-run the gate count on the integrated tree (expect 161, or 162
  with b03; confirm against the real CMakeLists.txt, not this draft).
- [ ] Resolve D1-D12 and A1-A8, or carry each explicitly as a known
  issue with a named owner.
- [ ] Run the full host regression on the integrated tree; record the
  real result, including any flake, with the test name captured.
- [ ] Build the integrated tree for Android on the work PC; record the
  APK path, size, and apksigner verify result. No Pixel install until
  Boss decides items 2 and 3 above.
- [ ] Run the device checks (PERF-01..20, telegraph/HUD readability,
  grayscale and red-green deficiency, frame times) and replace every
  IMPLEMENTED_UNVERIFIED in this draft with a measured result or keep
  it marked unverified.
- [ ] Remove this DRAFT header only when Boss has decided the three
  items above and the coordinator has verified the integrated tree.
