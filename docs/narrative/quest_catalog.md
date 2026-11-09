# Ramen Time: Quest Catalog (Living Worcester)

Source of truth for quest data: `gameplay/quests.h` (`kQuestRegistry`).
This doc is the human-readable catalog; if it disagrees with the header,
the header wins and this doc is stale.

## Status key

- **Done (host-verified):** implemented in C++, covered by host tests, green.
  Java/JNI where noted is written but uncompiled on this VM.
- **Existing:** implemented by earlier work, preserved, not rewritten.
- **Planned:** authored in the directive, not yet built.

## The 24 quests

| # | ID | Title | Categories | Length | Reward | Status |
|---|---|---|---|---|---|---|
| 1 | solo_bowl | Solo Bowl | Sad, Ambiguous | Long | Achievement: Solo Bowl | **Done** (2026-11-07) |
| 2 | right_ramen | The Right Ramen | Happy, Ambiguous | Long | None | Existing (`gameplay/narrative.h`, 6 scenes) |
| 3 | soft_soul | The Soft Soul | Ambiguous, Happy | Medium | Achievement: Quiet Kindness | Existing (`gameplay/fortune.h`; night cat-feeding discovery is a doc-level hook, not yet a scene) |
| 4 | two_bowls_winter | Two Bowls in Winter | Romantic, Happy | Long | Achievement: Warmth for Two | Existing (`gameplay/winter_romance.h`, 6 moments) |
| 5 | topology_rain | The Topology of Rain | Crazy, Ambiguous | Medium | Achievement: Base Rate | Planned |
| 6 | last_noodle | The Last Noodle | Sad, Ambiguous | Long | Achievement: The Last Noodle | Planned |
| 7 | great_debate | The Great Ramen Debate | Crazy, Happy | Medium | Dialectic Shoyu | Planned |
| 8 | perfect_pressure | The Perfect Pressure | Crazy, Happy | Medium | Convection Shoyu | Planned (Phase C: first full branching quest) |
| 9 | stolen_broth | The Stolen Broth | Ambiguous, Happy | Medium | Open Broth Shoyu | Planned |
| 10 | medicinal_bowl | The Medicinal Bowl | Sad, Happy | Long | Antivenom Shoyu | Planned |
| 11 | listening_bowl | The Listening Bowl | Ambiguous, Happy | Short | None | Planned |
| 12 | fourth_egg | Fourth Egg Syndrome | Crazy | Medium | Static Shoyu | Planned |
| 13 | alleyway_chairman | The Alleyway Chairman | Crazy, Happy | Medium | Achievement: Chairman of the Alley | Planned |
| 14 | restaurant_213 | The Restaurant at 2:13 AM | Crazy, Ambiguous | Medium | Midnight Shoyu | Planned |
| 15 | unfinished_table | The Unfinished Table | Sad, Romantic | Long | None | Planned |
| 16 | saved_restaurant | The Ramen That Saved the Restaurant | Happy, Sad | Long | Hearth Shoyu | Planned |
| 17 | impossible_order | The Impossible Ramen Order | Crazy | Short | Achievement: Technically Ramen | Planned |
| 18 | noodles_storm | Noodles in the Storm | Happy | Medium | Storm Shoyu | Planned |
| 19 | broth_orchestra | The Broth Orchestra | Crazy, Happy | Medium | Resonant Shoyu | Planned |
| 20 | fourth_chair | The Fourth Chair | Romantic, Sad, Ambiguous | Long | Achievement: The Fourth Chair | Planned |
| 21 | recipe_gone | The Recipe of Someone Who Is Gone | Sad, Happy | Medium | Recipe unlock | Planned |
| 22 | chicken_sitin | The Great Chicken Sit-In | Crazy | Medium | Shellguard Shoyu | Planned |
| 23 | ramen_never_arrived | The Ramen That Never Arrived | Ambiguous, Sad | Medium | None | Planned |
| 24 | last_bowl | The Last Bowl of Worcester | Happy, Crazy | Long | Harmony Shoyu | Planned |

