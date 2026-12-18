// The Ramen That Saved the Restaurant (story quest 15): a playable chain.
// Taste, cook a signature bowl, enter the competition. Event-gated, not
// visit-gated. The bittersweet Closure ending stays possible; Recovery
// needs a Solid-or-better entry bowl. The Regular's Shoyu granted exactly once.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static std::array<ramen::Input,12> inputWith(bool interact,float z=0.f) { std::array<ramen::Input,12> in{}; in[0].connected=true; in[0].interact=interact; in[0].z=z; return in; }
static std::array<ramen::Input,12> idle(unsigned presence=15) { std::array<ramen::Input,12> in{}; for(unsigned i=0;i<4;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static std::array<ramen::Input,12> withConfirm(unsigned player=0,unsigned presence=15) { auto in=idle(presence); in[player].interact=true; return in; }
static ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
// Resolve every earlier branch with its first option that needs no
// victory, stopping when the wanted quest is pending. Mirrors story_tests.
static void drainUntil(ramen::QuestLog& log,ramen::CampaignProgress& progress,int clock,ramen::StoryTrigger trigger,int want) {
 for(int i=0;i<24;i++) {
  const int quest=ramen::storyPendingQuest(log,clock,trigger);
  if(quest<0) { require(false,"drain ran out of pending branches"); return; }
  if(quest==want) return;
  bool done=false;
  for(int o=0;o<ramen::storyOptionCount(quest);o++) {
   const auto* opt=ramen::storyOption(quest,o);
   if(opt!=nullptr && opt->needsVictory) continue;
   if(ramen::storyChoose(log,progress,quest,o,clock,false)) { done=true; break; }
  }
  require(done,"drain resolves an earlier branch");
 }
 require(false,"drain did not reach the wanted branch");
}
static std::array<const char*,3> beats15() {
 const auto* rec=ramen::questRecord(15);
 return {{ramen::questStage(*rec,0)->text,ramen::questStage(*rec,1)->text,ramen::questStage(*rec,2)->text}};
}
static std::array<const char*,4> options15() {
 const auto* rec=ramen::questRecord(15);
 const auto* branch=ramen::questStage(*rec,rec->dialogueHooks.branchStage);
 const auto off=static_cast<std::size_t>(branch->optionsOffset);
 return {{ramen::kQuestOptions[off].text,ramen::kQuestOptions[off+1].text,ramen::kQuestOptions[off+2].text,ramen::kQuestOptions[off+3].text}};
}
int main() {
 using namespace ramen;
 require(validRestaurantQuest(),"restaurant chain encoding fits the one scratch byte");
 require(validQuestRecords(),"story quest records still valid with the restaurant chain");
 // --- Chain state helpers ---
 {
  QuestLog log;
  require(restaurantChainStep(log)==0 && !restaurantEntrySolid(log),"chain starts at Discover, no solid entry");
  restaurantSetTasted(log);
  require(restaurantChainStep(log)==1 && !restaurantEntrySolid(log),"tasting advances to step 1");
  restaurantSetEntered(log,true);
  require(restaurantChainStep(log)==2 && restaurantEntrySolid(log),"entering with a solid bowl sets step 2 + solid flag");
  restaurantSetEntered(log,false);
  require(restaurantChainStep(log)==2 && !restaurantEntrySolid(log),"entering with a weak bowl sets step 2, no solid flag");
 }
 // --- Modal unit: Taste -> Help -> Enter -> Branch, with deferral ---
 {
  QuestLog log; RestaurantModal m;
  require(!m.open(),"restaurant modal starts closed");
  m.begin(RestaurantStage::Taste);
  require(m.open() && m.stage==RestaurantStage::Taste && m.selection==0,"begin opens at Taste, selection 0");
  require(has(m.text(beats15(),options15(),false),"doing the math") && has(m.text(beats15(),options15(),false),"Taste the food"),"Taste menu shows beat 1 and the taste choice");
  auto r=m.step(inputWith(false),1,16,log); require(r==RestaurantOutcome::Open,"release tick after begin");
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::Open && m.stage==RestaurantStage::Help && restaurantChainStep(log)==1,"tasting advances the chain to step 1 and opens Help");
  require(has(m.text(beats15(),options15(),false),"nobody knows it is there") && has(m.text(beats15(),options15(),false),"Cook a signature bowl"),"Help menu shows beat 2 and the cook choice");
  r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::CookRequested && m.openCooking && !m.open(),"cooking a signature bowl requests the cooking modal");
  // The Session would open the cooking modal here; simulate the bowl.
  m.pendingOverall=85;
  m.begin(RestaurantStage::Enter);
  require(has(m.text(beats15(),options15(),false),"85") && has(m.text(beats15(),options15(),false),"Strong enough"),"Enter menu shows the bowl score and the solid verdict");
  r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::Open && m.stage==RestaurantStage::Branch && restaurantChainStep(log)==2 && restaurantEntrySolid(log),"entering with a solid bowl sets step 2 + solid flag and opens the Branch");
  require(has(m.text(beats15(),options15(),true),"not exactly fair") && has(m.text(beats15(),options15(),true),"Recovery"),"Branch menu shows beat 3 and the four options");
  r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::Resolved && m.option==0,"confirming Recovery resolves with option 0");
 }
 // --- A restored weak-entry Branch: the first Confirm picks option 1, never a dead press (2026-12-18) ---
 {
  QuestLog log; RestaurantModal m;
  restaurantSetTasted(log); restaurantSetEntered(log,false); m.begin(RestaurantStage::Branch);
  require(!has(m.text(beats15(),options15(),false),"> Recovery"),"restored weak Branch does not point at the closed Recovery");
  auto r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::Resolved && m.option==1,"restored weak Branch: the first Confirm resolves option 1");
 }
 // --- Modal unit: weak entry disables Recovery, Closure stays possible ---
 {
  QuestLog log; RestaurantModal m;
  restaurantSetTasted(log); m.pendingOverall=50; m.begin(RestaurantStage::Enter);
  require(has(m.text(beats15(),options15(),false),"Not strong enough"),"Enter menu warns a weak bowl");
  require(has(m.text(beats15(),options15(),false),"A Solid bowl (60 or better) would be"),"Enter menu names the score that opens Recovery");
  auto r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::Open && m.stage==RestaurantStage::Branch && restaurantChainStep(log)==2 && !restaurantEntrySolid(log),"entering with a weak bowl sets step 2, no solid flag");
  require(has(m.text(beats15(),options15(),false),"(closed: the entry bowl was too weak)"),"Branch marks Recovery closed for a weak entry");
  // The cursor never rests on the closed Recovery (2026-12-18): it starts
  // on option 1, so no Confirm press is dead.
  require(m.selection==1 && has(m.text(beats15(),options15(),false),("> "+std::string(options15()[1])).c_str()) && !has(m.text(beats15(),options15(),false),"> Recovery"),"a weak entry's Branch cursor starts on option 1");
  // Nav skips the disabled Recovery: up from 1 wraps to 3, down from 3 wraps to 1.
  r=m.step(inputWith(false),1,16,log); require(r==RestaurantOutcome::Open && m.selection==1,"release tick keeps the cursor on option 1");
  r=m.step(inputWith(false,-1.f),1,16,log); require(r==RestaurantOutcome::Open && m.selection==3,"nav up skips the disabled Recovery to option 3");
  r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(false,1.f),1,16,log); require(r==RestaurantOutcome::Open && m.selection==1,"nav down skips the disabled Recovery to option 1");
  r=m.step(inputWith(false),1,16,log);
  // Closure (option 2) is the bittersweet ending; it stays reachable.
  r=m.step(inputWith(false,1.f),1,16,log); require(m.selection==2,"nav down reaches Closure");
  r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::Resolved && m.option==2,"confirming Closure resolves with option 2");
 }
 // --- Modal unit: deferral ("Not now") reopens next visit ---
 {
  QuestLog log; RestaurantModal m;
  m.begin(RestaurantStage::Taste);
  auto r=m.step(inputWith(false),1,16,log);
  { auto nav=inputWith(false,1.f); r=m.step(nav,1,16,log); require(m.selection==1,"deferral moves to Not now"); }
  r=m.step(inputWith(false),1,16,log);
  r=m.step(inputWith(true),1,16,log); require(r==RestaurantOutcome::Closed && m.deferredAt==16 && restaurantChainStep(log)==0,"Not now closes the modal, marks the visit, and leaves the chain at step 0");
 }
 // --- Integration: full chain through storyStep, strong bowl, Recovery ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,16,StoryTrigger::Counter);
  drainUntil(log,progress,16,StoryTrigger::Counter,15);
  require(storyPendingQuest(log,16,StoryTrigger::Counter)==15,"A: the restaurant chain is pending at visit 16");
  require(has(storyText(log,16,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant),"Taste the food"),"A: the Taste menu renders");
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"A: restaurant modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"A: tasted");
  require(restaurantChainStep(log)==1,"A: the chain is at step 1 after tasting");
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"A: Help release");
  require(!storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"A: cooking requested, the story modal closes");
  require(runtime.restaurant.openCooking,"A: the modal asked the Session to open the cooking modal");
  // Simulate the Session recording the bowl (the cooking modal is covered
  // by cooking_tests; the Session recording is covered by the Session test).
  runtime.restaurant.pendingOverall=85;
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"A: Enter modal opens");
  require(has(storyText(log,16,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant),"Enter the competition"),"A: the Enter menu renders");
  require(storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"A: entered with the solid bowl");
  require(restaurantChainStep(log)==2 && restaurantEntrySolid(log),"A: the chain is at step 2 with a solid entry");
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"A: Branch release");
  require(storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"A: Recovery chosen");
  require(log.stages[15]==3 && log.endings[15]==1,"A: Recovery completes Happy");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Hearth)))!=0,"A: Recovery grants The Regular's Shoyu");
  require(has(storyText(log,17,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant),"dining room fills"),"A: the result shows on the next visit");
  require(!has(storyText(log,18,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant),"dining room fills"),"A: the result is gone the visit after");
  require(!storyChoose(log,progress,15,0,17,false),"A: a completed restaurant quest cannot be chosen again");
 }
 // --- Integration: weak bowl, Closure (the bittersweet ending) ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,16,StoryTrigger::Counter);
  drainUntil(log,progress,16,StoryTrigger::Counter,15);
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"B: restaurant modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"B: tasted");
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"B: Help release");
  require(!storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"B: cooking requested");
  runtime.restaurant.pendingOverall=50;
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"B: Enter modal opens");
  require(storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"B: entered with the weak bowl");
  require(restaurantChainStep(log)==2 && !restaurantEntrySolid(log),"B: the chain is at step 2 without a solid entry");
  require(storyStep(runtime,inputWith(false),1,log,progress,16,StoryTrigger::Counter,false),"B: Branch release");
  // The cursor starts on option 1 (Recovery is closed); one move reaches Closure (option 2).
  require(runtime.restaurant.selection==1,"B: the Branch cursor starts past the closed Recovery");
  { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,16,StoryTrigger::Counter,false),"B: nav reaches Closure"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,16,StoryTrigger::Counter,false),"B: Closure chosen");
  require(log.stages[15]==3 && log.endings[15]==2,"B: Closure completes Sad");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Hearth)))==0,"B: Closure grants no The Regular's Shoyu");
 }
 // --- Integration: event-gated, not visit-gated ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,30,StoryTrigger::Counter);
  drainUntil(log,progress,30,StoryTrigger::Counter,15);
  require(storyPendingQuest(log,30,StoryTrigger::Counter)==15,"C: the chain is still pending at visit 30");
  require(restaurantChainStep(log)==0,"C: fourteen visits later, the chain has not advanced on its own");
  require(has(storyText(log,30,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant),"Taste the food"),"C: at visit 30 the modal is still at Taste, not the branch");
  require(!has(storyText(log,30,StoryTrigger::Counter,false,0,&runtime.debate,&runtime.restaurant),"Recovery"),"C: the branch options are not shown before the chain is played");
 }
 // --- Session integration: the cooking modal records the entry bowl ---
 {
  Session s=ready();
  // openCounter returns the world to the Market (exploring off) and opens
  // the counter; setting the visit after it keeps the clock at 16.
  require(s.openCounter(),"S: openCounter returns to the Market");
  s.story.visits=16;
  storySync(s.quests,16,StoryTrigger::Counter);
  drainUntil(s.quests,s.progress,16,StoryTrigger::Counter,15);
  require(storyPendingQuest(s.quests,16,StoryTrigger::Counter)==15,"S: the restaurant chain is pending");
  // Taste.
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(restaurantChainStep(s.quests)==1,"S: tasted in the Session");
  // Help: request the cooking modal.
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(s.cooking.open && s.cooking.restaurantEntry,"S: the cooking modal opens flagged as the restaurant entry");
  require(s.cooking.headCook==0,"S: player 0 is the head cook");
  // Drive the bowl through the Session step: Broth (house Chintan),
  // Noodles, Heat, Tare, Assembly, Done. Confirm = release, press, release.
  auto pressConfirm=[&]() { s.step(idle(15),15); s.step(withConfirm(0,15),15); s.step(idle(15),15); };
  pressConfirm(); // Broth: Chintan (house lesson)
  require(s.cooking.stage==CookingStage::Noodles,"S: broth picked");
  pressConfirm(); // Noodles: Standard texture
  require(s.cooking.stage==CookingStage::Heat,"S: noodles picked");
  int guard=0;
  while(s.cooking.open && s.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto in=idle(15);
   if(s.cooking.temperature<88) in[0].interact=true;
   s.step(in,15);
  }
  require(s.cooking.stage==CookingStage::Tare && s.cooking.doneness>=100,"S: heat completes into the tare stage");
  pressConfirm(); // Tare: Shoyu
  require(s.cooking.stage==CookingStage::Assembly,"S: tare picked");
  pressConfirm(); // Assembly: finish the bowl
  require(s.storyQuests.restaurant.pendingOverall>=0,"S: the bowl's overall is recorded as the pending entry");
  const int overall=s.storyQuests.restaurant.pendingOverall;
  require(overall>=60,"S: a careful bowl is Solid or better");
  pressConfirm(); // Done: close the cooking modal
  require(!s.cooking.open,"S: the cooking modal closes");
  // Enter, then Recovery.
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(restaurantChainStep(s.quests)==2 && restaurantEntrySolid(s.quests),"S: entered with a solid bowl");
  s.step(inputWith(false),15); s.step(inputWith(true),15);
  require(s.quests.stages[15]==3 && s.quests.endings[15]==1 && (s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Hearth)))!=0,"S: the Session chain resolves to Recovery and grants Hearth");
 }
 std::cout<<"restaurant quest checks="<<checks<<" PASS\n"; return 0;
}
