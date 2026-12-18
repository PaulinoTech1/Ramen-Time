// Quest gate step tests: when the HUD Quest line is cut to two sentences,
// the first-gate direction from the dropped tail rides along, so the
// line still names the one move a player needs from here.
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
static void setup(Session& s,AreaId area,int seals) {
 exploreIn(s,area,1); s.progress.openingVictory=true; grantSeals(s,seals); s.world.visited=0xffffu;
 s.guidanceShowTicksLeft=600;
}
int main() {
 // First seal from the Market: the line used to stop at the seal count.
 {
  HEAP_SESSION(s); setup(s,AreaId::Market,0);
  const auto q=s.questGuidance();
  require(has(s.explorationGoal(),"Take the east gate."),"the full goal names the east gate");
  require(has(q,"A seal holder waits in the Canal District. Seals 0/14. Take the east gate."),"Quest line keeps the east gate after the seal count");
  require(has(q,"More steps: Pause > Quest Journal."),"the journal pointer still closes the cut line");
  require(lacks(q,"A boss waits just inside"),"the arrival warning stays in the journal");
  require(has(s.placeObjectiveText(),"Seals 0/14. Take the east gate."),"pause place line keeps the gate too");
 }
 // A street name rides with its gate.
 {
  HEAP_SESSION(s); setup(s,AreaId::KelleySquare,2);
  require(has(s.questGuidance(),"Seals 2/14. Take the south gate via Grafton Street."),"Kelley Square line names the south gate and street");
 }
 // Endgame: the final rematch from the lake routes home.
 {
  HEAP_SESSION(s); setup(s,AreaId::QuinsigamondLake,14);
  require(s.objectiveState().phase==Session::ObjectivePhase::GoldenRematch,"fourteen seals: final rematch phase");
  require(has(s.questGuidance(),"final Golden Chicken rematch. Take the north gate via Shrewsbury Street to the Market."),"rematch line from the lake names the north gate");
 }
 // Convergence and Domain charge from Kelley Square.
 {
  HEAP_SESSION(s); setup(s,AreaId::KelleySquare,14); grantGoldenDefeat(s);
  require(s.objectiveState().phase==Session::ObjectivePhase::Convergence,"Convergence phase");
  require(has(s.questGuidance(),"convergence disc on the east side. Take the south gate via Grafton Street."),"Convergence line names the gate");
  unlockDomain(s.domain);
  require(s.objectiveState().phase==Session::ObjectivePhase::DomainCharge,"Domain charge phase");
  require(has(s.questGuidance(),"spend the Domain charge. Take the south gate via Grafton Street."),"Domain charge line names the gate");
 }
 // Technocopia: the first move is the exit.
 {
  HEAP_SESSION(s); setup(s,AreaId::TechnocopiaLobby,0);
  require(has(s.questGuidance(),"Seals 0/14. Exit to Portland Street, then take the"),"lobby line names the exit");
  HEAP_SESSION(r); setup(r,AreaId::TechnocopiaResearch,0);
  require(has(r.questGuidance(),"Seals 0/14. Take the elevator down to the lobby."),"research floor line names the elevator");
 }
 // A guarded gate the party has not met keeps both of its sentences.
 {
  HEAP_SESSION(s); setup(s,AreaId::WorcesterCommon,0);
  for(auto& b:s.bossProgress.bosses) if(!b.defeated) b.discovered=false;
  const auto q=s.questGuidance();
  require(has(q,"Seals 0/14. A boss guards the east gate here on Worcester Common. Defeat it first, then take the east gate."),"undiscovered guard keeps its move");
  require(lacks(q,"Or take the long way"),"the long way stays in the journal");
 }
 // A met guard reads in one sentence and still rides.
 {
  HEAP_SESSION(s); setup(s,AreaId::WorcesterCommon,0);
  for(auto& b:s.bossProgress.bosses) b.discovered=true;
  const auto q=s.questGuidance();
  require(has(q,"Seals 0/14. Defeat the "),"met guard sentence rides after the seal count");
  require(has(q,", guarding the east gate here on Worcester Common, then take the east gate"),"met guard names the gate");
 }
 // The opening errand from the Canal District: the Square hop home leads the route.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1); s.progress.defeats=1; s.world.visited=0xffffu; s.guidanceShowTicksLeft=600;
  require(s.objectiveState().phase==Session::ObjectivePhase::Recovery,"lost opening: errand phase");
  require(has(s.questGuidance(),"Southbridge Street. Press Square (Collect) to return to the Market, then take the west gate to Portland Street and the south gate."),"Canal errand line keeps the way home");
 }
 // A two-sentence goal is not cut to one: the Convergence line in the Common keeps its seats and press.
 {
  HEAP_SESSION(s); setup(s,AreaId::WorcesterCommon,14); grantGoldenDefeat(s);
  require(s.objectiveState().phase==Session::ObjectivePhase::Convergence,"Convergence phase in the Common");
  require(s.questGuidance()=="Quest: Begin the Ramen Convergence here at Worcester Common to wake the Domain. Seven bowls at the seven seats of the convergence disc on the east side: walk to each seat and press Confirm to offer its bowl.","in-area Convergence Quest line keeps where and how");
 }
 // No route sentence in the tail: the cut line is unchanged.
 {
  HEAP_SESSION(s); setup(s,AreaId::Market,14);
  require(s.questGuidance()=="Quest: All fourteen seals are collected. The final Golden Chicken rematch waits here in the Market. More steps: Pause > Quest Journal.","local rematch line is unchanged");
 }
 // A line that fits keeps its own form.
 {
  HEAP_SESSION(s); setup(s,AreaId::Market,9);
  require(s.questGuidance()=="Quest: A seal holder waits on Southbridge Street. Seals 9/14. Take the west gate.","short line is unchanged");
 }
 // No em dash, and the extra sentence stays short in every area and seal count.
 for(int n=0;n<=14;n++) for(int a=0;a<12;a++) {
  HEAP_SESSION(s); setup(s,static_cast<AreaId>(a),n);
  const auto q=s.questGuidance();
  require(lacks(q,"\xE2\x80\x94"),"no em dash");
  require(q.size()<=420,"Quest line stays bounded");
 }
 std::cout<<"quest_gate_step_tests: "<<checks<<"/"<<checks<<" passed\n";
}
