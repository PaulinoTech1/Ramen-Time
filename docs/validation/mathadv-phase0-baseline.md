# Operation Mathematical Advantage, Phase 0: baseline

The first mathematical optimization report. Phase 0 is audit plus
measurement plus reproducible fixtures. It changes no production
code, no gameplay, no save format, no JNI contract, and no fallback
path. Everything in this report is either read from the source on
main at the base revision below, or measured by the harness that
ships with this report. GPU execution time, thermal behavior, and
presented frame time are DEVICE ONLY: they appear here as PENDING,
never as estimates from CPU numbers. CPU submission time, GPU
execution time, and presented frame time are three different
quantities and are never conflated in this document.

Base revision: `c77297bc3f0782bc1e8a4a965714cff384f447b4`
(Validation P5, QA Lab). The harness files listed in section 1 were
added on top of that revision without touching any production path,
so every number below describes the base revision exactly.

Harness: `tests/mathadv_baseline_tests.cpp`, suite
`mathadv_baseline` (ctest), runner `tools/mathadv-baseline.sh`,
Windows runner `tests/run-mathadv-baseline.cmd`. The suite runs
every scenario twice in one binary and requires byte-exact agreement
of counts, per-pass counters, cache statistics, and upload hashes
across the two runs; 173 checks, all assertions on counts and
invariants, timings printed and never asserted.

## 1. Environment and reproduction

Measurement environment (the numbers in section 4):

- Host: Linux VM, x86_64, AMD EPYC 9D25 126-Core Processor, 4 vCPUs
  visible, 8 GB RAM.
- Compiler: g++ 13.3.0 (Ubuntu 13.3.0-6ubuntu2~24.04.1), C++20,
  Release (`-O2 -DNDEBUG`), CMake 3.28.3.
- Command: `./tools/mathadv-baseline.sh` from the repo root, which
  configures Release, builds only `mathadv_baseline_tests`, and runs
  it. A standalone `g++ -std=c++20 -O2 -DNDEBUG -I . -I tests/fake`
  build of the same file produces identical counts and the identical
  sink value; timings agree within 2 percent across the two builds.
- Timing method: warmup pass, then 5 repetitions, median
  milliseconds per iteration. Every timed body folds a digest into a
  volatile sink so the work cannot be eliminated. Timings are host
  timings on this VM only; they rank costs against each other on one
  machine and say nothing about the Pixel's Tensor G5.

Fixture parameters (identical for every scenario; deterministic):

| Parameter | Value | Source |
|---|---|---|
| Simulation tick | 600 | Fixed fixture tick |
| Aspect ratio | 2.226 | Pixel landscape (2992x1344) |
| Render quality | 1 (Balanced) | GameActivity default |
| Height cap | 900 | Native default, RenderBudget Balanced |
| Graphics mode | 2 | Default Pixel path (see section 2) |
| Window | 2992x1344 | Pixel 10 Pro XL logical surface |
| Render target | 2004x900 | renderTargetSize(2992, 1344, 1, 900) |
| Shadow map | 1024, 4-tap PCF | kShadowMapSize, kShadowPcfTaps |
| LitVertex | 60 bytes (15 floats) | gfx.h |
| Market projection | false in exploration, true in fights | native.cpp frame function |
| Fight half-height | 5.6 | marketViewHalfHeight(2.226) |
| Exploration half-height | 6.4 | max(6.4, 9 / 2.226) |

The observed device surface 2243x1080 (from the TPU Milestone 1
device check) does NOT match the computed 2004x900 render target.
The harness uses the computed value from the shipped
`renderTargetSize` and documents the discrepancy as device-owed
(section 7); it does not silently adopt the observed surface.

Labelled synthetic parameters (chosen by the harness, not read from
gameplay state): 40 dressing boxes in B and F; 64 boxes (two 32-box
state rings) in D; 250 boxes in G (the Phoenix-phase spike cited in
box_batch.h); the egg-scatter progress constant; scenario G itself,
which is a union that no reachable frame contains (12 players plus
Susano stage 5 plus 25 NPCs plus a district plus full rain plus 250
boxes). G bounds the stream and the draw list; it is not a gameplay
frame and its numbers must never be quoted as one.

## 2. The actual Pixel code path

Default Pixel graphics configuration, verified from current source
(GameActivity.java, native.cpp, RenderBudget.java):

