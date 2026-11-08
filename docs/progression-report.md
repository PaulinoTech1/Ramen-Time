# Culinary Power Progression: Required Report (progression spec, Section 42)

This is the Section 42 report for the Culinary Power Progression system,
covering the complete-game sprint work on 2026-11-07 (items 1, 2, 2b, 3,
and 4). It reports what was inspected, what was modified, what was
implemented, test and build results, performance, known issues, and next
priorities. Nothing here claims a feature works because its data
definition exists; every claim cites a host-verified test.

## Existing systems inspected

Before implementing, the existing project was inspected:

- The player-stat system: the arena's per-player health/eggs and the
  restaurant's hunger/ticket economy (no pre-existing character levels).
- Combat damage calculations: the arena's egg damage, charge, stun, and
  boss-damage paths, and the soy sauce ability system (18 sauces).
- Inventory management: the soy shop and the meal/counter system (no
  pre-existing equipment inventory).
- The soy sauce abilities: 7 shop sauces and 11 quest sauces, kept
  mechanically distinct from the new ingredient system.
- Cooking mechanics: the counter, the tasting loop, and the restaurant
  quest structure.
- The save system: the RT* transactional records (RTARENA, RTLEVEL,
  RTLOADOUT, RTQUEST, RTSTORY, RTWINTER) with mealHash integrity.
- Multiplayer player-state management: the Session's four-player presence
  and the arena's per-player state.
- Existing UI components: the soy shop modal (the pattern the Bowl
  Builder follows) and the GameActivity HUD/button layout.

## Files modified

Sprint commits on `main` (all pushed, remote HEAD verified after each):

- 881516cc (22 paths): story-engine regression fix (session.h counter
  clock, story/narrative/world test drains).
- 04ad76d7 (14 paths): Culinary Power Progression integration (arena,
  checkpoint, restaurant, session, loadouts, build_types, CMake, tests).
- 9aac9418 (1 path): docs/progression.md merge (recovered the overwritten
  soy/encounter doc).
- 248562da (8 paths): Bowl Builder UI + quest-reward wiring (bowl_builder,
  session, native.cpp, GameActivity, tests, docs).
- ef17c8b1 (10 paths): Living Worcester Phase D + Phase H (winter_romance,
  session, native.cpp, tests, docs).
- This commit: Section 31 + Section 42 reports, cooperative builds test,
  final regression.

New files created this sprint: `gameplay/levels.h`, `gameplay/bowls.h`,
`gameplay/ingredients.h`, `gameplay/techniques.h`,
`gameplay/synergies.h`, `gameplay/build.h`, `gameplay/build_types.h`,
`gameplay/loadouts.h`, `gameplay/bowl_builder.h`,
`tests/culinary_tests.cpp`, `tests/progression_integration_tests.cpp`,
`tests/bowl_builder_tests.cpp`, `tests/narrative_validation_tests.cpp`,
`tests/cooperative_builds_tests.cpp`,
`docs/progression-cooperative-builds.md`, this report.

## Character leveling implemented

- Maximum level 50 (`kMaxLevel`, configurable in levels.h, not hardcoded
  through unrelated systems).
- XP curve 100 x level (100 for 1->2, 4900 for 49->50, 122500 total from
  1 to 50). 100 XP per boss win, half for repeats (minimum 1), granted
  exactly once per victory, per present player.
- Seven attributes (Vitality, Strength, Agility, Technique, Endurance,
  Precision, Culinary Mastery), per-attribute cap 20, attribute points =
  level - 1. `allocate()` spends a point; it is host-tested but has no
  in-game UI yet (see Known issues).
- RTLEVEL 1 save/load (transactional, mealHash, size cap 2048), wired
  into GameActivity (restored before loadouts; saved on persist and
  rotation).
- Attribute effects in combat (`computeBuild`): Vitality +4 HP each,
  Strength +2% egg damage, Agility +2% walk and -2% dodge cooldown,
  Technique +2% charge, Endurance -2% stun, Precision +2% egg speed,
  Culinary Mastery +2% synergy (capped at 200%).

## Bowl mechanics implemented

- Seven bowl tiers (Ordinary Ceramic 2 slots / 3 capacity through
  Legendary Worcester 8 slots / 17 capacity). The bowl determines how
  many ingredient effects can stay active together (slots) and their
  total capacity cost.
- Bowl effects: Reinforced Street +5 HP, Imperial/Legendary +10 HP,
  Artisan/Imperial +5% egg, Forged Iron -10% boss damage, Master
  Chef/Legendary +10% synergy.
- `computeBuild` enforces bowl slots and capacity by dropping excess
  ingredients from the end, so a permissive in-memory loadout can never
  break a fight. `validLoadout` re-enforces the same rules for stored
  records.
