// Guard (Operation Big Screen D6 / Operation Make It Work section 7):
// L1 is a held native Guard input, not a soy-menu shortcut. Holding it
// braces the player: direct boss damage is halved, no egg leaves a
// guarding hand, and a charged release is deferred (never lost) until
// Guard lifts. Guard never reduces poison, burn, or hazard damage, never
// blocks movement, and never sticks through cancel, disconnect, or stun.
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include "../gameplay/boss_encounter.h"
#include "../gameplay/bosses/rail_conductor.h"
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
// Drive a RailConductor to a chosen attack's Execute phase.
static void forceExecute(RailConductor& w,RailAttack a,int elapsed) {
 w.state=BossState::Execute; w.attack=a; w.timer=10; w.elapsed=elapsed; w.hitMask=0; w.impact=false;
 if(a==RailAttack::DepartureWindow) { w.laneX[0]=-3.f; w.laneX[1]=0; w.laneX[2]=3.f; }
 if(a==RailAttack::PlatformTransfer) { w.corridorX[0]=-1.5f; w.corridorX[1]=1.5f; w.impact=true; }
 if(a==RailAttack::MissedConnection) { w.strikeX=0; w.strikeZ=-2; w.strikeArmed=true; }
}
// Force a Cluck hit on P1 with a baseline build. Returns the damage taken.
static int cluckHit(bool guard) {
 Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
 a.players[0].connected=true; a.players[0].present=true;
 a.players[0].x=0; a.players[0].z=-2; a.players[0].health=100;
 a.build[0]=computePlayerBuild(atLevel(1),startingLoadout());
 a.boss.state=BossState::Execute; a.boss.attack=BossAttack::Cluck;
 a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=true;
 auto in=idle(); in[0].guard=guard;
 a.step(in);
 return 100-a.players[0].health;
}
static bool anyEggActive(const Arena& a) {
 for(const auto& e:a.eggs) if(e.active) return true;
 return false;
}
int main() {
 // --- Guard halves regional boss damage (Departure Window: 20 -> 10) ---
 {
  RailConductorEncounter e{BossId::RailConductor,550,350,1};
  auto& w=e.boss; auto& p0=e.arena.players[0];
  forceExecute(w,RailAttack::DepartureWindow,59);
  p0.x=0; p0.z=3.5f; // on the center lane
  e.step(idle());
  require(p0.health==80,"an unguarded player on a lane takes the full 20");
  RailConductorEncounter g{BossId::RailConductor,550,350,1};
  auto& wg=g.boss; auto& q0=g.arena.players[0];
  forceExecute(wg,RailAttack::DepartureWindow,59);
  q0.x=0; q0.z=3.5f;
  auto guard=idle(); guard[0].guard=true;
  g.step(guard);
  require(q0.health==90,"a guarding player on a lane takes 10 (20 halved, rounded down)");
  require(g.arena.players[0].guarding,"the Arena records the guard for the tick");
 }
 // --- Guard halves opening boss damage (Cluck: 41 -> 20) ---
 {
  require(cluckHit(false)==41,"baseline Cluck deals 41");
  require(cluckHit(true)==20,"a guarding player takes 20 from Cluck (41 halved, rounded down)");
 }
 // --- Guard blocks the egg throw, and only the throw ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.players[0].x=0; a.players[0].z=0; a.players[0].inventory=12;
  a.boss.x=0; a.boss.z=-2; a.boss.height=0;
  auto fire=idle(); fire[0].fire=true; fire[0].aimX=0; fire[0].aimZ=-1; fire[0].guard=true;
  a.step(fire);
  require(!anyEggActive(a),"no egg leaves a guarding hand");
  require(a.players[0].inventory==12,"a guarded throw spends no egg");
  auto free=idle(); free[0].fire=true; free[0].aimX=0; free[0].aimZ=-1;
  a.step(free);
  require(anyEggActive(a),"the same throw works once Guard lifts");
  require(a.players[0].inventory==11,"an unguarded throw spends one egg");
 }
 // --- Guard does not block movement ---
 {
  auto walk=[](bool guard) {
   Arena a{false}; a.setPresence(1);
   a.players[0].connected=true; a.players[0].present=true;
   a.players[0].x=0; a.players[0].z=0; a.players[0].health=100;
   auto in=idle(); in[0].x=1; in[0].guard=guard;
   for(int t=0;t<30;t++) a.step(in);
   return a.players[0].x;
  };
  const float guarded=walk(true), free=walk(false);
  require(guarded>1.f,"a guarding player still walks");
  require(guarded==free,"Guard changes nothing about movement (a brace, not a root)");
 }
 // --- A guarded charge release is deferred, never lost ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.players[0].x=0; a.players[0].z=0; a.players[0].inventory=12;
  a.boss.x=0; a.boss.z=-2; a.boss.height=0;
  auto charge=idle(); charge[0].charge=true; charge[0].aimX=0; charge[0].aimZ=-1;
  for(int t=0;t<70;t++) a.step(charge);
  require(a.players[0].charging && a.players[0].chargeTicks==60,"the egg is fully charged after 70 ticks");
  auto releaseGuarded=idle(); releaseGuarded[0].guard=true; releaseGuarded[0].aimX=0; releaseGuarded[0].aimZ=-1;
  a.step(releaseGuarded);
  require(a.players[0].charging && a.players[0].chargeTicks==60,"releasing R2 while guarding keeps the full charge");
  require(!anyEggActive(a) && a.players[0].inventory==12,"no egg leaves while the guarded release is deferred");
  auto releaseFree=idle(); releaseFree[0].aimX=0; releaseFree[0].aimZ=-1;
  a.step(releaseFree);
  require(!a.players[0].charging,"the charge releases once Guard lifts");
  require(anyEggActive(a) && a.players[0].inventory==11,"the deferred charge throws a full egg");
 }
 // --- Cancel, disconnect, and stun all clear the guard ---
 {
  Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
  a.players[0].connected=true; a.players[0].present=true;
  a.players[0].x=0; a.players[0].z=0; a.players[0].health=100;
  auto guard=idle(); guard[0].guard=true;
  a.step(guard);
  require(a.players[0].guarding,"holding Guard braces the player");
  auto cancel=idle(); cancel[0].guard=true; cancel[0].cancel=true;
  a.step(cancel);
  require(!a.players[0].guarding,"Circle (cancel) clears the guard the same tick");
  a.step(guard);
  require(a.players[0].guarding,"Guard re-braces after the cancel");
  auto drop=idle(); drop[0].guard=true; drop[0].connected=false;
  a.step(drop);
  require(!a.players[0].guarding,"a disconnect clears the guard (no stuck brace)");
  Arena s{true}; s.setPresence(1); s.targetHealth=600; s.phaseMaxHealth=600;
  s.players[0].connected=true; s.players[0].present=true;
  s.players[0].x=0; s.players[0].z=0; s.players[0].health=100; s.players[0].stunTicks=10;
  auto stunned=idle(); stunned[0].guard=true;
  s.step(stunned);
  require(!s.players[0].guarding,"a stunned player does not guard");
 }
 // --- Guard does not reduce poison damage over time ---
 {
  auto poisonTick=[](bool guard) {
   Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
   a.players[0].connected=true; a.players[0].present=true;
   a.players[0].x=0; a.players[0].z=3.5f; a.players[0].health=100;
   a.players[0].poisonDoses=1; a.players[0].poisonTicks=29;
   auto in=idle(); in[0].guard=guard;
   a.step(in);
   return a.players[0].health;
  };
  require(poisonTick(true)==99,"a guarding poisoned player still takes the 1 HP dose tick");
  require(poisonTick(false)==99,"the unguarded dose tick is identical (Guard never touches poison)");
 }
 // --- Guard is per-player: one guarding teammate does not shield the rest ---
 {
  RailConductorEncounter e{BossId::RailConductor,550,350,15};
  auto& w=e.boss; auto& a=e.arena;
  forceExecute(w,RailAttack::DepartureWindow,59);
  a.players[0].x=-3; a.players[0].z=3.5f; // left lane, unguarded
  a.players[1].x=0; a.players[1].z=3.5f; // center lane, guarding
  a.players[2].x=3; a.players[2].z=3.5f; // right lane, unguarded
  a.players[3].x=-3; a.players[3].z=2.0f; // left lane, unguarded
  auto in=idle(); in[1].guard=true;
  e.step(in);
  require(a.players[0].health==80,"P1 takes the full 20");
  require(a.players[1].health==90,"P2 takes 10 while guarding");
  require(a.players[2].health==80,"P3 takes the full 20");
  require(a.players[3].health==80,"P4 takes the full 20");
  require(a.players[1].guarding && !a.players[0].guarding && !a.players[2].guarding && !a.players[3].guarding,"only the guarding slot reports guarding");
 }
 std::cout<<"guard: ALL GREEN ("<<checks<<" checks)\n";
 return 0;
}
