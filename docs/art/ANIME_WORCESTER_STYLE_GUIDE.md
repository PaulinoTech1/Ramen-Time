# Anime Worcester Style Guide

Art bible for Operation Anime Worcester. Japanese anime style,
plainly (Boss decision, 2026-11-13). Stylized art + sophisticated
lighting, one direction: the AAA overhaul direction and the toon
direction are the SAME direction (Boss, 2026-11-13). Geometry +
visual design first: no bloom, grading, or post-processing first.
A beautifully lit pile of boxes is still a pile of boxes.

Fortnite is NOT the reference model. It is only the inspiration
for the principle that a game can have good graphics without
trying to be realistic. Nothing in this guide treats it as a model
to copy or reconcile against. The art direction stands on its own.

This guide is written to be generator-friendly: Boss is building
Ramen Forge, an asset generator for this game, and the conventions
here feed it. Section 10 states the machine-readable contract
explicitly. Stage E coordinates with Ramen Forge; it does not
build a competing pipeline.

Companion: `ANIME_WORCESTER_VISUAL_AUDIT.md` (same directory), the
Stage A current-state audit this guide is grounded in.

Standing rules that this guide does not override: the fixed
oblique camera is untouched; no gameplay changes; no save-format
changes; no JNI 132/139 change; no unilateral checksum re-baseline;
no new network requirements; no new paid dependencies;
original/licensed assets only; the refused atmosphere shader patch
(`docs/atmosphere-shader-unlanded.patch`) stays refused and is
never revived, rephrased, or routed around; the custom C++ /
OpenGL ES 3.x engine stays (no engine migration); 30 FPS floor on
the Pixel 10 Pro XL with before/after frame metrics per graphics
change (section 11); never invent visual approval (section 12).

## 1. Shape language

- **Silhouette first.** Every character, boss, and landmark must
  read as a black silhouette against a neutral background at
  gameplay camera distance. If a character is identifiable only
  when its name appears, the model is not done. The silhouette
  test (section 12) is run for every new model.
- **Tapered, curved forms.** Limbs taper; torsos narrow at the
  waist and widen at the shoulders; clothing has deliberate
  shapes and folds, not box intersections. Primitives remain
  legal for construction, collision proxies, distant scenery,
  and background props, but they must not define the visible
  anatomy of major characters or the most important silhouettes
  of major locations.
- **Clear part separation.** Head, hair, torso, sleeves, hands,
  legs, footwear, and accessories are visually distinct parts
  with readable boundaries. Overlapping same-color boxes that
  merge into one blob are a reject pattern.
- **Exaggeration with intent.** Worcester geography and landmarks
  stay recognizable, but shapes are deliberately exaggerated:
  rooflines, awnings, chimneys, towers, and storefronts get
  stronger profiles than the real buildings. Exaggeration
  reinforces recognition; it never erases the landmark.
- **Reject:** stacked boxes with a spherical head; a new model
  that differs from the old one only by color or by added
  primitive accessories; uniform repetition (identical props at
  uniform intervals); detail that exists only outside the
  playable camera view.

## 2. Character proportions

Starting point, not a mandate for every character: stylized human
figures of approximately 4.5 to 6 head-heights, adjusted for the
fixed camera and on-screen readability. Proportions vary
deliberately by age, role, personality, and visual function. Not
everyone is chibi; no one is photoreal.

- **Baseline figure (Ramen Forge default):** 5 head-heights.
  Total height about 1.6 world units (the current figure height,
  preserved so collision, camera fit, and trigger geometry do
  not move). Head height about 0.32 units. Shoulder width about
  0.36 units. Legs about 45% of height, torso about 30%, head
  about 20%.
- **Silhouette variants** (from `kCharacterTemplates`, already
  stored per character, currently unused by the renderer):
  standard (0), tall (1: +8% height, narrower shoulders), broad
  (2: same height, +20% shoulder/hip width), compact (3: -10%
  height, 4.5 head-heights). The variant is part of the
  character's identity, not a randomizer output.
- **Heads and faces:** recognizable facial structure, not a
  sphere with dots. See section 3.
- **Hands and feet:** simple shaped forms, not boxes. Hands read
  at the camera distance as a mitten/paddle shape with a thumb
  hint; footwear is a distinct shaped part, not a leg-colored
  box.
- **Bosses:** proportions follow the boss's identity, not the
  human baseline. The Golden Chicken's phases differ in body
  radius, head size, crest, tail, and wing geometry (section 7);
  regional bosses keep their distinct body plans from the scene
  contract and gain sculpted forms.
- **Reject:** a 3.5-head figure with a bigger hat; identical
  bodies with different colors; proportions that change the
  figure's footprint or height enough to move gameplay (the
  visual model must fit the existing collision and camera
  assumptions; if a design needs more room, that is a Boss
  decision, not a silent change).

## 3. Face and hair conventions

- **Faces** carry: eyes (shaped, with a highlight mark, not flat
  dots), eyebrows (a distinct part or atlas mark, used for
  expression), a mouth (a small shaped part or mark, never
  absent on a main character), and a nose hint (a minimal mark
  or small form; anime noses are small, not missing).
- **Expressions**, bounded set, in priority order: Neutral,
  Happy, Surprised, Angry, Worried, Hurt, Determined. The
  implementation is the smallest that reads: material swaps,
  facial component parts, or a compact facial atlas. No complex
  facial rig is required. Expression changes are visual state
  driven by gameplay state (hurt, victory, downed); they never
  change timings or rules.
