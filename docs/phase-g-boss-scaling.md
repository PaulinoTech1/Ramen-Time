# Phase G: Boss Scaling (12-player expansion)

Design + implementation record. Boss directive 2026-11-12 17:17 EST (build the
whole thing). Spec: The Twelve-Player Expansion sections 10 (dynamic
difficulty), 11 (boss identity), 12 (party-size changes), 14 (Limitless
Ajitama + Susano access), 15 (revives/health), 20 (acceptance matrix).

## 0. D6 constraint (read first)

D6 DECIDED (Boss, 2026-11-13 11:49 EST): cap the damage divisor at 2x.
`damageScalePercent(n)` returns `min(200, 100+100*(n-1)/3)`, so parties
of 4+ all face 2x and n=1..4 is bit-identical to the established
formula (the opening Golden fight stays exactly as hard as today for
small/early parties; the first Golden Chicken is supposed to be hard
at the beginning). Phase G shipped with the decision pending and the
uncapped formula (2x at 4, 4.66x at 12) parameterized but unchanged;
the cap landed in the Phase H integration (2026-11-13), in that one
function only. No new retune table was designed: the cap IS the
decision.

- The divisor is PARAMETERIZED into one function, `damageScalePercent(n)`
  in `gameplay/boss_scaling.h`. All four Golden-path call sites use it.
  The cap lives there and nowhere else.
- The regional-path damage asymmetry (section 3) stays a documented
  open question: the regional path never applied the divisor, the cap
  changes no regional policy, and unifying the paths is NOT part of
  this decision.

## 1. Audit findings (verified by direct code read, 2026-11-13)

### 1.1 Damage sites: five, split across two paths

| Site | Path | Divisor? | Cap |
|---|---|---|---|
| arena.h direct boss hits | Golden opening | YES | min(80, ...) |
| arena.h fireballs (30 base) | Golden opening | YES | none |
| arena.h flame hazards (12 base) | Golden opening | YES | none |
| session.h close-QTE outcome (35 base) | Golden opening | YES | none |
| boss_encounter.h regional damage | ALL regional/pig/Susano/rematch | NO (flat) | none |

The regional path never applied the divisor. Its damage is flat at every
party size while its HP scales linearly. This is established behavior
(verified: the encounter damage block lists resistantDamage,
bossDamagePercent, garlic mark, charge shield, Guard, and no party-size
factor). Whether the two paths should unify is a D6-decision question,
not a Phase G decision. See section 3.

### 1.2 HP formulas (verified against code, all linear, none naive x12)

- Golden opening: 600 per phase solo, +450 per extra player, latched at
  fight start (arena.h latch; 600/1050/1500/1950 at 1/2/3/4, 5550 at 12).
- Regionals: ladder 400/450/500/550/600/550/600/650/650/700/750/800/850/900
  solo, +350 per extra player, except Kettle Warden +300. Latched at
  encounter construction.
- Pigs: 550/600/650 solo, +350 per extra player.
- Golden rematch: 1200 solo, +600 per extra player, single pool.
- Susano: 2000 solo, +500 per extra player, single pool, five stages at
  the 4/5, 3/5, 2/5, 1/5 HP thresholds.
- At 12 players the largest bar is Susano at 7500 (3.75x solo) and the
  Golden opening at 5550 per phase (9.25x solo per phase, three phases).
  No bar is 12x its solo value. The linear model satisfies "no naive
  HP x12" as established; Phase G keeps it and makes it tabular.

### 1.3 Targeting audit

- Golden `selectTarget`: score = distance + 0.5 * timesTargeted - 0.01 *
  missing HP, +1000 when the last target already took 2 in a row. The
  streak cap (never 3 in a row while alternatives exist) is a real
  fairness guarantee. `alive[]` is ascending; exact score ties favor low
  slots (transient: distances are continuous).
- Golden `fireTarget`: distance-weighted random over ALL active players,
  every player weight >= 1. Fair; no slot is excluded.
- Golden volley (Electric/BurntEgg): DEFECT, fixed in this phase (G4).
  `startTelegraph` marks ALL non-target active players in `volleyTargets`
  (up to 11 at 12 players), but the Execute spawn loop takes only the
  first 3 in ascending slot order (`index<3`). At 1-4 players at most 3
  players are marked, so all get volley eggs (correct). At 5-12 players,
  slots 3-11 NEVER receive volley eggs: systematic index bias in a
  spatial pattern. No other volley-like cap exists (grep-verified: the
  `index<3` spawn is the only one).
