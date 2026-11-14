// The Susano Chicken model (Anime Worcester Stage F, sub-batch F5d).
// The secret superboss had no model: the regional render path drew
// the generic fallback box for every Susano fight. This builder
// gives Susano a sculpted figure on the Golden Chicken pattern (a
// lathe body, shaped head, two-mandible beak, slanted eyes, swept
// crest plumes, feather wings, fanned tail, collar, cheeks, legs),
// in dark armor with bone-white accents, facing the boss direction
// like the Golden. The five stages escalate in presentation through
// a four-part escalation quartet whose geometry changes by stage:
// bone shards (The Skeletal Oath), crossed sheaths and pauldrons
// (The Armored Court), scales and ledger (The Examiner), wall
// blocks (The City Inside the Armor), crown and verdict flames
// (The Unbroken Fifth). The stage read is shape, never hue alone.
// The part layout is fixed at 20 parts in every stage; the stage
// only changes the escalation geometry, and stage 5 fights enraged
// (red eyes, darkened body) through the boss's own enraged flag.
// No new tick-dependent motion: the model is static per state, and
// the fight choreography (approach movement, telegraph rings,
// marked zones, transition rings) carries the life. The model has
// no health bar: regional health bars stay in native.cpp.
// Graphics only: no gameplay state, no save change, no cinematics
// wiring (M18 stays data-only). No em dashes in this file.
#pragma once
#include <algorithm>
#include <cmath>
#include "../mesh.h"
#include "susano_chicken.h"
#include "../anime_kit.h"
namespace ramen {
inline constexpr std::size_t kSusanoModelParts=20;
inline constexpr int kSusanoPartBudget=28;
// Fallback validation, Stage C pattern: the exact part count, valid
// meshes, finite bounds inside the superboss envelope, standing on
// the floor. The render path falls back to the generic box when
// this fails, so Susano can never render blank.
inline bool susanoModelValid(const Model& m) {
 if(m.parts.size()!=kSusanoModelParts) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY) || !std::isfinite(b.minZ) || !std::isfinite(b.maxZ)) return false;
 if(b.maxY-b.minY<2.8f || b.maxY-b.minY>3.5f) return false;
 if(b.maxX-b.minX<2.5f || b.maxX-b.minX>3.6f) return false;
 if(b.minY<-0.01f) return false;
 return true;
}
inline Model buildSusanoModel(const SusanoChicken& boss,int ticks,float hitFlash=0.f) {
 (void)ticks;
 Model m;
 const float x=boss.x, z=boss.z, h=boss.height;
 // Facing: yaw from the boss direction, +z when the direction is
 // degenerate (the same contract as the Golden builder).
 float dx=boss.directionX, dz=boss.directionZ;
 if(!std::isfinite(dx) || !std::isfinite(dz)) { dx=0.f; dz=1.f; }
 const float dLen=std::sqrt(dx*dx+dz*dz);
 if(dLen<1e-4f) { dx=0.f; dz=1.f; } else { dx/=dLen; dz/=dLen; }
 const float yaw=std::atan2(dx,dz), c=std::cos(yaw), s=std::sin(yaw);
 if(!std::isfinite(hitFlash)) hitFlash=0.f;
 hitFlash=std::clamp(hitFlash,0.f,1.f);
 auto place=[&](const Mesh& mesh,float lx,float y,float lz,float r,float g,float b,float rough,float metal) {
  m.parts.push_back(ModelPart{transformMesh(mesh,x+lx*c+lz*s,y,z-lx*s+lz*c,yaw),r,g,b,rough,metal,-1});
 };
 const int st=std::clamp(boss.stage,1,5);
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float headDip=boss.state==BossState::Telegraph?-0.15f:0.f;
 // Body (part 0): a shaped lathe, narrow at the base, swelling
 // through the breast, tapering to the shoulders, plus a breast
 // plate proud of the front. Dark armor; enrage darkens it.
 Mesh body=latheMesh({{-0.80f,0.12f},{-0.60f,0.50f},{-0.30f,0.72f},{0.0f,0.80f},{0.30f,0.74f},{0.60f,0.55f},{0.80f,0.30f}},10,1.f,1.02f);
 body=mergeMeshes(body,transformMesh(ellipsoidMesh(0.50f,0.55f,0.30f,4,6),0.f,-0.05f,0.48f,0));
 const float br=boss.enraged?0.128f:0.16f, bg=boss.enraged?0.112f:0.14f, bb=boss.enraged?0.128f:0.16f;
 place(body,0,1.15f+h,0,br,bg,bb,.5f,.6f);
 // Head (part 1): a shaped lathe, neck to crown.
 Mesh head=latheMesh({{-0.40f,0.13f},{-0.28f,0.30f},{-0.05f,0.40f},{0.16f,0.38f},{0.32f,0.26f},{0.40f,0.08f}},8,1.f,0.95f);
 place(head,0,2.45f+h+headDip,0.22f,0.25f,0.22f,0.25f,.5f,.3f);
 // Beak (part 2): tapered upper and lower mandibles, bone-white.
 Mesh beak=rotateMeshX(latheMesh({{0.f,0.12f},{0.12f,0.11f},{0.28f,0.055f},{0.38f,0.f}},6),1.5708f);
 beak=mergeMeshes(beak,transformMesh(rotateMeshX(latheMesh({{0.f,0.07f},{0.10f,0.06f},{0.20f,0.02f},{0.26f,0.f}},5),1.5708f),0.f,-0.08f,0.02f,0));
 place(beak,0,2.35f+h+headDip,0.52f,0.9f,0.85f,0.7f,.5f,.1f);
 // Eyes (parts 3-4): slanted flattened ellipsoids, pale against
 // the dark head; red while enraged (stage 5 fights enraged).
 const float er=boss.enraged?1.f:0.92f, eg=boss.enraged?0.15f:0.9f, eb=boss.enraged?0.1f:0.85f;
 place(rotateMeshZ(ellipsoidMesh(0.08f,0.06f,0.05f,3,5),-0.35f),-0.26f,2.62f+h+headDip,0.48f,er,eg,eb,.25f,0.f);
 place(rotateMeshZ(ellipsoidMesh(0.08f,0.06f,0.05f,3,5),0.35f),0.26f,2.62f+h+headDip,0.48f,er,eg,eb,.25f,0.f);
 // Crest (part 5): three swept bone-white plumes leaning back.
 Mesh plume=latheMesh({{0.f,0.02f},{0.12f,0.09f},{0.26f,0.06f},{0.40f,0.f}},5);
 Mesh crest=rotateMeshX(plume,-0.5f);
 crest=mergeMeshes(crest,transformMesh(rotateMeshZ(rotateMeshX(plume,-0.5f),0.30f),-0.14f,-0.02f,-0.02f,0));
 crest=mergeMeshes(crest,transformMesh(rotateMeshZ(rotateMeshX(plume,-0.5f),-0.30f),0.14f,-0.02f,-0.02f,0));
 place(crest,0,2.78f+h+headDip,0.16f,0.9f,0.88f,0.8f,.55f,.1f);
 // Tail (part 6): four dark feathers fanning up and back.
 Mesh tail;
 const float fanA[4]={0.30f,0.10f,-0.10f,-0.30f}, fanX[4]={-0.14f,-0.05f,0.05f,0.14f}, fanL[4]={1.30f,1.50f,1.50f,1.30f};
 for(int f=0;f<4;f++) {
  Mesh feather=rotateMeshZ(rotateMeshX(featherMesh(fanL[f],0.26f,0.05f),-0.7f),fanA[f]);
  feather=transformMesh(feather,fanX[f],1.75f+h,-0.58f,0);
  tail=mergeMeshes(tail,feather);
 }
 place(tail,0,0,0,0.12f,0.10f,0.12f,.6f,.1f);
 // Wings (parts 7-10): feather masses, dark. Inner wings layer
 // two feathers; outer wings fan three. They rise with the
 // wind-up and never flap: a grounded armored figure.
 auto wingFeather=[&](float len,float wid,float angle,float ox,float oy,float oz) {
  return transformMesh(rotateMeshZ(featherMesh(len,wid,0.05f),angle),ox,oy,oz,0);
 };
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh inner=wingFeather(0.60f,0.30f,-sg*1.82f,sg*0.86f,1.40f+h+windup,0.f);
  inner=mergeMeshes(inner,wingFeather(0.55f,0.28f,-sg*1.70f,sg*0.84f,1.36f+h+windup,0.12f));
  place(inner,0,0,0,0.18f,0.16f,0.18f,.55f,.15f);
 }
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh outer=wingFeather(0.60f,0.26f,-sg*1.95f,sg*1.08f,1.40f+h+windup,-0.10f);
  outer=mergeMeshes(outer,wingFeather(0.60f,0.26f,-sg*1.82f,sg*1.08f,1.40f+h+windup,0.f));
  outer=mergeMeshes(outer,wingFeather(0.55f,0.24f,-sg*1.69f,sg*1.06f,1.38f+h+windup,0.10f));
  place(outer,0,0,0,0.22f,0.20f,0.22f,.55f,.15f);
 }
 // Collar (part 11): a bone disc plate around the neck base.
 place(latheMesh({{-0.03f,0.55f},{0.03f,0.55f}},8,1.f,0.95f),0,1.95f+h,0,0.9f,0.85f,0.7f,.6f,.1f);
 // Cheeks (parts 12-13): flattened ellipsoids proud of the head.
 place(ellipsoidMesh(0.10f,0.08f,0.05f,3,5),-0.26f,2.28f+h+headDip,0.46f,0.55f,0.12f,0.1f,.6f,0.f);
 place(ellipsoidMesh(0.10f,0.08f,0.05f,3,5),0.26f,2.28f+h+headDip,0.46f,0.55f,0.12f,0.1f,.6f,0.f);
 // Legs and feet (parts 14-15): one merged part per side (tapered
 // shin + shaped foot), standing on the floor while grounded and
 // dangling while airborne, like the Golden legs.
 Mesh leg=latheMesh({{0.02f,0.055f},{0.28f,0.04f},{0.52f,0.06f}},5);
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.10f,0.04f,0.16f,3,5),0.f,0.04f,0.06f,0));
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.05f,0.03f,0.08f,3,4),0.f,0.03f,0.17f,0));
 const float legY=std::max(0.f,h-0.22f);
 place(leg,-.32f,legY,.05f,0.35f,0.33f,0.35f,.5f,.6f);
 place(leg,.32f,legY,.05f,0.35f,0.33f,0.35f,.5f,.6f);
 // Escalation quartet (parts 16-19): the stage presentation.
 if(st==1) {
  // The Skeletal Oath: four bone shards in a broken ring.
  const float sx[4]={-0.95f,0.95f,-0.70f,0.70f}, sz[4]={0.55f,0.55f,-0.75f,-0.75f}, tilt[4]={0.30f,-0.30f,0.25f,-0.25f};
  for(int i=0;i<4;i++) {
   Mesh shard=rotateMeshZ(latheMesh({{0.f,0.07f},{0.25f,0.05f},{0.40f,0.f}},4),tilt[i]);
   place(shard,sx[i],0.03f,sz[i],0.9f,0.88f,0.8f,.6f,0.f);
  }
 } else if(st==2) {
  // The Armored Court: crossed sheath blades and pauldrons.
  for(int side=-1;side<=1;side+=2) {
   const float sg=static_cast<float>(side);
   Mesh blade=rotateMeshX(scaleMesh(latheMesh({{0.f,0.09f},{0.80f,0.07f},{1.50f,0.02f}},4),1.f,1.f,0.3f),-0.3f);
   blade=rotateMeshZ(blade,sg*0.6f);
   place(blade,sg*0.30f,1.30f+h,-0.50f,0.6f,0.62f,0.65f,.35f,.8f);
  }
  for(int side=-1;side<=1;side+=2) {
   const float sg=static_cast<float>(side);
   place(ellipsoidMesh(0.30f,0.18f,0.28f,4,6),sg*0.78f,1.78f+h,0.f,0.4f,0.42f,0.45f,.4f,.7f);
  }
 } else if(st==3) {
  // The Examiner: scales above and a trial ledger at the side.
  place(boxMesh(0.90f,0.05f,0.05f),0,2.95f+h,-0.30f,0.85f,0.65f,0.2f,.4f,.7f);
  place(cylinderMesh(0.25f,0.04f,8),-0.80f,2.65f+h,-0.30f,0.85f,0.65f,0.2f,.4f,.7f);
  place(cylinderMesh(0.25f,0.04f,8),0.80f,2.65f+h,-0.30f,0.85f,0.65f,0.2f,.4f,.7f);
  place(boxMesh(0.50f,0.06f,0.35f),-0.95f,1.00f+h,0.40f,0.9f,0.85f,0.7f,.85f,0.f);
 } else if(st==4) {
  // The City Inside the Armor: wall blocks rising behind.
  const float wx[4]={-1.20f,-0.40f,0.40f,1.20f}, wh[4]={1.20f,1.80f,2.40f,1.60f};
  for(int i=0;i<4;i++) place(boxMesh(0.30f,wh[i]/2,0.25f),wx[i],wh[i]/2+h,-0.95f,0.5f,0.48f,0.45f,.95f,0.f);
 } else {
  // The Unbroken Fifth: a gold crown and three verdict flames.
  Mesh crown=latheMesh({{0.f,0.30f},{0.15f,0.30f}},8);
  for(int i=-1;i<=1;i++) crown=mergeMeshes(crown,transformMesh(coneMesh(0.06f,0.25f,6),0.18f*static_cast<float>(i),0.27f,0.f,0));
  place(crown,0,2.72f+h+headDip,0.22f,0.9f,0.7f,0.15f,.35f,.8f);
  const float fx[3]={-0.95f,0.95f,0.f}, fz[3]={0.55f,0.55f,-0.85f}, ft[3]={0.30f,-0.30f,0.f};
  for(int i=0;i<3;i++) {
   Mesh flame=rotateMeshZ(featherMesh(0.50f,0.16f,0.05f,4),ft[i]);
   place(flame,fx[i],0.02f,fz[i],0.6f,0.1f,0.08f,.5f,.1f);
  }
 }
 applyHitFlash(m,hitFlash); return m;
}
} // namespace ramen
