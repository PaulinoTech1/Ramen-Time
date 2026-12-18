#pragma once
namespace ramen {
// The per-player combat build: the computed modifiers a loadout confers.
// Kept in its own header (no includes) so the arena can hold a
// std::array<BuildModifiers,12> without pulling in the whole build system:
// build.h -> levels.h -> restaurant.h -> arena.h would be a cycle if
// arena.h included build.h. computeBuild (gameplay/build.h) produces this;
// the arena only reads it. The level-1 baseline is all 100s and no flags,
// so a default-constructed BuildModifiers reproduces the pre-progression
// combat behavior exactly.
// Resistance ceiling: bossDamagePercent floors at 30 (about 70% resistance).
struct BuildModifiers {
 int maxHealth{100};
 int eggDamagePercent{100};
 int walkPercent{100};
 int dodgeCooldownPercent{100};
 int chargePercent{100};
 int stunPercent{100};
 int bossDamagePercent{100};
 int eggSpeedPercent{100};
 int synergyPercent{100};
 // Synergy effectiveness scaling for synergy-derived magnitudes (percent
 // bonuses and flat impact bonuses alike): the identity at 100%, so the
 // level-1 baseline and every build without a synergy source are unchanged.
 // Culinary Mastery, Kombu, Double Soup, Layered Umami, and the synergy
 // bowls feed synergyPercent in computeBuild; the arena and the regional
 // encounter scale Dark Tare, Grand Emulsion, Heavy Miso, Spicy Miso,
 // Thundering Shoyu, Smoked Inferno, and Midnight Tonkotsu through this.
 int synergyBonus(int base) const { return base*synergyPercent/100; }
 int pickupBonus{0};
 int healOnPickup{0};
 bool ricochet{false};
 bool pressureDouble{false};
 bool garlicMark{false};
 bool chiliBurn{false};
 bool dodgeCuresPoison{false};
 bool chargeShield{false};
 int chargeShieldPercent{25};
 bool tareReduction{false};
 bool miseEnPlace{false};
 bool equilibrium{false};
 bool wokHei{false}; // dodge covers 25% more ground
 // Mastery bonuses (technique mastery tiers; 0 when no mastery is equipped
 // or the technique is at Apprentice). Bounded by the mastery table; none
 // removes a cooldown, grants invulnerability, or creates an infinite loop.
 int masteryChargedDamage{0}; // extra % on fully charged eggs (Tare Reduction)
 int masteryDodgeSpeed{0}; // extra % dodge speed (Wok Hei)
 int masteryRicochetDamage{0}; // extra % on bounced (ricochet) eggs (Noodle Fold)
 int masteryPickupCooldown{0}; // extra % pickup cooldown reduction (Mise en Place)
 int masteryPoisonImmunity{0}; // ticks of poison immunity after a dodge-cure (Blanch and Shock)
 // Bitmask of equipped technique indices (kTech* constants, 13 bits). The
 // arena reads this to decide which techniques earn mastery XP from an
 // event; the mastery system reads it through computeBuild.
 int techMask{0};
 // Impact-time synergy flags (the arena reads these at egg impact; the
 // percent/flag effects above are folded into the modifiers directly).
 bool darkTare{false}; // +15% charged egg damage
 bool smokedInferno{false}; // burn damage +synergyBonus(1): 2 per burn hit, 3 at the 200% synergy cap
 bool spicyMiso{false}; // +5 damage on close-range egg impacts
 bool thunderingShoyu{false}; // a fully charged hit deals +5 electric damage
 bool midnightTonkotsu{false}; // the garlic mark also cuts boss damage 10%
 bool grandEmulsion{false}; // fully charged eggs deal +25% (the "next
 // charged egg" bonus; every fully charged egg qualifies while equipped)
 // Noodle effects (Thick Wavy Noodles and the Heavy Miso synergy): fully
 // charged eggs deal +15% each, stacking to +30% when both are active.
 bool heavyNoodle{false}; // Thick Wavy Noodles equipped
 bool heavyMiso{false}; // Heavy Miso synergy active (Thick Wavy + Miso Tare)
};
}