- **Hair** is sectioned: bangs, sides, and back as distinct
  shaped masses with a readable silhouette from the front AND
  the back. Hairstyle is a primary identity channel (section 6):
  no two playable characters share a hair silhouette. Hair
  highlights are deliberate and controlled (section 5), not a
  uniform specular wash.
- **Back views matter.** The fixed camera shows backs often.
  Every character has a distinct back: hair mass, clothing
  shape, and a back item or accessory that identifies them from
  behind. The current back-item system (spoon, towel, notebook,
  ladle) is kept and extended, not replaced.
- **Reject:** two eye dots on a sphere; hair as a single sphere
  cap; a face that is identical across characters; expressions
  that require reading text to understand.

## 4. Material language

Built on the existing PBR-lite system (per-part roughness,
metalness, atlas tile). The anime direction tunes the response
per material family; it does not replace the system.

| Family | Roughness | Metalness | Response |
|---|---|---|---|
| Skin | 0.7-0.85 | 0.0 | Mostly diffuse, restrained specular. Softer band transitions than hard surfaces. |
| Hair | 0.4-0.6 | 0.0-0.1 | Deliberate controlled highlight band, not a broad wash. |
| Fabric (cotton, apron) | 0.85-1.0 | 0.0 | Broad, subdued highlight. Matte. |
| Fabric (satin, scarf) | 0.5-0.65 | 0.0 | One soft sheen direction. |
| Metal (cookware, gauges) | 0.25-0.4 | 0.7-0.9 | Sharp directional highlight. Uses the Metal atlas tile where the part is tiled. |
| Ceramic (bowls, plates) | 0.3-0.45 | 0.0 | Smooth highlight, clean edge. |
| Broth/liquid | 0.15-0.3 | 0.0 | Stylized reflection: one bright elongated highlight, no real-time reflection. |
| Wet pavement | 0.35-0.5 | 0.0 | Readable reflected light via the existing wetness darkening plus a restrained specular lift. No full reflection pass. |
| Wood | 0.7-0.85 | 0.0 | Wood atlas tile, grain reads. |
| Brick/stone | 0.85-1.0 | 0.0 | Brick/Stone atlas tiles, mortar reads. |

- **Atlas discipline:** the procedural atlas (8 used tiles, 8
  spare) is the texture system. New authored textures go through
  the atlas choke point (`buildAlbedoAtlas` return type) or a
  loader behind the same contract, with the same flat fallback.
  Tiles stay detail maps: luminance carries structure, the part
  color carries hue, except Water/Foliage where hue is the
  signal. No per-model texture files, no runtime downloads.
- **Emissive** (lanterns, signs, windows) is design-only until
  a later stage implements the AAA 1B emissive convention. Until
  then, emissive-looking surfaces use bright flat colors and the
  existing lantern-pool ambient; they do not get a fake bloom.
- **Reject:** one roughness/metalness for everything; a
  photoreal PBR target; a material that reads only in a static
  close-up and vanishes at gameplay distance.

## 5. Shading, outlines, and lighting direction

### 5.1 Toon shading

The vertex shader already quantizes diffuse light into three
bands (ndl > .62 -> 1.00, > .30 -> .68, else .42). The anime
direction KEEPS banded shading and tunes it per material:

- Hard surfaces (metal, ceramic, architecture): the existing
  three bands, possibly with a fourth deep-shadow band for
  bosses only, tuned on device.
- Skin and hair: softer transitions. Either narrower band steps
  or a smoothed band edge, decided by the Stage B prototype on
  device evidence, not guessed here. Harsh three-band shading on
  every surface indiscriminately is a reject pattern.
- The ambient/direct split from Phase 1A stays: ambient
  (ambient + lantern pools + rim) is never shadowed; direct
  (sun band + specular) is shadowed with the 0.2 floor. Any
  toon change preserves the fallback identity: with shadows off,
  the split sums to the previous term.

### 5.2 Outlines

Selective outlines only. The technique is chosen by the Stage B
prototype against measured cost and stability at render
resolution, in this preference order:

1. **Material-aware edge shading** in the existing shader
   (cheapest, no new pass): darken fragments where the normal
   turns away from the view direction past a threshold, gated
   per part by a material flag. This is the default unless the
   prototype proves it inadequate.
2. **Inverted-hull geometry** for bosses and hero characters
   only, if edge shading cannot hold a stable silhouette.
3. **Screen-space edge detection** only if justified by measured
   performance. It is the last resort, not the first idea.

Rules for any technique: outlines prioritize important
characters, bosses, and interactive objects. Outlines stay thin
at gameplay distance: twelve-player fights must not become
visually crowded. Outlines never outline telegraph geometry
(telegraphs carry their own shape language, section 9). Outline
color is a darkened version of the part color or a near-black
warm tone, never pure black on every surface.

### 5.3 Lighting direction

One sun (fixed direction `kShadowSunDir`, owned by
`gameplay/shadow_map.h`), ambient, three lantern pools (indoor),
rim. Warm key, cooler fill. Interiors read warmer than exteriors;
the Market hall reads warm and inviting; night dims the sun term
toward a moon floor that never reaches zero, with lantern pools
carrying interiors. Time-of-day lighting changes go through
`atmosphere.h` outputs as uniforms, designed fresh: the refused
patch is never the implementation. The shadow map (1024, 2x2
PCF) is the grounding system; contact-quad blobs stay until a
device gate proves shadows and a Boss-visible decision removes
them. The 2048 upgrade stays gated behind `renderQuality` and
the 1A device gate.

