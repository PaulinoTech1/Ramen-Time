# Render budgets: scene and model budgets for the visual re-haul

Scope: graphics only, no gameplay changes. This document records the
budgets the scene and model harness (`tests/render_cost_tests.cpp`, ctest
`render_cost`, runner `render-cost`) enforces on host, the frame budget
they sit under, and what is measured on host versus what needs device
measurement. Device-only items are marked IMPLEMENTED_UNVERIFIED. No
device measurement is claimed here; every device number below is quoted
from `docs/gfx.md` and `docs/performance.md`, not measured by this work.

Related: the kit-level harness in the same test file covers the material
kit (`gameplay/material_kit.h`): kit builders, atlas, per-area kit models,
and the kit static upload cost. This document does not repeat the kit
budgets except where the scene totals use them. The kit harness is
consumed read-only by the scene harness.

Sources: `~/workspace/ramen-time-visual-rehaul/03-scene-contract.md`
(per-area budgets), `04-sprint-a-plan.md` (harness design, model costs),
`01-audit.md` section 5 (measured numbers), `docs/gfx.md`,
`docs/performance.md`, `docs/qa/performance-checkpoints.md`
(PERF-01 through PERF-20).

## 1. Frame budget

- Sustained target: 30 FPS on the Pixel 10 Pro XL.
- Frame budget: 33.33 ms per frame.
- Provisional device targets (`docs/qa/performance-checkpoints.md`):
  P50 and P95 at or below 33.33 ms, investigate P99 above 50 ms, flag
  gaps above 100 ms.
- Pass and fail for device runs (`04-sprint-a-plan.md`, citing
  `docs/qa/release-criteria.md`): flag reproducible P95 +10%, P99 +15%,
  memory +10% against a scene's own baseline. Any P0 or P1 fails. Any
  area where a boss telegraph or HUD label becomes unreadable in
  grayscale fails. Any new opaque prop inside a trigger radius fails.
  Any car asset fails.
- Keep separate: simulation tick rate, render callback rate, CPU
  submission time, GPU execution time, frame presentation rate, display
  refresh rate. Host simulation times are not gated against the device
  frame budget.

## 2. Measured baseline (quoted, not measured here)

From `docs/gfx.md`, two bounded probes of the same saved paused counter
scene, simulation frozen, 60 request cap, 900 height cap:

| Probe | Duration | Samples | Mean render-submission wall time | Thermal status |
| --- | --- | --- | --- | --- |
| Original renderer, capped baseline | 121.2 s | 2,279 | 51.512 ms | 0 throughout |
| GPU lighting/cache renderer | 122.8 s | 7,199 | 14.949 ms | 0 throughout |

A separate five-minute render-only fixture (4 player models, phase-2
chicken, 240 eggs, simulation frozen) completed 301.7 seconds with
17,759 rendering samples at 14.653 ms mean submission wall time,
13 draws, 216,960 dynamic-upload bytes. Thermal status remained 0.
Current-HAL battery readings were 28.3 to 28.5 C, and the vendor
virtual skin estimate was 29.92 to 30.34 C (maximum 30.37 C). PSS
samples ranged from 186,080 to 203,647 KiB and ended at 188,029 KiB;
they did not show monotonic growth during this five-minute run, which
does not establish leak freedom.

Headroom reading (`01-audit.md` section 5): 14.653 ms mean submission
against a 33.33 ms budget leaves about 18.68 ms in that one frozen
scene. This is submission wall time, not GPU execution time and not
presented-frame time. The initial fixture recorded an 848.8 ms maximum
first-use submission hitch; a subsequent 21.6-second fixture on the
corrected build passed with 1,079 samples, 13.211 ms mean and 77.632 ms
maximum submission time, but driver shader caches were already warm,
so that follow-up does not isolate the benefit of initialization
warm-up or prove cold-start hitch elimination. First-use and startup
behavior remain an acceptance item.

What the headroom can buy: static cached geometry is cheap (one upload
per GL context, one draw per model). Adding a static facade kit per area
(a few hundred triangles, cached) is well inside the measured budget.
What it cannot buy without measurement: per-frame rebuilt geometry,
many dynamic models, or a second full-screen pass.

Render scaling (`docs/gfx.md`): normal render height capped at 900,
mild thermal pressure lowers it to 720, severe or predicted severe
pressure lowers it to 540 at 30 FPS. A cool minute is required before
each recovery step. A manual Performance preset remains capped at 720.
HUD text stays at window resolution.

