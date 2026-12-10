// Player and Golden Chicken models (Cinematic Combat and Visual
// Overhaul, M7-M8, Sections 21-24). The models are built from the M6
// mesh primitives (box, sphere, cone) in world space, so the renderer
// draws them with drawModel. They reproduce the current box() visuals
// part for part (same positions, sizes, and colours), plus the M7/M8
// additions: a spherical head (not a box), a walk bob, a wind-up pose
// while the chicken telegraphs, and a cone crest. The ground telegraph
// rings and the health bars' backdrop stay as box() calls in native.cpp
// (they are markers, not the entity model). The farewell chicken is
// the fight model itself, whitened and walking off
// (buildFarewellChickenModel, G6).
#pragma once
#include <algorithm>
#include <cmath>
#include "arena.h"
#include "anime_kit.h"
#include "bosses/golden_chicken.h"
#include "character_profiles.h"
#include "mesh.h"
#include "player_number.h"
#include "procedural_textures.h"
namespace ramen {
// The twelve player identities, matching the renderer's colours
// and kPlayerIdentities exactly.
inline void playerColor(int i,float& r,float& g,float& b) {
 static constexpr float colors[12][3]={{.2f,.68f,.95f},{1,.52f,.18f},{.7f,.4f,.9f},{.3f,.82f,.5f},{.92f,.92f,.88f},{.05f,.55f,.55f},{.9f,.15f,.2f},{.12f,.42f,.28f},{.62f,.86f,1.f},{.9f,.3f,.6f},{.55f,.38f,.2f},{.6f,.9f,.25f}};
 const int k=std::clamp(i,0,11);
 r=colors[k][0]; g=colors[k][1]; b=colors[k][2];
}
// Per-template hair colours (Stage F art data, recorded here like
// the secondary apron colours: the templates carry no hair datum).
// June's entry matches kJuneHairR exactly.
inline void animeHairColor(int i,float& r,float& g,float& b) {
 static constexpr float colors[12][3]={{.28f,.18f,.12f},{.12f,.11f,.12f},{.35f,.22f,.55f},{.75f,.60f,.30f},{.45f,.20f,.12f},{.55f,.56f,.58f},{.80f,.30f,.12f},{.06f,.06f,.08f},{.85f,.82f,.72f},{.42f,.26f,.14f},{.68f,.66f,.64f},{.25f,.32f,.15f}};
 const int k=std::clamp(i,0,11);
 r=colors[k][0]; g=colors[k][1]; b=colors[k][2];
}
// Per-template back-item colours and materials (Stage F art data).
// Slots 0-3 keep the legacy back-item colours exactly; the anime
// material families supply the roughness/metalness.
inline void animeBackItemLook(int i,float& r,float& g,float& b,float& rough,float& metal) {
 static constexpr float looks[12][5]={
  {.75f,.76f,.78f,kAnimeMetalRough,kAnimeMetalMetal}, // June spoon, metal
  {.95f,.92f,.82f,kAnimeFabricRough,0.f}, // Theo towel
  {.88f,.86f,.78f,kAnimeFabricRough,0.f}, // Wren notebook
  {.45f,.30f,.16f,0.85f,0.f}, // Sol ladle
  {.85f,.65f,.25f,kAnimeMetalRough,kAnimeMetalMetal}, // Noor lantern, brass
  {.75f,.76f,.78f,kAnimeMetalRough,kAnimeMetalMetal}, // Pax thermometer, steel
  {.85f,.25f,.12f,kAnimeFabricRough,0.f}, // Ember fan
  {.55f,.40f,.25f,kAnimeFabricRough,0.f}, // Nori clipboard
  {.80f,.62f,.25f,kAnimeMetalRough,kAnimeMetalMetal}, // Ciel spyglass, brass
  {.92f,.88f,.75f,kAnimeFabricRough,0.f}, // Lou star board
  {.62f,.45f,.25f,kAnimeFabricRough,0.f}, // Inez basket
  {.30f,.18f,.12f,0.85f,0.f}}; // Reed case
 const int k=std::clamp(i,0,11);
 r=looks[k][0]; g=looks[k][1]; b=looks[k][2]; rough=looks[k][3]; metal=looks[k][4];
}
// Guard shield ring (play-test 2026-11-16): while Guard is held, a
// bright cyan ring circles the player at waist height. It is round,
// so it needs no facing rotation and stays a tag-0 status part on the
// cached path. Both player builders append it after the other status
// parts, so no tagged part index shifts.
inline constexpr float kGuardRingR=.36f,kGuardRingG=.86f,kGuardRingB=1.f;
inline Mesh guardRingMesh(float x,float z) {
 Mesh ring=rotateMeshX(arcStripMesh(0.f,0.f,0.f,.52f,.52f,0.f,6.2831853f,20,.07f,.04f),1.5707963f); // flat, around the body
 return transformMesh(ring,x,.62f,z,0);
}
// Player health bar (graphics batch G1): dark backdrop, fill, a white
// threshold tick, and a white diamond marker at low health. The fill
// is centred with half-width 0.38 * health / 100 (boxMesh takes
// half-extents), so its right edge sits at x + 0.38 * health / 100;
// the tick stands at the 35 HP edge (x + 0.133) and rises past the
// backdrop top and bottom, so "below the tick" reads by position
// alone. The fill stands proud of the backdrop top and front faces:
// a coplanar fill top z-fights the backdrop and disappears on
// device. Under 35 HP an octahedron diamond sits above the bar's
// right end, clear of the backdrop silhouette: shape carries the
// low-health state, the red fill stays redundant. Both player
// builders append through this one helper so the bar can never drift
// between them. Parts: backdrop, fill, tick, then the diamond only
// when health < 35.
inline constexpr float kPlayerHealthLowThreshold=35.f;
// Fight readability depth 2 (2026-12-10): the fill fraction is
// health/maxHealth. It read health/100 while build maxHealth runs
// past 100 (Vitality, bowl, synergy), so a 140 HP player drew a fill
// 1.4x the track and 70/140 read as 70% full. maxHealth defaults to
// the 100 baseline for callers with no build (exploration figures).
inline float playerHealthFraction(int health,int maxHealth) {
 const int max=maxHealth>0?maxHealth:100;
 return std::clamp(static_cast<float>(health)/static_cast<float>(max),0.f,1.f);
}
inline void appendPlayerHealthBar(Model& m,float x,float z,float barY,int health,bool residentBars=false,int maxHealth=100) {
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.38f,.035f,.05f),x,barY,z,0),.12f,.12f,.12f});
 // Resident builds carry the fill at full width under pose tag 17;
 // the vertex shader scales x by the health fraction per frame, so
 // an HP change no longer rebuilds the cached model.
 ModelPart fill{transformMesh(boxMesh(residentBars?.38f:.38f*playerHealthFraction(health,maxHealth),.03f,.05f),x,barY+.02f,z+.02f,0),health<35?1.f:.3f,health<35?.3f:.9f,.3f};
 if(residentBars) fill.poseTag=17;
 m.parts.push_back(fill);
 // Fight readability depth 3: the threshold tick stands at the 35 HP
 // fill edge under the depth-2 fraction, x + .38 * 35/maxHealth. It
 // stayed at the old health/100 edge (x + .133), so a 140-max player
 // crossed the tick at 49 HP while the diamond waits for 35: position
 // lied. Baseline max 100 keeps x + .133 exactly.
 const float tickX=.38f*playerHealthFraction(static_cast<int>(kPlayerHealthLowThreshold),maxHealth);
 m.parts.push_back(ModelPart{transformMesh(boxMesh(.012f,.055f,.05f),x+tickX,barY+.015f,z+.03f,0),1.f,1.f,1.f});
 if(static_cast<float>(health)<kPlayerHealthLowThreshold)
  m.parts.push_back(ModelPart{transformMesh(sphereMesh(.07f,2,4),x+.34f,barY+.07f,z+.03f,0),1.f,1.f,1.f});
}
// Charge and revive progress bars (device finding 2026-12-01: the charge fill did not read
// separably on glass). A fill with no track carries no full-scale reference, so the fraction
// cannot be read; the health bar above reads because its dark backdrop is the track. These
// bars take the same shape: a dark backdrop at the full width, the fill proud of its front
// face (the G1 z-fight lesson), centred so the resident shader's pos.x scaling matches the
// per-frame build exactly. Both player builders append through this one helper.
// Accessibility sweep 2 (2026-12-09): the two bars stack by position, charge at 2.15 and
// revive at 2.28 (below the poison marker at 2.4). They shared one height, so charging
// while channeling a revive drew both bars in the same place and only fill colour (white
// versus pale green) told them apart. Position carries the distinction now; colour is
// redundant. Heights are fixed per bar whether or not the other bar is showing.
inline constexpr float kChargeBarY=2.15f,kReviveBarY=2.28f;
// Fight readability depth 4: a corrupt NaN fraction passed
// std::clamp unchanged (clamp(NaN) is NaN) into the fill mesh and
// the resident shader scale, so the bar drew NaN geometry. Every
// bar fraction funnels through here: non-finite reads empty.
inline float barFraction(float fraction) {
 return std::isnan(fraction)?0.f:std::clamp(fraction,0.f,1.f);
}
inline float reviveBarFraction(int reviveTicks,int shopBuffKind=0) {
 return barFraction(static_cast<float>(reviveTicks)/static_cast<float>(reviveChannelTicks(shopBuffKind)));
}
inline void appendPlayerProgressBar(Model& m,float x,float z,float fraction,float fullWidth,float r,float g,float b,int poseTag,bool residentBars,float barY=kChargeBarY) {
 m.parts.push_back(ModelPart{transformMesh(boxMesh(fullWidth,.035f,.05f),x,barY,z,0),.12f,.12f,.12f});
 ModelPart fill{transformMesh(boxMesh(residentBars?fullWidth:fullWidth*barFraction(fraction),.03f,.05f),x,barY+.02f,z+.02f,0),r,g,b};
 if(residentBars) fill.poseTag=poseTag;
 m.parts.push_back(fill);
}
inline Model buildLegacyPlayerModel(int i,const Player& p,int ticks,bool showHealth,bool residentBars=false,int maxHealth=100,int shopBuffKind=0) {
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
 const bool bracing=p.guarding && !p.charging && !dodging; // the guard pose; charge and dodge poses win
 const float crouch=dodging?0.12f:(bracing?0.06f:0.f);
 const float lean=p.charging?0.05f:(dodging?0.08f:0.f); // local +z, toward facing
 const float flen=std::sqrt(p.facingX*p.facingX+p.facingZ*p.facingZ);
 const float rotY=flen>0.001f?std::atan2(p.facingX,p.facingZ):0.f;
 // Local-space placement: each part mesh is built at the player origin
 // (front +z), then one transformMesh rotates it by rotY about the
 // player centre and translates it to (p.x, p.z). HUD parts (health,
 // number, status) skip the rotation so they stay readable.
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
  } else if(bracing) {
   am=boxAt(side*.20f,1.00f-crouch+bob,swing+.12f,.045f,.05f,.13f); // upper, forward
   am=mergeMeshes(am,boxAt(side*.07f,1.12f-crouch+bob,swing+.27f,.13f,.04f,.045f)); // forearm, across the face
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
 // Health bar: backdrop, fill, threshold tick, low-health diamond
 // (appendPlayerHealthBar). Shown only in boss fights; exploration
 // and the opening hide it, so the figure reads clean outside a fight.
 if(showHealth) appendPlayerHealthBar(m,p.x,p.z,1.57f,p.health,residentBars,maxHealth);
 // Player number above the head: the digit shape carries the identity
 // (player_number.h). The old slot+1 white dots read at 4 players and
 // turned to clutter at 12. Undimmed, like the old markers.
 appendPlayerNumber(m,p.x,1.85f,p.z,i+1,r,g,b);
 if(p.poisonDoses>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.12f*static_cast<float>(p.poisonDoses),.08f,.12f),p.x,2.4f,p.z,0),.3f,.9f,.2f}); // poison
 if(p.reviveTicks>0) appendPlayerProgressBar(m,p.x,p.z,reviveBarFraction(p.reviveTicks,shopBuffKind),.4f,.8f,1,.8f,19,residentBars,kReviveBarY); // revive progress
 if(p.charging) appendPlayerProgressBar(m,p.x,p.z,p.chargeTime,.35f,1,1,1,18,residentBars); // charge progress
 if(p.dodgeTime>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.2f,.3f,.2f),p.x-p.dodgeX*.5f,.5f,p.z-p.dodgeZ*.5f,0),r*.45f,g*.45f,b*.45f}); // dodge ghost
 if(p.guarding) m.parts.push_back(ModelPart{guardRingMesh(p.x,p.z),kGuardRingR,kGuardRingG,kGuardRingB,.3f}); // guard shield ring
 return m;
}
// Anime Worcester figure layout (Stage B prototype, Stage F
// expansion): every slot uses the sculpted anime figure; the
// legacy builder remains the per-template fallback and the downed
// model. This is the single source of truth for which slots use
// the 12-part anime layout: buildPlayerModel dispatches on it,
// and the render cache's tag layout (gfx.h via actorPartTag) reads
// it, so the two can never disagree about which model a slot draws.
inline bool usesAnimeFigure(int slot) { return slot>=0 && slot<12; }
// The anime figure (Stage B June prototype, Stage F all twelve
// templates): the sculpted model from anime_kit.h, in the 12-part
// anime layout (0 torso, 1 head, 2 left leg, 3 right leg, 4 held
// egg, 5 left arm, 6 right arm, 7 apron, 8 face, 9 headwear,
// 10 back item, 11 hair, then the health/number/status parts
// exactly as the legacy builder appends them). Per-template
// identity comes from kCharacterTemplates (symbol id, silhouette
// variant); hair style, headwear, back item, hair colour, and
// back-item look are per-slot Stage F art data in anime_kit.h and
// above. Pose inputs use the legacy formulas verbatim (bob,
// swing, crouch, lean, lunge), so the shader pose tags reproduce
// the walk, dodge, and charge exactly, and the actor-pose
// equivalence test holds. The downed model is shared with the
// legacy builder (this builder is only called living). HUD part
// heights are unchanged, except the health bar lifts
// for tall variants by the head-top excess so it clears the head
// exactly as it does for the standard figure, so the health bar,
// number, and status bars read exactly as before. The number glyph
// replaces the markers at the same 1.85 height; its part counts are
// playerNumberPartCount (player_number.h), not slot+1. breathStep
// (Stage E) is the caller-computed idle-breathing step from
// breathStepFor: 0 is neutral (no lift, byte-identical to a
// build without the step). The builder never re-derives the
// breathing gate: the cached path builds from actorBase, whose
// velocity is zero, so gating here would breathe while walking.
inline Model buildAnimePlayerModel(int i,const Player& p,int ticks,bool showHealth,FaceExpression expr,int breathStep=0,bool residentBars=false,int maxHealth=100,int shopBuffKind=0) {
 Model m;
 float r,g,b; playerColor(i,r,g,b);
 static constexpr float secondary[12][3]={{.92f,.94f,.98f},{1.f,.85f,.6f},{.85f,.75f,1.f},{.8f,1.f,.85f},{.968f,.968f,.952f},{.62f,.82f,.82f},{.96f,.66f,.68f},{.648f,.768f,.712f},{.848f,.944f,1.f},{.96f,.72f,.84f},{.82f,.752f,.68f},{.84f,.96f,.7f}};
 const int k=std::clamp(i,0,11);
 const float sr=secondary[k][0], sg=secondary[k][1], sb=secondary[k][2];
 const float dim=p.connected?1.f:.35f;
 // Template identity: the symbol and silhouette come from
 // kCharacterTemplates, the single source (the slot index is the
 // template index, pinned to agree with kPlayerIdentities).
 const auto& tmpl=kCharacterTemplates[static_cast<std::size_t>(k)];
 float bodyY,width,headY; animeSilhouetteScales(tmpl.silhouette,bodyY,width,headY);
 const float headPlaceY=kAnimeHeadY*bodyY;
 const bool moving=(p.vx!=0.f || p.vz!=0.f);
 const float bob=moving?0.03f*std::sin(static_cast<float>(ticks)*0.3f):0.f;
 const float swingLeg=4.f*bob;
 const float swingArm=3.f*bob;
 const bool dodging=p.dodgeTime>0;
 const bool bracing=p.guarding && !p.charging && !dodging; // the guard pose; charge and dodge poses win
 const float crouch=dodging?0.12f:(bracing?0.06f:0.f);
 const float lean=p.charging?0.05f:(dodging?0.08f:0.f);
 const float flen=std::sqrt(p.facingX*p.facingX+p.facingZ*p.facingZ);
 const float rotY=flen>0.001f?std::atan2(p.facingX,p.facingZ):0.f;
 auto place=[&](const Mesh& mesh,float cr,float cg,float cb,bool rotate=true,float rough=0.85f,float metal=0.f,int tile=-1) {
  m.parts.push_back(ModelPart{transformMesh(mesh,p.x,0.f,p.z,rotate?rotY:0.f),cr,cg,cb,rough,metal,tile});
 };
 const float yOff=bob-crouch+breathLift(breathStep);
 // 0 torso: tapered lathe, identity colour, fabric material.
 place(transformMesh(animeTorsoMesh(width,bodyY),0.f,yOff,lean,0),r*dim,g*dim,b*dim,true,kAnimeFabricRough,0.f,static_cast<int>(AtlasTile::Jacket));
 // 1 head: shaped lathe + nose hint, skin material (not dimmed,
 // matching the legacy head).
 place(transformMesh(animeHeadMesh(width,headY),0.f,headPlaceY+yOff,kAnimeHeadZ+lean,0),.85f,.72f,.56f,true,kAnimeSkinRough);
 // 2,3 legs: tapered lathes + shaped shoes. No bob/crouch (legs
 // stay grounded), only the dodge drop, as in the legacy builder.
 const float legDrop=dodging?0.04f:0.f;
 place(animeLegMesh(-1.f,swingLeg,dodging?.08f:0.f,legDrop,width,bodyY),.17f,.23f,.30f,true,.69f,0.f,static_cast<int>(AtlasTile::Footwear));
 place(animeLegMesh(1.f,-swingLeg,dodging?-.08f:0.f,legDrop,width,bodyY),.17f,.23f,.30f,true,.69f,0.f,static_cast<int>(AtlasTile::Footwear));
 // 4 the held egg, identical to the legacy builder.
 place(transformMesh(sphereMesh(.08f,4,6),p.facingX*.6f,.35f,p.facingZ*.6f,0),1,1,1,false);
 // 5,6 arms: tapered lathes + mitten hands, posed by state.
 place(animeArmMesh(-1.f,-swingArm,yOff,lean,p.charging,dodging,width,bodyY,bracing),r*dim,g*dim,b*dim,true,kAnimeFabricRough);
 place(animeArmMesh(1.f,swingArm,yOff,lean,p.charging,dodging,width,bodyY,bracing),r*dim,g*dim,b*dim,true,kAnimeFabricRough);
 // 7 apron: flared panel + symbol relief + waist tie, secondary colour.
 place(transformMesh(animeApronMesh(tmpl.symbol,width,bodyY),0.f,yOff,lean,0),sr*dim,sg*dim,sb*dim,true,kAnimeFabricRough,0.f,static_cast<int>(AtlasTile::Apron));
 // 8 face: eyes, brows, mouth for the current expression, dark.
 place(transformMesh(animeFaceMesh(expr,width,headY),0.f,headPlaceY+yOff,kAnimeHeadZ+lean,0),.08f,.08f,.08f);
 // 9 headwear: the template's piece, identity colour.
 place(transformMesh(scaleMesh(animeHeadwearMeshFor(k),width,headY,width),0.f,headPlaceY+yOff,kAnimeHeadZ+lean,0),r*dim,g*dim,b*dim,true,kAnimeFabricRough);
 // 10 back item: the template's piece, per-template look.
 float br,bg,bb,brough,bmetal; animeBackItemLook(k,br,bg,bb,brough,bmetal);
 place(transformMesh(scaleMesh(animeBackItemMeshFor(k),width,bodyY,width),0.f,yOff,lean,0),br,bg,bb,true,brough,bmetal);
 // 11 hair: the template's style. Dimmed like the headwear it
 // sits beside, so a disconnected player reads the same way the
 // legacy figure does.
 float hr,hg,hb; animeHairColor(k,hr,hg,hb);
 place(transformMesh(scaleMesh(animeHairMeshFor(k),width,headY,width),0.f,headPlaceY+yOff,kAnimeHeadZ+lean,0),hr*dim,hg*dim,hb*dim,true,kAnimeHairRough);
 // Health bar: lifted for tall variants by the head-top excess so
 // it clears the head exactly as it does for the standard figure;
 // standard, broad, and compact figures keep the legacy heights.
 const float barLift=std::max(0.f,headPlaceY+kAnimeHeadHeight/2*headY-(kAnimeHeadY+kAnimeHeadHeight/2));
 if(showHealth) appendPlayerHealthBar(m,p.x,p.z,1.57f+barLift,p.health,residentBars,maxHealth);
 // Player number above the head (player_number.h): the digit shape
 // carries the identity; the old slot+1 white dots read at 4 players
 // and turned to clutter at 12. Undimmed, like the old markers.
 appendPlayerNumber(m,p.x,1.85f,p.z,i+1,r,g,b);
 if(p.poisonDoses>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.12f*static_cast<float>(p.poisonDoses),.08f,.12f),p.x,2.4f,p.z,0),.3f,.9f,.2f}); // poison
 if(p.reviveTicks>0) appendPlayerProgressBar(m,p.x,p.z,reviveBarFraction(p.reviveTicks,shopBuffKind),.4f,.8f,1,.8f,19,residentBars,kReviveBarY);
 if(p.charging) appendPlayerProgressBar(m,p.x,p.z,p.chargeTime,.35f,1,1,1,18,residentBars);
 if(p.dodgeTime>0) m.parts.push_back(ModelPart{transformMesh(boxMesh(.2f,.3f,.2f),p.x-p.dodgeX*.5f,.5f,p.z-p.dodgeZ*.5f,0),r*.45f,g*.45f,b*.45f});
 if(p.guarding) m.parts.push_back(ModelPart{guardRingMesh(p.x,p.z),kGuardRingR,kGuardRingG,kGuardRingB,.3f}); // guard shield ring
 return m;
}
// The player model dispatcher. Living anime-figure slots build the
// sculpted model; a failed validation falls back to the legacy
// builder, so a slot can never render blank or crash the frame on a
// bad mesh. Every downed player uses the legacy builder unchanged.
// bossDefeated is the victory flag from the draw call site: it
// selects the Happy expression and enters ActorKey through the
// same derivation, so the cache rebuilds on victory. breathStep is forwarded to the anime builder only;
// the legacy builder never sees it, so legacy figures are
// byte-identical for any step value.
inline Model buildPlayerModel(int i,const Player& p,int ticks,bool showHealth,bool bossDefeated=false,int breathStep=0,bool residentBars=false,int maxHealth=100,int shopBuffKind=0) {
 if(p.health>0 && usesAnimeFigure(i)) {
  Model m=buildAnimePlayerModel(i,p,ticks,showHealth,playerExpression(p,showHealth,bossDefeated),breathStep,residentBars,maxHealth,shopBuffKind);
  if(animeFigureValid(m)) return m;
 }
 return buildLegacyPlayerModel(i,p,ticks,showHealth,residentBars,maxHealth,shopBuffKind);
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
// Legacy Golden Chicken builder (pre-Anime-Worcester): the fallback
// for all three phases when a sculpted model fails validation.
// Geometry unchanged since the model transformation milestone; see
// buildAnimeGoldenModel (Phase 1), buildAnimePhoenixModel
// (Phase 2), and buildAnimePoltriumphModel (Phase 3) for the
// sculpted builders.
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
// G5: the boss health bar, shared by all four chicken builders. The
// fill normalizes by the fight max (600 solo, +450 per extra player),
// clamped to full, so a multiplayer bar can never overflow the
// silhouette; a caller with a scaled fight MUST pass the fight max
// (the 600 default is the solo value). A full-width dark backing is
// pushed first, so the empty portion reads as a track and the fill
// stays the last part, preserving the "last part is the health bar"
// pins. A non-positive max reads as unknown and shows a full bar.
inline void appendChickenHealthBar(Model& m,float x,float h,float z,int targetHealth,int maxHealth) {
 const float frac=maxHealth>0?std::clamp(static_cast<float>(targetHealth)/static_cast<float>(maxHealth),0.f,1.f):1.f;
 m.parts.push_back(ModelPart{transformMesh(boxMesh(1.f,.11f,.11f),x,3.01f+h,z+.02f,0),.12f,.1f,.1f});
 m.parts.push_back(ModelPart{transformMesh(boxMesh(frac,.09f,.09f),x,3.01f+h,z+.02f,0),.9f,.17f,.12f});
}
// Amaterasu Phase 2 flames (Boss 2026-11-16): the black-flame shroud.
// Six flame parts coat the body instead of orbiting it: each part is a
// cluster of two jagged tongues anchored just inside the body surface
// and leaning outward as they rise, so the flames read as clinging to
// the bird by silhouette and density, not by colour alone (they stay
// near-black, .05/.02/.06). ONE helper serves both the legacy and the
// sculpted builder, so the anime-to-legacy pop at high flight keeps
// the same flame look (the bodies already coincide: radius .62, head
// at 1.95).
//
// The DAMAGE geometry is NOT here: GoldenChicken::flameContact still
// tests the legacy orbit ring (radius .95/.85, contact within .25),
// and these visuals deliberately never call flameX/flameZ. The
// accepted consequence (Boss decision, recorded in DECISIONS.md):
// players at the ring take damage from flames they cannot see there,
// because the visible flames coat the body instead.
//
// POP-BOUNDARY CONSTRAINT (do not "fix"): the phase-2 validator
// bounds the model span, and at flight heights the flame bottom is
// the span FLOOR (the legs floor the grounded model, but they rise
// past the flame bottom well below the boundary): the floor is
// height-fixed while the tail rides height, so the sculpted
// model goes invalid above h=1.85 and the dispatcher pops to legacy.
// That boundary is pinned behaviour awaiting a Boss call, so the flame
// base Y below keeps the EXACT legacy bob formula with NO height term,
// and no tongue vertex may sit below its base (base y=0, tips strictly
// upward). Moving the flames with height, or lowering the base, moves
// the pop boundary.
// One jagged flame tongue: a double-sided zigzag blade, 36 vertices.
// Four levels; the centreline offsets zigzag (+,-,+) so the silhouette
// reads jagged. The tip is a narrow quad, never a degenerate point.
// lean bends the tip outward along local +z (radial once placed);
// mirror flips the zigzag so paired tongues do not match. Base at y=0
// exactly, tip at y=len exactly: no vertex below the base, ever.
inline Mesh flameTongueMesh(float len,float lean,bool mirror) {
 static constexpr float frac[4]={0.f,0.38f,0.72f,1.f};
 static constexpr float halfW[4]={0.085f,0.062f,0.038f,0.008f};
 static constexpr float off[4]={0.f,0.045f,-0.040f,0.025f};
 Mesh m;
 for(int side=0;side<2;side++) {
  const float z=side==0?0.02f:-0.02f;
  const float nz=side==0?1.f:-1.f;
  auto vtx=[&](float x,float y,float zz,float u,float vv) {
   m.vertices.push_back(MeshVertex{x,y,zz,0.f,0.f,nz,1.f,u,vv});
  };
  for(int l=0;l<3;l++) {
   const float y0=frac[l]*len, y1=frac[l+1]*len;
   const float o0=mirror?-off[l]:off[l], o1=mirror?-off[l+1]:off[l+1];
   const float x0l=o0-halfW[l], x0r=o0+halfW[l], x1l=o1-halfW[l+1], x1r=o1+halfW[l+1];
   const float z0=z+lean*frac[l], z1=z+lean*frac[l+1];
   // Quad corners: A=(x0l,y0) B=(x0r,y0) C=(x1r,y1) D=(x1l,y1).
   // Front (+z): CCW from outside. Back (-z): reversed.
   if(side==0) {
    vtx(x0l,y0,z0,0.f,frac[l]); vtx(x0r,y0,z0,1.f,frac[l]); vtx(x1r,y1,z1,1.f,frac[l+1]);
    vtx(x0l,y0,z0,0.f,frac[l]); vtx(x1r,y1,z1,1.f,frac[l+1]); vtx(x1l,y1,z1,0.f,frac[l+1]);
   } else {
    vtx(x0l,y0,z0,0.f,frac[l]); vtx(x1r,y1,z1,1.f,frac[l+1]); vtx(x0r,y0,z0,1.f,frac[l]);
    vtx(x0l,y0,z0,0.f,frac[l]); vtx(x1l,y1,z1,0.f,frac[l+1]); vtx(x1r,y1,z1,1.f,frac[l+1]);
   }
  }
 }
 ++meshBuildCounters.primitives; meshBuildCounters.vertices+=m.vertices.size();
 return m;
}
// One flame part: two tongues clustered on the body. Tongue A is long
// (1.05) at the 60-degree step f, radius .56, base at the part origin;
// tongue B is shorter (.80) at +28 degrees, radius .48, base raised
// .10, mirrored zigzag. Both lean outward, so the bases sit just
// inside the body surface (radius .5-.62 over the flame band) while
// the tips clear it: embedded bases read as clinging, visible upper
// tongues read as licking. 72 vertices, the same count the sculpted
// tongues had, so the sculpted vertex totals do not move. The 1.047
// step matches the orbit's 60-degree step but is a VISUAL constant:
// the damage ring and the visuals must never silently follow each
// other again.
inline Mesh phoenixFlameClusterMesh(int f) {
 const float a=static_cast<float>(f)*1.047f;
 Mesh tongueA=transformMesh(flameTongueMesh(1.05f,0.18f,false),0.56f*std::sin(a),0.f,0.56f*std::cos(a),a);
 Mesh tongueB=transformMesh(flameTongueMesh(0.80f,0.10f,true),0.48f*std::sin(a+0.489f),0.10f,0.48f*std::cos(a+0.489f),a+0.489f);
 return mergeMeshes(tongueA,tongueB);
}
// The flame base height: the EXACT legacy bob formula, no height term
// (see the pop-boundary constraint above). The -.17 seats the cluster
// base where the sculpted tongues sat; the legacy builder uses the
// same formula now, so both regimes build bit-identical flame parts.
inline float phoenixFlameBaseY(int f,int ticks) {
 return 1.1f+.35f*std::sin(static_cast<float>(ticks%40)*.157f+static_cast<float>(f))-0.17f;
}
// The in-place flicker sway: a .06-radius circle in LOCAL space (the
// place lambda rotates it with facing), reusing the orbit's phase
// structure as a visual constant. The flames flicker in place; they
// no longer travel around the body.
inline void phoenixFlameSway(int f,int ticks,float& sx,float& sz) {
 const float ph=static_cast<float>(f)*1.047f+static_cast<float>(ticks%60)*.105f;
 sx=0.06f*std::cos(ph); sz=0.06f*std::sin(ph);
}
inline Model buildLegacyChickenModel(const GoldenChicken& boss,int targetHealth,int ticks,float hitFlash=0.f,bool showHealthBar=true,int maxHealth=600) {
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
 // Phoenix flames: the Amaterasu shroud (see the helpers above):
 // six two-tongue clusters coating the body, placed facing-relative
 // with the in-place flicker sway. The damage ring is untouched
 // (flameContact still tests the legacy orbit).
 if(phoenix) for(int f=0;f<6;f++) {
  float sx=0.f, sz=0.f; phoenixFlameSway(f,ticks,sx,sz);
  place(phoenixFlameClusterMesh(f),sx,phoenixFlameBaseY(f,ticks),sz,.05f,.02f,.06f,.3f,.2f,-1);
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
 // Health bar above the tail (normalized by the fight max, with a
 // full-width backing; see appendChickenHealthBar). The entrance
 // cinematic draws the chicken without it.
 if(showHealthBar) appendChickenHealthBar(m,x,h,z,targetHealth,maxHealth);
 return m;
}
// Anime Worcester Stage C: the sculpted Golden Chicken, Phase 1
// only. The same 17-part layout, part roles, colours, materials,
// wind-up, flap, facing, hit-flash exclusions, and health bar as
// the legacy builder, with sculpted geometry through the anime_kit
// vocabulary: a lathed body with a shaped breast, a shaped head
// with a tapered beak and slanted eyes, swept crest plumes,
// feather-mass wings, and a fanned tail plume. This builder
// always draws the Phase 1 look and the dispatcher only calls it
// for phase 1; Phases 2 and 3 have their own sculpted builders
// (Stage F). Two deliberate divergences from the legacy Phase 1
// geometry, both visual-only: (1) the wind-up dips the whole head
// group (head, beak, eyes, crest, cheeks) by 0.15, so the face
// cannot detach from the head; the legacy builder dipped the head
// sphere alone. (2) the cheeks sit proud of the head surface; the
// legacy cheek spheres sat inside the head sphere and never
// showed. The enrage hackle sits against the new back line
// instead of floating above the old sphere. Everything else keeps
// the legacy positions, so the fight reads the same.
inline Model buildAnimeGoldenModel(const GoldenChicken& boss,int targetHealth,int ticks,float hitFlash=0.f,bool showHealthBar=true,int maxHealth=600) {
 Model m;
 const float x=boss.x, z=boss.z, h=boss.height;
 // Facing: yaw from the boss direction, +z when the direction is
 // degenerate (the same contract as the legacy builder).
 float dx=boss.directionX, dz=boss.directionZ;
 if(!std::isfinite(dx) || !std::isfinite(dz)) { dx=0.f; dz=1.f; }
 const float dLen=std::sqrt(dx*dx+dz*dz);
 if(dLen<1e-4f) { dx=0.f; dz=1.f; } else { dx/=dLen; dz/=dLen; }
 const float yaw=std::atan2(dx,dz), c=std::cos(yaw), s=std::sin(yaw);
 if(!std::isfinite(hitFlash)) hitFlash=0.f;
 hitFlash=std::clamp(hitFlash,0.f,1.f);
 auto place=[&](const Mesh& mesh,float lx,float y,float lz,float r,float g,float b,float rough,float metal,int slot) {
  m.parts.push_back(ModelPart{transformMesh(mesh,x+lx*c+lz*s,y,z-lx*s+lz*c,yaw),r,g,b,rough,metal,slot});
 };
 auto flash=[&](float v) { return std::min(1.f,v+hitFlash*(1.f-v)*.8f); };
 float r,g,bl; chickenBodyColor(boss,r,g,bl);
 float hr,hg,hb; chickenHeadColor(boss,hr,hg,hb);
 if(boss.enraged) { r*=.8f; g*=.8f; bl*=.8f; } // enrage darkens the body
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float headDip=boss.state==BossState::Telegraph?-0.15f:0.f;
 const float flap=std::sin(static_cast<float>(ticks%120)*.55f)*(h>.1f?.4f:.05f);
 // Body (part 0): a shaped lathe, narrow at the base, swelling
 // through the breast, tapering to the shoulders, plus a breast
 // mass proud of the front. Same 1.44 footprint as the legacy
 // sphere, same Metal tile and glossy material.
 Mesh body=latheMesh({{-0.72f,0.10f},{-0.55f,0.42f},{-0.30f,0.62f},{0.0f,0.72f},{0.30f,0.68f},{0.55f,0.52f},{0.72f,0.28f}},10,1.f,1.02f);
 body=mergeMeshes(body,transformMesh(ellipsoidMesh(0.45f,0.5f,0.30f,5,6),0.f,-0.05f,0.45f,0));
 place(body,0,1+h,0,flash(r),flash(g),flash(bl),.35f,.8f,static_cast<int>(AtlasTile::Metal));
 // Head (part 1): a shaped lathe, neck to crown.
 Mesh head=latheMesh({{-0.37f,0.12f},{-0.25f,0.28f},{-0.05f,0.37f},{0.15f,0.35f},{0.30f,0.24f},{0.37f,0.08f}},8,1.f,0.95f);
 place(head,0,2.f+h+headDip,0.2f,flash(hr),flash(hg),flash(hb),.5f,.3f,-1);
 // Beak (part 2): tapered upper and lower mandibles, built as
 // lathes along +z with their bases embedded in the head.
 Mesh beak=rotateMeshX(latheMesh({{0.f,0.11f},{0.10f,0.10f},{0.25f,0.05f},{0.34f,0.f}},6),1.5708f);
 beak=mergeMeshes(beak,transformMesh(rotateMeshX(latheMesh({{0.f,0.06f},{0.08f,0.055f},{0.18f,0.02f},{0.22f,0.f}},5),1.5708f),0.f,-0.075f,0.02f,0));
 place(beak,0,1.9f+h+headDip,0.48f,flash(1.f),flash(.32f),flash(.1f),.35f,.1f,-1);
 // Eyes (parts 3-4): slanted flattened ellipsoids, inner ends
 // down: the threatening read. Red when enraged, dark when calm;
 // never flash-mixed, so the flash reads against them.
 const float er=boss.enraged?1.f:.03f, eg=boss.enraged?.15f:.03f, eb=boss.enraged?.1f:.03f;
 place(rotateMeshZ(ellipsoidMesh(0.075f,0.055f,0.05f,3,5),-0.35f),-0.24f,2.18f+h+headDip,0.45f,er,eg,eb,.25f,0.f,-1);
 place(rotateMeshZ(ellipsoidMesh(0.075f,0.055f,0.05f,3,5),0.35f),0.24f,2.18f+h+headDip,0.45f,er,eg,eb,.25f,0.f,-1);
 // Crest (part 5): three swept plumes leaning back, the centre
 // tallest. One merged part; bases embedded in the head crown.
 Mesh plume=latheMesh({{0.f,0.02f},{0.10f,0.085f},{0.22f,0.06f},{0.34f,0.f}},5);
 Mesh crest=rotateMeshX(plume,-0.5f);
 crest=mergeMeshes(crest,transformMesh(rotateMeshZ(rotateMeshX(plume,-0.5f),0.30f),-0.13f,-0.02f,-0.02f,0));
 crest=mergeMeshes(crest,transformMesh(rotateMeshZ(rotateMeshX(plume,-0.5f),-0.30f),0.13f,-0.02f,-0.02f,0));
 place(crest,0,2.32f+h+headDip,0.14f,flash(.8f),flash(.1f),flash(.07f),.5f,.2f,-1);
 // Tail (part 6): four feathers fanning up and back from the
 // body, the middle pair longest. One merged part.
 Mesh tail;
 const float fanA[4]={-0.30f,-0.10f,0.10f,0.30f}, fanX[4]={-0.12f,-0.04f,0.04f,0.12f}, fanL[4]={1.05f,1.20f,1.20f,1.05f};
 for(int f=0;f<4;f++) {
  Mesh feather=rotateMeshZ(rotateMeshX(featherMesh(fanL[f],0.24f,0.05f),-0.7f),fanA[f]);
  feather=transformMesh(feather,fanX[f],1.55f+h,-0.52f,0);
  tail=mergeMeshes(tail,feather);
 }
 place(tail,0,0,0,flash(.15f),flash(.12f),flash(.1f),.6f,.1f,-1);
 // Wings (parts 7-10): feather masses. Inner wings (7-8) layer
 // two feathers and rise only with the wind-up; outer wings
 // (9-10) fan three feathers and flap. Tips stay near the legacy
 // 1.40 reach (about 1.53) so the fight footprint barely moves.
 auto wingFeather=[&](float len,float wid,float angle,float ox,float oy,float oz) {
  return transformMesh(rotateMeshZ(featherMesh(len,wid,0.05f),angle),ox,oy,oz,0);
 };
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh inner=wingFeather(0.55f,0.30f,-sg*1.82f,sg*0.80f,1.20f+h+windup,0.f);
  inner=mergeMeshes(inner,wingFeather(0.50f,0.28f,-sg*1.70f,sg*0.78f,1.16f+h+windup,0.12f));
  place(inner,0,0,0,flash(.65f),flash(.38f),flash(.07f),.55f,.15f,-1);
 }
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh outer=wingFeather(0.55f,0.26f,-sg*1.95f,sg*1.02f,1.20f+h+flap+windup,-0.10f);
  outer=mergeMeshes(outer,wingFeather(0.55f,0.26f,-sg*1.82f,sg*1.02f,1.20f+h+flap+windup,0.f));
  outer=mergeMeshes(outer,wingFeather(0.50f,0.24f,-sg*1.69f,sg*1.00f,1.18f+h+flap+windup,0.10f));
  place(outer,0,0,0,flash(.95f),flash(.68f),flash(.2f),.55f,.15f,-1);
 }
 // Collar (part 11): a solid disc plate around the neck base,
 // proud of the body. Cheeks (parts 12-13): flattened
 // ellipsoids proud of the head surface, so they finally show.
 place(latheMesh({{-0.03f,0.50f},{0.03f,0.50f}},8,1.f,0.95f),0,1.60f+h,0,flash(.96f),flash(.9f),flash(.72f),.8f,0.f,-1);
 place(ellipsoidMesh(0.09f,0.07f,0.05f,3,5),-0.24f,1.85f+h+headDip,0.42f,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 place(ellipsoidMesh(0.09f,0.07f,0.05f,3,5),0.24f,1.85f+h+headDip,0.42f,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 // Legs and feet (parts 14-15): one merged part per side (tapered
 // shin + shaped foot). The assembly stands on the floor while
 // grounded and dangles from the body while airborne, exactly
 // like the legacy legs: local base y=0, placed at legY.
 Mesh leg=latheMesh({{0.02f,0.05f},{0.25f,0.038f},{0.48f,0.055f}},5);
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.09f,0.035f,0.15f,3,5),0.f,0.035f,0.06f,0));
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.05f,0.03f,0.08f,3,4),0.f,0.03f,0.16f,0));
 const float legY=std::max(0.f,h-.22f);
 place(leg,-.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 place(leg,.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 // Enrage hackle: a raised ember ridge against the back line,
 // only while enraged. Self-stunned stars: three boxes orbiting
 // above the head, unchanged from the legacy builder.
 if(boss.enraged) place(boxMesh(.12f,.14f,.34f),0,1.5f+h,-0.52f,.7f,.12f,.06f,.5f,.2f,-1);
 if(boss.selfStunned) for(int s=0;s<3;s++) {
  const float a=static_cast<float>(ticks%90)*.07f+static_cast<float>(s)*2.09f;
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.1f,.1f,.1f),x+std::cos(a)*.5f,3.3f,z+std::sin(a)*.5f,0),1,1,.3f,.4f,0.f,-1});
 }
 if(showHealthBar) appendChickenHealthBar(m,x,h,z,targetHealth,maxHealth);
 return m;
}
// Anime Worcester Stage F: the sculpted Golden Chicken, Phase 2
// (Phoenix Flower). The same part layout, roles, colours,
// materials, wind-up, flap, facing, hit-flash exclusions, and
// health bar as the legacy Phase 2 builder: six shroud flame
// clusters first, then body, head, beak, eyes, crest, tail, wings,
// collar, cheeks, legs, hackle, stars, health bar. The flames are
// the shared Amaterasu shroud (see the helpers above the legacy
// builder): two jagged tongues per part, coating the body and
// flickering in place; the damage ring is untouched. The body is
// a leaner, more upright lathe than Phase 1; the crest is
// three long plumes swept back; the tail is a tall rising plume
// of three feathers. Legacy phase colours and materials are kept
// exactly: the palette divergence stays an open Boss question.
// Segment counts are trimmed where the six flame parts demand it
// (4-segment crest plumes, 7-segment body lathe) so
// the worst case fits the decided 4000-vertex boss budget.
inline Model buildAnimePhoenixModel(const GoldenChicken& boss,int targetHealth,int ticks,float hitFlash=0.f,bool showHealthBar=true,int maxHealth=600) {
 Model m;
 const float x=boss.x, z=boss.z, h=boss.height;
 float dx=boss.directionX, dz=boss.directionZ;
 if(!std::isfinite(dx) || !std::isfinite(dz)) { dx=0.f; dz=1.f; }
 const float dLen=std::sqrt(dx*dx+dz*dz);
 if(dLen<1e-4f) { dx=0.f; dz=1.f; } else { dx/=dLen; dz/=dLen; }
 const float yaw=std::atan2(dx,dz), c=std::cos(yaw), s=std::sin(yaw);
 if(!std::isfinite(hitFlash)) hitFlash=0.f;
 hitFlash=std::clamp(hitFlash,0.f,1.f);
 auto place=[&](const Mesh& mesh,float lx,float y,float lz,float r,float g,float b,float rough,float metal,int slot) {
  m.parts.push_back(ModelPart{transformMesh(mesh,x+lx*c+lz*s,y,z-lx*s+lz*c,yaw),r,g,b,rough,metal,slot});
 };
 auto flash=[&](float v) { return std::min(1.f,v+hitFlash*(1.f-v)*.8f); };
 float r,g,bl; chickenBodyColor(boss,r,g,bl);
 float hr,hg,hb; chickenHeadColor(boss,hr,hg,hb);
 if(boss.enraged) { r*=.8f; g*=.8f; bl*=.8f; }
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float headDip=boss.state==BossState::Telegraph?-0.15f:0.f;
 const float flap=std::sin(static_cast<float>(ticks%120)*.55f)*(h>.1f?.4f:.05f);
 // Flames (parts 0-5): the Amaterasu shroud, shared with the legacy
 // builder (see the helpers above): six two-tongue clusters coating
 // the body, facing-relative, flickering in place.
 for(int f=0;f<6;f++) {
  float sx=0.f, sz=0.f; phoenixFlameSway(f,ticks,sx,sz);
  place(phoenixFlameClusterMesh(f),sx,phoenixFlameBaseY(f,ticks),sz,.05f,.02f,.06f,.3f,.2f,-1);
 }
 // Body (part 6): a lean upright lathe, 1.24 footprint, plus a
 // breast mass. No Metal tile, matching the legacy Phase 2 body.
 Mesh body=latheMesh({{-0.62f,0.08f},{-0.45f,0.36f},{-0.20f,0.54f},{0.0f,0.62f},{0.20f,0.58f},{0.40f,0.46f},{0.55f,0.30f},{0.62f,0.12f}},7,1.f,1.02f);
 body=mergeMeshes(body,transformMesh(ellipsoidMesh(0.38f,0.42f,0.26f,4,6),0.f,-0.05f,0.40f,0));
 place(body,0,1+h,0,flash(r),flash(g),flash(bl),.55f,.25f,-1);
 // Head (part 7): a shaped lathe, smaller than Phase 1.
 Mesh head=latheMesh({{-0.33f,0.10f},{-0.22f,0.24f},{-0.05f,0.32f},{0.12f,0.31f},{0.24f,0.22f},{0.33f,0.07f}},8,1.f,0.95f);
 place(head,0,1.95f+h+headDip,0.18f,flash(hr),flash(hg),flash(hb),.5f,.3f,-1);
 // Beak (part 8): longer and narrower than Phase 1, tapered
 // mandibles with bases embedded in the head.
 Mesh beak=rotateMeshX(latheMesh({{0.f,0.09f},{0.12f,0.08f},{0.28f,0.045f},{0.43f,0.f}},5),1.5708f);
 beak=mergeMeshes(beak,transformMesh(rotateMeshX(latheMesh({{0.f,0.05f},{0.10f,0.045f},{0.20f,0.018f},{0.26f,0.f}},4),1.5708f),0.f,-0.075f,0.02f,0));
 place(beak,0,1.85f+h+headDip,0.44f,flash(1.f),flash(.32f),flash(.1f),.35f,.1f,-1);
 // Eyes (parts 9-10): slanted ellipsoids, red when enraged,
 // never flash-mixed.
 const float er=boss.enraged?1.f:.03f, eg=boss.enraged?.15f:.03f, eb=boss.enraged?.1f:.03f;
 place(rotateMeshZ(ellipsoidMesh(0.07f,0.05f,0.045f,3,5),-0.35f),-0.21f,2.12f+h+headDip,0.45f,er,eg,eb,.25f,0.f,-1);
 place(rotateMeshZ(ellipsoidMesh(0.07f,0.05f,0.045f,3,5),0.35f),0.21f,2.12f+h+headDip,0.45f,er,eg,eb,.25f,0.f,-1);
 // Crest (part 11): three long plumes swept back, centre tallest.
 Mesh plume=latheMesh({{0.f,0.02f},{0.12f,0.08f},{0.26f,0.055f},{0.40f,0.f}},4);
 Mesh crest=rotateMeshX(plume,-0.7f);
 crest=mergeMeshes(crest,transformMesh(rotateMeshZ(rotateMeshX(plume,-0.7f),0.30f),-0.12f,-0.02f,-0.02f,0));
 crest=mergeMeshes(crest,transformMesh(rotateMeshZ(rotateMeshX(plume,-0.7f),-0.30f),0.12f,-0.02f,-0.02f,0));
 place(crest,0,2.27f+h+headDip,0.12f,flash(.8f),flash(.1f),flash(.07f),.5f,.2f,-1);
 // Tail (part 12): three long feathers rising up and back, the
 // middle longest: the rising plume read.
 Mesh tail;
 const float fanA[3]={0.22f,0.f,-0.22f}, fanX[3]={-0.10f,0.f,0.10f}, fanL[3]={1.30f,1.50f,1.30f};
 for(int f=0;f<3;f++) {
  Mesh feather=rotateMeshZ(rotateMeshX(featherMesh(fanL[f],0.22f,0.05f),-0.5f),fanA[f]);
  feather=transformMesh(feather,fanX[f],1.45f+h,-0.45f,0);
  tail=mergeMeshes(tail,feather);
 }
 place(tail,0,0,0,flash(.15f),flash(.12f),flash(.1f),.6f,.1f,-1);
 // Wings (parts 13-16): larger feather masses on the higher
 // Phase 2 wing line. Inner wings rise only with the wind-up;
 // outer wings fan three feathers and flap.
 auto wingFeather=[&](float len,float wid,float angle,float ox,float oy,float oz) {
  return transformMesh(rotateMeshZ(featherMesh(len,wid,0.05f),angle),ox,oy,oz,0);
 };
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh inner=wingFeather(0.60f,0.30f,-sg*1.82f,sg*0.86f,1.30f+h+windup,0.f);
  inner=mergeMeshes(inner,wingFeather(0.55f,0.28f,-sg*1.70f,sg*0.84f,1.26f+h+windup,0.12f));
  place(inner,0,0,0,flash(.65f),flash(.38f),flash(.07f),.5f,.3f,-1);
 }
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh outer=wingFeather(0.60f,0.26f,-sg*1.95f,sg*1.10f,1.30f+h+flap+windup,-0.10f);
  outer=mergeMeshes(outer,wingFeather(0.60f,0.26f,-sg*1.82f,sg*1.10f,1.30f+h+flap+windup,0.f));
  outer=mergeMeshes(outer,wingFeather(0.55f,0.24f,-sg*1.69f,sg*1.08f,1.28f+h+flap+windup,0.10f));
  place(outer,0,0,0,flash(.95f),flash(.68f),flash(.2f),.5f,.3f,-1);
 }
 // Collar (part 17): a disc plate around the neck base. Cheeks
 // (parts 18-19): flattened ellipsoids proud of the head surface.
 place(latheMesh({{-0.03f,0.43f},{0.03f,0.43f}},8,1.f,0.95f),0,1.55f+h,0,flash(.96f),flash(.9f),flash(.72f),.8f,0.f,-1);
 place(ellipsoidMesh(0.085f,0.065f,0.05f,3,5),-0.20f,1.80f+h+headDip,0.38f,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 place(ellipsoidMesh(0.085f,0.065f,0.05f,3,5),0.20f,1.80f+h+headDip,0.38f,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 // Legs and feet (parts 20-21): tapered shin + shaped foot,
 // standing on the floor while grounded, dangling while airborne.
 Mesh leg=latheMesh({{0.02f,0.05f},{0.25f,0.038f},{0.48f,0.055f}},5);
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.09f,0.035f,0.15f,3,5),0.f,0.035f,0.06f,0));
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.05f,0.03f,0.08f,3,4),0.f,0.03f,0.16f,0));
 const float legY=std::max(0.f,h-.22f);
 place(leg,-.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 place(leg,.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 // Enrage hackle against the back line; self-stunned stars and
 // the health bar unchanged from the legacy builder.
 if(boss.enraged) place(boxMesh(.12f,.14f,.34f),0,1.45f+h,-0.42f,.7f,.12f,.06f,.5f,.2f,-1);
 if(boss.selfStunned) for(int s=0;s<3;s++) {
  const float a=static_cast<float>(ticks%90)*.07f+static_cast<float>(s)*2.09f;
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.1f,.1f,.1f),x+std::cos(a)*.5f,3.3f,z+std::sin(a)*.5f,0),1,1,.3f,.4f,0.f,-1});
 }
 if(showHealthBar) appendChickenHealthBar(m,x,h,z,targetHealth,maxHealth);
 return m;
}
// Anime Worcester Stage F: the sculpted Golden Chicken, Phase 3
// (Poltriumph). The same 17-part layout, roles, colours,
// materials, wind-up, facing, hit-flash exclusions, and health
// bar as the legacy Phase 3 builder. The body is a broad squat
// lathe hanging low (the lower stance); the head is larger; the
// beak is broad; the crest is two thick splayed plumes; the tail
// is a low wide fan; the wings are small, held high, and never
// flap. Legacy phase colours and materials are kept exactly.
// The unstable animation read comes from the silhouette plus the
// existing movement code: the model adds no new tick-dependent
// motion (Phase 3 keeps no flap, as in the legacy builder).
inline Model buildAnimePoltriumphModel(const GoldenChicken& boss,int targetHealth,int ticks,float hitFlash=0.f,bool showHealthBar=true,int maxHealth=600) {
 Model m;
 const float x=boss.x, z=boss.z, h=boss.height;
 float dx=boss.directionX, dz=boss.directionZ;
 if(!std::isfinite(dx) || !std::isfinite(dz)) { dx=0.f; dz=1.f; }
 const float dLen=std::sqrt(dx*dx+dz*dz);
 if(dLen<1e-4f) { dx=0.f; dz=1.f; } else { dx/=dLen; dz/=dLen; }
 const float yaw=std::atan2(dx,dz), c=std::cos(yaw), s=std::sin(yaw);
 if(!std::isfinite(hitFlash)) hitFlash=0.f;
 hitFlash=std::clamp(hitFlash,0.f,1.f);
 auto place=[&](const Mesh& mesh,float lx,float y,float lz,float r,float g,float b,float rough,float metal,int slot) {
  m.parts.push_back(ModelPart{transformMesh(mesh,x+lx*c+lz*s,y,z-lx*s+lz*c,yaw),r,g,b,rough,metal,slot});
 };
 auto flash=[&](float v) { return std::min(1.f,v+hitFlash*(1.f-v)*.8f); };
 float r,g,bl; chickenBodyColor(boss,r,g,bl);
 float hr,hg,hb; chickenHeadColor(boss,hr,hg,hb);
 if(boss.enraged) { r*=.8f; g*=.8f; bl*=.8f; }
 const float windup=boss.state==BossState::Telegraph?0.3f:0.f;
 const float headDip=boss.state==BossState::Telegraph?-0.15f:0.f;
 // Body (part 0): a broad squat lathe hanging low, 1.64
 // footprint, plus a broad breast mass. No Metal tile, matching
 // the legacy Phase 3 body.
 Mesh body=latheMesh({{-0.80f,0.10f},{-0.60f,0.50f},{-0.30f,0.74f},{0.0f,0.82f},{0.25f,0.78f},{0.45f,0.60f},{0.60f,0.30f}},8,1.f,1.02f);
 body=mergeMeshes(body,transformMesh(ellipsoidMesh(0.55f,0.45f,0.32f,5,6),0.f,-0.10f,0.55f,0));
 place(body,0,1+h,0,flash(r),flash(g),flash(bl),.5f,.15f,-1);
 // Head (part 1): a shaped lathe, larger than Phase 1.
 Mesh head=latheMesh({{-0.42f,0.14f},{-0.28f,0.32f},{-0.05f,0.42f},{0.15f,0.40f},{0.30f,0.28f},{0.42f,0.09f}},8,1.f,0.95f);
 place(head,0,1.95f+h+headDip,0.28f,flash(hr),flash(hg),flash(hb),.5f,.1f,-1);
 // Beak (part 2): broad and short, tapered mandibles with bases
 // embedded in the head.
 Mesh beak=rotateMeshX(latheMesh({{0.f,0.13f},{0.12f,0.12f},{0.22f,0.07f},{0.30f,0.f}},6),1.5708f);
 beak=mergeMeshes(beak,transformMesh(rotateMeshX(latheMesh({{0.f,0.08f},{0.10f,0.07f},{0.18f,0.03f},{0.24f,0.f}},5),1.5708f),0.f,-0.075f,0.02f,0));
 place(beak,0,1.85f+h+headDip,0.52f,flash(1.f),flash(.32f),flash(.1f),.35f,.1f,-1);
 // Eyes (parts 3-4): slanted ellipsoids with a stronger slant,
 // red when enraged, never flash-mixed.
 const float er=boss.enraged?1.f:.03f, eg=boss.enraged?.15f:.03f, eb=boss.enraged?.1f:.03f;
 place(rotateMeshZ(ellipsoidMesh(0.085f,0.06f,0.05f,3,5),-0.5f),-0.28f,2.14f+h+headDip,0.50f,er,eg,eb,.25f,0.f,-1);
 place(rotateMeshZ(ellipsoidMesh(0.085f,0.06f,0.05f,3,5),0.5f),0.28f,2.14f+h+headDip,0.50f,er,eg,eb,.25f,0.f,-1);
 // Crest (part 5): two thick plumes splayed outward.
 Mesh plume=latheMesh({{0.f,0.03f},{0.10f,0.11f},{0.20f,0.08f},{0.30f,0.f}},5);
 Mesh crest=rotateMeshZ(rotateMeshX(plume,-0.3f),0.5f);
 crest=mergeMeshes(crest,transformMesh(rotateMeshZ(rotateMeshX(plume,-0.3f),-0.5f),0.10f,0.f,0.f,0));
 place(crest,0,2.30f+h+headDip,0.22f,flash(.8f),flash(.1f),flash(.07f),.5f,.2f,-1);
 // Tail (part 6): three short feathers in a low wide fan.
 Mesh tail;
 const float fanA[3]={0.45f,0.f,-0.45f}, fanX[3]={-0.14f,0.f,0.14f};
 for(int f=0;f<3;f++) {
  Mesh feather=rotateMeshZ(rotateMeshX(featherMesh(0.80f,0.26f,0.05f),-0.9f),fanA[f]);
  feather=transformMesh(feather,fanX[f],1.45f+h,-0.55f,0);
  tail=mergeMeshes(tail,feather);
 }
 place(tail,0,0,0,flash(.15f),flash(.12f),flash(.1f),.6f,.1f,-1);
 // Wings (parts 7-10): small feather pairs held high on the
 // Phase 3 wing line. No flap, as in the legacy builder.
 auto wingFeather=[&](float len,float wid,float angle,float ox,float oy,float oz) {
  return transformMesh(rotateMeshZ(featherMesh(len,wid,0.05f),angle),ox,oy,oz,0);
 };
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh inner=wingFeather(0.40f,0.26f,-sg*1.82f,sg*0.78f,1.50f+h+windup,0.f);
  inner=mergeMeshes(inner,wingFeather(0.38f,0.24f,-sg*1.70f,sg*0.76f,1.46f+h+windup,0.12f));
  place(inner,0,0,0,flash(.2f),flash(.6f),flash(.12f),.6f,.1f,-1);
 }
 for(int side=-1;side<=1;side+=2) {
  const float sg=static_cast<float>(side);
  Mesh outer=wingFeather(0.42f,0.24f,-sg*1.95f,sg*1.00f,1.50f+h+windup,-0.10f);
  outer=mergeMeshes(outer,wingFeather(0.42f,0.24f,-sg*1.82f,sg*1.00f,1.50f+h+windup,0.f));
  place(outer,0,0,0,flash(.32f),flash(.78f),flash(.18f),.6f,.1f,-1);
 }
 // Collar (part 11): a broad disc plate. Cheeks (parts 12-13):
 // flattened ellipsoids proud of the head surface.
 place(latheMesh({{-0.03f,0.52f},{0.03f,0.52f}},8,1.f,0.95f),0,1.55f+h,0,flash(.96f),flash(.9f),flash(.72f),.8f,0.f,-1);
 place(ellipsoidMesh(0.09f,0.07f,0.05f,3,5),-0.26f,1.80f+h+headDip,0.54f,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 place(ellipsoidMesh(0.09f,0.07f,0.05f,3,5),0.26f,1.80f+h+headDip,0.54f,flash(.95f),flash(.45f),flash(.38f),.7f,0.f,-1);
 // Legs and feet (parts 14-15): tapered shin + shaped foot,
 // standing on the floor while grounded, dangling while airborne.
 Mesh leg=latheMesh({{0.02f,0.05f},{0.25f,0.038f},{0.48f,0.055f}},5);
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.09f,0.035f,0.15f,3,5),0.f,0.035f,0.06f,0));
 leg=mergeMeshes(leg,transformMesh(ellipsoidMesh(0.05f,0.03f,0.08f,3,4),0.f,0.03f,0.16f,0));
 const float legY=std::max(0.f,h-.22f);
 place(leg,-.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 place(leg,.3f,legY,.05f,flash(.95f),flash(.55f),flash(.1f),.6f,0.f,-1);
 // Enrage hackle against the broad back line; self-stunned stars
 // and the health bar unchanged from the legacy builder.
 if(boss.enraged) place(boxMesh(.12f,.14f,.34f),0,1.45f+h,-0.65f,.7f,.12f,.06f,.5f,.2f,-1);
 if(boss.selfStunned) for(int s=0;s<3;s++) {
  const float a=static_cast<float>(ticks%90)*.07f+static_cast<float>(s)*2.09f;
  m.parts.push_back(ModelPart{transformMesh(boxMesh(.1f,.1f,.1f),x+std::cos(a)*.5f,3.3f,z+std::sin(a)*.5f,0),1,1,.3f,.4f,0.f,-1});
 }
 if(showHealthBar) appendChickenHealthBar(m,x,h,z,targetHealth,maxHealth);
 return m;
}
// Fallback validation for the sculpted Phase 1 model: every part
// a valid mesh, a sane part count and footprint. A failed
// validation falls back to the legacy builder, so the Golden
// Chicken can never render blank or crash the frame on a bad mesh.
inline bool goldenPhase1Valid(const Model& m) {
 if(m.parts.size()<16 || m.parts.size()>static_cast<std::size_t>(kGoldenChickenPartBudget)) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY) || !std::isfinite(b.minZ) || !std::isfinite(b.maxZ)) return false;
 if(b.maxY-b.minY<2.0f || b.maxY-b.minY>4.0f) return false; // a chicken, not a speck or a mountain
 if(b.maxX-b.minX<1.0f || b.maxX-b.minX>4.0f) return false;
 if(b.minY<-0.01f) return false; // never below the floor
 return true;
}
// Fallback validation for the sculpted Phase 2 model: the six
// flame parts plus the 16-part core, every part a valid mesh, a
// sane footprint. The lower bound (22) is the entrance variant;
// the calm model has 23 parts with the health bar.
inline bool goldenPhase2Valid(const Model& m) {
 if(m.parts.size()<22 || m.parts.size()>static_cast<std::size_t>(kGoldenChickenPartBudget)) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY) || !std::isfinite(b.minZ) || !std::isfinite(b.maxZ)) return false;
 if(b.maxY-b.minY<2.0f || b.maxY-b.minY>4.0f) return false;
 if(b.maxX-b.minX<1.0f || b.maxX-b.minX>4.0f) return false;
 if(b.minY<-0.01f) return false;
 return true;
}
// Fallback validation for the sculpted Phase 3 model: the
// 16-part core, every part a valid mesh, a sane footprint.
inline bool goldenPhase3Valid(const Model& m) {
 if(m.parts.size()<16 || m.parts.size()>static_cast<std::size_t>(kGoldenChickenPartBudget)) return false;
 if(!modelPartsValid(m)) return false;
 const auto b=modelBounds(m);
 if(!std::isfinite(b.minX) || !std::isfinite(b.maxX) || !std::isfinite(b.minY) || !std::isfinite(b.maxY) || !std::isfinite(b.minZ) || !std::isfinite(b.maxZ)) return false;
 if(b.maxY-b.minY<2.0f || b.maxY-b.minY>4.0f) return false;
 if(b.maxX-b.minX<1.0f || b.maxX-b.minX>4.0f) return false;
 if(b.minY<-0.01f) return false;
 return true;
}
// The Golden Chicken dispatcher. Each phase builds its sculpted
// model and falls back to the legacy builder when validation
// fails; an out-of-range phase uses the legacy builder directly.
inline Model buildChickenModel(const GoldenChicken& boss,int targetHealth,int ticks,float hitFlash=0.f,bool showHealthBar=true,int maxHealth=600) {
 if(boss.phase==1) {
  Model m=buildAnimeGoldenModel(boss,targetHealth,ticks,hitFlash,showHealthBar,maxHealth);
  if(goldenPhase1Valid(m)) return m;
 } else if(boss.phase==2) {
  Model m=buildAnimePhoenixModel(boss,targetHealth,ticks,hitFlash,showHealthBar,maxHealth);
  if(goldenPhase2Valid(m)) return m;
 } else if(boss.phase==3) {
  Model m=buildAnimePoltriumphModel(boss,targetHealth,ticks,hitFlash,showHealthBar,maxHealth);
  if(goldenPhase3Valid(m)) return m;
 }
 return buildLegacyChickenModel(boss,targetHealth,ticks,hitFlash,showHealthBar,maxHealth);
}

