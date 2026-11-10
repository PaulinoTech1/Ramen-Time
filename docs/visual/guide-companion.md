# Visual guide companion: what the guide asked for vs what the re-haul delivered

Status: 2026-11-10, written from the coordinator log
(`~/workspace/ramen-time-workers/coordinator-log.md`) and the Sprint A
material kit doc (`docs/visual/material-kit.md`). Every delivered-work
claim below traces to the log or to a file read during this task. The
delivered files themselves live in the individual worker copies
(w03..w24), not in this tree; nothing here has been integrated, wired,
or registered yet. All device items are IMPLEMENTED_UNVERIFIED: no
re-haul work has run on a device.

Base: main HEAD 10db7c0f. Guide: `Ramen_Time_Visual_Guide_0_euuo.pdf`
(27 pages, prepared 2026-11-09), as summarized in
`~/workspace/ramen-time-visual-rehaul/01-audit.md` and encoded in
`03-scene-contract.md` and `04-sprint-a-plan.md`. Scope throughout is
graphics only: no gameplay, movement, combat, or interaction retuning,
no save-format change, no trigger or gate moved. Viewpoint stays the
fixed oblique projection in native.cpp (no view matrix, CameraFrame
tilt .8/.55). No-cars canon holds everywhere.

Sprint structure kept from the guide: Sprint A is the renderer upgrade,
material kit, and render-cost harness. Sprint B is Market, Canal,
Kelley (B1, B2, B3). Sprint C is Common, Portland, Southbridge, Lake,
Technocopia, Norwich (C1-C6). Cross-cutting work (player models, boss
models, vistas, atmosphere, street kit, pedestrians, QA) serves all
sprints and is listed under its own heading, then referenced per area.

Reading note on triangle counts: two different totals exist per area
and they do NOT agree. The Sprint A kit (`material-kit.md`,
buildAreaKitModel) gives one per-area total; each scene worker gives a
separate scene-model total for the same area. Both are reported below
as written. Which total binds against the contract budget is an
integration decision, flagged in the disagreements section.

## Sprint A (cross-cutting, delivered in this tree and by streams 1-2, w21, w22)

What the guide asked for (PDF p. 3, p. 23): static facade primitives,
granite/brick/steel material kit, render-cost harness, no major scene
change breaking the build, baseline captured.

What landed:

- Renderer upgrade, streams 1-2 (in-flight sibling agent, files in
  the main clone): MeshVertex gained u, v; ModelPart gained roughness,
  metalness, textureSlot; 256x256 RGBA8 albedo atlas, 4x4 grid of
  64x64 tiles, 8 tiles used (Brick 0, Stone 1, Wood 2, Metal 3,
  Ground 4, Water 5, Foliage 6, Glass 7); PBR-lite lighting in
  `app/src/main/cpp/gfx.h` (dielectric diffuse plus Blinn-Phong
  specular) and in game.vert/game.frag plus vk_game.cpp (Vulkan
  experiment, not production); cheap contact AO up to 30 percent
  darkening near the ground. Vulkan atlas descriptor plumbing is
  still missing, so texturesOn stays 0 there until game_spv.h is
  regenerated with glslc; no glslc exists on this VM.
- Material kit, `gameplay/material_kit.h`: 33 builders, 12 facade
  primitives plus 10 material families, one combined static model per
  area (10 areas). Per-area kit triangles vs budget: Market 1884/3300,
  Canal 1784/3900, Kelley 1508/3800, Common 1504/4100, Portland
  2076/3000, Technocopia lobby 512/2100, Technocopia floor 6 512/3000,
  Southbridge 1372/3000, Norwich 888/2000, Lake 612/2300. Total
  12652 of the 25000 budget. Convergence disc 264/400. Full-kit demo
  158 parts, 2528 triangles, 7584 vertices, inside the 8190-vertex
  scratch capacity. Heaviest area kit 6228 vertices, 373680 static
  bytes uploaded once per GL context.
- Render-cost harness, w21: extended `tests/render_cost_tests.cpp`,
  3126 checks passed (targeted g++ build), plus
  `docs/visual/render-budgets.md` (budgets, frame budget, PERF-01..20,
  open cache-slot decision). 23 per-slot budgets plus 10 per-area caps
  (sum 30500, total binds at 25000); synthetic area total 23988 under
  25000; worst dynamic flush 7392 verts inside 8190 scratch.
