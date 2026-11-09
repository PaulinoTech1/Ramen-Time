# The Living Worcester Expansion

Worcester is a place where people live ordinary lives inside an absurd world.
Supernatural chickens enforce the three-ajitama limit. Every storefront sells
ramen. Researchers optimize broth with machine learning. A man wanders Kelley
Square shouting "VIBE CHECK!"

None of that prevents the inhabitants from behaving like real people. They
accept the world's rules, but they do not all respond to those rules, or to
each other, in the same way.

## Permanent world canon

### No cars

There are no cars in Ramen Time. No drivable cars, no parked cars, no car
traffic, no car assets, no car-engine sounds, no automobile chases. Do not add
cars as decorative assets. The city is built for pedestrians and scooters.
Union Station remains a recognizable landmark without functional passenger
rail. The "traffic" in Kelley Square is scooter and pedestrian traffic around
the central circle, not automobiles.

### Scooters

The scooter is the faster form of travel, approximately twice walking speed:

- Walking: 0.04 world units per tick (2.4 units/sec at 60 ticks/sec).
- Scooter cruising: 0.08 units per tick (4.8 units/sec), exactly 2.0x.
- The scooter accelerates toward cruising speed (0.15/tick lerp) and coasts
  down when the input is released, giving it momentum and a wider turning
  feel than walking. It does not reach full speed instantly.
- Mount/dismount on the dodge button (free in exploration), edge-triggered.
- Each player owns and rides independently. The scooter is the player's from
  the opening (parked at the Market); there is no boss gate or grind.
- Scooters cannot be ridden indoors (Technocopia, restaurant counter,
  elevators). Entering an interior auto-dismounts and parks the scooter;
  ownership is never lost by leaving a district.
- A load always starts dismounted (safe default); ownership persists.

Implementation: `gameplay/scooter.h` (Scooter, speeds, momentum). The
DistrictWorld holds one Scooter per player and a `scooterHeld` edge array.
`RTWORLD` is version 3 (v1 and v2 migrate; scooters are owned in migrated
saves). `validWorld` rejects riding inside Technocopia.

### A compressed city

Worcester is geographically recognizable but physically condensed. Seven
areas in a bidirectional chain (west to east):

```
WorcesterCommon <-> PortlandStreet <-> Market <-> Canal <-> KelleySquare
```

plus the Technocopia interiors (Lobby, Research Floor 6) entered from
Portland Street. Gates are at +/-6.5. Interesting locations are close enough
to encourage exploration; highways are not modeled at scale; there are no
large empty corridors.

Travel-time targets (design, not yet measured on device): a small neighborhood
segment 30-60s walking / 15-30s by scooter; adjacent districts 1-3 min
walking / 30-90s by scooter; several districts 3-6 min walking / 1.5-3 min
by scooter.

## The world clock

`gameplay/world_clock.h`: RTCLOCK 1. The clock starts at day 1, 08:00 and
advances 1 in-game minute per 60 game ticks (1 real second), so a day is 24
real minutes. The afternoon window (12:00-17:00) is 5 real minutes.

The clock's day, the winter romance visit counter, and the restaurant
counter-visit count are three separate concepts. Keep them separate. The
RTDOMAIN worldDay (Susano charge system) should be synced from this clock
when DomainState is wired into Session (Susano M11); until then they are
independent. Do not use the phone's wall clock as the game clock.

## The people

### Design rule

Individuals, not moral categories. No visible reputation meter, no GOOD/EVIL
labels above heads. Morality is tracked as concrete facts: who trusts whom,
who has been harmed, what evidence exists. Personalities emerge through
actions and dialogue, in ordinary language. The absurd is normal to them;
they do not constantly comment on the ramen premise.

### The authored cast (`gameplay/worcester_npcs.h`)

Eight NPCs for the Kelley Square / Canal / Market vertical slice. Each has a
fixed position, a schedule (in-game hours), and four dialogue lines.

| NPC | Area | Hours | Who they are |
|---|---|---|---|
| Mara (Kind Employee) | Market (0,-2) | 08-16 | Remembers regulars. Thoughtful, occasionally impatient. |
| Chef Okafor (Unfriendly Chef) | Market (3,-2) | 10-18 | Abrasive, generous. Criticizes directly, then teaches. |
| Dev (Tired Employee) | Canal (-3,0) | 09-17 | Reserved, weary. Ordinary happiness and boredom. |
| Mr. Abernathy (Stubborn Regular) | Market (-4,2) | 07-12 | Difficult, consistent. No redemption arc. |
| Mr. Vance (Exploitative Owner) | Canal (3,2) | 09-18 | Charming, deliberately cruel. Exploits employees. |
| Silas (Recipe Broker) | Market (5,0) | 10-16 | Persuasive, dishonest. Sometimes tells the truth. |
| Ana and Ben (Established Couple) | Kelley Square (0,0) | 12-18 | Affectionate, imperfect. Ordinary romance. |
| Priya (Conditional Friend) | Canal (0,2) | 11-17 | Helpful when it costs little; hesitant when it costs her. |

