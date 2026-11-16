# Operation Mathematical Advantage, Phase 1: GPU-resident hierarchical animation

Design plus isolated experiment. Phase 1 is DESIGN and EXPERIMENT
ONLY, per the Phase 0 integration decision: integration into the
main render path REQUIRES physical device evidence and REQUIRES
additional architectural work, neither of which exists yet. This
phase changes no production code, no gameplay, no save format, no
JNI contract, no shader, and no fallback path. The experiment lives
in `gameplay/experiments/` plus one host suite; deleting that
directory and the suite removes it entirely.

Base revision: `c2d1b91e2e5f78ff333fb74751755469d293bfe7`
(Phase 0 baseline). Every number below is measured by the Phase 1
suite on that revision, or read from the source on that revision.
GPU execution time, thermal behavior, and presented frame time are
DEVICE ONLY: they appear here as PENDING, never as estimates from
CPU numbers. CPU submission time, GPU execution time, and presented
frame time are three different quantities and are never conflated
in this document.

Suite: `tests/mathadv_phase1_tests.cpp`, suite `mathadv_phase1`
(ctest), Windows runner `tests/run-mathadv-phase1.cmd`. 30,209
checks, all assertions on exact counts, exact equalities, or
measured-deviation bounds; timings printed and never asserted.

Environment (the numbers in section 5): Linux VM, x86_64, AMD EPYC
9D25, g++ 13.3.0, C++20, `-O2 -DNDEBUG`, standalone build
(`g++ -std=c++20 -O2 -DNDEBUG -I . -I tests/fake`) and the CMake
gate build. Host timings rank costs against each other on one
machine and say nothing about the Pixel's Tensor G5; absolute host
timings vary run to run on the shared VM (see the Phase 0
reconciliation note in section 5).

## 1. Mathematical formulation

### 1.1 The original computation

The current NPC path (Phase 0, section 5.1) poses every visible
figure on the CPU every frame. For a figure with V vertices, the
pose (`npcMeshPosePart`, `gameplay/npc_mesh_cache.h`) is, per
vertex:

    x' = x*cos(f) + z*sin(f) + tx
    y' = y + bobY * w
    z' = -x*sin(f) + z*cos(f) + tz
    n' = R_y(f) * n

where f is the facing angle, (tx, tz) the figure position, bobY the
idle/walk bob for this tick, and w in {0, 1} the per-vertex bob
weight derived from the builder (legs and feet stay planted, torso
and head ride the bob). The posed model is then packed to LitVertex
(60 bytes), memcpy'd into the 4 MiB stream staging array, and
uploaded with one `glBufferSubData` shared by the depth and color
passes. The path is O(V) in every stage with roughly five passes
over the data (Phase 0: ~288 CPU bytes of traffic per posed vertex
to deliver 60 bytes), and it runs for every visible NPC on every
frame whether the figure moved or not.

The pose family is exactly: one Y rotation, one translation, and
one scalar bob applied to a binary-weighted subset. There is no
per-part articulation, no multi-joint blend, and no per-vertex
variation beyond the binary weight. This is the fact the cheaper
representation exploits.

### 1.2 The cheaper representation

Upload each distinct look ONCE to a GPU slot, in local space
(origin, facing 0, bob 0), with the bob weight encoded per vertex
in the existing shader tag channel. Per frame, per figure, upload
only five floats: position (x, z), bob, and facing (sin f, cos f).
The vertex shader evaluates the pose:

    p_world = R_y(f) * p_local + t + (0, bobY * w, 0)

where w is recovered from the tag (section 1.3). The steady-state
per-frame cost per figure becomes O(1): one revision comparison,
one queued command, and the uniform upload. The player path
(`drawPlayer` + `GpuScene::cached`, ActorKey revision) already
implements exactly this discipline; Phase 1 extends the pattern to
NPCs, it does not invent it.

Rigid-part transforms first, as the directive requires: the whole
figure is one rigid part under one rotation plus a binary bob
mask. Skeletal skinning, p_animated = SUM w_j M_j p_bind, is
evaluated and REJECTED for this pose family in section 2.4: with
binary weights and one transform per vertex, the blend collapses
to the rigid transform at strictly higher arithmetic cost.

