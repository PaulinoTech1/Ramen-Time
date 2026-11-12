# Boss Catalog (branch: main)

Status: Milestones 2, 3, 4, 5, 6, 7, 8, 9, and 10 of the Fifteen Chickens / Susano directive are
implemented and host-tested. Milestones 11+ are not yet built. Fourteen Seals
M1 (Rail Conductor), M2 (Brine Matriarch), M3 (Chalk Comb), M4 (Lattice Bantam), M5 (Blizzard Broody), M6 (Orchard Hen), M7 (Chimney Rooster), M8 (Bellringer), M9 (Archivist Chick), M10 (Broth Broker), and M11 (Lantern Fowl) are implemented and host-tested;
M12 (Integration) and M13 (Campaign) are host-tested (see the M12 and M13 sections below). Nothing here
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

## The Rail Conductor (Fourteen Seals M1; gameplay/bosses/rail_conductor.h, gameplay/boss_encounter.h)

Fourth regional boss, Union Station platform. An enormous chicken in a
conductor's cap, obsessed with timetables, platforms, and the sacred
schedule. State machine: Approach (60 ticks, walks toward the nearest
player at 0.03/tick) -> Telegraph -> Execute -> Recovery -> Approach.
Attack selection is weighted and contextual (Departure Window 4,
Platform Transfer 3-4, Missed Connection 3-4) with no immediate repeat.
Registry timings: departure 60/120/45, transfer 45/90/45, missed
60/90/60. HP 550 solo, +350 per extra player (the ladder continues
400/450/500/550).

- Departure Window: three lanes (one on the target player, two offset
  by 3, clamped to the arena) are marked during the telegraph. At
  execute tick 60 the lanes discharge (20 damage, lane half-width 0.6).
  Counterplay: stand between the lanes.
- Platform Transfer: two safe corridors (half-width 1.0) wait at the
  arena edges during the telegraph and shift to the marked center
  positions (-1.5, +1.5) at execute entry. During the 90-tick execute,
  being outside both corridors is dangerous (10 damage, once per attack
  via the encounter hit mask). Counterplay: move into a marked corridor
  during the 45-tick telegraph.
- Missed Connection: the Conductor records its departure point, then
  hurries toward the target player (0.12/tick). At execute tick 45 a
  delayed strike lands at the departure point (22 damage, radius 2).
  Counterplay: do not stand where the Conductor was standing when the
  attack began.

Folklore: karakasa-obake, the one-eyed hopping paper umbrella of
Edo-period picture books and card games. The tradition is visual, not a
folktale: there are almost no legends behind it, and no classical text
calls the umbrella a tsukumogami (modern books often do), so the
in-game note says "often called a tsukumogami". Intro joke: "You are
seven minutes behind schedule." / "We just got here." / "Then you are
seven minutes late to being early." / "FOUR EGGS? THAT REQUIRES AN
EXPRESS TRANSFER." Victory: "You have disrupted the entire regional
timetable." ... "Actually, we're ahead of schedule."

## The Brine Matriarch (Fourteen Seals M2; gameplay/bosses/brine_matriarch.h, gameplay/boss_encounter.h)

Fifth regional boss, Quinsigamond Lake shallows. A kappa elder in a
wide-brimmed hat, standing knee-deep in the shallows with a broth bowl
balanced on her head, testing every bowl's salinity against a moral
theory of brine. State machine: Approach (60 ticks, walks toward the
nearest player at 0.03/tick) -> Telegraph -> Execute -> Recovery ->
Approach. Attack selection is weighted and contextual (near: Salinity
Front 5; far: Undertow Spoon 5, Floating Islands 4) with no immediate
repeat. Registry timings: salinity 60/120/45, undertow 45/90/45,
islands 60/90/45. HP 600 solo, +350 per extra player (the ladder
continues 400/450/500/550/600).

- Salinity Front: a front line sweeps across the arena in x from -6 to
  +6 over the 120-tick execution (12 damage, band half-width 0.75, once
  per player per sweep via the encounter hit mask). Counterplay: stay
  ahead of or behind the moving front.
- Undertow Spoon: a whirlpool (radius 2.5) is marked at the target's
  position at Telegraph. During the 90-tick execution the undertow drags
  loose eggs toward the whirlpool (the encounter's suction hook, 0.5/tick
  within 4.0). At execute tick 45 the spoon scoops the whirlpool's center
  (18 damage, radius 2.0, one tick). Counterplay: leave the marked
  whirlpool; do not let the undertow eat your eggs.
- Floating Islands: three islands (radius 1.2) appear on the target's
  line at Telegraph and drift +x at 0.02/tick during the 90-tick
  execution. Anyone standing on an island is stunned (0 damage, one stun
  per player per attack via the encounter hit mask). Counterplay: step
  off the islands. The islands are cucumber garnish and tofu rafts, never
  solid ground.

Folklore: kappa, the river beings of Japanese folklore, recognizable by
the bowl of water on their heads (the sara): spill it and they lose
their strength. They love cucumbers and sumo, and in some regions people
still offer them cucumbers at rivers. The Matriarch's head-dish is a bowl
of broth: a kappa whose dish must stay full maps directly onto broth
discipline. The game keeps her a regulator, not a deity (the suijin
water-deity worship is regional and real), and uses none of the drowning
or child material and none of the shirikodama. Intro line: "The Brine
Matriarch tests the broth. Your salinity is 0.3 percent under."
Victory: the lake is still and the broth is balanced, for now.

## M2 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Quinsigamond Lake is the tenth area (AreaId::QuinsigamondLake, index
  9), the east end of the outdoor chain: Southbridge Street's east gate
  leads to it, and it has no east gate. The real lake is four miles long
  between eastern Worcester and western Shrewsbury, rowed since 1857 with
  a 2,000-meter course at Regatta Point (Mass.gov, City of Worcester
  Lakes and Ponds Program); the game uses the four miles, the 1857
  rowing, and the 2,000-meter course, and asserts no acreage (sources
  disagree: 475 vs 772 vs 800). RTWORLD 6 with v5 migration (the lake
  starts unvisited; v1-v4 migrations extended the same way).
- The shallows are at (5, 2) on the lake's east side south
  (`kLakeShallowsX/Z`, `DistrictWorld::nearLakeShallows`, radius 2,
  lake-only), 11.5 from the west gate, so no gate guard is needed. Square
  there starts the fight; the branch routes in the exploration interact
  loop. After the Matriarch is beaten the shallows are quiet and the
  trigger does not re-arm.