- Bowls are granted by quests and progression (first boss win: Reinforced
  Street; Perfect Pressure: Forged Iron; Restaurant Owner: Artisan; Last
  Bowl: Imperial; all 20 quests: Legendary Worcester; level 20: Master
  Chef).

## Ingredients implemented

- Sixteen ingredients in five categories (tare, aroma oil, topping,
  broth, noodle). Each has a capacity cost and an unlock source (starting,
  tasting, restaurant quest, advanced challenge).
- Ingredient effects feed `computeBuild` (egg damage, walk, dodge,
  stun, egg speed, synergy, boss damage, pickup bonus, heal on pickup).
- Tasting: each counter visit, every player tastes one new ingredient in
  catalog order (8 visits complete the set).
- Black Garlic Mayu is the damage-over-time ingredient (garlic mark:
  a charged hit sets a 180-tick mark; a second charged hit while marked
  deals +3; chili burn: 180 ticks, 1 damage per 30 ticks, doubled by
  Smoked Inferno).

## Cooking techniques implemented

- Thirteen techniques with minimum levels (Mise en Place 1, Tare
  Reduction 1, Broth Emulsification 1, Chintan Clarification 5, Pressure
  Extraction 5, Wok Hei 10, Noodle Fold 10, Chashu Braise 15, Blanch and
  Shock 15, Double Soup 20, Kaedama 20, Noodle Hydration 25, Ajitama
  Equilibrium 50).
- Technique slots: 2 at level 1, 3 at 13, 4 at 25, 5 at 37+.
- Technique effects in the arena: Wok Hei 1.25x dodge speed, dodge cures
  poison, tare reduction +25% charged damage, mise en place 0.75x pickup
  cooldown, charge shield while charging, pressure double (2x damage,
  consumes an extra egg).
- Level-up rewards: leveling learns every technique whose minimum level
  is met; at level 20 the Double Soup ingredient and Master Chef Bowl are
  granted.
- Technique mastery (Apprentice to Master) is built on branch
  `codex/attribute-points-bowl-builder`: five tiers, XP from meaningful
  combat events, `RTMASTERY 1` persistence; see the branch note in
  docs/progression.md.

## Synergies implemented

- Nineteen synergies in `synergies.h` (fifteen original plus four
  noodle synergies: Precision Broth, Heavy Miso, Noodle Flow, Iron
  Texture), with six impact-time flags computed
  in `computeBuild` (Dark Tare, Smoked Inferno, Spicy Miso, Thundering
  Shoyu, Midnight Tonkotsu, Grand Emulsion) and Wok Hei.
- Grand Emulsion simplification: every fully-charged egg gets +25% (the
  spec said "next charged egg"); documented in build_types.h.
- Impact synergies in the arena: Dark Tare/Spicy Miso +5 damage in close
  range, Thundering Shoyu +5 on a fully charged hit, Midnight Tonkotsu
  -10% boss damage while the boss is garlic-marked.
- Synergy percent is capped at 200%.

## UI changes

- Bowl Builder modal (`gameplay/bowl_builder.h`): per-player editor opened
  from the counter with a BOWL BUILDER button, mutually exclusive with the
  soy shop. Left/right switches Bowl, Ingredients, Techniques; up/down
  moves the cursor within the owned list; confirm equips or unequips;
  dodge closes. Only owned items equip; bowl slots/capacity and level
  technique slots are enforced in the modal. The text shows the cursor
  item, the loadout, and the computed build.
- JNI: openBowlBuilder, bowlBuilderStatus, bowlBuilderText; Java button
  and HUD in GameActivity.
- RTLEVEL/RTLOADOUT persistence wired into GameActivity (levels restored
  before loadouts; saved on persist and rotation).
- Attribute allocation UI built on branch
  `codex/attribute-points-bowl-builder`: a fourth Bowl Builder section
  (Attributes) spends earned points; see the branch note in
  docs/progression.md.

## Test results

Full host regression: **32/32 ctest suites green** (`bash
tools/build-and-test.sh`), including the profile_bench determinism check.

New suites this sprint:

- culinary_tests: 164 checks (data layer: levels, bowls, ingredients,
  techniques, synergies, build).
- progression_integration_tests: 47 checks (arena integration, XP,
  loadouts, RTARENA v4, balancing).
- bowl_builder_tests: 84 checks (modal, equip/slot/capacity/level gates,
  quest/level/tasting rewards).
- narrative_validation_tests: 402 checks (Phase H: registry, story
  quests, winter romance, Bowl Builder rewards).
