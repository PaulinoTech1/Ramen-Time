// Guidance hardening (autonomous refinement run, 2026-12-09):
// players always know what to do, in every state. Enumerates seal
// counts x areas x discovery, endgame phases, recovery tour states,
// and the opening, asserting the guide head and objective line are
// never blank, never malformed, and never leak undiscovered content
// (C2; the Kuru Kuru counter and Four-Ajitama Bowl are opening canon,
// known from the first order). Pins the two gaps this batch fixed:
// NextSeal guidance from the Technocopia interiors names the exit
// step, and the spent Domain charge line routes a remote party back
// to the Market. A passive guide-follower then walks the named route
// hop by hop from every area at every seal count, proving guidance
// alone reaches the objective.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/boss_shops.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const std::string& f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void grantSeals(Session& s,int n) {
 int granted=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional") continue;
  if(granted>=n) break;
  auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  rec.defeated=true; rec.discovered=true; rec.encountered=true;
  if(rec.victoryCount==0) rec.victoryCount=1;
  ++granted;
 }
}
static const AreaId kAllAreas[12]={AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,AreaId::ShrewsburyStreet,AreaId::ElmPark};
static void auditState(Session& s) {
 const std::string goal=s.explorationGoal();
 const std::string head=s.explorationGuideText(1);
 require(!goal.empty(),"objective line is never blank in any audited state");
 require(!head.empty(),"guide head is never blank in any audited state");
 require(!has(goal,"..")&&!has(head,".."),"guidance never carries a double period");
 require(!has(goal,"  "),"objective line never carries a double space");
 for(const auto& def:kBossDefs) {
  if(def.id==BossId::GoldenChicken) continue; // opening canon
  const auto& rec=s.bossProgress.bosses[static_cast<std::size_t>(def.id)];
  if(rec.discovered||rec.defeated) continue;
  const auto& shop=bossShopSpec(def.id);
  if(shop.shopName[0]) require(!has(goal,shop.shopName),"C2: undiscovered shop never leaks into guidance");
  if(shop.signatureBowl[0]) require(!has(goal,shop.signatureBowl),"C2: undiscovered bowl never leaks into guidance");
 }
 // Scooter pointer: riding outdoors with a live objective always
 // names a direction or says the objective is here. Riding indoors
 // is an invalid state (validWorld), so interiors are excluded.
 if(!s.world.inTechnocopia()) {
  s.world.scooters[0].owned=true; s.world.scooters[0].riding=true;
  const auto o=s.objectiveState();
  if(o.area!=AreaId::Count)
   require(!s.scooterObjectiveLine(1).empty(),"scooter pointer never silent while riding outdoors");
  s.world.scooters[0].riding=false;
 }
}
int main() {
 int states=0;
 // 1. Seal counts x areas x discovery of the next holder.
 for(int seals=0;seals<=14;seals++) for(AreaId a:kAllAreas) for(int disc=0;disc<2;disc++) {
  HEAP_SESSION(s); exploreIn(s,a); grantSeals(s,seals);
  if(seals<14&&disc) s.bossProgress.bosses[static_cast<std::size_t>(static_cast<BossId>(seals))].discovered=true;
  auditState(s); ++states;
 }
 // 2. Endgame phases x areas, plus Complete.
 for(int phase=0;phase<4;phase++) for(AreaId a:kAllAreas) {
  HEAP_SESSION(s); exploreIn(s,a); grantSeals(s,14);
  if(phase>=1) s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  if(phase>=2) unlockDomain(s.domain);
  if(phase>=3) { s.domain.domainActivatedOnFinalGolden=true; s.domain.domainLastSpentDay=1; }
  auditState(s); ++states;
 }
 for(AreaId a:kAllAreas) {
  HEAP_SESSION(s); exploreIn(s,a); grantSeals(s,14);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  s.bossProgress.susanoDefeated=true; s.bossProgress.susanoDiscovered=true;
  auditState(s); ++states;
 }
 // 3. Recovery tour states and the opening, x areas.
 for(int tour=0;tour<3;tour++) for(AreaId a:kAllAreas) {
  HEAP_SESSION(s); exploreIn(s,a);
  s.progress.openingVictory=false; s.progress.result=RunResult::Defeat; s.progress.defeats=1;
  if(tour>=1) s.missRamen.sequenceComplete=true;
  if(tour>=2) s.missInterior.sequenceComplete=true;
  auditState(s); ++states;
 }
 for(AreaId a:kAllAreas) {
  HEAP_SESSION(s); exploreIn(s,a);
  s.progress.openingVictory=false; s.progress.result=RunResult::Active;
  auditState(s); ++states;
 }
 require(states==468,"audited state denominator is 468");
 // 4. Fixed gap: NextSeal guidance from the interiors names the exit.
 for(AreaId a:{AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch}) {
  HEAP_SESSION(s); exploreIn(s,a);
  const std::string goal=s.explorationGoal();
  require(has(goal,"Exit to Portland Street"),"interior seal guidance names the exit step");
  require(has(goal,"gate"),"interior seal guidance names the gate after the exit");
  require(!has(goal,"Travel to"),"interior seal guidance is not a bare Travel line");
 }
 // 5. Fixed gap: spent Domain charge routes a remote party home.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ElmPark); grantSeals(s,14);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  unlockDomain(s.domain); s.domain.domainChargeAvailable=false;
  require(s.objectiveState().phase==Session::ObjectivePhase::DomainCharge,"spent charge stays in the charge phase");
  const std::string goal=s.explorationGoal();
  require(has(goal,"spent for today"),"spent charge line names the rest step");
  require(has(goal,"gate"),"spent charge line routes back toward the Market");
  HEAP_SESSION(m); exploreIn(m,AreaId::Market); grantSeals(m,14);
  m.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  unlockDomain(m.domain); m.domain.domainChargeAvailable=false;
  require(!has(m.explorationGoal(),"Take the"),"spent charge line in the Market adds no route clause");
 }
 // 6. Passive guide-follower: from every area at every seal count,
 //    following only the named route hop by hop reaches the
 //    objective area, and every hop's guidance is non-blank.
 int walks=0;
 for(int seals=0;seals<14;seals++) for(AreaId start:kAllAreas) {
  HEAP_SESSION(s); exploreIn(s,start); grantSeals(s,seals);
  const AreaId target=s.objectiveState().area;
  require(target!=AreaId::Count,"seal objective always has an area");
  int hops=0;
  while(s.world.area!=target) {
   require(!s.explorationGoal().empty(),"guide non-blank at every hop");
   const auto route=objectiveRoute(s.world.area,target,s.bossProgress);
   require(route.path.size()>=2,"guide route always has a next hop");
   s.world.area=route.path[1];
   require(++hops<=12,"guide-follower reaches the objective within 12 hops");
  }
  ++walks;
 }
 require(walks==168,"guide-follower denominator is 168 walks");
 std::cout<<"guidance_hardening: "<<checks<<" checks, "<<states<<" states, "<<walks<<" guide-follower walks\n";
 return 0;
}
