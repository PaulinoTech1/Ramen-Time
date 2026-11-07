# Boss Catalog (branch: codex/attribute-points-bowl-builder)

Status: Milestones 2, 3, 4, and 5 of the Fifteen Chickens / Susano directive are
implemented and host-tested. Milestones 6+ are not yet built. Nothing here
is device-tested; the APK build and Pixel playtest remain Boss's step.

## Registry (gameplay/boss_registry.h)

- 19 bosses: 14 regional chickens (ids 0-13), Golden Chicken (14), 3 optional
  pigs (15-17), Susano Chicken (18). `kBossCount=19`, `kRegionalChickenCount=14`.
- 14 seals, one per regional chicken, in boss order: pressure, ledger, prism,
  transit, brine, axiom, lattice, winter, harvest, soot, resonance, archive,
  broker, lantern.
- 81 signature attacks, each with a unique id, an owner boss, a phase, and
  bounded timings (telegraph/execution/recovery <= 300 ticks, cooldown <= 3600)
  and base damage 0-100. Regional attacks are phase 0; Golden Chicken phases
  1-3; Susano stages 1-5. `validBossRegistry()` enforces uniqueness, ownership,
  seal uniqueness, and the timing/damage bounds. It is asserted by the test suite.
- Golden Chicken lists its 10 established attacks unchanged; pigs list 9;
  Susano lists 20 (5 stages x 4). No boss shares a signature attack id.

## Boss progression (gameplay/boss_progress.h)

- RTBOSS 1: one record per boss (discovered, encountered, defeated,
  restaurantLiberated, rewardClaimed, bestPhase 0-5, defeatCount, victoryCount,
  counters saturate at 100000) plus Susano fields (discovered, challengeUnlocked,
  defeated, rewardClaimed, bestStage 0-5, attemptCount, domainUsedThisAttempt).
  Transactional load: a malformed, wrong-version, or bad-hash record is rejected
  without touching the destination. A defeated boss must have been encountered
  with bestPhase >= 1; rewardClaimed requires defeated.
- `sealCount(p)` counts defeated regional chickens; `allSealsCollected(p)` is
  true at 14.

## Domain charge (same header, RTDOMAIN 1)

- Fields: domainUnlocked, worldDay (starts 1, cap 100000), domainChargeAvailable,
  domainLastSpentDay, domainActivatedOnFinalGolden. Transactional load, 1024-byte cap.
- Rules (all host-tested): one party-wide charge per in-game day; the charge is a
  boolean, never stacked; spending persists across save/load; a new day is gained
  only by `restForNewDay` at the counter with no boss encounter and no modal open;
  the day counter is in-game, never the device wall clock.
