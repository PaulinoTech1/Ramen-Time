// Regional boss models, group B (visual re-haul, Sprint B).
// Distinct models for Chalk Comb, Lattice Bantam, Blizzard Broody,
// Orchard Hen, and Chimney Rooster, matching the buildChickenModel
// quality bar in gameplay/models.h: sphere or cone bodies, a head with
// beak and eyes, a crest, two wings with a telegraph wind-up pose, a
// tail, legs, and a signature prop set per boss. No gameplay change:
// same arenas, same triggers, same boss state machines; these builders
// only turn a boss struct and a tick count into a Model for
// drawRegionalFight. No save-format change.
// Per-model part budget: kBossModelsBPartBudget (24). Every builder
// stays at or under it; tests/boss_models_b_tests.cpp asserts it.
#pragma once
#include <cmath>
#include "../mesh.h"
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
} // namespace modelsBDetail
// Chalk Comb (Clark geometry hall): axiom geometry. A deep chalkboard
// blue cone body, a white chalk head, a square chalk frame around the
// head, three chalk-stick comb teeth, a yellow straightedge ruler, and
// three ruled chalk lines. Palette: chalkboard blue, white, yellow.
// Silhouette: tall narrow cone, 2.05 wide, 2.77 tall.
inline Model buildChalkCombModel(const ChalkComb& boss,int ticks,float hitFlash=0.f) {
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
inline Model buildLatticeBantamModel(const LatticeBantam& boss,int ticks,float hitFlash=0.f) {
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
inline Model buildBlizzardBroodyModel(const BlizzardBroody& boss,int ticks,float hitFlash=0.f) {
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
inline Model buildOrchardHenModel(const OrchardHen& boss,int ticks,float hitFlash=0.f) {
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
inline Model buildChimneyRoosterModel(const ChimneyRooster& boss,int ticks,float hitFlash=0.f) {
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
} // namespace ramen
