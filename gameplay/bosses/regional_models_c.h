// Regional boss models, group C (visual re-haul, Sprint B).
// Distinct models for the Bellringer, Archivist Chick, Broth Broker,
// Lantern Fowl, and the three pig bosses (Chashu Emperor, Tonkotsu
// Titan, Truffle Tyrant), replacing the single generic amber/red box
// drawRegionalFight used for every regional fight (01-audit.md
// section 3). Each builder returns a Model in world space, base at
// y=0, centred on the boss (x, z) with the boss flight height added,
// following the buildChickenModel pattern in gameplay/models.h.
// Graphics only: same arenas, same triggers, no gameplay change, no
// save-format change. The health bar stays in native.cpp; these models
// carry no health bar. Anime Worcester Stage F: sculpted builders (buildAnime*Model) with
// per-boss validity gating and the verbatim legacy builders as
// fallback; the public build*Model names now dispatch.
// Per-model part budget: 24 parts (see
// tests/boss_models_c_tests.cpp, kMaxBossModelPartsC).
#pragma once
#include <cmath>
#include "archivist_chick.h"
#include "bellringer.h"
#include "broth_broker.h"
#include "chashu_emperor.h"
#include "lantern_fowl.h"
#include "tonkotsu_titan.h"
#include "truffle_tyrant.h"
#include "../mesh.h"
#include "../anime_kit.h"
namespace ramen {
namespace regionalModelsC {
// Local add helpers, same shape as kitDetail::Adder in material_kit.h.
struct Adder {
 Model& m;
 void box(float x,float y,float z,float hx,float hy,float hz,float r,float g,float b,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(hx,hy,hz),x,y,z,0),r,g,b,rough,metal,-1});
 }
 void sphere(float x,float y,float z,float r,float cr,float cg,float cb,int lat=6,int lon=8,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(sphereMesh(r,lat,lon),x,y,z,0),cr,cg,cb,rough,metal,-1});
 }
 void cyl(float x,float y,float z,float r,float h,float cr,float cg,float cb,int seg=12,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(cylinderMesh(r,h,seg),x,y,z,0),cr,cg,cb,rough,metal,-1});
 }
 void cone(float x,float y,float z,float r,float h,float cr,float cg,float cb,int seg=8,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(coneMesh(r,h,seg),x,y,z,0),cr,cg,cb,rough,metal,-1});
 } void mesh(const Mesh& mesh,float r,float g,float b,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{mesh,r,g,b,rough,metal,-1});
 }
};
// Signature colours, one per boss. The test asserts each model contains
// its signature colour and that no two signatures are within 0.2 of
// each other, so no two bosses share a palette identity.
inline constexpr std::array<float,3> kBellringerBronze{0.72f,0.5f,0.2f};
inline constexpr std::array<float,3> kArchivistGreen{0.15f,0.35f,0.25f};
inline constexpr std::array<float,3> kBrokerTickerGreen{0.1f,0.7f,0.25f};
inline constexpr std::array<float,3> kLanternOrange{1.f,0.55f,0.15f};
inline constexpr std::array<float,3> kChashuPink{0.95f,0.6f,0.55f};
inline constexpr std::array<float,3> kTonkotsuBroth{0.95f,0.9f,0.75f};
inline constexpr std::array<float,3> kTruffleBlack{0.12f,0.1f,0.12f};
inline constexpr int kMaxBossModelPartsC=24;
// --- Anime Worcester Stage F helpers: shared sculpted-part vocabulary
// for the group C bosses. Heads reuse the anime figure head lathe at
// boss scale; beaks are two tapered mandibles on the Golden pattern;
// pig heads are round lathes with separate disc snouts.
inline Mesh bossHeadMesh(float s) { return scaleMesh(animeHeadMesh(),s,s,s); }
inline Mesh bossBeakMesh(float len,float baseR) {
 Mesh upper=rotateMeshX(latheMesh({{0.f,baseR},{len*0.3f,baseR*0.9f},{len*0.7f,baseR*0.45f},{len,0.f}},5),1.5708f);
 Mesh lower=rotateMeshX(latheMesh({{0.f,baseR*0.55f},{len*0.3f,baseR*0.5f},{len*0.6f,baseR*0.18f},{len*0.65f,0.f}},4),1.5708f);
 return mergeMeshes(upper,transformMesh(lower,0.f,-baseR*0.7f,baseR*0.2f,0));
}
inline Mesh pigHeadMesh(float r) {
 return latheMesh({{-r,r*0.3f},{-r*0.5f,r*0.9f},{r*0.1f,r},{r*0.5f,r*0.85f},{r,r*0.3f}},8);
}
inline Mesh snoutMesh(float r,float depth) {
 return rotateMeshX(latheMesh({{-depth/2,r*0.9f},{0.f,r},{depth/2,r*0.9f}},6),1.5708f);
}
inline Mesh earMesh(float len,float baseR) {
 return latheMesh({{0.f,baseR},{len*0.6f,baseR*0.6f},{len,0.f}},4);
}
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
inline bool bellringerValid(const Model& m) { return regionalModelValid(m,12,3.6f,4.1f,2.8f,3.6f); }
inline bool archivistChickValid(const Model& m) { return regionalModelValid(m,14,2.1f,2.8f,2.6f,3.2f); }
inline bool brothBrokerValid(const Model& m) { return regionalModelValid(m,13,1.9f,2.4f,3.0f,3.6f); }
inline bool lanternFowlValid(const Model& m) { return regionalModelValid(m,12,1.8f,2.4f,2.2f,2.8f); }
inline bool chashuEmperorValid(const Model& m) { return regionalModelValid(m,21,2.4f,3.1f,1.7f,2.3f); }
inline bool tonkotsuTitanValid(const Model& m) { return regionalModelValid(m,16,3.0f,3.6f,2.4f,2.8f); }
inline bool truffleTyrantValid(const Model& m) { return regionalModelValid(m,14,2.6f,3.2f,3.0f,3.7f); }

