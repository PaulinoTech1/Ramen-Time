// Boss scaling tables (Phase G, 12-player expansion). The single source of
// truth for per-archetype HP scaling and the damage-divisor policy. Values
// verified against code 2026-11-13 (Phase G audit); the tables ENCODE
// established behavior, they do not invent new numbers.
//
// D6: the damage divisor formula in damageScalePercent is PROVISIONAL
// pending Boss's D6 decision (asked 2026-11-13 09:05 EST). When Boss
// decides, the retune lands in that one function and nowhere else. The
// regional path is FLAT (damageScaled=false): it never applied the divisor,
// and unifying it with the Golden path is part of the D6 decision, not a
// Phase G change. See docs/phase-g-boss-scaling.md sections 0, 1.1, 3.
#pragma once
#include <algorithm>
#include "boss_registry.h"
namespace ramen {
// One archetype's scaling model. baseHealth is the solo bar;
// perPlayerHealth is added per extra present player at the safe
// encounter boundary (fight latch / encounter construction). damageScaled
// records whether incoming boss damage scales with party size on this
// path (Golden opening: yes, via damageScalePercent; every encounter:
// no, flat, established behavior).
struct ScalingTable {
 int baseHealth;
 int perPlayerHealth;
 bool damageScaled;
};
// Encounter HP table: all 19 bosses. Regional ladder 400..900 (+350,
// Kettle Warden +300); pigs 550/600/650 (+350); Golden rematch 1200
// (+600, single pool); Susano 2000 (+500, single pool). The Golden
// Chicken entry here is the REMATCH; the opening fight uses
// goldenOpeningScaling() (600 per phase, +450).
inline ScalingTable encounterScaling(BossId id) {
 switch(id) {
  case BossId::KettleWarden: return {400,300,false};
  case BossId::CensusHen: return {450,350,false};
  case BossId::Glassbeak: return {500,350,false};
  case BossId::RailConductor: return {550,350,false};
  case BossId::BrineMatriarch: return {600,350,false};
  case BossId::ChalkComb: return {550,350,false};
  case BossId::LatticeBantam: return {600,350,false};
  case BossId::BlizzardBroody: return {650,350,false};
  case BossId::OrchardHen: return {650,350,false};
  case BossId::ChimneyRooster: return {700,350,false};
  case BossId::Bellringer: return {750,350,false};
  case BossId::ArchivistChick: return {800,350,false};
  case BossId::BrothBroker: return {850,350,false};
  case BossId::LanternFowl: return {900,350,false};
  case BossId::GoldenChicken: return {1200,600,false};
  case BossId::ChashuEmperor: return {550,350,false};
  case BossId::TonkotsuTitan: return {600,350,false};
  case BossId::TruffleTyrant: return {650,350,false};
  case BossId::SusanoChicken: return {2000,500,false};
  default: return {600,350,false};
 }
}
// The Golden Chicken OPENING fight (Arena combat path): 600 HP per phase
// solo, +450 per extra player, latched at fight start. Incoming damage
// scales via damageScalePercent on this path.
inline ScalingTable goldenOpeningScaling() { return {600,450,true}; }
// HP for a party of partySize players under a table. Party size clamps
// to 1..12 (the latch clamp); the formula is linear, never a naive x12.
inline int scalingHealthFor(const ScalingTable& table,int partySize) {
 const int n=std::clamp(partySize,1,12);
 return table.baseHealth+table.perPlayerHealth*(n-1);
}
// [PROVISIONAL-D6] Incoming-damage scale, in percent, for a party of
// partySize players on the Golden opening path. The established formula:
// 100% solo, 200% at 4, 466% at 12 (integer arithmetic, truncation).
// Bit-identical to the inline expression it replaces at every n in 1..12.
// Out-of-range sizes clamp (call sites pass latched 1..12 values, so the
// clamp never changes reachable behavior). DO NOT retune here without
// Boss's D6 decision.
inline int damageScalePercent(int partySize) {
 const int n=std::clamp(partySize,1,12);
 return 100+100*(n-1)/3;
}
} // namespace ramen
