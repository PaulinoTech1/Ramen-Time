#pragma once
#include <algorithm>
#include "build_types.h"
namespace ramen {
// The gear slot's effect on a computed build (pressure_suit.h has the
// slot and how it is earned). Kept tiny so the Bowl Builder can show the
// same numbers the arena gets without pulling in the world.
// The worn pressure suit: stun taken x0.8 after the Endurance floor (never
// below 40% of base), +15 max health (cap 400). The boss is untouched.
inline constexpr int kGearMaxHealthBonus = 15;
inline constexpr int kGearStunScalePercent = 80, kGearStunFloor = 40;
inline void applyGearToBuild(BuildModifiers& m, bool worn) {
 if (!worn) return;
 m.maxHealth = std::min(400, m.maxHealth + kGearMaxHealthBonus);
 m.stunPercent = std::max(kGearStunFloor, m.stunPercent * kGearStunScalePercent / 100);
}
}
