#include "gameplay/telegraph_ring.h"
#include "gameplay/arena.h"
#include <cstdlib>
#include <iostream>
namespace {
int checks{};
void require(bool ok,const char* why) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<why<<'\n'; std::exit(1); } }
std::array<ramen::Input,12> idle() { std::array<ramen::Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
}
int main() {
 using namespace ramen;
 const auto ring=telegraphRing(2.f,-1.f,1.2f);
 require(ring.size()==192,"ring is one bounded batch of 192 vertices");
 for(const auto& v:ring) {
  const float r=std::hypot(v.x-2.f,v.z+1.f);
  require(std::isfinite(r) && v.y==.12f && r>=1.124f && r<=1.276f,"ring preserves warning radius and thickness");
 }
 {
  Arena a(true); a.setPresence(3); a.players[0].x=-6; a.players[1].x=6;
  a.boss.state=BossState::Approach; a.boss.timer=30; a.boss.height=.06f;
  a.step(idle());
  require((a.players[0].events&32768u) && (a.players[1].events&32768u),"grounding rumbles both players without a hit");
  require(a.players[0].health==100 && a.players[1].health==100,"landing feedback is independent of damage");
  a.clearEvents(); a.step(idle());
  require(!(a.players[0].events&32768u),"landing is not repeated every grounded frame");
 }
 {
  Arena a(true); a.setPresence(1); a.boss.beginTransition(2); a.boss.timer=1;
  a.boss.ringDodgeMask=1; a.players[0].x=a.boss.x; a.players[0].z=a.boss.z;
  a.step(idle());
  require((a.players[0].events&32768u)!=0,"successful QTE still gets shared landing rumble");
  require(a.players[0].health==100,"QTE ring exemption retained");
 }
 {
  Arena a(true); a.setPresence(1); a.boss.state=BossState::Approach; a.boss.timer=30; a.boss.x=a.boss.z=0;
  Arena control=a;
  a.eggs[0]={0,-3,0,10,0,0,true,10};
  a.step(idle()); control.step(idle());
  require(std::hypot(a.boss.x-control.boss.x,a.boss.z-control.boss.z)>.05f,"boss sidesteps an approaching projectile");
  require(a.phaseMaxHealth==600 && a.targetHealth==600,"evasion does not increase health");
  a=control; a.boss.state=BossState::Recovery; a.boss.timer=30; control=a;
  a.eggs[0]={a.boss.x,a.boss.z-3,0,10,0,0,true,10};
  a.step(idle()); control.step(idle());
  require(a.boss.x==control.boss.x && a.boss.z==control.boss.z,"recovery never evades");
 }
 {
  GoldenChicken b; b.enterPhoenix(); b.enraged=true;
  std::array<CombatantView,12> views{}; views[0]={0,2,true};
  b.startTelegraph(BossAttack::Scream,views,0);
  int pulses=0;
  for(int t=0;t<100;t++) { b.step(views); if(b.impact && b.attack==BossAttack::Scream) ++pulses; }
  require(pulses==2,"enraged Scream actually reaches both scheduled pulses");
  b.startTelegraph(BossAttack::Fire,views,0); views[0].x=3;
  b.step(views); require(b.directionX>0,"fire warning tracks early in windup");
  b.timer=30; const float locked=b.directionX; views[0].x=-3;
  b.step(views); require(b.directionX==locked,"fire locks for a readable half-second counter window");
 }
 std::cout<<"boss-feedback checks="<<checks<<" PASS\n";
}
