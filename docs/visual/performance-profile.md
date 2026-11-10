# Performance profile: visual re-haul scene and model work

Scope: graphics only, no gameplay changes. Base: main HEAD 10db7c0f.
This document profiles the landed scene and model work from workers
w04-w24 (coordinator log, 2026-11-10) against the budgets in
`~/workspace/ramen-time-visual-rehaul/03-scene-contract.md`.
It is a host-side analysis plus a device measurement procedure.
No device measurement of any new scene is claimed here.
Every device number below is quoted from `docs/gfx.md` and
`docs/performance.md`, not measured by this work.

Status: HOST ANALYSIS ONLY. All new-scene device items are
IMPLEMENTED_UNVERIFIED. No commit, no push; this file lives in the
b06 worker copy only.

Sources: 03-scene-contract.md (budgets), coordinator log
`~/workspace/ramen-time-workers/coordinator-log.md` (landed counts),
worker scene headers in `~/workspace/ramen-time-workers/w07..w15`
(read directly), `docs/visual/render-budgets.md` in the w21 copy
(harness and frame-budget record), `docs/gfx.md`,
`docs/performance.md`, `docs/qa/performance-checkpoints.md`
(PERF-01 through PERF-20), `gameplay/material_kit.h`
(`kKitAreaBudgets`, `kKitTotalBudget`), `app/src/main/cpp/gfx.h`
(`GpuScene` cache slots).

Verification method for the counts in section 1: the worker scene
tests were compiled and run read-only from their own copies
(`g++ -std=c++20`, output binaries in `/tmp/b06-*`, no worker file
modified). All nine scene suites passed: Kelley 932 checks, Common
2549, Technocopia 429, Market 159, Canal 1909, Portland 529,
Southbridge 677, Lake 1521, Norwich 135. Counts below are the
`modelTriangleCount` values those tests print or assert, cross-checked
against the coordinator log. Where a test asserts an exact count, that
exact count is quoted. Where the log and the header disagree, the
header test output wins and the disagreement is flagged.

## 1. Per-area triangle and part totals vs scene-contract budgets

Budgets are planning targets, not measured caps (contract, citing
PDF p. 4: set actual limits only after profiling). Counts are static
cached triangles from `modelTriangleCount`. Parts are `Model.parts`
entries. A part is not a draw call; see section 5.

### 1.1 Market (contract section 1, w07 scene, w24 polish)

| Model | Triangles | Budget | Parts | Status |
| --- | --- | --- | --- | --- |
| Hall shell and stalls (w07 `buildMarketSceneModel` shell) | 1296 | 2500 | not stated in test output | UNDER by 1204 |
| Counter props (w07 props) | 480 | 800 | not stated in test output | UNDER by 320 |
| w07 scene total | 1776 | 3300 (2500 + 800) | not stated in test output | UNDER by 1524 |
| Polish kit, standalone (w24 `buildMarketPolishModel`) | 2088 | 2200 (w24 combined-model budget) | not stated in test output | UNDER by 112 |
| Pre-existing dry hall (base `environment_tests`, 57 parts) | 684 | 2500 (same hall target) | 57 | UNDER alone |

OVERRUN, Market hall tension (unresolved integration decision).
The w07 scene, the w24 polish kit, and the pre-existing dry hall are
three models that all claim the same 2500-triangle hall target, and
the coordinator has not yet decided which of them coexist in the
merged Market:

- w24 merged polish + dry hall = 2088 + 684 = 2772, OVER the 2500
  hall target by 272. This is the w24/coordinator-log figure.
- w07 scene + w24 polish as separate models = 1776 + 2088 = 3864,
  OVER the 2500 hall target by 1364, and OVER the 3300 Market total
  (2500 + 800) by 564.
- w07 scene + dry hall + polish all merged = 1776 + 684 + 2088 =
  4548, OVER by 2048.

No reading of the merge keeps the Market inside 2500 once polish is
added to anything. The coordinator options on record: accept the
overrun, or drop flat floor dressing from the merged copy (tile seams
228 + contact-shadow discs 240 = 468), which brings polish + dry hall
to about 2304, inside 2500. If the overrun is accepted, the w21
harness Market-hall budget assertion must be updated to match; the
harness currently enforces the contract figure. Do not land a Market
merge without this decision. Note also that w24 shadow discs are very
dark flat cylinders, not true translucent discs (ModelPart carries RGB
only, no alpha), so the 240 triangles bought by the discs buy a
visual approximation, not real contact shadows.

### 1.2 Canal District (contract section 2, w08)

| Model | Triangles | Budget | Status |
| --- | --- | --- | --- |
| Combined scene | 3368 | 3500 | UNDER by 132 (3.8 percent spare) |
| Facades + storefront | 2520 | 3500 (shared with total) | see total |
| Micro-props (8 kinds, 13 placements) | 356 | 400 | UNDER by 44 |
| Pressure house dressing | 316 | (inside total) | see total |
| Tonkotsu lab dressing | 176 | (inside total) | see total |

TIGHTEST AREA. 132 triangles of headroom is the smallest absolute
and percentage margin in the set. Any further Canal dressing must
either fit in 132 triangles or be paired with a removal. The
arithmetic checks: 2520 + 356 + 316 + 176 = 3368. Integration note
from the coordinator log: the old blue paving strip at x=2.4 and the
new inlay cross at (2.4,-2) at slightly different heights; review the
overlap before landing. The inlay passes through trigger centres at
z=-2 by design (flat paving, max height 0.05).