- Shared test utilities, w22: `tests/visual_test_util.h` (modelTriangles,
  sameModel, assertModelWithinBudget, assertNoPropInTrigger,
  assertClearOfGates, assertDistinctPalettes, assertDeterministic),
  `tests/visual_test_util_tests.cpp` (51 checks passed),
  `docs/visual-test-matrix.md` (18 visual suites). Registration snippet
  given, not applied.
- Still missing in Sprint A: the GLES shader text, atlas GL upload,
  and Vulkan changes are NOT host-compiled (no host test includes
  gfx.h; no glslangValidator, glslc, or spirv-val on this VM), so they
  are IMPLEMENTED_UNVERIFIED until an NDK build on the work PC and a
  device check on the Pixel. The device baseline (10 probe scenes, one
  per area, against the current main build) has not been captured.
  The 6 static cache slots are 6/6 occupied (counter 0, hall 1,
  players 2-5); the facade swap decision is OPEN. See disagreements.

## 1. Market (P0, Sprint B1)

Guide asked for: a Green Street food hall face. Staggered brick
storefront mass, projecting metal-framed bays, a real pedestrian-scale
doorway, a vertical stack of fictional shop signs. Inside: roof span
with shallow trusses or beams, clerestory glazing, five visibly
separate counter bays, warm ceiling light pools. Budget: hall shell
and stalls as one cached static model under 2500 triangles; counter
props as a second cached model under 800. Crompton loom motif only
as a fictional steel rail or stamped floor plate, never asserted as a
surviving artifact.

Delivered:

- w07, `gameplay/scenes/market_scene.h` plus
  `tests/market_scene_tests.cpp`: 159 checks passed (coordinator
  rebuilt). Shell 1296 tris, props 480 tris, combined 1776.
- w24, `gameplay/polish_kit.h` plus `tests/polish_kit_tests.cpp`:
  839 checks passed. Stall framing, wood slats/panel, brass trim,
  lantern cap, tile seams, contact-shadow discs, combined
  buildMarketPolishModel 2088/2200 tris. Wiring snippet: merge the
  polish model into the hall model in drawMarketHall() and
  drawCachedWetHall(), plus the graphicsMode<2 branch.
- Sprint A kit Market model: 1884/3300 tris.
- Cross-cutting in the Market: player models (w03, see below);
  vistas (w16) Market 276 tris; pedestrians (w17) cap 4, Market
  counter zone z<-2.9 kept clear.

Still missing: wiring and registration for w07 and w24 are not
landed; the budget decision is open (see disagreements: polish merge
2088 plus dry hall 684 is about 2772, over the 2500 hall target;
w07 1776 plus w24 2088 also exceeds it if both merge). No Market
interior photo exists in the reference pack, so interior dressing was
authored without a photo reference. Device verification:
IMPLEMENTED_UNVERIFIED throughout (no device check, MSVC path
untested). Honest limit from w24: ModelPart carries RGB only, no
alpha, so shadow discs are very dark flat cylinders, not true
translucent discs.

## 2. Canal District (P0, Sprint B2)

Guide asked for: a tight mill street canyon. Heavy brick mill
frontage, narrow service passages, regular multi-pane steel window
grids, staggered parapets, older 3-4 story masses, sporadic newer
retail glazing at street level. The buried canal reads as a blue
stone inlay tracing the canal alignment in the paving, not open
water. Kettle Warden pressure house (thermally stained vent hood,
boiler gauges, jacketed pipes, lockwheel, pressure placard) and
Tonkotsu lab (battered lower service stair, riveted access lid,
schematic signs). Budget: two industrial facades plus one storefront
variant under 3500 total; 8 micro-props under 400. Depends on the
lock-count decision (48 vs 49).

Delivered:

- w08, `gameplay/scenes/canal_scene.h` plus
  `tests/canal_scene_tests.cpp`: 1909 checks passed. 2 industrial
  facades N, storefront S, blue stone inlay at z=-2, pressure-house
  plus lab dressing, 8 micro-prop kinds x13 placements. Combined
  scene 3368/3500 (132 spare, TIGHT); micro-props 356/400.
  Provenance in header (canal-02.jpg CC BY 3.0, canal-01.jpg
  CC BY-SA 4.0, OSM tile, USGS aerial).
- Sprint A kit Canal model: 1784/3900 tris.
- Cross-cutting in the Canal: boss models for Kettle Warden and
  Tonkotsu Titan (w04, w06, see below); pedestrians (w17) walk the
  Canal with clearance checks.