- `worldText` takes an optional `brineLiberated` flag; the JNI call in
  native.cpp passes the Brine Matriarch defeated state, so the lake names
  the shallows challenge until liberation. `bossMapArea` maps the
  Matriarch to Quinsigamond Lake. The intro def is
  `brine_matriarch_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE BRINE MATRIARCH TESTS THE BROTH").
  The map's drawMap row in native.cpp now holds ten boxes (spacing 1.7
  from -7.65, so the row still fits the panel); UNVERIFIED on device.
- The encounter is the standard regional wrapper (600+350/player);
  victory records defeat + lake liberation + reward + the brine seal +
  100 XP per present player, and the regional revive and Domain/revive
  input priority from M1 apply unchanged (the capabilities are
  per-encounter and the Matriarch allows revive, cure, and Domain).

## The Chalk Comb (Fourteen Seals M3; gameplay/bosses/chalk_comb.h, gameplay/boss_encounter.h)

Sixth regional boss, the geometry hall on Worcester Common's south side,
a short walk down Main Street from Clark University. A kitsune trickster
in a chalk-dusted academic gown, armed with a piece of chalk and a proof
nobody asked for. State machine: Approach (60 ticks, walks toward the
nearest player at 0.03/tick) -> Telegraph -> Execute -> Recovery ->
Approach. Attack selection is weighted and contextual (near: Triangle
Inequality 4; far: Non-Euclidean Detour 4, Proof by Contradiction 3) with
no immediate repeat. Registry timings: triangle 75/90/45, detour 45/60/30,
proof 60/60/45. HP 550 solo, +350 per extra player (the ladder continues
400/450/500/550/550/600).

- Triangle Inequality: the fox draws a triangle (itself, the target, and a
  third vertex perpendicular to that line, 3 units off) and marks the
  shortcut, the direct side from itself to the target, as a lane (width
  1.2). At execute tick 60 the shortcut discharges (22 damage, once).
  The triangle inequality says the direct path is shortest; the fox's
  chalk says otherwise, and the chalk is a lie. Counterplay: do not stand
  on the direct line between the fox and the target. The lane is fixed for
  the attack.
- Non-Euclidean Detour: the fox draws a chalk loop (a circle, radius 2.5)
  at the target's position. During the 60-tick execution anyone inside
  the loop is led astray: the fox grabs them and shoves them along its
  direction by 4 (0 damage, once per player per attack via the encounter
  hit mask). The classic kitsune trick, leading travellers astray, as a
  displacement. Counterplay: step out of the loop. No control inversion:
  the player's inputs are never remapped or reversed.
- Proof by Contradiction: the fox marks three steps (chalk circles,
  radius 1.5) on the target's line and claims a proof. One step is false:
  its chalk is broken (a gap in the circle, a shape tell, never
  color-only). The false step is chosen deterministically by the LCG seed.
  At execute tick 30 the true steps discharge (15 damage, radius 1.5,
  once) and the false step is safe, because the proof breaks there.
  Counterplay: read the chalk, stand on the broken circle.

Folklore: kitsune, the fox spirits of Japanese folklore, famed for
shapeshifting and for leading travellers astray with illusions, a trick
recorded in tales from the 9th-century Nihon Ryoki onward. The wild
trickster foxes (yako / nogitsune) are the ones who enjoy the joke; the
good foxes (zenko) serve the kami Inari as messengers. The Chalk Comb is
firmly the second kind. No shrine imagery, no fox statues as messengers,
no sacred language, no femme-fatale seductress framing, no possession
(kitsunetsuki) as a mechanic, and no claim that foxes are Inari. The
"divided by zero" joke works because it makes the fox's own logic the
punchline, not the tradition. Intro line: "The Chalk Comb looks up from
its proof. \"You divided by zero. THAT STEP WAS LEFT AS AN EXERCISE.\""
Victory: the hall is quiet and the proof is finished, for now.

## M3 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Clark University is not a modeled area. The geometry hall is a lecture
  hall at Clark, reached by a short walk down Main Street from the Common,
  so the trigger sits on Worcester Common's south side at (0, 3)
  (`kGeometryHallX/Z`, `DistrictWorld::nearGeometryHall`, radius 2,
  Common-only), toward Main Street and Clark. The Truffle House sits 5.10
  away, the Convergence circle 7.07 away, Mechanics Hall 5.39 away,
  Turtle Boy 3.0 away, the Burnside plaque 2.83 away (outside the trigger
  radius, so the plaque still reads from its own spot), and the east gate
  7.16 away, so no landmark, plaque, or gate conflict exists and no gate
  guard is needed. Square there starts the fight; the branch routes in
  the exploration interact loop. After the Comb is beaten the hall is
  quiet and the trigger does not re-arm.
- `worldText` takes an optional `chalkLiberated` flag; the JNI call in
  native.cpp passes the Chalk Comb defeated state, so the Common names
  the geometry hall challenge until liberation. `bossMapArea` maps the
  Comb to Worcester Common. The intro def is `chalk_comb_intro`
  (regional entrance, group Dodge 60 ticks, non-lethal, display title
  "THE CHALK COMB DIVIDES BY ZERO"). kCinematicDefs grows 12 to 13.
- The encounter is the standard regional wrapper (550+350/player);
  victory records defeat + hall liberation + reward + the axiom seal +
  100 XP per present player, and the regional revive and Domain/revive
  input priority from M1 apply unchanged.

## The Lattice Bantam (Fourteen Seals M4; gameplay/bosses/lattice_bantam.h, gameplay/boss_encounter.h)

Seventh regional boss, the machine shop on Norwich Street's south-east
side, a short walk from Worcester Polytechnic Institute. A chicken
engineer in a machine-shop apron, obsessed with finite elements, load
paths, and tolerance stack-up. Its "web" is noodle lattice: it builds
bridges out of noodles and demands a structural analysis of every bowl.
State machine: Approach (60 ticks, walks toward the nearest player at
0.03/tick) -> Telegraph -> Execute -> Recovery -> Approach. Attack
selection is weighted and contextual (near: Load-Bearing Error 4; far:
Kinematic Chain 4, Tolerance Stack 3) with no immediate repeat. Registry
timings: load 75/90/60, chain 60/120/45, tolerance 60/90/45. HP 600
solo, +350 per extra player (the ladder continues
400/450/500/550/550/600/600).

- Load-Bearing Error: the Bantam lays three noodle beams (lanes, width
  1.2) across the target's line. One beam is the load-bearing member: it
  sags visibly (a shape tell, never color-only) and is chosen
  deterministically by the LCG seed. At execute tick 60 the load-bearing
  beam collapses (25 damage, once). The other two beams hold.
  Counterplay: do not stand on the sagging beam. The beams are fixed for
  the attack.
- Kinematic Chain: the Bantam extends a chain of three linked joints
  (circles, radius 1.2) that sweeps across the arena in x from -6 to +6
  over the 120-tick execution (0.1/tick). Anyone in the chain's path
  takes 18 damage, once per player per sweep via the encounter hit mask.
  Counterplay: stay ahead of or behind the moving chain, or step out of
  its row.
- Tolerance Stack: the Bantam marks three tolerance zones (circles,
  radius 1.5) on the target's line. Each zone alone is within spec and
  safe. Where two or more zones overlap, the errors stack and the
  tolerance is exceeded: that overlap is dangerous. At execute tick 45
  the stack-up zone discharges (15 damage, once). Counterplay: stand
  where at most one zone covers you, or off the zones entirely.

Folklore: jorogumo, the spider of Edo-period tales that, after four
hundred years, takes a woman's form and binds its victims in silk, first
recorded in the 1677 collection Tonoigusa and fixed in print by Toriyama
Sekien in 1776. Ramen Time keeps only the silk and the patience: its
Bantam builds noodle bridges and demands a structural analysis of every
bowl. The seductive-woman lure is fenced off entirely (no lure, no older
kanji meaning as a joke); the Bantam is a chicken engineer, and its web
is noodle lattice. Intro line: "The Lattice Bantam does not look up from
its lattice. \"Your bowl has a load-bearing error. I have marked it.\""
Victory: the shop is quiet and the lattice holds, for now.

## M4 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Worcester Polytechnic Institute is not a modeled area. The machine shop
  is a shop at WPI, reached by a short walk from Norwich Street, so the
  trigger sits on Norwich Street's south-east side at (3, 3)
  (`kMachineShopX/Z`, `DistrictWorld::nearMachineShop`, radius 2,
  Norwich-only), toward WPI. The American Antiquarian Society sits 5.83
  away and the east gate to Worcester Common 4.61 away, so no landmark or
  gate conflict exists and no gate guard is needed. Square there starts
  the fight; the branch routes in the exploration interact loop. After the
  Bantam is beaten the shop is quiet and the trigger does not re-arm.
- `worldText` takes an optional `latticeLiberated` flag; the JNI call in
  native.cpp passes the Lattice Bantam defeated state, so Norwich Street
  names the machine shop challenge until liberation. `bossMapArea` maps
  the Bantam to Norwich Street. The intro def is
  `lattice_bantam_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE LATTICE BANTAM CHECKS THE LOAD PATH").
  kCinematicDefs grows 13 to 14.
- The encounter is the standard regional wrapper (600+350/player);
  victory records defeat + shop liberation + reward + the lattice seal +
  100 XP per present player, and the regional revive and Domain/revive
  input priority from M1 apply unchanged.

## The Blizzard Broody (Fourteen Seals M5; gameplay/bosses/blizzard_broody.h, gameplay/boss_encounter.h)

Eighth regional boss, the Elm Park snowfield on Worcester Common's
north side, a short walk west along Highland Street. A yuki-onna of a
chicken: tall, white, quiet, dignified, and cold. It does not shriek or
gloat. It freezes travellers with its breath and leads them astray in
the whiteout, and it spares the ones who are warm. State machine:
Approach (60 ticks, walks toward the nearest player at 0.03/tick) ->
Telegraph -> Execute -> Recovery -> Approach. Attack selection is
weighted and contextual (near: Snowpack 4; far: Whiteout Pursuit 4, Ice
Shear 3) with no immediate repeat. Registry timings: snowpack 60/120/45,
whiteout 45/90/45, ice shear 60/90/45. HP 650 solo, +350 per extra
player (the ladder continues 400/450/500/550/550/600/600/650).

- Snowpack: the Broody lays a deep snowpack (a circle, radius 2) at the
  target's position. At execute tick 60 the snowpack discharges (10
  damage, once). Counterplay: step out of the snowpack. The snowpack is
  fixed for the attack.
- Whiteout Pursuit: the Broody raises a whiteout (a blinding snowstorm,
  a circle, radius 2.5) that pursues the target player, moving toward
  them at 0.05/tick during the 90-tick execution. At execute tick 45 the
  whiteout discharges (15 damage, once). The counterplay is the warm
  zones: two steaming bowls on the ground at (-4,2) and (4,-2) (radius
  1). If the target reaches a warm zone, the whiteout melts and the
  pursuit ends with no damage. Counterplay: run to a warm zone.
- Ice Shear: the Broody draws a shear line (a line, width 1.2) across
  the whole arena through the target, in the direction of the boss's
  facing. At execute tick 45 the shear line discharges (20 damage,
  once). Counterplay: step off the line (move perpendicular to it).

Folklore: yuki-onna, the snow woman, has haunted Japan's snow country
since at least the 15th century, appearing as a tall figure in white who
freezes travellers with her breath. The best-known tale, retold by
Lafcadio Hearn in 1904, ends not in murder but in mercy: she spares a
man for his children's sake and melts away. Ramen Time's Broody keeps
the cold, the quiet, and the mercy. No sexualized "ghost bride" framing,
and Hearn's tale is not presented as the ancient original; it is a 1904
retelling of a village legend. Intro line: "The Blizzard Broody does
not turn. \"Still warm. ... You've done well. For once, a chicken does
not insult the player.\"" Victory: the snowfield is quiet and the cold
lifts, for now.

## M5 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Elm Park is not a modeled area. The snowfield is a snowfield at Elm
  Park, reached by a short walk west along Highland Street from the
  Common, so the trigger sits on Worcester Common's north side at (0,
  -3.5) (`kElmParkX/Z`, `DistrictWorld::nearElmPark`, radius 2,
  Common-only), toward Highland Street and Elm Park. The first spot
  tried was (-2,-3), but it sat 1.0 from the 1850 convention marker
  (-2,-2), inside the trigger radius, so it would have swallowed the
  marker read (the M3 placement bug). At (0,-3.5) the 1850 convention
  marker and Mechanics Hall both sit 2.5 away, Turtle Boy 3.5 away, the
  Burnside plaque 4.92 away, the Elm Park marker 5.85 away, and the
  geometry hall 6.5 away, so no landmark, plaque, or gate conflict
  exists and no gate guard is needed. Square there starts the fight; the
  branch routes in the exploration interact loop. After the Broody is
  beaten the snowfield is quiet and the trigger does not re-arm.
