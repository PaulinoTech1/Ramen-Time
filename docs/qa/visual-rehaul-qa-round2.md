# Visual re-haul QA round 2: landed work, updated matrix, device checklist, open decisions

Status: DOCS ONLY. Written 2026-11-10 by worker b07 (visual QA round 2, backfill).
No code was written, built, or changed in this copy. No push, no commit.
Base: main HEAD 10db7c0f. Target device: Pixel 10 Pro XL.

## Honesty banner: read this first

Round 1 (worker w23, `docs/qa/visual-rehaul-qa.md`) described "After" entries
as contract-specified planned work, because no re-haul code existed in the
w23 copy. Round 2 is different in one respect only: re-haul code HAS now
landed, but only as header plus test files inside individual worker copies
(w03 through w24). Nothing has been merged, nothing has been integrated into
one tree, nothing has been built for Android, and nothing has been on a
device. Every "landed" entry below means: the file exists in the named worker
copy, its host test passed there (and, where stated, I re-ran it myself from
that copy into a `/tmp` binary), and its wiring snippet is still unapplied.
Host test passes are NOT device verification. No item in this document is
marked device-verified, because no device result exists. Any sentence that
says a scene "reads as" something from the fixed oblique camera is a
structural claim from the header (part counts, colours, clearance asserts),
not an eyeball check of a rendered frame.

## Method and sources

Read, read-only:

- Round-1 QA doc: `~/workspace/ramen-time-workers/w23/docs/qa/visual-rehaul-qa.md`
  (744 lines).
- Coordinator log: `~/workspace/ramen-time-workers/coordinator-log.md`
  (161 lines at time of reading; its last entry covers w07, so w03, w09,
  w10, w14, and w18 are NOT in the log and were confirmed by direct file
  comparison instead).
- Landed headers and tests in worker copies w03 through w24, confirmed by
  diffing each copy against this b07 base copy (new and changed files only).

Re-ran, host only, from the worker copies into unique `/tmp` binaries
(`b07-qa2-*`, no worker copy touched, no file written into any repo copy):

- w09 Kelley: 932 checks passed. Peanut 472, shopfronts 1888,
  three-decker 216, combined 2576 triangles.
- w10 Common: 2549 checks passed. Fountain plus City Hall 1068,
  paths plus monuments plus trees 2004, Convergence disc 264,
  combined 3072 triangles.
- w07 Market: 159 checks passed. Shell 1296, props 480 triangles.
- w08 Canal: 1909 checks passed. Scene 3368, facades 2520,
  micro-props 356, pressure house 316, lab 176 triangles.
- w11 Portland: 529 checks passed. Printers 1656, station 180,
  dressing 300, total 2136 triangles.
- w13 Lake: 1521 checks passed. Water 168, bank 700, brine 252,
  total 1120 triangles. Amber ring 3.81 clear / 4.81 rain; red ring
  1.32 clear / 1.67 rain (analytic, see D5).
- w03 player models: 144 checks passed.
- w14 Technocopia: 429 checks passed. Lobby 612, props 132,
  floor 6 high-detail 1472 triangles.
- w15 Norwich: 135 checks passed. 1800 with film stand, 1764 without.

Taken from the coordinator log without a re-run by me (stated as such in
each entry): w04, w05, w06 boss groups; w12 Southbridge; w16 vistas;
w17 pedestrians; w19 street kit; w20 atmosphere; w21 render-cost harness;
w22 visual test utilities; w24 polish kit. The coordinator re-verified w06
fresh (130 checks) and w07 fresh (159 checks).

Global invariants still apply to every area (round 1, section a): no cars
anywhere; playable ground 16 by 7.6 with walk bounds x plus/minus 7,
z plus/minus 3.8; facades outside walk bounds at z about plus/minus 4.8;
primary lanes at least 2.4 clear; no new opaque prop inside a radius-2
trigger or within 0.3 of a gate plate; boss telegraphs and the 4-player HUD
readable from the fixed oblique camera (tiltY 0.8, tiltZ 0.55, offsetY -1.6);
weather outdoor only, interiors dry.

## (1) Per-area landed-work summaries

### 1. Market (P0): worker w07, plus polish w24

Landed in w07:

- `gameplay/scenes/market_scene.h` (271 lines):
  `buildMarketSceneModel()` (hall shell plus stalls) and
  `buildMarketCounterPropsModel()` (counter props).
- `tests/market_scene_tests.cpp` (106 lines): 159 checks passed
  (re-run by me). Shell 1296 triangles against a 2500 budget; props
  480 against an 800 budget; combined 1776 against a 3300 combined
  budget. Tests assert frozen Market coordinates, trigger and gate
  clearance, and counter AABB clearance.
- Wiring and registration: NOT landed. Snippet expected in the standard
  pattern (CMake block, run-market-scene.cmd, runner name, native.cpp
  Market wiring); the coordinator log notes the full handoff text was
  not delivered, so the exact registration must be confirmed from the
  w07 files at integration.

Landed in w24 (polish kit, Market only):

- `gameplay/polish_kit.h`: stall framing, wood slats and panels, brass
  trim, lantern cap, tile seams, contact-shadow discs;
  `buildMarketPolishModel()` is 2088 triangles against its own 2200 cap.
- `tests/polish_kit_tests.cpp`: 839 checks passed (coordinator log).
- Honest limit stated in the header: ModelPart carries RGB only, no
  alpha, so the shadow discs are very dark flat cylinders, not true
  translucent discs.
- Budget conflict, see D4: polish 2088 plus dry hall 684 is about 2772,
  OVER the 2500 hall-plus-stalls contract target. No bench placement
  was proposed; no device, grayscale, or red-green check was done.

What is still NOT landed for the Market: no yellow-awning identity has
been eyeball-verified at 900p; no device screenshot exists; the interior
has no reference photo (round-1 gap D2, unchanged).

### 2. Canal District (P0): worker w08

- `gameplay/scenes/canal_scene.h` (13,979 bytes): 2 industrial facades
  (north), 1 storefront variant (south), blue stone inlay at z=-2,
  pressure-house dressing, broth-lab dressing, 8 micro-prop kinds in
  13 placements.
- `tests/canal_scene_tests.cpp` (7,858 bytes): 1909 checks passed
  (re-run by me). Combined scene 3368 against a 3500 budget (132 spare,
  TIGHT); micro-props 356 against a 400 budget; facades 2520; pressure
  house 316; lab 176.
- Provenance in header: canal-02.jpg CC BY 3.0, canal-01.jpg CC BY-SA
  4.0, OSM tile, USGS aerial. Harding Street photo gap noted (no
  street-level photo of Harding Street itself).
- Lock count: deliberately NOT resolved and NOT asserted anywhere in
  the scene or tests (grep verified: no 49, no standalone 48). See D1.
- Wiring: snippet only, not applied. `drawCachedCanalScene()` in slot 0
  (free outside the Market per material_kit.h), gated on Canal in the
  non-Market branch, graphicsMode 2 or above cached, else drawModel.
- Integration conflict, see D7: the generic else boxes stay under the
  snippet (Copper Spoon table, winter cat, old blue paving strip at
  x=2.4 remain). The old blue strip and the new inlay cross at (2.4,-2)
  at slightly different heights; review the overlap before landing.
  The inlay passes through trigger centres at z=-2 by design (flat
  paving, max height 0.05, exempt from the bounds audit like the
  existing blue paving).
- No device visual check (oblique readability, grayscale, red-green
  deficiency). MSVC and .cmd paths untested on Windows.

### 3. Kelley Square (P1): worker w09

- `gameplay/scenes/kelley_scene.h` (331 lines):
  `buildKelleyPeanutModel()`, `buildKelleyShopfrontModel()`,
  `buildKelleyThreeDeckerModel()`, combined
  `buildKelleySceneModel()`.