// The Bellringer: a tall narrow stone bell tower. Bronze bell, slate
// roof, three gold resonance rings at the base. Tallest silhouette in
// the group (about 3.9 high, 3.2 wide). While telegraphing the bell
// swings sideways; while executing, the rings pulse outward.
inline Model buildLegacyBellringerModel(const Bellringer& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const bool tele=boss.state==BossState::Telegraph;
 const bool exec=boss.state==BossState::Execute;
 const float swing=tele?0.12f*std::sin(static_cast<float>(ticks)*0.25f):0.f;
 const float pulse=exec?0.15f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 add.box(x,h+1.7f,z,0.55f,1.7f,0.55f,0.55f,0.55f,0.58f); // stone tower
 add.box(x,h+0.25f,z,0.7f,0.25f,0.7f,0.45f,0.45f,0.48f); // tower base
 add.cone(x,h+3.65f,z,0.8f,0.5f,0.25f,0.28f,0.35f); // slate roof
 add.box(x,h+3.35f,z,0.9f,0.08f,0.12f,0.4f,0.4f,0.42f); // yoke beam
 add.cyl(x+swing,h+2.6f,z,0.45f,0.5f,kBellringerBronze[0],kBellringerBronze[1],kBellringerBronze[2],12,0.35f,0.8f); // bronze bell
 add.sphere(x+swing,h+2.25f,z,0.09f,0.3f,0.22f,0.1f); // clapper
 for(int i=0;i<3;i++) { // gold resonance rings, flat on the floor
  const float r=1.0f+0.3f*static_cast<float>(i)+pulse;
  add.cyl(x,h+0.12f+0.08f*static_cast<float>(i),z,r,0.04f,1.f,0.8f,0.2f,24,0.4f,0.6f);
 }
 add.sphere(x,h+0.5f,z+0.75f,0.3f,0.9f,0.85f,0.7f); // small chicken body at the tower foot
 add.sphere(x,h+0.95f,z+0.75f,0.18f,1.f,0.78f,0.23f); // head
 add.box(x,h+0.9f,z+0.95f,0.08f,0.05f,0.12f,1.f,0.32f,0.1f); // beak
 applyHitFlash(m,hitFlash); return m;
}

// The Archivist Chick: a low wide library. Two book stacks flank a
// parchment body, spectacles on the head, a red archive seal floating
// above. Widest flat silhouette in the group after the Broker, but
// short (about 2.5 high) and the only green-led palette.
inline Model buildLegacyArchivistChickModel(const ArchivistChick& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 (void)ticks;
 add.sphere(x,h+0.9f,z,0.6f,0.9f,0.85f,0.7f); // parchment body
 add.sphere(x,h+1.8f,z+0.1f,0.35f,0.95f,0.9f,0.75f); // head
 add.box(x-0.2f,h+1.85f,z+0.42f,0.09f,0.09f,0.03f,0.1f,0.1f,0.1f); // spectacles
 add.box(x+0.2f,h+1.85f,z+0.42f,0.09f,0.09f,0.03f,0.1f,0.1f,0.1f);
 add.box(x,h+1.85f,z+0.42f,0.06f,0.02f,0.03f,0.1f,0.1f,0.1f); // spectacle bridge
 // Left stack: green, burgundy, navy books, then a flat top book.
 add.box(x-1.1f,h+0.35f,z,0.35f,0.35f,0.3f,kArchivistGreen[0],kArchivistGreen[1],kArchivistGreen[2]);
 add.box(x-1.1f,h+1.0f,z,0.35f,0.3f,0.3f,0.5f,0.15f,0.2f);
 add.box(x-1.1f,h+1.55f,z,0.35f,0.25f,0.3f,0.15f,0.25f,0.45f);
 add.box(x-1.1f,h+1.95f,z,0.35f,0.12f,0.28f,0.85f,0.8f,0.65f);
 // Right stack, mirrored, different order so the two stacks are not twins.
 add.box(x+1.1f,h+0.35f,z,0.35f,0.35f,0.3f,0.15f,0.25f,0.45f);
 add.box(x+1.1f,h+1.0f,z,0.35f,0.3f,0.3f,kArchivistGreen[0],kArchivistGreen[1],kArchivistGreen[2]);
 add.box(x+1.1f,h+1.55f,z,0.35f,0.25f,0.3f,0.5f,0.15f,0.2f);
 add.box(x+1.1f,h+1.95f,z,0.35f,0.12f,0.28f,0.85f,0.8f,0.65f);
 add.cyl(x,h+2.4f,z+0.1f,0.35f,0.05f,0.7f,0.1f,0.1f,12,0.6f,0.2f); // red archive seal
 applyHitFlash(m,hitFlash); return m;
}

