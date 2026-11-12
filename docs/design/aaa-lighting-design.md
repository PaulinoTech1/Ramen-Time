# AAA Lighting Design: Realistic Light, Stylized Art

Direction: Boss, 2026-11-12. Realistic light, stylized art. The light
rig, shadows, and atmosphere move toward a AAA look; the art stays
stylized and readable from the fixed oblique camera. This document
covers all of Phase 1 (lighting) and the interfaces Phases 2 to 4
build on. Phase 1A implements the shadow map only; normal mapping,
emissive materials, and fog stay design-only in 1A.

## 1. Standing constraints

- The fixed oblique camera stays. No view matrix, no CameraFrame tilt
  changes (tilt .8/.55 baseline untouched). The shadow frustum fits
  the existing projection; it never moves the camera.
- Graphics only. Zero gameplay behavior changes, zero save-format
  changes. No session, arena, quest, or progression file is touched
  by Phase 1. The only gameplay header added is pure math
  (`gameplay/shadow_map.h`), which no gameplay system includes.
- 30 FPS floor on the Pixel 10 Pro XL. Every phase is gated on device
  frame times plus screenshots before the next phase starts.
- GLES 3.0 path only. Vulkan (`vk_game.*`) stays parked and untouched.
- No new copyrighted media. No asset files are added in Phase 1A.
- Every GL change in this phase is IMPLEMENTED_UNVERIFIED until a
  device build proves it. The host gate covers the math only.

## 2. Current state (audited 2026-11-12, main 9c73b6e1)

- One fixed directional light in the vertex shader (`gfx.h`), PBR-lite
  (roughness/metalness per part, Blinn-Phong specular), vertex-lit.
- No shadow maps, no screen-space passes, no post-processing. Contact
  shadows are flat dark quads (`GpuScene::shadow`). The contact AO
  term is fake (height-based darkening, not occlusion).
- One procedural 256x256 8-tile albedo atlas generated in code. No
  asset texture loading. Shaders are inline strings in `gfx.h`.
- Models are procedural primitives. Rain exists; there is no general
  particle system. Bosses have per-boss primitive builders.
- Two draw paths: the lit path (`GpuScene`, vertex stream, kinds 0-9)
  and the flat legacy box path (`GpuBoxes` / `boxBatch`, unlit).
  Only the lit path receives light, so only it receives shadows.
- Device headroom: p99 7 ms frame submission in Market exploration
  (2026-11-12 device pass). There is GPU budget to spend.
- `gameplay/atmosphere.h` already computes time-of-day tints and
  weather scaling on the CPU side, host-tested. Its shader side
  lives in an unlanded patch that must NOT be landed (a landing
  attempt was refused 2026-11-10; do not retry, rephrase, or route
  around it). Phase 1B fog work is designed fresh from the
  `atmosphere.h` outputs and the current shader, without that patch.

## 3. Phase 1A: directional shadow map (implemented)

### 3.1 Architecture

One ortho depth texture, fitted every frame to the fixed camera view,
rendered in a depth-only pre-pass, sampled with manual 4-tap PCF in
the fragment shader.

- Depth texture: 1024x1024, `GL_DEPTH_COMPONENT16`, NEAREST filtering,
  CLAMP_TO_EDGE, in a depth-only FBO (no color attachment). 16-bit
  depth is enough for the fitted range (about 45 world units over
  65535 steps, about 0.0007 units per step) and halves bandwidth
  versus 24-bit.
- Frustum fit: the world-space box visible through the oblique
  projection (from `CameraFrame`, aspect, and half-height, plus a
  margin for off-screen casters) is transformed into light space;
  the light-space translation snaps to the texel grid and the ortho
  bounds snap outward from the shifted fitted box, so a panning
  camera keeps the same world-to-texel mapping and the shadows do
  not shimmer (the frustum moves in whole-texel steps; only the
  depth translation moves smoothly). Snapping the bounds alone does
  not stabilize the mapping: the view matrix tracks the pan
  continuously (Grok G-021, fixed with a static-point UV pin test).
  The fit math lives in `gameplay/shadow_map.h` (no GL includes) and is
  pinned by host tests. The light direction is the shader's existing
  sun direction, owned by the same header as `kShadowSunDir`, so the
  shadow frustum and the lighting band can never disagree.