- **Reject:** a single global orange/blue filter called
  atmosphere; a new light per effect; a lighting change that
  washes out telegraphs or HUD contrast; any effect that needs
  a second full-screen pass without a measured budget.

## 6. The twelve player identities

The twelve are fixed, defined people (`kPlayerIdentities` and
`kCharacterTemplates`, pinned to agree by test). No redesign of
narrative identity, no renames. Differentiation uses, in
combination: hairstyle, head shape, height/proportions
(silhouette variant), clothing silhouette, layered outfits,
accessories, animation personality, distinctive back views, the
per-character symbol, and personal color accents. **Color alone
is never sufficient.** The owner has red-green color-vision
limitations; every identity must survive grayscale.

Per-character design anchors (symbol + silhouette + the blurb's
identity; the Stage F batch authors the full designs):

| Slot | Name | Symbol | Silhouette | Anchor |
|---|---|---|---|---|
| 0 | June | bowl | standard | The regular, first in every morning. Headband, tasting spoon. The Stage B prototype. |
| 1 | Theo | moon | tall | The night-shift cook's kid. Cap, towel, longer frame. |
| 2 | Wren | feather | compact | The student. Notebook, shorter frame, debate energy. |
| 3 | Sol | star | standard | The night owl. Bandana, ladle, late-night palette. |
| 4 | Noor | lantern | tall | The late-night courier, lantern lit. The lantern is the back item and the silhouette hook. Provisional name; Boss rename owed. |
| 5 | Pax | wave | broad | The broth engineer, always measuring. Measuring tools, broader frame. |
| 6 | Ember | flame | compact | The art-scene regular. Flame accent, compact frame, pop-up energy. |
| 7 | Nori | leaf | standard | The skeptical culinary student. Grading notebook, leaf accent. |
| 8 | Ciel | sun | tall | The observant wanderer. Notebook in hand, sun accent, tall frame. |
| 9 | Lou | spoon | broad | The ramen reviewer. Spoon, broad frame, five-stars-pending enthusiasm. |
| 10 | Inez | egg | compact | The quiet regular, same stool daily. Egg accent, compact frame, stillness. |
| 11 | Reed | chopsticks | standard | The experimental home chef. Chopsticks, broth-as-hypothesis clutter. |

Rules: the symbol appears on the character (chest mark, back
item, or accessory) and in the lobby/character-select
presentation, so identity survives even when the figure is
small. The number glyph above the head (7-segment digit in the
player colour on a dark plate) stays: it is the existing
non-color identity channel and the guide does not remove working
accessibility. Animation
personality (idle posture, walk energy, victory pose) differs
per character within the shared pose system; it never changes
timings or collision.

Stage F authored designs (2026-11-14, `anime_kit.h` +
`models.h`): every figure carries its symbol as a chest relief
on the apron. Hair, headwear, and back item per slot: June
sectioned masses / headband / tasting spoon; Theo short crop +
side sweep / cap / towel; Wren ponytail / feather clip /
notebook; Sol messy spikes / bandana / ladle; Noor braided bun
+ strands / lantern circlet / lantern; Pax wavy shoulder-length
/ gauge band / thermometer; Ember flame-swept / flame clip /
fan; Nori straight bob / leaf pin / grading clipboard; Ciel
long flowing + centre part / sun circlet / spyglass; Lou curly
puffs / spoon pin / star board; Inez low bun + smooth cap / egg
barrette / basket with eggs; Reed topknot + short sides /
chopstick pins / chopstick case. One deliberate deviation from
the anchor table above: Ciel carries a spyglass, not a third
notebook (Wren's closed notebook and Nori's grading clipboard
already cover notebooks); the spyglass honors the "observant
wanderer" anchor and keeps back-view silhouettes distinct, and
the sun chest relief carries her symbol. Recorded in
DECISIONS.md. Silhouette variants: tall (+8% height, narrower,
head scaled), broad (+20% width, same height), compact (-10%
body height, head unchanged, 4.5 head-heights). Pose offsets
stay unscaled across variants, so the cached/direct
shader-tag equivalence holds.

## 7. Golden Chicken: three phases, grayscale-distinct

Each phase is recognizable in grayscale from silhouette and
animation alone. Color is redundant coding, never the carrier.

- **Phase 1, Golden Chicken.** Regal, threatening silhouette.
  Gold-toned feathers, strong wing and tail structure,
  intimidating posture, expressive face, supernatural aura
  (restrained: a rim/aura treatment that never covers the
  telegraph rings). The current phase-1 geometry is the base;
  Stage C sculpts it (feather masses replace box wings, the
  sphere body gains a shaped breast and back line).
- **Phase 2, Phoenix Flower.** Darker, more aggressive
  silhouette. Black flame motifs (sculpted flame masses replace
  the six orbiting boxes; the orbit motion stays as the
  animation signature), dramatic feather forms, more
  threatening posture, distinct teleport presentation. The
  phase-2 silhouette must differ from phase 1 in body line and
  crest/tail masses, not only in flame props.
- **Phase 3, Poltriumph.** Green, poison-associated identity.
  Chaotic posture and movement, distinct proportions (broader
  body, lower stance), visually recognizable poison mechanics
  (the poison presentation is shape + motion, never green alone:
  the owner cannot rely on the green). Aggressive, unstable
  animation: the phase-3 idle and approach read as unstable
  compared to the regal phase 1 and the coiled phase 2.
- **Transitions.** The 90-tick phase transition is a visible
  transformation with a distinct pose per transition, not a
  color swap. Transformation spectacle never covers the arena
  telegraphs.
- **Reject:** a phase change implemented by changing the model
  color; phases that differ only in props while sharing one
  body; an aura effect that hides the telegraph rings.