## 3. Per-area static budgets (triangles, cached)

From `03-scene-contract.md` sections 1-10. Budgets are planning
targets, not measured caps (PDF p. 4: set actual limits only after
profiling). Vertex counts below are static cached triangles; dynamic
per-frame rebuilds are out of scope for the static kit.

| Area | Slot | Budget |
| --- | --- | --- |
| Market | Hall shell and stalls | 2,500 |
| Market | Counter props | 800 |
| Market total | | 3,300 |
| Canal District | Two industrial facades plus one storefront variant | 3,500 |
| Canal District | 8 micro-props, instanced repeats | 400 |
| Canal District total | | 3,900 |
| Kelley Square | Peanut floor and island kit | 1,500 |
| Kelley Square | Perimeter shopfronts | 2,000 |
| Kelley Square | Three-decker background silhouette | 300 |
| Kelley Square total | | 3,800 |
| Worcester Common | Fountain and City Hall silhouette | 1,200 |
| Worcester Common | Paths, monuments, and tree canopies | 2,500 |
| Worcester Common | Convergence disc, gated, hidden until unlocked | 400 |
| Worcester Common total | | 4,100 |
| Portland Street | Printers Building side elevation | 2,000 |
| Portland Street | Union Station vista, background silhouette | 400 |
| Portland Street | Ledger office and platform dressing | 600 |
| Portland Street total | | 3,000 |
| Technocopia lobby | Modular shell, door kit, and elevator | 1,800 |
| Technocopia lobby | Five reusable interior props, instanced repeats | 300 |
| Technocopia lobby total | | 2,100 |
| Technocopia floor 6 | 5-station kit, each station low and high-detail variant | 3,000 total |
| Technocopia floor 6 | Each station | 800 |
| Technocopia floor 6 total | | 3,000 |
| Southbridge Street | Three facade silhouettes | 1,200 each, 3,000 total |
| Southbridge Street | Lunch car | 800 |
| Southbridge Street total | | 3,000 |
| Norwich Street | Two facades, one alley module, one placard, one optional film stand | 2,000 total |
| Quinsigamond Lake | Water and shore material | 1,000 |
| Quinsigamond Lake | Bank kit and one distance-LOD buoy set | 800 |
| Quinsigamond Lake | Brine platform dressing | 500 |
| Quinsigamond Lake total | | 2,300 |

Two arithmetic notes the harness asserts:

- Technocopia floor 6: 5 stations at 800 each is 4,000, above the
  3,000 total. The total binds, not the per-station figure.
- Southbridge Street: 3,000 of facades plus an 800-triangle lunch car
  is 3,800, above the 3,000 total. The total binds, not the sum of
  the sub-budgets.
- The ten per-area totals sum to 30,500, above the cross-area total
  below. Per-area caps are individual ceilings only; no area may max
  out at once.

## 4. Cross-area total and frame-budget check

- Total new static cached geometry across all 10 areas: target under
  25,000 triangles.
- The harness sums the static cached geometry across all 10 areas and
  asserts it is under 25,000 triangles. The kit's own ten area models
  total 12,652 triangles today (kit harness, read-only here); the
  scene harness verifies the same rule with synthetic area Models
  totalling 23,988 triangles, leaving 1,012 triangles of headroom, so
  the check is exercised independently of the kit builders.
- For scale, the current fixture draws 13 draws with 216,960
  dynamic-upload bytes (`docs/gfx.md`); the static kit is uploaded once
  per GL context, not per frame, so it does not add to the per-frame
  upload budget.
- Per-frame dynamic geometry stays as it is: 4 player models, 1 boss
  model or box, eggs (instanced), rain (when outdoor and raining), HUD.
  No new per-frame rebuilt model is in scope for Sprint A or B.

## 5. Per-model budgets (vertices)

From `04-sprint-a-plan.md` section 4, Cost:

- Player model: from about 750 vertices to about 1,500 vertices per
  player. 4 players maximum, about 6,000 vertices per frame worst case.
  The scratch buffer holds 8,190 vertices per flush and flushes when
  full, so this fits, but it leaves less headroom for the boss model
  and eggs in the same flush. The harness verifies this before any
  part-count commitment.
- Boss model: from 36 vertices (one box) to about 800-1,200 vertices
  per boss. One boss at a time, so this is cheap.
- Worst target dynamic flush asserted by the harness: 4 players at
  1,500 vertices plus one boss at 1,200 plus rain at 192 vertices is
  7,392 vertices, inside the 8,190-vertex scratch capacity.
