#pragma once
namespace ramen {
// The per-player combat build: the computed modifiers a loadout confers.
// Kept in its own header (no includes) so the arena can hold a
// std::array<BuildModifiers,4> without pulling in the whole build system:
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
 // Impact-time synergy flags (the arena reads these at egg impact; the
 // percent/flag effects above are folded into the modifiers directly).
 bool darkTare{false}; // +15% charged egg damage
 bool smokedInferno{false}; // burn damage doubled, garlic mark on burn ticks
 bool spicyMiso{false}; // +5 damage on close-range egg impacts
 bool thunderingShoyu{false}; // a fully charged hit deals +5 electric damage
 bool midnightTonkotsu{false}; // the garlic mark also cuts boss damage 10%
 bool grandEmulsion{false}; // fully charged eggs deal +25% (the "next
 // charged egg" bonus; every fully charged egg qualifies while equipped)
};
}
