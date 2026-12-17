// A2 guard half: the Market story-quest branch step runs only in the
// Market. Quests 12, 13, and 21 are the Market-triggered story quests;
// their branch text has no production display surface outside the
// counter ladder, and the branch step used to run in every area while
// exploring, consuming the frame and resolving invisible choices (quest
// 21 can start a fight from one). The guard mirrors the Market sync line
// directly above the call site: outside the Market the step never runs,
// so input reaches movement and the quest state cannot change. Inside
// the Market the branch behaves exactly as before. No display surface is
// built here; that waits for the R2/R4 surfaces in batch P3.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/story_quests.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.world.enter(presence); s.world.area=area;
}
// Resolve every earlier Market branch with a non-victory option until the
// wanted quest is pending, mirroring the real flow where the player
// resolves each branch as it appears.
static void drainUntil(QuestLog& log,CampaignProgress& progress,int clock,StoryTrigger trigger,int want) {
 for(int i=0;i<24;i++) {
  const int quest=storyPendingQuest(log,clock,trigger);
  if(quest<0) { require(false,"drain ran out of pending branches"); return; }
  if(quest==want) return;
  bool done=false;
  for(int o=0;o<storyOptionCount(quest);o++) {
   const auto* opt=storyOption(quest,o);
   if(opt!=nullptr && opt->needsVictory) continue;
   if(storyChoose(log,progress,quest,o,clock,false)) { done=true; break; }
  }
  require(done,"drain resolves an earlier branch");
 }
 require(false,"drain did not reach the wanted branch");
}
static QuestLog pendingLog(int want) {
 QuestLog log; CampaignProgress progress;
 storySync(log,6,StoryTrigger::Market);
 drainUntil(log,progress,6,StoryTrigger::Market,want);
 require(storyPendingQuest(log,6,StoryTrigger::Market)==want,"the wanted Market quest is pending at visit 6");
 return log;
}
static void installPending(Session& s,int want,AreaId area,int minuteOfDay) {
 s.quests=pendingLog(want);
 s.progress.openingVictory=true;
 s.world.visits[0]=6; s.storyQuests.lastMarketVisit=6;
 s.clock.minuteOfDay=minuteOfDay; s.clock.tickInMinute=0;
 (void)area;
}
static void pressConfirm(Session& s) { auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1); }
int main() {
 // --- Quest 12 outside the Market: no consumption, no resolution. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); installPending(s,12,AreaId::PortlandStreet,480);
  const float x0=s.world.walkers[0].x,z0=s.world.walkers[0].z;
  pressConfirm(s); pressConfirm(s);
  auto nav=idle(); nav[0].z=1.f; s.step(nav,1); s.step(idle(),1);
  require(s.quests.stages[12]==2 && s.quests.choices[12]==0,"quest 12 stays active and unchosen outside the Market");
  require(s.storyQuests.lastPending==-1 && s.storyQuests.selection==0,"the branch step never ran outside the Market");
  require(s.progress.kind==RunKind::Opening,"no fight is triggered from the guarded branch");
  require(s.world.walkers[0].x!=x0 || s.world.walkers[0].z!=z0,"movement input reaches the walker outside the Market");
 }
 // --- Quest 13 outside the Market: the late-night modal never opens. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); installPending(s,13,AreaId::PortlandStreet,150);
  pressConfirm(s);
  auto nav=idle(); nav[0].z=1.f; s.step(nav,1); s.step(idle(),1);
  require(!s.storyQuests.lateNight.open(),"the late-night modal never opens outside the Market");
  require(s.quests.stages[13]==2 && s.quests.choices[13]==0,"quest 13 stays active and unchosen outside the Market");
  require(!s.storyQuests.lateNight.openCooking,"no cooking request leaks from the guarded branch");
 }
 // --- Quest 21 outside the Market: the invisible fight never starts. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1); installPending(s,21,AreaId::PortlandStreet,480);
  auto nav=idle(); nav[0].z=-1.f; s.step(nav,1); s.step(idle(),1);
  pressConfirm(s); pressConfirm(s);
  require(s.quests.stages[21]==2 && s.quests.choices[21]==0,"quest 21 stays active and unchosen outside the Market");
  require(s.storyQuests.lastPending==-1,"the branch step never ran outside the Market");
  require(s.progress.kind==RunKind::Opening,"no rematch fight starts from the guarded branch");
 }
 // --- Market control: quest 12 (the Alleyway Chairman) is a walking event in
 // the Market. A stray Confirm chooses nothing; the regulars' crate opens it. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); installPending(s,12,AreaId::Market,480);
  s.step(idle(),1);
  auto confirm=idle(); confirm[0].interact=true; s.step(confirm,1); s.step(idle(),1);
  require(s.quests.stages[12]==2 && s.quests.choices[12]==0 && !s.marketStoryModalOpen(),"quest 12 never resolves from a Confirm away from the crate");
  s.world.walkers[0]={kChairmanCrateX+0.8f,kChairmanCrateZ}; s.step(idle(),1); s.step(idle(),1);
  s.step(confirm,1); s.step(idle(),1);
  require(s.marketStoryModalOpen() && s.storyQuests.chairman.open(),"quest 12 opens at the regulars' crate in the Market");
 }
 // --- Market control: the quest 13 modal still opens in the Market. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); installPending(s,13,AreaId::Market,150);
  s.step(idle(),1);
  require(s.storyQuests.lateNight.open(),"the late-night modal opens in the Market at 2:13 AM");
 }
 // --- Counter control: the Counter branch step is untouched. ---
 {
  HEAP_SESSION(s);
  s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15);
  for(auto& p:s.arena.players) p.health=0;
  s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15);
  require(s.openCounter(),"first counter opening");
  auto leave=[&]() { s.meal.counterOpen=false; };
  leave(); require(s.openCounter(),"second opening");
  leave(); require(s.openCounter(),"third opening");
  leave(); require(s.openCounter(),"fourth opening");
  require(storyPendingQuest(s.quests,4,StoryTrigger::Counter)!=-1,"visit 4: a Counter branch is pending");
  panelRecord(s.quests,0); // the tasting panel batch is played in pressure_panel_tests; the party comes back with it run
  Inputs off{}; off[0].connected=true; s.step(off,15);
  Inputs on{}; on[0].connected=true; on[0].interact=true; s.step(on,15);
  require(s.quests.stages[7]==3,"the Counter branch still resolves at the counter");
 }
 std::cout<<"market-story-guard checks="<<checks<<" PASS\n"; return 0;
}
