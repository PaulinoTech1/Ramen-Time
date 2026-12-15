// Living Worcester Phase E1: guidance on demand + collapsed guide
// (human review option 1). Mechanical + discoverability checks:
// teaching phase never fades; after seal 1 the Quest line and arrow
// fade outside the show window and return on Explore recall; the
// standing guide collapses inside the text budget; ignored guidance
// is acknowledged in different words, then goes quiet; the six-step
// Recovery objective heads no surface but the journal derivation.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/guidance_policy.h"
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
static void defeat(Session& s,BossId id) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true;
}
int main() {
 // Policy units.
 require(guidanceTeachingPhase(0),"teaching before seal 1");
 require(!guidanceTeachingPhase(1),"teaching ends at seal 1");
 require(guidanceVisible(0,0,999999),"teaching guidance never fades");
 require(guidanceVisible(1,10,0),"show window visible");
 require(!guidanceVisible(1,0,0),"faded after window");
 require(guidanceAckStage(kGuidanceAck1Ticks)==1,"ack1 window");
 require(guidanceAckStage(kGuidanceAck1Ticks+kGuidanceAckShowTicks+1)==3,"quiet between acks");
 require(guidanceAckStage(kGuidanceAck2Ticks)==2,"ack2 window");
 require(guidanceAckStage(kGuidanceAck2Ticks+kGuidanceAckShowTicks+1)==3,"quiet after ack2");
 require(guidanceBudgetTrim("short",140)=="short","trim keeps short text");
 require(guidanceBudgetTrim(std::string(200,'x'),140).size()<=140,"trim respects budget");
 // Teaching phase: no fade even with counters exhausted.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.progress.openingVictory=true;
  s.guidanceShowTicksLeft=0; s.guidanceIgnoredTicks=999999;
  require(!s.questGuidance().empty(),"teaching Quest line stays");
  require(s.wayfindingArrowVisible(),"teaching arrow stays");
  require(!s.guidanceCollapsed(),"teaching guide expanded");
  require(s.explorationGuideText(1).size()>kCollapsedGuideBudget,"teaching guide is the full card");
 }
 // After seal 1: window, fade, collapsed budget, ack, quiet, recall.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.progress.openingVictory=true;
  defeat(s,BossId::KettleWarden); // seal 1 falls; next objective elsewhere
  require(sealCount(s.bossProgress)==1,"one seal");
  s.guidanceShowTicksLeft=kGuidanceShowTicks; s.guidanceIgnoredTicks=0;
  const std::string shown=s.questGuidance();
  require(!shown.empty(),"Quest line in show window");
  require(s.wayfindingArrowVisible(),"arrow in show window");
  require(!s.guidanceCollapsed(),"guide expanded in show window");
  // Fade.
  s.guidanceShowTicksLeft=0;
  require(s.questGuidance().empty(),"Quest line fades after window");
  require(!s.wayfindingArrowVisible(),"arrow fades with Quest line");
  require(s.guidanceCollapsed(),"guide collapses after window");
  const std::string collapsed=s.explorationGuideText(1,true);
  require(collapsed.size()<=kCollapsedGuideBudget,"collapsed guide within 300 chars");
  require(collapsed.find("{Explore}")!=std::string::npos,"collapsed guide names recall press");
  // Collapsed budget in every area.
  for(int a=0;a<12;a++) {
   s.world.area=static_cast<AreaId>(a);
   require(s.explorationGuideText(1,true).size()<=kCollapsedGuideBudget,"collapsed budget every area");
  }
  s.world.area=AreaId::Market;
  // Acknowledgement: different words, short, recall named, no coords.
  s.guidanceIgnoredTicks=kGuidanceAck1Ticks;
  const std::string ack1=s.questGuidance();
  require(!ack1.empty() && ack1!=shown,"ack1 differs from verbatim Quest line");
  require(ack1.size()<=kCurrentStepBudget,"ack1 within current-step budget");
  require(ack1.find("Still there when you want it")!=std::string::npos,"ack1 acknowledges wandering");
  require(s.wayfindingArrowVisible(),"arrow returns for ack1 window");
  s.guidanceIgnoredTicks=kGuidanceAck2Ticks;
  const std::string ack2=s.questGuidance();
  require(!ack2.empty() && ack2!=ack1 && ack2!=shown,"ack2 differs again");
  require(ack2.find("No rush")!=std::string::npos,"ack2 acknowledges again");
  require(ack2.find("gate")!=std::string::npos||ack2.find("Street")!=std::string::npos
       ||ack2.find("toward")!=std::string::npos,"ack2 directions use streets/gates");
  require(ack2.find('(')==std::string::npos,"ack2 carries no coordinates");
  // Quiet after ack2: no verbatim repetition forever.
  s.guidanceIgnoredTicks=kGuidanceAck2Ticks+kGuidanceAckShowTicks+60;
  require(s.questGuidance().empty(),"quiet after acknowledgements");
  require(!s.wayfindingArrowVisible(),"arrow quiet too");
  // Recall: Explore while exploring restores guidance + expanded guide.
  require(s.beginExploration(1),"recall press accepted while exploring");
  require(s.guidanceShowTicksLeft>0,"recall reopens show window");
  require(s.guidanceIgnoredTicks==0,"recall acknowledges afresh");
  require(s.questGuidance()==shown,"recall restores Quest line");
  require(s.wayfindingArrowVisible(),"recall restores arrow");
  require(!s.guidanceCollapsed(),"recall expands guide");
  require(s.explorationGuideText(1,true).size()>collapsed.size(),"expanded guide fuller than collapsed");
 }
 // The errand after the diner is one scene, on every surface.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.progress.defeats=1;
  s.missInterior.sequenceComplete=true;
  const std::string full=s.explorationGoal();
  require(full.find("Mabel is at the counter")!=std::string::npos,"the errand names the scene in front of you");
  require(full.find("6)")==std::string::npos,"the errand is not a six-step list");
  const std::string quest=s.questGuidance();
  require(quest.find("Mabel is at the counter")!=std::string::npos,"Quest line is that scene");
  require(quest.find("More steps")==std::string::npos,"a single scene is not sent to the journal");
  const std::string place=s.placeObjectiveText();
  require(place.find("Mabel is at the counter")!=std::string::npos,"pause place line is that scene");
  const std::string guide=s.explorationGuideText(1);
  require(guide.find("2) Tickets")==std::string::npos,"guide head has no numbered list");
  require(guide.find("Mabel is at the counter")!=std::string::npos,"guide head shows the scene");
 }
 std::cout<<"living_worcester_phase_e1 checks="<<checks<<" PASS\n";
}
