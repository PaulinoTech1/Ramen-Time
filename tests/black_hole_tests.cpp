// Phase 2 black hole (Pixel feedback, Boss 2026-11-08): the chicken creates
// a small black hole that sucks players in. Pull-only (no damage); dodging
// twice escapes its orbit. The well is a Phase 2-only attack, planted at the
// chicken when BlackHole enters Execute, and it clears when the attack ends,
// on phase change, and on defeat.
#include <cmath>
#include <iostream>
#include "../gameplay/arena.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
// Force the boss into the given attack's Telegraph (timer 1) so the next
// step enters Execute, planting the well like the real transition.
static void startAttack(Arena& a,BossAttack attack) {
 a.boss.state=BossState::Telegraph; a.boss.attack=attack; a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=false;
}
static float dist(float x,float z,float bx,float bz) { float dx=x-bx,dz=z-bz; return std::sqrt(dx*dx+dz*dz); }
int main() {
 // The well plants at the chicken when BlackHole enters Execute.
 {
  Arena a(true); a.finalPhase=2; a.setPresence(1);
  a.boss.phase=2; a.boss.x=1; a.boss.z=-1;
  startAttack(a,BossAttack::BlackHole);
  auto in=idle(); a.step(in);
  require(a.boss.blackHoleActive,"the well is active in Execute");
  require(a.boss.blackHoleX==1.f && a.boss.blackHoleZ==-1.f,"the well plants at the chicken");
  require(a.boss.attack==BossAttack::BlackHole && a.boss.state==BossState::Execute,"BlackHole executes");
 }
 // Pull-only: a stationary player is dragged in, takes no damage.
 {
  Arena a(true); a.finalPhase=2; a.setPresence(1);
  a.boss.phase=2; a.boss.x=0; a.boss.z=0;
  startAttack(a,BossAttack::BlackHole);
  auto in=idle(); a.step(in); // enter Execute, plant the well
  a.players[0].x=2; a.players[0].z=0; // 2.0 from the well
  a.boss.x=6;a.boss.z=4; // Isolate well damage from the separately tested body flames.
  float d0=dist(a.players[0].x,a.players[0].z,0,0);
  for(int t=0;t<30;t++) a.step(in);
  float d1=dist(a.players[0].x,a.players[0].z,0,0);
  require(d1<d0,"a stationary player is pulled toward the well");
  require(d1<1.2f,"the pull drags the player toward the well center");
  require(a.players[0].health==100,"the well deals no damage");
 }
 // Two dodges escape: a player at the well who dodges twice (stick held away
 // from the well) ends outside the radius.
 {
  Arena a(true); a.finalPhase=2; a.setPresence(1);
  a.boss.phase=2; a.boss.x=0; a.boss.z=0;
  startAttack(a,BossAttack::BlackHole);
  auto in=idle(); a.step(in);
  a.players[0].x=1; a.players[0].z=0; // 1.0 from the well
  auto away=idle(); away[0].x=1; away[0].z=0; away[0].dodge=true;
  a.step(away); // dodge 1
  away[0].dodge=false;
  for(int t=0;t<40;t++) a.step(away); // cooldown (0.65s = 39 ticks) + walking away
  away[0].dodge=true; a.step(away); // dodge 2
  away[0].dodge=false;
  for(int t=0;t<10;t++) a.step(away);
  float d=dist(a.players[0].x,a.players[0].z,0,0);
  require(d>GoldenChicken::kBlackHoleRadius,"two dodges escape the well");
 }
 // The well clears when the attack ends, on phase change, and on defeat.
 {
  GoldenChicken b; b.phase=2; b.blackHoleActive=true; b.blackHoleX=1; b.blackHoleZ=2;
  b.enterRecovery();
  require(!b.blackHoleActive,"the well clears in Recovery");
  b.blackHoleActive=true; b.enterPhoenix();
  require(!b.blackHoleActive,"the well clears on phase change");
  b.blackHoleActive=true; b.defeat();
  require(!b.blackHoleActive,"the well clears on defeat");
 }
 // BlackHole is a Phase 2-only selection.
 {
  std::array<CombatantView,12> v{}; v[0]={0,2,true}; std::array<int,12> alive{0};
  GoldenChicken b; b.phase=2; int seen=0;
  for(int i=0;i<200;i++) if(b.selectAttack(v,alive,1,0)==BossAttack::BlackHole) ++seen;
  require(seen>0,"BlackHole is selectable in Phase 2");
  GoldenChicken b1; b1.phase=1; int s1=0;
  for(int i=0;i<200;i++) if(b1.selectAttack(v,alive,1,0)==BossAttack::BlackHole) ++s1;
  require(s1==0,"BlackHole is never selected in Phase 1");
  GoldenChicken b3; b3.phase=3; int s3=0;
  for(int i=0;i<200;i++) if(b3.selectAttack(v,alive,1,0)==BossAttack::BlackHole) ++s3;
  require(s3==0,"BlackHole is never selected in Phase 3");
 }
 // Ember Ring (Phase 2): all four hazard slots plant in a ring around
 // the boss at Execute entry, cardinal points, radius 2.0.
 {
  Arena a(true); a.finalPhase=2; a.setPresence(1);
  a.boss.phase=2; a.boss.x=1; a.boss.z=-1;
  startAttack(a,BossAttack::EmberRing);
  auto in=idle(); a.step(in); // enter Execute, plant the ring
  require(a.boss.state==BossState::Execute && a.boss.attack==BossAttack::EmberRing,"Ember Ring executes");
  int active=0;
  for(int h=0;h<4;h++) if(a.boss.hazardActive[h]) ++active;
  require(active==4,"Ember Ring plants all four hazard slots");
  require(a.boss.hazardX[0]==3.f && a.boss.hazardZ[0]==-1.f,"ring slot 0 is east of the boss");
  require(a.boss.hazardX[1]==-1.f && a.boss.hazardZ[1]==-1.f,"ring slot 1 is west of the boss");
  require(a.boss.hazardX[2]==1.f && a.boss.hazardZ[2]==1.f,"ring slot 2 is south of the boss");
  require(a.boss.hazardX[3]==1.f && a.boss.hazardZ[3]==-3.f,"ring slot 3 is north of the boss");
  bool timers=false,fresh=false,poison=false;
  for(int h=0;h<4;h++) { timers|=a.boss.hazardTimer[h]==180; fresh|=a.boss.hazardFresh[h]; poison|=a.boss.hazardPoison[h]; }
  require(timers,"ring hazards last 180 ticks");
  require(fresh,"ring hazards are fresh on the plant tick (no instant damage)");
  require(!poison,"ring hazards are flame, not poison");
  require(a.boss.damage()==0,"Ember Ring deals no direct damage");
  require(!a.boss.danger(3,-1),"Ember Ring has no direct danger shape; the hazard loop deals the damage");
  // The plant tick does not damage; standing in the ring then burns.
  a.players[0].x=3; a.players[0].z=-1;
  require(a.players[0].health==100,"the plant tick deals no hazard damage");
  for(int t=0;t<40;t++) a.step(in);
  require(a.players[0].health<100,"standing in the ring burns the player");
 }
 // Ember Ring overwrites BurntEgg flames: the ring is the whole field.
 {
  Arena a(true); a.finalPhase=2; a.setPresence(1);
  a.boss.phase=2; a.boss.x=0; a.boss.z=0;
  a.boss.hazardActive[0]=true; a.boss.hazardTimer[0]=100; a.boss.hazardX[0]=5; a.boss.hazardZ[0]=4;
  a.boss.hazardActive[1]=true; a.boss.hazardTimer[1]=50; a.boss.hazardX[1]=-5; a.boss.hazardZ[1]=-4;
  startAttack(a,BossAttack::EmberRing);
  auto in=idle(); a.step(in);
  require(a.boss.hazardX[0]==2.f && a.boss.hazardX[1]==-2.f && a.boss.hazardZ[2]==2.f && a.boss.hazardZ[3]==-2.f,"the ring replaces every hazard slot");
  require(a.boss.hazardTimer[0]==180 && a.boss.hazardTimer[1]==180,"replaced slots get fresh timers");
 }
 // Triple Volley (Phase 1): three eggs in a fixed fan, plus/minus 25
 // degrees from the facing, Electric speed and life.
 {
  Arena a(true); a.finalPhase=3; a.setPresence(1);
  a.boss.phase=1; a.boss.x=0; a.boss.z=-2; a.boss.directionX=0; a.boss.directionZ=1;
  startAttack(a,BossAttack::TripleVolley);
  auto in=idle(); a.step(in); // enter Execute, launch the fan
  int active=0;
  for(const auto& e:a.boss.volley) if(e.active) ++active;
  require(active==3,"Triple Volley launches three eggs");
  const float s=GoldenChicken::kElectricStep;
  require(a.boss.volley[0].vx>0.15f && a.boss.volley[0].vx<0.2f && a.boss.volley[0].vz>0.3f,"outer egg 0 veers 25 degrees off the facing");
  require(std::abs(a.boss.volley[1].vx)<0.001f && std::abs(a.boss.volley[1].vz-s)<0.001f,"center egg flies straight along the facing");
  require(std::abs(a.boss.volley[0].vx+a.boss.volley[2].vx)<0.001f && std::abs(a.boss.volley[0].vz-a.boss.volley[2].vz)<0.001f,"the outer eggs mirror each other around the facing");
  require(a.boss.volley[0].life==60 && a.boss.volley[1].life==60 && a.boss.volley[2].life==60,"fan eggs live 60 ticks");
  require(a.boss.volleyTargets==0,"the fixed fan targets no player");
  require(a.boss.damage()==22,"Triple Volley deals 22 per egg");
  require(GoldenChicken::telegraphTicks(BossAttack::TripleVolley)==46,"Triple Volley telegraphs 46 ticks");
  require(GoldenChicken::executeTicks(BossAttack::TripleVolley)==60,"Triple Volley executes 60 ticks");
  require(GoldenChicken::telegraphTicks(BossAttack::EmberRing)==46,"Ember Ring telegraphs 46 ticks");
  require(GoldenChicken::executeTicks(BossAttack::EmberRing)==30,"Ember Ring executes 30 ticks");
  // The fan eggs hit through the shared volley sweep.
  a.players[0].x=0; a.players[0].z=0; // on the center egg's path
  bool dangerSeen=false;
  for(int t=0;t<10 && !dangerSeen;t++) { a.step(in); dangerSeen=a.boss.danger(a.players[0].x,a.players[0].z); }
  require(dangerSeen,"the center egg threatens a player standing in the fan");
  for(int t=0;t<70;t++) a.step(in);
  active=0;
  for(const auto& e:a.boss.volley) if(e.active) ++active;
  require(active==0,"fan eggs expire with the volley lifetime");
 }
 // Selection: each new attack appears in its own phase only, and the
 // Phase 1 pool holds all eleven entries without overflow.
 {
  std::array<CombatantView,12> v{}; v[0]={0,2,true}; std::array<int,12> alive{0};
  GoldenChicken p1; p1.phase=1; p1.closeTicks[0]=200; // RoyalPeck available: the pool is exactly full at 11
  int seenVolley=0,seenRoyal=0,seenEmber=0;
  for(int i=0;i<500;i++) { const auto c=p1.selectAttack(v,alive,1,0); if(c==BossAttack::TripleVolley) ++seenVolley; if(c==BossAttack::RoyalPeck) ++seenRoyal; if(c==BossAttack::EmberRing) ++seenEmber; }
  require(seenVolley>0,"Triple Volley is selectable in Phase 1");
  require(seenRoyal>0,"RoyalPeck still selects with a full 11-entry pool");
  require(seenEmber==0,"Ember Ring is never selected in Phase 1");
  GoldenChicken p2; p2.phase=2; int seenRing=0,seenVolley2=0;
  for(int i=0;i<500;i++) { const auto c=p2.selectAttack(v,alive,1,0); if(c==BossAttack::EmberRing) ++seenRing; if(c==BossAttack::TripleVolley) ++seenVolley2; }
  require(seenRing>0,"Ember Ring is selectable in Phase 2");
  require(seenVolley2==0,"Triple Volley is never selected in Phase 2");
  GoldenChicken p3; p3.phase=3; int seenEither=0;
  for(int i=0;i<500;i++) { const auto c=p3.selectAttack(v,alive,1,0); if(c==BossAttack::EmberRing || c==BossAttack::TripleVolley) ++seenEither; }
  require(seenEither==0,"neither new attack is selected in Phase 3");
 }
 std::cout<<"black_hole: "<<checks<<" checks passed\n";
 return 0;
}
