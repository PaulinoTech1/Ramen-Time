// Living Worcester Phase E3: quest physical activity. The
// Convergence ritual is a walk around the disc (each bowl at its
// visible seat), prompts name the seat, seat geometry matches the
// rendered disc, and the required-route text derivations stay
// inside the Phase E budgets. Host approximation of the wanderer /
// reader / shopper / lost scenarios; not human evidence.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/material_kit.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static std::array<Input,12> idle() { std::array<Input,12> in{}; for(auto& i:in) i.connected=true; return in; }
static void grantSeals(Session& s) {
 for(int b=0;b<kBossCount;b++) {
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(b)];
  r.discovered=true; r.encountered=true; r.bestPhase=1;
 }
 // Defeat the 14 seal holders via the campaign derivation: defeat
 // regional bosses until no next seal remains.
 for(int guard=0;guard<20;guard++) {
  const BossId next=nextSealBoss(s.bossProgress);
  if(next==BossId::Count) break;
  s.bossProgress.bosses[static_cast<std::size_t>(next)].defeated=true;
 }
}
int main() {
 // Seat geometry matches the rendered disc (drift pin): disc part 0
 // is the stone, parts 1-7 are the bowl seats.
 {
  const Model disc=buildConvergenceDisc();
  require(disc.parts.size()>=8,"disc has stone plus seven seats");
  for(int i=0;i<7;i++) {
   float dx=0,dz=0; Convergence::seatOffset(i,dx,dz);
   const auto& part=disc.parts[static_cast<std::size_t>(i+1)];
   // Part bounds center approximates the seat placement.
   float cx=0,cz=0; int n=0;
   for(const auto& v:part.mesh.vertices) { cx+=v.x; cz+=v.z; ++n; }
   if(n>0) { cx/=static_cast<float>(n); cz/=static_cast<float>(n); }
   require(std::abs(cx-dx)<0.3f && std::abs(cz-dz)<0.3f,"seat offset matches rendered seat");
  }
  // Seats are distinct walk targets, not one spot.
  float ax=0,az=0,bx=0,bz=0;
  Convergence::seatOffset(0,ax,az); Convergence::seatOffset(1,bx,bz);
  require(std::hypot(ax-bx,az-bz)>0.5f,"adjacent seats require movement");
 }
 // Ritual: center press offers nothing; seat presses walk the disc.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.progress.openingVictory=true;
  grantSeals(s);
  require(sealCount(s.bossProgress)==kSealCount,"all seals granted");
  auto& golden=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
  golden.defeated=true; golden.encountered=true; golden.bestPhase=3;
  auto in=idle(); s.step(in,1);
  s.world.walkers[0]={kConvergenceX,kConvergenceZ}; // disc center
  auto press=idle(); press[0].interact=true; s.step(press,1);
  require(s.convergence.stepsDone==0,"center press offers no bowl (physical ritual)");
  s.step(idle(),1); // release the center press
  const std::string prompt=s.circlePromptLines(1);
  require(prompt.find("east bowl seat")!=std::string::npos,"prompt names the seat to walk to");
  for(int beat=0;beat<7;beat++) {
   float dx=0,dz=0; Convergence::seatOffset(beat,dx,dz);
   s.world.walkers[0]={kConvergenceX+dx,kConvergenceZ+dz};
   if(beat==0) require(s.circlePromptLines(1).find("Press Confirm at the east seat")!=std::string::npos,
                       "at-seat prompt names the press");
   for(int t=0;t<250 && s.convergence.active;t++) s.step(idle(),1);
   auto p=idle(); p[0].interact=true; s.step(p,1);
   require(s.convergence.stepsDone==beat+1,"seat press offers its bowl");
  }
  require(s.convergence.complete && s.domain.domainUnlocked,"ritual completes, Domain awake");
 }
 // Reader/lost/wanderer text budgets on the required route.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.progress.defeats=1; s.missInterior.sequenceComplete=true;
  require(s.questGuidance().size()<=260,"reader: current step short");
  // 35ca6b2f: the goal names one scene, not the old six-step list.
  require(s.explorationGoal().find("The errand is done.")!=std::string::npos && s.explorationGoal().find("6)")==std::string::npos,"reader: one scene, not a six-step list (35ca6b2f)");
 }
 // Shopper shape: shop visit text names counter and exit, no fight.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  require(s.enterMissRamenVisit(0,1),"shopper enters Miss Ramen");
  const std::string text=s.shopVisitText(1);
  require(text.find("counter")!=std::string::npos,"shopper sees counter direction");
  require(!s.regional.has_value(),"entering starts no fight");
 }
 std::cout<<"living_worcester_phase_e3 checks="<<checks<<" PASS\n";
}
