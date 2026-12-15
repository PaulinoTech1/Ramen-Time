// The Topology of Rain (story quest 4) as an event: the gutter survey.
// The brief at the counter hands over the mathematician's bowl; in the
// Market rain the awning drains through five spouts, he calls a spout
// for each drop (early, mostly wrong), the real spout swells before the
// drop falls (late, always right), and the puddles show where the water
// usually goes. The debrief resolves the ending the log earned. Pinned
// here: the encoding and save round trip (older saves' rain tallies
// read as a fresh quest), the run in isolation with three kinds of
// player, the modal, and the whole loop through the Session with stick
// input, the way a player would.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/story_npc_bodies.h"
#include "../gameplay/rain_survey.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence=1) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static Inputs confirmOn(unsigned presence=1) { auto in=idle(presence); in[0].interact=true; return in; }
static Inputs stick(float z) { auto in=idle(); in[0].z=z; return in; }
// --- Players. ---
// Each picks where to stand this tick; the walk is 0.06 a tick, the
// game's walk speed. lag is the reaction time to the swell in ticks.
enum class Style { BaseRate, Chaser, Parked };
static float targetX(const RainSurveyRun& r,Style style,int lag,float parkX) {
 if(style==Style::Parked) return parkX;
 const int t=r.cycleTick();
 const int sw=t>=kRainSwellAt+lag?r.swelling():-1;
 if(sw>=0) return kRainSpouts[static_cast<std::size_t>(sw)].x;
 if(style==Style::Chaser && r.called()>=0) return kRainSpouts[static_cast<std::size_t>(r.called())].x;
 return -1.f; // between spouts 2 and 3, where the puddles are deepest
}
static float walkToward(float from,float to) { const float d=to-from; return std::abs(d)<=0.06f?to:from+(d>0?0.06f:-0.06f); }
static RainSurveyRun playIsolated(int attempt,Style style,int lag,float parkX=4.f) {
 RainSurveyRun r; r.start(attempt);
 std::array<WorldWalker,12> w{}; w[0]={-1.f,kRainSpoutZ};
 int guard=0;
 while(r.active && guard++<5000) {
  w[0].x=walkToward(w[0].x,targetX(r,style,lag,parkX));
  r.step(w,1u);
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kRainQuest]==2 && storyAtBranch(kRainQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kRainQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kRainQuest,"quest 4 is the pending counter branch");
 dismissCounterExtras(s);
}
static std::string counterText(const Session& s) {
 return storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.rain);
}
static void setWeather(Session& s,WeatherPhase phase) { s.weather.phase=phase; s.weather.phaseTicks=0; }
// Drive the Session's first walker to x along the spout line with the
// stick, like a player.
static Inputs stickToward(const Session& s,float tx,float tz) {
 auto in=idle();
 const float dx=tx-s.world.walkers[0].x,dz=tz-s.world.walkers[0].z;
 in[0].x=std::abs(dx)<0.05f?0.f:std::clamp(dx*6.f,-1.f,1.f);
 in[0].z=std::abs(dz)<0.05f?0.f:std::clamp(dz*6.f,-1.f,1.f);
 return in;
}
static void playSession(Session& s,Style style,int lag) {
 int guard=0;
 while(s.rainSurvey.active && guard++<5000) s.step(stickToward(s,targetX(s.rainSurvey,style,lag,4.f),kRainSpoutZ),1);
 require(!s.rainSurvey.active,"the survey ends on its own");
}
int main() {
 require(validRainSurvey(),"the quest 4 encoding fits the marks byte, legacy tallies read fresh, the spouts sit on the awning line");
 require(validQuestRecords(),"the quest records validate with quest 4 as a chain quest");
 // --- Save. ---
 {
  QuestLog log; rainRecord(log,11,false);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(rainLogged(back) && rainCatches(back)==11 && !rainFollowed(back) && rainEarnedOption(back)==0,"the log survives a save");
  QuestLog old; old.discover(4); old.activate(4); old.marks[4]=2; // an older save's rain-day tally
  require(rainChainStep(old)==0 && !rainSurveying(old) && rainEarnedOption(old)==-1,"an older save's rain tally reads as a fresh quest");
 }
 // --- The run in isolation. ---
 {
  RainSurveyRun a=playIsolated(7,Style::BaseRate,12),b=playIsolated(7,Style::BaseRate,12);
  require(a.catches==b.catches && a.actual==b.actual,"one attempt is one rain: deterministic");
  RainSurveyRun c=playIsolated(8,Style::BaseRate,12);
  require(c.actual!=a.actual,"the next attempt is a different rain");
  int total[kRainSpoutCount]{};
  int earned[3][4]{}; // style x {none, 0, 1, 2}
  int catchSum[3]{}, callsRightSum=0;
  const int runs=300;
  for(int k=0;k<runs;k++) {
   const Style styles[3]={Style::BaseRate,Style::Chaser,Style::Parked};
   for(int st=0;st<3;st++) {
    const auto r=playIsolated(k,styles[st],12);
    require(r.drip==kRainDrips && !r.active,"every run plays all fifteen drops");
    earned[st][r.earnedOption()+1]++;
    catchSum[st]+=r.catches;
    if(st==0) { callsRightSum+=r.callsRight; for(int sp=0;sp<kRainSpoutCount;sp++) total[sp]+=r.landed[static_cast<std::size_t>(sp)]; }
   }
  }
  std::printf("  water by spout over %d rains:",runs); for(int sp=0;sp<kRainSpoutCount;sp++) std::printf(" %d",total[sp]); std::printf("\n");
  std::printf("  his calls right: %.1f%% of drops\n",100.0*callsRightSum/(runs*kRainDrips));
  const char* names[3]={"base-rate player","chases his calls","parked at spout 5"};
  for(int st=0;st<3;st++) std::printf("  %-18s mean catches %.1f | none %d, show the log %d, encourage %d, wait %d\n",names[st],1.0*catchSum[st]/runs,earned[st][0],earned[st][1],earned[st][2],earned[st][3]);
  require(total[1]>total[2] && total[2]>total[3] && total[3]>total[4] && total[4]>total[0],"the water follows the base rate: spouts 2 and 3 most");
  require(callsRightSum*100<runs*kRainDrips*25,"his model is right less than a quarter of the time");
  require(earned[0][1]*10>=runs*6,"standing where the puddles are and reacting earns the log at least 60% of rains");
  require(earned[0][2]==0,"the base-rate player is never counted as following his calls");
  require(earned[1][2]*10>=runs*9,"chasing his calls earns Encourage him at least 90% of rains");
  require(catchSum[1]<catchSum[0],"chasing his calls catches fewer drops than the base rate");
  require(earned[2][0]*10>=runs*9,"parked under the driest spout earns nothing worth showing");
  // Reaction time matters, but a quick human is enough.
  int slowLog=0; for(int k=0;k<runs;k++) if(playIsolated(k,Style::BaseRate,20).earnedOption()==0) ++slowLog;
  std::printf("  base-rate player at a 20-tick reaction: show the log %d of %d\n",slowLog,runs);
  require(slowLog*10>=runs*4,"a slower reaction (one third of a second) still earns the log in 40% of rains");
 }
 // --- Two players: either one's bowl counts. ---
 {
  RainSurveyRun r; r.start(3);
  std::array<WorldWalker,12> w{}; w[0]={-2.f,kRainSpoutZ}; w[1]={0.f,kRainSpoutZ};
  int guard=0; while(r.active && guard++<5000) r.step(w,3u);
  int expected=0; for(int k=0;k<kRainDrips;k++) if(r.actual[static_cast<std::size_t>(k)]==1 || r.actual[static_cast<std::size_t>(k)]==2) ++expected;
  require(r.catches==expected,"two players under spouts 2 and 3 catch every drop that lands there");
  RainSurveyRun lone; lone.start(3); guard=0; while(lone.active && guard++<5000) lone.step(w,2u);
  int only3=0; for(int k=0;k<kRainDrips;k++) if(lone.actual[static_cast<std::size_t>(k)]==2) ++only3;
  require(lone.catches==only3,"an absent slot catches nothing");
 }
 // --- The modal. ---
 {
  QuestLog log; log.discover(4); log.activate(4); RainModal m;
  const std::array<const char*,2> beats{{"b1","b2"}};
  m.begin(RainStage::Brief);
  const auto brief=m.text(beats,log);
  require(has(brief,"Take the bowl") && has(brief,"Not now") && has(brief,"awning edge") && has(brief,"puddles"),"the brief says where to stand and hints at the puddles");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==RainOutcome::Closed && m.deferredAt==10 && !rainSurveying(log),"Not now defers and hands over nothing");
  m.begin(RainStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==RainOutcome::Started && rainSurveying(log) && m.deferredAt==11,"Take the bowl starts the survey and defers the debrief");
  m.begin(RainStage::Debrief);
  require(has(m.text(beats,log),"blank page") && has(m.text(beats,log),"Go and wait for rain") && has(m.text(beats,log),"(catch more drops first)"),"with no log, the debrief says go and wait for rain");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==RainOutcome::Open && log.stages[4]==2,"Show him the log with nothing logged resolves nothing");
  rainRecord(log,2,false);
  require(has(m.text(beats,log),"2 of 15") && has(m.text(beats,log),"not enough"),"a thin log says so");
  m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==RainOutcome::Open,"a thin log resolves nothing");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log); r=m.step(confirmOn(),1,12,log);
  require(r==RainOutcome::Started && rainSurveying(log) && !rainLogged(log),"Survey the next rain clears the old log");
  rainRecord(log,12,false); m.begin(RainStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==RainOutcome::Resolved && m.option==0,"a good log earns Show him the log");
  rainRecord(log,12,true); m.begin(RainStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==RainOutcome::Resolved && m.option==1,"following his calls earns Encourage him");
  rainRecord(log,6,false); m.begin(RainStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==RainOutcome::Resolved && m.option==2,"an inconclusive log earns Wait for the specific prediction");
  m.begin(RainStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==RainOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(RainStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==RainOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 // --- The whole loop through the Session. ---
 const int clock=branchClock();
 require(clock==6,"quest 4 reaches its branch on counter visit 6");
 struct Scenario { Style style; int option; const char* ending; };
 const Scenario scenarios[]={{Style::BaseRate,0,"Show him the log"},{Style::Chaser,1,"Encourage him"}};
 for(const auto& sc:scenarios) {
  const std::string tag=sc.style==Style::BaseRate?"base-rate player":"chaser";
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.rain.open() && s.storyQuests.rain.stage==RainStage::Brief,tag+": the brief opens at the counter");
  require(has(counterText(s),"Take the bowl"),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(rainQuestLive(s.quests) && rainSurveying(s.quests) && !s.storyQuests.rain.open(),tag+": surveying");
  require(has(counterText(s),"fresh page"),tag+": the counter says to go and wait for rain");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  s.world.area=AreaId::Market;
  // The mathematician at his table knows where you should be.
  {
   const int body=[]{ for(int b=0;b<kStoryNpcBodyCount;b++) if(kStoryNpcBodies[static_cast<std::size_t>(b)].quest==kRainQuest) return b; return -1; }();
   require(body>=0 && has(storyNpcBodyTalkText(body,s.quests,s.story.visits),"awning edge"),tag+": the mathematician points at the awning");
  }
  // Dry: nothing starts, the guide says when rain comes.
  setWeather(s,WeatherPhase::Clear);
  s.world.walkers[0]={-1.f,kRainSpoutZ}; for(int i=0;i<30;i++) s.step(idle(),1);
  require(!s.rainSurvey.active,tag+": no survey in the dry");
  require(has(s.explorationGuideText(1),"the gutters are dry") && has(s.explorationGuideText(1),"Rain gathers in about"),tag+": the guide says the gutters are dry and when rain comes");
  // Rain, away from the edge: still waiting; at the edge: it starts.
  setWeather(s,WeatherPhase::Rain);
  s.world.walkers[0]={0.f,4.f}; for(int i=0;i<10;i++) s.step(idle(),1);
  require(!s.rainSurvey.active && has(s.explorationGuideText(1),"it is raining"),tag+": raining, but nobody at the awning edge yet");
  for(int i=0;i<200 && !s.rainSurvey.active;i++) s.step(stickToward(s,-1.f,kRainSpoutZ),1);
  require(s.rainSurvey.active,tag+": walking to the awning edge in the rain starts the survey");
  require(has(s.explorationGoal(),"The Topology of Rain"),tag+": the survey owns the guide");
  for(int i=0;i<kRainLeadTicks+kRainSwellAt+2;i++) s.step(stickToward(s,s.world.walkers[0].x,kRainSpoutZ),1);
  require(has(s.explorationGoal(),"He calls spout") && has(s.explorationGoal(),"Water is swelling at spout"),tag+": the guide names his call and the swell");
  playSession(s,sc.style,12);
  require(rainLogged(s.quests),tag+": the run leaves a log");
  std::printf("  session %-16s caught %d of %d%s\n",tag.c_str(),rainCatches(s.quests),kRainDrips,rainFollowed(s.quests)?", followed his calls":"");
  // A bad rain is possible for a good player; survey again until it shows.
  int tries=1;
  while(rainEarnedOption(s.quests)!=sc.option && tries<6) {
   rainStartSurvey(s.quests);
   setWeather(s,WeatherPhase::Rain);
   s.world.walkers[0]={-1.f,kRainSpoutZ};
   for(int i=0;i<10 && !s.rainSurvey.active;i++) s.step(idle(),1);
   playSession(s,sc.style,12); ++tries;
  }
  require(rainEarnedOption(s.quests)==sc.option,tag+": the log earns "+sc.ending+" within "+std::to_string(tries)+" rains");
  // Back to the counter on the next visit: the debrief resolves it.
  s.world.walkers[0]={0.f,2.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kRainQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.rain.open() && s.storyQuests.rain.stage==RainStage::Debrief,tag+": the debrief opens");
  require(has(counterText(s),"Your log:"),tag+": the debrief reads the log");
  press(s,confirmOn());
  require(s.quests.stages[kRainQuest]==3 && s.quests.choices[kRainQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kRainQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  if(sc.option==0) require((s.quests.achievements&(1u<<2))!=0,tag+": Show him the log grants the Base Rate achievement");
  require(!rainQuestLive(s.quests),tag+": the quest is closed once told");
 }
 // Leaving mid-run (the counter) keeps no log, and the bowl stays for the next rain.
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kRainQuest);
  rainStartSurvey(s.quests); s.story.visits=clock;
  s.world.area=AreaId::Market; setWeather(s,WeatherPhase::Rain);
  s.world.walkers[0]={-1.f,kRainSpoutZ}; for(int i=0;i<200;i++) s.step(idle(),1);
  require(s.rainSurvey.active,"mid-run");
  s.leaveRainSurvey();
  require(!s.rainSurvey.active && rainSurveying(s.quests) && !rainLogged(s.quests),"leaving mid-run keeps no log and keeps the bowl");
  require(has(s.ambientText,"fifteen drops"),"the banner says the survey needs every drop");
  // A district crossing mid-run also ends it.
  for(int i=0;i<10 && !s.rainSurvey.active;i++) s.step(idle(),1);
  require(s.rainSurvey.active,"the next rain starts again at the edge");
  s.world.area=AreaId::Canal; s.step(idle(),1);
  require(!s.rainSurvey.active && !rainLogged(s.quests),"leaving the Market ends the run with no log");
 }
 std::cout<<"rain_survey: "<<checks<<" checks passed\n";
 return 0;
}
