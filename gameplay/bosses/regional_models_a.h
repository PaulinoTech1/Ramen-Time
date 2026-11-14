// Regional boss models, group A (visual re-haul, Sprint B).
// Distinct models for the Kettle Warden, Census Hen, Glassbeak, Rail
// Conductor, and Brine Matriarch, matching the buildChickenModel quality
// bar in gameplay/models.h: a real body (not one box), a head, eyes, a
// beak, feet, and a telegraph wind-up pose, plus each boss's own arena
// props from 03-scene-contract.md. Models are built in world space at
// the boss position (boss.x, boss.z, boss.height base), exactly like
// buildChickenModel, so drawRegionalFight can drawModel them in place
// of the generic box. Graphics only: no gameplay state, no save change.
// Per-model part budget: 28 parts (see kRegionalModelAPartBudget).
// Anime Worcester Stage F: sculpted builders (buildAnime*Model) with
// per-boss validity gating and the verbatim legacy builders as
// fallback; the public build*Model names now dispatch.
// No em dashes in this file.
#pragma once
#include <cmath>
#include "../mesh.h"
#include "../anime_kit.h"
#include "kettle_warden.h"
#include "census_hen.h"
#include "glassbeak.h"
#include "rail_conductor.h"
#include "brine_matriarch.h"
namespace ramen {
inline constexpr int kRegionalModelAPartBudget=28;
namespace regionalModelsA {
struct Adder {
 Model& m;
 void box(float x,float y,float z,float hx,float hy,float hz,float r,float g,float b,float rotY=0.f,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,rotY),r,g,b,rough,metal,-1});
 }
 void sphere(float x,float y,float z,float radius,float r,float g,float b,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(sphereMesh(radius,6,8),x,y,z,0),r,g,b,rough,metal,-1});
 }
 void cyl(float x,float y,float z,float radius,float h,float r,float g,float b,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(radius,h,10),x,y,z,0),r,g,b,rough,metal,-1});
 }
 void cone(float x,float y,float z,float radius,float h,float r,float g,float b,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(coneMesh(radius,h,8),x,y,z,0),r,g,b,rough,metal,-1});
 } void mesh(const Mesh& mesh,float r,float g,float b,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{mesh,r,g,b,rough,metal,-1});
 }
};
inline bool isTelegraph(BossState s) { return s==BossState::Telegraph; }
// --- Anime Worcester Stage F helpers: shared sculpted-part vocabulary
// for the group A bosses. Heads reuse the anime figure head lathe at
// boss scale; beaks are two tapered mandibles on the Golden pattern;
// eyes are slanted ellipsoids. All in local space, placed by the
// builders with transformMesh.
inline Mesh bossHeadMesh(float s) { return scaleMesh(animeHeadMesh(),s,s,s); }
inline Mesh bossBeakMesh(float len,float baseR) {
 Mesh upper=rotateMeshX(latheMesh({{0.f,baseR},{len*0.3f,baseR*0.9f},{len*0.7f,baseR*0.45f},{len,0.f}},5),1.5708f);
 Mesh lower=rotateMeshX(latheMesh({{0.f,baseR*0.55f},{len*0.3f,baseR*0.5f},{len*0.6f,baseR*0.18f},{len*0.65f,0.f}},4),1.5708f);
 return mergeMeshes(upper,transformMesh(lower,0.f,-baseR*0.7f,baseR*0.2f,0));
}
inline Mesh bossEyeMesh(float rx,float ry,float rz,float slant) { return rotateMeshZ(ellipsoidMesh(rx,ry,rz,3,5),slant); }
// Fallback validation, Stage C pattern: the sculpted model must have
// the exact legacy part count, valid meshes, finite bounds inside the
// boss's envelope, and stand on the floor. Anything else falls back
// to the legacy builder, so a boss can never render blank.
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
inline bool kettleWardenValid(const Model& m) { return regionalModelValid(m,24,2.0f,2.8f,1.8f,2.6f); }
inline bool censusHenValid(const Model& m) { return regionalModelValid(m,26,2.7f,3.5f,1.3f,2.0f); }
inline bool glassbeakValid(const Model& m) { return regionalModelValid(m,22,2.3f,3.0f,1.4f,2.5f); }
inline bool railConductorValid(const Model& m) { return regionalModelValid(m,25,2.4f,3.3f,2.3f,3.1f); }
inline bool brineMatriarchValid(const Model& m) { return regionalModelValid(m,27,2.0f,2.8f,2.2f,3.0f); }
} // namespace regionalModelsA
// Kettle Warden: a wide low boiler body in stained copper, jacketed
// pipes at both sides, a thermally stained vent hood on top, two boiler
// gauges with red needles, a lockwheel on the front, and overlapping
// metallic plate feathers. Signature colour: copper (0.62, 0.35, 0.18).
// Silhouette: widest body of the group at boiler height, hood peak 2.7.
inline Model buildLegacyKettleWardenModel(const KettleWarden& boss,int ticks,float hitFlash=0.f) {
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.15f:0.f;
 const float steamBob=0.05f*std::sin(static_cast<float>(ticks%60)*0.105f);
 add.box(x,0.75f+h,z,0.85f,0.55f,0.55f,0.62f,0.35f,0.18f,0,0.5f,0.7f); // boiler body, copper
 add.box(x,0.55f+h,z,0.9f,0.12f,0.6f,0.35f,0.2f,0.1f); // belly band, dark steel
 add.cyl(x-0.98f,0.8f+h,z,0.12f,1.3f,0.55f,0.58f,0.6f,0.35f,0.9f); // left jacketed pipe
 add.cyl(x+0.98f,0.8f+h,z,0.12f,1.3f,0.55f,0.58f,0.6f,0.35f,0.9f); // right jacketed pipe
 add.cone(x,1.75f+h+windup,z,0.55f,0.5f,0.35f,0.28f,0.22f,0.6f,0.3f); // vent hood, thermally stained
 add.cyl(x,1.55f+h+windup,z,0.6f,0.1f,0.2f,0.18f,0.16f,0.5f,0.6f); // hood rim
 add.box(x-0.25f,1.05f+h,z+0.56f,0.25f,0.04f,0.03f,0.7f,0.7f,0.72f,0,0.4f,0.85f); // lockwheel, horizontal spoke
 add.box(x,1.05f+h,z+0.56f,0.04f,0.25f,0.03f,0.7f,0.7f,0.72f,0,0.4f,0.85f); // lockwheel, vertical spoke
 add.sphere(x,1.05f+h,z+0.56f,0.09f,0.85f,0.6f,0.2f,0.4f,0.6f); // lockwheel hub
 add.cyl(x-0.45f,1.15f+h,z+0.56f,0.14f,0.06f,0.95f,0.95f,0.9f,0.3f,0.2f); // gauge 1, white face
 add.cyl(x+0.45f,1.15f+h,z+0.56f,0.14f,0.06f,0.95f,0.95f,0.9f,0.3f,0.2f); // gauge 2, white face
 add.box(x-0.45f,1.2f+h,z+0.6f,0.02f,0.1f,0.02f,0.9f,0.15f,0.1f); // gauge 1 needle
 add.box(x+0.45f,1.2f+h,z+0.6f,0.02f,0.1f,0.02f,0.9f,0.15f,0.1f); // gauge 2 needle
 add.box(x-0.7f,0.9f+h,z+0.5f,0.2f,0.3f,0.04f,0.5f,0.28f,0.15f,0,0.5f,0.7f); // plate feather 1
 add.box(x,0.85f+h,z+0.5f,0.2f,0.3f,0.04f,0.45f,0.25f,0.13f,0,0.5f,0.7f); // plate feather 2
 add.box(x+0.7f,0.9f+h,z+0.5f,0.2f,0.3f,0.04f,0.5f,0.28f,0.15f,0,0.5f,0.7f); // plate feather 3
 add.sphere(x,1.55f+h+windup,z+0.1f,0.32f,0.85f,0.72f,0.56f); // head
 add.box(x,1.48f+h+windup,z+0.55f,0.1f,0.07f,0.22f,1.f,0.55f,0.1f); // beak
 add.box(x-0.18f,1.65f+h+windup,z+0.35f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // left eye
 add.box(x+0.18f,1.65f+h+windup,z+0.35f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // right eye
 add.cone(x,1.95f+h+windup,z+0.1f,0.09f,0.28f,0.8f,0.1f,0.07f); // crest
 add.box(x-0.4f,0.1f+h,z,0.12f,0.1f,0.25f,0.9f,0.5f,0.1f); // left foot
 add.box(x+0.4f,0.1f+h,z,0.12f,0.1f,0.25f,0.9f,0.5f,0.1f); // right foot
 add.sphere(x,2.25f+h+windup+steamBob,z,0.14f,0.95f,0.95f,0.95f,0.9f,0.f); // steam wisp above the hood
 applyHitFlash(m,hitFlash); return m;
}
// Census Hen: a tall narrow tower of file drawers with brass handles and
// label slots, a ledger on top, red tape bands across the body, and a
// stamp held at the side. Signature colour: ink blue (0.15, 0.25, 0.55).
// Silhouette: tallest and narrowest of the group, 3.3 high, 1.1 wide.
inline Model buildLegacyCensusHenModel(const CensusHen& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.15f:0.f;
 add.box(x,0.25f+h,z,0.5f,0.25f,0.4f,0.45f,0.42f,0.38f,0,0.9f,0.1f); // drawer 1, oak gray
 add.box(x,0.75f+h,z,0.5f,0.25f,0.4f,0.35f,0.32f,0.28f,0,0.9f,0.1f); // drawer 2
 add.box(x,1.25f+h,z,0.5f,0.25f,0.4f,0.25f,0.22f,0.18f,0,0.9f,0.1f); // drawer 3
 add.box(x,0.25f+h,z+0.42f,0.12f,0.04f,0.03f,0.85f,0.65f,0.2f,0,0.35f,0.9f); // brass handle 1
 add.box(x,0.75f+h,z+0.42f,0.12f,0.04f,0.03f,0.85f,0.65f,0.2f,0,0.35f,0.9f); // brass handle 2
 add.box(x,1.25f+h,z+0.42f,0.12f,0.04f,0.03f,0.85f,0.65f,0.2f,0,0.35f,0.9f); // brass handle 3
 add.box(x,0.42f+h,z+0.42f,0.18f,0.06f,0.02f,0.85f,0.65f,0.2f); // brass label slot 1
 add.box(x,0.92f+h,z+0.42f,0.18f,0.06f,0.02f,0.85f,0.65f,0.2f); // brass label slot 2
 add.box(x,1.42f+h,z+0.42f,0.18f,0.06f,0.02f,0.85f,0.65f,0.2f); // brass label slot 3
 add.box(x,1.85f+h,z,0.42f,0.35f,0.35f,0.15f,0.25f,0.55f); // torso, ink blue
 add.box(x-0.3f,1.7f+h,z+0.38f,0.3f,0.05f,0.02f,0.9f,0.15f,0.15f); // red tape band 1
 add.box(x+0.3f,2.0f+h,z+0.38f,0.3f,0.05f,0.02f,0.9f,0.15f,0.15f); // red tape band 2
 add.box(x-0.55f,1.85f+h,z,0.08f,0.4f,0.2f,0.15f,0.25f,0.55f); // left ledger wing
 add.box(x+0.55f,1.85f+h,z,0.08f,0.4f,0.2f,0.15f,0.25f,0.55f); // right ledger wing
 add.sphere(x,2.5f+h+windup,z,0.3f,0.95f,0.93f,0.88f); // head, paper white
 add.box(x,2.43f+h+windup,z+0.42f,0.09f,0.06f,0.2f,1.f,0.75f,0.1f); // beak
 add.box(x-0.17f,2.58f+h+windup,z+0.25f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // left eye
 add.box(x+0.17f,2.58f+h+windup,z+0.25f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // right eye
 add.box(x,2.58f+h+windup,z+0.28f,0.3f,0.03f,0.03f,0.1f,0.1f,0.12f); // spectacles bar
 add.box(x-0.35f,2.25f+h,z+0.35f,0.35f,0.02f,0.25f,0.95f,0.95f,0.9f); // open ledger, left page
 add.box(x+0.35f,2.25f+h,z+0.35f,0.35f,0.02f,0.25f,0.95f,0.95f,0.9f); // open ledger, right page
 add.box(x+0.75f,1.6f+h+windup,z+0.3f,0.15f,0.2f,0.15f,0.75f,0.1f,0.1f); // stamp, held at the side
 add.cyl(x-0.7f,1.55f+h,z+0.3f,0.07f,0.15f,0.1f,0.1f,0.12f,0.5f,0.3f); // ink pot
 add.box(x-0.35f,0.08f+h,z,0.1f,0.08f,0.22f,0.1f,0.1f,0.12f); // left foot
 add.box(x+0.35f,0.08f+h,z,0.1f,0.08f,0.22f,0.1f,0.1f,0.12f); // right foot
 add.cone(x,2.95f+h+windup,z,0.08f,0.35f,0.85f,0.65f,0.2f,0.4f,0.8f); // brass crest plume
 applyHitFlash(m,hitFlash); return m;
}
// Glassbeak: a pale glass prism body with light-catching facets, a long
// thin beak, three glass crest shards, fanned glass tail shards, and
// three orbiting prism shards that widen while telegraphing. Signature
// colour: pale glass cyan (0.65, 0.85, 0.90). Silhouette: angular and
// narrow, beak reaching forward, tail fanned behind.
inline Model buildLegacyGlassbeakModel(const Glassbeak& boss,int ticks,float hitFlash=0.f) {
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float tele=regionalModelsA::isTelegraph(boss.state)?1.f:0.f;
 const float orbitR=0.95f+0.25f*tele;
 add.box(x,1.0f+h,z,0.45f,0.7f,0.45f,0.65f,0.85f,0.9f,0.785f,0.15f,0.05f); // prism body, diamond section
 add.box(x,1.1f+h,z+0.1f,0.3f,0.45f,0.3f,0.9f,0.97f,1.f,-0.785f,0.15f,0.05f); // chest facet, bright
 add.sphere(x,1.95f+h,z+0.1f,0.3f,0.8f,0.95f,1.f,0.15f,0.05f); // head, pale glass
 add.box(x,1.9f+h,z+0.75f,0.07f,0.06f,0.55f,0.75f,0.9f,0.95f,0,0.15f,0.05f); // long thin beak
 add.box(x-0.17f,2.02f+h,z+0.32f,0.05f,0.05f,0.04f,0.05f,0.15f,0.35f); // left eye, deep blue
 add.box(x+0.17f,2.02f+h,z+0.32f,0.05f,0.05f,0.04f,0.05f,0.15f,0.35f); // right eye, deep blue
 add.cone(x-0.18f,2.35f+h,z+0.1f,0.07f,0.3f,0.65f,0.85f,0.9f,0.15f,0.05f); // crest shard 1
 add.cone(x,2.45f+h,z+0.1f,0.07f,0.38f,0.9f,0.97f,1.f,0.15f,0.05f); // crest shard 2
 add.cone(x+0.18f,2.35f+h,z+0.1f,0.07f,0.3f,0.65f,0.85f,0.9f,0.15f,0.05f); // crest shard 3
 add.box(x-0.6f,1.1f+h,z,0.06f,0.5f,0.3f,0.75f,0.9f,0.95f,0.5f,0.15f,0.05f); // left wing facet
 add.box(x+0.6f,1.1f+h,z,0.06f,0.5f,0.3f,0.75f,0.9f,0.95f,-0.5f,0.15f,0.05f); // right wing facet
 add.box(x-0.5f,0.7f+h,z-0.55f,0.12f,0.4f,0.06f,0.65f,0.85f,0.9f,0.6f,0.15f,0.05f); // tail shard 1
 add.box(x,0.7f+h,z-0.7f,0.12f,0.45f,0.06f,0.9f,0.97f,1.f,0.f,0.15f,0.05f); // tail shard 2
 add.box(x+0.5f,0.7f+h,z-0.55f,0.12f,0.4f,0.06f,0.65f,0.85f,0.9f,-0.6f,0.15f,0.05f); // tail shard 3
 add.sphere(x,1.25f+h,z+0.45f,0.12f,1.f,1.f,1.f,0.1f,0.f); // light facet at the chest
 add.box(x-0.3f,0.08f+h,z,0.08f,0.08f,0.2f,0.4f,0.6f,0.65f); // left foot
 add.box(x+0.3f,0.08f+h,z,0.08f,0.08f,0.2f,0.4f,0.6f,0.65f); // right foot
 for(int s=0;s<3;s++) { // three orbiting prism shards
  const float a=static_cast<float>(s)*2.094f+static_cast<float>(ticks%90)*0.07f;
  add.box(x+std::cos(a)*orbitR,1.3f+h+0.25f*std::sin(static_cast<float>(ticks%40)*0.157f+static_cast<float>(s)),z+std::sin(a)*orbitR,0.1f,0.18f,0.06f,0.9f,0.97f,1.f,0,0.15f,0.05f);
 }
 add.cone(x-0.55f,0.25f+h,z+0.4f,0.08f,0.3f,0.75f,0.9f,0.95f,0.15f,0.05f); // ground shard 1
 add.cone(x+0.55f,0.25f+h,z+0.4f,0.08f,0.3f,0.75f,0.9f,0.95f,0.15f,0.05f); // ground shard 2
 applyHitFlash(m,hitFlash); return m;
}
// Rail Conductor: a navy uniform body on a flat rail platform with a
// yellow edge stripe, a conductor cap with a gold badge, a raised
// lantern, a red departure flag, gold buttons, and a timetable board.
// Signature colour: uniform navy (0.12, 0.16, 0.45). Silhouette: flat
// wide platform base with a tall thin body and a lantern held high.
inline Model buildLegacyRailConductorModel(const RailConductor& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.2f:0.f;
 add.box(x,0.08f+h,z,1.1f,0.08f,0.7f,0.5f,0.48f,0.44f,0,0.9f,0.1f); // rail platform
 add.box(x,0.17f+h,z+0.68f,1.1f,0.02f,0.04f,0.95f,0.8f,0.1f); // platform edge stripe
 add.box(x,0.85f+h,z,0.4f,0.6f,0.32f,0.12f,0.16f,0.45f,0,0.85f,0.f); // uniform body, navy
 add.box(x,0.35f+h,z,0.42f,0.15f,0.34f,0.45f,0.1f,0.12f); // coat skirt, dark red
 add.sphere(x,1.75f+h+windup,z,0.3f,0.85f,0.72f,0.56f); // head
 add.box(x,2.05f+h+windup,z,0.32f,0.1f,0.32f,0.12f,0.16f,0.45f); // conductor cap
 add.box(x,2.02f+h+windup,z+0.35f,0.3f,0.04f,0.12f,0.1f,0.12f,0.35f); // cap brim
 add.box(x,2.06f+h+windup,z+0.33f,0.08f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold cap badge
 add.box(x,1.68f+h+windup,z+0.42f,0.09f,0.06f,0.2f,1.f,0.75f,0.1f); // beak
 add.box(x-0.17f,1.82f+h+windup,z+0.25f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // left eye
 add.box(x+0.17f,1.82f+h+windup,z+0.25f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // right eye
 add.cyl(x-0.75f,1.7f+h+windup,z,0.03f,1.6f,0.2f,0.2f,0.22f,0.4f,0.85f); // lantern pole
 add.box(x-0.75f,2.55f+h+windup,z,0.16f,0.2f,0.16f,0.12f,0.12f,0.13f,0,0.5f,0.8f); // lantern housing
 add.box(x-0.75f,2.55f+h+windup,z,0.11f,0.14f,0.11f,1.f,0.72f,0.3f); // lantern warm core
 add.cyl(x+0.75f,1.7f+h,z,0.03f,1.4f,0.2f,0.2f,0.22f,0.4f,0.85f); // flag pole
 add.box(x+0.75f,2.25f+h,z,0.25f,0.18f,0.02f,0.9f,0.1f,0.1f); // red departure flag
 add.box(x-0.5f,0.95f+h,z,0.08f,0.45f,0.2f,0.12f,0.16f,0.45f); // left arm
 add.box(x+0.5f,0.95f+h,z,0.08f,0.45f,0.2f,0.12f,0.16f,0.45f); // right arm
 add.box(x,1.15f+h,z+0.33f,0.05f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold button 1
 add.box(x,0.9f+h,z+0.33f,0.05f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold button 2
 add.box(x,0.65f+h,z+0.33f,0.05f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold button 3
 add.box(x-0.2f,0.2f+h,z,0.1f,0.08f,0.22f,0.08f,0.08f,0.1f); // left foot
 add.box(x+0.2f,0.2f+h,z,0.1f,0.08f,0.22f,0.08f,0.08f,0.1f); // right foot
 add.box(x+1.35f,0.9f+h,z-0.3f,0.3f,0.5f,0.04f,0.9f,0.88f,0.78f); // timetable board
 add.box(x,1.45f+h,z+0.3f,0.08f,0.06f,0.05f,0.82f,0.84f,0.86f,0,0.3f,0.9f); // whistle at the neck
 applyHitFlash(m,hitFlash); return m;
}
// Brine Matriarch: a low wide brine-stained stone base in a shallow
// teal disc, a squat kappa body, a wide-brim straw hat, a broth bowl
// balanced on her head, sampling jars, a hydrometer gauge, and floating
// cucumber islands. Signature colour: brine teal (0.25, 0.50, 0.45).
// Silhouette: lowest and widest of the group, 2.6 across the shallows.
inline Model buildLegacyBrineMatriarchModel(const BrineMatriarch& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.12f:0.f;
 add.cyl(x,0.06f+h,z,1.3f,0.12f,0.25f,0.5f,0.45f,0.25f,0.f); // shallows disc, brine teal
 add.box(x,0.25f+h,z,0.8f,0.15f,0.6f,0.45f,0.48f,0.4f,0,0.95f,0.f); // brine-stained stone base
 add.box(x,0.32f+h,z+0.58f,0.8f,0.08f,0.06f,0.35f,0.42f,0.32f); // stone rim, stained
 add.sphere(x,0.95f+h,z,0.6f,0.35f,0.5f,0.38f); // squat kappa body
 add.sphere(x,0.9f+h,z+0.35f,0.4f,0.75f,0.8f,0.7f); // pale belly
 add.sphere(x,1.65f+h+windup,z,0.32f,0.35f,0.5f,0.38f); // head
 add.cyl(x,1.95f+h+windup,z,0.8f,0.08f,0.75f,0.65f,0.4f,0.9f,0.f); // wide-brim straw hat
 add.cyl(x,2.05f+h+windup,z,0.3f,0.18f,0.75f,0.65f,0.4f,0.9f,0.f); // hat crown
 add.cyl(x,2.2f+h+windup,z,0.25f,0.15f,0.2f,0.22f,0.28f,0.5f,0.3f); // broth bowl on her head
 add.cyl(x,2.28f+h+windup,z,0.2f,0.03f,0.6f,0.35f,0.12f,0.4f,0.f); // broth surface in the bowl
 add.box(x-0.18f,1.72f+h+windup,z+0.25f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // left eye
 add.box(x+0.18f,1.72f+h+windup,z+0.25f,0.05f,0.05f,0.04f,0.03f,0.03f,0.03f); // right eye
 add.box(x,1.58f+h+windup,z+0.42f,0.09f,0.06f,0.18f,0.9f,0.7f,0.2f); // beak
 add.cyl(x-1.0f,0.35f+h,z+0.5f,0.08f,0.3f,0.55f,0.7f,0.72f,0.2f,0.05f); // sampling jar 1
 add.cyl(x-0.8f,0.35f+h,z+0.55f,0.08f,0.3f,0.45f,0.6f,0.62f,0.2f,0.05f); // sampling jar 2
 add.cyl(x+1.0f,0.35f+h,z+0.5f,0.08f,0.3f,0.55f,0.7f,0.72f,0.2f,0.05f); // sampling jar 3
 add.cyl(x+0.85f,0.8f+h,z-0.4f,0.03f,0.9f,0.82f,0.84f,0.86f,0.3f,0.9f); // hydrometer gauge stem
 add.sphere(x+0.85f,0.55f+h,z-0.4f,0.07f,0.9f,0.6f,0.2f); // hydrometer float
 add.box(x-0.7f,0.14f+h,z-0.8f,0.25f,0.04f,0.15f,0.3f,0.55f,0.25f); // cucumber island 1
 add.box(x+0.7f,0.14f+h,z-0.8f,0.25f,0.04f,0.15f,0.3f,0.55f,0.25f); // cucumber island 2
 add.box(x-0.65f,0.9f+h,z,0.08f,0.4f,0.18f,0.35f,0.5f,0.38f); // left arm
 add.box(x+0.65f,0.9f+h,z,0.08f,0.4f,0.18f,0.35f,0.5f,0.38f); // right arm
 add.box(x-0.25f,0.18f+h,z,0.12f,0.06f,0.25f,0.3f,0.45f,0.33f); // left foot
 add.box(x+0.25f,0.18f+h,z,0.12f,0.06f,0.25f,0.3f,0.45f,0.33f); // right foot
 add.box(x,1.0f+h,z-0.55f,0.4f,0.5f,0.08f,0.2f,0.3f,0.22f); // shell on her back
 add.cyl(x-1.15f,0.45f+h,z-0.6f,0.03f,0.7f,0.3f,0.45f,0.25f,0.95f,0.f); // reed 1
 add.cyl(x+1.15f,0.5f+h,z-0.6f,0.03f,0.8f,0.3f,0.45f,0.25f,0.95f,0.f); // reed 2
 applyHitFlash(m,hitFlash); return m;
}

// Anime Worcester Stage F: the sculpted Kettle Warden. Same part
// count, order, colours, and materials as the legacy builder; the
// boiler body, vent hood, head, beak, eyes, crest, and plate
// feathers are sculpted, the pipes, gauges, lockwheel, and steam
// stay verbatim. One deliberate divergence: the plate feathers sit
// proud of the boiler front (z+0.56), because the legacy plates sat
// inside the box body and never rendered.
inline Model buildAnimeKettleWardenModel(const KettleWarden& boss,int ticks,float hitFlash=0.f) {
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.15f:0.f;
 const float steamBob=0.05f*std::sin(static_cast<float>(ticks%60)*0.105f);
 add.mesh(transformMesh(latheMesh({{-0.55f,0.30f},{-0.40f,0.72f},{-0.15f,0.85f},{0.15f,0.85f},{0.40f,0.72f},{0.55f,0.30f}},8,1.f,0.647f),x,0.75f+h,z,0),0.62f,0.35f,0.18f,0.5f,0.7f); // boiler body, copper lathe
 add.box(x,0.55f+h,z,0.9f,0.12f,0.6f,0.35f,0.2f,0.1f); // belly band, dark steel
 add.cyl(x-0.98f,0.8f+h,z,0.12f,1.3f,0.55f,0.58f,0.6f,0.35f,0.9f); // left jacketed pipe
 add.cyl(x+0.98f,0.8f+h,z,0.12f,1.3f,0.55f,0.58f,0.6f,0.35f,0.9f); // right jacketed pipe
 add.mesh(transformMesh(latheMesh({{0.f,0.55f},{0.25f,0.50f},{0.50f,0.12f}},8),x,1.50f+h+windup,z,0),0.35f,0.28f,0.22f,0.6f,0.3f); // vent hood, flared lathe
 add.cyl(x,1.55f+h+windup,z,0.6f,0.1f,0.2f,0.18f,0.16f,0.5f,0.6f); // hood rim
 add.box(x-0.25f,1.05f+h,z+0.56f,0.25f,0.04f,0.03f,0.7f,0.7f,0.72f,0,0.4f,0.85f); // lockwheel, horizontal spoke
 add.box(x,1.05f+h,z+0.56f,0.04f,0.25f,0.03f,0.7f,0.7f,0.72f,0,0.4f,0.85f); // lockwheel, vertical spoke
 add.sphere(x,1.05f+h,z+0.56f,0.09f,0.85f,0.6f,0.2f,0.4f,0.6f); // lockwheel hub
 add.cyl(x-0.45f,1.15f+h,z+0.56f,0.14f,0.06f,0.95f,0.95f,0.9f,0.3f,0.2f); // gauge 1, white face
 add.cyl(x+0.45f,1.15f+h,z+0.56f,0.14f,0.06f,0.95f,0.95f,0.9f,0.3f,0.2f); // gauge 2, white face
 add.box(x-0.45f,1.2f+h,z+0.6f,0.02f,0.1f,0.02f,0.9f,0.15f,0.1f); // gauge 1 needle
 add.box(x+0.45f,1.2f+h,z+0.6f,0.02f,0.1f,0.02f,0.9f,0.15f,0.1f); // gauge 2 needle
 for(int i=-1;i<=1;i++) { // plate feathers, feather plumes proud of the front
  const float fx=x+0.7f*static_cast<float>(i), fy=(i==0?0.55f:0.60f)+h;
  add.mesh(transformMesh(featherMesh(0.6f,0.30f,0.05f,4),fx,fy,z+0.56f,0),i==0?0.45f:0.5f,i==0?0.25f:0.28f,i==0?0.13f:0.15f,0.5f,0.7f);
 }
 add.mesh(transformMesh(regionalModelsA::bossHeadMesh(2.0f),x,1.55f+h+windup,z+0.1f,0),0.85f,0.72f,0.56f); // head
 add.mesh(transformMesh(regionalModelsA::bossBeakMesh(0.34f,0.11f),x,1.48f+h+windup,z+0.30f,0),1.f,0.55f,0.1f); // beak
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.18f,1.65f+h+windup,z+0.35f,0),0.03f,0.03f,0.03f); // left eye
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.18f,1.65f+h+windup,z+0.35f,0),0.03f,0.03f,0.03f); // right eye
 add.mesh(transformMesh(rotateMeshX(featherMesh(0.28f,0.12f,0.05f,4),-0.25f),x,1.81f+h+windup,z+0.10f,0),0.8f,0.1f,0.07f); // crest plume
 add.box(x-0.4f,0.1f+h,z,0.12f,0.1f,0.25f,0.9f,0.5f,0.1f); // left foot
 add.box(x+0.4f,0.1f+h,z,0.12f,0.1f,0.25f,0.9f,0.5f,0.1f); // right foot
 add.sphere(x,2.25f+h+windup+steamBob,z,0.14f,0.95f,0.95f,0.95f,0.9f,0.f); // steam wisp above the hood
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildKettleWardenModel(const KettleWarden& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeKettleWardenModel(boss,ticks,hitFlash);
 if(regionalModelsA::kettleWardenValid(m)) return m;
 return buildLegacyKettleWardenModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Census Hen. Same part
// count, order, colours, and materials as the legacy builder; the
// torso, ledger wings, head, beak, eyes, and crest are sculpted,
// the drawer tower, tape, ledger, stamp, and ink pot stay verbatim.
inline Model buildAnimeCensusHenModel(const CensusHen& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.15f:0.f;
 add.box(x,0.25f+h,z,0.5f,0.25f,0.4f,0.45f,0.42f,0.38f,0,0.9f,0.1f); // drawer 1, oak gray
 add.box(x,0.75f+h,z,0.5f,0.25f,0.4f,0.35f,0.32f,0.28f,0,0.9f,0.1f); // drawer 2
 add.box(x,1.25f+h,z,0.5f,0.25f,0.4f,0.25f,0.22f,0.18f,0,0.9f,0.1f); // drawer 3
 add.box(x,0.25f+h,z+0.42f,0.12f,0.04f,0.03f,0.85f,0.65f,0.2f,0,0.35f,0.9f); // brass handle 1
 add.box(x,0.75f+h,z+0.42f,0.12f,0.04f,0.03f,0.85f,0.65f,0.2f,0,0.35f,0.9f); // brass handle 2
 add.box(x,1.25f+h,z+0.42f,0.12f,0.04f,0.03f,0.85f,0.65f,0.2f,0,0.35f,0.9f); // brass handle 3
 add.box(x,0.42f+h,z+0.42f,0.18f,0.06f,0.02f,0.85f,0.65f,0.2f); // brass label slot 1
 add.box(x,0.92f+h,z+0.42f,0.18f,0.06f,0.02f,0.85f,0.65f,0.2f); // brass label slot 2
 add.box(x,1.42f+h,z+0.42f,0.18f,0.06f,0.02f,0.85f,0.65f,0.2f); // brass label slot 3
 add.mesh(transformMesh(latheMesh({{-0.35f,0.20f},{-0.20f,0.40f},{0.f,0.42f},{0.20f,0.38f},{0.35f,0.20f}},8,1.f,0.833f),x,1.85f+h,z,0),0.15f,0.25f,0.55f); // torso, ink blue lathe
 add.box(x-0.3f,1.7f+h,z+0.38f,0.3f,0.05f,0.02f,0.9f,0.15f,0.15f); // red tape band 1
 add.box(x+0.3f,2.0f+h,z+0.38f,0.3f,0.05f,0.02f,0.9f,0.15f,0.15f); // red tape band 2
 for(int side=-1;side<=1;side+=2) { // ledger wings, two-feather fans
  const float sg=static_cast<float>(side);
  Mesh wing=transformMesh(rotateMeshZ(featherMesh(0.7f,0.20f,0.05f,4),-sg*0.15f),x+sg*0.52f,1.50f+h,z,0);
  wing=mergeMeshes(wing,transformMesh(rotateMeshZ(featherMesh(0.6f,0.18f,0.05f,4),-sg*0.30f),x+sg*0.56f,1.50f+h,z+0.08f,0));
  add.mesh(wing,0.15f,0.25f,0.55f);
 }
 add.mesh(transformMesh(regionalModelsA::bossHeadMesh(1.9f),x,2.50f+h+windup,z,0),0.95f,0.93f,0.88f); // head, paper white
 add.mesh(transformMesh(regionalModelsA::bossBeakMesh(0.34f,0.10f),x,2.43f+h+windup,z+0.22f,0),1.f,0.75f,0.1f); // beak
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.17f,2.58f+h+windup,z+0.25f,0),0.03f,0.03f,0.03f); // left eye
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.17f,2.58f+h+windup,z+0.25f,0),0.03f,0.03f,0.03f); // right eye
 add.box(x,2.58f+h+windup,z+0.28f,0.3f,0.03f,0.03f,0.1f,0.1f,0.12f); // spectacles bar
 add.box(x-0.35f,2.25f+h,z+0.35f,0.35f,0.02f,0.25f,0.95f,0.95f,0.9f); // open ledger, left page
 add.box(x+0.35f,2.25f+h,z+0.35f,0.35f,0.02f,0.25f,0.95f,0.95f,0.9f); // open ledger, right page
 add.box(x+0.75f,1.6f+h+windup,z+0.3f,0.15f,0.2f,0.15f,0.75f,0.1f,0.1f); // stamp, held at the side
 add.cyl(x-0.7f,1.55f+h,z+0.3f,0.07f,0.15f,0.1f,0.1f,0.12f,0.5f,0.3f); // ink pot
 add.box(x-0.35f,0.08f+h,z,0.1f,0.08f,0.22f,0.1f,0.1f,0.12f); // left foot
 add.box(x+0.35f,0.08f+h,z,0.1f,0.08f,0.22f,0.1f,0.1f,0.12f); // right foot
 add.mesh(transformMesh(featherMesh(0.35f,0.10f,0.04f,4),x,2.775f+h+windup,z,0),0.85f,0.65f,0.2f,0.4f,0.8f); // brass crest plume
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildCensusHenModel(const CensusHen& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeCensusHenModel(boss,ticks,hitFlash);
 if(regionalModelsA::censusHenValid(m)) return m;
 return buildLegacyCensusHenModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Glassbeak. Same part
// count, order, colours, and materials as the legacy builder; the
// prism body, head, beak, eyes, crest shards, and tail shards are
// sculpted as faceted lathes, the chest facet, wing facets, light
// facet, feet, orbiting shards, and ground shards stay verbatim,
// including the exact orbit geometry.
inline Model buildAnimeGlassbeakModel(const Glassbeak& boss,int ticks,float hitFlash=0.f) {
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float tele=regionalModelsA::isTelegraph(boss.state)?1.f:0.f;
 const float orbitR=0.95f+0.25f*tele;
 add.mesh(transformMesh(latheMesh({{-0.70f,0.22f},{-0.35f,0.64f},{0.35f,0.64f},{0.70f,0.22f}},4),x,1.0f+h,z,0.785f),0.65f,0.85f,0.9f,0.15f,0.05f); // prism body, faceted lathe
 add.box(x,1.1f+h,z+0.1f,0.3f,0.45f,0.3f,0.9f,0.97f,1.f,-0.785f,0.15f,0.05f); // chest facet, bright
 add.mesh(transformMesh(latheMesh({{-0.30f,0.10f},{-0.15f,0.28f},{0.05f,0.30f},{0.20f,0.22f},{0.30f,0.08f}},6),x,1.95f+h,z+0.1f,0),0.8f,0.95f,1.f,0.15f,0.05f); // head, pale glass
 add.mesh(transformMesh(regionalModelsA::bossBeakMesh(0.80f,0.075f),x,1.9f+h,z+0.30f,0),0.75f,0.9f,0.95f,0.15f,0.05f); // long thin beak
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.17f,2.02f+h,z+0.32f,0),0.05f,0.15f,0.35f); // left eye, deep blue
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.17f,2.02f+h,z+0.32f,0),0.05f,0.15f,0.35f); // right eye, deep blue
 add.mesh(transformMesh(latheMesh({{0.f,0.07f},{0.20f,0.05f},{0.30f,0.f}},4),x-0.18f,2.20f+h,z+0.1f,0),0.65f,0.85f,0.9f,0.15f,0.05f); // crest shard 1
 add.mesh(transformMesh(latheMesh({{0.f,0.07f},{0.26f,0.05f},{0.38f,0.f}},4),x,2.26f+h,z+0.1f,0),0.9f,0.97f,1.f,0.15f,0.05f); // crest shard 2
 add.mesh(transformMesh(latheMesh({{0.f,0.07f},{0.20f,0.05f},{0.30f,0.f}},4),x+0.18f,2.20f+h,z+0.1f,0),0.65f,0.85f,0.9f,0.15f,0.05f); // crest shard 3
 add.box(x-0.6f,1.1f+h,z,0.06f,0.5f,0.3f,0.75f,0.9f,0.95f,0.5f,0.15f,0.05f); // left wing facet
 add.box(x+0.6f,1.1f+h,z,0.06f,0.5f,0.3f,0.75f,0.9f,0.95f,-0.5f,0.15f,0.05f); // right wing facet
 for(int i=-1;i<=1;i++) { // tail shards, crystal lathes fanning up and back
  const float sg=static_cast<float>(i);
  Mesh shard=rotateMeshZ(rotateMeshX(latheMesh({{0.f,0.08f},{0.30f,0.05f},{0.45f,0.f}},4),-0.6f),-sg*0.30f);
  add.mesh(transformMesh(shard,x+sg*0.5f,0.45f+h,z-0.45f-0.10f*(1.f-std::fabs(sg)),0),i==0?0.9f:0.65f,i==0?0.97f:0.85f,i==0?1.f:0.9f,0.15f,0.05f);
 }
 add.sphere(x,1.25f+h,z+0.45f,0.12f,1.f,1.f,1.f,0.1f,0.f); // light facet at the chest
 add.box(x-0.3f,0.08f+h,z,0.08f,0.08f,0.2f,0.4f,0.6f,0.65f); // left foot
 add.box(x+0.3f,0.08f+h,z,0.08f,0.08f,0.2f,0.4f,0.6f,0.65f); // right foot
 for(int s=0;s<3;s++) { // three orbiting prism shards
  const float a=static_cast<float>(s)*2.094f+static_cast<float>(ticks%90)*0.07f;
  add.box(x+std::cos(a)*orbitR,1.3f+h+0.25f*std::sin(static_cast<float>(ticks%40)*0.157f+static_cast<float>(s)),z+std::sin(a)*orbitR,0.1f,0.18f,0.06f,0.9f,0.97f,1.f,0,0.15f,0.05f);
 }
 add.cone(x-0.55f,0.25f+h,z+0.4f,0.08f,0.3f,0.75f,0.9f,0.95f,0.15f,0.05f); // ground shard 1
 add.cone(x+0.55f,0.25f+h,z+0.4f,0.08f,0.3f,0.75f,0.9f,0.95f,0.15f,0.05f); // ground shard 2
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildGlassbeakModel(const Glassbeak& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeGlassbeakModel(boss,ticks,hitFlash);
 if(regionalModelsA::glassbeakValid(m)) return m;
 return buildLegacyGlassbeakModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Rail Conductor. Same part
// count, order, colours, and materials as the legacy builder; the
// uniform body, head, beak, and eyes are sculpted, the platform,
// cap, lantern, flag, buttons, timetable, and whistle stay verbatim.
inline Model buildAnimeRailConductorModel(const RailConductor& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.2f:0.f;
 add.box(x,0.08f+h,z,1.1f,0.08f,0.7f,0.5f,0.48f,0.44f,0,0.9f,0.1f); // rail platform
 add.box(x,0.17f+h,z+0.68f,1.1f,0.02f,0.04f,0.95f,0.8f,0.1f); // platform edge stripe
 add.mesh(transformMesh(latheMesh({{-0.60f,0.30f},{-0.30f,0.40f},{0.30f,0.40f},{0.60f,0.28f}},8,1.f,0.8f),x,0.85f+h,z,0),0.12f,0.16f,0.45f,0.85f,0.f); // uniform body, navy lathe
 add.box(x,0.35f+h,z,0.42f,0.15f,0.34f,0.45f,0.1f,0.12f); // coat skirt, dark red
 add.mesh(transformMesh(regionalModelsA::bossHeadMesh(1.9f),x,1.75f+h+windup,z,0),0.85f,0.72f,0.56f); // head
 add.box(x,2.05f+h+windup,z,0.32f,0.1f,0.32f,0.12f,0.16f,0.45f); // conductor cap
 add.box(x,2.02f+h+windup,z+0.35f,0.3f,0.04f,0.12f,0.1f,0.12f,0.35f); // cap brim
 add.box(x,2.06f+h+windup,z+0.33f,0.08f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold cap badge
 add.mesh(transformMesh(regionalModelsA::bossBeakMesh(0.34f,0.10f),x,1.68f+h+windup,z+0.22f,0),1.f,0.75f,0.1f); // beak
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.17f,1.82f+h+windup,z+0.25f,0),0.03f,0.03f,0.03f); // left eye
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.17f,1.82f+h+windup,z+0.25f,0),0.03f,0.03f,0.03f); // right eye
 add.cyl(x-0.75f,1.7f+h+windup,z,0.03f,1.6f,0.2f,0.2f,0.22f,0.4f,0.85f); // lantern pole
 add.box(x-0.75f,2.55f+h+windup,z,0.16f,0.2f,0.16f,0.12f,0.12f,0.13f,0,0.5f,0.8f); // lantern housing
 add.box(x-0.75f,2.55f+h+windup,z,0.11f,0.14f,0.11f,1.f,0.72f,0.3f); // lantern warm core
 add.cyl(x+0.75f,1.7f+h,z,0.03f,1.4f,0.2f,0.2f,0.22f,0.4f,0.85f); // flag pole
 add.box(x+0.75f,2.25f+h,z,0.25f,0.18f,0.02f,0.9f,0.1f,0.1f); // red departure flag
 add.box(x-0.5f,0.95f+h,z,0.08f,0.45f,0.2f,0.12f,0.16f,0.45f); // left arm
 add.box(x+0.5f,0.95f+h,z,0.08f,0.45f,0.2f,0.12f,0.16f,0.45f); // right arm
 add.box(x,1.15f+h,z+0.33f,0.05f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold button 1
 add.box(x,0.9f+h,z+0.33f,0.05f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold button 2
 add.box(x,0.65f+h,z+0.33f,0.05f,0.05f,0.02f,0.85f,0.65f,0.2f); // gold button 3
 add.box(x-0.2f,0.2f+h,z,0.1f,0.08f,0.22f,0.08f,0.08f,0.1f); // left foot
 add.box(x+0.2f,0.2f+h,z,0.1f,0.08f,0.22f,0.08f,0.08f,0.1f); // right foot
 add.box(x+1.35f,0.9f+h,z-0.3f,0.3f,0.5f,0.04f,0.9f,0.88f,0.78f); // timetable board
 add.box(x,1.45f+h,z+0.3f,0.08f,0.06f,0.05f,0.82f,0.84f,0.86f,0,0.3f,0.9f); // whistle at the neck
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildRailConductorModel(const RailConductor& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeRailConductorModel(boss,ticks,hitFlash);
 if(regionalModelsA::railConductorValid(m)) return m;
 return buildLegacyRailConductorModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Brine Matriarch. Same part
// count, order, colours, and materials as the legacy builder; the
// kappa body, belly, head, eyes, and beak are sculpted, the
// shallows, hat, bowl, jars, gauge, islands, shell, and reeds stay
// verbatim.
inline Model buildAnimeBrineMatriarchModel(const BrineMatriarch& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 regionalModelsA::Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float windup=regionalModelsA::isTelegraph(boss.state)?0.12f:0.f;
 add.cyl(x,0.06f+h,z,1.3f,0.12f,0.25f,0.5f,0.45f,0.25f,0.f); // shallows disc, brine teal
 add.box(x,0.25f+h,z,0.8f,0.15f,0.6f,0.45f,0.48f,0.4f,0,0.95f,0.f); // brine-stained stone base
 add.box(x,0.32f+h,z+0.58f,0.8f,0.08f,0.06f,0.35f,0.42f,0.32f); // stone rim, stained
 add.mesh(transformMesh(latheMesh({{-0.60f,0.25f},{-0.30f,0.58f},{0.10f,0.60f},{0.40f,0.45f},{0.60f,0.20f}},8),x,0.95f+h,z,0),0.35f,0.5f,0.38f); // squat kappa body, lathe
 add.mesh(transformMesh(ellipsoidMesh(0.40f,0.42f,0.25f,5,6),x,0.9f+h,z+0.35f,0),0.75f,0.8f,0.7f); // pale belly
 add.mesh(transformMesh(regionalModelsA::bossHeadMesh(2.0f),x,1.65f+h+windup,z,0),0.35f,0.5f,0.38f); // head
 add.cyl(x,1.95f+h+windup,z,0.8f,0.08f,0.75f,0.65f,0.4f,0.9f,0.f); // wide-brim straw hat
 add.cyl(x,2.05f+h+windup,z,0.3f,0.18f,0.75f,0.65f,0.4f,0.9f,0.f); // hat crown
 add.cyl(x,2.2f+h+windup,z,0.25f,0.15f,0.2f,0.22f,0.28f,0.5f,0.3f); // broth bowl on her head
 add.cyl(x,2.28f+h+windup,z,0.2f,0.03f,0.6f,0.35f,0.12f,0.4f,0.f); // broth surface in the bowl
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,-0.35f),x-0.18f,1.72f+h+windup,z+0.25f,0),0.03f,0.03f,0.03f); // left eye
 add.mesh(transformMesh(regionalModelsA::bossEyeMesh(0.06f,0.045f,0.04f,0.35f),x+0.18f,1.72f+h+windup,z+0.25f,0),0.03f,0.03f,0.03f); // right eye
 add.mesh(transformMesh(regionalModelsA::bossBeakMesh(0.34f,0.10f),x,1.58f+h+windup,z+0.24f,0),0.9f,0.7f,0.2f); // beak
 add.cyl(x-1.0f,0.35f+h,z+0.5f,0.08f,0.3f,0.55f,0.7f,0.72f,0.2f,0.05f); // sampling jar 1
 add.cyl(x-0.8f,0.35f+h,z+0.55f,0.08f,0.3f,0.45f,0.6f,0.62f,0.2f,0.05f); // sampling jar 2
 add.cyl(x+1.0f,0.35f+h,z+0.5f,0.08f,0.3f,0.55f,0.7f,0.72f,0.2f,0.05f); // sampling jar 3
 add.cyl(x+0.85f,0.8f+h,z-0.4f,0.03f,0.9f,0.82f,0.84f,0.86f,0.3f,0.9f); // hydrometer gauge stem
 add.sphere(x+0.85f,0.55f+h,z-0.4f,0.07f,0.9f,0.6f,0.2f); // hydrometer float
 add.box(x-0.7f,0.14f+h,z-0.8f,0.25f,0.04f,0.15f,0.3f,0.55f,0.25f); // cucumber island 1
 add.box(x+0.7f,0.14f+h,z-0.8f,0.25f,0.04f,0.15f,0.3f,0.55f,0.25f); // cucumber island 2
 add.box(x-0.65f,0.9f+h,z,0.08f,0.4f,0.18f,0.35f,0.5f,0.38f); // left arm
 add.box(x+0.65f,0.9f+h,z,0.08f,0.4f,0.18f,0.35f,0.5f,0.38f); // right arm
 add.box(x-0.25f,0.18f+h,z,0.12f,0.06f,0.25f,0.3f,0.45f,0.33f); // left foot
 add.box(x+0.25f,0.18f+h,z,0.12f,0.06f,0.25f,0.3f,0.45f,0.33f); // right foot
 add.box(x,1.0f+h,z-0.55f,0.4f,0.5f,0.08f,0.2f,0.3f,0.22f); // shell on her back
 add.cyl(x-1.15f,0.45f+h,z-0.6f,0.03f,0.7f,0.3f,0.45f,0.25f,0.95f,0.f); // reed 1
 add.cyl(x+1.15f,0.5f+h,z-0.6f,0.03f,0.8f,0.3f,0.45f,0.25f,0.95f,0.f); // reed 2
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildBrineMatriarchModel(const BrineMatriarch& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeBrineMatriarchModel(boss,ticks,hitFlash);
 if(regionalModelsA::brineMatriarchValid(m)) return m;
 return buildLegacyBrineMatriarchModel(boss,ticks,hitFlash);
}
} // namespace ramen
