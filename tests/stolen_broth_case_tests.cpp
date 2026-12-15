// The Stolen Broth (story quest 8): a chemistry case. The brief at the
// counter gives three leads; the rival's broth (an evening cart), the
// supplier's bones (an early-morning dock) and the old employee's
// notes (a bench box, any hour) are gathered in the world; the
// lab-bench debrief reads what was brought and resolves the ending the
// evidence earned. Pinned here: the encoding and save round trip, the
// table and placement against the live routing at open and closed
// hours, evidence only while the case is open, the modal, and every
// combination of evidence end to end with its ending and reward.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/stolen_broth_case.h"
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kBrothCaseQuest]==2 && storyAtBranch(kBrothCaseQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kBrothCaseQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kBrothCaseQuest,"quest 20 is the pending counter branch");
 dismissCounterExtras(s);
}
// Stand on a piece of evidence in the world, in its hours, and press Confirm.
static int openHourOf(const BrothEvidenceDef& d) { return d.openHour==d.closeHour?12:(d.openHour+((d.closeHour-d.openHour+24)%24)/2)%24; }
static int closedHourOf(const BrothEvidenceDef& d) { return (d.closeHour+1)%24; }
static void standAndPress(Session& s,int t,float ox=0.f,float oz=0.f,int hour=-1) {
 const auto& d=kBrothEvidence[static_cast<std::size_t>(t)];
 s.clock.minuteOfDay=(hour>=0?hour:openHourOf(d))*60+5;
 s.world.area=d.area; s.world.walkers[0]={d.x+ox,d.z+oz};
 s.step(idle(),1); s.step(idle(),1);
 s.ambientText.clear(); s.ambientTextTicks=0;
 auto go=idle(); go[0].interact=true; s.step(go,1);
 s.step(idle(),1);
}
static std::unique_ptr<Session> searching(int clock,bool liberated) {
 auto sp=ready(); Session& s=*sp;
 if(liberated) { for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards(); }
 storySync(s.quests,clock,StoryTrigger::Counter);
 drainUntil(s.quests,s.progress,clock,kBrothCaseQuest);
 brothCaseStart(s.quests);
 s.story.visits=clock;
 return sp;
}
int main() {
 require(validBrothCase(),"the quest 8 encoding fits the marks byte");
 require(validQuestRecords(),"the quest records validate with quest 8 as a chain quest");
 {
  QuestLog log; brothCaseStart(log); brothCaseTake(log,kRivalBroth); brothCaseTake(log,kEmployeeNotes);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(brothCaseInvestigating(back) && brothEvidenceCountHeld(back)==2 && brothEvidenceHeld(back,kRivalBroth) && !brothEvidenceHeld(back,kSupplierBones),"the case and its evidence survive a save");
  brothCaseTake(back,kRivalBroth); require(brothEvidenceCountHeld(back)==2,"evidence counts once");
 }
 {
  std::set<int> areas;
  for(int e=0;e<kBrothEvidenceCount;e++) {
   const auto& d=kBrothEvidence[static_cast<std::size_t>(e)];
   const std::string tag=d.name;
   areas.insert(static_cast<int>(d.area));
   require(d.area!=AreaId::Market && d.area!=AreaId::TechnocopiaLobby && d.area!=AreaId::TechnocopiaResearch,tag+": out in a district");
   require(std::abs(d.x)<kWalkBoundX && std::abs(d.z)<kWalkBoundZ,tag+": inside the walk bounds");
   for(const auto& c:kPropColliders) if(c.area==d.area) { const float dx=d.x-c.x,dz=d.z-c.z; require(dx*dx+dz*dz>(c.r+0.6f)*(c.r+0.6f),tag+": clear of prop colliders"); }
   for(const auto& v:kPantryVendors) if(v.area==d.area) require(std::hypot(d.x-v.x,d.z-v.z)>3.f,tag+": well away from the pantry vendor");
   for(const auto& r:kWave2Residents) if(r.area==d.area) require(std::hypot(d.x-r.x,d.z-r.z)>3.f,tag+": well away from the residents");
   for(const auto& t:kRecipeTraces) if(t.area==d.area) require(std::hypot(d.x-t.x,d.z-t.z)>3.f,tag+": well away from the recipe traces");
   if(d.openHour!=d.closeHour) require(std::string(d.closed).find(std::to_string(d.openHour>12?d.openHour-12:d.openHour))!=std::string::npos,tag+": the closed sign says when to come back");
  }
  require(areas.size()==3,"three pieces, three districts");
  require(brothEvidenceOpen(kBrothEvidence[0],17) && brothEvidenceOpen(kBrothEvidence[0],22) && !brothEvidenceOpen(kBrothEvidence[0],23) && !brothEvidenceOpen(kBrothEvidence[0],12),"the cart keeps 5 PM to 11 PM");
  require(brothEvidenceOpen(kBrothEvidence[1],5) && !brothEvidenceOpen(kBrothEvidence[1],10) && !brothEvidenceOpen(kBrothEvidence[1],20),"the dock keeps 5 AM to 10 AM");
  for(int h=0;h<24;h++) require(brothEvidenceOpen(kBrothEvidence[2],h),"the bench box is there at every hour");
 }
 const int clock=branchClock();
 require(clock>0,"quest 8 reaches its branch at some counter visit");
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kBrothCaseQuest);
  require(!brothCaseLive(s.quests),"before the brief, the case is not open");
  standAndPress(s,kEmployeeNotes);
  require(brothEvidenceCountHeld(s.quests)==0 && !has(s.ambientText,"tin box"),"before the brief, the bench holds nothing");
 }
 const float offs[9][2]={{0,0},{1.2f,0},{-1.2f,0},{0,1.2f},{0,-1.2f},{0.85f,0.85f},{-0.85f,0.85f},{0.85f,-0.85f},{-0.85f,-0.85f}};
 for(int e=0;e<kBrothEvidenceCount;e++) for(int lib=0;lib<2;lib++) for(int open=0;open<2;open++) {
  const auto& d=kBrothEvidence[static_cast<std::size_t>(e)];
  if(!open && d.openHour==d.closeHour) continue;
  const int hour=open?openHourOf(d):closedHourOf(d);
  const std::string tag=std::string(d.name)+(lib?" (liberated)":" (occupied)")+(open?" open":" closed");
  for(const auto& o:offs) {
   auto sp=searching(clock,lib!=0); Session& s=*sp;
   s.clock.minuteOfDay=hour*60+5;
   s.world.area=d.area; s.world.walkers[0]={d.x+o[0],d.z+o[1]};
   s.step(idle(),1); s.step(idle(),1);
   const std::string at=" at offset ("+std::to_string(o[0])+","+std::to_string(o[1])+")";
   const auto guide=s.explorationGuideText(1);
   require(has(guide,playerLabel(0)+": "+brothEvidencePrompt(e,open!=0)),tag+": the guide prompts the evidence"+at+"\n"+guide);
   standAndPress(s,e,o[0],o[1],hour);
   if(open) {
    require(brothEvidenceHeld(s.quests,e) && brothEvidenceCountHeld(s.quests)==1,tag+": the press takes it"+at+", got: "+s.ambientText.substr(0,100));
    require(s.ambientText.rfind(d.found,0)==0 && has(s.ambientText,"1 of 3"),tag+": the banner tells what was taken and the count");
   } else {
    require(!brothEvidenceHeld(s.quests,e) && s.ambientText==d.closed,tag+": out of hours the spot says when to come back"+at+", got: "+s.ambientText.substr(0,100));
   }
  }
 }
 {
  QuestLog log; BrothCaseModal m;
  const std::array<const char*,3> beats{{"b1","b2","b3"}};
  m.begin(BrothCaseStage::Brief);
  const auto brief=m.text(beats,log);
  for(const auto& d:kBrothEvidence) require(has(brief,d.lead),"the brief gives every lead");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==BrothCaseOutcome::Closed && m.deferredAt==10 && !brothCaseInvestigating(log),"Not now defers and opens nothing");
  m.begin(BrothCaseStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==BrothCaseOutcome::Started && brothCaseInvestigating(log) && m.deferredAt==11,"Take the case opens it and defers the debrief");
  m.begin(BrothCaseStage::Debrief);
  require(has(m.text(beats,log),"nothing to put next to it"),"an empty bench says so");
  brothCaseTake(log,kRivalBroth);
  const auto deb=m.text(beats,log);
  require(has(deb,kBrothEvidence[0].lab) && has(deb,kBrothEvidence[1].lead) && has(deb,kBrothEvidence[2].lead),"the bench reads what is held and lists what is still out there");
  brothCaseTake(log,kEmployeeNotes);
  require(has(m.text(beats,log),"cloudy where his is clear"),"broth and notes together show the missing step");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log);
  r=m.step(confirmOn(),1,12,log);
  require(r==BrothCaseOutcome::Closed && m.deferredAt==12,"Keep gathering defers");
  m.begin(BrothCaseStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==BrothCaseOutcome::Resolved && m.option==1,"broth and notes without the bones earn betrayal");
  m.begin(BrothCaseStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==BrothCaseOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(BrothCaseStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==BrothCaseOutcome::Open,"a guest's Confirm does not decide for the host");
 }
 struct Scenario { int bits; int option; const char* ending; bool shoyu; };
 const Scenario scenarios[]={
  {7,0,"Reconciliation and licensing",true},{5,1,"It was betrayal",false},{3,3,"The recipe becomes universal",true},
  {1,2,"Insufficient evidence",false},{6,2,"Insufficient evidence",false},{0,2,"Insufficient evidence",false}};
 for(const auto& sc:scenarios) {
  std::string tag="evidence";
  for(int e=0;e<kBrothEvidenceCount;e++) if((sc.bits&(1<<e))!=0) tag+=std::string(" +")+kBrothEvidence[static_cast<std::size_t>(e)].name;
  if(sc.bits==0) tag+=" none";
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.brothCase.open() && s.storyQuests.brothCase.stage==BrothCaseStage::Brief,tag+": the brief opens at the counter");
  const auto counterText=storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.brothCase);
  require(has(counterText,kBrothEvidence[0].lead),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(brothCaseLive(s.quests) && !s.storyQuests.brothCase.open(),tag+": the case is open");
  require(has(storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,nullptr,&s.storyQuests.brothCase),"receipt"),tag+": the counter says to go and gather");
  require(!s.counterStoryWaiting() && s.beginExploration(1),tag+": the party can leave the counter");
  for(int e=0;e<kBrothEvidenceCount;e++) if((sc.bits&(1<<e))!=0) standAndPress(s,e);
  require(brothEvidenceBits(s.quests)==sc.bits,tag+": gathered in the world");
  s.world.area=AreaId::Market; s.world.walkers[0]={0.f,2.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kBrothCaseQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.brothCase.open() && s.storyQuests.brothCase.stage==BrothCaseStage::Debrief,tag+": the lab bench opens");
  press(s,confirmOn());
  require(s.quests.stages[kBrothCaseQuest]==3 && s.quests.choices[kBrothCaseQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kBrothCaseQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(((s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::OpenBroth)))!=0)==sc.shoyu,tag+": Supplier's Shoyu only for the endings that grant it");
  require(!brothCaseLive(s.quests),tag+": the case is closed once told");
  std::printf("  %-70s -> %s\n",tag.c_str(),sc.ending);
 }
 std::cout<<"stolen_broth_case: "<<checks<<" checks passed\n";
 return 0;
}