### 1.3 The tag scheme: tag 7 is the discovery

The existing shader (`gfx.h`, RESIDENT_ACTORS vertex body) decodes
a tag t >= 1 from shade = -(2t-1)-shade, then:

- rotates tags 1 and >= 3 about Y by the facing uniform,
- applies swing offsets ONLY to tags 3-6,
- adds the bob (actor.z) ONLY to tags 1/5/6,
- offsets ONLY tag 2 by facing,
- translates ALL tags by actor.xy.

Tag 7 therefore already means "rotate, translate, no bob, no
swing" with ZERO shader change: it rotates (7 >= 3), skips every
swing branch (not 3-6), skips the bob (not 1/5/6), and skips the
egg offset (not 2). The NPC mapping is:

- bob weight 1 -> tag 1 (rotate + translate + bob),
- bob weight 0 -> tag 7 (rotate + translate, no bob).

The naive mapping (weight 0 -> tag 0) is WRONG: tag 0 translates
only and never rotates, so a facing NPC's planted vertices would
not turn with the figure. The suite pins this failure (the tag-0
trap test) so no future reader "simplifies" tag 7 away.

Tag encoding capacity: tags 1-7 encode as shade -(2t-1)-s for
s in [0, 1]; the decode int(-shade-1)/2+1 recovers every tag
exactly, including at s = 1. The suite verifies the round-trip
for tags 1-7 across a shade sweep (max decode error 4.17e-07,
section 4) and verifies the precondition empirically: every
cached vertex in all 78 looks has shade exactly 1.0 today, and
every bob weight is exactly 0 or 1. The [0, 1] shade precondition
is already load-bearing for the player path (tags 1-6); the NPC
scheme adds no new precondition.

### 1.4 Assumptions and numerical limitations

1. The shader mirror in the experiment is a line-by-line
   transcription of the GLSL pose block, not the shader. The
   equivalence proof (section 4) proves mirror == CPU pose. That
   the GLSL on the device computes what the mirror computes is
   verified by reading, not by execution; GLSL execution on the
   Pixel is device-owed. Residual risk: a transcription error
   would pass the host suite and fail on glass. Mitigation: the
   transcribed block is 25 lines, cited by file and construct in
   the experiment header, and the QA Lab render probe (P5) plus
   a device screenshot comparison is the acceptance check before
   any integration.
2. Float arithmetic: the CPU pose and the shader both compute in
   32-bit float, but the shader normalizes the facing vector
   (divide by length) while the CPU pose uses sin/cos directly.
   Measured host deviation is EXACTLY ZERO across all 2,130
   test figures (the normalization is exact for these inputs),
   but the design bound is 1e-5, not 0: other facings, and
   mediump interpolation on device, may differ by ulps. A 1e-5
   vertex deviation is far below one screen pixel at every
   camera distance in this game and is not a visual regression.
3. The shade channel carries the tag, so per-vertex shade values
   outside [0, 1] would mis-decode. Verified in [0, 1] (exactly
   1.0) for the whole cast today. A future builder emitting
   shade outside [0, 1] on a tagged vertex would break the
   encoding; the suite's shade-range property test guards this.
4. Facing is a single Y rotation. Figures needing X/Z rotation
   (none exist among NPCs) cannot use this scheme unchanged.
5. The bob is a single scalar per figure per frame. Figures with
   two independent bob phases (none exist among NPCs) would need
   a second uniform or a split draw.

### 1.5 What is preserved

Appearance: byte-identical vertex output on host (section 4).
Behavioral timing: the bob is computed from the same tick by the
same functions (`npcIdleBob`, `pedestrianBob`); only the site of
application moves from CPU to shader, so idle/walk timing is
unchanged. Charging, dodging, breathing, and damage reactions are
player behaviors on the untouched player path; NPCs have no
charge/dodge/damage geometry. Health bars and status overlays:
NPCs carry none; the player bars stay tag 0 (readable, never
rotating) on the untouched player slots. Mesh identity is
separated from position, facing, animation, and health: the slot
holds the look, the uniforms hold the pose, exactly as the
player-slot pattern already does.

