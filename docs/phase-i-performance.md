# Phase I: Performance (12-player expansion)

Expansion Phase I (2026-11-13). The 12-actor renderer cache, the
1/4/8/12 instrumentation, the per-frame loop audit, and the thermal
fallback verification. Spec section 21 (performance acceptance).
Design doc written before implementation; decisions I1+.

## 0. What Phase I does not do

- No JNI size changes (132/139 contract frozen). No divisor changes
  (D6 decided: cap at 2x, in `damageScalePercent`). No save-format
  changes. No gameplay or balance changes. No canon changes. C1
  untouched. Template-5 name stays Noor. No first-clear XP ledger.
- The headwear/back-item slots 4-11 June/Sol fallback is a queued
  ART item (Phase F/art), not Phase I scope; it stays queued.
- The fixed oblique camera vantage is canon; Phase F camera
  accommodation stays as-is.
- `tests/profile_bench.cpp` is UNTOUCHED. The checksum bench workload
  is provably unchanged: no Phase I edit touches the bench, the sim
  state it digests, or the RNG streams it draws. HOST_BENCH_CHECKSUM
  must stay 2626; a move stops the line for a Boss re-baseline
  decision with bisect evidence. No unilateral re-baseline.

## 1. The D15 kind-9 fallback problem

`drawPlayer` (native.cpp) takes the uncached `drawModel` path when
`graphicsMode<2` or the slot index is >= 4. Slots 4-11 therefore pay
a full `buildPlayerModel` plus a dynamic stream upload EVERY frame,
while slots 0-3 use the GPU cache. The stated reason: `GpuScene`
holds 6 cache slots; `cached()` queues stream kind `3+index`, so
indices 2..5 (the actors) are kinds 5..8, and kind 9 is the
instanced decorative-egg scatter. Under the existing mapping
(`kind = 3 + index`, `index = slot + 2`), slot 4 would land on
kind 9 and `issue()` would draw that slot's VAO through the
instanced egg path; slots 5+ would land past kind 9, where
`issue()` applies no actor uniforms and `caches[kind-3]` overruns
the 6-entry array. (The Phase D write-up names slot 6 under a
slot-direct mapping; the precise statement is the slot-4
collision plus out-of-bounds past it. The brief's "slot 6 must
never render eggs" requirement is kept verbatim as a test: slot 6
is a representative slot past the old range.) Either way the kind
namespace collides, which is why slots 4-11 take the uncached
path today.

Kind consumers (verified by grep, 2026-11-13): ONLY `gfx.h`
(`issue`, `issueDepth`, `cached`, `scatter`, `dynamicDraw`) uses
these kinds. `issueLegacy` in native.cpp uses kinds 0/1/2 on a
SEPARATE `vertexStream` with its own numbering (guides/rain/boxes);
it never sees a GpuScene command. `vk_game.cpp` does not include
`gfx.h` or `stream.h` (Vulkan parked, untouched). `shadow_map.h`
replays through `issueDepth` and inherits its kind handling. The
egg kind value is internal: never serialized, never across JNI.

## 2. Cache design (decisions I1-I4)

I1: THE EGG KIND MOVES. Actor cache kinds are contiguous 5..16
(12 slots); the egg scatter kind moves from 9 to 17. The mapping
`kind = 3 + cache index` holds for ALL cache slots (static indices
0..1 map to kinds 3..4, actor indices 2..13 map to kinds 5..16).
Rejected alternative: keep eggs at 9 and skip it in the actor
range (kinds 5..8 + 10..17). That makes the actor range
discontiguous and the kind-to-index mapping branchy
(`kind<=8 ? kind-3 : kind-4`), which is exactly the shape of bug
that draws a slot as eggs. One contiguous range and one moved
constant is simpler to verify and impossible to mis-index.

I2: KIND CONSTANTS IN A PURE HEADER. `gameplay/render_cache.h`
holds the kind constants, the index/kind mapping functions, the
actor-kind predicate, and the upload policy
(`cacheNeedsUpload(valid, stored, revision)`). `gfx.h` uses them;
no literal kind number remains in the cache/dispatch code. The
header is host-testable without GL, and the fake-GL test exercises
the REAL `GpuScene::cached`/`issue`/`issueDepth` code paths (see
section 5), not a model of them.