// The Broth Broker: a wide trading floor. Dark wood desk, a long green
// ticker tape with red and green segments that scroll with ticks, a
// gold balance scale above, a tanuki-brown body with a belly drum and
// a black top hat. The only desk-and-scale silhouette.
inline Model buildLegacyBrothBrokerModel(const BrothBroker& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float scroll=0.2f*std::sin(static_cast<float>(ticks)*0.15f);
 add.box(x,h+0.35f,z,1.1f,0.35f,0.4f,0.3f,0.18f,0.1f); // trading desk
 add.box(x,h+1.1f,z+0.3f,1.6f,0.12f,0.05f,kBrokerTickerGreen[0],kBrokerTickerGreen[1],kBrokerTickerGreen[2]); // ticker tape
 add.box(x-0.8f+scroll,h+1.1f,z+0.36f,0.25f,0.08f,0.02f,0.9f,0.15f,0.1f); // red segment
 add.box(x+0.8f+scroll,h+1.1f,z+0.36f,0.25f,0.08f,0.02f,0.1f,0.85f,0.3f); // green segment
 add.sphere(x,h+0.8f,z-0.3f,0.55f,0.45f,0.3f,0.18f); // tanuki-brown body
 add.sphere(x,h+1.6f,z-0.2f,0.32f,0.5f,0.35f,0.22f); // head
 add.box(x,h+0.9f,z+0.28f,0.35f,0.25f,0.05f,0.95f,0.85f,0.6f); // belly drum
 add.box(x,h+2.2f,z-0.2f,0.9f,0.05f,0.05f,0.85f,0.65f,0.2f,0.4f,0.7f); // scale beam
 add.box(x-0.85f,h+2.0f,z-0.2f,0.02f,0.15f,0.02f,0.6f,0.6f,0.6f); // scale strings
 add.box(x+0.85f,h+2.0f,z-0.2f,0.02f,0.15f,0.02f,0.6f,0.6f,0.6f);
 add.cyl(x-0.85f,h+1.85f,z-0.2f,0.25f,0.04f,0.85f,0.65f,0.2f,12,0.4f,0.7f); // scale pans
 add.cyl(x+0.85f,h+1.85f,z-0.2f,0.25f,0.04f,0.85f,0.65f,0.2f,12,0.4f,0.7f);
 add.cyl(x,h+2.0f,z-0.2f,0.22f,0.25f,0.1f,0.1f,0.1f,12); // black top hat
 applyHitFlash(m,hitFlash); return m;
}

// The Lantern Fowl: a paper lantern house. A big warm-orange lantern
// body with dark ribs and caps, a great white eye with a dark pupil
// that widens while telegraphing, a red tongue, and two small side
// lanterns. The only round glowing silhouette.
inline Model buildLegacyLanternFowlModel(const LanternFowl& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 (void)ticks;
 const bool tele=boss.state==BossState::Telegraph;
 const float pupilR=tele?0.16f:0.09f; // the great eye opens on telegraph
 add.sphere(x,h+1.2f,z,0.75f,kLanternOrange[0],kLanternOrange[1],kLanternOrange[2],8,12,0.7f); // lantern body
 for(int i=0;i<3;i++) // dark bamboo ribs around the body
  add.cyl(x,h+0.8f+0.4f*static_cast<float>(i),z,0.76f,0.05f,0.6f,0.1f,0.1f,16);
 add.cyl(x,h+2.0f,z,0.3f,0.15f,0.25f,0.2f,0.18f,12); // top cap
 add.cyl(x,h+0.4f,z,0.3f,0.15f,0.25f,0.2f,0.18f,12); // bottom cap
 add.sphere(x,h+1.35f,z+0.65f,0.28f,1.f,1.f,1.f); // great eye, white
 add.sphere(x,h+1.35f,z+0.88f,pupilR,0.05f,0.05f,0.05f); // pupil
 add.box(x,h+0.55f,z+0.6f,0.12f,0.3f,0.04f,0.85f,0.15f,0.15f); // long tongue
 add.box(x+0.7f,h+1.5f,z+0.3f,0.15f,0.25f,0.02f,0.95f,0.9f,0.75f); // torn paper flap
 add.sphere(x-1.1f,h+1.0f,z,0.2f,1.f,0.72f,0.3f); // small side lanterns
 add.sphere(x+1.1f,h+1.0f,z,0.2f,1.f,0.72f,0.3f);
 applyHitFlash(m,hitFlash); return m;
}