- `tests/kelley_scene_tests.cpp` (174 lines): 932 checks passed
  (re-run by me). Peanut floor and island kit 472 triangles against
  a 1500 budget (36 parts); perimeter shopfronts 1888 against a 2000
  budget (154 parts, 112 spare, TIGHT); three-decker 216 against a
  300 budget (18 parts); combined 2576 against a 3800 kit area budget
  (208 parts).
- Contents: two joined irregular oval islands with a narrow waist,
  pedestrian cut-through, short curved curbs, granite median walls,
  red brick paver crosswalks with yellow tactile strips, painted
  KELLEY SQ. PIZZA wall sign and Coca-Cola roundel on red brick mill,
  Chef Empanada / Golden Pockets / Shawarma storefronts, three-decker
  silhouette with stacked porches, scooter rack and rail. Clearance
  audit asserts at least 2.0 from every frozen trigger and NPC point
  and at least 0.3 from gate plates; north gate path and central
  cut-through stay clear.
- No device check: the grayscale peanut readability shot required by
  the PDF (p. 10) has not been taken; scooter clipping against island
  boundaries has not been driven on a device.

### 4. Worcester Common (P1): worker w10

- `gameplay/scenes/common_scene.h` (253 lines):
  `buildCommonFountainCityHallModel()` (model A),
  `buildCommonPathsMonumentsTreesModel()` (model B),
  `buildCommonConvergenceDiscModel()` (gated disc).
- `tests/common_scene_tests.cpp` (178 lines): 2549 checks passed
  (re-run by me). Model A 1068 triangles against a 1200 budget;
  model B 2004 against a 2500 budget; disc 264 against a 400 budget
  (12 parts: disc, 7 bowl seats, 4 rim markers, 11 bronze parts);
  combined A plus B 3072 against a 4100 kit area budget.
- Contents: Burnside Fountain as boy on turtle atop a rectangular
  pink-granite basin, tall City Hall mass beyond the west edge, paved
  oval, low stone monuments, 7 trees (7 trunks, 14 canopies), glass
  garden panes at Glassbeak (5,2), Mechanics Hall relief, 3 plaques
  (1850 convention, Burnside, Elm Park). 13 frozen trigger points
  asserted; nothing placed between the triggers 2.24 apart (truffle
  house to Bancroft Tower, Common examine to Bancroft Tower); flat
  ground dressing only (maxY 0.1) near triggers.
- The Convergence disc is a separate gated model, hidden until
  unlocked; the gate itself has not been verified on a device.
- No Burnside Fountain close-up photo exists in the reference pack, so
  the fountain silhouette cannot be photo-verified (round-1 gap D2,
  unchanged). No device screenshot exists.

### 5. Portland Street (P1): worker w11

- `gameplay/scenes/portland_scene.h`: Printers Building 7-story with
  42 steel-sash windows in 3 module variants (14/14/14), loading bay,
  Technocopia entrance at 44 Portland Street, Union Station vista as a
  pale terra-cotta silhouette 5 wide with pediment, twin towers, and
  colonnade, ledger office plus rail platform dressing.
- `tests/portland_scene_tests.cpp`: 529 checks passed (re-run by me).
  Printers 1656 triangles against a 2000 budget; station 180 against
  a 400 budget; dressing 300 against a 600 budget; total 2136 against
  a 3000 budget.
- Provenance in header: portland-04.jpg CC BY-SA 4.0, portland-02.jpg
  CC BY 3.0, portland-06.jpg public domain (Library of Congress),
  portland-05.webp web photo private-build only, OSM tile.
  portland-05.webp is WEBP data, not JPEG; convert before use in any
  texture pipeline.
- Wiring: snippet only, not applied. `drawCachedPortlandScene()` in
  slot 0, gated on Portland Street, graphicsMode 2 or above cached,
  else drawModel fallback.
- No device check; no grayscale or red-green validation; ctest name
  not exercised through ctest.

### 6. Technocopia lobby and floor 6 (P1): worker w14

- `gameplay/scenes/technocopia_scene.h` (395 lines): lobby model,
  5 reusable lobby props, 5 research stations with low and high
  variants, floor 6 model.
- `tests/technocopia_scene_tests.cpp` (265 lines): 429 checks passed
  (re-run by me). Lobby shell, door kit, and elevator 612 triangles
  against an 1800 budget (51 parts); five reusable props total 132
  against a 300 budget (12/24/24/36/36 per prop); each low station
  60 triangles (5 parts); high stations 144/132/144/320/180
  triangles; floor 6 high-detail 1472 against a 3000 budget
  (116 parts).
- Contents: double-height suggestion, dark stair-core door, reception
  table, elevator shaft and well (elevator trigger right side at
  (5,0), exit left side), cementitious floor, rubber walk-off mat,
  sprinkler pipe, ventilation register, directory with fictional names
  only, delivery tote, cardboard, folded event sign, rolling stool,
  bulletin board with original fictional flyers. Floor 6: square
  columns, high glazing, cable tray, 5 stations (electronics,
  fabrication, cooling, broth, notebook) with pH kit and ratio chart
  using numbers and tick strips, never hue alone. Tabletop props at
  most 0.25 high; overhead ducts at least 2.3 above the floor;
  aisles at least 2.4 wide.
- The real lobby layout is UNVERIFIED and no floor 6 interior photo
  exists; the playable interiors are authored transition and work
  spaces, not verified models (round-1 gap D2, unchanged).
- No device check; lift findability and station readability without
  wall text are still unproven on a screen.

### 7. Southbridge Street (P1): worker w12

- `gameplay/scenes/southbridge_scene.h` (13,980 bytes): Miss Ramen
  plus lunch car, Totality wall plus neon tower plus original
  geometric mural, Hurricane Betty's opaque and understated facade,
  chimneyworks.
- `tests/southbridge_scene_tests.cpp` (9,632 bytes): 677 checks
  passed (coordinator log; NOT re-run by me). Lunch car 252
  triangles (contract cap 800); Miss Ramen facade 432; Totality wall
  316; Betty's 204; chimneyworks 132; combined scene 1108 against a
  3000 budget (90 parts).
- Mural rights tracked as an asset field (OriginalPlaceholder). No
  trademarked George's wording or exact sign graphics (coloured bars
  and panels only). No year asserted (reference photos disagree:
  1917 in one image, fact register says the diner opened in 1918,
  neon dates to 1938). No operating-status claim and no reference to
  real recent events for Betty's.
- Provenance in header: southbridge-03/04 web photos private-build
  only, southbridge-02 CC BY-SA 3.0, southbridge-01 CC BY 2.0.
- Integration checks, see D7 and D8: the w12 call site has NO
  graphicsMode 2 or above gate (unlike Canal, Portland, and Lake,
  which fall back to drawModel below mode 2); verify the cached path
  is valid in all graphics modes or add the fallback at integration.
  Generic district dressing (blue canal trace, Kelley marker, Copper
  Spoon table) still draws in Southbridge; removing it was out of
  scope.
- 900p recognisability of the three sites without labels is asserted
  structurally, not eyeball-verified. No device check.

### 8. Norwich Street (P2, build last in Sprint C): worker w15

- `gameplay/scenes/norwich_scene.h`:
  `buildNorwichSceneModel(bool includeFilmStand=true)`; 2 kit brick
  facades, stone band, service doors, fire-escape suggestion, wall
  lights, mail and notice slots, basement wells, sidewalk and curb
  seams, diagonal drainage, patched trench, sunlit band, alley
  threshold at the closed west end, AAS placard on pedestal, optional
  film stand, Main Street vista beyond the east gate.
- `tests/norwich_scene_tests.cpp`: 135 checks passed (re-run by me).
  1800 triangles with the film stand, 1764 without, against a 2000
  budget.