- `graphicsMode = 2` on the normal path. `onSurfaceCreated` calls
  `setGraphicsMode(renderFallback ? 0 : graphicsProbe ? intent gfxMode : 2)`.
  The native default `graphicsMode = 0` is overridden on every
  surface creation. Mode 0 is reached only after a renderer init
  failure (`rendererFailed()`), which falls back with a toast.
- Mode 2 enables: the VertexStream (mode > 0), GPU-resident actors
  (`residentActors`, mode >= 2), GpuBoxes instancing (mode >= 2),
  the shadow map (mode > 0), and glState bind dedup (mode >= 2).
- `renderQuality = 1` (Balanced), persisted in display prefs.
- `graphicsHeightCap = 900` native default, driven by RenderBudget
  (900/720/540 by thermal level).
- `upscaleMode = 0` (Off) by default, never saved, reset on session
  restore. The upscaler is bypassed when Off.
- `graphicsProbeScene = 0` by default; probe scenes only via gfxProbe
  intent extras.

Frame order on the Pixel (GameActivity_frame, native.cpp): mutex,
probe overrides, profiler scenario, up to 6 session ticks, voice,
then render: reset glStats, begin NPC mesh-cache frame, begin
GpuClock if profiling/telemetry, begin VertexStream, camera and
projection, render-target sizing, upscaler beginScene, FBO or
direct target, clear, filler boxes, scene dispatch, probe fixture,
rain, flush boxes, shadow-map replay, stream draw, upscaler present
or D10 blit, QA probe capture, profiler log every 120 frames,
GpuClock end, stream end, 139-float snapshot write.

What the scene dispatch draws, by caching behavior:

- Cached on GPU, re-uploaded only on change: the 12 player slots
  (ActorKey revision), the area scene (slot 0), the wet hall
  (slot 1), the counter (slot 0), one district slot per AreaId
  (Finding 1), the dry Market hall (one-time upload, own VAO).
- Rebuilt and re-uploaded EVERY frame: all 19 boss models (Golden
  Chicken 3 phases, 14 seals, 3 pigs, Susano 5 stages), the farewell
  model, the Convergence disc (deliberately uncached, 264 tris).
- Posed from a CPU cache and re-uploaded EVERY frame: all NPC
  figures (roster, walk-up, pedestrians). The NPC mesh cache removes
  the build cost; the upload bytes are unchanged by design (see
  section 3).
- Instanced: dressing boxes (GpuBoxes, one instanced draw per flush),
  decorative eggs (240 instances, positions re-uploaded only when
  progress changes).
- Per-frame dynamic draws: contact shadows (20-segment fan, 60
  vertices each), rain (96 lines max, one legacy upload/draw).

## 3. What exists, what works, what is dead or ineffective

Verified against current source on main, not historical design docs.

### Working and effective (measured in section 4)

- Player GPU cache (ActorKey, 12 floats). Steady 12-player frame
  uploads 43,200 bytes, exactly the 12 contact shadows; zero player
  re-uploads. The mode < 2 counterfactual (rebuild all 12 every
  frame) costs 3.42 ms on host. Breathing quantizes to 15-tick steps:
  4 distinct breath steps in 60 ticks, so an idle actor rebuilds at
  most 4 times per second.
- Finding 1, per-district GPU buffers. Scenario F steady frame
  uploads 18,912 bytes total (rain plus blobs plus boxes); the
  district, neighbours, hall, and counter all draw from slots.
- Finding 2, upload watermark. Every scenario shows exactly ONE
  stream upload shared by the depth and color passes
  (streamSubDataCalls 1 in depth, 0 in color). The shadow frame no
  longer uploads twice.
- NPC mesh cache, build cost only. Steady frames build zero meshes
  (25-NPC cold frame: 25 misses; steady frame: 0 builds, 27,216
  posed vertices). The cached pose pass costs 0.71 ms in scenario E
  against 1.39 ms for naive rebuild, a 0.68 ms saving on host.
- glState bind dedup. The steady hall frame's depth pass records 0
  VAO binds: the hall VAO bound in the previous frame's color pass
  is still bound, and the dedup suppresses the rebind. Deduped calls
  are not counted by glStats, so per-pass bind counts are
  state-dependent; the harness reports the steady-state sequence
  faithfully.
- Shadow map. 1024 16-bit depth texture plus FBO, created lazily,
  failure latches and the game renders as before. 4-tap PCF with
  slope-scaled bias and a 0.2 floor. Contact blobs and eggs do not
  cast. The depth pass is real work: scenario G re-transforms
  113,598 vertices in depth against 114,570 in color.