- Depth pass: the frame's already-queued stream commands are replayed
  once with a depth-only program before the color pass
  (`VertexStream::replayDepth`, which leaves the queue intact for
  the color pass). The depth program is the same vertex shader
  body compiled with `SHADOW_DEPTH`, so the resident-actor tag
  transforms (bob, facing rotation, limb swings) apply identically
  and posed shadows match posed models. The replay dispatcher
  (`issueDepthCommand`) selects the depth variant by the command's
  run function: `GpuScene` commands (kinds 0, 2, 3-8) and `GpuBoxes`
  commands cast; contact blobs (kind 1) and decorative eggs (kind 9)
  do not cast, and legacy commands (guides, rain, mode-1 boxes) are
  skipped entirely. Eggs still receive shadows (they share the lit
  shader body). Boxes cast and receive through their own depth
  program and shadow lookup in `boxes.h`; the flat box shader scales
  its whole color by the shadow factor (no ambient/direct split).
  The replay re-uploads the staged vertices (same bytes as the color
  pass upload); that redundancy keeps `draw()` untouched.
- Color pass: the vertex shader splits lighting into an ambient part
  (ambient + lantern pools + rim, never shadowed) and a direct part
  (sun diffuse + sun specular, shadowed), and passes a light-space
  coordinate plus the normal/light dot product. The fragment
  shader computes the bias from it and runs the PCF, applies a shadow floor (shadowed fragments keep 20% of the
  direct term, reading as bounce light), and multiplies by the
  atlas and grout terms exactly as before. With shadows off, the
  split sums to the previous single term, so the fallback look is
  today's look.
- Bias: `bias = base + slope * (1 - ndl)`, computed per vertex from
  the existing normal/light dot product. Surfaces facing away from
  the sun get more bias (cheap slope-scale bias without a normal
  varying). Constants live in `gameplay/shadow_map.h` and are
  injected into the shader preambles as `#define`s, so the header
  is the single source of truth and the shader cannot drift from
  the tested math.

### 3.2 Defaults picked (with reasoning)

- Map size 1024. The fitted view is roughly 34 by 40 world units in
  light space, so 1024 gives about 29 texels per unit (about 3.4 cm
  per texel): crisp enough for stylized silhouettes, soft enough
  with PCF to avoid a hard CG look. 2048 doubles texel density but
  quadruples depth memory and fill cost; it is the documented
  upgrade hook if the device budget allows (see section 6).
- PCF 4 taps (2x2, half-texel offsets). Manual taps on a NEAREST
  depth texture are deterministic on every ES 3.0 driver; hardware
  compare-mode filtering varies by driver and is avoided. 4 taps
  soften the edge without the cost of 9 or 16.
- Bias base 0.0015, slope 0.0035 (in post-projection depth units).
  Base is about 98 depth steps at 16-bit precision (0.0015 x 65535
  = 98.3), about 6.5 cm of world bias over the fitted 43.46-unit
  near/far span, plus slope up to about 15 cm on glancing faces
  (corrected per Grok G-021; the earlier "2 depth steps" reasoning
  was wrong): enough to kill acne on facing surfaces, small enough
  to avoid visible peter-panning. Slope adds up to 0.0035 on
  surfaces facing away from the sun, where acne is worst. Both are
  tunable from the header; the verification checklist covers acne
  and peter-panning explicitly.
- Shadow floor 0.2. Shadowed fragments keep 20% of direct light.
  Pure black sun shadows read as a rendering bug on a stylized
  game; the floor reads as bounce light and keeps telegraphs and
  HUD contrast intact.
- Frustum margin 2 world units, max caster height 12, world clamp
  box x [-24, 24], z [-20, 20], y [-1, 12]. The margin covers
  off-screen casters whose shadows fall inside the view. The clamp
  only bites in extreme cinematic tilts, where it bounds the worst
  case instead of letting the frustum explode.
