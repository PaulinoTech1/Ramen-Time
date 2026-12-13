// The Ramen That Never Arrived (story quest 22): the courier's trail.
// The brief at the counter gives the one place on the order slip; each
// sighting in the world names the next, only the next one counts, and
// the bus shelter and the Exchange board keep hours. The debrief reads
// how far the trail was followed and resolves the ending it earned.
// Pinned here: the encoding and save round trip, order, the table and
// placement against the live routing at open and closed hours, the
// trail only while it is open, the modal, and every trail length end to
// end with its ending.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/unclaimed_bowl.h"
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kBowlQuest]==2 && storyAtBranch(kBowlQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kBowlQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kBowlQuest,"quest 22 is the pending counter branch");
 dismissCounterExtras(s);
}
static int openHourOf(const BowlSightingDef& d) { return d.openHour==d.closeHour?12:(d.openHour+((d.closeHour-d.openHour+24)%24)/2)%24; }
static int closedHourOf(const BowlSightingDef& d) { return (d.closeHour+1)%24; }
static void standAndPress(Session& s,int t,float ox=0.f,float oz=0.f,int hour=-1) {
 const auto& d=kBowlSightings[static_cast<std::size_t>(t)];
 s.clock.minuteOfDay=(hour>=0?hour:openHourOf(d))*60+5;
 s.world.area=d.area; s.world.walkers[0]={d.x+ox,d.z+oz};
 s.step(idle(),1); s.step(idle(),1);
 s.ambientText.clear(); s.ambientTextTicks=0;
 auto go=idle(); go[0].interact=true; s.step(go,1);
 s.step(idle(),1);
}
static std::unique_ptr<Session> following(int clock,bool liberated,int found) {
 auto sp=ready(); Session& s=*sp;
 if(liberated) { for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards(); }
 storySync(s.quests,clock,StoryTrigger::Counter);
 drainUntil(s.quests,s.progress,clock,kBowlQuest);
 bowlStartTrail(s.quests);
 for(int k=0;k<found;k++) bowlMarkSighting(s.quests,k);
 s.story.visits=clock;
 return sp;
}
int main() {
 require(validUnclaimedBowl(),"the quest 22 encoding fits the marks byte");
 require(validQuestRecords(),"the quest records validate with quest 22 as a chain quest");
 {
  QuestLog log; bowlStartTrail(log); bowlMarkSighting(log,0); bowlMarkSighting(log,2);
  require(bowlSightingsFound(log)==1,"a sighting out of order does not count");
  bowlMarkSighting(log,1);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(bowlFollowing(back) && bowlSightingsFound(back)==2,"the trail survives a save");
  bowlMarkSighting(back,1); require(bowlSightingsFound(back)==2,"a sighting counts once");
 }
 {
  std::set<int> areas;
  for(int k=0;k<kBowlSightingCount;k++) {
   const auto& d=kBowlSightings[static_cast<std::size_t>(k)];
   const std::string tag=d.name;
   areas.insert(static_cast<int>(d.area));
   require(d.area!=AreaId::Market && d.area!=AreaId::TechnocopiaLobby && d.area!=AreaId::TechnocopiaResearch,tag+": out in a district");
   require(std::abs(d.x)<kWalkBoundX && std::abs(d.z)<kWalkBoundZ,tag+": inside the walk bounds");
   for(const auto& c:kPropColliders) if(c.area==d.area) { const float dx=d.x-c.x,dz=d.z-c.z; require(dx*dx+dz*dz>(c.r+0.6f)*(c.r+0.6f),tag+": clear of prop colliders"); }
   for(const auto& v:kPantryVendors) if(v.area==d.area) require(std::hypot(d.x-v.x,d.z-v.z)>3.f,tag+": well away from the pantry vendor");
   for(const auto& r:kWave2Residents) if(r.area==d.area) require(std::hypot(d.x-r.x,d.z-r.z)>3.f,tag+": well away from the residents");
   for(const auto& t:kRecipeTraces) if(t.area==d.area) require(std::hypot(d.x-t.x,d.z-t.z)>3.f,tag+": well away from the recipe traces");
   for(const auto& e:kBrothEvidence) if(e.area==d.area) require(std::hypot(d.x-e.x,d.z-e.z)>3.f,tag+": well away from the broth evidence");
  }
  require(areas.size()==3,"three sightings, three districts");
  require(bowlSightingOpen(kBowlSightings[0],16) && bowlSightingOpen(kBowlSightings[0],22) && !bowlSightingOpen(kBowlSightings[0],23) && !bowlSightingOpen(kBowlSightings[0],9),"the shelter keeps the evening buses");
  require(bowlSightingOpen(kBowlSightings[2],6) && !bowlSightingOpen(kBowlSightings[2],18) && !bowlSightingOpen(kBowlSightings[2],2),"the Exchange board keeps the day");
  for(int h=0;h<24;h++) require(bowlSightingOpen(kBowlSightings[1],h),"the boathouse bench is there at every hour");
 }
 const int clock=branchClock();
 require(clock>0,"quest 22 reaches its branch at some counter visit");
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kBowlQuest);
  require(!bowlQuestLive(s.quests),"before the brief, the trail is not open");
  standAndPress(s,0);
  require(bowlSightingsFound(s.quests)==0 && !has(s.ambientText,"timetable"),"before the brief, the shelter holds nothing");
 }
 {
  auto sp=following(clock,false,0); Session& s=*sp;
  standAndPress(s,1);
  require(bowlSightingsFound(s.quests)==0 && !has(s.ambientText,"takeout"),"the boathouse is nothing until the shelter is found");
 }
 const float offs[9][2]={{0,0},{1.2f,0},{-1.2f,0},{0,1.2f},{0,-1.2f},{0.85f,0.85f},{-0.85f,0.85f},{0.85f,-0.85f},{-0.85f,-0.85f}};
 for(int k=0;k<kBowlSightingCount;k++) for(int lib=0;lib<2;lib++) for(int open=0;open<2;open++) {
  const auto& d=kBowlSightings[static_cast<std::size_t>(k)];
  if(!open && d.openHour==d.closeHour) continue;
  const int hour=open?openHourOf(d):closedHourOf(d);
  const std::string tag=std::string(d.name)+(lib?" (liberated)":" (occupied)")+(open?" open":" closed");
  for(const auto& o:offs) {
   auto sp=following(clock,lib!=0,k); Session& s=*sp;
   s.clock.minuteOfDay=hour*60+5;
   s.world.area=d.area; s.world.walkers[0]={d.x+o[0],d.z+o[1]};
   s.step(idle(),1); s.step(idle(),1);
   const std::string at=" at offset ("+std::to_string(o[0])+","+std::to_string(o[1])+")";
   const auto guide=s.explorationGuideText(1);
   require(has(guide,playerLabel(0)+": "+bowlSightingPrompt(k,open!=0)),tag+": the guide prompts the sighting"+at+"\n"+guide);
   standAndPress(s,k,o[0],o[1],hour);
   if(open) {
    require(bowlSightingsFound(s.quests)==k+1,tag+": the press follows the trail"+at+", got: "+s.ambientText.substr(0,100));
    require(s.ambientText.rfind(d.found,0)==0 && has(s.ambientText,std::to_string(k+1)+" of 3"),tag+": the banner tells what was found and the count");
    if(k+1<kBowlSightingCount) require(has(s.ambientText,kBowlSightings[static_cast<std::size_t>(k+1)].lead),tag+": the banner gives the next lead");
   } else {
    require(bowlSightingsFound(s.quests)==k && s.ambientText==d.closed,tag+": out of hours the spot says when to come back"+at+", got: "+s.ambientText.substr(0,100));
   }
  }
 }
 {
  QuestLog log; BowlModal m;
  const std::array<const char*,2> beats{{"b1","b2"}};
  m.begin(BowlStage::Brief);
  require(has(m.text(beats,log),kBowlSightings[0].lead),"the brief gives the first place");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==BowlOutcome::Closed && m.deferredAt==10 && !bowlFollowing(log),"Not now defers and opens nothing");
  m.begin(BowlStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==BowlOutcome::Started && bowlFollowing(log) && m.deferredAt==11,"Follow the ticket opens the trail and defers the debrief");
  bowlMarkSighting(log,0);
  m.begin(BowlStage::Debrief);
  const auto deb=m.text(beats,log);
  require(has(deb,"1 of 3") && has(deb,kBowlSightings[1].lead),"the debrief gives the count and the next lead");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log);
  r=m.step(confirmOn(),1,12,log);
  require(r==BowlOutcome::Closed && m.deferredAt==12,"Keep following defers");
  m.begin(BowlStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==BowlOutcome::Resolved && m.option==2,"one sighting earns Unclear");
  m.begin(BowlStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==BowlOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(BowlStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==BowlOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 struct Scenario { int found; int option; const char* ending; };
 const Scenario scenarios[]={{3,0,"A mundane explanation"},{2,2,"Unclear"},{1,2,"Unclear"},{0,1,"A sad ending"}};
 for(const auto& sc:scenarios) {
  const std::string tag="trail followed "+std::to_string(sc.found)+" of 3";
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.bowl.open() && s.storyQuests.bowl.stage==BowlStage::Brief,tag+": the brief opens at the counter");
  const auto counterText=storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.bowl);
  require(has(counterText,kBowlSightings[0].lead),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(bowlQuestLive(s.quests) && !s.storyQuests.bowl.open(),tag+": the trail is open");
  require(has(storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.bowl),"napkin"),tag+": the counter says to go and follow it");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  for(int k=0;k<sc.found;k++) standAndPress(s,k);
  require(bowlSightingsFound(s.quests)==sc.found,tag+": followed in the world");
  s.world.area=AreaId::Market; s.world.walkers[0]={0.f,2.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kBowlQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.bowl.open() && s.storyQuests.bowl.stage==BowlStage::Debrief,tag+": the debrief opens");
  press(s,confirmOn());
  require(s.quests.stages[kBowlQuest]==3 && s.quests.choices[kBowlQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kBowlQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!bowlQuestLive(s.quests),tag+": the trail is closed once told");
  std::printf("  %-30s -> %s\n",tag.c_str(),sc.ending);
 }
 std::cout<<"unclaimed_bowl: "<<checks<<" checks passed\n";
 return 0;
}
