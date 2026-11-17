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
    for (int tag = 0; tag < 4; tag++) {
      float encoded = actorShade(shade, tag), decoded = encoded <= -5   ? -encoded - 5
                                                        : encoded <= -3 ? -encoded - 3
                                                        : encoded <= -1 ? -encoded - 1
                                                                        : encoded;
      require(std::abs(decoded - shade) < .000001f);
    }
  {
    Player still{};
    still.health=100; still.vx=0; still.vz=0;
    require(actorBob(still,10)==0);
    Player moving{};
    moving.health=100; moving.vx=.5f; moving.vz=0;
    require(actorBob(moving,5)!=0);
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
    auto expected = buildPlayerModel(state % 4, p, state * 31,true),
         base = buildPlayerModel(state % 4, actorBase(p), 0,true);
    require(expected.parts.size() == base.parts.size());
    for (size_t part = 0; part < base.parts.size(); part++) {
      require(expected.parts[part].r == base.parts[part].r &&
              expected.parts[part].g == base.parts[part].g &&
              expected.parts[part].b == base.parts[part].b);
      auto tag = actorPartTag(part, p.health > 0, usesAnimeFigure(state % 4));
      // The shader-equivalent transform of a cached (base) vertex: walk
      // swing in local space, facing rotation about the player origin,
      // translation, bob, and the held-egg facing offset.
      auto shaderVertex = [&](MeshVertex v) {
        const float bob = actorBob(p, state * 31);
        if(tag == 3) v.z += 4.f * bob;
        else if(tag == 4) v.z -= 4.f * bob;
        else if(tag == 5) v.z -= 3.f * bob;
        else if(tag == 6) v.z += 3.f * bob;
        if(tag == 1 || tag >= 3) {
          const float len = std::sqrt(p.facingX * p.facingX + p.facingZ * p.facingZ);
          if(len > .001f) {
            const float c = p.facingZ / len, s = p.facingX / len;
            const float rx = v.x * c + v.z * s, rz = -v.x * s + v.z * c;
            v.x = rx; v.z = rz;
            const float nrx = v.nx * c + v.nz * s, nrz = -v.nx * s + v.nz * c;
            v.nx = nrx; v.nz = nrz;
          }
        }
        v.x += p.x + (tag == 2 ? p.facingX * .6f : 0);
        v.z += p.z + (tag == 2 ? p.facingZ * .6f : 0);
        if(tag == 1 || tag == 5 || tag == 6) v.y += bob;
        return v;
      };
      for (size_t i = 0; i < base.parts[part].mesh.vertices.size(); i++) {
        auto v = shaderVertex(base.parts[part].mesh.vertices[i]);
        auto e = expected.parts[part].mesh.vertices[i];
        require(std::abs(v.x - e.x) < .00001f && std::abs(v.y - e.y) < .00001f &&
                std::abs(v.z - e.z) < .00001f);
        require(std::abs(v.nx - e.nx) < .00001f && v.ny == e.ny &&
                std::abs(v.nz - e.nz) < .00001f && v.shade == e.shade);
      }
    }
    auto key = actorKey(p,true);
    p.x += 1;
    p.z -= 2;
    p.vx += .1f;
    p.facingX = -1;
    require(key == actorKey(p,true));
    require(key != actorKey(p,false)); // the flag alone changes the key, so the cache rebuilds on fight entry/exit
    p.health--;
    require(key != actorKey(p,true));
  }
  std::cout << checks << " actor pose checks passed\n";
}