### 1.3 Kelley Square (contract section 3, w09)

| Model | Triangles | Budget | Parts | Status |
| --- | --- | --- | --- | --- |
| Peanut floor and island kit | 472 | 1500 | 36 | UNDER by 1028 |
| Perimeter shopfronts | 1888 | 2000 | 154 | UNDER by 112 |
| Three-decker background silhouette | 216 | 300 | 18 | UNDER by 84 |
| Combined scene | 2576 | 3800 | 208 | UNDER by 1224 |

Shopfronts are the tight sub-budget here (112 spare). Combined
arithmetic checks: 472 + 1888 + 216 = 2576.

### 1.4 Worcester Common (contract section 4, w10)

| Model | Triangles | Budget | Status |
| --- | --- | --- | --- |
| Fountain + City Hall silhouette | 1068 | 1200 | UNDER by 132 |
| Paths, monuments, tree canopies | 2004 | 2500 | UNDER by 496 |
| Convergence disc (gated, hidden until unlocked) | 264 | 400 | UNDER by 136 |
| Combined visible (A + B, disc excluded) | 3072 | 4100 | UNDER by 1028 |
| Combined unlocked (A + B + disc) | 3336 | 4100 | UNDER by 764 |

The disc is a separate gated model, not part of the visible combined
total until Convergence is legitimately discovered. Count the
unlocked total (3336) in any worst-case per-area figure, not 3072.
The fountain sub-budget is tight (132 spare), same absolute margin
as Canal.

### 1.5 Portland Street (contract section 5, w11)

| Model | Triangles | Budget | Parts | Status |
| --- | --- | --- | --- | --- |
| Printers Building side elevation | 1656 | 2000 | not stated in test output | UNDER by 344 |
| Union Station vista silhouette | 180 | 400 | not stated in test output | UNDER by 220 |
| Ledger office + platform dressing | 300 | 600 | not stated in test output | UNDER by 300 |
| Combined scene | 2136 | 3000 | not stated in test output | UNDER by 864 |

Arithmetic checks: 1656 + 180 + 300 = 2136. All three sub-budgets
inside. Note: the Union Station vista here (180) is the Portland
scene's own silhouette; the w16 vistas pack adds a separate Union
Station marker (144) for the same area, see section 1.9. Do not add
both without checking at integration whether they duplicate.

### 1.6 Technocopia lobby and floor 6 (contract sections 6-7, w14)

| Model | Triangles | Budget | Parts | Status |
| --- | --- | --- | --- | --- |
| Lobby shell, door kit, elevator | 612 | 1800 | 51 | UNDER by 1188 |
| Five reusable lobby props, total | 132 | 300 | 11 (1+2+2+3+3) | UNDER by 168 |
| Lobby total | 744 | 2100 | 62 | UNDER by 1356 |
| Floor 6, high-detail (5 stations + shell) | 1472 | 3000 | 116 | UNDER by 1528 |
| Floor 6 stations, high-detail, each | 144 / 132 / 144 / 320 / 180 | 800 each | 12 / 11 / 11 / 21 / 15 | UNDER, worst by 480 |
| Floor 6 stations, low-detail, each | 60 | 800 each | 5 | UNDER by 740 |

Sub-budget arithmetic flag (w21): 5 stations at 800 each is 4000,
above the 3000 floor-6 total. The total binds, not the per-station
figure. Actual high-detail stations sum to 920 (144+132+144+320+180);
the remaining 552 triangles of the 1472 floor-6 total are shell,
columns, glazing, and cable tray. The low-detail floor 6 is lighter
than the high-detail floor 6 (test asserts the ordering, exact
low total not printed).

### 1.7 Southbridge Street (contract section 8, w12)

| Model | Triangles | Budget | Parts | Status |
| --- | --- | --- | --- | --- |
| Miss Ramen + lunch car | 432 | 1200 (facade) / 800 (lunch car) | 36 | UNDER |
| Totality wall + neon tower + mural | 316 | 1200 (facade) | 26 | UNDER |
| Hurricane Betty's | 204 | 1200 (facade) | 17 | UNDER |
| Chimneyworks | 132 | 1200 (facade) | 9 | UNDER |
| Combined scene | 1108 | 3000 | 90 | UNDER by 1892 |

Largest headroom in the set. Sub-budget arithmetic flag (w21): 3
facades at 1200 each plus an 800-triangle lunch car is 4400, above
the 3000 total. The total binds, not the sum of sub-budgets. The
lunch car at 432 is well inside its 800 cap. Integration checks from
the coordinator log: w12 has no `graphicsMode>=2` gate on its cached
call site (Canal/Portland/Lake fall back to `drawModel` below mode
2); verify the cached path is valid in all graphics modes or add the
fallback at integration. Generic district dressing (blue canal trace,
Kelley marker, Copper Spoon table) still draws in Southbridge under
the w12 snippet; the merged `drawDistrict` dispatch must decide
whether it stays.

### 1.8 Quinsigamond Lake (contract section 10, w13)

| Model | Triangles | Budget | Parts | Status |
| --- | --- | --- | --- | --- |
| Water and shore material | 168 | 1000 | not stated in test output | UNDER by 832 |
| Bank kit + distance-LOD buoys | 700 | 800 | not stated in test output | UNDER by 100 |
| Brine platform dressing | 252 | 500 | not stated in test output | UNDER by 248 |
| Combined scene | 1120 | 2300 | not stated in test output | UNDER by 1180 |