## 2. Complexity analysis

Algorithmic complexity is distinguished from hardware performance
throughout: Big-O describes scaling; milliseconds describe this
VM only; GPU time is unknown.

### 2.1 Current vs proposed, per figure per frame

| Stage | Current (CPU pose + upload) | Proposed (GPU-resident) |
|---|---|---|
| Pose | O(V): rotate + translate + bob per vertex | O(1): 5 uniform floats |
| Pack | O(V): MeshVertex -> LitVertex | 0 (packed once, on upload) |
| Stage memcpy | O(V): 60 bytes per vertex | 0 |
| Driver upload | O(V): 60 bytes per vertex | 0 on hit; O(V) once on miss |
| Vertex-shader transforms | O(V) x 2 passes | O(V) x 2 passes (unchanged) |
| Draw commands | 1 per model, chunk-split at 8,190 verts | 1 per figure |
| Per-frame allocation | 1 fresh Model per figure | 0 |

The vertex-shader cost does not change: the depth and color
passes transform the same vertices either way, plus a few ALU
ops for the tag decode and rotation that the CPU used to do.
Whether that ALU is free on the PowerVR is device-owed; the host
cannot answer it, and this report does not pretend otherwise.

Arithmetic per vertex, pose stage only: current CPU pose = 8 mul
+ 5 add (rotate position, rotate normal, translate, conditional
bob) plus the pack (a 60-byte struct copy) plus the staging
memcpy. Proposed shader pose = the same 8 mul + 5 add in the
vertex shader, executed twice (depth + color pass), plus tag
decode (1 compare, 1 int op, 1 subtract). The saving is not
arithmetic: it is the elimination of the pack, staging, upload,
and per-frame allocation, and the O(V)-to-O(1) CPU scaling.

### 2.2 Slot budget (the Phase 0 open question, settled)

Measured per-look vertex counts (all 78 looks, from the live
cache): min 396, max 3,876, total 199,704 vertices. Full-cast
GPU residency at 60 bytes per vertex = 11,982,240 bytes
(~11.4 MiB), NOT the ~18.5 MB worst case Phase 0 estimated from
the max look (78 x 3,960 x 60). Every look fits one 65,536-vertex
slot with 17x headroom.

The design recommendation is 32 NPC slots with FIFO eviction
mirroring the CPU cache discipline (same insert order gives the
same eviction; deterministic):

- The scenario-E working set is 25 distinct looks; 32 slots hold
  it with 7 spare and zero steady-state evictions (measured,
  section 5). The scenario-B working set is 9 looks.
- The per-frame working set is ~12 looks (npc_mesh_cache.h); 32
  slots hold two areas' working sets, like the 64-entry CPU
  cache holds 2-3 areas.
- Worst-case residency at 32 slots: 32 x 3,876 x 60 = 7,441,920
  bytes (~7.1 MiB). Measured residency after the 78-look
  presentation sequence at 32 slots: 2,773,440 bytes (the
  resident set is the 32 most recent looks, mostly pedestrians).
- Area transitions re-upload evicted looks only, exactly as the
  CPU cache re-builds evicted looks today. The 78-look cold
  sequence uploads 11,982,240 bytes once; the 64-slot table
  evicts 14 on that sequence, matching the CPU cache exactly
  (measured).
- FIFO is recommended over LRU: it matches the existing cache
  discipline, needs no per-access bookkeeping, and the working
  set fits, so eviction policy rarely matters. If device
  evidence ever shows thrash, LRU is a one-policy change in the
  prototype, not a redesign.
- Slot indices must extend the `kRenderCacheSlots` range
  (render_cache.h): 24 slots today (2 static + 12 actor + 10
  district). NPC slots need new kinds above `kKindEggs` (27)
  or a renumbering; the kind/issue dispatch in gfx.h must learn
  the new kinds. This is the slot-allocation change
  npc_mesh_cache.h already warns is required. It is integration
  work, gated on device evidence, not done here.