// G6: the farewell draws the fight model itself, whitened and walking
// off, instead of the box stand-in, so defeat no longer swaps the
// model for boxes. The build is grounded (height 0: the old box path
// also snapped to the floor) with no health bar; the rise is applied
// as a vertex translation, so the flap/leg pose math cannot change
// the pose mid-farewell. white/rise/offsetX are chickenFarewell units:
// white and rise clamp to [0,1], the rise lifts the model 0.23 units
// at full rise (the old box path's lift), and offsetX walks it right.
// Colours mix toward white by the same per-channel rule the box path
// used (c + (1-c)*w), so a fully whitened model is pure white.
inline Model buildFarewellChickenModel(const GoldenChicken& boss,float white,float rise,float offsetX,int ticks) {
 GoldenChicken visual=boss; visual.height=0.f;
 Model m=buildChickenModel(visual,0,ticks,0.f,false);
 const float w=std::clamp(white,0.f,1.f),lift=.23f*std::clamp(rise,0.f,1.f);
 for(auto& part:m.parts) {
  for(auto& v:part.mesh.vertices) { v.x+=offsetX; v.y+=lift; }
  part.r+=(1.f-part.r)*w; part.g+=(1.f-part.g)*w; part.b+=(1.f-part.b)*w;
 }
 return m;
}
// The phase-transition cutscene render: the same visual-copy pattern as
// the farewell. renderPhase overrides which phase model builds (the old
// model during the fall/summon/sink beats, the new model from the
// transform on); wingsRaised renders the windup pose (Telegraph state on
// the copy only: wings up 0.3, head dipped) for the summon beat; yOffset
// translates the built vertices after validation, so the sink below the
// floor can never trip a model validator or touch gameplay height.
// With no override (renderPhase == boss.phase, no raise, zero offset)
// the result is exactly buildChickenModel with the overhead bar
// suppressed: the fight model carries no health bar, because the
// top-of-screen HUD bar is the boss bar (the same suppression the
// entrance, the regional rematch, and the domain show already use).
inline Model buildTransitionChickenModel(const GoldenChicken& boss,int targetHealth,int ticks,float hitFlash,int maxHealth,int renderPhase,bool wingsRaised,float yOffset) {
 GoldenChicken visual=boss; visual.phase=renderPhase;
 if(wingsRaised) visual.state=BossState::Telegraph;
 Model m=buildChickenModel(visual,targetHealth,ticks,hitFlash,false,maxHealth);
 if(yOffset!=0.f) for(auto& part:m.parts) for(auto& v:part.mesh.vertices) v.y+=yOffset;
 return m;
}
} // namespace ramen
