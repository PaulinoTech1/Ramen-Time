// Phase 3 poison pools (Pixel feedback, Boss 2026-11-08): a peck that lands
// in Phase 3 leaves a toxic pool. Standing in it adds a poison dose (cap 2)
// and deals 4 damage per 30-tick hazard cooldown. No pool in Phase 1/2.
#include <cmath>
#include <iostream>
#include "../gameplay/arena.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void startAttack(Arena& a,BossAttack attack) {
 a.boss.state=BossState::Telegraph; a.boss.attack=attack; a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=false;
}
static int poolCount(const Arena& a) { int n=0; for(int h=0;h<4;h++) if(a.boss.hazardActive[h] && a.boss.hazardPoison[h]) n++; return n; }
int main() {
 // A Phase 3 Peck plants a poison pool at the impact point (x+dir, z+dir).
 {
  Arena a(true); a.finalPhase=3; a.setPresence(1);
  a.boss.phase=3; a.boss.x=0; a.boss.z=0; a.boss.directionX=1; a.boss.directionZ=0;
  startAttack(a,BossAttack::Peck);
  auto in=idle(); a.step(in); a.step(in); // enter Execute, then impact at elapsed==1
  require(poolCount(a)==1,"a Phase 3 Peck plants one poison pool");
  require(a.boss.hazardX[0]==1.f && a.boss.hazardZ[0]==0.f,"the pool is at the peck impact point");
  require(a.boss.hazardTimer[0]==180,"the pool lasts 180 ticks");
 }
 // The pool expires after ~180 ticks (phase dropped to 1 so a later peck
 // cannot plant a fresh pool and make this flaky).
 {
  Arena a(true); a.finalPhase=3; a.setPresence(1);
  a.boss.phase=3; a.boss.x=0; a.boss.z=0; a.boss.directionX=1; a.boss.directionZ=0;
  startAttack(a,BossAttack::Peck);
  auto in=idle(); a.step(in); a.step(in);
  require(poolCount(a)==1,"pool planted");
  a.boss.phase=1;
  for(int t=0;t<185;t++) { a.players[0].health=100; a.step(in); } // keep the idle player alive: this block measures pool expiry, not survival (retune, Boss 2026-11-19: the new attack mix kills the idle player at t=125, and boss.step returns before the hazard-expiry loop with no living players, freezing the timer at 54)
  require(poolCount(a)==0,"the pool expires after 180 ticks");
 }
 // Standing in a pool adds a poison dose and deals damage.
 {
  Arena a(true); a.finalPhase=3; a.setPresence(1);
  a.boss.phase=3; a.boss.x=0; a.boss.z=0; a.boss.directionX=1; a.boss.directionZ=0;
  startAttack(a,BossAttack::Peck);
  auto in=idle(); a.step(in); a.step(in);
  require(poolCount(a)==1,"pool planted");
  a.players[0].x=1; a.players[0].z=0; a.players[0].poisonDoses=0; a.players[0].health=100;
  for(int t=0;t<35;t++) a.step(in);
  require(a.players[0].poisonDoses>=1,"standing in a pool adds a poison dose");
  require(a.players[0].health<=96,"standing in a pool deals damage (4 per cooldown)");
 }
 // No pool in Phase 1 or Phase 2.
 {
  Arena a(true); a.finalPhase=1; a.setPresence(1);
  a.boss.phase=1; a.boss.x=0; a.boss.z=0; a.boss.directionX=1; a.boss.directionZ=0;
  startAttack(a,BossAttack::Peck);
  auto in=idle(); a.step(in); a.step(in);
  require(poolCount(a)==0,"no pool in Phase 1");
  Arena b(true); b.finalPhase=2; b.setPresence(1);
  b.boss.phase=2; b.boss.x=0; b.boss.z=0; b.boss.directionX=1; b.boss.directionZ=0;
  startAttack(b,BossAttack::Peck);
  b.step(in); b.step(in);
  require(poolCount(b)==0,"no pool in Phase 2");
 }
 std::cout<<"poison_pool: "<<checks<<" checks passed\n";
 return 0;
}