- cooperative_builds_tests: 90 checks (Section 31: example party builds,
  per-player independence, solo path).
- winter_tests: 21256 checks (Phase D: Year Two romance, RTWINTER 2,
  RTWINTER 1 migration).

Boss balancing, host-verified: a level-1 fully charged egg deals 33, a
level-50 one deals 126 (2x+); the opening fight is unchanged at level 1.
The Golden Chicken opening encounter remains beatable without upgrades.

## Build results

- Host build: g++ 13.3, C++20, `-Wall -Wextra`, clean (no warnings in
  the new suites). CMake incremental build + ctest, 32/32 green.
- Android: **no Gradle/APK build is possible on this VM** (no JDK/Android
  SDK/NDK). All JNI and Java work (Bowl Builder button/HUD, RTLEVEL and
  RTLOADOUT persistence, winter romance Year Two is C++-only) is
  **UNVERIFIED on device** until Boss builds on the Pixel 10 Pro XL.
- Expected final size ~5 MB (4-6 MB APK): ~2.6 MB music, ~1-3 MB native
  ARM64 library, ~0.2-0.4 MB DEX, no image/texture resources. Stockfish
  15 is not in the repo; if bundled with its NNUE network it would add
  ~20-100 MB and dominate.

## Performance measurements

- `profile_bench` determinism check: HOST_BENCH_CHECKSUM=7102485,
  stable across runs (the same checksum in every regression this sprint).
- Cooperative arena 60k-tick bench (5 repeats): median ~60 ms per
  60,000 ticks (min ~59.5 ms, max ~62-75 ms). No optimization decision or
  device advantage is inferred from host timings.
- The full 32-suite ctest run takes ~2 seconds on the host.

## Known issues

- **Attribute allocation has no in-game UI.** `allocate()` exists and is
  host-tested, but no Session method or Bowl Builder path calls it, so a
  player who levels up earns points they cannot spend in-game. Top next
  priority. **RESOLVED on branch `codex/attribute-points-bowl-builder`:**
  the fourth Bowl Builder section (Attributes) spends points with
  anti-mash and cap enforcement; host-verified (37/37 suites green).
- **JNI/Java are unverified on device.** The Bowl Builder button/HUD and
  the RTLEVEL/RTLOADOUT persistence have no Pixel build yet. All Android
  work in this sprint is host-verified C++ only. (Still true; the
  mastery `RTMASTERY` and Perfect Pressure JNI/Java are likewise
  UNVERIFIED on device.)
- **Technique mastery is not built.** Apprentice-to-Master levels are a
  future layer; only the base technique is defined. **RESOLVED on
  branch `codex/attribute-points-bowl-builder`:** five tiers, XP from
  meaningful combat events, `RTMASTERY 1` persistence, bonuses wired
  into `computeBuild`; host-verified.
- **No Noodle-category ingredient yet.** The catalog reserves the
  category. **RESOLVED on branch `codex/attribute-points-bowl-builder`:**
  four noodle ingredients (indices 16-19) and four synergies;
  host-verified.
- **Grand Emulsion simplification.** Every fully-charged egg gets +25%
  (the spec said "next charged egg"); documented in build_types.h.
- **Domain Expansion stays LOCKED.** Limitless Ajitama is not
  implemented and no story or quest unlocks it. The ultimate ability is
  out of scope until Boss confirms the override.
- **Stockfish 15 is not in the repo.** It is in the complete-game feature
  list but has no code; if bundled it would dominate the APK size.
- **Boss damage, stun, and charge shield** are applied in the arena
  boss-hit path but verified only by code review and computeBuild tests,
  not by a dedicated arena test. **RESOLVED on branch
  `codex/attribute-points-bowl-builder`:** `tests/combat_validation_tests.cpp`
  exercises the real arena step for defense, stun, charged damage, charge
  shield, garlic mark, chili burn, and synergy rules; host-verified.
- **Perfect Pressure (q7) grants its loadout rewards by dialogue.**
  **RESOLVED on branch `codex/attribute-points-bowl-builder`:** the q7
  choice now opens the Perfect Pressure cooking-engineering challenge;
  Pressure Extraction + Forged Iron Bowl are earned by completing it
  (quality 70+), while Convection Shoyu still comes from the choice.
  Dodging closes the modal without rewards; it reopens next counter visit.

## Next implementation priorities

1. Pixel playtest of the Bowl Builder, the RTLEVEL/RTLOADOUT persistence,
   the mastery `RTMASTERY` persistence, the Perfect Pressure challenge,
   and the Year Two romance (all JNI/Java in this sprint).
2. Stockfish 15 integration (chess opponent) or an explicit deferral.
3. Domain Expansion, only on Boss's explicit override.
