# Arena + Boss Combat Audit (Phase 0)

Date: 2026-11-14 (evening, EST). Base: main `a7004b78` (TPU Milestone 1, gate 215/215, checksum 2629).
Directive: Boss 2026-11-14 ~21:38 EST: no egg trap in any boss arena, all arenas feel different, every boss has effective attacks and can kill players, none too easy.
Probe: `~/workspace/arena_audit_probe.cpp` (scratch, not in repo), 174 deterministic host runs. Log: `~/workspace/arena-audit-probe.log`.

## Method and caveats (read before the numbers)

- Bots are NOT human players. A bot outcome proves only what the mechanics allow under that policy. No human-feel claim is made from host numbers; device evidence is owed for feel.
- Policies: `passive` (stand at session spawn, throw on cooldown, never move/dodge/collect); `restock` (throw; walk to own spawn pad at inventory <= 4, return at >= 7); `dodger` (restock + dodge directly away from the boss when telegraph timer <= 12); `starvedPad` (0 eggs, walk to own pad, stand); `starvedPile` (0 eggs, stand at supply pile 4, no input); `starvedPileCollect` (same + collect held). Default level-1 builds, default soy, fixed seeds. Caps: 36000 ticks (10 min) for lethality runs, 3600 (60 s) for starved runs.
- KNOWN PROBE FLAW, dodge timing: the `dodger` policy dodges at telegraph timer <= 12, but impact ticks fall 30-60 ticks into Execute, long after the ~11-tick dodge (dodgeTime 0.18s/0.25s, cooldown 0.55-0.65s, `arena.h:158`) expires. The encounter DOES skip evading players (`boss_encounter.h:163`), so a correctly timed dodge avoids damage; this probe's dodge timing is wrong, which is why dodger == restock in nearly every row. Do NOT conclude "dodging does not work." Phase 3 measurement must use an impact-timed dodge and/or a perpendicular-strafe policy to prove avoidability before any damage increase ships.
- Revives are NOT modeled: probe bots never revive. A real party with revives survives longer than the defeat times below, so passive defeat times are LOWER bounds on stall time with revives.
- Damage attribution: per-attack damage is sampled from health deltas keyed by the boss's current attack ordinal at step time. Enum order matches registry order for every regional boss (verified by reading each `damage()` against `boss_registry.h`).
- The opening Golden's `telemetry.damageDealt` stays 0 in Arena runs (the Arena damage path never increments it; only the encounter path does). Telemetry gap, not a gameplay finding.

## 1. Egg mechanics (traced, current main)

Two pickup rules share one function (`arena.h:181`):

| | Opening fight (`Arena(true)`) | All 18 regional fights (`Arena(false)`) |
|---|---|---|
| Refill location | Any of 12 supply piles, radius 1.25 (`nearSupply`) | ONLY the player's OWN spawn pad, radius 1.0 (`pad(i)`, `padZ(i)`) |
| Input | Requires `collect` (PICK UP EGGS button / Collect key) | Automatic, no input |
| Grant | +3 eggs (+pickupBonus) | +1 egg |
| Cooldown | 15-tick `refillTicks` | 1 s `pickupCooldown` |
| Cap | 24 | 8 |
| Start inventory | 12 | 12 |
| Movement clamp | x +/-10.5, z [-4.5, 5] | x +/-7, z [-4.5, 5] |

Eggs are spent on throws (1 per throw, 2 for a full-charge `pressureDouble` build). Charging requires inventory > 0 unless `domainActive`. Revived players get `inventory = max(6, inventory)` via the Arena revive block, which runs in regional fights. Pickup is skipped for disconnected, downed, and stunned players. Supply piles are static positions; nothing spawns or despawns mid-fight. There is no other egg source inside any arena.

Spawn vs pad mismatch: `startRegionalFight` (`session.h:1300`) spawns players at x -1.5..1.5, z 3.0..0.0, NOT on their pads (slot 0 spawns (-1.5, 3.0); its pad is (-4.5, 3.5), ~3.04 units away).

## 2. The egg trap: CONFIRMED, mechanism fully characterized

Five cooperating mechanisms, all verified in code and by probe:

- **M1, visual decoy (all 19 regional fights):** `drawRegionalFight` draws all 12 egg piles, but in regional fights the piles refill NOTHING (`nearSupply` is unused when `combat=false`). Piles 0-3 sit exactly on pads 0-3; piles 4-7 are at x +/-5, z 0/-3 (no pads there); piles 8-11 are at x +/-9.2, OUTSIDE the +/-7 movement clamp (unreachable decoration). Probe: `starvedPile` and `starvedPileCollect` recorded **0 pickups in all 19 regional fights**, including while holding collect.
- **M2, invisible pads:** pads 4-11 have no pile on them and NO pad strips are drawn in regional fights (strips are drawn only in the opening fight and the tutorial). Nothing in the fight HUD or guide text names the pads. The only working refill spot is invisible for 8 of 12 slots.
- **M3, trickle pacing:** +1 egg/s, cap 8. Even a player who knows the pad refills slowly; every measured run hit inventory 0 at some point (`minInv=0` in all 174 runs). Sustained solo DPS is egg-limited at ~10 damage/egg.
- **M4, no exit:** during a regional fight there is NO restart (the RESTART FIGHT button is hidden for regionals, `GameActivity.java:731`), NO leave/retreat (retreat is exploration-only), and NO voluntary exit. The only exits are victory or wipe (all players down simultaneously). A party that cannot damage the boss and cannot be killed is soft-locked until force-quit.
- **M5, slow-kill stall:** four bosses failed to kill a stationary, starved player standing at pile 4 within the 60 s starved cap: Census (70 damage), Chimney (98), Broker (30), Truffle (90). With revives, the stall extends further. M1+M2+M4+M5 together are exactly the reported trap: "trapped because you couldn't pick up eggs."

What is NOT broken: pads DO refill when stood on (`starvedPad`: first pickup at tick 30 in every regional fight, 8 pickups by tick 602); all 12 pads refill independently at 12 players (96 pickups by tick 602, first pickup tick 1); disconnect/reconnect does not latch (Kettle disconnect run: victory in 36.8 s vs 31.8 s undisconnected, refill works after reconnect). The opening fight has no pile trap (piles refill with collect: first pickup tick 0), but a player who never presses collect starves even standing on a pile (0 pickups, `starvedPile` opening run).

### Per-arena egg table (probe-measured)

| Arena | Pad refill (first pickup) | Pile refill | Starved-at-pile outcome |
|---|---|---|---|
| All 14 seals + 3 pigs + rematch + Susano (18 regional) | Yes, tick 30 | None (0 pickups, with and without collect) | Defeat by boss, except Census/Chimney/Broker/Truffle: alive at 60 s cap (stall) |
| Golden opening | n/a (piles refill, collect required) | Yes with collect (tick 0); none without | Defeat in 7.0 s (boss kills fast; no stall) |

## 3. Arena survey: all 18 regional arenas are the same void

`drawRegionalFight` (`native.cpp`) draws: egg scatter, egg piles, players with health bars, the boss model, telegraph/execute rings (1 ring telegraph, 2 rings execute, shape-distinct), a boss health bar, Truffle trial plates + aroma cloud, and Bellringer danger zones. It draws NO arena environment: no floor, walls, district scene, or dressing. The frame function draws one generic wide dark floor slab and backdrop wall for every fight. Consequences, verified on current main:

- **Layout/geometry:** identical for all 18 (same +/-7 x [-4.5, 5] clamp, no obstacles, no platforms, no per-arena geometry). The Golden rematch sets `wideArena=true` but the renderer does not distinguish it.
- **Hazards/interactive elements:** none shared; only Truffle (plates/aroma) and Bellringer (zones) have extras. The other 16 have zero arena-driven interaction.
- **Visual identity:** the ONLY per-fight differences are the boss model, the boss name in the HUD, and the Truffle/Bellringer extras. `boss_registry.h` `arenaId` is data only; no geometry, material, or prop is keyed to it anywhere in the renderer.
- **Telegraphs:** identical ring vocabulary for all bosses (shape-distinct by phase, which is good, but no per-boss or per-arena telegraph identity).
- **Audio:** no per-arena cue exists in the fight path (no arena-scoped audio hook found).
- **Golden rematch rendering defect:** the model dispatch chain in `drawRegionalFight` has NO `GoldenChickenEncounter` branch, so the final rematch falls through to the generic amber/red box, despite the sculpted Phase 1 model existing. The climactic rematch currently draws a box.
- **G5 (from the 2026-11-12 audit) still open:** the 3D boss HP bar divides by a hardcoded 600 (`native.cpp`, G5), so bars for 400-3500 HP bosses misread. Re-verify at Phase 2 implementation; not re-measured here.
- **G2 (2026-11-12 audit: "the arena is the undressed hall; no boss-arena identity") is CONFIRMED still open** on current main, and worse than the audit's opening-only scope: it covers all 18 regional fights. The 2026-11-12 audit is otherwise stale (opening-only, graphics-only, pre-Anime Worcester sculpted models); its other verdicts were not re-verified.

