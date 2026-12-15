#pragma once
#include "world.h"
#include "boss_progress.h"
#include <array>
#include <cmath>
#include <charconv>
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
inline constexpr int kDistrictShopCount=18;
inline constexpr std::array<DistrictRamenShop,kDistrictShopCount> kDistrictRamenShops{{
 {AreaId::ShrewsburyStreet, 5.f, 3.f, BossId::BrothBroker,
  "Shrewsbury Exchange Noodle Bar", "Chef Elena", "Golden Tare Exchange Bowl",
  "Chef Elena: Welcome to Shrewsbury Street! Here's a steaming Golden Tare Exchange Bowl, on the house for Worcester's finest.",
  35, 15},
 {AreaId::Canal, 5.f, -2.f, BossId::KettleWarden,
  "The Harding Kettle", "Chef Marco", "Canal Miso-Tonkotsu",
  "Chef Marco: Four ajitama, zero pressure fines! Sit down and enjoy the Canal District's richest Miso-Tonkotsu.",
  40, 15},
 {AreaId::PortlandStreet, -5.f, 2.f, BossId::CensusHen,
  "Ledger & Ladle", "Chef Priya", "Commuter Shoyu Express",
  "Chef Priya: Hot off the Union Station line: crisp bamboo shoots and clear shoyu broth to keep you moving!",
  35, 15},
 {AreaId::WorcesterCommon, 5.f, 2.f, BossId::Glassbeak,
  "The Conservatory", "Chef Hannah", "1669 Common Shio Classic",
  "Chef Hannah: Sunlight through the glass garden and a crystal-clear Shio bowl, pure Worcester Common comfort.",
  40, 15},
 {AreaId::KelleySquare, -5.f, -2.f, BossId::ChashuEmperor,
  "The Peanut", "Chef Sal", "Seven-Way Garlic Chashu",
  "Chef Sal: Navigating Kelley Square builds an appetite! Thick-cut braised chashu and roasted garlic oil coming right up.",
  45, 20},
 {AreaId::SouthbridgeStreet, 0.f, 3.f, BossId::ChimneyRooster,
  "Vernon Hill Wok-Hei", "Chef Rosa", "Smoked Tare Char-Bowl",
  "Chef Rosa: The flue is clear and the broth is singing! Try our smoky roasted-scallion tare bowl.",
  40, 15},
 {AreaId::NorwichStreet, 3.f, 3.f, BossId::LatticeBantam,
  "Dead City Midnight Broth Stand", "Chef Dev", "After-Hours Spicy Tantanmen",
  "Chef Dev: Quiet night on Norwich Street. Nothing warms you up like toasted sesame and chili oil tantanmen!",
  40, 15},
 {AreaId::QuinsigamondLake, kLakeShallowsX, kLakeShallowsZ, BossId::BrineMatriarch,
  "Regatta Point Brine Shack", "Chef Lin", "2000m Rowing Shio-Brine",
  "Chef Lin: Fresh off Lake Quinsigamond! Perfectly balanced sea-salt broth and crisp scallions for the whole crew.",
  45, 20},
 {AreaId::ShrewsburyStreet, 0.f, -2.5f, BossId::Count,
  "Restaurant Row Tasting Hall", "Chef Nino", "Shrewsbury Truffle-Shoyu Flight",
  "Chef Nino: Welcome to Shrewsbury Street, Worcester's Restaurant Row! Sample our three-broth tasting flight!",
  50, 20},
 // Living Worcester remaining-items: Mei's always-open serving
 // counter stands east of the kiosk door (boss trigger 0,-3.5), so
 // eating and stepping inside are two physical places with two
 // prompts, not one ambiguous disc. Heal/XP/buff/index unchanged.
 {AreaId::ElmPark, 2.4f, -1.6f, BossId::Count,
  "The Footbridge", "Chef Mei", "1854 Park Yuzu-Shio",
  "Chef Mei: Take a breather by the red footbridge! Bright yuzu-shio ramen tastes best in the Elm Park breeze.",
  45, 15},
 // Optional pig venues (pig-bosses depth, 2026-12-09): the Chashu
 // kitchen above already served after liberation; the broth lab and
 // the truffle house now do too, so every pig venue is a place the
 // party returns to, not only a sparring trigger. Appended at the
 // end so existing shop indices (tasted mask, buff table, unlock
 // table) keep their meaning in old saves.
 {AreaId::Canal, kBrothLabX, kBrothLabZ, BossId::TonkotsuTitan,
  "Vessel Nine", "Chef Ingrid", "Titan Paitan, Vessel Nine",
  "Chef Ingrid: The vessels hold steady now. Vessel Nine, emulsified under laboratory conditions, served without incident.",
  45, 20},
 {AreaId::WorcesterCommon, kTruffleHouseX, kTruffleHouseZ, BossId::TruffleTyrant,
  "The Gilded Ladle", "Chef Auguste", "Truffle Mayu, Critic's Portion",
  "Chef Auguste: The court is adjourned and the table is yours. One bowl, judged kindly this time.",
  45, 20},
 // Liberated eat service for the six seal venues that had none
 // (Boss decision 2026-12-15 02:49 EST, standard values): appended
 // at indices 12-17 so existing indices 0-11 keep their tasted-mask
 // meaning in old saves (append-only; the mask is unsigned and
 // 18 bits fit). Names, chefs, and bowls are exactly the
 // boss_shops.h records for these venues; heal 40 / bonus XP 15 is
 // the modal existing liberated value, and the buff is the
 // shopBuffFor default (GuardShield), no new buff case. Each opens
 // only after its boss is defeated, at the venue entrance trigger.
 {AreaId::PortlandStreet, kRailPlatformX, kRailPlatformZ, BossId::RailConductor,
  "Track Two", "Chef Bruno", "Departure Shoyu, Track Two",
  "Chef Bruno: Track Two is boarding bowls again. Departure Shoyu, on schedule, ticket stub optional.",
  40, 15},
 {AreaId::WorcesterCommon, kGeometryHallX, kGeometryHallZ, BossId::ChalkComb,
  "The Proof Kitchen", "Chef Ada", "Axiom Chalk-Dusted Shoyu",
  "Chef Ada: Proof accepted. One Axiom Chalk-Dusted Shoyu, and the working is yours to eat.",
  40, 15},
 {AreaId::QuinsigamondLake, kOrchardX, kOrchardZ, BossId::OrchardHen,
  "The Orchard Shed", "Chef Hazel", "Harvest Scallion Shoyu",
  "Chef Hazel: Scallions were asked for, politely, and they said yes. Harvest Scallion Shoyu, fresh from the shed.",
  40, 15},
 {AreaId::WorcesterCommon, kBellTowerX, kBellTowerZ, BossId::Bellringer,
  "The Bell Chamber", "Chef Clara", "Resonance Clear Broth",
  "Chef Clara: Softly, now. Resonance Clear Broth, served between tolls.",
  40, 15},
 {AreaId::KelleySquare, kLibraryStacksX, kLibraryStacksZ, BossId::ArchivistChick,
  "The Reading Room", "Chef Miriam", "Margin-Note Miso",
  "Chef Miriam: Margin-Note Miso, quiet as the stacks. Footnotes available on request.",
  40, 15},
 {AreaId::PortlandStreet, kLanternHouseX, kLanternHouseZ, BossId::LanternFowl,
  "The Lantern House", "Chef Yuki", "Final Illumination Shoyu",
  "Chef Yuki: Your lantern is lit. Final Illumination Shoyu, and the dark can wait outside.",
  40, 15},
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
enum class ShopBuffKind : int;
inline ShopBuffKind shopBuffFor(int shopIdx);
inline const char* shopBuffLabel(ShopBuffKind k);
// Interiors depth 3: a chef line must not claim a time or weather that
// is not true. Dev's quiet night, Hannah's sunlight, Mei's park breeze,
// and Lin's fresh-off-the-lake rowing each hold only in their condition;
// outside it the same chef says the honest version. Every other line is
// condition-neutral and rides unchanged.
inline std::string districtShopChefLine(int shopIdx,int hour,bool raining) {
 if(shopIdx<0 || shopIdx>=kDistrictShopCount) return "";
 const bool night=hour>=22 || hour<6;
 switch(shopIdx) {
  case 3: // Chef Hannah, The Conservatory
   if(raining) return "Chef Hannah: Rain on the glass garden roof, and a crystal-clear Shio bowl inside. Pure Worcester Common comfort.";
   if(night) return "Chef Hannah: Lamplight through the glass garden and a crystal-clear Shio bowl. Pure Worcester Common comfort.";
   break;
  case 6: // Chef Dev, Dead City Midnight Broth Stand
   if(!night) return "Chef Dev: Daylight on Norwich Street, same answer. Nothing warms you up like toasted sesame and chili oil tantanmen!";
   break;
  case 7: // Chef Lin, Regatta Point Brine Shack
   if(raining) return "Chef Lin: Rain over Lake Quinsigamond, hot broth under the shack roof. Sea-salt and crisp scallions for the whole crew.";
   if(night) return "Chef Lin: The lake is dark and quiet. Sea-salt broth and crisp scallions for the whole crew.";
   break;
  case 9: // Chef Mei, The Footbridge
   if(raining) return "Chef Mei: Shelter by the red footbridge a minute. Bright yuzu-shio ramen tastes best out of the rain.";
   if(night) return "Chef Mei: Quiet by the red footbridge tonight. Bright yuzu-shio ramen, best eaten warm.";
   break;
  default: break;
 }
 return kDistrictRamenShops[static_cast<std::size_t>(shopIdx)].chefLine;
}
// AAA Slice 3.2: Signature transient district buffs & Worcester Ramen Passport
enum class ShopBuffKind : int { None=0, DodgeSnap=1, ChargedThrow=2, ReviveSpeed=3, BonusXp=4, GuardShield=5 };
inline constexpr int kShopBuffDurationTicks = 18000; // 5 minutes at 60 Hz
inline ShopBuffKind shopBuffFor(int shopIdx) {
 switch (shopIdx) {
  case 2: return ShopBuffKind::DodgeSnap;    // Ledger & Ladle shoyu: +15% dodge recovery & walk snap
  case 4: return ShopBuffKind::ChargedThrow; // Kelley Square Garlic Chashu: +15% charged throw damage
  case 9: return ShopBuffKind::ReviveSpeed;  // Elm Park Yuzu-Shio: +20% revive & self-recovery speed
  case 8: return ShopBuffKind::BonusXp;      // Shrewsbury Truffle-Shoyu Flight: +20% XP gain
  default: return ShopBuffKind::GuardShield; // Canal Miso-Tonkotsu & others: guard resilience
 }
}
inline const char* shopBuffLabel(ShopBuffKind k) {
 switch (k) {
  case ShopBuffKind::DodgeSnap: return "+15% Dodge & Walk Snap";
  case ShopBuffKind::ChargedThrow: return "+15% Charged Throw Damage";
  case ShopBuffKind::ReviveSpeed: return "+20% Revive & Recovery Speed";
  case ShopBuffKind::BonusXp: return "+20% XP Gain";
  case ShopBuffKind::GuardShield: return "Guard Resilience: guarded hits -25%";
  default: return "None";
 }
}
// Interiors depth 4: the result banner states the party's actual
// heal. The pressing player at full HP beside a hurt party read
// "HP already full" while the party gained HP. Min/max actual gain
// among present players: uniform reads once, mixed reads the range.
inline std::string districtShopHealNote(int minActual,int maxActual) {
 if(maxActual<=0) return "HP already full";
 if(minActual==maxActual) return "Party HP +"+std::to_string(maxActual);
 return "Party HP +"+std::to_string(minActual)+" to +"+std::to_string(maxActual);
}
// Remaining buff time in player units, rounded up so an active buff
// never reads 0. The 5-minute duration is exploration and fight time
// alike: Session ticks it on every step.
inline std::string shopBuffRemainingText(int ticks) {
 if(ticks<=0) return "expired";
 const int seconds=(ticks+59)/60;
 if(seconds>=60) return std::to_string((seconds+59)/60)+" min left";
 return std::to_string(seconds)+" s left";
}
// Interiors depth 4: eating at a second shop replaces the active
// buff. The prompt states the loss before commitment when a
// different buff is live; a same-buff refresh needs no warning.
inline std::string districtShopBuffReplaceNote(ShopBuffKind current,int currentTicks,ShopBuffKind next) {
 if(current==ShopBuffKind::None || currentTicks<=0 || current==next) return "";
 return "Eating here replaces "+std::string(shopBuffLabel(current))+" ("+shopBuffRemainingText(currentTicks)+").";
}
inline std::string formatRamenPassport(unsigned tastedMask) {
 int count = 0;
 for (int i = 0; i < kDistrictShopCount; ++i) if ((tastedMask & (1u << static_cast<unsigned>(i))) != 0) ++count;
 std::string out;
 out.reserve(80);
 char num[16];
 auto appendInt = [&out, &num](int v) {
  const auto r = std::to_chars(num, num + sizeof(num), v);
  out.append(num, r.ptr);
 };
 out += "Worcester Ramen Passport: ";
 appendInt(count);
 out += "/";
 appendInt(kDistrictShopCount);
 out += " shops sampled";
 if (count == kDistrictShopCount) out += " [MASTER TASTER OF THE 508!]";
 return out;
}
inline std::string districtShopPrompt(const DistrictRamenShop& shop) {
 const int shopIdx=static_cast<int>(&shop-kDistrictRamenShops.data());
 return std::string("Press Confirm to eat at ")+shop.shopName+" ("+shop.signatureBowl+", free: up to +"+
  std::to_string(shop.healAmount)+" HP party, "+shopBuffLabel(shopBuffFor(shopIdx))+" for 5 min).";
}
} // namespace ramen