Arithmetic checks: 168 + 700 + 252 = 1120. Bank kit is the tight
sub-budget (100 spare). Water animation is a UV offset only
(`lakeWaterStripOffset`, periodic 500 ticks); the cached geometry is
never rebuilt for the animation. Telegraph contrast is analytic, not
a rendered-frame check: amber ring 3.81 clear / 4.81 rain passes 3:1
including deuteranopia simulation; red execute ring is weak on
luminance alone (1.32 clear, 1.67 rain), distinguished by RGB
distance (0.72) and the preceding amber telegraph. Flagged here as a
device-check item, not a budget item.

### 1.9 Norwich Street (contract section 9, w15)

| Model | Triangles | Budget | Status |
| --- | --- | --- | --- |
| Combined scene, with film stand | 1800 | 2000 | UNDER by 200 |
| Combined scene, without film stand | 1764 | 2000 | UNDER by 236 |

The film stand is 36 triangles (3 box parts at 12 each). The w15
wiring snippet uses per-frame `drawModel`, not the cached slot-0
variant; the cached variant needs a coordinator decision (revision
keying for shared slot 0, stale-cache collision risk). Until that
decision lands, Norwich is the one scene with no cached draw path,
so its per-frame cost is a rebuild, not a cache lookup; see section 6.

### 1.10 Vistas pack (w16, cross-area)

Total 1008 triangles, per-area: Common 468, Portland 144, Market
276, Norwich 120. Six distant markers (Bancroft Tower, Mechanics
Hall, Union Station, Elm Park, Green Hill Park, AAS), background
only, walkable=false, trigger=false. The vistas are drawn in
addition to the area scene models in those four areas, so they add
to the per-area totals where they apply: Common 3072 + 468 = 3540
visible (3804 unlocked), Portland 2136 + 144 = 2280, Market
1776 + 276 = 2052 (before any polish decision), Norwich
1800 + 120 = 1920. All four stay inside their area budgets after
adding vistas. The w16 wiring snippet draws the vista with
`buildAreaVistaModel` + `drawModel` after the Market/non-Market
branch; whether it lands as a separate draw or merged into the area
model is an integration decision (section 5).

### 1.11 Boss models (w04 group A, w05 group B, w06 group C)

Boss models are dynamic per-frame geometry, not static cached
geometry, so they do not count against the 25000 static total or any
per-area static budget. They count against the dynamic flush budget
in section 4. Part budgets only; triangle counts are asserted only
for group C (2000 per model).

| Group | Boss | Parts | Part budget | Status |
| --- | --- | --- | --- | --- |
| A (w04) | Kettle Warden | 24 | 28 | UNDER by 4 |
| A (w04) | Census Hen | 26 | 28 | UNDER by 2 |
| A (w04) | Glassbeak | 22 | 28 | UNDER by 6 |
| A (w04) | Rail Conductor | 25 | 28 | UNDER by 3 |
| A (w04) | Brine Matriarch | 27 | 28 | UNDER by 1 |
| B (w05) | Chalk Comb | 21 | 24 | UNDER by 3 |
| B (w05) | Lattice Bantam | 23 | 24 | UNDER by 1 |
| B (w05) | Blizzard Broody | 19 | 24 | UNDER by 5 |
| B (w05) | Orchard Hen | 20 | 24 | UNDER by 4 |
| B (w05) | Chimney Rooster | 22 | 24 | UNDER by 2 |
| C (w06) | Bellringer | 12 | 24 | UNDER by 12 |
| C (w06) | Archivist Chick | 14 | 24 | UNDER by 10 |
| C (w06) | Broth Broker | 13 | 24 | UNDER by 10 |
| C (w06) | Lantern Fowl | 12 | 24 | UNDER by 12 |
| C (w06) | Chashu Emperor | 21 | 24 | UNDER by 3 |
| C (w06) | Tonkotsu Titan | 16 | 24 | UNDER by 8 |
| C (w06) | Truffle Tyrant | 14 | 24 | UNDER by 10 |

All 17 regional boss models are inside their part budgets. Tightest:
Brine Matriarch (1 spare) and Lattice Bantam (1 spare). Group C
models are also inside the 2000-triangle per-model cap. Groups A and
B assert part counts only; their triangle counts are unrecorded, so
their vertex cost in the dynamic flush is estimated, not known (see
section 4). The Golden Chicken has its own pre-existing real model
and is not in these groups. Boss wiring (one merged
`drawRegionalFight` dispatch chain, single `drewModel` flag, single
fallback box) is an integration task, not yet landed.

### 1.12 Kit, street furniture, pedestrians (not per-area additions)

- Material kit area models (`gameplay/material_kit.h`,
  `buildAreaKitModel`): 12652 triangles total across the 10 areas
  (w21 kit harness, read-only here). This is a DIFFERENT accounting
  of the same areas, built from kit builders, not an addition to the
  scene totals in sections 1.1-1.9. Do not sum kit + scene totals.
  Integration decides which builder set lands per area.
- Street kit demo (w19): 956 triangles against an 1100 demo budget.
  The 15 street builders are consumed by scene streams; the demo is a
  validity check, not per-area geometry. Do not add 956 to any area.
- Pedestrians (w17): cap 4 per outdoor area, 0 in Technocopia
  interiors, transient, never saved, drawn per frame with one
  `drawModel(buildPedestrianCrowdModel(...))` call. Dynamic cost, not
  static. Triangle count of the crowd model is not recorded in the
  coordinator log; measure it at integration (section 6).

