# Progression

Two progression systems. The Culinary Power Progression (levels, bowls,
ingredients, techniques, synergies) is the character build system; the soy
sauce and encounter progression is the counter shop and recorded outcomes.
Both are offline-first and save to versioned, checksummed records.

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
  cap 20. Repeat boss wins grant half XP (integer halved, minimum 1);
  repeat is per boss, from the boss record: a first win against a new
  boss always grants the full 100, even after other bosses were beaten.
  All XP grants flow through `Session::awardXp` (the single entry point),
  so quest XP grants level-up rewards too. Save format `RTLEVEL 1` (magic + version + mealHash header, then one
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
- `gameplay/loadouts.h` — Per-player Bowl Builder loadout (bowl, slotted
  ingredients and techniques, owned catalog bits). Save format `RTLOADOUT 1`
  (magic + version + mealHash header, one record per player; transactional
  load, validated against the party levels). Starting loadout: Ordinary
  Ceramic, Shoyu Tare + Nori, Mise en Place.

## Effect semantics (one line each)

Ingredients: Shoyu Tare +10% egg damage. Shio Tare +10% egg speed. Miso
Tare -10% stun duration. Black Garlic Mayu: fully charged eggs mark the
boss for 3s; another fully charged hit while marked deals +3. Chili Oil:
egg hits burn 1 damage every half second for 3s (a re-hit refreshes the
burn without resetting its rhythm). Chicken Fat Oil -10% dodge cooldown. Scallion Oil +5% walk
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

Synergies: Dark Tare +15% charged egg damage. Smoked Inferno: chili burn
deals 1 extra damage per burn hit, 2 at the 200% synergy cap (the
garlic-mark-on-burn clause was never implemented and is dropped from the
text). Braised Fortress -10% boss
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

## Integration status

Arena integration is done: the Session holds per-player levels and
loadouts, applies builds before every fight, and grants 100 XP per boss
win (half for a repeat win against the same boss, exactly once per
victory). The opening / hungry-rematch victories count toward the Golden
Chicken win count for the repeat rule but do not mark the boss defeated
or liberate the Market; the final rematch owns those. Fight-start health scales
with build maxHealth (100 at level 1, up to 400). The arena save is
RTARENA 4 (garlic-mark/burn/ricochet fields, 400 HP cap; v3 records still
load). JNI save/restore for RTLEVEL and RTLOADOUT exists and is wired into
GameActivity (restored before loadouts, since the loadout restore validates
against the party levels; saved on persist and on rotation). Boss balancing,
host-verified: a level-1 fully charged egg deals 33, a level-50 one deals
126 (2x+); the opening fight is unchanged at level 1.

## Bowl Builder UI and quest rewards

The Bowl Builder (`gameplay/bowl_builder.h`) is a per-player modal opened
from the ramen counter (a BOWL BUILDER button, like the SOY SAUCES button;
mutually exclusive with the soy shop). Left/right switches the section
(Bowl, Ingredients, Techniques), up/down moves the cursor within the
section's owned list, confirm equips (or unequips an already-equipped
item), dodge closes. Only owned items can be equipped, and the bowl's
slots/capacity and the level's technique slots are enforced in the modal,
so it never produces a loadout computeBuild would trim. The text shows the
item at the cursor, the current loadout, and the computed build (HP, egg
damage/speed, walk, dodge cooldown, boss damage). JNI: openBowlBuilder,
bowlBuilderStatus, bowlBuilderText; Java shows it in the HUD. The C++
modal and its reward wiring are host-verified (84 checks); the Java
button, HUD, and the RTLEVEL/RTLOADOUT persistence are UNVERIFIED on
device until the Pixel build runs.

Rewards feed progression from three sources. Quest rewards (all four
players, matching the soy grant): Perfect Pressure (q7) grants Pressure
Extraction and the Forged Iron Bowl; Restaurant Owner (q8) grants the
Artisan Bowl and Black Garlic Mayu; Lab Researcher (q9) grants Kombu;
Struggling Restaurant (q15) grants Chashu; Activists (q11) grant Chili
Oil; Delivery Riders (q17) grant Miso Tare; Last Bowl (q23) grants the
Imperial Bowl; completing all 20 story quests grants the Legendary
Worcester Bowl. Level rewards: the first boss win grants the Reinforced
Street Bowl, and leveling up learns every technique whose minLevel is met
plus, at level 20, the Double Soup ingredient and Master Chef Bowl. Tasting:
each counter visit, every player tastes one new ingredient in catalog
order (Shio Tare first, Wood Ear last); eight visits complete the set.

