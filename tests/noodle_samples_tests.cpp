// The Last Noodle (story quest 5): field samples. The brief at the
// counter sends the party to the four City Pantry noodle makers; each
// hands over a sample with their usual gift, only in their hours. Abe's
// knotted noodle is in none of the student's categories. The debrief
// resolves the ending the samples earned. Pinned here: the encoding
// and save round trip, samples only while the quest is open and only
// from open stalls, the guide hint, the modal, and every kind of
// sample set end to end with its ending.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/noodle_samples.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kNoodleQuest]==2 && storyAtBranch(kNoodleQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kNoodleQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kNoodleQuest,"quest 5 is the pending counter branch");
 dismissCounterExtras(s);
}
static int openHourOf(int vendor) {
 const auto& v=kPantryVendors[static_cast<std::size_t>(vendor)];
 return (v.openHour+((v.closeHour-v.openHour+24)%24)/2)%24;
}
static void askVendor(Session& s,int vendor,int hour=-1) {
 const auto& v=kPantryVendors[static_cast<std::size_t>(vendor)];
 s.clock.minuteOfDay=(hour>=0?hour:openHourOf(vendor))*60+5;
 s.world.area=v.area; s.world.walkers[0]={v.x,v.z+0.9f};
 s.step(idle(),1); s.step(idle(),1);
 s.ambientText.clear(); s.ambientTextTicks=0;
 auto go=idle(); go[0].interact=true; s.step(go,1);
 s.step(idle(),1);
}
static std::unique_ptr<Session> collecting(int clock) {
 auto sp=ready(); Session& s=*sp;
 storySync(s.quests,clock,StoryTrigger::Counter);
 drainUntil(s.quests,s.progress,clock,kNoodleQuest);
 noodleStartCollecting(s.quests);
 s.story.visits=clock;
 return sp;
}
int main() {
 require(validNoodleSamples(),"the quest 5 encoding fits the marks byte and every maker makes noodles");
 require(validQuestRecords(),"the quest records validate with quest 5 as a chain quest");
 {
  QuestLog log; noodleStartCollecting(log); noodleTakeSample(log,0); noodleTakeSample(log,kKnotSample);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(noodleCollecting(back) && noodleSamplesHeld(back)==2 && noodleSampleHeld(back,kKnotSample),"the samples survive a save");
 }
 const int clock=branchClock();
 require(clock>0,"quest 5 reaches its branch at some counter visit");
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kNoodleQuest);
  askVendor(s,kNoodleSamples[0].vendor);
  require(noodleSamplesHeld(s.quests)==0 && !has(s.ambientText,"Sample for the student"),"before the brief, a maker gives no sample");
 }
 for(int k=0;k<kNoodleSampleCount;k++) {
  const int vendor=kNoodleSamples[static_cast<std::size_t>(k)].vendor;
  const auto& v=kPantryVendors[static_cast<std::size_t>(vendor)];
  const std::string tag=v.name;
  {
   auto sp=collecting(clock); Session& s=*sp;
   const int hour=openHourOf(vendor);
   s.clock.minuteOfDay=hour*60+5; s.world.area=v.area; s.world.walkers[0]={v.x,v.z+0.9f};
   s.step(idle(),1); s.step(idle(),1);
   require(has(s.explorationGuideText(1),"The student wants a sample."),tag+": the guide says the student wants a sample");
   askVendor(s,vendor,hour);
   require(noodleSampleHeld(s.quests,k) && noodleSamplesHeld(s.quests)==1,tag+": an open stall hands over the sample, got: "+s.ambientText.substr(0,120));
   require(has(s.ambientText,kNoodleSamples[static_cast<std::size_t>(k)].found) && has(s.ambientText,"1 of 4"),tag+": the banner tells the folds and the count");
   s.step(idle(),1); s.step(idle(),1);
   require(!has(s.explorationGuideText(1),"The student wants a sample."),tag+": the hint goes once the sample is held");
   askVendor(s,vendor,hour);
   require(noodleSamplesHeld(s.quests)==1 && !has(s.ambientText,"Sample for the student"),tag+": a maker gives one sample, once");
  }
  {
   auto sp=collecting(clock); Session& s=*sp;
   askVendor(s,vendor,(v.closeHour+1)%24);
   require(!noodleSampleHeld(s.quests,k) && s.ambientText==v.closedLine,tag+": a closed stall gives nothing and says when to come back");
  }
 }
 {
  auto sp=collecting(clock); Session& s=*sp;
  for(int v=0;v<kPantryVendorCount;v++) {
   bool sampleMaker=false; for(const auto& d:kNoodleSamples) sampleMaker=sampleMaker || d.vendor==v;
   if(sampleMaker || kPantryVendors[static_cast<std::size_t>(v)].hours!=PantryHours::Window) continue;
   askVendor(s,v);
   require(noodleSamplesHeld(s.quests)==0,std::string(kPantryVendors[static_cast<std::size_t>(v)].name)+": a broth maker gives no noodle sample");
  }
 }
 {
  QuestLog log; NoodleModal m;
  const std::array<const char*,3> beats{{"b1","b2","b3"}};
  m.begin(NoodleStage::Brief);
  const auto brief=m.text(beats,log);
  for(const auto& d:kNoodleSamples) require(has(brief,d.where),"the brief names every maker");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==NoodleOutcome::Closed && m.deferredAt==10 && !noodleCollecting(log),"Not now defers and opens nothing");
  m.begin(NoodleStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==NoodleOutcome::Started && noodleCollecting(log) && m.deferredAt==11,"Collect samples opens the quest and defers the debrief");
  noodleTakeSample(log,1);
  m.begin(NoodleStage::Debrief);
  const auto deb=m.text(beats,log);
  require(has(deb,"1 of the 4") && has(deb,kNoodleSamples[3].where) && !has(deb,kNoodleSamples[1].where),"the debrief lists what is held and what is still out there");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log);
  r=m.step(confirmOn(),1,12,log);
  require(r==NoodleOutcome::Closed && m.deferredAt==12,"Keep collecting defers");
  m.begin(NoodleStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==NoodleOutcome::Resolved && m.option==1,"one sample earns the shelter ending");
  m.begin(NoodleStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==NoodleOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(NoodleStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==NoodleOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 struct Scenario { int bits; int option; const char* ending; };
 const Scenario scenarios[]={{15,0,"Boundaries are ambiguous; that is fine"},{8,0,"Boundaries are ambiguous; that is fine"},{7,2,"It becomes the official standard"},{3,2,"It becomes the official standard"},{1,1,"The taxonomy was a shelter"},{0,1,"The taxonomy was a shelter"}};
 for(const auto& sc:scenarios) {
  std::string tag="samples";
  for(int k=0;k<kNoodleSampleCount;k++) if((sc.bits&(1<<k))!=0) tag+=std::string(" +")+kPantryVendors[static_cast<std::size_t>(kNoodleSamples[static_cast<std::size_t>(k)].vendor)].name;
  if(sc.bits==0) tag+=" none";
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.noodle.open() && s.storyQuests.noodle.stage==NoodleStage::Brief,tag+": the brief opens at the counter");
  const auto counterText=storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.noodle);
  require(has(counterText,kNoodleSamples[0].where),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(noodleQuestLive(s.quests) && !s.storyQuests.noodle.open(),tag+": collecting");
  require(has(storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.noodle),"sample bags"),tag+": the counter says to go and collect");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  for(int k=0;k<kNoodleSampleCount;k++) if((sc.bits&(1<<k))!=0) askVendor(s,kNoodleSamples[static_cast<std::size_t>(k)].vendor);
  require(noodleSampleBits(s.quests)==sc.bits,tag+": collected in the world");
  s.world.area=AreaId::Market; s.world.walkers[0]={0.f,2.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kNoodleQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.noodle.open() && s.storyQuests.noodle.stage==NoodleStage::Debrief,tag+": the debrief opens");
  press(s,confirmOn());
  require(s.quests.stages[kNoodleQuest]==3 && s.quests.choices[kNoodleQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kNoodleQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!noodleQuestLive(s.quests),tag+": the quest is closed once told");
  std::printf("  %-50s -> %s\n",tag.c_str(),sc.ending);
 }
 std::cout<<"noodle_samples: "<<checks<<" checks passed\n";
 return 0;
}
