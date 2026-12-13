// The Broth Orchestra (story quest 18): the rehearsal is a rhythm run
// at the counter, and the ending is what the performance earned.
// Pinned here:
//  - the score's timing: every hit window is legal (41 ticks, above
//    qte.h's 39) and no two windows overlap;
//  - judging: perfect, good, wrong pot, stray press, unplayed note,
//    held buttons never strike twice, companions-free (any present
//    player strikes);
//  - the ending thresholds: enormous needs 32 of 40 and a clean
//    encore, success needs 15 of 20 notes, below that the quiet
//    failure is the player's call, and another rehearsal is always
//    offered first;
//  - the modal: Collect stops the run, Not now defers, a joiner's held
//    Confirm decides nothing, stick and Confirm on one tick only move;
//  - the Session end to end at the counter: Circle strikes the ladle
//    and never leaves the counter mid-run, and deciding completes quest
//    18 with Resonant Shoyu.
// A jittered player (timing spread and a few wrong pots) is measured
// and printed, not pinned.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/broth_orchestra.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
static Inputs strike(BrothPot p,unsigned slot=0,unsigned presence=1) {
 auto in=idle(presence);
 switch(p) { case BrothPot::Left: in[slot].x=-1.f; break; case BrothPot::Right: in[slot].x=1.f; break; case BrothPot::Lid: in[slot].interact=true; break; case BrothPot::Ladle: in[slot].dodge=true; break; }
 return in;
}
static BrothPot other(BrothPot p) { return p==BrothPot::Left?BrothPot::Right:BrothPot::Left; }
// Plays a whole rehearsal: each note struck at its beat plus offset(n)
// with pot pick(n); returns the finished run.
template<class Offset,class Pick> static BrothRehearsal play(Offset offset,Pick pick) {
 BrothRehearsal r; r.start();
 std::array<int,kBrothNotes> at{};
 for(int n=0;n<kBrothNotes;n++) at[static_cast<std::size_t>(n)]=brothNoteTick(n)+offset(n);
 r.step(idle(),1); // the release tick after start
 while(r.active) {
  Inputs in=idle();
  for(int n=0;n<kBrothNotes;n++) if(r.tick==at[static_cast<std::size_t>(n)]) in=strike(pick(n));
  r.step(in,1);
 }
 return r;
}
static std::unique_ptr<Session> ready() {
 auto s=std::make_unique<Session>();
 s->opening=MarketOpening::afterOrder(); s->arena.setPresence(1); for(auto& p:s->arena.players) p.health=0;
 s->fortune.campaign=true; s->fortune.page=3; s->beginExploration(1);
 return s;
}
static void drainUntil(QuestLog& log,CampaignProgress& progress,int clock,int want) {
 for(int i=0;i<24;i++) {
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kBrothQuest]==2 && storyAtBranch(kBrothQuest,c,log)) return c; }
 return -1;
}
int main() {
 static_assert(validBrothScore());
 require(validQuestRecords(),"the quest records still validate");
 require(2*kBrothHitTicks+1>=kQteMinWindowTicks,"the hit window is at least qte.h's legal floor");
 for(int n=1;n<kBrothNotes;n++) require(brothNoteTick(n)-brothNoteTick(n-1)>2*kBrothHitTicks,"windows never overlap");
 require(kBrothLength/60>=18 && kBrothLength/60<=24,"the rehearsal lasts about twenty seconds");
 // --- Judging ---
 {
  const auto perfect=play([](int){ return 0; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(perfect.score==kBrothMaxScore && perfect.perfects==kBrothNotes && perfect.bestStreak==kBrothNotes && perfect.encoreClean && perfect.earnedOption()==1,"every note on the beat is a perfect run and the enormous performance");
  const auto edge=play([](int n){ return n%2==0?kBrothPerfectTicks:-kBrothPerfectTicks; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(edge.perfects==kBrothNotes,"the perfect window is +-7 ticks inclusive");
  const auto good=play([](int n){ return n%2==0?kBrothHitTicks:-kBrothHitTicks; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(good.goods==kBrothNotes && good.score==kBrothNotes && good.earnedOption()==0,"every note just inside the window is all good: a success, not the enormous show");
  const auto late=play([](int){ return kBrothHitTicks+1; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(late.misses==kBrothNotes && late.score==0 && late.earnedOption()==-1,"one tick outside the window misses every note");
  const auto wrong=play([](int){ return 0; },[](int n){ return other(kBrothScore[static_cast<std::size_t>(n)]); });
  require(wrong.misses==kBrothNotes && wrong.earnedOption()==-1,"the wrong pot on the beat misses");
  const auto silent=play([](int){ return 100000; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(silent.misses==kBrothNotes && !silent.active,"a silent rehearsal misses every note and still ends");
  const auto encoreMiss=play([](int n){ return n==kBrothNotes-1?100000:0; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(encoreMiss.score==kBrothMaxScore-2 && !encoreMiss.encoreClean && encoreMiss.earnedOption()==0,"a miss in the encore holds the show back to a success");
  const auto phraseOneMiss=play([](int n){ return n==0?100000:0; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(phraseOneMiss.encoreClean && phraseOneMiss.earnedOption()==1,"an early miss with a clean encore can still be enormous");
  const auto fifteen=play([](int n){ return n<5?100000:kBrothHitTicks; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(fifteen.goods==15 && fifteen.earnedOption()==0,"fifteen notes struck is a success");
  const auto fourteen=play([](int n){ return n<6?100000:kBrothHitTicks; },[](int n){ return kBrothScore[static_cast<std::size_t>(n)]; });
  require(fourteen.goods==14 && fourteen.earnedOption()==-1,"fourteen is not");
  // A stray press between notes breaks the streak and costs nothing else.
  BrothRehearsal r; r.start(); r.step(idle(),1);
  while(r.tick<brothNoteTick(0)) r.step(idle(),1);
  r.step(strike(kBrothScore[0]),1);
  require(r.judged[0]==BrothJudge::Perfect && r.streak==1,"note one struck");
  r.step(idle(),1);
  while(r.tick<brothNoteTick(0)+kBrothHitTicks+5) r.step(idle(),1);
  r.step(strike(BrothPot::Lid),1);
  require(r.streak==0 && r.misses==0 && r.lastJudge==BrothJudge::Stray && r.judged[1]==BrothJudge::None,"a stray press breaks the streak, misses nothing");
  // Holding a pot strikes once.
  BrothRehearsal h; h.start(); h.step(idle(),1);
  while(h.active) h.step(strike(BrothPot::Lid),1);
  require(h.perfects+h.goods==0 || h.perfects+h.goods==1,"holding the lid down strikes at most once");
  // A button held from before the rehearsal does not strike.
  BrothRehearsal held; held.start();
  while(held.tick<=brothNoteTick(0)) held.step(strike(kBrothScore[0]),1);
  require(held.judged[0]!=BrothJudge::Perfect && held.judged[0]!=BrothJudge::Good,"a pot held since the start never strikes the first note");
  // Any present player strikes; an absent slot never does.
  BrothRehearsal co; co.start(); co.step(idle(3u),3u);
  while(co.tick<brothNoteTick(0)) co.step(idle(3u),3u);
  co.step(strike(kBrothScore[0],1,3u),3u);
  require(co.judged[0]==BrothJudge::Perfect,"the second player strikes for the orchestra");
  BrothRehearsal away; away.start(); away.step(idle(),1);
  while(away.tick<brothNoteTick(0)) away.step(idle(),1);
  auto ghost=idle(); ghost[1].interact=true; away.step(ghost,1u);
  require(away.judged[0]==BrothJudge::None,"a slot outside the presence mask strikes nothing");
 }
 // --- A jittered player, measured ---
 {
  std::mt19937 rng(18);
  const int spreads[3]={6,10,14};
  for(int spread:spreads) {
   int outcomes[3]={0,0,0}; int scoreSum=0;
   for(int trial=0;trial<200;trial++) {
    std::normal_distribution<float> jitter(0.f,static_cast<float>(spread));
    std::uniform_real_distribution<float> slip(0.f,1.f);
    std::array<int,kBrothNotes> off{}; std::array<bool,kBrothNotes> bad{};
    for(int n=0;n<kBrothNotes;n++) { off[static_cast<std::size_t>(n)]=static_cast<int>(std::lround(jitter(rng))); bad[static_cast<std::size_t>(n)]=slip(rng)<0.05f; }
    const auto run=play([&](int n){ return off[static_cast<std::size_t>(n)]; },[&](int n){ const auto p=kBrothScore[static_cast<std::size_t>(n)]; return bad[static_cast<std::size_t>(n)]?other(p):p; });
    const int e=run.earnedOption(); outcomes[e<0?2:e==1?0:1]++; scoreSum+=run.score;
   }
   std::printf("  timing spread %2d ticks (sd), 5%% wrong pots: enormous %3d, success %3d, short %3d of 200, mean score %.1f\n",spread,outcomes[0],outcomes[1],outcomes[2],scoreSum/200.0);
  }
 }
 // --- Modal ---
 {
  BrothModal m; const std::array<const char*,2> beats{{"beat one","beat two"}}; const std::array<const char*,3> opts{{"Artistic success","An enormous performance","A quiet failure"}};
  m.begin();
  require(has(m.text(beats,opts),"beat two") && has(m.text(beats,opts),"Conduct the rehearsal") && has(m.text(beats,opts),"Ladle: Circle"),"the brief shows the beat, the controls and the choice");
  m.step(idle(),1,24);
  m.step(stick(1.f),1,24); m.step(idle(),1,24);
  require(m.step(confirmOn(),1,24)==BrothOutcome::Closed && m.deferredAt==24 && !m.open(),"Not now defers to the next visit");
  m.begin(); m.step(idle(),1,25);
  require(m.step(confirmOn(),1,25)==BrothOutcome::Open && m.stage==BrothStage::Playing && m.run.active,"Conduct starts the run");
  require(has(m.text(beats,opts),"raises her ladle"),"the run opens with a count-in");
  for(int t=0;t<5;t++) m.step(idle(),1,25);
  auto stop=idle(); stop[0].collect=true; m.step(stop,1,25);
  require(m.stage==BrothStage::Brief && !m.run.active,"Collect stops the rehearsal and goes back to the brief");
  m.step(idle(),1,25); m.step(confirmOn(),1,25);
  require(m.stage==BrothStage::Playing,"conducting again");
  int guard=0;
  while(m.stage==BrothStage::Playing && guard++<5000) {
   Inputs in=idle();
   const int n=m.run.nextNote();
   if(n<kBrothNotes && m.run.tick==brothNoteTick(n)) in=strike(kBrothScore[static_cast<std::size_t>(n)]);
   m.step(in,1,25);
  }
  require(m.stage==BrothStage::Result && m.attempts==1 && m.bestScore==kBrothMaxScore,"a full run lands on the result");
  require(has(m.text(beats,opts),"Perform it: An enormous performance") && has(m.text(beats,opts),"Rehearse again"),"the result names the earned ending and offers another rehearsal");
  m.step(idle(),1,25); m.step(stick(1.f),1,25); m.step(idle(),1,25);
  m.step(confirmOn(),1,25);
  require(m.stage==BrothStage::Playing && m.run.active,"Rehearse again restarts");
  while(m.stage==BrothStage::Playing) m.step(idle(),1,25);
  require(m.stage==BrothStage::Result && m.attempts==2 && m.bestScore==kBrothMaxScore && m.run.earnedOption()==-1,"a silent second try falls short; the best score is kept");
  require(has(m.text(beats,opts),"Perform it: A quiet failure"),"falling short offers the quiet failure as the player's call");
  m.step(idle(),1,25);
  auto navConfirm=confirmOn(); navConfirm[0].z=1.f;
  require(m.step(navConfirm,1,25)==BrothOutcome::Open && m.selection==1,"stick and Confirm on one tick only move");
  m.step(idle(),1,25); m.step(stick(-1.f),1,25); m.step(idle(),1,25);
  require(m.step(confirmOn(),1,25)==BrothOutcome::Resolved && m.option==2,"deciding a short run is the quiet failure");
  BrothModal j; j.begin(); j.step(idle(),1,26);
  auto joiner=idle(3u); joiner[1].interact=true;
  require(j.step(joiner,3u,26)==BrothOutcome::Open && j.stage==BrothStage::Brief,"a player who joins holding Confirm decides nothing");
  BrothModal host; host.begin(); host.step(idle(3u),3u,26,0);
  auto guest=idle(3u); guest[1].interact=true;
  require(host.step(guest,3u,26,0)==BrothOutcome::Open && host.stage==BrothStage::Brief,"with a host named, a guest's Confirm decides nothing");
 }
 // --- Session end to end ---
 {
  const int clock=branchClock();
  require(clock>0,"quest 18 reaches its branch at some counter visit");
  auto sp=ready(); Session& s=*sp;
  require(s.openCounter(),"openCounter from the Market");
  s.story.visits=clock; storySync(s.quests,clock,StoryTrigger::Counter);
  drainUntil(s.quests,s.progress,clock,kBrothQuest);
  s.step(idle(),1); s.step(idle(),1);
  require(s.storyQuests.broth.open() && s.storyQuests.broth.stage==BrothStage::Brief,"the brief opens at the counter");
  require(has(storyModalText(s.quests,s.story.visits,StoryTrigger::Counter,nullptr,nullptr,nullptr,nullptr,480,0,nullptr,&s.storyQuests.broth),"Conduct the rehearsal"),"the counter modal shows the brief");
  s.step(confirmOn(),1);
  require(s.storyQuests.broth.stage==BrothStage::Playing,"conducting starts at the counter");
  int guard=0; bool leftCounter=false;
  while(s.storyQuests.broth.stage==BrothStage::Playing && guard++<5000) {
   Inputs in=idle();
   const auto& run=s.storyQuests.broth.run;
   const int n=run.nextNote();
   if(n<kBrothNotes && run.tick==brothNoteTick(n)) in=strike(kBrothScore[static_cast<std::size_t>(n)]);
   s.step(in,1);
   if(!s.meal.counterOpen) leftCounter=true;
  }
  require(!leftCounter,"Circle strikes the ladle and never leaves the counter mid-run");
  require(s.storyQuests.broth.stage==BrothStage::Result && s.storyQuests.broth.run.score==kBrothMaxScore,"the Session runs the rehearsal one tick per frame, on the beat");
  s.step(idle(),1); s.step(confirmOn(),1);
  require(s.quests.stages[kBrothQuest]==3 && s.quests.choices[kBrothQuest]==2,"deciding records the enormous performance (option 1)");
  require((s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Resonant)))!=0,"Resonant Shoyu granted");
  require(!s.storyQuests.broth.open(),"the modal closes");
 }
 std::cout<<"broth orchestra checks="<<checks<<" PASS\n"; return 0;
}
