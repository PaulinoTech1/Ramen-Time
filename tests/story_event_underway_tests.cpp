// Story events under way (guidance fix, 2026-12-17). Twelve story
// quests run their branch as an event in the world after the counter
// brief. While that event waits, every objective line said "A choice is
// waiting." and pointed a player back at the counter. This suite pins:
//  - storyEventUnderway matches each quest's own "under way" accessor,
//  - the stage view carries it only at the branch,
//  - the objective (story guide, map marker, journal) says the player's
//    part comes first while under way, and "A choice is waiting." once
//    the event is done and the debrief really waits,
//  - the counter signal and the cook's line say Under way, not Ready,
//    while the event waits, and a real choice elsewhere still wins,
//  - the Session's Market guide for The Listening Bowl, end to end.
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/quest_markers.h"
#include "gameplay/pause_menu.h"

using namespace ramen;
using Inputs=std::array<Input,12>;

static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }

static bool accessorUnderway(int quest,const QuestLog& log) {
 switch(quest) {
  case kRainQuest: return rainSurveying(log);
  case kNoodleQuest: return noodleCollecting(log);
  case kDebateQuest: return debateOnFloor(log);
  case kPanelQuest: return panelRunning(log);
  case kBrothCaseQuest: return brothCaseInvestigating(log);
  case kMedicinalQuest: return trialRunning(log);
  case kListeningQuest: return listenSitting(log);
  case kTableQuest: return tableSitting(log);
  case kOrderQuest: return orderSitting(log);
  case kChairQuest: return chairSitting(log);
  case kRecipeQuest: return recipeSearching(log);
  case kBowlQuest: return bowlFollowing(log);
  default: return false;
 }
}

