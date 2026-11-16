# Operation Mathematical Advantage, Phase 6: Research Track

Status: RESEARCH ONLY. Nothing in this report is adopted. No hypothesis
below is marked adopted, no production code changed, no shader changed,
no fallback path changed, no pipeline wiring added. The probes are
isolated experiments in `gameplay/experiments/mathadv_phase6_probes.h`,
exercised only by `tests/mathadv_phase6_tests.cpp`. Delete the header
and the suite to remove the track entirely.

Base: main `54ecaeb49b3d3587ddcc3cdc6b4d00ce901a4254` (230 suites,
HOST_BENCH_CHECKSUM=2629, before this track's suite registration).
Probe environment: g++ 13.3.0, Linux 7.0.0 x86_64, `-O2`. Suite runtime
about 8 seconds on host. All numbers below are host numbers from the
probe suite unless labeled as Phase 0/1/sweep measurements. No GPU or
device cost is estimated anywhere in this report; every device cost is
device-owed.

Method: each hypothesis is tested against the CURRENT source and the
live builders (the same builders the renderer calls), not against
historical docs. Where a hypothesis makes a numeric claim, the suite
measures it over the real geometry: 78 NPC/pedestrian looks, 19 boss
models, the Market hall, 9 district scenes, and all vistas (110 models,
2,423 parts, 302,004 vertices). Where a hypothesis cannot be tested on
host, the report says what device experiment would settle it and what
it would need to show.

## Verdicts

| Hypothesis | Verdict | One line |
|---|---|---|
| A. Dual quaternions | Unpromising | Bit-equivalent to affine at 4.5x the multiplies; the blend use case does not exist here. |
| B. Vertex quantization | Promising, needs device evidence | 60 to 24 bytes at sub-0.012 px error, tag-exact; the payoff depends on device upload/fetch pressure, unmeasured. |
| C. Hierarchical visibility | Unpromising | Zero incremental rejection on gameplay frames; worst frame overall is 2 cached neighbor draws (11,088 verts). |
| D. Lighting bases | SH unpromising; probe/baked need device evidence | SH-9 cannot reproduce the 3-step band (max err 0.21) and cannot represent positional pools. Probe interpolation is the only candidate that preserves the look's structure. |
| E. Analytic representations | Unpromising | SDF ring costs 140 fragments per vertex saved; rain/grout/pools/rim/AO are already analytic. |
| F. Precomputation | Split (see section) | Static-depth caching needs device evidence; impostors, tabulation, and material LUTs are unpromising; baked lighting needs device evidence. |

## Shared census (all hypotheses use this inventory)

Measured by the probe suite over the 110 models above:

- Formats: `LitVertex` 15 floats = 60 bytes (asserted); `MeshVertex`
  9 floats = 36 bytes (asserted); `BoxInstance` 9 floats = 36 bytes.
- Mesh shade is EXACTLY 1.0 on all 302,004 vertices. The shade channel
  carries only the pose tag today; the material shade never varies.
- All normals are exactly unit length. UVs are in [0,1]. Texture tiles
  are in [-1,16]. Part colors are in [0,1]. Roughness is in [0.1,1].
  Metalness is in [0,0.9].
- Position extents: NPC looks fit in x [-0.27,0.30], y [0,1.89],
  z [-0.20,0.28]. Bosses fit in x [-1.69,1.69], y [0,3.90],
  z [-3.69,0.50]. The hall spans x [-11.15,11.15]. Global bounds are
  x [-11.15,11.15], y [-0.42,6.85], z [-6.90,7.60].
- 24 of the 60 LitVertex bytes (part color 12 + material 12) are
  per-part constants replicated on every vertex of the part. A
  part-index plus table design could remove them from the vertex
  stream, but that needs per-part draws or a table lookup in the
  shader; it is noted here as a consequence of the census, not
  recommended, and no probe tests it (it is a pipeline change, out
  of scope for this track).

## A. Affine vs dual-quaternion transforms

Question: is there any benefit to expressing the pose as a dual
quaternion instead of the current affine Y-rotation plus translation?

Math: the pose family is one rotation about Y plus translation (NPC
pose: Y rotation, translation, binary bob; boss translations; Phase 1
design and boss sweep). A dual quaternion (DQ) packs a rotation
quaternion q_r and a dual part q_d = 0.5 * t * q_r, where t is the
translation as a pure quaternion. For rotation about +Y by angle f
plus translation (tx, 0, tz):

- q_r = (cos(f/2), 0, sin(f/2), 0).
- q_d = 0.5 * (0, tx*cos(f/2) - tz*sin(f/2), 0, tx*sin(f/2) + tz*cos(f/2)).
- The translation is recovered as t = 2 * (q_d x conj(q_r)).
- A point transforms by rotating with q_r (cross-product form) and
  adding t. A normal rotates only.

Op counts per vertex (position + normal), counted from the probe
implementations in the experiment header:

- Affine (current shader): 8 mul + 6 add (bob: +1 add). Uniforms: 5
  floats (actor xyz + facing xy).
- Dual quaternion: 36 mul + 27 add (two 18-mul rotations + translation
  add). Uniforms: 8 floats.
- Dual-quaternion blend (normalized lerp of two DQs, then pose):
  60 mul + 50 add + 1 rsqrt. Uniforms: 16 floats.

What the code and measurements say: the probe suite proves DQ and
affine are the same transform for this pose family. Over all 244,062
vertices of the 78 looks plus the 19 boss models, at 8 facings, the
max position deviation is 9.5e-07 and the max normal deviation is
2.4e-07 (bound 1e-5, same as Phase 1). DQ construction is verified:
the extracted translation recovers (tx, 0, tz) within 1e-6 and the
real part is unit. So DQ buys zero accuracy and zero capability here
at 4.5x the multiplies and 8/5 the uniform floats. The DQ use case,
blending two rigid poses, does not exist in this game: Phase 1 proved
the weights are binary and each vertex has one transform (the
skeletal blend collapses bit-identically to the rigid result). DQ
blending would cost 60 mul + 50 add per vertex to blend poses that
never occur.

Settling experiment: none needed. The equivalence is proven on host
and the arithmetic gap is structural: a DQ rotation is a general 3D
rotation (18 mul), while this pose is a Y rotation (4 mul). No device
measurement can reverse a 4.5x ALU gap for identical output.

Verdict: UNPROMISING. Do not pursue. Re-open only if a future pose
family needs true two-pose blending, with the blend counts above as
the starting cost model. Confidence: high (proven equivalence +
counted arithmetic).

## B. Vertex quantization / compact attributes

Question: can the 60-byte LitVertex (and 36-byte MeshVertex) shrink
without visible error, and what does the decode cost?

Math: the proposed compact layout is 24 bytes:

| Field | Current | Compact | Decode |
|---|---|---|---|
| Position | 3x f32 (12 B) | 3x u16 over bounds (6 B) | scale + offset (uniforms) |
| Normal | 3x f32 (12 B) | octahedral 2x i16 (4 B) | oct decode + normalize (1 rsqrt) |
| Color | 3x f32 (12 B) | 3x u8 (3 B) | hardware normalized fetch (free) |
| Shade + tag | f32 (4 B) | u16 over [-16,1] (2 B) | scale + offset |
| UV | 2x f32 (8 B) | 2x half (4 B) | hardware half fetch (free) |
| Material | 3x f32 (12 B) | 4x u8 (4 B) | hardware normalized fetch (free) |
| Total | 60 B | 23 B, padded to 24 B | |

A byte-normal variant (3x i8, hardware decode, no octahedral ALU) is
22 bytes. Per-model position bounds cost 6 floats of per-draw
uniforms (min + scale); one global bound costs none.

What the code and measurements say (all measured over the 302,004
census vertices):

- Positions: max error 1.7e-04 world units with per-model bounds and
  1.7e-04 with one global bound: 0.012 px at the computed target
  (900 px over 12.8 world units). The max is hall-dominated either
  way; per-model bounds help the small models about 12x (NPC looks:
  1.4e-05 per-model vs 1.7e-04 global). Either bound choice is
  sub-hundredth-pixel.
- Normals: max angular error 0.87 deg (octahedral-8), 0.028 deg
  (octahedral-16), 0.37 deg (byte-3). Sun-band flips (the quantized
  normal landing in a different lighting band): 230/302,004 for
  oct-8 (0.076%), ZERO for oct-16, 217 for byte-3. Oct-16 is
  band-exact; the oct-8/byte flips are all near-boundary vertices
  (1,499 vertices sit within 0.01 of a band edge; see section D).
- UVs: half-float round-trip max error 2.1e-04. (The probe's first
  half converter had a mantissa-carry bug that rounded values just
  below 0.5 down to 0.25; the fixed converter carries into the
  exponent explicitly. The bug is recorded here because it is the
  kind of error a production converter must test for: values just
  below every power of two.)
- Colors/material: u8 round-trip max error 1/255 (0.0039) on colors,
  roughness, and metalness alike.
- Shade + tag: the tag-encoded shade survives uint16 quantization
  over [-16,1] exactly: 707 cases (7 tags x 101 shades including
  s=0), tag decodes exactly in every case through the Phase 1
  shader mirror, max material-shade error 1.3e-04. At s=0 the
  encoded shade sits exactly on a decode boundary and is bit-exact
  after quantization, because the width 17 divides 65535 exactly
  (3855 steps per unit). The quantizer MUST be uint16: values run
  to 61680, past int16 range (the probe's first version used int16
  and every case failed; fixed). A split representation (3 tag bits
  + shade uint16 over [0,1]) is also verified: 808 cases, max error
  8e-06, no boundary anywhere. The split is the more robust design;
  the combined uint16 is the smaller change.
- Host pack/decode cost (printed, never asserted; varies run to
  run): current pack about 4-5 ns/vertex, quantized pack about
  63 ns/vertex (12.7x), simulated shader decode about 13-14
  ns/vertex. The quantized-pack cost is CPU work at upload time.
  For RESIDENT models (Phase 1 slots, district cache) it is paid
  once per upload, not per frame. For the dynamic stream path it
  would be paid per frame, but that path is exactly what residency
  removes. The decode cost on the GPU is device-owed: hardware
  normalized-int and half decode are free in the vertex fetch; only
  the octahedral decode costs shader ALU (normalize: 3 mul, 2 add,
  1 rsqrt), and the byte-normal variant avoids even that.

What quantization does NOT fix: the 288-bytes-per-posed-vertex CPU
traffic Phase 0 measured is dominated by posing (rebuilding the
model per frame), not by the vertex size. Quantization shrinks the
UPLOAD (60 to 24 bytes per vertex: scenario E from 1,632,976 B to
about 653,000 B, scenario B from 1,193,040 B to about 477,000 B, at
the same vertex counts), but it does not remove the per-frame CPU
pose. Residency (Phase 1) removes the pose; quantization shrinks
what residency uploads. The two compose; neither substitutes for
the other.

Settling experiment: after device evidence lands (see the ranked
recommendation), quantize the RESIDENT slot uploads only (NPC slots
first: the largest upload), keeping the stream path untouched.
Measure on device: presented frame time, GpuClock/FrameStats, upload
bytes per frame, and a screenshot comparison against the unquantized
build at the same frames. The experiment passes if frame time does
not regress and the screenshots match within the measured error
bounds (sub-0.012 px positions, zero band flips for oct-16). If the
device evidence shows upload/vertex-fetch is not a bottleneck, do
not run this experiment: the 12.7x CPU pack cost would be pure loss.

Verdict: PROMISING, NEEDS DEVICE EVIDENCE. The error side is settled
on host; the payoff side is entirely device-owed. This is the first
real experiment after device evidence lands, conditional on that
evidence showing upload/vertex-fetch pressure. Confidence: high on
error bounds, no claim on payoff.

## C. Hierarchical visibility

Question: when is traversal worth it, given the fixed-oblique camera
and the Phase 0 finding that outdoor culling at zoom 1 never fires?

Math: a hierarchy (BVH, quadtree, or any tree over draw commands)
pays traversal + bounds tests at every node, every frame, and wins
only when whole subtrees reject. The current code is a flat loop
with a cheap test per dynamic figure (`npcVisible`) and per box
instance (`boxVisible`). A tree beats the flat loop only if the
rejected subtrees' saved work exceeds the traversal cost on the
frames where nothing rejects, which, at zoom 1, is every frame.

What the code and measurements say: the probe runs the REAL tests
over the REAL geometry on a grid (zoom 1/1.5/2 x panX -8/0/8 x panZ
-6/0/6, at both candidate aspects 2.2267 and 2.0769). Figures: the
38 walk-up spots plus the per-area pedestrian crowds at day 1 (70
figures). Scenes: all 10 area scenes merged with vistas, plus the
hall, tested at the real neighbor offsets via `areaNeighborOffset`.
The projection is affine (no perspective divide), so the probe's
corner-projection bounds test is exact, not approximate.

- Zoom 1, pan 0 (gameplay): ZERO figures culled, ZERO scenes
  rejected, at both aspects. This pins the Phase 0 finding for the
  figure set and the scene set alike.
- Zoom 1, any pan (including the extreme corners): ZERO neighbor
  scenes rejected at all 18 grid points. At most 1 figure culled at
  aspect 2.2267, 13 at aspect 2.0769, all by the EXISTING npcVisible
  test.
- Zoom 1.5: worst single frame rejects 1 neighbor draw (3,360 verts
  at aspect 2.2267, 10,104 at 2.0769), only with pan. Pan 0 rejects
  nothing.
- Zoom 2: worst single frame rejects 2 neighbor draws (11,088 verts
  combined), only with pan. Pan 0 rejects nothing.
- The existing per-box test, over a synthetic uniform grid of 609
  boxes spanning the arena (labeled synthetic: the district detail
  boxes are emitted in native.cpp and are not enumerable on host),
  already rejects 0/609 at zoom 1, 252/609 at zoom 1.5, 399/609 at
  zoom 2.

The hierarchy's INCREMENTAL win over the existing tests is therefore
the neighbor draws only: at most 2 cached draws per frame (0 upload
bytes; the saving is vertex transform in the depth + color passes),
only on zoomed AND panned frames (cinematics and close-ups, a
minority of frames), and zero on every gameplay frame. And no tree
is needed to capture even that: 4 flat bounds tests per frame (one
per neighbor) capture the entire win, with no traversal, no tree
maintenance, and no per-frame allocation. A tree over ~30 draw
commands cannot beat 4 flat tests; its traversal cost exceeds its
rejection value on every frame where nothing rejects, which is
every gameplay frame.

Settling experiment: none needed. The rejection table settles it: a
hierarchy cannot reject more than the flat bound, and the flat bound
is 2 cached draws on non-gameplay frames. A device experiment could
only confirm that the saved vertex transform is unmeasurable, which
is already implied by the counts (11,088 verts worst case, cached,
against Phase 0 totals of 46,626 to 196,272 depth verts per frame).

Verdict: UNPROMISING. Do not build a hierarchy. If device evidence
ever shows vertex transform pressure on zoomed frames, add the 4
flat neighbor bounds tests (a 20-line change, no tree). Revisit only
if the camera gains free pan/zoom beyond the current clamps
(zoom [0.5,2], panX +-8, panZ +-6) or scene counts grow 10x.
Confidence: high (exact bounds test, real geometry, full grid).

## D. Lighting basis alternatives

Question: for THIS game's materials and scenes, is low-order SH,
ambient probe interpolation, precomputed lightmaps, or compact
directional probes better than the current vertex lighting? SH is
not assumed optimal.

Math: the current model (gfx.h RESIDENT_ACTORS, color pass only; the
depth variant is position-only) computes per vertex:

- Direct: 3-step band of ndl (ndl > 0.62 -> 1.0, > 0.30 -> 0.68,
  else 0.42), times a fixed sun color.
- Ambient: indoor/outdoor mix + 3 positional lantern pools
  (quadratic falloff, radius sqrt(24)) + rim term.
- Plus Blinn-Phong specular (1 pow), fake contact AO, floor mask,
  and the shadow split into ambient/direct varyings.

Diffuse-part ALU per vertex, counted line by line from the shader
text (specular, AO, and floor mask are shared by every basis and
excluded from all counts):

- Current: 49 mul + 43 add + 1 rsqrt (as written; 6 mul + 2 add +
  1 rsqrt are uniform-invariant normalizes a compiler may hoist,
  leaving 43/41/0).
- SH-9 (RGB): 42 mul + 26 add (basis 15/2 + 3 channels x 9/8).
- Ambient probe trilinear (RGB): 21 mul + 42 add (7 lerps x 3
  channels), plus 8 probe fetches.
- Baked (per-vertex ambient in the stream): 0 ALU.

What the code and measurements say:

- Normal census: 3,358 distinct normals (1e-3 grid) over 302,004
  vertices; 46.8% axis-aligned. Band census under the sun direction:
  19.7% high band, 18.1% mid, 62.2% low. Only 0.5% of vertices sit
  within 0.01 of a band edge. The lighting is a deliberately
  quantized 3-level function of the normal, not a smooth one.
- SH-9 fit: a least-squares fit of 9 SH coefficients to the band
  function over a 4,000-sample Fibonacci sphere grid gives RMS error
  0.069, MAX error 0.208, and a fit range of [0.377, 1.139] against
  the band's [0.42, 1.0]: Gibbs overshoot of 0.043 below and 0.139
  above. SH-9 cannot reproduce the 3-step look. This is structural,
  not a fitting failure: the band has two discontinuities, and
  low-order SH rings at every discontinuity.
- The deeper structural fact: SH is a function of DIRECTION only.
  The lantern pools are a function of POSITION (quadratic falloff
  around 3 world points). No directional basis, at any order, can
  represent positional variation. SH would need the pools kept as a
  separate positional term, at which point it replaces only the
  band (3 mul + 2 add + 2 compares) with 42 mul + 26 add that
  cannot reproduce the band. SH is strictly worse on every axis:
  more ALU, wrong look, and it cannot express the pools.
- Probe interpolation CAN represent both: probes are positional
  (trilinear over a cell grid) and each probe stores directional
  ambient. But the pools have radius about 4.9 world units with
  quadratic falloff; cells would need to be 1-2 units to resolve
  them, which is many probes per area, plus a second set for the
  indoor mix (or the indoor flag stays a runtime mix, keeping ALU).
  The saving is 28 mul per vertex of diffuse ALU. Whether that
  matters depends entirely on whether vertex ALU costs frame time
  on the device, which is unmeasured.
- Baked lighting (ambient folded into the vertex stream at build
  time) saves all diffuse ALU but costs 12 bytes/vertex extra:
  3.09 MB over the cached verts + NPC slot budget, 6.18 MB doubled
  for indoor/outdoor variants (see section F). It also freezes the
  indoor mix: the current uniform mix becomes two baked variants or
  a runtime mix of two baked values (which returns ALU). And the
  LitVertex has one color triple; folding ambient into it breaks
  the ambient/direct shadow split unless a second triple is added
  (the 12 bytes above) or the shader changes.
- Compact directional probes (a small set of directional samples
  per cell) inherit the probe analysis: they add directional
  resolution the game does not need (the direct term is already a
  3-level function) at the same positional-cell cost.

Settling experiment: device evidence first. If GpuClock shows vertex
shading costs frame time on scenarios B/E, the first lighting
experiment is probe interpolation on ONE area (Market: the pools
are most visible there), with a screenshot comparison against the
current build and a cell-size sweep (4, 2, 1 units) to find where
the pools stop visibly changing. SH needs no experiment: the fit
error + the positional argument settle it. Baked lighting needs a
storage + variant design before any experiment.

Verdict: SH UNPROMISING (proven: fit error + positional
impossibility). Probe interpolation NEEDS DEVICE EVIDENCE (the only
candidate that preserves the look's structure). Baked lighting NEEDS
DEVICE EVIDENCE + a variant design. No lighting-basis work before
device evidence shows vertex ALU matters. This informs Phase 3; it
does not implement Phase 3. Confidence: high on SH, no claim on
probe/baked payoff.

## E. Analytic procedural representations

Question: are there bounded uses for SDFs or closed-form
representations, without unrestricted ray marching replacing
rasterization?

What the code already does: the game ALREADY uses analytic
procedural representations extensively, and the probe inventory
confirms it:

- Grout: closed-form `fract` pattern in the fragment shader.
- Lantern pools, rim, contact AO: closed-form in the vertex shader.
- Rain: analytic fixed pool (96 drops, closed-form positions, no
  spawn allocations, no RNG, no saved per-particle data), 192
  vertices / 3,072 bytes maximum, verified by the probe.
- Egg scatter: closed-form per-egg offsets.
- Box shading: fixed per-face shades, no textures.

Remaining geometric radial primitives, counted from the live
builders:

- Telegraph rings: 192 vertices per ring (32 segments x 6), at most
  2 rings per boss (executing draws the inner ring too). One boss
  fights at a time: at most 384 vertices per frame.
- Contact shadows: 60 vertices each (20-segment fan, gfx.h
  `shadow()`), alpha-blended, at most 12 + boss shadows per frame.
- Convergence disc: 792 vertices (264 tris, Phase 0), deliberately
  uncached, one per frame in its area.

The SDF-quad tradeoff for one telegraph ring (radius 1.5, band
half-width 0.075) at the computed target 2004x900: the quad covers
26,980 pixels to draw 3,844 band pixels (7.0x overdraw), or 140.5
fragment evaluations per vertex saved. On a tile-based GPU,
fragment ALU is the scarce resource and 192 vertices are nothing;
trading 192 vertex transforms for 26,980 fragment evaluations is
the wrong direction by two orders of magnitude. The same arithmetic
holds for the shadow fans (60 verts) and the disc (792 verts): the
vertex counts are too small for any fragment-side representation to
win, and the quad overdraw multiplies the fragment cost.

Bounded candidates named: NONE at current counts. The threshold for
revisiting is explicit: radial-primitive counts growing 10-100x
(dozens of simultaneous rings/fans, e.g. multi-ring telegraphs in a
future multi-boss fight). At that scale the vertex total would reach
10k+ and the SDF tradeoff would need re-measuring, but the overdraw
ratio (7x) would still need to be beaten by the fragment cost of
the SDF evaluation itself, which is device-owed.

Settling experiment: none needed at current counts. The arithmetic
settles it; a device experiment would only confirm fragment cost.
If ring/fan counts ever grow past the threshold, the experiment is
a side-by-side: SDF quad vs geometry ring on device, measuring
presented frame time and screenshot equality.

Verdict: UNPROMISING at current counts. The game already uses
analytic representations where they win (fragment-cheap closed
forms); the remaining radial geometry is too small to convert.
Confidence: high (measured counts + projection arithmetic).

## F. Precomputation vs runtime

Question: for each precomputation alternative, what are the memory,
storage, and runtime costs?

Measured by the probe suite (builders + shadowFit + storage
arithmetic). Costs are host-measured bytes/counts; runtime benefit
is device-owed in every row.

| Alternative | Memory / storage cost | Runtime cost / benefit | Verdict |
|---|---|---|---|
| Static-depth caching (reuse the static depth render while the shadow matrix is unchanged) | 1 extra depth texture (1024x1024, about 1-4 MB depending on format) + a copy/blit on key change | Skips 17.4% of scenario B depth verts, 43.0% of scenario F (20,070 static verts: hall + neighbor scenes + vistas). Matrix is bit-identical for identical inputs; changes past about 0.046 world units of pan (texel size 0.0455). Still-camera frames reuse; any pan invalidates. | Needs device evidence |
| Impostor rendering (offline renders of district scenes) | 47.2 MB for 10 static sets x 18 views (3x3 pan grid x 2 zooms, stated assumption) x 256x256 RGBA, vs 3.48 MB for the cached vertices they replace (13.6x). Plus fragment cost + parallax artifacts under pan/zoom. | Saves vertex transform on 57,942 cached verts. No vertex-count problem exists to solve. | Unpromising |
| Irradiance baking (see section D) | 3.09 MB (12 B/vertex), 6.18 MB doubled for indoor/outdoor | Saves all diffuse ALU (49 mul/vertex). Freezes the indoor mix. | Needs device evidence |
| Animation preprocessing / tabulation | Negligible (a few hundred floats for the periodic drivers) | Saves about 6 trig calls per frame. The sweep already settled this: uniforms carry the motion; tabulation saves nothing measurable. | Unpromising (decided) |
| Material lookup generation (LUT for the specular pow) | One small texture | Replaces 1 pow/vertex with a texture fetch per vertex. A fetch costs more than a pow on a vertex shader. | Unpromising |
| Offline simplification (LOD1/LOD2 meshes) | Offline build time + slot storage per LOD level | The runtime story is the residency/slot story (Phase 1) plus the LOD selection that already exists (thresholds, no builders). Precomputation framing does not change the missing piece: the LOD builders. | Deferred to Phase 2 |
| Already precomputed (no action) | Atlas at init; district cache (Finding 1); NPC CPU cache; boss residency design (sweep); neighbor slots | | Done / designed |

Static-depth detail: the probe sweeps shadowFit over the full pan
range in 0.05 steps: 321 panX steps give 320 distinct matrices, 241
panZ steps give 161. The frustum tracks the camera in whole-texel
steps (texel 0.0455 world units), so the matrix changes on nearly
every pan step during camera motion. This does NOT mean the shadows
shimmer: the world-to-texel mapping is stable by design (the
snapping exists for that). It means a static-depth cache keyed by
matrix bits hits on still-camera frames (the majority in gameplay:
pan 0, zoom 1, no shake) and misses during pans. The hit rate is
gameplay-dependent and unmeasured. The cache also needs a revision
key for scene changes (wetness changes the hall; the lake keys on
wet): stale shadows if the key is wrong. The design is sound; the
payoff is entirely device-owed (depth-pass cost unmeasured).

Settling experiment (static-depth only): after device evidence, IF
GpuClock shows the depth pass costs frame time, prototype the
matrix-keyed static-depth cache on the emulator path first (still
camera, Market area), measuring depth-pass vertex counts skipped
vs presented frame time. The other rows need no experiment: the
storage arithmetic (impostors), the trig count (tabulation), and
the fetch-vs-pow comparison (LUT) settle them on host.

Verdict: SPLIT. Static-depth caching and baked lighting need device
evidence. Impostors, tabulation, and material LUTs are unpromising.
LOD simplification is Phase 2's job, not this track's.

## Ranked recommendation: first real experiment after device evidence

The ranking is by measured results, not assumptions. Every entry
after #1 is conditional on the device evidence showing the
bottleneck it addresses. No experiment below is authorized by this
report; each needs its own directive.

1. DEVICE EVIDENCE (Boss's hand, already gated and owed). GpuClock /
   FrameStats + presented frame time + screenshot comparison for
   scenarios B and E. This single evidence set gates B, D-probe,
   D-baked, and F-static-depth. No host experiment substitutes.
2. HYPOTHESIS B, resident-slot quantization. Quantize the NPC slot
   uploads only (oct-16 normals, u16 positions with per-model
   bounds, half UVs, split shade/tag), keeping the stream path
   untouched. Condition: the device evidence shows upload or
   vertex-fetch pressure. Pass criteria: no frame-time regression,
   screenshots match within the measured bounds. The error side is
   already proven; this experiment measures only the payoff.
3. HYPOTHESIS F, static-depth caching. Prototype the matrix-keyed
   cache. Condition: the device evidence shows the depth pass costs
   frame time. Pass criteria: skipped depth verts translate to
   measured frame-time improvement on still-camera frames.
4. HYPOTHESIS D, probe interpolation on one area. Condition: the
   device evidence shows vertex ALU costs frame time. Cell-size
   sweep with screenshot comparison. SH is NOT on this list: it is
   settled unpromising and no experiment is recommended.
5. DO NOT PURSUE: A (settled), C (settled; the 4 flat neighbor
   tests are the only fallback, and only if vertex transform
   pressure appears on zoomed frames), E (settled), F-impostors,
   F-tabulation, F-material-LUT (settled).

## Device-owed (nothing here is estimated)

- Presented frame time, GpuClock/FrameStats, and upload bytes for
  scenarios B and E on the Pixel 10 Pro XL (gates B, D, F).
- GPU decode cost of octahedral normals vs hardware normalized-int
  decode (B).
- Whether vertex ALU, vertex fetch, fragment ALU, or upload
  bandwidth is the binding constraint on any scenario (gates all
  payoff claims).
- Screenshot comparison for any future quantization or lighting
  experiment (B, D).
- The surface-size discrepancy (observed 2243x1080 vs computed
  2004x900, Phase 0) remains owed; this track ran the visibility
  grid at both aspects and the verdicts do not depend on which is
  correct.

## Reproduction

Suite: `tests/mathadv_phase6_tests.cpp` (4,990 checks). Experiment
header: `gameplay/experiments/mathadv_phase6_probes.h`. Register
per the standing pattern (CMakeLists.txt, tools/verify-gameplay.ps1,
tests/run-mathadv-phase6.cmd, tools/build-and-test.sh count).
Run: `ctest -R mathadv_phase6` (CMake gate) or
`tests\run-mathadv-phase6.cmd` (MSVC, /W4 /WX). The suite prints
every number cited in this report with a `MATHADV P6` prefix.