- Stream capacity. The synthetic worst case peaks at 1,929,456
  bytes, 46 percent of the 4 MiB staging store; no wrap, no orphan.
  A synthetic overflow wraps exactly once and orphans zero buffers
  under the stubbed ALREADY_SIGNALED fences (see fidelity notes).

### Exists but ineffective or incomplete under normal gameplay

- NPC mesh cache, upload cost: INEFFECTIVE by design. The header
  states it plainly: "the GPU still re-uploads the posed vertices
  every frame (upload bytes per frame are unchanged by this
  stream)". Measured: scenario B uploads 1,193,040 bytes per steady
  frame, of which 1,177,200 (98.7 percent) are posed NPC vertices.
  Scenario E uploads 1,632,976 bytes, all of it posed NPC vertices
  plus 16 bytes of stream alignment padding. This is the largest
  measured per-frame cost in the baseline and the Phase 1 target.
- NPC LOD: selection exists, representations do not. Thresholds on
  projected NDC height (Near >= 0.18, Medium >= 0.09, Far below,
  hysteresis 0.01) and interaction targets pinned Near, but no LOD
  1/2 builders exist and no draw path consumes Medium/Far. Every
  drawn figure is LOD 0. Phase 2 material, gated on device evidence
  that vertex counts cost anything.
- Frustum culling outdoors at zoom 1: never fires, by design. At
  Pixel landscape aspect the whole 16x12 arena is visible, so
  `npcVisible` passes everything outdoors. It fires indoors and
  under zoom. The pedestrian crowd is drawn as ONE merged model with
  no per-pedestrian culling.
- NPC mesh cache capacity: 64 entries against 78 distinct looks
  (54 NPC/walk-up plus 24 pedestrian). Presenting all 78 looks
  misses 78 times and evicts 14; re-presenting the first 10 looks
  misses 10 of 10 (FIFO eviction already dropped them). The cache
  holds 2 to 3 areas' working sets, not the whole cast; area
  transitions re-pay build cost for evicted looks. The 64-entry
  cache holds 5,403,888 vertex bytes when full.
- Boss models: NO caching of any kind. Every boss rebuilds from
  primitives and re-uploads every frame: 0.07 to 0.21 ms build time
  each on host, plus a full upload (Susano stage 5: 3,960 vertices,
  237,600 bytes, inside a 257,904-byte steady frame in scenario D).
  Bosses are static per state except facing and position, so the
  player-slot pattern applies directly; the win is smaller than the
  NPC win and is the second Phase 1 investigation.
- Per-draw uniform and attrib churn: real but small. A dynamic color
  draw uploads 13 uniforms and re-specifies all 6 attrib pointers; a
  cached color draw uploads 15 uniforms (the actor/facing override)
  and 0 attrib pointers; depth draws upload 3 (dynamic) or 5
  (cached) uniforms. Scenario G totals 592 uniform calls per frame.
  No evidence this costs anything on device; do not optimize it
  without device evidence.
- meshBuildCounters undercount reused meshes. Susano stage 5 packs
  3,960 vertices but the counters see 3,528 (10.9 percent gap): the
  crest plume is built once and placed 3 times, each leg mesh is
  built once and placed twice, and transforms/merges are not counted
  by design. The counters are a lower bound on packed vertices, not
  an exact measure. The harness reports packed vertices from the
  upload path, not from the counters, wherever the two differ.

### Dead code (verified unreferenced)

- Vulkan (`app/src/main/cpp/vk_game.cpp`, 253 lines, including real
  timestamp-query GPU timing and present timing) is referenced only
  by itself. CMakeLists.txt builds only `native.cpp` plus
  `upscale/gl_upscaler.cpp`. No reference exists in Gradle config,
  native.cpp, or Java. Its GPU numbers never execute. Any claim
  about Vulkan timing in this codebase is a claim about dead code.
- `ProfileMetric::GpuRendering` is never sampled by design
  (`profileAvailable` excludes GpuRendering, Thermal, and Tpu).
  The profiler's 7 scenarios (courtyard, counter, rain,
  four_player, golden_chicken_four, streaming, opening) measure CPU
  submission only.
- Presented-frame timing is ABSENT. No FrameMetrics or present-time
  capture exists anywhere. FrameStats CPU percentiles and the
  FrameTiming callback percentiles are the honest substitutes; they
  are not presented frame time and must never be labelled as such.