Still missing: the 48 vs 49 lock-count fact conflict is NOT resolved.
w08 deliberately puts no lock count anywhere in the scene or tests
(grep verified no 49, no standalone 48). The in-game Canal marker
text still says 49 locks; the fact register says use NPS 48 with
attribution or omit the count. No Harding Street street-level photo
exists in the reference pack. Wiring and registration not landed.
The old blue paving strip and the new inlay cross at (2.4,-2) at
slightly different heights; overlap review is owed at integration.
The generic non-Market dressing (blue canal trace, Kelley marker,
Copper Spoon table) still draws in the Canal under the w08 snippet;
removing the canal trace from the other areas was part of B2 and is
not done. Device verification: IMPLEMENTED_UNVERIFIED throughout.

## 3. Kelley Square (P1, Sprint B3)

Guide asked for: the peanut. Two joined irregular oval plaza islands
with a narrow waist, pedestrian cut-through, short curved curbs,
converging routes. The doubled loop must read instantly from the
default camera without vehicles. Compact brick/wood neighbourhood
shops, projecting awnings, inset restaurant windows, scooter rack
and rail, stacked food crates, red enamel or ceramic trim at the
pork house. Background only: one three-decker silhouette with
stacked porches, side-entry stair, roof eave. Budget: peanut floor
and island kit under 1500; perimeter shopfronts under 2000;
three-decker under 300.

Delivered:

- w09, `gameplay/scenes/kelley_scene.h` plus
  `tests/kelley_scene_tests.cpp`: 932 checks passed (coordinator
  rebuilt). Three-decker 216 tris / 18 parts; scene 2576 tris /
  208 parts.
- Sprint A kit Kelley model: 1508/3800 tris.
- Cross-cutting in Kelley Square: boss models for Chashu Emperor and
  Archivist Chick (w06, w04); pedestrians (w17); the Stuggle Brother
  afternoon wander is existing behaviour, unchanged.

Still missing: wiring and registration not landed (confirm via the
checkpoint-1 plan). No grayscale readability check of the doubled
loop from the default camera has been run; that check was a B3
dependency. Device verification: IMPLEMENTED_UNVERIFIED throughout.

## 4. Worcester Common (P1, Sprint C1)

Guide asked for: civic lawn and paved oval bordered by mature trees,
a tall City Hall mass beyond the west edge, low stone monument forms,
the Burnside Fountain at an identifiable focal point. The fountain
must read as a boy on a turtle atop a rectangular pink-granite basin,
not as a generic fountain. Trees as low-poly canopies on trunks, not
billboards. Convergence circle: seven recessed bowl seats in an
original stone and bronze ritual disc, iconography hidden until
legitimately discovered. Budget: fountain and City Hall silhouette
under 1200; paths, monuments, and tree canopies under 2500;
Convergence disc under 400, hidden until unlocked. Densest trigger
area: 5 bosses, 4 examines, 3 plaques in one 16 by 7.6 space.

Delivered:

- w10, `gameplay/scenes/common_scene.h` plus
  `tests/common_scene_tests.cpp`: 2549 checks passed (coordinator
  rebuilt). Fountain plus City Hall 1068 (budget 1200 OK),
  paths plus monuments plus trees 2004 (budget 2500 OK),
  Convergence disc 264 (budget 400 OK), combined 3072.
- Sprint A kit Common model: 1504/4100 tris.
- Cross-cutting on the Common: vistas (w16) Common 468 tris
  (Bancroft Tower, Mechanics Hall, Elm Park, Green Hill Park among
  the 6 distant markers); boss models for Glassbeak, Chalk Comb,
  Blizzard Broody, Bellringer, Truffle Tyrant (w04, w05, w06);
  pedestrians (w17).

Still missing: wiring and registration not landed. No Burnside
Fountain close-up photo exists in the reference pack, so the
boy-on-turtle focal form was authored without a close-up reference.
No trigger-clearance audit is recorded for the new props in this
densest area. Device verification: IMPLEMENTED_UNVERIFIED
throughout.

## 5. Portland Street (P1, Sprint C2)

Guide asked for: contrast. A deep red-brown seven-story brick
printing block with repetitive steel-sash rhythm on one side, a
bright pale classical Union Station vista in the distance on the
other. The station is a reduced silhouette at a believable distance,
never a full facade across the street. Technocopia entrance at
44 Portland Street. Ledger office plus rail platform dressing.
Budget: Printers Building side elevation under 2000; Union Station
vista under 400; ledger office and platform dressing under 600.

Delivered:

- w11, `gameplay/scenes/portland_scene.h` plus
  `tests/portland_scene_tests.cpp`: 529 checks passed. Printers
  Building 7-story, 42 steel-sash windows in 3 module variants
  14/14/14, loading bay, Technocopia entrance at 44 Portland St;
  Union Station vista pale terra-cotta silhouette 5 wide with
  pediment, twin towers, colonnade; ledger office plus rail platform
  dressing. Printers 1656/2000, station 180/400, dressing 300/600,
  total 2136/3000, all inside. Provenance in header
  (portland-04.jpg CC BY-SA 4.0, portland-02.jpg CC BY 3.0,
  portland-06.jpg public domain LOC, portland-05.webp web photo
  private-build only, OSM tile).
- Sprint A kit Portland model: 2076/3000 tris.
- Cross-cutting on Portland Street: vistas (w16) Portland 144 tris;
  boss models for Rail Conductor, Census Hen, Lantern Fowl (w04,
  w06); pedestrians (w17).

Still missing: wiring and registration not landed. The generic
district dressing (blue canal trace, Kelley marker, Copper Spoon
table) still draws on Portland Street under the w11 snippet. Device
verification: IMPLEMENTED_UNVERIFIED throughout; no
grayscale/red-green-deficiency validation.

## 6. Technocopia lobby and floor 6 (P1, Sprint C5)

Guide asked for, lobby: a narrow industrial building entry.
Double-height suggestion where possible, dark stair-core door, modern
reception table, visible elevator shaft and well. Lo-fi industrial
age with modern safety equipment, not a science-fiction cleanroom.
Budget: modular shell, door kit, and elevator under 1800; five
reusable interior props under 300.

Guide asked for, floor 6: a bright practical workfloor. Robust
square columns, high industrial glazing, visible workbench modules,
overhead cable tray, clearly bounded task zones. The ramen lab is an
adapted fictional bench, not a spotless pharmaceutical lab. Colour
coding must never rely on hue alone: every chemical or gameplay
indication needs numbers, text, or icon patterns as well. Budget:
5-station kit, each station with a low and a high-detail variant,
under 800 per station, under 3000 total cached. Workbench tops about
0.9-1.0 high, aisles at least 2.4 wide, tabletop props at most 0.25
high, overhead ducts at least 2.3 above the floor. Interiors stay
dry: no rain, puddles, or wet actors inside.

Delivered:

- w14, `gameplay/scenes/technocopia_scene.h` plus
  `tests/technocopia_scene_tests.cpp`: 429 checks passed
  (coordinator rebuilt). Per-area triangle totals were not reported
  in the log for w14; the file is 395 lines and the test file is
  265 lines.
- Sprint A kit models: lobby 512/2100 tris, floor 6 512/3000 tris.
- Cross-cutting: pedestrians (w17) cap 0 in Technocopia interiors,
  as specified.

Still missing: wiring and registration not landed. No Technocopia
floor 6 interior photo exists in the reference pack; the interior
was authored, and the lobby layout and ground-floor access route are
UNVERIFIED in the fact register (the playable lobby is an authored
transition space, not a verified model). The pH/ratio readability
check (numbers and icons, never hue alone) has not been run. Device
verification: IMPLEMENTED_UNVERIFIED throughout.

## 7. Southbridge Street (P1, Sprint C3)

Guide asked for: a narrow food corridor of mixed brick storefronts
and projecting signs. One warm neon-inspired fixture, one compact
stainless-sided lunch car, one wide mural-bearing wall with original
placeholder art. Each of the three sites must be identifiable from a
900p screenshot without reading labels. Miss Ramen (-5,-2, with
interior entry), Totality wall (0,-2), Hurricane Betty's (5,-2, with
interior entry). Hurricane Betty's: understated fictional facade,
generic awning, opaque glazing, deliberate privacy; no gratuitous
sexualised visual assets. Mural rights status tracked as an asset
field; the placeholder is original geometric art, never the protected
original. Do not copy the trademarked George's wording or exact sign
graphics. Budget: three independent facade silhouettes under 1200
each, under 3000 total cached; the lunch car under 800.

Delivered:

- w12, `gameplay/scenes/southbridge_scene.h` plus
  `tests/southbridge_scene_tests.cpp`: 677 checks passed. Miss Ramen
  plus lunch car 432 tris, Totality wall plus neon tower plus original
  geometric mural 316, Hurricane Betty's opaque/understated 204,
  chimneyworks 132; combined 90 parts, 1108/3000 tris. Mural rights
  tracked as asset field (OriginalPlaceholder). No trademarked
  George's wording or exact sign graphics (coloured bars/panels
  only). No year asserted (reference photos disagree). Provenance in
  header (southbridge-03/04 web photos private-build only,
  southbridge-02 CC BY-SA 3.0, southbridge-01 CC BY 2.0).