// The Chashu Emperor: a pig. Round pink body, crowned head, and the
// emperor_chashu itself: three rolled chashu slices on a gold platter
// at the front. The only crowned silhouette, and the only model with
// a food platter.
inline Model buildLegacyChashuEmperorModel(const ChashuEmperor& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 (void)ticks;
 add.sphere(x,h+0.9f,z,0.85f,kChashuPink[0],kChashuPink[1],kChashuPink[2],8,12); // round body
 add.sphere(x,h+1.7f,z+0.3f,0.5f,0.95f,0.65f,0.6f); // head
 add.box(x,h+1.65f,z+0.78f,0.18f,0.12f,0.1f,0.85f,0.5f,0.45f); // snout
 add.cone(x-0.3f,h+2.25f,z+0.3f,0.12f,0.25f,0.9f,0.55f,0.5f); // ears
 add.cone(x+0.3f,h+2.25f,z+0.3f,0.12f,0.25f,0.9f,0.55f,0.5f);
 add.cyl(x,h+2.3f,z+0.3f,0.3f,0.25f,0.9f,0.7f,0.15f,12,0.35f,0.8f); // gold crown
 add.cone(x-0.2f,h+2.55f,z+0.3f,0.06f,0.2f,0.9f,0.7f,0.15f,6,0.35f,0.8f); // crown points
 add.cone(x,h+2.6f,z+0.3f,0.06f,0.25f,0.9f,0.7f,0.15f,6,0.35f,0.8f);
 add.cone(x+0.2f,h+2.55f,z+0.3f,0.06f,0.2f,0.9f,0.7f,0.15f,6,0.35f,0.8f);
 add.cyl(x,h+0.2f,z+1.0f,1.0f,0.06f,0.9f,0.7f,0.15f,16,0.35f,0.8f); // gold platter
 for(int i=-1;i<=1;i++) { // three rolled emperor_chashu slices
  const float rx=x+0.5f*static_cast<float>(i);
  add.cyl(rx,h+0.35f,z+1.0f,0.3f,0.18f,0.65f,0.4f,0.2f,12); // caramel roll
  add.cyl(rx,h+0.36f,z+1.0f,0.18f,0.2f,0.9f,0.55f,0.5f,12); // pink swirl centre
 }
 for(float lx:{-0.5f,0.5f}) for(float lz:{-0.5f,0.5f}) // four legs
  add.box(x+lx,h+0.15f,z+lz,0.12f,0.15f,0.12f,0.85f,0.5f,0.45f);
 add.box(x,h+0.9f,z-0.9f,0.06f,0.06f,0.25f,0.9f,0.55f,0.5f); // curled tail
 applyHitFlash(m,hitFlash); return m;
}

// The Tonkotsu Titan: a pig in a broth vat. A steel vat with a milky
// broth surface, the Titan rising from it, a ladle raised, steam
// wisps, and a four-bar collagen cage around the vat. The only vat
// silhouette, and the tallest pig.
inline Model buildLegacyTonkotsuTitanModel(const TonkotsuTitan& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float steam=0.1f*std::sin(static_cast<float>(ticks)*0.2f);
 add.cyl(x,h+0.8f,z,1.1f,1.6f,0.7f,0.72f,0.75f,16,0.4f,0.8f); // steel vat
 add.cyl(x,h+1.6f,z,1.0f,0.06f,kTonkotsuBroth[0],kTonkotsuBroth[1],kTonkotsuBroth[2],16,0.3f); // milky broth surface
 add.sphere(x,h+1.9f,z,0.7f,0.9f,0.75f,0.7f); // Titan body rising from the vat
 add.sphere(x,h+2.7f,z+0.2f,0.45f,0.95f,0.8f,0.75f); // head
 add.box(x,h+2.65f,z+0.62f,0.16f,0.12f,0.1f,0.85f,0.65f,0.6f); // snout
 add.cone(x-0.28f,h+3.2f,z+0.2f,0.11f,0.25f,0.9f,0.7f,0.65f); // ears
 add.cone(x+0.28f,h+3.2f,z+0.2f,0.11f,0.25f,0.9f,0.7f,0.65f);
 add.box(x+0.9f,h+2.6f,z,0.04f,0.9f,0.04f,0.5f,0.5f,0.52f,0.4f,0.8f); // ladle handle
 add.sphere(x+0.9f,h+3.1f,z,0.18f,0.9f,0.85f,0.7f); // ladle bowl
 for(int i=0;i<3;i++) // steam wisps over the broth
  add.sphere(x-0.5f+0.5f*static_cast<float>(i),h+1.95f+0.15f*static_cast<float>(i)+steam,0.4f,0.12f,1.f,1.f,1.f,4,6,0.9f);
 for(float a:{0.f,1.5708f,3.14159f,4.71239f}) // collagen cage bars
  add.box(x+std::cos(a)*1.25f,h+0.8f,z+std::sin(a)*1.25f,0.05f,0.8f,0.05f,0.55f,0.58f,0.6f,0.5f,0.7f);
 applyHitFlash(m,hitFlash); return m;
}

// The Truffle Tyrant: a pig on a truffle mound. A near-black truffle
// mound, the Tyrant in a white toque on top, a gold plate with three
// truffle slices at the front, and two mauve aroma rings at the base.
// The only mound silhouette, and the only near-black palette.
inline Model buildLegacyTruffleTyrantModel(const TruffleTyrant& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float aroma=0.1f*std::sin(static_cast<float>(ticks)*0.15f);
 add.sphere(x,h+0.9f,z,0.9f,kTruffleBlack[0],kTruffleBlack[1],kTruffleBlack[2],8,12,0.95f); // truffle mound
 add.sphere(x,h+1.6f,z,0.55f,0.8f,0.5f,0.45f); // Tyrant body on the mound
 add.sphere(x,h+2.2f,z+0.2f,0.4f,0.85f,0.55f,0.5f); // head
 add.box(x,h+2.15f,z+0.58f,0.15f,0.1f,0.08f,0.7f,0.4f,0.35f); // snout
 add.cone(x-0.25f,h+2.65f,z+0.2f,0.1f,0.22f,0.75f,0.45f,0.4f); // ears
 add.cone(x+0.25f,h+2.65f,z+0.2f,0.1f,0.22f,0.75f,0.45f,0.4f);
 add.cyl(x,h+2.75f,z+0.2f,0.25f,0.3f,1.f,1.f,1.f,12,0.9f); // white critic toque
 add.cyl(x,h+1.35f,z+1.1f,0.7f,0.05f,0.9f,0.7f,0.15f,16,0.35f,0.8f); // gold plate
 for(int i=-1;i<=1;i++) // three truffle slices on the plate
  add.cyl(x+0.4f*static_cast<float>(i),h+1.45f,z+1.1f,0.22f,0.05f,0.15f,0.12f,0.12f,12,0.9f);
 add.cyl(x,h+0.15f,z,1.6f+aroma,0.03f,0.7f,0.55f,0.75f,24,0.9f); // aroma rings
 add.cyl(x,h+0.25f,z,1.3f+aroma,0.03f,0.7f,0.55f,0.75f,24,0.9f);
 add.box(x,h+1.6f,z-0.55f,0.05f,0.05f,0.2f,0.75f,0.45f,0.4f); // curled tail
 applyHitFlash(m,hitFlash); return m;
}

