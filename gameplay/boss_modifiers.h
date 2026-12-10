#pragma once
#include <cstdint>
namespace ramen {
// AAA Wave 2 Slice 9: Optional Chef's Special rematch modifiers.
enum class BossModifier : std::uint8_t {
 Standard = 0,
 ExtraSpicy = 1,
 DoubleSetup = 2,
 SpeedBroth = 3,
};

inline constexpr int kBossModifierCount = 4;

inline bool validBossModifier(BossModifier mod) {
 return static_cast<int>(mod) >= 0 && static_cast<int>(mod) < kBossModifierCount;
}
inline BossModifier cycleBossModifier(BossModifier current) {
 if (!validBossModifier(current)) return BossModifier::Standard;
 return static_cast<BossModifier>((static_cast<int>(current) + 1) % kBossModifierCount);
}

inline const char* bossModifierLabel(BossModifier mod) {
 switch (mod) {
  case BossModifier::Standard:    return "Chef's Special: Standard";
  case BossModifier::ExtraSpicy:  return "Chef's Special: Extra Spicy (+25% dmg dealt/taken)";
  case BossModifier::DoubleSetup: return "Chef's Special: Double Setup (+50% team opening)";
  case BossModifier::SpeedBroth:  return "Chef's Special: Speed Broth (faster stagger buildup)";
 }
 return "Chef's Special: Standard";
}
} // namespace ramen
