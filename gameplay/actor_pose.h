#pragma once
#include "models.h"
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
inline ActorKey actorKey(const Player &p, bool showHealth, bool bossDefeated = false, int breathStep = 0) {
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
          0.f}; // element 11: breathing rides the bob uniform now
}
// Per-frame bar fractions for the resident fills (tags 17-19),
// matching the builders' width formulas exactly.
inline std::array<float, 3> actorBarFractions(const Player &p) {
  return {static_cast<float>(p.health) / 100.f, p.chargeTime, static_cast<float>(p.reviveTicks) / 90.f};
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
} // namespace ramen