- Shadows active only when the vertex stream is enabled
  (`graphicsMode > 0`). Mode 0 draws immediately with no command
  list to replay, so it keeps today's rendering exactly. Mode 1
  and mode 2 (the production path) get the map for `GpuScene`
  models; mode-1 boxes go through the legacy path and do not
  participate (they render exactly as today).

### 3.3 Fallback behavior (the contract)

- If the depth program fails to compile or link at init, or the
  depth texture/FBO fails or is incomplete when first created
  (lazily, by `ensureShadowMap`), `shadowFailed` latches and the
  game renders exactly as today: contact-quad blobs under
  characters and bosses, `shadowOn` 0 in every shader, no behavior
  change. Failures are swallowed locally (the GL error flag is
  consumed inside shadow setup) so a shadow failure can never fail
  initialization, and a latched failure is never retried.
- The contact-quad path (`GpuScene::shadow`) is untouched: blobs
  keep drawing under characters and bosses whether or not the
  shadow map is active. The blob is cheap grounding that survives
  shadow failure; under a real shadow it deepens slightly, which
  the device checklist covers. Removing blobs once shadows are
  proven is a Phase 1B decision, not a 1A behavior change.
- If the context is lost, init re-runs, all shadow handles reset,
  and `shadowReady` is false until the first new shadow pass. The
  one warm-up frame in `initialize()` runs before any shadow pass
  and samples nothing (shadows off until ready).
- Known limitation, documented not hidden: if the stream drains
  mid-frame, the drained commands are issued to the color target
  immediately and are absent from that frame's shadow map. Those
  casters render lit with no cast shadow for that frame. Three
  drain paths exist: command/staging overflow (2048 commands or
  4 MB, about 20x headroom over typical frames, so pathological),
  plus two explicit drains that are more plausible in practice
  (Grok G-021): `GpuScene::cached` drains when a cache slot is
  rebuilt after being queued this frame, and `scatter` drains when
  egg progress changes after being queued. A future step can
  depth-issue at drain time to close all three; it is not needed
  for 1A. Watch `stream_drains` on device.

### 3.4 Interactions checked

- Indoor/outdoor: shadows apply in both (one code path). Interiors
  keep the ambient term, lantern pools, and rim, so a roof casting
  over the Market hall reads as interior shade, not blackness. The
  checklist verifies indoor readability explicitly.
- Arena/district/opening/counter/map/fortune/probes: all render
  through the same frame function and stream; the shadow pass runs
  for every scene the same way. The map schematic and fortune
  scenes draw mostly boxes; boxes and lit models in them shadow
  normally.
- Pause: the frame still renders with a frozen session; the shadow
  pass replays the same commands with the same result.
- Render scaling FBO: the shadow pass saves and restores the
  framebuffer binding, viewport, blend, and depth-test state, so
  the offscreen color target is untouched. Color writes are
  disabled with `glColorMask` during the replay (the shadow FBO
  has no color attachment) and restored after; no draw-buffer
  state is touched.
- Profiling: the depth pass is not timed separately (`glStats`
  groups are untouched by the depth path); the frame-level timers
  and the 30 FPS gate cover it. A dedicated depth-pass timer is a
  Phase 1B instrumentation item if the gate gets tight.
- Context loss, graphicsMode 0, eggs, legacy boxes: covered in 3.3
  and 3.1. No Java changes. No save changes. No gameplay files
  changed except the new pure-math header.

## 4. Phase 1B: design only (not implemented in 1A)

### 4.1 Normal mapping

- Add a normal atlas alongside the albedo atlas: same 8-tile layout,
  same UV convention, generated procedurally first (flat + bevel
  normals per tile), photo-derived later under the Phase 2 texture
  pipeline. One new sampler, one new varying (tangent-space basis
  is derivable: the primitives are axis-aligned, so the tangent
  frame comes from the geometric normal plus a fixed up reference,
  no tangent attribute needed).
- Per-part control reuses the material triple: add a normal strength
  by extending `ModelPart` with a `normalScale` defaulting to 1, or
  pack it into the unused sign of `textureSlot`. Decide at
  implementation; keep the vertex layout at 15 floats if possible
  (a 16th float breaks every VAO offset in `gfx.h`, `stream.h`
  consumers, and the warm-up triangle: budget a layout migration
  if the strength needs its own channel).