I3: CACHE GROWTH. `GpuScene::caches` grows 6 to 14 entries (2
static + 12 actor). `drawPlayer`'s CPU-side model cache grows 4 to
12 entries and the `index>=4` fallback condition is REMOVED; the
`graphicsMode<2` fallback stays (low-detail path, unchanged).
Slot-0 sharing (counter + area scene via `nextSlot0Revision`) and
slot-1 wet hall are untouched: indices 0..1 keep kinds 3..4.

I4: NO KEY CHANGE. `actorKey` coverage was audited against every
input `buildPlayerModel` reads (see section 4). Every Player field
that affects the cached build (connected, health, poisonDoses,
reviveTicks, charging, chargeTime, dodge state, showHealth) is in
the key; position/facing/bob are shader transforms fed by uniforms
and are zeroed in `actorBase`. The key is complete for all 12
slots; no key change, no invalidation-semantics change.

### 2.1 No visual change at 1-4 players

Slots 0..3 keep kinds 5..8, the same tag rule (`index>=2`), the
same revision/invalidation policy, and the same uniforms. The only
stream difference vs the old code is the egg command's kind tag
(9 to 17); the egg draw itself (same VAO, same instanced count,
same program) is identical. Pinned by test: the queued command
sequence for a 1-4-player frame matches the pre-change mapping
except for the egg kind tag (section 5).

### 2.2 Memory cost

12 CPU-side cached models (worst case ~1620 vertices each, the
render_cost max) plus 14 VAO/VBO pairs. Bounded, static, no
per-frame allocation. The 65536-vertex per-slot upload bound in
`cached()` is unchanged and still enforced.

### 2.3 Invalidation

Per-slot revision compare, unchanged policy: upload iff
`!valid || stored != revision`. Re-upload drains the stream first
when the slot has a queued command (the queued command references
the old VBO contents). Each slot's revision is independent:
rebuilding slot i never invalidates slot j. The CPU-side
`drawPlayer` cache rebuilds a slot's model iff its `ActorKey`
changed, bumping that entry's revision.

## 3. Instrumentation (decisions I5-I6)

The harnesses already exist; Phase I fills the gaps, it does not
rebuild them. Inventory (verified by read, 2026-11-13):

- `gameplay/profiler.h`: 11 metrics, RAII `ProfileSpan`, JSON/text
  output, availability flags (GpuRendering/Thermal/Tpu correctly
  UNAVAILABLE). `Session::step` spans CpuSimulation; `arena.step`
  is spanned as Physics; `world.step` as Streaming; cat/story as
  Npc. `native.cpp` records Input (packet unpack), CpuRendering
  (render submission), Frame (callback interval), Memory (JVM
  heap). `tests/profile_tests.cpp` pins the semantics.
- `app/src/main/cpp/gl_stats.h`: counted GL wrappers (draws,
  uploads, bytes, allocations, per-group counts, build/pack/box
  ms) + `FrameStats` 120-sample windows with RamenFrame JSON.
- Java `FrameTiming`: callback-interval + JNI-submission
  percentiles, logged every 600 frames with boss state and player
  count. `FrameTimingTest` pins it.
- `RenderBudget` + `RenderBudgetChecks`: thermal trigger and
  cool-minute recovery (section 6).

I5: SCALING MEASURED BY A NEW SUITE, NOT BY profile_bench. The new
`perf_scaling` suite drives Session/Arena fixtures at 1/4/8/12
players with an enabled Profiler, prints phase timings
(informational, never asserted), and asserts DETERMINISTIC scaling
properties only: model part/triangle counts per slot and in total,
fake-GL draw/upload counts, steady-state zero re-uploads, egg-array
bounds, save-text size scaling. Host timings are host timings:
never presented as device performance.

I6: AI/COLLISION BREAKDOWN. Two metrics are APPENDED to
`ProfileMetric` before `Count` (`BossAi`, `Collision`); existing
metric indices are preserved. `Arena::step` takes an optional
`Profiler*` (default `nullptr`, all existing call sites unchanged)
and spans the `boss.step(views)` call (BossAi) and the separation
block (Collision). `Session::step` threads its profiler through.
When the profiler is null or disabled the spans cost one null/bool
check each (the established `ProfileSpan` pattern). Regional
encounters share the Physics span only through their own step
paths; finer regional breakdown is a follow-up, not Phase I.