- TPU upscaling (GPU+ML mode) never executes: the upscaler ships
  the NullBackend only. GPU mode exists and runs when selected;
  ML mode selects the same null path. The UPSCALE default is Off.

### Device-only instrumentation (exists, host cannot exercise)

- GpuClock: optional nonblocking GL_EXT_disjoint_timer_query, 8
  query slots, samples every 4th frame. The harness cannot drive
  it; its numbers come only from the Pixel.
- FrameStats: 120-sample windows, JSON line per window to logcat
  plus a raw RamenTimes line, P4 telemetry sink hook. CPU-side only.
- Telemetry (P4): 64-record ring, opt-in disabled by default, no
  export path. QA Lab (P5): render probe scene 1 only on tap.

## 4. Baseline numbers

All counts are exact (deterministic, two-run verified). All timings
are host medians from the environment in section 1. Upload bytes are
GPU upload bytes as seen by the recording GL stubs: stream
`glBufferSubData` bytes plus static `glBufferData` bytes per frame.

### 4.1 Steady-frame summary

| Scenario | Depth draws | Color draws | Commands | Upload B/frame | Draw verts (depth/color) | Uniforms (depth/color) |
|---|---|---|---|---|---|---|
| A hall only, 0 players | 1 | 1 | 1 | 0 | 17,652 / 17,652 | 3 / 13 |
| B Market, 4 players, 9 NPCs | 12 | 17 | 17 | 1,193,040 | 54,786 / 55,026 | 42 / 221 |
| C 12 players | 13 | 26 | 26 | 43,200 | 72,318 / 73,038 | 63 / 362 |
| D Susano stage 5, 4 players | 6 | 11 | 11 | 257,904 | 21,762 / 22,062 | 24 / 143 |
| E 25 NPCs | 8 | 8 | 8 | 1,632,976 | 44,868 / 44,868 | 24 / 104 |
| F district + rain | 9 | 14 | 14 | 18,912 | 46,626 / 47,058 | 39 / 175 |
| G synthetic union | 23 | 38 | 38 | 1,929,456 | 113,598 / 114,570 | 93 / 499 |

Draw counts include instanced draws (eggs, boxes) as one draw each.
Box instances: B 40, D 64, F 40, G 250. Depth draws exclude contact
blobs, decorative eggs, and rain by design; the depth/color vertex
difference in each row is exactly the excluded blobs (B: 240 verts
from 4 blobs; C: 720 from 12; D: 300 from 5).

Cold-frame uploads (first frame: all slots upload once): A
1,059,120 B (the hall alone, 17,652 x 60); B 3,305,880 B; C
4,385,160 B; E 2,692,096 B; F 2,816,472 B; G 6,877,656 B.

Every scenario's upload arithmetic reconciles exactly from its
parts. Two examples: B = 19,620 posed verts x 60 (1,177,200) +
4 blobs x 60 verts x 60 (14,400) + 40 box instances x 36 (1,440).
D stage 5 = 3,960 Susano verts x 60 (237,600) + 5 blobs (18,000) +
64 boxes x 36 (2,304). Scenario E carries 16 bytes of stream
alignment padding above the posed bytes; G carries 24 bytes.

### 4.2 Scenario details

A, minimal scene. The empty stream frame draws 0. The hall is
17,652 vertices in 332 parts, uploaded once (1,059,120 bytes) and
drawn from its VAO thereafter with zero upload. The dry hall and
the wet hall (17,796 vertices) are separate one-time uploads; the
counter default is 6,186 vertices in 110 parts.

B, typical Market gameplay. 4 players (cached), 5 roster NPCs
present at hour 11 (Mara, Okafor, Abernathy, Silas, Geno), 4
pedestrians merged into one model, 40 boxes, egg scatter, contact
shadows. Steady frame: 0 NPC mesh builds, 19,620 posed vertices,
1,193,040 upload bytes, 17 commands, peak stream cursor 1,193,040
bytes. One stream upload shared by both passes (Finding 2 holds).

C, 12 players. Steady frame: 43,200 upload bytes (contact shadows
only), 26 commands. Counterfactuals: rebuilding all 12 players
every frame (the mode < 2 path) costs 3.42 ms per iteration on
host; rebuilding one slot costs 0.30 ms. Breath quantization: 4
distinct breath steps in 60 ticks.