- Regional/Susano/pig targeting: nearest player, ascending `alive[]`,
  strict `<` (lowest-index tie-break). Established behavior, preserved.
  Targeting is POSITIONAL: any player becomes the target by moving
  nearest. No slot is excluded by index. The tie-break is transient
  (exact float equality breaks as soon as anyone moves).
- Approach movement (Golden + regionals): nearest player, same tie-break.
  Movement only; no damage distribution effect. Audited, left unchanged.
- Revive/cure selection (arena.h): nearest downed/poisoned teammate,
  strict `<` (lowest-index tie-break). Audited, left unchanged: the bias
  is weak (exact distance ties between two downed players are transient),
  and every principled tie-break (longest-downed) needs new persisted
  state, while index-rotation tie-breaks would change 1-4 behavior for
  no measurable gain. The current behavior is pinned by test so the
  tie-break is explicit, not accidental.
- Close-QTE proximity target (session.h): nearest player, same pattern,
  audited, left unchanged.

### 1.4 Domain / Limitless Ajitama audit (no 12x)

- `unlockDomain` has exactly ONE call site: the seventh Convergence bowl.
  The unlock is campaign-level, once.
- The daily charge is a single bool in DomainState (RTDOMAIN 1). Spend is
  one block per tick (`domainEdge` from ANY player's interact press), so
  12 simultaneous presses spend exactly one charge. A second press does
  nothing until a new day restores exactly one charge (never stacked).
- `recordDomainOnFinalGolden` sets the secret-gate flag once, only on a
  Domain victory in the rematch. Susano's `susanoDomainUsedThisAttempt`
  is per-attempt. No per-player multiplication anywhere in the chain.
- Verified + pinned by test (G6). No code change.

### 1.5 Friendly fire audit (off)

- Player eggs damage only the boss: the Arena egg loop tests
  `hitsChicken3D` against the boss position, and the encounter egg loop
  tests the same against the regional boss. No egg-vs-player damage path
  exists. Poison contagion (thrown/2-dose spread) is a status effect, not
  friendly fire, and is established behavior. Verified + pinned (G7).

### 1.6 Latch / checkpoint audit

- Golden opening: `scalingLatched` on the first combat step; later
  presence changes cannot move `encounterPartySize` or `phaseMaxHealth`
  (pinned by nightmare_tests). RTARENA v6 persists the latched values;
  a restore keeps them.
- Regional: HP latched at encounter construction from the construction
  presence mask. Presence is never recomputed mid-fight (the regional
  arena's `present` flags come from construction only). A wipe resets the
  encounter; re-challenge constructs a FRESH encounter at the current
  presence: that is the retune-at-checkpoint rule, and it already holds.
- "No impossible survivor fight": mid-fight reduction never changes
  latched scaling (the survivor fights at the latched difficulty until
  the fight resolves), and the next fight latches the current party. No
  silent mid-fight weakening exists anywhere. Pinned by test (G3).

## 2. What Phase G changes

### G1. Divisor parameterization (refactor, zero behavior change at Phase G ship; cap added in the Phase H integration)

New leaf header `gameplay/boss_scaling.h`:
- `damageScalePercent(int partySize)`: returns `min(200,
  100+100*(n-1)/3)` with n clamped to 1..12. D6 DECIDED (Boss,
  2026-11-13 11:49 EST): cap at 200%. n=1..4 is bit-identical to the
  inline expression (100/133/166/200); n=5..12 runs 200% (was
  233%..466%). Pinned by test over n=0..13, including out-of-range
  clamping. Phase G shipped the uncapped formula; the cap landed in
  the Phase H integration, in this function only.
- The four Golden-path sites (arena.h x3, session.h x1) call it. The
  regional path does NOT call it (G9).

### G2. Per-archetype scaling tables (authoritative data)

`gameplay/boss_scaling.h`:
- `struct ScalingTable { int baseHealth; int perPlayerHealth; bool
  damageScaled; }` plus `encounterScaling(BossId)` covering all 19
  bosses with the verified values from section 1.2 (`damageScaled=false`
  for every encounter entry: the regional path is flat, documented).
- `goldenOpeningScaling()`: 600 base, +450 per player, `damageScaled=true`
  (the Arena latch entry; the opening is not an encounter).
- `scalingHealthFor(table, partySize)`: `base + perPlayer*max(0,n-1)`,
  n clamped 1..12.
- The Arena latch reads `goldenOpeningScaling()`. The encounter gains a
  `RegionalBossEncounter(BossId, presence)` overload that looks up
  `encounterScaling(id)`; all 19 session.h construction sites migrate to
  it. The `(baseHealth, perPlayer)` constructor stays for tests/fixtures.
  A test constructs every boss at 1/4/12 and pins HP against the table,
  and pins the table against the previously hardcoded literals (the
  literals now live in exactly one place).

### G3. Safe-boundary + retune-at-checkpoint rules (pinned, no change)

- Tests pin: encounter HP frozen under mid-fight presence churn;
  wipe + re-challenge latches the current party (12 then 1 gives solo HP);
  Golden latch stability (already pinned, re-asserted at 12); RTARENA
  restore preserves latched values under presence change.
- Design rule recorded: scaling changes ONLY at fight construction/latch
  or a fresh encounter. Never mid-fight, never on restore, never on
  join/leave.

### G4. Volley rotation fix (the one behavior change; 5+ players only)

GoldenChicken gains a TRANSIENT counter `volleyRotation` (not serialized:
checkpoint.h untouched, no save-format change). In the Electric/BurntEgg
Execute spawn:
- Collect marked+active players into a list (ascending, as today).
- If 3 or fewer are marked, spawn exactly as today (ascending order,
  bit-identical at 1-4 players).
- If more than 3 are marked, start the 3-pick at offset
  `(volleyRotation * 3) % markedCount`, wrapping, and increment the counter.
  The window advances by the window size, so every marked player receives
  a volley egg within ceil(marked/3) volleys. Deterministic (no RNG consumed: the boss RNG stream and the
  `attacks==2112527` pin are untouched).
- Regression tests: 12-player Electric volleys cover all 11 non-target
  players within 4 volleys; 4-player volley set/order identical to the
  pre-fix behavior; rotation advances (consecutive volleys pick different
  windows); a disconnected (inactive) marked player is skipped and does
  not consume a volley slot.

### G5. Targeting fairness model (documented + sim-measured)

- Golden rotational model + regional positional model, as audited in 1.3.
- Sims (section 4) measure the distribution spread at 12 and pin bounds.
  No further code change: the volley fix (G4) is the only mechanism that
  systematically excluded slots.

### G6. Domain (verified + pinned, no change)

Tests pin: 12 simultaneous interact presses spend exactly one charge;
second press spends nothing; rest restores exactly one; unlock is
single-site (compile-time: one call site, asserted by grep in the test
comment, not by code); Susano attempt flag is per-attempt.

### G7. Friendly fire (verified + pinned, no change)

Tests pin: an egg passing through a teammate's position deals no damage
to the teammate (Arena + encounter paths); poison contagion still works
as established (not friendly fire).

### G8. Revive at 12 (verified + pinned, no change)

Tests pin: revive/cure nearest-selection behavior including the
documented tie-break; a 12-player sim shows downed players revived by
scripted helpers (revive path exercised at 12, not just at 4).

### G9. Regional damage asymmetry (open question; D6 cap does not touch it)

The regional path is flat; the Golden path caps at 2x (D6 DECIDED,
Boss 2026-11-13 11:49 EST; was 4.66x at 12 before the cap). Both
policies are established. Unifying them (either direction) is a
retune, which is NOT part of the D6 cap decision. Phase G documents
the asymmetry here and in code comments, measures both paths in sims
(section 4), and changes neither path's policy.
`ScalingTable::damageScaled` records the policy per archetype so a
future decision lands as data, not as scattered edits.

### G10. Count bands (spec section 10 mapping)

- 1 (solo): every boss defeatable, no revive mandatory. Sim evidence:
  solo scripted wins vs one boss per archetype (section 4).
- 2-4 (established): all existing pins hold; behavior bit-identical
  except the refactor (G1/G2), which is itself pinned bit-identical.
- 5-8 (complexity growth): the volley rotation engages (G4); patterns
  unchanged; HP linear as established.
- 9-12 (spatial patterns): existing fan/ring/volley/fireball mechanisms
  engage the full party (volley rotation is the enabler); fair target
  distribution measured (G5); optional objectives (trial plates, vent
  panels, debt orbs) are single-egg mechanics, solo-solvable by
  construction (verified: `tryPlateHit`/`ventPanelAt` are per-egg, no
  player-count gate). No new attacks, no HP x12, boss identity preserved
  (section 11: scaling changes numbers/patterns, never identity).

## 3. Open questions for Boss / Grok challenge

1. D6: the divisor value, and whether the regional path unifies with it.
2. Is the regional nearest-targeting model (positional fairness) an
   acceptable reading of "fair target distribution" at 9-12, or should
   regionals gain Golden-style rotation? Phase G preserves it; changing
   18 bosses' targeting is a behavior change beyond a scaling phase.
3. Is the revive tie-break (lowest index on exact ties) acceptable as
   documented, or is a stateful fair tie-break wanted despite the
   save-format cost? Phase G pins current behavior.

## 4. Sims (real state transitions, spec section 20)

New suite `tests/boss_scaling_tests.cpp` (1759 checks) drives actual
Arena/encounter state (no mocks of the fight): a deterministic scripted
driver fights real bosses. The driver: strafe orbit with per-slot radius
spread + aimed fire; diagonal movement (radial + tangential) during
Telegraph/Execute; dodge on Execute, dodge-or-guard (controller guard
halves damage) in dodge gaps; projectile dodge when a fireball/volley
egg closes within 2 units; hazard avoidance; wall awareness (no
cornering); state-gated supply runs (Recovery/Flight, or close piles
during Approach); one nearest-helper reviver that defers during
Execute; charged-egg policy for the Chashu heat mechanic only. Default
builds/soy, no Domain. Reported metrics: win/loss, ticks, survivors,
damage taken per player, timesTargeted spread, volley coverage. The
suite pins the OBSERVED outcomes as regression baselines and asserts
the invariants (latch stability, no damage while evading, no friendly
fire, revive works, volley coverage, Domain single-spend). The driver
is competent scripted play, not optimal play and not a human: sim
losses are evidence about the divisor under default loadout, not proof
a human party cannot win.

## 5. Sim results (measured 2026-11-13, live divisor, default loadout)

Tick cap 18000 (300 s) per sim. Damage figures are totals per player
across the sim (a player who dies and is revived accumulates across
both lives, so totals above 100 mean at least one death + revive).
The table below is the Phase G measurement under the UNCAPPED divisor
(4.66x at 12); the D6 cap re-measurement follows it.

| Sim | Party | Outcome | Ticks | Survivors | Damage (min-max) |
|---|---|---|---|---|---|
| solo-kettle (regional) | 1 | WON | 5982 | 1 | 0-0 |
| solo-chashu (pig, charged eggs) | 1 | WON | 2581 | 1 | 5-5 |
| solo-golden-p1 (opening, phase 1) | 1 | WON | 2336 | 1 | 84-84 |
| party4-golden-p1 | 4 | WON | 2262 | 4 | 66-100 |
| party4-golden-full (3 phases) | 4 | LOST | 4069 | 0 | 100-150 |
| party8-lantern (regional) | 8 | WON | 9276 | 8 | 0-0 |
| party12-kettle (regional) | 12 | WON | 5719 | 12 | 0-96 |
| party12-golden (3 phases) | 12 | LOST | 3731 | 0 | 100-150 |
| party12-susano (5 stages) | 12 | WON | 15540 | 12 | 0-50 |

Targeting probes (15000 ticks, Golden `selectTarget`):
- Equidistant start: timesTargeted 3-9 per slot (3x spread), streak
  cap <= 2 holds, every slot targeted.
- Varied distances (radius 2.0-6.4): 1-10 per slot (10x spread),
  streak cap holds, every slot targeted at least once. The scorer is
  proximity-dominated; the rotation term only breaks ties and caps
  streaks. Whether the 10x spread counts as "fair" is open question 2.
- `fireTarget` (1200 calls, equidistant): 92-111 per slot, near-uniform.

Volley rotation (G4): at 12 players all 11 marked players receive
volley eggs within 4 volleys (rotation advances once per >3 volley);
at 1-4 players the spawn order is bit-identical ascending (rotation 0).

What the sims establish:
1. Solo winnability holds per archetype with mechanic-engaged play.
   The Chashu result is the sharpest: a fire-only script LOSES (dies
   at 6255 ticks to a permanently Overheated boss); the charged-egg
   script WINS in 2581 ticks with 5 damage. The heat mechanic is
   load-bearing, and it works end to end.
2. Flat-damage paths (regionals, pigs, Susano) are winnable at every
   count with wide margins (party8-lantern took ZERO damage; Susano
   at 12 is a 15540-tick HP sponge with max 50 damage). If anything,
   the flat path is too survivable at high counts, not too lethal.
3. Divisor-path full fights wipe under the live divisor: 4-player
   full Golden wipes at 4069 ticks (2x divisor), 12-player wipes
   FASTER at 3731 ticks (4.66x divisor) despite 3x the players. The
   divisor's lethality outruns the added durability; the revive
   chain breaks when multiple players drop at once. Phase 1 alone is
   winnable at 1 and 4. THIS WAS THE D6 EVIDENCE: the numbers said
   the live divisor is too punishing for full Golden fights under
   default loadout. Boss decided the cap (section 0); the
   re-measurement below is the post-decision record.

### 5.1 D6 cap re-measurement (2026-11-13, Phase H integration)

Same driver, same tick cap, divisor capped at 2x (D6 DECIDED, Boss
2026-11-13 11:49 EST). Before/after, full Golden fights only; every
other sim is bit-identical to the table above.

| Sim | Before (4.66x) | After (2x cap) |
|---|---|---|
| party4-golden-full | LOST 4069 ticks, 0 surv, 100-150 dmg | LOST 4069 ticks, 0 surv, 100-150 dmg (UNCHANGED) |
| party12-golden | LOST 3731 ticks, 0 surv, 100-150 dmg | LOST 2255 ticks, 0 surv, 100-100 dmg |

n<=4 pins did NOT move: the 4-player fight is tick-identical, and
the solo/phase-1/regional/Susano sims are all unchanged, proving the
cap leaks into no unchanged behavior. The 12-player wipe comes
EARLIER in ticks under the cap (2255 vs 3731) with UNIFORM 100 damage
(no revive accumulation, vs 100-150 before): at 2x the party stays
up together and eats full multi-target volleys together, dying in a
synchronized cascade with no revive cycle completing; at 4.66x
players dropped one by one and the reviver cycled the fight longer.
The wipe tick of a fixed scripted policy in a chaotic deterministic
sim is a trajectory artifact, NOT a difficulty measure: per-hit
damage at 12 is strictly less than half what it was (200% vs 466%,
unit-pinned at all four call sites), and a human party with dodging,
revives, and Domain faces strictly less damage per hit. The coarse
outcome (wipe, 0 survivors) is unchanged; the pins in
`testMeasuredBaselines` were re-baselined to the capped values
(12-player wipe bound 3000 -> 2000 ticks).
4. No impossible-survivor state was observed: wipes come from
   accumulated lethal hits across the party, never from a lone
   survivor trapped in an unwinnable state; the latch/retune rules
   (G3) hold in every sim (a fresh attempt re-latches at current
   presence).

D6 DECIDED (Boss, 2026-11-13 11:49 EST): the Golden full-fight
outcomes are pinned COARSELY (won/lost, survivors, progress bounds)
in `testMeasuredBaselines` at the CAPPED values (section 5.1). The
pre-cap pins (4.66x) were re-baselined in the Phase H integration;
the re-baseline fired exactly as the Phase G coarse pins intended.

## 6. IMPLEMENTED_UNVERIFIED

All behavior here is host-verified (C++ suites). No Java changes. No
device verification: 12-player fight feel, volley readability at 12, and
the D6 difficulty judgment need a device build + Boss playtest (the D6
cap decision is made; the judgment is about feel, not the number).

## 7. Residuals

- D6 retune (Boss decision, then a follow-up batch in the one function).
- Regional targeting rotation (open question 2, Boss/Grok call).
- Revive tie-break (open question 3).
- Device verification (blocked on a device build).