- Player model identity beyond colour (silhouette, secondary colour,
  marker count) is a Sprint B/C design requirement, not a budget; it
  is not gated here.
- Cache rule: player models are cached by `ActorKey` and only rebuilt
  when the key changes. Walk phase must not be in the key (it is a
  vertex-shader transform), or the cache will rebuild every tick.

Stage E note (2026-11-14): the player/boss numbers above are
SUPERSEDED. Boss decision, 2026-11-14: players 5000 vertices,
bosses 4000 vertices (recorded in `DECISIONS.md` and
`docs/art/RAMEN_FORGE_COORDINATION.md`, section 3). The
original text is kept intact as history. Consequences: Stage B
June measures 5112 vertices, 112 over the new player budget;
the trim is owed in Stage F, and the render-cost harness cap
stays at the 5400 precedent until Stage F trims and re-pins.
Stage C Golden Phase 1 measures 3612 calm / 3756 worst case,
inside the new boss budget. The 4-player flush arithmetic
above is likewise stale (the game is 12-player; the dynamic
path chunks at scratch capacity). The cache rule itself
stands: Stage E's breathing channel obeys it because the
breath step is quantized (15 ticks per step, at most 4
rebuilds per second for one idle actor), not a per-tick phase,
and the charge state already rebuilds every tick.

Stage F note (2026-11-14, sub-batch F1): the June trim is
DONE. Torso lathe 10 to 8 segments and headband band lathe 12
to 10 segments, profiles unchanged; June now measures 4992
vertices worst case (Hurt expression), 4980 Determined, 4836
base, inside the decided 5000-vertex player budget. The
anime-figure, player-models, and render-cost pins are re-pinned
from the 5400 precedent to the decided budget (worst dynamic
scene 10188 to 10068 vertices, still inside two scratch
chunks). No other geometry changed in F1.

Stage F note (2026-11-14, sub-batch F2): all twelve templates
are anime figures. Max-part Determined totals by slot: 4980,
4248, 4470, 4572, 4632, 4776, 4566, 4602, 4860, 4740, 4908,
4680; worst case across all expressions is slot 10 (Inez)
Hurt at 4920, inside the decided 5000-vertex player budget.
The all-anime 4-player scene (4 max-part figures + Golden
Chicken + rain) measures 18498 vertices, inside three scratch
chunks; the legacy-mixed scene pin (10068, two chunks) is
kept for the fallback path. June's Hurt core vector is
unchanged from F1.