Memory comparison, honest: a GPU slot holds LitVertex (60 bytes)
where the CPU cache holds MeshVertex (36 bytes), so residency
costs 1.67x per vertex versus the CPU cache. The CPU cache
(5.4 MB when full at 64 entries) is NOT removed by this design:
it remains the source of the local models uploaded to slots.
Total NPC geometry memory becomes CPU cache + resident slots.
The trade is memory for per-frame upload elimination; the
numbers above bound it.

### 2.3 Bob equivalence (the Phase 0 open question, settled)

The CPU pose applies per-vertex bob weights from a double-build
diff. The shader equivalent is the tag scheme of section 1.3:
weight 1 -> tag 1 (bob uniform), weight 0 -> tag 7 (no bob).
Equivalence is PROVEN on host, not argued: 2,130 figures across
all 78 looks, 7 facings, and 5 ticks reproduce the CPU pose with
max deviation EXACTLY 0.0 in position and normal, and 0.0 in
decoded shade (section 4). Planted vertices are bit-identical
across a bob sweep; bobbing vertices track the bob uniform to
1e-6. No shader change is needed: the existing tag block already
implements both behaviors.

One subtlety, verified: the NPC bob is height-scaled
(`npcIdleBob(ticks) * look.height`) while the pedestrian bob is
raw (`pedestrianBob`). Both fold into the single bob uniform per
figure; the height scale is computed on the CPU when forming the
uniform, exactly as `actorBob` is computed for players today.

### 2.4 Skeletal skinning: evaluated, rejected

The directive requires skeletal skinning only where it produces
measurable value. For this pose family it produces none. The
general two-joint blend p = w*T_bob(p) + (1-w)*T_planted(p)
collapses to one rigid transform when w is 0 or 1, which section
4 proves for every vertex in the cast. The experiment implements
the blend as a mirror and proves bit-identical equality with the
rigid mirror at w = 0 and w = 1 across 3,804 vertices. Arithmetic:
rigid = 8 mul + 5 add per vertex; general blend = 16 mul + 11
add (two rigid transforms + a 3-component lerp), plus a second
matrix palette upload. Skeletal skinning would cost strictly
more ALU and more uniform traffic for identical output. It is
NOT recommended for NPCs. It may be revisited for bosses with
genuine multi-joint motion (none is currently modeled that way;
see section 2.5).

### 2.5 Boss caching: the second investigation

Phase 0 reported bosses as "static per state except facing and
position." The tick-dependence probe (section 4) refines that:
in the default fight state, 12 of 19 boss models are tick-free
and 7 move 1-8 parts per tick. Classification (default state,
ticks 600 vs 601):

| Class | Bosses | Tick-driven parts |
|---|---|---|
| Tick-free | Golden phase 3, Census, Rail, Brine, Chalk, Lattice, Orchard, Bellringer, Archivist, Lantern, Chashu, Susano stages 1-5 | 0 |
| 1-3 parts move | Kettle (1, steam wisp), Glassbeak (3), Blizzard (3), Chimney (2), Broker (2), Tonkotsu (3), Truffle (2) | Y-translations / small motions |
| Multi-part motion | Golden phase 1 (2 wing parts, flap), Golden phase 2 (8 flame/ember parts, orbit) | flap = Y translation; embers = X/Z orbit |

Findings for the boss design (not implemented here):

1. Tick-free bosses are direct slot candidates with a state key:
   (boss id, stage/phase, telegraph/windup state, enraged,
   height class, hit-flash class). Position and facing ride the
   uniforms, as for players. Hit flash recolors EVERY part
   (measured: 24/24 Kettle parts), and no color uniform exists
   in the actor path, so the key must carry quantized hit flash
   (flash forces a re-upload on step change, during flash only).
