// R1 M2 derivation tests: deriveFineStage rules A1-A5 and A7, the
// single questStageView accessor, reload stability, and the A2
// modal-vs-journal distinction. Derivation is a pure function over
// persisted inputs only: transient runtime state, loadout ownership,
// and campaign records (A6, phase 2) never move it. Fine stages use
// the M1 as-built counts (quest 0 = 4, quest 1 = 6, quest 2 = 3,
// quest 3 = 12); native values past the last rendered stage clamp to
// the terminal fine stage.
//
// R1 M5 step 5 oracle conversion: the A2/A4 oracle below used to read
// the deleted story table. The beat thresholds, branch clocks, and
// the A2-distinction beat/result texts are now captured literals
// (verified field by field against the old table before deletion).
// The oracle stays independent of the record stage table: the
// literals pin the derivation, they are not read from the records.
#include <iostream>
#include <string>
#include "gameplay/quest_views.h"
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
// Captured oracle: per-quest Visit thresholds in order, beat
// count, and branch clock (one past the last threshold). Index by
// quest id; quests 0..3 and the chain quests carry zeroes and are
// never read by the A2 loop.
struct OracleBeats { int thresholds[5]; int count; int branchClock; };
static const OracleBeats kOracleBeats[24]={
 {0,0,0,0,0,0,0},
 {0,0,0,0,0,0,0},
 {0,0,0,0,0,0,0},
 {0,0,0,0,0,0,0},
 {4,5,0,0,0,2,6},
 {7,8,9,0,0,3,10},
 {4,5,6,0,0,3,7},
 {1,2,3,0,0,3,4},
 {10,11,12,0,0,3,13},
 {10,11,0,0,0,2,12},
 {13,14,0,0,0,2,15},
 {13,14,0,0,0,2,15},
 {1,2,0,0,0,2,3},
 {2,3,0,0,0,2,4},
 {16,17,18,0,0,3,19},
 {16,17,18,0,0,3,19},
 {20,21,0,0,0,2,22},
 {20,21,0,0,0,2,22},
 {23,24,0,0,0,2,25},
 {23,24,25,0,0,3,26},
 {27,28,0,0,0,2,29},
 {4,5,0,0,0,2,6},
 {27,28,0,0,0,2,29},
 {30,31,32,33,0,4,34},
};
struct Bundle {
 QuestLog log; Narrative narrative; HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world;
};
static QuestDerivationInputs inputsOf(const Bundle& b) { return QuestDerivationInputs{b.log,b.narrative,b.hospital,b.fortune,b.winter,b.world}; }
static void setStage(QuestLog& log,int q,int stage,int choice=0,int marks=0,int chosenAt=0,int ending=0) {
 const auto i=static_cast<std::size_t>(q);
 log.stages[i]=static_cast<std::uint8_t>(stage); log.choices[i]=static_cast<std::uint8_t>(choice);
 log.marks[i]=static_cast<std::uint8_t>(marks); log.chosenAt[i]=static_cast<std::uint8_t>(chosenAt); log.endings[i]=static_cast<std::uint8_t>(ending);
}
static Bundle withClock(int quest,int clock) {
 Bundle b; const QuestRecord* rec=questRecord(quest);
 if(rec!=nullptr && rec->clockKind==QuestClock::MarketVisits) { b.world.visits[0]=clock; b.world.visited|=1u; }
 else b.narrative.visits=clock;
 return b;
}
static bool isChainQuest(int q) { return q==13 || q==15 || q==23; }
int main() {
 require(validQuestRecords(),"record table valid");
 // --- A1: the lifecycle gate, for every quest. ---
 for(int q=0;q<kQuestCount;q++) {
  const QuestRecord* rec=questRecord(q);
  { Bundle b; setStage(b.log,q,0); const auto v=questStageView(q,inputsOf(b));
    require(v.lifecycle==0 && v.fine==0 && v.stage==questStage(*rec,0) && !v.branchPending && !v.resultAvailable,"A1: undiscovered shows the first stage"); }
  { Bundle b; setStage(b.log,q,1); const auto v=questStageView(q,inputsOf(b));
    require(v.lifecycle==1 && v.fine==0 && v.stage==questStage(*rec,0) && !v.branchPending && !v.resultAvailable,"A1: discovered shows the first stage"); }
  { Bundle b; setStage(b.log,q,3,1,0,0,1); const auto v=questStageView(q,inputsOf(b));
    require(v.lifecycle==3 && v.fine==rec->stageCount-1 && v.stage==questStage(*rec,rec->stageCount-1) && !v.branchPending && v.resultAvailable,"A1: completed shows the terminal stage with the result available"); }
  if(rec->kind==QuestKind::Story) {
   Bundle b; setStage(b.log,q,3,0,0,0,1); const auto v=questStageView(q,inputsOf(b));
   require(!v.resultAvailable,"A1: completed story quest with no choice has no option result");
   Bundle c; setStage(c.log,q,3,5,0,0,1); const auto w=questStageView(q,inputsOf(c));
   const int options=questStage(*rec,rec->dialogueHooks.branchStage)->optionCount;
   require(w.resultAvailable==(5<=options),"A1: result availability follows the option range");
  }
  // The gate wins over the drivers: an advanced driver behind an
  // undiscovered lifecycle still shows the first stage.
  { Bundle b; setStage(b.log,q,0); b.narrative.stage=6; b.narrative.visits=9; b.fortune.page=3; b.hospital.stage=HospitalStage::Epilogue;
    b.winter.progress.stage=6; b.winter.continuation.stage=6;
    const auto v=questStageView(q,inputsOf(b));
    require(v.fine==0 && !v.resultAvailable,"A1: lifecycle gate wins over advanced drivers"); }
 }
 // --- Out-of-range quests yield a null view. ---
 for(int q:{-1,kQuestCount,100}) {
  Bundle b; const auto v=questStageView(q,inputsOf(b));
  require(v.lifecycle==-1 && v.fine==-1 && v.record==nullptr && v.stage==nullptr && !v.branchPending && !v.resultAvailable,"accessor: out-of-range quest yields a null view");
  const auto d=deriveFineStage(q,inputsOf(b));
  require(d.fine==-1 && d.def==nullptr && !d.branchPending && !d.resultAvailable,"derive: out-of-range quest yields no stage");
 }
 // --- A2/A4: visit-gated story quests. The oracle recomputes the
 // reached beats from the captured threshold literals and the branch
 // boundary from the captured branch clock, independently of the
 // record stage table. ---
 for(int q=4;q<kQuestCount;q++) {
  if(isChainQuest(q)) continue;
  const auto& oracle=kOracleBeats[static_cast<std::size_t>(q)]; const QuestRecord* rec=questRecord(q);
  require(rec!=nullptr,"A2: story record exists");
  const int branchClock=oracle.branchClock;
  const int branch=rec->dialogueHooks.branchStage;
  for(int clock=0;clock<=branchClock+5;clock++) {
   Bundle b=withClock(q,clock); setStage(b.log,q,2);
   const auto v=questStageView(q,inputsOf(b));
   int reached=-1; for(int i=0;i<oracle.count;i++) if(oracle.thresholds[i]<=clock) reached=i;
   if(clock>=branchClock) {
    require(v.fine==branch && v.branchPending && !v.resultAvailable,"A2: at or past the branch clock the fine stage is the branch stage");
   } else {
    require(v.fine==(reached<0?0:reached) && !v.branchPending,"A2: otherwise the fine stage is the most recent reached beat");
   }
   require(v.stage==questStage(*rec,v.fine),"A2: view stage definition matches the fine index");
  }
  // The clock source follows the record: the other clock never moves it.
  { Bundle b; setStage(b.log,q,2);
    if(rec->clockKind==QuestClock::CounterVisits) { b.narrative.visits=branchClock; b.world.visits[0]=0; }
    else { b.world.visits[0]=branchClock; b.world.visited|=1u; b.narrative.visits=0; }
    require(questStageView(q,inputsOf(b)).fine==branch,"A2: the record clock drives the branch");
    Bundle c; setStage(c.log,q,2);
    if(rec->clockKind==QuestClock::CounterVisits) { c.narrative.visits=0; c.world.visits[0]=branchClock; }
    else { c.world.visits[0]=0; c.narrative.visits=branchClock; }
    require(questStageView(q,inputsOf(c)).fine==0 && !questStageView(q,inputsOf(c)).branchPending,"A2: the other clock never moves the fine stage"); }
 }
 // --- A4, quest 4: marks[4] never moves the fine stage, and the rain
 // tally formula is unchanged (correct = marks[4], predicted = clock - 3). ---
 {
  for(int marks=0;marks<=255;marks+=51) {
   Bundle b=withClock(4,5); setStage(b.log,4,2,0,marks);
   require(questStageView(4,inputsOf(b)).fine==1,"A4: rain marks never move the fine stage");
  }
  QuestLog log; setStage(log,4,2,0,2);
  const std::string text=storyText(log,6,StoryTrigger::Counter,false,0);
  require(!has(text,"Predicted rain"),"A4: the passive rain tally is gone; the gutter survey keeps the log (rain_survey.h)");
  require(has(text,"Show him the log"),"A4: branch options render at the branch clock");
 }
 // --- A3: chain quests 13, 15, 23. Step from the existing marks
 // accessors; flags never move the fine stage; the clock never moves it. ---
 for(int q:{13,15,23}) {
  const QuestRecord* rec=questRecord(q); const int branch=rec->dialogueHooks.branchStage;
  for(int marks=0;marks<=255;marks++) {
   Bundle b; setStage(b.log,q,2,0,marks);
   const int step=marks&3;
   const auto v=questStageView(q,inputsOf(b));
   const int want=step>=2?branch:(step<branch-1?step:branch-1);
   require(v.fine==want,"A3: chain step maps to entry, intermediate, or branch stage");
   require(v.branchPending==(step>=2),"A3: branch pending only at the final chain step");
  }
  // The solid bowl (15) and praise (23) flags, and high marks bits,
  // never change the fine stage for a fixed step.
  for(int step=0;step<3;step++) {
   Bundle base; setStage(base.log,q,2,0,step);
   const int fine=questStageView(q,inputsOf(base)).fine;
   for(int extra:{4,8,16,64,128,252}) {
    Bundle b; setStage(b.log,q,2,0,step|extra);
    require(questStageView(q,inputsOf(b)).fine==fine,"A3: flags and high bits never move the fine stage");
   }
  }
  // A chosen quest at the final step is at the branch stage but the
  // branch is no longer pending.
  { Bundle b; setStage(b.log,q,2,1,2); const auto v=questStageView(q,inputsOf(b));
    require(v.fine==branch && !v.branchPending,"A3: a chosen chain quest is not branch pending"); }
  // Clock independence: chain quests ignore both clocks.
  { Bundle clocked; setStage(clocked.log,q,2,0,1); clocked.narrative.visits=99; clocked.world.visits[0]=99;
    Bundle plain; setStage(plain.log,q,2,0,1);
    require(questStageView(q,inputsOf(clocked)).fine==questStageView(q,inputsOf(plain)).fine,"A3: chain fine stage ignores the clocks"); }
  // Split from storyAtBranch: at step 0 the chain modal is pending
  // (storyAtBranch holds) but the fine stage is not the branch stage.
  { Bundle b; setStage(b.log,q,2,0,0);
    require(storyAtBranch(q,0,b.log),"A3: storyAtBranch holds for an active unchosen chain quest");
    require(!questStageView(q,inputsOf(b)).branchPending,"A3: branch pending means the fine stage IS the branch stage"); }
 }
 // --- A5: hand-built quests from their native drivers. ---
 for(int stage=0;stage<=3;stage++) {
  Bundle b; setStage(b.log,0,2); b.hospital.stage=static_cast<HospitalStage>(stage); b.hospital.observations=3;
  require(questStageView(0,inputsOf(b)).fine==stage,"A5: quest 0 fine stage is the hospital stage");
 }
 { Bundle b; setStage(b.log,0,2); b.hospital.stage=HospitalStage::Changed; b.hospital.visitsSinceChange=99; b.hospital.observations=50;
   require(questStageView(0,inputsOf(b)).fine==2,"A5: quest 0 ignores observations and visits since change"); }
 for(int stage=0;stage<=6;stage++) for(int visits:{0,1,6,100}) {
  Bundle b; setStage(b.log,1,2); b.narrative.stage=stage; b.narrative.visits=visits;
  require(questStageView(1,inputsOf(b)).fine==(stage<5?stage:5),"A5: quest 1 fine stage is the narrative stage clamped to the terminal stage");
 }
 for(int page=0;page<=3;page++) for(int campaign:{0,1}) {
  Bundle b; setStage(b.log,2,2); b.fortune.page=page; b.fortune.campaign=campaign!=0;
  require(questStageView(2,inputsOf(b)).fine==(page<2?page:2),"A5: quest 2 fine stage is the fortune page clamped to the terminal stage");
 }
 for(int progress=0;progress<=6;progress++) for(int cont=0;cont<=6;cont++) {
  Bundle b; setStage(b.log,3,2); b.winter.progress.stage=progress; b.winter.continuation.stage=cont;
  const int want=progress==6?6+(cont<5?cont:5):(progress<5?progress:5);
  require(questStageView(3,inputsOf(b)).fine==want,"A5: quest 3 fine stage is the arc stage plus the Year Two offset");
 }
 { Bundle b; setStage(b.log,3,2); b.winter.progress.stage=3; b.winter.continuation.stage=4; b.winter.progress.visits=99; b.winter.continuation.visits=99;
   require(questStageView(3,inputsOf(b)).fine==3,"A5: quest 3 ignores the continuation arc until the first arc completes, and ignores visits"); }
 // --- A7: the transient active-quest default. ---
 {
  QuestLog empty; require(defaultActiveQuest(empty,false).quest==-1 && !defaultActiveQuest(empty,false).campaign,"A7: no active quest and no campaign objective means none");
  require(defaultActiveQuest(empty,true).quest==-1 && defaultActiveQuest(empty,true).campaign,"A7: no active quest falls back to the campaign objective");
  QuestLog log; setStage(log,5,2); setStage(log,2,2); setStage(log,23,2);
  const auto d=defaultActiveQuest(log,true);
  require(d.quest==2 && !d.campaign,"A7: the first registry-order Active quest wins over the campaign fallback");
  QuestLog done; for(int q=0;q<kQuestCount;q++) setStage(done,q,3,1,0,0,1);
  require(defaultActiveQuest(done,false).quest==-1 && !defaultActiveQuest(done,false).campaign,"A7: completed quests are never the default");
  QuestLog disc; setStage(disc,0,1); setStage(disc,9,1);
  require(defaultActiveQuest(disc,false).quest==-1,"A7: discovered quests are never the default");
  // The Session wrappers are deleted (coherence G7): callers build
  // the free-function inputs from the Session's persisted records,
  // with the campaign flag from the existing objective derivation.
  Session fresh; const auto sf=defaultActiveQuest(fresh.quests,fresh.objectiveState().phase!=Session::ObjectivePhase::None);
  require(sf.quest==-1 && !sf.campaign,"A7 session: a fresh campaign has no objective yet");
  Session defeated= fresh; defeated.progress.defeats=1; const auto sd=defaultActiveQuest(defeated.quests,defeated.objectiveState().phase!=Session::ObjectivePhase::None);
  require(sd.quest==-1 && sd.campaign,"A7 session: after a defeat the Recovery objective is the fallback");
  Session active= fresh; active.quests.stages[7]=2; active.progress.defeats=1; const auto sa=defaultActiveQuest(active.quests,active.objectiveState().phase!=Session::ObjectivePhase::None);
  require(sa.quest==7 && !sa.campaign,"A7 session: an Active quest wins over the Recovery fallback");
  Session seals= fresh; seals.progress.openingVictory=true; const auto ss=defaultActiveQuest(seals.quests,seals.objectiveState().phase!=Session::ObjectivePhase::None);
  require(ss.quest==-1 && ss.campaign,"A7 session: after the opening victory the seal campaign is the fallback");
 }
 // --- The view over the Session's records agrees with the view over
 // the copied bundle, for every quest (the Session wrappers are
 // deleted; tests call the free function with Session inputs). ---
 {
  Session s; s.story.visits=8; s.story.stage=2; s.hospital.stage=HospitalStage::Routine; s.hospital.observations=3;
  s.fortune.page=2; s.winter.progress.stage=3; s.winter.progress.visits=4; s.world.visits[0]=6;
  for(int q=0;q<kQuestCount;q++) s.quests.stages[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(q%4==3?3:2);
  for(int q=0;q<kQuestCount;q++) { if(s.quests.stages[static_cast<std::size_t>(q)]==3) s.quests.endings[static_cast<std::size_t>(q)]=1; }
  s.quests.choices[7]=1; s.quests.marks[15]=6; s.quests.marks[23]=2; s.quests.marks[13]=1;
  const Bundle b{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world};
  for(int q=0;q<kQuestCount;q++) {
   const auto viaSession=questStageView(q,QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world}), viaFree=questStageView(q,inputsOf(b));
   require(viaSession.quest==viaFree.quest && viaSession.lifecycle==viaFree.lifecycle && viaSession.fine==viaFree.fine && viaSession.record==viaFree.record && viaSession.stage==viaFree.stage && viaSession.branchPending==viaFree.branchPending && viaSession.resultAvailable==viaFree.resultAvailable,"accessor: Session-record view equals the free-function view over the copied bundle");
  }
 }
 // --- Transient state never moves derivation: runtime selection,
 // deferral, collapse, and pending state change nothing. ---
 {
  Session s; s.story.visits=5; setStage(s.quests,6,2); setStage(s.quests,7,2); setStage(s.quests,15,2,0,1);
  std::array<QuestStageView,24> before{};
  for(int q=0;q<kQuestCount;q++) before[static_cast<std::size_t>(q)]=questStageView(q,QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world});
  s.storyQuests.selection=2; s.storyQuests.lastPending=7; s.storyQuests.lastChoiceQuest=7; s.storyQuests.lastChoiceOption=1;
  s.storyQuests.debate.closedAt=5; s.storyQuests.debate.selection=2;
  s.storyQuests.restaurant.deferredAt=5; s.storyQuests.competition.deferredAt=5; s.storyQuests.lateNight.deferredAt=5;
  s.story.selection=1; s.story.lineTicks=999;
  for(int q=0;q<kQuestCount;q++) {
   const auto after=questStageView(q,QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world});
   require(after.fine==before[static_cast<std::size_t>(q)].fine && after.branchPending==before[static_cast<std::size_t>(q)].branchPending && after.resultAvailable==before[static_cast<std::size_t>(q)].resultAvailable,"derivation: transient runtime state never moves the fine stage");
  }
 }
 // --- Loadout ownership (H4 only) never moves derivation: no second
 // copy of challenge-pending state is consulted here. ---
 {
  Session s; setStage(s.quests,7,2); s.story.visits=3;
  const auto before=questStageView(7,QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world});
  grantTechnique(s.loadouts[0],"pressure_extraction"); grantBowl(s.loadouts[0],"forged_iron"); grantIngredient(s.loadouts[0],"pressure_broth");
  const auto after=questStageView(7,QuestDerivationInputs{s.quests,s.story,s.hospital,s.fortune,s.winter,s.world});
  require(before.fine==after.fine && before.branchPending==after.branchPending && before.resultAvailable==after.resultAvailable,"derivation: loadout ownership never moves the fine stage");
 }
 // --- Reload stability: derive before save equals derive after load,
 // over bundles built only from valid, round-trippable records. ---
 {
  Bundle b;
  setStage(b.log,7,2); setStage(b.log,4,2,0,3); setStage(b.log,15,2,0,6); setStage(b.log,23,2,0,2); setStage(b.log,13,2,0,1);
  setStage(b.log,1,2); setStage(b.log,2,2); setStage(b.log,3,2); setStage(b.log,0,2); setStage(b.log,5,3,2,0,9,2);
  b.narrative.visits=4; b.narrative.stage=3; b.narrative.events=7; b.narrative.flags=kAskedSpecials; b.narrative.ready=false; b.narrative.active=false;
  b.hospital.observations=3; b.hospital.stage=HospitalStage::Changed; b.hospital.visitsSinceChange=1;
  b.fortune=FortuneEncounter::mainStory(); b.fortune.page=2;
  b.winter.progress.visits=4; b.winter.progress.stage=4; b.winter.progress.events=15; b.winter.progress.flags=kAskedSpecials; b.winter.progress.ready=false;
  b.winter.continuation.visits=4; b.winter.continuation.ready=true;
  b.winter.moments={{1,2,3,4,0,0}}; b.winter.lastCanalVisit=4;
  b.world.visits[0]=5;
  require(validNarrative(b.narrative) && validHospital(b.hospital) && validFortune(b.fortune) && validWinter(b.winter),"reload: bundle records valid before save");
  std::array<QuestStageView,24> before{};
  for(int q=0;q<kQuestCount;q++) before[static_cast<std::size_t>(q)]=questStageView(q,inputsOf(b));
  Bundle loaded;
  require(loadQuests(saveQuests(b.log),loaded.log),"reload: quests round trip");
  require(loadNarrative(saveNarrative(b.narrative),loaded.narrative),"reload: narrative round trips");
  require(loadHospital(saveHospital(b.hospital),loaded.hospital),"reload: hospital round trips");
  require(loadFortune(saveFortune(b.fortune),loaded.fortune),"reload: fortune round trips");
  require(loadWinter(saveWinter(b.winter),loaded.winter),"reload: winter round trips");
  require(loadWorld(saveWorld(b.world),loaded.world),"reload: world round trips");
  for(int q=0;q<kQuestCount;q++) {
   const auto after=questStageView(q,inputsOf(loaded));
   require(after.lifecycle==before[static_cast<std::size_t>(q)].lifecycle && after.fine==before[static_cast<std::size_t>(q)].fine && after.stage==before[static_cast<std::size_t>(q)].stage && after.branchPending==before[static_cast<std::size_t>(q)].branchPending && after.resultAvailable==before[static_cast<std::size_t>(q)].resultAvailable,"reload: derive before save equals derive after load");
  }
  // A second bundle: completed drivers, chain finals, branch clocks.
  Bundle c;
  setStage(c.log,1,2); setStage(c.log,2,2); setStage(c.log,3,2);
  c.narrative.visits=9; c.narrative.stage=6; c.narrative.events=63; c.narrative.flags=kWatchedQuietly;
  c.fortune=FortuneEncounter::mainStory(); c.fortune.page=3;
  c.winter.progress.visits=13; c.winter.progress.stage=6; c.winter.progress.events=63; c.winter.progress.flags=kAskedSpecials;
  c.winter.continuation.visits=13; c.winter.continuation.stage=2; c.winter.continuation.events=3; c.winter.continuation.flags=kAskedSpecials; c.winter.continuation.ready=true;
  c.winter.moments={{1,2,3,4,10,13}}; c.winter.moments2={{7,10,0,0,0,0}}; c.winter.lastCanalVisit=13; c.winter.householdAdopted=true; c.winter.stray.relationships[0].trust=60;
  require(validWinter(c.winter),"reload: completed winter bundle valid before save");
  std::array<QuestStageView,24> beforeC{};
  for(int q=0;q<kQuestCount;q++) beforeC[static_cast<std::size_t>(q)]=questStageView(q,inputsOf(c));
  Bundle loadedC;
  require(loadQuests(saveQuests(c.log),loadedC.log) && loadNarrative(saveNarrative(c.narrative),loadedC.narrative) && loadFortune(saveFortune(c.fortune),loadedC.fortune) && loadWinter(saveWinter(c.winter),loadedC.winter),"reload: completed bundle round trips");
  for(int q=0;q<kQuestCount;q++) {
   const auto after=questStageView(q,inputsOf(loadedC));
   require(after.fine==beforeC[static_cast<std::size_t>(q)].fine && after.lifecycle==beforeC[static_cast<std::size_t>(q)].lifecycle,"reload: completed bundle derives identically after load");
  }
  require(questStageView(3,inputsOf(loadedC)).fine==8,"reload: Year Two fine stage survives the round trip");
 }
 // --- A2 modal-vs-journal distinction: the in-modal beat display
 // keeps today's exact-visit behavior; the journal recap (derivation)
 // re-shows the most recent reached beat and the result persistently.
 // With today's consecutive beat thresholds the beat-level difference
 // shows at the rule boundary (below the first beat) and in result
 // recap; the modal/result cases below pin both surfaces. ---
 {
  QuestLog log; setStage(log,7,2);
  const std::string atBeat=storyText(log,2,StoryTrigger::Counter,false,0);
  require(has(atBeat,"They explain the model: energy, time, cost, all minimized. The bowl is the output. One of them says, 'Taste is a variable we have not yet parameterized.'"),"A2 distinction: the modal shows the exact-visit beat");
  require(lacks(atBeat,"Two engineers from the university are at the counter with a pressure cooker and a clipboard. They have a spreadsheet titled OPTIMAL RAMEN. The ramen in front of them has never been tasted.") && lacks(atBeat,"You taste it. It is hot, it is technically ramen, and it tastes like a spreadsheet. The engineers watch you eat and take notes on your face."),"A2 distinction: the modal shows ONLY the exact-visit beat");
  Bundle b=withClock(7,2); setStage(b.log,7,2);
  require(questStageView(7,inputsOf(b)).fine==1,"A2 distinction: derivation agrees at the exact visit");
  // Below the first beat (constructed boundary): the modal shows no
  // beat at all, while derivation names the first stage.
  QuestLog early; setStage(early,5,2);
  const std::string earlyText=storyText(early,3,StoryTrigger::Counter,false,0);
  require(lacks(earlyText,"A student at the counter is classifying noodles. Her taxonomy has forty categories. Ramen is, she explains, a subset of a subset of a subset."),"A2 distinction: the modal shows no beat before the first beat visit");
  Bundle be=withClock(5,3); setStage(be.log,5,2);
  require(questStageView(5,inputsOf(be)).fine==0 && questStageView(5,inputsOf(be)).stage==questStage(*questRecord(5),0),"A2 distinction: derivation names the first stage when no beat is reached");
  // Result recap: the modal shows the result only on the exact visit
  // after the choice; derivation keeps it available persistently.
  QuestLog done; setStage(done,7,3,1,0,4,1);
  require(has(storyText(done,5,StoryTrigger::Counter,false,0),"They add a column for taste. The next bowl is worse on paper and better in every way that matters. They send you home with a jar of the Boiler Tare the pressure house already reduces."),"A2 distinction: the modal shows the result on the visit after the choice");
  require(lacks(storyText(done,9,StoryTrigger::Counter,false,0),"They add a column for taste. The next bowl is worse on paper and better in every way that matters. They send you home with a jar of the Boiler Tare the pressure house already reduces."),"A2 distinction: the modal drops the result on later visits");
  Bundle bd; setStage(bd.log,7,3,1,0,4,1); bd.narrative.visits=9;
  const auto v=questStageView(7,inputsOf(bd));
  require(v.fine==questRecord(7)->stageCount-1 && v.resultAvailable,"A2 distinction: derivation keeps the result available on later visits");
  // Branch agreement: at the branch clock both surfaces name the branch.
  QuestLog br; setStage(br,7,2);
  require(has(storyText(br,4,StoryTrigger::Counter,false,0),"Choose what happens next"),"A2 distinction: the modal shows the branch at the branch clock");
  Bundle bb=withClock(7,4); setStage(bb.log,7,2);
  require(questStageView(7,inputsOf(bb)).branchPending,"A2 distinction: derivation is branch pending at the branch clock");
 }
 // --- C2: no derived stage text names a boss, over every stage of
 // every quest, including branch options and record prose. ---
 for(const auto& stage:kQuestStages) {
  require(!questTextNamesBoss(stage.label) && !questTextNamesBoss(stage.text) && !questTextNamesBoss(stage.completionText) && !questTextNamesBoss(stage.objectiveText),"C2: stage text names no boss");
 }
 for(const auto& opt:kQuestOptions) require(!questTextNamesBoss(opt.text) && !questTextNamesBoss(opt.result),"C2: option text names no boss");
 for(const auto& rec:kQuestRecords) require(!questTextNamesBoss(rec.description) && !questTextNamesBoss(rec.objectiveTemplate) && !questTextNamesBoss(rec.title),"C2: record prose names no boss");
 std::cout<<checks<<" r1 derivation checks passed\n";
 return 0;
}
