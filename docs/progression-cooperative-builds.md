# Four-Player Cooperative Builds (progression spec, Section 31)

This is the Section 31 report for the Culinary Power Progression system:
whether four players can each maintain their own build, whether the
spec's example party is achievable, and whether every boss retains a
valid solo completion path. Evidence: `tests/cooperative_builds_tests.cpp`
(90 checks, host-verified).

## Per-player independence

Every player maintains their own:

- **Level**: `Session::levels[4]` (CharacterLevel per player; level cap 50,
  XP curve 100 x level, 122500 XP total from 1 to 50).
- **Attributes**: `CharacterLevel::attributes[7]` (Vitality, Strength,
  Agility, Technique, Endurance, Precision, Culinary Mastery; per-attribute
  cap 20; attribute points = level - 1).
- **Techniques**: `PlayerLoadout::techniques[5]` (owned bitmask +
  equipped slots; technique slots 2 at level 1, 3 at 13, 4 at 25, 5 at 37+).
- **Equipped bowl**: `PlayerLoadout::bowl` (7 tiers, Ordinary Ceramic 2
  slots / 3 capacity through Legendary Worcester 8 slots / 17 capacity).
- **Ingredients**: `PlayerLoadout::ingredients[8]` (owned bitmask +
  equipped slots; bowl slots and capacity enforced).
- **Active buffs**: `BuildModifiers` per player (`Session::applyBuilds`
  computes each player's modifiers from their own level and loadout before
  every fight; the arena holds `std::array<BuildModifiers,4>`).
- **Cooldowns**: dodge cooldown, charge, and pickup cooldowns are per
  player in the arena, scaled by each player's own build.
- **Combat state**: each arena player has their own health, position,
  eggs, and status (poison, stun, garlic mark, chili burn).

The shared world tracks quest completion and restaurant liberation
(QuestLog, RTQUEST; the counter and restaurant state are shared). Combat
builds are independently configurable: changing one player's loadout never
touches another's, and the Bowl Builder edits one player at a time.

## The example party (all at level 20, 19 attribute points each)

Verified by `tests/cooperative_builds_tests.cpp`. All four builds are
valid (`validLoadout`) and mechanically distinct.

| Player | Build | Bowl | Ingredients | Techniques | Signature (computed) |
|---|---|---|---|---|---|
| P1 Iron Chef | Vitality 10, Endurance 9 | Reinforced Street (3/5) | Chashu, Menma, Miso Tare | - | HP 160, stun 52%, boss damage 70% |
| P2 Black Garlic Specialist | Technique 19 | Artisan (4/7) | Black Garlic Mayu, Chili Oil, Shoyu Tare | - | Charge 138%, egg 115% |
| P3 Noodle Acrobat | Agility 19 | Ordinary Ceramic (2/3) | Nori, Scallion Oil | Wok Hei, Noodle Fold | Walk 148%, dodge cooldown 50% (floor) |
| P4 Pressure Engineer | Precision 10, Technique 9 | Forged Iron (5/9) | Shoyu Tare | Pressure Extraction | Egg speed 120%, charge 118%, boss damage 90% |

Notes:

- The Iron Chef needs Reinforced Street (3 slots, 5 capacity) because
  Chashu (2) + Menma (1) + Miso Tare (2) = 5 capacity. Reinforced Street
  is granted by the first boss win, so the build is reachable early.
- The Black Garlic Specialist needs the Artisan Bowl (4 slots, 7
  capacity) for Black Garlic Mayu (2) + Chili Oil (2) + Shoyu Tare (1) =
  5 capacity. Black Garlic Mayu comes from the Restaurant Owner quest
  (q8); Chili Oil from the Activists quest (q11).
- The Noodle Acrobat fits in the starting Ordinary Ceramic (2 slots, 3
  capacity): Nori (1) + Scallion Oil (1) = 2 capacity. Wok Hei needs
  level 10; Noodle Fold needs level 10.
- The Pressure Engineer needs the Forged Iron Bowl (5 slots, 9 capacity)
  and Pressure Extraction from the Perfect Pressure quest (q7). The
  Forged Iron Bowl's -10% boss damage is the build's defense.

## No required party composition

A party of four identical starting loadouts is valid, and each player can
contribute: the arena applies each player's own build modifiers, and XP is
granted per present player (100 XP per boss win, half for repeats). No
mechanic requires a particular composition; the four example builds are
illustrations, not requirements.

## Solo completion path

Every boss retains a valid solo completion path. The level-1 opening
fight is unchanged: the solo level-1 starting loadout (Ordinary Ceramic,
Shoyu Tare + Nori, Mise en Place) computes to HP 100, egg damage 110%,
dodge cooldown 90%, and a fully charged egg deals 33. The opening fight
was verified beatable at level 1 (host-verified, see docs/progression.md).
A level-50 build deals 126 with a fully charged egg (2x+), so progression
makes the same fight easier, but it was never required.

## Honest gap: attribute allocation has no in-game UI

Attribute points are earned on level-up (`attributePoints = level - 1`)
and `allocate(CharacterLevel&, Attribute)` works (tested in
culinary_tests, 164 checks), and the attributes feed combat
(`computeBuild`: Vitality +4 HP each, Strength +2% egg damage, Agility
+2% walk and -2% dodge cooldown, Technique +2% charge, Endurance -2%
stun, Precision +2% egg speed, Culinary Mastery +2% synergy). But no
in-game UI spends them: no Session method and no Bowl Builder path calls
`allocate`. The example builds above are achievable in code, not yet
through gameplay. This is the top next priority (see
docs/progression-report.md, Section 42).
