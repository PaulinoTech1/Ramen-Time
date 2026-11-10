# Material kit and renderer upgrade (Sprint A)

Visual re-haul, renderer-first. Scope is graphics only: no gameplay
changes, no movement, combat, or interaction retuning, no speed, timing,
or input changes. The viewpoint stays the fixed oblique projection in
native.cpp (no view matrix, CameraFrame tilt .8/.55), untouched.

## Target: recognizable, not photoreal

Boss, 2026-11-10: the goal is not hyper-realistic, just recognizable
as Worcester. Readable, faithful, stylized places: correct shapes,
colors, materials, and landmarks that identify each area, not
photoreal detail. The Delta Force reference was about quality bar,
not literal realism. Do not over-engineer the PBR or shadow work
chasing realism; keep it inside the 30 FPS budget and the game's
stylized look. PBR-lite (dielectric diffuse plus Blinn-Phong
specular) and cheap contact AO are the ceiling: no shadow maps, no
full PBR, no screen-space passes. Sprint B/C should not escalate
this.

## Sourcing

Reference pack: `~/workspace/ramen-time-visual-rehaul/reference/`
(manifest.md, areas.md, 50 images, gathered 2026-11-10). The kit
palette and per-area recognition features are re-skinned from that
pack: Market yellow awning and trim (market-04.jpg), red/orange
mill brick (kelley-02.jpg, portland-04.jpg), gray clapboard
three-decker and red brick paver crosswalks with yellow tactile
strips (kelley-02.jpg), pale City Hall stone and white terra-cotta
(common-01.jpg, portland-02.jpg), cream lunch car with blue pillar
and striped awning (southbridge-02.jpg), neon tower palette
(southbridge-03.jpg, southbridge-04.jpg), muted blue-green-gray
lake water (aerial-lake.jpg). The neon tower uses coloured panels
only; the kit renders no lettering, so no trademarked wording is
copied. No year is asserted in-game (the pack notes an unresolved
1917 vs 1918 discrepancy for the diner).

Licensing (Boss, 2026-11-10): the game is private, never sold,
never placed on the Google Play Store. Publicly available photos,
Google satellite imagery, and social media photos may be used
directly as texture bases and palettes for this private build, with
provenance per image in reference/manifest.md. **If the game were
ever distributed, those textures would need re-sourcing**: web
photos marked 'no CC license' and any social-media-derived textures
would need replacement with public-domain or CC-licensed
equivalents, and CC BY / CC BY-SA images would need their
attribution carried with the game. Public-domain (USGS) and
CC-licensed (Wikimedia Commons) images are the only ones that stay
usable as-is under distribution.

What this tree does today: the albedo atlas is still fully
procedural and generated in code (procedural_textures.h); no
downloaded raster image is embedded as a texture. The re-skin in
this push is palette and geometry from the pack, not raster texture
bases. Embedding pack images as direct texture bases is a possible
later step for the private build; it would need an asset pipeline
(the game has none for textures today) and per-texture provenance
in the manifest.

## What the renderer upgrade closed

Before: MeshVertex had position + normal + shade and no UVs. ModelPart
was a mesh plus flat RGB. game.frag was 14 lines with no texture
sampling. Lighting was a single directional light plus ambient.

After, in this tree:

- `gameplay/mesh.h`: MeshVertex gained `u, v` (0..1 across each
  primitive face: box planar per face, sphere lon/lat, cylinder/cone
  side wrap plus planar caps). `validMesh` also checks UVs are finite
  and in [0,1]. ModelPart gained `roughness` (default 0.85),
  `metalness` (default 0), `textureSlot` (default -1). Existing
  `ModelPart{mesh, r, g, b}` aggregate init still works, and the
  defaults reproduce the old flat look.
- `gameplay/visuals.h`: LitVertex is now 15 floats / 60 bytes (pos 3,
  normal 3, base 3, shade 1, uv 2, material 3: tile, roughness,
  metalness). `litVertex(v, r, g, b)` keeps the flat defaults; new
  `litVertex(v, part)` packs the material.
- `gameplay/procedural_textures.h` (new): a 256x256 RGBA8 albedo atlas,
  4x4 grid of 64x64 tiles, 8 tiles used (Brick 0, Stone 1, Wood 2,
  Metal 3, Ground 4, Water 5, Foliage 6, Glass 7; tiles 8-15 spare).
  Tiles are DETAIL maps: luminance structure, the part base colour
  carries hue, except water and foliage which carry their own tint.
  Deterministic hash, no RNG state, rows written bottom-up so UV v=0
  is the tile bottom as GL sees it. Pure C++, no GL calls.