- `worldText` takes an optional `blizzardLiberated` flag; the JNI call in
  native.cpp passes the Blizzard Broody defeated state, so Worcester
  Common names the Elm Park snowfield challenge until liberation.
  `bossMapArea` maps the Broody to Worcester Common. The intro def is
  `blizzard_broody_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE BLIZZARD BROODY BRINGS THE WHITEOUT").
  kCinematicDefs grows 14 to 15.
- The encounter is the standard regional wrapper (650+350/player);
  victory records defeat + snowfield liberation + reward + the winter
  seal + 100 XP per present player, and the regional revive and
  Domain/revive input priority from M1 apply unchanged.

## The Orchard Hen (Fourteen Seals M6; gameplay/bosses/orchard_hen.h, gameplay/boss_encounter.h)

Ninth regional boss, the Green Hill Park orchard on Quinsigamond Lake's
north-east side, a short walk north to Green Hill Park. A kodama's
gardener: she keeps the records, tends the scallions, and does not
forgive a harvest taken without asking. She is not a monster to be slain
for a tree; she is a guardian, and the fight is about the scallions
already taken, not about destroying trees. The felling curse is her
grievance, not a kill objective. She answers before you speak (the
kodama's echo). State machine: Approach (60 ticks, walks toward the
nearest player at 0.03/tick) -> Telegraph -> Execute -> Recovery ->
Approach. Attack selection is weighted and contextual (near: Root Claim
4; far: Harvest Cycle 4, Seed Exchange 3) with no immediate repeat.
Registry timings: root 60/90/45, harvest 75/90/45, seed 45/90/45. HP
650 solo, +350 per extra player (the ladder continues
400/450/500/550/550/600/600/650/650).

- Root Claim: the Hen claims the ground. Three root zones (circles,
  radius 1.5) rise on the target's line: the target, 3 left, 3 right.
  At execute tick 45 the roots rise (15 damage, once). The zones touch
  on the line (centers 3 apart, radius 1.5), so there is no gap on the
  line; the counterplay is to step off the line.
- Harvest Cycle: the Hen marks a harvest zone (a circle) at the target's
  position. The zone ripens during the execute, growing from radius 1
  to radius 2.5. At execute tick 45 the harvest discharges (18 damage,
  once). Counterplay: step out as it grows; the growth is the tell.
- Seed Exchange: the Hen sows three seeds (small circles, radius 1) at
  LCG-chosen positions in the arena. At execute tick 45 the seeds
  sprout (12 damage, once). Counterplay: avoid the three small zones.

Folklore: kodama are tree spirits of Japanese belief, recorded as tree
gods as early as the 8th-century Kojiki; cutting down their tree was
said to bring a curse, and sacred trees are still marked with rope
today. Ramen Time's Orchard Hen is their gardener: she keeps the
records, tends the scallions, and does not forgive a harvest taken
without asking. The small white rattling kodama are not folklore; they
are Hayao Miyazaki's 1997 design for Princess Mononoke, and they do not
appear here. Intro line: "The Orchard Hen answers before you speak.
\"The scallions were taken without asking. I have kept the ledger.\""
Victory: the orchard is quiet and the scallions are safe, for now.

## M6 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Green Hill Park is not a modeled area. The orchard is an orchard at
  Green Hill Park, reached by a short walk north from the lake, so the
  trigger sits on Quinsigamond Lake's north-east side at (3, -3)
  (`kOrchardX/Z`, `DistrictWorld::nearOrchard`, radius 2, Lake-only),
  toward Green Hill Park. The lake shallows sit 5.39 away and the west
  gate to Southbridge Street 9.96 away, so no landmark, plaque, or gate
  conflict exists and no gate guard is needed. The lake holds no other
  landmark, egg, or fixed NPC. Square there starts the fight; the branch
  routes in the exploration interact loop. After the Hen is beaten the
  orchard is quiet and the trigger does not re-arm.
- `worldText` takes an optional `orchardLiberated` flag; the JNI call in
  native.cpp passes the Orchard Hen defeated state, so Quinsigamond Lake
  names the orchard challenge until liberation. `bossMapArea` maps the
  Hen to Quinsigamond Lake. The intro def is `orchard_hen_intro`
  (regional entrance, group Dodge 60 ticks, non-lethal, display title
  "THE ORCHARD HEN KEEPS THE LEDGER"). kCinematicDefs grows 15 to 16.
- The encounter is the standard regional wrapper (650+350/player);
  victory records defeat + orchard liberation + reward + the harvest
  seal + 100 XP per present player, and the regional revive and
  Domain/revive input priority from M1 apply unchanged.

## The Chimney Rooster (Fourteen Seals M7; gameplay/bosses/chimney_rooster.h, gameplay/boss_encounter.h)

Tenth regional boss, the Vernon Hill chimneyworks on Southbridge
Street's south side, a short walk south to Vernon Hill. A tengu of a
chicken: crow-like, long-nosed, mountain-ascetic dress, a feather fan,
and an obsession with ventilation. It keeps the fan, the flight, and
the pride, and aims them all at steam. The yamabushi robes are a
respectful visual reference (the dress of a living religious practice);
the joke is in the Rooster's ventilation obsession, not in the religion.
It is an arrogant teacher, not a demon; the tradition is more layered
than that. State machine: Approach (60 ticks, walks toward the nearest
player at 0.03/tick) -> Telegraph -> Execute -> Recovery -> Approach.
Attack selection is weighted and contextual (near: Soot Curtain 4; far:
Chimney Draft 4, Flue Reversal 3) with no immediate repeat. Registry
timings: soot 45/90/45, draft 60/90/45, flue 60/90/45. HP 700 solo,
+350 per extra player (the ladder continues
400/450/500/550/550/600/600/650/650/700).

- Soot Curtain: the Rooster fans a curtain of soot (a wall, width 1.2)
  that sweeps across the arena in x from -6 to +6 over the 90-tick
  execution (0.133/tick). Anyone on the curtain takes 10 damage, once
  per player per sweep via the encounter hit mask. Counterplay: stay
  ahead of or behind the moving curtain, or step out of its row.
- Chimney Draft: the Rooster raises a draft (a column of air, a circle,
  radius 2) at the target's position. At execute tick 45 the draft
  discharges (12 damage, once) and shoves anyone inside along the
  Rooster's direction by 4 (the encounter's grab). Counterplay: step
  out of the draft zone.
- Flue Reversal: the Rooster marks a flue (a circle, radius 2.5) at the
  target's position. At execute tick 45 the flue reverses: it discharges
  (18 damage, once) to anyone OUTSIDE the flue, and the safe spot is
  INSIDE it. The usual rule (step out of the marked zone) is flipped.
  Counterplay: step INTO the flue zone.

Folklore: tengu are mountain beings of Japanese tradition, first
recorded in the 8th-century Nihon Shoki and long pictured as crow-like
or long-nosed figures in mountain-ascetic dress, carrying a feather
fan. Legend says one trained the young warrior Minamoto no Yoshitsune
in swordsmanship on Mt. Kurama. Ramen Time's Rooster keeps the fan, the
flight, and the pride, and aims them all at steam. Intro line: "The
Chimney Rooster fans the soot with one wing. \"Your flue is reversed. I
have marked it.\"" Victory: the flue is clear and the steam rises
straight, for now.

## M7 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Vernon Hill is not a modeled area. The chimneyworks is a chimney
  works on Vernon Hill, reached by a short walk south from Southbridge
  Street, so the trigger sits on Southbridge Street's south side at (0,
  3) (`kChimneyworksX/Z`, `DistrictWorld::nearChimneyworks`, radius 2,
  Street-only), toward Vernon Hill. Miss Ramen sits 7.07 away, Hurricane
  Betty's 7.07 away, the Totality wall 5.0 away, and the north gate to
  Portland Street 6.8 away, so no landmark, plaque, or gate conflict
  exists and no gate guard is needed. Square there starts the fight; the
  branch routes in the exploration interact loop. After the Rooster is
  beaten the flue is clear and the trigger does not re-arm.
- `worldText` takes an optional `chimneyLiberated` flag; the JNI call in
  native.cpp passes the Chimney Rooster defeated state, so Southbridge
  Street names the chimneyworks challenge until liberation.
  `bossMapArea` maps the Rooster to Southbridge Street. The intro def is
  `chimney_rooster_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE CHIMNEY ROOSTER FANS THE SOOT").
  kCinematicDefs grows 16 to 17.
- The encounter is the standard regional wrapper (700+350/player);
  victory records defeat + chimneyworks liberation + reward + the soot
  seal + 100 XP per present player, and the regional revive and
  Domain/revive input priority from M1 apply unchanged.

## The Bellringer (Fourteen Seals M8; gameplay/bosses/bellringer.h, gameplay/boss_encounter.h)

Eleventh regional boss, the Holy Cross bell tower on Worcester Common's
south-west side, a short walk west to the College of the Holy Cross. A
yamabiko of a chicken: the small mountain spirit blamed for echoes,
heard far more often than seen, and drawn by Toriyama Sekien in 1776 as
a shrugging, simian creature on a peak. It causes confusion, not harm.
Ramen Time makes the echo visible: its bell-rings come back as waves on
the floor, so no player needs to hear them to survive them. ALL
critical information is visual (the ring, the silence zone, the floor
pattern are shapes, not sounds). The Bellringer is a small, harmless,
mocking voice, not a god of echoes; no backstory is invented or
presented as traditional. State machine: Approach (60 ticks, walks
toward the nearest player at 0.03/tick) -> Telegraph -> Execute ->
Recovery -> Approach. Attack selection is weighted and contextual (near:
Bell Interference 4; far: Tolling Silence 4, Resonant Floor 3) with no
immediate repeat. Registry timings: bell 60/90/45, toll 45/60/30, floor
60/90/45. HP 750 solo, +350 per extra player (the ladder continues
400/450/500/550/550/600/600/650/650/700/750).

- Bell Interference: the Bellringer rings a bell, and the echo returns
  as a wave. A ring (an annulus) expands from the boss, radius 0 to 6
  over the 90-tick execution (0.067/tick). Anyone on the ring
  (|distance from the boss - wave radius| <= 0.6) takes 18 damage, once
  per player per ring via the encounter hit mask. Counterplay: step out
  of the ring's path (the player is safe inside it before it arrives,
  or outside it after it passes).
- Tolling Silence: the Bellringer tolls, and then there is silence. A
  silence zone (a circle, radius 2.5) at the target's position
  discharges at execute tick 45 (0 damage) and shoves anyone inside
  along the Bellringer's direction by 4 (the encounter's grab). The
  player takes no damage but is displaced. Counterplay: step out of the
  silence zone.
- Resonant Floor: the Bellringer makes the floor resonate. A large
  resonant zone (a circle, radius 3) at the target's position discharges
  at execute tick 45 (15 damage, once). Counterplay: step out of the
  large zone.

Folklore: the yamabiko is the small mountain spirit blamed for echoes
(heard, not seen; relatively harmless; causes confusion, not injury).
Sekien gave it illustrated form in Gazu Hyakki Yagyo (1776) as a small
simian creature (dog-monkey hybrid, gray fur, peach belly, arms
outstretched as if shrugging), and it appears in the c. 1660 Bakemono
no e scroll. Before the Edo period, mountain echoes were attributed to
natural causes (e.g., birds) rather than a spirit. The tradition is
thin (no story cycle, no named tale, no canonical behavior beyond
answering shouts), so the game invents freely around the one solid
motif (sound returned, altered). Intro line: "The Bellringer shrugs.
\"You rang. The echo is coming back.\"" Victory: the echo is still and
the bell is quiet, for now.

## M8 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- The College of the Holy Cross is not a modeled area. The bell tower
  is a bell tower at Holy Cross, reached by a short walk west from the
  Common, so the trigger sits on Worcester Common's south-west side at
  (-4, 4.5) (`kBellTowerX/Z`, `DistrictWorld::nearBellTower`, radius 2,
  Common-only), toward Holy Cross. The Truffle House sits 2.69 away,
  the Elm Park marker egg 3.20 away, the geometry hall 4.27 away, and
  the south gate to Kelley Square 4.06 away, so no landmark, plaque, or
  gate conflict exists and no gate guard is needed. Square there starts
  the fight; the branch routes in the exploration interact loop. After
  the Bellringer is beaten the echo is still and the trigger does not
  re-arm.
