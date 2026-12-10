#pragma once
#include "models.h"
#include "walk_cycle.h"
namespace ramen {
// Only attributes which change player geometry/materials belong in the key.
// Position, walk bob and facing are vertex-shader transforms, not cache dirtiness.
// showHealth is in the key so the cached model rebuilds when a fight starts
// or ends: the health bar parts exist only while it is true.
// The expression is in the key (element 10) so the cached model rebuilds
// when the face changes: the derivation is a pure function of the other
// key inputs plus the victory flag, so the face can never go stale.
// Continuous bar values and the breathing step are NOT in the key:
// resident builds carry the health, charge, and revive fills at
// full width under pose tags 17-19 and the shader scales them from
// per-frame uniforms, and the breath lift rides its own uniform
// (upper-body y on tags 1, 5, 6 only; actor.z stays walk bob, so
// the lift never swings the limbs). What stays
// is every discrete geometry change: the low-health bit (fill
// colour and diamond flip at the threshold), the revive-active bit
// (the bar part exists only while reviving), poison doses, dodge,
// guard, expression, connection, and showHealth.
// Key history: 10 floats at the 12-player build, 11 with the Stage B
// expression, 12 with the Stage E breathing step; elements 1, 3, 5,
// and 11 became discrete or neutral when the bars went resident.
using ActorKey = std::array<float, 12>;
inline ActorKey actorKey(const Player &p, bool showHealth, bool bossDefeated = false, int breathStep = 0, bool walkingLayout = false) {
  (void)breathStep; // the lift rides the bob uniform, never the key
  return {p.connected ? 1.f : 0.f,
          static_cast<float>(p.health) < kPlayerHealthLowThreshold ? 1.f : 0.f, // element 1: low-health bit (fill colour + diamond)
          float(p.poisonDoses),
          p.reviveTicks > 0 ? 1.f : 0.f, // element 3: revive-active bit (the bar part exists only while reviving)
          (p.charging ? 1.f : 0.f) + (p.guarding ? 2.f : 0.f), // element 4: charging bit 1, guarding bit 2 (the guard pose and ring)
          0.f, // element 5: charge progress is a shader uniform now
          p.dodgeTime > 0 ? 1.f : 0.f,
          p.dodgeX,
          p.dodgeZ,
          showHealth ? 1.f : 0.f,
          static_cast<float>(playerExpression(p, showHealth, bossDefeated)),
          walkingLayout ? 1.f : 0.f};
}
// Per-frame bar fractions for the resident fills (tags 17-19),
// matching the builders' width formulas exactly.
inline std::array<float, 3> actorBarFractions(const Player &p, int maxHealth = 100) {
  // Fight readability depth 2: health reads against the build max
  // (playerHealthFraction), and every fraction clamps to the track
  // so the shader scale can never spill past the backdrop.
  return {playerHealthFraction(p.health, maxHealth),
          std::clamp(p.chargeTime, 0.f, 1.f),
          std::clamp(static_cast<float>(p.reviveTicks) / 90.f, 0.f, 1.f)};
}
inline Player actorBase(Player p) {
  p.x = p.z = p.vx = p.vz = p.facingX = p.facingZ = 0;
  return p;
}
inline float actorBob(const Player &p, int ticks) {
  return p.health > 0 && (p.vx != 0 || p.vz != 0) ? .03f * std::sin(float(ticks) * .3f) : 0;
}
// Vertex-shader transform tags, by part index in buildPlayerModel's
// living layout (0 torso, 1 head, 2 left leg, 3 right leg, 4 held egg,
// 5 left arm, 6 right arm, 7 apron, 8 face, 9 headwear, 10 back item,
// then the health backdrop and fill only when showHealth is true, then
// the number and status parts; downed models are all tag 0). The
// anime-figure layout (Stage B, June only) adds part 11 (hair) after
// the back item; animeLayout selects that layout, and the health and
// later parts shift by one but keep tag 0, so the shift is harmless.
// Tag 1 bobs and rotates with facing (torso, head, apron, face, headwear,
// back item, hair); tag 2 is the held egg (facing offset); tags 3/4 swing
// the legs with/against actor.z; tags 5/6 swing the arms against/with
// actor.z and bob. Health, number and status parts are tag 0: they
// stay readable and never rotate, so the health bar's presence never
// shifts a tagged part's index.
inline int actorPartTag(size_t part, bool living, bool animeLayout = false) {
  if(!living) return 0;
  switch(part) {
    case 0: case 1: case 7: case 8: case 9: case 10: return 1;
    case 11: return animeLayout ? 1 : 0;
    case 4: return 2;
    case 2: return 3;
    case 3: return 4;
    case 5: return 5;
    case 6: return 6;
    default: return 0;
  }
}
inline float actorShade(float shade, int tag) {
  return tag == 0 ? shade : -static_cast<float>(2 * tag - 1) - shade;
}
// A part's explicit poseTag (resident bar fills, tags 17-19) wins
// over the index-derived tag; every other part keeps its index tag.
inline int actorTagForPart(const ModelPart &part, size_t index, bool living, bool animeLayout = false) {
  return part.poseTag > 0 ? part.poseTag : actorPartTag(index, living, animeLayout);
}

inline WalkPose playerWalkPose(int slot,const WalkCycle& cycle,bool reducedMotion) {
  float bodyScale,width,headScale;
  animeSilhouetteScales(kCharacterTemplates.at(static_cast<std::size_t>(slot)).silhouette,bodyScale,width,headScale);
  return walkingPose(cycle,bodyScale,reducedMotion);
}

inline Model walkingPlayerBase(int slot,const Player& player) {
  Model model=buildPlayerModel(slot,actorBase(player),0,false);
  for(std::size_t i=0;i<model.parts.size();++i) {
    const int tag=actorPartTag(i,true,true);
    if(tag==1) model.parts[i].poseTag=20;
    if(tag>=3 && tag<=6) model.parts[i].poseTag=18+tag;
  }
  return model;
}

// CPU fallback for the same local deformation used by both GPU backends.
inline Model posedWalkingPlayer(int slot,const Player& player,const WalkPose& pose,float breath) {
  Model model=walkingPlayerBase(slot,player);
  const float yaw=std::atan2(player.facingX,player.facingZ);
  const float bodyLift=(pose.leftLift+pose.rightLift)*.24f+breath;
  for(std::size_t i=0;i<model.parts.size();++i) {
    auto& part=model.parts[i];
    const int tag=actorTagForPart(part,i,true,true);
    if(tag==21 || tag==22) {
      const float hip=.72f*pose.bodyScale;
      const float lift=tag==21?pose.leftLift:pose.rightLift;
      const float swing=tag==21?pose.swing:-pose.swing;
      for(auto& v:part.mesh.vertices) {
        const float weight=std::clamp(1.f-v.y/hip,0.f,1.f);
        v.y+=weight*lift;
        v.z+=weight*swing;
        if(weight>0.f && weight<1.f) {
          v.ny=(v.ny+swing/hip*v.nz)/(1.f-lift/hip);
          const float length=std::sqrt(v.nx*v.nx+v.ny*v.ny+v.nz*v.nz);
          v.nx/=length; v.ny/=length; v.nz/=length;
        }
      }
    } else if(tag==23 || tag==24) {
      const float shoulder=1.12f*pose.bodyScale;
      const float angle=(tag==23?-1.f:1.f)*pose.swing*1.7f;
      for(auto& v:part.mesh.vertices) v.y-=shoulder;
      part.mesh=rotateMeshX(part.mesh,-angle);
      for(auto& v:part.mesh.vertices) v.y+=shoulder;
    }
    const bool upper=tag==20 || tag==23 || tag==24;
    const float eggOffset=tag==2?.6f:0.f;
    part.mesh=transformMesh(std::move(part.mesh),player.x+eggOffset*player.facingX,
                            upper?bodyLift:0.f,player.z+eggOffset*player.facingZ,tag>=20?yaw:0.f);
    part.poseTag=0;
  }
  return model;
}
} // namespace ramen