- `app/src/main/cpp/gfx.h` (production GLES path): 6 vertex
  attributes (sizes {3,3,3,1,2,3}), atlas uploaded at init
  (GL_RGBA8, mipmaps, REPEAT wrap; failure leaves hasAtlas false and
  everything renders flat as before), PBR-lite lighting in the vertex
  shader (dielectric diffuse plus Blinn-Phong specular from
  roughness/metalness, view direction from the tilt uniforms), cheap
  contact AO (up to 30% darkening near the ground, floors untouched),
  fragment shader samples the atlas when the part has a tile and
  textures are on. For the old flat default the added specular is at
  most about 0.011, so existing geometry looks the same.
- `app/src/main/cpp/game.vert` / `game.frag` and `vk_game.cpp`
  (Vulkan experiment, not production): the same PBR-lite model,
  guarded by push-constant options.z as texturesOn. The descriptor
  set plumbing for the atlas in vk_game.cpp is still missing, so
  texturesOn stays 0 there until game_spv.h is regenerated with
  glslc. No glslc exists on this VM.

## What remains IMPLEMENTED_UNVERIFIED

`gfx.h`, `native.cpp`, `vk_game.cpp`, and the GLSL strings are NOT
host-compiled (no host test includes gfx.h; `tests/fake/GLES3/gl3.h`
is 31 lines and lacks texture functions; no glslangValidator, glslc,
or spirv-val on this VM). So the GLES shader text, the atlas GL
upload, and the Vulkan changes are implemented but unverified until
an NDK build on the work PC and a device check on the Pixel. A
syntax-only compile of a translation unit including gfx.h against
scratch stub GL headers in /tmp was run during this work; see the
sprint report for the result. Host-verified: mesh.h UVs, ModelPart,
procedural textures, kit, render-cost harness.

## The kit

`gameplay/material_kit.h`: 12 facade primitives plus 10 material
families, built as Model builders on the existing mesh primitives.
All geometry is static cached; the kit adds one draw per frame and
zero per-frame dynamic upload bytes.

Primitives (33 builders): buildBrickFacade (3 variants: AgeLight,
AgeHeavy, Patched), buildCivicFacade, buildClapboardFacade,
buildSidewalkSlab, buildSteelSashWindow, buildSillCoping,
buildRecessedDoorway, buildAwning (canopy colour parameter, default
Market yellow), buildLowWallPlanter, buildDrainGrille,
buildSignageBracket, buildTreePlanter, buildLoadingSillHoist,
buildStairStoop, buildMarketStool, buildMenuBoard, buildWarmLantern,
buildConduitRun, buildCableTray, buildFloorPlate, buildShoreStones,
buildLowDock, buildReeds, buildRowingBuoy, buildHistoryPedestal,
buildBladeSign, buildFoggedKitchenWindow, buildVent, buildGutter,
buildFountainBasin, buildLunchCar (cream body, blue pillar, striped
blue-and-white awning), buildPaverCrosswalk, buildNeonTower.

Materials (KitMaterial: texture tile, roughness, metalness):
kMatFlat (-1, 0.85, 0), kMatBrick (0, 0.95, 0), kMatStone (1, 0.9, 0),
kMatWood (2, 0.85, 0), kMatSteel (3, 0.5, 0.8), kMatStainless
(3, 0.35, 0.9), kMatGround (4, 1.0, 0), kMatWater (5, 0.25, 0),
kMatFoliage (6, 1.0, 0), kMatGlass (7, 0.2, 0.05).

Palette: red/orange mill brick (0.64, 0.30, 0.20), granite greys
(0.55-0.78), canal stone (0.45-0.55), gray clapboard (0.78), Market
yellow awning and trim (0.95, 0.78, 0.15) with red flanking awnings
and gold transom, lantern amber (0.95, 0.62, 0.15), signage cream
on dark green, lake blue-green (0.30, 0.42, 0.44), neon blue/orange/
pink tower palette, cream diner (0.90, 0.86, 0.78) with diner blue
(0.15, 0.35, 0.65), safety yellow Technocopia accents, red brick
pavers (0.55, 0.22, 0.16) with yellow tactile strips. Pink granite
is reserved for the fountain basin only; the harness asserts no
other kit model uses it. No builder names a car or vehicle; the
no-cars canon holds. buildLunchCar is the contract-required
Southbridge diner wagon, not an automobile. Every palette colour
in material_kit.h carries its pack source in a comment.

