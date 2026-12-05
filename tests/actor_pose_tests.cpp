#include "gameplay/actor_pose.h"
#include "gameplay/opening.h"
#include "gameplay/renderer_v5_types.h"
#include "gameplay/world.h"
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
    // Resident bars: continuous values never rebuild. Health moves
    // inside one side of the low threshold, charge progress, revive
    // progress, and the breath step all leave the key unchanged;
    // crossing the threshold rebuilds (fill colour and diamond).
    p.health = 80;
    p.reviveTicks = 37;
    auto barKey = actorKey(p,true);
    p.health = 90;
    require(barKey == actorKey(p,true));
    p.health = 34;
    require(barKey != actorKey(p,true));
    p.health = 80;
    p.chargeTime = .9f;
    require(barKey == actorKey(p,true));
    p.reviveTicks = 80;
    require(barKey == actorKey(p,true));
    p.reviveTicks = 0;
    require(barKey != actorKey(p,true)); // the revive bar part leaves the model
    require(actorKey(p,true,false,3) == actorKey(p,true,false,9));
  }
  // Resident equivalence: a resident base build (full-width fills,
  // breath step 0) under the shader replica (bar scale by fraction,
  // breath lift as the breath uniform's upper-body y) reproduces the direct build at the same
  // state and breath step, vertex for vertex.
  for (int slot : {0, 1, 4, 7}) {
    Player p;
    p.connected = true;
    p.health = 62;
    p.x = 1.5f; p.z = -2.f;
    p.facingX = .6f; p.facingZ = .8f;
    p.charging = true; p.chargeTime = .45f;
    p.reviveTicks = 37;
    const int step = 5;
    auto expected = buildPlayerModel(slot, p, 0, true, false, step);
    auto base = buildPlayerModel(slot, actorBase(p), 0, true, false, 0, true);
    require(expected.parts.size() == base.parts.size());
    const auto bars = actorBarFractions(p);
    const float bob = breathLift(step); // idle: actorBob is 0
    for (size_t part = 0; part < base.parts.size(); part++) {
      const int tag = actorTagForPart(base.parts[part], part, true, usesAnimeFigure(slot));
      for (size_t i = 0; i < base.parts[part].mesh.vertices.size(); i++) {
        auto v = base.parts[part].mesh.vertices[i];
        if (tag == 17) v.x *= bars[0];
        else if (tag == 18) v.x *= bars[1];
        else if (tag == 19) v.x *= bars[2];
        if (tag == 1 || (tag >= 3 && tag <= 6)) {
          const float len = std::sqrt(p.facingX * p.facingX + p.facingZ * p.facingZ);
          const float c = p.facingZ / len, s = p.facingX / len;
          const float rx = v.x * c + v.z * s, rz = -v.x * s + v.z * c;
          v.x = rx; v.z = rz;
        }
        v.x += p.x + (tag == 2 ? p.facingX * .6f : 0);
        v.z += p.z + (tag == 2 ? p.facingZ * .6f : 0);
        if (tag == 1 || tag == 5 || tag == 6) v.y += bob;
        auto e = expected.parts[part].mesh.vertices[i];
        require(std::abs(v.x - e.x) < .00001f && std::abs(v.y - e.y) < .00001f &&
                std::abs(v.z - e.z) < .00001f);
      }
    }
  }
  {
    MarketOpening opening=MarketOpening::newGame();
    std::array<Input,12> input{};
    input[0].connected=true; input[0].x=1.f;
    opening.walkers[0].x=6.6f;
    opening.stepWalking(input,1);
    require(opening.walkCycles[0].weight==0.f);
    input[0].x=-1.f;
    for(int i=0;i<5;++i) opening.stepWalking(input,1);
    require(opening.walkCycles[0].facingX<-.99f && opening.walkCycles[0].weight>.95f);
    input[0].x=0.f;
    const float stoppedPhase=opening.walkCycles[0].phase;
    for(int i=0;i<5;++i) opening.stepWalking(input,1);
    require(opening.walkCycles[0].phase==stoppedPhase && opening.walkCycles[0].weight==0.f);

    DistrictWorld world;
    world.enter(1u<<11);
    input[11].connected=true; input[11].z=-1.f;
    world.step(input,1u<<11);
    require(world.walkCycles[11].weight>0.f && world.walkCycles[11].facingZ<-.99f);
    require(world.walkCycles[0].weight==0.f);
    input[11].dodge=true;
    world.step(input,1u<<11);
    require(world.scooters[11].riding && world.walkCycles[11].weight==0.f);
    world.enter(1u<<11);
    require(world.walkCycles[11].phase==0.f);
  }
  {
    WalkCycle cycle;
    cycle.phase=1.5707963f; cycle.weight=1.f;
    Player player;
    player.health=100; player.connected=true; player.facingZ=1.f;
    for(int slot=0;slot<12;++slot) {
      const auto pose=playerWalkPose(slot,cycle,false);
      const auto lifted=posedWalkingPlayer(slot,player,pose,0.f);
      require(meshBounds(lifted.parts[2].mesh).minY>.10f);
      require(std::abs(meshBounds(lifted.parts[3].mesh).minY)<.001f);
      require(modelPartsValid(lifted));
      const auto still=posedWalkingPlayer(slot,player,playerWalkPose(slot,cycle,true),0.f);
      require(std::abs(meshBounds(still.parts[2].mesh).minY)<.001f);
      const auto base=walkingPlayerBase(slot,player);
      const auto packed=v5::packModelSplitStream(base,v5::TagSource::ResidentPlayer,true,true);
      for(int tag:{20,21,22,23,24}) {
        require(std::any_of(packed.pos.begin(),packed.pos.end(),[&](const auto& v){return v.poseTag==tag;}));
      }
      require(actorKey(player,false,false,0,true)!=actorKey(player,false,false,0,false));
    }
  }
  std::cout << checks << " actor pose checks passed\n";
}
