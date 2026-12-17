// The Fourth Chair (story quest 19) as an event: keeping the table. The
// brief at the counter starts it; at the friends' four-top by the
// counter's west end the party sits in the empty chair and the meal
// begins. The teapot runs dry and has to be filled at the hot water urn;
// some time in the first minute June comes in by the front door, and
// someone has to go and walk her over, slowly, without letting the tea
// go. The debrief resolves the ending the meal earned. Pinned here: the
// encoding and save round trip (older bytes read as a fresh quest), the
// meal in isolation with several kinds of player, the rules for the pot
// and for June, the modal, and the whole loop through the Session with
// stick input, the way a player would.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/fourth_chair.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
// --- Players. ---
// A guest keeps the tea (takes the pot when it runs low, fills it at the
// urn, pours at the table) and, if they fetch June, goes to her once the
// pot will last the walk, keeps to her pace, stands with her at each
// stop, and leads her to the empty chair. careless goes for June at once
// whatever the pot; ignoresTea never touches the pot; sits does nothing.
struct Guest { bool fetches{}; bool careless{}; bool ignoresTea{}; bool sits{}; };
static void walk(WorldWalker& w,float tx,float tz) {
 const float dx=tx-w.x,dz=tz-w.z,d=std::sqrt(dx*dx+dz*dz);
 if(d<=0.06f) { w.x=tx; w.z=tz; return; }
 w.x+=dx/d*0.06f; w.z+=dz/d*0.06f;
}
static bool teaTarget(const ChairRun& r,const Guest& g,int slot,float& tx,float& tz) {
 if(g.ignoresTea) return false;
 if(r.potCarrier==slot) {
  if(r.potState==PotState::Carried) { tx=kChairUrnX; tz=kChairUrnZ; return true; }
  tx=kChairEmptyX; tz=kChairEmptyZ; return true; // full: back to the table to pour
 }
 if(r.potState==PotState::OnTable && r.pot<kChairPotTicks/2) { tx=kChairEmptyX; tz=kChairEmptyZ; return true; }
 return false;
}
static bool guestTarget(const ChairRun& r,const Guest& g,const WorldWalker& me,int slot,float& tx,float& tz) {
 if(g.sits) return false;
 const float dj=std::hypot(me.x-r.juneX,me.z-r.juneZ);
 if(g.fetches) {
  switch(r.june) {
   case JuneState::Following:
    if(dj>1.8f) { tx=r.juneX; tz=r.juneZ; return true; } // keep to her pace
    tx=kChairEmptyX; tz=kChairEmptyZ; return true;
   case JuneState::Stopped: tx=r.juneX; tz=r.juneZ; return true;
   case JuneState::AtDoor: case JuneState::Waiting: {
    // Go once the tea will last the walk: a full pot and its dry spell
    // cover about 25 s; the walk there and back with her takes about 20.
    const bool potHome=r.potCarrier!=slot;
    const bool lasts=potHome && r.potState==PotState::OnTable && r.pot+kChairDryTicks>=1250;
    if(g.careless || lasts || g.ignoresTea) { tx=r.juneX; tz=r.juneZ; return true; }
    break;
   }
   default: break;
  }
 }
 if(teaTarget(r,g,slot,tx,tz)) return true;
 tx=kChairEmptyX; tz=kChairEmptyZ; return true; // sit with them
}
static ChairRun playIsolated(int attempt,Guest g) {
 ChairRun r; r.start(attempt);
 std::array<WorldWalker,12> w{}; w[0]={kChairEmptyX,kChairEmptyZ};
 int guard=0;
 while(r.active && guard++<20000) {
  r.step(w,1u);
  float tx=0.f,tz=0.f;
  if(guestTarget(r,g,w[0],0,tx,tz)) walk(w[0],tx,tz);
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kChairQuest]==2 && storyAtBranch(kChairQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kChairQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kChairQuest,"quest 19 is the pending counter branch");
 dismissCounterExtras(s);
}
static std::string counterText(const Session& s) {
 return storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.chair);
}
static Inputs stickToward(const Session& s,float tx,float tz) {
 auto in=idle();
 const float dx=tx-s.world.walkers[0].x,dz=tz-s.world.walkers[0].z;
 const float d=std::hypot(dx,dz);
 if(d<0.05f) return in;
 const float k=std::min(1.f,d*6.f)/d; // straight at the target, the way a thumb would
 in[0].x=dx*k; in[0].z=dz*k;
 return in;
}
static void walkTo(Session& s,float x,float z,int ticks) { for(int i=0;i<ticks;i++) s.step(stickToward(s,x,z),1); }
static ChairRun playSession(Session& s,Guest g) {
 int guard=0; ChairRun last;
 while(s.fourthChair.active && guard++<20000) {
  last=s.fourthChair;
  float tx=0.f,tz=0.f;
  if(guestTarget(s.fourthChair,g,s.world.walkers[0],0,tx,tz)) s.step(stickToward(s,tx,tz),1);
  else s.step(idle(),1);
 }
 require(!s.fourthChair.active,"the meal ends on its own");
 return last;
}
int main() {
 require(validFourthChair(),"the quest 19 encoding fits the marks byte, older bytes read fresh, and the table, urn and door fit the hall");
 require(validQuestRecords(),"the quest records validate with quest 19 as a chain quest");
 // --- Save and the endings. ---
 {
  QuestLog log; chairRecord(log,0);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(chairLogged(back) && chairEarnedOption(back)==0,"the log survives a save");
  chairRecord(log,2); require(chairEarnedOption(log)==2,"the romance is option 2");
  chairRecord(log,-1); require(chairLogged(log) && chairEarnedOption(log)==-1,"a meal that earned nothing is logged as nothing");
  require(chairEarnedFor(true,1,false)==0,"June sitting down is the reconciliation, whoever left");
  require(chairEarnedFor(false,2,false)==1,"two of them leaving is a separation");
  require(chairEarnedFor(false,0,true)==2,"the meal kept whole without June is the romance");
  require(chairEarnedFor(false,1,true)==-1,"one gone and no June is nothing to tell yet");
  QuestLog old; old.discover(19); old.activate(19); old.marks[19]=2; // a byte from before the meal
  require(chairChainStep(old)==0 && !chairSitting(old) && chairEarnedOption(old)==-1,"an older byte reads as a fresh quest");
 }
 // --- The meal in isolation. ---
 {
  const auto a=playIsolated(7,Guest{true}),b=playIsolated(7,Guest{true});
  require(a.earned()==b.earned() && a.juneAt==b.juneAt && a.pours==b.pours,"one meal is one arrival time: deterministic");
  bool differs=false;
  for(int k=0;k<8 && !differs;k++) { ChairRun x; x.start(100+k); ChairRun y; y.start(7); differs=x.juneAt!=y.juneAt; }
  require(differs,"another sitting brings June in at another time");
  const int runs=300;
  struct Row { const char* name; Guest g; int earned[4]{}; int leaves{}; int pours{}; int maxTicks{}; };
  Row rows[]={{"keeps the tea, fetches June",{true}},{"keeps the tea only",{false}},
   {"runs to June at once",{true,true}},{"fetches June, never the tea",{true,false,true}},
   {"never the tea, never June",{false,false,true}},{"sits in the chair",{false,false,false,true}}};
  for(auto& row:rows) {
   for(int k=0;k<runs;k++) {
    const auto r=playIsolated(k,row.g);
    require(!r.active,"every meal ends");
    row.earned[r.earned()+1]++; row.leaves+=r.leaves; row.pours+=r.pours;
    row.maxTicks=std::max(row.maxTicks,r.tick);
   }
   std::printf("  %-30s leaves %.2f, pours %.1f | none %d, reconciled %d, separated %d, romance %d | longest %.0f s\n",row.name,1.0*row.leaves/runs,1.0*row.pours/runs,row.earned[0],row.earned[1],row.earned[2],row.earned[3],row.maxTicks/60.0);
  }
  require(rows[0].earned[1]==runs && rows[0].leaves==0,"keeping the tea and fetching June always brings her to the table, and nobody leaves");
  require(rows[1].earned[3]==runs && rows[1].leaves==0,"keeping the tea for the whole meal without June is the romance");
  require(rows[2].earned[1]==runs,"running to June at once still seats her");
  require(rows[3].earned[1]+rows[3].earned[2]==runs,"fetching June while the tea goes dry is a race between her and two of them leaving");
  require(rows[4].earned[2]==runs,"letting the tea go and leaving June at the door is a separation");
  require(rows[5].earned[2]==runs,"sitting still, the tea runs dry and they leave: a separation");
  require(rows[1].maxTicks<=kChairMealTicks+1,"a meal lasts two minutes at most");
 }
 // --- The pot. ---
 {
  ChairRun r; r.start(5);
  std::array<WorldWalker,12> w{}; w[0]={kChairEmptyX,kChairEmptyZ};
  require(r.step(w,1u)==ChairEvent::Begin,"the meal begins");
  require(has(chairGoalText(r),"3 of them at the table") && has(chairGoalText(r),"The tea is hot"),"the guide counts them and the tea");
  for(int i=0;i<kChairPotTicks/2-10;i++) require(r.potState==PotState::OnTable && r.step(w,1u)!=ChairEvent::Took,"a full pot is not taken");
  int guard=0; ChairEvent ev=ChairEvent::None;
  while(ev!=ChairEvent::Took && guard++<100) ev=r.step(w,1u);
  require(ev==ChairEvent::Took && r.potCarrier==0 && r.pot>0,"standing at the table while it runs low takes the pot; their cups still have tea");
  require(has(chairGoalText(r),"hot water urn"),"the guide sends you to the urn");
  for(int i=0;i<60;i++) require(r.step(w,1u)!=ChairEvent::Poured,"an empty pot is not poured");
  w[0]={kChairUrnX,kChairUrnZ}; r.step(w,1u);
  guard=0; ev=ChairEvent::None; while(ev!=ChairEvent::Filled && guard++<60) ev=r.step(w,1u);
  require(ev==ChairEvent::Filled && r.potState==PotState::Full && r.armed,"standing at the urn fills it");
  // Walking past the table with it is not pouring.
  { ChairRun y=r; auto u=w; u[0]={kChairTableX-2.f,kChairTableZ+0.4f}; bool poured=false;
    for(int i=0;i<70;i++) { poured=poured || y.step(u,1u)==ChairEvent::Poured; walk(u[0],kChairTableX+2.f,kChairTableZ+0.4f); }
    require(!poured,"walking past the table is not pouring"); }
  w[0]={kChairEmptyX,kChairEmptyZ};
  guard=0; ev=ChairEvent::None; while(ev!=ChairEvent::Poured && guard++<60) ev=r.step(w,1u);
  require(ev==ChairEvent::Poured && r.pot>=kChairPotTicks-1 && r.pours==1 && r.dry==0,"stopping at the table pours a full pot");
  require(has(chairEventText(r,ev),"umbrella"),"the first pour gets the first story");
  // Left dry, one of them goes, then another, and the meal is over.
  ChairRun d; d.start(1); std::array<WorldWalker,12> far{}; far[0]={0.f,3.f};
  guard=0; ev=ChairEvent::None; while(ev!=ChairEvent::FriendLeft && guard++<3000) ev=d.step(far,1u);
  require(ev==ChairEvent::FriendLeft && d.tick==kChairPotTicks+kChairDryTicks && !d.present[2] && d.present[0],"ten seconds dry and Pell goes first");
  require(has(chairEventText(d,ev),"I should go"),"he says so");
  guard=0; ev=ChairEvent::None; while(d.active && guard++<3000) ev=d.step(far,1u);
  require(!d.active && d.leaves==2 && d.earned()==1 && has(chairFinishedText(d),"Tell the cook"),"a second leaves and the table breaks up");
  // A carrier who leaves puts it back; a companion slot never takes it.
  ChairRun t; t.start(2); std::array<WorldWalker,12> q{}; q[0]={kChairEmptyX,kChairEmptyZ};
  for(int i=0;i<kChairPotTicks;i++) t.step(q,1u);
  require(t.potCarrier==0,"the pot is taken");
  t.step(q,0u);
  require(t.potCarrier<0 && t.potState==PotState::OnTable,"a carrier who leaves puts it back on the table");
  ChairRun c; c.start(2); std::array<WorldWalker,12> cw{}; cw[1]={kChairEmptyX,kChairEmptyZ};
  for(int i=0;i<kChairPotTicks;i++) c.step(cw,1u);
  require(c.potCarrier<0,"a companion slot never takes the pot");
 }
 // --- June. ---
 {
  ChairRun r; r.start(9);
  std::array<WorldWalker,12> w{}; w[0]={kChairEmptyX,kChairEmptyZ};
  int guard=0; ChairEvent ev=ChairEvent::None;
  while(ev!=ChairEvent::JuneArrives && guard++<4000) { ev=r.step(w,1u); if(r.pot<kChairPotTicks/2 && r.potState==PotState::OnTable) r.pot=kChairPotTicks; }
  require(ev==ChairEvent::JuneArrives && r.tick-1>=kChairJuneFrom && r.tick-1<=kChairJuneTo,"June comes in during the first minute");
  require(has(chairGoalText(r),"front door") && has(chairEventText(r,ev),"front door"),"the guide and the banner say where");
  // Nobody goes to her, and she leaves.
  { ChairRun x=r; auto u=w; int n=0; ChairEvent e=ChairEvent::None;
    while(e!=ChairEvent::JuneGone && n++<kChairJuneDoorTicks+5) { e=x.step(u,1u); if(x.pot<kChairPotTicks/2) x.pot=kChairPotTicks; }
    require(e==ChairEvent::JuneGone && n==kChairJuneDoorTicks,"left at the door she goes back out"); }
  // Walk to her; she follows, and stops three times.
  w[0]={kChairJuneX+0.5f,kChairJuneZ};
  ev=r.step(w,1u);
  require(ev==ChairEvent::JuneFollows && r.june==JuneState::Following,"walking up to her, she follows");
  // Running ahead loses her: she stops or waits where you left her, and then goes.
  { ChairRun x=r; auto u=w; int n=0; ChairEvent e=ChairEvent::None; bool fell=false;
    while(e!=ChairEvent::JuneGone && n++<kChairJuneAloneTicks+600) {
     e=x.step(u,1u); walk(u[0],kChairEmptyX,kChairEmptyZ); if(x.pot<kChairPotTicks/2) x.pot=kChairPotTicks;
     fell=fell || x.june==JuneState::Waiting || x.june==JuneState::Stopped;
    }
    require(fell && e==ChairEvent::JuneGone && !x.juneSeated(),"walking off at full speed, she falls behind, and left alone she goes"); }
  int stops=0; bool sat=false; guard=0;
  while(r.active && guard++<6000) {
   ev=r.step(w,1u);
   if(r.pot<kChairPotTicks/2) r.pot=kChairPotTicks;
   if(ev==ChairEvent::JuneStops) { ++stops; require(has(chairGoalText(r),"Stand with her"),"the guide says to stand with her"); }
   if(ev==ChairEvent::JuneSits) { sat=true; require(has(chairEventText(r,ev),"still warm"),"she sits to the fourth bowl"); }
   const float dj=std::hypot(w[0].x-r.juneX,w[0].z-r.juneZ);
   if(r.june==JuneState::Stopped) walk(w[0],r.juneX,r.juneZ);
   else if(r.june==JuneState::Following) { if(dj>1.8f) walk(w[0],r.juneX,r.juneZ); else walk(w[0],kChairEmptyX,kChairEmptyZ); }
  }
  require(sat && stops==3 && r.earned()==0 && r.tick-r.seatedAt==kChairSeatedBeat,"she stops three times, sits, and the meal closes a moment later");
  require(has(chairFinishedText(r),"Four of them"),"four at the table");
  // A stop left alone: she goes.
  ChairRun s2; s2.start(9); std::array<WorldWalker,12> v{}; v[0]={kChairEmptyX,kChairEmptyZ};
  guard=0; while(s2.june!=JuneState::AtDoor && guard++<4000) { s2.step(v,1u); s2.pot=kChairPotTicks; }
  v[0]={kChairJuneX+0.5f,kChairJuneZ}; s2.step(v,1u);
  guard=0; while(s2.june!=JuneState::Stopped && guard++<4000) { s2.step(v,1u); s2.pot=kChairPotTicks; const float dj=std::hypot(v[0].x-s2.juneX,v[0].z-s2.juneZ); if(dj>1.8f) walk(v[0],s2.juneX,s2.juneZ); else walk(v[0],kChairEmptyX,kChairEmptyZ); }
  require(s2.june==JuneState::Stopped,"she reaches her first stop");
  v[0]={s2.juneX+3.f,s2.juneZ}; ChairEvent e=ChairEvent::None; int n=0;
  while(e!=ChairEvent::JuneGone && n++<kChairJuneAloneTicks+5) { e=s2.step(v,1u); s2.pot=kChairPotTicks; }
  require(e==ChairEvent::JuneGone && n==kChairJuneAloneTicks,"left standing at a stop, she goes");
 }
 // --- The modal. ---
 {
  QuestLog log; log.discover(19); log.activate(19); ChairModal m;
  const std::array<const char*,3> beats{{"b1","b2","b3"}};
  m.begin(ChairStage::Brief);
  const auto brief=m.text(beats,log);
  require(has(brief,"Sit with them") && has(brief,"Not now") && has(brief,"hot water urn") && has(brief,"June") && has(brief,"b3"),"the brief says where to sit, how the tea works, and about June");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==ChairOutcome::Closed && m.deferredAt==10 && !chairSitting(log),"Not now defers and starts nothing");
  m.begin(ChairStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==ChairOutcome::Started && chairSitting(log) && m.deferredAt==11,"Sit with them starts it and defers the debrief");
  m.begin(ChairStage::Debrief);
  require(has(m.text(beats,log),"fourth chair is empty") && has(m.text(beats,log),"Go and sit with them") && has(m.text(beats,log),"(sit with them first)"),"with no log, the debrief says go and sit");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==ChairOutcome::Open && log.stages[19]==2,"Tell the cook with nothing logged resolves nothing");
  chairRecord(log,-1);
  require(has(m.text(beats,log),"One of them left early"),"a meal that earned nothing says so");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==ChairOutcome::Open,"an empty log resolves nothing");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==ChairOutcome::Started && chairSitting(log) && !chairLogged(log),"Sit with them again clears the old log");
  for(int e=0;e<3;e++) {
   chairRecord(log,e); m.begin(ChairStage::Debrief);
   m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
   require(r==ChairOutcome::Resolved && m.option==e,"each ending the meal earned is the one told");
  }
  chairRecord(log,-1); m.attempts=ChairModal::kMaxAttempts; m.begin(ChairStage::Debrief);
  require(has(m.text(beats,log),"all 3 sittings used") && has(m.text(beats,log),"(the chair stays empty)"),"the rows say the sittings are used up");
  m.step(idle(),1,14,log); r=m.step(confirmOn(),1,14,log);
  require(r==ChairOutcome::Resolved && m.option==ChairModal::kFallback,"with no sittings left, an empty log closes as Ambiguous");
  m.attempts=0;
  m.begin(ChairStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==ChairOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(ChairStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==ChairOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 // --- The whole loop through the Session. ---
 const int clock=branchClock();
 std::printf("  quest 19 branch at counter visit %d\n",clock);
 require(clock>0,"quest 19 reaches its branch");
 struct Scenario { int option; Guest g; const char* ending; };
 const Scenario scenarios[]={{0,Guest{true},"Reconciliation"},{1,Guest{false,false,true},"A separation"},{2,Guest{false},"A romantic revelation"}};
 for(const auto& sc:scenarios) {
  const std::string tag=sc.ending;
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.chair.open() && s.storyQuests.chair.stage==ChairStage::Brief,tag+": the brief opens at the counter");
  require(has(counterText(s),"Sit with them"),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(chairQuestLive(s.quests) && chairSitting(s.quests) && !s.storyQuests.chair.open(),tag+": sitting");
  require(has(counterText(s),"four-top by the counter's west end"),tag+": the counter says where they are");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  s.world.area=AreaId::Market;
  s.world.walkers[0]={-2.f,3.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(!s.fourthChair.active && has(s.explorationGuideText(1),"Sit in the empty chair"),tag+": the guide points at the chair");
  walkTo(s,kChairEmptyX,kChairEmptyZ,400);
  require(s.fourthChair.active,tag+": sitting in the empty chair starts it");
  require(has(s.explorationGoal(),"The Fourth Chair"),tag+": the table owns the guide");
  const auto end=playSession(s,sc.g);
  std::printf("  session %-22s leaves %d, pours %d, June %s, ended at %.0f s\n",sc.ending,end.leaves,end.pours,end.juneSeated()?"seated":"not seated",end.tick/60.0);
  require(chairLogged(s.quests) && chairEarnedOption(s.quests)==sc.option,tag+": the hall's walls and props let a player earn it");
  require(has(s.ambientText,"Tell the cook at the counter"),tag+": the banner sends the party to the counter");
  for(int i=0;i<120;i++) s.step(stickToward(s,kChairEmptyX,kChairEmptyZ),1);
  require(!s.fourthChair.active,tag+": a logged meal does not restart");
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kChairQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.chair.open() && s.storyQuests.chair.stage==ChairStage::Debrief,tag+": the debrief opens");
  press(s,confirmOn());
  require(s.quests.stages[kChairQuest]==3 && s.quests.choices[kChairQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kChairQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!chairQuestLive(s.quests),tag+": the quest is closed once told");
 }
 // Leaving mid-meal (the counter, or the district) keeps no log, and the chair waits.
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kChairQuest);
  chairStart(s.quests); s.story.visits=clock;
  s.world.area=AreaId::Market;
  s.world.walkers[0]={kChairEmptyX,kChairEmptyZ}; for(int i=0;i<kChairSitDwell+5;i++) s.step(idle(),1);
  require(s.fourthChair.active,"mid-meal");
  for(int i=0;i<300;i++) s.step(idle(),1);
  require(s.openCounter(),"the counter opens mid-meal");
  require(!s.fourthChair.active && chairSitting(s.quests) && !chairLogged(s.quests),"opening the counter ends the meal with no log and keeps the chair");
  storySync(s.quests,s.story.visits,StoryTrigger::Counter); drainUntil(s.quests,s.progress,s.story.visits,kChairQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.chair.open() && s.storyQuests.chair.stage==ChairStage::Debrief && has(counterText(s),"fourth chair is empty"),"the counter mid-meal shows the empty log");
  { auto back=idle(); back[0].dodge=true; s.step(back,1); }
  require(!s.storyQuests.chair.open() && !s.counterStoryWaiting(),"Circle backs out of the debrief for this visit");
  require(s.beginExploration(1),"back out");
  s.world.area=AreaId::Market; s.world.walkers[0]={kChairEmptyX+0.8f,kChairEmptyZ}; s.step(idle(),1);
  walkTo(s,kChairEmptyX,kChairEmptyZ,120);
  require(s.fourthChair.active,"sitting back down starts a fresh meal");
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.fourthChair.active && !chairLogged(s.quests),"leaving the Market ends the meal with no log");
  require(has(s.ambientText,"ready"),"the banner says the chair waits");
 }
 std::cout<<"fourth_chair: "<<checks<<" checks passed\n";
 return 0;
}