- `worldText` takes an optional `bellLiberated` flag; the JNI call in
  native.cpp passes the Bellringer defeated state, so Worcester Common
  names the bell tower challenge until liberation. `bossMapArea` maps
  the Bellringer to Worcester Common. The intro def is
  `bellringer_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE BELLRINGER RETURNS THE ECHO").
  kCinematicDefs grows 17 to 18.
- The encounter is the standard regional wrapper (750+350/player);
  victory records defeat + bell tower liberation + reward + the
  resonance seal + 100 XP per present player, and the regional revive
  and Domain/revive input priority from M1 apply unchanged.

## The Archivist Chick (Fourteen Seals M9; gameplay/bosses/archivist_chick.h, gameplay/boss_encounter.h)

Twelfth regional boss, the downtown library stacks on Kelley Square's
north-east side, a short walk north to the downtown library. A satori
of a chicken: a mountain yōkai of Hida and Mino that reads a
traveller's mind and speaks their thoughts aloud before they can, then
flees from anything truly unexpected. Toriyama Sekien named it in 1779,
from satoru, to perceive. Ramen Time's Archivist does the same with
your last few moves: change your pattern, and its model breaks. The
satori is harmless (Sekien stresses it does not purposefully harm
people, and flees from the genuinely unexpected); it is not evil, and
the game never reads the player's real thoughts. Fairness: the
Archivist inspects only observed recent movement and positioning, never
future inputs or private controller events. State machine: Approach (60
ticks, walks toward the nearest player at 0.03/tick) -> Telegraph ->
Execute -> Recovery -> Approach. Attack selection is weighted and
contextual (near: Recorded Footsteps 4; far: Margin Note 4, Revised
Edition 3) with no immediate repeat. Registry timings: footsteps
60/90/45, note 45/60/30, revised 45/120/45. HP 800 solo, +350 per
extra player (the ladder continues
400/450/500/550/550/600/600/650/650/700/750/800).

- Recorded Footsteps: the Archivist records where the target stood at
  the telegraph (a footstep zone, a circle, radius 2, fixed at the
  telegraph position). At execute tick 45 the recorded footsteps
  discharge (18 damage, once). The zone does NOT follow the target; it
  is where the target WAS. Counterplay: step out of the recorded zone
  (do not stand where you were at the telegraph).
- Margin Note: the Archivist writes a margin note (a note zone, a
  circle, radius 2.5) at the target's position. At execute tick 45 the
  note discharges (0 damage) and shoves anyone inside along the
  Archivist's direction by 4 (the encounter's grab). The player takes no
  damage but is displaced. Counterplay: step out of the note zone.
- Revised Edition: the Archivist issues a revised edition (a zone, a
  circle, radius 2) at the target's position. At execute tick 30 the
  edition is REVISED: the zone moves to the target's CURRENT position.
  At execute tick 45 the revised zone discharges (12 damage, once).
  Counterplay: keep moving (do not stand where you were at tick 30).

Folklore: the satori is a mountain yōkai of Hida and Mino that reads a
traveller's mind and speaks their thoughts aloud before they can, then
flees from anything truly unexpected. Toriyama Sekien named it in 1779,
from satoru, to perceive. The yōkai's name uses 覚 (perceive), not 悟り,
the Buddhist term for enlightenment; do not conflate them. The
"sudden, unexpected attack" counter is documented in the tradition.
Intro line: "The Archivist Chick does not look up. \"I have read your
last three moves. Change your pattern.\"" Victory: the record is
closed and the stacks are quiet, for now.

## M9 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- The downtown library is not a modeled area. The stacks are library
  stacks at the downtown library, reached by a short walk north from
  Kelley Square, so the trigger sits on Kelley Square's north-east side
  at (3, -3) (`kLibraryStacksX/Z`, `DistrictWorld::nearLibraryStacks`,
  radius 2, Square-only), toward the downtown library. The pork house
  sits 8.06 away, the west gate to Canal 9.96 away, the east gate to
  Southbridge Street 4.61 away, and the north gate to Worcester Common
  3.10 away, so no landmark, plaque, or gate conflict exists and no gate
  guard is needed. Square there starts the fight; the branch routes in
  the exploration interact loop. After the Archivist is beaten the
  record is closed and the trigger does not re-arm.
- `worldText` takes an optional `archiveLiberated` flag; the JNI call in
  native.cpp passes the Archivist Chick defeated state, so Kelley Square
  names the library stacks challenge until liberation. `bossMapArea`
  maps the Archivist to Kelley Square. The intro def is
  `archivist_chick_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE ARCHIVIST CHICK READS THE RECORD").
  kCinematicDefs grows 18 to 19.
- The encounter is the standard regional wrapper (800+350/player);
  victory records defeat + library stacks liberation + reward + the
  archive seal + 100 XP per present player, and the regional revive and
  Domain/revive input priority from M1 apply unchanged.

## The Broth Broker (Fourteen Seals M10; gameplay/bosses/broth_broker.h, gameplay/boss_encounter.h)

Thirteenth regional boss, the Shrewsbury Street trading floor on the
Market's south-east side, a short walk east to Shrewsbury Street. A
bake-danuki of a chicken: the supernatural form of the tanuki, Japan's
raccoon dog (a canid, not a raccoon or a badger), a shapeshifter
recorded as early as the 8th-century Nihon Shoki, famous for disguises,
belly-drumming, and tricks played purely for amusement. One grateful
tanuki even became a magic tea kettle. Ramen Time's Broker sells the
same trick at scale: broth futures, priced on nothing. The market
manipulation is a performance (the Broker's crashing chart is a tanuki
illusion); the belly-drum is a telegraph sound; the "temporary
correction" line is classic tanuki bluster. The dishonesty belongs to
this one fictional chicken, not to Japanese people or businesses
(tanuki are individuals with local names and cults, not a people). The
Broker NEVER permanently steals equipment: no attack removes a bowl, a
technique, or an ingredient. State machine: Approach (60 ticks, walks
toward the nearest player at 0.03/tick) -> Telegraph -> Execute ->
Recovery -> Approach. Attack selection is weighted and contextual
(near: Margin Call 4; far: Volatility Halt 4, Liquidity Crisis 3) with
no immediate repeat. Registry timings: margin 45/120/45, halt 30/120/30,
crisis 60/120/45. HP 850 solo, +350 per extra player (the ladder
continues 400/450/500/550/550/600/600/650/650/700/750/800/850).

- Margin Call: the Broker calls in a margin (a margin zone, a circle,
  radius 2) at the target's position. At execute tick 45 the margin
  call discharges (15 damage, once). Counterplay: step out of the
  margin zone (pay the margin by moving).
- Volatility Halt: the Broker halts trading (a halt zone, a circle,
  radius 2.5) at the target's position. At execute tick 45 the halt
  discharges (0 damage) and STUNS anyone inside (the encounter's stun;
  the player cannot act for 27 or 45 ticks, scaled by their build).
  The player takes no damage but is halted. Counterplay: step out of
  the halt zone.
- Liquidity Crisis: the Broker faces a liquidity crisis (a crisis zone,
  a circle, radius 3) at the target's position. At execute tick 45 the
  crisis discharges (0 damage) and shoves anyone inside along the
  Broker's direction by 4 (the encounter's grab). The player takes no
  damage but is liquidated (displaced). Counterplay: step out of the
  crisis zone.

Folklore: the bake-danuki is the supernatural form of the tanuki,
Japan's raccoon dog (a canid, not a raccoon or badger), a shapeshifter
recorded as early as the 8th-century Nihon Shoki, famous for disguises,
belly-drumming, and tricks played purely for amusement. One grateful
tanuki even became a magic tea kettle. The "eight disguises" saying is
folk wisdom, not a count. The oversized-scrotum imagery is Edo-period
art with a goldsmithing origin (pelts used to hammer gold leaf); it is
left entirely out of the game. Kachi-kachi Yama's cruelty is not
imported. Do not call tanuki raccoons or badgers. Intro line: "The
Broth Broker drums his belly. \"Broth futures, priced on nothing. A
temporary correction, I assure you.\"" Victory: the chart is still and
the trading floor is quiet, for now.

## M10 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Shrewsbury Street is not a modeled area. The trading floor is a
  trading floor on Shrewsbury Street, reached by a short walk east from
  the Market, so the trigger sits on the Market's south-east side at
  (5, 3) (`kTradingFloorX/Z`, `DistrictWorld::nearTradingFloor`,
  radius 2, Square-only), toward Shrewsbury Street. The counter sits
  7.77 away, the east gate to Canal 3.35 away, and the west gate to
  Portland Street 11.40 away, so no landmark, plaque, or gate conflict
  exists and no gate guard is needed. Square there starts the fight; the
  branch routes in the exploration interact loop. After the Broker is
  beaten the chart is still and the trigger does not re-arm.
- `worldText` takes an optional `brokerLiberated` flag; the JNI call in
  native.cpp passes the Broth Broker defeated state, so the Market names
  the trading floor challenge until liberation. `bossMapArea` maps the
  Broker to the Market. The intro def is `broth_broker_intro`
  (regional entrance, group Dodge 60 ticks, non-lethal, display title
  "THE BROTH BROKER SELLS THE FUTURE"). kCinematicDefs grows 19 to 20.
- The encounter is the standard regional wrapper (850+350/player);
  victory records defeat + trading floor liberation + reward + the
  broker seal + 100 XP per present player, and the regional revive and
  Domain/revive input priority from M1 apply unchanged.

## The Lantern Fowl (Fourteen Seals M11; gameplay/bosses/lantern_fowl.h, gameplay/boss_encounter.h)