## What is NOT built

Technique mastery, noodle-category ingredients, and the Perfect Pressure challenge are now built on branch `codex/attribute-points-bowl-builder` (host-verified, 37/37 suites green; see below). Attribute spending was added to the Bowl Builder's fourth section on the same branch and is host-verified. Existing `RTLEVEL 1` records persist the allocated points without a migration. What remains unverified: the Android APK build and all device testing (no Java, Gradle, Android SDK, NDK, or adb on the host used for this sprint; the Pixel build stays the owner's step). The prior sprint report describes the state of `main` before this follow-up.

## Built on branch `codex/attribute-points-bowl-builder` (host-verified)

- **Attribute allocation**: fourth Bowl Builder section (Attributes), one point per level, per-attribute cap 20, anti-mash on confirm, per-player independence, persists in `RTLEVEL 1`.
- **Technique mastery**: five tiers (Apprentice to Master), XP thresholds {0, 10, 30, 70, 150}, earned only by meaningful combat events (1 XP per event, 5s cooldown per technique), per-player, persisted as `RTMASTERY 1`. Mastery bonuses feed `computeBuild` (charge speed, shield, ricochet damage, dodge speed, pickup cooldown, poison immunity, and more).
- **Noodle ingredients**: four noodle-category ingredients (Thin Alkaline, Thick Wavy, High-Hydration, Firm Low-Hydration, catalog indices 16-19, granted at levels 10/15/20/25) and four synergies (Precision Broth, Heavy Miso, Noodle Flow, Iron Texture). Catalog is 20 ingredients, 19 synergies.
- **Bowl Builder presentation**: slots/capacity used, active synergies, mastery tier per technique, attribute values with derived combat stats.
- **Combat validation**: dedicated arena integration tests for defense, stun, charged damage, charge shield, garlic mark, chili burn, and synergy rules.
- **Perfect Pressure challenge**: the q7 engineers quest now opens a cooking-engineering modal (pressure 1-3 atm, duration 5-20 min, power 1-5, broth 2-6 cups; quality 0-100, success at 70+). The Pressure Extraction technique and Forged Iron Bowl are earned by completing the challenge, not by the dialogue choice; the Boiler Tare narrative reward still comes from the choice. Dodging closes the modal without rewards; the challenge reopens on the next counter visit.
- **JNI/Java**: `pressureChallengeStatus` / `pressureChallengeText` added alongside the existing Bowl Builder JNI; the challenge renders in the HUD as "RAMEN TIME | PERFECT PRESSURE". All JNI/Java for mastery and the challenge is host-checked by signature cross-check only (78/78 declarations matched) and is UNVERIFIED on device.

## Reports (progression spec, Sections 31 and 42)

- Section 31 (four-player cooperative builds): docs/progression-cooperative-builds.md. The four example party builds are valid and mechanically distinct; per-player builds are independent; the solo level-1 path is intact.
- Section 42 (required report): docs/progression-report.md. What was inspected, modified, and implemented; test and build results; performance; known issues; next priorities.

## Test

```
g++ -std=c++20 -I. tests/culinary_tests.cpp -o build/culinary_tests && ./build/culinary_tests
```

Expected: `culinary checks=164 PASS`. The integration suite is
`tests/progression_integration_tests.cpp` (47 checks, wired into CMake).

# Soy sauce and encounter progression

Current Android development build adds a postfight counter shop and recorded outcomes. The owner requested development without interactive test prompts; this build is packaged for a later playtest and does not replace the last physically accepted two-player build.

## Play loop

