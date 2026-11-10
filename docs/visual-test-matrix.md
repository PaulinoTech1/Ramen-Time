# Visual test matrix: every landed visual suite in the re-haul (extended)

Coordinator note (2026-11-10): the 161 total in this doc covers the 19 original-stream suites (142 + 19). With the 4 backfill suites (area_dialogue, susano_cinematics, market_interior, area_dialogue_more) the gate is 165. The 'if all 20 land' wording below is corrected to 19 (there are 19 new suites, not 20).

Scope: the visual re-haul only. Graphics only, no gameplay changes. Frozen
gameplay (gates, trigger coordinates, NPC positions, walk bounds, save
formats RTWORLD 6 and RTNPC 2) is asserted by the existing suites and by
the clearance helpers, never moved by a visual suite.

Sources: budgets and frozen rules are from
`~/workspace/ramen-time-visual-rehaul/03-scene-contract.md` (cited as
"contract sec N" below); player and boss model targets are from
`04-sprint-a-plan.md` sec 4; pedestrian rules are from
`05-city-life-gaps.md` sec 2A; renderer limits are from `01-audit.md`.
The w22 matrix (`~/workspace/ramen-time-workers/w22/docs/visual-test-matrix.md`)
is the base this file extends: it listed 18 suites as naming proposals
plus the helper it delivered. All of those proposals have now landed as
code in worker copies w03-w24, except for the Technocopia split noted
in "Still proposals only" below. This file records the landed suites,
not the proposals.

Shared helper: every suite below uses `tests/visual_test_util.h`
(stream 22) for budget, trigger-clearance, gate-clearance, palette, and
determinism assertions, so the contract rules are asserted the same way
everywhere. The helper itself is suite `visual_test_util` below.

Verification method (this worker, c05): each test file was rebuilt
from its own worker copy with a targeted
`g++ -std=c++20 -O2 -I <worker> -I <worker>/gameplay -I <worker>/tests`
and run on this host. Binaries were written to unique `/tmp/c05-*`
paths. All 20 suites compiled clean and exited 0, and every check
count reproduced the coordinator log exactly. Total across all 20
suites: 744,718 checks. No suite was run on the Pixel and no suite
was run through MSVC, so every device-only aspect is
IMPLEMENTED_UNVERIFIED (see Status column).

Registration status: NOTHING in this matrix is registered in this
c05 copy. `CMakeLists.txt`, `tools/verify-gameplay.ps1`, and
`tools/build-and-test.sh` were not edited here, per the task. The
only suite already registered in the base snapshot is `render_cost`
(CMake lines 435-437, runner `render-cost` last in
`verify-gameplay.ps1`). All other suites list their ctest and runner
names as reported in the coordinator log; where a worker copy
contains no `run-*.cmd` file and no CMake snippet, the name is
marked PROPOSED in the table. The coordinator applies registration
at integration; the consolidated list is in the "Registration"
section below.

Naming convention checked: ctest names use underscores, runner
names in `verify-gameplay.ps1` use hyphens, test files are
`tests/<name>_tests.cpp`, runner files are `tests/run-<name>.cmd`.
Mismatches against that convention are flagged in the
"Cross-check mismatches" section below.

## Landed suites

