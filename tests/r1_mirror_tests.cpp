// R1 M2 mirror tests: driver mirrors for quests 1, 2, and 3 map native
// driver state to QuestLog lifecycle stages, discover/activate/complete
// (D9-5: completion carries Boss's ending codes Q1 Happy=1, Q2
// Ambiguous=3, Q3 Romantic=5, with achievements 6 and 1 for Q2/Q3).
// The mappings, the completion rule, torn-bundle self-heal, and the
// Session call sites (counter visit, fortune steps, winter open/steps,
// restore-time sync) are pinned here. Quest 0 keeps its own mirror in
// openCounter and is never touched by the M2 helpers.
#include <iostream>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/quest_views.h"
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static bool onlyStages123Changed(const QuestLog& before,const QuestLog& after) {
 for(int q=0;q<kQuestCount;q++) {
  const auto i=static_cast<std::size_t>(q);
  if(q!=1 && q!=2 && q!=3 && before.stages[i]!=after.stages[i]) return false;
  if(q!=1 && q!=2 && q!=3 && before.endings[i]!=after.endings[i]) return false;
  if(before.choices[i]!=after.choices[i] || before.marks[i]!=after.marks[i] || before.chosenAt[i]!=after.chosenAt[i]) return false;
 }
 return true; // achievements may gain the D9-5 grants (1 and 6) for quests 2 and 3
}
static Narrative narrativeAt(int stage,int visits) {
 Narrative n; n.stage=stage; n.visits=visits;
 n.events=stage>0?((1u<<static_cast<unsigned>(stage))-1u):0u;
 n.flags=stage>0?kAskedSpecials:0u;
 return n;
}
static void acknowledge(ramen::Session& s,unsigned player=0) { for(int t=0;t<ramen::kOpeningMinLineTicks;t++) s.step(idle(),15); auto in=idle(); in[player].interact=true; s.step(in,15); }
static DistrictWorld canal(int serial=1) { DistrictWorld w; w.exploring=true; w.area=AreaId::Canal; w.visited=3; w.visits[1]=serial; w.walkers[0]={-3.f,2.4f}; w.refresh(); return w; }
static Session ready() { Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; return s; }
// Drives a standalone WinterRomance through the first arc with the
// existing arrive/open/step protocol (the fortune suite's idiom).
static WinterRomance drivenWinter() {
 WinterRomance winter; auto world=DistrictWorld{}; world.exploring=true; world.area=AreaId::Canal; world.visited=3; world.walkers[0]={-3,2.4f};
 for(int serial=1;serial<=13;serial++) { world.visits[1]=serial; winter.arrive(serial); if(winter.eligible()) { require(winter.open(world,1),"driven winter moment opens"); for(int t=0;t<kCounterMinTicks;t++) winter.step(idle(),1,world); auto in=idle(); in[0].interact=true; winter.step(in,1,world); } }
 return winter;
}
int main() {
 require(validQuestRecords(),"record table valid");
 require(validQuestDefs(),"old registry valid");
 // --- Quest 1 matrix: Narrative stage and visits. Discover on any
 // visit (or any stage); activate once a scene is acknowledged;
 // complete with ending 1 (Happy) at stage 6, no achievement (kNoReward). ---
 for(int visits=0;visits<=2;visits++) for(int stage=0;stage<=6;stage++) {
  QuestLog log; const Narrative n=narrativeAt(stage,visits);
  mirrorRightRamenQuest(log,n);
  const int want=stage>=6?3:(stage>0?2:(visits>0?1:0));
  const int wantEnding=stage>=6?1:0;
  require(log.stages[1]==want,"quest 1 mirror: stage/visits matrix");
  require(log.endings[1]==wantEnding,"quest 1 mirror: ending 1 only at completion");
  require(validQuestLog(log),"quest 1 mirror: log stays valid");
 }
 { QuestLog log; Narrative n; n.visits=0; n.stage=3; n.events=7; n.flags=kAskedSpecials; // inconsistent input: stage without visits
   mirrorRightRamenQuest(log,n); require(log.stages[1]==2,"quest 1 mirror: stage without visits still discovers then activates"); }
 { QuestLog log; Narrative n; n.visits=-1; n.stage=-1; mirrorRightRamenQuest(log,n); require(log.stages[1]==0,"quest 1 mirror: negative driver state is inert"); }
 { QuestLog log; Narrative n; n.visits=100000; n.stage=6; n.events=63; n.flags=kAskedSpecials; mirrorRightRamenQuest(log,n);
   require(log.stages[1]==3 && log.endings[1]==1,"quest 1 mirror: completed narrative completes with ending 1 (Happy)"); }
 // --- Quest 2 matrix: FortuneEncounter page only. Discover on page 1,
 // activate on page 2; complete with ending 3 (Ambiguous) plus
 // achievement 6 (Quiet Kindness) at page 3. Page 4 is not complete. ---
 for(int page=-1;page<=4;page++) for(int campaign=0;campaign<2;campaign++) {
  QuestLog log; FortuneEncounter f; f.campaign=campaign!=0; f.page=page;
  mirrorSoftSoulQuest(log,f);
  const int want=page==3?3:(page>=2?2:(page>=1?1:0));
  const int wantEnding=page==3?3:0;
  require(log.stages[2]==want,"quest 2 mirror: page matrix, campaign flag irrelevant");
  require(log.endings[2]==wantEnding,"quest 2 mirror: ending 3 only at completion");
  require(log.hasAchievement(6)==(page==3),"quest 2 mirror: achievement 6 only at completion");
  require(validQuestLog(log),"quest 2 mirror: log stays valid");
 }
 // --- Quest 3 matrix: winter first-arc visits and stage. The Year Two
 // arc never moves the lifecycle; it is already Complete by then.
 // Complete with ending 5 (Romantic) plus achievement 1 (Warmth for
 // Two) at first-arc stage 6. ---
 for(int visits=0;visits<=2;visits++) for(int stage=0;stage<=6;stage++) for(int cont=0;cont<=6;cont+=3) {
  QuestLog log; WinterRomance w; w.progress.visits=visits; w.progress.stage=stage; w.continuation.stage=cont; w.continuation.visits=visits;
  mirrorWinterQuest(log,w);
  const int want=stage>=6?3:(stage>0?2:(visits>0?1:0));
  const int wantEnding=stage>=6?5:0;
  require(log.stages[3]==want,"quest 3 mirror: arc stage/visits matrix");
  require(log.endings[3]==wantEnding,"quest 3 mirror: ending 5 only at completion");
  require(log.hasAchievement(1)==(stage>=6),"quest 3 mirror: achievement 1 only at completion");
  require(validQuestLog(log),"quest 3 mirror: log stays valid");
 }
 { QuestLog log; WinterRomance w; w.progress.visits=0; w.progress.stage=4; mirrorWinterQuest(log,w); require(log.stages[3]==2,"quest 3 mirror: stage without visits still discovers then activates"); }
 // --- The combined mirror writes stages 1..3, their D9-5 endings,
 // and the D9-5 achievements only, never anything else. ---
 {
  QuestLog log; log.stages[0]=2; log.stages[4]=3; log.endings[4]=3; log.choices[4]=1; log.marks[4]=7; log.chosenAt[4]=9; log.achievements=5;
  const QuestLog before=log;
  Narrative n=narrativeAt(6,6); FortuneEncounter f=FortuneEncounter::mainStory(); f.page=3;
  WinterRomance w; w.progress.visits=9; w.progress.stage=6; w.continuation.stage=6; w.continuation.visits=9;
  mirrorHandBuiltQuests(log,n,f,w);
  require(log.stages[1]==3 && log.stages[2]==3 && log.stages[3]==3,"combined mirror: all three complete at terminal drivers");
  require(log.endings[1]==1 && log.endings[2]==3 && log.endings[3]==5,"combined mirror: the D9-5 ending codes land");
  require(log.achievements==71,"combined mirror: achievements 6 and 1 unlock beside the prior 5 (5 | 2 | 64)");
  require(onlyStages123Changed(before,log),"combined mirror: only stages/endings 1..3 change; choices, marks, chosenAt untouched");
  const QuestLog once=log; mirrorHandBuiltQuests(log,n,f,w);
  require(saveQuests(log)==saveQuests(once),"combined mirror: idempotent");
  require(validQuestLog(log),"combined mirror: log stays valid");
 }
 // --- Forward-only pin: a stale-high log is left alone. Downgrading
 // stages without clearing endings could produce a log the loader
 // rejects, so mirrors never regress (quest 0 precedent). ---
 {
  QuestLog log; log.stages[1]=2; log.stages[2]=1; log.stages[3]=3; log.endings[3]=3;
  mirrorHandBuiltQuests(log,Narrative{},FortuneEncounter{},WinterRomance{});
  require(log.stages[1]==2 && log.stages[2]==1 && log.stages[3]==3 && log.endings[3]==3,"mirror: stale-high stages are never downgraded");
 }
 // --- Quest 0 isolation: the M2 helper never writes stage 0. ---
 {
  Session s; s.hospital.stage=HospitalStage::Changed; s.hospital.observations=3;
  s.syncHandBuiltQuestMirrors();
  require(s.quests.stages[0]==0,"session sync: quest 0 untouched by the M2 helper");
 }
 // --- Torn bundle self-heal at Session level: advanced drivers plus a
 // stale all-zero log correct on sync, including across a save/load
 // round trip of every record involved. ---
 {
  Session s;
  for(int scene=0;scene<5;scene++) { s.story.emit(StoryEvent::CounterVisit); s.story.talk(); require(s.story.emit(StoryEvent::Acknowledge),"torn bundle: narrative drive"); }
  s.fortune=FortuneEncounter::mainStory(); s.fortune.page=3;
  s.winter=drivenWinter(); require(s.winter.progress.complete(),"torn bundle: driven winter completes the first arc");
  require(s.quests.stages[1]==0 && s.quests.stages[2]==0 && s.quests.stages[3]==0,"torn bundle: log starts stale");
  s.syncHandBuiltQuestMirrors();
  require(s.quests.stages[1]==2 && s.quests.stages[2]==3 && s.quests.stages[3]==3,"torn bundle: sync corrects all three (Q1 Active, Q2/Q3 Complete)");
  require(s.quests.endings[1]==0 && s.quests.endings[2]==3 && s.quests.endings[3]==5,"torn bundle: the D9-5 endings land for the completed drivers");
  require(s.quests.hasAchievement(6) && s.quests.hasAchievement(1),"torn bundle: the D9-5 achievements land for the completed drivers");
  const std::string questsText=saveQuests(QuestLog{}); // stale RTQUEST, as loaded from the torn bundle
  const std::string storyText=saveNarrative(s.story), fortuneText=saveFortune(s.fortune), winterText=saveWinter(s.winter);
  Session restored;
  require(loadQuests(questsText,restored.quests),"torn bundle: stale quests load");
  require(loadNarrative(storyText,restored.story),"torn bundle: narrative loads");
  require(loadFortune(fortuneText,restored.fortune),"torn bundle: fortune loads");
  require(loadWinter(winterText,restored.winter),"torn bundle: winter loads");
  require(restored.quests.stages[1]==0,"torn bundle: restored log is stale before sync");
  restored.syncHandBuiltQuestMirrors(); // the restore-hook call in native.cpp
  require(restored.quests.stages[1]==2 && restored.quests.stages[2]==3 && restored.quests.stages[3]==3,"torn bundle: restore plus sync heals");
  require(validQuestLog(restored.quests),"torn bundle: healed log valid");
  require(saveQuests(restored.quests)==saveQuests(s.quests),"torn bundle: healed log matches the live sync");
 }
 // --- End to end, quest 1: counter visits and scene acknowledgements
 // through Session::step move the mirror; completion lands with
 // ending 1 (Happy) at the last scene (D9-5). ---
 {
  Session s=ready();
  require(s.openCounter() && s.story.visits==1,"quest 1 live: first counter visit");
  require(s.quests.stages[1]==1,"quest 1 live: counter visit discovers");
  for(int i=0;i<21;i++) s.step(idle(),15);
  auto in=idle(); in[3].collect=true; s.step(in,15); require(s.story.active,"quest 1 live: talk opens the scene");
  for(int i=0;i<21;i++) s.step(idle(),15);
  in=idle(); in[0].interact=true; s.step(in,15); require(s.story.stage==1,"quest 1 live: first scene acknowledged");
  require(s.quests.stages[1]==2,"quest 1 live: acknowledgement activates via the counter step sync");
  s.meal.counterOpen=false;
  for(int scene=1;scene<kCustomerScenes;scene++) {
   require(s.openCounter(),"quest 1 live: return visit");
   for(int i=0;i<21;i++) s.step(idle(),15);
   in=idle(); in[2].collect=true; s.step(in,15); require(s.story.active,"quest 1 live: talk opens the next scene");
   for(int i=0;i<21;i++) s.step(idle(),15);
   in=idle(); in[2].interact=true; s.step(in,15); s.step(idle(),15);
   require(s.story.stage==scene+1,"quest 1 live: scene advances");
   for(int drain=0;drain<5 && storyPendingQuest(s.quests,s.story.visits,StoryTrigger::Counter)!=-1;drain++) {
    s.step(idle(),15); auto choose=idle(); choose[0].interact=true; s.step(choose,15);
   }
   // The Perfect Pressure choice opens the cooking challenge modal,
   // which consumes the frame until completed; finish it (the
   // narrative suite's idiom) before leaving the counter.
   s.step(idle(),15);
   if(s.challenge.open) {
    auto confirm=idle(); confirm[0].interact=true; s.step(confirm,15); s.step(idle(),15);
    require(!s.challenge.open,"quest 1 live: challenge completes before leaving");
   }
   s.meal.counterOpen=false;
  }
  require(s.story.complete(),"quest 1 live: narrative completes");
  require(s.quests.stages[1]==3 && s.quests.endings[1]==1,"quest 1 live: completed narrative completes with ending 1 (Happy, D9-5)");
  require(validQuestLog(s.quests),"quest 1 live: log valid after the full arc");
 }
 // --- End to end, quest 2: fortune page turns through Session::step
 // move the mirror; completion lands with ending 3 (Ambiguous) plus
 // achievement 6 (Quiet Kindness) at page 3 (D9-5). ---
 {
  Session s; s.beginFortuneRestore(); require(s.fortune.blocking(),"quest 2 live: gate armed");
  s.world.enter(15); s.world.visited=7; s.progress.genoGreeted=true;
  require(s.quests.stages[2]==0,"quest 2 live: undiscovered before the first page turn");
  acknowledge(s,0); require(s.fortune.page==1,"quest 2 live: first page turned");
  require(s.quests.stages[2]==1,"quest 2 live: first page turn discovers");
  acknowledge(s,1); require(s.fortune.page==2,"quest 2 live: prediction page reached");
  require(s.quests.stages[2]==2,"quest 2 live: second page turn activates");
  acknowledge(s,2); require(s.fortune.complete(),"quest 2 live: reading completes");
  require(s.quests.stages[2]==3 && s.quests.endings[2]==3 && s.quests.hasAchievement(6),"quest 2 live: completed reading completes with ending 3 and achievement 6 (D9-5)");
 }
 // --- End to end, quest 3: openWinter discovers on the first Canal
 // arrival; a driven first arc activates through the step sync. ---
 {
  Session s=ready(); s.world=canal(1);
  require(s.openWinter(1),"quest 3 live: winter opens on the first Canal visit");
  require(s.quests.stages[3]==1,"quest 3 live: first Canal arrival discovers");
  require(s.winter.progress.visits==1,"quest 3 live: arrival counted");
  s.winter.progress.close();
  Session driven=ready(); driven.world=canal(1); driven.winter=drivenWinter(); driven.winter.progress.close(); driven.winter.continuation.close();
  require(driven.winter.progress.complete(),"quest 3 live: driven arc complete before sync");
  require(driven.quests.stages[3]==0,"quest 3 live: log stale before the step sync");
  driven.step(idle(),1);
  require(driven.quests.stages[3]==3 && driven.quests.endings[3]==5 && driven.quests.hasAchievement(1),"quest 3 live: Canal step sync completes a completed arc with ending 5 and achievement 1 (D9-5)");
 }
 // --- The D1 fix, observed: mirrored quests appear in the journal,
 // which previously could never list quests 1..3. ---
 {
  Session s; s.story.emit(StoryEvent::CounterVisit); s.fortune=FortuneEncounter::mainStory(); s.fortune.page=1; s.winter.progress.visits=1;
  require(!has(questJournalText(s.quests),"The Right Ramen"),"journal: quest 1 hidden before the mirror runs");
  s.syncHandBuiltQuestMirrors();
  const std::string text=questJournalText(s.quests);
  require(has(text,"The Right Ramen (discovered)"),"journal: mirrored quest 1 listed");
  require(has(text,"The Soft Soul (discovered)"),"journal: mirrored quest 2 listed");
  require(has(text,"Two Bowls in Winter (discovered)"),"journal: mirrored quest 3 listed");
 }
 std::cout<<checks<<" r1 mirror checks passed\n";
 return 0;
}