- Labels: AAS placard with the true 185 Salisbury Street location
  plus a condensed-map stand-in note; film stand reads "Temporary
  production notice, 2024 / Dead City ... struck. No set dressing
  remains; this is a normal street." No subway, barricade, or fictional
  NY signage. Provenance: norwich-03 CC BY-SA 3.0, norwich-02 CC BY-SA
  4.0, OSM tile, USGS aerial; no photo of Norwich Street itself.
- Wiring gap, see D8: the snippet uses per-frame drawModel, NOT the
  cached slot-0 variant. The cached variant needs a coordinator
  decision (revision keying for shared slot 0, stale-cache collision
  risk). The coordinator writes the cached variant at integration
  following the Canal and Portland pattern.
- Facade-boundary exemption needing confirmation: the south wall at
  z about 4.8 is 1.65 plan units from the machine shop trigger (3,3);
  the wall is outside walk bounds per DistrictWorld::buildingZ and
  matches the kit layout (facades at plus/minus 4.8 in every area),
  and it has no interact so it cannot swallow the trigger. Confirm at
  integration.

### 9. Quinsigamond Lake (P1): worker w13

- `gameplay/scenes/lake_scene.h`: water as 4 depth-fade strips plus
  5 ripple strips plus shore shelf, bank with gravel, timber, stones,
  reeds, buoys, opposite shore at z about 7.2, brine deck at the
  south-east corner. Water animation is UV offset only via
  `lakeWaterStripOffset(tick)`, periodic over 500 ticks. No planar
  reflection, no GPU readback.
- `tests/lake_scene_tests.cpp`: 1521 checks passed (re-run by me).
  Water 168 triangles against a 1000 budget; bank 700 against an 800
  budget; brine 252 against a 500 budget; combined 1120 against a
  2300 area budget.
- Telegraph contrast is analytic (WCAG plus deuteranopia simulation
  in code), NOT a rendered-frame check: amber ring 3.81 clear and
  4.81 rain, passes 3:1 including deuteranopia. Red execute ring is
  WEAK on luminance alone: 1.32 clear, 1.67 rain, distinguished by
  RGB distance (0.72) and the preceding amber telegraph. See D5.
- Wiring: snippet only. `drawCachedLake(wet)` (wet-keyed cache,
  slot 0). The lake branch goes FIRST, immediately after the two
  ground boxes and before the Market if, so the generic non-Market
  else branch (blue canal trace, Kelley marker, Copper Spoon table)
  does NOT run on the lake. This ordering interacts with every other
  scene's wiring (Canal and Portland gate inside the else branch);
  the coordinator designs the merged drawDistrict dispatch. See D7.
- The water gains no collision or physics; the trigger stays on land.

### 10. Kelley, Canal, and other cross-area notes

Cross-area kits and systems that touch every area are listed under
"Cross-cutting landed work" below, not repeated per area. Two per-area
facts worth recording here: the Common is the densest area (5 boss
triggers plus 4 landmark examines plus 3 plaques in one 16 by 7.6
space) and its scene passed the tightest clearance audit in the set
(13 frozen trigger points, 2549 checks); the Lake is the only area
whose scene deliberately skips the generic district dressing, which
makes the merged drawDistrict dispatch a genuine integration decision
rather than a copy-paste (see D7).

## Cross-cutting landed work

### Player models: worker w03

- Changed `gameplay/models.h` (202 lines) plus new
  `tests/player_models_tests.cpp` (189 lines): 144 checks passed
  (re-run by me).
- `buildPlayerModel` now builds 13 base parts plus 1 to 4 marker
  parts: June 14, Theo 15, Wren 16, Sol 17. Per-player identity:
  secondary apron colours (June pale blue-white, Theo pale gold,
  Wren lavender, Sol pale green) chosen to read in grayscale as well
  as in colour; headwear (June headband, Theo cap, Wren hair, Sol
  bandana); back items for rear-view identity (June tasting spoon,
  Theo towel, Wren notebook, Sol ladle); face with two dark eyes;
  articulated legs and arms with walk swing, dodge crouch and lean,
  charge raise. Downed model is 5 parts (body, white cross, two
  outstretched arms).
- Cost: worst max-part player model is 1620 vertices; worst dynamic
  flush is 6708 vertices against the 8190 scratch limit.
- The pose inputs are designed so the cached GPU path can reproduce
  them from actor_pose.h tags, but that cached path is stream 1 and 2
  work, not w03 work. No device check of player readability.

### Boss models group A: worker w04

- `gameplay/bosses/regional_models_a.h` (229 lines): Kettle Warden
  24 parts, Census Hen 26, Glassbeak 22, Rail Conductor 25, Brine
  Matriarch 27; per-model part budget 28. Each has head, eyes, beak,
  feet, a telegraph wind-up pose, and distinct signature colours.
- `tests/boss_models_a_tests.cpp` (117 lines): 468 checks passed
  (coordinator log). One real bug found and fixed during verification
  (Rail flag pole 2.8 tall, changed to cylinder).
- Wiring: snippet only, not applied. native.cpp drawRegionalFight,
  std::get_if per encounter type, state ring and health bar kept,
  generic-box fallback kept for other bosses including the Golden
  rematch. Not compiled in place; not run on a device.

### Boss models group B: worker w05

- `gameplay/bosses/regional_models_b.h`: Chalk Comb 21, Lattice
  Bantam 23, Blizzard Broody 19, Orchard Hen 20, Chimney Rooster 22
  parts; part budget 24. Each has head, beak, eyes, crest, wings,
  telegraph wind-up, tail, legs, and signature props. No health bar
  inside the models; drawRegionalFight draws its own.
- `tests/boss_models_b_tests.cpp`: 521 checks passed (coordinator
  log), clean under -Wall -Wextra -Werror. Two real bugs caught and
  fixed (boxMesh half-size versus full-size: Lattice bars 3.72 to
  0.93, Chalk ruler 1.8 to 0.7).
- Wiring: snippet only, type-checked in an isolated throwaway TU,
  not compiled inside native.cpp. Must merge with w04 and w06 into
  ONE drawRegionalFight dispatch chain (single drewModel flag,
  single fallback box).

### Boss models group C: worker w06

- `gameplay/bosses/regional_models_c.h` (232 lines): Bellringer 12,
  Archivist Chick 14, Broth Broker 13, Lantern Fowl 12, Chashu
  Emperor 21, Tonkotsu Titan 16, Truffle Tyrant 14 parts; budget 24
  parts and 2000 triangles each. Telegraph poses: bell swings,
  Lantern pupil widens 0.09 to 0.16. Pig bosses confirmed from the
  registry: Chashu Emperor, Tonkotsu Titan, Truffle Tyrant.
- `tests/boss_models_c_tests.cpp` (140 lines): 130 checks passed
  (coordinator log, re-verified fresh by the coordinator after a
  shared /tmp binary was overwritten by another worker; workers must
  use unique /tmp names).
- Wiring: snippet only, type-checked in a standalone TU
  (WIRING_OK), not compiled inside native.cpp. Merge with w04 and
  w05 as above.
- With groups A, B, and C, all 17 regional and pig bosses now have a
  model builder in some worker copy. The Golden Chicken keeps its
  existing articulated model. Susano has no new model in this set.

### Vistas: worker w16

- `gameplay/vistas.h`: 6 distant markers, background-only,
  walkable false, trigger false. Bancroft Tower 108, Mechanics Hall
  96, Union Station 144, Elm Park 264, Green Hill Park 276, AAS 120
  triangles; total 1008. Per-area: Common 468, Portland 144, Market
  276, Norwich 120.