2. The Golden flap is a pure Y translation of the wing parts
   (wingY + h + flap + windup), NOT a hinge rotation. It is
   representable: wing parts tagged 1 with actor.z = flap, the
   rest tagged 7, windup/headDip baked via the state key
   (telegraph or not). No palette needed for the flap.
3. Golden phase-2 flames orbit in X/Z per part. One (x, z, bob)
   uniform set cannot drive 8 independently orbiting parts.
   Options: split the moving parts into separate small draws
   with per-draw uniforms, or a quantized-phase key (60-phase
   churn: rejected, it re-uploads every tick). Split draws are
   the recommended approach if phase 2 is ever cached.
4. Boss HEIGHT is the open architectural question. Golden height
   animates continuously during flight and offsets every part;
   the actor uniform has no whole-figure Y translation (actor.z
   is the bob). Options: bake height into the key (churn during
   flight), quantize height (visible stepping), or add a Y-offset
   uniform (a shader change). Undecided; needs a design pass of
   its own before any boss integration.
5. The probe is STATE-SCOPED: default fight state only. Other
   states (attacks, transitions, defeat) may add tick-driven
   motion. A full state sweep is owed before boss integration.
   Boss caching is therefore a follow-on experiment, not part
   of this phase's recommendation.

### 2.6 Device limits and storage strategy

No uniform-buffer, texture-buffer, or matrix-palette storage is
proposed: the design uses the existing per-draw uniforms (actor
vec3 + facing vec2), which the player path already uses on every
frame. No new device limit applies. The codebase queries no
GL_MAX_* limits today (verified by grep: only VIEWPORT,
FRAMEBUFFER_BINDING, NUM_EXTENSIONS, and GPU_DISJOINT are
queried); none need querying for this design. If a palette
approach is ever proposed (it is not, see section 2.4), querying
GL_MAX_VERTEX_UNIFORM_VECTORS on the device is a precondition,
not an assumption.

### 2.7 The command-count trade (honest cost)

Residency removes the crowd merge: each pedestrian needs its own
draw (its own position/bob uniforms). Scenario E goes from 7
NPC commands (5 roster + 2 crowd chunks) to 25 (one per figure);
scenario B from 6 to 9. The depth pass doubles the command
increase. Whether +18 commands per frame costs anything on the
PowerVR is device-owed; the host counts commands, it does not
time the driver. Mitigation, if device evidence shows the
command count matters: instanced pedestrian draws (one draw,
per-instance attributes), which needs a shader variant and is
listed as a next-experiment candidate, not done here. The
uniform/attrib churn per cached draw (15 color / 5 depth
uniforms, 0 attrib pointers, Phase 0 M2) is unchanged in kind;
it scales with the command count.

## 3. Implementation (experiment only)

Files added by this phase:

- `gameplay/experiments/gpu_resident_npc.h`: the prototype. Tag
  scheme constants and encoding (`residentTagForWeight`,
  `residentShade`), the shader mirror (`residentShaderPose`),
  the skeletal mirror (`residentSkeletalPose`), and the
  slot-table prototype (`ResidentSlotTable`, FIFO, accounting
  only, no GL calls). No production file includes it.
- `tests/mathadv_phase1_tests.cpp`: the suite (section 4).
- `tests/run-mathadv-phase1.cmd`: the Windows runner.
- This document, plus the DECISIONS.md entry and suite
  registration (CMakeLists.txt, verify-gameplay.ps1,
  build-and-test.sh gate count 228 -> 229).

Deliberately NOT built: any change to native.cpp, gfx.h, the
shader, render_cache.h slot numbering, the NPC draw sites, or
the crowd merge; any boss caching; any instancing; any device
code; any export or telemetry. The experiment is removable by
deleting its directory and suite.

## 4. Verification

Suite results (host, base revision c2d1b91e):