Fourteenth regional boss, the Lincoln Square lantern house on Portland
Street's west side, a short walk north to Lincoln Square. A
chōchin-obake of a chicken: an old, torn, abandoned paper lantern
(chōchin, bamboo ribs and oiled washi) whose paper splits to reveal an
enormous eye, a long tongue, sometimes arms; generally mischievous
rather than dangerous, its trick is startling people. It is primarily
a visual tradition (Sekien's bestiaries and later prints) rather than
a folktale with a story cycle. The general tsukumogami doctrine
(objects receive souls after ~100 years) comes from the Muromachi
Tsukumogami-ki, which never names a lantern; the lantern is often
called a tsukumogami, not documented as one. The tradition's own moral
is mundane (respect neglected things), which fits the game's comedy
better than any invented rite. The Fowl takes that one joke seriously:
the lighting is perfect, and the flavor is none of its business. State
machine: Approach (60 ticks, walks toward the nearest player at
0.03/tick) -> Telegraph -> Execute -> Recovery -> Approach. Attack
selection is weighted and contextual (near: Lantern Judgment 4; far:
Extinguished Path 4, Final Illumination 3) with no immediate repeat.
Registry timings: judgment 60/90/45, path 45/90/45, illumination
75/120/60. HP 900 solo, +350 per extra player (the ladder continues
400/450/500/550/550/600/600/650/650/700/750/800/850/900).

- Lantern Judgment: the Fowl opens its great eye and marks a judgment
  zone (a circle, radius 2) at the target's position. At execute tick
  45 the judgment discharges (20 damage, once). Counterplay: step out
  of the judgment zone (do not stand in the eye's gaze). The judgment
  zone is a shape, not a color.
- Extinguished Path: the Fowl extinguishes the path (a dark line, a
  line from the Fowl through the target in the Fowl's facing direction,
  half-width 0.6). At execute tick 45 the extinguished path discharges
  (10 damage, once). Counterplay: step off the line. The extinguished
  path is a shape (a line), not a color.
- Final Illumination: the Fowl's final illumination (the great reveal,
  "Behold") marks a large illumination zone (a circle, radius 3.5) at
  the target's position. At execute tick 45 the illumination discharges
  (25 damage, once). Counterplay: step out of the large zone. The
  illumination zone is a shape, not a color.

Folklore: the chōchin-obake is a haunted paper lantern: an old, torn
lantern whose split paper opens into a great eye and a long tongue. It
belongs to the tsukumogami (often called a tsukumogami, not documented
as one), everyday objects said to wake after a century of use, more
prankster than monster. The 100-year rule is not presented as the
lantern's documented personal history. No "sacred lantern ritual" is
invented; chōchin are everyday objects. Do not use the Oiwa claim
(Hokusai's Hyaku Monogatari featuring a woman named Oiwa becoming a
chōchin-obake is unverified; Oiwa is the vengeful ghost of Tōkaidō
Yotsuya Kaidan, and her face appearing in a lantern is a kabuki stage
effect, not a transformation into a lantern yōkai). Intro line: "The
Lantern Fowl opens its great eye. \"Behold. The lighting is
perfect.\"" Victory: the lantern is dark and the lantern house is
quiet, for now.

## M11 (Fourteen Seals): world integration (gameplay/world.h, gameplay/session.h)

- Lincoln Square is not a modeled area. The lantern house is a lantern
  house at Lincoln Square, reached by a short walk north from Portland
  Street, so the trigger sits on Portland Street's west side at (-5,
  -2) (`kLanternHouseX/Z`, `DistrictWorld::nearLanternHouse`, radius 2,
  Square-only), toward Lincoln Square. The ledger office sits 4.00
  away, Union Station 10.00 away, the rail platform 10.77 away, the
  Salisbury Mansion marker 7.00 away, and the west gate to Worcester
  Common 2.50 away, so no landmark, plaque, or gate conflict exists and
  no gate guard is needed. Square there starts the fight; the branch
  routes in the exploration interact loop. After the Fowl is beaten the
  lantern is dark and the trigger does not re-arm.