- `tests/vistas_tests.cpp`: 421 checks passed (coordinator log).
- Wiring: snippet only. native.cpp drawDistrict, after the
  Market/non-Market if/else, before the details loop:
  buildAreaVistaModel plus drawModel if non-empty.
- Dependency risk: vistas.h includes procedural_textures.h from the
  in-flight renderer work (streams 1-2). Confirm that header lands
  in the integrated tree or the compile fails.

### City-life pedestrians: worker w17

- `gameplay/pedestrians.h` (about 340 lines): PedestrianCrowd with
  step and draw, cap 4 per outdoor area and 0 in Technocopia
  interiors, 8 distinct looks via seeded shuffle, deterministic from
  (area, day), transient, never saved.
- `tests/pedestrians_tests.cpp`: 720,354 checks passed (coordinator
  log), including a 2000-tick clearance sweep in all 8 outdoor areas.
  Clearance: lane |z| under 1.2 clear; sidewalk bands z -2.8 to -2.0
  and 2.0 to 2.8; 2.0 from all 38 keep-out spots (boss and landmark
  triggers plus roster NPC talk spots); 1.3 from gate centres;
  outside central circle r=1.5; out of the Market counter zone
  z under -2.9. A refused step picks a new same-band waypoint.
- Deliberate deviation flagged by the worker: the crowd does NOT call
  AmbientPedestrian::step(); stepPedestrian reimplements the same
  pause and speed behaviour with clearance checks. The struct and
  generator are unchanged; no worcester_npcs.h change needed.
- Wiring: snippet only (session.h fields plus step in the exploring
  branch after npcs.step, rebuild on area or day change; native.cpp
  drawDistrict drawModel before the player-walker loop). The session.h
  edit is a gameplay-header change (fields plus step call) but no
  save-format change (transient, never saved). No device draw check.

### Street furniture and signage kit: worker w19

- `gameplay/street_kit.h` (about 21 KB): 15 builders (post and
  hanging lanterns, market and shopfront awnings, blade and wall signs
  with abstract pale-bar lettering only, benches, planters, crosswalk
  strips, bollards, utility pole base). Demo model 956 triangles
  against an 1100 budget.
- `tests/street_kit_tests.cpp` (about 16 KB): 485 checks passed
  (coordinator log; CMake single-target verification 1/1 passed,
  then CMakeLists.txt restored, diff empty).
- Placement helper for scene streams: streetValidatePlacement,
  streetPropRadius, streetFacadeOutsideWalkBounds; rules radius 2.0
  plus prop radius for triggers, 0.3 plus prop radius for gates,
  2.4 lane clear, walk bounds. No area trigger list hardcoded.
- Name collision found and fixed: buildBladeSign already exists in
  material_kit.h:452; the worker renamed to buildStreetBladeSign and
  buildStreetBladeSignTall. No integration action needed.
- Awnings dip up to 0.3 below their mount origin; place at y 1.1 or
  above. No device check; no grayscale or red-green check; real scene
  placement audit belongs to the scene streams.

### Lighting and atmosphere: worker w20

- `gameplay/atmosphere.h` (16,204 bytes): time-of-day tint with 9
  keyframes over minuteOfDay, wet sheen, rain params, fog, contrast;
  computeAtmosphere() runs once per frame.
- `tests/atmosphere_tests.cpp` (11,781 bytes): 9339 checks passed
  (coordinator log).
- `docs/atmosphere-shader-unlanded.patch` (6,119 bytes): UNLANDED,
  for stream 1. Uniforms atmosphereTint, atmosphereBrightness, and
  fogColour in gfx.h plus game.vert lit-model path only; legacy box,
  telegraph, rain, and contact-shadow paths unchanged; game.frag
  unchanged. Vulkan push-constant plumbing is stream 1's decision.
- Key design finding, tested: telegraph rings stay UNTINTED (legacy
  box path) while the ground is tinted; both-tinted red contrast fell
  to 1.28 at 00:00, while the shipped-path night red contrast stays
  above 3.5. Tests assert the shipped path every minute.
- No device check (telegraph and HUD readability at noon, dusk, and
  night, in clear and rain, interiors dry). The patch is unlanded and
  uncompiled against the real shaders.

### Render-cost harness and budgets: worker w21

- Extended `tests/render_cost_tests.cpp` (scene and model section
  added; kit harness section untouched): 3126 checks passed
  (coordinator log).
- Added `docs/visual/render-budgets.md`: all budgets, frame budget,
  host versus device, PERF-01 through PERF-20, open cache-slot
  decision.
- Harness numbers: 23 per-slot budgets plus 10 per-area caps (sum
  30500, total binds at 25000); synthetic area total 23988 under
  25000; floor 6 and Southbridge sub-budget sums exceed their area
  totals (the area total binds); cache slots 6 of 6 occupied
  (counter 0, hall 1, players 2-5); facade swap decision OPEN; worst
  dynamic flush 7392 vertices inside the 8190 scratch limit.
- Integration conflicts, see D3 and D6: the test file is touched by
  BOTH the in-flight renderer agent (kit harness) and w21 (scene
  section); diff and merge at integration, overwrite neither.
  material_kit.h states the cache scheme as decided (one combined
  model per area swapped into slot 0 outside the Market, merged into
  the hall in the Market) while the harness treats it OPEN per the
  scene contract; coordinator decision needed. material-kit.md:192
  says the test has 2844 checks; it now has 3126; update the count
  at integration.
- Caveat: synthetic totals are a standalone proof, not real geometry;
  real scene counts are wired at integration. All device items
  IMPLEMENTED_UNVERIFIED.

### Shared test utilities and test matrix: worker w22

- `tests/visual_test_util.h` (header-only helper): modelTriangles,
  sameModel, assertModelWithinBudget, assertNoPropInTrigger,
  assertClearOfGates, assertDistinctPalettes, assertDeterministic;
  kTriggerRadius, kGateClearance, kMinLaneWidth.
- `tests/visual_test_util_tests.cpp`: 51 checks passed (coordinator
  log).
- `docs/visual-test-matrix.md`: 18 visual suites with coverage,
  budget source, and registration status. Other suites in the matrix
  are naming proposals, not established facts; the boss A/B/C split
  is not assigned in the matrix.
- Registration snippet given (CMake, runner visual-test-util,
  run-visual-test-util.cmd following the run-visuals.cmd pattern,
  NOT run on Windows). Coordinator applies at integration. The helper
  is consumed by other streams' tests at integration; their tests
  were written standalone, so no retro-fit is needed unless they
  duplicate helpers.

### World first slice (Della, Ilya, Anselm): worker w18, design only

- `docs/world-first-slice-design.md` (304 lines) and
  `docs/world-first-slice-unlanded.patch` (553 lines). DESIGN AND
  PREP ONLY. Nothing has landed; the implementation exists only as
  the unified diff. Do not apply, commit, or push it without Boss's
  explicit word on the save-format route.
- The patch implements the roster route in full: RTNPC v2 to v3
  (9 NPCs by 6 numbers; save writes "RTNPC 3"; loader accepts v1,
  v2, v3; size bound 2048 to 4096) and RTNPCMEM v1 to v2 (subjects
  18 to 21; save writes "RTNPCMEM 2"; loader accepts v1 and v2).
  The alternative (walk-up speakers in conversations.h) costs no
  save change but consequences would not persist across Continue.
- NPC visual identity pattern (one distinguishing part per NPC) is
  established by this slice and is the pattern pedestrians reuse, so
  the slice gates the pedestrian visual work. See D2.

### What did NOT land anywhere (checked by diff)

- No worker copy contains a merged or integrated tree; every landed
  file exists in exactly one worker copy.
- No scene, model, vista, pedestrian, atmosphere, or polish wiring
  snippet has been applied to native.cpp, session.h, CMakeLists.txt,
  or any .cmd runner in any copy I checked. All wiring is snippet
  text in headers, tests, or the coordinator log.
