#include "gameplay/actor_pose.h"
#include <cstdlib>
#include <iostream>
using namespace ramen;
static int checks;
static void require(bool b) {
  ++checks;
  if (!b)
    std::abort();
}
int main() {
  for (float shade : {0.f, .2f, .8f, 1.f})
    for (int tag = 0; tag < 3; tag++) {
      float encoded = actorShade(shade, tag), decoded = encoded <= -3   ? -encoded - 3
                                                        : encoded <= -1 ? -encoded - 1
                                                                        : encoded;
      require(std::abs(decoded - shade) < .000001f);
    }
  for (int state = 0; state < 24; state++) {
    Player p;
    p.connected = (state % 2) == 0;
    p.health = state == 0 ? 0 : 21 + state;
    p.x = float(state) - 10;
    p.z = float(state % 7) - 3;
    p.vx = state % 3 == 0 ? .1f : 0;
    p.facingX = .6f;
    p.facingZ = .8f;
    p.poisonDoses = state % 3;
    p.reviveTicks = state % 5;
    p.charging = state % 4 == 0;
    p.chargeTime = .3f;
    p.dodgeTime = float(state % 4);
    p.dodgeX = .7f;
    p.dodgeZ = -.2f;
    auto expected = buildPlayerModel(state % 4, p, state * 31),
         base = buildPlayerModel(state % 4, actorBase(p), 0);
    require(expected.parts.size() == base.parts.size());
    for (size_t part = 0; part < base.parts.size(); part++) {
      require(expected.parts[part].r == base.parts[part].r &&
              expected.parts[part].g == base.parts[part].g &&
              expected.parts[part].b == base.parts[part].b);
      auto tag = actorPartTag(part, p.health > 0);
      for (size_t i = 0; i < base.parts[part].mesh.vertices.size(); i++) {
        auto v = base.parts[part].mesh.vertices[i], e = expected.parts[part].mesh.vertices[i];
        v.x += p.x + (tag == 2 ? p.facingX * .6f : 0);
        v.z += p.z + (tag == 2 ? p.facingZ * .6f : 0);
        v.y += tag == 1 ? actorBob(p, state * 31) : 0;
        require(std::abs(v.x - e.x) < .00001f && std::abs(v.y - e.y) < .00001f &&
                std::abs(v.z - e.z) < .00001f);
        require(v.nx == e.nx && v.ny == e.ny && v.nz == e.nz && v.shade == e.shade);
      }
    }
    auto key = actorKey(p);
    p.x += 1;
    p.z -= 2;
    p.vx += .1f;
    p.facingX = -1;
    require(key == actorKey(p));
    p.health--;
    require(key != actorKey(p));
  }
  std::cout << checks << " actor pose checks passed\n";
}
