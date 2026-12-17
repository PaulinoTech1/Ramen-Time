// The Medicinal Bowl (story quest 9) as an event: the blind trial.
// The brief at the counter starts it; at the trestle table in the
// Market's south-east corner the researcher lifts the lid on the bowl
// with the Vinegar Tare, her colleague swaps the bowls (faster each
// round) and then claims a bowl, right only twice in six rounds, and
// the player calls by standing on the mat in front of a bowl. The
// debrief resolves the ending the log earned. Pinned here: the
// encoding and save round trip (older bytes read as a fresh quest), the
// run in isolation with several kinds of player, the modal, and the
// whole loop through the Session with stick input, the way a player
// would.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/medicinal_trial.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
// --- Players. ---
// Each decides which mat to stand at; the walk is 0.06 a tick, the
// game's walk speed. A tracker sees the lid, then follows the bowl
// through the swaps, but each time the tare's bowl moves it may lose it
// (slip, in percent) to another bowl. A follower goes where the
// colleague points. A guesser picks a mat at random. A parked player
// never calls.
enum class Style { Tracker, Follower, Guesser, Parked };
struct TrialPlayer {
 Style style{Style::Tracker}; int slip{}; std::uint32_t rng{12345};
 int belief{-1}, guess{-1}, lastTare{-1}, lastRound{-1};
 int roll(int n) { rng=rng*1103515245u+12345u; return static_cast<int>((rng>>8)%static_cast<std::uint32_t>(n)); }
 // Called once per tick after the run steps; returns the mat to stand at, or -1.
 int observe(const MedicinalTrialRun& r) {
  if(!r.active) return -1;
  if(r.round!=lastRound) { lastRound=r.round; belief=-1; guess=-1; lastTare=-1; }
  const int tare=r.tareSlot();
  if(r.phase==TrialPhase::Show) { belief=tare; lastTare=tare; }
  else if(tare!=lastTare) {
   // The tare's bowl just finished a swap: follow it, or lose it.
   if(belief==lastTare) belief=roll(100)<slip?(tare+1+roll(r.bowls()-1))%r.bowls():tare;
   lastTare=tare;
  }
  switch(style) {
  case Style::Tracker: return belief;
  case Style::Follower: return r.phase==TrialPhase::Call?r.claim:-1;
  case Style::Guesser: if(r.phase==TrialPhase::Call && guess<0) guess=roll(r.bowls()); return guess;
  case Style::Parked: return -1;
  }
  return -1;
 }
};
static float walkToward(float from,float to) { const float d=to-from; return std::abs(d)<=0.06f?to:from+(d>0?0.06f:-0.06f); }
static MedicinalTrialRun playIsolated(int attempt,TrialPlayer p) {
 MedicinalTrialRun r; r.start(attempt);
 std::array<WorldWalker,12> w{}; w[0]={kTrialStartX,kTrialStartZ};
 int mat=p.observe(r), guard=0;
 while(r.active && guard++<20000) {
  if(mat>=0) { w[0].x=walkToward(w[0].x,trialSlotX(mat,r.bowls())); w[0].z=walkToward(w[0].z,kTrialMatZ); }
  else { w[0].x=walkToward(w[0].x,kTrialStartX); w[0].z=walkToward(w[0].z,kTrialStartZ); }
  r.step(w,1u);
  mat=p.observe(r);
 }
 return r;
}
static int earnedFor(const MedicinalTrialRun& r) { return trialEarnedOptionFor(true,r.correct); }
static std::unique_ptr<Session> ready() {
 auto s=std::make_unique<Session>();
 s->opening=MarketOpening::afterOrder(); s->arena.setPresence(1); for(auto& p:s->arena.players) p.health=0;
 s->fortune.campaign=true; s->fortune.page=3; s->beginExploration(1);
 return s;
}
static void drainUntil(QuestLog& log,CampaignProgress& progress,int clock,int want) {
 for(int i=0;i<30;i++) {
  const int quest=storyPendingQuest(log,clock,StoryTrigger::Counter);
  require(quest>=0,"drain ran out of pending branches");
  if(quest==want) return;
  bool done=false;
  for(int o=0;o<storyOptionCount(quest);o++) {
   const auto* opt=storyOption(quest,o);
   if(opt!=nullptr && opt->needsVictory) continue;
   if(storyChoose(log,progress,quest,o,clock,false)) { done=true; break; }
  }
  require(done,"drain resolves an earlier branch");
 }
}
static int branchClock() {
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kMedicinalQuest]==2 && storyAtBranch(kMedicinalQuest,c,log)) return c; }
 return -1;
}
static void press(Session& s,const Inputs& in) { s.step(idle(),1); s.step(in,1); }
static void dismissCounterExtras(Session& s) {
 for(int i=0;i<8;i++) {
  s.step(idle(),1);
  if(!s.challenge.open) continue;
  auto in=idle(); in[0].dodge=true; s.step(in,1);
 }
}
static void counterAt(Session& s,int clock) {
 require(s.openCounter(),"openCounter from the Market");
 s.story.visits=clock;
 storySync(s.quests,clock,StoryTrigger::Counter);
 drainUntil(s.quests,s.progress,clock,kMedicinalQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kMedicinalQuest,"quest 9 is the pending counter branch");
 dismissCounterExtras(s);
}
static std::string counterText(const Session& s) {
 return storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.medicinal);
}
static Inputs stickToward(const Session& s,float tx,float tz) {
 auto in=idle();
 const float dx=tx-s.world.walkers[0].x,dz=tz-s.world.walkers[0].z;
 in[0].x=std::abs(dx)<0.05f?0.f:std::clamp(dx*6.f,-1.f,1.f);
 in[0].z=std::abs(dz)<0.05f?0.f:std::clamp(dz*6.f,-1.f,1.f);
 return in;
}
static void walkTo(Session& s,float x,float z,int ticks) { for(int i=0;i<ticks;i++) s.step(stickToward(s,x,z),1); }
static void playSession(Session& s,TrialPlayer p) {
 int guard=0, mat=p.observe(s.medicinalTrial);
 while(s.medicinalTrial.active && guard++<20000) {
  const int n=s.medicinalTrial.bowls();
  if(mat>=0) s.step(stickToward(s,trialSlotX(mat,n),kTrialMatZ),1);
  else s.step(stickToward(s,kTrialStartX,kTrialStartZ+0.6f),1);
  mat=p.observe(s.medicinalTrial);
 }
 require(!s.medicinalTrial.active,"the trial ends on its own");
}
int main() {
 require(validMedicinalTrial(),"the quest 9 encoding fits the marks byte, older bytes read fresh, the mats sit apart");
 require(validQuestRecords(),"the quest records validate with quest 9 as a chain quest");
 // --- Save. ---
 {
  QuestLog log; trialRecord(log,6,4);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(trialLogged(back) && trialCorrect(back)==6 && trialContradictions(back)==3 && trialEarnedOption(back)==0 && trialExposeEarned(back),"the log survives a save, contradictions capped at three");
  trialRecord(log,4,2);
  require(trialEarnedOption(log)==2 && !trialExposeEarned(log),"four right is inconclusive and does not expose anyone");
  trialRecord(log,5,2);
  require(trialEarnedOption(log)==0 && !trialExposeEarned(log),"five right with two contradictions is responsible science only");
  QuestLog old; old.discover(9); old.activate(9); old.marks[9]=2; // a byte from before the trial
  require(trialChainStep(old)==0 && !trialRunning(old) && trialEarnedOption(old)==-1,"an older byte reads as a fresh quest");
 }
 // --- The run in isolation. ---
 {
  TrialPlayer perfect; perfect.style=Style::Tracker;
  const auto a=playIsolated(7,perfect),b=playIsolated(7,perfect);
  require(a.correct==b.correct && a.colleagueRight==b.colleagueRight && a.results==b.results,"one attempt is one trial: deterministic");
  bool differs=false; for(int k=0;k<8 && !differs;k++) differs=playIsolated(100+k,perfect).colleagueRight!=a.colleagueRight;
  require(differs,"another attempt is another trial");
  const int runs=300;
  struct Row { const char* name; Style style; int slip; int earned[4]{}; int expose{}; int sum{}; int colleague{}; };
  Row rows[]={{"tracker, never slips",Style::Tracker,0},{"tracker, slips 10%",Style::Tracker,10},{"tracker, slips 25%",Style::Tracker,25},
   {"follows the colleague",Style::Follower,0},{"guesses at random",Style::Guesser,0},{"never calls",Style::Parked,0}};
  for(auto& row:rows) {
   for(int k=0;k<runs;k++) {
    TrialPlayer p; p.style=row.style; p.slip=row.slip; p.rng=static_cast<std::uint32_t>(k)*2654435761u+7u;
    const auto r=playIsolated(k,p);
    require(!r.active && r.round==kTrialRounds-1,"every run plays all six rounds");
    require(r.colleagueHits==kTrialColleagueRight,"the colleague is right exactly twice");
    row.earned[earnedFor(r)+1]++; row.sum+=r.correct; row.colleague+=r.colleagueHits;
    if(trialExposeEarnedFor(true,r.correct,r.contradictions)) ++row.expose;
   }
   std::printf("  %-22s mean right %.2f | none %d, responsible %d (of which expose %d), inconclusive %d\n",row.name,1.0*row.sum/runs,row.earned[0],row.earned[1],row.expose,row.earned[3]);
  }
  require(rows[0].earned[1]==runs && rows[0].expose==runs,"a tracker who never loses the bowl earns responsible science, and the choice to expose, every time");
  require(rows[1].earned[1]*10>=runs*5,"a tracker who loses the bowl one move in ten still earns responsible science in at least half the trials");
  require(rows[1].earned[0]*10<=runs,"that tracker comes away empty in at most one trial in ten");
  require(rows[2].earned[1]+rows[2].earned[3]>rows[2].earned[0],"a sloppy tracker earns something more often than nothing");
  require(rows[3].earned[1]==0 && rows[3].earned[3]==0,"following the colleague earns nothing: his two right calls are not a log");
  require(rows[4].earned[1]*20<=runs,"guessing earns responsible science in at most one trial in twenty");
  require(rows[5].sum==0 && rows[5].earned[0]==runs,"never calling earns nothing");
 }
 // --- The call: a mat locks only after standing on it, and not during the swaps. ---
 {
  MedicinalTrialRun r; r.start(3);
  std::array<WorldWalker,12> w{};
  w[0]={trialSlotX(0,3),kTrialMatZ};
  int guard=0; while(r.phase!=TrialPhase::Call && guard++<5000) r.step(w,1u);
  require(r.phase==TrialPhase::Call && r.claim>=0 && r.claim<3,"after the swaps the colleague claims a bowl");
  require(r.lockTicks==0,"standing on a mat during the swaps locks nothing");
  for(int i=0;i<kTrialLockTicks-2;i++) r.step(w,1u);
  require(r.phase==TrialPhase::Call && r.lockSlot==0,"the call is still locking");
  w[0].x=trialSlotX(1,3); r.step(w,1u);
  require(r.lockSlot==1 && r.lockTicks==1,"stepping to the next mat restarts the lock");
  for(int i=0;i<kTrialLockTicks;i++) r.step(w,1u);
  require(r.phase==TrialPhase::Reveal && r.called==1,"standing still on the mat makes the call");
  require(r.results[0]!=0 && (r.results[0]>0)==(r.tareSlot()==1),"the log records the round");
  // Two players: either one can call.
  MedicinalTrialRun t; t.start(3);
  std::array<WorldWalker,12> v{}; v[0]={kTrialStartX,kTrialStartZ}; v[1]={trialSlotX(2,3),kTrialMatZ};
  guard=0; while(t.phase!=TrialPhase::Reveal && guard++<5000) t.step(v,3u);
  require(t.called==2,"the second player's mat makes the call");
  MedicinalTrialRun u; u.start(3); guard=0; while(u.phase!=TrialPhase::Reveal && guard++<5000) u.step(v,1u);
  require(u.called==-1 && u.results[0]<0,"no one on a mat when time runs out is a wrong call");
 }
 // --- The modal. ---
 {
  QuestLog log; log.discover(9); log.activate(9); MedicinalModal m;
  const std::array<const char*,2> beats{{"b1","b2"}};
  m.begin(TrialStage::Brief);
  const auto brief=m.text(beats,log);
  require(has(brief,"Run the trial") && has(brief,"Not now") && has(brief,"south-east corner") && has(brief,"optimistic"),"the brief says where to go and warns about the colleague");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==TrialOutcome::Closed && m.deferredAt==10 && !trialRunning(log),"Not now defers and starts nothing");
  m.begin(TrialStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==TrialOutcome::Started && trialRunning(log) && m.deferredAt==11,"Run the trial starts it and defers the debrief");
  m.begin(TrialStage::Debrief);
  require(has(m.text(beats,log),"blank page") && has(m.text(beats,log),"Go and run the trial") && has(m.text(beats,log),"(call more bowls right first)"),"with no log, the debrief says go and run it");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==TrialOutcome::Open && log.stages[9]==2,"Show her the log with nothing logged resolves nothing");
  trialRecord(log,2,1);
  require(has(m.text(beats,log),"2 of 6") && has(m.text(beats,log),"not enough"),"a thin log says so");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==TrialOutcome::Open,"a thin log resolves nothing");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==TrialOutcome::Started && trialRunning(log) && !trialLogged(log),"Run the trial again clears the old log");
  trialRecord(log,5,1); m.begin(TrialStage::Debrief);
  require(!has(m.text(beats,log),"where her colleague was wrong"),"no expose row without three contradictions");
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==TrialOutcome::Resolved && m.option==0,"a good log earns Responsible science");
  trialRecord(log,6,4); m.begin(TrialStage::Debrief);
  require(has(m.text(beats,log),"Show her where her colleague was wrong") && has(m.text(beats,log),"loudly wrong"),"a strong log offers the expose row");
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==TrialOutcome::Resolved && m.option==0,"the log row still earns Responsible science");
  m.begin(TrialStage::Debrief); m.step(idle(),1,13,log); m.step(stick(1.f),1,13,log); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==TrialOutcome::Resolved && m.option==1,"the expose row earns The fraud is exposed");
  trialRecord(log,3,0); m.begin(TrialStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==TrialOutcome::Resolved && m.option==2,"an inconclusive log earns Inconclusive");
  // Out of retries with a thin log: the log row settles on Inconclusive.
  trialRecord(log,1,0); m.attempts=MedicinalModal::kMaxAttempts; m.begin(TrialStage::Debrief);
  require(has(m.text(beats,log),"all 3 trials used"),"the retry row says the trials are used up");
  m.step(idle(),1,14,log); r=m.step(confirmOn(),1,14,log);
  require(r==TrialOutcome::Resolved && m.option==2,"with no retries left, a thin log closes as Inconclusive");
  m.attempts=0;
  m.begin(TrialStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==TrialOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(TrialStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==TrialOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 // --- The whole loop through the Session. ---
 const int clock=branchClock();
 require(clock==12,"quest 9 reaches its branch on counter visit 12");
 struct Scenario { int option; bool expose; const char* ending; };
 const Scenario scenarios[]={{0,false,"Responsible science"},{1,true,"The fraud is exposed"}};
 for(const auto& sc:scenarios) {
  const std::string tag=sc.ending;
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.medicinal.open() && s.storyQuests.medicinal.stage==TrialStage::Brief,tag+": the brief opens at the counter");
  require(has(counterText(s),"Run the trial"),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(trialQuestLive(s.quests) && trialRunning(s.quests) && !s.storyQuests.medicinal.open(),tag+": trialling");
  require(has(counterText(s),"chalk X"),tag+": the counter says where the trial runs");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  s.world.area=AreaId::Market;
  s.world.walkers[0]={0.f,2.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(!s.medicinalTrial.active && has(s.explorationGuideText(1),"chalk X"),tag+": the guide points at the chalk X");
  walkTo(s,kTrialStartX,kTrialStartZ,240);
  require(s.medicinalTrial.active,tag+": standing on the chalk X starts the trial");
  require(has(s.explorationGoal(),"The Medicinal Bowl: trial 1 of 6"),tag+": the trial owns the guide");
  TrialPlayer p; p.style=Style::Tracker;
  playSession(s,p);
  require(trialLogged(s.quests) && trialCorrect(s.quests)==kTrialRounds,tag+": a tracker who never loses the bowl calls all six");
  require(has(s.ambientText,"Take the log to the counter"),tag+": the banner sends the log to the counter");
  // Standing still on the X after the trial starts nothing.
  for(int i=0;i<120;i++) s.step(stickToward(s,kTrialStartX,kTrialStartZ),1);
  require(!s.medicinalTrial.active,tag+": a logged trial does not restart");
  // Back to the counter on the next visit: the debrief resolves it.
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kMedicinalQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.medicinal.open() && s.storyQuests.medicinal.stage==TrialStage::Debrief,tag+": the debrief opens");
  require(has(counterText(s),"Your log: 6 of 6"),tag+": the debrief reads the log");
  if(sc.expose) { s.step(idle(),1); s.step(stick(1.f),1); s.step(idle(),1); }
  press(s,confirmOn());
  require(s.quests.stages[kMedicinalQuest]==3 && s.quests.choices[kMedicinalQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the chosen ending");
  require(std::string(storyOption(kMedicinalQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!trialQuestLive(s.quests),tag+": the quest is closed once told");
 }
 // Leaving mid-run (the counter, or the district) keeps no log, and the trial waits.
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kMedicinalQuest);
  trialStart(s.quests); s.story.visits=clock;
  s.world.area=AreaId::Market;
  s.world.walkers[0]={kTrialStartX,kTrialStartZ}; for(int i=0;i<kTrialStartDwell+5;i++) s.step(idle(),1);
  require(s.medicinalTrial.active,"mid-run");
  for(int i=0;i<300;i++) s.step(idle(),1);
  require(s.openCounter(),"the counter opens mid-run");
  require(!s.medicinalTrial.active && trialRunning(s.quests) && !trialLogged(s.quests),"opening the counter ends the run with no log and keeps the trial waiting");
  storySync(s.quests,s.story.visits,StoryTrigger::Counter); drainUntil(s.quests,s.progress,s.story.visits,kMedicinalQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.medicinal.open() && s.storyQuests.medicinal.stage==TrialStage::Debrief && has(counterText(s),"blank page"),"the counter mid-trial shows the empty log");
  { auto back=idle(); back[0].dodge=true; s.step(back,1); }
  require(!s.storyQuests.medicinal.open() && !s.counterStoryWaiting(),"Circle backs out of the debrief for this visit");
  require(s.beginExploration(1),"back out");
  s.world.area=AreaId::Market; s.world.walkers[0]={kTrialStartX,kTrialStartZ+0.8f}; s.step(idle(),1);
  walkTo(s,kTrialStartX,kTrialStartZ,120);
  require(s.medicinalTrial.active,"stepping back onto the X starts a fresh trial");
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.medicinalTrial.active && !trialLogged(s.quests),"leaving the Market ends the run with no log");
  require(has(s.ambientText,"all six rounds"),"the banner says the trial needs every round");
 }
 std::cout<<"medicinal_trial: "<<checks<<" checks passed\n";
 return 0;
}
