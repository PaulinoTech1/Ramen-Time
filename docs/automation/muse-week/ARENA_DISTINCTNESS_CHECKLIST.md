# Arena Distinctness Checklist (Phase 2)

"Feel different," defined measurably BEFORE implementation. Each arena scores 0/1 per item. Target: >= 4/5 for every arena. Verification methods are stated per item; host renders are geometry proofs only (and scene dressing has no host render path: `native.cpp` is never host-compiled, so dressing is verified by code inspection + device evidence owed).

## Items and scoring rules

1. **Layout (0/1):** the arena has a distinct spatial arrangement of floor treatment + edge dressing, verifiable by comparing the box coordinates in `drawArenaDressing` (no two arenas share the same arrangement). Dressing props are VISUAL ONLY (no collision): layout here means the visible spatial arrangement, not movement blocking. Collision-adding obstacles are explicitly out of this milestone (they need a fairness pass: props must never block a dodge).
2. **Hazards / interactive elements (0/1):** at least one fight-visible interactive element beyond the boss model whose drawn state changes with the fight: drawn danger zones, trial plates, ventable panels, or equivalent. The drawn element MUST read the same sim fields `danger()` reads (picture == damage); a decorative element does not score. 2b LANDED: all 19 arenas score 1. Zone drawing reads the sim's own fields via per-boss `visibleZones()` (Bellringer/Truffle keep their bespoke drawing); drawn state changes with the fight (zones appear at Telegraph, track moving sweeps/chains, hide resolved mechanics: vented panels, settled debts).
3. **Visual identity (0/1):** distinct district dressing theme (floor + edge props + backdrop treatment) from the existing box/material vocabulary, evocative of the registry district/`arenaId`; no two arenas share the same theme. Verified by inspection against the registry district.
4. **Telegraph identity (0/1):** per-boss telegraph shape vocabulary: the drawn danger zones differ by SHAPE between bosses (rings vs lanes vs squares vs crosses vs beams), never hue alone, and the telegraph-vs-execute distinction (1 marker vs 2) is preserved in every shape. 2b LANDED: all 19 arenas score 1. Zone shape vocabulary: circles, bars (X/Z), segments, cones, wedges, safe squares/dashes; no two bosses share the same zone-shape set; telegraph-vs-execute stays 1-vs-2 (generic stateRings plus the inner zone ring on execute). The generic 1-ring/2-ring vocabulary alone does NOT score.
5. **Audio (0/1):** arena-scoped audio cue. Scores 0 for ALL arenas: no arena-scoped audio hook exists. The only fight sound path is the global cluck event bit (65536) mapped to `CuePlayer.playCluck()` in Java, with no per-boss or per-arena channel. Adding one needs JNI/Java work out of this milestone's scope; no hook is invented here. Recorded, not faked.

## Staging

- Push 2a (dressing + rematch model + this checklist): items 1 and 3 score for all arenas; item 2 scores for Truffle and Bellringer only; item 4 scores for none (generic rings remain); item 5 scores 0 everywhere. Expected: 2/5 (4/5 for Truffle/Bellringer).
- Push 2b (sim zone helpers + zone drawing + contract tests): items 2 and 4 score for all arenas. LANDED: 4/5 everywhere (audio 0 with reason). Verified by the `arena_zone` contract suite (1,957,116 checks): `danger()` inside the drawn zones at every impact tick (grid-sampled), a warning before impact in every cycle, all attacks observed step-driven (15 regional bosses + Susano stage 1; Golden by direct placement for all 15 zoned attacks). The suite caught one real helper bug pre-push (Lattice chain joints at -2/0/+2, not 0/+2/+4). Documented overstatements (fair direction): Lattice ToleranceStack union for the 2-of-3 overlap rule; Kettle pre-burst bounding disc (burstDir is set at the burst tick); Blizzard 40-long segment for the infinite shear line. Inverted attacks draw SAFE zones (Chimney flue, Rail corridors at telegraph-time TARGET positions, Tonkotsu weak wedge).

## Per-arena plan (registry district / arenaId -> dressing theme + zone shapes)