- **THE LOCK IS LIFTED: Boss confirmed the override on 2026-11-07 ("Lift the
  lock so you can continue to build"), so `domainUnlockOverride` defaults to
  true and `unlockDomain` now succeeds. The unlock call site is still gated
  to the Ramen Convergence (Susano M10): no story, quest, or seal step
  unlocks it. The narrative validation suite still asserts no Domain unlock
  from ordinary quests.**

## Kettle Warden (gameplay/bosses/kettle_warden.h, gameplay/boss_encounter.h)

First regional boss, Canal District. A grounded, slow, heavy chicken (starts at
(0,-2), walks 0.03/tick toward the nearest player when farther than 2.5).
State machine: Approach (60 ticks) -> Telegraph -> Execute -> Recovery (60) ->
Approach. Attack selection is weighted and contextual (near: Pressure Debt 5;
far: Vacuum Snap 5, Boiler Fatigue 4) with no immediate repeat.

- Pressure Debt: 3 floor panels around the target (offsets 0, +2.5, -2.5, clamped
  to the arena). At Execute tick 60 the unvented panels burst (damage 20, radius
  1.5, one tick). An egg passing within radius 1.0 of a panel vents it; a vented
  panel does not burst. Panel spacing 2.5 exceeds the burst radius 1.5, so a
  vented panel is a safe spot.
- Vacuum Snap: a suction zone at the target's position pulls loose eggs within
  4.0 toward it (0.5/tick). At Execute tick 45 a cone burst fires toward the
  nearest living player (range 6, damage 15, one tick).
- Boiler Fatigue: a vessel at (0,-3.5) takes strikes at Execute ticks 20, 40,
  and 60; the third ruptures it (damage 25, radius 3, one tick).
- No stun, no poison, no grab. Telemetry: attacksInitiated, attacksHit, damageDealt.

`RegionalBossEncounter<Boss>` wraps a boss in a non-combat Arena (target disabled
so eggs are not consumed). HP scales by presence: solo 400, +300 per extra player
(duo 700, quad 1300). Egg hits use the full Arena damage formula (soy, build
percent, garlic mark, chili burn, mastery grants). Boss-to-player damage mirrors
the Arena formula (resistantDamage, bossDamagePercent, charge shield, stun rule,
poison, grab). Defeat clears poison and sets the boss Defeated. Reward: the
Pressure Seal, recorded in BossProgress.

Known gap: the encounter has no teammate revive yet; a downed player stays down
in regional boss fights (the Arena revive is gated on the practice target).

## M4: world integration (gameplay/world.h, gameplay/session.h)

- The pressure house is at (5,-2) in the Canal District (`kPressureHouseX/Z`,
  `DistrictWorld::nearPressureHouse`, radius 2, Canal-only). Square there
  starts the Kettle Warden fight from the exploration interact routing
  (checked before NPC talk; Turtle Boy is a different district, so no
  ordering conflict). A defeated Warden cannot be challenged again.
- `Session::regional` held the active `KettleWardenEncounter` (M5 generalized
  it to the `RegionalFight` variant holder; see below); the fight
  consumes the frame in `Session::step` (weather and clock still advance).
  The party spawns south of the boss with the session's current builds and
  soy; the Warden is marked discovered and encountered on fight start.
- Victory records defeat + restaurantLiberated + rewardClaimed + victoryCount
  + bestPhase 1 in BossProgress, counts the Pressure Seal (`sealCount`), and
  grants the standard 100 XP per present player. A party wipe ends the fight
  with no progress lost; the Warden can be challenged again. The world text
  names the challenge until liberation, then the quiet house.
- Known gap: the Pixel render path still draws the main arena during a
  regional fight (native.cpp binds `session.arena`); the Warden's
  in-game rendering and HUD are a follow-up, not part of M4. The fight logic
  itself is host-verified end to end.

## Census Hen (gameplay/bosses/census_hen.h, gameplay/boss_encounter.h)

Second regional boss, Portland Street ledger office. A meticulous chicken
auditor with a ledger, a stamp, and an unshakeable belief that every bowl
must be counted. State machine: Approach (60 ticks) -> Telegraph ->
Execute -> Recovery -> Approach. Attack selection is weighted and
contextual (near: Temporary Audit 5; far: Unpaid Balance 5, Red Tape 4)
with no immediate repeat. Registry timings: audit 30/180/30, balance
45/60/30, tape 45/90/45.

- Temporary Audit: a circular audit zone (radius 2.0) is marked on the
  target at Telegraph. During the 180-tick execution anyone inside is
  stunned (0 damage). Counterplay: leave the marked circle.
- Unpaid Balance: a debt orb appears on the target. If it is still unpaid
  at execute tick 30 it detonates (damage 10, radius 2.0). Counterplay:
  throw an egg at the orb to pay the balance; the paying egg is consumed
  and never reaches the boss (the encounter's ventPanelAt hook).
- Red Tape: two tape bands (half-width 0.6) are laid across the target's
  line. During the 90-tick execution anyone inside a band is poisoned
  (one dose, 0 direct damage). Counterplay: step out of the bands.

## Glassbeak (gameplay/bosses/glassbeak.h, gameplay/boss_encounter.h)

Third regional boss, Worcester Common glass garden. A chicken made of
living glass, refracting the Common's light into sharp lines. State
machine: Approach (60 ticks) -> Telegraph -> Execute -> Recovery ->
Approach. Attack selection is weighted and contextual (near: Prism Walk
5; far: Shattered Path 5, Fractured Horizon 4) with no immediate repeat.
Registry timings: horizon 60/90/45, prism 45/60/30, shattered 60/90/45.

- Fractured Horizon: a fracture line sweeps across the arena from z=-4
  to z=4.5 over the 90-tick execution (15 damage, band half-width 0.75).
  Counterplay: stay ahead of or behind the moving line; the encounter's
  hit mask limits it to one hit per player per sweep.
- Prism Walk: the Glassbeak blinks between three prism points
  ((-4,-2), (0,2), (4,-2)) at execute ticks 1, 21, 41, flashing as it
  lands (0 damage, stuns within 2.0 for that tick only). Counterplay:
  keep clear of the prism points while it walks.
- Shattered Path: five glass shards erupt along the line from the boss
  toward the target (1.5 apart). At execute tick 45 they shatter
  (18 damage, radius 1.0 each). Counterplay: step off the line.

## M5: world integration (gameplay/world.h, gameplay/session.h)

- The ledger office is at (-5, 2) on Portland Street
  (`kLedgerOfficeX/Z`, `DistrictWorld::nearLedgerOffice`, radius 2,
  Portland-only); the glass garden is at (5, 2) on Worcester Common
  (`kGlassGardenX/Z`, `DistrictWorld::nearGlassGarden`, radius 2,
  Common-only, clear of the Turtle Boy statue at the center and of the
  east gate). Square at either spot starts the fight from the exploration
  interact routing (checked before Turtle Boy and NPC talk).
- `Session::regional` is now a `RegionalFight` holder: a variant over
  the three encounter instantiations, with boss-agnostic accessors
  (`id()`, `defeated()`, `bossHealth()`, `arena()`, `step()`, ...), so no
  caller switches on the boss type. `startRegionalFight(BossId,
  presence)` starts any of the three (Kettle Warden 400+300/player,
  Census Hen 450+350, Glassbeak 500+350); `startKettleFight` is a thin
  wrapper kept for the existing call sites. Victory, wipe, and mastery
  drain are boss-agnostic: victory records defeat + restaurant
  liberation + reward + the seal + 100 XP per present player for
  whichever boss was fought.
- `worldText` takes two more optional liberation flags (Portland,
  Common); the JNI call in native.cpp passes the Census Hen and
  Glassbeak defeated states, so each street names its challenge until
  liberation, then the quiet spot.

## Verification (host only)

- tests/boss_registry_tests.cpp: 139 checks (registry, RTBOSS, RTDOMAIN, charge
  lifecycle; the override gate is tested by setting it false explicitly, and
  the unlock simulation restores it to its saved value afterwards).
- tests/kettle_warden_tests.cpp: 54 checks (state machine, all three attacks,
  encounter scaling, egg damage, burst damage, defeat, seal).
- tests/kettle_world_tests.cpp: 32 checks (pressure-house trigger, fight start,
  killing-egg victory with liberation + seal + XP, RTBOSS roundtrip,
  no re-challenge after defeat, party wipe with re-challenge).
- tests/census_glassbeak_tests.cpp: 108 checks (both state machines, all six
  attacks, encounter scaling, egg damage, detonation/audit/shatter damage,
  egg-paid balance, once-per-sweep line, defeat, both seals).
- tests/census_glassbeak_world_tests.cpp: 53 checks (ledger-office and
  glass-garden triggers, fight starts, killing-egg victories with liberation
  + seals + XP, two seals in one session, RTBOSS roundtrip, no re-challenge
  after defeat, party wipe with re-challenge).
- Full regression: 48/48 green, HOST_BENCH_CHECKSUM=2740.

## Not yet built

M6+ pigs, seals campaign structure, Ramen
Convergence, Domain charge wiring into Session (RTDOMAIN worldDay is not yet
synced from the WorldClock; no rest-for-new-day path exists yet), final Golden
Chicken rematch, the Susano choice and its five stages, full campaign
regression, Android optimization. Session already holds BossProgress and
DomainState with RTBOSS/RTDOMAIN JNI persistence (Living Worcester
integration); what is missing is the gameplay wiring that starts regional
encounters for bosses beyond the Warden and the Convergence unlock.