## 2. Cross-area total: 25000 static triangle budget status

Per-area totals used (visible, unlocked where gated, w07 Market
figure, vistas and polish shown as separate add-ons):

| Area | Scene total | Area budget | Headroom |
| --- | --- | --- | --- |
| Market (w07) | 1776 | 3300 | 1524 |
| Canal District | 3368 | 3900 | 532 |
| Kelley Square | 2576 | 3800 | 1224 |
| Worcester Common (visible) | 3072 | 4100 | 1028 |
| Portland Street | 2136 | 3000 | 864 |
| Technocopia lobby | 744 | 2100 | 1356 |
| Technocopia floor 6 | 1472 | 3000 | 1528 |
| Southbridge Street | 1108 | 3000 | 1892 |
| Norwich Street (with stand) | 1800 | 2000 | 200 |
| Quinsigamond Lake | 1120 | 2300 | 1180 |
| SUM, scene models only | 19172 | 30500 (sum of area caps) | 4828 vs 25000 total |

The ten per-area caps sum to 30500, above the 25000 cross-area
total. Per-area caps are individual ceilings only; no area may max
out at once. The scene-model sum is 19172, UNDER the 25000 total by
5828.

Add-ons, each optional and integration-dependent:

| Add-on | Triangles | Running total | Headroom vs 25000 |
| --- | --- | --- | --- |
| Scene models only | 19172 | 19172 | 5828 |
| + vistas pack (1008) | 1008 | 20180 | 4820 |
| + Convergence disc (264) | 264 | 20444 | 4556 |
| + polish kit (2088, if separate from w07) | 2088 | 22532 | 2468 |
| + polish kit, Market counted as polish+dry hall (2772) instead of w07 (1776) | +996 net | 21440 | 3560 |

Every combination stays UNDER 25000 on triangle count alone. The
tightest honest combination (vistas + disc + polish as a separate
model alongside the w07 scene) leaves 2468 triangles, about 10
percent. The Market overrun in section 1.1 is a per-area budget
failure, not a cross-area failure: the total has room, the Market
hall target does not. Do not use total headroom to waive the Market
decision; the per-area targets exist so no single area eats the
shared budget.

Caveats on the total: (a) it sums host-computed
`modelTriangleCount` values, which count triangles in the built
models, not GPU vertex cost after the packed-vertex transform;
(b) it assumes one combined cached model per area and no duplicated
geometry between the scene model, the vistas pack, and the kit
models; the Portland Union Station duplication noted in section 1.5
is unchecked; (c) it excludes boss models (dynamic), pedestrians
(dynamic), street-kit demo (not placed), and the kit area models
(alternative builders); (d) the w21 synthetic harness total was
23988, also under 25000, but that was synthetic Models, not real
geometry, and must not be quoted as the real total. The real-geometry
total in this document (19172 base) supersedes it for the landed
scene work.

## 3. The 6 static cache-slot constraint

`GpuScene` (`app/src/main/cpp/gfx.h`) holds
`std::array<StaticSlot,6> caches`. Current assignment, verified in
`native.cpp` and recorded by w21:

| Slot | Occupant |
| --- | --- |
| 0 | Counter (`drawCachedCounter`) |
| 1 | Wet hall (`drawCachedWetHall`) |
| 2 | Player 0 (`drawPlayer`, index + 2) |
| 3 | Player 1 |
| 4 | Player 2 |
| 5 | Player 3 |

All 6 slots are occupied. No slot is free for a per-area facade
cache. The scene wiring snippets assume a per-area combined model
cached in slot 0 outside the Market (Canal, Portland, Lake,
Southbridge) and merged into the hall model in the Market. That
scheme is stated as decided in the `gameplay/material_kit.h` header
comment, but the scene contract treats the decision as OPEN, and the
w21 harness treats it as OPEN. The coordinator resolves the conflict
before any facade cache lands. Options on record in the contract:
more slots, a per-area swap on gate travel (the existing detail-slot
pattern), or one combined static model per area. Do not grow the slot
count without profiling the memory cost: each slot holds its own VAO
plus VBO, and the static cache bound is 65536 packed vertices per
model (`cached()` throws "Static model exceeds bounded cache" past
that). The largest landed single static model is Canal at 3368
triangles, about 10104 vertices, well inside 65536; no landed model
is near the per-model vertex bound. Slot count, not per-model size,
is the binding constraint.

Consequences if the swap scheme is adopted: slot 0 must be
re-uploaded on every gate travel into a new area (one upload per
area change, not per frame), and the revision keying must prevent a
stale cached model from surviving an area change. Norwich has no
cached variant yet (section 1.9); its cached variant must follow the
same revision scheme. The Lake wiring (lake branch first, before the
generic non-Market else branch) interacts with every other scene's
wiring; the coordinator designs the merged `drawDistrict` dispatch,
and the slot-0 swap must be consistent with that dispatch order.

## 4. Frame budget: 33.33 ms, and what is still unmeasured

Sustained target: 30 FPS on the Pixel 10 Pro XL. Frame budget:
33.33 ms per frame. Provisional device targets
(`docs/qa/performance-checkpoints.md`): P50 and P95 at or below
33.33 ms, investigate P99 above 50 ms, flag gaps above 100 ms. Flag
reproducible P95 +10 percent, P99 +15 percent, memory +10 percent
against a scene's own baseline. Any P0 or P1 fails. Any area where a
boss telegraph or HUD label becomes unreadable in grayscale fails.
Any new opaque prop inside a trigger radius fails. Any car asset
fails.