### 3.1 Signal coverage (spec section 21)

Frame time: FrameTiming (Java) + FrameStats (native) + profiler
Frame metric. Java input latency: FrameTiming submission
percentiles + profiler Input metric (native packet unpack). Sim
step: CpuSimulation span. AI: BossAi span (new). Collision:
Collision span (new). Draw calls: gl_stats draws/groups +
fake-GL counts. Projectiles: Arena egg array (64 cap, bounded
spawn scan). Memory: profiler Memory metric (JVM heap) + host RSS
sample in the perf suite (informational). Save duration: RTPROFILE
+ checkpoint serialization timing in the perf suite
(informational) + size-scaling assertions. Thermal: device-only;
RenderBudget policy tested, soak specified in section 7.

## 4. Per-frame loop audit (decision I7)

Audited: `Arena::step`, `GoldenChicken::step`, `Session::step`
call graph, `drawDistrict` + fight draw paths, Java frame pump +
HUD loops, box batching, egg scatter, rain.

- Arena player loop: O(12), linear. Egg spawn scan: O(64) per
  firing player, breaks at the first free slot; worst case 12x64
  cheap checks per tick, bounded.
- Separation: 12 relaxation passes x 66 pairs = 792
  `separatePlayers` calls per combat tick worst case. Bounded,
  allocation-free, cheap float math. The pass count is a
  convergence property; changing it would change behavior. No fix
  without measurement showing otherwise.
- Egg sidestep: O(64) with early break (one movement per tick).
  Egg update: O(64). Boss AI loops: linear O(12) or small fixed
  bounds (3 fireballs, 4 hazards, 6 flames, markCount<=4). Damage
  loop: O(12); the poison-contagion inner loop runs only on
  grab+poison>=2. No per-frame allocation anywhere in
  `Arena::step` (all `std::array`).
- Draw: all loops bounded and linear (marks, details, LOD chunks,
  gates, 19 boss discs, 9 roster + southbridge NPCs, 1 merged
  pedestrian crowd model, 12 players). NPC models rebuild per
  frame via `drawModel` (established, budgeted in render_cost,
  unchanged by 12-player growth); the 25-NPC instancing work is a
  separate unmerged merge, not Phase I.
- Java: frame-pump and HUD loops are O(12) linear, no nesting.
  Haptic event loops stay p<4 (controller Stage F owns event
  scaling; documented, not Phase I).
- Box batching: boxes accumulate by color, one upload + one draw
  per flush (established Pixel lag fix). Egg scatter: one
  instanced draw. Rain: 192 vertices, one draw.

I7: NO HOT-SPOT FIXES BEYOND THE CACHE. The audit found no
quadratic behavior and no per-frame allocation growth at 12
players. No speculative batching, instancing, or pooling. The
perf suite measures the scaling; if it shows a superlinear step,
that measurement (not this audit) decides the fix.

### 4.1 actorKey coverage audit (supports I4)

`buildPlayerModel` inputs vs `actorKey` fields: slot index `i`
(fixed per cache entry: colors, headwear/back-item variant,
marker count); `connected` (dim) in key; `health` (downed branch,
health-bar fill) in key; `poisonDoses` (poison bar) in key;
`reviveTicks` (revive bar) in key; `charging` + `chargeTime`
(arms, lean, charge bar) in key; `dodgeTime>0` + `dodgeX/Z`
(crouch, ghost, leg lunge) in key; `showHealth` (health-bar
parts) in key; `vx/vz` (moving/bob/swing) zeroed in `actorBase`,
shader-reproduced via `actorBob` + tags; `facingX/Z` zeroed in
`actorBase`, shader-rotated via the facing uniform; `x/z`
zeroed in `actorBase`, shader-translated via `actor.xy`;
`ticks` (bob/swing driver) passed as 0 in the cached build,
shader-reproduced. `events`, `inventory`, `stunTicks`, and guard
state are not read by the builder. The key is complete.

### 4.2 Defect I-D1: gate highlight stale-4 (found in audit)

`drawDistrict`'s `gateLive` lambda loops `i < 4`, so walkers 4-11
standing in a gate do not light it, while `gatePromptLines` loops
all 12 and DOES show them the HUD prompt. The two surfaces
disagree. `DistrictWorld::gateSide` already supports slots 0-11
(returns 0 for >=12). Fix: `i < 4` to `i < 12` in the lambda,
plus host pins for `gateSide`/`nearGate` at slots 4..11 (existing
world_tests pins cover slot 0 only). Visual feedback only, no
gameplay change.