Distinctness score today (layout / hazards / visual / telegraph identity / audio): 0/5 for 16 arenas, 1/5 for Truffle and Bellringer (extras only). Phase 2 starts from zero.

## 4. Boss lethality (probe-measured)

Passive = stationary thrower; restock = throw + pad refills; TTK = time to kill the passive party. Damage numbers are registry `baseDamage` (`boss_registry.h`); per-hit means vary with `resistantDamage` + build modifiers. All 19 bosses kill the passive baseline solo AND at 4 players. No boss fails the "can kill" test outright; the differences are time-to-kill (8.8 s to 301 s, a 34x spread) and how many attacks are effective.

| Boss (HP solo) | Passive solo TTK | Passive 4p TTK | Restock solo | Restock 4p | Attacks (base dmg; effect) | Attacks that never landed* |
|---|---|---|---|---|---|---|
| Kettle Warden (400) | 37.8 s | 74.8 s | Win 31.8 s, 30 dmg | Win 23.8 s | PressureDebt 20; VacuumSnap 15; BoilerFatigue 25 | [2] BoilerFatigue: 0 hits in 8 runs (fixed vessel at (0,-3.5), r=3; bots never enter far third) |
| Census Hen (450) | 99.8 s | 99.8 s | Win 42.9 s, **0 dmg** | Win 28.8 s, **0 dmg** | TemporaryAudit 0 (stun); UnpaidBalance 10; RedTape 0 (poison, DEAD, see 5) | [0]/[2] deal no damage by design; only [1] lands damage (10/hit) |
| Glassbeak (500) | 44.9 s | 60.5 s | LOSS (30 HP left) | Win 35.6 s | FracturedHorizon 15; PrismWalk 0 (stun); ShatteredPath 18 | [1] 0 dmg by design (stun works) |
| Rail Conductor (550) | 33.8 s | 51.8 s | LOSS (160 left) | Win 31.2 s | DepartureWindow 20; PlatformTransfer 10; MissedConnection 22 | None; all 3 land |
| Brine Matriarch (600) | 45.9 s | 46.4 s | LOSS (80 left) | Win 36.6 s | SalinityFront 12; UndertowSpoon 18; FloatingIslands 0 (stun) | [2] 0 dmg by design (stun works) |
| Chalk Comb (550) | 41.0 s | 98.5 s | LOSS (50 left) | Win 30.2 s | TriangleInequality 22; NonEuclideanDetour 0 (grab/shove); ProofByContradiction 15 | [1] 0 dmg by design (shove works) |
| Lattice Bantam (600) | 35.5 s | 67.2 s | LOSS (150 left) | Win 31.3 s | LoadBearingError 25; KinematicChain 18; ToleranceStack 15 | [2] ToleranceStack: 0 hits in 8 runs (requires standing in a 2-of-3 zone overlap) |
| Blizzard Broody (650) | 28.8 s | 46.2 s | LOSS (220 left) | Win 32.4 s | Snowpack 10; WhiteoutPursuit 15; IceShear 20 | None; all 3 land |
| Orchard Hen (650) | 44.8 s | 49.2 s | LOSS (110 left) | Win 32.4 s | RootClaim 15; HarvestCycle 18; SeedExchange 12 | [2] SeedExchange: 1 hit in 8 runs (3 random r=1.0 circles; lottery) |
| Chimney Rooster (700) | 73.5 s | 60.7 s | LOSS (170 left) | Win 34.0 s | SootCurtain 10; ChimneyDraft 12; FlueReversal 18 | [2] rare: 1-5 hits per run |
| Bellringer (750) | 44.2 s | 44.4 s | LOSS (220 left) | Win 35.1 s | BellInterference 18; TollingSilence 0 (grab/shove); ResonantFloor 15 | [1] 0 dmg by design (shove works) |
| Archivist Chick (800) | 41.8 s | 41.8 s | LOSS (290 left) | Win 36.4 s | RecordedFootsteps 18; MarginNote 0 (grab/shove); RevisedEdition 12 | [1] 0 dmg by design (shove works) |
| Broth Broker (850) | **147.2 s** | **252.0 s** | Win 83.2 s, 45 dmg | Win 38.7 s, 15 dmg | MarginCall 15; VolatilityHalt 0 (stun); LiquidityCrisis 0 (grab/shove) | [1]/[2] 0 dmg by design; only [0] lands damage; slowest kill in the game |
| Lantern Fowl (900) | 28.8 s | 33.8 s | LOSS (510 left) | Win 42.2 s, 1 death | LanternJudgment 20; ExtinguishedPath 10; FinalIllumination 25 | None; all 3 land |
| Chashu Emperor (550) | **18.5 s** | 23.5 s | LOSS (165 left) | Win 26.2 s, 1 death | BraisedImpact 30; FatRender 10; RollingRoast 25 | None; all 3 land; fastest killer |
| Tonkotsu Titan (600) | 52.0 s | 128.2 s | LOSS (20 left) | Win 32.4 s | CollagenCage 0 (stun); BrothTension 12; EmulsionFailure 15 | [0] 0 dmg by design (stun works) |
| Truffle Tyrant (650) | 85.0 s | **301.2 s** | Win 54.3 s, 75 dmg | Win 31.3 s, 45 dmg | AromaticOverload 0 (poison, DEAD, see 5); PerfectPlate 15; CriticsRejection 0 (grab/shove) | [0]/[2] 0 dmg; only [1] lands damage; longest 4p stall in the game |
| Golden rematch (1200) | **8.8 s** | 13.0 s | LOSS 12.8 s | LOSS 20.2 s | Golden attacks 0-35 (flat path, see 5) | n/a; kills every bot policy; opposite of too easy |
| Susano (2000) | 15.5 s | 15.5 s | LOSS 23.0 s | LOSS 83.2 s (890 left) | 20 attacks, 15-35, 5 stages | Stage escalation verified (4p restock reached stages 2-4); healthy for a secret superboss |
| Golden opening (600/phase) | 7.0 s | 11.3 s | LOSS 7.0 s | LOSS 11.3 s | Golden attacks 0-35 (divisor path) | Kills careless play in 7 s solo. NO tuning within the pin needed; the pin holds. |

