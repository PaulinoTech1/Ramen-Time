// Text presentation depth pass 2: line length under pressure.
// The guide head is the Java HUD title line and every guide line
// wraps in the body at UI Scale Large, so single lines must stay
// readable: the objective head reads one sentence per line, and no
// guide line runs to paragraph length (the first-visit schematic
// was one 343-char line). explorationGoal() itself is unchanged;
// only the guide composition splits it.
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
static void exploreIn(Session& s,AreaId area,int seals) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(15);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true; s.progress.defeats=1;
 for(int i=0;i<seals && i<14;i++) {
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(i)];
  r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true;
 }
 s.world.enter(15);
 s.world.area=area;
}
int main() {
 std::size_t maxLine=0,maxHead=0; int states=0;
 for(int seals:{0,7,14}) for(int area=0;area<12;area++) {
  HEAP_SESSION(s);
  exploreIn(s,static_cast<AreaId>(area),seals);
  const auto guide=s.explorationGuideText(15);
  const auto ls=linesOf(guide);
  require(!ls.empty(),"guide renders lines");
  maxHead=std::max(maxHead,ls[0].size());
  for(const auto& l:ls) maxLine=std::max(maxLine,l.size());
  ++states;
 }
 require(states==36,"36 guide states audited (12 areas x 3 seal counts)");
 require(maxHead<=90,"guide head first line fits the HUD title (one sentence)");
 require(maxLine<=200,"no guide line runs to paragraph length");
 // The schematic still says everything, one sentence per line.
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Canal,0);
  const auto guide=s.explorationGuideText(15);
  require(guide.find("Hand-authored schematic: Green Street link")!=std::string::npos,"schematic keeps its opening");
  require(guide.find("Cross-streets: Foster Street joins the Common to Norwich Street;")!=std::string::npos,"schematic keeps cross-streets");
  require(guide.find("Not a navigation map.")!=std::string::npos,"schematic keeps its disclaimer");
  require(guide.find("east. Cross-streets") == std::string::npos,"schematic sentences are separate lines");
 }
 // The objective derivation is untouched; only guide composition splits.
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::PortlandStreet,14);
  require(s.explorationGoal().find("All fourteen seals are collected. Return")!=std::string::npos,"explorationGoal wording unchanged");
  const auto guide=s.explorationGuideText(15);
  require(guide.find("All fourteen seals are collected.\nReturn")!=std::string::npos,"guide head splits goal sentences onto lines");
 }
 std::cout<<"text_depth2 checks="<<checks<<" maxHead="<<maxHead<<" maxLine="<<maxLine<<" PASS\n";
}
