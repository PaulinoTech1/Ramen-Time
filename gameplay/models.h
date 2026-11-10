// Player and Golden Chicken models (Cinematic Combat and Visual
// Overhaul, M7-M8, Sections 21-24). The models are built from the M6
// mesh primitives (box, sphere, cone) in world space, so the renderer
// draws them with drawModel. They reproduce the current box() visuals
// part for part (same positions, sizes, and colours), plus the M7/M8
// additions: a spherical head (not a box), a walk bob, a wind-up pose
// while the chicken telegraphs, and a cone crest. The ground telegraph
// rings, the health bars' backdrop, and the farewell chicken stay as
// box() calls in native.cpp (they are markers and post-fight animation,
// not the entity model).
#pragma once
#include <algorithm>
#include <cmath>
#include "arena.h"
#include "bosses/golden_chicken.h"
#include "mesh.h"
namespace ramen {
// The four player identities (June blue, Theo orange, Wren purple, Sol
// green), matching the renderer's colours.
inline void playerColor(int i,float& r,float& g,float& b) {
 static constexpr float colors[4][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f}};
 const int k=std::clamp(i,0,3);
 r=colors[k][0]; g=colors[k][1]; b=colors[k][2];
}
inline Model buildPlayerModel(int i,const Player& p,int ticks) {
 Model m;
 float r,g,b; playerColor(i,r,g,b);
 const float dim=p.connected?1.f:.35f; // a disconnected player is dimmed
 if(p.health<=0) {
  // Downed: a low body plus a white cross.
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.5f,.2f,.25f),p.x,.2f,p.z,0),r*.4f,g*.4f,b*.4f});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.3f,.02f,.05f),p.x,.43f,p.z,0),1,1,1});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.05f,.02f,.3f),p.x,.43f,p.z,0),1,1,1});
  return m;
 }
 // Walk bob: a small vertical offset while the player is moving.
 // Parts 0 and 1 bob. Part 4 is the egg and is placed by facing. Later
 // parts are the printed costume and stay in that order.
 const float bob=(p.vx!=0.f || p.vz!=0.f)?0.03f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.30f,.42f,.26f),p.x,.62f+bob,p.z,0),r*dim,g*dim,b*dim}); // jacket
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(.24f,6,8),p.x,1.22f+bob,p.z,0),.93f,.78f,.62f}); // head
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.11f,.12f,.16f),p.x-.16f,.14f,p.z,0),.16f,.12f,.1f}); // left shoe
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.11f,.12f,.16f),p.x+.16f,.14f,p.z,0),.16f,.12f,.1f}); // right shoe
 // The held egg, in front of the player along the facing direction.
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(.09f,4,6),p.x+p.facingX*.6f,.48f,p.z+p.facingZ*.6f,0),.98f,.93f,.78f});
 if(p.poisonDoses>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.12f*static_cast<float>(p.poisonDoses),.08f,.12f),p.x,2.4f,p.z,0),.3f,.9f,.2f}); // poison
 if(p.reviveTicks>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.4f*static_cast<float>(p.reviveTicks)/90.f,.035f,.06f),p.x,2.15f,p.z,0),.8f,1,.8f}); // revive progress
 if(p.charging) m.parts.push_back(ModelPart{transformMesh(boxMesh(.35f*p.chargeTime,.035f,.06f),p.x,2.15f,p.z,0),1,1,1}); // charge progress
 if(p.dodgeTime>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.2f,.3f,.2f),p.x-p.dodgeX*.5f,.5f,p.z-p.dodgeZ*.5f,0),r*.45f,g*.45f,b*.45f}); // dodge ghost
 // Health bar: a dark backdrop plus the fill (red under 35 HP, green otherwise).
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.38f,.035f,.05f),p.x,1.57f,p.z,0),.12f,.12f,.12f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.38f*static_cast<float>(p.health)/100.f,.025f,.05f),p.x,1.58f,p.z+.01f,0),p.health<35?1.f:.3f,p.health<35?.3f:.9f,.3f});
 // Number of white markers identifies each player independently of colour.
 for(int n=0;n<=i;n++) m.parts.push_back(ModelPart{transformMesh(boxMesh(.045f,.07f,.045f),p.x+(static_cast<float>(n)-static_cast<float>(i)/2)*.15f,1.72f,p.z,0),1,1,1});
 // Printed costume. Same recipe, a different hat, so the four cooks read apart from above.
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.2f,.22f,.04f),p.x,.5f,p.z+.16f,0),.96f,.93f,.84f}); // apron
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.07f,.16f,.08f),p.x-.32f,.62f,p.z,0),r*dim,g*dim,b*dim});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.07f,.16f,.08f),p.x+.32f,.62f,p.z,0),r*dim,g*dim,b*dim});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.035f,.04f,.03f),p.x-.08f,1.28f,p.z+.18f,0),.12f,.08f,.07f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.035f,.04f,.03f),p.x+.08f,1.28f,p.z+.18f,0),.12f,.08f,.07f});
 if(i==0) m.parts.push_back(ModelPart{transformMesh(cylinderMesh(.12f,.28f,8),p.x,1.62f,p.z,0),.96f,.94f,.9f}); // June: toque
 else if(i==1) m.parts.push_back(ModelPart{transformMesh(boxMesh(.22f,.05f,.18f),p.x,1.48f,p.z,0),.85f,.22f,.1f}); // Theo: flat cap
 else if(i==2) {
  m.parts.push_back(ModelPart{transformMesh(sphereMesh(.09f,4,6),p.x-.18f,1.42f,p.z,0),.35f,.16f,.42f}); // Wren: buns
  m.parts.push_back(ModelPart{transformMesh(sphereMesh(.09f,4,6),p.x+.18f,1.42f,p.z,0),.35f,.16f,.42f});
 } else m.parts.push_back(ModelPart{transformMesh(boxMesh(.22f,.06f,.16f),p.x,1.46f,p.z,0),.18f,.42f,.24f}); // Sol: bowl cut
 return m;
}
// Phase colours for the Golden Chicken: golden (phase 1), Phoenix black
// flames (phase 2), Poltriumph green (phase 3).
inline void chickenBodyColor(const GoldenChicken& boss,float& r,float& g,float& bl) {
 const bool phoenix=boss.phase==2, polt=boss.phase==3;
 r=polt?.3f:phoenix?.35f:.85f; g=polt?.75f:phoenix?.18f:.56f; bl=polt?.2f:phoenix?.08f:.12f;
}
inline void chickenHeadColor(const GoldenChicken& boss,float& r,float& g,float& bl) {
 const bool polt=boss.phase==3;
 r=polt?.25f:1.f; g=polt?.8f:.78f; bl=polt?.16f:.23f;
}
inline Model buildChickenModel(const GoldenChicken& boss,int targetHealth,int ticks) {
 Model m;
 const float x=boss.x, z=boss.z, h=boss.height;
 const bool phoenix=boss.phase==2, polt=boss.phase==3;
 float r,g,bl; chickenBodyColor(boss,r,g,bl);
 float hr,hg,hb; chickenHeadColor(boss,hr,hg,hb);
 // The wind-up pose while telegraphing: the wings raise and the head dips.
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float headDip=boss.state==BossState::Telegraph?-0.15f:0.f;
 // Phoenix flames: six dark boxes orbiting the body.
 if(phoenix) for(int f=0;f<6;f++) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.14f,.32f,.14f),x+GoldenChicken::flameX(f,ticks),1.1f+.35f*std::sin(static_cast<float>(ticks%40)*.157f+static_cast<float>(f)),z+GoldenChicken::flameZ(f,ticks),0),.05f,.02f,.06f});
 }
 // Body (a sphere, not a box) and head.
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(.72f,8,12),x,1+h,z,0),r,g,bl});
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(.37f,6,8),x,2+h+headDip,z+.2f,0),hr,hg,hb});
 // Beak, eyes, crest (a cone), tail.
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.2f,.13f,.3f),x,1.9f+h,z+.75f,0),1,.32f,.1f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.065f,.075f,.06f),x-.24f,2.18f+h,z+.57f,0),.03f,.03f,.03f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.065f,.075f,.06f),x+.24f,2.18f+h,z+.57f,0),.03f,.03f,.03f});
 m.parts.push_back(ModelPart{transformMesh(coneMesh(.1f,.32f,8),x,2.55f+h,z+.2f,0),.8f,.1f,.07f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(1.f,.08f,.08f),x,3+h,z,0),.15f,.12f,.1f});
 // Wings: the flap is a sine on the tick (Poltriumph does not flap).
 const float flap=polt?0.f:std::sin(static_cast<float>(ticks%120)*.55f)*(h>.1f?.4f:.05f);
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.22f,.12f,.5f),x-.85f,1.2f+h+windup,z,0),polt?.2f:.65f,polt?.6f:.38f,polt?.12f:.07f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.22f,.12f,.5f),x+.85f,1.2f+h+windup,z,0),polt?.2f:.65f,polt?.6f:.38f,polt?.12f:.07f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.3f,.1f,.4f),x-1.25f,1.2f+h+flap+windup,z,0),polt?.32f:.95f,polt?.78f:.68f,polt?.18f:.2f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.3f,.1f,.4f),x+1.25f,1.2f+h+flap+windup,z,0),polt?.32f:.95f,polt?.78f:.68f,polt?.18f:.2f});
 // A printed collar and cheeks, so the chicken belongs to the same mascot family as the cooks.
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.42f,.06f,.42f),x,1.55f+h,z,0),.96f,.9f,.72f});
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(.07f,4,5),x-.22f,1.85f+h,z+.28f,0),.95f,.45f,.38f});
 m.parts.push_back(ModelPart{transformMesh(sphereMesh(.07f,4,5),x+.22f,1.85f+h,z+.28f,0),.95f,.45f,.38f});
 // Self-stunned stars: three yellow boxes orbiting above the head.
 if(boss.selfStunned) for(int s=0;s<3;s++) {
  const float a=static_cast<float>(ticks%90)*.07f+static_cast<float>(s)*2.09f;
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.1f,.1f,.1f),x+std::cos(a)*.5f,3.3f,z+std::sin(a)*.5f,0),1,1,.3f});
 }
 // Health bar above the tail (width scales with targetHealth/600).
 m.parts.push_back(ModelPart{transformMesh(boxMesh(static_cast<float>(targetHealth)/600.f,.09f,.09f),x,3.01f+h,z+.02f,0),.9f,.17f,.12f});
 return m;
}
} // namespace ramen