\* "Never landed" means zero damage events attributed to that attack across all 8 runs for that boss (passive/restock/dodger/starved x solo/4p). Zero-damage-by-design attacks are listed separately from attacks that SHOULD deal damage but never connect.

### Too-easy verdicts (named WITH measurements)

1. **Census Hen: TOO EASY.** Restock bots win solo taking 0 damage and at 4p taking 0 damage; only one attack deals damage (10/hit); passive TTK 99.8 s is the 3rd slowest. Its poison attack is dead (see 5). The 0-damage stun works but does not kill.
2. **Broth Broker: TOO EASY.** Slowest kill in the game (147.2 s solo, 252.0 s at 4p); restock wins solo taking 45 damage across 83 s; only one attack deals damage (15/hit). Its stun and shove work but do not kill.
3. **Truffle Tyrant: TOO EASY.** Longest 4p stall in the game (301.2 s to kill four stationary players); only one attack deals damage (15/hit); its poison attack is dead (see 5). It is also the required gate guard for Norwich (Boss decision 2026-11-11: keep Truffle as a guard), so the least lethal boss gates an area.
4. **Borderline, NOT named too easy:** Tonkotsu (128.2 s 4p passive TTK, but solo restock loses with 20 HP left; one working stun + two damaging attacks); Chimney (73.5 s solo passive TTK, but solo restock loses; FlueReversal lands rarely). Watch in Phase 3 re-measurement; tune only if the fixed dodger/strafe baselines show them harmless.
5. **Dead-but-should-hit attacks (tuning targets, not boss verdicts):** Kettle BoilerFatigue, Lattice ToleranceStack, Orchard SeedExchange. Each has real base damage (25/15/12) but geometry that the measured policies never trigger. Phase 3 must make them threatening OR reposition their zones; a damage buff alone will not fix a zone nobody stands in.
6. **NOT too easy:** all other seals (solo restock bots LOSE to 13 of 18 regional bosses), Chashu, rematch, Susano, and the opening Golden. Solo restock losses do NOT prove these bosses are too hard for humans (bots use no guard, charge, builds, kiting, or revives); they prove the bosses can kill.

