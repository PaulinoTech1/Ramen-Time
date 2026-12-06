#include "gameplay/forge_boss_models.h"
#include "gameplay/forge_bosses/asset_table.h"
#include "gameplay/material_kit.h"
#include <cmath>
namespace ramen {
namespace {
struct AssetEntry {
 bool (*pose)(int,float,Model&);
 int (*clipCount)();
 int (*findClip)(const char*);
};
using namespace forge_bosses;
const AssetEntry kAssets[25]={
 {pose_kettle_warden,clipCount_kettle_warden,findClip_kettle_warden},
 {pose_census_hen,clipCount_census_hen,findClip_census_hen},
 {pose_glassbeak,clipCount_glassbeak,findClip_glassbeak},
 {pose_rail_conductor,clipCount_rail_conductor,findClip_rail_conductor},
 {pose_brine_matriarch,clipCount_brine_matriarch,findClip_brine_matriarch},
 {pose_chalk_comb,clipCount_chalk_comb,findClip_chalk_comb},
 {pose_lattice_bantam,clipCount_lattice_bantam,findClip_lattice_bantam},
 {pose_blizzard_broody,clipCount_blizzard_broody,findClip_blizzard_broody},
 {pose_orchard_hen,clipCount_orchard_hen,findClip_orchard_hen},
 {pose_chimney_rooster,clipCount_chimney_rooster,findClip_chimney_rooster},
 {pose_bellringer,clipCount_bellringer,findClip_bellringer},
 {pose_archivist_chick,clipCount_archivist_chick,findClip_archivist_chick},
 {pose_broth_broker,clipCount_broth_broker,findClip_broth_broker},
 {pose_lantern_fowl,clipCount_lantern_fowl,findClip_lantern_fowl},
 {pose_golden_chicken_phase1,clipCount_golden_chicken_phase1,findClip_golden_chicken_phase1},
 {pose_golden_chicken_phase2,clipCount_golden_chicken_phase2,findClip_golden_chicken_phase2},
 {pose_golden_chicken_phase3,clipCount_golden_chicken_phase3,findClip_golden_chicken_phase3},
 {pose_chashu_emperor,clipCount_chashu_emperor,findClip_chashu_emperor},
 {pose_tonkotsu_titan,clipCount_tonkotsu_titan,findClip_tonkotsu_titan},
 {pose_truffle_tyrant,clipCount_truffle_tyrant,findClip_truffle_tyrant},
 {pose_susano_stage1,clipCount_susano_stage1,findClip_susano_stage1},
 {pose_susano_stage2,clipCount_susano_stage2,findClip_susano_stage2},
 {pose_susano_stage3,clipCount_susano_stage3,findClip_susano_stage3},
 {pose_susano_stage4,clipCount_susano_stage4,findClip_susano_stage4},
 {pose_susano_stage5,clipCount_susano_stage5,findClip_susano_stage5},
};
bool modelValid(const Model& m) {
 if(m.parts.empty()) return false;
 for(const auto& p:m.parts) if(!validMesh(p.mesh)) return false;
 const MeshBounds b=modelBounds(m);
 return std::isfinite(b.minX)&&std::isfinite(b.maxX)&&std::isfinite(b.minY)&&std::isfinite(b.maxY)&&std::isfinite(b.minZ)&&std::isfinite(b.maxZ)&&b.maxY>b.minY;
}
int clipFor(const AssetEntry& asset,BossId id,int variant,int attackOrdinal,BossState state) {
 if(state!=BossState::Telegraph && state!=BossState::Execute) return 0;
 const BossDef* def=bossDef(id);
 if(def==nullptr) return 0;
 int global=attackOrdinal;
 if(id==BossId::SusanoChicken) global=(variant-1)*4+attackOrdinal;
 if(global<0 || global>=def->attackCount) return 0;
 const char* attackId=def->attacks[static_cast<std::size_t>(global)];
 if(attackId==nullptr) return 0;
 return asset.findClip(attackId);
}
} // namespace
int forgeBossAssetIndex(BossId id,int variant) {
 switch(id) {
  case BossId::GoldenChicken: return (variant>=1&&variant<=3)?13+variant:-1;
  case BossId::ChashuEmperor: return 17;
  case BossId::TonkotsuTitan: return 18;
  case BossId::TruffleTyrant: return 19;
  case BossId::SusanoChicken: return (variant>=1&&variant<=5)?19+variant:-1;
  default: { const int i=static_cast<int>(id); return (i>=0&&i<14)?i:-1; }
 }
}
int forgeBossClipCount(BossId id,int variant) {
 const int a=forgeBossAssetIndex(id,variant);
 return a<0?0:kAssets[a].clipCount();
}
bool forgeBossModel(BossId id,int variant,int attackOrdinal,BossState state,int ticks,float hitFlash,float x,float y,float z,Model& out) {
 const int a=forgeBossAssetIndex(id,variant);
 if(a<0) return false;
 if(!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(z)) return false;
 const AssetEntry& asset=kAssets[a];
 Model m;
 const float seconds=static_cast<float>(ticks<0?0:ticks)/60.f;
 if(!asset.pose(clipFor(asset,id,variant,attackOrdinal,state),seconds,m)) return false;
 if(!modelValid(m)) return false;
 m=transformModel(std::move(m),x,y,z,0.f);
 applyHitFlash(m,hitFlash);
 out=std::move(m);
 return true;
}
} // namespace ramen