### 4.1 Measured baseline (quoted from docs/gfx.md, not measured here)

Two bounded probes of the same saved paused counter scene,
simulation frozen, 60 request cap, 900 height cap:

| Probe | Duration | Samples | Mean render-submission wall time | Thermal status |
| --- | --- | --- | --- | --- |
| Original renderer, capped baseline | 121.2 s | 2279 | 51.512 ms | 0 throughout |
| GPU lighting/cache renderer | 122.8 s | 7199 | 14.949 ms | 0 throughout |

A separate five-minute render-only fixture (4 player models,
phase-2 chicken, 240 eggs, simulation frozen) completed 301.7
seconds with 17759 rendering samples at 14.653 ms mean submission
wall time, 13 draws and 216960 dynamic-upload bytes in the
model/instance pipeline (legacy box draws and the final blit are
additional). Thermal status remained 0. Current-HAL battery readings
were 28.3 to 28.5 C, and the vendor virtual skin estimate was 29.92
to 30.34 C (maximum 30.37 C). PSS samples ranged from 186080 to
203647 KiB and ended at 188029 KiB; they did not show monotonic
growth during this five-minute run, which does not establish leak
freedom.

Headroom reading: 14.653 ms mean submission against a 33.33 ms
budget leaves about 18.68 ms in that one frozen scene. This is
submission wall time, not GPU execution time and not presented-frame
time. The initial fixture recorded an 848.8 ms maximum first-use
submission hitch; a subsequent 21.6-second fixture on the corrected
build passed with 1079 samples, 13.211 ms mean and 77.632 ms maximum
submission time, but driver shader caches were already warm, so that
follow-up does not isolate the benefit of initialization warm-up or
prove cold-start hitch elimination. First-use and startup behavior
remain an acceptance item.

What the headroom can buy: static cached geometry is cheap (one
upload per GL context, one draw per model). Adding a static facade
kit per area (a few hundred to a few thousand triangles, cached) is
well inside the measured budget on submission time alone. What it
cannot buy without measurement: per-frame rebuilt geometry, many
dynamic models, or a second full-screen pass.

Render scaling (`docs/gfx.md`): normal render height capped at 900,
mild thermal pressure lowers it to 720, severe or predicted severe
pressure lowers it to 540 at 30 FPS. A cool minute is required before
each recovery step. A manual Performance preset remains capped at
720. HUD text stays at window resolution.

### 4.2 Dynamic flush budget (host harness, w21)

- Scratch buffer: 8190 `LitVertex` per flush, about 480 KiB (8190
  vertices x 60 bytes; one `LitVertex` is 15 floats, 60 bytes).
- Worst target dynamic flush asserted by the harness: 4 players at
  1500 vertices plus one boss at 1200 plus rain at 192 vertices is
  7392 vertices, inside the 8190-vertex scratch capacity, leaving
  798 vertices of headroom.
- Player model: about 750 vertices growing to about 1500 per player
  in the Sprint B design; 4 players maximum, about 6000 vertices per
  frame worst case.
- Boss model: from 36 vertices (one box) to about 800-1200 vertices
  per boss in the design estimate. One boss at a time.
- Rain: 96 streaks maximum, 192 vertices, 3072-byte maximum upload,
  one `GL_LINES` draw per raining frame, outdoor only.
- Eggs: 240 decorative eggs, one instanced draw from a shared sphere
  mesh, 2880-byte position upload while settling.
- Cache rule: player models are cached by `ActorKey` and only rebuilt
  when the key changes. Walk phase must not be in the key (it is a
  vertex-shader transform), or the cache will rebuild every tick.

Unmeasured here: the 800-1200 vertex boss estimate is a design
figure from `04-sprint-a-plan.md`, not a measurement of the landed
group A/B/C models. Groups A and B assert part counts only. The
actual vertex count of each landed boss model, and of the pedestrian
crowd model, must be recorded at integration by passing the real
models through the w21 counting helper; if any boss exceeds 1200
vertices, the 7392 worst-flush figure must be recomputed.

### 4.3 Unmeasured items (nothing below is a device result)

- GPU execution time: UNAVAILABLE. No GPU timer query backend
  exists. The profiler field is count 0 and null measurements.
  Unavailable metrics are reported as null, never zero.
- Presented-frame time / FPS: no presented-frame backend exists for
  the GLSurfaceView path yet. `frame_callback` is a Java monotonic
  callback-to-callback interval in ns, not display presentation or
  FPS. Perfetto or SurfaceFlinger timing must be verified against
  the actual rendering path before any FPS claim.
- CPU submission time per new area: `cpu_render_submission` is native
  GL draw/submission wall span and may include driver blocking. It is
  not GPU duration or present time. No per-area submission number
  exists for any new scene; the only submission numbers on record are
  the frozen Market counter scene and the render-only fixture in
  section 4.1.
- Live gameplay frame time: no live 4-player combat frame time, no
  district traversal frame time, no rain frame time, no per-area
  P50/P95/P99 on device. Host simulation microbenchmarks in
  `docs/performance.md` Phase 14 (AMD Ryzen 9 5900X, MSVC x64 C++20
  /O2, profiler OFF) are simulation workloads, not render
  measurements: weather state only 200000 updates median 0.5614 ms;
  world four-walker traversal with forced gate every 700 updates,
  100000 updates median 6.3465 ms; cooperative Arena seeded inputs
  with reset every 1200 updates, 60000 updates median 32.2109 ms.
  Host measurements cannot establish a Pixel advantage, a full game
  frame budget, an optimization target, or sustained performance.
