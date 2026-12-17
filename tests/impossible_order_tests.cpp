// The Impossible Ramen Order (story quest 16) as an event: the tasting
// run. The brief at the counter starts it; at his two-top in the
// Market's north half he reads a list of six requirements, all about how
// hot the bowl is when it reaches him, and the party carries his bowl
// between the heat lamp at the pass and the ice chest in the corner.
// Three requirements contradict themselves and have a literal reading
// that can be met on the floor. The debrief resolves the ending the run
// earned. Pinned here: the encoding and save round trip (older bytes
// read as a fresh quest), the run in isolation with several kinds of
// player, the rules for carrying and judging, the modal, and the whole
// loop through the Session with stick input, the way a player would.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/impossible_order.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
// --- Players. ---
// A taster reads each requirement for think ticks, then works the bowl:
// for a temperature it heats or cools until the bowl will arrive in the
// band (predicting the room's pull on the walk back), and for a
// contradiction it does the literal reading: the lamp and the ice in
// turn, and for "exactly as it is now" a last trim to the starting
// temperature. saneOnly waits out the contradictions; naive just walks
// out and back.
struct Taster { int think{90}; bool saneOnly{}; bool naive{}; bool sits{}; };
static void walk(WorldWalker& w,float tx,float tz) {
 const float dx=tx-w.x,dz=tz-w.z,d=std::sqrt(dx*dx+dz*dz);
 if(d<=0.06f) { w.x=tx; w.z=tz; return; }
 w.x+=dx/d*0.06f; w.z+=dz/d*0.06f;
}
static float predictArrival(float t,float x,float z) {
 const float ticks=std::max(0.f,orderTableDistance(x,z)-kOrderServeRadius+0.05f)/0.06f;
 return kOrderRoom+(t-kOrderRoom)*std::pow(1.f-kOrderDrift,ticks);
}
static const float kServeX=kOrderTableX, kServeZ=kOrderTableZ+0.8f; // the stool side of his table
// Where to go to bring the bowl in at about want degrees.
static bool aimFor(const OrderRun& r,const WorldWalker& me,float want,float tol,float& tx,float& tz) {
 if(!r.armed) { // step away first so the arrival counts
  if(want>=kOrderRoom) { tx=kOrderLampX; tz=kOrderLampZ; } else { tx=kOrderIceX; tz=kOrderIceZ; }
  return true;
 }
 const float pred=predictArrival(r.temp,me.x,me.z);
 if(std::abs(pred-want)<=tol) { tx=kServeX; tz=kServeZ; return true; }
 if(pred<want) {
  if(want>kOrderRoom-tol) { tx=kOrderLampX; tz=kOrderLampZ; return true; }
  if(orderAtIce(me.x,me.z)) { tx=kOrderIceX-kOrderIceRadius-0.3f; tz=kOrderIceZ-0.6f; return true; } // step out and let the room warm it
  return false;
 }
 if(want<kOrderRoom+tol) { tx=kOrderIceX; tz=kOrderIceZ; return true; }
 if(orderAtLamp(me.x,me.z)) { tx=kOrderLampX+kOrderLampRadius+0.3f; tz=kOrderLampZ+0.5f; return true; } // step out and let it cool
 return false;
}
static bool tasteTarget(const OrderRun& r,const Taster& f,const WorldWalker& me,int slot,float& tx,float& tz) {
 if(f.sits) return false;
 if(r.carrier!=slot) { if(r.carrier<0) { tx=kOrderTableX; tz=kOrderTableZ+0.6f; return true; } return false; }
 if(!r.reading() || r.reqTicks<f.think) { tx=kServeX+0.6f; tz=kServeZ+0.9f; return true; } // wait near, but out of serving reach
 const OrderReq q=r.current();
 const bool odd=static_cast<int>(q)>=kOrderSane;
 if(f.naive) { if(!r.armed) { tx=kServeX; tz=kServeZ+2.0f; } else { tx=kServeX; tz=kServeZ; } return true; }
 if(odd && f.saneOnly) { tx=kServeX+0.6f; tz=kServeZ+0.9f; return true; }
 switch(q) {
  case OrderReq::Fog: return aimFor(r,me,(kOrderFogLo+kOrderFogHi)/2.f,5.f,tx,tz);
  case OrderReq::Warm: return aimFor(r,me,(kOrderWarmLo+kOrderWarmHi)/2.f,4.f,tx,tz);
  case OrderReq::Cool: return aimFor(r,me,(kOrderCoolLo+kOrderCoolHi)/2.f,5.f,tx,tz);
  case OrderReq::ScaldFrozen:
   if(r.trip.hi<kOrderScald+3.f) { tx=kOrderLampX; tz=kOrderLampZ; return true; }
   if(r.trip.lo>kOrderFrozen-4.f) { tx=kOrderIceX; tz=kOrderIceZ; return true; }
   tx=kServeX; tz=kServeZ; return true;
  case OrderReq::HotterColder:
   if(r.trip.hi<orderHotterGoal(r.trip.start)+2.f) { tx=kOrderLampX; tz=kOrderLampZ; return true; }
   if(r.trip.lo>orderColderGoal(r.trip.start)-2.f) { tx=kOrderIceX; tz=kOrderIceZ; return true; }
   tx=kServeX; tz=kServeZ; return true;
  case OrderReq::SameDifferent:
   if(!r.trip.lamp) { tx=kOrderLampX; tz=kOrderLampZ; return true; }
   if(!r.trip.ice) { tx=kOrderIceX; tz=kOrderIceZ; return true; }
   return aimFor(r,me,r.trip.start,1.5f,tx,tz);
 }
 return false;
}
static OrderRun playIsolated(int attempt,Taster f) {
 OrderRun r; r.start(attempt);
 std::array<WorldWalker,12> w{}; w[0]={kOrderStoolX,kOrderStoolZ};
 int guard=0;
 while(r.active && guard++<60000) {
  r.step(w,1u);
  float tx=0.f,tz=0.f;
  if(tasteTarget(r,f,w[0],0,tx,tz)) walk(w[0],tx,tz);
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kOrderQuest]==2 && storyAtBranch(kOrderQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kOrderQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kOrderQuest,"quest 16 is the pending counter branch");
 dismissCounterExtras(s);
}
static std::string counterText(const Session& s) {
 return storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.order);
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
static OrderRun playSession(Session& s,Taster f) {
 int guard=0; OrderRun last;
 while(s.tastingRun.active && guard++<60000) {
  last=s.tastingRun;
  float tx=0.f,tz=0.f;
  if(tasteTarget(s.tastingRun,f,s.world.walkers[0],0,tx,tz)) s.step(stickToward(s,tx,tz),1);
  else s.step(idle(),1);
 }
 require(!s.tastingRun.active,"the run ends on its own");
 return last;
}
int main() {
 require(validImpossibleOrder(),"the quest 16 encoding fits the marks byte, older bytes read fresh, and the table, lamp and ice fit the hall");
 require(validQuestRecords(),"the quest records validate with quest 16 as a chain quest");
 // --- Save. ---
 {
  QuestLog log; orderRecord(log,1,3);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(orderLogged(back) && orderSaneMet(back)==1 && orderOddMet(back)==3 && orderEarnedOption(back)==1,"the log survives a save");
  orderRecord(log,3,1);
  require(orderSaneMet(log)==3 && orderOddMet(log)==1 && orderEarnedOption(log)==0,"most of the sane list is a practical compromise");
  orderRecord(log,3,2);
  require(orderEarnedOption(log)==1,"two of the impossible ones outrank the sane ones");
  orderRecord(log,1,1);
  require(orderEarnedOption(log)==-1,"one of each is not enough to tell");
  QuestLog old; old.discover(16); old.activate(16); old.marks[16]=2; // a byte from before the run
  require(orderChainStep(old)==0 && !orderSitting(old) && orderEarnedOption(old)==-1,"an older byte reads as a fresh quest");
 }
 // --- The literal readings. ---
 {
  OrderTrip t{50.f,4.f,96.f,true,true};
  require(orderMeets(OrderReq::ScaldFrozen,30.f,t),"lamp then ice: scalding and frozen");
  require(!orderMeets(OrderReq::ScaldFrozen,30.f,OrderTrip{50.f,40.f,96.f,true,false}),"only the lamp is not both");
  require(orderMeets(OrderReq::HotterColder,30.f,t),"hotter and colder than it started");
  require(orderMeets(OrderReq::HotterColder,90.f,OrderTrip{90.f,64.f,97.f,true,false}),"from a hot start, hotter still and well colder counts");
  require(orderMeets(OrderReq::SameDifferent,51.f,t) && !orderMeets(OrderReq::SameDifferent,58.f,t),"exactly as it was, within a few degrees");
  require(!orderMeets(OrderReq::SameDifferent,50.f,OrderTrip{50.f,50.f,50.f,false,false}),"a bowl that went nowhere is not different");
  require(orderMeets(OrderReq::Fog,88.f,t) && !orderMeets(OrderReq::Fog,70.f,t) && orderMeets(OrderReq::Warm,62.f,t) && orderMeets(OrderReq::Cool,30.f,t),"the sane bands");
  require(has(orderMissLine(OrderReq::Warm,80.f,t),"Not hot") && has(orderMissLine(OrderReq::Cool,60.f,t),"train"),"a miss says which way to go");
 }
 // --- The run in isolation. ---
 {
  const auto a=playIsolated(7,Taster{}),b=playIsolated(7,Taster{});
  require(a.saneMet==b.saneMet && a.oddMet==b.oddMet && a.order==b.order,"one run is one order of requirements: deterministic");
  bool differs=false;
  for(int k=0;k<8 && !differs;k++) { OrderRun x; x.start(100+k); OrderRun y; y.start(7); differs=x.order!=y.order; }
  require(differs,"another sitting reads the list in another order");
  const int runs=300;
  struct Row { const char* name; Taster f; int earned[3]{}; int sane{}; int odd{}; int maxTicks{}; };
  Row rows[]={{"reads 1.5 s, works every line",{90}},{"reads 5 s",{300}},{"reads 10 s",{600}},{"reads 15 s",{900}},
   {"sane lines only, reads 1.5 s",{90,true}},{"sane lines only, reads 10 s",{600,true}},
   {"walks out and straight back",{90,false,true}},{"sits on the stool",{0,false,false,true}}};
  for(auto& row:rows) {
   for(int k=0;k<runs;k++) {
    const auto r=playIsolated(k,row.f);
    require(!r.active && r.nextReq==kOrderReqs,"every run goes through all six requirements");
    row.earned[orderEarnedOptionFor(true,r.saneMet,r.oddMet)+1]++; row.sane+=r.saneMet; row.odd+=r.oddMet;
    row.maxTicks=std::max(row.maxTicks,r.tick);
   }
   std::printf("  %-32s sane %.2f, impossible %.2f | none %d, compromise %d, absurd %d | longest %.0f s\n",row.name,1.0*row.sane/runs,1.0*row.odd/runs,row.earned[0],row.earned[1],row.earned[2],row.maxTicks/60.0);
  }
  require(rows[0].earned[2]==runs && rows[0].sane==3*runs && rows[0].odd*10>=runs*27,"a player who works every line meets the sane list and nearly all the impossible one: Absurd perfection");
  require(rows[1].earned[2]==runs,"five seconds to read still meets it");
  require(rows[2].earned[2]*10>=runs*9,"ten seconds to read still meets two impossible lines nine times in ten");
  require(rows[4].earned[1]==runs && rows[4].odd==0,"meeting only the sane lines is A practical compromise");
  require(rows[5].earned[1]==runs,"a slow reader who keeps to the sane lines still gets the compromise");
  require(rows[6].earned[0]*10>=runs*9,"walking out and back without the lamp or the ice earns nothing nine times in ten");
  require(rows[7].earned[0]==runs && rows[7].sane==0 && rows[7].odd==0,"sitting still meets nothing");
  require(rows[0].maxTicks<60*150,"a run where you keep up lasts under two and a half minutes");
 }
 // --- The rules: taking the bowl, the lamp and the ice, arrivals, crossing off. ---
 {
  OrderRun r; r.start(5);
  std::array<WorldWalker,12> w{}; w[0]={kOrderStoolX,kOrderStoolZ};
  require(r.step(w,1u)==OrderEvent::Begin && r.carrier==0,"he begins, and the bowl is in your hands from the stool");
  require(has(orderGoalText(r),"unfolds the list") && has(orderGoalText(r),"50 degrees"),"the guide shows the bowl's temperature");
  int guard=0; OrderEvent ev=OrderEvent::None;
  while(ev!=OrderEvent::Read && guard++<400) ev=r.step(w,1u);
  require(ev==OrderEvent::Read && r.reading() && has(orderGoalText(r),"requirement 1 of 6"),"after a moment he reads the first line");
  // Standing at his table judges nothing: every judging is an arrival.
  for(int i=0;i<60;i++) require(r.step(w,1u)!=OrderEvent::Missed,"standing at his table is not an arrival");
  // The lamp heats, the ice cools, the room pulls back.
  w[0]={kOrderLampX,kOrderLampZ}; for(int i=0;i<60;i++) r.step(w,1u);
  require(r.temp>=80.f && r.trip.lamp && !r.trip.ice,"under the lamp the bowl heats");
  w[0]={kOrderIceX,kOrderIceZ}; for(int i=0;i<200;i++) r.step(w,1u);
  require(r.temp<=5.f && r.trip.ice,"in the ice it cools");
  const float cold=r.temp; w[0]={0.f,2.f}; for(int i=0;i<120;i++) r.step(w,1u);
  require(r.temp>cold && r.temp<kOrderRoom,"in the room it drifts back toward the middle");
  // A miss gives a reason and the line stays open; the trip starts again.
  OrderRun x=r; std::array<WorldWalker,12> v=w;
  const OrderReq q=x.current();
  { // walking straight past his table is not serving
   OrderRun y=x; std::array<WorldWalker,12> u=v; u[0]={kOrderTableX-2.f,kOrderTableZ+0.6f};
   bool judged=false;
   for(int i=0;i<80;i++) { const auto e=y.step(u,1u); judged=judged || e==OrderEvent::Met || e==OrderEvent::Missed; walk(u[0],kOrderTableX+2.f,kOrderTableZ+0.6f); }
   require(!judged && y.armed,"walking past his table is not serving");
  }
  v[0]={kServeX,kServeZ};
  ev=OrderEvent::None; int n=0;
  while(ev!=OrderEvent::Met && ev!=OrderEvent::Missed && n++<kOrderServeDwell+5) ev=x.step(v,1u);
  require((ev==OrderEvent::Met || ev==OrderEvent::Missed) && n==kOrderServeDwell+1,"stopping at his table with it is judged after a beat");
  if(ev==OrderEvent::Missed) require(x.reading() && x.current()==q && !x.lastLine.empty() && !x.trip.lamp,"a miss says why, keeps the line open, and the trip starts over");
  // Crossing off.
  guard=0; ev=OrderEvent::None; w[0]={0.f,2.f};
  while(ev!=OrderEvent::CrossedOff && guard++<3000) ev=r.step(w,1u);
  require(ev==OrderEvent::CrossedOff && r.results[0]==-1,"after thirty seconds he crosses the line off");
  require(has(orderEventText(r,ev),"Next"),"crossing off is his pleasure, not a failure");
  // A carrier who leaves puts the bowl down; the next player at the table takes it up.
  OrderRun t; t.start(2);
  std::array<WorldWalker,12> q2{}; q2[0]={kOrderStoolX,kOrderStoolZ}; q2[1]={0.f,3.f};
  t.step(q2,3u);
  require(t.carrier==0,"the first player at the table has the bowl");
  t.step(q2,2u);
  require(t.carrier<0,"a carrier who leaves puts it down on his table");
  q2[1]={kOrderStoolX,kOrderStoolZ}; t.step(q2,2u);
  require(t.carrier==1 && !t.armed,"the next player at his table takes it up");
  // A companion slot never carries.
  OrderRun c; c.start(2); std::array<WorldWalker,12> cw{}; cw[1]={kOrderStoolX,kOrderStoolZ};
  for(int i=0;i<60;i++) c.step(cw,1u);
  require(c.carrier<0,"a companion slot never takes the bowl");
  // Two players: one works the lines, the other stands by.
  OrderRun two; two.start(11);
  std::array<WorldWalker,12> tw{}; tw[0]={kOrderStoolX,kOrderStoolZ}; tw[1]={kOrderStoolX+0.3f,kOrderStoolZ};
  Taster works{90};
  guard=0;
  while(two.active && guard++<60000) {
   two.step(tw,3u);
   float tx=0.f,tz=0.f;
   if(tasteTarget(two,works,tw[0],0,tx,tz)) walk(tw[0],tx,tz);
  }
  require(two.saneMet==3 && two.oddMet==3,"with a second player standing by, the one carrying meets the whole list");
 }
 // --- The modal. ---
 {
  QuestLog log; log.discover(16); log.activate(16); OrderModal m;
  const std::array<const char*,2> beats{{"b1","b2"}};
  m.begin(OrderStage::Brief);
  const auto brief=m.text(beats,log);
  require(has(brief,"Sit with him") && has(brief,"Not now") && has(brief,"heat lamp") && has(brief,"ice chest") && has(brief,"b2"),"the brief says where to go and how the bowl heats and cools");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==OrderOutcome::Closed && m.deferredAt==10 && !orderSitting(log),"Not now defers and starts nothing");
  m.begin(OrderStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==OrderOutcome::Started && orderSitting(log) && m.deferredAt==11,"Sit with him starts it and defers the debrief");
  m.begin(OrderStage::Debrief);
  require(has(m.text(beats,log),"still at the two-top") && has(m.text(beats,log),"Go and sit with him") && has(m.text(beats,log),"(meet more of the list first)"),"with no log, the debrief says go and sit");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==OrderOutcome::Open && log.stages[16]==2,"Tell the cook with nothing met resolves nothing");
  orderRecord(log,1,1);
  require(has(m.text(beats,log),"1 of the sane requirements met, 1 of the impossible ones"),"a thin log says so");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==OrderOutcome::Open,"a thin log resolves nothing");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==OrderOutcome::Started && orderSitting(log) && !orderLogged(log),"Sit with him again clears the old log");
  orderRecord(log,3,0); m.begin(OrderStage::Debrief);
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==OrderOutcome::Resolved && m.option==0,"the sane lines earn A practical compromise");
  orderRecord(log,2,2); m.begin(OrderStage::Debrief);
  require(has(m.text(beats,log),"literally"),"the debrief says the impossible ones were met literally");
  m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==OrderOutcome::Resolved && m.option==1,"two impossible lines earn Absurd perfection");
  orderRecord(log,1,0); m.attempts=OrderModal::kMaxAttempts; m.begin(OrderStage::Debrief);
  require(has(m.text(beats,log),"all 3 sittings used") && has(m.text(beats,log),"(the philosopher has thoughts)"),"the rows say the sittings are used up");
  m.step(idle(),1,14,log); r=m.step(confirmOn(),1,14,log);
  require(r==OrderOutcome::Resolved && m.option==2,"with no sittings left, a thin log closes as A philosophical disaster");
  m.attempts=0;
  m.begin(OrderStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==OrderOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(OrderStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==OrderOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 // --- The whole loop through the Session. ---
 const int clock=branchClock();
 std::printf("  quest 16 branch at counter visit %d\n",clock);
 require(clock>0,"quest 16 reaches its branch");
 struct Scenario { int option; bool saneOnly; const char* ending; };
 const Scenario scenarios[]={{0,true,"A practical compromise"},{1,false,"Absurd perfection"}};
 for(const auto& sc:scenarios) {
  const std::string tag=sc.ending;
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.order.open() && s.storyQuests.order.stage==OrderStage::Brief,tag+": the brief opens at the counter");
  require(has(counterText(s),"Sit with him"),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(orderQuestLive(s.quests) && orderSitting(s.quests) && !s.storyQuests.order.open(),tag+": sitting");
  require(has(counterText(s),"two-top in the middle of the Market's north half"),tag+": the counter says where he is");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  s.world.area=AreaId::Market;
  s.world.walkers[0]={-2.f,3.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(!s.tastingRun.active && has(s.explorationGuideText(1),"stool across from him"),tag+": the guide points at the stool");
  walkTo(s,kOrderStoolX,kOrderStoolZ,300);
  require(s.tastingRun.active,tag+": sitting on the stool starts it");
  require(has(s.explorationGoal(),"The Impossible Order"),tag+": his list owns the guide");
  Taster f; f.think=90; f.saneOnly=sc.saneOnly;
  const auto end=playSession(s,f);
  std::printf("  session %-24s sane %d, impossible %d\n",sc.ending,orderSaneMet(s.quests),orderOddMet(s.quests));
  require(orderLogged(s.quests) && orderSaneMet(s.quests)==3,tag+": the hall's walls and props let a player meet every sane line");
  require(orderOddMet(s.quests)==(sc.saneOnly?0:3),tag+": the impossible lines are met only by a player who tries them");
  (void)end;
  require(has(s.ambientText,"Tell the cook at the counter"),tag+": the banner sends the party to the counter");
  for(int i=0;i<120;i++) s.step(stickToward(s,kOrderStoolX,kOrderStoolZ),1);
  require(!s.tastingRun.active,tag+": a logged run does not restart");
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kOrderQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.order.open() && s.storyQuests.order.stage==OrderStage::Debrief,tag+": the debrief opens");
  require(has(counterText(s),"3 of the sane requirements met"),tag+": the debrief reads the log");
  press(s,confirmOn());
  require(s.quests.stages[kOrderQuest]==3 && s.quests.choices[kOrderQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kOrderQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!orderQuestLive(s.quests),tag+": the quest is closed once told");
 }
 // Leaving mid-run (the counter, or the district) keeps no log, and he waits.
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kOrderQuest);
  orderStart(s.quests); s.story.visits=clock;
  s.world.area=AreaId::Market;
  s.world.walkers[0]={kOrderStoolX,kOrderStoolZ}; for(int i=0;i<kOrderStoolDwell+5;i++) s.step(idle(),1);
  require(s.tastingRun.active,"mid-run");
  for(int i=0;i<300;i++) s.step(idle(),1);
  require(s.openCounter(),"the counter opens mid-run");
  require(!s.tastingRun.active && orderSitting(s.quests) && !orderLogged(s.quests),"opening the counter ends the run with no log and keeps him waiting");
  storySync(s.quests,s.story.visits,StoryTrigger::Counter); drainUntil(s.quests,s.progress,s.story.visits,kOrderQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.order.open() && s.storyQuests.order.stage==OrderStage::Debrief && has(counterText(s),"still at the two-top"),"the counter mid-run shows the empty log");
  { auto back=idle(); back[0].dodge=true; s.step(back,1); }
  require(!s.storyQuests.order.open() && !s.counterStoryWaiting(),"Circle backs out of the debrief for this visit");
  require(s.beginExploration(1),"back out");
  s.world.area=AreaId::Market; s.world.walkers[0]={kOrderStoolX,kOrderStoolZ+0.8f}; s.step(idle(),1);
  walkTo(s,kOrderStoolX,kOrderStoolZ,120);
  require(s.tastingRun.active,"sitting back down starts a fresh run");
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.tastingRun.active && !orderLogged(s.quests),"leaving the Market ends the run with no log");
  require(has(s.ambientText,"ready"),"the banner says he waits");
 }
 std::cout<<"impossible_order: "<<checks<<" checks passed\n";
 return 0;
}
