// Debate depth pass 3: corrupt state fails closed, a joining player
// cannot argue unread, and the resolver is attributed. A corrupt
// cursor or argued position indexed the evidence table out of bounds
// (UBSan) and could resolve the debate; selection now wraps into
// range and an invalid position returns to the positions without
// resolving or collapsing. A slot that newly appears in presence
// holding Confirm fired an edge on its first tick, so a player
// mashing to join could argue a position (or present evidence, or
// dismiss a collapse) they never read; a fresh slot must release
// Confirm before it counts, like every stage transition already
// required. Nav stays shared deliberation. An ungoverned resolve
// recorded lastChoicePlayer -1 even though a known slot presented
// the evidence; the generic branch path already attributes its
// confirmer, and the debate now does too.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static std::array<ramen::Input,12> inputWith(bool interact,float z=0.f,bool dodge=false,int slot=0) {
 std::array<ramen::Input,12> in{}; in[static_cast<std::size_t>(slot)].connected=true;
 in[static_cast<std::size_t>(slot)].interact=interact; in[static_cast<std::size_t>(slot)].z=z;
 in[static_cast<std::size_t>(slot)].dodge=dodge; return in;
}
int main() {
 using namespace ramen;
 const std::array<const char*,3> positions{{"POS-UNJUST","POS-REASON","POS-CHICKEN"}};
 // A joining player holding Confirm does not argue on the join tick;
 // releasing and pressing again does.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  auto join=inputWith(false); join[1].connected=true; join[1].interact=true;
  auto r=d.step(join,3,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Position && d.position==-1,"joiner holding confirm does not argue unread");
  auto release=inputWith(false); release[1].connected=true;
  d.step(release,3,7); // joiner releases Confirm while present
  auto press=inputWith(false); press[1].connected=true; press[1].interact=true;
  r=d.step(press,3,7);
  require(d.stage==DebateStage::Support && d.position==0,"joiner fresh press after release argues");
 }
 // A joining player holding Confirm in Support does not present
 // evidence; a returning player holding Confirm does not dismiss a
 // collapse notice.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7); d.step(inputWith(true),1,7); d.step(inputWith(false),1,7);
  auto join=inputWith(false); join[2].connected=true; join[2].interact=true;
  auto r=d.step(join,5,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Support && d.support==-1,"joiner holding confirm does not present evidence unread");
  Debate c; c.begin(); c.step(inputWith(false),1,7); c.step(inputWith(true),1,7); c.step(inputWith(false),1,7);
  r=c.step(inputWith(true),1,7);
  require(r==DebateOutcome::Collapsed,"setup: wrong support collapses");
  c.step(inputWith(false),1,7);
  auto rejoin=inputWith(false); rejoin[3].connected=true; rejoin[3].interact=true;
  r=c.step(rejoin,9,7);
  require(r==DebateOutcome::Open && c.stage==DebateStage::Collapsed,"returning player holding confirm does not dismiss the collapse");
 }
 // Ungoverned resolve attributes the presenting slot, like the
 // generic branch path; governed resolve still attributes the host.
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"setup: Perfect Pressure resolved first");
  const unsigned presence=1u<<7;
  require(storyStep(runtime,inputWith(false,0.f,false,7),presence,log,progress,7,StoryTrigger::Counter,false),"slot 7 opens the debate");
  require(storyStep(runtime,inputWith(true,0.f,false,7),presence,log,progress,7,StoryTrigger::Counter,false),"slot 7 argues position 0");
  require(storyStep(runtime,inputWith(false,0.f,false,7),presence,log,progress,7,StoryTrigger::Counter,false),"slot 7 releases");
  for(int i=0;i<2;i++) {
   require(storyStep(runtime,inputWith(false,1.f,false,7),presence,log,progress,7,StoryTrigger::Counter,false),"slot 7 moves to the harm evidence");
   require(storyStep(runtime,inputWith(false,0.f,false,7),presence,log,progress,7,StoryTrigger::Counter,false),"slot 7 nav release");
  }
  require(storyStep(runtime,inputWith(true,0.f,false,7),presence,log,progress,7,StoryTrigger::Counter,false),"slot 7 presents the harm evidence");
  // A sound argument earns the floor (debate_floor.h): the presenting
  // slot is attributed when it takes the floor; the ending waits for
  // the floor to be held, so no completion is queued yet.
  require(debateOnFloor(log) && log.stages[6]==2 && debateFloorPosition(log)==0,"ungoverned debate earns the floor");
  require(runtime.lastChoiceQuest==-1 && runtime.lastChoicePlayer==7,"ungoverned floor attributes the presenting slot and queues no completion");
  require(storyDebateFloorWon(log,progress,7,false) && log.stages[6]==3,"holding the floor resolves the ungoverned debate");
 }
 // Corrupt cursor wraps into range instead of arguing a position
 // that does not exist; the menu always shows a cursor.
 {
  Debate d; d.begin(); d.step(inputWith(false),1,7); d.selection=98; // wraps to position 2
  require(has(d.text(positions),"> "),"corrupt cursor still renders a cursor");
  auto r=d.step(inputWith(true),1,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Support && d.position>=0 && d.position<3,"corrupt cursor argues a real position");
  Debate n; n.begin(); n.step(inputWith(false),1,7); n.selection=-2;
  n.step(inputWith(false,1.f),1,7);
  require(n.selection>=0 && n.selection<4,"negative cursor wraps into range on nav");
  Debate s; s.begin(); s.step(inputWith(false),1,7); s.step(inputWith(true),1,7); s.step(inputWith(false),1,7);
  s.selection=99;
  r=s.step(inputWith(true),1,7);
  require(s.support>=0 && s.support<3,"corrupt support cursor presents real evidence");
 }
 // Corrupt argued position fails closed: no resolve, no collapse, no
 // out-of-bounds evidence read; back to the positions to re-argue.
 for(int bad : {-1,3,99}) {
  Debate d; d.begin(); d.step(inputWith(false),1,7);
  d.stage=DebateStage::Support; d.position=bad; d.selection=0; d.confirmHeld.fill(false);
  auto r=d.step(inputWith(true),1,7);
  require(r==DebateOutcome::Open && d.stage==DebateStage::Position && d.position==-1,"corrupt position returns to positions, never resolves or collapses");
 }
 // A resolve the engine refuses (choice already recorded) stays on
 // the modal and keeps the Circle escape; nothing double-grants.
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"setup: Perfect Pressure resolved first");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"debate opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"position 0 argued");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"support release");
  for(int i=0;i<2;i++) {
   require(storyStep(runtime,inputWith(false,1.f),1,log,progress,7,StoryTrigger::Counter,false),"move to harm evidence");
   require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"nav release");
  }
  log.choices[6]=1; // corrupt: choice recorded while branch pending
  // Direct debateStep: storyStep no longer routes here once a choice
  // is recorded, so the refused-resolve path is the wrapper's own.
  require(debateStep(runtime,inputWith(true),1,log,progress,6,7,false),"refused resolve keeps the modal");
  require(log.stages[6]==2 && (progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))==0,"refused resolve grants nothing");
  require(debateStep(runtime,inputWith(false,0.f,true),1,log,progress,6,7,false),"circle still backs out after a refused resolve");
  require(runtime.debate.stage==DebateStage::Position,"back-out returns to positions");
 }
 std::cout<<"debate_depth3 checks="<<checks<<" PASS\n"; return 0;
}