- Thermal behaviour over a session: the phone did not naturally enter
  hotter states in the short tests. Thermal reductions and delayed
  recovery were tested with synthetic inputs only. No 30-minute soak
  (PERF-20) has run. The profiler `thermal` field is UNAVAILABLE (no
  thermal backend, not a temperature, not a measured zero state); the
  thermal status 0 quoted in section 4.1 came from the probe's HAL
  readings, not from the profiler thermal field.
- Memory beyond JVM heap: `memory_jvm_heap` is JVM used heap only,
  not native, RSS, GPU, or total application footprint. Native and
  GPU memory for the new static caches are unmeasured; the slot-count
  decision in section 3 must be profiled, not assumed.
- Input latency, TPU inference time: TPU time is UNAVAILABLE (no
  inference engine or integration). Input latency end to end is
  unmeasured; `input_native_packet` covers native packet copy and
  decoding only.
- Per-area visual checks on device: no scene has a device render
  check through the oblique camera, no grayscale check, no
  red-green deficiency check, except the analytic (not rendered)
  contrast figures for the Lake in section 1.8 and the atmosphere
  contrast analysis in w20 (telegraph rings stay untinted; shipped
  night red contrast above 3.5, both-tinted would fall to 1.28).
- Draw-call counts per area: estimated by the method in section 5,
  not measured. No per-area draw log exists yet.
- Cold start / first-use hitch: not proven eliminated (section 4.1).
- PERF checkpoints: PERF-01, 02, 03, 05, 06, 07, 09, 10, 11, 12, 13,
  14, 17, 18, 20 are NOT_STARTED on device. PERF-04 and PERF-08 are
  HOST_ONLY. PERF-15 is BLOCKED_CONTENT_NOT_IMPLEMENTED for 11 of 14
  bosses (status at w21 writing; boss models have since landed in
  w04-w06 but no device run has cleared the block). PERF-16 is a
  synthetic fixture only. PERF-19 is BLOCKED_CONTENT_NOT_IMPLEMENTED.

## 5. Draw-call estimate method

Do not count boxes. Legacy district boxes are submitted through the
vertex stream and batched into flushes bounded by the 8190-vertex
scratch buffer, so one box is not one draw. Count draws the way the
renderer does:

1. Start from the measured fixture baseline: the render-only fixture
   logged 13 draws for the model/instance pipeline, with legacy box
   draws and the final blit additional (`docs/gfx.md`). That 13 is
   the only measured draw count on record, and it covers the frozen
   Market hall fixture only.
2. Add 1 draw per static cached model submitted in the frame.
   `GpuScene::cached()` issues one `glDrawArrays` per model and
   increments the draw counter. One combined model per area is 1
   draw, regardless of its triangle count. Market hall + counter is
   2. The Convergence disc, when unlocked and drawn separately, is
   +1. A vista drawn separately (w16 snippet) is +1 per area; merged
   into the area model it is +0.
3. Add 1 draw per dynamic model batch: each player model, the boss
   model (or its fallback box path), and the pedestrian crowd model
   (one `drawModel` call for the whole crowd). Eggs are 1 instanced
   draw for all 240. Rain is 1 `GL_LINES` draw when raining outdoors.
4. Add legacy district geometry as flushes, not boxes: estimate
   flushes as ceil(total legacy stream vertices / 8190). In practice
   the legacy district path (about 28 district boxes plus up to 16
   detail props plus gates plus walkers, w21 section 6) fits in 1
   flush; record the actual flush count from the profiler output
   rather than assuming it.
5. Add 1 blit draw when the offscreen target is used (render height
   below window height under thermal scaling or the Performance
   preset); 0 when rendering direct.
6. HUD text draws are a separate line. Their count is not recorded in
   any source used here; count them from the profiler output at
   measurement time and keep them out of the scene-draw total so
   before/after comparisons stay like for like.

Worked estimates (ESTIMATE, not measured; verify against the
profiler `draws` counter at the first device run):

| Frame | Static | Dynamic | Other | Estimated draws (excl. HUD) |
| --- | --- | --- | --- | --- |
| Market frozen counter fixture (measured baseline) | hall 1 + counter 1 | 4 players + phase-2 chicken + eggs 1 | legacy + blit additional | 13 logged for model/instance pipeline; legacy and blit additional |
| Canal explore, 1 player, clear, no boss | scene 1 | player 1 | legacy flush 1, blit 0-1 | 3-4 |
| Common, 4 players, boss active, rain, disc unlocked | scene 1 + disc 1 | players 4 + boss 1 + pedestrians 1 | eggs 0, rain 1, legacy flush 1, blit 0-1 | 10-11 |
| Technocopia floor 6, 4 players, research | floor 6, 1 | players 4 | legacy flush 1, blit 0-1 | 6-7 |
| Lake, 1 player, rain | scene 1 | player 1 | rain 1, legacy flush 1, blit 0-1 | 4-5 |

What the estimates show: triangle count does not drive draw count
here, because each area is one cached model. The variables that move
draw count are player count (0-4), boss present or not, pedestrians
present or not, rain on or off, disc unlocked or not, and blit on or
off. A per-area triangle overrun (Market, Canal) is a vertex and
memory concern, not a draw-call concern, until it approaches the
65536 packed-vertex per-model bound, which no landed model does.

