// Noodles in the Storm (story quest 17): the storm ride. The brief at
// the counter hands the player three bowls; the player rides them to
// three doorways before the shared clock empties, and the ride decides
// the ending. Pinned here:
//  - the chain encoding fits the marks byte (branch 3, result 12);
//  - every doorway is clear of props, water, boss triggers, shops and
//    gates, and a walking player reaches it;
//  - the planner only picks visited districts reachable without a
//    guarded gate, nearest first, and fills the rest in the Market;
//  - the ride's clock, deliveries, rally and outcomes;
//  - the brief and debrief modal (Not now defers, the ending is the
//    earned option, never a free pick);
//  - the Session end to end: a scripted player on a scooter finishes
//    every planned ride with every bowl hot, in each campaign state
//    tested, the rally ride earns the community ending, a ride where
//    every bowl goes cold records nothing, and the debrief grants Storm
//    Shoyu once. A walking player is measured and printed: the clock is
//    sized for the scooter.
#include <algorithm>
#include <cmath>
#include <functional>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/storm_delivery.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kStormQuest]==2 && storyAtBranch(kStormQuest,c,log)) return c; }
 return -1;
}
static void defeatAll(Session& s) { for(auto& b:s.bossProgress.bosses) { b.discovered=true; b.defeated=true; } s.refreshGateGuards(); }
// Opens the counter with quest 17's brief pending at the given visit.
static void counterAtBrief(Session& s,int clock) {
 require(s.openCounter(),"openCounter from the Market");
 s.story.visits=clock;
 storySync(s.quests,clock,StoryTrigger::Counter);
 drainUntil(s.quests,s.progress,clock,kStormQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kStormQuest,"quest 17 is the pending counter branch");
}
static void press(Session& s,const Inputs& in) { s.step(idle(),1); s.step(in,1); }
// Another counter event can open first on a visit (the drain resolves
// earlier quests, and quest 7's pressure test re-arms at the counter).
// The player closes it with Dodge; it comes back on the next visit.
static void dismissCounterExtras(Session& s) {
 for(int i=0;i<8;i++) {
  s.step(idle(),1);
  if(!s.challenge.open) continue;
  auto in=idle(); in[0].dodge=true; s.step(in,1);
 }
}
// A scripted player: steer at the waypoint the arrow shows, mount the
// scooter when asked, Confirm at gates (the default setting has no
// auto-cross), and slip past any gate ambush with Dodge. Returns the
// ticks the ride took, or -1 if it stalled.
struct RideResult { int ticks{-1}; int secondsLeft{}; int budget{}; };
static RideResult ride(Session& s,bool scooter,int limit=60*600) {
 RideResult r; r.budget=s.stormRun.budgetTicks;
 int t=0; bool toggle=false;
 while(s.stormRun.active && t<limit) {
  ++t; toggle=!toggle;
  auto in=idle();
  float wx=0,wz=0;
  if(s.pendingGateAmbush.has_value()) { if(toggle) in[0].dodge=true; s.step(in,1); continue; }
  if(!s.world.exploring) { if(toggle) in[0].interact=true; s.step(in,1); continue; }
  if(s.wayfindingWaypoint(wx,wz)) {
   const float dx=wx-s.world.walkers[0].x,dz=wz-s.world.walkers[0].z;
   const float len=std::sqrt(dx*dx+dz*dz);
   if(len>0.05f) { in[0].x=dx/len; in[0].z=dz/len; }
   const bool gateTarget=std::abs(wx)>=5.5f || std::abs(wz)>=8.5f;
   if(gateTarget && s.world.gateSide(0)!=0 && toggle) in[0].interact=true;
  }
  if(scooter && !s.world.scooters[0].riding && !s.world.inTechnocopia() && toggle && t>2) in[0].dodge=true;
  if(!scooter && s.world.scooters[0].riding && toggle) in[0].dodge=true;
  s.step(in,1);
 }
 if(!s.stormRun.active) { r.ticks=t; r.secondsLeft=s.stormRun.secondsLeft(); }
 return r;
}
int main() {
 // --- Encoding ---
 require(validQuestRecords(),"the quest records still validate with quest 17's chain params");
 require(validStormQuest(),"the storm chain encoding fits the one scratch byte");
 {
  QuestLog log;
  require(stormChainStep(log)==0 && !stormRidden(log),"a fresh log is not ridden");
  stormSetRidden(log,2); require(stormRidden(log) && stormEarnedOption(log)==2 && log.marks[kStormQuest]==10,"ridden with the community ending encodes as 2|2<<2");
  stormResetChain(log); require(!stormRidden(log),"reset clears the chain");
 }
 // --- Doorway clearances and reachability ---
 {
  std::vector<StormSpot> spots;
  for(const auto& d:kStormDistrictSpots) if(d.area!=AreaId::Count) spots.push_back(d);
  for(const auto& d:kStormMarketSpots) spots.push_back(d);
  spots.push_back(kStormRallySpot);
  require(spots.size()==9u+3u+1u,"nine districts, three Market doorways and the dock");
  for(const auto& sp:spots) {
   const std::string name=areaShortName(sp.area)+" "+sp.who;
   require(sp.who!=nullptr && *sp.who!=0,"doorway names its customer: "+name);
   for(const auto& p:kPropColliders) if(p.area==sp.area) require(std::hypot(sp.x-p.x,sp.z-p.z)-p.r>=0.8f,"doorway clear of "+std::string(p.name)+": "+name);
   for(const auto& w:kDeepWaterRects) if(w.area==sp.area) require(std::abs(sp.x-w.x)>w.hx+0.8f || std::abs(sp.z-w.z)>w.hz+0.8f,"doorway clear of deep water: "+name);
   for(int b=0;b<static_cast<int>(BossId::Count);b++) { float bx,bz; const auto id=static_cast<BossId>(b); if(bossMapArea(id)==sp.area && bossSpotPosition(id,bx,bz)) require(std::hypot(sp.x-bx,sp.z-bz)>=2.5f,"doorway outside every boss trigger: "+name); }
   for(const auto& sh:kDistrictRamenShops) if(sh.area==sp.area) require(std::hypot(sp.x-sh.x,sp.z-sh.z)>=2.f,"doorway clear of the district shop: "+name);
   const auto& def=kAreas[static_cast<std::size_t>(sp.area)];
   if(def.west!=AreaId::Count) require(std::hypot(sp.x-def.westGateX,sp.z)>=2.5f,"doorway clear of the west gate: "+name);
   if(def.east!=AreaId::Count) require(std::hypot(sp.x-def.eastGateX,sp.z)>=2.5f,"doorway clear of the east gate: "+name);
   if(def.south!=AreaId::Count) require(std::hypot(sp.x,sp.z-def.southGateZ)>=2.5f,"doorway clear of the south gate: "+name);
   if(def.north!=AreaId::Count) require(std::hypot(sp.x,sp.z-def.northGateZ)>=2.5f,"doorway clear of the north gate: "+name);
   // Walk there from each gate the district has (and the centre): a
   // straight push with the world's own collision must arrive.
   std::vector<std::pair<float,float>> starts{{0.f,0.f}};
   if(def.west!=AreaId::Count) starts.push_back({def.westGateX+1.5f,0.f});
   if(def.east!=AreaId::Count) starts.push_back({def.eastGateX-1.5f,0.f});
   if(def.south!=AreaId::Count) starts.push_back({0.f,def.southGateZ-1.5f});
   if(def.north!=AreaId::Count) starts.push_back({0.f,def.northGateZ+1.5f});
   for(const auto& st:starts) {
    DistrictWorld w; w.exploring=true; w.area=sp.area; w.walkers[0].x=st.first; w.walkers[0].z=st.second;
    bool arrived=false;
    for(int t=0;t<1200 && !arrived;t++) {
     auto in=idle();
     const float dx=sp.x-w.walkers[0].x,dz=sp.z-w.walkers[0].z,len=std::sqrt(dx*dx+dz*dz);
     if(len<=kStormDropRadius) { arrived=true; break; }
     // Steer round a blocker the straight push stalls on: slide along
     // the perpendicular, as a player does.
     in[0].x=dx/len; in[0].z=dz/len;
     if((t/90)%2==1) { in[0].x+=-dz/len*0.8f; in[0].z+=dx/len*0.8f; }
     w.step(in,1u,nullptr,false);
    }
    require(arrived,"a walking player reaches the doorway: "+name);
   }
  }
 }
 // --- Planner ---
 {
  BossProgress none{};
  const auto fresh=planStormRun(1u,none);
  for(const auto& st:fresh.stops) require(st.area==AreaId::Market,"a fresh campaign delivers every bowl inside the Market");
  require(fresh.budgetTicks>=kStormMinTicks,"the clock never starts below the floor");
  BossProgress all{}; for(auto& b:all.bosses) { b.discovered=true; b.defeated=true; }
  const unsigned everywhere=(1u<<kWorldAreas)-1u;
  const auto full=planStormRun(everywhere,all);
  std::array<int,kWorldAreas> hopsOf{}; for(int a=0;a<kWorldAreas;a++) hopsOf[static_cast<std::size_t>(a)]=stormAreaReachable(static_cast<AreaId>(a),everywhere,all)?stormHops(AreaId::Market,static_cast<AreaId>(a),all):-1;
  std::array<int,kWorldAreas> sorted=hopsOf; std::sort(sorted.begin(),sorted.end(),std::greater<int>());
  { int picked=0; for(const auto& st:full.stops) { require(st.area!=AreaId::Market,"with the city open, every bowl leaves the Market"); picked+=hopsOf[static_cast<std::size_t>(st.area)]; } require(picked==sorted[0]+sorted[1]+sorted[2],"with the city open, the bowls go to the farthest reachable districts"); }
  require(full.hops>=3,"the tour counts the hops between doorways");
  // Nothing guarded: with no boss beaten, no chosen district may sit
  // behind a guarded gate or a boss waiting just inside.
  const auto guarded=planStormRun(everywhere,none);
  for(const auto& st:guarded.stops) if(st.area!=AreaId::Market) require(stormAreaReachable(st.area,everywhere,none),"an unguarded doorway only");
  for(int a=0;a<kWorldAreas;a++) {
   const auto area=static_cast<AreaId>(a);
   if(!stormAreaReachable(area,everywhere,none)) continue;
   const auto route=objectiveRoute(AreaId::Market,area,none);
   require(!route.usesGuardedHop,"reachable means no guarded hop");
  }
  // Unvisited districts never take a bowl.
  const auto canalOnly=planStormRun(1u|(1u<<static_cast<unsigned>(AreaId::Canal))|(1u<<static_cast<unsigned>(AreaId::PortlandStreet)),all);
  int districts=0; for(const auto& st:canalOnly.stops) { if(st.area!=AreaId::Market) { ++districts; require(st.area==AreaId::Canal || st.area==AreaId::PortlandStreet,"only visited districts"); } }
  require(districts==2,"two visited districts take two bowls, the Market takes the third");
 }
 // --- Ride unit: clock, deliveries, rally, outcomes ---
 {
  StormPlan plan; plan.stops=kStormMarketSpots; plan.budgetTicks=600;
  std::array<WorldWalker,12> walkers{};
  StormRun run; run.start(plan,false);
  require(run.active && run.ticksLeft==600 && run.nextStop()==&run.stops[0],"the ride starts with the full clock and names the first doorway");
  walkers[0].x=plan.stops[1].x; walkers[0].z=plan.stops[1].z;
  require(run.step(AreaId::Canal,walkers,1u)==StormEvent::None,"the right spot in the wrong district delivers nothing");
  require(run.step(AreaId::Market,walkers,2u)==StormEvent::None,"a companion slot never delivers");
  require(run.step(AreaId::Market,walkers,1u)==StormEvent::Delivered && run.delivered[1] && run.deliveredCount()==1,"any doorway delivers, in any order");
  require(run.nextStop()==&run.stops[0],"the guide moves to the first undelivered doorway");
  walkers[0].x=0.f; walkers[0].z=0.f;
  while(run.active) run.step(AreaId::Market,walkers,1u);
  require(run.ticksLeft==0 && run.outcome()==1,"the clock running out with one bowl delivered is a partial success");
  StormRun cold; cold.start(plan,false); while(cold.active) cold.step(AreaId::Market,walkers,1u);
  require(cold.outcome()==-1,"every bowl cold records nothing");
  StormRun all; all.start(plan,false);
  for(int i=0;i<kStormBowls;i++) { walkers[0].x=plan.stops[static_cast<std::size_t>(i)].x; walkers[0].z=plan.stops[static_cast<std::size_t>(i)].z; all.step(AreaId::Market,walkers,1u); }
  require(!all.active && all.outcome()==0,"every bowl hot, alone, is the successful delivery");
  StormRun rally; rally.start(plan,true);
  require(rally.nextStop()==&kStormRallySpot,"the rally ride names the dock first");
  walkers[0].x=kStormRallySpot.x; walkers[0].z=kStormRallySpot.z;
  int t=0; while(!rally.rallied && t<1000) { rally.step(AreaId::Market,walkers,1u); ++t; }
  require(rally.rallied && t==kStormRallyHoldTicks,"the rally holds for its full count at the dock");
  const int before=rally.ticksLeft; for(int k=0;k<50;k++) rally.step(AreaId::Market,walkers,1u);
  require(before-rally.ticksLeft==40,"after the rally the bowls cool at four fifths");
  for(int i=0;i<kStormBowls;i++) { walkers[0].x=plan.stops[static_cast<std::size_t>(i)].x; walkers[0].z=plan.stops[static_cast<std::size_t>(i)].z; rally.step(AreaId::Market,walkers,1u); }
  require(rally.outcome()==2,"every bowl hot after the rally is the community response");
  StormRun skip; skip.start(plan,true);
  for(int i=0;i<kStormBowls;i++) { walkers[0].x=plan.stops[static_cast<std::size_t>(i)].x; walkers[0].z=plan.stops[static_cast<std::size_t>(i)].z; skip.step(AreaId::Market,walkers,1u); }
  require(skip.outcome()==0,"skipping the chosen rally and delivering hot is a plain successful delivery");
  StormRun left; left.start(plan,false); walkers[0].x=plan.stops[0].x; walkers[0].z=plan.stops[0].z; left.step(AreaId::Market,walkers,1u); left.abandon();
  require(!left.active && left.outcome()==1,"going back mid-ride keeps the delivered bowls");
 }
 // --- Modal unit ---
 {
  QuestLog log; StormModal m; m.plannedSeconds=75;
  const std::array<const char*,2> beats{{"beat one","beat two"}};
  require(has(m.text(beats,log),"beat two") && has(m.text(beats,log),"1:15") && has(m.text(beats,log),"Ride the bowls out yourself") && has(m.text(beats,log),"Rally the neighbors first"),"the brief shows the beat, the clock and both ways to ride");
  m.begin(StormStage::Brief);
  auto r=m.step(idle(),1,22,log); require(r==StormOutcome::Open,"release tick after begin");
  r=m.step(stick(1.f),1,22,log); r=m.step(idle(),1,22,log); r=m.step(stick(1.f),1,22,log); r=m.step(idle(),1,22,log);
  require(m.selection==2,"nav reaches Not now");
  r=m.step(confirmOn(),1,22,log); require(r==StormOutcome::Closed && m.deferredAt==22 && !m.startRun,"Not now defers to the next visit");
  m.begin(StormStage::Brief); m.step(idle(),1,23,log); m.step(stick(1.f),1,23,log); m.step(idle(),1,23,log);
  r=m.step(confirmOn(),1,23,log); require(r==StormOutcome::RunRequested && m.startRun && m.rallyChosen && !m.open(),"Rally takes the run with the rally");
  {
   StormModal j; j.begin(StormStage::Brief); j.step(idle(),1,25,log);
   auto both=confirmOn(3u); both[1].interact=true;
   require(j.step(both,1,25,log)==StormOutcome::RunRequested,"the host's fresh Confirm decides");
   StormModal k; k.begin(StormStage::Brief); k.step(idle(),1,25,log);
   auto joiner=idle(3u); joiner[1].interact=true;
   require(k.step(joiner,3u,25,log)==StormOutcome::Open,"a player who joins holding Confirm decides nothing until they release");
   auto navConfirm=confirmOn(); navConfirm[0].z=1.f;
   require(k.step(navConfirm,1,25,log)==StormOutcome::Open && k.selection==1,"stick and Confirm on one tick only move the cursor");
  }
  stormSetRidden(log,1); m.begin(StormStage::Debrief);
  require(has(m.text(beats,log),"Some bowls arrived hot") && has(m.text(beats,log),"Tell the riders"),"the debrief names what the ride earned");
  m.step(idle(),1,24,log); r=m.step(confirmOn(),1,24,log);
  require(r==StormOutcome::Resolved && m.option==1,"the debrief resolves the earned option, not a pick");
 }
 // --- Session end to end ---
 const int clock=branchClock();
 require(clock>0,"quest 17 reaches its branch at some counter visit");
 struct Scenario { const char* name; unsigned visited; bool beatAll; };
 const unsigned everywhere=(1u<<kWorldAreas)-1u;
 const Scenario scenarios[]={
  {"fresh campaign (Market only)",1u,false},
  {"city open, every boss beaten",everywhere,true},
  {"far districts only, every boss beaten",1u|(1u<<static_cast<unsigned>(AreaId::KelleySquare))|(1u<<static_cast<unsigned>(AreaId::WorcesterCommon))|(1u<<static_cast<unsigned>(AreaId::SouthbridgeStreet)),true},
  {"every district seen, no boss beaten",everywhere,false},
 };
 for(const auto& sc:scenarios) {
  for(int mode=0;mode<3;mode++) { // 0 scooter alone, 1 scooter with the rally, 2 walking alone
   auto sp=ready(); Session& s=*sp;
   if(sc.beatAll) defeatAll(s);
   s.world.visited=sc.visited;
   counterAtBrief(s,clock);
   press(s,idle());
   require(s.storyQuests.storm.open() && s.storyQuests.storm.stage==StormStage::Brief,std::string(sc.name)+": the brief opens at the counter");
   require(s.storyQuests.storm.plannedSeconds>=kStormMinTicks/60,std::string(sc.name)+": the brief names the planned clock");
   if(mode==1) { s.step(stick(1.f),1); s.step(idle(),1); }
   press(s,confirmOn());
   require(!s.meal.counterOpen && s.stormRun.active && s.stormRun.rally==(mode==1),std::string(sc.name)+": taking the run closes the counter and starts the ride");
   require(has(s.explorationGoal(),"Noodles in the Storm") && has(s.explorationGoal(),"hot for"),std::string(sc.name)+": the guide names the ride and the clock");
   require(s.wayfindingArrowVisible(),std::string(sc.name)+": the arrow shows during the ride");
   const auto res=ride(s,mode!=2);
   std::printf("  %-40s %-14s route %5.1f u, budget %3d s, ride %s, %d s left, earned %d\n",sc.name,mode==0?"scooter":mode==1?"scooter+rally":"walking",planStormRun(sc.visited,s.bossProgress).routeUnits,res.budget/60,res.ticks<0?"stalled":(std::to_string(res.ticks/60)+" s").c_str(),res.secondsLeft,stormRidden(s.quests)?stormEarnedOption(s.quests):-1);
   require(res.ticks>0,std::string(sc.name)+": the ride ends");
   if(mode==2) continue; // walking is measured, not pinned
   require(stormRidden(s.quests) && stormEarnedOption(s.quests)==(mode==1?2:0),std::string(sc.name)+": a scooter ride brings every bowl in hot");
   require(res.secondsLeft*60>=res.budget/5,std::string(sc.name)+": the scooter ride finishes with at least a fifth of the clock to spare");
   require(has(s.ambientText,"bowls arrived hot") && has(s.ambientText,"counter"),std::string(sc.name)+": the end banner sends the party back to the counter");
   // Debrief at the counter resolves the ending and grants Rider's Tare once.
   if(s.world.area!=AreaId::Market) require(s.retreatToMarket(1),std::string(sc.name)+": the party heads home to the Market");
   require(s.openCounter(),std::string(sc.name)+": back to the counter");
   s.story.visits=clock+1;
   dismissCounterExtras(s);
   press(s,idle());
   require(s.storyQuests.storm.open() && s.storyQuests.storm.stage==StormStage::Debrief,std::string(sc.name)+": the debrief opens");
   press(s,confirmOn());
   require(s.quests.stages[kStormQuest]==3 && s.quests.choices[kStormQuest]==static_cast<std::uint8_t>((mode==1?2:0)+1),std::string(sc.name)+": the quest completes with the ridden ending");
   require((s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Storm)))!=0,std::string(sc.name)+": Rider's Tare granted");
  }
 }
 // A ride where every bowl goes cold records nothing and the brief
 // comes back; going back to the counter mid-ride keeps what arrived.
 {
  auto sp=ready(); Session& s=*sp;
  counterAtBrief(s,clock); press(s,idle()); press(s,confirmOn());
  require(s.stormRun.active,"cold: the ride starts");
  int guard=0; while(s.stormRun.active && guard++<60*200) s.step(idle(),1);
  require(!s.stormRun.active && !stormRidden(s.quests) && s.storyQuests.storm.lastRideCold,"cold: standing still lets every bowl go cold, nothing is recorded");
  require(has(s.ambientText,"went cold"),"cold: the banner says so");
  require(s.openCounter(),"cold: back to the counter");
  s.story.visits=clock+1; dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.storm.stage==StormStage::Brief && has(storyModalText(s.quests,s.story.visits,StoryTrigger::Counter,nullptr,nullptr,nullptr,nullptr,480,0,&s.storyQuests.storm),"Final chance"),"cold: the brief comes back and remembers the cold run (cf2b1ae3)");
 }
 {
  auto sp=ready(); Session& s=*sp;
  counterAtBrief(s,clock); press(s,idle()); press(s,confirmOn());
  // Deliver the first Market doorway by walking, then go back.
  s.stormRun.stops[0]=kStormMarketSpots[0];
  int guard=0;
  while(s.stormRun.deliveredCount()==0 && guard++<60*60) {
   auto in=idle(); float wx,wz; if(!s.wayfindingWaypoint(wx,wz)) break;
   const float dx=wx-s.world.walkers[0].x,dz=wz-s.world.walkers[0].z,len=std::sqrt(dx*dx+dz*dz);
   if(len>0.05f) { in[0].x=dx/len; in[0].z=dz/len; }
   s.step(in,1);
  }
  require(s.stormRun.deliveredCount()==1,"abandon: one bowl delivered");
  s.step(idle(),1); auto sq=idle(); sq[0].collect=true; s.step(sq,1);
  require(!s.stormRun.active && stormRidden(s.quests) && stormEarnedOption(s.quests)==1,"abandon: going back to the counter mid-ride is a partial success");
 }
 // Save round trip: the ridden chain survives RTQUEST, the ride itself
 // is not saved.
 {
  QuestLog log; stormSetRidden(log,2); QuestLog back;
  require(loadQuests(saveQuests(log),back) && stormRidden(back) && stormEarnedOption(back)==2,"the ridden chain survives a save round trip");
 }
 std::cout<<"storm delivery checks="<<checks<<" PASS\n"; return 0;
}