## Quest 01: Solo Bowl (done)

- **State machine:** `gameplay/hospital.h` (`HospitalVisitor`).
- **Clock:** counter visits are the story's days (the game has no day
  counter; visits are the established time unit, as in the winter romance).
- **Flow:** 3 visits observing two bowls to go ("Hospital ramen is no
  good.") -> routine known -> next visit "Just one today." (achievement
  moment) -> 2 more visits -> epilogue (sits alone, one bowl, life
  continues).
- **Achievement:** SOLO BOWL, restrained: the words on the counter HUD and
  nothing else. No music, no reward, no soy sauce. The quest completes
  with the Ambiguous ending code.
- **Rule honored:** witnessing grief grants no combat power (tested:
  `saveProgress` is unchanged across the story).
- **Persistence:** RTSOLO 1 (visitor) + RTQUEST 1 (log). Session syncs the
  quest stage from the visitor on every counter opening.

## Infrastructure (Phase A, done 2026-11-07)

- `gameplay/quests.h`: 24-quest registry, `QuestLog` (forward-only stages
  0 Undiscovered / 1 Discovered / 2 Active / 3 Completed, ending codes
  0 none / 1 Happy / 2 Sad / 3 Ambiguous / 4 Crazy / 5 Romantic),
  8-achievement framework (idempotent unlock), RTQUEST 1 save/load with
  `mealHash` integrity and transactional rejection of corrupt records.
- `gameplay/hospital.h`: Solo Bowl state machine + RTSOLO 1 save/load.
- Session: `quests` + `hospital` members, `openCounter()` drives the
  visitor and mirrors the quest stage, `beginQuestRestore()` /
  `beginHospitalRestore()`, JNI trios in `native.cpp`, Java checkpoint
  wiring in `GameActivity` (keys "quests", "hospital").
- **Soy sauce rule:** the 11 quest sauces are data only in `quests.h`
  (`kQuestSoyNames`). None is buyable or equipable yet; each arrives with
  its quest. They must stay mechanically distinct from the 7 shop sauces
  (`gameplay/soy.h`): Antivenom is poison resistance by equipment rules,
  not Garlic's halved tick rate; Static/Hearth are bounded resistances,
  not Tamari/Dark duplicates.
- **Chicken rule:** no side quest invents new enforcement. Chickens enforce
  four or more ajitama on a single bowl, nothing else. No duplicate Golden
  Chickens. Domain Expansion was unlocked by Boss on 2026-11-07 via Ramen
  Convergence (M10), the only Domain unlock call site.

## Achievements (8)

Solo Bowl, Warmth for Two, Base Rate, The Last Noodle, Chairman of the
Alley, Technically Ramen, Quiet Kindness, The Fourth Chair. Unlocked in
`QuestLog` (bitmask); each unlocks once, ever, per save.

## Phases (from the directive)

- A: quest infrastructure. Done.
- B: micro stories. Solo Bowl done; Right Ramen and the fortune teller
  night scene are existing/partial.
- C: one complete branching quest. Recommended: The Perfect Pressure
  (Convection Shoyu). Not started.
- D: romance (Two Bowls in Winter is existing; extend, do not rewrite). Done 2026-11-07: a second story year, "Two Bowls, Another Winter" (six more moments on the same shared story calendar, RTWINTER 2, RTWINTER 1 migrates). The first six moments are byte-identical.
- E: academic quests (Debate, Topology of Rain, Last Noodle).
- F: culinary quests (Stolen Broth, Saved Restaurant, Last Bowl).
- G: remaining world stories. H: narrative validation. Done 2026-11-07: `tests/narrative_validation_tests.cpp` (402 checks) validates the registry, story quests, winter romance Year One + Year Two, and Bowl Builder quest rewards for internal consistency (every referenced quest, soy, achievement, bowl, ingredient, and technique exists; every quest sauce and achievement is obtainable; no Domain unlock).
