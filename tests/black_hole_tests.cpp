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
using Inputs=std::array<Input,4>;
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
  std::array<CombatantView,4> v{}; v[0]={0,2,true}; std::array<int,4> alive{0};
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
 std::cout<<"black_hole: "<<checks<<" checks passed\n";
 return 0;
}