- Sprint A kit Southbridge model: 1372/3000 tris. Kit builders used:
  buildLunchCar (cream body, blue pillar, striped blue-and-white
  awning, 144 tris), buildNeonTower (76 tris, 4.3 finial).
- Cross-cutting on Southbridge Street: boss model for Chimney Rooster
  (w05); pedestrians (w17).

Still missing: wiring and registration not landed. The w12 call site
has NO graphicsMode>=2 gate, unlike Canal/Portland/Lake, which fall
back to drawModel below mode 2; verify the cached path is valid in
all graphics modes or add the fallback at integration. The generic
district dressing still draws in Southbridge under the w12 snippet.
900p recognisability is asserted structurally, not eyeball-verified.
Device verification: IMPLEMENTED_UNVERIFIED throughout.

## 8. Norwich Street (P2, Sprint C6)

Guide asked for: a short older downtown side street. Restrained brick
and stone facades, narrow sidewalk, service doors, daylight slicing
into the corridor, a closing vista toward broader Main Street. It must
read like a normal street, not a permanent zombie set. AAS placard
with its true 185 Salisbury Street location; film easter egg only as
a discreet removable interpretive stand or torn fictional production
notice for the 2024 temporary production. Never permanent subway
entrances, barricades, or fictional NY signage. Budget: two facades,
one alley module, one placard, one optional film stand, under 2000
total cached. Lowest priority; build last in Sprint C.

Delivered:

- w15, `gameplay/scenes/norwich_scene.h` plus
  `tests/norwich_scene_tests.cpp`: 135 checks passed. 2 kit brick
  facades, stone band, service doors, fire-escape suggestion, wall
  lights, mail/notice slots, basement wells, sidewalk/curb seams,
  diagonal drainage, patched trench, sunlit band, alley threshold at
  closed west end, AAS placard on pedestal, optional film stand, Main
  Street vista beyond east gate. 1800 tris with stand / 1764 without,
  under 2000. Labels: AAS placard with true 185 Salisbury Street
  plus condensed-map stand-in note; film stand "Temporary production
  notice, 2024 / Dead City ... struck. No set dressing remains; this
  is a normal street." No subway/barricade/NY signage. Provenance in
  header (norwich-03 CC BY-SA 3.0, norwich-02 CC BY-SA 4.0, OSM tile,
  USGS aerial; no Norwich photo of its own).
- Sprint A kit Norwich model: 888/2000 tris.
- Cross-cutting on Norwich Street: vistas (w16) Norwich 120 tris;
  boss model for Lattice Bantam (w05).

Still missing: wiring and registration not landed, and the w15
snippet uses per-frame drawModel, NOT the cached slot-0 variant; the
cached variant needs a coordinator decision (revision keying for
shared slot 0, stale-cache collision risk). The south wall at z~4.8
is 1.65 plan units from the machine shop trigger (3,3); the facade
exemption needs coordinator confirmation. No Norwich Street photo of
its own exists in the reference pack. Device verification:
IMPLEMENTED_UNVERIFIED throughout; no visual check through the
oblique renderer.

## 9. Quinsigamond Lake (P1, Sprint C4)

Guide asked for: open horizontal water plane and a layered opposite
shore with trees and low buildings. A sloping gravelly and grass bank,
a modest low dock or testing platform at the east-south trigger. The
navigable land must be clearly separated from lake water. Water: low
frequency surface normal variation or inexpensive animated strips,
muted blue-green-gray, depth fade toward shore. No physically
implausible open-ocean waves, no costly full-scene planar reflection,
no GPU readbacks. Budget: water and shore material under 1000; bank
kit and one distance-LOD buoy set under 800; brine platform dressing
under 500. Telegraph contrast against water must be validated in
clear and rain. The water must not gain collision or physics.

Delivered:

- w13, `gameplay/scenes/lake_scene.h` plus
  `tests/lake_scene_tests.cpp`: 1521 checks passed. Water 4
  depth-fade strips plus 5 ripple strips plus shore shelf, bank with
  gravel/timber/stones/reeds/buoys/opposite shore at z~7.2, brine
  deck SE corner; water animation is UV offset only via
  lakeWaterStripOffset(tick), periodic 500 ticks; no planar
  reflection, no GPU readback. Water 168/1000, bank 700/800, brine
  252/500, combined 1120/2300, all inside. Provenance in header
  (aerial-lake.jpg public domain USGS, lake-02/03/01 CC BY-SA 3.0,
  OSM tile). Telegraph contrast (analytic, WCAG plus deuteranopia
  simulation in code): amber ring 3.81 clear / 4.81 rain, passes 3:1
  including deuteranopia.