- No Android build, no APK, no Pixel install, no screenshot, no frame
  time, no thermal reading exists from any re-haul stream.
- The base snapshot already contained the in-flight renderer files
  (mesh.h UVs and materials, material_kit.h 706 lines, game.vert and
  game.frag). Those are streams 1-2 work, not round-2 findings.

## (2) Updated QA matrix

States: HOST-VERIFIED means a host test in a worker copy passed and
asserts the property structurally (budget, clearance, determinism,
colour or contrast arithmetic). It never means device-verified.
IMPLEMENTED_UNVERIFIED means the code or design exists in a worker copy
but the check needs a device (rendered frame, screenshot, input, or
measurement). NOT RUN means no check exists yet in any form. Nothing
is marked device-verified: zero device results exist.

Counts: 41 items total. HOST-VERIFIED 20. IMPLEMENTED_UNVERIFIED 18.
NOT RUN 3. Device-verified 0.

| ID | Area / subsystem | Must stay true | Evidence | State |
|---|---|---|---|---|
| Q2-01 | Market | Hall shell plus stalls and counter props inside budget; frozen coordinates, trigger, gate, and counter clearance hold | w07 market_scene_tests, 159 checks, shell 1296/2500, props 480/800; re-run by me | HOST-VERIFIED |
| Q2-02 | Canal | Combined scene and micro-props inside budget; frozen coordinates and clearance hold; no lock count asserted | w08 canal_scene_tests, 1909 checks, scene 3368/3500, micros 356/400; re-run by me | HOST-VERIFIED |
| Q2-03 | Kelley | Peanut, shopfronts, three-decker inside budget; north gate and cut-through clear; 2.0 trigger and 0.3 gate clearance hold | w09 kelley_scene_tests, 932 checks, combined 2576/3800; re-run by me | HOST-VERIFIED |
| Q2-04 | Common | Fountain plus City Hall, paths plus monuments plus trees, and Convergence disc inside budget; 13 frozen triggers clear; disc gated | w10 common_scene_tests, 2549 checks, combined 3072/4100, disc 264/400; re-run by me | HOST-VERIFIED |
| Q2-05 | Portland | Printers, station vista, dressing inside budget; frozen coordinates hold | w11 portland_scene_tests, 529 checks, total 2136/3000; re-run by me | HOST-VERIFIED |
| Q2-06 | Technocopia | Lobby, props, stations, floor 6 inside budget; tabletop props at most 0.25 high, ducts at least 2.3 up, aisles at least 2.4 wide | w14 technocopia_scene_tests, 429 checks, lobby 612/1800, floor 6 1472/3000; re-run by me | HOST-VERIFIED |
| Q2-07 | Southbridge | Three facades plus lunch car and chimneyworks inside budget; mural is original placeholder with rights field; no trademark wording, no year, no operating-status claim | w12 southbridge_scene_tests, 677 checks, combined 1108/3000; coordinator log, NOT re-run by me | HOST-VERIFIED |
| Q2-08 | Norwich | Scene inside budget; AAS placard states true 185 Salisbury Street; film stand is removable; west endpoint closed, east gate works | w15 norwich_scene_tests, 135 checks, 1800 with stand / 1764 without; re-run by me | HOST-VERIFIED |
| Q2-09 | Lake | Water, bank, brine inside budget; no water collision or physics; trigger stays on land | w13 lake_scene_tests, 1521 checks, total 1120/2300; re-run by me | HOST-VERIFIED |
| Q2-10 | Vistas | Six vistas background-only, walkable false, trigger false; per-area totals hold | w16 vistas_tests, 421 checks, total 1008; coordinator log | HOST-VERIFIED |
| Q2-11 | Players | 13 base parts plus markers; per-player apron, headwear, back item; secondary colours distinct in grayscale; worst dynamic flush inside scratch | w03 player_models_tests, 144 checks, worst flush 6708/8190; re-run by me | HOST-VERIFIED |
| Q2-12 | Bosses A | Kettle Warden, Census Hen, Glassbeak, Rail Conductor, Brine Matriarch each inside part budget with wind-up pose | w04 boss_models_a_tests, 468 checks; coordinator log | HOST-VERIFIED |
| Q2-13 | Bosses B | Chalk Comb, Lattice Bantam, Blizzard Broody, Orchard Hen, Chimney Rooster each inside part budget with wind-up pose | w05 boss_models_b_tests, 521 checks; coordinator log | HOST-VERIFIED |
| Q2-14 | Bosses C | Bellringer, Archivist Chick, Broth Broker, Lantern Fowl, Chashu Emperor, Tonkotsu Titan, Truffle Tyrant each inside part budget with wind-up pose | w06 boss_models_c_tests, 130 checks; coordinator log, re-verified fresh | HOST-VERIFIED |
| Q2-15 | Bosses | Telegraph wind-up poses readable from the fixed oblique camera in clear and rain | No rendered frame exists; poses exist only as header geometry | IMPLEMENTED_UNVERIFIED |
| Q2-16 | Street kit | 15 builders build; demo inside budget; placement helper enforces trigger, gate, and lane rules | w19 street_kit_tests, 485 checks, demo 956/1100; coordinator log | HOST-VERIFIED |
| Q2-17 | Market polish | Polish kit builds inside its own 2200 cap; stall framing, slats, brass, lantern, seams, shadow discs as specified | w24 polish_kit_tests, 839 checks, polish 2088/2200; coordinator log; merged hall 2772 exceeds the 2500 contract target, see D4 | HOST-VERIFIED |
| Q2-18 | Pedestrians | Crowd cap 4 outdoors, 0 indoors; 2.0 from 38 keep-out spots; lane clear; deterministic from area and day; never saved | w17 pedestrians_tests, 720354 checks incl. 2000-tick sweep; coordinator log | HOST-VERIFIED |
| Q2-19 | Atmosphere | Time-of-day tint, wet sheen, fog, contrast compute per frame; telegraph path stays untinted; shipped-path night red contrast above 3.5 | w20 atmosphere_tests, 9339 checks; coordinator log; shader patch UNLANDED | HOST-VERIFIED |
| Q2-20 | Budgets | Per-area caps and total bind hold; worst dynamic flush inside scratch; slots accounted | w21 render_cost_tests, 3126 checks, synthetic total 23988/25000; coordinator log | HOST-VERIFIED |
| Q2-21 | Test utils | Helper asserts (budget, trigger, gate, palette, determinism) work; 18-suite matrix documented | w22 visual_test_util_tests, 51 checks; coordinator log | HOST-VERIFIED |
| Q2-22 | Market visual | Five stalls visibly distinct; yellow awning and brick facade read at 900p; no opaque prop hides chicken telegraphs or the 4-player HUD | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-23 | Canal visual | Buried canal reads as inlay, not a river; both boss entrances locatable; canal marker readable; rainy Canal shot | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-24 | Kelley visual | Double-oval organisation recognised without cars; peanut reads instantly; grayscale shot passes | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-25 | Common visual | Fountain reads as boy on turtle atop rectangular pink-granite basin; telegraphs visible on grass and paving, including for colourblind players | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-26 | Portland visual | Printing loft visually distinct from station vista; Technocopia entry obvious; rail encounter unobstructed | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-27 | Technocopia visual | Lift findable without UI guessing; lobby not confused with floor 6; five stations identifiable without wall text; pH and ratio readable | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-28 | Southbridge visual | Each of the three sites identifiable from a 900p screenshot without reading labels; Totality shows factual attribution with original placeholder art | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-29 | Norwich visual | Reads as normal downtown Worcester, not a film set; AAS labelled with true 185 Salisbury Street; west endpoint closed, east gate works | No screenshot exists | IMPLEMENTED_UNVERIFIED |
| Q2-30 | Lake visual | Lake reads as long, inland, navigable; boss legible without relying on coloured water; shore-with-boss shot in clear and rain | Analytic contrast only (amber passes, red weak, see D5); no rendered frame | IMPLEMENTED_UNVERIFIED |
| Q2-31 | HUD/telegraph | HUD and telegraphs readable at 900, 720, and 540 internal rendering heights; grayscale and red-green deficiency simulation pass, all areas | No screenshots at any height; no simulation on rendered frames | IMPLEMENTED_UNVERIFIED |
| Q2-32 | Occlusion | No new prop occludes a trigger, gate plate, NPC talk spot, or boss telegraph from the fixed camera angle | Host clearance asserts exist; rendered occlusion never checked | IMPLEMENTED_UNVERIFIED |
| Q2-33 | PERF-01..20 | Frame times on device per performance-checkpoints.md (sustained 30 FPS, 33.33 ms budget; P50/P95 at or below 33.33 ms; investigate P99 above 50 ms) | No device run; PERF-04 host-only to date; PERF-15 content-blocked for 11 of 14 bosses; PERF-19 content-blocked (downtown geography missing); recheck both before running | IMPLEMENTED_UNVERIFIED |
| Q2-34 | Thermal | 30-minute live soak, thermal status and headroom; render-scaling fallback 900/720/540 live with HUD text at window resolution; no sustained thermal frame loss in rain traversal | No device measurement; audit quotes short frozen charging probes only, thermal status 0 | IMPLEMENTED_UNVERIFIED |
| Q2-35 | Save/Continue | Save and Continue intact after the re-haul; no save-format change; Convergence disc hidden until unlocked; Technocopia research quest logic intact | No device run; host note: no landed visual stream changes a save record, and the w18 save-change patch is UNLANDED | IMPLEMENTED_UNVERIFIED |
| Q2-36 | Lifecycle | All new GL resources released and recreated on context loss; no raw pointers into ephemeral world data; no new nonrecoverable JNI/GL or Android lifecycle behaviour | No device run | IMPLEMENTED_UNVERIFIED |
| Q2-37 | Input | Physical two-controller smoke per re-hauled area; four-controller isolation only if hardware is available; single-player and four-actor fixtures | No device run | IMPLEMENTED_UNVERIFIED |
| Q2-38 | Interiors dry | No rain draw masks, puddles, or wet actors inside the Market hall or either Technocopia interior, including an indoor transition while it rains outside (PERF-10) | No device run | IMPLEMENTED_UNVERIFIED |
| Q2-39 | No cars, no rights violations | Asset scan of the merged tree: no vehicle geometry, no uncleared art, mural rights field present | No merged tree exists to scan; per-scene host asserts only (Kelley and Portland assert no vehicle) | NOT RUN |
| Q2-40 | Full regression | All suites green on the integrated tree (142 base plus 19 new, expected 161) plus Android build | No integration has happened; no integrated tree exists | NOT RUN |
| Q2-41 | First slice | Della, Ilya, Anselm with one distinguishing part each; consequences persist or are explicitly walk-up only | Design and unlanded patch only (w18); Boss route decision pending, see D2 | NOT RUN |