## 6. Frame-time measurement procedure for the work PC

This procedure is for the work PC as build host plus the Pixel as
device. The work PC does not render the game; all timing comes from
the Pixel. Installs and device runs need Boss's word each time; this
procedure does not authorize any install, uninstall, or data clear.
Pixel serial on record: 58270DLCQ004Q8. Package:
com.ramentime.controllers. Work-PC staging on record:
C:\Users\muse-build\ramen-workers\integrated\ (integrated build) and
C:\Users\muse-build\ramen-workers\trial\ (trial host build).

### 6.1 Prerequisites (work PC, before any device run)

1. Build the integrated APK on the work PC and record: commit hash,
   APK path, APK SHA-256, `apksigner verify` result, APK size.
   Baseline first: run the same 10 scenes against the current main
   build before any kit lands, so Sprint B has a before and after per
   area. Never compare a run against a baseline from a different
   commit, a different render height, or a different charging state.
2. Confirm the Pixel is on Wi-Fi adb, the controllers app is the
   installed build (not a second app), and no other app holds the
   foreground. Record device model (Pixel 10 Pro XL), Android
   version, driver/OpenGL ES version, render height (900/720/540),
   power and charging state, brightness, ambient conditions, player
   and controller count, weather, RNG seed, battery level.
3. Confirm the probe tooling is the repo copy:
   `tools/gfx-probe.py` (bounded render-only probe) and the in-app
   profiler (PROFILE button, `RamenProfile` logcat JSON). The probe
   script stops its process in `finally`, so it cannot keep
   rendering indefinitely.

### 6.2 gfx-probe usage (render-only fixture runs)

On the work PC (the script's adb path is a Windows path,
`%LOCALAPPDATA%\Android\Sdk\platform-tools\adb.exe`):

```
python tools/gfx-probe.py <serial> <label> [duration-seconds 10..600] [scene 0..10] [mode 0..2]
```

Example (label must be new; existing evidence is never overwritten):

```
python tools/gfx-probe.py 58270DLCQ004Q8 canal-before-01 120 0 2
```

What the script does: force-stops the app, starts it with the
`gfxProbe` diagnostic intent and the requested scene and mode, taps
Continue, records the installed APK SHA-256, streams logcat for the
`RamenFrame`, `RamenTimes`, `RamenGfx`, `RamenThermal`, `RamenProbe`,
and `RamenProfile` tags, samples `dumpsys thermalservice` every 10
seconds (stops at severe thermal status 3 or above), samples
`dumpsys meminfo` periodically, captures SurfaceFlinger latency for
the game layer into `presentation.json`, and writes `frames.json`,
`profile.json`, `thermal.json`, `scene.png`, `memory.txt`, and
`metadata.json` under `docs/evidence/gfx/<label>/`.

Scene-index caution: in the base build, `graphicsProbeScene`
(`native.cpp`) selects fixture scenes, not areas: 0 is the default
path, 2 is the Market hall, 4 is hall plus 4 players, 8 is synthetic
active combat, 10 is hall plus egg scatter. The w21 proposal for one
new diagnostic scene per area (10 scenes) is NOT implemented in the
base build. Until per-area probe scenes land at integration, do not
claim a gfx-probe scene number measures a district. Per-area
measurement before then uses the live-play procedure in section 6.3.

### 6.3 RamenProbe usage (live-play per-area runs)

This is the procedure that produces per-area numbers for the new
scenes. It needs live play on the Pixel, with Boss's hand for
install and play.

1. Launch the game normally (not the probe intent), load Continue,
   and walk to the target area. Keep simulation live; do not freeze
   it, or the run measures a fixture, not play.
2. Tap PROFILE in the action bar to toggle the profiler on and start
   a fresh diagnostic window. Long-press PROFILE resets without
   changing the enabled state. The HUD appends a PROFILE section.
   JSON is emitted with logcat tag `RamenProfile` every 600 eligible
   active callbacks (not every 600 simulation ticks). JVM heap is
   sampled every 120 eligible callbacks. Pause or unfocus excludes
   callback intervals and heap samples. Activity restore disables
   and resets diagnostics; GL surface-only recreation retains them.
3. Warm up 60 seconds in the area, then measure 120 seconds, then
   repeat 3 times per area per condition. Conditions are separate
   runs: player count (1 and 4), weather (Clear and Rain outdoors;
   interiors stay dry), boss active or not, disc unlocked or not for
   the Common. Record weather, boss phase, and player count
   separately for every run; scenario tags are coarse and conditions
   can overlap.
4. Capture logcat on the work PC for the whole run:

```
adb -s 58270DLCQ004Q8 logcat --pid=<pid> -v threadtime -s RamenFrame:I RamenTimes:I RamenGfx:I RamenThermal:I RamenProbe:I RamenProfile:I RamenTime:I AndroidRuntime:E libc:F
```

Get `<pid>` from `adb -s 58270DLCQ004Q8 shell pidof com.ramentime.controllers`.
Also capture, at the start and end of each run:

```
adb -s 58270DLCQ004Q8 shell dumpsys thermalservice
adb -s 58270DLCQ004Q8 shell dumpsys meminfo com.ramentime.controllers
adb -s 58270DLCQ004Q8 shell dumpsys SurfaceFlinger --latency <layer>
```