### Fairness observations (Phase 3 constraints)

- The Kettle `dodger` took MORE damage than `restock` (70 vs 30): dodging directly away from the boss walks into PressureDebt panels placed around the target. Any Phase 3 Kettle change must keep a readable escape: panels are placed around the target, so the dodge direction matters; verify with a strafe policy.
- Every damaging attack measured has a telegraph (30-75 ticks) and a single impact tick; no attack hits without a preceding Telegraph state in the measured runs. Phase 3 must preserve this: no damage increase without a verified dodge/strafe escape.

## 5. Architectural findings (boss-side / shared-code)

- **F1, poison tick damage never runs in regional fights (CONFIRMED, affects Census + Truffle).** The poison tick block (`arena.h:322-324`: 1 HP per dose every 30 ticks, contagious at 2 doses) sits inside `if(combat)` and never executes when `combat=false`. The encounter sets `poisonDoses` (capped at 1) when `boss.poisons()`, but doses never deal damage and never spread. Census RedTape and Truffle AromaticOverload are therefore HARMLESS in regional fights. Fix direction (Phase 3): move ONLY the poison tick into shared code; do NOT ungate the whole `if(combat)` block (separation, ash hazards, and cooldown decrements have separate balance effects).
- **F2, separation never runs in regional fights.** Player/boss and player/player separation (`arena.h:194`) are combat-gated; players can stack on each other and on the boss in regional fights. Stacking concentrates the party inside single-target zones and inflates multi-hit damage (e.g., Archivist passive 4p: 400 damage in 41.8 s, all four players standing on each other at spawn). Recorded, not changed: ungating separation is a behavior change beyond this milestone's boss-side-only scope; flag for Boss.
- **F3, cooldown latch in regional fights.** The ash-hazard block (`arena.h:301`) holds the only decrements of `hazardCooldown`, `poisonImmuneTicks`, and per-technique `masteryCooldown`; none decrement in regional fights, so the mastery XP anti-farm gate latches after the first grant per technique per regional fight. Recorded; out of scope unless Phase 1/3 touches those paths.
- **F4, regional flat-damage path (documented open question, NOT changed).** `boss_encounter.h` damage uses `resistantDamage` + modifiers, FLAT with respect to party size; the D6 divisor never applied here. The rematch is the sharpest evidence: Golden attacks hit for 47-53 per hit in the rematch vs the divisor path in the opening, and the rematch kills every bot policy (8.8 s passive solo). Whether the rematch SHOULD hit that hard is a Boss decision; the audit records the measurement and does not silently change the path.
- **F5, `attacksHit` telemetry is never incremented.** Declared in boss structs and `BossTelemetry`, but the encounter increments only `damageDealt`. All `attacksHit` reads are 0. Minor; fix opportunistically if telemetry is touched.
- **F6, Golden rematch draws the generic box** (see section 3). Renderer defect, Phase 2 scope.

## 6. Tuning plan with NUMERIC targets

### Phase 1: egg guarantee (architectural fix + regression tests)

- **Invariant:** from arena entry through fight end, after depletion, in the revive loop, and across disconnects, every connected, standing player can reach a VISIBLE egg source inside the movement clamp without leaving the arena, and refills at a rate that sustains throwing. "Visible" is part of the invariant: an invisible pad does not satisfy it.
- **Targets:** (a) starved-at-any-visible-pile: first pickup <= 60 ticks in all 19 arenas (today: never in 18); (b) starved-at-entry: first pickup <= 120 ticks from session spawn in all 19 (today: 30 ticks IF the player knows the pad, never if they follow the piles); (c) 12-player starved: all 12 slots refilled within 600 ticks (today: holds for pads, fails for piles); (d) disconnect 300 ticks mid-fight: refill works within 120 ticks of reconnect (today: holds; must not regress); (e) pacing preserved: solo restock victory times stay within 2x of today's per-boss times (no egg flood); (f) regression tests per arena (all 19) asserting the trap scenarios from this audit, in the permanent suite.
- **Design direction (audit-dictated, decision at Phase 1):** the fix must be architectural (shared rule), not 19 patches. Candidate shapes: make the drawn piles refill in regional fights (unify on the combat rule, adjusted for pacing); or draw the pads and remove/relocate the decoy piles; or an arena grant/fallback. Whichever is chosen, the drawn supply and the working supply must be the SAME set of positions, and piles 8-11 must not remain as unreachable decoration inside the clamp's sightline. No save-format change; no JNI change.