- Sprint A kit Lake model: 612/2300 tris.

Still missing: wiring and registration not landed. The lake wiring
requires the lake branch FIRST, immediately after the two ground
boxes and before the Market if, so the generic non-Market else branch
does NOT run on the lake; this ordering interacts with every other
scene's wiring and the coordinator designs the merged drawDistrict
dispatch. KNOWN LIMITATION from w13: the red execute ring is weak on
luminance alone (1.32 clear, 1.67 rain), distinguished by RGB distance
(0.72) and the preceding amber telegraph; asserted as measured values,
not a 3:1 claim. Contrast is analytic, not a rendered-frame check.
Device verification: IMPLEMENTED_UNVERIFIED throughout; no
Android/GLES draw verified.

## 10. Cross-cutting deliveries (all areas, all sprints)

Player models, w03 (Sprint B/C consumption): rewrote
`gameplay/models.h` buildPlayerModel (articulated walk/idle/dodge/
charge poses, per-player secondary apron colours, facing rotation,
local-space place/boxAt helpers, dodge crouch, charge lean) plus
`tests/player_models_tests.cpp`, 144 checks passed (coordinator
rebuilt). Lands by replacing gameplay/models.h wholesale; no
native.cpp wiring needed (buildPlayerModel is already called).
Dependency: requires the in-flight renderer agent's upgraded
ModelPart (7-arg form). No device check; MSVC path untested.
IMPLEMENTED_UNVERIFIED on device.

Boss models, w04/w05/w06 (Sprint B/C consumption): all 17 regional
and pig bosses now have distinct silhouettes, replacing the generic
amber/red box in drawRegionalFight, with a !drewModel fallback
keeping the generic box for anything not dispatched (including the
Golden rematch). Group A, w04: `gameplay/bosses/regional_models_a.h`,
Kettle Warden 24 parts, Census Hen 26, Glassbeak 22, Rail Conductor
25, Brine Matriarch 27, per-model part budget 28; 468 checks passed.
Group B, w05: `gameplay/bosses/regional_models_b.h`, Chalk Comb 21,
Lattice Bantam 23, Blizzard Broody 19, Orchard Hen 20, Chimney
Rooster 22, part budget 24; 521 checks passed. Group C, w06:
`gameplay/bosses/regional_models_c.h`, Bellringer 12, Archivist Chick
14, Broth Broker 13, Lantern Fowl 12, Chashu Emperor 21, Tonkotsu
Titan 16, Truffle Tyrant 14, budget 24 parts / 2000 tris each; 130
checks passed. Pig bosses confirmed from the registry: Chashu
Emperor, Tonkotsu Titan, Truffle Tyrant. Wiring for all three groups
must merge into ONE drawRegionalFight dispatch chain (single
drewModel flag, single fallback box). No boss model has a device
check. Golden Chicken already had the only articulated boss model
before the re-haul and was not rebuilt. Susano has no new model in
this wave.

Vistas, w16: `gameplay/vistas.h`, 6 distant markers (Bancroft Tower,
Mechanics Hall, Union Station, Elm Park, Green Hill Park, AAS),
background-only, walkable=false, trigger=false; total 1008 tris
(Common 468 / Portland 144 / Market 276 / Norwich 120); 421 checks
passed. Wiring snippet: native.cpp drawDistrict, after the
Market/non-Market if/else, before the details loop. Registration not
applied. No device render check (oblique camera read, grayscale,
red-green deficiency). IMPLEMENTED_UNVERIFIED on device.

Street furniture and signage, w19: `gameplay/street_kit.h`, 15
builders (post/hanging lanterns, market/shopfront awnings, blade/wall
signs with abstract pale-bar lettering only, benches, planters,
crosswalk strips, bollards, utility pole base); demo 956/1100 tris;
`tests/street_kit_tests.cpp`, 485 checks passed. Placement helper
streetValidatePlacement() plus streetPropRadius() plus
streetFacadeOutsideWalkBounds(); rules radius 2.0 plus prop radius
triggers, 0.3 plus prop radius gates, 2.4 lane clear, walk bounds.
Name collision found and fixed: buildBladeSign already exists in
material_kit.h, so the street kit uses buildStreetBladeSign /
buildStreetBladeSignTall. No device check. Awnings dip up to 0.3
below mount origin; place at y >= 1.1.

