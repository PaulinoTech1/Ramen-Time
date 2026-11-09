#pragma once
#include "models.h"
namespace ramen {
// Only attributes which change player geometry/materials belong in the key.
// Position, walk bob and facing are vertex-shader transforms, not cache dirtiness.
using ActorKey = std::array<float, 9>;
inline ActorKey actorKey(const Player &p) {
  return {p.connected ? 1.f : 0.f,
          float(p.health),
          float(p.poisonDoses),
          float(p.reviveTicks),
          p.charging ? 1.f : 0.f,
          p.charging ? p.chargeTime : 0.f,
          p.dodgeTime > 0 ? 1.f : 0.f,
          p.dodgeX,
          p.dodgeZ};
}
inline Player actorBase(Player p) {
  p.x = p.z = p.vx = p.vz = p.facingX = p.facingZ = 0;
  return p;
}
inline float actorBob(const Player &p, int ticks) {
  return p.health > 0 && (p.vx != 0 || p.vz != 0) ? .03f * std::sin(float(ticks) * .3f) : 0;
}
inline int actorPartTag(size_t part, bool living) {
  return !living ? 0 : part < 2 ? 1 : part == 4 ? 2 : 0;
}
inline float actorShade(float shade, int tag) {
  return tag == 1 ? -1.f - shade : tag == 2 ? -3.f - shade : shade;
}
} // namespace ramen