D, Susano stages 1-5 (fight projection, 4 players, 64 boxes).
Steady upload bytes by stage: 244,224 / 258,624 / 248,544 / 241,344
/ 257,904. The variation is the escalation geometry only; the part
layout is fixed at 20 parts in every stage.

Boss builder table (every boss rebuilt every frame on the live
path; build time is host median per build, parts/verts exact):

| Boss | Parts | Verts | Build ms |
|---|---|---|---|
| Golden Chicken phase 1 | 18 | 3,648 | 0.20 |
| Golden Chicken phase 2 | 24 | 3,780 | 0.20 |
| Golden Chicken phase 3 | 18 | 3,204 | 0.17 |
| Kettle Warden | 24 | 3,054 | 0.15 |
| Census Hen | 26 | 2,238 | 0.12 |
| Glassbeak | 22 | 1,578 | 0.08 |
| Rail Conductor | 25 | 1,986 | 0.11 |
| Brine Matriarch | 27 | 3,258 | 0.16 |
| Chalk Comb | 21 | 2,046 | 0.12 |
| Lattice Bantam | 23 | 1,674 | 0.08 |
| Blizzard Broody | 19 | 2,550 | 0.14 |
| Orchard Hen | 20 | 2,370 | 0.13 |
| Chimney Rooster | 22 | 2,334 | 0.13 |
| Bellringer | 12 | 2,418 | 0.12 |
| Archivist Chick | 14 | 1,344 | 0.07 |
| Broth Broker | 13 | 1,524 | 0.08 |
| Lantern Fowl | 12 | 2,232 | 0.10 |
| Chashu Emperor | 21 | 2,172 | 0.10 |
| Tonkotsu Titan | 16 | 1,968 | 0.09 |
| Truffle Tyrant | 14 | 2,304 | 0.10 |
| Susano stage 1 | 20 | 3,732 | 0.18 |
| Susano stage 2 | 20 | 3,972 | 0.19 |
| Susano stage 3 | 20 | 3,804 | 0.18 |
| Susano stage 4 | 20 | 3,684 | 0.17 |
| Susano stage 5 | 20 | 3,960 | 0.19 |

E, 25 NPCs (the `npc_benchmark.h` crowd: 20 ambient pedestrians
plus 5 roster NPCs, live cached path). Cold frame: 25 cache misses,
25 builds. Steady frame: 0 builds, 27,216 posed vertices,
1,632,976 upload bytes, 8 commands (5 roster draws plus the merged
crowd split into 2 stream chunks at the 8,190-vertex scratch
limit, plus the hall). Pose pass 0.71 ms per iteration; naive
rebuild of all 25 figures 1.39 ms. The naive path builds 236
primitives and 27,216 vertices per frame; the pose pass preserves
the vertex count exactly.

F, dense environment plus weather. Area scene table (low detail
plus vista; build time is host median per build; the Market is
excluded because its scene is the hall, measured in A):

| District | Parts | Verts | Vista verts | Build ms |
|---|---|---|---|---|
| Canal | 273 | 10,104 | 0 | 0.49 |
| Kelley Square | 208 | 7,728 | 0 | 0.39 |
| Worcester Common | 184 | 9,216 | 1,404 | 0.41 |
| Portland Street | 178 | 6,408 | 0 | 0.25 |
| Technocopia Lobby | 51 | 1,836 | 0 | 0.08 |
| Technocopia Research | 71 | 2,556 | 0 | 0.11 |
| Southbridge Street | 90 | 3,324 | 0 | 0.17 |
| Norwich Street | 150 | 5,400 | 360 | 0.26 |
| Quinsigamond Lake | 65 | 3,360 | 0 | 0.15 |

Only Worcester Common and Norwich Street carry vista geometry;
the other districts return an empty vista model. Technocopia
floor 6: high detail 4,416 verts, low detail 2,556 verts. The F
frame uses Worcester Common (heaviest connected district by scene
plus vista: 10,620 verts) with its neighbours, full rain, and 40
boxes. Steady upload 18,912 bytes (rain 3,072 + blobs 14,400 +
boxes 1,440). Rain batch construction is below 0.001 ms per
iteration on host; the rain upload is 3,072 bytes maximum.

G, synthetic union. 38 commands, 1,929,456 upload bytes, peak
stream cursor 1,929,456 bytes (46 percent of capacity), 0 wraps,
0 orphans. Draw vertices 113,598 depth / 114,570 color. This is a
bound, not a gameplay frame.

