// D13 (hardware test 2026-12-11): arriving in the Market through a gate
// with the stick held opened a pending Market story branch (The
// Alleyway Chairman then, The shop at 2:13 AM) that took the stick, so the
// player stood frozen for the full 1200-tick (20 s) idle defer, with
// nothing saying movement was locked.
//
// Fix (story_quests.h, session.h): a stick held off-centre for
// kMarketStoryWalkAwayTicks (45 ticks, 0.75 s) while a Market branch is
// open is a player walking away. The branch defers to the next Market
// visit (the quest stays pending; nothing is chosen), an ambient line
// says so, and the player walks on. Stick taps still move the cursor,
// a released stick still lets the player read and choose, and the
// counter trigger is unchanged.
//
// D20: the same branch swallowed Collect, so after a retreat into the
// Market the counter would not open until the branch went away. A fresh
// Collect press now sets the branch aside and opens the counter.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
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
static bool retreats(Session& s,unsigned presence) {
 s.step(idle(),presence);
 auto sq=idle(); sq[0].collect=true; s.step(sq,presence);
 s.step(idle(),presence);
 return s.world.area==AreaId::Market;
}
// Visit 10 brings quest 12 (the Alleyway Chairman) up first, and it is a
// walking event now that never opens the branch, so settle it the way a
// player would before the generic quest 13 branch is tested.
static void settleChairman(Session& s) {
 s.quests.discover(12); s.quests.activate(12);
 chairmanRecord(s.quests,true,0,false);
 storyChoose(s.quests,s.progress,12,0,3,false);
}
static Inputs stick(float x,float z) { auto in=idle(); in[0].x=x; in[0].z=z; return in; }
// Ticks of a held stick until the Market branch is gone; -1 if still open after n.
static int holdUntilDeferred(Session& s,unsigned presence,float x,float z,int n) {
 for(int t=0;t<n;t++) { s.step(stick(x,z),presence); if(!s.marketStoryModalOpen()) return t+1; }
 return -1;
}
int main() {
 // --- 1. Quest 13 after a retreat: holding the stick walks away from it. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  require(retreats(s,3),"q13: retreat reaches the Market");
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"q13: the branch opens on arrival");
  const float x0=s.world.walkers[0].x;
  const int d=holdUntilDeferred(s,3,1.f,0.f,200);
  require(d>0,"q13: a held stick defers the branch");
  require(d<=kMarketStoryWalkAwayTicks+2,"q13: the defer comes within the walk-away window, not the 20 s idle limit");
  require(s.quests.choices[13]==0 && s.quests.stages[13]==2,"q13: walking away chooses nothing; the quest stays pending");
  require(s.ambientText.find("next Market visit")!=std::string::npos,"q13: an ambient line says where the story went");
  for(int t=0;t<30;t++) s.step(stick(1.f,0.f),3);
  require(s.world.walkers[0].x>x0+0.5f,"q13: the player walks on after walking away");
  require(!s.marketStoryModalOpen(),"q13: the branch stays closed for the rest of this visit");
 }
 // --- 2. The generic branch (quest 13; quests 12 and 21 are walking events now): walking away
 // defers it, no second branch opens behind it, and it re-opens on the next visit. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  s.world.visits[0]=10; s.storyQuests.lastMarketVisit=10; // quest 13 is always at its branch
  settleChairman(s); require(s.quests.discover(13) && s.quests.activate(13),"q13 again: quest 12 active");
  require(retreats(s,3),"q13 again: retreat reaches the Market");
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"q13 again: the branch opens on arrival");
  const int d=holdUntilDeferred(s,3,0.f,1.f,200); // stick held down: walking, not a cursor step
  require(d>0 && d<=kMarketStoryWalkAwayTicks+2,"q13 again: a held stick defers the branch within the window");
  require(s.quests.choices[13]==0 && s.quests.stages[13]==2,"q13 again: nothing is chosen");
  for(int t=0;t<60;t++) s.step(stick(1.f,0.f),3);
  require(!s.marketStoryModalOpen(),"q13 again: no second branch opens behind the deferred one this visit");
  s.world.visits[0]++; s.step(idle(),3);
  require(s.marketStoryModalOpen(),"q13 again: the branch re-opens on the next visit");
 }
 // --- 3. Taps still navigate, and a released stick still reads and chooses. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  s.world.visits[0]=10; s.storyQuests.lastMarketVisit=10;
  settleChairman(s); require(s.quests.discover(13) && s.quests.activate(13),"tap: quest 13 active");
  require(retreats(s,3),"tap: retreat reaches the Market");
  s.step(idle(),3);
  s.step(idle(),3); // release the arrival latch
  const int before=s.storyQuests.lateNight.selection; // quest 13 runs its own late-night menu
  for(int t=0;t<6;t++) s.step(stick(0.f,1.f),3);
  for(int t=0;t<6;t++) s.step(idle(),3);
  require(s.marketStoryModalOpen(),"tap: a short stick tap keeps the branch open");
  require(s.storyQuests.lateNight.selection!=before,"tap: a short stick tap moves the cursor");
  for(int t=0;t<600;t++) s.step(idle(),3);
  require(s.marketStoryModalOpen(),"tap: an idle reader keeps the branch (the 20 s idle limit is unchanged)");
  const auto stage0=s.storyQuests.lateNight.stage; const auto mark0=s.quests.marks[13];
  auto x=idle(); x[0].interact=true; s.step(x,3); s.step(idle(),3);
  require(s.quests.choices[13]!=0 || s.storyQuests.lateNight.stage!=stage0 || s.quests.marks[13]!=mark0,"tap: Confirm still acts on the menu (quest 13's first press moves its late-night chain)");
 }
 // --- 4. Gate arrival (the device path): walk from the Lake into the Market holding the stick (Portland
 // Street's east gate is guarded in a fresh save; the Lake's north gate is open). ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::QuinsigamondLake,1);
  s.progress.openingVictory=true; s.autoCrossOpenStreets=true; s.world.gateCooldown=0;
  s.world.visits[0]=10; s.storyQuests.lastMarketVisit=10;
  settleChairman(s); require(s.quests.discover(13) && s.quests.activate(13),"gate: quest 13 active");
  const auto& lake=kAreas[static_cast<std::size_t>(AreaId::QuinsigamondLake)];
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=lake.northGateZ;
  int arrived=-1;
  for(int t=0;t<20 && arrived<0;t++) { s.step(stick(0.f,-1.f),1); if(s.world.area==AreaId::Market) arrived=t; }
  require(arrived>=0,"gate: pushing north from the Lake reaches the Market");
  s.step(stick(0.f,-1.f),1);
  require(s.marketStoryModalOpen(),"gate: the Market branch opens on gate arrival");
  const float z0=s.world.walkers[0].z;
  const int d=holdUntilDeferred(s,1,0.f,-1.f,200);
  require(d>0 && d<=kMarketStoryWalkAwayTicks+2,"gate: still holding the stick, the branch defers within the window");
  for(int t=0;t<30;t++) s.step(stick(0.f,-1.f),1);
  require(s.world.walkers[0].z<z0-0.5f,"gate: the player keeps walking into the Market");
 }
 // --- 6. D20: after a retreat into the Market, Collect opens the counter
 // even with a story branch open. The branch defers for this visit and
 // the quest stays pending. The retreat's own held press does not. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  s.step(idle(),3);
  auto sq=idle(); sq[0].collect=true;
  s.step(sq,3);
  require(s.world.area==AreaId::Market,"d20: the retreat reaches the Market");
  s.step(sq,3); s.step(sq,3);
  require(!s.meal.counterOpen,"d20: the retreat's held press does not open the counter");
  require(s.marketStoryModalOpen(),"d20: the held retreat press does not defer the branch");
  for(int t=0;t<20;t++) s.step(idle(),3);
  require(s.marketStoryModalOpen(),"d20: an idle reader keeps the branch");
  s.step(sq,3);
  require(s.meal.counterOpen,"d20: a fresh Collect opens the counter with the branch open");
  require(!s.marketStoryModalOpen(),"d20: the branch is set aside for the counter");
  require(s.quests.choices[13]==0 && s.quests.stages[13]==2,"d20: Collect chooses nothing; the quest stays pending");
 }
 // --- 5. The counter trigger never walks away (it has no walking). ---
 {
  StoryQuestRuntime r; QuestLog log; CampaignProgress progress;
  require(log.discover(12) && log.activate(12),"counter: quest 12 active");
  Inputs held=stick(1.f,1.f);
  bool open=true;
  for(int t=0;t<200 && open;t++) open=storyStep(r,held,1u,log,progress,3,StoryTrigger::Counter,false);
  require(!r.marketWalkedAway,"counter: a held stick never walks away from a counter branch");
 }
 std::cout<<"market_walk_away: "<<checks<<" checks passed\n";
}
