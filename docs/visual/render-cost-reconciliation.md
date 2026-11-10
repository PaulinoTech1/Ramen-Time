# Render-cost reconciliation: synthetic vs real scene models
Coordinator note (2026-11-10): the 'unreconciled' 19172 figure is resolved. 19172 = 19040 (the ten combined scene builders) + 132, the Technocopia props counted twice: b06's lobby 612 already includes the 132 props, and the 19172 sum added them a second time (see c03 prototype notes D11). The correct scene-builder sum is 19040.

Worker g01, 2026-11-10. Prototype: `docs/visual/render-cost-real-model-prototype.cpp`
in this copy. The harness file `tests/render_cost_tests.cpp` was not edited.
All numbers below were measured by compiling and running that single TU
once against the coordinator integrated tree
(`~/workspace/ramen-time-workers/integrated`); no cmake build, no test
suite run. The prototype's own checks passed 27 of 27, exit 0.

## Per-area table (triangles)

Real total = combined scene builder + area vistas + extras. Extras are real
geometry that belongs to the area but lives outside the combined scene
builder. See Composition rules below.

| Area | Scene | Vista | Extras | Real total | Cap | Synthetic | Real minus synthetic |
|---|---|---|---|---|---|---|---|
| Market | 1776 | 276 | 3768 | 5820 | 3300 | 2496 | +3324 |
| Canal District | 3368 | 0 | 0 | 3368 | 3900 | 3000 | +368 |
| Kelley Square | 2576 | 0 | 0 | 2576 | 3800 | 3000 | -424 |
| Worcester Common | 3072 | 468 | 0 | 3540 | 4100 | 3192 | +348 |
| Portland Street | 2136 | 0 | 0 | 2136 | 3000 | 2400 | -264 |
| Technocopia lobby | 612 | 0 | 0 | 612 | 2100 | 1692 | -1080 |
| Technocopia floor 6 | 1472 | 0 | 0 | 1472 | 3000 | 2400 | -928 |
| Southbridge Street | 1108 | 0 | 252 | 1360 | 3000 | 2400 | -1040 |
| Norwich Street | 1800 | 120 | 0 | 1920 | 2000 | 1608 | +312 |
| Quinsigamond Lake | 1120 | 0 | 0 | 1120 | 2300 | 1800 | -680 |
| TOTAL | 19040 | 864 | 4020 | 23924 | 30500 (caps sum) | 23988 | -64 |

Cross-area budget is 25000. Real total 23924 passes it with 1076 headroom.
With the gated Common Convergence disc unlocked (264), the total would be
24188, still under, with 812 headroom.

## Component breakdown (measured)

- Market: shell 1296 + w07 counter props 480 + interior 456 + hall 684
  (dry) + counter 540 + polish 2088 + Green Hill vista 276 = 5820.
  Hall stack (hall + shell + polish) = 4068.
- Canal: facades 2520 + pressure house 316 + broth lab 176 + micro-props
  356 = 3368.
- Kelley: peanut 472 + shopfronts 1888 + three-decker 216 = 2576.
- Common: fountain + City Hall 1068 + paths/monuments/trees 2004 = 3072,
  + vistas 468 (Bancroft 108 + Mechanics Hall 96 + Elm Park 264) = 3540.
  Convergence disc 264 is gated and excluded.
- Portland: Printers Building 1656 + Union Station vista 180 + dressing
  300 = 2136.
- Technocopia lobby: shell 480 + 5 props 132 = 612. Floor 6: shell 552 +
  stations 920 (high detail) = 1472; low-detail floor 6 total is 852.
- Southbridge: facades + chimneyworks + parapet 1108 + lunch car 252 =
  1360. The lunch car is a separate builder; `buildSouthbridgeScene`
  omits it.
- Norwich: 1800 with the film stand, 1764 without; + AAS vista 120 =
  1920.
- Lake: water 168 + bank 700 + brine 252 = 1120; the wet variant is also
  1120.
- All five vistas total 864. All ten combined scene builders alone total
  19040. Material-kit area totals (measured, `buildAreaKitModel`): Market
  1884, Canal 1784, Kelley 1508, Common 1504, Portland 2076, lobby 512,
  floor 6 512, Southbridge 1372, Norwich 888, Lake 612; total 12652,
  confirming the harness assertion.

## Every place synthetic and real disagree

All ten areas disagree. None matches. The aggregate is a coincidence:
real 23924 vs synthetic 23988 differ by only 64, but the per-area errors
cancel (positive deltas sum to +4352, negative deltas to -4416).

- Market +3324. Largest error, and the only area over its cap. The
  synthetic 2496 is below even the shell + polish alone (3384). Cause:
  the synthetic figure counts none of the four stacked Market layers
  (old hall, new shell, polish, interior) and no vista.
- Canal +368. Synthetic 3000 understates the real 3368. See the Canal
  note below on which comparison is actually tight.
- Kelley -424. Synthetic 3000 overstates the real 2576; the peanut
  (472 vs its 1500 slot) is the lightest sub-model.
- Common +348. Synthetic 3192 understates the real 3540; it omits the
  468 of vistas (the scene alone, 3072, is below the synthetic figure).
- Portland -264. Synthetic 2400 overstates the real 2136.
- Technocopia lobby -1080. Synthetic 1692 is nearly 3x the real 612;
  the lobby shell (480) and its 5 props (132) are both far under their
  slots (1800 and 300).
- Technocopia floor 6 -928. Synthetic 2400 overstates the real 1472
  (high detail). Low detail would be 852, a -1548 error.
