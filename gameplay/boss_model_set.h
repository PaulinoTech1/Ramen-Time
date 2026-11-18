#pragma once
// One boss figure by registry id: the default-constructed boss placed at
// (x,z), built at the given animation ticks with the hitFlash/glow channel.
// Shared by the domain show (19 figures in two rows) and the JobPool tests.
// Pure: reads only its arguments, so it is safe to call from JobPool workers.
#include "boss_registry.h"
#include "mesh.h"
#include "models.h"
#include "bosses/regional_models_a.h"
#include "bosses/regional_models_b.h"
#include "bosses/regional_models_c.h"
#include "bosses/susano_model.h"
namespace ramen {
// Returns false (out untouched) when the id has no model (or Susano's model is invalid).
inline bool buildBossFigure(int id,float x,float z,int ticks,float glow,Model& out) {
 switch(static_cast<BossId>(id)) {
  case BossId::KettleWarden: { KettleWarden b; b.x=x; b.z=z; out=buildKettleWardenModel(b,ticks,glow); return true; }
  case BossId::CensusHen: { CensusHen b; b.x=x; b.z=z; out=buildCensusHenModel(b,ticks,glow); return true; }
  case BossId::Glassbeak: { Glassbeak b; b.x=x; b.z=z; out=buildGlassbeakModel(b,ticks,glow); return true; }
  case BossId::RailConductor: { RailConductor b; b.x=x; b.z=z; out=buildRailConductorModel(b,ticks,glow); return true; }
  case BossId::BrineMatriarch: { BrineMatriarch b; b.x=x; b.z=z; out=buildBrineMatriarchModel(b,ticks,glow); return true; }
  case BossId::ChalkComb: { ChalkComb b; b.x=x; b.z=z; out=buildChalkCombModel(b,ticks,glow); return true; }
  case BossId::LatticeBantam: { LatticeBantam b; b.x=x; b.z=z; out=buildLatticeBantamModel(b,ticks,glow); return true; }
  case BossId::BlizzardBroody: { BlizzardBroody b; b.x=x; b.z=z; out=buildBlizzardBroodyModel(b,ticks,glow); return true; }
  case BossId::OrchardHen: { OrchardHen b; b.x=x; b.z=z; out=buildOrchardHenModel(b,ticks,glow); return true; }
  case BossId::ChimneyRooster: { ChimneyRooster b; b.x=x; b.z=z; out=buildChimneyRoosterModel(b,ticks,glow); return true; }
  case BossId::Bellringer: { Bellringer b; b.x=x; b.z=z; out=regionalModelsC::buildBellringerModel(b,ticks,glow); return true; }
  case BossId::ArchivistChick: { ArchivistChick b; b.x=x; b.z=z; out=regionalModelsC::buildArchivistChickModel(b,ticks,glow); return true; }
  case BossId::BrothBroker: { BrothBroker b; b.x=x; b.z=z; out=regionalModelsC::buildBrothBrokerModel(b,ticks,glow); return true; }
  case BossId::LanternFowl: { LanternFowl b; b.x=x; b.z=z; out=regionalModelsC::buildLanternFowlModel(b,ticks,glow); return true; }
  case BossId::GoldenChicken: { GoldenChicken b; b.x=x; b.z=z; out=buildChickenModel(b,600,ticks,glow,false); return true; }
  case BossId::ChashuEmperor: { ChashuEmperor b; b.x=x; b.z=z; out=regionalModelsC::buildChashuEmperorModel(b,ticks,glow); return true; }
  case BossId::TonkotsuTitan: { TonkotsuTitan b; b.x=x; b.z=z; out=regionalModelsC::buildTonkotsuTitanModel(b,ticks,glow); return true; }
  case BossId::TruffleTyrant: { TruffleTyrant b; b.x=x; b.z=z; out=regionalModelsC::buildTruffleTyrantModel(b,ticks,glow); return true; }
  case BossId::SusanoChicken: { SusanoChicken b; b.x=x; b.z=z; auto m=buildSusanoModel(b,ticks,glow); if(!susanoModelValid(m)) return false; out=std::move(m); return true; }
  default: return false;
 }
}
}