## 5. Tests

- `render_cache_tests` (new, fake-GL recording stubs, same
  pattern as `stream_tests`): kind mapping for all 12 slots
  (kind == 5+slot); egg kind 17 distinct from every actor kind;
  slot-6-never-eggs (kind 11 binds the slot-8 VAO, never eggVao);
  per-slot identity (distinct models/revisions per slot, no
  cross-slot contamination); invalidation (same revision: zero
  re-upload; changed revision: re-upload + drain-before-replace
  when queued; changing slot i leaves slot j untouched); 1-4
  identity (slots 0..3 kinds 5..8, same as pre-change);
  steady-state zero re-uploads across repeated frames;
  `issueDepth` actor-uniform + VAO dispatch for kinds 5..16 and
  egg/depth skip for kind 17. Requires extending
  `tests/fake/GLES3/gl3.h` with the declarations `gfx.h`
  references (additive; existing fake-GL tests unaffected).
- `perf_scaling_tests` (new): Profiler-driven Session/Arena
  scaling at 1/4/8/12 (phase timings printed, deterministic
  count/bound assertions only); model cost scaling per slot and
  in total; save serialization size scaling + timing (printed);
  host RSS sample (printed, Linux + Windows patterns).
- `profile_tests` (extended): new metrics available, recordable,
  named in JSON; existing metric indices unchanged.
- `world_tests` (extended): `gateSide`/`nearGate` pins for slots
  4..11 (I-D1).
- `RenderBudgetChecks` (extended): 30fps `due()` pacing check
  (the throttle mechanism at the throttled rate; existing checks
  pin 60fps pacing and level transitions).
- `profile_bench`: untouched. Checksum 2626 must hold in both
  gates.

IMPLEMENTED_UNVERIFIED: the real-GL behavior of the grown cache
(no GPU on the VM; device/PC verification owed). The fake-GL test
verifies CPU ownership, ordering, kind dispatch, and VAO binding
selection, not GPU execution. An NDK `-fsyntax-only` compile of a
TU including `gfx.h` on the PC is owed (parent/Grok) to catch
GL-API misuse the fake header cannot see.

## 6. Thermal fallback (decision I8)

`RenderBudget` (level 0/1/2: fps 60/60/30, height cap 900/720/540;
escalate on status>=3 or headroom>=.95 to 2, status>=1 or
headroom>=.8 to 1; step down only after a full cool minute) is
unchanged. `RenderBudgetChecks` already pins trigger, escalation,
interrupted-cool, NaN-headroom, and recovery sequences.
I8: Phase I ADDS the 30fps `due()` pacing check and otherwise
relies on the existing checks; the device soak (section 7)
verifies the real thermal path. No RenderBudget behavior change.

## 7. Device gate checklist (Boss's hand; nothing here is claimed from host numbers)

1. Build at/after Phase I with the RT_2 key; fresh install on a
   backed-up save is NOT required (no save-format change).
2. 12-player fight (hub + controllers, Stage H hardware): all 12
   actors render distinct models; slot 6 renders a player, never
   eggs; no flicker or wrong-model frames on join/leave; health
   bars show in fights only.
3. 1-player and 4-player frames are visually identical to the
   pre-Phase-I build (screenshot comparison, same scene).
4. RamenFrame JSON (logcat `RamenFrame`): draws/uploads/bytes at
   1/4/8/12 in the Market + a Golden fight; steady-state uploads
   near zero for cached actors.
5. RamenPerf lines (logcat `RamenPerf`): callback + submission
   percentiles at 1/4/8/12; 30 FPS floor holds (33.33 ms budget).
6. Thermal soak (15+ min fight + exploration): RenderBudget
   levels step 0->1->2 under load and recover after a cool
   minute; no stuck-at-30fps after cooling.
7. Profile overlay (`PROFILE`): cpu_simulation / physics /
   boss_ai / collision means at 1/4/8/12; no metric SATURATED.
8. GPU time stays UNAVAILABLE (reported null, never zero).

## 8. Results (measured)