Regional bosses follow the same rule in Stage F order of
gameplay prominence: distinct silhouettes, characteristic
movement, effects consistent with each boss's abilities, no
mechanics or difficulty changes. Susano's five stages escalate
in presentation, but Susano is not an early milestone: prove
the direction on the Golden Chicken first.

## 8. District color scripts

One shared color script, per area, reconciled with the existing
`DistrictLook` palettes and the material-kit palette (grounded
in the 2026-11-10 reference pack). Each script states ground,
facade, accent, light, and the NON-COLOR identity carrier: the
shape, pattern, or structure that distinguishes the district in
grayscale. No district is distinguished by hue alone.

| Area | Ground / Facade | Accent | Light | Non-color carrier |
|---|---|---|---|---|
| Market | Warm timber floor, cream + dark timber facades | Market yellow awning, red awning flanks | Warm amber, lantern pools | Awning valance + curb line + planters (Batch C marks, kept); stall joinery; counter dressing |
| Canal | Blue-grey stone, mill brick | Tan towpath, granite curbs | Subdued warmth, damp | Buried canal inlay with granite edges (Batch C curbs + towpath, kept); bridge/culvert shapes |
| Worcester Common | Green lawn, civic stone | Pale City Hall stone, white terra-cotta | Open daylight | Convergence disc (when earned); monument/fountain masses; tree masses, not uniform rows |
| Portland Street | Dark street, station brick + stone | Workshop warm windows | Artistic, workshop lighting | Union Station vista silhouette (single canonical copy); station canopy shapes |
| Kelley Square | Warm brick pavers, red/orange mill brick | Black awnings, yellow tactile strips | Energetic storefront | Paver crosswalk pattern; angular storefront shapes; three-decker clapboard masses |
| Southbridge Street | Diner cream + blue, lunch-car cream | Striped awning, neon tower panels (colored panels only, no lettering, no trademark) | Nighttime glow, nostalgic | Lunch-car silhouette; neon tower mass; diner stools + counter (interior) |
| Norwich Street | Deep blue-grey street, theatrical brick | Lamp glow, dramatic light pools | Theatrical, subdued backgrounds | Lamp-post pairs; stage-like framing; Antiquarian Society marker at its true location |
| Quinsigamond Lake | Sandy shore, muted blue-grey water | Dock timber, pale horizon | Cool, open, reflective | Water panel + dock shape; depth cues and distant shoreline; the lake-first composition |
| Technocopia Lobby | Pale cement floor, workshop walls | Equipment accents, safety marks | Compact technical lighting | Interior shell + equipment masses; bench/counter shapes. Interiors draw players only after the rendering-gap routing is decided (see below). |
| Technocopia Research (floor 6) | Cooler workshop floor, technical walls | Instrument accents | Cooler technical light | Lab bench rows, instrument silhouettes; distinct from the lobby by layout, not only palette. |

- **Grayscale rule:** every district pair must be
  distinguishable in a grayscale capture by structure, value
  contrast, or pattern, not by hue. Stage G runs the grayscale
  check per district.
- **Value discipline:** the ground/facade value contrast within
  a district stays strong enough that the walkable floor reads
  against the walls at the oblique angle. Do not darken floors
  into the walls for mood.
- **Weather interaction:** rain and wetness modulate the script
  (darker wet ground, stronger specular lift on wet surfaces)
  without changing the district's identity carriers.

## 9. Animation and VFX principles

- **Pose follows authoritative gameplay state.** An egg throw
  shows wind-up, release, and follow-through without changing
  the simulation's throw timing. A dodge shows anticipation and
  recovery without changing dodge duration or collision. No
  combat timing or collision rule moves to make animation look
  better.
- **Authored motion over procedural shaking.** Idle breathing
  and posture changes, walk/run/scooter cycles, dodge, throw,
  damage, recovery, victory, downed, and interact poses are
  authored per character personality within the pose-tag system
  (or its Stage E successor, if the prototype proves the tags
  insufficient). Random jitter is a reject pattern.
- **Squash and stretch** is used where appropriate (impacts,
  landings, chicken hops), controlled, and never on telegraph
  geometry.
- **Effects must not undermine gameplay.** Never conceal a
  telegraph beneath decorative effects. Hit sparks and impact
  flashes are short-lived and small. Screen shake stays minimal
  and respects reduced motion. No flashing patterns (see
  section 10, accessibility). At twelve players, important
  information stays legible: effects scale down in density as
  the player count rises, or they do not ship.
- **Chickens** get expressive head movement, feather/wing
  motion, anticipation before attacks, and distinctive
  transformation poses. **Players** get weight, direction,
  anticipation, and recovery.
- **Reduced motion** pins the camera to the gameplay frame, kills
  shake, and suppresses the damage flash (existing behavior).
  New animation respects the same flag: reduced motion shows the
  pose endpoints, not the flourish.

## 10. Accessibility rules (hard constraints)

- **Never hue alone.** No gameplay state, identity, district,
  telegraph, or hazard is carried by color alone. Shape,
  symbol, pattern, position, and text carry the distinction;
  color is redundant coding. This is the standing rule, and it
  is personal: the owner has red-green color-vision
  limitations.
- **Telegraph shape language is the template.** Filled plate vs
  hollow frame (discs), one ring vs two rings (telegraph vs
  execute), ring vs ring+cross vs double-ring+square
  (Bellringer zones), filled barrier vs open gate (guarded
  gates). New effects adopt the same discipline: a new danger
  presentation must differ from every existing one by shape.
