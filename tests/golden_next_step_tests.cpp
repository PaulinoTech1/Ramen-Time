// Golden next-step banner tests: the final non-Domain Golden Chicken win
// names the step that remains (Convergence or Domain charge).
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/opening.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatRecord(Session& s,BossId id,bool discovered=true) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=discovered; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  defeatRecord(s,def.id); ++n;
 }
}
static void grantGoldenDefeat(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
static void resolveIntro(Session& s,unsigned presence) {
 int qt=0; for(;qt<1500 && s.cinematic.state!=QteState::AwaitingInput;qt++) s.step(idle(),presence);
 require(s.cinematic.state==QteState::AwaitingInput,"the intro prompt opens");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,presence);
 qt=0; for(;qt<1000 && s.cinematicDef!=nullptr;qt++) s.step(idle(),presence);
 require(s.cinematicDef==nullptr,"the intro finishes");
}
// Land the killing egg on a grounded Golden Chicken (golden_rematch
// pattern): wait for it to land, pin it on the egg's path, re-pin.
static void killGoldenWithEgg(Session& s,unsigned presence) {
 s.regional->setBossHealth(5);
 int t=0;
 for(;t<400 && s.regionalActive();t++) {
  auto& boss=std::get<GoldenChickenEncounter>(s.regional->enc).boss;
  s.regional->setBossPos(0,-2);
  auto& p0=s.regional->arena().players[0]; p0.x=0; p0.z=1; p0.facingX=0; p0.facingZ=-1;
  auto in=idle();
  bool eggActive=false;
  for(const auto& e:s.regional->arena().eggs) if(e.active) eggActive=true;
  if(boss.height<=1.3f && !eggActive) in[0].fire=true;
  s.step(in,presence);
 }
 require(!s.regionalActive(),"the rematch ends on the killing egg");
}

// Final Golden win names the remaining step (playability, 2026-12-18):
// the non-Domain final win closed on finale-sounding boss and Geno lines
// with no next step, so a human read it as the ending. The banner now
// names the step that remains, keyed on the post-win objective phase.
// The pointer line stays phone-sized (160 chars) with no em dash.
static std::string winRematch(Session& s,bool spend) {
 require(s.startGoldenRematch(1),"the rematch starts");
 resolveIntro(s,1);
 if(spend) { s.step(idle(),1); auto use=idle(); use[0].interact=true; s.step(use,1); require(s.regional->arena().domainActive,"the charge spends"); }
 killGoldenWithEgg(s,1);
 return s.ambientText;
}
static void boundedLines(const std::string& t,const char* what) {
 std::size_t a=0; while(a<=t.size()) { auto b=t.find('\n',a); if(b==std::string::npos) b=t.size(); const auto line=t.substr(a,b-a); if(has(line,"The run is not over")) require(line.size()<=160 && lacks(line,"\u2014"),what); a=b+1; }
}
int main() {
 {
  // First final win, Domain asleep: names the Convergence.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true; grantSeals(s,14); s.step(idle(),1);
  require(s.objectiveState().phase==Session::ObjectivePhase::GoldenRematch,"fourteen seals: the final rematch is next");
  const auto t=winRematch(s,false);
  require(has(t,"The Golden Chicken is beaten. The run is not over. Next: begin the Ramen Convergence at Worcester Common to wake the Domain."),"first final win names the Convergence");
  require(lacks(t,"secret gate"),"the gate stays unnamed on a non-Domain win");
  require(s.objectiveState().phase==Session::ObjectivePhase::Convergence,"the objective moved to the Convergence");
  boundedLines(t,"banner lines stay short");
  // A practice win while the Convergence still waits repeats the pointer.
  for(int i=0;i<400 && s.ambientTextTicks>0;i++) s.step(idle(),1);
  const auto t2=winRematch(s,false);
  require(has(t2,"Next: begin the Ramen Convergence at Worcester Common"),"a later win before the Convergence still points to it");
 }
 {
  // Domain awake with a charge, won without spending it: names the spend.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true; grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"domain unlocked");
  s.step(idle(),1);
  require(s.objectiveState().phase==Session::ObjectivePhase::DomainCharge && canUseDomain(s.domain),"Domain charge phase with a live charge");
  const auto t=winRematch(s,false);
  require(has(t,"The Golden Chicken is beaten. The run is not over. Next: order The Four-Ajitama Bowl again and press Confirm during the fight to spend the Domain charge."),"unspent-charge win names the spend");
  require(lacks(t,"secret gate"),"no gate named");
  require(!susanoGateOpen(s.bossProgress,s.domain),"the gate stays shut");
  boundedLines(t,"spend pointer stays short");
 }
 {
  // Charge already spent today: names the rest.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true; grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"domain unlocked");
  require(spendDomainCharge(s.domain),"today's charge spent");
  s.step(idle(),1);
  const auto t=winRematch(s,false);
  require(has(t,"The run is not over. Next: rest until morning to restore the Domain charge, then win the rematch with it spent."),"spent-charge win names the rest");
  boundedLines(t,"rest pointer stays short");
 }
 {
  // The Domain win that opens the gate keeps the gate banner, no pointer.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true; grantSeals(s,14); grantGoldenDefeat(s);
  require(unlockDomain(s.domain),"domain unlocked");
  s.step(idle(),1);
  const auto t=winRematch(s,true);
  require(has(t,"The secret gate stands open at Worcester Common. Face what waits beyond it.") && lacks(t,"The run is not over"),"gate win keeps its banner");
  // Gate open: a later non-Domain win reads the plain line.
  require(s.victoryBannerText(BossId::GoldenChicken,false,false)=="The Golden Chicken is beaten.","gate open: plain beaten line");
 }
 {
  // Before fourteen seals (practice against the opening Golden Chicken): plain line.
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.openingVictory=true; grantSeals(s,13); s.step(idle(),1);
  require(s.objectiveState().phase==Session::ObjectivePhase::NextSeal,"a seal is still next");
  require(s.victoryBannerText(BossId::GoldenChicken,false,false)=="The Golden Chicken is beaten.","pre-final practice: plain beaten line");
  // Regional wins are unchanged.
  require(s.victoryBannerText(BossId::KettleWarden,false,false).find("The run is not over")==std::string::npos,"regional banner unchanged");
 }
 std::cout<<"golden_next_step_tests: "<<checks<<"/"<<checks<<" PASS\n";
 return 0;
}