### 4.3 Micros

M2, per-draw churn (one player figure, isolated): dynamic color
13 uniforms + 6 attrib pointers; dynamic depth 3 uniforms + 6
attrib pointers; cached color 15 uniforms + 0 attrib pointers +
0 upload bytes; cached depth 5 uniforms + 0 attrib pointers.

M3, allocation inventory (computed from shipped constants and
live cache contents; GPU-side sizes as the code requests them,
not as the driver lays them out):

| Allocation | Bytes |
|---|---|
| VertexStream, 3 ring buffers x 4 MiB | 12,582,912 |
| VertexStream CPU staging | 4,194,304 |
| GpuScene scratch (8,190 x 60) | 491,400 |
| Shadow map (1024 x 1024 x 2) | 2,097,152 |
| Albedo atlas 256x256 RGBA + mipmaps | 349,525 |
| Logo texture 256x256 RGBA + mipmaps | 349,525 |
| Egg mesh (192 verts) | 11,520 |
| Egg instances (240 x 12) | 2,880 |
| Box mesh + indices | 384 + 36 |
| Box pending (512 x 36) | 18,432 |
| NPC mesh cache, 64 entries when full | 5,403,888 |
| sizeof(VertexStream) | 4,309,080 |
| sizeof(GpuScene) | 492,496 |
| sizeof(GpuBoxes) | 18,608 |

M4, stream overflow: one upload of the full 4 MiB staging store
wraps exactly once and orphans zero buffers under stubbed fences.

### 4.4 What was NOT measured (device-only, PENDING)

GPU execution time per pass and per scenario; presented frame time
and percentiles; thermal behavior under sustained load; driver
stalls (fence waits, real orphan counts); shader compile and
first-use stalls; GPU buffer allocations as the driver sees them;
frame-time percentiles on device; 60 FPS attainment. None of these
can be derived from the host numbers above, and none are estimated
here.

## 5. Complexity analysis of the hot paths

Algorithmic complexity is distinguished from hardware performance
throughout: Big-O describes how cost scales with input size; the
measured milliseconds describe this VM only; GPU time is unknown.

### 5.1 NPC pose and upload: O(V) per figure per frame, five data passes

The per-frame NPC path for a figure with V vertices is:

1. Pose: read the cached model (36 bytes per MeshVertex), rotate
   about Y (one sin/cos per figure, 4 multiplies and 2 adds per
   vertex position, same for the normal), translate, write the
   posed model (36 bytes per vertex). Bob weights add a per-vertex
   weighted offset from the double-build diff.
2. Pack: read the posed MeshVertex (36 bytes), write a LitVertex
   (60 bytes: position, normal, base color, shade, UV, material).
3. Stream upload: memcpy the packed range into the 4 MiB staging
   array (60 bytes read, 60 bytes written), 16-byte aligned cursor.
4. Driver upload: one `glBufferSubData` for the staged range
   (Finding 2: shared by both passes).
5. Draw: the depth pass and the color pass each transform all V
   vertices in the vertex shader.

CPU-side memory traffic per posed vertex is approximately 36 + 36
+ 36 + 60 + 60 + 60 = 288 bytes to deliver 60 bytes to the GPU, a
4.8:1 ratio before the driver's own read. Scenario E moves about
7.8 MB of CPU memory traffic per frame to deliver 1.63 MB. The
ratio is computed from the code path, not measured with a
profiler; the byte counts are measured. The path is O(V) in every
stage with a constant factor of roughly 5 passes over the data,
and it runs for every visible NPC on every frame regardless of
whether the figure moved: a stationary NPC re-poses and re-uploads
identically every frame. The player path proves the alternative
scales as O(1) in the steady state (revision check plus uniforms).

### 5.2 Boss rebuild: O(segments) trig per frame, no memoization

Each boss builder emits primitives whose vertex counts scale with
segment counts (sphere lat x lon x 6, cylinder segments x 12, cone
segments x 6, lathe profile x segments x 6), with trigonometric
evaluation per emitted vertex. The cost is O(V) per boss per frame
with a trig-heavy constant, plus the full O(V) pack/upload/draw
chain of section 5.1 stages 2-5. Measured: 0.07-0.21 ms build plus
80-240 KB upload per boss per frame. The builder output depends
only on boss state (stage, facing, hit flash, wind-up), which
changes slowly; nothing memoizes it. Mesh reuse inside builders
(plume, legs) means packed vertices exceed counted builder output
by up to 10.9 percent (Susano stage 5).