- Normal-mapped lighting stays in the vertex shader only if the
  gain is visible; otherwise the diffuse term moves to the fragment
  shader (see 5.2). The shadow split in 1A already separates
  ambient from direct, so a fragment-side normal perturbs only the
  direct term.

### 4.2 Emissive materials

- Add an emissive channel to the material triple's spare capacity:
  either a per-part emissive color + intensity in `ModelPart`
  (layout migration, see 4.1) or an emissive tile convention in the
  atlas (tiles whose albedo is emissive, flagged per part by a
  `textureSlot` range). The tile convention is cheaper and fits
  lanterns, signs, and windows, which are already atlas-tiled.
- Emissive bypasses shadows and the sun band (it is light leaving
  the surface), adds to the ambient part, and blooms in Phase 3.
  Keep emissive out of the shadow depth pass (emissive surfaces
  still cast; only their outgoing light ignores shadows).

### 4.3 Fog and atmosphere

- Fresh design from `gameplay/atmosphere.h` outputs (time-of-day
  tint, weather wetness) plus a distance fog term in the fragment
  shader: `fogFactor` from the existing `world` varying and the
  camera pan, mixed toward a per-area fog color. Fog applies after
  the shadow multiply (fogged fragments are atmosphere, not sun).
- The unlanded atmosphere shader patch stays unlanded. Do not read
  it, reuse it, or re-derive from it. The 1B fog shader is written
  fresh against the current shader and the `atmosphere.h` API.
- Telegraph and HUD readability is the gate: fog must never wash
  out amber/red telegraphs or the objective line. The checklist in
  section 7 extends to fog density per area and time of day.

### 4.4 Light rig

- The rig stays one sun plus ambient plus three lantern pools plus
  rim (the `atmosphere.h` contract). 1B does not add lights; it
  makes the existing rig time-aware: sun color/intensity and
  ambient follow the in-game clock through `atmosphere.h` tints,
  passed as uniforms per frame. The shadow direction stays fixed
  (the sun direction constant) in 1B; a moving sun direction is a
  Phase 3 consideration, because it re-fits the frustum every
  frame and interacts with texel snapping.
- Night: the sun term dims toward a moon floor (never zero, so
  shadows stay defined); lantern pools carry interiors. The exact
  night floor is tuned on device, not guessed here.

## 5. Interfaces for Phases 2 to 4

### 5.1 Asset texture pipeline hooks (Phase 2)

- The atlas upload in `GpuScene::initialize` is the single choke
  point: `buildAlbedoAtlas()` returns RGBA pixels today. Phase 2
  replaces the generator with an asset loader behind the same
  return type (decode on a worker thread, upload on the GL thread,
  same `hasAtlas` fallback to flat rendering on failure).
- The `textureSlot`/`vMaterial.x` tile convention and the
  `(tileXY + vUv) * .25` lookup stay. A larger atlas (more tiles)
  changes only the divisor and the tile math, both in one place.
- Normal and roughness atlases (4.1) reuse the same loader and the
  same fallback contract: any failed upload disables that map only.

### 5.2 FBO post-processing plan (Phase 3)

- The render-scaling FBO in `native.cpp` (`ensureFbo`, blit program)
  is the post-processing hook: when post is on, the color pass
  always renders to the offscreen target and the blit program
  becomes the post chain (bloom extract/blur, vignette, color
  grade). The shadow FBO is independent and unaffected.
- The post chain must preserve the current fallback: an incomplete
  post FBO renders directly, exactly as the scaling path does
  today. Post runs at the render target resolution, never above
  it, to bound fill cost.

### 5.3 Model and animation budgets (Phase 4)

- Current budgets stand until Phase 4 re-baselines them: boss
  models 24 parts, player models capped by the render-cost
  harness, 6 static cache slots (all occupied). Phase 4 raises
  part budgets only with a new harness run proving the 30 FPS
  budget still holds, and only with a cache-slot plan (the
  per-area facade swap decision is still OPEN).