- `worldText` takes an optional `lanternLiberated` flag; the JNI call
  in native.cpp passes the Lantern Fowl defeated state, so Portland
  Street names the lantern house challenge until liberation.
  `bossMapArea` maps the Fowl to Portland Street. The intro def is
  `lantern_fowl_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE LANTERN FOWL OPENS ITS EYE").
  kCinematicDefs grows 20 to 21.
- The encounter is the standard regional wrapper (900+350/player);
  victory records defeat + lantern house liberation + reward + the
  lantern seal + 100 XP per present player, and the regional revive and
  Domain/revive input priority from M1 apply unchanged.

## M12 (Fourteen Seals): integration — all regional bosses work together (tests/fourteen_seals_integration_tests.cpp)

One Session defeats all fourteen regional chickens in registry order
(Kettle Warden first, Lantern Fowl last), through their world triggers,
and the campaign layer tracks the sweep: the seal count grows 1 to 14,
nextSealBoss advances to the next unbeaten regional after each victory
(BossId::Count after the fourteenth), the campaign milestones flip at
the right counts (first seal at 1, half the seals at 7, all seals at
14), the final Golden Chicken rematch opens only at 14 seals, the
Ramen Convergence does not open until the Golden rematch is won, the
Susano secret gate does not open until the Convergence is done and the
Domain is spent on the final Golden, a beaten boss cannot be
challenged again even in the same Session, and RTBOSS round-trips the
full fourteen-seal record. The world text goes quiet everywhere when
all fourteen seals are won: the Market (Broth Broker), Portland Street
(Census Hen, Rail Conductor, Lantern Fowl), Worcester Common
(Glassbeak, Truffle Tyrant, Chalk Comb, Blizzard Broody, Bellringer),
and Kelley Square (Chashu Emperor, Archivist Chick) all offer no
challenge when fully liberated. No boss's trigger swallows another
boss's trigger: each trigger starts its own fight, and the sweep
itself is the proof (fourteen triggers in one Session, no misfire).
The integration suite is 246 checks.

## M13 (Fourteen Seals): campaign — complete the fourteen-seal playthrough (tests/fourteen_seals_campaign_tests.cpp)

One Session plays the whole endgame chain through the real triggers
and fights, not constructed state: the fourteen seals (through their
world triggers, the M12 sweep abbreviated here), the final Golden
Chicken rematch (first win, through the Market trigger at the west
side (-5,-2)), the Ramen Convergence (seven bowls, through the Common
trigger at the convergence circle (5,-2), the only Domain unlock), the
final Golden Chicken rematch again with the Domain spent (through the
Market trigger, the secret-gate condition), the Susano choice (offer
then accept, through the Common trigger), and the Susano Chicken fight
(victory unlocks THE FIFTH BOWL and shows the ending line "YOU HAVE
DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO LOSE."). The rematch
stays open after defeat, so the party returns with the Domain after
the Convergence to earn the secret gate. The Domain edge fires only
inside the fight, not during the entrance cinematic, so the test
resolves the intro before spending the Domain (a test-side ordering
fix, not a game change). Save round-trip: RTBOSS, RTQUEST, RTCONVERGE,
and RTDOMAIN carry the full playthrough state (fourteen seals, Golden
defeated, Convergence complete, Domain unlocked and used on the final
Golden, Susano defeated, THE FIFTH BOWL), and the loaded records keep
the secret gate open. The campaign suite is 145 checks.

## M1 (Fourteen Seals): world integration, revive, and the Domain/revive input priority

- The platform is at (5, 2) on Portland Street (`kRailPlatformX/Z`,
  `DistrictWorld::nearRailPlatform`, radius 2, Portland-only), 4.0 from
  the Union Station examine (5, -2) and 2.5 from the east gate (6.5,
  0). Square there starts the fight; the branch routes before the Union
  Station examine, and the Conductor guards the east gate (see
  kGateGuards): the party cannot travel to the Market until the
  Conductor is beaten. After the
  Conductor is beaten the platform is quiet and the examine works.
- `worldText` takes an optional `railLiberated` flag; the JNI call in
  native.cpp passes the Rail Conductor defeated state, so Portland
  Street names the platform challenge until liberation. `bossMapArea`
  maps the Conductor to Portland Street. The intro def is
  `rail_conductor_intro` (regional entrance, group Dodge 60 ticks,
  non-lethal, display title "THE RAIL CONDUCTOR CHECKS THE TIMETABLE").
- Regional revive: `Arena::allowRevive` (default false) enables the
  revive/cure block in a regional (non-combat) arena; the encounter sets
  it via `EncounterCapabilities { allowRevive, allowPoisonCure,
  allowDomain }` (revive and cure share one 90-tick Square hold, so the
  cure flag rides with revive in the Arena block). A downed teammate
  revives to 50 HP with 60 protection ticks.
- The regional arena's events are cleared once per tick in
  `Session::stepRegionalFight`: the main arena gets clearEvents() once
  per frame from native.cpp, but no caller cleared the regional arena's
  events, so without this the revive guard's (events&(32|2))==0 check
  would latch forever after the helper's first egg throw or damage
  taken. The Java side reads events only from the main arena today, so
  nothing is lost.
- Domain/revive input priority: Square spends the daily Domain charge
  in a regional fight, and the same press starts a revive or cure when
  a downed or poisoned teammate is within revive range (1.75 units) of
  the interacting player. `RegionalFight::reviveTargetInRange` (a revive
  already in progress, or a fresh in-range target for a held interact)
  suppresses the Domain edge for that tick; the hold still updates
  domainUseHeld, so release Square and press it again to spend the
  charge. One press never both revives and spends.
- Android presentation (the former M1 remaining item) is now
  implemented in code, HOST_TESTED for its data path, and
  IMPLEMENTED_UNVERIFIED on the device: native.cpp draws the regional
  fight first (`drawRegionalFight()`: regional arena players and eggs,
  a fixed 1.8-tall boss box with Telegraph/Execute state rings and a
  health bar from `RegionalFight` accessors), the 55-float snapshot is
  fed from the regional arena when active, and the Java header names
  the active boss from the registry (`regionalBossName()`). Host suite
  `tests/regional_presentation_tests.cpp` (49 checks) covers the
  accessors and the registry names. Follow-up: per-attack telegraph
  geometry is not drawn yet; the ring marks the boss's state, not the
  exact damage region. Pixel rendering is Boss's validation.
- Guard (L1) is a held native input, not a soy-menu shortcut:
  `Input.guard` (slot 10 of the 44-float packet) braces the player.
  Direct boss damage is halved in the opening arena and in regional
  encounters, no egg leaves a guarding hand, a charged release is
  deferred until Guard lifts, movement is unchanged, poison is never
  reduced, and cancel, disconnect, and stun all clear the guard.
  Host suite `tests/guard_tests.cpp` (28 checks).
- Defect-fix verification (DM-01 fixes, this push): full regression
  107/107 green, HOST_BENCH_CHECKSUM=2731 unchanged (new suites:
  guard 28, display_scaling 13, regional_presentation 49,
  world_map extended to 67).
- Phase 2 verification (MAKE IT WORK Phase 2, later push): full regression
  111/111 green, HOST_BENCH_CHECKSUM=2731 unchanged (new suites:
  qf_input_cancel 18, qf_attack_coverage 32, qf_map_navigation 29,
  qf_cross_system 75; qf_accessibility extended to 12 with reduced-motion
  behavior; QF overall PASS_WITH_FINDINGS, the P1 per-character ledger
  finding now surfaced instead of hidden inside PASS).
- PIG-03 verification (Truffle Tyrant rework, later push): full regression
  112/112 green, HOST_BENCH_CHECKSUM=2731 unchanged (new suite
  truffle_trial 109; regional_presentation extended to 58 with the four
  PIG-03 accessors; pigs 142 and pig_difficulty 18 pass unchanged).

## M6: the three pigs (gameplay/bosses/chashu_emperor.h, tonkotsu_titan.h, truffle_tyrant.h)

Optional bosses, no seals, not campaign-required. Each is a
deterministic timer state machine on the Golden Chicken pattern
(Approach 60 ticks -> Telegraph -> Execute -> Recovery -> Approach),
with weighted contextual attack selection (near: first attack 5; far:
third attack 5, second attack 4) and no immediate repeat. Registry
timings: Chashu braised 60/60/60, fat 45/120/45, rolling 60/90/45;
Titan cage 60/90/45, tension 45/120/45, emulsion 60/120/45; Truffle
aroma 45/120/45, plate 60/90/45, critics 45/120/30. HP scales by
presence: Chashu 550+350/player (duo 900, quad 1600), Titan 600+350
(duo 950, quad 1650), Truffle 650+350 (duo 1000, quad 1700). Pigs run
in the same `RegionalBossEncounter` wrapper and `RegionalFight`
variant holder as the regional chickens; `startRegionalFight` starts
any of the six, and victory records defeat + liberation + the reward
claim + 100 XP per present player with no seal (`sealCount` counts
regional tier only). Rewards are the registry headline ids
(emperors_chashu, titan_paitan, truffle_mayu), recorded by the claim
flag in BossProgress.

### Chashu Emperor (Kelley Square pork house)

A slow, heavy, braised pork-belly sovereign. Approach walk 0.03/tick.

- Braised Impact: a circle (radius 2.0) is marked on the target at
  Telegraph. At Execute tick 30 it bursts (30 damage, one tick).
  Counterplay: leave the marked circle.
- Fat Render: a grease slick widens around the Emperor during the
  120-tick execution (radius 1.0 growing to 3.0). Anyone inside is hit
  once (10 damage). Counterplay: step out of the slick.
- Rolling Roast: the Emperor rolls toward the target's marked spot at
  0.12/tick during the 90-tick execution. Contact hits once per player
  per roll (25 damage). Counterplay: stay off the roll line.

### PIG-01: the Chashu Emperor, reworked (Three Boars)

The Fire Boar, 丁亥 hinoto-i, Yin Fire Boar, the 24th combination of
the sixty-year cycle (2007). The combination is verified tradition;
the Emperor and his fire powers are original invention (see
docs/three_boars.md). Heat-control states: a heat gauge (0-3),
Simmer / Warm / Boil / Overheat. Heat rises by 1 every time an attack
completes (capped at Overheat); only a fully-charged egg cools him (1
heat per charged hit; uncharged eggs never cool). As heat rises his
attacks come faster: Braised Impact bursts at execute tick 30 / 25 /
20 / 15, Fat Render reaches full width over 120 / 90 / 60 / 30 ticks,
Rolling Roast rolls at 0.12 / 0.15 / 0.18 / 0.21 per tick. At Overheat
he vents: eggs deal +50% (an uncharged egg 11 -> 16, a charged egg
33 -> 49), the payoff for letting him run hot. Damage numbers never
change with heat, the solo HP stays 550, he still never stuns,
poisons, or grabs. The encounter applies the vent through the new
eggDamageTaken / onEggHit boss hooks (the other nine bosses implement
them as identity / no-op). Tests: tests/chashu_heat_tests.cpp (106
checks) + the PIG-04 comparative suite tests/pig_difficulty_tests.cpp
(18 checks: max hit 25 < 30 < 35, mean cycle rate ~0.098 < ~0.114 <
~0.239, HP ladder 400 < 550 < 600).

### Tonkotsu Titan (Canal broth lab)

A colossal pork-broth titan stirring the laboratory's vats. Approach
walk 0.03/tick.

- Collagen Cage: a cage (radius 2.5) is marked on the target at
  Telegraph. During the 90-tick execution anyone inside is stunned (0
  damage). Counterplay: leave the marked cage, or stand in its weak
  opening (PIG-02).
- Broth Tension: the broth surface tenses around the Titan. At Execute
  tick 60 a ring bursts (radius 3.0, 12 damage, one tick).
  Counterplay: step back from the Titan.
- Emulsion Failure: two oil slicks appear at the target's line
  (offsets +1.5 / -1.5 in z). At Execute tick 60 they burst (15
  damage, radius 1.5 each, one tick). Counterplay: step off the slicks.

### PIG-02: the Tonkotsu Titan, reworked (Three Boars)

The Water Boar, 癸亥 mizunoto-i, Yin Water Boar, the 60th and final
combination of the sixty-year cycle (1983). The combination is verified
tradition; the Titan and his water powers are original invention (see
docs/three_boars.md). Emulsion cycle: Mixing / Stable / Unstable /
Separating. The cycle advances one step every time an attack completes
(Mixing -> Stable -> Unstable -> Mixing); only a fully-charged egg,
landed while the emulsion is Unstable, forces a controlled separation
(240 ticks), and while the broth is separated eggs deal +50% (an
uncharged egg 11 -> 16, a charged egg 33 -> 49). Each attack snapshots
the emulsion at Telegraph, so a separation forced mid-attack opens the
damage window without cancelling the attack in flight. In Unstable the
attacks grow more complex: the cage widens (radius 2.5 -> 3.0), the
ring bursts a second time (execute tick 90), and a third slick appears
at the target's feet. The cage always has a weak opening: a 90-degree
sector, fixed at Telegraph, where a player standing off the exact
center is not stunned. Damage numbers never change with the emulsion,
the solo HP stays 600, he still never poisons or grabs. Tests:
tests/tonkotsu_emulsion_tests.cpp (86 checks) + tests/pigs_tests.cpp
(142 checks) passes UNCHANGED + the PIG-04 suite (18 checks) passes
unchanged: no registry change.

### Truffle Tyrant (Worcester Common truffle house)

A truffle baron judging every bowl by aroma alone. Approach walk
0.04/tick.

- Aromatic Overload: a fragrance cloud (radius 3.5) fills the arena
  around the Tyrant during the 120-tick execution. Anyone inside is
  poisoned (one dose, 0 direct damage). Counterplay: keep clear of the
  cloud. PIG-03: the cloud has three states by execute thirds (Fresh /
  Concentrated / Dissipating); while Dissipating it is spent (no
  poison, no boundary), so the last third is safe to enter.
- Perfect Plate: a plate (radius 1.5) is marked on the target at
  Telegraph. At Execute tick 45 it is served (15 damage, one tick).
  Counterplay: leave the marked plate. PIG-03: the plate is one of
  three in the Palate Trial; the other two are decoys and are never
  dangerous. Only the real plate steams.
- Critics' Rejection: the critics reject the bowl. During the 120-tick
  execution anyone within 3.0 of the Tyrant is shoved 4 units along the
  Tyrant-to-target line (0 damage, once per player per rejection).
  Counterplay: do not stand between the Tyrant and the wall. PIG-03:
  each Rejection announces one of three judgments: Rejection shoves
  away, Revision reverses the shove, Approval opens the Tyrant instead
  of shoving (eggs deal half again).
- Palate Trial (PIG-03): an egg flown at least 0.25 s that lands on a
  plate judges the trial. Correct spoils the next attack (15-tick
  telegraph, then it fizzles); wrong hurries it (telegraph 15 ticks
  shorter). One judgment per trial. The trial, judgment, aroma, and
  trial outcome travel the Pixel path (snapshot slots [55..58]; the
  native draw renders the plates and the cloud; the HUD names them).

## M6: world integration (gameplay/world.h, gameplay/session.h)

- The pork house is at (-5, -2) in Kelley Square
  (`kPorkHouseX/Z`, `DistrictWorld::nearPorkHouse`, radius 2,
  Kelley-only); the broth lab is at (-5, -2) in the Canal District
  (`kBrothLabX/Z`, `DistrictWorld::nearBrothLab`, radius 2,
  Canal-only, opposite the pressure house at (5, -2)); the truffle
  house is at (-5, 2) on Worcester Common (`kTruffleHouseX/Z`,
  `DistrictWorld::nearTruffleHouse`, radius 2, Common-only, opposite
  the glass garden at (5, 2) and clear of the Turtle Boy statue at the
  center). Square at any spot starts the fight from the exploration
  interact routing (checked before Turtle Boy and NPC talk; the
  Stuggle Brother is afternoons-only, so no ordering conflict in the
  morning).
- `worldText` takes three more optional liberation flags (Titan,
  Truffle, Kelley); the JNI call in native.cpp passes all six defeated
  states, so each street names its pig challenge until liberation,
  then the quiet spot, independently of its chicken challenge.
- The `RegionalFight` variant now holds six encounter instantiations;
  its accessors are unchanged, so no caller switches on the boss type.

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
- tests/pigs_tests.cpp: 142 checks (all three pig state machines, all nine
  attacks, encounter scaling, egg damage, burst/slick/cage/cloud/shove
  damage, defeat, no seal from pig victories, registry still valid).
- tests/chashu_heat_tests.cpp: 106 checks (PIG-01: heat rise + cap,
  burst/render/roll tables by heat, charged-only cooling + floor,
  Overheat vent 11->16 / 33->49, defeat resets heat, no one-shot, no
  stun/poison/grab, encounter integration at Simmer and Overheat).
- tests/pig_difficulty_tests.cpp: 18 checks (PIG-04: max single hit
  25 < 30 < 35, mean cycle rate ~0.098 < ~0.114 < ~0.239, HP ladder
  400 < 550 < 600, no one-shot on the ladder).
- tests/tonkotsu_emulsion_tests.cpp: 86 checks (PIG-02: cycle advance
  + wrap + snapshot, charged-only separation + floor, 240-tick window,
  no advance while Separating, weak opening at every angle + center
  apex, cage radius by state, second burst by state, third slick by
  state, mid-attack separation keeps the attack's twists, defeat
  resets, no one-shot, no poison/grab, encounter integration).
- tests/pigs_world_tests.cpp: 75 checks (pork-house, broth-lab, and
  truffle-house triggers, fight starts, killing-egg victories with
  liberation + reward + XP and no seal, three pigs in one session, RTBOSS
  roundtrip, no re-challenge after defeat, party wipe with re-challenge).
- tests/campaign_tests.cpp: 114 checks (seal milestones, next-seal order,
  Convergence gating, the Susano secret gate, Domain-day sync and
  rest-at-counter, save/load roundtrip of the gate).
- tests/brine_matriarch_tests.cpp: 86 checks (registry + timings
  cross-check, all three attacks, encounter scaling, egg damage, suction
  pull, scoop damage, island stun, defeat, the lake area + Southbridge
  gate travel + RTWORLD 6 roundtrip, shallows trigger + world text,
  killing-egg victory with liberation + brine seal + XP, RTBOSS roundtrip,
  no re-challenge, intro cinematic + title).
- Full regression: 104/104 green, HOST_BENCH_CHECKSUM=2731 (unchanged;
  the tenth area changes the world-traversal digest 105033 -> 104968;
  determinism holds, repeats agree).

## M7: seals campaign structure (gameplay/campaign.h)

- The fourteen seals are the campaign's spine. `nextSealBoss` is the
  first undefeated regional chicken in registry order (Kettle Warden
  first, Lantern Fowl last), or `BossId::Count` when all fourteen seals
  are collected. `campaignStatus` reports the seal count, the next seal
  holder, and which endgame gates are open (for the HUD / world map).
- Milestones, all derived from `BossProgress` + `DomainState`, never
  stored separately: first seal, seven seals (half), all fourteen seals.
- The final Golden Chicken rematch opens at all fourteen seals
  (`goldenRematchAvailable`). The Ramen Convergence (M10) is available
  once the campaign is complete through the final Golden Chicken and
  the Domain is still locked (`convergenceAvailable`); the Convergence
  itself performs the unlock via `unlockDomain` -- this predicate only
  says the party earned the right to attempt it.
- The Susano secret gate (`susanoGateOpen`): fourteen seals, the
  Convergence done (Domain unlocked), the Domain used on the final
  Golden Chicken (`domainActivatedOnFinalGolden`), and the charge spent
  on that defeat (`domainLastSpentDay > 0`). The gate is a historical
  achievement, not a transient charge state: resting to a new day
  restores the charge but does not close the gate.
- World-day sync: `syncDomainDay` advances RTDOMAIN's `worldDay` to
  the WorldClock's day when the clock is ahead (a new world day
  restores the charge when unlocked, one per day, never stacked) and
  never rewinds. `restAtCounter` advances the Domain day and the clock
  together by exactly one day (sync first, then `restForNewDay`, then
  the clock to 08:00 next morning); on any guard failure (not at the
  counter, in a boss encounter, modal open, day cap) neither day moves,
  so a failed rest can never split them apart.
- No new save record: the campaign is derived from RTBOSS 1 +
  RTDOMAIN 1, and the gate survives a save/load roundtrip.

## M8: Domain charge wiring into Session

- **The rest path.** `syncDomainDay(domain, clock)` runs in
  `Session::step` right after `clock.step()`: the Domain day follows the
  WorldClock, so a day rolling past midnight restores the charge when
  unlocked (one per day, never stacked). `Session::restUntilMorning()`
  is the player-triggered rest: it calls `restAtCounter` with the
  Session's own guards (at the counter, not in a boss encounter, no
  modal open). On any guard failure nothing moves. Wired end to end:
  JNI `restUntilMorning` in native.cpp, a REST UNTIL MORNING button in
  GameActivity (same requested-flag pattern as the counter button),
  UNVERIFIED on device.
- **The regional-fight Domain use.** Limitless Ajitama: spending the
  party's daily Domain charge in a regional fight makes egg throws and
  charging ignore inventory for the rest of that fight. The Arena
  carries a `domainActive` flag (default false; the main arena never
  sets it); the throw gate, the charge gate, and the inventory decrement
  all honor it. In `Session::stepRegionalFight`, Square (interact)
  spends the charge on a fresh press after a release. Interact is free
  in regional fights: the Arena revive is gated on combat arenas, and
  the regional arena is non-combat. The edge requires a release first
  (`domainUseHeld` starts true when the fight starts), so the Square
  press that challenged the boss cannot spend the charge by accident.
  The charge is party-wide and once per day; a second press spends
  nothing. The spend announces itself
  ("LIMITLESS AJITAMA: eggs without limit for this fight.").
- **What M8 does NOT do.** It does not unlock the Domain (the unlock
  call site stays gated to the Ramen Convergence, M10). It does not
  record `domainActivatedOnFinalGolden`: that only happens when the
  Domain defeats the final Golden Chicken, and the rematch arrives in
  M9. No new save record: everything persists through RTDOMAIN 1.
- New suite `tests/domain_wiring_tests.cpp`: 44 checks (Arena
  domainActive behavior, Session day sync, rest guards, regional spend
  + limitless throws, locked-Domain no-op). Regression 70/70 green.

## M9: the final Golden Chicken rematch

- **The gate.** `goldenRematchAvailable` is all fourteen seals. The rematch
  is the fight that earns the Golden Chicken's defeat record, which the
  Ramen Convergence (M10) requires (`convergenceAvailable` is 14 seals +
  Golden defeated + Domain locked).
- **The encounter.** `GoldenChickenEncounter` is the Golden Chicken inside
  the regional wrapper (`RegionalBossEncounter<GoldenChicken>`), so the
  rematch shares the regional fight rules: one HP pool, no teammate
  revive, party wipe ends the fight with no progress lost and the boss
  re-challengeable. HP: 1200 solo, +600 per extra player (duo 1800, trio
  2400, quad 3000). The party reaches fourteen seals around level 5-7
  (about 1400 XP from the seals plus the opening), so the bar sits above
  the strongest regional boss (650) and the opening's single-phase bar
  (600), without matching the opening's three-phase total (1800, with a
  full heal per phase).
- **Three phases, one pool.** The wrapper holds one HP pool (unlike the
  main Arena, which resets `targetHealth` per phase), so phase changes
  fire at HP thresholds through `syncPhaseToHealth`: 2/3 HP (800) opens
  Phoenix Flower, 1/3 HP (400) opens Poltriumph, all ten established
  attacks across the three phases. The phase-2 threshold is checked
  first, so one massive hit cannot skip Phoenix Flower. `enraged`
  follows the Arena rule (HP at or below a quarter). A killing blow
  defeats at once, unless it lands mid-transition: then the defeat waits
  for the transition to finish and its ring to fire (the Arena rule).
  The six single-phase bosses ignore the hook (`syncPhaseToHealth` is a
  no-op for them).
- **The trigger.** West side of the Market (-5,-2), the floor where the
  opening fight was won; `world.nearGoldenRematch`, Market-only, radius
  2. Clear of the Market NPCs (Mara (0,-2), Okafor (3,-2), Abernathy
  (-4,2), Silas (5,0)) and of the west gate. `worldText` names the
  challenge once the seals are collected ("All fourteen seals are
  collected. Square to challenge it for the final rematch.") and offers
  the rematch again after the defeat. `native.cpp` passes the two new
  worldText arguments (rematch available, Golden defeated); JNI/Java
  UNVERIFIED on device.
- **Repeatable.** Unlike a regional boss, the rematch stays open after
  defeat: `startGoldenRematch` has no defeated check, and the world
  trigger has none either. This is what makes the secret gate reachable:
  the Domain is still locked when the rematch first opens (the unlock is
  M10), so the party must come back after the Convergence and win the
  rematch with the charge spent.
- **Victory.** `recordRegionalVictory` records defeat, restaurant
  liberation (the Market arena), the reward claim, `bestPhase` 3, and
  the standard 100 XP per present player. No seal: the Golden Chicken is
  tier "golden", so `sealCount` stays 14. A repeat victory counts again
  (`victoryCount` 2, half XP through the usual repeat rule).
- **The secret-gate condition.** When the rematch is won with Limitless
  Ajitama active in the fight arena (`domainActive`, set only by spending
  the daily charge), `recordDomainOnFinalGolden` sets
  `domainActivatedOnFinalGolden` in RTDOMAIN 1. A victory with the Domain
  unlocked but unspent leaves the flag clear; a victory with the Domain
  locked cannot set it (the charge cannot be spent). Together with the
  fourteen seals, the Convergence, and the spent day, the flag opens the
  Susano secret gate (`susanoGateOpen`). No new save record: everything
  persists through RTBOSS 1 + RTDOMAIN 1.
- **Entrance cinematic.** `golden_chicken_intro` is a regional-entrance
  def on the shared `regional_reveal` timeline (group Dodge, 60 ticks,
  failure 20 damage, never lethal), so the rematch opens with the same
  intro QTE as the other regional bosses. The HUD title is
  "THE GOLDEN CHICKEN RETURNS".
- New suite `tests/golden_rematch_tests.cpp`: 112 checks (registry,
  campaign gates, HP scaling, phase thresholds + no-skip + enraged,
  mid-transition kill deferral, intro cinematic + title, rematch spot +
  world text, Session trigger + gate, killing-egg victory + RTBOSS
  roundtrip, repeatability, wipe + re-challenge, Domain victory +
  RTDOMAIN roundtrip, unspent-Domain negative). Regression 71/71 green.

## M10: the Ramen Convergence (the only Domain unlock)

- **The gate.** `convergenceAvailable` is all fourteen seals, the final
  Golden Chicken defeated, and the Domain still locked. The Convergence
  is the unlock: nothing else in the game calls `unlockDomain`, and the
  narrative validation suite still asserts no ordinary quest unlocks it.
- **The ritual.** Seven bowls, two seals each, in registry order (Kettle
  Warden + Census Hen, Glassbeak + Rail Conductor, Brine Matriarch +
  Chalk Comb, Lattice Bantam + Blizzard Broody, Orchard Hen + Chimney
  Rooster, Bellringer + Archivist Chick, Broth Broker + Lantern Fowl),
  one Square press per bowl at the convergence circle on Worcester
  Common (5,-2), east side, north of the glass garden, clear of Turtle
  Boy at (0,0) and the east gate. Each beat names its two seal holders;
  the fourth bowl carries the multiplayer companion line ("Halfway. The
  bowls are getting heavier."). The seventh bowl calls `unlockDomain`:
  Limitless Ajitama wakes with its first daily charge, and the ritual
  completes. No combat, no RNG, no reward beyond the unlock itself.
- **Persistence.** RTCONVERGE 1 (stepsDone 0-7, complete): the ritual is
  a campaign milestone, so a party that walks away mid-ritual resumes
  where it left off; the transient 240-tick beat display does not
  persist. A completed record roundtrips; complete-without-seven-bowls,
  eight bowls, and out-of-bounds circles are all rejected by load.
- **World + Session wiring.** `world.nearConvergenceCircle` (Common-only,
  radius 2); `worldText` names the circle only once earned ("Square to
  begin the Ramen Convergence.") and says the Domain is awake after
  ("fourteen seals rest here now. Limitless Ajitama is awake."). Session
  routes the press after the Truffle Tyrant check and before Turtle Boy;
  `native.cpp` passes the two new worldText arguments; JNI trio +
  GameActivity key `convergence` wired (UNVERIFIED on device). Drive-by
  fix in the same files: Totality Wall was restored but never persisted
  (no `saveTotalityWall` call in `persistFight` or
  `onSaveInstanceState`); both persist paths now save it.
- **The secret gate, now reachable.** With the Convergence done, the
  party returns to the Market rematch, spends the daily charge, and wins
  with Limitless Ajitama active: `domainActivatedOnFinalGolden` plus the
  spent day opens `susanoGateOpen`. The gate is a historical achievement:
  resting to a new day restores the charge but does not close it.
- **Honest scope note.** The Convergence gate needs all fourteen seals,
  and nine of the fourteen regional chickens are still registry-only
  (Chalk Comb onward have no playable fight yet). The ritual is
  host-tested by constructing the completed campaign state, the same way
  M9's rematch gate is tested; it becomes reachable in play once those
  regional milestones land.
- New suite `tests/convergence_tests.cpp`: 160 checks (defaults, all
  seven beats registry-tied, the gate negatives, the seven-bowl flow +
  unlock, press-during-beat refusal, RTCONVERGE roundtrip + malformed
  rejection, circle placement, world text, Session ritual + unearned
  refusal, secret-gate opening). Regression 72/72 green.

## The Susano finale: the choice and the five stages (Susano M11)

- **The choice is a design call, not a Boss-written design.** No written
  design for the Susano choice exists anywhere in the repo, the docs, or
  the conversation record: only the `boss_catalog.md` "Not yet built"
  line and a passing mention in `living_worcester.md`. What follows is
  the shape chosen for this milestone, and Boss's word is the only thing
  that can change it. The choice is the gate-entry decision. Once the
  secret gate stands open, the convergence circle on Worcester Common
  (5,-2) becomes the entrance to the hidden arena. Square at the circle
  offers the choice: face the Susano Chicken through its five stages for
  the crownless bowl: every item in the game to carry, or turn back. A second Square within 240 ticks
  accepts it and the fight starts; letting the offer lapse turns back
  with nothing recorded but the discovery. Accepting records the unlock
  and starts an attempt. A party wipe restarts the fight at stage 1; the
  best stage reached is recorded, and the choice can be accepted again.
  Victory is the endgame: the Susano Chicken offers no rematch (unlike
  the final Golden Chicken), so the choice is offered only while it is
  unbeaten. The choice state itself is transient (an offer that lapses
  in 240 ticks, never persisted); its outcome lives in RTBOSS
  (`susanoDiscovered` / `susanoChallengeUnlocked` / `susanoDefeated` /
  `susanoRewardClaimed` / `susanoBestStage` / `susanoAttemptCount` /
  `susanoDomainUsedThisAttempt`), which already persisted those fields.
  **There is no RTSUSANO record: the choice needs no record of its own.**
- **The five stages** (registry names, `gameplay/boss_registry.h`):
  1. The Skeletal Oath, 2. The Armored Court, 3. The Examiner, 4. The
  City Inside the Armor, 5. The Unbroken Fifth. Four registry attacks
  per stage, twenty in total, timings and damage authoritative in the
  registry (`gameplay/bosses/susano_chicken.h` reads them, never
  duplicates them). Stage thresholds at 4/5, 3/5, 2/5, and 1/5 of max
  health, one stage per sync call, 90-tick transition rings. The boss is
  a deterministic timer state machine on the Golden Chicken pattern
  (Approach / Telegraph / Execute / Recovery / Transition / Defeated),
  fixed LCG seed `0x53555341` ("SUSA"), running inside
  `RegionalBossEncounter<SusanoChicken>` like the other regional bosses.
- **Design calls with no registry source:** one HP pool, 2000 solo +
  500 per extra player (duo 2500, quad 3500); marked circles radius 2.0
  in stages 1-3 and 3.0 in stages 4-5, plus sweeping lines for
  `cross_sheathe`, `district_fold`, and `crown_wall`; the impact lands
  at the midpoint of the Execute window; approach 0.03 + 0.005 per stage
  (60 ticks in stages 1-2, 50 in 3-4, 45 in 5); recovery 60 in stages
  1-2, 50 in 3-5; the Examiner (stage 3) stuns and the Armored Court
  (stage 2) grabs; the boss never poisons, vents, or pulls eggs; stage 5
  fights enraged. Victory records defeat, the crownless bowl reward,
  best stage 5, and the standard 100 XP per present player; the hidden
  arena has no restaurant to liberate and no seal. The crownless bowl IS
  the carry-all: the victors carry every item in the game (7 bowls, 22
  ingredients, 13 techniques, all 18 soy sauces), granted to the present
  players' loadouts (RTLOADOUT owned bits) and soy ownership (RTPROGRESS
  owned bits). Equipped slots do not change: the bowl's slots/capacity
  and the technique level slots still gate what is equipped (computeBuild
  is the authority). The grant persists in the saves (no save-format
  change); restoreLoadouts re-applies it when `susanoRewardClaimed` is
  set, so catalog additions stay covered. Soy has no restore re-grant
  (its restore is a direct loadProgress call; the soy catalog is a fixed
  enum). Spending the daily Domain charge in the fight records
  `susanoDomainUsedThisAttempt`.
- **No entrance cinematic:** `regionalIntroDef(SusanoChicken)` returns
  null (no `susano_chicken_intro` def exists; the cinematic registry
  already anticipates this), so the fight starts directly. A dedicated
  entrance is Cinematic M18 territory, now unblocked.
- **Host-tested via constructed campaign state** (all fourteen seals, the
  final Golden Chicken beaten, the Domain unlocked and used on the final
  Golden), because nine of the fourteen regional chickens are still
  registry-only and the gate is not reachable in live play yet. New suite
  `tests/susano_tests.cpp` (registry, boss unit, danger/damage, stage
  sync, full attack cycle, encounter HP, choice offer/accept/lapse,
  Session gate-closed negative, offer + accept, lapse, victory, wipe
  best stage, Domain spend, world text). Regression 81/81 green.

## The secret ending: THE FIFTH BOWL (Susano M12)

- Defeating the Susano Chicken, the chicken that was not supposed to
  lose, unlocks the ninth achievement, **THE FIFTH BOWL**, and shows the
  ending line: "YOU HAVE DEFEATED THE CHICKEN THAT WAS NOT SUPPOSED TO
  LOSE." The achievement is registry index 8 (`kAchievementFifthBowl`),
  appended so the eight existing achievement ids never move; it is not a
  quest reward, so no QuestDef or story option names it.
- `Session::recordSusanoVictory` unlocks it and sets the line as a
  240-tick ambient banner, the same channel as the Limitless Ajitama
  announcement (the banner is appended to the world text by native.cpp,
  so it shows on the Pixel path with no Java change). A wipe awards
  nothing; a retry victory still unlocks it. Victory is still the
  endgame with no rematch, so the unlock can happen exactly once.
- Persistence: the achievement lives in RTQUEST (bit 8). The save format
  is unchanged (the same RTQUEST 2 record); `validQuestLog` now allows
  bits 0..8 (bound 256 -> 512), so old saves (all eight bits) still load
  and new saves with the ninth bit restore exactly. No new save record:
  the Susano outcome still lives in RTBOSS and the achievement in
  RTQUEST.
- The narrative validation suite counts the Susano victory as the grant
  source for The Fifth Bowl (story options and quest registry cover the
  other eight); the unlock itself is verified behaviorally in the new
  suite `tests/secret_ending_tests.cpp` (registry, QuestLog bit + bounds
  + save round-trip, Session victory unlock + verbatim line + 240 ticks +
  banner fade with the achievement kept, wipe awards nothing, retry
  victory unlocks). Regression 84/84 green, HOST_BENCH_CHECKSUM=2739.

## Visual re-haul: boss models (2026-11-10, IMPLEMENTED_UNVERIFIED)

New in the 2026-11-10 visual re-haul. All 14 regional chickens and all 3
pigs now have authored models. Before this work 18 of 19 bosses drew the
same amber/red box and only the Golden Chicken had a real model (see the
Sprint A audit in ~/workspace/ramen-time-visual-rehaul/). The Golden
Chicken keeps its existing M8 model (gameplay/models.h buildChickenModel).
Susano has no new model and still draws the generic box.

- Group A, gameplay/bosses/regional_models_a.h,
  tests/boss_models_a_tests.cpp, 468 checks, ctest boss_models_a, runner
  boss-models-a. Part budget 28 per model. Kettle Warden 24 parts, Census
  Hen 26, Glassbeak 22, Rail Conductor 25, Brine Matriarch 27. Each has
  head/eyes/beak/feet plus a telegraph wind-up pose and distinct signature
  colors.
- Group B, gameplay/bosses/regional_models_b.h,
  tests/boss_models_b_tests.cpp, 521 checks, ctest boss_models_b_tests,
  runner boss-models-b. Part budget 24 per model. Chalk Comb 21, Lattice
  Bantam 23, Blizzard Broody 19, Orchard Hen 20, Chimney Rooster 22. Each
  has head/beak/eyes/crest/wings/telegraph wind-up/tail/legs/signature
  props.
- Group C, gameplay/bosses/regional_models_c.h,
  tests/boss_models_c_tests.cpp, 130 checks, ctest boss_models_c, runner
  boss-models-c. Part budget 24 parts / 2000 tris per model. Bellringer
  12, Archivist Chick 14, Broth Broker 13, Lantern Fowl 12, Chashu
  Emperor 21, Tonkotsu Titan 16, Truffle Tyrant 14. Telegraph poses: bell
  swings, Lantern Fowl pupil widens 0.09 to 0.16.

Wiring: one merged drawRegionalFight dispatch chain (std::get_if per
encounter type, single drewModel flag, single fallback box) is specified
as a snippet, but it landed at checkpoint 1 and is compiled in native.cpp. The fallback
box stays for any encounter the dispatch does not cover (Golden Chicken and Susano keep the box). All three suites
passed as targeted host g++ builds (clean under -Wall -Wextra; group B
also -Werror). No device check: telegraph readability, occlusion, and
frame cost on the Pixel are unverified. Total new boss-model checks: 1119.

## Not yet built

Full campaign regression, Android optimization.