All numbers below are HOST numbers from the perf_scaling suite run on
the VM (g++ -O1, throttled shared CPU). They describe scaling shape
only. They say NOTHING about Pixel frame pacing, GPU time, or thermal
behavior; the device gate checklist in section 6 owns those claims.
Two consecutive runs agreed on every digest; sub-microsecond means
jittered run to run (boss_ai at 4 players read 0.10 then 0.79 us),
so treat the small means as order-of-magnitude, not precise.

Arena step (600 ticks, LCG inputs, Arena::step + profiler):

| players | wall us/tick | boss_ai us | collision us |
|---------|--------------|------------|--------------|
| 1       | 1.04         | 0.10       | 0.30         |
| 4       | 3.02         | 0.79       | 0.79         |
| 8       | 4.16         | 0.76       | 1.11         |
| 12      | 5.37         | 0.18       | 1.88         |

Wall cost grows 5.2x from 1 to 12 players: sub-linear in the player
count, linear in the work actually done. Collision grows 6.3x: the
pair count grows 0/6/28/66 but the pass count is fixed at 12 and
disconnected/evading players skip, so the measured growth stays far
below quadratic. Boss AI is flat (target selection is O(12) with
small fixed bounds elsewhere). No hot-spot fix was warranted (I7).

Session step (120 ticks, Session::step with profiler, all 120 ticks
sampled at every count; BossAi count == Physics count, Collision
count == Physics count):

| players | sim us | physics us | boss_ai us | collision us |
|---------|--------|------------|------------|--------------|
| 1       | 1.60   | 1.08       | 0.16       | 0.28         |
| 4       | 3.02   | 2.60       | 0.13       | 0.67         |
| 8       | 5.61   | 5.15       | 0.25       | 1.24         |
| 12      | 6.63   | 6.15       | 0.20       | 1.93         |

Exploration (DistrictWorld, 600 ticks): 0.12 / 0.35 / 0.59 / 0.83
us/tick at 1/4/8/12: linear, negligible.

Model sizes (vertices per slot, buildPlayerModel at tick 0):
1368, 1368, 1476, 1548, 1476, 1548, 1584, 1620, 1620, 1728, 1692,
1764. Total 18,792 vertices, 244 parts. Per-slot counts grow with
the slot index (marker count n<=i); slots 7..11 exceed the old
1620-vertex comment in render_cost_tests, which predates the
12-player roster. That growth is pre-existing 12-player behavior,
not a Phase I change; no budget is asserted here.

Cache before/after (render_cache suite, fake GL, 12 actors):
before, slots 4..11 took the uncached drawModel path every frame
(12 per-frame model builds + 12 stream uploads per frame at 12
players, plus the kind-9 egg hazard). After, frame 1 uploads 12
buffers once; steady-state frames upload ZERO buffers and draw all
12 from their own VAOs; a single slot change re-uploads exactly
that slot's buffer and reuses its VAO. Slot 6 dispatches kind 11
to its own VAO, never the egg VAO; the egg draw stays a single
instanced draw from the egg VAO.

Save cost (12-player session, full bundle: levels + loadouts +
mastery + roster + credit log + campaign): 1,262 bytes, 0.019 ms
per serialization, byte-identical across runs. Save records are
fixed 12-wide arrays, so save cost does not scale with presence.

Host RSS after the 12-player fixtures: ~4.6 MB (test process).
Informational only; not a device memory claim.

Gate evidence: the worktree gate and the post-integration main gate
must each pass 183/183 with HOST_BENCH_CHECKSUM=2626 unchanged; the
gate logs are the evidence, referenced in the Phase I report-back.
Do not read this section as gate evidence until those logs exist.

## 9. Decisions log

I1 egg kind 9 -> 17, contiguous actor kinds 5..16. I2 pure
`render_cache.h` header. I3 caches 6 -> 14, drawPlayer CPU cache
4 -> 12, `index>=4` fallback removed. I4 no actorKey change
(coverage audited). I5 new `perf_scaling` suite, profile_bench
untouched. I6 BossAi + Collision metrics appended, Arena::step
optional Profiler*. I7 no hot-spot fixes beyond the cache. I8
thermal checks extended, no behavior change. I9 device signals
specified, never claimed from host. I10 (I-D1) gateLive 4 -> 12.
I11 NPC per-frame rebuilds left as-is.
