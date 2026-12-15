// Boss scaling tables (Phase G, 12-player expansion). The single source of
// truth for per-archetype HP scaling and the damage-divisor policy. Values
// verified against code 2026-11-13 (Phase G audit); the tables ENCODE
// established behavior, they do not invent new numbers.
//
// D6 DECIDED (Boss, 2026-11-13 11:49 EST): the damage divisor CAPS at
// 2x. damageScalePercent returns min(200, formula), so parties of 4+
// all face 2x and n=1..4 is bit-identical to the established formula
// (the opening Golden fight stays exactly as hard as today for
// small/early parties; the first Golden Chicken is supposed to be
// hard at the beginning). The cap stops 12-player parties from
// wiping faster than 4-player parties under the old 4.66x formula.
// The regional path is FLAT (damageScaled=false): it never applied
// the divisor, and the asymmetry stays a documented open question;
// the cap changes no regional policy. See
// docs/phase-g-boss-scaling.md sections 0, 1.1, 3, 5.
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
  case BossId::CensusHen: return {600,350,false}; // Phase 3: 450 let a stationary party kill Census before its 4th debt detonation (75 dmg taken); 600 gives the debt time to land.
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
  default: return {0,0,false}; // corrupt id fabricates no boss bar (pigs depth 4)
 }
}
// The Golden Chicken OPENING fight (Arena combat path): 600 HP per phase
// solo, +450 per extra player, latched at fight start. Incoming damage
// scales via damageScalePercent on this path.
inline ScalingTable goldenOpeningScaling() { return {600,450,true}; }
// How many extra humans actually thicken the bar. Solo is unchanged.
// The next three humans each add half a step. Players 5-12 add nothing:
// a big lobby is not a longer chicken. The table's perPlayerHealth stays
// the full step so the audit numbers remain readable; the half is applied
// here, once, for every fight that latches HP.
inline int partyHealthExtras(int partySize) {
 const int n=std::clamp(partySize,1,12);
 return std::min(n-1,3);
}
inline int partyHealthStep(int perPlayer) {
 if(perPlayer<=0) return perPlayer;
 return std::max(1,perPlayer/2);
}
// HP for a party of partySize players under a table. Party size clamps
// to 1..12 (the latch clamp). Solo is the base. A party of four is the
// thickest bar; larger parties stay there.
inline int scalingHealthFor(const ScalingTable& table,int partySize) {
 const int extras=partyHealthExtras(partySize);
 const long long hp=static_cast<long long>(table.baseHealth)+static_cast<long long>(partyHealthStep(table.perPlayerHealth))*extras;
 return static_cast<int>(std::clamp(hp,0LL,static_cast<long long>(2147483647)));
}
// Incoming-damage scale, in percent, for a party of partySize players
// on the Golden opening path. D6 DECIDED (Boss, 2026-11-13 11:49
// EST): the established formula, CAPPED at 200%: 100% solo, 133% at
// 2, 166% at 3, 200% at 4 and above. n=1..4 is bit-identical to the
// inline expression this replaces; n=5..12 previously ran 233%..466%
// and now runs 200%. Out-of-range sizes clamp (call sites pass
// latched 1..12 values, so the clamp never changes reachable
// behavior). The cap is the decided rule, not a provisional
// placeholder: do not retune here without a new Boss decision.
inline int damageScalePercent(int partySize) {
 const int n=std::clamp(partySize,1,12);
 return std::min(200,100+100*(n-1)/3);
}
} // namespace ramen
