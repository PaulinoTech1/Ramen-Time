# Operation Anime Worcester, Stage A: visual audit

Audit of the renderer as it stands on main `9d191cfb` (gate 196/196,
HOST_BENCH_CHECKSUM=2629), read 2026-11-14. Every claim below is grounded
in the code cited; nothing here is drawn from a device screenshot,
because no build at or after current HEAD has been installed on a
device or run in an emulator. The seven current-appearance captures
the brief asks for (one playable character, one representative NPC,
Golden Chicken, Worcester Public Market, an outdoor street, an
interior restaurant, a nighttime or rainy scene) are OWED EVIDENCE,
not supplied here: they need a Boss-hand Studio build (the RT_2
signing key moves PC-to-PC by Boss's hand only) or an emulator run.
No capture is fabricated and no visual approval is claimed.

Companion document: `ANIME_WORCESTER_STYLE_GUIDE.md` (same directory),
which states the direction this audit motivates.

## 1. What the renderer is

One GLES 3.0 core production path (`app/src/main/cpp/gfx.h`,
`native.cpp`). Vulkan (`vk_game.cpp`) stays parked. The camera is a
fixed oblique projection baked into the vertex shader (tilt .8/.55,
offset -1.6, zoom 1 baseline; `gameplay/camera.h`): screen x is world
x scaled, screen y mixes world y and world z. There is no view
matrix. Party accommodation moves pan and zoom only; tilt, offset,
and the projection itself never change. The Anime Worcester work
keeps this camera untouched.

Two draw paths exist: the lit path (`GpuScene`, vertex stream, kinds
0-17) and the flat legacy box path (`GpuBoxes`, unlit). Only the lit
path receives light and shadows. HUD text is Android Views
(`GameHudView.java`, `TextView`s), not GL text: there is no
text-in-GL path, so no in-world lettering exists today.

Three graphics modes: mode 0 draws immediately with no command list;
mode 1 and mode 2 (production) use the vertex stream and the render
cache. The shadow map runs only when the stream is enabled.

## 2. System-by-system classification

Brief section 1 classes: Production-ready / Functional but visually
primitive / Partially implemented / Implemented but unverified on
Android / Placeholder / Missing.

### 2.1 Mesh and Model representation: Functional

`gameplay/mesh.h` already supports custom triangle geometry with
correct normals, UVs, and per-part materials. `Mesh` is a triangle
list of `MeshVertex` (position, unit normal, shade, UV in 0..1);
`Model` is a list of `ModelPart`s (mesh + RGB + roughness +
metalness + atlas tile). `validMesh` pins the contract: vertex count
a multiple of 3, unit normals, shade in [0,1], UVs in range, finite
positions. A Ramen Forge converter can target this representation
directly; no representation change is needed to stop building
characters out of primitives.

Limits that shape the pipeline: no index buffer (triangle lists
only, so shared vertices are duplicated); no skinning or bone
weights (animation is the procedural pose-tag system, section 2.8);
color and material live per part, not per vertex, so a single mesh
cannot carry two materials without splitting into parts; UVs are
0..1 per part and map into one atlas tile per part.

### 2.2 Player models: Functional but visually primitive

`buildPlayerModel` (`gameplay/models.h`) builds all 12 players from
the same part layout: tapered torso boxes, a spherical head, box
legs and arms, an apron panel, two dark eye boxes, headwear, and a
back item. Proportions are about 3.5 head-heights (head sphere
diameter 0.46 against a roughly 1.6-unit figure): chibi-adjacent,
not the 4.5-6 head-height starting point the brief sets for
stylized anime figures. The face is two eye boxes: no mouth, no
eyebrows, no expression system. Identity today is color + a
headwear/back-item pair + a row of white marker boxes (slot+1).
Only slots 0-3 (June, Theo, Wren, Sol) have distinct headwear and
back items; slots 4-11 share the headband and ladle fallbacks, a
recorded open art item. The per-template symbol ids (bowl, moon,
feather, star, lantern, wave, flame, leaf, sun, spoon, egg,
chopsticks) and silhouette variants (standard, tall, broad,
compact) in `kCharacterTemplates` are stored and validated but NOT
consumed by the renderer: the model builder never reads them. That
is the single largest unused identity asset in the codebase, and
Stage B/F must consume it rather than invent a parallel scheme.

Pose vocabulary: walk bob and limb swing driven by one sine,
crouch + lean while dodging, raised arms while charging, a downed
pose (low body + white cross + outstretched arms), a dodge ghost,
and HUD parts (health bar, poison/revive/charge bars). All poses
are box assemblies repositioned per state; there is no jointed
limb, no anticipation, no follow-through.

### 2.3 NPC models: Functional but visually primitive

`buildNpcModel` (`gameplay/npc_models.h`) brings every roster NPC,
Southbridge NPC, the Market regular, and the Steam Lantern cook to
the player part layout: same proportions, same spherical head and
two-dot face, with per-NPC headwear (cap, flat cap, wide brim, chef
hat, hair, headband, hood), front item (apron, scarf, tie), and back
item (spoon, ladle, towel, notebook, satchel, cane). Body colors are
the long-standing tints; heights vary 0.94-1.06. NPCs get a tiny
idle breathing bob and fixed facing. The same primitive vocabulary
as the players, so the same art pass lifts both. Walk-up speakers
(38, Feel Alive Batch C) reuse this builder with per-speaker looks
from `walkupLook`; they are the newest NPC surface and the most
numerous, so their restyle cost dominates the NPC batch in Stage F.

### 2.4 Golden Chicken: Partially implemented toward the goal

`buildChickenModel` (`gameplay/models.h`) already differentiates
the three phases geometrically, not only by color (the 2026-11-12
model-transformation milestone, G1/G3/G4): body radius (0.72 / 0.62 /
0.82), head radius, crest (single cone / swept triple / broad
double), tail (bar / rising stepped plume / three-box fan), wing
size and height, beak dimensions, and per-phase roughness/metalness
(phase 1 uses the Metal atlas tile). Phase 2 adds six orbiting dark
flame boxes; enrage darkens the body and adds a hackle ridge;
self-stun adds three orbiting stars; telegraphing raises the wings
and dips the head. Facing, legs that tuck while airborne, and a
hit-flash that excludes eyes/flames/stars are all in.

What is still primitive: the body is a sphere in every phase, the
wings and tail are boxes, the face is two eye boxes + a box beak +
sphere cheeks, and the flames are boxes. Grayscale distinction
between phases is PARTIAL: phase 2 reads through its flames and
stepped tail, phase 3 through its broader body and fan tail, but
the shared sphere body and box wings keep the three silhouettes
closer than the brief requires ("recognizable in grayscale from
silhouette and animation alone"). The 3D health bar still hardcodes
a /600 width (G5, separate milestone, untouched). The entrance
cinematic still draws the chicken as boxes in `native.cpp`
(`drawOpening`), not through this builder: a second, cruder Golden
that Stage C must reconcile or replace. The part budget is 28
(`kGoldenChickenPartBudget`); worst case today is 27.

### 2.5 Regional and pig bosses: Functional but visually primitive

All 17 regional bosses and the 3 pigs have distinct primitive
builders (`gameplay/bosses/regional_models_a/b/c.h`, 28-part
budgets), each with a signature prop vocabulary (Kettle Warden:
boiler body, pipes, vent hood, gauges, lockwheel; and so on per the
scene contract). Every builder takes the same hit-flash parameter
(Batch B/A6) and a telegraph wind-up pose. The vocabulary is the
same box/sphere/cylinder/cone set as the players, so the bosses
read as a family with the player models: consistent, and
consistently placeholder. Susano Chicken has a builder path through
the same dispatch; its five stages are health-threshold presentation
states, and its six cinematics are registry data with no Session
trigger (M18 wiring pending, unchanged by this operation).

### 2.6 District scenes and vistas: Functional but visually primitive

Each of the 10 areas has a scene builder (`gameplay/scenes/*.h`)
plus a `DistrictLook` (ground color, facade color, up to 6 box
marks) and, for most areas, a vista model (`gameplay/vistas.h`:
Bancroft Tower, Mechanics Hall, Elm Park, Green Hill Park,
Antiquarian Society; Union Station lives in the Portland scene
only, by deliberate dedupe). The Market hall is the most built-out
surface: `buildMarketHallModel` (wetness-aware tiles),
`buildMarketSceneModel` + `buildMarketPolishModel` (4068 tris
merged static, over the 2500 planning target, accepted),
`marketDress` joinery and lanterns, counter and interior models.
The other districts read through flat colors, box marks, and
facade boxes: the Feel Alive audit judged Market (then zero marks)
and Canal (then one) weakest, and Batch C raised both to 4 marks.
Identity is still carried mostly by palette + a few boxes; the
brief's "strong architectural shapes, rooflines, window
arrangements" do not exist yet as authored geometry. The material
kit (`gameplay/material_kit.h`, 33 builders, fixed palette grounded
in the 2026-11-10 reference pack with per-image provenance) exists
as code and is consumed by the scene builders; it is the base the
anime environment work extends, not a competing system.

Two structural facts constrain environment work. First, the
neighboring districts are rebuilt every frame: `drawAreaSceneAt`
calls `buildAreaSceneModel` per frame for each loaded neighbor plus
vista geometry (the queued C++ engine performance Finding 1). New
district geometry costs multiply by visible neighbors until that
finding lands. Second, the Technocopia interiors draw ONLY the
cached interior model plus walk-up speakers: players, roster NPCs,
and pedestrians are not drawn indoors, a pre-existing gap whose
routing is still unanswered. Stage D/F interior work must account
for it; fixing it is routed separately and is not Stage A scope.

### 2.7 Lighting and shadows: Implemented but unverified on Android

The vertex shader (`gfx.h`) already quantizes diffuse light into a
3-band response (ndl > .62 -> 1.0, > .30 -> .68, else .42): the
toon direction builds on an existing banded model, it does not
introduce banding. On top of that: PBR-lite (dielectric diffuse +
Blinn-Phong specular from per-part roughness/metalness), a rim term,
three vertex-lit warm lantern pools (indoor only), and a fake
contact-AO term (height-based darkening, not occlusion). Phase 1A
(AAA lighting) added a 1024x1024 16-bit directional shadow map with
texel-snapped fitted frustum, a depth-only replay of the queued
stream commands, and 2x2 manual PCF with a 0.2 shadow floor; the
ambient/direct split keeps the fallback look identical when
shadows fail or are off. ALL of this is IMPLEMENTED_UNVERIFIED on
device: shader syntax was validated by glslangValidator on the
PS5Killer tree, but no device build has proven the shadow map, and
the device checklist in `docs/design/aaa-lighting-design.md`
section 7 is still open. The Sprint A material-kit doc's "no shadow
maps" ceiling is stale: Phase 1A superseded it, and the AAA design
doc is the current lighting authority. The 2048-map upgrade stays a
gated follow-up behind `renderQuality`, decided from the 1A device
gate, not now.

Time-of-day: `gameplay/atmosphere.h` computes time-of-day tints and
weather scaling on the CPU, host-tested. Its shader side lives in
an unlanded patch that MUST NOT be landed (refused 2026-11-10; do
not retry, rephrase, or route around it). Any future fog/atmosphere
shader work is designed fresh from `atmosphere.h` outputs and the
current shader. Stage A adds no shader work and touches neither.

### 2.8 Animation: Partially implemented

Animation is procedural, not skeletal. The resident-actor cache
path encodes pose in vertex-shader tags (`gameplay/actor_pose.h`):
tag 1 bobs and rotates with facing, tag 2 is the held egg, tags
3/4 swing the legs, tags 5/6 swing the arms. `ActorKey` (10 floats)
is the cache-rebuild key: only geometry/material-changing inputs
belong in it; position, bob, and facing are shader transforms.
The depth program compiles the same vertex body with SHADOW_DEPTH,
so posed shadows match posed models: ANY animation change must
preserve that parity or update the depth program in the same step
(AAA design doc section 5.3). Bosses animate through tick-driven
sines (flap, flame orbit, steam bob) and state poses (wind-up).
There is no expression system, no squash and stretch, no
anticipation/follow-through vocabulary, and no general particle
system (rain is the only analytic particle pass; steam is boxes).

### 2.9 Textures and materials: Functional but visually primitive

One procedural 256x256 RGBA8 albedo atlas, a 4x4 grid of 64x64
tiles, generated deterministically in code (`gameplay/
procedural_textures.h`), uploaded once per GL context. Eight tiles
are used (Brick, Stone, Wood, Metal, Ground, Water, Foliage,
Glass); tiles 8-15 are spare. Tiles are DETAIL maps: luminance
carries structure, the part's base color carries hue (Water and
Foliage carry their own tint because hue is the signal). The
`textureSlot` / `vMaterial.x` tile convention and the
`(tileXY + vUv) * .25` lookup are the single choke point a future
asset-texture loader would sit behind (AAA design doc section 5.1).
No texture files exist; nothing is downloaded; the game stays
offline-first and about 5 MB. Material control per part is
roughness + metalness only. There is no normal map, no emissive
channel (both are Phase 1B design-only), and no roughness atlas.

### 2.10 Weather, steam, and atmosphere: Functional

`gameplay/weather.h`: a 4-phase cycle (Clear/Gathering/Rain/Easing),
wetness 0-1000 that wets and dries gradually, surface wetness per
exposed point, and an analytic 96-drop rain pool drawn as a
dedicated GL line pass (`drawRain`, indoors-gated). Wetness darkens
ground colors and drives the lake/hall water. Steam is decorative
boxes (Truffle trial plate, market dressing). No fog, no
atmospheric perspective, no time-of-day lighting change on device
(see 2.7). The rain pass is the one effect with its own VAO and
blend state; it is cheap and it works.

### 2.11 Telegraphs and gameplay-critical geometry: Production-ready, do not regress

This is the surface the art direction must never damage. Floor
discs differ by shape (filled plate vs hollow frame, `boss_disc.h`);
telegraph/execute rings differ by ring count (`telegraph_ring.h`);
Bellringer zones differ by shape (single ring / ring + cross /
double ring + filled square, drawn from the sim's own
`visibleZone`); guarded gates show a filled barrier (beam + stile +
threshold bar) reading the same mask bit travel reads; the Truffle
trial plates differ by shape and brightness. All of it is static:
no pulsing (reduced motion / photosensitivity). All of it is
shape-first with color as redundant coding, because the owner has
red-green color-vision limitations. The art bible carries this rule
forward as a hard constraint: no effect, outline, or VFX may
conceal a telegraph, and no gameplay state may be carried by hue
alone. The QTE cue, HUD text, and map markers are Java-side and
outside the GL art pass, except that the cue's 350x180dp centered
presentation and the per-player status lines are the readability
baseline Stage G checks against.

### 2.12 Render cache and budgets: Production-ready (host-verified)

14 cache slots (2 static: counter/area scene, wet hall; 12 actor),
kinds 3-16, plus dynamic (0), shadow blob (1), hall (2), and eggs
(17, instanced scatter). Scratch holds 8190 LitVertex per flush;
cached models throw past 65536 packed vertices; one LitVertex is 15
floats / 60 bytes. The render-cost harness
(`tests/render_cost_tests.cpp`) enforces scene and model budgets on
host, including the no-cars rule over the kit builder inventory.
Quoted device baseline (from `docs/gfx.md`, not re-measured here):
frozen-fixture mean submission about 14.7 ms against the 33.33 ms
budget, 13 draws. No Anime Worcester device metrics exist; the
measurement plan is in the style guide.

### 2.13 What is missing

- Custom (non-primitive) mesh authoring: no converter, no asset
  files, no authored mesh in the tree. The representation supports
  it (2.1); the pipeline does not exist yet. Stage E owns the
  narrow converter; Stage B proves the need with one character.
- Outlines: no outline pass of any kind exists. The style guide
  picks the technique; nothing is prejudged here.
- Expression system: no faces beyond two eye boxes, no brows, no
  mouths, no expression states.
- Skeletal or keyframed animation: none. Pose tags + sines only.
- Emissive materials, normal maps, fog: design-only (AAA 1B).
- A silhouette test: no harness renders a black silhouette. Stage
  B must add one (host-side, from the model builders) before
  claiming a character reads.
- Current-build captures: none at current HEAD (see the header).

## 3. What makes each scene look unfinished

Code-grounded, in the brief's seven capture categories. Each is a
judgment about the geometry and shading the code produces, not a
claim about a screenshot.

1. **One playable character.** A sphere head on box limbs with two
   eye dots reads as a placeholder meeple, not a person. The
   3.5-head proportions, the flat box torso, and the shared
   fallbacks for 8 of 12 slots are the visible problem; the color
   + marker identity system works but carries all the weight.
2. **One representative NPC.** Same figure as the player with a
   different hat and tint. Geno, the most narratively important
   NPC, differs from the Market regular by a chef hat, a red
   headband, and a spoon: the figure underneath is identical.
3. **Golden Chicken.** The best-modeled entity in the game, and
   still a sphere with box wings. The per-phase geometry helps,
   but the shared sphere body dominates every phase, and the
   entrance cinematic uses a cruder box chicken.
4. **Worcester Public Market.** The most dressed scene, and still
   flat: hall boxes, joinery strips, lantern caps, and (since
   Batch C) a curb line, two planters, and a valance. No
   storefront depth, no rooflines, no window arrangements, no
   material transitions beyond flat colors and the 8-tile atlas.
5. **An outdoor street.** Ground color + facade color + up to 6
   box marks + a vista silhouette. Districts are distinguishable
   (the Feel Alive audit judged most "good" or "strong" on code
   evidence) but not memorable: the marks are boxes on a floor,
   and the LOD boxes are flat facade slabs.
6. **An interior restaurant.** The counter model (counter, menu,
   diners, trays, fullness bars) plus interior dressing, lit by
   the indoor ambient + lantern pools. Warm in palette, flat in
   geometry: stools, bowls, and fixtures are boxes, and the
   Technocopia interiors additionally lose the players entirely
   (2.6).
7. **A nighttime or rainy scene.** Rain draws; wetness darkens.
   But the light rig does not change with time of day on device
   (the atmosphere shader side is unlanded), so night is a palette
   state, not a lighting state. No fog, no glow, no wet-surface
   specular response beyond the flat wetness darkening.

## 4. Reconciliation inputs for the style guide

- **Feel Alive Batch C** added: 38 walk-up speakers (wired
  dialogue + models + keep-outs), Bellringer zone rendering,
  guarded-gate barriers, and Market/Canal identity marks. The
  style guide states the treatment of each (section 8 of the
  guide): kept and restyled through the same systems, never
  silently dropped, with the telegraph shape language carried
  forward as the template.
- **AAA lighting Phase 1A** is the current lighting authority; the
  Sprint A "no shadow maps" ceiling is stale and superseded.
- **The refused atmosphere shader patch** stays refused. It is
  not read, reused, or re-derived here or in any later stage.
- **APK size budget** is still owed from Boss. The ~5 MB target
  and the fact that real textures will exceed it are recorded as
  an open decision in the style guide; no budget is invented.
- **C++ engine performance findings** (neighbor rebuild, shadow
  upload duplication) are queued AFTER this operation. Stage A
  records the neighbor-rebuild cost multiplier as a constraint on
  environment geometry; it does not solve either finding.
- **Fortnite** is not a reference model. It is only the
  inspiration for the principle that a game can have good graphics
  without trying to be realistic. Nothing in this audit or the
  style guide treats it as a model to copy or reconcile against.
