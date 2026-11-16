// R3 lock-on and L2 aim-hold (DualSense buttons design, build 1).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include "../gameplay/arena.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool near(float a,float b,float eps=1e-4f) { return std::fabs(a-b)<=eps; }
static Arena fight(unsigned mask=1u) { Arena a(true); a.setPresence(mask); return a; }
int main() {
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2; a.players[0].x=0; a.players[0].z=2;
  auto in=idle(); in[0].lockToggle=true;
  const float dx=3-0,dz=-2-2,n=std::sqrt(dx*dx+dz*dz);
  a.step(in);
  require(a.players[0].lockedOn,"lock aims at the boss: R3 locks");
  require(near(a.players[0].facingX,dx/n) && near(a.players[0].facingZ,dz/n),"lock aims at the boss");
 }
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2; a.players[0].x=0; a.players[0].z=2;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  auto st=idle(); st[0].aimX=-1; a.step(st);
  require(a.players[0].lockedOn && near(a.players[0].facingX,-1.f) && near(a.players[0].facingZ,0.f),"stick overrides the lock");
  const float bx=a.boss.x,bz=a.boss.z,px=a.players[0].x,pz=a.players[0].z;
  a.step(idle());
  const float dx=bx-px,dz=bz-pz,n=std::sqrt(dx*dx+dz*dz);
  require(near(a.players[0].facingX,dx/n,1e-3f) && near(a.players[0].facingZ,dz/n,1e-3f),"an idle stick re-aims at the boss");
 }
 {
  Arena a=fight(); a.boss.x=3; a.boss.z=-2;
  auto in=idle(); in[0].lockToggle=true; a.step(in); a.step(idle()); a.step(in);
  require(!a.players[0].lockedOn,"second press unlocks");
 }
 {
  Arena a(false); a.setPresence(1u);
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  require(!a.players[0].lockedOn,"lock press outside a fight does nothing");
 }
 {
  Arena a(false); a.setPresence(1u); a.fightTargetValid=true; a.fightTargetX=1; a.fightTargetZ=1; a.players[0].x=0; a.players[0].z=3;
  auto in=idle(); in[0].lockToggle=true; a.step(in);
  const float n=std::sqrt(1.f+4.f);
  require(a.players[0].lockedOn && near(a.players[0].facingX,1/n) && near(a.players[0].facingZ,-2/n),"regional target locks");
  a.fightTargetValid=false; a.step(idle());
  require(!a.players[0].lockedOn,"lock clears when the fight target goes away");
 }
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.players[0].health=0; a.step(idle());
  require(!a.players[0].lockedOn,"lock clears when downed");
 }
 {
  Arena a=fight(); auto in=idle(); in[0].lockToggle=true; a.step(in);
  a.step(idle());
  auto d=idle(); d[0].dodge=true; d[0].x=1; a.step(d);
  for(int t=0;t<20;t++) a.step(idle());
  require(a.players[0].lockedOn,"lock survives a dodge");
 }
 {
  Arena a=fight(); a.players[0].x=0; a.players[0].z=2;
  auto in=idle(); in[0].x=1; a.step(in);
  const float full=a.players[0].vx;
  auto h=idle(); h[0].x=1; h[0].aimHold=true; a.step(h);
  require(a.players[0].aiming && near(a.players[0].vx,full*kAimWalkFactor),"aim hold halves walk speed in a fight");
  Arena o(false); o.setPresence(1u); o.players[0].x=0; o.players[0].z=0;
  auto oh=idle(); oh[0].x=1; oh[0].aimHold=true; o.step(oh);
  auto on=idle(); on[0].x=1; Arena o2(false); o2.setPresence(1u); o2.players[0].x=0; o2.players[0].z=0; o2.step(on);
  require(!o.players[0].aiming && near(o.players[0].vx,o2.players[0].vx),"aim hold does nothing outside a fight");
 }
 {
  Arena a=fight(); a.players[0].x=0; a.players[0].z=0; a.players[0].facingX=1; a.players[0].facingZ=0;
  const auto e=aimLineEnd(a,0);
  require(near(e.first,std::min(kAimLineMax,a.playerHalfWidth())) && near(e.second,0.f),"aim line ends at the arena edge or 8 units (x)");
  a.players[0].facingX=0; a.players[0].facingZ=-1;
  const auto f=aimLineEnd(a,0);
  require(near(f.first,0.f) && near(f.second,-4.5f),"aim line ends at the arena edge (z)");
 }
 {
  Arena a=fight(4095u); a.boss.x=0; a.boss.z=-3;
  auto in=idle(); for(auto& i:in) i.lockToggle=true;
  std::array<float,12> px{},pz{}; for(int i=0;i<12;i++) { px[i]=a.players[i].x; pz[i]=a.players[i].z; }
  a.step(in);
  bool ok=true;
  for(int i=0;i<12;i++) { const float dx=0-px[i],dz=-3-pz[i],n=std::sqrt(dx*dx+dz*dz); ok=ok && a.players[i].lockedOn && (n<.05f || (near(a.players[i].facingX,dx/n,1e-3f) && near(a.players[i].facingZ,dz/n,1e-3f))); }
  require(ok,"twelve players lock independently");
 }
 // Review finding: once the boss is beaten there is nothing to lock onto or aim at.
 {
  Arena a=fight(); a.boss.state=BossState::Defeated;
  auto in=idle(); in[0].lockToggle=true; in[0].aimHold=true; a.step(in);
  require(!a.fightTargetLive() && !a.players[0].lockedOn && !a.players[0].aiming,"lock and aim do nothing after the boss is defeated");
 }
 {
  Arena a(false); a.setPresence(3u); a.fightTargetValid=true;
  auto in=idle(); in[0].lockToggle=true; in[1].aimHold=true; a.step(in);
  require(a.players[0].lockedOn && a.players[1].aiming,"regional lock and aim are live before the defeat");
  a.endFightTarget();
  require(!a.fightTargetValid && !a.players[0].lockedOn && !a.players[1].aiming,"a regional defeat clears every lock and aim");
 }
 {
  bool rising=true; for(int n=1;n<12;n++) rising=rising && lockRingRadius(n)>lockRingRadius(n-1);
  require(rising && lockRingRadius(11)<2.4f,"ring radii are concentric");
 }
 std::cout<<"lock_aim_tests: "<<checks<<" checks passed\n";
 return 0;
}
