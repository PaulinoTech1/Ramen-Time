# Anime Worcester Stage G: Visual QA Report

Stage G audited everything Stages B through F shipped, using host-side
evidence only. No device was available for this stage; nothing here claims
device verification. The executable checks live in the gate suite
`tests/anime_qa_tests.cpp` (ctest `anime_qa`, 3499 checks). This report is
the human-readable record of what those checks prove, what the renders show,
and what is still owed.

Gate at ship: 204/204 suites, HOST_BENCH_CHECKSUM=2629 held. NDK
-fsyntax-only on PS5Killer clean (CLANG_EXIT=0, negative control failed as
expected). No gameplay, save, canon, JNI, or shader change. No outline. No
re-baseline.

## 1. Dispatcher coverage: PASS

Every Stage B-F builder is reached by a production code path in
`app/src/main/cpp/native.cpp` (GLES path; `vk_game.cpp`, the parked Vulkan
path, contains no builder calls). Traced call sites:

- Players: `buildPlayerModel` at lines 197 (low-detail) and 201 (cached
  path, built from actorBase). The dispatcher and the render cache cannot
  disagree: `gfx.h` `cached()` passes `usesAnimeFigure()` as the layout flag
  to `actorPartTag`, which tags part 11 (hair) only for anime figures.
- Golden Chicken: `buildChickenModel` at lines 410 (entrance cinematic),
  1130 (fight), and 1221 (graphics probe fixture, phase 2).
- NPCs: `buildNpcModel` at line 467 (walk-up speakers via `walkupLook`),
  721-723 (roster + couple partner), 727 (Southbridge), 737 (Market
  regular), 739 (Market cook).
- Regionals/pigs: lines 890-899 (groups A/B) and 900-906 (group C).
- Susano: line 907 (`buildSusanoModel`, gated by `susanoModelValid`, falls
  through to the generic box at line 908 when invalid).
- Market: line 280 (counter merge), line 289 (merged static: scene +
  polish), line 437 (low-detail merge), lines 293/308 (hall, cached +
  direct).

Dead-builder audit: every `buildAnime*` / `buildLegacy*` builder has at
least two references outside its definition (dispatcher + tests). No dead
builders. `buildSusanoModel` has exactly one production call site.

Deliberate non-coverage, recorded not fixed:

- Pedestrians (`buildPedestrianCrowdModel`, line 744) use their own builder,
  not the anime NPC path. Out of F3 scope by design.
- Farewell box art (lines 1135-1141) draws raw boxes, not via
  `buildChickenModel`. Stage C deliberately left it untouched.

## 2. Distinctness at game distance: PASS

Silhouette symmetric-difference fractions, measured by rasterizing each
figure's dispatched model at near (64x96) and far (24x36) grids, front and
oblique views, normalized to a union frame. All pairs are nonzero at all
views and resolutions. Thresholds in the gate are set BELOW the measured
minima as regression tripwires, not as perceptual claims.

| Class | Closest pair | Minimum separation | Gate threshold |
|---|---|---|---|
| 12 players | Noor vs Ciel, oblique far | 0.017 | > 0.01 |
| Golden phases | Phase 1 vs Phase 2 | 0.286 | > 0.15 |
| 17 seals + pigs | Chashu vs Truffle, front near | 0.186 | > 0.10 |
| Susano stages | Stage 1 vs Stage 5 | 0.051 | > 0.025 |

Player mean separation is 0.19-0.22. The closest player pairs share a
silhouette variant (variants: June/Sol/Nori/Reed standard, Theo/Noor/Ciel
tall, Pax/Lou broad, Wren/Ember/Inez compact) and differ by about 2% of
silhouette at far resolution via headwear, hair, and back-item edges; in
game, identity also rides on color and the number markers. NPC distinctness
is not required: F3 deliberately shares one Hair silhouette across looks,
with identity via hair color and look.

## 3. Budget audit: PASS

Recomputed from the builders across swept states (expressions, charge,
poison, revive, dodge, health bar). No figure exceeds its decided budget.

Players (budget 5000): worst is June at 4992 vertices (Hurt expression,
max-part construction: charging + 3 poison doses + revive + dodge + health
bar). That is an 8-vertex margin: a watch item, not a defect. Any future
addition to June's figure must re-check this pin first.

Golden Chicken (budget 4000): Phase 1 3756, Phase 2 3888, Phase 3 3312
(worst-case totals).

Regionals and pigs (budget 4000): Kettle 3054, Census 2238, Glassbeak 1578,
Rail 1986, Brine 3258, Chalk 2046, Lattice 1674, Blizzard 2550, Orchard
2370, Chimney 2334, Bellringer 2418, Archivist 1344, Broker 1524, Lantern
2232, Chashu 2172, Tonkotsu 1968, Truffle 2304.

Susano (budget 4000): stages 3732 / 3972 / 3804 / 3684 / 3960. Stage 2 is
28 vertices under budget: a watch item alongside June.

NPCs: worst 3876 vertices (roster look). Record only: no NPC budget was
decided, and none is invented here.

Market scene models (pins): scene 2278 triangles / 134 parts (< 2500),
props 696 / 26 (< 800), interior 826 / 39 (<= 900), polish 2408 / 134
(<= 2500), merged static 4686 triangles / 14058 vertices (< 65536), hall
1174 triangles / 62 parts (<= 2500). All match the F6 pins.

## 4. Fallback audit: PASS