Round-1 matrix comparison: round 1 had 22 rows, all Pass/Fail blank
(NOT RUN), because no re-haul code existed. Round 2 has 41 items: 20 are
now HOST-VERIFIED on structural properties, 18 remain
IMPLEMENTED_UNVERIFIED pending a device, and 3 are NOT RUN. The move from
round 1 to round 2 is a move from "planned" to "host-built and
host-tested", not a move toward device verification. Device-verified
remains 0 in both rounds.

## (3) Remaining device-verification items per area

Every item below needs a Pixel run. None has one. The minimum acceptance
shots from round 1 (PDF section 18, p. 23) still apply unchanged: each at
900p Balanced, 720p Performance, and 540p thermal fallback where
supported; day and rain for exteriors; nighttime if the game clock
supports it; clean screenshot and HUD-on screenshot.

### Market

- Exterior entrance shot; counter and Mabel close shot; Golden Chicken
  phase telegraph shot. Five stalls visibly distinct; yellow awning and
  brick facade read at 900p.
- Boss telegraphs and 4-player HUD readable with the hall and polish
  geometry in place, clear and rain (rain must not appear indoors).
- PERF-01 (exterior idle), PERF-02 (interior and counter), PERF-03/04/05
  (Golden phases 1/2/3), PERF-06 (four-player Golden). PERF-04 is
  host-only to date.
- Grayscale and red-green deficiency checks on telegraphs, counter
  affordances, and HUD.
- Frame times and thermal over a live Market session; render-scaling
  fallback live.

### Canal District

- Rainy Canal screenshot with the canal line: buried canal must read as
  a blue stone inlay, not a river, and not be confused with the old blue
  paving strip at (2.4,-2) if both survive integration (see D7).
- Both boss entrances (pressure house (5,-2), broth lab (-5,-2))
  locatable; canal marker readable; check the shipped marker text
  against the D1 lock-count decision.
- PERF-07 (Market to Canal transition), PERF-09 (heavy rain outdoors),
  PERF-15 (regional boss encounter; recheck the content block first).
- Grayscale and red-green checks on the inlay, entrances, and telegraphs.
- Frame times and thermal in rain.

### Kelley Square

- Grayscale top-oblique screenshot: the peanut double-oval must read
  instantly without cars. This is the one grayscale check the PDF
  explicitly requires (p. 10).
- Controller traversal: all gates (west, east, north to the Common)
  traversable; scooters cannot clip island boundaries; scooter
  mount/dismount on dodge still works.
- Chashu entry locatable; Ana and Ben (0,0) reachable; Stuggle Brother
  afternoon wander unobstructed.
- Grayscale and red-green checks on the peanut, crosswalks, and
  telegraphs. Frame times and thermal.

### Worcester Common

- Fountain screenshot with readable banner: boy on turtle atop a
  rectangular pink-granite basin, from the default camera.
- Telegraphs visible on grass and paving, including for colourblind
  players; grayscale and red-green simulation shots.
- Convergence disc hidden until unlocked (quest flags plus event
  screenshot); all 3 encounter markers and statue unobscured.
- PERF-11 (Common on device). Frame times and thermal in the densest
  area (5 bosses, 4 examines, 3 plaques).

### Portland Street

- Screenshot with the printing block plus the distant station: the two
  must be visually distinct; Technocopia entry obvious; rail encounter
  unobstructed.
- Union marker, Rail Conductor, Census Hen, and Technocopia entry
  independently interactable (multiple interaction route checks).
- PERF-13 (Technocopia research interaction). Grayscale and red-green
  checks. Frame times and thermal.

### Technocopia lobby and floor 6

- Transition smoke: entrance to lobby to floor 6 to lobby to outside;
  save and Continue intact.
- Lift findable without UI guessing; lobby not confused with floor 6;
  no real security or access details modelled (content inspection).
- Five stations identifiable without wall text; pH and ratio activities
  readable; 1-4 players can gather at a station without hiding
  controls; tabletop props and overhead ducts keep sight lines from
  the oblique camera.
- Interiors dry during rain (PERF-10). Grayscale and red-green checks
  on station indications (numbers and icons, never hue alone).
- Frame times and thermal.

### Southbridge Street

- Three-site lineup screenshot at 900p: Miss Ramen, Totality wall,
  Hurricane Betty's each identifiable without reading labels.
- Totality interaction shows factual attribution with original
  placeholder art; rights manifest check (OriginalPlaceholder field).
- Miss Ramen, Totality, and Betty's interactions independent
  (tap and controller tests). PERF-19 recheck first (listed as
  content-blocked in round 1).
