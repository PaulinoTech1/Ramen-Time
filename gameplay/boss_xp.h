#pragma once
#include <algorithm>
#include "boss_registry.h"
namespace ramen {
// LIVING-WORCESTER-2 Phase 2 (D-LW2): Coherent Level 1-50 culinary XP economy.
// Scales regional, pig, Golden, and Susano victories so a thorough first
// campaign naturally reaches Level 20-24 (unlocking 3-4 technique slots and
// mid/high culinary techniques), while Daily 508 Bounties + Kaedama NG+
// carry characters smoothly to Level 50 (Ajitama Equilibrium).
inline constexpr int kStoryQuestCompletionXp = 250;
inline constexpr int kDistrictShopFirstXp = 100;
inline constexpr int kDistrictShopRepeatXp = 25;

inline int kaedamaXpMultiplierPercent(int kaedamaTier) {
 if (kaedamaTier <= 0) return 100;
 if (kaedamaTier == 1) return 150;
 if (kaedamaTier == 2) return 200;
 return 250;
}

inline int bossBaseXp(BossId id, bool isOpening = false) {
 switch (id) {
  case BossId::KettleWarden:
  case BossId::CensusHen:
  case BossId::Glassbeak:
  case BossId::RailConductor:
  case BossId::BrineMatriarch:
   return 250;
  case BossId::ChalkComb:
  case BossId::LatticeBantam:
  case BossId::BlizzardBroody:
  case BossId::OrchardHen:
  case BossId::ChimneyRooster:
   return 450;
  case BossId::Bellringer:
  case BossId::ArchivistChick:
  case BossId::BrothBroker:
  case BossId::LanternFowl:
   return 700;
  case BossId::ChashuEmperor:
  case BossId::TonkotsuTitan:
  case BossId::TruffleTyrant:
   return 600;
  case BossId::GoldenChicken:
   return isOpening ? 500 : 800;
  case BossId::SusanoChicken:
   return 1500;
  default:
   return 100;
 }
}

inline int bossVictoryXp(BossId id, int kaedamaTier = 0, bool isOpening = false) {
 const int base = bossBaseXp(id, isOpening);
 const int mult = kaedamaXpMultiplierPercent(kaedamaTier);
 return std::max(100, (base * mult) / 100);
}
} // namespace ramen