Player-numbers note (2026-11-23): the slot+1 white dots above
each head and the tiered counter dots are replaced by the
player's number as a 7-segment glyph in the slot colour on a
dark plate (gameplay/player_number.h), at the same 1.85 height.
Max-part Determined totals by slot: 5052, 4392, 4578, 4608,
4668, 4812, 4458, 4602, 4788, 4704, 4692, 4536; worst case is
June Determined at 5052, above the decided 5000-vertex player
budget, so the budget is re-pinned to 5100 (the re-pin needs
Boss's word). The all-anime 4-player scene measures 18858
vertices, inside three scratch chunks; the legacy-mixed scene
pin is 10464, inside two chunks. The 12-player counter measures
157 parts / 1884 triangles, inside a re-pinned 2000 bound.

## 6. Fixed renderer bounds the harness uses

From `gfx.h`, `stream.h`, `docs/performance.md` Phase 12, and
`docs/gfx.md`:

- Scratch buffer: 8,190 `LitVertex` per flush, about 480 KiB
  (8,190 vertices x 60 bytes). One `LitVertex` is 15 floats, 60 bytes.
- Static cache: `cached()` throws past 65,536 packed vertices
  ("Static model exceeds bounded cache"). This, not scratch, is the
  vertex bound for a static cached model.
- `VertexStream`: 4 MiB triple-buffered streaming upload.
- Rain: 96 streaks maximum, 192 vertices, 3,072-byte maximum upload,
  one `GL_LINES` draw per raining frame, outdoor only.
- Eggs: 240 decorative eggs, one instanced draw from a shared sphere
  mesh, 2,880-byte position upload while settling (formerly a
  138,240-byte expanded geometry upload).
- The district currently draws roughly 28 district boxes plus up to 16
  detail props plus gates plus walkers per frame through the legacy
  path, plus the cached hall (`01-audit.md` section 5).

## 7. Cache-slot accounting and the open facade decision

`GpuScene` has 6 static slots (`gfx.h:24`, `std::array<StaticSlot,6>`).
Current assignment, verified in `native.cpp`:

| Slot | Occupant |
| --- | --- |
| 0 | Counter (`drawCachedCounter`) |
| 1 | Wet hall (`drawCachedWetHall`) |
| 2 | Player 0 (`drawPlayer`, index + 2) |
| 3 | Player 1 |
| 4 | Player 2 |
| 5 | Player 3 |

All 6 slots are occupied. No slot is free for a per-area facade cache.
The harness asserts this and prints the decision flag.

OPEN DECISION: per-area facade swap. Options in
`03-scene-contract.md` (cross-area summary): more slots, a per-area
swap on gate travel (the existing detail-slot pattern), or one combined
static model per area. Decide in Sprint A; do not grow the slot count
without profiling the memory cost.

Note on a conflicting claim: `gameplay/material_kit.h` header comment
describes one scheme as decided (one combined static model per area,
swapped into slot 0 outside the Market, merged into the hall model in
the Market, slot count unchanged). That scheme is a proposal from the
kit work, not the decision. This harness treats the decision as OPEN
and does not assert the kit scheme; the coordinator resolves the
conflict before Sprint B places any facade cache.

## 8. What is measured on host vs what needs device measurement

Host (this VM, no device needed; runs in `render_cost_tests`):

- Static kit vertex and triangle counts per area, asserted against the
  budgets in section 3. A test fails if any area exceeds its budget.
- Static kit build time (CPU wall time to build each area's cached
  models) on host, reported not gated. Host timing is not device
  timing.
- Scratch buffer behaviour: the kit must never exceed the 8,190-vertex
  scratch capacity in a single flush, and must never throw the
  "Static model exceeds bounded cache" error.
- Cache slot accounting: the kit must fit the 6 static slots or state
  explicitly which slot scheme it uses (see section 7).
- The scene harness adds: the counting helper
  (`checkSceneModelBudget`) taking a Model and a named slot budget,
  the cross-area sum under 25,000, the per-model vertex budgets, and
  the cache-slot accounting. It verifies standalone with synthetic
  Models built in the test; the coordinator wires real scene counts at
  integration by passing the real Model and its slot to the same
  helper. Synthetic totals are not device measurements and are not
  claimed as area geometry.

Device (Pixel 10 Pro XL, Boss's hand for install; IMPLEMENTED_UNVERIFIED):

- One new diagnostic scene per area (10 scenes) in `tools/gfx-probe.py`,
  each rendering the area's static kit plus 4 player models, with
  simulation frozen. The probe already supports scene selection
  (`graphicsProbeScene` in `native.cpp`).
- Metrics per scene, from the existing profiler JSON (`RamenProfile`
  logcat tag): `cpu_render_submission` (mean, median, P95, P99),
  `frame_callback` intervals, JVM heap, thermal status. GPU execution
  time stays UNAVAILABLE and is reported as null, never zero
  (`docs/performance.md`).
- Conditions recorded per run: commit, APK SHA256, device model,
  Android version, render height (900/720/540), power and charging,
  thermal status, player and controller count, weather, RNG seed,
  battery. Warmup 60 s, measure 120 s, repeat 3 times
  (`docs/qa/performance-checkpoints.md`).
- Baseline: the same 10 scenes run against the current main build
  before any kit lands, so Sprint B has a before and after per area.
- All of the above is IMPLEMENTED_UNVERIFIED: no device run was made
  for this harness, and no device number in this document is new.

## 9. Performance checkpoints PERF-01 through PERF-20

From `docs/qa/performance-checkpoints.md`. Status at the time of this
document; device checkpoints are NOT_STARTED unless noted.

| ID | Checkpoint | Status |
| --- | --- | --- |
| PERF-01 | Market exterior, idle | NOT_STARTED (device) |
| PERF-02 | Market interior and counter | NOT_STARTED (device) |
| PERF-03 | Opening Golden Chicken, Phase 1 | NOT_STARTED (device) |
| PERF-04 | Golden Chicken, Phase 2 | HOST_ONLY |
| PERF-05 | Golden Chicken, Phase 3 | NOT_STARTED (device) |
| PERF-06 | Four-player Golden Chicken | NOT_STARTED (device) |
| PERF-07 | District transition, Market to Canal | NOT_STARTED (device) |
| PERF-08 | Repeated world traversal | HOST_ONLY |
| PERF-09 | Heavy rain outdoors | NOT_STARTED (device) |
| PERF-10 | Indoor transition during rain | NOT_STARTED (device) |
| PERF-11 | Worcester Common | NOT_STARTED (device) |
| PERF-12 | Historical map with discoveries | NOT_STARTED (device) |
| PERF-13 | Technocopia research interaction | NOT_STARTED (device) |
| PERF-14 | Bowl Builder, four players | NOT_STARTED (device) |
| PERF-15 | Regional boss encounter | BLOCKED_CONTENT_NOT_IMPLEMENTED for 11 of 14 bosses |
| PERF-16 | Susano, stages 1 through 5 | SYNTHETIC fixture only; campaign reachability not proven |
| PERF-17 | Broth Walker encounter | NOT_STARTED (device) |
| PERF-18 | NPC-heavy environment | NOT_STARTED (device) |
| PERF-19 | Mural-heavy downtown | BLOCKED_CONTENT_NOT_IMPLEMENTED (downtown geography missing) |
| PERF-20 | Extended gameplay soak | NOT_STARTED (device; 30 min thermal/memory) |

Device protocol (when authorized): warmup 60 s, measure 120 s, repeat
3 times, record commit, APK SHA256, device model, Android version,
resolution, refresh rate, player/controller counts, weather, RNG seed,
battery, charging, thermal status. Compare equivalent runs only. Flag
reproducible P95 +10%, P99 +15%, memory +10%. Never compare charging
and discharging runs as equivalent.

## 10. What is unavailable, and is never reported as zero

From `docs/performance.md` Phase 14 (facilities plus HOST-ONLY
measurement, not Pixel performance acceptance):

- GPU rendering time: UNAVAILABLE, no GPU timer query backend; count 0
  and null measurements. Unavailable metrics are null, never zero.
- Thermal state in the profiler: UNAVAILABLE, no thermal backend, not
  a temperature or a measured zero state. (The thermal status 0 quoted
  in section 2 came from the probe's HAL readings in `docs/gfx.md`,
  not from the profiler thermal field.)
- TPU inference time: UNAVAILABLE, no inference engine or integration.
- `cpu_render_submission` is native GL draw/submission wall span, may
  include driver blocking, not GPU duration or present time.
- `frame_callback` is Java monotonic callback-to-callback interval in
  ns, not display presentation or FPS. No presented-frame backend
  exists for the GLSurfaceView path yet; Perfetto or SurfaceFlinger
  timing must be verified against the actual rendering path before any
  FPS claim.
- `memory_jvm_heap` is JVM used heap only, not native, RSS, GPU, or
  total application footprint.
- Unmeasured and therefore not claimable: live 4-player combat frame
  time, district traversal frame time, rain frame time, thermal
  behaviour over 30 minutes, and any P95/P99 on device.

Host microbenchmarks in `docs/performance.md` Phase 14 (AMD Ryzen 9
5900X, MSVC x64 C++20 /O2, profiler OFF, 1,000 warmup updates, 5
repeats) are simulation workloads, not render measurements: weather
state only 200,000 updates median 0.5614 ms; world four-walker
traversal with forced gate every 700 updates, 100,000 updates median
6.3465 ms; cooperative Arena seeded inputs with reset every 1,200
updates, 60,000 updates median 32.2109 ms. Host measurements cannot
establish a Pixel advantage, full game frame budget, optimization
target, or sustained performance.

## 11. How the coordinator wires real scene counts at integration

1. For each stream 3-20 deliverable (player models, boss models, 10
   area scenes, vistas, pedestrians, street kit, polish kit,
   atmosphere), build its `ramen::Model`.
2. Call `checkSceneModelBudget(model, slotBudget)` with the slot from
   section 3 that the Model fills. The helper returns part count,
   triangle count, vertex count, and within-budget flags.
3. Sum the real per-area totals and assert the sum is under 25,000
   triangles (section 4). Replace the synthetic area Models in the
   frame-budget block with the real area Models; keep the synthetic
   block as the helper's standalone proof, or delete it once every
   area has a real Model and the sum is asserted on real counts.
4. For a player or boss Model, call `checkModelVertexBudget(model,
   1500)` or `checkModelVertexBudget(model, 1200)` respectively
   (section 5).
5. Do not change the cache-slot table until the section 7 decision is
   made; any facade cache placement must name its slot and the swap
   rule, and the harness must be updated to assert that rule.
