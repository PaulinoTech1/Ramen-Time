// Fourth Egg Syndrome (story quest 11): the activists' march. The brief
// at the counter hands the player a march to lead across the city to a
// beaten chicken's restaurant; the march walks slower than the party,
// only follows a leader it can see, and crosses a gate only from close
// behind. At the venue the party either faces the chicken at full
// strength (Liberation) or holds the venue for the speech
// (Philosophical victory). Pinned here:
//  - the chain encoding fits the marks byte (branch 3, result 12);
//  - the venue planner: the farthest beaten regional chicken reachable with
//    no guarded hop, never the Golden Chicken, a pig or Susano; the
//    district shop when no chicken is beaten; nothing on a fresh map;
//  - the march: following, the leash, spirit drain and recovery, gate
//    crossing from close behind only, the speech clock;
//  - the brief and debrief modal (Not now defers, the fallback appears
//    only after a march went home, the ending is the earned option);
//  - the Session end to end: a scripted leader who waits for the march
//    walks it to the venue in each campaign state; the speech earns
//    option 1; Confirm at the venue starts the sparring rematch at full
//    strength, a win earns Liberation, a wipe leaves the march waiting;
//    walking off lets the march disperse; the counter ends a march; the
//    debrief grants Four-Egg Tare once.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/fourth_egg_march.h"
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kEggQuest]==2 && storyAtBranch(kEggQuest,c,log)) return c; }
 return -1;
}
static void beat(BossProgress& bp,BossId id) {
 auto& r=bp.bosses[static_cast<std::size_t>(id)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void beatRegionals(Session& s) { for(int b=0;b<kRegionalChickenCount;b++) beat(s.bossProgress,static_cast<BossId>(b)); s.progress.openingVictory=true; s.refreshGateGuards(); }
static void counterAtBrief(Session& s,int clock) {
 require(s.openCounter(),"openCounter from the Market");
 s.story.visits=clock;
 storySync(s.quests,clock,StoryTrigger::Counter);
 drainUntil(s.quests,s.progress,clock,kEggQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kEggQuest,"quest 11 is the pending counter branch");
}
static void press(Session& s,const Inputs& in) { s.step(idle(),1); s.step(in,1); }
static void dismissCounterExtras(Session& s) {
 for(int i=0;i<8;i++) {
  s.step(idle(),1);
  if(!s.challenge.open) continue;
  auto in=idle(); in[0].dodge=true; s.step(in,1);
 }
}
static std::array<WorldWalker,12> walkersAt(float x,float z) { std::array<WorldWalker,12> w{}; w[0].x=x; w[0].z=z; return w; }
// A scripted leader: walk toward the arrow, but wait whenever the march
// has fallen more than three units behind, and Confirm at a gate only
// with the march close. Stops when the march ends or reaches the venue.
static int lead(Session& s,int limit=60*900) {
 int t=0; bool toggle=false;
 while(s.eggMarch.active && !s.eggMarch.atVenue && t<limit) {
  ++t; toggle=!toggle;
  auto in=idle();
  if(s.pendingGateAmbush.has_value()) { if(toggle) in[0].dodge=true; s.step(in,1); continue; }
  if(!s.world.exploring) { if(toggle) in[0].interact=true; s.step(in,1); continue; }
  const auto& w=s.world.walkers[0];
  const float gap=s.eggMarch.area==s.world.area?std::hypot(w.x-s.eggMarch.x,w.z-s.eggMarch.z):1e9f;
  float wx=0,wz=0;
  const bool waiting=s.eggMarch.following && gap>3.f;
  if(!waiting && s.wayfindingWaypoint(wx,wz)) {
   const float dx=wx-w.x,dz=wz-w.z,len=std::sqrt(dx*dx+dz*dz);
   if(len>0.3f) { in[0].x=dx/len; in[0].z=dz/len; }
   const bool gateTarget=std::abs(wx)>=5.5f || std::abs(wz)>=8.5f;
   if(gateTarget && s.world.gateSide(0)!=0 && gap<2.2f && toggle) in[0].interact=true;
  }
  s.step(in,1);
 }
 return s.eggMarch.atVenue?t:-1;
}
int main() {
 // --- Encoding ---
 require(validEggQuest(),"the quest 11 chain encoding fits the marks byte");
 require(validQuestRecords(),"the quest records validate with quest 11 as a chain quest");
 { QuestLog log; for(int o=0;o<3;o++) { eggSetMarched(log,o); require(eggMarched(log) && eggEarnedOption(log)==o,"marched option round trip"); }
   eggResetChain(log); require(!eggMarched(log),"reset clears the chain");
   eggSetMarched(log,1); QuestLog back; require(loadQuests(saveQuests(log),back) && eggMarched(back) && eggEarnedOption(back)==1,"the marched chain survives a save round trip"); }
 // --- Planner ---
 const unsigned everywhere=(1u<<kWorldAreas)-1u;
 {
  BossProgress bp;
  require(planEggVenue(1u,bp).area==AreaId::Count,"a fresh map (Market only) has no venue");
  const EggVenue shop=planEggVenue(everywhere,bp);
  require(shop.chicken==BossId::Count,"with no chicken beaten the venue is a ramen shop, not a fight");
  require(shop.area==AreaId::Count || eggAreaReachable(shop.area,everywhere,bp),"the fallback shop is reachable with no guarded hop");
  for(int b=0;b<kBossCount;b++) beat(bp,static_cast<BossId>(b));
  const EggVenue v=planEggVenue(everywhere,bp);
  require(v.chicken!=BossId::Count && eggChickenVenue(v.chicken),"with chickens beaten the venue is a beaten seal chicken");
  require(v.chicken!=BossId::GoldenChicken && v.chicken!=BossId::SusanoChicken,"never the Golden Chicken or Susano");
  float x,z; require(bossSpotPosition(v.chicken,x,z) && x==v.x && z==v.z && bossMapArea(v.chicken)==v.area,"the venue is the chicken's own spot");
  const int hops=static_cast<int>(objectiveRoute(AreaId::Market,v.area,bp).path.size())-1;
  for(int b=0;b<kRegionalChickenCount;b++) {
   const AreaId a=bossMapArea(static_cast<BossId>(b));
   if(eggAreaReachable(a,everywhere,bp)) require(static_cast<int>(objectiveRoute(AreaId::Market,a,bp).path.size())-1<=hops,"the venue is the farthest reachable beaten chicken");
  }
  BossProgress pigs; beat(pigs,BossId::ChashuEmperor); beat(pigs,BossId::GoldenChicken);
  require(planEggVenue(everywhere,pigs).chicken==BossId::Count,"a beaten pig or Golden Chicken is never the venue");
 }
 // --- The march (unit) ---
 {
  EggVenue v{AreaId::Canal,10.f,0.f,BossId::KettleWarden};
  EggMarch m; m.start(v,AreaId::Market,0.f,0.f);
  require(m.active && m.following && m.spiritPercent()==100,"the march starts behind the leader at full spirit");
  // Walk 4 units ahead: the march follows at its own pace.
  for(int i=0;i<200;i++) m.step(AreaId::Market,walkersAt(0.f,4.f),1u);
  require(m.following && std::hypot(m.x,m.z-4.f)<=kMarchKeepBack+0.01f,"the march catches up and keeps back");
  // Ten units away: it stops and drains.
  auto ev=m.step(AreaId::Market,walkersAt(0.f,20.f),1u);
  require(ev==EggEvent::LeftBehind && !m.following,"past the leash the march stops");
  for(int i=0;i<200;i++) m.step(AreaId::Market,walkersAt(0.f,20.f),1u);
  require(m.spiritPercent()<70 && m.active,"its spirit drains while left behind");
  ev=m.step(AreaId::Market,walkersAt(m.x,m.z+2.f),1u);
  require(ev==EggEvent::Rejoined && m.following,"walking back rejoins it");
  for(int i=0;i<200;i++) m.step(AreaId::Market,walkersAt(m.x,m.z+1.f),1u);
  require(m.spiritPercent()==100,"spirit recovers while it follows");
  for(int i=0;i<kMarchSpiritMax+5 && m.active;i++) ev=m.step(AreaId::Market,walkersAt(50.f,50.f),1u);
  require(!m.active && ev==EggEvent::Dispersed,"left too long, the march disperses");
  // Gate crossing: from close behind only.
  EggMarch g; g.start(v,AreaId::Market,0.f,0.f);
  for(int i=0;i<120;i++) g.step(AreaId::Market,walkersAt(0.f,2.f),1u);
  g.step(AreaId::Canal,walkersAt(-6.f,0.f),1u);
  require(g.area==AreaId::Canal,"the march crosses a gate from close behind");
  EggMarch far; far.start(v,AreaId::Market,0.f,0.f);
  far.step(AreaId::Market,walkersAt(0.f,5.f),1u);
  far.step(AreaId::Canal,walkersAt(-6.f,0.f),1u);
  require(far.area==AreaId::Market && !far.following,"a march five units back is left on the other side");
  // Speech: holding the venue with the march for ten seconds.
  EggMarch sp; sp.start(v,AreaId::Canal,10.f,0.f);
  ev=EggEvent::None; int n=0;
  while(sp.active && n<kSpeechTicks+200) { ev=sp.step(AreaId::Canal,walkersAt(10.f,0.f),1u); ++n; }
  require(ev==EggEvent::SpeechDone && n>=kSpeechTicks && n<kSpeechTicks+120,"ten seconds at the venue with the march is the speech");
  EggMarch reset; reset.start(v,AreaId::Canal,10.f,0.f);
  for(int i=0;i<kSpeechTicks-60;i++) reset.step(AreaId::Canal,walkersAt(10.f,0.f),1u);
  for(int i=0;i<20;i++) reset.step(AreaId::Canal,walkersAt(10.f,5.f),1u);
  require(reset.speechTicks==0 && reset.active,"stepping off the venue resets the speech");
  // Co-op: anyone can lead.
  EggMarch co; co.start(v,AreaId::Market,0.f,0.f);
  std::array<WorldWalker,12> two{}; two[0].x=40.f; two[0].z=0.f; two[1].x=0.f; two[1].z=3.f;
  for(int i=0;i<100;i++) co.step(AreaId::Market,two,3u);
  require(co.following && co.spiritPercent()==100,"in co-op the march follows the nearest player");
 }
 // --- Modal (unit) ---
 {
  const std::array<const char*,2> beats{{"b1","b2"}};
  const std::array<const char*,3> opts{{"Liberation","Philosophical victory","Everyone orders three"}};
  QuestLog log; EggModal m; m.venueLine="Kettle Warden's restaurant in Canal";
  m.begin(EggStage::Brief);
  require(m.optionCount()==2 && !has(m.text(beats,opts,log),"orders three"),"the first brief offers the march and Not now only");
  require(has(m.text(beats,opts,log),"Kettle Warden's restaurant"),"the brief names the venue");
  m.step(idle(),1,20,log); auto r=m.step(confirmOn(),1,20,log);
  require(r==EggOutcome::MarchRequested && m.startMarch && !m.open(),"Lead the march starts it");
  m.begin(EggStage::Brief); m.step(idle(),1,20,log); m.step(stick(1.f),1,20,log); m.step(idle(),1,20,log); r=m.step(confirmOn(),1,20,log);
  require(r==EggOutcome::Closed && m.deferredAt==20,"Not now defers to the next visit");
  m.lastMarchDispersed=true; m.begin(EggStage::Brief);
  require(m.optionCount()==3 && has(m.text(beats,opts,log),"orders three (no reward)") && has(m.text(beats,opts,log),"lose heart again"),"after a march went home, the fallback appears and the final march is stated");
  m.step(idle(),1,20,log); m.step(stick(1.f),1,20,log); m.step(idle(),1,20,log); r=m.step(confirmOn(),1,20,log);
  require(r==EggOutcome::Resolved && m.option==2,"the fallback resolves option 2");
  // Nav and Confirm on one tick only moves.
  m.begin(EggStage::Brief); m.step(idle(),1,20,log); auto both=confirmOn(); both[0].z=1.f; r=m.step(both,1,20,log);
  require(r==EggOutcome::Open && m.selection==1,"a Confirm on the same tick as a move only moves");
  // Joiner: a slot that appears holding Confirm does not decide.
  m.begin(EggStage::Brief); m.step(idle(1),1,20,log); auto j=idle(3); j[1].interact=true; r=m.step(j,3,20,log);
  require(r==EggOutcome::Open,"a joiner holding Confirm does not decide");
  // Host rule: only the host decides when one is set.
  m.begin(EggStage::Brief); m.step(idle(3),3,20,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,20,log,0);
  require(r==EggOutcome::Open,"a guest's Confirm does not decide for the host");
  // Corrupt stage closes.
  m.begin(EggStage::Brief); m.stage=static_cast<EggStage>(9); r=m.step(idle(),1,20,log);
  require(r==EggOutcome::Closed && !m.open(),"a corrupt stage closes");
  // Debrief resolves the earned option only.
  eggSetMarched(log,1); m.begin(EggStage::Debrief);
  require(has(m.text(beats,opts,log),"Philosophical victory") && has(m.text(beats,opts,log),"speech carried"),"the debrief names what the march earned");
  m.step(idle(),1,21,log); r=m.step(confirmOn(),1,21,log);
  require(r==EggOutcome::Resolved && m.option==1,"the debrief resolves the earned option, not a pick");
 }
 // --- Session end to end ---
 const int clock=branchClock();
 require(clock>0,"quest 11 reaches its branch at some counter visit");
 auto start=[&](Session& s) {
  counterAtBrief(s,clock); press(s,idle());
  require(s.storyQuests.egg.open() && s.storyQuests.egg.stage==EggStage::Brief,"the brief opens at the counter");
  press(s,confirmOn());
  require(!s.meal.counterOpen && s.eggMarch.active,"taking the march closes the counter and starts it");
  require(has(s.explorationGoal(),"Fourth Egg Syndrome") && has(s.explorationGoal(),"Spirit"),"the guide names the march and its spirit");
  require(s.wayfindingArrowVisible(),"the arrow shows during the march");
 };
 auto debrief=[&](Session& s,int option,const char* name) {
  if(s.world.area!=AreaId::Market) require(s.retreatToMarket(1),std::string(name)+": the party heads home");
  for(int i=0;i<4;i++) s.step(idle(),1);
  require(s.openCounter(),std::string(name)+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kEggQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.egg.open() && s.storyQuests.egg.stage==EggStage::Debrief,std::string(name)+": the debrief opens");
  press(s,confirmOn());
  require(s.quests.stages[kEggQuest]==3 && s.quests.choices[kEggQuest]==static_cast<std::uint8_t>(option+1),std::string(name)+": the quest completes with the earned ending");
  require((s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Static)))!=0,std::string(name)+": Four-Egg Tare granted");
 };
 struct Scenario { const char* name; unsigned visited; bool beat; };
 const Scenario scenarios[]={
  {"every seal chicken beaten, city open",everywhere,true},
  {"districts seen, no chicken beaten (shop venue)",everywhere,false},
 };
 for(const auto& sc:scenarios) {
  auto sp=ready(); Session& s=*sp;
  if(sc.beat) beatRegionals(s);
  s.world.visited=sc.visited;
  start(s);
  const EggVenue v=s.eggMarch.venue;
  require(v.area!=AreaId::Count && (v.chicken!=BossId::Count)==sc.beat,std::string(sc.name)+": the venue matches the campaign");
  const int t=lead(s);
  std::printf("  %-48s venue %-22s march %s, spirit %d%%\n",sc.name,areaShortName(v.area).c_str(),t<0?"stalled":(std::to_string(t/60)+" s").c_str(),s.eggMarch.spiritPercent());
  require(t>0,std::string(sc.name)+": a leader who waits gets the march to the venue");
  require(has(s.explorationGoal(),"speech"),std::string(sc.name)+": the guide offers the speech at the venue");
  int guard=0; while(s.eggMarch.active && guard++<kSpeechTicks+120) s.step(idle(),1);
  require(!s.eggMarch.active && eggMarched(s.quests) && eggEarnedOption(s.quests)==1,std::string(sc.name)+": holding the venue earns the speech");
  require(has(s.ambientText,"speech carried") && has(s.ambientText,"counter"),std::string(sc.name)+": the end banner sends the party back to the counter");
  debrief(s,1,sc.name);
 }
 // The fight at the venue: full strength, a win is Liberation.
 {
  auto sp=ready(); Session& s=*sp; beatRegionals(s); s.world.visited=everywhere;
  start(s);
  require(lead(s)>0,"fight: the march reaches the venue");
  const BossId target=s.eggMarch.venue.chicken;
  s.step(idle(),1); s.step(confirmOn(),1);
  require(s.regionalActive() && s.regional->id()==target,"fight: Confirm at the venue starts the chicken's fight");
  require(s.activeSparringModifier==BossModifier::Standard && s.regional->arena().modifierDealtPercent==100 && s.regional->arena().modifierTakenPercent==100,"fight: the chicken fights at full strength, no easing");
  require(!s.shopVisit.active,"fight: the press faced the chicken instead of walking into the shop");
  // A wipe: the march waits at the venue.
  for(unsigned i=0;i<12;i++) s.regional->arena().players[i].health=0;
  for(int i=0;i<600 && s.regionalActive();i++) s.step(idle(),1);
  require(!s.regionalActive() && s.eggMarch.active && s.eggMarch.atVenue && !eggMarched(s.quests),"fight: after a wipe the march waits at the venue");
  for(int i=0;i<40;i++) s.step(idle(),1);
  s.step(confirmOn(),1);
  require(s.regionalActive() && s.regional->id()==target,"fight: one Confirm faces the chicken again (no retry arming at the venue)");
  for(int i=0;i<1200 && s.regionalActive();i++) { s.regional->setBossHealth(0); auto in=idle(); if(i%2) in[0].interact=true; s.step(in,1); }
  require(!s.regionalActive(),"fight: the zero-HP chicken resolves");
  require(!s.eggMarch.active && eggMarched(s.quests) && eggEarnedOption(s.quests)==0,"fight: the win in front of the march earns Liberation");
  require(has(s.ambientText,"printed the new menu"),"fight: the victory banner carries the march's line");
  debrief(s,0,"fight");
 }
 // Leaving the march behind: it disperses, nothing is recorded, and
 // the brief comes back with the fallback.
 {
  auto sp=ready(); Session& s=*sp; beatRegionals(s); s.world.visited=everywhere;
  start(s);
  int guard=0;
  // Ride ahead on the scooter and take the first gate without waiting.
  bool toggle=false;
  while(s.eggMarch.active && guard++<60*120) {
   toggle=!toggle; auto in=idle();
   if(s.pendingGateAmbush.has_value()) { if(toggle) in[0].dodge=true; s.step(in,1); continue; }
   if(s.eggMarch.area==s.world.area && s.world.exploring) {
    float wx,wz;
    if(s.eggMarch.following && s.wayfindingWaypoint(wx,wz)) {
     const float dx=wx-s.world.walkers[0].x,dz=wz-s.world.walkers[0].z,len=std::sqrt(dx*dx+dz*dz);
     if(len>0.05f) { in[0].x=dx/len; in[0].z=dz/len; }
     if(s.world.gateSide(0)!=0 && toggle) in[0].interact=true;
    }
    if(!s.world.scooters[0].riding && toggle && guard>2) in[0].dodge=true;
   }
   s.step(in,1);
  }
  require(!s.eggMarch.active && !eggMarched(s.quests) && s.storyQuests.egg.lastMarchDispersed,"disperse: a march left behind goes home, nothing is recorded");
  require(has(s.ambientText,"lost heart"),"disperse: the banner says so");
  require(s.world.area!=AreaId::Market,"disperse: the party rode on without the march");
  require(s.retreatToMarket(1),"disperse: home to the Market");
  for(int i=0;i<4;i++) s.step(idle(),1);
  require(s.openCounter(),"disperse: back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kEggQuest); dismissCounterExtras(s); press(s,idle());
  require(s.storyQuests.egg.stage==EggStage::Brief && s.storyQuests.egg.optionCount()==3,"disperse: the brief comes back with the fallback");
  s.step(stick(1.f),1); s.step(idle(),1); press(s,confirmOn());
  require(s.quests.stages[kEggQuest]==3 && s.quests.choices[kEggQuest]==3 && (s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Static)))==0,"disperse: everyone orders three, no reward");
 }
 // Going back to the counter mid-march ends it.
 {
  auto sp=ready(); Session& s=*sp; beatRegionals(s); s.world.visited=everywhere;
  start(s);
  for(int i=0;i<10;i++) s.step(idle(),1);
  auto c=idle(); c[0].collect=true; s.step(c,1);
  require(!s.eggMarch.active && !eggMarched(s.quests) && s.meal.counterOpen,"counter: going back to the counter sends the march home");
 }
 std::cout<<"fourth egg checks="<<checks<<" PASS\n"; return 0;
}