- **No flashing.** No pulsing telegraphs, no strobing effects,
  no rapid luminance oscillation. The existing static telegraph
  distinction (no pulsing) is the rule for all new VFX.
- **Reduced motion** is honored by every new animation and
  effect (section 9).
- **Text scaling and HUD readability** are Java-side and
  unchanged by the GL pass, but Stage G verifies the new art
  against the HUD at UI scales 14/16/20sp: art must never cover
  HUD text or the QTE cue.
- **Silhouette and grayscale checks** (section 12) are part of
  every prototype's acceptance, not a final-stage afterthought.

## 11. Ramen Forge: generator contract

Conventions for Boss's asset generator. Everything in this
section is a contract: a model that follows it drops into the
existing renderer; a model that breaks it needs a pipeline
change, which is a Stage E decision, not a silent accommodation.

### 11.1 Coordinate system and units

- Y-up, front toward +z, base at y=0. Models are authored in
  LOCAL space and placed with `transformModel` (translate,
  rotate about Y, uniform scale). This matches the material-kit
  convention (`material_kit.h`) and every existing builder.
- Units are world units. Player height about 1.6. The arena is
  16x12. District walk bounds are about 16x12 per area; facades
  sit at about z +/-4.8, outside walk bounds.
- Facing: rotY 0 faces +z (south, toward the viewer). The
  renderer rotates parts by the facing yaw; authored models
  face +z in local space.

### 11.2 Mesh format (engine-native)

- Target representation: `ramen::Mesh` (triangle list) inside
  `ramen::Model` (list of `ModelPart`s). See
  `gameplay/mesh.h`.
- `MeshVertex`: position (x,y,z), unit normal (nx,ny,nz), shade
  (material multiplier, 1.0 for authored parts; the light model
  provides per-face variation), UV (u,v in 0..1).
- `validMesh` contract (enforced by host tests, must hold for
  every generated mesh): vertex count a multiple of 3; every
  normal unit length (0.99-1.01); shade in [0,1]; UVs in
  [0,1] (within 0.0001); finite positions.
- No index buffer: the converter expands indexed geometry to
  triangle lists. Shared vertices are duplicated; the converter
  must not emit degenerate triangles.
- Color and material are PER PART, not per vertex:
  `ModelPart{mesh, r, g, b, roughness, metalness, textureSlot}`.
  A model needing two materials in one connected mesh splits
  into two parts. `textureSlot` is -1 for flat color or an atlas
  tile index (0-7 used, 8-15 spare; section 4).
- Part budgets (enforced by the render-cost harness; raising a
  budget needs a harness run proving the 30 FPS budget holds):
  boss models 28 parts; player models capped by the harness;
  the Golden Chicken budget is 28 with worst case 27 today.
  Generated models must state their part and triangle counts;
  Stage B sets the precedent for what a character costs.
- Deterministic output: the same generator input produces the
  same mesh bytes. No RNG state, no timestamps in output. A
  generated model never changes after a save restore or an LOD
  churn (the material-kit determinism rule, extended to all
  generated assets).

### 11.3 Atlas and UV conventions

- Atlas: 256x256 RGBA8, 4x4 grid of 64x64 tiles, uploaded once
  per GL context. Tile lookup: `(tileXY + vUv) * .25`, where
  tileXY is (tile % 4, tile / 4). UV v=0 is the bottom of the
  tile as GL sees it (rows written bottom-up).
- Per-part UVs span 0..1 across the part's mapped region and
  land inside exactly one tile. A part maps to one tile only.
- Tiles are detail maps: luminance carries structure, part
  color carries hue (Water/Foliage excepted). A generated
  texture that bakes hue into the tile breaks the palette
  authority and is a reject pattern, unless the tile is a
  Water/Foliage-style signal tile, declared as such.
- New tiles use the spare slots 8-15 first. Growing the atlas
  past 16 tiles changes the divisor and tile math in one place
  (the `gfx.h` fragment lookup and `atlasTileUv`); that is a
  Stage E change with a device-memory check, not a Stage B
  change.

### 11.4 Naming and placement

- Builder names: `build<Name>Model` in the existing style
  (`buildPlayerModel`, `buildChickenModel`,
  `buildKettleWardenModel`). Generated-model builders live in
  `gameplay/` headers next to the hand-written builders they
  replace or extend, or in a `gameplay/generated/` directory if
  Stage E creates one. No generated code lands without its
  generator input (or a pointer to it) recorded in the header
  comment: provenance per asset, always.
- File placement: character builders in `gameplay/models.h`
  (players) / `gameplay/npc_models.h` (NPCs); boss builders in
  `gameplay/bosses/`; scene builders in `gameplay/scenes/`;
  shared vocabulary (heads, hair, clothing) in a new
  `gameplay/anime_kit.h` owned by Stage B, following the
  material-kit pattern (local space, deterministic, no save
  change, no cars).
- Asset sourcing: original or properly licensed assets only,
  attribution and licenses recorded. No copied commercial
  characters or proprietary art. Reference photos follow the
  existing licensing rule (private build, provenance per image
  in the reference manifest; distribution would need
  re-sourcing). No runtime asset downloads; the game stays
  offline-first; no recurring paid art-generation or hosting
  dependencies.

### 11.5 Pose and animation contract

- The resident-actor cache path encodes pose in vertex-shader
  tags (`gameplay/actor_pose.h`): part indices in
  `buildPlayerModel`'s living layout map to tags (1 = bob +
  rotate, 2 = held egg, 3/4 = legs, 5/6 = arms, 0 = static).
  A generated player model MUST either preserve the part-index
  layout the tags assume, or move the tag contract in the same
  step, with the depth program updated to match (posed shadows
  must match posed models). A model that silently breaks the
  tag mapping is a reject.
