// The Great Ramen Debate (story quest 6): playable reasoning.
// Position + supporting evidence; only a sound argument reaches the
// authored outcome; a wrong support collapses the argument with no choice
// recorded and no reward granted; the debate reopens next visit; the
// Clear Table Shoyu is granted exactly once.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static std::array<ramen::Input,12> inputWith(bool interact,float z=0.f) { std::array<ramen::Input,12> in{}; in[0].connected=true; in[0].interact=interact; in[0].z=z; return in; }
static ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
static void leaveCounter(ramen::Session& s) { s.meal.counterOpen=false; }
int main() {
 using namespace ramen;
 require(validDebate(),"debate evidence is a bijection: one correct support per position");
 require(validQuestRecords(),"story quest records still valid with the debate modal");
 // --- Debate modal unit: nav, position, support, collapse, dismiss ---
 {
  Debate d;
  require(!d.open(),"debate starts closed");
  d.begin();
  require(d.open() && d.stage==DebateStage::Position && d.selection==0,"begin opens at Position, selection 0");
  auto r=d.step(inputWith(false),1,7); require(r==DebateOutcome::Open,"release tick after begin clears the held inputs");
  r=d.step(inputWith(false,1.f),1,7); require(r==DebateOutcome::Open && d.selection==1,"nav down moves to position 1");
  r=d.step(inputWith(false),1,7); require(r==DebateOutcome::Open && d.selection==1,"release holds the cursor");
  r=d.step(inputWith(false,-1.f),1,7); require(r==DebateOutcome::Open && d.selection==0,"nav up returns to position 0");
  r=d.step(inputWith(false),1,7);
  r=d.step(inputWith(false,-1.f),1,7); require(r==DebateOutcome::Open && d.selection==3,"nav up from 0 wraps to Not now (the fourth Position option)");
  r=d.step(inputWith(false),1,7);
  r=d.step(inputWith(false,-1.f),1,7); require(r==DebateOutcome::Open && d.selection==2,"nav up from Not now wraps to position 2");
  r=d.step(inputWith(false),1,7);
  r=d.step(inputWith(true),1,7); require(r==DebateOutcome::Open && d.stage==DebateStage::Support && d.position==2 && d.selection==0,"confirming a position opens Support with selection 0");
  r=d.step(inputWith(false),1,7);
  r=d.step(inputWith(true),1,7); require(r==DebateOutcome::Collapsed && d.stage==DebateStage::Collapsed && d.closedAt==7,"wrong support collapses the argument and marks the visit");
  r=d.step(inputWith(false),1,7); require(r==DebateOutcome::Open,"collapse notice holds on release");
  r=d.step(inputWith(true),1,7); require(r==DebateOutcome::Closed && !d.open(),"confirming the collapse notice closes the modal");
  Debate t; t.begin();
  const std::array<const char*,3> positions{{"The restriction is unjustified: no harm was established","The restriction is reasonable: almost nobody needs four","The chickens are the problem"}};
  require(has(t.text(positions),"Make your argument") && has(t.text(positions),"unjustified") && has(t.text(positions),"Not now"),"Position menu shows the authored options and Not now");
  t.step(inputWith(false),1,7); t.step(inputWith(true),1,7);
  require(has(t.text(positions),"Support your argument") && has(t.text(positions),"one example of harm"),"Support menu shows the three evidence items");
  // Phase 10: Not now defers cleanly without collapsing.
  Debate n; n.begin();
  require(has(n.text(positions),"Not now"),"Position menu offers Not now");
  auto nr=n.step(inputWith(false),1,7);
  for(int i=0;i<3;i++) { auto nav=inputWith(false,1.f); nr=n.step(nav,1,7); nr=n.step(inputWith(false),1,7); }
  require(n.selection==3,"nav down three times reaches Not now");
  nr=n.step(inputWith(false),1,7);
  nr=n.step(inputWith(true),1,7); require(nr==DebateOutcome::Closed && !n.open() && n.closedAt==7 && n.position==-1,"Not now closes the modal, marks the visit, and records no position");
 }
 // --- Integration: reasoned victory (position 0 + harm evidence, support 2) ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"A: Perfect Pressure resolved first");
  require(storyPendingQuest(log,7,StoryTrigger::Counter)==6,"A: the Debate is pending at visit 7");
  require(has(storyText(log,7,StoryTrigger::Counter,false,0),"Choose what happens next"),"A: without a debate the plain branch menu renders");
  require(has(storyText(log,7,StoryTrigger::Counter,false,0,&runtime.debate),"Make your argument"),"A: with a debate the Position menu renders");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"A: debate modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"A: position 0 argued");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"A: support release");
  for(int i=0;i<2;i++) { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,7,StoryTrigger::Counter,false),"A: support moves to the harm question"); require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"A: support nav release"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"A: harm evidence presented");
  require(debateOnFloor(log) && log.stages[6]==2 && log.choices[6]==0 && debateFloorPosition(log)==0,"A: the sound argument earns the floor, not the ending");
  require(storyDebateFloorWon(log,progress,7,false),"A: holding the floor in the courtyard settles it");
  require(log.stages[6]==3 && log.endings[6]==1,"A: reasoned victory completes Happy");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))!=0,"A: Clear Table Shoyu granted");
  require(has(storyText(log,8,StoryTrigger::Counter,false,0,&runtime.debate),"already on the table"),"A: the result shows on the next visit");
  require(!has(storyText(log,9,StoryTrigger::Counter,false,0,&runtime.debate),"already on the table"),"A: the result is gone the visit after");
  require(!storyChoose(log,progress,6,0,8,false),"A: a completed debate cannot be chosen again");
 }
 // --- Integration: stalemate (position 1 + need count, support 0) grants nothing ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"B: Perfect Pressure resolved first");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"B: debate modal opens");
  { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,7,StoryTrigger::Counter,false),"B: position moves to the reasonable case"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"B: position 1 argued");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"B: support release");
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"B: need count presented");
  require(debateOnFloor(log) && log.stages[6]==2 && log.choices[6]==0 && debateFloorPosition(log)==1,"B: the sound argument earns the floor, not the ending");
  require(storyDebateFloorWon(log,progress,7,false),"B: holding the floor in the courtyard settles it");
  require(log.stages[6]==3 && log.endings[6]==3,"B: stalemate completes Ambiguous");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))==0,"B: stalemate grants no Clear Table Shoyu");
 }
 // --- Integration: chickens (position 2 + exhibit, support 1) keeps the crazy ending ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"C: Perfect Pressure resolved first");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"C: debate modal opens");
  // Nav up twice: 0 wraps to Not now (3), then to the chickens (2).
  for(int i=0;i<2;i++) { auto nav=inputWith(false,-1.f); require(storyStep(runtime,nav,1,log,progress,7,StoryTrigger::Counter,false),"C: position wraps up"); require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"C: position release"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"C: position 2 argued");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"C: support release");
  { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,7,StoryTrigger::Counter,false),"C: support moves to the exhibit"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"C: exhibit presented");
  require(debateOnFloor(log) && log.stages[6]==2 && log.choices[6]==0 && debateFloorPosition(log)==2,"C: the sound argument earns the floor, not the ending");
  require(storyDebateFloorWon(log,progress,7,false),"C: holding the floor in the courtyard settles it");
  require(log.stages[6]==3 && log.endings[6]==4,"C: chickens completes Crazy");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))==0,"C: chickens grants no Clear Table Shoyu");
 }
 // --- Integration: collapse records nothing, defers to next visit, retry resolves ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"D: Perfect Pressure resolved first");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"D: debate modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"D: position 0 argued");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"D: support release");
  { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,7,StoryTrigger::Counter,false),"D: support moves to the exhibit"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"D: wrong support collapses the argument");
  require(log.stages[6]==2 && log.choices[6]==0,"D: the collapse records no choice");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))==0,"D: the collapse grants no Clear Table Shoyu");
  require(has(storyText(log,7,StoryTrigger::Counter,false,0,&runtime.debate),"falls apart"),"D: the collapse notice shows");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"D: collapse notice holds on release");
  require(!storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"D: dismissing the collapse closes the modal for this visit");
  require(log.stages[6]==2 && log.choices[6]==0,"D: the branch is still open after the collapse");
  require(has(storyText(log,7,StoryTrigger::Counter,false,0,&runtime.debate),"Come back on another visit"),"D: the deferral notice shows this visit");
  require(storyStep(runtime,inputWith(false),1,log,progress,8,StoryTrigger::Counter,false),"D: the debate reopens next visit");
  require(storyStep(runtime,inputWith(true),1,log,progress,8,StoryTrigger::Counter,false),"D: retry position 0 argued");
  require(storyStep(runtime,inputWith(false),1,log,progress,8,StoryTrigger::Counter,false),"D: retry support release");
  for(int i=0;i<2;i++) { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,8,StoryTrigger::Counter,false),"D: retry support moves to the harm question"); require(storyStep(runtime,inputWith(false),1,log,progress,8,StoryTrigger::Counter,false),"D: retry support nav release"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,8,StoryTrigger::Counter,false),"D: retry harm evidence presented");
  require(debateOnFloor(log) && log.stages[6]==2 && log.choices[6]==0 && debateFloorPosition(log)==0,"D: the sound argument earns the floor, not the ending");
  require(storyDebateFloorWon(log,progress,8,false),"D: holding the floor in the courtyard settles it");
  require(log.stages[6]==3 && log.endings[6]==1 && (progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))!=0,"D: the retry resolves and grants Dialectic once");
 }
 // --- Integration (Phase 10): Not now defers cleanly, no collapse, reopens next visit ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,7,StoryTrigger::Counter);
  require(storyChoose(log,progress,7,0,7,false),"E: Perfect Pressure resolved first");
  require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"E: debate modal opens");
  require(has(storyText(log,7,StoryTrigger::Counter,false,0,&runtime.debate),"Not now"),"E: the Position menu offers Not now");
  for(int i=0;i<3;i++) { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,7,StoryTrigger::Counter,false),"E: nav to Not now"); require(storyStep(runtime,inputWith(false),1,log,progress,7,StoryTrigger::Counter,false),"E: nav release"); }
  require(!storyStep(runtime,inputWith(true),1,log,progress,7,StoryTrigger::Counter,false),"E: Not now closes the modal for this visit");
  require(log.stages[6]==2 && log.choices[6]==0,"E: Not now records no choice");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))==0,"E: Not now grants no Clear Table Shoyu");
  require(has(storyText(log,7,StoryTrigger::Counter,false,0,&runtime.debate),"Come back on another visit"),"E: the deferral notice shows this visit");
  require(storyStep(runtime,inputWith(false),1,log,progress,8,StoryTrigger::Counter,false),"E: the debate reopens next visit");
  require(storyStep(runtime,inputWith(true),1,log,progress,8,StoryTrigger::Counter,false),"E: retry position 0 argued");
  require(storyStep(runtime,inputWith(false),1,log,progress,8,StoryTrigger::Counter,false),"E: retry support release");
  for(int i=0;i<2;i++) { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,8,StoryTrigger::Counter,false),"E: retry support moves to the harm question"); require(storyStep(runtime,inputWith(false),1,log,progress,8,StoryTrigger::Counter,false),"E: retry support nav release"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,8,StoryTrigger::Counter,false),"E: retry harm evidence presented");
  require(debateOnFloor(log) && log.stages[6]==2 && log.choices[6]==0 && debateFloorPosition(log)==0,"E: the sound argument earns the floor, not the ending");
  require(storyDebateFloorWon(log,progress,8,false),"E: holding the floor in the courtyard settles it");
  require(log.stages[6]==3 && log.endings[6]==1 && (progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))!=0,"E: the retry resolves and grants Dialectic once");
 }
 // --- Session integration: seven counter visits reach the debate; the modal earns the floor (debate_floor_tests plays it) ---
 {
  Session s=ready();
  require(s.openCounter(),"S: first counter opening");
  require(s.story.visits==1,"S: visit 1");
  leaveCounter(s); require(s.openCounter() && s.story.visits==2,"S: visit 2");
  leaveCounter(s); require(s.openCounter() && s.story.visits==3,"S: visit 3");
  leaveCounter(s); require(s.openCounter() && s.story.visits==4,"S: visit 4");
  require(storyPendingQuest(s.quests,4,StoryTrigger::Counter)==7,"S: visit 4: Perfect Pressure pending");
  panelRecord(s.quests,0); // the tasting panel batch is played in pressure_panel_tests; here the party comes back with it run
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(s.quests.stages[7]==3,"S: Perfect Pressure resolved in the Session");
  leaveCounter(s); require(s.openCounter() && s.story.visits==5,"S: visit 5");
  leaveCounter(s); require(s.openCounter() && s.story.visits==6,"S: visit 6");
  leaveCounter(s); require(s.openCounter() && s.story.visits==7,"S: visit 7");
  require(storyPendingQuest(s.quests,7,StoryTrigger::Counter)==6,"S: visit 7: the Debate is pending");
  // Quest 7's Perfect Pressure challenge modal is still open from visit 4
  // (it reopens on every counter visit until completed); dodge it first,
  // then the debate modal opens on the next frame.
  { auto dodge=inputWith(false); dodge[0].dodge=true; s.step(dodge,15); }
  s.step(inputWith(false),15);
  s.step(inputWith(true),15);
  s.step(inputWith(false),15);
  { auto nav=inputWith(false,1.f); s.step(nav,15); }
  s.step(inputWith(false),15);
  { auto nav=inputWith(false,1.f); s.step(nav,15); }
  s.step(inputWith(false),15);
  s.step(inputWith(true),15);
  require(debateOnFloor(s.quests) && s.quests.stages[6]==2 && s.quests.choices[6]==0 && debateFloorPosition(s.quests)==0,"S: the sound argument earns the floor, not the ending");
  require(storyDebateFloorWon(s.quests,s.progress,s.story.visits,false),"S: holding the floor in the courtyard settles it");
  require(s.quests.stages[6]==3 && s.quests.endings[6]==1 && (s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))!=0,"S: the Session debate resolves and grants Dialectic");
 }
 std::cout<<"debate checks="<<checks<<" PASS\n"; return 0;
}