### 5.3 Player and district caches: O(1) steady state, O(V) on change

A cached draw costs one revision comparison, one queued command,
and the uniform upload (15 color / 5 depth uniforms, 0 attrib
pointers, 0 upload bytes). A rebuild costs O(V) build plus O(V)
`glBufferData` upload, once per key change. The ActorKey makes
rebuilds rare: position, facing, and walk bob ride on uniforms,
and breathing quantizes to 4 rebuilds per second worst case for
an idle actor. District slots behave identically with an
area-scene key. This is the pattern Phase 1 extends.

### 5.4 Draw list and state: O(commands), depth nearly doubles geometry

Draw calls scale with queued commands: one color draw per command
plus one depth draw per casting command. Uniform uploads scale
with commands x ~13 (color) / ~3-5 (depth); attrib-pointer
specification scales with dynamic commands x 6 and is zero for
cached commands. The depth pass re-transforms nearly the full
scene (G: 113,598 depth verts vs 114,570 color verts), so the
vertex-shader cost of the frame is roughly twice the color-only
cost, minus blobs/eggs/rain. Fragment cost is device-only; the
arithmetic is 4 PCF taps per fragment over a 2004x900 target
(1.8M fragments, 7.2M shadow taps per frame) plus one atlas
sample, but no time claim follows from that arithmetic without
device measurement.

### 5.5 Storage

Static GPU allocations are dominated by the stream ring
(12.6 MB) and the shadow map (2 MB). The NPC CPU cache is bounded
at 64 entries (5.4 MB when full). The GPU cache slots hold at
most 65,536 vertices each (24 slots, 94 MB theoretical ceiling,
never approached: the largest measured cold frame uploads 6.9 MB
total). Per-frame allocation is zero on the hot path: the stream,
scratch, and pending arrays are fixed-size members, and the NPC
pose pass returns a fresh Model by value per figure per frame
(heap traffic inside the pose pass is the one per-frame allocation
in the NPC chain; its cost is inside the measured 0.71 ms).

## 6. Reconciliation: one fixture set

The validation P6 phase (performance baselines, "Scenes A-J")
is ABSORBED into this phase by the coordinator decision. The P0
manifest draft contains no A-J scene list (verified by grep: the
term appears only as an unenumerated phase name, and the P0
audit's row 375 calls the same phase "P5" while the executed P5
was the QA Lab). There is no second scene list to reconcile
against. The reconciled set is:

| Source | What it contributes | Status |
|---|---|---|
| Directive scenarios A-G | Host fixtures, this harness | Implemented, measured |
| Profiler scenarios (7) | Device runtime scenarios, CPU submission | Documented, device-side |
| gfxProbe scenes 0-15 | Device fixture scenes via intent extras | Documented, device-side |
| QA Lab render probe (scene 1) | On-tap device check | Shipped in P5, device-side |
| P6 "Scenes A-J" | No enumerated list exists | Absorbed; no second system built |

The harness builds on the existing measurement infrastructure
(glStats counters, npcMeshCacheStats, meshBuildCounters,
renderTargetSize, the benchmark crowd, the visibility predicate)
and recreates none of it. The host fixtures and the device
scenarios share one parameter set (section 1) by definition; the
host measures CPU-side costs, the device side measures device
costs when run. No baseline numbers in this report come from the
profiler, the probe, or the QA Lab, because none of those ran on
a device in this phase.

## 7. Phase 1 recommendation and integration decision

### Recommendation

Phase 1 targets GPU-resident NPC geometry and animation: extend
the player-slot pattern (static GPU slot per look, revision key,
position/rotation/bob on uniforms, shader-side pose) to roster
NPCs, walk-up speakers, and pedestrians. Boss-model caching is
the second investigation inside the same phase, using the same
pattern, after the NPC work validates it.

This recommendation follows the measured results, not the
directive's ordering alone:

1. NPC pose plus upload is the largest measured per-frame cost:
   98.7 percent of scenario B's steady upload bytes, all of
   scenario E's 1.63 MB, and 0.71 ms of host pose time in E.
2. The player path proves the pattern eliminates exactly this
   cost: scenario C's steady frame uploads only contact shadows.
3. Boss rebuilds are real (0.07-0.21 ms plus up to 240 KB per
   frame) but smaller than the NPC cost in every multi-figure
   scenario, and the boss set is 19 models against 78 NPC looks.