| Section | What | Result |
|---|---|---|
| 1. Tag scheme | Encode/decode round-trip, tags 1-7 x 6 shades | Max decode error 4.17e-07 (bound 1e-5) |
| 1. Tag 7 semantics | Rotate + translate, no bob, no swing | Exact on the probe vertex |
| 1. Tag-0 trap | Naive 0/1 mapping disagrees at facing 90deg | Pinned (deviation > 0.5) |
| 2. Look properties | Shade range + weights, all 78 looks, 199,704 verts | Shade exactly 1.0; weights 0/1 only |
| 3. NPC equivalence | 54 looks x 7 facings x 5 ticks = 1,890 figures | Max pos/shade deviation 0.0 (bound 1e-5) |
| 3. Pedestrian equivalence | 24 looks x 2 pause states x 5 ticks = 240 figures | Max pos/shade deviation 0.0 (bound 1e-5) |
| 4. Bob behavior | Planted bit-invariance, bob tracking | Bit-identical; tracks to 1e-6 |
| 5. Skeletal collapse | Blend == rigid at w = 0/1, 3,804 verts | Bit-identical |
| 6. Crowd equivalence | 20 per-figure draws vs merged crowd, 9,360 verts | Max deviation 0.0 (bound 1e-5) |
| 7. Slot budget | 78-look table + capacity sweep 12-78 | Full cast 11,982,240 B; 64 slots evict 14 (matches CPU cache) |
| 8. Frame simulation | B + E, 60 frames, current vs resident | Section 5 |
| 9. Boss probe | Tick-dependence, all 19 bosses + Susano x5 | Section 2.5; Susano 0 moved in all stages |

30,209 checks pass on g++ and MSVC (full gate, section 5). No
shader validation was run: no shader changed. No visual
regression test ran on device: no device code changed. The
visual-equivalence claim is vertex-exactness on host, which is
the strongest claim available without a device, and it is
labeled as such.

## 5. Performance report

Before (current path) and after (resident design, simulated),
scenarios B and E, 60 steady frames, NPC costs only (hall,
players, boxes, eggs, and rain excluded; they are identical on
both paths). Upload bytes are GPU upload bytes as the accounting
sees them (posed verts x 60, slot uploads x 60).

| Scenario | Current steady upload/frame | Resident steady upload/frame | Current 60-frame upload | Resident 60-frame upload | Current NPC commands | Resident NPC commands |
|---|---|---|---|---|---|---|
| B (9 figures) | 1,177,200 B | 0 B | 70,632,000 B | 1,177,200 B | 6 | 9 |
| E (25 figures) | 1,632,960 B | 0 B | 97,977,600 B | 1,632,960 B | 7 | 25 |

The current steady numbers reconcile exactly with Phase 0
(B: 19,620 posed verts; E: 27,216 posed verts; the 16-byte
stream-alignment padding in Phase 0's E total is stream
overhead, not NPC bytes, and is excluded here). The resident
first frame uploads each distinct look once (B: 9 looks,
E: 25 looks, all distinct); every following frame uploads zero
NPC bytes, with zero evictions at 32 slots.

Host CPU time, scenario E, per frame (best of 5, 50 reps,
same binary, same run): pose-only 0.22 ms, pose + crowd merge
(the exact Phase 0 expression) 0.23 ms, resident draw loop
(slot lookup + uniform record) 0.0006 ms. Phase 0 reported
0.71 ms for the merged expression (median of 5); the gap is
shared-VM run-to-run variance plus best-vs-median methodology,
and both numbers are host-only. The within-run comparison is
the meaningful one: the resident draw loop costs ~1/380th of
the merged pose path on this host. NO performance multiplier
is claimed from these numbers or from the upload-byte
reduction: frame time on the Pixel is device-owed, and the
directive forbids deriving a multiplier from upload bytes
alone.

What the host benchmark CANNOT show (device-owed): GPU
execution time per pass, presented frame time, whether the
upload volume costs frame time on the Pixel at all, whether
+18 commands per frame costs anything, vertex-shader ALU cost
of the tag block on the PowerVR, thermal behavior, and
fence-wait/orphan behavior under the new upload pattern. If
the upload volume does not cost frame time on the device, the
Phase 1 hypothesis fails on its cost premise and integration
must be re-scoped; the host numbers alone never justify the
change. That is the Phase 0 decision, and it stands.

