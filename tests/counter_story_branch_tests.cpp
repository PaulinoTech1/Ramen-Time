// F2+F3+F4 batch, F4: a pending story branch at the Ramen counter must
// render on screen, never default the cursor to a locked option, and let
// Circle close the counter. G-063: the Fourth Egg branch sat below the
// visible scroll; the counter cursor ignored stick, hat and D-pad; Circle
// did not close the counter; X on the default "Liberation" did nothing
// because that option is locked (needsVictory) until the opening fight is
// won. The branch cursor itself moves with the stick; R1 decides it.
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static QuestLog logWith(int q,int stage,int ending=0,int choice=0,int chosenAt=0,int marks=0) { QuestLog log{}; log.stages[q]=static_cast<std::uint8_t>(stage); log.endings[q]=static_cast<std::uint8_t>(ending); log.choices[q]=static_cast<std::uint8_t>(choice); log.chosenAt[q]=static_cast<std::uint8_t>(chosenAt); log.marks[q]=static_cast<std::uint8_t>(marks); return log; }
// A session at the counter with the Fourth Egg branch pending: quest 11
// active and unchosen at its branch clock (15), the opening not yet won,
// so Liberation (option 0) is locked and the other two options are open.
static Session branchSession() {
 Session s; s.fortune.page=3; s.opening=MarketOpening::afterOrder();
 s.progress.result=RunResult::Victory; s.arena.targetHealth=0; s.meal.open();
 s.quests.stages[11]=2; s.quests.choices[11]=0; s.story.visits=15;
 s.progress.openingVictory=false;
 return s;
}
static void testOpenCursor() {
 Session s=branchSession();
 require(storyPendingQuest(s.quests,s.story.visits,StoryTrigger::Counter)==11,"branch: the Fourth Egg is the pending quest at the counter");
 require(s.counterPanel()==5,"branch: the counter reports the story panel while a branch is pending");
 auto in=idle();
 s.step(in,1);
 require(s.storyQuests.lastPending==11,"branch: the branch is open");
 require(s.storyQuests.selection==1,"branch: the opening cursor is the first unlocked option, not locked Liberation");
 auto won=branchSession(); won.progress.openingVictory=true; auto win=idle();
 won.step(win,1);
 require(won.storyQuests.selection==0,"branch: with the opening won, Liberation is selectable and the cursor starts there");
}
static void testLockedOptions() {
 require(storyOptionLocked(11,0,false),"branch: Liberation is locked while the opening is unwon");
 require(!storyOptionLocked(11,1,false),"branch: Philosophical victory is not locked");
 require(!storyOptionLocked(11,0,true),"branch: Liberation unlocks once the opening is won");
 require(storyFirstSelectableOption(11,false)==1,"branch: the first selectable option is 1 while the opening is unwon");
 require(storyFirstSelectableOption(11,true)==0,"branch: the first selectable option is 0 once the opening is won");
 Session s=branchSession();
 require(!storyChoose(s.quests,s.progress,11,0,15,false),"branch: Confirm on locked Liberation refuses");
 require(s.quests.choices[11]==0,"branch: the locked refusal records no choice");
}
static void testBranchNavSkipsLocked() {
 Session s=branchSession();
 auto in=idle(); s.step(in,1);
 require(s.storyQuests.selection==1,"nav: the cursor opens on the first unlocked option");
 in[0].z=1; s.step(in,1); in[0].z=0; s.step(in,1);
 require(s.storyQuests.selection==2,"nav: stick down moves to the next option");
 in[0].z=1; s.step(in,1); in[0].z=0; s.step(in,1);
 require(s.storyQuests.selection==1,"nav: stick down wraps past the locked option");
 in[0].z=-1; s.step(in,1); in[0].z=0; s.step(in,1);
 require(s.storyQuests.selection==2,"nav: stick up wraps past the locked option");
 require(s.meal.diners[0].cursor==0,"nav: the counter cursor never moves while the branch owns the frame");
}
static void testResolveThenCounterWorks() {
 Session s=branchSession();
 auto in=idle(); s.step(in,1);
 in[0].fire=true; s.step(in,1);
 require(s.quests.choices[11]==2 && s.quests.stages[11]==3,"resolve: Confirm on the unlocked default resolves the branch");
 require(storyPendingQuest(s.quests,s.story.visits,StoryTrigger::Counter)==-1,"resolve: no branch pending after the choice");
 require(s.meal.counterOpen,"resolve: the counter stays open after resolving");
 in[0].fire=false; s.step(in,1);
 in[0].z=1; s.step(in,1); in[0].z=0; s.step(in,1);
 require(s.meal.diners[0].cursor==1,"resolve: the counter cursor moves again once the branch is resolved");
}
static void testCircleClosesCounter() {
 Session s=branchSession();
 auto in=idle();
 for(int t=0;t<70;t++) s.step(in,1); // Past the 60-tick dodge guard.
 require(s.meal.counterOpen && s.storyQuests.lastPending==11,"close: the branch is still pending after a minute at the counter");
 require(s.counterPanel()==5,"close: the counter still reports the story panel");
 auto dodge=idle(); dodge[0].dodge=true; s.step(dodge,1);
 require(!s.meal.counterOpen,"close: Circle closes the counter");
 require(s.quests.choices[11]==0 && s.quests.stages[11]==2,"close: closing records no choice; the branch stays pending for the next visit");
 require(s.counterPanel()==0,"close: no counter panel once the counter is closed");
}
static void testBranchRendersAlone() {
 // The pending branch renders alone through the modal helper, with the
 // cursor on the first unlocked option and the Circle exit named.
 const std::string modal=storyModalText(logWith(11,2),15,StoryTrigger::Counter,nullptr,nullptr,nullptr,nullptr,480,1);
 require(modal=="[Fourth Egg Syndrome] The activists ask. Choose what happens next:\n  Liberation (win the opening fight first)\n> Philosophical victory\n  Everyone orders three\nThe choice is final. Some endings carry a reward.\nLeft stick up/down: choose | Cross/R1: decide.\nCircle: back.","render: the pending branch renders alone, cursor on the first unlocked option, Circle named");
 int lines=1,longest=0,cur=0;
 for(char c:modal) { if(c=='\n') { longest=std::max(longest,cur); cur=0; ++lines; } else ++cur; }
 longest=std::max(longest,cur);
 require(lines<=12 && modal.size()<=600 && longest<=220,"render: the modal branch text fits the modal bounds");
 // The full-mode block is byte-identical after the shared-helper
 // refactor; the renderer is a pure function of the selection.
 require(storyText(logWith(11,2),15,StoryTrigger::Counter,false,0)=="\n[Fourth Egg Syndrome] The activists ask. Choose what happens next:\n> Liberation (win the opening fight first)\n  Philosophical victory\n  Everyone orders three\nThe choice is final. Some endings carry a reward.\nLeft stick up/down: choose | Cross/R1: decide.","render: the full-mode block is byte-identical after the shared-helper refactor");
}
// Playable-path polish: the branch header agrees with its NPC. "The
// engineers asks" shipped for the six plural quest NPCs.
static void testBranchHeaderGrammar() {
 int headers=0;
 for(int q=0;q<kQuestCount;q++) {
  const QuestRecord* rec=questRecord(q);
  if(rec==nullptr || rec->dialogueHooks.branchStage<0 || rec->defaultTarget.key==nullptr) continue;
  const std::string npc=rec->defaultTarget.key;
  std::string out;
  storyBranchBlockText(QuestLog{},q,0,0,out);
  const bool plural=npc.back()=='s';
  require(out.find(npc+(plural?" ask.":" asks."))!=std::string::npos,"grammar: the branch header verb agrees with its NPC");
  require(out.find("s asks.")==std::string::npos,"grammar: no plural NPC is followed by \"asks\"");
  ++headers;
 }
 require(headers>=6,"grammar: every branching story quest renders a header");
 require(std::string(storyAskVerb("The engineers"))=="ask" && std::string(storyAskVerb("The student"))=="asks","grammar: plural and singular verbs");
}
int main() {
 testBranchHeaderGrammar();
 testOpenCursor();
 testLockedOptions();
 testBranchNavSkipsLocked();
 testResolveThenCounterWorks();
 testCircleClosesCounter();
 testBranchRendersAlone();
 std::cout<<"Counter story branch checks="<<checks<<" PASS\n";
 return 0;
}
