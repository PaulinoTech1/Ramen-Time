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
inline Model buildPlayerModel(int i,const Player& p,int ticks,bool showHealth) {
 Model m;
 float r,g,b; playerColor(i,r,g,b);
 // Per-player secondary (apron) colours, distinct from the body colour
 // so the apron reads in grayscale as well as in colour: June pale
 // blue-white, Theo pale gold, Wren lavender, Sol pale green.
 static constexpr float secondary[4][3]={{.92f,.94f,.98f},{1.f,.85f,.6f},{.85f,.75f,1.f},{.8f,1.f,.85f}};
 const int k=std::clamp(i,0,3);
 const float sr=secondary[k][0], sg=secondary[k][1], sb=secondary[k][2];
 const float dim=p.connected?1.f:.35f; // a disconnected player is dimmed
 if(p.health<=0) {
  // Downed: a low body plus a white cross, arms outstretched.
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.5f,.2f,.25f),p.x,.2f,p.z,0),r*.4f,g*.4f,b*.4f});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.3f,.02f,.05f),p.x,.43f,p.z,0),1,1,1});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.05f,.02f,.3f),p.x,.43f,p.z,0),1,1,1});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.3f,.05f,.08f),p.x-.42f,.22f,p.z,0),r*.4f,g*.4f,b*.4f});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.3f,.05f,.08f),p.x+.42f,.22f,p.z,0),r*.4f,g*.4f,b*.4f});
  return m;
 }
 // Pose inputs. The walk swing and the bob share one driver, the
 // actorBob formula, so the cached GPU path can reproduce them from
 // actor.z (actor_pose.h tags 3-6 and the gfx.h shader snippet): the
 // swing is a uniform z offset per limb part, the bob a uniform y
 // offset per upper-body part. Dodge and charge are ActorKey inputs, so
 // the cache rebuilds on those poses. Facing rotates the body in the
 // build and, for the cached path, in the shader (tags 1,3-6).
 const bool moving=(p.vx!=0.f || p.vz!=0.f);
 const float bob=moving?0.03f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 const float swingLeg=4.f*bob; // +/-0.12
 const float swingArm=3.f*bob; // +/-0.09
 const bool dodging=p.dodgeTime>0;
 const float crouch=dodging?0.12f:0.f;
 const float lean=p.charging?0.05f:(dodging?0.08f:0.f); // local +z, toward facing
 const float flen=std::sqrt(p.facingX*p.facingX+p.facingZ*p.facingZ);
 const float rotY=flen>0.001f?std::atan2(p.facingX,p.facingZ):0.f;
 // Local-space placement: each part mesh is built at the player origin
 // (front +z), then one transformMesh rotates it by rotY about the
 // player centre and translates it to (p.x, p.z). HUD parts (health,
 // markers, status) skip the rotation so they stay readable.
 auto place=[&](const Mesh& mesh,float cr,float cg,float cb,bool rotate=true,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(mesh,p.x,0.f,p.z,rotate?rotY:0.f),cr,cg,cb,rough,metal,-1});
 };
 auto boxAt=[&](float x,float y,float z,float hx,float hy,float hz) {
  return transformMesh(boxMesh(hx,hy,hz),x,y,z,0);
 };
 // 0 torso: a tapered silhouette (narrow body, wider shoulder bar) in
 // the identity colour.
 place(mergeMeshes(boxAt(0,.76f-crouch+bob,lean,.135f,.22f,.13f),boxAt(0,.99f-crouch+bob,lean,.165f,.06f,.14f)),r*dim,g*dim,b*dim);
 // 1 head: a sphere, not a box, skin-toned.
 place(transformMesh(sphereMesh(.23f,6,8),0,1.30f-crouch+bob,lean,0),.85f,.72f,.56f);
 // 2,3 legs: one merged part per leg (thigh, shin, foot boxes). The
 // tick-driven swing is uniform across the part; only the pose offsets
 // (lunge) differ within it, so the shader tag reproduces the swing.
 const float legDrop=dodging?0.04f:0.f;
 auto leg=[&](float side,float swing,float lunge) {
  Mesh lm=boxAt(side*.09f,.48f-legDrop,swing+lunge,.055f,.14f,.065f); // thigh
  lm=mergeMeshes(lm,boxAt(side*.09f,.21f-legDrop,swing-lunge*.5f,.05f,.13f,.06f)); // shin
  lm=mergeMeshes(lm,boxAt(side*.09f,.04f,swing+lunge+.03f,.055f,.04f,.10f)); // foot
  return lm;
 };
 place(leg(-1.f,swingLeg,dodging?.08f:0.f),.1f,.13f,.18f); // left leg
 place(leg(1.f,-swingLeg,dodging?-.08f:0.f),.1f,.13f,.18f); // right leg
 // 4 the held egg, in front of the player along the facing direction.
 place(transformMesh(sphereMesh(.08f,4,6),p.facingX*.6f,.35f,p.facingZ*.6f,0),1,1,1,false);
 // 5,6 arms: one merged part per arm (upper arm, forearm boxes), posed
 // by state: at the sides idle and walking, raised while charging, out
 // to the sides while dodging. Each arm swings opposite its same-side leg.
 auto arm=[&](float side,float swing) {
  Mesh am;
  if(p.charging) {
   am=boxAt(side*.24f,1.02f-crouch+bob,swing+.08f,.045f,.13f,.05f); // upper, raised
   am=mergeMeshes(am,boxAt(side*.26f,1.22f-crouch+bob,swing+.12f,.04f,.12f,.045f)); // forearm, up
  } else if(dodging) {
   am=boxAt(side*.32f,.90f-crouch+bob,swing,.12f,.045f,.05f); // upper, out
   am=mergeMeshes(am,boxAt(side*.52f,.90f-crouch+bob,swing,.12f,.04f,.045f)); // forearm, out
  } else {
   am=boxAt(side*.20f,.90f-crouch+bob,swing,.045f,.13f,.05f); // upper, at side
   am=mergeMeshes(am,boxAt(side*.20f,.66f-crouch+bob,swing+.02f,.04f,.12f,.045f)); // forearm, down
  }
  return am;
 };
 place(arm(-1.f,-swingArm),r*dim,g*dim,b*dim); // left arm
 place(arm(1.f,swingArm),r*dim,g*dim,b*dim); // right arm
 // 7 apron: a front panel in the per-player secondary colour.
 place(boxAt(0,.78f-crouch+bob,.15f+lean,.12f,.17f,.015f),sr*dim,sg*dim,sb*dim);
 // 8 face: two dark eyes on the front of the head.
 place(mergeMeshes(boxAt(-.08f,1.36f-crouch+bob,.22f+lean,.02f,.025f,.01f),boxAt(.08f,1.36f-crouch+bob,.22f+lean,.02f,.025f,.01f)),.08f,.08f,.08f);
 // 9 headwear, per player: June blue headband, Theo orange cap, Wren
 // purple hair, Sol green bandana.
 Mesh hat;
 if(i==1) {
  hat=transformMesh(cylinderMesh(.20f,.08f,12),0,1.50f-crouch+bob,lean,0); // cap
  hat=mergeMeshes(hat,boxAt(0,1.47f-crouch+bob,.22f+lean,.10f,.01f,.07f)); // brim
 } else if(i==2) {
  hat=transformMesh(sphereMesh(.26f,6,8),0,1.44f-crouch+bob,-.08f+lean,0); // hair cap
 } else if(i==3) {
  hat=boxAt(0,1.46f-crouch+bob,lean,.18f,.04f,.16f); // bandana
  hat=mergeMeshes(hat,boxAt(0,1.44f-crouch+bob,-.20f+lean,.05f,.03f,.04f)); // knot
 } else {
  hat=boxAt(0,1.44f-crouch+bob,lean,.17f,.03f,.15f); // headband
 }
 place(hat,r*dim,g*dim,b*dim);
 // 10 back item, per player, for rear-view identity: June tasting
 // spoon, Theo towel, Wren notebook, Sol ladle.
 Mesh back;
 if(i==0) {
  back=transformMesh(cylinderMesh(.02f,.18f,6),0,.85f-crouch+bob,-.17f+lean,0); // spoon handle
  back=mergeMeshes(back,transformMesh(sphereMesh(.05f,4,6),0,.97f-crouch+bob,-.17f+lean,0)); // spoon bowl
  place(back,.75f,.76f,.78f,true,0.35f,0.8f);
 } else if(i==1) {
  place(boxAt(0,.88f-crouch+bob,-.16f+lean,.08f,.12f,.015f),.95f,.92f,.82f); // towel
 } else if(i==2) {
  place(boxAt(0,.88f-crouch+bob,-.16f+lean,.09f,.12f,.02f),.88f,.86f,.78f); // notebook
 } else {
  back=transformMesh(cylinderMesh(.025f,.20f,6),0,.84f-crouch+bob,-.17f+lean,0); // ladle handle
  back=mergeMeshes(back,transformMesh(sphereMesh(.06f,4,6),0,.97f-crouch+bob,-.17f+lean,0)); // ladle bowl
  place(back,.45f,.30f,.16f);
 }
 // Health bar: a dark backdrop plus the fill (red under 35 HP, green otherwise).
 // Shown only in boss fights; exploration and the opening hide it, so the
 // figure reads clean outside a fight.
 if(showHealth) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.38f,.035f,.05f),p.x,1.57f,p.z,0),.12f,.12f,.12f});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.38f*static_cast<float>(p.health)/100.f,.025f,.05f),p.x,1.58f,p.z+.01f,0),p.health<35?1.f:.3f,p.health<35?.3f:.9f,.3f});
 }
 // Number of white markers identifies each player independently of colour.
 for(int n=0;n<=i;n++) m.parts.push_back(ModelPart{transformMesh(boxMesh(.045f,.07f,.045f),p.x+(static_cast<float>(n)-static_cast<float>(i)/2)*.15f,1.85f,p.z,0),1,1,1});
 if(p.poisonDoses>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.12f*static_cast<float>(p.poisonDoses),.08f,.12f),p.x,2.4f,p.z,0),.3f,.9f,.2f}); // poison
 if(p.reviveTicks>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.4f*static_cast<float>(p.reviveTicks)/90.f,.035f,.06f),p.x,2.15f,p.z,0),.8f,1,.8f}); // revive progress
 if(p.charging) m.parts.push_back(ModelPart{transformMesh(boxMesh(.35f*p.chargeTime,.035f,.06f),p.x,2.15f,p.z,0),1,1,1}); // charge progress
 if(p.dodgeTime>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.2f,.3f,.2f),p.x-p.dodgeX*.5f,.5f,p.z-p.dodgeZ*.5f,0),r*.45f,g*.45f,b*.45f}); // dodge ghost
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