The guided opening still starts an unupgraded three-phase fight. A defeat preserves campaign facts and offers Cross retry, Square ramen counter, Triangle district exploration. At the counter, L1 (configured Guard binding) opens the soy case; the touch SOY SAUCES action does the same. Close with Circle or that action. Shop input is independent per player: left-stick up/down selects, Confirm/Cross or Throw/R1 buys/equips. One player can close the shared menu. Food, quests and cat menus cannot open through the shop.

Each player owns a separate sauce collection, loadout and noodle-ticket balance. Equipment costs once and can be re-equipped free. No sauce can be used before purchase. No-sauce is always free. Food and sauce use the same existing per-player tickets; a complete boss victory awards the existing six tickets once, capped99. Victory/defeat counters saturate100000. Late joining cannot silently revive a resolved defeat. Square takes priority over simultaneous retry input; held confirmation cannot leak from a menu into retry.

| Sauce | Price | Implemented effect |
|---|---:|---|
| None |0|Original fight tuning|
| Light Shoyu |4|Walking4.0->4.6 units/s; dodge cooldown0.65->0.55s; dodge burst unchanged|
| Dark Shoyu |6|Fire/burnt-egg damage ceil(base*0.65), minimum1|
| Tamari |6|Electric-egg damage ceil(base*0.65), minimum1|
| White Shoyu |5|Scream stun45->27 ticks|
| Aged Shoyu |6|Egg damage floor(base*1.25): quick10->12, full charge30->37|
| Black Garlic Shoyu |6|Poison damage on alternating30-tick checks, roughly twice survival time; dose/contagion and cure rules unchanged|

Only one sauce is equipped per player. All six are functional, not placeholders. Smoked/Legendary and broader district discovery are future work. No claims about physical properties of real soy sauce.

Note: the soy catalog has since grown to 18 sauces (see `gameplay/soy.h`); the table above lists the original shop sauces. The 11 quest sauces are earned by completing story quests, not bought.

## Fairness and victory

The opening/replayed original sequence forces no-sauce, regardless of owned equipment; rematches use selected gear and existing hunger rules. No artificial boss health floor or opening loss script was introduced. Full three-phase victory records a real result. An opening victory records a persistent secret-win fact, with a provisional alternate route; no complete alternate ending or Domain grant is claimed. Legacy saves without progress records do not invent an opening victory.

The ordinary chicken presentation derives from the existing defeat tick: collapse, green-to-white transition, scream ring, stand, walk, then disappear. It never dies. The battle music ends; deliberate arrival/farewell silence is selected by the pure music policy. Actual scream/impact sound effects are still missing. Poltriumph feather parts are green and no longer flap; body/phase mechanics are preserved. Native health bars and a shorter combat HUD retain readable health/egg/charge/help state.

## Persistence and ownership

Session owns CampaignProgress; Arena owns a four-slot derived Soy array. RPG progression is RTPROGRESS 2 (512-byte input limit; v1 records still load), checksum/version/range/ownership checks and transactional decode. Shop/cursor/held inputs are ephemeral and close on restore. Existing save records remain separate. Java writes progress, meal and encounter records together in the existing SharedPreferences editor when a purchase/run/outcome revision changes, plus lifecycle saving. Autosave uses apply(), not a confirmed synchronous disk flush; crash-durability acceptance is pending. No recurring per-frame disk save.

RTARENA 4 field layout: the arena record carries garlic-mark/burn/ricochet fields and a 400 HP cap, and v3 records still load with the new fields defaulted. Its projectile damage bound is 400 to admit a maxed level-50 build's charged egg (~234); 401+ remains rejected. Older APKs may reject a save containing an active upgraded projectile: backward loading is supported, downgrade compatibility is not guaranteed. Derived gear is reapplied by Session, not duplicated in the fight record. Counter revisions are bounded and excluded from persistence.

## Verification

New progression suite covers purchases/costs, isolation, held inputs, actual modifier pipelines, contagion, save bounds/corruption/roundtrip, upgraded projectiles, outcome idempotence/reload/saturation, legacy migration, menu/late-join boundaries and a 12000-tick upgraded four-player soak. The full native regression set and JVM music policy tests pass. These are software results, not new hardware/FPS/rumble acceptance. Exact local evidence and the staged APK are recorded in docs/latest_codex_delivery.md on the development workstation; raw diagnostics and APKs are excluded from source control.