Presence follows the schedule and the player's area. Talk to an NPC by
pressing interact within radius 2; familiarity grows (capped at 10) and the
dialogue rotates through their four lines.

### Social memory (RTNPC 1)

Per NPC, bounded 0-10: familiarity, trust, respect, resentment. Trust,
respect, and resentment move only on meaningful events, never randomly every
frame. Known events are a bounded bitmask (Talked, Helped, BrokePromise,
SawExhaustion, HeardScheduling, HeardFormerEmployee, CaughtBrokerLie,
SharedMeal), not a growing log. A rejected record keeps the previous state.

### The Exploitative Owner: evidence, not gossip

Mr. Vance's exploitation is established only when all three facts are known:

1. An employee looks exhausted and avoids eye contact when scheduling comes up.
2. A former employee says Vance withheld two weeks of wages and threatened
   anyone who complained.
3. The posted schedule does not match the hours employees actually work.

One or two facts are not enough. The player cannot solve a labor dispute by
defeating a chicken; the endings (accountability, partial accountability,
continued exploitation, institutional response) are a future quest, not
implemented here.

### The Stuggle Brother (`gameplay/stuggle_brother.h`)

Preserved exactly (spelling, Kelley Square, afternoons 12:00-17:00 with
deterministic per-day variation, mandatory "VIBE CHECK!" once per distinct
visit, shared across four players, never per-frame spam). New humanizing
detail: rarely (1% per waypoint arrival) he picks up a dropped item, returns
it ("PEDESTRIAN: Thanks." / "STUGGLE BROTHER: No problem."), then a moment
later shouts "THE SOUP INDEX IS COLLAPSING!" and resumes wandering. He is
strange, not cruel, and needs no tragic explanation. Dialogue bank is now 27
lines (20 general + 5 rare-event + 2 humanizing). RTSTUGGLE 1.

### Turtle Boy (`gameplay/turtle_boy.h`)

Preserved exactly. Burnside Fountain statue at Worcester Common (0,0).
EXAMINE prompt; first interaction "Wow, nice turtle."; five-step escalating
sequence ending with the exact line "Yeah its ramen time let's leave." Shared
per-party-visit state; one active interaction at a time; no reward, no boss,
no hidden achievement. RTTURTLE 1.

### Ambient pedestrians

Lightweight walkers (no dialogue, no quests, no memory) who make a district
feel occupied. They walk between waypoints, pause, and stay out of the
central circle. Bounded count; negligible cost.

## Technocopia (`gameplay/technocopia.h`)

A fictionalized alternate-universe makerspace at 44 Portland Street, sixth
floor. The in-game organization is fictional; do not imply the real
Technocopia conducts these experiments. Street entrance, small lobby, one
elevator to Floor 6 (party transitions together; save inside restores to a
valid interior position). One streamed research floor with Programming,
Electronics, Food Chemistry, Mechanical Engineering, Computational Research,
Tasting Station, and Collaborative Work areas.

### The six researchers

Distinct people, not interchangeable scientists. The Broth Optimizer
(programmer, excellent at coding, weak at defining what makes ramen good),
The Chemist (repeatability, uncertainty, corrects unsupported claims), The
Embedded Engineer (practical, frustrated by hardware), The CFD Engineer
(technically accurate, answers extremely narrow questions), The Ramen Chef
(taste it), The Research Coordinator (what is the actual question?).

