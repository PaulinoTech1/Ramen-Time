#pragma once
#include <algorithm>
#include <array>
namespace ramen {
// One geometry contract for the Market room, opening and Golden Chicken arena.
inline constexpr float kMarketFloorHalfWidth=11.f;
inline constexpr float kMarketPlayerHalfWidth=10.5f;
inline constexpr float kMarketBossHalfWidth=9.5f;
inline constexpr float kMarketProjectileHalfWidth=10.8f;
inline constexpr float kMarketMarkHalfWidth=10.2f;
struct MarketPropFootprint { float x{}, z{}, radius{}; };
inline constexpr std::array<MarketPropFootprint,3> kMarketSceneFloorProps{{
 {-6.5f,3.6f,0.45f}, // granite planter, south-west corner
 {-5.8f,3.6f,0.15f}, // yellow bollard, south edge
 {6.5f,-9.08f,0.15f}, // yellow bollard, north-east corner
}};
// Market exploration counter geometry, single-homed here so the renderer
// (native.cpp drawDistrict, district_look.h valance mark) and the
// NPC-clipping regression suite read the same boxes. Centre plus half
// extents, matching the box() convention. The counter body and top sit
// inside the world.h counter AABB (blocks |x| < 2.95 at z < -8.38); the
// valance hangs above them. No Market figure draw position may sit
// inside the body/top footprints or lose the oblique depth order to
// these boxes: the 2026-11-24 screenshot artifact was the cook's torso
// clipped by the counter top slab when the pre-walking-space counter
// footprint covered the cook's spot.
struct MarketCounterBox { float x{},y{},z{},hx{},hy{},hz{}; };
inline constexpr MarketCounterBox kMarketCounterBody{0.f,.55f,-9.08f,2.6f,.55f,.4f};
inline constexpr MarketCounterBox kMarketCounterTop{0.f,1.13f,-9.08f,2.75f,.05f,.48f};
inline constexpr MarketCounterBox kMarketCounterValance{0.f,2.2f,-8.68f,5.f,.15f,.3f};
// Market figure draw positions that live outside the roster and walk-up
// tables: the cook and the regular (session.h separation figures,
// native.cpp drawDistrict) and the story customer (native.cpp
// drawCustomer). Single-homed for the same clipping invariant.
inline constexpr float kMarketCookX=0.f;
inline constexpr float kMarketCookZ=-3.3f;
inline constexpr float kMarketRegularX=5.f;
inline constexpr float kMarketRegularZ=2.f;
inline constexpr float kMarketCustomerX=4.1f;
inline constexpr float kMarketCustomerZ=-2.8f;
inline float marketViewHalfHeight(float aspect) {
 return std::max(5.6f,11.5f/std::max(.1f,aspect));
}
}
