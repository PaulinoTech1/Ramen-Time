# Culinary Power Progression

New, self-contained gameplay headers. Nothing here touches the arena, the
shop, saves, input, or Java: the main agent owns integration, the Bowl
Builder UI, and JNI. The opening Golden Chicken stays beatable at level 1
with no upgrades; progression makes later fights easier, never gates the
first. Domain Expansion stays locked; no ordinary leveling grants it.

## Systems built

- `gameplay/levels.h` — Character leveling, max level 50 (`kMaxLevel`).
  XP curve `100*level` per level (1->2 costs 100, 49->50 costs 4900, 122500
  total to 50). One discretionary attribute point per level, per-attribute
  cap 20. Repeat boss wins grant half XP (integer halved, minimum 1).
  Save format `RTLEVEL 1` (magic + version + mealHash header, then one
  record per player; transactional load, corrupt input rejected untouched).
- `gameplay/bowls.h` — 7 bowl tiers, data only. Slots cap ingredient count,
  capacity caps total capacityCost. Ordinary Ceramic 2/3 through Legendary
  Worcester 8/17.
- `gameplay/ingredients.h` — 16-ingredient catalog, data only (tare, aroma
  oils, toppings, broth; no Noodle-category ingredient yet).
- `gameplay/techniques.h` — 13 techniques, data only. Slots: 2 at level 1,
  3 at 13, 4 at 25, 5 at 37-50.
- `gameplay/synergies.h` — 15 synergies, data plus pure computation.
  `activeSynergies()` returns activated ids in registry order; duplicates
  count once, no synergy activates twice.
- `gameplay/build.h` — `computeBuild()` folds level, bowl, ingredients,
  techniques, and synergies into `BuildModifiers`. Pure function, total for
  any input (see validation rules below).

## Effect semantics (one line each)

Ingredients: Shoyu Tare +10% egg damage. Shio Tare +10% egg speed. Miso
Tare -10% stun duration. Black Garlic Mayu: charged eggs mark the boss; a
second hit within 3s deals +3. Chili Oil: egg impacts burn 1 damage per 30
ticks for 3s. Chicken Fat Oil -10% dodge cooldown. Scallion Oil +5% walk
speed. Sesame Oil -10% stun duration. Chashu -10% boss damage. Menma -10%
stun duration. Nori -10% dodge cooldown. Ajitama +2 HP on every egg pickup.
Narutomaki +10% egg speed. Wood Ear Mushrooms +5% walk speed. Kombu +25%
synergy effectiveness. Double Soup +25% synergy effectiveness.

Techniques: Mise en Place: egg pickups 25% faster. Tare Reduction: a fully
charged egg deals +25% damage. Broth Emulsification: while charging, take
25% less damage. Chintan Clarification +10% egg speed. Pressure
Extraction: a fully charged egg deals double damage and consumes an extra
egg. Wok Hei: dodge covers 25% more ground. Noodle Fold: a thrown egg
ricochets once off a wall. Chashu Braise -15% boss damage. Blanch and
Shock: dodging while poisoned removes one poison dose. Double Soup
(technique): synergy effects 25% stronger. Kaedama +1 egg per pickup.
Noodle Hydration Control -15% dodge cooldown. Ajitama Equilibrium: all
equipped ingredient effects 25% stronger.

Synergies: Dark Tare +15% charged egg damage. Smoked Inferno: burn damage
doubled, garlic mark applies on burn ticks. Braised Fortress -10% boss
damage and -10% stun duration. Swift Garnish -10% dodge cooldown and +5%
walk speed. Umami Concentration +15% egg damage. Spicy Miso Burst +5 damage
on close-range egg impacts. Featherlight Bowl -15% dodge cooldown. Crystal
Broth +15% egg speed. Rich Foundation +10 max health. Layered Umami +25%
synergy effectiveness. Midnight Tonkotsu: the garlic mark also reduces boss
damage by 10% while marked. Thundering Shoyu: a fully charged hit deals +5
electric damage. Iron Chef +15 max health and -10% boss damage. Grand
Emulsion: charging damage reduction becomes 40% and the next charged egg
deals +25%. The Perfect Bowl: +2 to all attributes while the loadout is
complete.

Attributes: Vitality +4 max health per point. Strength +2% egg damage.
Agility +2% walk speed and -2% dodge cooldown. Technique +2% charge speed.
Endurance -2% stun duration. Precision +2% egg speed. Culinary Mastery +2%
synergy effectiveness. Boss damage taken floors at 30% (about 70%
resistance ceiling); dodge cooldown and stun duration floor at 50%;
synergy effectiveness caps at 200%. Dark Tare is charged-egg only and is
NOT folded into eggDamagePercent; the arena applies it at impact from
`activeSynergies()`, as with the other impact-time synergies.

## Loadout validation rules (inside computeBuild)

Unknown ingredient/technique ids are ignored; an unknown bowl id falls back
to Ordinary Ceramic. Only the first N ingredients by loadout order count (N
= bowl slots); a repeated ingredient keeps only its first slot. Ingredients
whose total capacityCost exceeds the bowl's capacity are dropped from the
end until it fits. Technique-slot enforcement is the loadout editor's job,
not computeBuild's. Equilibrium scales only the ingredient/synergy part of
each percent by 1.25 (integer math, truncating); bowl and technique parts
are never scaled. Grand Emulsion grants the 40% charging shield even
without Broth Emulsification equipped.

## What is NOT built

No Bowl Builder UI modal (main agent owns UI wiring). No arena integration
(main agent owns it; `computeBuild` is pure and ready to wire in). No
Java/JNI (main agent owns it). No technique mastery levels (Apprentice to
Master is a future layer; the base technique only is defined). No
Noodle-category ingredient yet (the catalog reserves the category). No
changes to any existing file: these headers are additive only.

## Test

The main agent wires the suite into CMake; for now it compiles standalone:

```
g++ -std=c++20 -I. tests/culinary_tests.cpp -o build/culinary_tests && ./build/culinary_tests
```

Expected: `culinary checks=164 PASS`.
