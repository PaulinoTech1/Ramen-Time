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
#include "anime_kit.h"
#include "bosses/golden_chicken.h"
#include "mesh.h"
#include "procedural_textures.h"
namespace ramen {
// The twelve player identities, matching the renderer's colours
// and kPlayerIdentities exactly.
inline void playerColor(int i,float& r,float& g,float& b) {
 static constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 const int k=std::clamp(i,0,11);
 r=colors[k][0]; g=colors[k][1]; b=colors[k][2];
}
inline Model buildLegacyPlayerModel(int i,const Player& p,int ticks,bool showHealth) {
 Model m;
 float r,g,b; playerColor(i,r,g,b);
 // Per-player secondary (apron) colours, distinct from the body colour
 // so the apron reads in grayscale as well as in colour: June pale
 // blue-white, Theo pale gold, Wren lavender, Sol pale green.
 static constexpr float secondary[12][3]={{.92f,.94f,.98f},{1.f,.85f,.6f},{.85f,.75f,1.f},{.8f,1.f,.85f},{.968f,.968f,.952f},{.62f,.82f,.82f},{.96f,.66f,.68f},{.648f,.768f,.712f},{.848f,.944f,1.f},{.96f,.72f,.84f},{.82f,.752f,.68f},{.84f,.96f,.7f}}; // slots 4-11: primary mixed 60% toward white
 const int k=std::clamp(i,0,11);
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
 // purple hair, Sol green bandana. Slots 4-11 share the headband
 // fallback; distinct props are a Phase F art decision.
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
 // spoon, Theo towel, Wren notebook, Sol ladle. Slots 4-11 share
 // the ladle fallback; distinct props are a Phase F art decision.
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
// Anime Worcester figure layout (Stage B): slot 0 (June) uses the
// sculpted anime figure; the other slots keep the legacy builder
// until Stage F extends the figure system. This is the single
// source of truth for which slots use the 12-part anime layout:
// buildPlayerModel dispatches on it, and the render cache's tag
// layout (gfx.h via actorPartTag) reads it, so the two can never
// disagree about which model a slot draws.
inline bool usesAnimeFigure(int slot) { return slot==0; }
// June's anime figure (Stage B): the sculpted model from
// anime_kit.h, in the 12-part anime layout (0 torso, 1 head,
// 2 left leg, 3 right leg, 4 held egg, 5 left arm, 6 right arm,
// 7 apron, 8 face, 9 headband, 10 back item, 11 hair, then the
// health/marker/status parts exactly as the legacy builder
// appends them). Pose inputs use the legacy formulas verbatim
// (bob, swing, crouch, lean, lunge), so the shader pose tags
// reproduce the walk, dodge, and charge exactly, and the
// actor-pose equivalence test holds. The downed model is shared
// with the legacy builder (this builder is only called living).
// HUD part heights and counts are unchanged, so the health bar,
// markers, and status bars read exactly as before.
inline Model buildAnimePlayerModel(int i,const Player& p,int ticks,bool showHealth,FaceExpression expr) {
 Model m;
 float r,g,b; playerColor(i,r,g,b);
 static constexpr float secondary[12][3]={{.92f,.94f,.98f},{1.f,.85f,.6f},{.85f,.75f,1.f},{.8f,1.f,.85f},{.968f,.968f,.952f},{.62f,.82f,.82f},{.96f,.66f,.68f},{.648f,.768f,.712f},{.848f,.944f,1.f},{.96f,.72f,.84f},{.82f,.752f,.68f},{.84f,.96f,.7f}};
 const int k=std::clamp(i,0,11);
 const float sr=secondary[k][0], sg=secondary[k][1], sb=secondary[k][2];
 const float dim=p.connected?1.f:.35f;
 const bool moving=(p.vx!=0.f || p.vz!=0.f);
 const float bob=moving?0.03f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 const float swingLeg=4.f*bob;
 const float swingArm=3.f*bob;
 const bool dodging=p.dodgeTime>0;
 const float crouch=dodging?0.12f:0.f;
 const float lean=p.charging?0.05f:(dodging?0.08f:0.f);
 const float flen=std::sqrt(p.facingX*p.facingX+p.facingZ*p.facingZ);
 const float rotY=flen>0.001f?std::atan2(p.facingX,p.facingZ):0.f;
 auto place=[&](const Mesh& mesh,float cr,float cg,float cb,bool rotate=true,float rough=0.85f,float metal=0.f) {
  m.parts.push_back(ModelPart{transformMesh(mesh,p.x,0.f,p.z,rotate?rotY:0.f),cr,cg,cb,rough,metal,-1});
 };
 const float yOff=bob-crouch;
 // 0 torso: tapered lathe, identity colour, fabric material.
 place(transformMesh(animeTorsoMesh(),0.f,yOff,lean,0),r*dim,g*dim,b*dim,true,kAnimeFabricRough);
 // 1 head: shaped lathe + nose hint, skin material (not dimmed,
 // matching the legacy head).
 place(transformMesh(animeHeadMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ+lean,0),.85f,.72f,.56f,true,kAnimeSkinRough);
 // 2,3 legs: tapered lathes + shaped shoes. No bob/crouch (legs
 // stay grounded), only the dodge drop, as in the legacy builder.
 const float legDrop=dodging?0.04f:0.f;
 place(animeLegMesh(-1.f,swingLeg,dodging?.08f:0.f,legDrop),.1f,.13f,.18f);
 place(animeLegMesh(1.f,-swingLeg,dodging?-.08f:0.f,legDrop),.1f,.13f,.18f);
 // 4 the held egg, identical to the legacy builder.
 place(transformMesh(sphereMesh(.08f,4,6),p.facingX*.6f,.35f,p.facingZ*.6f,0),1,1,1,false);
 // 5,6 arms: tapered lathes + mitten hands, posed by state.
 place(animeArmMesh(-1.f,-swingArm,yOff,lean,p.charging,dodging),r*dim,g*dim,b*dim,true,kAnimeFabricRough);
 place(animeArmMesh(1.f,swingArm,yOff,lean,p.charging,dodging),r*dim,g*dim,b*dim,true,kAnimeFabricRough);
 // 7 apron: flared panel + bowl relief + waist tie, secondary colour.
 place(transformMesh(animeApronMesh(),0.f,yOff,lean,0),sr*dim,sg*dim,sb*dim,true,kAnimeFabricRough);
 // 8 face: eyes, brows, mouth for the current expression, dark.
 place(transformMesh(faceMesh(expr),0.f,kAnimeHeadY+yOff,kAnimeHeadZ+lean,0),.08f,.08f,.08f);
 // 9 headband: band + knot + tails, identity colour.
 place(transformMesh(animeHeadbandMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ+lean,0),r*dim,g*dim,b*dim,true,kAnimeFabricRough);
 // 10 back item: the tasting spoon, metal material.
 place(transformMesh(animeSpoonMesh(),0.f,yOff,lean,0),.75f,.76f,.78f,true,kAnimeMetalRough,kAnimeMetalMetal);
 // 11 hair: sectioned masses (bangs, sides, back, crown). Dimmed
 // like the headwear it sits beside, so a disconnected June reads
 // the same way the legacy figure does.
 place(transformMesh(animeHairMesh(),0.f,kAnimeHeadY+yOff,kAnimeHeadZ+lean,0),kJuneHairR[0]*dim,kJuneHairR[1]*dim,kJuneHairR[2]*dim,true,kAnimeHairRough);
 if(showHealth) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.38f,.035f,.05f),p.x,1.57f,p.z,0),.12f,.12f,.12f});
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.38f*static_cast<float>(p.health)/100.f,.025f,.05f),p.x,1.58f,p.z+.01f,0),p.health<35?1.f:.3f,p.health<35?.3f:.9f,.3f});
 }
 for(int n=0;n<=i;n++) m.parts.push_back(ModelPart{transformMesh(boxMesh(.045f,.07f,.045f),p.x+(static_cast<float>(n)-static_cast<float>(i)/2)*.15f,1.85f,p.z,0),1,1,1});
 if(p.poisonDoses>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.12f*static_cast<float>(p.poisonDoses),.08f,.12f),p.x,2.4f,p.z,0),.3f,.9f,.2f});
 if(p.reviveTicks>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.4f*static_cast<float>(p.reviveTicks)/90.f,.035f,.06f),p.x,2.15f,p.z,0),.8f,1,.8f});
 if(p.charging) m.parts.push_back(ModelPart{transformMesh(boxMesh(.35f*p.chargeTime,.035f,.06f),p.x,2.15f,p.z,0),1,1,1});
 if(p.dodgeTime>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.2f,.3f,.2f),p.x-p.dodgeX*.5f,.5f,p.z-p.dodgeZ*.5f,0),r*.45f,g*.45f,b*.45f});
 return m;
}
// The player model dispatcher. Living anime-figure slots build the
// sculpted model; a failed validation falls back to the legacy
// builder, so June can never render blank or crash the frame on a
// bad mesh. Every other slot, and every downed player, uses the
// legacy builder unchanged. bossDefeated is the victory flag from
// the draw call site: it selects the Happy expression and enters
// ActorKey through the same derivation, so the cache rebuilds on
// victory.
inline Model buildPlayerModel(int i,const Player& p,int ticks,bool showHealth,bool bossDefeated=false) {
 if(p.health>0 && usesAnimeFigure(i)) {
  Model m=buildAnimePlayerModel(i,p,ticks,showHealth,playerExpression(p,showHealth,bossDefeated));
  if(animeFigureValid(m)) return m;
 }
 return buildLegacyPlayerModel(i,p,ticks,showHealth);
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
// Golden Chicken part budget (model transformation milestone, 2026-11-12):
// the regional builders carry 28/24; the Golden model stays at or under 28
// in every phase/state combination. Worst case: phase 2 (23 parts) + the
// enrage hackle (1) + self-stun stars (3) = 27.
inline constexpr int kGoldenChickenPartBudget=28;
// The Golden Chicken model: one builder for the opening fight (the
// native.cpp fight branch) and the graphics probe. A pure function of
// (boss, targetHealth, ticks, hitFlash): no mutation, no save state,
// deterministic for the same inputs. Facing reads boss.directionX/
// directionZ (set by startTelegraph and the telegraph tracking in
// golden_chicken.h); a degenerate direction falls back to +z, never NaN.
// Enrage reads boss.enraged (maintained by the Arena). hitFlash is
// draw-layer transient state (0..1, computed by the native.cpp call site
// from targetHealth drops); the probe call site leaves it at the default 0.
// Model transformation milestone (2026-11-12): per-phase silhouettes (G1),
// facing/legs/enrage/hit-flash (G3), per-part materials (G4). The 3D health
// bar is untouched (G5 is a separate milestone).
inline Model buildChickenModel(const GoldenChicken& boss,int targetHealth,int ticks,float hitFlash=0.f) {
 Model m;
 const float x=boss.x, z=boss.z, h=boss.height;
 const bool phoenix=boss.phase==2, polt=boss.phase==3;
 // Facing: yaw from the boss direction, +z when the direction is degenerate.
 float dx=boss.directionX, dz=boss.directionZ;
 if(!std::isfinite(dx) || !std::isfinite(dz)) { dx=0.f; dz=1.f; }
 const float dLen=std::sqrt(dx*dx+dz*dz);
 if(dLen<1e-4f) { dx=0.f; dz=1.f; } else { dx/=dLen; dz/=dLen; }
 const float yaw=std::atan2(dx,dz), c=std::cos(yaw), s=std::sin(yaw);
 // Hit flash: sanitized to [0,1]; NaN or out-of-range input reads as no flash.
 if(!std::isfinite(hitFlash)) hitFlash=0.f;
 hitFlash=std::clamp(hitFlash,0.f,1.f);
 // Place a part from model-local offsets (forward is +z): rotate the offset
 // about the boss centre by the facing yaw and rotate the mesh to match.
 // At yaw 0 (direction +z) this reproduces the pre-milestone positions.
 auto place=[&](const Mesh& mesh,float lx,float y,float lz,float r,float g,float b,float rough,float metal,int slot) {
  m.parts.push_back(ModelPart{transformMesh(mesh,x+lx*c+lz*s,y,z-lx*s+lz*c,yaw),r,g,b,rough,metal,slot});
 };
 // Flash mixes a part colour toward white; the eyes, flames, stars,
 // enrage hackle, and health bar keep their colours so the flash reads
 // against them.
 auto flash=[&](float v) { return std::min(1.f,v+hitFlash*(1.f-v)*.8f); };
 float r,g,bl; chickenBodyColor(boss,r,g,bl);
 float hr,hg,hb; chickenHeadColor(boss,hr,hg,hb);
 if(boss.enraged) { r*=.8f; g*=.8f; bl*=.8f; } // enrage darkens the body
 // Per-phase silhouette parameters (G1): the phases differ in geometry,
 // not only colour. Phase 1 keeps the original dimensions exactly.
 const float bodyR=polt?.82f:phoenix?.62f:.72f;
 const float headR=polt?.42f:phoenix?.33f:.37f;
 const float headY=polt||phoenix?1.95f:2.f, headZ=polt?.28f:phoenix?.18f:.2f;
 // The wind-up pose while telegraphing: the wings raise and the head dips.
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float headDip=boss.state==BossState::Telegraph?-0.15f:0.f;
 // Phoenix flames: six dark boxes orbiting the body. Absolute placement
 // (the orbit is symmetric, so facing does not move them); low roughness
 // so they catch a specular read. True emissive needs the shader path in
 // docs/design/aaa-lighting-design.md section 4.2 (a follow-up, not this
 // milestone: no shader rewrite here).
 if(phoenix) for(int f=0;f<6;f++) {
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.14f,.32f,.14f),x+GoldenChicken::flameX(f,ticks),1.1f+.35f*std::sin(static_cast<float>(ticks%40)*.157f+static_cast<float>(f)),z+GoldenChicken::flameZ(f,ticks),0),.05f,.02f,.06f,.3f,.2f,-1});
 }
 // Body (a sphere, not a box) and head.
 place(sphereMesh(bodyR,8,12),0,1+h,0,flash(r),flash(g),flash(bl),polt?.5f:phoenix?.55f:.35f,polt?.15f:phoenix?.25f:.8f,phoenix||polt?-1:static_cast<int>(AtlasTile::Metal));
 place(sphereMesh(headR,6,8),0,headY+h+headDip,headZ,flash(hr),flash(hg),flash(hb),.5f,polt?.1f:.3f,-1);
 // Beak, eyes, crest, tail. The beak lengthens in phase 2 and broadens in
 // phase 3; the eyes redden when enraged.
 const float beakW=polt?.26f:phoenix?.16f:.2f, beakH=polt?.15f:phoenix?.11f:.13f, beakD=polt?.3f:phoenix?.38f:.3f;
 place(boxMesh(beakW,beakH,beakD),0,(polt||phoenix?1.85f:1.9f)+h,polt?.8f:phoenix?.78f:.75f,flash(1.f),flash(.32f),flash(.1f),.35f,.1f,-1);
 const float eyeX=polt?.28f:phoenix?.21f:.24f, eyeY=polt?2.14f:phoenix?2.12f:2.18f, eyeZ=polt?.62f:phoenix?.52f:.57f;
 const float eyeS=polt?.08f:.065f;
 const float er=boss.enraged?1.f:.03f, eg=boss.enraged?.15f:.03f, eb=boss.enraged?.1f:.03f;
 place(boxMesh(eyeS,.075f,.06f),-eyeX,eyeY+h,eyeZ,er,eg,eb,.25f,0.f,-1);
 place(boxMesh(eyeS,.075f,.06f),eyeX,eyeY+h,eyeZ,er,eg,eb,.25f,0.f,-1);
 // Crest: one cone in phase 1 (unchanged), a swept triple crest in phase 2,
 // a broad double crest in phase 3. Merged meshes keep it one part.
 Mesh crest;
 if(phoenix) {
  crest=transformMesh(coneMesh(.09f,.36f,8),0,.02f,-.12f,0);
  crest=mergeMeshes(crest,transformMesh(coneMesh(.07f,.28f,8),-.12f,-.02f,.02f,0));
  crest=mergeMeshes(crest,transformMesh(coneMesh(.07f,.28f,8),.12f,-.02f,.02f,0));
 } else if(polt) {
  crest=transformMesh(coneMesh(.13f,.3f,8),-.09f,0,0,0);
  crest=mergeMeshes(crest,transformMesh(coneMesh(.13f,.3f,8),.09f,0,0,0));
 } else crest=coneMesh(.1f,.32f,8);
 place(crest,0,2.55f+h,.2f,flash(.8f),flash(.1f),flash(.07f),.5f,.2f,-1);
 // Tail: the phase-1 bar is unchanged; phase 2 trails a rising stepped
 // plume; phase 3 fans three boxes. Merged meshes keep it one part.
 Mesh tail;
 if(phoenix) {
  tail=transformMesh(boxMesh(.5f,.06f,.5f),0,.1f,-.5f,0);
  tail=mergeMeshes(tail,transformMesh(boxMesh(.4f,.06f,.4f),0,.35f,-.9f,0));
  tail=mergeMeshes(tail,transformMesh(boxMesh(.3f,.06f,.3f),0,.6f,-1.25f,0));
 } else if(polt) {
  tail=transformMesh(boxMesh(.5f,.07f,.5f),0,0,-.4f,0);
  tail=mergeMeshes(tail,transformMesh(boxMesh(.4f,.07f,.4f),-.35f,0,-.35f,.5f));
  tail=mergeMeshes(tail,transformMesh(boxMesh(.4f,.07f,.4f),.35f,0,-.35f,-.5f));
 } else tail=boxMesh(1.f,.08f,.08f);
 place(tail,0,3+h,0,flash(.15f),flash(.12f),flash(.1f),.6f,.1f,-1);
 // Wings: the flap is a sine on the tick (Poltriumph does not flap).
 // Phase 2 wings are larger and held higher; phase 3 wings are small.
 const float flap=polt?0.f:std::sin(static_cast<float>(ticks%120)*.55f)*(h>.1f?.4f:.05f);
 const float wingY=polt?1.5f:phoenix?1.3f:1.2f;
 const float inW=polt?.18f:phoenix?.26f:.22f, inD=polt?.4f:phoenix?.6f:.5f, inX=polt?.8f:phoenix?.9f:.85f;
 const float outW=polt?.24f:phoenix?.36f:.3f, outD=polt?.32f:phoenix?.5f:.4f, outX=polt?1.05f:phoenix?1.4f:1.25f;
 const float wingRough=polt?.6f:phoenix?.5f:.55f, wingMetal=polt?.1f:phoenix?.3f:.15f;
 place(boxMesh(inW,.12f,inD),-inX,wingY+h+windup,0,flash(polt?.2f:.65f),flash(polt?.6f:.38f),flash(polt?.12f:.07f),wingRough,wingMetal,-1);
 place(boxMesh(inW,.12f,inD),inX,wingY+h+windup,0,flash(polt?.2f:.65f),flash(polt?.6f:.38f),flash(polt?.12f:.07f),wingRough,wingMetal,-1);
 place(boxMesh(outW,.1f,outD),-outX,wingY+h+flap+windup,0,flash(polt?.32f:.95f),flash(polt?.78f:.68f),flash(polt?.18f:.2f),wingRough,wingMetal,-1);
 place(boxMesh(outW,.1f,outD),outX,wingY+h+flap+windup,0,flash(polt?.32f:.95f),flash(polt?.78f:.68f),flash(polt?.18f:.2f),wingRough,wingMetal,-1);
 // A printed collar and cheeks, so the chicken belongs to the same mascot family as the cooks.
 const float collarS=polt?.48f:phoenix?.38f:.42f;
 place(boxMesh(collarS,.06f,collarS),0,(polt||phoenix?1.5f:1.55f)+h,0,flash(.96f),flash(.9f),flash(.72f),.8f,0.f,-1);
 const float cheekX=polt?.26f:phoenix?.2f:.22f, cheekY=polt||phoenix?1.8f:1.85f, cheekZ=polt?.32f:phoenix?.25f:.28f;
 place(sphereMesh(.07f,4,5),-cheekX,cheekY+h,cheekZ,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 place(sphereMesh(.07f,4,5),cheekX,cheekY+h,cheekZ,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 // Legs and feet: one merged part per side (shin + foot). The assembly
 // stands on the floor while grounded and dangles from the body while
 // airborne; the top always tucks into the body sphere.
 Mesh leg=transformMesh(boxMesh(.045f,.25f,.045f),0,.25f,0,0);
 leg=mergeMeshes(leg,transformMesh(boxMesh(.09f,.03f,.13f),0,.03f,.05f,0));
 const float legY=std::max(0.f,h-.22f);
 place(leg,-.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 place(leg,.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 // Enrage hackle: a raised ember ridge along the back, only while enraged.
 if(boss.enraged) place(boxMesh(.12f,.11f,.3f),0,1+h+bodyR+.08f,-.45f,.7f,.12f,.06f,.5f,.2f,-1);
 // Self-stunned stars: three yellow boxes orbiting above the head.
 if(boss.selfStunned) for(int s=0;s<3;s++) {
  const float a=static_cast<float>(ticks%90)*.07f+static_cast<float>(s)*2.09f;
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.1f,.1f,.1f),x+std::cos(a)*.5f,3.3f,z+std::sin(a)*.5f,0),1,1,.3f,.4f,0.f,-1});
 }
 // Health bar above the tail (width scales with targetHealth/600).
 m.parts.push_back(ModelPart{transformMesh(boxMesh(static_cast<float>(targetHealth)/600.f,.09f,.09f),x,3.01f+h,z+.02f,0),.9f,.17f,.12f});
 return m;
}
} // namespace ramen
