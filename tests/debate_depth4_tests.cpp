// Debate depth pass 4: the joiner rule reaches nav and Circle, the
// opening tick does not hear Circle, and a corrupt stage fails
// closed. Depth 3 stopped a joining player holding Confirm from
// arguing unread, but the same joiner holding the stick moved the
// cursor on the join tick, and a joiner pressing Circle backed out
// of Support, deferred from Position, or dismissed a collapse
// notice unread. A Circle press in flight on the tick the modal
// opens (aimed at leaving the counter) deferred the debate for the
// whole visit before anyone saw it. A corrupt stage read as Support
// in the confirm path, so a garbage stage with a valid position and
// the correct evidence resolved the debate. Nav stays shared
// deliberation for players already present, and Circle stays any
// present player's escape once the debate is on screen.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static std::array<ramen::Input,12> inputWith(bool interact,float z=0.f,bool dodge=false,int slot=0) {
 std::array<ramen::Input,12> in{}; in[static_cast<std::size_t>(slot)].connected=true;
 in[static_cast<std::size_t>(slot)].interact=interact; in[static_cast<std::size_t>(slot)].z=z;
 in[static_cast<std::size_t>(slot)].dodge=dodge; return in;
}
int main() {
 using namespace ramen;
 // A joining player holding the stick does not move the cursor on
 // the join tick; returning toward neutral and pushing again does.
 // A player already present still navigates (shared deliberation).
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  auto join=inputWith(false); join[1].connected=true; join[1].z=1.f;
  d.step(join,3,7);
  require(d.selection==0,"joiner holding stick does not move cursor unread");
  d.step(join,3,7);
  require(d.selection==0,"joiner stick still held does not move cursor");
  auto neutral=inputWith(false); neutral[1].connected=true;
  d.step(neutral,3,7);
  auto push=inputWith(false); push[1].connected=true; push[1].z=1.f;
  d.step(push,3,7);
  require(d.selection==1,"joiner fresh push after neutral moves cursor");
  d.step(neutral,3,7);
  d.step(inputWith(false,1.f),3,7);
  require(d.selection==2,"present player nav stays shared deliberation");
 }
 // A joining player pressing Circle does not back out of Support,
 // defer from Position, or dismiss a collapse notice unread; a
 // present player's Circle still does all three.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7); d.step(inputWith(true),1,7); d.step(inputWith(false),1,7);
  require(d.stage==DebateStage::Support,"setup: support stage");
  auto join=inputWith(false); join[1].connected=true; join[1].dodge=true;
  auto r=d.step(join,3,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Support,"joiner circle does not back out of support unread");
  auto present=inputWith(false); present[1].connected=true; present[1].dodge=true;
  r=d.step(present,3,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Position,"present player circle still backs out");
  Debate p; p.begin(); p.step(inputWith(false),1,7);
  auto joinP=inputWith(false); joinP[2].connected=true; joinP[2].dodge=true;
  r=p.step(joinP,5,7);
  require(r==DebateOutcome::Open && p.open() && p.closedAt==-1,"joiner circle does not defer from position unread");
  Debate c; c.begin(); c.step(inputWith(false),1,7); c.step(inputWith(true),1,7); c.step(inputWith(false),1,7);
  r=c.step(inputWith(true),1,7);
  require(r==DebateOutcome::Collapsed,"setup: wrong support collapses");
  c.step(inputWith(false),1,7);
  auto joinC=inputWith(false); joinC[3].connected=true; joinC[3].dodge=true;
  r=c.step(joinC,9,7);
  require(r==DebateOutcome::Open && c.stage==DebateStage::Collapsed,"joiner circle does not dismiss collapse unread");
  auto presentC=inputWith(false); presentC[3].connected=true; presentC[3].dodge=true;
  r=c.step(presentC,9,7);
  require(r==DebateOutcome::Closed && !c.open(),"present player circle still dismisses collapse");
 }
 // A Circle press in flight on the opening tick does not defer the
 // debate for the whole visit; the next Circle press does.
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"setup: Perfect Pressure resolved first");
  require(debateStep(runtime,inputWith(false,0.f,true),1,log,progress,6,7,false),"opening tick circle does not defer unseen debate");
  require(runtime.debate.open() && runtime.debate.stage==DebateStage::Position && runtime.debate.closedAt==-1,"debate still on screen after opening circle");
  require(!debateStep(runtime,inputWith(false,0.f,true),1,log,progress,6,7,false),"next circle press defers cleanly");
  require(!runtime.debate.open() && runtime.debate.closedAt==7,"deferral recorded for this visit");
 }
 // A corrupt stage fails closed to the positions: it never resolves
 // or collapses, whatever position/support it carries.
 for(int bad : {-1,4,99}) {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  d.stage=static_cast<DebateStage>(bad); d.position=0; d.selection=2; d.confirmHeld.fill(false);
  auto r=d.step(inputWith(true),1,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Position && d.position==-1 && d.support==-1,"corrupt stage returns to positions, never resolves");
 }
 // Denominator re-pin: all 9 position/support combos, exactly the
 // 3 matching arguments resolve and the 6 mismatches collapse with
 // a rebuttal in the borrowed team's voice.
 for(int position=0;position<3;position++) for(int support=0;support<3;support++) {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  d.stage=DebateStage::Support; d.position=position; d.selection=support; d.confirmHeld.fill(false);
  auto r=d.step(inputWith(true),1,7);
  const bool matching=support==kDebateCorrectSupport[static_cast<std::size_t>(position)];
  require(matching?(r==DebateOutcome::Resolved):(r==DebateOutcome::Collapsed),"only matching evidence resolves");
  if(!matching) require(d.text({{"A","B","C"}}).find("falls apart")!=std::string::npos,"collapse answered by rebuttal");
 }
 require(validDebate(),"evidence bijection and rebuttal table valid");
 std::cout<<"debate_depth4 checks="<<checks<<" PASS\n"; return 0;
}
