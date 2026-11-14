// Regional boss models, group B (visual re-haul, Sprint B).
// Distinct models for Chalk Comb, Lattice Bantam, Blizzard Broody,
// Orchard Hen, and Chimney Rooster, matching the buildChickenModel
// quality bar in gameplay/models.h: sphere or cone bodies, a head with
// beak and eyes, a crest, two wings with a telegraph wind-up pose, a
// tail, legs, and a signature prop set per boss. No gameplay change:
// same arenas, same triggers, same boss state machines; these builders
// only turn a boss struct and a tick count into a Model for
// drawRegionalFight. No save-format change.
// Anime Worcester Stage F: sculpted builders (buildAnime*Model) with
// per-boss validity gating and the verbatim legacy builders as
// fallback; the public build*Model names now dispatch.
// Per-model part budget: kBossModelsBPartBudget (24). Every builder
// stays at or under it; tests/boss_models_b_tests.cpp asserts it.
#pragma once
#include <cmath>
#include "../mesh.h"
#include "../anime_kit.h"
#include "chalk_comb.h"
#include "lattice_bantam.h"
#include "blizzard_broody.h"
#include "orchard_hen.h"
#include "chimney_rooster.h"
namespace ramen {
inline constexpr int kBossModelsBPartBudget=24;
namespace modelsBDetail {
inline void addBox(Model& m,float x,float y,float z,float hx,float hy,float hz,float r,float g,float b,float rough=0.85f,float metal=0.f) {
 m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),r,g,b,rough,metal,-1});
}
inline void addMesh(Model& m,const Mesh& mesh,float r,float g,float b,float rough=0.85f,float metal=0.f) {
 m.parts.push_back(ModelPart{mesh,r,g,b,rough,metal,-1});
}
inline void addEyes(Model& m,float x,float y,float z,float dx,float dy,float r,float g,float b) {
 addBox(m,x-dx,y+dy,z,0.035f,0.04f,0.03f,r,g,b);
 addBox(m,x+dx,y+dy,z,0.035f,0.04f,0.03f,r,g,b);
}
inline void addLegs(Model& m,float x,float z,float dx,float r,float g,float b) {
 addBox(m,x-dx,0.12f,z,0.05f,0.12f,0.05f,r,g,b);
 addBox(m,x+dx,0.12f,z,0.05f,0.12f,0.05f,r,g,b);
}
// --- Anime Worcester Stage F helpers: shared sculpted-part vocabulary
// for the group B bosses (same shapes as the group A helpers, local
// to this file's detail namespace). Heads reuse the anime figure
// head lathe at boss scale; beaks are two tapered mandibles on the
// Golden pattern; eyes are slanted ellipsoids.
inline Mesh bossHeadMesh(float s) { return scaleMesh(animeHeadMesh(),s,s,s); }
inline Mesh bossBeakMesh(float len,float baseR) {
 Mesh upper=rotateMeshX(latheMesh({{0.f,baseR},{len*0.3f,baseR*0.9f},{len*0.7f,baseR*0.45f},{len,0.f}},5),1.5708f);
 Mesh lower=rotateMeshX(latheMesh({{0.f,baseR*0.55f},{len*0.3f,baseR*0.5f},{len*0.6f,baseR*0.18f},{len*0.65f,0.f}},4),1.5708f);
 return mergeMeshes(upper,transformMesh(lower,0.f,-baseR*0.7f,baseR*0.2f,0));
}
inline Mesh bossEyeMesh(float rx,float ry,float rz,float slant) { return rotateMeshZ(ellipsoidMesh(rx,ry,rz,3,5),slant); }
// Fallback validation, Stage C pattern: the sculpted model must have
// the exact legacy part count, valid meshes, finite bounds inside the
// boss's envelope, and stand on the floor.
inline bool regionalModelValid(const Model& m,std::size_t parts,float minH,float maxH,float minW,float maxW) {
 if(m.parts.size()!=parts) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY) || !std::isfinite(b.minZ) || !std::isfinite(b.maxZ)) return false;
 if(b.maxY-b.minY<minH || b.maxY-b.minY>maxH) return false;
 if(b.maxX-b.minX<minW || b.maxX-b.minX>maxW) return false;
 if(b.minY<-0.01f) return false;
 return true;
}
inline bool chalkCombValid(const Model& m) { return regionalModelValid(m,21,2.5f,3.1f,1.8f,2.3f); }
inline bool latticeBantamValid(const Model& m) { return regionalModelValid(m,23,1.8f,2.3f,1.8f,2.3f); }
inline bool blizzardBroodyValid(const Model& m) { return regionalModelValid(m,19,2.8f,3.4f,1.7f,2.5f); }
inline bool orchardHenValid(const Model& m) { return regionalModelValid(m,20,2.1f,2.7f,1.6f,2.0f); }
inline bool chimneyRoosterValid(const Model& m) { return regionalModelValid(m,22,3.6f,4.3f,1.5f,2.0f); }
} // namespace modelsBDetail
// Chalk Comb (Clark geometry hall): axiom geometry. A deep chalkboard
// blue cone body, a white chalk head, a square chalk frame around the
// head, three chalk-stick comb teeth, a yellow straightedge ruler, and
// three ruled chalk lines. Palette: chalkboard blue, white, yellow.
// Silhouette: tall narrow cone, 2.05 wide, 2.77 tall.
inline Model buildLegacyChalkCombModel(const ChalkComb& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addMesh(m,transformMesh(coneMesh(0.55f,1.7f,12),x,1.05f+h,z,0),0.15f,0.25f,0.45f,0.95f); // cone body
 addMesh(m,transformMesh(sphereMesh(0.30f,6,8),x,2.15f+h,z+0.1f,0),0.95f,0.95f,0.92f,0.95f); // chalk head
 addBox(m,x,2.08f+h,z+0.42f,0.16f,0.08f,0.11f,1.f,0.55f,0.1f); // beak
 addEyes(m,x,2.25f+h,z+0.36f,0.18f,0.f,0.1f,0.1f,0.12f);
 addBox(m,x-0.18f,2.55f+h,z+0.1f,0.06f,0.22f,0.06f,0.95f,0.95f,0.92f,0.95f); // chalk sticks
 addBox(m,x,2.55f+h,z+0.1f,0.06f,0.22f,0.06f,1.f,0.85f,0.2f,0.95f);
 addBox(m,x+0.18f,2.55f+h,z+0.1f,0.06f,0.22f,0.06f,0.35f,0.55f,0.95f,0.95f);
 addBox(m,x,1.0f+h,z+0.5f,0.7f,0.05f,0.12f,0.95f,0.8f,0.15f,0.6f); // straightedge ruler
 addBox(m,x,2.62f+h,z+0.1f,0.47f,0.02f,0.02f,0.95f,0.95f,0.92f,0.95f); // square chalk frame
 addBox(m,x,1.68f+h,z+0.1f,0.47f,0.02f,0.02f,0.95f,0.95f,0.92f,0.95f);
 addBox(m,x-0.47f,2.15f+h,z+0.1f,0.02f,0.49f,0.02f,0.95f,0.95f,0.92f,0.95f);
 addBox(m,x+0.47f,2.15f+h,z+0.1f,0.02f,0.49f,0.02f,0.95f,0.95f,0.92f,0.95f);
 addBox(m,x-1.0f,0.6f+h,z+0.2f,0.35f,0.03f,0.03f,0.95f,0.95f,0.92f,0.95f); // ruled chalk lines
 addBox(m,x-1.0f,1.0f+h,z+0.2f,0.35f,0.03f,0.03f,1.f,0.85f,0.2f,0.95f);
 addBox(m,x-1.0f,1.4f+h,z+0.2f,0.35f,0.03f,0.03f,0.35f,0.55f,0.95f,0.95f);
 addBox(m,x,1.3f+h,z-0.55f,0.3f,0.4f,0.04f,0.2f,0.22f,0.35f); // tail
 addLegs(m,x,z,0.2f,0.12f,0.13f,0.2f);
 addBox(m,x-0.62f,1.1f+h+windup,z,0.08f,0.5f,0.35f,0.35f,0.4f,0.55f); // wings
 addBox(m,x+0.62f,1.1f+h+windup,z,0.08f,0.5f,0.35f,0.35f,0.4f,0.55f);
 applyHitFlash(m,hitFlash); return m;
}
// Lattice Bantam (WPI machine shop): machine-shop lattice. A wide low
// steel box body, a riveted steel frame with a lattice grid on the
// front, brass rivets and bolt crest, flat steel plate wings, and
// cylinder strut legs. Palette: steel gray, dark steel, brass.
// Silhouette: wide low rectangle, 2.02 wide, 2.01 tall.
inline Model buildLegacyLatticeBantamModel(const LatticeBantam& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addBox(m,x,0.95f+h,z,0.85f,0.45f,0.6f,0.55f,0.58f,0.6f,0.5f,0.8f); // steel body
 addBox(m,x,1.6f+h,z,0.3f,0.28f,0.3f,0.35f,0.38f,0.4f,0.5f,0.8f); // head
 addBox(m,x,1.55f+h,z+0.42f,0.14f,0.08f,0.1f,0.85f,0.65f,0.2f,0.5f,0.6f); // brass beak
 addEyes(m,x,1.68f+h,z+0.32f,0.16f,0.f,0.08f,0.08f,0.1f);
 addBox(m,x-0.9f,0.95f+h,z+0.62f,0.06f,0.95f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f); // frame
 addBox(m,x+0.9f,0.95f+h,z+0.62f,0.06f,0.95f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,0.5f+h,z+0.62f,0.93f,0.06f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,1.4f+h,z+0.62f,0.93f,0.06f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x-0.45f,0.95f+h,z+0.62f,0.05f,0.9f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f); // lattice bars
 addBox(m,x+0.45f,0.95f+h,z+0.62f,0.05f,0.9f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,0.95f+h,z+0.62f,0.93f,0.05f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addMesh(m,transformMesh(sphereMesh(0.05f,4,6),x-0.8f,1.35f+h,z+0.66f,0),0.85f,0.65f,0.2f,0.5f,0.6f); // rivets
 addMesh(m,transformMesh(sphereMesh(0.05f,4,6),x+0.8f,1.35f+h,z+0.66f,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addMesh(m,transformMesh(sphereMesh(0.05f,4,6),x,0.55f+h,z+0.66f,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addBox(m,x-0.95f,1.0f+h+windup,z,0.06f,0.4f,0.5f,0.45f,0.48f,0.5f,0.5f,0.8f); // plate wings
 addBox(m,x+0.95f,1.0f+h+windup,z,0.06f,0.4f,0.5f,0.45f,0.48f,0.5f,0.5f,0.8f);
 addMesh(m,transformMesh(cylinderMesh(0.05f,0.12f,6),x-0.15f,1.95f+h,z,0),0.85f,0.65f,0.2f,0.5f,0.6f); // bolt crest
 addMesh(m,transformMesh(cylinderMesh(0.05f,0.12f,6),x,1.95f+h,z,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addMesh(m,transformMesh(cylinderMesh(0.05f,0.12f,6),x+0.15f,1.95f+h,z,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addMesh(m,transformMesh(cylinderMesh(0.06f,0.5f,6),x-0.4f,0.25f+h,z,0),0.2f,0.22f,0.24f,0.5f,0.7f); // strut legs
 addMesh(m,transformMesh(cylinderMesh(0.06f,0.5f,6),x+0.4f,0.25f+h,z,0),0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,1.1f+h,z-0.65f,0.5f,0.3f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f); // tail
 applyHitFlash(m,hitFlash); return m;
}
// Blizzard Broody (Elm Park snowfield): winter plumage. A large white
// sphere body on a flat snow disc, a long neck, an ice cone crown, ice
// crystal cones on the body, pale wings, and three ice shards orbiting
// the body. Palette: white, pale ice blue. Silhouette: tall round
// snow figure, 2.09 wide, 3.10 tall.
inline Model buildLegacyBlizzardBroodyModel(const BlizzardBroody& boss,int ticks,float hitFlash=0.f) {
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addMesh(m,transformMesh(sphereMesh(0.72f,8,12),x,1.15f+h,z,0),0.94f,0.97f,1.f,0.9f); // body
 addMesh(m,transformMesh(cylinderMesh(0.22f,0.5f,8),x,1.95f+h,z,0),0.95f,0.98f,1.f,0.9f); // neck
 addMesh(m,transformMesh(sphereMesh(0.34f,6,8),x,2.35f+h,z,0),0.97f,0.99f,1.f,0.9f); // head
 addBox(m,x,2.3f+h,z+0.4f,0.15f,0.08f,0.11f,0.55f,0.75f,0.95f,0.6f); // pale beak
 addEyes(m,x,2.45f+h,z+0.3f,0.2f,0.f,0.1f,0.15f,0.35f);
 addMesh(m,transformMesh(coneMesh(0.12f,0.5f,8),x,2.85f+h,z,0),0.65f,0.85f,1.f,0.25f); // ice crown
 addMesh(m,transformMesh(coneMesh(0.1f,0.45f,8),x-0.6f,1.3f+h,z+0.45f,0),0.65f,0.85f,1.f,0.25f); // ice crystals
 addMesh(m,transformMesh(coneMesh(0.1f,0.45f,8),x+0.6f,1.3f+h,z+0.45f,0),0.65f,0.85f,1.f,0.25f);
 addMesh(m,transformMesh(coneMesh(0.1f,0.45f,8),x,1.5f+h,z-0.6f,0),0.65f,0.85f,1.f,0.25f);
 addMesh(m,transformMesh(cylinderMesh(0.9f,0.18f,12),x,0.09f+h,z,0),0.9f,0.94f,1.f,0.95f); // snowfield disc
 addBox(m,x-0.8f,1.25f+h+windup,z,0.1f,0.55f,0.45f,0.85f,0.92f,1.f,0.9f); // wings
 addBox(m,x+0.8f,1.25f+h+windup,z,0.1f,0.55f,0.45f,0.85f,0.92f,1.f,0.9f);
 for(int i=0;i<3;i++) { // orbiting ice shards
  const float a=static_cast<float>(ticks)*0.05f+static_cast<float>(i)*2.09f;
  addMesh(m,transformMesh(sphereMesh(0.09f,4,6),x+std::cos(a)*1.1f,1.6f+h,z+std::sin(a)*1.1f,0),0.65f,0.85f,1.f,0.25f);
 }
 addBox(m,x,1.2f+h,z-0.7f,0.4f,0.5f,0.06f,0.8f,0.88f,1.f,0.9f); // tail
 addLegs(m,x,z,0.25f,0.25f,0.3f,0.45f);
 applyHitFlash(m,hitFlash); return m;
}
// Orchard Hen (Green Hill Park orchard): harvest colors. A warm brown
// sphere body, a russet head, a red cone comb, green tail feathers, a
// branch across the back with leaves and three fruit, and leaf green
// wings. Palette: brown, russet, leaf green, apple red. Silhouette:
// round harvest hen, 1.80 wide, 2.38 tall.
inline Model buildLegacyOrchardHenModel(const OrchardHen& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addMesh(m,transformMesh(sphereMesh(0.68f,8,12),x,1.0f+h,z,0),0.62f,0.38f,0.18f,0.95f); // body
 addMesh(m,transformMesh(sphereMesh(0.32f,6,8),x,1.85f+h,z+0.15f,0),0.72f,0.42f,0.2f,0.95f); // head
 addBox(m,x,1.8f+h,z+0.5f,0.15f,0.08f,0.11f,1.f,0.6f,0.15f); // beak
 addEyes(m,x,1.95f+h,z+0.42f,0.18f,0.f,0.1f,0.08f,0.06f);
 addMesh(m,transformMesh(coneMesh(0.1f,0.25f,8),x,2.25f+h,z+0.15f,0),0.8f,0.12f,0.1f,0.85f); // comb
 addBox(m,x-0.25f,1.15f+h,z-0.62f,0.14f,0.5f,0.05f,0.25f,0.5f,0.2f); // tail feathers
 addBox(m,x,1.25f+h,z-0.62f,0.14f,0.7f,0.05f,0.5f,0.32f,0.14f);
 addBox(m,x+0.25f,1.15f+h,z-0.62f,0.14f,0.5f,0.05f,0.25f,0.5f,0.2f);
 addBox(m,x,1.5f+h,z-0.55f,0.9f,0.07f,0.07f,0.4f,0.28f,0.15f,0.95f); // orchard branch
 addBox(m,x-0.7f,1.6f+h,z-0.55f,0.18f,0.02f,0.25f,0.3f,0.55f,0.25f); // leaves
 addBox(m,x,1.6f+h,z-0.55f,0.18f,0.02f,0.25f,0.3f,0.55f,0.25f);
 addBox(m,x+0.7f,1.6f+h,z-0.55f,0.18f,0.02f,0.25f,0.3f,0.55f,0.25f);
 addMesh(m,transformMesh(sphereMesh(0.11f,4,6),x-0.7f,1.32f+h,z-0.5f,0),0.85f,0.15f,0.1f,0.7f); // fruit
 addMesh(m,transformMesh(sphereMesh(0.11f,4,6),x+0.7f,1.32f+h,z-0.5f,0),1.f,0.55f,0.1f,0.7f);
 addMesh(m,transformMesh(sphereMesh(0.11f,4,6),x,1.32f+h,z-0.5f,0),0.5f,0.75f,0.2f,0.7f);
 addBox(m,x-0.72f,1.05f+h+windup,z,0.08f,0.45f,0.4f,0.3f,0.55f,0.25f); // wings
 addBox(m,x+0.72f,1.05f+h+windup,z,0.08f,0.45f,0.4f,0.3f,0.55f,0.25f);
 addLegs(m,x,z,0.22f,0.9f,0.5f,0.15f);
 applyHitFlash(m,hitFlash); return m;
}
// Chimney Rooster (Vernon Hill chimneyworks): soot-stained brick. A
// soot dark sphere body, an ember beak and eyes, a brick chimney stack
// on the back with ember glow bands and drifting smoke, tall black tail
// feathers with ember tips. Palette: soot black, brick red, ember
// orange. Silhouette: tallest of the five, chimney and smoke,
// 1.72 wide, 3.95 tall.
inline Model buildLegacyChimneyRoosterModel(const ChimneyRooster& boss,int ticks,float hitFlash=0.f) {
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float smokeBob=0.05f*std::sin(static_cast<float>(ticks)*0.1f);
 addMesh(m,transformMesh(sphereMesh(0.7f,8,12),x,1.1f+h,z,0),0.18f,0.16f,0.15f,1.f); // soot body
 addMesh(m,transformMesh(sphereMesh(0.33f,6,8),x,2.0f+h,z+0.1f,0),0.22f,0.2f,0.18f,1.f); // head
 addBox(m,x,1.95f+h,z+0.45f,0.15f,0.08f,0.11f,1.f,0.45f,0.1f,0.6f); // ember beak
 addEyes(m,x,2.1f+h,z+0.38f,0.19f,0.f,1.f,0.6f,0.15f);
 addMesh(m,transformMesh(coneMesh(0.12f,0.4f,8),x,2.5f+h,z+0.1f,0),0.85f,0.15f,0.08f,0.6f); // ember comb
 addBox(m,x,2.2f+h,z-0.55f,0.3f,0.9f,0.3f,0.55f,0.22f,0.16f,0.95f); // chimney stack
 addBox(m,x,3.14f+h,z-0.55f,0.4f,0.08f,0.4f,0.1f,0.1f,0.1f); // soot cap
 addBox(m,x,2.0f+h,z-0.24f,0.32f,0.06f,0.02f,1.f,0.5f,0.1f,0.4f); // ember glow bands
 addBox(m,x,2.6f+h,z-0.24f,0.32f,0.06f,0.02f,1.f,0.5f,0.1f,0.4f);
 addMesh(m,transformMesh(sphereMesh(0.16f,4,6),x+0.1f,3.45f+h+smokeBob,z-0.55f,0),0.5f,0.5f,0.52f,0.95f); // smoke
 addMesh(m,transformMesh(sphereMesh(0.16f,4,6),x-0.08f,3.75f+h+0.05f*std::sin(static_cast<float>(ticks)*0.1f+1.f),z-0.55f,0),0.5f,0.5f,0.52f,0.95f);
 addBox(m,x-0.25f,1.3f+h,z-0.65f,0.1f,0.9f,0.06f,0.12f,0.11f,0.11f); // tail feathers
 addBox(m,x,1.3f+h,z-0.65f,0.1f,0.9f,0.06f,0.12f,0.11f,0.11f);
 addBox(m,x+0.25f,1.3f+h,z-0.65f,0.1f,0.9f,0.06f,0.12f,0.11f,0.11f);
 addBox(m,x-0.25f,1.79f+h,z-0.65f,0.1f,0.08f,0.06f,1.f,0.5f,0.1f,0.4f); // ember tips
 addBox(m,x,1.79f+h,z-0.65f,0.1f,0.08f,0.06f,1.f,0.5f,0.1f,0.4f);
 addBox(m,x+0.25f,1.79f+h,z-0.65f,0.1f,0.08f,0.06f,1.f,0.5f,0.1f,0.4f);
 addBox(m,x-0.78f,1.15f+h+windup,z,0.08f,0.5f,0.45f,0.2f,0.18f,0.17f); // wings
 addBox(m,x+0.78f,1.15f+h+windup,z,0.08f,0.5f,0.45f,0.2f,0.18f,0.17f);
 addLegs(m,x,z,0.24f,0.12f,0.11f,0.11f);
 applyHitFlash(m,hitFlash); return m;
}

// Anime Worcester Stage F: the sculpted Chalk Comb. Same part
// count, order, colours, and materials as the legacy builder; the
// cone body, head, beak, eyes, tail, and wings are sculpted, the
// chalk sticks, ruler, frame, ruled lines, and legs stay verbatim.
// The wings stay near-vertical so the 2.05 width pin holds.
inline Model buildAnimeChalkCombModel(const ChalkComb& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addMesh(m,transformMesh(latheMesh({{0.f,0.20f},{0.30f,0.52f},{0.80f,0.55f},{1.30f,0.42f},{1.70f,0.08f}},8),x,0.20f+h,z,0),0.15f,0.25f,0.45f,0.95f); // cone body, lathe
 addMesh(m,transformMesh(bossHeadMesh(1.9f),x,2.15f+h,z+0.1f,0),0.95f,0.95f,0.92f,0.95f); // chalk head
 addMesh(m,transformMesh(bossBeakMesh(0.26f,0.09f),x,2.08f+h,z+0.31f,0),1.f,0.55f,0.1f); // beak
 addMesh(m,transformMesh(bossEyeMesh(0.05f,0.045f,0.03f,-0.35f),x-0.18f,2.25f+h,z+0.36f,0),0.1f,0.1f,0.12f); // left eye
 addMesh(m,transformMesh(bossEyeMesh(0.05f,0.045f,0.03f,0.35f),x+0.18f,2.25f+h,z+0.36f,0),0.1f,0.1f,0.12f); // right eye
 addBox(m,x-0.18f,2.55f+h,z+0.1f,0.06f,0.22f,0.06f,0.95f,0.95f,0.92f,0.95f); // chalk sticks
 addBox(m,x,2.55f+h,z+0.1f,0.06f,0.22f,0.06f,1.f,0.85f,0.2f,0.95f);
 addBox(m,x+0.18f,2.55f+h,z+0.1f,0.06f,0.22f,0.06f,0.35f,0.55f,0.95f,0.95f);
 addBox(m,x,1.0f+h,z+0.5f,0.7f,0.05f,0.12f,0.95f,0.8f,0.15f,0.6f); // straightedge ruler
 addBox(m,x,2.62f+h,z+0.1f,0.47f,0.02f,0.02f,0.95f,0.95f,0.92f,0.95f); // square chalk frame
 addBox(m,x,1.68f+h,z+0.1f,0.47f,0.02f,0.02f,0.95f,0.95f,0.92f,0.95f);
 addBox(m,x-0.47f,2.15f+h,z+0.1f,0.02f,0.49f,0.02f,0.95f,0.95f,0.92f,0.95f);
 addBox(m,x+0.47f,2.15f+h,z+0.1f,0.02f,0.49f,0.02f,0.95f,0.95f,0.92f,0.95f);
 addBox(m,x-1.0f,0.6f+h,z+0.2f,0.35f,0.03f,0.03f,0.95f,0.95f,0.92f,0.95f); // ruled chalk lines
 addBox(m,x-1.0f,1.0f+h,z+0.2f,0.35f,0.03f,0.03f,1.f,0.85f,0.2f,0.95f);
 addBox(m,x-1.0f,1.4f+h,z+0.2f,0.35f,0.03f,0.03f,0.35f,0.55f,0.95f,0.95f);
 { // tail, two feathers fanning up and back
  Mesh tail=transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.7f,0.20f,0.04f,4),-0.5f),0.20f),x-0.10f,1.0f+h,z-0.50f,0);
  tail=mergeMeshes(tail,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.7f,0.20f,0.04f,4),-0.5f),-0.20f),x+0.10f,1.0f+h,z-0.50f,0));
  addMesh(m,tail,0.2f,0.22f,0.35f);
 }
 addLegs(m,x,z,0.2f,0.12f,0.13f,0.2f);
 for(int side=-1;side<=1;side+=2) { // wings, two steep feathers hanging from the shoulder
  const float sg=static_cast<float>(side);
  Mesh wing=transformMesh(rotateMeshZ(featherMesh(0.5f,0.20f,0.04f,4),-sg*2.75f),x+sg*0.50f,1.60f+h+windup,z,0);
  wing=mergeMeshes(wing,transformMesh(rotateMeshZ(featherMesh(0.45f,0.18f,0.04f,4),-sg*2.75f),x+sg*0.50f,1.58f+h+windup,z+0.12f,0));
  addMesh(m,wing,0.35f,0.4f,0.55f);
 }
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildChalkCombModel(const ChalkComb& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeChalkCombModel(boss,ticks,hitFlash);
 if(modelsBDetail::chalkCombValid(m)) return m;
 return buildLegacyChalkCombModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Lattice Bantam. Same part
// count, order, colours, and materials as the legacy builder; the
// head, beak, and eyes are sculpted. The steel body, frame, lattice
// bars, rivets, plate wings, bolt crest, struts, and tail stay
// verbatim: machined flats are this boss's identity, and the face
// carries the anime read.
inline Model buildAnimeLatticeBantamModel(const LatticeBantam& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addBox(m,x,0.95f+h,z,0.85f,0.45f,0.6f,0.55f,0.58f,0.6f,0.5f,0.8f); // steel body
 addMesh(m,transformMesh(latheMesh({{-0.28f,0.12f},{-0.15f,0.28f},{0.10f,0.30f},{0.28f,0.15f}},6),x,1.6f+h,z,0),0.35f,0.38f,0.4f,0.5f,0.8f); // head, shaped lathe
 addMesh(m,transformMesh(bossBeakMesh(0.24f,0.09f),x,1.55f+h,z+0.32f,0),0.85f,0.65f,0.2f,0.5f,0.6f); // brass beak
 addMesh(m,transformMesh(bossEyeMesh(0.05f,0.045f,0.03f,-0.35f),x-0.16f,1.68f+h,z+0.32f,0),0.08f,0.08f,0.1f); // left eye
 addMesh(m,transformMesh(bossEyeMesh(0.05f,0.045f,0.03f,0.35f),x+0.16f,1.68f+h,z+0.32f,0),0.08f,0.08f,0.1f); // right eye
 addBox(m,x-0.9f,0.95f+h,z+0.62f,0.06f,0.95f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f); // frame
 addBox(m,x+0.9f,0.95f+h,z+0.62f,0.06f,0.95f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,0.5f+h,z+0.62f,0.93f,0.06f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,1.4f+h,z+0.62f,0.93f,0.06f,0.06f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x-0.45f,0.95f+h,z+0.62f,0.05f,0.9f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f); // lattice bars
 addBox(m,x+0.45f,0.95f+h,z+0.62f,0.05f,0.9f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,0.95f+h,z+0.62f,0.93f,0.05f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f);
 addMesh(m,transformMesh(sphereMesh(0.05f,4,6),x-0.8f,1.35f+h,z+0.66f,0),0.85f,0.65f,0.2f,0.5f,0.6f); // rivets
 addMesh(m,transformMesh(sphereMesh(0.05f,4,6),x+0.8f,1.35f+h,z+0.66f,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addMesh(m,transformMesh(sphereMesh(0.05f,4,6),x,0.55f+h,z+0.66f,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addBox(m,x-0.95f,1.0f+h+windup,z,0.06f,0.4f,0.5f,0.45f,0.48f,0.5f,0.5f,0.8f); // plate wings
 addBox(m,x+0.95f,1.0f+h+windup,z,0.06f,0.4f,0.5f,0.45f,0.48f,0.5f,0.5f,0.8f);
 addMesh(m,transformMesh(cylinderMesh(0.05f,0.12f,6),x-0.15f,1.95f+h,z,0),0.85f,0.65f,0.2f,0.5f,0.6f); // bolt crest
 addMesh(m,transformMesh(cylinderMesh(0.05f,0.12f,6),x,1.95f+h,z,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addMesh(m,transformMesh(cylinderMesh(0.05f,0.12f,6),x+0.15f,1.95f+h,z,0),0.85f,0.65f,0.2f,0.5f,0.6f);
 addMesh(m,transformMesh(cylinderMesh(0.06f,0.5f,6),x-0.4f,0.25f+h,z,0),0.2f,0.22f,0.24f,0.5f,0.7f); // strut legs
 addMesh(m,transformMesh(cylinderMesh(0.06f,0.5f,6),x+0.4f,0.25f+h,z,0),0.2f,0.22f,0.24f,0.5f,0.7f);
 addBox(m,x,1.1f+h,z-0.65f,0.5f,0.3f,0.05f,0.2f,0.22f,0.24f,0.5f,0.7f); // tail
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildLatticeBantamModel(const LatticeBantam& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeLatticeBantamModel(boss,ticks,hitFlash);
 if(modelsBDetail::latticeBantamValid(m)) return m;
 return buildLegacyLatticeBantamModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Blizzard Broody. Same part
// count, order, colours, and materials as the legacy builder; the
// body, neck, head, beak, eyes, crown, crystals, wings, and tail
// are sculpted, the snow disc, orbiting shards, and legs stay
// verbatim, including the exact orbit geometry. The crown plume
// keeps the 3.10 peak the suite pins.
inline Model buildAnimeBlizzardBroodyModel(const BlizzardBroody& boss,int ticks,float hitFlash=0.f) {
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addMesh(m,transformMesh(latheMesh({{-0.72f,0.15f},{-0.45f,0.60f},{0.f,0.72f},{0.45f,0.60f},{0.72f,0.20f}},8),x,1.15f+h,z,0),0.94f,0.97f,1.f,0.9f); // body, lathe
 addMesh(m,transformMesh(latheMesh({{0.f,0.22f},{0.25f,0.20f},{0.50f,0.24f}},6),x,1.70f+h,z,0),0.95f,0.98f,1.f,0.9f); // neck, tapered lathe
 addMesh(m,transformMesh(bossHeadMesh(2.1f),x,2.35f+h,z,0),0.97f,0.99f,1.f,0.9f); // head
 addMesh(m,transformMesh(bossBeakMesh(0.30f,0.09f),x,2.3f+h,z+0.29f,0),0.55f,0.75f,0.95f,0.6f); // pale beak
 addMesh(m,transformMesh(bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.2f,2.45f+h,z+0.3f,0),0.1f,0.15f,0.35f); // left eye
 addMesh(m,transformMesh(bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.2f,2.45f+h,z+0.3f,0),0.1f,0.15f,0.35f); // right eye
 addMesh(m,transformMesh(featherMesh(0.5f,0.14f,0.05f,4),x,2.60f+h,z,0),0.65f,0.85f,1.f,0.25f); // ice crown plume
 addMesh(m,transformMesh(latheMesh({{0.f,0.10f},{0.30f,0.06f},{0.45f,0.f}},4),x-0.6f,1.075f+h,z+0.45f,0),0.65f,0.85f,1.f,0.25f); // ice crystal 1
 addMesh(m,transformMesh(latheMesh({{0.f,0.10f},{0.30f,0.06f},{0.45f,0.f}},4),x+0.6f,1.075f+h,z+0.45f,0),0.65f,0.85f,1.f,0.25f); // ice crystal 2
 addMesh(m,transformMesh(latheMesh({{0.f,0.10f},{0.30f,0.06f},{0.45f,0.f}},4),x,1.275f+h,z-0.6f,0),0.65f,0.85f,1.f,0.25f); // ice crystal 3
 addMesh(m,transformMesh(cylinderMesh(0.9f,0.18f,12),x,0.09f+h,z,0),0.9f,0.94f,1.f,0.95f); // snowfield disc
 for(int side=-1;side<=1;side+=2) { // wings, two steep feathers inside the 2.09 width
  const float sg=static_cast<float>(side);
  Mesh wing=transformMesh(rotateMeshZ(featherMesh(0.45f,0.24f,0.05f,4),-sg*2.7f),x+sg*0.68f,1.25f+h+windup,z,0);
  wing=mergeMeshes(wing,transformMesh(rotateMeshZ(featherMesh(0.4f,0.22f,0.05f,4),-sg*2.55f),x+sg*0.66f,1.25f+h+windup,z+0.15f,0));
  addMesh(m,wing,0.85f,0.92f,1.f,0.9f);
 }
 for(int i=0;i<3;i++) { // orbiting ice shards
  const float a=static_cast<float>(ticks)*0.05f+static_cast<float>(i)*2.09f;
  addMesh(m,transformMesh(sphereMesh(0.09f,4,6),x+std::cos(a)*1.1f,1.6f+h,z+std::sin(a)*1.1f,0),0.65f,0.85f,1.f,0.25f);
 }
 { // tail, two feathers fanning up and back
  Mesh tail=transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.8f,0.22f,0.05f,4),-0.5f),0.20f),x-0.12f,0.95f+h,z-0.65f,0);
  tail=mergeMeshes(tail,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.8f,0.22f,0.05f,4),-0.5f),-0.20f),x+0.12f,0.95f+h,z-0.65f,0));
  addMesh(m,tail,0.8f,0.88f,1.f,0.9f);
 }
 addLegs(m,x,z,0.25f,0.25f,0.3f,0.45f);
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildBlizzardBroodyModel(const BlizzardBroody& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeBlizzardBroodyModel(boss,ticks,hitFlash);
 if(modelsBDetail::blizzardBroodyValid(m)) return m;
 return buildLegacyBlizzardBroodyModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Orchard Hen. Same part
// count, order, colours, and materials as the legacy builder; the
// body, head, beak, eyes, comb, tail feathers, and wings are
// sculpted, the branch, leaves, fruit, and legs stay verbatim. The
// comb plume keeps the 2.38 peak and the wings stay inside the
// 1.80 width the suite pins.
inline Model buildAnimeOrchardHenModel(const OrchardHen& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 addMesh(m,transformMesh(latheMesh({{-0.68f,0.15f},{-0.40f,0.58f},{0.f,0.68f},{0.40f,0.58f},{0.68f,0.20f}},8),x,1.0f+h,z,0),0.62f,0.38f,0.18f,0.95f); // body, lathe
 addMesh(m,transformMesh(bossHeadMesh(2.0f),x,1.85f+h,z+0.15f,0),0.72f,0.42f,0.2f,0.95f); // head
 addMesh(m,transformMesh(bossBeakMesh(0.30f,0.09f),x,1.8f+h,z+0.39f,0),1.f,0.6f,0.15f); // beak
 addMesh(m,transformMesh(bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.18f,1.95f+h,z+0.42f,0),0.1f,0.08f,0.06f); // left eye
 addMesh(m,transformMesh(bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.18f,1.95f+h,z+0.42f,0),0.1f,0.08f,0.06f); // right eye
 addMesh(m,transformMesh(featherMesh(0.25f,0.12f,0.05f,4),x,2.125f+h,z+0.15f,0),0.8f,0.12f,0.1f,0.85f); // comb plume
 addMesh(m,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.7f,0.16f,0.04f,4),-0.4f),0.25f),x-0.25f,0.75f+h,z-0.58f,0),0.25f,0.5f,0.2f); // tail feather 1
 addMesh(m,transformMesh(rotateMeshX(featherMesh(0.9f,0.16f,0.04f,4),-0.4f),x,0.75f+h,z-0.58f,0),0.5f,0.32f,0.14f); // tail feather 2
 addMesh(m,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(0.7f,0.16f,0.04f,4),-0.4f),-0.25f),x+0.25f,0.75f+h,z-0.58f,0),0.25f,0.5f,0.2f); // tail feather 3
 addBox(m,x,1.5f+h,z-0.55f,0.9f,0.07f,0.07f,0.4f,0.28f,0.15f,0.95f); // orchard branch
 addBox(m,x-0.7f,1.6f+h,z-0.55f,0.18f,0.02f,0.25f,0.3f,0.55f,0.25f); // leaves
 addBox(m,x,1.6f+h,z-0.55f,0.18f,0.02f,0.25f,0.3f,0.55f,0.25f);
 addBox(m,x+0.7f,1.6f+h,z-0.55f,0.18f,0.02f,0.25f,0.3f,0.55f,0.25f);
 addMesh(m,transformMesh(sphereMesh(0.11f,4,6),x-0.7f,1.32f+h,z-0.5f,0),0.85f,0.15f,0.1f,0.7f); // fruit
 addMesh(m,transformMesh(sphereMesh(0.11f,4,6),x+0.7f,1.32f+h,z-0.5f,0),1.f,0.55f,0.1f,0.7f);
 addMesh(m,transformMesh(sphereMesh(0.11f,4,6),x,1.32f+h,z-0.5f,0),0.5f,0.75f,0.2f,0.7f);
 for(int side=-1;side<=1;side+=2) { // wings, two steep feathers hugging the body
  const float sg=static_cast<float>(side);
  Mesh wing=transformMesh(rotateMeshZ(featherMesh(0.6f,0.20f,0.04f,4),-sg*2.9f),x+sg*0.65f,1.05f+h+windup,z,0);
  wing=mergeMeshes(wing,transformMesh(rotateMeshZ(featherMesh(0.45f,0.18f,0.04f,4),-sg*2.7f),x+sg*0.60f,1.05f+h+windup,z+0.15f,0));
  addMesh(m,wing,0.3f,0.55f,0.25f);
 }
 addLegs(m,x,z,0.22f,0.9f,0.5f,0.15f);
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildOrchardHenModel(const OrchardHen& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeOrchardHenModel(boss,ticks,hitFlash);
 if(modelsBDetail::orchardHenValid(m)) return m;
 return buildLegacyOrchardHenModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Chimney Rooster. Same part
// count, order, colours, and materials as the legacy builder; the
// body, head, beak, eyes, comb, tail feathers, and wings are
// sculpted, the chimney stack, glow bands, smoke, ember tips, and
// legs stay verbatim. The tail plumes stay near-vertical so the
// verbatim ember tips sit on them, and the wings stay inside the
// 1.72 width the suite pins.
inline Model buildAnimeChimneyRoosterModel(const ChimneyRooster& boss,int ticks,float hitFlash=0.f) {
 Model m;
 using namespace modelsBDetail;
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float smokeBob=0.05f*std::sin(static_cast<float>(ticks)*0.1f);
 addMesh(m,transformMesh(latheMesh({{-0.70f,0.15f},{-0.40f,0.60f},{0.f,0.70f},{0.40f,0.60f},{0.70f,0.20f}},8),x,1.1f+h,z,0),0.18f,0.16f,0.15f,1.f); // soot body, lathe
 addMesh(m,transformMesh(bossHeadMesh(2.05f),x,2.0f+h,z+0.1f,0),0.22f,0.2f,0.18f,1.f); // head
 addMesh(m,transformMesh(bossBeakMesh(0.30f,0.09f),x,1.95f+h,z+0.34f,0),1.f,0.45f,0.1f,0.6f); // ember beak
 addMesh(m,transformMesh(bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.19f,2.1f+h,z+0.38f,0),1.f,0.6f,0.15f); // left eye
 addMesh(m,transformMesh(bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.19f,2.1f+h,z+0.38f,0),1.f,0.6f,0.15f); // right eye
 addMesh(m,transformMesh(rotateMeshX(featherMesh(0.4f,0.14f,0.05f,4),-0.2f),x,2.30f+h,z+0.1f,0),0.85f,0.15f,0.08f,0.6f); // ember comb plume
 addBox(m,x,2.2f+h,z-0.55f,0.3f,0.9f,0.3f,0.55f,0.22f,0.16f,0.95f); // chimney stack
 addBox(m,x,3.14f+h,z-0.55f,0.4f,0.08f,0.4f,0.1f,0.1f,0.1f); // soot cap
 addBox(m,x,2.0f+h,z-0.24f,0.32f,0.06f,0.02f,1.f,0.5f,0.1f,0.4f); // ember glow bands
 addBox(m,x,2.6f+h,z-0.24f,0.32f,0.06f,0.02f,1.f,0.5f,0.1f,0.4f);
 addMesh(m,transformMesh(sphereMesh(0.16f,4,6),x+0.1f,3.45f+h+smokeBob,z-0.55f,0),0.5f,0.5f,0.52f,0.95f); // smoke
 addMesh(m,transformMesh(sphereMesh(0.16f,4,6),x-0.08f,3.75f+h+0.05f*std::sin(static_cast<float>(ticks)*0.1f+1.f),z-0.55f,0),0.5f,0.5f,0.52f,0.95f);
 addMesh(m,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(1.5f,0.16f,0.04f,4),-0.1f),0.15f),x-0.25f,0.55f+h,z-0.55f,0),0.12f,0.11f,0.11f); // tail feather 1
 addMesh(m,transformMesh(rotateMeshX(featherMesh(1.5f,0.16f,0.04f,4),-0.1f),x,0.55f+h,z-0.55f,0),0.12f,0.11f,0.11f); // tail feather 2
 addMesh(m,transformMesh(rotateMeshZ(rotateMeshX(featherMesh(1.5f,0.16f,0.04f,4),-0.1f),-0.15f),x+0.25f,0.55f+h,z-0.55f,0),0.12f,0.11f,0.11f); // tail feather 3
 addBox(m,x-0.25f,1.79f+h,z-0.65f,0.1f,0.08f,0.06f,1.f,0.5f,0.1f,0.4f); // ember tips
 addBox(m,x,1.79f+h,z-0.65f,0.1f,0.08f,0.06f,1.f,0.5f,0.1f,0.4f);
 addBox(m,x+0.25f,1.79f+h,z-0.65f,0.1f,0.08f,0.06f,1.f,0.5f,0.1f,0.4f);
 for(int side=-1;side<=1;side+=2) { // wings, two steep feathers reaching the 1.72 width
  const float sg=static_cast<float>(side);
  Mesh wing=transformMesh(rotateMeshZ(featherMesh(0.48f,0.16f,0.04f,4),-sg*2.72f),x+sg*0.65f,1.15f+h+windup,z,0);
  wing=mergeMeshes(wing,transformMesh(rotateMeshZ(featherMesh(0.42f,0.16f,0.04f,4),-sg*2.6f),x+sg*0.63f,1.15f+h+windup,z+0.12f,0));
  addMesh(m,wing,0.2f,0.18f,0.17f);
 }
 addLegs(m,x,z,0.24f,0.12f,0.11f,0.11f);
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildChimneyRoosterModel(const ChimneyRooster& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeChimneyRoosterModel(boss,ticks,hitFlash);
 if(modelsBDetail::chimneyRoosterValid(m)) return m;
 return buildLegacyChimneyRoosterModel(boss,ticks,hitFlash);
}
} // namespace ramen