Lighting and atmosphere, w20: `gameplay/atmosphere.h`, time-of-day
tint 9 keyframes over minuteOfDay, wet sheen, rain params, fog,
contrast; computeAtmosphere() one-frame; `tests/atmosphere_tests.cpp`,
9339 checks passed; `docs/atmosphere-shader-unlanded.patch`, UNLANDED,
for stream 1 (uniforms atmosphereTint/Brightness/fogColour in gfx.h
plus game.vert lit model path only; legacy box/telegraph/rain and
contact-shadow discs unchanged; game.frag unchanged). Key design
finding: telegraph rings stay UNTINTED (legacy box path) while ground
is tinted; both-tinted red contrast fell to 1.28 at 00:00, shipped-path
night red contrast above 3.5; tests assert the shipped path every
minute. Patch unlanded and uncompiled against real shaders; wiring
and registration not applied. No device check (telegraph/HUD
readability noon/dusk/night, clear/rain, interiors dry).
IMPLEMENTED_UNVERIFIED on device.

City life pedestrians, w17: `gameplay/pedestrians.h`,
PedestrianCrowd, step/draw, cap 4 per outdoor area / 0 in Technocopia
interiors, 8 distinct looks via seeded shuffle, deterministic from
(area, day), transient never saved; `tests/pedestrians_tests.cpp`,
720354 checks passed, including a 2000-tick clearance sweep in all 8
outdoor areas. Clearance: lane |z|<1.2 clear; sidewalk bands
z [-2.8,-2.0] and [2.0,2.8]; 2.0 from all 38 keep-out spots; 1.3 from
gate centres; outside central circle r=1.5; out of Market counter zone
z<-2.9. Wiring needs a session.h edit (PedestrianCrowd pedestrians
plus pedestrianDay fields, step in the exploring branch) plus a
native.cpp draw call. Deliberate deviation flagged: the crowd does
NOT call AmbientPedestrian::step(); stepPedestrian reimplements the
same pause/speed behaviour with clearance checks. No device draw
check. IMPLEMENTED_UNVERIFIED on device.

Visual QA evidence, w23: `docs/qa/visual-rehaul-qa.md`, 744 lines,
docs only. Per-area before/after notes for all 10 areas; QA matrix
adapted from PDF p. 24, Pass/Fail blank (NOT RUN); device checklist,
all 20 PERF checkpoints, everything IMPLEMENTED_UNVERIFIED; gaps and
open decisions: 48 vs 49 locks OPEN, 5 reference gaps, 6 cache-slot
constraint open, RTNPC v3 gated on Boss. Caveat from the log: the
"after" entries are contract-specified planned work, not verified
builds. PDF sources S01-S30 not re-fetched. No device measurement.

NPC design prep, w18 (docs only, not visual delivery): 
`docs/world-first-slice-design.md` plus
`docs/world-first-slice-unlanded.patch`. Do NOT land the patch; it is
gated on Boss's RTNPC v3 route decision. The 9 roster NPCs still have
no distinct models; only the generic NPC figure and the Cook exist as
before.

## Reference gaps (still open)

Five reference gaps, as briefed and as recorded in the w23 QA doc and
individual worker reports:

1. No Market interior photo. Market interior dressing (w07, w24) was
   authored without one.
2. No Burnside Fountain close-up. The Common fountain form (w10) was
   authored without one.
3. No Harding Street street-level photo. Canal scene (w08) notes this
   gap.
4. No Technocopia floor 6 interior photo. Floor 6 (w14) was authored;
   the lobby layout is also UNVERIFIED per the fact register.
5. No Norwich Street photo of its own. Norwich scene (w15) was
   authored from norwich-02/03 (CC BY-SA) plus OSM and USGS aerial,
   with no street-level photo of Norwich itself.

## Disagreements and open integration decisions

Flagged here, not silently resolved. Each needs a coordinator decision
at integration.

1. Render-cost check count: `docs/visual/material-kit.md` says the
   render-cost test has 2844 checks. w21 extended it to 3126 checks.
   The log flags this: update the count at integration.
2. Kit totals vs scene totals per area disagree. Examples: Common kit
   1504 vs w10 scene combined 3072; Canal kit 1784 vs w08 scene 3368;
   Kelley kit 1508 vs w09 scene 2576; Portland kit 2076 vs w11 scene
   2136; Southbridge kit 1372 vs w12 scene 1108; Norwich kit 888 vs
   w15 scene 1800; Lake kit 612 vs w13 scene 1120. These are different
   models (kit area composition vs scene model) claiming the same
   contract budget. Integration must decide which total binds, or
   whether they merge, before any budget claim is final.
3. Cache-slot scheme: material_kit.h states the scheme as decided
   (one combined model per area swapped into slot 0 outside Market,
   merged into the hall in Market) while the w21 harness treats it
   OPEN per 03-scene-contract.md. Coordinator decision needed.