| Arena | District / arenaId | Dressing theme (2a) | Zone shapes (2b, from sim fields) |
|---|---|---|---|
| Kettle Warden | Canal District / canal_pressure_house | Iron plates + brick stack + pipe + canal strip | Squares (panels) + cone (vacuum) + circle (vessel) |
| Census Hen | Downtown Worcester / downtown_ledger_office | Ledger grid + filing cabinets + desk | Circle (audit) + circle (debt) + bars (tape lines) |
| Glassbeak | Worcester Common / common_glass_garden | Glass panes + shard columns | Bar (sweep line) + diamonds (prisms) + circles (shards) |
| Rail Conductor | Union Station / union_station_platform | Platform stripes + safety line + clock + bench | Lane bars + corridor bars + circle (strike) |
| Brine Matriarch | Quinsigamond Lake / lake_shallows | Water sheet + sand bars + reeds + dock | Bar (sweep) + circle (pool) + circles (islands) |
| Chalk Comb | Clark University / clark_geometry_hall | Chalk grid + triangle + chalkboard | Segment (shortcut) + circle (loop) + circles (steps) |
| Lattice Bantam | Worcester Polytechnic Institute / wpi_machine_shop | Steel plates + machine frame | Bar (beam) + circles (chain joints) + overlap zones |
| Blizzard Broody | Elm Park / elm_park_snowfield | Snow sheet + ice + snow trees | Circles (snowpack) + pursuit path + bar (shear) |
| Orchard Hen | Green Hill Park / green_hill_orchard | Grass + soil rows + fruit trees + fence | Circles (roots/harvest/seeds) |
| Chimney Rooster | Vernon Hill / vernon_hill_chimneyworks | Soot plates + chimney stacks | Circles (soot/draft) + bar (flue) |
| Bellringer | College of the Holy Cross / holy_cross_bell_tower | Stone tiles + bell tower + columns | Ring / ring+cross / double-ring+square (exists) |
| Archivist Chick | Downtown library district / downtown_library_stacks | Wood strips + book stacks + shelves | Circle (footsteps) + rect (note) + circle (edition) |
| Broth Broker | Shrewsbury Street / shrewsbury_trading_floor | Trading tiles + ticker + board | Circle (margin) + rect (halt) + circle (crisis) |
| Lantern Fowl | Lincoln Square / lincoln_square_lantern_house | Warm stone + glow discs + lantern posts | Circles (judgment/path/illumination) |
| Golden rematch | Worcester Public Market / market_arena | Market floor + stalls + awnings | Golden rings + dive lane (from Golden fields) |
| Chashu Emperor | Shrewsbury Street / shrewsbury_pork_house | Pork-house tiles + pit + spit frame | Circle (impact) + bar (render) + circle (roast) |
| Tonkotsu Titan | Underground ramen laboratory / underground_broth_lab | Lab tiles + vat circle + pipes | Rect (cage) + circle (tension) + circle (emulsion) |
| Truffle Tyrant | Wealthy district / luxury_truffle_house | Carpet + gold trim + columns | Plates + aroma rings (exists) |
| Susano Chicken | Hidden arena / susano_arena | Dark stone + bone-line motif + broken pillars | Per-stage zone set (from Susano fields) |

Notes: Broker and Chashu share a district (Shrewsbury Street) but have different arenaIds and MUST differ in theme (trading floor vs pork house) and zone shapes. The Golden rematch uses the market vocabulary (the opening fight's hall) reduced to floor + stalls; the full `drawMarketHall` is not reused (it draws the counter scene). G5 CORRECTION (verified 2026-11-14 night): `drawRegionalFight`'s own boss bar divides by `bossMaxHealth()` (correct), BUT the model builders in `gameplay/models.h` still divide their in-model bar by a hardcoded 600 (`targetHealth/600.f`), so G5 remains open for the opening fight at high player counts. The rematch branch in this milestone passes `showHealthBar=false` to the model builder (the fight's own correct bar is drawn separately), sidestepping the overflow without touching the model builders. The /600 bar itself stays queued backlog (G5/G6/G8, owned by a later worker per the all-night directive), not this milestone.

## Bounds (restated)

No map expansion beyond arena bounds; boss/area canon identities kept; no new graphics API; no shader change; dressing is static (no pulsing, per Feel Alive A21); voice mirror rule if any display text changes (no text changes in this phase); no perf/feel claims without device measurement.

## Device evidence owed (all 19)

One device screenshot per arena showing its dressing + (after 2b) its zones; the rematch showing the Golden model instead of the generic box; frame metrics before/after (dressing adds boxes per frame; the 60 FPS target is unmeasured).