- `ActorKey` (12 floats) is the cache-rebuild key: only
  geometry/material-changing inputs belong in it. A new visual
  state that changes geometry (a new expression part, a new
  pose) must enter the key or the cache will draw stale
  geometry. Position, bob, and facing stay shader transforms.
  History: 10 floats at Stage A, 11 after Stage B (the
  expression element), 12 after Stage E (the breathing step,
  element 11). The breathing channel is quantized (15 ticks
  per step, 16 steps per 240-tick breath), idle-only,
  anime-figure-only, and suppressed under reduced motion; the
  shader tags carry no breath signal (section 16.4). The key
  never carries a per-tick walk phase (section 12 cache rule):
  breathing is quantized, and the charge state already
  rebuilds every tick.
- Animation stays procedural through the tag system until a
  Stage E prototype proves a skeletal/keyframed system
  necessary AND preserves the depth-program parity. No
  animation change lands without its shadow counterpart.

### 11.6 Export expectations (converter)

- The permitted pipeline (brief section 3A): author original
  models in a tool such as Blender; export glTF 2.0; convert
  OFFLINE at build time into the engine-native representation;
  load with no runtime dependency on Blender or any engine.
  The converter is narrow and validated for the features
  actually required: static triangle meshes with normals, UVs,
  and per-part materials. Do not implement the full glTF spec.
- The converter runs offline, produces deterministic output,
  and validates every mesh against the `validMesh` contract
  before emitting it. A converter existing is not production
  integration: a visible model must render through the
  production Android path.
- Stage E builds the converter only for what the approved
  prototypes require. Stage B may hand-author the prototype
  mesh in code (the current builder style) if that proves the
  art direction faster; the converter decision follows the
  prototype, not the other way around.
- Stage E note (2026-11-14): the converter decision is
  superseded. Ramen Forge is the pipeline (see
  `docs/art/RAMEN_FORGE_COORDINATION.md`); no converter is
  built in the game repo, and no Forge code enters it. The
  permitted-pipeline paragraph above remains the statement
  for any future offline conversion, but Stage E's scope is
  coordination, not a converter.

## 12. Performance constraints and measurement plan

- **30 FPS floor** on the Pixel 10 Pro XL, sustained. 60 FPS
  desirable when sustainable. No silent threshold changes: the
  release criteria in `docs/qa/release-criteria.md` and the
  provisional targets in `docs/qa/performance-checkpoints.md`
  (P50/P95 at or below 33.33 ms, investigate P99 above 50 ms,
  flag gaps above 100 ms) stand until Boss changes them.
- **Before/after metrics per graphics change**, recorded
  against a matching baseline: scene + player count, render
  resolution, presented frame times (P50/P95/P99), CPU
  submission time, GPU time where instrumentation permits,
  draw calls, triangle/vertex counts, texture/GPU memory, asset
  loading behavior, thermal status over a representative
  session, GL errors / shader failures. Instruments that exist
  today: `FrameTiming.java`, `glStats` groups, the render-cost
  harness (host), `dumpsys gfxinfo` (device, per the 1A
  checklist). A host benchmark, GPU submission timing, or
  emulator screenshot is never presented as sustained device
  performance.
- **No device metrics exist yet for Anime Worcester work.**
  The quoted baseline (frozen-fixture mean submission about
  14.7 ms, 13 draws, from `docs/gfx.md`) predates this
  operation and is a submission-time number, not presented
  frame time. Every stage records its own before/after pair
  from a current build; no metric is fabricated or carried
  forward from an older build.
- **Cost rules:** prefer shared material data and cached
  static geometry; avoid per-frame rebuilt geometry (the
  neighbor-rebuild finding makes this doubly true for district
  scenes until the queued engine work lands); avoid unbounded
  CPU allocations in render loops; keep fallback modes
  functional (mode 0/1, shadow failure, atlas failure, context
  loss + reinit); a heavier shader is justified only by a
  visible gain at an acceptable sustained cost.
- **Cache reality:** all 14 cache slots are occupied (2
  static + 12 actor). A new cached model needs a slot plan,
  not a slot assumption. The per-area facade swap decision is
  still open from the AAA design doc; Stage D/F must resolve
  it before adding cached district geometry.

## 13. Reconciliation: Feel Alive Batch C

Batch C's additions are kept and restyled through the new art
direction. None is silently dropped. Behavior is unchanged in
every case; only the visual treatment moves.

| Batch C addition | Treatment under Anime Worcester |
|---|---|
| 38 walk-up speakers (wired dialogue, models, keep-outs, placement) | KEPT. Speakers restyle through the NPC figure system (section 3): same spot table, same routing, same looks table structure, new sculpted figures in Stage F. The speaker count (38) makes this the largest NPC restyle batch; it is sequenced after the Stage B prototype proves the figure system. |
| Bellringer zone rendering (wave ring, silence ring+cross, resonant floor double-ring+square) | KEPT EXACTLY in shape language. The zone geometry is the template for telegraph presentation (section 10). Restyling may refine line weight or brightness but must not change the three shapes or their sim derivation (`visibleZone`). |
| Guarded-gate barriers (beam + stile + threshold bar, dark iron grey) | KEPT. The barrier shape stays; Stage D/F may add material detail (iron texture, rivets) that preserves the filled-vs-open read at distance. No boss names in 3D, ever (C2). |
| Market identity marks (curb line, two planters, awning valance) | KEPT as the base layer Stage D builds on. The Market showcase composes around them; it does not remove them. The valance becomes part of the storefront system. |
| Canal identity marks (granite curbs, towpath strip) | KEPT as the base layer. The Canal restyle composes around the inlay + curbs + towpath; the D7 no-overlap pin (marks clear the inlay region) stays enforced by test. |

