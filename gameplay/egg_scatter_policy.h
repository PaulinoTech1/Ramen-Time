#pragma once
#include "boss_registry.h"
namespace ramen {
// Explicit Egg Scatter Encounter Rule (Overhaul Contract):
// Eggs scattered everywhere across the floor belong to the FIRST playable
// boss fight ONLY (the OpeningTutorial / Practice Rooster sparring fight).
// Campaign Golden Chicken, Golden Rematch, all 14 regional chickens, all 3
// pigs, Susano, and Boss Suite previews keep their egg combat through
// readable themed supply racks, carried eggs, and active projectiles —
// never a repeated 240-egg floor field.
enum class EncounterKind : int {
 OpeningTutorial = 0, // Sole floor-egg-scatter encounter (Practice Rooster)
 CampaignGolden  = 1, // First Golden Chicken fight (themed Market supply racks)
 GoldenRematch   = 2, // 14-seal Golden Chicken rematch (ceremonial racks)
 RegionalBoss    = 3, // Any of the 14 regional chickens or 3 optional pigs
 SusanoBoss      = 4, // Hidden Susano Chicken endgame encounter
 BossSuitePreview= 5, // Boss Suite test/preview mode
};
inline constexpr bool encounterUsesFloorEggScatter(EncounterKind kind) {
 return kind == EncounterKind::OpeningTutorial;
}
// Helper for fights that carry a BossId plus rematch/suite context.
inline constexpr bool bossEncounterUsesFloorEggScatter(BossId /*id*/, bool isTutorialFight) {
 return isTutorialFight;
}
// Themed readable supply rack label per boss (replaces floor scatter in all
// non-tutorial venues so players always know where fresh eggs come from).
inline constexpr const char* encounterSupplyTheme(BossId id) {
 switch (id) {
  case BossId::KettleWarden:   return "Canal Steam Egg Tray";
  case BossId::CensusHen:      return "Audit Desk Supply Crate";
  case BossId::Glassbeak:      return "Conservatory Glass Rack";
  case BossId::RailConductor:  return "Platform Luggage Hatch";
  case BossId::BrineMatriarch: return "Regatta Dock Egg Basket";
  case BossId::ChalkComb:      return "Lecture Hall Supply Tray";
  case BossId::LatticeBantam:  return "Loading Bay Parts Bin";
  case BossId::BlizzardBroody: return "Park Shelter Warm Crate";
  case BossId::OrchardHen:     return "Packing Shed Harvest Basket";
  case BossId::ChimneyRooster: return "Brick Flue Warmer Rack";
  case BossId::Bellringer:     return "Belfry Alcove Supply Tray";
  case BossId::ArchivistChick: return "Reading Room Book Cart";
  case BossId::BrothBroker:    return "Trading Pit Order Crate";
  case BossId::LanternFowl:    return "Lantern Alcove Supply Shelf";
  case BossId::GoldenChicken:  return "Market Counter Ajitama Rack";
  case BossId::ChashuEmperor:  return "Braising Station Prep Tray";
  case BossId::TonkotsuTitan:  return "Broth Lab Cold-Storage Rack";
  case BossId::TruffleTyrant:  return "Plating Station Silver Tray";
  case BossId::SusanoChicken:  return "Fifth Bowl Ceremonial Stand";
  default:                     return "Ramen Counter Egg Rack";
 }
}
} // namespace ramen
