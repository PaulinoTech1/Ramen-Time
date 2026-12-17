// The Perfect Pressure (story quest 7) as an event: the tasting panel.
// The brief at the counter starts it; at the engineers' table in the
// middle of the Market the party runs a fifty-second batch, venting the
// cooker on the valve plate to hold its gauge in the band, and may take
// tasting spoons to the five people on their panel around the hall, or to
// Chef Geno. The debrief resolves the ending the batch earned. Pinned
// here: the encoding and save round trip (older bytes read as a fresh
// quest, and the byte is cleared once chosen), the batch in isolation
// with several kinds of player, the rules for the gauge, the spoons and
// the tasting, the modal, and the whole loop through the Session with
// stick input, the way a player would.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/pressure_panel.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
// --- Players. ---
// A cook works the valve with a bit of hysteresis: onto the plate when
// the gauge reaches high, off again once it is down to low. A taster
// also takes spoons out: before each trip it works out how far the gauge
// will climb while it is away, vents first if the trip would not fit, and
// goes to the nearest untasted seat (or to Geno). greedy goes out
// whatever the gauge says; idle never vents.
struct Cook { float high{76.f}; float low{58.f}; int tasters{}; bool geno{}; bool greedy{}; bool idle{}; float margin{6.f}; };
static const float kOffX=kPanelValveX+0.9f, kOffZ=kPanelValveZ; // beside the plate, off it
static void walk(WorldWalker& w,float tx,float tz) {
 const float dx=tx-w.x,dz=tz-w.z,d=std::sqrt(dx*dx+dz*dz);
 if(d<=0.06f) { w.x=tx; w.z=tz; return; }
 w.x+=dx/d*0.06f; w.z+=dz/d*0.06f;
}
struct CookMind { bool venting{}; int goal{-2}; float ventTo{-1.f}; }; // goal: seat index, 5 for Geno, -1 heading back, -2 none
static float tripTicks(int g,float x,float z);
// The farthest seat still waiting while the cook is young and the gauge
// climbs slowly, the nearest once it is late: a player who has done this
// once plans the long walks first.
static int nearestGoal(const PanelRun& r,const Cook& c,float x,float z) {
 if(c.geno) return r.genoTasted?-2:5;
 if(r.tasters>=c.tasters) return -2;
 const bool early=r.cookTick<kPanelCookTicks/2 && !c.greedy;
 int best=-2; float bd=early?-1.f:1e9f;
 for(int k=0;k<5;k++) {
  if(r.tasted[static_cast<std::size_t>(k)]) continue;
  const float d=tripTicks(k,x,z);
  if(early?d>bd:d<bd) { bd=d; best=k; }
 }
 return best;
}
static void goalPos(int g,float& x,float& z) {
 if(g==5) { x=kPanelGenoX+0.7f; z=kPanelGenoZ-0.6f; return; }
 const auto& s=kPanelSeats[static_cast<std::size_t>(g)];
 const float dx=kPanelTableX-s.x,dz=kPanelTableZ-s.z,d=std::hypot(dx,dz);
 x=s.x+dx/d*0.6f; z=s.z+dz/d*0.6f; // the side of the seat facing the table
}
static float tripTicks(int g,float x,float z) {
 float gx=0.f,gz=0.f; goalPos(g,gx,gz);
 const float there=std::hypot(gx-x,gz-z)+std::hypot(kPanelValveX-gx,kPanelValveZ-gz);
 return there/0.06f+static_cast<float>(g==5?kPanelGenoTicks:kPanelTasteTicks)+8.f;
}
static bool cookTarget(const PanelRun& r,const Cook& c,CookMind& m,const WorldWalker& me,int slot,float& tx,float& tz) {
 if(c.idle || r.cooked || r.bursts>=kPanelBurstsToEnd) return false;
 const std::size_t s=static_cast<std::size_t>(slot);
 // Out on a trip: finish it (the spoon is used on arrival), then head back.
 if(m.goal>=0) {
  const bool done=m.goal==5?r.genoTasted:r.tasted[static_cast<std::size_t>(m.goal)];
  if(!done && r.spoon[s]) { goalPos(m.goal,tx,tz); return true; }
  if(!done && !r.spoon[s]) { tx=kPanelTableX; tz=kPanelTableZ; return true; } // fetch a spoon first
  m.goal=-1;
 }
 if(m.goal==-1) { if(std::hypot(me.x-kPanelValveX,me.z-kPanelValveZ)>1.2f) { tx=kPanelValveX; tz=kPanelValveZ; return true; } m.goal=-2; }
 // At the cooker: vent with hysteresis, or set out.
 if(m.venting) { if(r.pressure<=(m.ventTo>0.f?m.ventTo:c.low)) { m.venting=false; m.ventTo=-1.f; } }
 else if(r.pressure>=c.high) m.venting=true;
 const int g=nearestGoal(r,c,me.x,me.z);
 if(g>=0 && (!m.venting || c.greedy)) {
  const float ticks=tripTicks(g,me.x,me.z);
  const float rise=panelRise(r.cookTick+static_cast<int>(ticks));
  const bool fits=r.pressure+rise*ticks<kPanelBurst-c.margin;
  const bool timeLeft=r.cookTick+static_cast<int>(ticks)<kPanelCookTicks;
  if((fits || c.greedy) && timeLeft) {
   if(!r.spoon[s]) { tx=kPanelTableX; tz=kPanelTableZ; return true; }
   m.goal=g; goalPos(g,tx,tz); return true;
  }
  if(!fits && !c.greedy && r.pressure>28.f) { m.venting=true; m.ventTo=26.f; } // vent well down to make room for the trip
 }
 if(m.venting) { tx=kPanelValveX; tz=kPanelValveZ; return true; }
 tx=kOffX; tz=kOffZ; return true;
}
static PanelRun playIsolated(Cook c) {
 PanelRun r; r.start();
 std::array<WorldWalker,12> w{}; w[0]={kOffX,kOffZ}; CookMind m;
 int guard=0;
 while(r.active && guard++<20000) {
  r.step(w,1u);
  float tx=0.f,tz=0.f;
  if(cookTarget(r,c,m,w[0],0,tx,tz)) walk(w[0],tx,tz);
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kPanelQuest]==2 && storyAtBranch(kPanelQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kPanelQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kPanelQuest,"quest 7 is the pending counter branch");
 dismissCounterExtras(s);
}
static std::string counterText(const Session& s) {
 return storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.panel);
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
static PanelRun playSession(Session& s,Cook c) {
 int guard=0; PanelRun last; CookMind m;
 while(s.pressurePanel.active && guard++<20000) {
  last=s.pressurePanel;
  float tx=0.f,tz=0.f;
  const bool go=cookTarget(s.pressurePanel,c,m,s.world.walkers[0],0,tx,tz);
  if(go) s.step(stickToward(s,tx,tz),1);
  else s.step(idle(),1);
 }
 require(!s.pressurePanel.active,"the batch ends on its own");
 return last;
}
int main() {
 require(validPressurePanel(),"the quest 7 encoding fits the marks byte, older bytes read fresh, and the table, valve and panel fit the hall");
 require(validQuestRecords(),"the quest records validate with quest 7 as a chain quest");
 // --- Save and the endings. ---
 {
  QuestLog log; panelRecord(log,0);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(panelLogged(back) && panelEarnedOption(back)==0,"the log survives a save");
  panelRecord(log,2); require(panelEarnedOption(log)==2,"the chef is option 2");
  panelRecord(log,-1); require(panelLogged(log) && panelEarnedOption(log)==-1,"a batch that earned nothing is logged as nothing");
  require(panelEarnedFor(true,4,1.f,true)==2,"Geno's taste outranks the panel");
  require(panelEarnedFor(false,4,0.f,true)==0,"four of the panel is the tasting data");
  require(panelEarnedFor(false,0,0.85f,true)==1,"untasted and in band is the model's ending");
  require(panelEarnedFor(false,0,0.5f,true)==-1 && panelEarnedFor(false,2,1.f,true)==-1,"half a band, or a couple of tasters, is nothing yet");
  require(panelEarnedFor(true,5,1.f,false)==-1,"a batch that never finished earns nothing");
  QuestLog old; old.discover(7); old.activate(7); old.marks[7]=1; // a scrapped-challenge byte, or one from before the batch
  require(panelChainStep(old)==0 && !panelRunning(old) && panelEarnedOption(old)==-1,"an older byte reads as a fresh quest");
 }
 // --- The batch in isolation. ---
 {
  const auto a=playIsolated(Cook{}),b=playIsolated(Cook{});
  require(a.bandTicks==b.bandTicks && a.earned()==b.earned(),"one batch, one result: deterministic");
  struct Row { const char* name; Cook c; int earned{-9}; int tasters{}; int bursts{}; float band{}; int ticks{}; };
  Row rows[]={{"works the valve only",{}},{"works the valve, lazier (82/60)",{82.f,60.f}},{"works the valve, late (88/62)",{88.f,62.f}},
   {"takes the panel 4 spoons",{76.f,58.f,4}},{"takes the panel all 5",{76.f,58.f,5}},{"takes the panel 4, thin margin",{76.f,58.f,4,false,false,false,1.f}},
   {"takes Geno a spoon",{76.f,58.f,0,true}},{"runs the panel, ignores the gauge",{76.f,58.f,5,false,true}},{"never vents",{76.f,58.f,0,false,false,true}}};
  for(auto& row:rows) {
   const auto r=playIsolated(row.c);
   require(!r.active,"every batch ends");
   row.earned=r.earned(); row.tasters=r.tasters; row.bursts=r.bursts; row.band=r.bandShare(); row.ticks=r.tick;
   std::printf("  %-36s earned %2d | tasters %d, Geno %d, bursts %d, band %.2f | %.0f s\n",row.name,row.earned,row.tasters,r.genoTasted?1:0,row.bursts,row.band,row.ticks/60.0);
  }
  require(rows[0].earned==1 && rows[0].bursts==0 && rows[0].band>=kPanelModelShare,"working the valve and nothing else holds the band: the model is the achievement");
  require(rows[1].earned==1,"a lazier hand on the valve still holds it");
  require(rows[2].earned==-1,"venting only once the lid rattles misses the band: nothing to tell");
  require(rows[3].earned==0 && rows[3].bursts==0,"four spoons to the panel, timed against the gauge, is the tasting data");
  require(rows[4].earned==0 && rows[4].tasters>=4 && rows[4].bursts==0,"going for all five still lands four safely");
  require(rows[6].earned==2,"a spoon to Geno is the chef's ending");
  require(rows[7].bursts>=1,"running the panel without watching the gauge blows the seal");
  require(rows[8].earned==-1 && rows[8].bursts==kPanelBurstsToEnd,"never venting blows it twice and they pack up");
  require(rows[8].ticks<kPanelCookTicks,"packing up ends the batch early");
 }
 // --- The rules. ---
 {
  PanelRun r; r.start();
  std::array<WorldWalker,12> w{}; w[0]={kOffX,kOffZ};
  require(r.step(w,1u)==PanelEvent::Begin,"the batch begins");
  require(has(panelGoalText(r),"gauge 40") && has(panelGoalText(r),"Stand on the valve plate"),"the guide reads the gauge");
  require(!r.spoon[0],"standing beside the plate is not at the cooker");
  // The gauge climbs, the valve vents.
  for(int i=0;i<200;i++) r.step(w,1u);
  const float up=r.pressure; require(up>kPanelStartPressure+8.f,"the gauge climbs on its own");
  w[0]={kPanelValveX,kPanelValveZ}; r.step(w,1u);
  require(r.ventOpen && r.pressure<up && r.spoon[0],"standing on the plate vents it, and the cooker is close enough to pick up a spoon");
  for(int i=0;i<200;i++) r.step(w,1u);
  require(r.pressure<=20.5f,"venting bottoms out instead of going negative");
  require(has(panelGoalText(r),"Venting") && has(panelGoalText(r),"You have a tasting spoon"),"the guide says so");
  // Tasting: stand with a seat until they taste; once each.
  const auto& seat=kPanelSeats[0];
  w[0]={seat.x-0.5f,seat.z}; int n=0; PanelEvent ev=PanelEvent::None;
  while(ev!=PanelEvent::Tasted && n++<kPanelTasteTicks+5) ev=r.step(w,1u);
  require(ev==PanelEvent::Tasted && n==kPanelTasteTicks && r.tasters==1 && r.tasted[0] && !r.spoon[0],"standing with Wen while she tastes uses the spoon");
  require(has(panelEventText(r,ev),"97"),"her number is not the model's");
  for(int i=0;i<200;i++) require(r.step(w,1u)!=PanelEvent::Tasted,"without a spoon nobody tastes");
  // Walking past a seat is not a taste.
  { PanelRun x=r; auto u=w; x.spoon[0]=true; const auto& t=kPanelSeats[1]; u[0]={t.x-1.2f,t.z+0.3f}; bool tasted=false;
    for(int i=0;i<60;i++) { tasted=tasted || x.step(u,1u)==PanelEvent::Tasted; walk(u[0],t.x+1.2f,t.z+0.3f); }
    require(!tasted,"walking past a seat is not a taste"); }
  // Geno takes longer.
  { PanelRun x=r; auto u=w; x.spoon[0]=true; u[0]={kPanelGenoX+0.6f,kPanelGenoZ}; int m=0; PanelEvent e=PanelEvent::None;
    while(e!=PanelEvent::GenoTasted && m++<kPanelGenoTicks+5) e=x.step(u,1u);
    require(e==PanelEvent::GenoTasted && m==kPanelGenoTicks && x.genoTasted,"Geno tastes it, after a long moment");
    require(has(panelEventText(x,e),"turns the heat down"),"and turns their heat down"); }
  // A warning, then a burst, then the batch over.
  PanelRun b; b.start(); std::array<WorldWalker,12> far{}; far[0]={4.f,6.f};
  bool warned=false; ev=PanelEvent::None; n=0;
  while(ev!=PanelEvent::Burst && n++<3000) { ev=b.step(far,1u); warned=warned || ev==PanelEvent::Warning; }
  require(warned && ev==PanelEvent::Burst && b.bursts==1 && b.cookTick==0 && b.pressure==kPanelStartPressure && b.tasters==0,"past 90 the lid rattles; at 100 the seal blows and the batch starts over");
  require(has(panelEventText(b,ev),"scrap"),"the batch is scrap");
  n=0; while(ev!=PanelEvent::PackedUp && n++<3000) ev=b.step(far,1u);
  require(ev==PanelEvent::PackedUp,"a second burst and they pack up");
  n=0; while(b.active && n++<200) ev=b.step(far,1u);
  require(!b.active && ev==PanelEvent::Finished && b.earned()==-1 && has(panelFinishedText(b),"packed up"),"the batch ends with nothing earned");
  // Companions and absent slots neither vent nor taste.
  PanelRun c; c.start(); std::array<WorldWalker,12> cw{}; cw[1]={kPanelValveX,kPanelValveZ};
  for(int i=0;i<60;i++) c.step(cw,1u);
  require(!c.ventOpen && !c.spoon[1],"a companion slot does not work the valve");
  // Two players: one vents, the other carries spoons.
  PanelRun two; two.start(); std::array<WorldWalker,12> tw{}; tw[0]={kPanelValveX,kPanelValveZ}; tw[1]={kOffX,kOffZ};
  Cook runner{999.f,40.f,5,false,true}; CookMind m1; int guard=0;
  while(two.active && guard++<20000) {
   two.step(tw,3u);
   // slot 0 vents whenever the gauge is above the middle of the band
   if(two.pressure>68.f) walk(tw[0],kPanelValveX,kPanelValveZ); else walk(tw[0],kPanelValveX,kPanelValveZ+0.8f);
   float tx=0.f,tz=0.f; if(cookTarget(two,runner,m1,tw[1],1,tx,tz)) walk(tw[1],tx,tz);
  }
  require(two.tasters==5 && two.bursts==0 && two.earned()==0,"with a second player on the valve, the other gets the whole panel");
 }
 // --- The modal. ---
 {
  QuestLog log; log.discover(7); log.activate(7); PanelModal m;
  const std::array<const char*,3> beats{{"b1","b2","b3"}};
  m.begin(PanelStage::Brief);
  const auto brief=m.text(beats,log);
  require(has(brief,"Run a batch") && has(brief,"Not now") && has(brief,"55 and 80") && has(brief,"Geno") && has(brief,"b3"),"the brief says what to hold the gauge at and who might taste it");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==PanelOutcome::Closed && m.deferredAt==10 && !panelRunning(log),"Not now defers and starts nothing");
  m.begin(PanelStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==PanelOutcome::Started && panelRunning(log) && m.deferredAt==11,"Run a batch starts it and defers the debrief");
  m.begin(PanelStage::Debrief);
  require(has(m.text(beats,log),"No batch has run") && has(m.text(beats,log),"Go and run a batch") && has(m.text(beats,log),"(run a batch first)"),"with no log, the debrief says go and run one");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==PanelOutcome::Open && log.stages[7]==2,"Tell the cook with nothing logged resolves nothing");
  panelRecord(log,-1);
  require(has(m.text(beats,log),"proved nothing"),"a batch that earned nothing says so");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==PanelOutcome::Open,"an empty log resolves nothing");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==PanelOutcome::Started && panelRunning(log) && !panelLogged(log),"Run another batch clears the old log");
  for(int e=0;e<3;e++) {
   panelRecord(log,e); m.begin(PanelStage::Debrief);
   m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
   require(r==PanelOutcome::Resolved && m.option==e,"each ending the batch earned is the one told");
  }
  panelRecord(log,-1); m.attempts=PanelModal::kMaxAttempts; m.begin(PanelStage::Debrief);
  require(has(m.text(beats,log),"all 3 batches used") && has(m.text(beats,log),"(they frame the spreadsheet)"),"the rows say the batches are used up");
  m.step(idle(),1,14,log); r=m.step(confirmOn(),1,14,log);
  require(r==PanelOutcome::Resolved && m.option==PanelModal::kFallback,"with no batches left, an empty log closes as the model's ending");
  m.attempts=0;
  m.begin(PanelStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==PanelOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(PanelStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==PanelOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 // --- The whole loop through the Session. ---
 const int clock=branchClock();
 std::printf("  quest 7 branch at counter visit %d\n",clock);
 require(clock>0,"quest 7 reaches its branch");
 struct Scenario { int option; Cook c; const char* ending; };
 const Scenario scenarios[]={{0,Cook{76.f,58.f,4},"Add tasting data to the objective"},{1,Cook{},"Tell them the model is the achievement"},{2,Cook{76.f,58.f,0,true},"Ask a chef to taste it"}};
 for(const auto& sc:scenarios) {
  const std::string tag=sc.ending;
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.panel.open() && s.storyQuests.panel.stage==PanelStage::Brief,tag+": the brief opens at the counter");
  require(has(counterText(s),"Run a batch"),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(panelQuestLive(s.quests) && panelRunning(s.quests) && !s.storyQuests.panel.open(),tag+": running");
  require(has(counterText(s),"middle of the Market"),tag+": the counter says where the cooker is");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  s.world.area=AreaId::Market;
  s.world.walkers[0]={2.f,6.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(!s.pressurePanel.active && has(s.explorationGuideText(1),"Stand at their table"),tag+": the guide points at the table");
  walkTo(s,kOffX-0.3f,kOffZ-0.4f,400);
  require(s.pressurePanel.active,tag+": standing at their table starts it");
  require(has(s.explorationGoal(),"The Perfect Pressure"),tag+": the batch owns the guide");
  const auto end=playSession(s,sc.c);
  std::printf("  session %-40s tasters %d, Geno %d, bursts %d, band %.2f\n",sc.ending,end.tasters,end.genoTasted?1:0,end.bursts,end.bandShare());
  require(panelLogged(s.quests) && panelEarnedOption(s.quests)==sc.option,tag+": the hall's walls and props let a player earn it");
  require(has(s.ambientText,"Tell the cook at the counter"),tag+": the banner sends the party to the counter");
  for(int i=0;i<120;i++) s.step(stickToward(s,kPanelTableX,kPanelTableZ),1);
  require(!s.pressurePanel.active,tag+": a logged batch does not restart");
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kPanelQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.panel.open() && s.storyQuests.panel.stage==PanelStage::Debrief,tag+": the debrief opens");
  press(s,confirmOn());
  require(s.quests.stages[kPanelQuest]==3 && s.quests.choices[kPanelQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kPanelQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!panelQuestLive(s.quests) && s.quests.marks[kPanelQuest]==0,tag+": the quest is closed once told, and its byte is clear for the cooker challenge");
  s.step(idle(),1);
  require(s.challenge.open && s.pressureChallengePending,tag+": the cooker-tuning challenge opens after the choice, as before");
 }
 // Leaving mid-batch (the counter, or the district) keeps no log, and the cooker waits.
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kPanelQuest);
  panelStart(s.quests); s.story.visits=clock;
  s.world.area=AreaId::Market;
  s.world.walkers[0]={kPanelTableX+0.3f,kPanelTableZ}; for(int i=0;i<kPanelStartDwell+5;i++) s.step(idle(),1);
  require(s.pressurePanel.active,"mid-batch");
  for(int i=0;i<300;i++) s.step(idle(),1);
  require(s.openCounter(),"the counter opens mid-batch");
  require(!s.pressurePanel.active && panelRunning(s.quests) && !panelLogged(s.quests),"opening the counter ends the batch with no log and keeps the cooker waiting");
  storySync(s.quests,s.story.visits,StoryTrigger::Counter); drainUntil(s.quests,s.progress,s.story.visits,kPanelQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.panel.open() && s.storyQuests.panel.stage==PanelStage::Debrief && has(counterText(s),"No batch has run"),"the counter mid-batch shows the empty log");
  { auto back=idle(); back[0].dodge=true; s.step(back,1); }
  require(!s.storyQuests.panel.open() && !s.counterStoryWaiting(),"Circle backs out of the debrief for this visit");
  require(s.beginExploration(1),"back out");
  s.world.area=AreaId::Market; s.world.walkers[0]={kPanelTableX+1.6f,kPanelTableZ}; s.step(idle(),1);
  walkTo(s,kPanelTableX+0.3f,kPanelTableZ,140);
  require(s.pressurePanel.active,"stepping back to the table starts a fresh batch");
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.pressurePanel.active && !panelLogged(s.quests),"leaving the Market ends the batch with no log");
  require(has(s.ambientText,"ready"),"the banner says the cooker waits");
 }
 std::cout<<"pressure_panel: "<<checks<<" checks passed\n";
 return 0;
}