int main() {
 const int eventQuests[]={kRainQuest,kNoodleQuest,kDebateQuest,kPanelQuest,kBrothCaseQuest,kMedicinalQuest,kListeningQuest,kTableQuest,kOrderQuest,kChairQuest,kRecipeQuest,kBowlQuest};
 Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world;
 for(const int quest:eventQuests) {
  const std::string tag="quest "+std::to_string(quest);
  const QuestRecord* rec=questRecord(quest);
  require(rec!=nullptr && rec->kind==QuestKind::Story,tag+": a story quest");
  const int clock=storyBranchClock(quest);
  require(clock>=0,tag+": has a branch clock");
  narrative.visits=clock; world.visits[static_cast<std::size_t>(AreaId::Market)]=clock;
  int underwayValues=0,plainBranchValues=0;
  for(int m=0;m<256;m++) {
   QuestLog log; log.stages[static_cast<std::size_t>(quest)]=2; log.marks[static_cast<std::size_t>(quest)]=static_cast<std::uint8_t>(m);
   const bool want=accessorUnderway(quest,log);
   require(storyEventUnderway(quest,log)==want,tag+" marks "+std::to_string(m)+": matches the quest's own accessor");
   const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
   const QuestStageView view=questStageView(quest,in);
   require(view.branchPending,tag+": at the branch clock the branch is pending");
   require(view.eventUnderway==want,tag+" marks "+std::to_string(m)+": the view carries it");
   const ResolvedTarget resolved{};
   const std::string objective=questObjectiveText(*rec,view,resolved);
   if(want) {
    ++underwayValues;
    require(has(objective,"Your part comes first") && !has(objective,"A choice is waiting"),tag+": under way, the objective sends the player to the event");
   } else {
    ++plainBranchValues;
    require(has(objective,"A choice is waiting") && !has(objective,"Your part comes first"),tag+": not under way, the choice waits");
   }
   // A chosen quest is never under way, whatever its marks say.
   log.choices[static_cast<std::size_t>(quest)]=1;
   require(!storyEventUnderway(quest,log),tag+": a chosen quest is not under way");
  }
  require(underwayValues>0 && plainBranchValues>0,tag+": both states are reachable");
  // Before the branch clock nothing is pending, so nothing is under way.
  if(clock>0) {
   narrative.visits=clock-1; world.visits[static_cast<std::size_t>(AreaId::Market)]=clock-1;
   QuestLog log; log.stages[static_cast<std::size_t>(quest)]=2;
   for(int m=0;m<256;m++) {
    log.marks[static_cast<std::size_t>(quest)]=static_cast<std::uint8_t>(m);
    const QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
    if(storyAtBranch(quest,questClockForRecord(*rec,in),log)) continue;
    require(!questStageView(quest,in).eventUnderway,tag+": before the branch, the view is never under way");
   }
  }
 }
 // Quests whose events run at once from the brief never wait.
 for(int quest=0;quest<kQuestCount;quest++) {
  bool listed=false; for(const int q:eventQuests) listed=listed||q==quest;
  if(listed) continue;
  QuestLog log; log.stages[static_cast<std::size_t>(quest)]=2;
  for(int m=0;m<256;m++) { log.marks[static_cast<std::size_t>(quest)]=static_cast<std::uint8_t>(m); require(!storyEventUnderway(quest,log),"quest "+std::to_string(quest)+" is never under way"); }
 }
 // The counter signal and the cook's line, per event quest.
 for(const int quest:eventQuests) {
  const std::string tag="quest "+std::to_string(quest);
  const int clock=storyBranchClock(quest);
  Session s; s.story.visits=clock; s.quests.stages[static_cast<std::size_t>(quest)]=2;
  int seenReady=0,seenUnderway=0;
  for(int m=0;m<256;m++) {
   s.quests.marks[static_cast<std::size_t>(quest)]=static_cast<std::uint8_t>(m);
   const std::string sig=s.counterSignalLine();
   const char* cook=s.cookQuestStageLine();
   const std::string cookLine=cook!=nullptr?cook:"";
   if(storyEventUnderway(quest,s.quests)) {
    ++seenUnderway;
    require(sig=="[>] Under way: a story needs your part first. Its choice waits at the counter until then.",tag+" marks "+std::to_string(m)+": under way, the counter signal says so ("+sig+")");
    require(has(cookLine,"Do your part first") && !has(cookLine,"A choice is waiting"),tag+": under way, the cook says the player's part comes first");
   } else {
    ++seenReady;
    require(sig=="[?] Ready at the counter: a story choice is waiting.",tag+" marks "+std::to_string(m)+": not under way, the counter signal is Ready");
    require(has(cookLine,"A choice is waiting at the counter"),tag+": not under way, the cook says a choice waits");
   }
  }
  require(seenReady>0 && seenUnderway>0,tag+": both signals are reachable");
 }
 // A real choice at the counter still wins over an event under way.
 {
  Session s; const int clock=std::max(storyBranchClock(kListeningQuest),storyBranchClock(kTableQuest)); s.story.visits=clock;
  s.quests.stages[kListeningQuest]=2; s.quests.stages[kTableQuest]=2;
  for(int m=0;m<256 && !listenSitting(s.quests);m++) s.quests.marks[kListeningQuest]=static_cast<std::uint8_t>(m);
  require(listenSitting(s.quests) && !tableSitting(s.quests),"one event under way, one choice open");
  require(storyAtBranch(kListeningQuest,clock,s.quests) && storyAtBranch(kTableQuest,clock,s.quests),"both are at their branch");
  require(s.counterSignalLine()=="[?] Ready at the counter: a story choice is waiting.","the open choice keeps the counter Ready");
  require(has(s.cookQuestStageLine(),"A choice is waiting at the counter"),"the cook names the open choice");
 }
 // Nothing pending: no Under way signal and no cook line.
 {
  Session s; s.story.visits=storyBranchClock(kListeningQuest);
  require(s.counterSignalLine().empty() && s.cookQuestStageLine()==nullptr,"no quests: no signal, no cook line");
 }
 // End to end: The Listening Bowl's brief taken, the bench waiting.
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(1); for(auto& p:s.arena.players) p.health=0;
  s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(1);
  const int clock=storyBranchClock(kListeningQuest);
  s.story.visits=clock; s.quests.stages[kListeningQuest]=2;
  s.world.area=AreaId::Market;
  for(int i=0;i<4;i++) { Inputs in{}; in[0].connected=true; s.step(in,1); }
  std::string guide=s.explorationGuideText(1);
  require(has(guide,"Story quest: The Listening Bowl") && has(guide,"A choice is waiting"),"before the brief, the Market guide says a choice waits");
  require(s.counterSignalLine()=="[?] Ready at the counter: a story choice is waiting.","before the brief, the counter signal is Ready");
  QuestLog& log=s.quests;
  for(int m=0;m<256 && !listenSitting(log);m++) log.marks[kListeningQuest]=static_cast<std::uint8_t>(m);
  require(listenSitting(log),"a sitting state exists");
  guide=s.explorationGuideText(1);
  require(has(guide,"Story quest: The Listening Bowl") && has(guide,"Your part comes first"),"sitting: the story line says the event comes first");
  require(!has(guide,"The Listening Bowl. The practitioner listens instead of ordering. Sit with the room and see what listening does. A choice is waiting"),"sitting: no stale choice line");
  require(has(guide,"empty stool"),"sitting: the bench line still says where to go");
  require(has(s.counterSignalLine(),"[>] Under way") && !has(guide,"Ready at the counter"),"sitting: the counter signal says Under way, and nothing says Ready");
  const QuestDerivationInputs in{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
  const auto markers=questMapMarkers(in,&s.bossProgress);
  bool marker=false; for(const auto& mk:markers) if(has(mk.line,"The Listening Bowl")) { marker=true; require(has(mk.line,"Your part comes first") && !has(mk.line,"A choice is waiting"),"sitting: the map marker agrees"); }
  require(marker,"the Listening Bowl has a map marker");
 }
 std::cout<<"story_event_underway: "<<checks<<" checks passed\n";
 return 0;
}