- Grayscale and red-green checks. Frame times and thermal.

### Norwich Street

- Plaque screenshot: AAS labelled with the true 185 Salisbury Street
  location and condensed-map stand-in note; film stand reads as a
  temporary 2024 production notice, not permanent set dressing.
- Traversal: west endpoint closed, east gate to the Common works.
- Area reads as normal downtown Worcester, not a zombie set.
  Grayscale and red-green checks. Frame times and thermal.

### Quinsigamond Lake

- Shore-with-boss screenshot in clear and rain; lake reads as long,
  inland, navigable; boss legible without relying on coloured water.
- Telegraph contrast validated on rendered frames in clear and rain,
  not just analytically: the red execute ring is weak on luminance
  alone (1.32 clear, 1.67 rain) and must be checked by eye plus
  simulation (see D5).
- West gate to Southbridge Street visible; no water collision added;
  trigger stays on land. Grayscale and red-green checks. Frame times
  and thermal.

### Cross-area device items (all areas)

- PERF-08 (repeated world traversal), PERF-12 (historical map with
  discoveries), PERF-14 (Bowl Builder, four players), PERF-16 (Susano
  stages 1-5, synthetic fixture only, campaign reachability not
  proven), PERF-17 (Broth Walker), PERF-18 (NPC-heavy environment),
  PERF-20 (30-minute thermal and memory soak).
- Baseline numbers the device runs must beat or match (quoted from
  round 1, not measured by this worker): best measured submission time
  was a 5-minute render-only fixture (4 player models, phase-2
  chicken, 240 eggs, simulation frozen) at 14.653 ms mean submission
  wall time, 13 draws, 216,960 dynamic-upload bytes; a 2-minute probe
  recorded 14.949 ms mean; the pre-optimisation baseline in the same
  frozen counter scene was 51.512 ms. These are submission wall time,
  not GPU execution time and not presented-frame time. GPU execution
  time is unavailable (no timer query backend). Live 4-player combat
  frame time, district traversal frame time, rain frame time, thermal
  behaviour over 30 minutes, and any P95/P99 on device are unmeasured
  and therefore not claimable.
- GL context loss: all new GL resources released and recreated;
  no raw pointers into ephemeral world data.
- No new nonrecoverable JNI/GL or Android lifecycle behaviour.
- Physical two-controller input smoke per area; four-controller
  isolation only if hardware is available; single-player and
  four-actor fixtures.

## (4) Open decisions carried forward

### D1. Canal lock count: 48 vs 49. OPEN, do not resolve here.

Unchanged from round 1. The repo registry fact says 49 granite locks
and the in-game Canal marker text says "45 miles, 49 locks, last toll
1848". The PDF (p. 6) says NPS reports 48 and some accounts enumerate
49 using different conventions, and instructs: use NPS 48 for signage
unless an alternate count is explicitly attributed, or omit the count.
Round-2 addition: w08 deliberately asserts no lock count anywhere in
the Canal scene or tests, so the scene cannot fail this check by
accident, but the in-game marker text is unchanged and the decision
still belongs to the stream that owns the Canal work, with Boss's word
where the fact register requires it. QA must fail the Canal row if 49
still appears unqualified after the decision.

### D2. RTNPC v3 route (first slice: Della, Ilya, Anselm). OPEN, gated on Boss's word.

Unchanged in status, advanced in preparation. w18 delivered a full
design (304 lines) and a complete unlanded patch (553 lines)
implementing the roster route: RTNPC v2 to v3 and RTNPCMEM v1 to v2,
with v1/v2 loaders kept. The walk-up alternative (no save change,
consequences do not persist across Continue) is described in the
design. Nothing lands until Boss picks one. Sequencing from
05-city-life-gaps.md section 3 still holds: build Della and Ilya
first, then Anselm; do not build the ambient pedestrian system until
this slice lands, because the slice establishes the NPC visual
identity pattern (one distinguishing part per NPC) that pedestrians
reuse. Note the tension this creates: w17 pedestrians are already
built as a transient crowd with 8 distinct looks, while the identity
pattern they are meant to reuse is still gated on this decision.

### D3. The 6 static cache-slot scheme. OPEN, decide at integration.

Unchanged in status, sharpened by two conflicting statements. GpuScene
has 6 static cache slots (gfx.h:24). The hall uses 1, the counter uses
1, players use 4 (indices 2-5); all 6 are occupied, none is free for a
per-area facade cache. The scene contract says decide in Sprint A: more
slots, a per-area swap on gate travel, or one combined static model per
area; do not grow the slot count without profiling the memory cost.
Round-2 conflict: material_kit.h states the scheme as decided (one
combined model per area swapped into slot 0 outside the Market, merged
into the hall in the Market) while the w21 harness treats it OPEN per
the contract. The coordinator must decide at integration. QA impact:
if the slot count grows, memory cost must be profiled and the PERF
checkpoints re-run on device. If a per-area swap is chosen, PERF-07
(gate travel) and PERF-08 (repeated traversal) become the gating
checks. Related stale-data note, unchanged: the worldText detail
literal ("Detail: high1 / mid1 / low1 / unloaded5") is stale (40
chunks, 1 high plus 1 mid plus 1 low leaves 37 unloaded, not 5); if
the HUD keeps a detail readout, it must be computed from
DistrictWorld::lod.

### D4. Market hall budget overrun: polish 2088 plus dry hall 684 is about 2772 vs the 2500 target. OPEN, coordinator decides at integration.

New in round 2. w07 shell (1296) plus props (480) is 1776, inside the
2500 hall-plus-stalls target. w24 polish alone is 2088 against its own
2200 cap. Merged polish plus dry hall (684) is about 2772, OVER the
2500 contract target. Options recorded by the coordinator: accept the
overrun, or drop flat floor dressing (tile seams 228 plus shadow discs
240 is 468) from the merged copy to reach about 2304, or keep polish
separate. If the overrun is accepted, the w21 harness Market-hall
budget assertion must be updated to match. No bench placement was
proposed by w24, so the merge also needs a placement decision.

### D5. Red execute-ring contrast weak on water: 1.32 clear, 1.67 rain. OPEN, needs a rendered-frame decision.

New in round 2 (from w13, analytic). The amber telegraph ring passes
3:1 against water including deuteranopia simulation (3.81 clear,
4.81 rain). The red execute ring does NOT pass 3:1 on luminance alone
(1.32 clear, 1.67 rain); it is distinguished by RGB distance (0.72)
and by the preceding amber telegraph. The w13 tests assert these as
measured values, not as a 3:1 claim. This is honest, but it leaves a
real readability question: a player who misses the amber cue, or a
red-green deficiency simulation on a rendered frame, may still fail to
read the execute ring on water. Decision needed: accept the
RGB-distance plus sequencing argument, strengthen the ring (thicker
ring, brighter red, added shape or icon cue), or accept it as a known
limitation with a recorded trade-off. The same question extends to
telegraphs on grass and paving (Q2-31); only the lake has numbers.
Related w20 finding: telegraph rings stay untinted while the ground is
tinted, because both-tinted red contrast fell to 1.28 at 00:00 while
the shipped-path night red contrast stays above 3.5. That design
choice must survive the shader landing (the atmosphere patch is still
unlanded).

### D6. Render-cost test merge and material-kit count. OPEN, integration task.

New in round 2. tests/render_cost_tests.cpp is touched by BOTH the
in-flight renderer agent (kit harness section) and w21 (scene section).
Diff and merge at integration; overwrite neither. Also update
docs/visual/material-kit.md:192, which says the test has 2844 checks;
it now has 3126.

### D7. Merged drawDistrict dispatch and generic dressing. OPEN, coordinator designs at integration.

New in round 2. The scene wiring snippets do not agree with each other:

- Lake (w13) goes FIRST, before the Market if, so generic dressing
  (blue canal trace, Kelley marker, Copper Spoon table) does NOT run
  on the lake.
- Canal (w08) and Portland (w11) gate inside the non-Market else
  branch, so generic dressing DOES still run under them; the Canal
  inlay and the old blue strip cross at (2.4,-2) and need an overlap
  review.
- Southbridge (w12) has its call site after the cross-street gate
  blocks, before the conversation-actors block, and generic dressing
  still draws there; removing it was out of scope.
- Norwich (w15) also sits after the cross-street gate block, before
  the conversation-actors comment.

The coordinator must design one merged dispatch: which areas skip
generic dressing, which keep it, and where each scene call goes. The
Common, Kelley, Market, and Technocopia call sites were not covered by
a wiring snippet in the material I read; confirm them at integration.
Until the dispatch exists, no area's "generic dressing removed" claim
is verifiable.

### D8. Southbridge graphicsMode gate and Norwich cached variant. OPEN, integration tasks.

New in round 2. (a) w12's Southbridge call site has no graphicsMode 2
or above gate, unlike Canal, Portland, and Lake. Verify the cached
path is valid in all graphics modes or add the fallback at
integration. (b) w15's Norwich snippet uses per-frame drawModel, not
the cached slot-0 variant. The cached variant needs a coordinator
decision (revision keying for shared slot 0, stale-cache collision
risk); the coordinator writes it at integration following the Canal
and Portland pattern. (c) Norwich facade-boundary exemption (south
wall at z about 4.8, 1.65 plan units from the machine shop trigger
(3,3)) needs coordinator confirmation.

### D9. Vistas dependency on in-flight renderer headers. OPEN, integration check.

New in round 2. vistas.h includes procedural_textures.h from streams
1-2. Confirm that header lands in the integrated tree from streams 1-2
before the final build, or the compile fails. The renderer sibling
agent (streams 1-2) was quiet 17-plus minutes at the coordinator's
last check; if it has not reported by checkpoint 1 (12:30), the
coordinator escalates to the parent.

### D10. Reference-pack gaps and rights. OPEN, unchanged from round 1.

No usable image was found for: Market interior photo; Burnside
Fountain close-up (boy-and-turtle figure and pink granite basin);
Harding Street street-level photo; Technocopia floor 6 interior (real
lobby layout also UNVERIFIED); Norwich Street photo. The scene
contract was written to be buildable without them, and round 2
confirms all five scenes were built without them; QA cannot verify the
affected details against a photo and must say so in the evidence for
each area. Related notes, unchanged: no Google satellite tiles were
downloaded (USGS aerials serve the same role, public domain);
portland-05.webp is WEBP, convert before use; greenhill-02.jpg shows
the Biotech Park area near Green Hill, not the park proper; George's
mural rights are NOT cleared, the game uses an original placeholder
and tracks the rights status as an asset field; George's sign photos
show "Established 1917" in one image while the fact register says the
diner opened in 1918 and the neon dates to 1938, so do not assert a
year in-game.

### D11. Other open items carried forward from round 1.

- Susano, Broth Walker, Stuggle Brother, and Turtle Boy render paths
  were not read in the Sprint A audit; their visual state is
  UNVERIFIED. Do not assume Susano has a model or that Stuggle
  Brother and Turtle Boy have distinct models. (Susano has no new
  model in the w04/w05/w06 set.)
- The PDF's source URLs [S01]-[S30] were not re-fetched in the audit
  or in round 2. Any fact used in a public release must be rechecked
  against its source at build time. Whether the Public Market's
  current vendor list still includes Kuru Kuru Ramen is UNVERIFIED.
- Union Station street number is DISPUTED (sources give both 2 and 34
  Washington Square); the game deliberately does not assert a number.
  Keep it that way. Union Station closure year is DISPUTED (boarded
  up 1972, closed 1974, abandoned in the 1970s); keep the vague form
  "abandoned in the 1970s".
- Green Hill Park acreage is DISPUTED (470, 480, 482.4, and 549 for
  the estate at Andrew Green's death); the game under-claims as
  "almost 500 acres" and must not assert a single number.
- Hurricane Betty's current operating status must never be asserted
  and must never enter dialogue, signage, or in-game documentation.
- The PDF's audit step 0 cites models.h at app/src/main/cpp/models.h;
  that path is wrong, it is at gameplay/models.h. Any QA or build
  script using the PDF's path will fail.
- The Vance accountability quest is designed, not implemented, and
  needs its own design pass and Boss's word; it must not be folded
  into the visual sprints. NPC distribution is lopsided: 5 of the 9
  roster NPCs are in the Market, 3 in the Canal, 1 in Kelley Square,
  and 0 in the other 7 areas. That is a city-life gap, not a
  visual-sprint defect, but it bounds what the re-haul alone can fix
  about the boss-hall feel.
- w07 registration and wiring handoff was incomplete (coordinator
  log): confirm the CMake block, run-market-scene.cmd, runner name,
  and native.cpp Market wiring from the w07 files at integration.
- w17 pedestrians deliberately do not call AmbientPedestrian::step();
  the deviation is flagged, not hidden, but the two step
  implementations must not drift apart unnoticed.
- w20 atmosphere shader patch is unlanded; stream 1 owns the uniform
  landing, and the uniforms must land once, not twice.
- w18 world-first-slice patch is unlanded; see D2.

## What this worker could not verify

- Whether any re-haul code is correct on a device. No Pixel was
  available to this worker. All frame times, thermal behaviour, and
  visual checks are IMPLEMENTED_UNVERIFIED or NOT RUN by design.
- Whether the worker copies I did not re-run (w04, w05, w06, w12,
  w16, w17, w19, w20, w21, w22, w24) actually pass as the coordinator
  log reports. I cite the log for those and say so in each entry; I
  re-ran w03, w07, w08, w09, w10, w11, w13, w14, and w15 myself.
- The merged tree. No integration has happened, so cross-stream
  interactions (drawDistrict dispatch, shared slot 0, render_cost
  merge, Market polish merge) are decisions and risks, not verified
  facts.
- The PDF's source URLs [S01]-[S30] were not re-fetched, matching the
  audit's own limitation.
- The 6-slot cache decision (D3) and the RTNPC v3 route decision (D2)
  have no decision record in the files read; both are recorded as
  open. The 48 vs 49 lock count (D1) is recorded as open per the task
  instruction and the fact register; it is not resolved here.
- Whether the in-flight renderer agent (streams 1-2) has delivered
  its final files; its headers were already in the base snapshot, and
  its status at the coordinator's last check was quiet for 17-plus
  minutes.

## Sources

- `~/workspace/ramen-time-workers/w23/docs/qa/visual-rehaul-qa.md`
  (round 1, 744 lines).
- `~/workspace/ramen-time-workers/coordinator-log.md` (161 lines).
- Worker copies w03 through w24, diffed file-by-file against this
  b07 base copy; headers and tests read directly for w03, w07, w08,
  w09, w10, w11, w12, w13, w14, w15, w16, w17, w18, w19, w20, w21,
  w22, w24 (w04, w05, w06 via the coordinator log plus header
  listings).
- Host re-runs by this worker into `/tmp/b07-qa2-*` binaries: Kelley
  932, Common 2549, Market 159, Canal 1909, Portland 529, Lake 1521,
  player models 144, Technocopia 429, Norwich 135 checks passed.
- Round-1 sources carried forward unchanged: 01-audit.md,
  02-fact-register.md, 03-scene-contract.md, 05-city-life-gaps.md,
  Ramen_Time_Visual_Guide_0_euuo.pdf, reference/manifest.md,
  reference/areas.md, docs/qa/performance-checkpoints.md,
  docs/qa/release-criteria.md.