Gate evidence: full MSVC gate on PS5Killer, 229/229 suites,
HOST_BENCH_CHECKSUM=2629, gate-report verdict PASS (log
references in the DECISIONS.md entry). The `run-mathadv-phase1.cmd`
runner is green under /W4 /WX with /wd4127 /wd4456 suppressions
for pre-existing warnings in untouched gameplay headers (same
sites as the Phase 0 runner). No NDK check (no TU-chain file
changed), no Java/Gradle check (no Java/build/native/asset
file changed).

## 6. Integration decision

REQUIRES PHYSICAL DEVICE EVIDENCE and REQUIRES ADDITIONAL
ARCHITECTURAL WORK. The experiment itself is ACCEPTED: the math
is proven, the tag scheme needs no shader change, the slot
budget is bounded, and the host simulation shows the intended
effect. Integration into the main pipeline is NOT accepted
until all of the following are satisfied:

Device evidence required (Boss's hand, via the QA Lab probe and
the P4 telemetry store; no new collection code needed):
1. GpuClock GPU time and FrameStats on the Pixel for scenarios
   B and E, showing whether the 1.2-1.6 MB per-frame upload
   volume actually costs frame time. If it does not, re-scope.
2. Presented frame time and percentiles in B and E, before and
   after, on an integration build (after the architectural work
   lands behind a flag or in a branch; no Pixel install without
   authorization).
3. A device screenshot comparison (resident vs current) on the
   same scene, confirming the shader computes what the mirror
   computes. The host proof does not substitute for this.
4. Sustained thermal behavior under an E-like load, and real
   fence-wait/orphan behavior under the new upload pattern.

Architectural work required (before or with integration):
1. Slot allocation: extend `kRenderCacheSlots` with NPC slots
   (recommended: 32), new stream kinds, and gfx.h dispatch for
   them. The district/actor kind numbering must not collide.
2. Draw-site migration: roster/walk-up/pedestrian draw sites
   move from `drawModel(cachedNpcModel(...))` to per-figure
   slot draws; the crowd merge is removed from the resident
   path (kept for the mode < 2 fallback). The fallback path
   (graphicsMode < 2, current CPU pose + upload) must be
   preserved until the resident path is validated on device.
3. Context-loss handling: slot contents are GL-owned; the
   invalidate path (`npcMeshCacheInvalidate` + GpuScene
   re-initialize) must reset slot revisions so a fresh context
   re-uploads. The CPU cache already invalidates on context
   creation; the slot table must join that discipline.
4. Revision/key discipline: the slot key is the exact NPC mesh
   key; any look change is a different key and re-uploads.
   Shared looks across figures share one slot (verified: the
   E crowd's 25 figures use 25 distinct looks, but B-style
   crowds may share; the table handles sharing by key).
5. Boss height question (section 2.5.4) settled before ANY boss
   caching is attempted. Boss caching is a separate experiment.

## 7. Next experiment

The highest-value next investigation from the measured results
is the DEVICE EVIDENCE GATHERING for scenarios B and E
(GpuClock + FrameStats + presented frame time), because it is
the gate for every renderer change in this operation: without
it, no Phase 1-5 integration can be justified, and with it, the
largest measured cost (NPC upload) is either confirmed as the
target or eliminated as a premise. It needs no new code (QA Lab
probe + telemetry store exist) and no new authorization beyond
Boss's device runs.

The highest-value HOST experiment after that is the boss
state-sweep probe: extend the section 9 tick-dependence probe
across fight states (telegraph, attack, flight, defeat) to
complete the boss classification, plus a height-uniform design
sketch resolving section 2.5.4. If the sweep confirms the
default-state classification, boss caching becomes a second
slot-table experiment on the same pattern.

Phase 2 (screen-space LOD) is NOT recommended next: no device
evidence exists that vertex counts cost frame time yet, and the
Phase 0 report already gates it on such evidence. The command-
count cost of residency (+18 in E) is the one new device
question this phase raises; the instanced-pedestrian design is
the mitigation to investigate only if device evidence shows the
command count matters.