Every validator was tested against corruption shapes (empty model, empty
part, NaN vertex, part-count violation, below-floor shift, over-height
stretch), not just happy paths. Every dispatcher was forced invalid via a
NaN position and returned the verbatim legacy model (geometry and color
identical under a NaN-aware compare). Susano under NaN fails
`susanoModelValid`, and native.cpp draws the generic box. No dispatcher
returns a blank or partial model.

Stage G closed a real gap in this audit: `animeFigureValid` (players) and
`npcFigureValid` (NPCs) had no floor check, while every boss validator
(Golden phases, all three regional groups, Susano) rejects models with
`minY < -0.01`. The dodge-shoe defect below proved a player builder could
emit below-floor geometry that the validator would have accepted. Both
validators now carry the identical floor check, with regression assertions
in the suite. Legitimate builds are unaffected: player and NPC legs stay
grounded in every state (bob and crouch never move the legs), so dispatched
minY is exactly 0.

## 5. Host renders: PASS with one deferred finding

Renders: `docs/art/qa/` (134 individual renders + 3 contact sheets, indexed
in `docs/art/qa/INDEX.md`). Software rasterizer, flat part colors, 3-band
toon shading, from the dispatched builders. Every figure was inspected for
floating parts, below-floor geometry, and inside-out or missing pieces.

Per-figure verdicts:

- All 12 players: PASS. Faces, hair, headwear, back items attached and
  distinct. The held egg and number markers are legacy-identical (see the
  index); they are not defects.
- Golden phases 1-3: PASS. Distinct sculpts, coherent from front and
  quarter views.
- All 14 seals + 3 pigs: PASS, except the Bellringer note below. The
  Archivist's floating red seal, the Broker's ticker tape and desk, the
  Lattice's front screen, and the Chalk Comb's frame, ruler, and ruled
  lines are all verbatim legacy parts, kept deliberately by Stage F.
- Susano stages 1-5: PASS. The stage quartet (parts 16-19) reads as
  designed: crown bars at stage 3, standing stones at stage 4, all grounded
  or crown-like, none below the floor.
- All 54 NPC looks: PASS. Authored facings, legacy-matching cane placement,
  coherent figures. Ben and roster NPC 6 face sideways by design.
- Market: PASS. Stalls read (awnings, valances, sign panels, arches,
  lanterns), polish and interior dressing attach to the hall frame, props
  sit on the counter merge. The hall is open-roofed (floor slab, low walls,
  beam frame); the hanging lanterns attach to the beams, confirmed by part
  bounds (no ceiling plane exists to pierce).

## 6. Defects found, fixed, and deferred

G-D1, FIXED (Stage G batch 1): in the dodge state, the anime legs dipped to
minY -0.04 in all 12 slots; legacy stays at 0. Root cause: `animeLegMesh`
applied the dodge `legDrop` to the shoe ellipsoid center, while the legacy
foot never takes the drop (thigh and shin only). Fix: the shoe center is
`0.04 * bodyY` regardless of `legDrop`, matching the legacy foot contract;
idle geometry unchanged. Regression coverage: dispatcher-level floor pins
for every slot and state, plus the validator floor check in G-H1.

G-H1, FIXED (Stage G batch 2): `animeFigureValid` and `npcFigureValid`
lacked the floor check every boss validator has. Added
`minY < -0.01` rejection to both, with suite assertions. This is the
architectural backstop for the G-D1 defect class: a future builder
regression that dips below the floor now falls back to legacy instead of
rendering broken.

G-D2, DEFERRED (needs Boss): the Bellringer's bronze bell is fully hidden
inside the stone tower. Part bounds prove it: the tower spans x +/-0.55,
y 0-3.40; the bell spans x +/-0.45, y 2.35-2.85, entirely within the tower
footprint, as does the clapper. The positions are verbatim legacy, so the
bell was hidden before Stage F too; Stage F sculpted a bell nobody can see.
Fixing it means redesigning the tower (open belfry, bell mounted proud of
the tower face, or a narrower tower), which is an art-direction call, not a
QA patch. The figure still reads as a tower with a chick and resonance
rings, so this blocks nothing. Awaiting Boss's direction.

Deliberate non-fixes (with reasons): farewell box art (Stage C decision);
pedestrian builder (out of F3 scope); held egg and number markers
(legacy-identical); NPC baked facings (legacy-identical); Archivist seal,
Broker ticker/desk, Lattice screen, Chalk frame/lines (verbatim legacy
parts); Susano crown bars and standing stones (deliberate sculpted parts);
June 8-vertex and Susano stage 2 28-vertex margins (watch items, inside
budget).

## 7. Device evidence still owed

None of the above is device verification. Still owed, after a correct build
reaches the Pixel:

- Stage B: June front/back/side, expressions, movement, distance read,
  fallback, frame metrics.
- Stage C: Golden Phase 1 views, in-fight distance read, phase-transition
  read, entrance cinematic, telegraph visibility, frame metrics.
- Stage D: Market first camera view, exploration views, interior views,
  frame metrics.
- Stage E: idle breathing visible idle-only, legs planted, none while
  moving, charging, dodging, or under reduced motion.
- Stage F: all 12 players, all NPCs, Golden phases 2/3, all 17
  regionals/pigs, all 5 Susano stages, Market pinned models, frame metrics.
- Stage G: dodge-state floor behavior on device (G-D1 fix read); Bellringer
  bell visibility on device (expected hidden, same as host, until G-D2 is
  redesigned); full-cast frame metrics against the 30 FPS floor.
- The full FEEL_ALIVE_DEVICE_CHECKLIST (D1-D26 + F1-F40) against a build at
  or after current main.