The game layer name comes from `dumpsys SurfaceFlinger --list`
(the `SurfaceView[com.ramentime.controllers/...](BLAST)` entry).
Take a screenshot per run (`adb exec-out screencap -p`) for the
grayscale and telegraph-readability check.
5. Repeat an equivalent baseline run with diagnostics OFF to quantify
   instrumentation cost. The profiler's periodic copies, sorting,
   and logging add overhead; that overhead must be accounted for,
   not ignored. Never compare charging and discharging runs as
   equivalent.

### 6.4 What to record per area

Per area, per condition, per repeat, record all of these. A run
missing any row is incomplete, not a pass.

- Identity: commit, APK SHA-256, device model, Android version,
  render height, graphics mode, player/controller count, weather,
  boss and phase, disc unlocked or not, RNG seed, battery,
  charging state, brightness, ambient conditions.
- `cpu_render_submission`: mean, median, P95, P99, max, sample
  count. This is submission wall time, not GPU time.
- `frame_callback` intervals: mean, median, P95, P99, max, and the
  count of gaps above 100 ms. This is callback cadence, not FPS.
- Draws per frame (profiler `draws` counter) and dynamic-upload
  bytes per frame. Compare against the section 5 estimates.
- `memory_jvm_heap`: mean and end value, plus PSS from meminfo.
  State explicitly that JVM heap is not total footprint.
- Thermal: Android thermal status (0-3+) at start, end, and max
  during the run; current-HAL battery temperature and vendor virtual
  skin estimate (select current HAL values, not stale cached
  values); render-height step-downs observed (900 to 720 to 540)
  with timestamps; cool-down minutes before any recovery step.
- Worst area: rank areas by P95 `cpu_render_submission` and by P99
  `frame_callback` gap. The worst area is the one with the highest
  P95, not the highest triangle count. Report both rankings; they
  may disagree.
- Readability: telegraph ring and HUD label readable in the run
  screenshot, in grayscale, and under a red-green deficiency
  simulation. Any failure is a P0/P1 fail regardless of timing.
- Errors: any `gl_error` non-zero, any FATAL EXCEPTION, any
  `initialization FAILED` in the log. Any of these fails the run.

Pass and fail for device runs: P50 and P95 at or below 33.33 ms;
investigate P99 above 50 ms; flag gaps above 100 ms. Flag
reproducible P95 +10 percent, P99 +15 percent, memory +10 percent
against the scene's own baseline. Any P0 or P1 fails. Do not infer
FPS from callback cadence or from host checks.

### 6.5 Thermal-notes template (copy per run)

```
Run: <label> / Area: <area> / Condition: <players, weather, boss, disc>
Commit: <hash> / APK SHA-256: <hash> / Render height: <900/720/540>
Charging: <yes/no> / Battery start-end: <% to %> / Brightness: <%>
Ambient: <temp, indoor/outdoor, notes>
Thermal status start / max / end: <0-3+> / <0-3+> / <0-3+>
Battery temp (current HAL) start / max / end: <C> / <C> / <C>
Virtual skin estimate start / max / end: <C> / <C> / <C>
Render-height step-downs: <none, or 900->720 at <elapsed>, 720->540 at <elapsed>>
Cool-down minutes before recovery: <minutes>
cpu_render_submission mean / P50 / P95 / P99 / max: <ms>
frame_callback P95 / P99 / gaps over 100 ms: <ms> / <ms> / <count>
Draws per frame mean / max: <n> / <n>
JVM heap mean / end: <KiB> / <KiB> / PSS end: <KiB>
gl_error non-zero: <count> / FATAL EXCEPTION: <yes/no>
Telegraph readable (colour / grayscale / red-green sim): <yes/no>
Worst moment in run: <timestamp and what happened>
Notes: <anything unusual: hitch on first use, gate-travel stutter, rain onset>
```

## 7. Open decisions and caveats (for the coordinator)

1. Market merge (section 1.1): accept the overrun, drop seams and
   discs (468 triangles), or keep polish separate. Blocks the w21
   harness Market assertion either way.
2. Cache-slot scheme (section 3): swap slot 0 per area, grow slots,
   or one combined model per area. The `material_kit.h` comment and
   the contract disagree; the harness treats it as OPEN.
3. Merged `drawDistrict` dispatch: lake-first ordering interacts
   with every other scene's wiring; Canal/Portland/Southbridge keep
   generic dressing under their snippets while Lake skips it.
   Decide once, centrally.
4. Southbridge `graphicsMode` gate (section 1.7) and Norwich cached
   variant with revision keying (section 1.9): both need a decision
   before landing.
5. Canal inlay overlap at (2.4,-2) (section 1.2) and the Portland
   Union Station duplication (section 1.5): review before landing.
6. Boss vertex counts (groups A and B) and the pedestrian crowd
   model vertex count are unrecorded. Recompute the 7392 worst-flush
   figure at integration with real models.
7. No scene has a device render check. All device items in this
   document are IMPLEMENTED_UNVERIFIED. The per-area probe scenes
   proposed by w21 do not exist in the base build yet.
8. Counts in this document are host `modelTriangleCount` sums. They
   bound static geometry; they do not measure GPU cost, submission
   time, or frame time. A triangle budget pass is not a performance
   pass.
9. The 48 vs 49 canal lock count is still open (no lock count
   anywhere in the Canal scene or its tests). It is a fact-register
   item, not a performance item, but it blocks the Canal
   interpretation panel text, not the triangle count.