Five programmer dialogues and seven environmental signs are verbatim from
the design brief (broth optimizer recommends water; "outside the scope of
the algorithm"; "continuous integration, continuous delivery, continuous
broth"; "noodles are technically deprecated"; ERROR 418 I'M A TEAPOT).

### Chemistry honesty

pH is logarithmic. Averaging two pH values does NOT give the mixture's pH. A
high umami score does NOT mean ramen tastes good. Measurements carry
uncertainty. Simplified models are labelled as experimental approximations,
not precise chemistry predictions.

### The pH mini-game (RAMEN ACIDITY ANALYSIS)

Three samples, one in the target range [6.0, 6.5]. Each measurement shows
"+/- 0.1" uncertainty. Deterministic per seed (three preset configurations).
The correct answer is never simply the lowest pH. Completing it grants
Calibrated Tare (+5% egg speed, ingredient index 20).

### The ratio mini-game

Eight parameters (broth volume, tare, salt, fat, extraction, temperature,
umami proxy, aroma oil). The brief: controlled salinity (salt 2-3), strong
umami (umami 4-5), no more than 2 aroma oil. Score starts at 100 with
penalties for violating constraints; success at 70+. Maxing every variable
scores near 0 and fails.

### The research quests

- **THE OVERFITTED BROTH**: 99% accuracy tested on its own training ramen.
  Two endings (scientific success / absurd success). Both grant the XP
  reward; the absurd ending is never required for a useful reward.
- **THE PH OF HAPPINESS**: three endings (better research / "customers'
  tongues must be incorrectly calibrated" / ambiguous repeat-the-experiment).
  All three grant the Precision Tare Blueprint (+5% charge speed, index 21).
- **RAMEN.EXE**: the automated ramen machine (optimized speed, repeatability,
  efficiency, materials, but not flavor). Three endings (chef collaboration /
  technically perfect, nobody eats it / machine useful for consistent
  components). All three grant the XP reward.

Rewards are granted exactly once (due flags in RTTECHNO 1). No Domain
Expansion, no damage immunity, no Susano bypass. The two new ingredients are
append-only (indices 20-21); existing indices are unchanged, so save
bitmasks stay valid.

### Narrative connections (not yet built)

Technocopia research may connect to The Perfect Pressure (engineering
students bring their model for review; the objective ignores flavor), The
Great Ramen Debate, the ramen mathematician (rainfall model; programmers
discover predicting rain every day works surprisingly well; do NOT
automatically establish his topology model as valid), The Stolen Broth,
culinary competitions, and advanced bowl construction. These hooks are
documented here, not implemented.

## Session integration

`Session` holds the clock, the Stuggle Brother, Turtle Boy, the NPC roster,
Technocopia, BossProgress, and DomainState, with begin*/restore* methods for
each record. In `Session::step`:

- The clock advances once per 60 ticks (alongside weather).
- In exploration: the NPC roster steps (schedules), Turtle Boy's interaction
  countdown ticks, the Stuggle Brother steps and VIBE CHECKs in Kelley
  Square, Technocopia is marked discovered on the research floor, and
  Technocopia rewards grant when due.
- Interact routing (edge-triggered): Turtle Boy first, then the nearest
  present NPC, then the Stuggle Brother. A handled interaction consumes the
  frame so the same press does not also trigger gate travel. The dialogue is
  shown via `session.ambientText` (appended to the rendered HUD text).
- JNI + GameActivity wiring exists for all seven new records (RTCLOCK,
  RTSTUGGLE, RTTURTLE, RTNPC, RTTECHNO, RTBOSS, RTDOMAIN): 21 methods,
  cross-checked by name. UNVERIFIED on device (no toolchain on this VM).

## Verification levels

| System | Host tests | APK build | Pixel runtime |
|---|---|---|---|
| Scooters | 41 checks | Not built here | Not tested |
| NPC cast + social memory | 1322 checks | Not built here | Not tested |
| Stuggle Brother (incl. humanizing moment) | 1330 checks | Not built here | Not tested |
| Turtle Boy | 55 checks | Not built here | Not tested |
| Technocopia + quests | 125 checks | Not built here | Not tested |
| Session integration | 39 checks | Not built here | Not tested |
| Full regression | 45/45 green | Not built here | Not tested |

HOST_BENCH_CHECKSUM=2740 (unchanged from the comedy M1 world baseline).

## Not yet built

- Susano M4+: world integration for the Kettle Warden (navigable route,
  restaurant liberation), Census Hen, Glassbeak, pigs, seals, secret
  ending, campaign regression, Android optimization. The Convergence,
  the Domain charge wiring into Session, the final Golden Chicken, the
  Susano choice, and Susano stages 1-5 are built (boss_catalog.md, the
  Susano finale); the secret ending is still unbuilt.
- The Exploitative Owner quest (accountability endings) is designed, not
  implemented.
- Technocopia narrative hooks (Perfect Pressure review, mathematician visit)
  are documented, not implemented.
- A RegionalBossEncounter has no teammate revive yet.
- Stockfish 15 is still not implemented.
- Domain Expansion was UNLOCKED by Boss on 2026-11-07. The unlock proceeds
  via Ramen Convergence (M10), the only Domain unlock call site; the
  charge rules are implemented and tested.
