// The Recipe of Someone Who Is Gone (story quest 20): a search through
// the city for four traces of a dish. The brief at the counter gives
// the chef's four memories of where it came from (places, not
// markers); each trace is an object in a district, found by walking
// there and pressing Confirm; the debrief at the counter resolves the
// ending the traces earned. Pinned here:
//  - the encoding fits the marks byte (branch step mask 3, traces in
//    bits 4..7, result 0) and survives a save round trip;
//  - the table: one trace per district, inside the walk bounds, clear
//    of prop colliders, pantry vendors and Wave 2 residents;
//  - placement against the live routing and guide prompt, bosses
//    alive and beaten, at several hours;
//  - traces exist only while the search is on, and each counts once;
//  - the modal: Not now and Keep looking defer, the debrief lists what
//    was found and what is still out there, the ending is earned;
//  - the Session end to end at 4, 3, 1 and 0 traces.
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
#include "../gameplay/recipe_trail.h"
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
 for(int c=0;c<200;c++) { QuestLog log; storySync(log,c,StoryTrigger::Counter); if(log.stages[kRecipeQuest]==2 && storyAtBranch(kRecipeQuest,c,log)) return c; }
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
 drainUntil(s.quests,s.progress,clock,kRecipeQuest);
 require(storyPendingQuest(s.quests,clock,StoryTrigger::Counter)==kRecipeQuest,"quest 20 is the pending counter branch");
 dismissCounterExtras(s);
}
// Stand on a trace in the world and press Confirm.
static void standAndPress(Session& s,int t,float ox=0.f,float oz=0.f) {
 const auto& d=kRecipeTraces[static_cast<std::size_t>(t)];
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
 drainUntil(s.quests,s.progress,clock,kRecipeQuest);
 recipeStartSearch(s.quests);
 s.story.visits=clock;
 return sp;
}
int main() {
 // --- Encoding ---
 require(validRecipeTrail(),"the quest 20 encoding fits the marks byte");
 require(validQuestRecords(),"the quest records validate with quest 20 as a chain quest");
 {
  QuestLog log; recipeStartSearch(log); recipeMarkTrace(log,0); recipeMarkTrace(log,2);
  QuestLog back; require(loadQuests(saveQuests(log),back),"save round trip loads");
  require(recipeSearching(back) && recipeTracesFound(back)==2 && recipeTraceFound(back,0) && recipeTraceFound(back,2) && !recipeTraceFound(back,1),"the search and its traces survive a save");
  recipeMarkTrace(back,0); require(recipeTracesFound(back)==2,"a trace counts once");
  recipeStartSearch(back); require(recipeTracesFound(back)==2,"starting again keeps what was found");
 }
 // --- The table ---
 {
  std::set<int> areas;
  for(int t=0;t<kRecipeTraceCount;t++) {
   const auto& d=kRecipeTraces[static_cast<std::size_t>(t)];
   const std::string tag=d.name;
   areas.insert(static_cast<int>(d.area));
   require(d.area!=AreaId::Market && d.area!=AreaId::TechnocopiaLobby && d.area!=AreaId::TechnocopiaResearch,tag+": out in a district");
   require(std::abs(d.x)<kWalkBoundX && std::abs(d.z)<kWalkBoundZ,tag+": inside the walk bounds");
   for(const auto& c:kPropColliders) if(c.area==d.area) { const float dx=d.x-c.x,dz=d.z-c.z; require(dx*dx+dz*dz>(c.r+0.6f)*(c.r+0.6f),tag+": clear of prop colliders"); }
   for(const auto& v:kPantryVendors) if(v.area==d.area) require(std::hypot(d.x-v.x,d.z-v.z)>3.f,tag+": well away from the pantry vendor");
   for(const auto& r:kWave2Residents) if(r.area==d.area) require(std::hypot(d.x-r.x,d.z-r.z)>3.f,tag+": well away from the residents");
   require(has(recipeTracePrompt(t),d.name),tag+": the prompt names the object");
  }
  require(areas.size()==4,"four traces, four districts");
 }
 const int clock=branchClock();
 require(clock>0,"quest 20 reaches its branch at some counter visit");
 // --- No search, no traces ---
 {
  auto sp=ready(); Session& s=*sp;
  storySync(s.quests,clock,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock,kRecipeQuest);
  require(!recipeQuestLive(s.quests),"before the brief, the search is not on");
  standAndPress(s,0);
  require(recipeTracesFound(s.quests)==0 && !has(s.ambientText,"green with age"),"before the brief, a trace spot holds nothing");
  require(!has(s.explorationGuideText(1),recipeTracePrompt(0)),"and prompts nothing");
 }
 // --- Placement against the live routing ---
 const float offs[9][2]={{0,0},{1.2f,0},{-1.2f,0},{0,1.2f},{0,-1.2f},{0.85f,0.85f},{-0.85f,0.85f},{0.85f,-0.85f},{-0.85f,-0.85f}};
 for(int t=0;t<kRecipeTraceCount;t++) for(int lib=0;lib<2;lib++) for(int hour:{2,9,14,20}) {
  const auto& d=kRecipeTraces[static_cast<std::size_t>(t)];
  const std::string tag=std::string(d.name)+(lib?" (liberated)":" (occupied)")+" at "+std::to_string(hour)+":00";
  for(const auto& o:offs) {
   auto sp=searching(clock,lib!=0); Session& s=*sp;
   s.clock.minuteOfDay=hour*60+5;
   s.world.area=d.area; s.world.walkers[0]={d.x+o[0],d.z+o[1]};
   s.step(idle(),1); s.step(idle(),1);
   const std::string at=" at offset ("+std::to_string(o[0])+","+std::to_string(o[1])+")";
   const auto guide=s.explorationGuideText(1);
   require(has(guide,playerLabel(0)+": "+recipeTracePrompt(t)),tag+": the guide prompts the trace"+at+"\n"+guide);
   standAndPress(s,t,o[0],o[1]);
   require(recipeTraceFound(s.quests,t) && recipeTracesFound(s.quests)==1,tag+": the press finds the trace"+at+", got: "+s.ambientText.substr(0,100));
   require(s.ambientText.rfind(d.found,0)==0 && has(s.ambientText,"1 of 4"),tag+": the banner tells what was found and the count");
  }
 }
 // A found trace is gone; pressing again finds nothing new.
 {
  auto sp=searching(clock,true); Session& s=*sp;
  standAndPress(s,1);
  require(recipeTracesFound(s.quests)==1,"the board is found");
  standAndPress(s,1);
  require(recipeTracesFound(s.quests)==1 && !has(s.ambientText,"SHOYU 5c"),"a found trace is gone from the street");
  require(!has(s.explorationGuideText(1),recipeTracePrompt(1)),"and no longer prompts");
 }
 // --- The modal ---
 {
  QuestLog log; RecipeModal m;
  const std::array<const char*,2> beats{{"b1","b2"}};
  m.begin(RecipeStage::Brief);
  const auto brief=m.text(beats,log);
  for(const auto& d:kRecipeTraces) require(has(brief,d.memory),"the brief gives every memory");
  require(has(brief,"Go looking") && has(brief,"Not now"),"the brief offers the search");
  m.step(idle(),1,10,log); m.step(stick(1.f),1,10,log); m.step(idle(),1,10,log);
  auto r=m.step(confirmOn(),1,10,log);
  require(r==RecipeOutcome::Closed && m.deferredAt==10 && !recipeSearching(log),"Not now defers and starts nothing");
  m.begin(RecipeStage::Brief); m.step(idle(),1,11,log); r=m.step(confirmOn(),1,11,log);
  require(r==RecipeOutcome::SearchStarted && recipeSearching(log) && !m.open() && m.deferredAt==11,"Go looking starts the search and defers the debrief to the next visit");
  recipeMarkTrace(log,3);
  m.begin(RecipeStage::Debrief);
  const auto deb=m.text(beats,log);
  require(has(deb,"1 of the 4") && has(deb,kRecipeTraces[3].name),"the debrief names what was found");
  for(int t=0;t<3;t++) require(has(deb,kRecipeTraces[static_cast<std::size_t>(t)].memory),"the debrief lists what is still out there");
  m.step(idle(),1,12,log); m.step(stick(1.f),1,12,log); m.step(idle(),1,12,log);
  r=m.step(confirmOn(),1,12,log);
  require(r==RecipeOutcome::Closed && m.deferredAt==12,"Keep looking defers");
  m.begin(RecipeStage::Debrief); m.step(idle(),1,13,log); r=m.step(confirmOn(),1,13,log);
  require(r==RecipeOutcome::Resolved && m.option==2,"one trace earns The original is gone");
  // Joiner and host rules.
  m.begin(RecipeStage::Brief); auto j=idle(3); j[1].interact=true; r=m.step(j,3,14,log);
  require(r==RecipeOutcome::Open,"a joiner holding Confirm does not decide");
  m.begin(RecipeStage::Brief); m.step(idle(3),3,14,log); auto g=idle(3); g[1].interact=true; r=m.step(g,3,14,log,0);
  require(r==RecipeOutcome::Open,"a guest's Confirm does not decide for the host");
  m.begin(RecipeStage::Brief); m.stage=static_cast<RecipeStage>(9); m.step(idle(),1,15,log);
  m.begin(RecipeStage::Brief); auto b=idle(); b[0].dodge=true; m.step(idle(),1,15,log); r=m.step(b,1,15,log);
  require(r==RecipeOutcome::Closed && m.deferredAt==15,"Circle backs out like Not now");
 }
 // --- Session end to end ---
 struct Scenario { int found; int option; const char* ending; };
 const Scenario scenarios[]={{4,1,"A new recipe"},{3,0,"An approximation"},{2,0,"An approximation"},{1,2,"The original is gone"},{0,2,"The original is gone"}};
 for(const auto& sc:scenarios) {
  const std::string tag=std::to_string(sc.found)+" traces";
  auto sp=ready(); Session& s=*sp;
  for(auto& b:s.bossProgress.bosses) b.defeated=true; s.refreshGateGuards();
  counterAt(s,clock);
  press(s,idle());
  require(s.storyQuests.recipe.open() && s.storyQuests.recipe.stage==RecipeStage::Brief,tag+": the brief opens at the counter");
  const auto counterText=storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,&s.storyQuests.recipe);
  require(has(counterText,kRecipeTraces[0].memory),tag+": the counter shows the brief");
  press(s,confirmOn());
  require(recipeQuestLive(s.quests) && !s.storyQuests.recipe.open(),tag+": Go looking starts the search");
  const auto after=storyText(s.quests,s.story.visits,StoryTrigger::Counter,false,0,nullptr,nullptr,nullptr,nullptr,480,nullptr,nullptr,nullptr,&s.storyQuests.recipe);
  require(has(after,"napkin"),tag+": the counter says to go and look");
  require(!s.counterStoryWaiting(),tag+": the deferred branch does not hold the party at the counter");
  require(s.beginExploration(1),tag+": the party can leave the counter");
  for(int t=0;t<sc.found;t++) standAndPress(s,t);
  require(recipeTracesFound(s.quests)==sc.found,tag+": found in the world");
  if(sc.found==4) require(has(s.ambientText,"That is all of them"),tag+": the last trace says so");
  s.world.area=AreaId::Market; s.world.walkers[0]={0.f,2.f}; for(int i=0;i<4;i++) s.step(idle(),1);
  require(s.openCounter(),tag+": back to the counter");
  s.story.visits=clock+1; storySync(s.quests,clock+1,StoryTrigger::Counter); drainUntil(s.quests,s.progress,clock+1,kRecipeQuest); dismissCounterExtras(s);
  press(s,idle());
  require(s.storyQuests.recipe.open() && s.storyQuests.recipe.stage==RecipeStage::Debrief,tag+": the debrief opens");
  press(s,confirmOn());
  require(s.quests.stages[kRecipeQuest]==3 && s.quests.choices[kRecipeQuest]==static_cast<std::uint8_t>(sc.option+1),tag+": the quest completes with the earned ending");
  require(std::string(storyOption(kRecipeQuest,sc.option)->text)==sc.ending,tag+": the ending is "+sc.ending);
  require(!recipeQuestLive(s.quests) && nearestRecipeTrace(s.quests,kRecipeTraces[3].area,kRecipeTraces[3].x,kRecipeTraces[3].z)<0,tag+": the traces are gone once the quest is told");
  std::printf("  %-10s -> %s\n",tag.c_str(),sc.ending);
 }
 std::cout<<"recipe_trail: "<<checks<<" checks passed\n";
 return 0;
}