| Suite | Source worker | Test file | ctest name | Runner | run-*.cmd | Checks (verified) | Budget asserted | Status |
|---|---|---|---|---|---|---|---|---|
| player_models | w03 | tests/player_models_tests.cpp | player_models | player-models | run-player-models.cmd (PROPOSED, file not in w03 copy) | 144 | About 1,500 vertices per player, 4 players max about 6,000 vertices per frame, inside the 8,190-vertex scratch buffer per flush (audit sec 1). Test reports worst dynamic flush 6,708 vertices. | HOST-VERIFIED (host run 144/144). Device render on the Pixel IMPLEMENTED_UNVERIFIED |
| boss_models_a | w04 | tests/boss_models_a_tests.cpp | boss_models_a | boss-models-a | run-boss-models-a.cmd (PROPOSED, file not in w04 copy) | 468 | Sprint plan sec 4: about 800-1,200 vertices per boss, one boss at a time. Per-model part budget 28. Actual parts: Kettle Warden 24, Census Hen 26, Glassbeak 22, Rail Conductor 25, Brine Matriarch 27. | HOST-VERIFIED (host run 468/468). Device telegraph readability and frame cost IMPLEMENTED_UNVERIFIED |
| boss_models_b | w05 | tests/boss_models_b_tests.cpp | boss_models_b_tests | boss-models-b | run-boss-models-b.cmd (PROPOSED, file not in w05 copy) | 521 | Sprint plan sec 4: about 800-1,200 vertices per boss. Per-model part budget 24. Actual parts: Chalk Comb 21, Lattice Bantam 23, Blizzard Broody 19, Orchard Hen 20, Chimney Rooster 22. | HOST-VERIFIED (host run 521/521). Device check IMPLEMENTED_UNVERIFIED. See mismatch M1: ctest name carries the _tests suffix, unlike boss_models_a and boss_models_c |
| boss_models_c | w06 | tests/boss_models_c_tests.cpp | boss_models_c | boss-models-c | run-boss-models-c.cmd (PROPOSED, file not in w06 copy) | 130 | Sprint plan sec 4: about 800-1,200 vertices per boss. Per-model budget 24 parts / 2,000 triangles each. Actual parts: Bellringer 12, Archivist Chick 14, Broth Broker 13, Lantern Fowl 12, Chashu Emperor 21, Tonkotsu Titan 16, Truffle Tyrant 14. Includes the 3 pig bosses (Chashu Emperor, Tonkotsu Titan, Truffle Tyrant). | HOST-VERIFIED (host run 130/130). Device check IMPLEMENTED_UNVERIFIED |
| market_scene | w07 | tests/market_scene_tests.cpp | market_scene | market-scene | run-market-scene.cmd (PROPOSED, file not in w07 copy) | 159 | Contract sec 1: hall shell and stalls one cached model under 2,500 triangles; counter props second cached model under 800 triangles. Actual: shell 1,296, props 480. | HOST-VERIFIED (host run 159/159). Device check IMPLEMENTED_UNVERIFIED. See caveat C1: combined with polish_kit the hall exceeds the 2,500 target |
| canal_scene | w08 | tests/canal_scene_tests.cpp | canal_scene | canal-scene | run-canal-scene.cmd (PROPOSED, file not in w08 copy) | 1,909 | Contract sec 2: two industrial facades plus one storefront variant under 3,500 triangles total; 8 instanced micro-props under 400 triangles. Actual: scene 3,368 (facades 2,520, pressure house 316, lab 176), micro-props 356. 132 triangles spare, TIGHT. | HOST-VERIFIED (host run 1,909/1,909). Device check IMPLEMENTED_UNVERIFIED |
| kelley_scene | w09 | tests/kelley_scene_tests.cpp | kelley_scene | kelley-scene | run-kelley-scene.cmd (PROPOSED, file not in w09 copy) | 932 | Contract sec 3: peanut floor and island kit under 1,500 triangles; perimeter shopfronts under 2,000 triangles; three-decker under 300 triangles. Actual: scene 2,576 triangles / 208 parts; three-decker 216 triangles / 18 parts. | HOST-VERIFIED (host run 932/932). Device check IMPLEMENTED_UNVERIFIED |
| common_scene | w10 | tests/common_scene_tests.cpp | common_scene | common-scene | run-common-scene.cmd (PROPOSED, file not in w10 copy) | 2,549 | Contract sec 4: fountain and City Hall silhouette under 1,200 triangles; paths, monuments, tree canopies under 2,500 triangles; Convergence disc separate gated model under 400 triangles. Actual: 1,068 / 2,004 / 264, combined 3,072. | HOST-VERIFIED (host run 2,549/2,549). Device check IMPLEMENTED_UNVERIFIED |
| portland_scene | w11 | tests/portland_scene_tests.cpp | portland_scene | portland-scene | run-portland-scene.cmd (PROPOSED, file not in w11 copy) | 529 | Contract sec 5: Printers Building under 2,000 triangles; Union Station vista under 400 triangles; ledger office and platform dressing under 600 triangles; total under 3,000. Actual: printers 1,656, station 180, dressing 300, total 2,136. | HOST-VERIFIED (host run 529/529). Device check IMPLEMENTED_UNVERIFIED |
| southbridge_scene | w12 | tests/southbridge_scene_tests.cpp | southbridge_scene_tests | southbridge-scene | run-southbridge-scene.cmd (content given in log, file NOT created in w12 copy) | 677 | Contract sec 8: three facade silhouettes under 1,200 triangles each, under 3,000 total cached; lunch car under 800 triangles. Actual: combined 1,108 triangles / 90 parts (Miss Ramen + lunch car 432, Totality wall + mural 316, Hurricane Betty's 204, chimneyworks 132). | HOST-VERIFIED (host run 677/677). Device check IMPLEMENTED_UNVERIFIED. See mismatch M2: ctest name carries the _tests suffix, unlike canal_scene, portland_scene, and lake_scene siblings |
| lake_scene | w13 | tests/lake_scene_tests.cpp | lake_scene_tests | lake-scene | run-lake-scene.cmd (PROPOSED, file not in w13 copy) | 1,521 | Contract sec 10: water and shore material under 1,000 triangles; bank kit and distance-LOD buoy set under 800 triangles; brine platform dressing under 500 triangles; area total under 2,300. Actual: water 168, bank 700, brine 252, combined 1,120. Telegraph contrast analytic only: amber ring 3.81 clear / 4.81 rain (passes 3:1 incl. deuteranopia); red execute ring weak on luminance alone (1.32 clear, 1.67 rain), distinguished by RGB distance and the preceding amber telegraph. | HOST-VERIFIED (host run 1,521/1,521). Rendered-frame contrast and device draw IMPLEMENTED_UNVERIFIED. See mismatch M3: ctest name carries the _tests suffix |
| technocopia_scene | w14 | tests/technocopia_scene_tests.cpp | technocopia_scene | technocopia-scene | run-technocopia-scene.cmd (PROPOSED, file not in w14 copy) | 429 | Contract sec 6: modular shell, door kit, and elevator one cached model under 1,800 triangles; five reusable interior props under 300 triangles. Contract sec 7: each station under 800 triangles (low and high-detail variants), under 3,000 total cached; bench tops 0.9-1.0 high, aisles at least 2.4 wide, tabletop props at most 0.25 high, overhead ducts at least 2.3 above the floor. | HOST-VERIFIED (host run 429/429). Device check IMPLEMENTED_UNVERIFIED. See "Still proposals only": the w22 matrix split this into two suites; it landed as one |
| norwich_scene | w15 | tests/norwich_scene_tests.cpp | norwich_scene_tests | norwich-scene | run-norwich-scene.cmd (content given in log, file NOT created in w15 copy) | 135 | Contract sec 9: two facades, one alley module, one placard, one optional film stand, under 2,000 triangles total cached. Actual: 1,800 triangles with stand / 1,764 without. | HOST-VERIFIED (host run 135/135). Device check IMPLEMENTED_UNVERIFIED. See mismatch M4: ctest name carries the _tests suffix |
| vistas | w16 | tests/vistas_tests.cpp | vistas | vistas | run-vistas.cmd (PROPOSED, file not in w16 copy) | 421 | Contract sec 5 (Union vista under 400 triangles), sec 3 (three-decker under 300), sec 4 (City Hall inside the under 1,200 fountain and City Hall model), sec 10 (lake shore inside the bank kit). Per-vista budget 400 triangles. Actual total 1,008 triangles; per-area Common 468 / Portland 144 / Market 276 / Norwich 120 (area totals across several vistas each, not single-vista counts). | HOST-VERIFIED (host run 421/421). Oblique-camera read, grayscale, and red-green deficiency checks IMPLEMENTED_UNVERIFIED |
| pedestrians | w17 | tests/pedestrians_tests.cpp | pedestrians | pedestrians | run-pedestrians.cmd (PROPOSED, file not in w17 copy) | 720,354 | City-life gaps sec 2A: bounded set per outdoor area (cap 4), 0 in Technocopia interiors; stay out of the central circle (radius 1.5), never block a gate, never enter a trigger radius, never stand on an NPC talk spot, never targetable. Clearance asserted by a 2,000-tick sweep in all 8 outdoor areas. | HOST-VERIFIED (host run 720,354/720,354). Device draw check IMPLEMENTED_UNVERIFIED. Session wiring (session.h fields + step call) is a gameplay-header change but no save-format change (transient, never saved) |
| street_kit | w19 | tests/street_kit_tests.cpp | street_kit_tests | street-kit | run-street-kit.cmd (PROPOSED, file not in w19 copy) | 485 | Sprint plan sec 1; per-prop budgets 72-144 triangles (post lantern 120, hanging lantern 84, market awning 84, shopfront awning 96, blade sign 120, tall blade sign 144, wall sign 84, bench 96, planter 120). Demo model 956 / 1,100 triangles. Placement rules: radius 2.0 + prop radius from triggers, 0.3 + prop radius from gates, 2.4 lane clear, inside walk bounds. | HOST-VERIFIED (host run 485/485). Device check IMPLEMENTED_UNVERIFIED. See mismatch M5: ctest name carries the _tests suffix |
| atmosphere | w20 | tests/atmosphere_tests.cpp | atmosphere_tests | atmosphere | run-atmosphere.cmd (PROPOSED, file not in w20 copy) | 9,339 | Contract global rules (weather outdoor only; telegraph and HUD readability, grayscale and red-green deficiency); audit sec 1 (rain max 96 streaks, 192 vertices, 3,072 upload bytes). Telegraph rings stay UNTINTED on the shipped path: both-tinted red contrast fell to 1.28 at 00:00, shipped-path night red contrast above 3.5. | HOST-VERIFIED (host run 9,339/9,339). Shader patch UNLANDED and device readability (noon/dusk/night, clear/rain, interiors dry) IMPLEMENTED_UNVERIFIED. See mismatch M6: executable is named `atmosphere`, not `atmosphere_tests`, while the ctest name is `atmosphere_tests` |
| render_cost | w21 (extended) | tests/render_cost_tests.cpp | render_cost | render-cost | run-render-cost.cmd (EXISTS in base, already registered) | 3,126 | Sprint plan sec 2; contract cross-area summary: total new static cached geometry under 25,000 triangles; per-frame dynamic geometry unchanged; scratch buffer never exceeds 8,190 vertices in a single flush; 6 static cache slots. Per-area caps sum 30,500, so the 25,000 total binds. Synthetic area total 23,988 under 25,000; worst dynamic flush 7,392 vertices inside 8,190; cache slots 6/6 occupied. | HOST-VERIFIED (host run 3,126/3,126). Already registered in base CMake lines 435-437 and verify-gameplay.ps1. Device side is the existing tools/gfx-probe.py scenes on the Pixel, IMPLEMENTED_UNVERIFIED. See caveat C2: w21's file must be MERGED with the in-flight renderer agent's version, not overwritten |
| visual_test_util | w22 | tests/visual_test_util_tests.cpp | visual_test_util_tests | visual-test-util | run-visual-test-util.cmd (snippet given in w22 matrix, file not in w22 copy) | 51 | No geometry budget of its own. Asserts the contract constants (radius-2 triggers, 0.3 gate clearance, 2.4 minimum lane) and the shared helpers: assertModelWithinBudget, assertNoPropInTrigger, assertClearOfGates, assertDistinctPalettes, assertDeterministic, sameModel, modelTriangles. | HOST-VERIFIED (host run 51/51). Registration snippet in the w22 matrix; coordinator applies at integration. See note N1: its ctest name carries the _tests suffix by its own documented snippet, unlike the short-name convention |
| polish_kit | w24 | tests/polish_kit_tests.cpp | polish_kit (UNCONFIRMED, see M7) | polish-kit | run-polish-kit.cmd (PROPOSED, file not in w24 copy) | 839 | Contract global rules (detail readout from `lod`); sprint plan sec 3 (Sprint B and C exits). Per-builder budgets: stall framing 120, wood slats 96, slat panel 96, brass trim 96, lantern cap 72, tile seams 240, contact-shadow discs 48, market stall 384, combined model 2,200. Actual combined model 2,088 / 2,200. | HOST-VERIFIED (host run 839/839). Device check, grayscale, and red-green deficiency re-check IMPLEMENTED_UNVERIFIED. See caveat C1: merged polish (2,088) + dry hall (684) = 2,772, OVER the 2,500 hall target; coordinator decision open |

## Still proposals only (from the w22 matrix)

These w22 proposal names did NOT land as separate suites. Do not
present them as landed.

| Proposal name (w22 matrix) | Status |
|---|---|
| scene-technocopia-lobby | PROPOSAL ONLY, superseded. Landed as part of the single `technocopia_scene` suite (w14), which covers both the lobby (contract sec 6) and floor 6 (contract sec 7). No separate lobby suite exists in any worker copy. |
| scene-technocopia-floor6 | PROPOSAL ONLY, superseded. Same as above: covered inside the single `technocopia_scene` suite (w14). No separate floor-6 suite exists in any worker copy. |

All other w22 proposal names landed, with renames: the w22 matrix
named scene suites `scene-<area>` (for example `scene-market`,
`scene-canal`); every landed scene suite is named `<area>_scene`
(`market_scene`, `canal_scene`, and so on). The w22 matrix named
model suites `player-models`, `boss-models-a/b/c` with hyphens in its
tables; the landed ctest names use underscores (`player_models`,
`boss_models_a`, `boss_models_b_tests`, `boss_models_c`) and the
runner names use hyphens, per the established convention.

## Cross-check mismatches

Checked for every suite: test file exists in its worker copy, source
header exists in its worker copy, ctest name uses underscores, runner
name uses hyphens. Test files and source headers exist for all 20
suites. The mismatches are in names and in missing runner files, not
in missing code.

- M1 boss_models_b (w05): ctest name is `boss_models_b_tests`
  (binary name with _tests suffix). Its siblings use the short name:
  `boss_models_a` (w04) and `boss_models_c` (w06). Either rename
  the ctest to `boss_models_b` at integration, or rename the other
  two to match; the short name matches the dominant base convention
  (`visuals`, `render_cost`, `market_space`, `models`).
- M2 southbridge_scene (w12): ctest name is
  `southbridge_scene_tests`, while canal_scene, portland_scene, and
  the proposed kelley/common/market/technocopia names use the short
  form. Same fix as M1: rename to `southbridge_scene` or rename the
  siblings.
- M3 lake_scene (w13): ctest name is `lake_scene_tests`, same
  _tests-suffix deviation as M2. Rename to `lake_scene` for
  consistency with canal_scene and portland_scene.
- M4 norwich_scene (w15): ctest name is `norwich_scene_tests`,
  same _tests-suffix deviation as M2/M3. Rename to `norwich_scene`.
- M5 street_kit (w19): ctest name is `street_kit_tests`, same
  _tests-suffix deviation. Rename to `street_kit`.
- M6 atmosphere (w20): ctest name is `atmosphere_tests` BUT the
  executable is named `atmosphere`, not `atmosphere_tests`. The
  CMake block must be `add_executable(atmosphere
  tests/atmosphere_tests.cpp)` plus `add_test(NAME atmosphere_tests
  COMMAND atmosphere)`; copying the usual
  `add_executable(<name>_tests ...)` pattern verbatim would build a
  binary named `atmosphere_tests` and break the worker's stated
  layout. Also note the ctest name itself carries the _tests suffix,
  unlike `vistas` and `pedestrians`.
- M7 polish_kit (w24): ctest name UNCONFIRMED. The log says only
  "CMake polish_kit_tests, run-polish-kit.cmd, runner 'polish-kit'",
  which reads as the binary name, not necessarily the ctest name.
  Confirm at integration whether the ctest is `polish_kit` or
  `polish_kit_tests`.
- M8 player_models, market_scene, kelley_scene, common_scene,
  technocopia_scene (w03, w07, w09, w10, w14): ctest and runner
  names are PROPOSED only. The coordinator log records no CMake
  block, ctest name, runner name, or .cmd file for these five; the
  standard pattern is assumed and must be confirmed from the worker
  files at integration (b12 checkpoint-1 plan was tasked with this).
- M9 runner files: NO worker copy contains a `run-*.cmd` file for
  its new suite. The only new-suite .cmd content that exists
  anywhere is text in the log: southbridge_scene and norwich_scene
  (content given, files NOT created). All 20 `run-*.cmd` files must
  be created at integration (or by the workers on request); none
  has been executed on Windows.
- M10 vistas (w16): `gameplay/vistas.h` includes
  `procedural_textures.h` from the in-flight renderer work
  (streams 1-2). Confirm that header lands in the integrated tree
  before the final build, or the vistas compile fails.
- M11 player_models (w03): the deliverable MODIFIED the shared
  `gameplay/models.h` (buildPlayerModel rewritten), it is not a new
  header. It lands by replacing `gameplay/models.h` wholesale, and
  it requires the in-flight renderer agent's upgraded 7-arg
  ModelPart (rough/metal/-1) and actor_pose.h tags. Verify the main
  clone's ModelPart signature matches at integration.
- M12 street_kit (w19): test needs both `-I .` and `-I gameplay`
  include paths (it includes `gameplay/procedural_textures.h` and
  `gameplay/street_kit.h` by repo-relative path). The CMake block
  must carry the repo-root include directory, as the other suites do.

## Caveats

- C1 Market budget tension (w07 + w24): market_scene shell 1,296 +
  props 480 = 1,776, inside the 2,500 hall target on its own. But
  polish_kit merged (2,088) + dry hall (684) = 2,772, OVER the 2,500
  target. Options per the log: accept the overrun, or drop flat
  floor dressing (tile seams 228 + shadow discs 240 = 468) from the
  merged copy to reach about 2,304. Coordinator decides at
  integration; if the overrun is accepted, the w21 render-cost
  harness Market-hall budget assertion must be updated to match.
- C2 render_cost merge conflict (w21): tests/render_cost_tests.cpp
  is touched by BOTH the in-flight renderer agent (kit harness, in
  the main clone) and w21 (scene section, in the w21 copy). Diff and
  merge at integration; do not overwrite either. Also
  docs/visual/material-kit.md:192 says the test has 2,844 checks;
  it now has 3,126; update the count at integration. Also
  material_kit.h states the cache scheme as decided (one combined
  model per area swapped into slot 0 outside Market, merged into
  hall in Market) while the harness treats it OPEN per
  03-scene-contract.md; coordinator decision needed.
- C3 canal inlay overlap (w08): the old blue paving strip and the
  new canal inlay cross at (2.4,-2) at slightly different heights;
  review the overlap before landing. The inlay passes through
  trigger centres at z=-2 by design (flat paving, max height 0.05,
  exempt from bounds audit like the existing blue paving).
- C4 southbridge graphicsMode gate (w12): the w12 call site has NO
  graphicsMode>=2 gate, unlike Canal/Portland/Lake which fall back
  to drawModel below mode 2. Verify the cached path is valid in all
  graphics modes or add the fallback at integration. Generic
  district dressing (blue canal trace, Kelley marker, Copper Spoon
  table) still draws in Southbridge; removing it was out of scope.
- C5 norwich cached variant (w15): the w15 wiring snippet uses
  per-frame drawModel, NOT the cached slot-0 variant. The cached
  variant needs a coordinator decision (revision keying for shared
  slot 0, stale-cache collision risk). Facade-boundary exemption
  also needs confirmation: south wall at z about 4.8 is 1.65 plan
  units from the machine shop trigger (3,3); the wall is outside
  walk bounds and has no interact, so it cannot swallow the trigger.
- C6 lake ordering (w13): the lake branch must come FIRST in
  drawDistrict, immediately after the two ground boxes and before
  the Market if, so the generic non-Market else branch does NOT run
  on the lake. This ordering interacts with every other scene's
  wiring (Canal/Portland gate inside the else branch); the
  coordinator designs the merged drawDistrict dispatch.
- C7 boss wiring merge (w04/w05/w06): the three boss groups must
  merge into ONE drawRegionalFight dispatch chain (single drewModel
  flag, single fallback box), not three separate chains.
- C8 canal lock count (w08): the 48 vs 49 locks fact conflict is NOT
  resolved. No lock count appears anywhere in the canal scene or
  its tests (grep verified no 49, no standalone 48). Still needs a
  decision.
- C9 atmosphere shader patch (w20):
  docs/atmosphere-shader-unlanded.patch is UNLANDED and uncompiled
  against the real shaders. Hand it to stream 1's shader work so
  the uniforms land once, not twice. Vulkan push-constant plumbing
  is stream 1's decision.
- C10 pedestrians deviation (w17): the crowd does NOT call
  AmbientPedestrian::step(); stepPedestrian reimplements the same
  pause/speed behaviour with clearance checks. Struct and generator
  unchanged; no worcester_npcs.h change needed.
- C11 street_kit rename (w19): buildBladeSign already exists in
  material_kit.h:452; the worker renamed its builders to
  buildStreetBladeSign / buildStreetBladeSignTall. No integration
  action needed.
- C12 No suite has a device check. Every "IMPLEMENTED_UNVERIFIED"
  above means: host test green, Pixel render (oblique camera read,
  grayscale, red-green deficiency, telegraph/HUD readability,
  frame cost) not done. That is Boss's hand on the Pixel.

## Registration

Exact three-piece pattern per suite (following the existing
`render_cost_tests` block at CMake lines 435-437 and the
`run-visuals.cmd` / `run-render-cost.cmd` pattern):

```cmake
add_executable(<binary> tests/<test_file>.cpp)
target_include_directories(<binary> PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME <ctest> COMMAND <binary>)
```

Runner file `tests/run-<runner>.cmd` (MSVC cl /std:c++20 /W4 /WX,
following `tests/run-visuals.cmd`), plus one entry in the
`tools/verify-gameplay.ps1` runner array. Nothing below was applied
in this c05 copy; the coordinator applies it at integration.

### Consolidated CMake registration list (in CMake order)

Order follows the anchor blocks stated in the coordinator log,
sorted by the anchor's line in the base `CMakeLists.txt`. Anchors
marked ASSUMED have no anchor in the log and are this worker's
placement by nearest thematic block; the coordinator confirms them.
Conflicts are flagged, not silently resolved.

1. market_scene: binary market_scene_tests, ctest market_scene,
   after market_space_tests (lines 38-40). Anchor ASSUMED.
2. boss_models_c: binary boss_models_c_tests, ctest boss_models_c,
   after lantern_fowl_tests (lines 200-202).
3. player_models: binary player_models_tests, ctest player_models,
   after models_tests (lines 227-229). Anchor UNCONFIRMED (no
   anchor in the log; standard pattern assumed).
4. boss_models_a: binary boss_models_a_tests, ctest boss_models_a,
   grouped with the boss suites after models_tests. Anchor
   UNCONFIRMED (no anchor in the log).
5. boss_models_b: binary boss_models_b_tests, ctest
   boss_models_b_tests (see M1; rename to boss_models_b to match
   its siblings), after models_tests (lines 227-229). CONFLICT: the
   log puts both player_models (item 3, unconfirmed) and
   boss_models_b after the models_tests block; the coordinator
   picks their relative order.
6. portland_scene: binary portland_scene_tests, ctest portland_scene,
   after environment_tests (lines 230-232).
7. street_kit: binary street_kit_tests, ctest street_kit_tests
   (see M5; rename to street_kit), after street_connectivity_tests
   (lines 260-262). Anchor ASSUMED.
8. common_scene: binary common_scene_tests, ctest common_scene,
   after worcester_common_tests (lines 275-277). Anchor ASSUMED.
9. lake_scene: binary lake_scene_tests, ctest lake_scene_tests
   (see M3; rename to lake_scene), after worcester_common_tests
   (lines 275-277). CONFLICT: same anchor block as common_scene;
   the coordinator picks their relative order.
10. canal_scene: binary canal_scene_tests, ctest canal_scene,
    after blackstone_canal_tests (lines 284-286).
11. southbridge_scene: binary southbridge_scene_tests, ctest
    southbridge_scene_tests (see M2; rename to southbridge_scene),
    after southbridge_npcs_tests (lines 329-331).
12. pedestrians: binary pedestrians_tests, ctest pedestrians,
    after worcester_npcs_tests (lines 377-379).
13. technocopia_scene: binary technocopia_scene_tests, ctest
    technocopia_scene, after technocopia_tests (lines 383-385).
    Anchor ASSUMED.
14. render_cost: ALREADY REGISTERED, lines 435-437, ctest
    render_cost, binary render_cost_tests. Confirm the lines
    survive integration; merge w21's scene section into the file
    (see C2), do not overwrite.
15. visual_test_util: binary visual_test_util_tests, ctest
    visual_test_util_tests, near render_cost (the w22 snippet cites
    the render_cost pattern at lines 435-437). Exact placement at
    the coordinator's call.
16. kelley_scene: binary kelley_scene_tests, ctest kelley_scene.
    No anchor in the log; placement at the coordinator's call.
17. norwich_scene: binary norwich_scene_tests, ctest
    norwich_scene_tests (see M4; rename to norwich_scene). No
    anchor in the log; placement at the coordinator's call.
18. vistas: binary vistas_tests, ctest vistas. No anchor in the
    log; placement at the coordinator's call.
19. atmosphere: binary atmosphere (NOT atmosphere_tests, see M6),
    ctest atmosphere_tests, test file tests/atmosphere_tests.cpp.
    No anchor in the log; placement at the coordinator's call.
20. polish_kit: binary polish_kit_tests, ctest polish_kit or
    polish_kit_tests (see M7, unconfirmed). No anchor in the log;
    placement at the coordinator's call.

Expected ctest total after integration: base build-and-test.sh
says 142 suites (in-flight renderer agent registered render-cost,
141 to 142). Each new suite bumps the count: 142 + 19 new suites
(render_cost is already counted) = 161, if all 19 land. The
coordinator computes the final count at integration.

### Consolidated verify-gameplay.ps1 runner list (additions)

Runner names, in ps1 order where the log gives an anchor; the rest
follow the same order as the CMake list above.

- visual-test-util: after 'visuals' (w22 snippet).
- boss-models-c: after 'lantern-fowl' (w06).
- boss-models-a, boss-models-b, player-models: no ps1 anchor in
  the log; place with the boss/model group (coordinator's call).
- canal-scene: after 'render-cost' (w08).
- southbridge-scene: after 'render-cost' (w12). Note: both
  canal-scene and southbridge-scene claim "after render-cost";
  the coordinator picks their relative order.
- pedestrians: after 'worcester-npcs' (w17).
- render-cost: already present, last in the base list; confirm it
  survives.
- market-scene, kelley-scene, common-scene, portland-scene,
  lake-scene, technocopia-scene, norwich-scene, vistas,
  street-kit, atmosphere, polish-kit: no ps1 anchor in the log;
  place per the CMake list above (coordinator's call).

### Consolidated run-*.cmd list (all to be created at integration)

run-player-models.cmd, run-boss-models-a.cmd,
run-boss-models-b.cmd, run-boss-models-c.cmd,
run-market-scene.cmd, run-canal-scene.cmd, run-kelley-scene.cmd,
run-common-scene.cmd, run-portland-scene.cmd,
run-southbridge-scene.cmd, run-lake-scene.cmd,
run-technocopia-scene.cmd, run-norwich-scene.cmd, run-vistas.cmd,
run-pedestrians.cmd, run-street-kit.cmd, run-atmosphere.cmd,
run-visual-test-util.cmd, run-polish-kit.cmd. run-render-cost.cmd
already exists. None of the 19 new .cmd files exists in any worker
copy and none has been executed on Windows.