The Batch C behavior pins (C2 spoiler gating on
`BossRecord.discovered`, liberation lines, modal ownership,
shape-based discs/rings) are behavior, not art, and are
untouched by this operation. The Technocopia interior rendering
gap (players/roster/pedestrians not drawn indoors) is a
pre-existing gap whose routing is still unanswered; Stage D/F
interior work accounts for it but does not fix it without the
routing decision.

Stage E note (2026-11-14): the Technocopia routing is DECIDED
(Boss, 2026-11-14). Forge-built assets will fill the
interiors. Game-side integration remains gated, so the gap
itself is unchanged by Stage E; interior work waits on the
authorized call site (coordination doc, section 5).

## 14. Open decisions

- **APK size budget (owed from Boss).** The standing target is
  about 5 MB. Real textures and authored meshes will exceed it.
  The objective is an attractive, efficient game with a
  defensible storage footprint, not the smallest possible APK
  at any visual cost. No budget is invented here; Stage E's
  pipeline decisions (atlas growth, mesh density, converter
  output size) wait on Boss's number. Until it lands, stages
  record the size cost of what they add and keep the procedural
  fallback working. Stage E note (2026-11-14): the increase is
  APPROVED in principle (Boss, 2026-11-14); the number is
  still owed. Until it lands, stages keep recording the size
  cost of what they add.
- **Visual approval dependency.** Every prototype needs Boss's
  eyes on a real build. No device build at current HEAD exists,
  and the RT_2 signing key moves PC-to-PC by Boss's hand only.
  Visual acceptance is therefore an explicit dependency of
  Stages B, C, and D, recorded here, not assumed away. No
  visual approval is ever invented.
- **Outline technique** (section 5.2): decided by the Stage B
  prototype on device evidence.
- **Toon band softening for skin/hair** (section 5.1): decided
  by the Stage B prototype on device evidence.
- **Converter vs hand-authored prototype** (section 11.6):
  decided by Stage B's needs; the converter is built only for
  what approved prototypes require. Stage E note (2026-11-14):
  superseded; Ramen Forge is the pipeline (coordination doc).
- **Cache-slot plan for new district geometry** (section 12):
  resolved by Stage D before adding cached geometry.
- **2048 shadow map** behind `renderQuality`: decided from the
  1A device gate, not now (AAA design doc section 6).

## 15. Stage B plan: one character prototype

**Character: June** (slot 0, "the regular, first in every
morning"). June is the most-seen playable character: first slot,
first in the tutorial, first in every morning. Her current
model is the baseline every other slot shares, so a June
prototype that reads proves the figure system for all twelve.
Her identity anchors are fixed: bowl symbol, standard
silhouette, blue identity color, headband, tasting spoon back
item.

**What Stage B builds:**

1. A sculpted June model following sections 1-3 and 6:
   5-head proportions, shaped head with face (eyes with
   highlights, brows, mouth, nose hint), sectioned hair with a
   distinct back silhouette, tapered torso with a shaped apron,
   shaped arms/hands/legs/footwear, headband, tasting spoon.
   Authored either by hand in the builder style or through a
   first narrow converter pass (section 11.6 decision).
2. The shared vocabulary it needs in `gameplay/anime_kit.h`:
   head/face/hair/torso/sleeve/hand/pant/apron/footwear
   builders that later characters reuse. Only what June needs;
   no speculative vocabulary.
3. Two expressions beyond Neutral (Happy and Determined, the
   victory and combat reads), through the smallest working
   mechanism (section 3).
4. Walk/movement animation through the existing pose-tag
   system, plus the idle breathing posture. Pose follows
   gameplay state; no timing or collision change.
5. The silhouette test: a host-side check rendering the black
   silhouette and asserting June reads distinct from the old
   model and from a second character's silhouette (Theo, as
   the tall contrast). No silhouette test, no pass.

**Systems touched:** `buildPlayerModel` slot-0 path
(`gameplay/models.h`), `actor_pose.h` tag contract (preserve
or move with depth parity), the render-cache `ActorKey`
(if a new visual state changes geometry), host tests
(model + silhouette + render-cost), and the NDK syntax check
on PS5Killer for any `native.cpp`/`gfx.h` touch (none expected
unless the outline technique needs a shader change, in which
case the shader change is scoped, measured, and fallback-safe).

**What production integration means:** the new June renders
through the production Android path in place of the old slot-0
model in the tutorial, the opening, fights, and exploration;
the old model is gone from the slot-0 path (no side-by-side
flag, no dead code); the host gate is green; the render-cost
harness passes; and the device evidence below exists.