- Southbridge -1040. Synthetic 2400 overstates the real 1360 even
  after adding the lunch car (252) that the scene builder omits.
- Norwich +312. Synthetic 1608 understates the real 1920; it omits the
  120 AAS vista and is below the scene alone (1800).
- Lake -680. Synthetic 1800 overstates the real 1120.

## Cap breaches

- Market: real 5820 breaks the 3300 area cap, and the hall stack 4068
  breaks the 2500 hall-shell slot budget. ACCEPTED OVERRUN, recorded
  not failed, per the task brief. Detail: no wiring of the three hall
  layers fits 2500. Hall + shell + polish = 4068 (over by 1568). Shell +
  polish with the old hall retired = 3384 (over by 884). Hall + polish
  with the shell retired = 2772 (over by 272). Shell alone (1296) and
  polish alone (2088) each fit. The polish kit comment anticipates this:
  merging the whole polish model into the hall passes 2500 only if the
  hall stays under about 400 triangles; the hall is 684. The 2500 slot
  budget cannot hold the stack as built in any combination, so the
  coordinator must either raise or split the slot, or formally accept
  the overrun. The Market area total is likewise wiring-dependent: the
  minimal wired Market (shell 1296 + w07 props 480 + counter 540 +
  vista 276 = 2592) fits 3300, but adding polish (2088) breaks it
  (4680), and adding the interior (456) as well reaches 5136, before
  the old hall is even counted. The prototype's 5820 double-counts the
  hall on purpose (old hall + new shell + polish) because no wiring
  decision exists yet; the layer breakdown above is what the
  coordinator needs to pick from.
- Canal: 3368 vs the 3900 area cap passes with 532 headroom. Correction
  to the brief: "Canal 3368/3500 is tight" mixes levels. The 3500 figure
  is the industrial-facades slot budget, and the facades sub-model
  alone is 2520 (980 headroom, not tight). The genuinely tight Canal
  margin is the micro-props: 356 vs their 400 slot budget, 44 headroom.
  The whole scene vs the facades slot (3368 vs 3500, 132 headroom) is
  not a contract comparison.
- No other area breaks its cap. Tightest non-Market margins: Norwich
  1920 vs 2000 (80 headroom, and 36 of that is the optional film
  stand), then Canal micro-props (44, slot level), then Common 3540
  vs 4100 (560 headroom).

## Unreconciled figure: the brief's 19172

The brief states the real scene models sum to 19172. That does not
reproduce from the integrated tree as measured. The ten combined scene
builders alone sum to 19040, which is 132 less. No clean combination of
the measured components gives 19172 (scene builders + lunch car = 19292;
+ vistas = 19904; + polish = 21128; + disc = 19304). The 132 gap is
unexplained; it may come from an earlier tree state or a different
composition, and I did not invent an explanation. The coordinator
should say which composition 19172 was. The measured headline total
under this prototype's stated composition rules is 23924.

## Other accounting notes

- Three accountings, three totals: synthetic 23988, real 23924, kit
  12652. The kit is not a scene total: it is a reusable-primitive kit
  whose per-area models are a different, smaller selection (for
  example the kit gives Technocopia lobby and floor 6 the identical
  figure 512, and its Portland 2076 is close to the real 2136 while
  its Market 1884 is nowhere near the real 5820). The kit total must
  never be compared against the scene caps as if it were the scene.
- The synthetic section also asserts things the real models cannot:
  the counting helper on over-budget models, the scratch-capacity
  probes (227 vs 228 boxes), and the per-model vertex targets. Real
  models are fixed numbers; they cannot exercise the failure paths.
- Double-counting risks the harness must avoid when it switches: the
  Market hall (old hall vs new shell vs polish), the Southbridge lunch
  car (kit `buildLunchCar` 144 vs scene `buildSouthbridgeLunchCar`
  252 vs omission from `buildSouthbridgeScene`), the Common
  Convergence disc (kit 264 vs scene disc 264, same model, gated),
  and Union Station (one canonical vista owned by the Portland scene;
  `vistas.h` deliberately excludes it).

## Recommendation: assert both

- Keep the synthetic section as the counting-helper and contract-table
  unit test. It tests `checkSceneModelBudget` logic, the slot and area
  tables, the cap-sum arithmetic (30500 vs the 25000 total), the frame
  budget math, and the failure paths. Delete it and that coverage has
  no replacement, because real models cannot be built over budget on
  demand.
- Add a real-model section built from this prototype: per-area real
  totals against the same caps, using the composition rules stated in
  the prototype header, with the Market hall-stack overrun recorded as
  an accepted overrun (warn, not fail) and every other breach a hard
  failure. The prototype already implements this shape and passes.
- Do not switch to real-only, and do not stay synthetic-only. Real-only
  loses the helper-logic coverage; synthetic-only keeps asserting
  numbers that are wrong in all ten areas.
- Before landing the real-model section, the coordinator must settle
  two wiring decisions, because they move the asserted numbers by
  thousands, not by rounding: (1) Market hall wiring: which of the old
  hall (684), the new shell (1296), and the polish (2088) land in the
  hall slot, and whether the 2500 slot budget is raised, split, or
  formally overrun; (2) Southbridge lunch car: confirm the 252-triangle
  scene car (not the 144-triangle kit car) counts against the area,
  and either include it in `buildSouthbridgeScene` or assert it
  alongside, as this prototype does. Also confirm which composition
  the 19172 figure was, and whether the Norwich film stand (36) and
  the Common disc (264, gated) belong in the asserted totals.