// Anime Worcester Stage F: the sculpted Bellringer. Same part
// count, order, colours, and materials as the legacy builder; the
// bell, chicken body, head, and beak are sculpted, the tower,
// roof, beam, clapper, and resonance rings stay verbatim,
// including the exact swing and pulse geometry. G-D2 (Boss
// decision 2026-11-14): the bell is mounted proud of the tower
// face (centre z+0.75, back embedded in the face so it reads as
// mounted, not floating) so it is visible instead of hidden
// inside the tower; the legacy builder keeps the verbatim hidden
// bell as the fallback.
inline Model buildAnimeBellringerModel(const Bellringer& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const bool tele=boss.state==BossState::Telegraph;
 const bool exec=boss.state==BossState::Execute;
 const float swing=tele?0.12f*std::sin(static_cast<float>(ticks)*0.25f):0.f;
 const float pulse=exec?0.15f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 add.box(x,h+1.7f,z,0.55f,1.7f,0.55f,0.55f,0.55f,0.58f); // stone tower
 add.box(x,h+0.25f,z,0.7f,0.25f,0.7f,0.45f,0.45f,0.48f); // tower base
 add.cone(x,h+3.65f,z,0.8f,0.5f,0.25f,0.28f,0.35f); // slate roof
 add.box(x,h+3.35f,z,0.9f,0.08f,0.12f,0.4f,0.4f,0.42f); // yoke beam
 add.mesh(transformMesh(latheMesh({{-0.25f,0.45f},{-0.10f,0.38f},{0.10f,0.32f},{0.25f,0.28f}},10),x+swing,h+2.6f,z+0.75f,0),kBellringerBronze[0],kBellringerBronze[1],kBellringerBronze[2],0.35f,0.8f); // bronze bell, flared lathe, proud of the tower face
 add.sphere(x+swing,h+2.25f,z,0.09f,0.3f,0.22f,0.1f); // clapper
 for(int i=0;i<3;i++) { // gold resonance rings, flat on the floor
  const float r=1.0f+0.3f*static_cast<float>(i)+pulse;
  add.cyl(x,h+0.12f+0.08f*static_cast<float>(i),z,r,0.04f,1.f,0.8f,0.2f,24,0.4f,0.6f);
 }
 add.mesh(transformMesh(latheMesh({{-0.30f,0.10f},{-0.15f,0.28f},{0.10f,0.30f},{0.30f,0.15f}},6),x,h+0.5f,z+0.75f,0),0.9f,0.85f,0.7f); // small chicken body at the tower foot
 add.mesh(transformMesh(bossHeadMesh(1.15f),x,h+0.95f,z+0.75f,0),1.f,0.78f,0.23f); // head
 add.mesh(transformMesh(bossBeakMesh(0.20f,0.06f),x,h+0.9f,z+0.83f,0),1.f,0.32f,0.1f); // beak
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildBellringerModel(const Bellringer& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeBellringerModel(boss,ticks,hitFlash);
 if(bellringerValid(m)) return m;
 return buildLegacyBellringerModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Archivist Chick. Same part
// count, order, colours, and materials as the legacy builder; the
// parchment body and head are sculpted, the spectacles, book
// stacks, and archive seal stay verbatim.
inline Model buildAnimeArchivistChickModel(const ArchivistChick& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 (void)ticks;
 add.mesh(transformMesh(latheMesh({{-0.60f,0.20f},{-0.30f,0.55f},{0.10f,0.60f},{0.40f,0.45f},{0.60f,0.20f}},8),x,h+0.9f,z,0),0.9f,0.85f,0.7f); // parchment body, lathe
 add.mesh(transformMesh(bossHeadMesh(2.2f),x,h+1.8f,z+0.1f,0),0.95f,0.9f,0.75f); // head
 add.box(x-0.2f,h+1.85f,z+0.42f,0.09f,0.09f,0.03f,0.1f,0.1f,0.1f); // spectacles
 add.box(x+0.2f,h+1.85f,z+0.42f,0.09f,0.09f,0.03f,0.1f,0.1f,0.1f);
 add.box(x,h+1.85f,z+0.42f,0.06f,0.02f,0.03f,0.1f,0.1f,0.1f); // spectacle bridge
 add.box(x-1.1f,h+0.35f,z,0.35f,0.35f,0.3f,kArchivistGreen[0],kArchivistGreen[1],kArchivistGreen[2]);
 add.box(x-1.1f,h+1.0f,z,0.35f,0.3f,0.3f,0.5f,0.15f,0.2f);
 add.box(x-1.1f,h+1.55f,z,0.35f,0.25f,0.3f,0.15f,0.25f,0.45f);
 add.box(x-1.1f,h+1.95f,z,0.35f,0.12f,0.28f,0.85f,0.8f,0.65f);
 add.box(x+1.1f,h+0.35f,z,0.35f,0.35f,0.3f,0.15f,0.25f,0.45f);
 add.box(x+1.1f,h+1.0f,z,0.35f,0.3f,0.3f,kArchivistGreen[0],kArchivistGreen[1],kArchivistGreen[2]);
 add.box(x+1.1f,h+1.55f,z,0.35f,0.25f,0.3f,0.5f,0.15f,0.2f);
 add.box(x+1.1f,h+1.95f,z,0.35f,0.12f,0.28f,0.85f,0.8f,0.65f);
 add.cyl(x,h+2.4f,z+0.1f,0.35f,0.05f,0.7f,0.1f,0.1f,12,0.6f,0.2f); // red archive seal
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildArchivistChickModel(const ArchivistChick& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeArchivistChickModel(boss,ticks,hitFlash);
 if(archivistChickValid(m)) return m;
 return buildLegacyArchivistChickModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Broth Broker. Same part
// count, order, colours, and materials as the legacy builder; the
// tanuki body and head are sculpted, the desk, ticker, scale, and
// hat stay verbatim, including the exact ticker scroll.
inline Model buildAnimeBrothBrokerModel(const BrothBroker& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float scroll=0.2f*std::sin(static_cast<float>(ticks)*0.15f);
 add.box(x,h+0.35f,z,1.1f,0.35f,0.4f,0.3f,0.18f,0.1f); // trading desk
 add.box(x,h+1.1f,z+0.3f,1.6f,0.12f,0.05f,kBrokerTickerGreen[0],kBrokerTickerGreen[1],kBrokerTickerGreen[2]); // ticker tape
 add.box(x-0.8f+scroll,h+1.1f,z+0.36f,0.25f,0.08f,0.02f,0.9f,0.15f,0.1f); // red segment
 add.box(x+0.8f+scroll,h+1.1f,z+0.36f,0.25f,0.08f,0.02f,0.1f,0.85f,0.3f); // green segment
 add.mesh(transformMesh(latheMesh({{-0.55f,0.18f},{-0.28f,0.50f},{0.05f,0.55f},{0.35f,0.42f},{0.55f,0.18f}},8),x,h+0.8f,z-0.3f,0),0.45f,0.3f,0.18f); // tanuki-brown body, lathe
 add.mesh(transformMesh(bossHeadMesh(2.05f),x,h+1.6f,z-0.2f,0),0.5f,0.35f,0.22f); // head
 add.box(x,h+0.9f,z+0.28f,0.35f,0.25f,0.05f,0.95f,0.85f,0.6f); // belly drum
 add.box(x,h+2.2f,z-0.2f,0.9f,0.05f,0.05f,0.85f,0.65f,0.2f,0.4f,0.7f); // scale beam
 add.box(x-0.85f,h+2.0f,z-0.2f,0.02f,0.15f,0.02f,0.6f,0.6f,0.6f); // scale strings
 add.box(x+0.85f,h+2.0f,z-0.2f,0.02f,0.15f,0.02f,0.6f,0.6f,0.6f);
 add.cyl(x-0.85f,h+1.85f,z-0.2f,0.25f,0.04f,0.85f,0.65f,0.2f,12,0.4f,0.7f); // scale pans
 add.cyl(x+0.85f,h+1.85f,z-0.2f,0.25f,0.04f,0.85f,0.65f,0.2f,12,0.4f,0.7f);
 add.cyl(x,h+2.0f,z-0.2f,0.22f,0.25f,0.1f,0.1f,0.1f,12); // black top hat
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildBrothBrokerModel(const BrothBroker& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeBrothBrokerModel(boss,ticks,hitFlash);
 if(brothBrokerValid(m)) return m;
 return buildLegacyBrothBrokerModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Lantern Fowl. Same part
// count, order, colours, and materials as the legacy builder; the
// lantern body and side lanterns are sculpted as ribbed lathes,
// the ribs, caps, great eye, pupil, tongue, and flap stay verbatim,
// including the exact telegraph pupil widening. The caps still top
// the model, so the Lantern Fowl stays the shortest in the group.
inline Model buildAnimeLanternFowlModel(const LanternFowl& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 (void)ticks;
 const bool tele=boss.state==BossState::Telegraph;
 const float pupilR=tele?0.16f:0.09f; // the great eye opens on telegraph
 add.mesh(transformMesh(latheMesh({{-0.75f,0.15f},{-0.55f,0.62f},{-0.35f,0.72f},{-0.15f,0.68f},{0.05f,0.74f},{0.25f,0.70f},{0.45f,0.62f},{0.60f,0.45f},{0.75f,0.15f}},8),x,h+1.2f,z,0),kLanternOrange[0],kLanternOrange[1],kLanternOrange[2],0.7f); // lantern body, ribbed lathe
 for(int i=0;i<3;i++) // dark bamboo ribs around the body
  add.cyl(x,h+0.8f+0.4f*static_cast<float>(i),z,0.76f,0.05f,0.6f,0.1f,0.1f,16);
 add.cyl(x,h+2.0f,z,0.3f,0.15f,0.25f,0.2f,0.18f,12); // top cap
 add.cyl(x,h+0.4f,z,0.3f,0.15f,0.25f,0.2f,0.18f,12); // bottom cap
 add.sphere(x,h+1.35f,z+0.65f,0.28f,1.f,1.f,1.f); // great eye, white
 add.sphere(x,h+1.35f,z+0.88f,pupilR,0.05f,0.05f,0.05f); // pupil
 add.box(x,h+0.55f,z+0.6f,0.12f,0.3f,0.04f,0.85f,0.15f,0.15f); // long tongue
 add.box(x+0.7f,h+1.5f,z+0.3f,0.15f,0.25f,0.02f,0.95f,0.9f,0.75f); // torn paper flap
 add.mesh(transformMesh(latheMesh({{-0.20f,0.06f},{-0.10f,0.18f},{0.10f,0.20f},{0.20f,0.06f}},6),x-1.1f,h+1.0f,z,0),1.f,0.72f,0.3f); // small side lantern 1
 add.mesh(transformMesh(latheMesh({{-0.20f,0.06f},{-0.10f,0.18f},{0.10f,0.20f},{0.20f,0.06f}},6),x+1.1f,h+1.0f,z,0),1.f,0.72f,0.3f); // small side lantern 2
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildLanternFowlModel(const LanternFowl& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeLanternFowlModel(boss,ticks,hitFlash);
 if(lanternFowlValid(m)) return m;
 return buildLegacyLanternFowlModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Chashu Emperor. Same part
// count, order, colours, and materials as the legacy builder; the
// body, head, snout, and ears are sculpted, the crown, platter,
// chashu rolls, legs, and tail stay verbatim.
inline Model buildAnimeChashuEmperorModel(const ChashuEmperor& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 (void)ticks;
 add.mesh(transformMesh(latheMesh({{-0.85f,0.20f},{-0.50f,0.75f},{0.f,0.85f},{0.50f,0.75f},{0.85f,0.25f}},8),x,h+0.9f,z,0),kChashuPink[0],kChashuPink[1],kChashuPink[2]); // round body, lathe
 add.mesh(transformMesh(pigHeadMesh(0.5f),x,h+1.7f,z+0.3f,0),0.95f,0.65f,0.6f); // head
 add.mesh(transformMesh(snoutMesh(0.18f,0.20f),x,h+1.65f,z+0.78f,0),0.85f,0.5f,0.45f); // snout
 add.mesh(transformMesh(rotateMeshZ(earMesh(0.25f,0.12f),0.20f),x-0.3f,h+2.125f,z+0.3f,0),0.9f,0.55f,0.5f); // left ear
 add.mesh(transformMesh(rotateMeshZ(earMesh(0.25f,0.12f),-0.20f),x+0.3f,h+2.125f,z+0.3f,0),0.9f,0.55f,0.5f); // right ear
 add.cyl(x,h+2.3f,z+0.3f,0.3f,0.25f,0.9f,0.7f,0.15f,12,0.35f,0.8f); // gold crown
 add.cone(x-0.2f,h+2.55f,z+0.3f,0.06f,0.2f,0.9f,0.7f,0.15f,6,0.35f,0.8f); // crown points
 add.cone(x,h+2.6f,z+0.3f,0.06f,0.25f,0.9f,0.7f,0.15f,6,0.35f,0.8f);
 add.cone(x+0.2f,h+2.55f,z+0.3f,0.06f,0.2f,0.9f,0.7f,0.15f,6,0.35f,0.8f);
 add.cyl(x,h+0.2f,z+1.0f,1.0f,0.06f,0.9f,0.7f,0.15f,16,0.35f,0.8f); // gold platter
 for(int i=-1;i<=1;i++) { // three rolled emperor_chashu slices
  const float rx=x+0.5f*static_cast<float>(i);
  add.cyl(rx,h+0.35f,z+1.0f,0.3f,0.18f,0.65f,0.4f,0.2f,12); // caramel roll
  add.cyl(rx,h+0.36f,z+1.0f,0.18f,0.2f,0.9f,0.55f,0.5f,12); // pink swirl centre
 }
 for(float lx:{-0.5f,0.5f}) for(float lz:{-0.5f,0.5f}) // four legs
  add.box(x+lx,h+0.15f,z+lz,0.12f,0.15f,0.12f,0.85f,0.5f,0.45f);
 add.box(x,h+0.9f,z-0.9f,0.06f,0.06f,0.25f,0.9f,0.55f,0.5f); // curled tail
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildChashuEmperorModel(const ChashuEmperor& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeChashuEmperorModel(boss,ticks,hitFlash);
 if(chashuEmperorValid(m)) return m;
 return buildLegacyChashuEmperorModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Tonkotsu Titan. Same part
// count, order, colours, and materials as the legacy builder; the
// body, head, snout, and ears are sculpted, the vat, broth, ladle,
// steam, and cage stay verbatim, including the exact steam motion.
inline Model buildAnimeTonkotsuTitanModel(const TonkotsuTitan& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float steam=0.1f*std::sin(static_cast<float>(ticks)*0.2f);
 add.cyl(x,h+0.8f,z,1.1f,1.6f,0.7f,0.72f,0.75f,16,0.4f,0.8f); // steel vat
 add.cyl(x,h+1.6f,z,1.0f,0.06f,kTonkotsuBroth[0],kTonkotsuBroth[1],kTonkotsuBroth[2],16,0.3f); // milky broth surface
 add.mesh(transformMesh(latheMesh({{-0.70f,0.20f},{-0.40f,0.60f},{0.f,0.70f},{0.40f,0.60f},{0.70f,0.20f}},8),x,h+1.9f,z,0),0.9f,0.75f,0.7f); // Titan body rising from the vat, lathe
 add.mesh(transformMesh(pigHeadMesh(0.45f),x,h+2.7f,z+0.2f,0),0.95f,0.8f,0.75f); // head
 add.mesh(transformMesh(snoutMesh(0.16f,0.20f),x,h+2.65f,z+0.62f,0),0.85f,0.65f,0.6f); // snout
 add.mesh(transformMesh(rotateMeshZ(earMesh(0.25f,0.11f),0.20f),x-0.28f,h+3.075f,z+0.2f,0),0.9f,0.7f,0.65f); // left ear
 add.mesh(transformMesh(rotateMeshZ(earMesh(0.25f,0.11f),-0.20f),x+0.28f,h+3.075f,z+0.2f,0),0.9f,0.7f,0.65f); // right ear
 add.box(x+0.9f,h+2.6f,z,0.04f,0.9f,0.04f,0.5f,0.5f,0.52f,0.4f,0.8f); // ladle handle
 add.sphere(x+0.9f,h+3.1f,z,0.18f,0.9f,0.85f,0.7f); // ladle bowl
 for(int i=0;i<3;i++) // steam wisps over the broth
  add.sphere(x-0.5f+0.5f*static_cast<float>(i),h+1.95f+0.15f*static_cast<float>(i)+steam,0.4f,0.12f,1.f,1.f,1.f,4,6,0.9f);
 for(float a:{0.f,1.5708f,3.14159f,4.71239f}) // collagen cage bars
  add.box(x+std::cos(a)*1.25f,h+0.8f,z+std::sin(a)*1.25f,0.05f,0.8f,0.05f,0.55f,0.58f,0.6f,0.5f,0.7f);
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildTonkotsuTitanModel(const TonkotsuTitan& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeTonkotsuTitanModel(boss,ticks,hitFlash);
 if(tonkotsuTitanValid(m)) return m;
 return buildLegacyTonkotsuTitanModel(boss,ticks,hitFlash);
}
// Anime Worcester Stage F: the sculpted Truffle Tyrant. Same part
// count, order, colours, and materials as the legacy builder; the
// mound, body, head, snout, and ears are sculpted, the toque,
// plate, truffle slices, aroma rings, and tail stay verbatim,
// including the exact aroma motion.
inline Model buildAnimeTruffleTyrantModel(const TruffleTyrant& boss,int ticks,float hitFlash=0.f) {
 Model m; Adder add{m};
 const float x=boss.x, z=boss.z, h=boss.height;
 const float aroma=0.1f*std::sin(static_cast<float>(ticks)*0.15f);
 add.mesh(transformMesh(latheMesh({{-0.90f,0.30f},{-0.50f,0.80f},{0.f,0.90f},{0.50f,0.80f},{0.90f,0.30f}},8),x,h+0.9f,z,0),kTruffleBlack[0],kTruffleBlack[1],kTruffleBlack[2],0.95f); // truffle mound, lathe
 add.mesh(transformMesh(latheMesh({{-0.55f,0.18f},{-0.28f,0.50f},{0.05f,0.55f},{0.35f,0.42f},{0.55f,0.18f}},8),x,h+1.6f,z,0),0.8f,0.5f,0.45f); // Tyrant body on the mound, lathe
 add.mesh(transformMesh(pigHeadMesh(0.4f),x,h+2.2f,z+0.2f,0),0.85f,0.55f,0.5f); // head
 add.mesh(transformMesh(snoutMesh(0.15f,0.16f),x,h+2.15f,z+0.58f,0),0.7f,0.4f,0.35f); // snout
 add.mesh(transformMesh(rotateMeshZ(earMesh(0.22f,0.10f),0.20f),x-0.25f,h+2.54f,z+0.2f,0),0.75f,0.45f,0.4f); // left ear
 add.mesh(transformMesh(rotateMeshZ(earMesh(0.22f,0.10f),-0.20f),x+0.25f,h+2.54f,z+0.2f,0),0.75f,0.45f,0.4f); // right ear
 add.cyl(x,h+2.75f,z+0.2f,0.25f,0.3f,1.f,1.f,1.f,12,0.9f); // white critic toque
 add.cyl(x,h+1.35f,z+1.1f,0.7f,0.05f,0.9f,0.7f,0.15f,16,0.35f,0.8f); // gold plate
 for(int i=-1;i<=1;i++) // three truffle slices on the plate
  add.cyl(x+0.4f*static_cast<float>(i),h+1.45f,z+1.1f,0.22f,0.05f,0.15f,0.12f,0.12f,12,0.9f);
 add.cyl(x,h+0.15f,z,1.6f+aroma,0.03f,0.7f,0.55f,0.75f,24,0.9f); // aroma rings
 add.cyl(x,h+0.25f,z,1.3f+aroma,0.03f,0.7f,0.55f,0.75f,24,0.9f);
 add.box(x,h+1.6f,z-0.55f,0.05f,0.05f,0.2f,0.75f,0.45f,0.4f); // curled tail
 applyHitFlash(m,hitFlash); return m;
}
inline Model buildTruffleTyrantModel(const TruffleTyrant& boss,int ticks,float hitFlash=0.f) {
 Model m=buildAnimeTruffleTyrantModel(boss,ticks,hitFlash);
 if(truffleTyrantValid(m)) return m;
 return buildLegacyTruffleTyrantModel(boss,ticks,hitFlash);
}
} // namespace regionalModelsC
} // namespace ramen