**Device evidence required (Boss's hand, Studio build):**
front view, back view, side view, neutral expression, two
expressive poses, walk/movement animation, in-game view at the
normal camera distance, low-quality fallback if required, and a
direct comparison against the original model. Before/after
frame metrics per section 12 for the scenes June appears in.
Visual approval is Boss's, on those captures, and is recorded
as outstanding until he gives it.

**What Stage B does NOT do:** the other eleven characters
(Stage F); the outline technique decision beyond what June
needs to read (section 5.2, decided here only if June proves
it); any shader rewrite; any save, JNI, or gameplay change;
any revival of the refused patch; any asset download or paid
dependency.

**Acceptance (brief section 13, character):** distinguishable
without relying only on color; clearly improved from the
original primitive model; recognizable at gameplay camera
distance; cohesive anime proportions; appropriate facial
features; readable movement and combat poses; no broken
geometry, obvious seams, inverted normals, or unacceptable
clipping. A host test showing more vertices is not proof the
model looks better. A shader compiling is not proof of a
superior art style.

## 16. Shared vocabulary conventions (Stage E)

Stages B, C, and D each shipped a sculpted vocabulary. Stage E
consolidates them into one documented shared vocabulary. No new
geometry ships in Stage E; this section records where each
builder lives, how it is named, and the conventions every
sculpted model follows. Stage F builds on this section.

### 16.1 Homes

| Vocabulary | Home | Contents |
|---|---|---|
| Generic geometry | `gameplay/anime_kit.h` | Lathe, ellipsoid, arc-strip, rotation, and mirror builders; `featherMesh`. |
| Figure builders | `gameplay/anime_kit.h` | Head, face, hair, torso, arm, leg, apron, headband, spoon builders; expression and breathing derivations; figure materials. |
| Environment vocabulary | `gameplay/scenes/market_showcase.h` | Canopy, scallop strip, arch panel; the eight Market element builders. Reuses the generic builders; never duplicates them. |
| Materials | `gameplay/material_kit.h` | Environment material families and palette constants. Figure materials live with the figure builders. |
| Assembly and dispatch | `gameplay/models.h` | Player and boss builders, dispatchers, fallback gates. |
| Pose and cache key | `gameplay/actor_pose.h` | Part-index tag layout, `ActorKey`, pose derivations. |

### 16.2 Naming

- Generic builders are unprefixed and end in `Mesh`
  (`latheMesh`, `ellipsoidMesh`, `arcStripMesh`, `featherMesh`).
- Figure builders are `anime`-prefixed (`animeHeadMesh`,
  `animeFaceMesh`, `animeArmMesh`). A builder that serves both
  figures and bosses stays generic (`featherMesh`).
- Environment element builders are `buildShowcase*`
  (`buildShowcaseDoorAwning`); environment vocabulary builders
  stay unprefixed `*Mesh` (`canopyMesh`, `scallopStripMesh`,
  `archPanelMesh`).
- Validators are `<subject>Valid` (`animeFigureValid`,
  `goldenPhase1Valid`, `showcaseValid`) and share
  `modelPartsValid`, the one helper the three prototypes
  duplicated (the per-part `validMesh` loop). Each validator
  keeps its own count, budget, and bounds checks; the shared
  helper changes no accept/reject behavior.
- Derivations are plain verbs (`playerExpression`,
  `breathStepFor`, `breathLift`). Constants are `kAnime*`
  (figure), `kShowcase*` (environment), `kBreath*` (breathing).
- Builders that look alike but differ deliberately stay
  separate: the Golden `flash` lambda excludes eyes and
  flames, so it is not `applyHitFlash`; lathe profiles are
  data, not duplicated logic; the `place` lambdas differ per
  builder and stay local.

### 16.3 Authoring conventions

- Local space: Y up, front +Z, base y = 0, centred in x/z.
  Builders are deterministic pure functions of their inputs.
- Every part is a valid mesh: `validMesh` everywhere, checked
  by the fallback gate before the model renders. A failed
  gate falls back to the verbatim legacy model (figures,
  bosses) or omits the dressing (environment); a sculpted
  model never renders blank.
- Strips and sheets emit both faces, so the silhouette stays
  solid from every angle. Normals are authored, not derived
  from winding: lathe and ellipsoid builders compute normals
  from the profile or gradient so scaled shapes shade
  correctly.
- Part-index layout is a contract: the tag mapping in
  `actor_pose.h`, the health/number append order, and the
  depth program all assume it. A new part moves all three in
  the same step.
- Budgets are recorded per element and per model, measured
  by test, never estimated. The decided budgets are players
  5100, bosses 4000 (players re-pinned from the Boss-decided
  5000 of 2026-11-14 by the dots-to-numbers fix, 2026-11-23:
  June measures 5052 with the number glyph; the re-pin needs
  Boss's word). Stage F trimmed June to 4980; the 5112 figure
  was pre-trim.
- No speculative vocabulary: a builder enters the shared kit
  only when a shipped prototype needs it.

### 16.4 Pose, expression, and breathing

- The shader tags carry walk, dodge, and charge (section
  11.5). They cannot carry a breath signal: `actor.z` drives
  both the bob and the limb swing, so any tag that lifts the
  chest would swing the legs (Stage B verdict, confirmed
  against the shader source in Stage E).
- Expressions and breathing ride the cache key instead: the
  expression is element 10, the quantized breath step is
  element 11. Both are derived from player state by pure
  functions, applied through the existing builder channels
  (face-part geometry, the `yOff` lift), and pinned by the
  cached/direct equivalence test.
- Breathing is idle-only, anime-figure-only, and suppressed
  under reduced motion. Step 0 is exactly neutral. Legacy
  figures are byte-identical at any step.

### 16.5 Ramen Forge boundary

- Ramen Forge is the asset pipeline; the game repo builds no
  converter and holds no Forge code (coordination doc,
  section 6). The shared vocabulary in this section is the
  hand-authored procedural vocabulary the prototypes shipped
  with. If the authorized call site ever lands, generated
  models arrive through Mode A exports verified against the
  real engine headers; the vocabulary conventions here still
  govern the hand-authored fallback models.