- Animation stays procedural (actor pose tags in the vertex
  shader). Any skeletal system must preserve the tag contract the
  depth program relies on (posed shadows match posed models), or
  the depth program must be updated in the same step. No
  animation change lands without its shadow counterpart.

## 6. Performance budget

- Depth pass cost: one extra draw per caster command, depth-only
  (no texture fetches, no blending, minimal fragment work), at
  1024x1024. Expected under 3 ms on the Pixel; the device gate
  allows 5 ms. Zero extra uploads (same buffers, same staging).
- Fragment cost: 4 depth taps per lit fragment, NEAREST, plus one
  branch. No new fullscreen pass in 1A.
- Memory: 2 MB depth texture (1024x1024x16-bit) plus one FBO. No
  per-frame allocation.
- Draw calls: casters double (depth + color). The frozen-fixture
  baseline is 13 draws; the depth pass adds about 13. Total draw
  budget for 1A stays under 100 per frame in the heaviest district
  scene; the harness and the device log (`scene_draws`) are the
  check.
- 2048 upgrade hook: if the device gate shows more than 10 ms of
  headroom after 1A, a follow-up may raise the map to 2048 (8 MB,
  4x depth fill) behind the `renderQuality` setting. Not in 1A.

## 7. Device verification checklist (Boss, Pixel, Studio build)

Shadows are IMPLEMENTED_UNVERIFIED until every item below passes.
Check against a build at or after the 1A push; earlier builds have
no shadow map and the checklist does not apply. Shader syntax was
validated by glslangValidator 14.3.0 (12/12 variants, GLSL ES 300)
on the PS5Killer emulator tree per Grok G-021; that narrows but
does not close device verification (drivers can differ), and the
depth-only FBO GL_NONE fix plus the translation snap landed after
that validation, so the checklist still gates the device sign-off.

1. Market exploration, daytime: characters, stalls, and the hall
   cast soft directional shadows on the floor; shadows point away
   from the sun (up-left of objects, matching the warm band).
2. District exploration (Canal, Common, Kelley): buildings and NPCs
   cast; no shadow acne (flickering stripes) on floors or walls;
   no peter-panning (shadows visibly detached from feet).
3. Golden Chicken arena: chicken and players cast during all three
   phases; the shadow follows the chicken's height (smaller and
   lighter as it rises is fine; detached or missing is not).
4. Regional fight: the regional boss and players cast; telegraph
   rings stay readable over shadowed ground.
5. Interiors (Market counter, Miss Ramen, Betty's, Technocopia):
   readable, no black-out; lantern pools still warm the counter;
   props cast small shadows on the counter floor.
6. Opening walk and entrance: walkers cast outside the Market;
   the counter dialogue scene stays readable.
7. Camera moves: pan across a district and through a cinematic;
   shadows do not shimmer, swim, or pop as the camera moves
   (texel snapping check). Cinematic close-ups keep shadows.
8. Fallback path: if the build has any shadow failure (log line or
   missing shadows with blobs present), the game still renders
   correctly with contact blobs and no crash. Report the failure;
   do not ship around it silently.
9. Frame times: Market exploration and a boss fight, 2 minutes
   each, `dumpsys gfxinfo`: p99 under 33 ms, janky under 1%.
   Compare against the pre-1A baseline (p99 7 ms Market).
10. Rain and night: rain still draws; night scenes stay readable
    with shadows on (dim sun, ambient floor intact).

## 8. Open questions

- 2048 map behind `renderQuality`: decide from the 1A device gate,
  not now.
- Moving sun direction with time of day: Phase 3 consideration;
  needs frustum re-fit stability work.
- Shadow participation for legacy-path boxes (mode-1 `boxBatch`
  boxes through the flat legacy shader): they neither cast nor
  receive in 1A and render exactly as today. Unifying the legacy
  path with the shadow map is a follow-up if mode 1 needs it;
  mode 2 (production) is fully covered.
- Mid-frame drain limitation (3.3): depth-issue at drain time if
  the drain ever triggers in practice; check `stream_drains` in
  the device log during verification.