4. Market budget overrun: w24 merged polish (2088) plus dry hall
   (684) is about 2772, over the 2500 hall-plus-stalls planning
   target in 03-scene-contract.md. Options in the log: accept the
   overrun, or drop flat floor dressing (tile seams 228 plus shadow
   discs 240 = 468) to reach about 2304. If the overrun is accepted,
   the w21 harness Market-hall budget assertion must be updated.
   The same tension applies to w07 (1776) plus w24 (2088).
5. Generic district dressing: the blue canal trace, Kelley marker,
   and Copper Spoon table still draw in Canal, Portland, and
   Southbridge under their snippets; the Lake skips them via
   lake-first ordering. This is now a cross-area integration decision
   for the merged drawDistrict dispatch.
6. Canal inlay overlap: the old blue paving strip and the new w08
   inlay cross at (2.4,-2) at slightly different heights; review
   before landing.
7. Southbridge graphics-mode gate: w12 has no graphicsMode>=2 gate,
   unlike Canal/Portland/Lake. Verify the cached path is valid in all
   graphics modes or add the fallback at integration.
8. Norwich cached variant: w15 ships per-frame drawModel, not the
   cached slot-0 variant; the coordinator writes the cached variant
   at integration, and must verify slot-0 revision safety. The
   facade-boundary exemption (south wall at z~4.8, 1.65 plan units
   from the machine shop trigger at (3,3)) needs coordinator
   confirmation.
9. Lake-first ordering: w13 requires the lake branch first in
   drawDistrict, which interacts with every other scene's wiring;
   the coordinator designs the merged dispatch.
10. Floor 6 and Southbridge sub-budget sums exceed their area totals
    in the w21 harness; the area total binds, per the log.
11. Pedestrian deviation: w17 deliberately does not call
    AmbientPedestrian::step(), reimplementing its behaviour instead.
    The audit and 05-city-life-gaps.md expected the defined system to
    be stepped and drawn; the deviation is flagged, not hidden.
12. Lock count: the repo and in-game marker say 49 locks; the PDF and
    NPS say 48. w08 omitted the count entirely. Still needs a
    decision; do not ship 49 unqualified.
13. Lake red execute ring: 1.32 clear / 1.67 rain on luminance alone,
    below 3:1; distinguished by RGB distance (0.72) and the preceding
    amber telegraph. Analytic only, not a rendered-frame check.

## What needs device verification (everything, in short)

Nothing in this wave has been on a device. All items below are
IMPLEMENTED_UNVERIFIED: renderer shader text and atlas upload
(needs NDK build on the work PC, then Pixel check); all 10 area
scene models and kit models (oblique readability, grayscale,
red-green deficiency, 900p recognisability); player and boss models
(telegraph readability, occlusion, frame cost); vistas (oblique
camera read); atmosphere patch (telegraph/HUD readability at
noon/dusk/night, clear/rain, interiors dry); pedestrians (draw check);
all 20 PERF checkpoints (w23 checklist, blank); the 10-scene device
baseline against main before any kit lands; and the lake red-ring
contrast as a rendered frame, not an analytic value. The device
verification prep worker (b01) was refused under safety policy and
not re-spawned, so the 14:00-15:30 first Android build and device
verification prep in the schedule are missing their prep worker; the
integration Android build itself (staging plus Gradle assembleDebug)
was briefed as coordinator work and is not part of that refusal.

## Sources traced

- Coordinator log, all w03-w24 entries plus the b01 refusal note.
- `docs/visual/material-kit.md` (this tree): renderer upgrade, kit,
  budgets, harness description.
- `~/workspace/ramen-time-visual-rehaul/01-audit.md`: PDF structure,
  per-area before state, verdicts.
- `~/workspace/ramen-time-visual-rehaul/02-fact-register.md`: 48 vs 49
  locks, reference facts, UNVERIFIED lobby layout, Hurricane Betty's
  operating-status rule (never in dialogue, signage, or in-game docs).
- `~/workspace/ramen-time-visual-rehaul/03-scene-contract.md`: what
  the guide asked for per area, budgets, global rules.
- `~/workspace/ramen-time-visual-rehaul/04-sprint-a-plan.md`: Sprint
  A exit condition, Sprint B/C sequencing and dependencies, player
  and boss model targets.
- No claim above invents delivered work. Where the log gave no number
  (w14 triangle totals, w07/w09/w10/w14 registration and wiring
  snippet details), this doc says so instead of filling it in.
