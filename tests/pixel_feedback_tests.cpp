// Pixel feedback batch 2 (Boss 2026-11-08): the ground slam rumble, the
// phase-transition cutscene (camera close-up + title), and the specific
// exit-refusal reason with a clear exit prompt. The Java HUD text and the
// rumble waveform are Android-only; this tests the host-visible behavior
// (the event bit, the camera frame, the refusal reason).
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void startAttack(Arena& a,BossAttack attack) {
 a.boss.state=BossState::Telegraph; a.boss.attack=attack; a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=false;
}
int main() {
 // Ground slam: the Dive landing sets bit 32768 on all present players.
 {
  Arena a(true); a.finalPhase=1; a.setPresence(1);
  a.boss.phase=1; a.boss.x=0; a.boss.z=0; a.boss.markX=0; a.boss.markZ=0;
  startAttack(a,BossAttack::Dive);
  auto in=idle();
  bool slammed=false;
  for(int t=0;t<35 && !slammed;t++) { a.step(in); if((a.players[0].events&32768)!=0) slammed=true; }
  require(slammed,"the Dive landing rumbles (bit 32768)");
  require(a.boss.elapsed==30,"the rumble fires on the landing tick (elapsed 30)");
 }
 // Ground slam: the transition ring landing rumbles once (rising edge), not
 // every tick the ring is active.
 {
  Arena a(true); a.finalPhase=2; a.setPresence(1);
  a.boss.phase=1; a.boss.x=0; a.boss.z=0;
  a.boss.beginTransition(2); // 90-tick Transition; the ring lands when the timer expires
  auto in=idle();
  int rumbles=0;
  for(int t=0;t<100;t++) { a.players[0].events=0; a.step(in); if((a.players[0].events&32768)!=0) ++rumbles; }
  require(rumbles==1,"the transition ring landing rumbles exactly once");
 }
 // Phase cutscene: during a Transition the camera holds a close-up on the
 // chicken (zoom 1.6, panned to the boss).
 {
  Session s;
  s.arena.boss.state=BossState::Transition; s.arena.boss.x=2; s.arena.boss.z=-1; s.arena.boss.transitionTo=2; s.arena.boss.timer=90;
  auto in=idle(); s.step(in,1);
  require(s.camera.frame().zoom==1.6f,"the camera zooms in during a Transition");
  require(s.camera.frame().panX==2.f && s.camera.frame().panZ==-1.f,"the camera pans to the chicken during a Transition");
  // Reduced motion pins the camera to the gameplay frame instead.
  Session r; r.reducedMotion=true;
  r.arena.boss.state=BossState::Transition; r.arena.boss.x=2; r.arena.boss.z=-1; r.arena.boss.transitionTo=2; r.arena.boss.timer=90;
  r.step(in,1);
  require(r.camera.frame().zoom==1.f,"reduced motion keeps the camera at the gameplay frame during a Transition");
 }
 // Exit refusal: the reason names the actual blocker.
 {
  Session s;
  require(s.exploreRefusalReason()=="Finish the fight first.","before the fight, the reason is the fight");
  s.progress.shopOpen=true;
  require(s.exploreRefusalReason()=="Close the soy shop first.","the soy shop is the first blocker");
  s.progress.shopOpen=false; s.builder.open=true;
  require(s.exploreRefusalReason()=="Close the Bowl Builder first.","the Bowl Builder is named");
  s.builder.open=false;
  // Allowed: the fight is done and nothing is open.
  s.opening.stage=OpeningStage::Fight; s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight(); s.progress.result=RunResult::Victory;
  require(s.exploreRefusalReason().empty(),"after the fight with nothing open, exploration is allowed");
 }
 // Side black bars: the visible half-width covers the arena on a wide
 // screen (so the backdrop must fill the sides) and grows with aspect.
 {
  // 16:9 (aspect 1.78): halfW = 6.4*1.78 = 11.4, wider than the 7-unit arena half-width.
  require(visibleHalfWidth(16.f/9.f,1.f)>7.f,"the visible width covers the arena at 16:9");
  // 20:9 (aspect 2.22, a tall phone): halfW = 6.4*2.22 = 14.2, so the
  // arena fills only half the screen and the sides need the backdrop.
  require(visibleHalfWidth(20.f/9.f,1.f)>14.f,"the visible width is ~14 world units at 20:9");
  require(visibleHalfWidth(20.f/9.f,1.f)>visibleHalfWidth(16.f/9.f,1.f),"the visible width grows with aspect");
  require(visibleHalfWidth(16.f/9.f,1.6f)<visibleHalfWidth(16.f/9.f,1.f),"zooming in narrows the visible width");
 }
 std::cout<<"pixel_feedback: "<<checks<<" checks passed\n";
 return 0;
}