Area compositions (buildAreaKitModel, one combined static model per
area, swapped on gate travel into slot 0 outside the Market; in the
Market the kit merges into the hall model): Market, Canal, Kelley,
Common, Portland, Technocopia lobby, Technocopia floor 6,
Southbridge, Norwich, Lake. Budgets are in
`~/workspace/ramen-time-visual-rehaul/03-scene-contract.md`.

## Budgets (measured, host)

Per-area triangles vs budget: Market 1884/3300, Canal 1784/3900,
Kelley 1508/3800, Common 1504/4100, Portland 2076/3000,
Technocopia lobby 512/2100, Technocopia floor 6 512/3000,
Southbridge 1372/3000, Norwich 888/2000, Lake 612/2300.
Total 12652 of the 25000 budget. Convergence disc 264/400.
Full-kit demo 158 parts, 2528 triangles, 7584 vertices, inside the
8190-vertex scratch capacity. Heaviest area kit 6228 vertices,
373680 static bytes uploaded once per GL context.
Current district composition for comparison: dry hall 684 + full
counter 540 + 44 district/detail boxes at 12 triangles = 1752.
Worst dynamic flush (4 max-part players + 1 boss box + rain) 3828
vertices, inside scratch. Slot accounting: kit needs 1 slot, slot 0,
of the 6 in GpuScene.

Frame budget: 30 FPS, 33.33 ms per frame. Baseline quoted from
docs/gfx.md (frozen counter fixture, 5 minutes, 17759 samples):
14.653 ms mean submission wall time, 13 draws, 216960 dynamic-upload
bytes, about 18.68 ms headroom in that one frozen scene. GPU
execution time is UNAVAILABLE and is reported as null, never zero.
The kit is static, so it does not move that submission number; the
device-side check (tools/gfx-probe.py scenes per area, RamenProfile
cpu_render_submission P95/P99, warmup 60 s, measure 120 s, repeat
3 times) is Boss's hand on the Pixel.

## Harness

`tests/render_cost_tests.cpp` (ctest `render_cost`, runner
`render-cost`, 3152 checks): asserts mesh UVs in [0,1] with vertex
counts unchanged, ModelPart defaults and litVertex packing, atlas
dims, determinism, value ranges, brick mortar row, tile-UV helper,
kit per-area budgets, total under 25000, demo inside scratch,
Convergence disc under 400, current district composition, max-part
player model plus boss box plus rain inside scratch, slot
accounting, palette ranges, pink granite only in the basin, builder
inventory with no vehicle (33 builders), determinism across
rebuilds, existing builders (player, hall, counter, market dress,
Golden Chicken) all flat (textureSlot -1), and the three
pack-driven builders individually (clapboard facade 276 triangles
with the wood tile, paver crosswalk 36, neon tower 76 with a 4.3
finial, cream lunch car 144 with cream body and blue pillar and
stripes, default awning yellow, Kelley awning black). Kit build time
on host is printed, not gated: 10 area kits plus demo in 11 ms on
this VM.

## How Sprint B/C consumes the kit

- Market (B1): merge the kit Market model into the hall model in
  native.cpp; the hall stays the Market-only cached model, the kit
  shares its slot. Counter stays separate.
- Other areas (B/C): swap the area kit model into slot 0 on gate
  travel. Slots 2-5 stay the four players; slot 1 stays the wet
  hall (Market only).
- Player models: build on gameplay/models.h with per-player
  headwear, back items, and secondary colours, using kit materials;
  keep the marker count and the actor_pose.h tags.
- Boss models: per-boss silhouettes replace the amber/red box, one
  boss at a time, starting with the most-seen (Kettle Warden,
  Census Hen, Glassbeak).
- City life: step and draw AmbientPedestrian (gameplay/worcester_npcs.h)
  once the kit gives it somewhere to walk; roster stays lopsided
  until new NPCs land.
- Never move a gameplay trigger, boss arena, or NPC position for a
  visual: facades sit outside walk bounds (z about +/-4.8), no new
  opaque prop inside a radius-2 trigger or within 0.3 of a gate
  plate. Playable ground stays 16 x 7.6.