4. LOD representations, impostors, and temporal reconstruction are
   NOT recommended as Phase 1: no device evidence exists that
   vertex counts or fragment counts cost frame time yet (the
   largest measured color draw list is 114,570 vertices), and the
   directive gates those phases on credible benchmarks.

### Hypothesis (falsifiable)

Extending the player-slot pattern to NPCs reduces scenario E
steady upload from 1,632,976 bytes to the blob/box/rain floor
(under 20 KB, as in scenario F) and removes the 0.71 ms host pose
pass, with byte-identical color and depth draw output (same
vertices, same transforms, same upload hash for the remaining
stream bytes), because the NPC pose transform is a Y rotation
plus translation plus a bob offset, and the player shader path
already performs Y rotation, translation, and bob from uniforms.

Two sub-claims must be settled during Phase 1 design, before
implementation:

- Slot budget. 78 distinct looks at up to ~3,960 vertices x 60
  bytes would need ~18.5 MB if all resident at once, against 24
  existing slots and a 5.4 MB CPU cache. The design must bound
  residency (paging, eviction, or merged atlasing) before any
  code lands. This is architectural work, not a parameter tweak.
- Bob equivalence. The CPU pose pass applies per-vertex bob
  weights from a double-build diff; the shader-side equivalent
  must reproduce the bob through the existing shade-tag mechanism
  (tag 1: bob plus rotate, as players use) or a per-figure bob
  uniform, verified by a pixel-exact or vertex-exact comparison
  against the current path.

### Integration decision for Phase 0

Phase 0 is ACCEPTED as the baseline: the fixtures, the numbers,
and the dead/ineffective inventory stand, and Phase 1 proceeds
from them. The Phase 1 implementation decision is REQUIRES
PHYSICAL DEVICE EVIDENCE and REQUIRES ADDITIONAL ARCHITECTURAL
WORK:

- Device evidence required before implementation: GpuClock GPU
  time and FrameStats on the Pixel for scenarios B and E, showing
  whether the 1.2-1.6 MB per-frame upload volume actually costs
  frame time on the device. If it does not, the Phase 1
  hypothesis fails on its cost premise and the phase must be
  re-scoped; the host numbers alone never justify the change.
- Architectural work required before implementation: the slot
  budget design and the bob-equivalence design above. Neither
  exists yet.

### Device-owed list (Boss's hand, Pixel)

GPU execution time per pass for scenarios B, D, E, and G;
presented frame time and percentiles; sustained thermal behavior
under a G-like load; real fence-wait and orphan behavior; shader
compile and first-use stalls; the true surface size (2243x1080
observed vs 2004x900 computed); 60 FPS attainment in B and E;
logo-texture presence on the real path (the harness runs with the
atlas present and the logo absent). The QA Lab render probe and
the P4 telemetry store are the collection paths; no new device
collection code is needed for this list.

## 8. Harness fidelity notes (read before reusing the numbers)

- Recording fake-GL stubs stand in for the driver. Fences report
  ALREADY_SIGNALED, as in render_cache_tests, so orphan and wrap
  counts measure CPU-side queue/cursor overflow only, not GPU
  backpressure. On the device, a busy GPU can orphan buffers the
  harness never sees.
- Three mirrors of native.cpp logic exist in the harness because
  native.cpp never host-compiles: `areaSceneModel` (the 10-line
  area dispatch), `PlayerCacheMirror` (the drawPlayer key/revision
  discipline), and the depth-dispatch predicate (blob/egg/legacy
  exclusion). Each is verified by exact arithmetic reconciliation
  of every scenario's commands, draws, vertices, and upload bytes;
  if native.cpp changes any of the three, the harness must change
  with it or its numbers stop describing the device path.
- No Session, no Java, no real GL driver, no real textures. The
  atlas is present and the logo is absent; the logo texture path
  is not exercised. The upscaler is bypassed (mode Off). Thermal
  policy is not exercised (height cap fixed at 900).
- Determinism is asserted, not assumed: 173 checks require exact
  agreement across two identical runs in one binary, including
  the FNV upload hash over every uploaded byte.
- The harness changes no production file except the one-line
  CMake registration, the verify-gameplay runner entry, the
  gate-count comment, and one added GL constant
  (`GL_ELEMENT_ARRAY_BUFFER`) in the test-only fake header, which
  no Android TU includes. The fake-header change does not enter
  the NDK TU chain.
