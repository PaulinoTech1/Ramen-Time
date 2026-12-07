#pragma once
#include "world.h"
#include "boss_progress.h"
#include <array>
#include <cmath>
#include <string>
namespace ramen {
// District Ramen Shops: turns Worcester's ramen shops into lively places to
// visit, eat local specialty bowls, recover HP, earn small XP treats, and hear
// local Worcester chefs — not just boss fight arenas.
// Shops tied to a boss venue open as cozy neighborhood counters as soon as
// that venue's boss is defeated; Shrewsbury Street and Elm Park have always-open
// neighborhood ramen spots from the moment you arrive!
struct DistrictRamenShop {
 AreaId area;
 float x,z;
 BossId requiredBoss; // BossId::Count means always open
 const char* shopName;
 const char* chefName;
 const char* signatureBowl;
 const char* chefLine;
 int healAmount;
 int bonusXp;
};
inline constexpr int kDistrictShopCount=10;
inline constexpr std::array<DistrictRamenShop,kDistrictShopCount> kDistrictRamenShops{{
 {AreaId::ShrewsburyStreet, 5.f, 3.f, BossId::BrothBroker,
  "Shrewsbury Exchange Noodle Bar", "Chef Elena", "Golden Tare Exchange Bowl",
  "Chef Elena: Welcome to Shrewsbury Street! Here's a steaming Golden Tare Exchange Bowl — on the house for Worcester's finest.",
  35, 15},
 {AreaId::Canal, 5.f, -2.f, BossId::KettleWarden,
  "Harding Street Pressure Kettle", "Chef Marco", "Canal Miso-Tonkotsu",
  "Chef Marco: Four ajitama, zero pressure fines! Sit down and enjoy the Canal District's richest Miso-Tonkotsu.",
  40, 15},
 {AreaId::PortlandStreet, -5.f, 2.f, BossId::CensusHen,
  "Union Express Ramen Counter", "Chef Priya", "Commuter Shoyu Express",
  "Chef Priya: Hot off the Union Station line — crisp bamboo shoots and clear shoyu broth to keep you moving!",
  35, 15},
 {AreaId::WorcesterCommon, 5.f, 2.f, BossId::Glassbeak,
  "Burnside Heritage Broth House", "Chef Hannah", "1669 Common Shio Classic",
  "Chef Hannah: Sunlight through the glass garden and a crystal-clear Shio bowl — pure Worcester Common comfort.",
  40, 15},
 {AreaId::KelleySquare, -5.f, -2.f, BossId::ChashuEmperor,
  "Peanut Roundabout Chashu Kitchen", "Chef Sal", "Seven-Way Garlic Chashu",
  "Chef Sal: Navigating Kelley Square builds an appetite! Thick-cut braised chashu and roasted garlic oil coming right up.",
  45, 20},
 {AreaId::SouthbridgeStreet, 0.f, 3.f, BossId::ChimneyRooster,
  "Vernon Hill Wok-Hei Ramen", "Chef Rosa", "Smoked Tare Char-Bowl",
  "Chef Rosa: The flue is clear and the broth is singing! Try our smoky roasted-scallion tare bowl.",
  40, 15},
 {AreaId::NorwichStreet, 3.f, 3.f, BossId::LatticeBantam,
  "Dead City Midnight Broth Stand", "Chef Dev", "After-Hours Spicy Tantanmen",
  "Chef Dev: Quiet night on Norwich Street — nothing warms you up like toasted sesame and chili oil tantanmen!",
  40, 15},
 {AreaId::QuinsigamondLake, kLakeShallowsX, kLakeShallowsZ, BossId::BrineMatriarch,
  "Regatta Point Brine Shack", "Chef Lin", "2000m Rowing Shio-Brine",
  "Chef Lin: Fresh off Lake Quinsigamond! Perfectly balanced sea-salt broth and crisp scallions for the whole crew.",
  45, 20},
 {AreaId::ShrewsburyStreet, 0.f, -2.5f, BossId::Count,
  "Restaurant Row Tasting Hall", "Chef Nino", "Shrewsbury Truffle-Shoyu Flight",
  "Chef Nino: Welcome to Shrewsbury Street, Worcester's Restaurant Row! Sample our three-broth tasting flight!",
  50, 20},
 {AreaId::ElmPark, 0.f, -2.5f, BossId::Count,
  "Highland Footbridge Ramen Kiosk", "Chef Mei", "1854 Park Yuzu-Shio",
  "Chef Mei: Take a breather by the red footbridge! Bright yuzu-shio ramen tastes best in the Elm Park breeze.",
  45, 15},
}};
inline const DistrictRamenShop* openShopAt(AreaId area,float px,float pz,const BossProgress& progress) {
 for(const auto& shop:kDistrictRamenShops) {
  if(shop.area!=area) continue;
  if(shop.requiredBoss!=BossId::Count && !progress.bosses[static_cast<std::size_t>(shop.requiredBoss)].defeated) continue;
  const float dx=px-shop.x,dz=pz-shop.z;
  if(dx*dx+dz*dz<=4.f) return &shop;
 }
 return nullptr;
}
inline std::string districtShopPrompt(const DistrictRamenShop& shop) {
 return std::string("Press Confirm to eat at ")+shop.shopName+" ("+shop.signatureBowl+").";
}
} // namespace ramen