### Phase 2: arena identity (distinctness checklist first)

- **Checklist (each arena scored 0/1 per item; target >= 4/5 for every arena):** (1) distinct layout/geometry inside the existing bounds (obstacle/prop placement that changes movement, no map expansion); (2) at least one arena-driven hazard or interactive element, readable by shape; (3) distinct visual identity from the existing model/material vocabulary (district dressing, floor/wall treatment, props; no new graphics API, no shader change); (4) distinct telegraph identity (per-arena or per-boss ring/marker shape vocabulary, never hue alone); (5) arena audio cue where the engine supports one (if unsupported, record as 0 with the reason; do not invent a hook).
- **Targets:** all 19 arenas >= 4/5; no two arenas share the same layout + hazard combination; Golden rematch draws the sculpted Golden model (F6 fixed); G5 HP-bar divisor fixed or explicitly deferred with a Boss note. Host renders are geometry proofs only; device evidence owed for every arena's feel.
- **Bounds:** boss/area canon identities kept; arena bounds unchanged; no shader change; voice mirror rule if any display text changes.

### Phase 3: lethality (boss-side only)

- **Targets (measured with the FIXED probe: impact-timed dodge + strafe policies added; revives still unmodeled):** (a) every boss kills the passive baseline solo in <= 90 s and at 4p in <= 120 s (today: Broker 147/252 s, Truffle 85/301 s, Census 100/100 s, Tonkotsu 52/128 s, Chimney 74/61 s fail or borderline); (b) every boss deals >= 30 damage to a restock solo party that wins (today: Census 0, Broker 45, Truffle 75; Census fails); (c) every damaging attack lands at least once across the passive + restock + strafe runs for its boss (today: Kettle [2], Lattice [2], Orchard [2] fail); (d) poison works: Census RedTape and Truffle AromaticOverload deal tick damage in regional fights (F1 fixed; target: poison contributes >= 10% of each boss's passive-run damage); (e) a verified escape exists for every damage increase: the strafe policy takes strictly less damage than the passive policy on every boss after tuning (fairness gate; today unmeasured due to the dodge-timing flaw); (f) opening Golden UNCHANGED within the D6 pin (kills passive solo in 7.0 s today; re-verify bit-identical n=1..4 behavior after all phases); (g) rematch: NO silent flat-path change (F4 stays a Boss decision); if the rematch is tuned, tune its attacks/timings only and record the before/after.
- **Boss-side only:** attack damage, patterns, telegraph timing, zone geometry, arena hazards (Phase 2). No D6 formula change, no player-stat change, no save-format change, no checksum re-baseline.
- **Named tuning queue:** Census, Broker, Truffle (lethality); Kettle/Lattice/Orchard (dead-zone geometry); Chimney FlueReversal (rare-hit geometry); Tonkotsu (watch). All other bosses: re-measure only, tune only if the fixed baselines show them harmless.

## 7. Open questions for Boss (no unilateral change)

1. F4: should the regional flat-damage path adopt the D6 divisor? The rematch hitting 47-53 per attack is the live consequence of "no." No change without his word.
2. Rematch lethality: passive solo TTK 8.8 s, kills every bot policy including 4p restock. Intended for a post-14-seal rematch, or too hot? No tuning without his word.
3. F2: should separation run in regional fights? Stacking inflates multi-hit damage; ungating changes positioning feel. Flagged, not changed.
4. Phase 1 design choice (unify on piles vs draw pads vs grant/fallback): audit dictates the invariant; the mechanism is a judgment call. Recommendation will be stated in the Phase 1 entry.
5. Canal locks 49 vs 48, template 5 name, APK cap, and the other standing open items are unaffected by this milestone and remain open.

## 8. Probe artifacts

- Probe source: `~/workspace/arena_audit_probe.cpp` (scratch; the permanent regression tests in Phase 1 will be a clean-room suite in the repo, not this probe).
- Full log: `~/workspace/arena-audit-probe.log` (174 runs).
- Reproduce: `g++ -std=c++20 -O2 -I. -o ~/workspace/arena_audit_probe ~/workspace/arena_audit_probe.cpp` from the repo root, then `~/workspace/arena_audit_probe [boss|opening|disc]`.

## 9. Addendum: post-Phase-1 re-baseline (2026-11-14 night)

Phase 1 (egg guarantee) changed the lethality baselines, because session spawn sits inside the radii of supply piles 1-2: a spawn-standing party now refills incidentally. The Phase 0 numbers above measured "naive + egg-starved," which no longer exists. Post-fix probe log: `~/workspace/arena-audit-probe-after-p1.log`. Flips vs Phase 0: solo passive now WINS against Kettle, Census, Glassbeak, and Tonkotsu; 4p passive now WINS against Blizzard, Brine, Census, Glassbeak, Kettle, Lattice, Orchard, Rail, and Tonkotsu; solo restock now wins Glassbeak and Tonkotsu. Broker and Truffle 4p passive still lose at the identical ticks (252.0 s / 301.2 s) with more damage dealt. The Phase 3 targets in section 6 stand, but are measured against the POST-FIX baselines, and the too-easy queue grows from (Census, Broker, Truffle) to include Kettle, Glassbeak, Tonkotsu (solo passive losses) and Blizzard, Brine, Lattice, Orchard, Rail (4p passive losses). The Phase 1 DECISIONS.md entry carries the full before/after. This addendum corrects nothing in sections 1-8; it records that the ground moved under the lethality table when the trap was fixed, as it should have.

## 10. Addendum: Phase 3 results, target revisions, and findings for Boss (2026-11-15 night)

Final probe log: `~/workspace/arena-phase3-final.log` (223 runs, same policies and seeds as the Phase 3 baseline `~/workspace/arena-phase3-baseline.log`). Every number below is probe-measured on host; bots are not human players, and no device feel is claimed.

### Target revisions (recorded before tuning landed, with reasons)

- (a) Solo passive TTK at most 90 s is the BINDING bar and is met by all 19 bosses. 4p passive TTK is reported with the F4 finding, not a binding bar: fixing it with damage raises would break solo fairness.
- (b) Restock solo winners take at least 30 damage: met. Only Census restock-wins (75 damage); every other restock solo run ends in defeat.
- (c) Applies to DAMAGING attacks only: Kettle BoilerFatigue 24 hits, Lattice ToleranceStack 13, Orchard SeedExchange 32, Census UnpaidBalance 30 in the final log (all were 0, except Census at 6, before). Zero-hit 0-damage utility attacks (stun/poison/grab) are invisible to the damage metric and must not be read as never landing; they need effect-based verification, which the probe does not do.
- (d) Poison: REVISED to at least 10% of damage in at least one policy run per poison boss. Census dodger 26%, Census impactDodge 73 of 73; Truffle passive 53%. The passive-run reading fails for Census by design: the Red Tape bars straddle a stationary player (an anti-movement attack), while the debt punishes stillness. The two attacks complement; neither reading alone describes the fight.
- (e) Fairness is the disjunction: min(strafe, impactDodge) wins, takes strictly less damage than passive, or survives strictly longer when both die. Met for all 19. Kettle strafe takes 50 (movement breaks the egg-venting geometry; impactDodge takes 0). Truffle strafe dies to poison alone (it never dodges, so it never cures; impactDodge wins). Bellringer: both probe policies die but survive about 44% longer than passive; the geometric escape (ring max radius 6 < clamp 7, dodge-through) is reasoned, not probe-proven, and needs human verification.
- (f) Opening bit-identical: verified. All 8 opening runs match the baseline tick-for-tick (ticks, eggs, boss HP, attacks).
- (g) Rematch: untouched, kills every policy (8.8-76.7 s).

### Solo passive TTK, Phase 3 baseline to final

Kettle victory (45 dmg) to defeat 29.3 s; Census victory (0 dmg) to defeat 49.0 s; Glassbeak victory (99 dmg) to defeat 37.4 s; Rail 33.8 s unchanged; Brine 45.9 s unchanged; Chalk 41.0 s unchanged; Lattice 35.5 s to 30.8 s; Blizzard 28.8 s unchanged; Orchard 44.8 s to 31.8 s; Chimney 73.5 s unchanged (slowest, still under the bar); Bellringer 44.2 s unchanged; Archivist 41.8 s unchanged; Broker 147.2 s to 43.0 s; Lantern 28.8 s unchanged; Chashu 18.5 s unchanged; Tonkotsu victory (93 dmg) to defeat 43.3 s; Truffle 85.0 s to 37.3 s; rematch 8.8 s unchanged; Susano 15.5 s unchanged.

### What changed, and why (all boss-side)

- F1 FIXED: the poison TICK in `arena.h` is ungated from combat-only, with a regional `poisonImmuneTicks` decrement added (without it a dodge-cure would grant permanent regional immunity). Contagion (doses at 2 spreading) stays combat-gated: regional doses cap at 1, so it cannot trigger in a regional fight, and the first attempt ungated it, which the gate caught breaking the non-combat cure fixture (spread to the helper stalls the cure channel). Combat behavior is unchanged in the loop body. F3 is partially addressed (poison immunity only); the hazardCooldown/masteryCooldown latches remain open.
- Kettle BoilerFatigue: the vessel now plants on the target at Telegraph entry instead of the fixed back-wall point (0,-3.5). No model draws the vessel, so nothing desyncs.
- Census UnpaidBalance: the debt sits 1.5 units off the target, perpendicular to the boss facing, arena-center side. Damage 10 to 25, near weight 3 to 5, HP 450 to 600 (see the HP note below).
- Lattice ToleranceStack: zone offsets 3 to 1.5, so the three r=1.5 circles overlap instead of touching tangentially.
- Orchard SeedExchange: seed 0 anchors on the target, seeds 1-2 scatter within 2.5 of the target, instead of uniform arena-random.
- Glassbeak FracturedHorizon 15 to 18. Tonkotsu BrothTension 12 to 15. Broker MarginCall 15 to 25, margin radius 2.0 to 2.5, selection weight 4 to 5. Every damage change updated damage(), the registry, and the test pin together.
- No change to the D6 divisor, player stats, the opening fight, the regional flat-damage path, save format, JNI, canon, or the checksum. No utility attack gained damage.

### Findings for Boss (no unilateral change made)

- F4 STANDS: 4p passive still wins against the same 9 bosses as the baseline (Kettle, Census, Glassbeak, Rail, Brine, Lattice, Blizzard, Orchard, Tonkotsu). Flat boss damage vs 4x party DPS; boss HP scales +350/player but damage does not. Census 4p passive takes 0 damage. This needs the F4 divisor decision; it was not fixed by damage raises.
- HP NOTE: Census HP 450 to 600 is a boss-side change outside the enumerated Phase 3 levers (damage, patterns, timing, hazards) but inside the boss-side-only constraint. It is recorded explicitly here. The fight was too short (450 HP, dead at 2198 ticks) for a 4th debt detonation to land; the alternative (a debt-dominated attack mix) would have degraded fight variety. Revert it and Census returns to a 75-damage solo passive victory.
- BROKER LCG NOTE: before the weight change, MarginCall fired 4 of 21 selections (19%) against a 44% designed rate. A per-cycle diagnostic proved all 4 hit; the selection sequence itself starved the attack (an LCG cold streak for this seed), not a miss mechanism. Weight 4 to 5 broke the streak (kill 90.0 s to 43.0 s). The `arena_lethality` suite pins the outcome; a future RNG or weight change could move it. The RNG itself was not touched: changing it would re-roll every boss's attack sequence and invalidate all measurements.
- BELLRINGER WAVE: the wave expands 0 to 6 over 90 ticks at exactly walk speed. A geometric escape exists (ring max 6 < clamp 7; dodge-through works) but neither probe policy models ring-riding. No tuning was made; human verification is owed.
- CORRECTION: a working summary recorded "Susano kills every policy." The baseline log shows Susano strafe already won (12172 ticks, 28 damage). The log is the authority; no Susano change was made or needed.
- F2 (separation never runs regionally) and F5 (`attacksHit` never incremented) are unchanged and remain recorded findings.

### Device evidence owed

Poison feedback visibility (Census tape, Truffle aroma cloud); debt detonation readability with the offset placement; fight feel at the new damage numbers (especially Census 25 and Broker 25); Bellringer wave escape by a human player; Truffle poison pressure and dodge-cure discoverability; no opening regression on glass.


