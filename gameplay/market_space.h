#pragma once
#include <algorithm>
namespace ramen {
// One geometry contract for the Market room, opening and Golden Chicken arena.
inline constexpr float kMarketFloorHalfWidth=11.f;
inline constexpr float kMarketPlayerHalfWidth=10.5f;
inline constexpr float kMarketBossHalfWidth=9.5f;
inline constexpr float kMarketProjectileHalfWidth=10.8f;
inline constexpr float kMarketMarkHalfWidth=10.2f;
inline float marketViewHalfHeight(float aspect) {
 return std::max(5.6f,11.5f/std::max(.1f,aspect));
}
}
