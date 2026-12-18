// Text presentation depth pass 3: compact head, no repeated route.
// The complete-game exploration HUD is a compact card (tutorial D7
// bound: at most 9 lines). Two presentation stacks broke it on main:
// the scooter and map tips each took a line, and the victory
// handoff repeated route sentences the goal head already carried
// (goal split one sentence per line, text depth 2). Tips now share
// one line and the guide drops handoff sentences already in the
// head; victoryHandoffText itself is unchanged for its other views.
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static std::vector<std::string> linesOf(const std::string& text) {
 std::vector<std::string> out; std::size_t at=0;
 while(at<text.size()) { const auto nl=text.find('\n',at); if(nl==std::string::npos) { out.push_back(text.substr(at)); break; } out.push_back(text.substr(at,nl-at)); at=nl+1; }
 return out;
}
static int occurrences(const std::string& text,const std::string& needle) {
 int n=0; std::size_t at=0;
 while((at=text.find(needle,at))!=std::string::npos) { ++n; at+=needle.size(); }
 return n;
}
int main() {
 // Compact complete-game card in the tutorial D7 state.
 {
  HEAP_SESSION(s);
  s.setCompleteGameMode(true);
  s.startFieldManual(3u);
  s.tutorial.finish(s.arena);
  s.progress.openingVictory=true;
  s.world.enter(1u);
  const std::string guide=s.explorationGuideText(1u);
  const auto lines=linesOf(guide);
  require(lines.size()<=9,"complete-game exploration HUD stays compact (<= 9 lines)");
  require(occurrences(guide,"Take the east gate.")==1,"guide states the gate direction once, not in goal and handoff both");
  require(occurrences(guide,"A boss waits just inside")==1,"guide states the boss warning once");
  require(guide.find("First, visit the ramen counter.")!=std::string::npos,"guide still puts the counter first");
  int tipLines=0;
  for(const auto& line:lines) if(line.rfind("Tip:",0)==0) ++tipLines;
  require(tipLines<=1,"first-time tips share one guide line");
  require(guide.find("Tip: Dodge mounts your scooter (2x walking speed).")!=std::string::npos,"scooter tip still taught");
  require(guide.find("Tip: Press Map to see the world map.")!=std::string::npos,"map tip still taught");
 }
 // Tips clear independently; the shared line keeps the survivor.
 {
  HEAP_SESSION(s);
  require(linesOf(s.hintLines()).size()==1,"both fresh tips ride one line");
  s.scooterMountedThisSession=true;
  require(s.hintLines()=="Tip: Press Map to see the world map.","map tip survives the scooter mount alone");
  s.scooterMountedThisSession=false;
  s.mapOpenedThisSession=true;
  require(s.hintLines()=="Tip: Dodge mounts your scooter (2x walking speed).","scooter tip survives the map open alone");
 }
 // Handoff derivation unchanged; only guide composition dedupes.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory;
  s.progress.openingVictory=true; s.progress.defeats=1;
  s.world.enter(1u);
  s.world.area=AreaId::Market;
  require(s.victoryHandoffText().find("Then go to the Canal District.")!=std::string::npos,"handoff text itself keeps the full order for results and voice views");
  const std::string guide=s.explorationGuideText(1u);
  require(occurrences(guide,"Take the east gate.")==1,"non-complete guide also states the direction once");
 }
 std::cout<<"text_depth3_tests: "<<checks<<" checks passed\n";
 return 0;
}
