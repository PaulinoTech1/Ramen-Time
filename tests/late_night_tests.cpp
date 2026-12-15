// The shop at 2:13 AM (story quest 13, Part XVIII): one late-night
// encounter, made playable. World-clock based, never wall clock. The
// player discovers the shop, reaches it at 2:13 AM in-game time, cooks a
// bowl for the chef, and resolves the story branch. After-Close Shoyu granted
// exactly once.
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
static std::array<const char*,2> beats13() {
 const auto* rec=ramen::questRecord(13);
 return {{ramen::questStage(*rec,0)->text,ramen::questStage(*rec,1)->text}};
}
static std::array<const char*,3> options13() {
 const auto* rec=ramen::questRecord(13);
 const auto* branch=ramen::questStage(*rec,rec->dialogueHooks.branchStage);
 const auto off=static_cast<std::size_t>(branch->optionsOffset);
 return {{ramen::kQuestOptions[off].text,ramen::kQuestOptions[off+1].text,ramen::kQuestOptions[off+2].text}};
}
int main() {
 using namespace ramen;
 require(validQuestRecords(),"story quest records still valid with the late-night chain");
 // --- The clock gate ---
 require(lateNightShopOpen(133),"2:13 AM (minute 133) is open");
 require(lateNightShopOpen(150),"2:30 AM is open");
 require(lateNightShopOpen(179),"2:59 AM is open");
 require(!lateNightShopOpen(132),"2:12 AM is not open yet");
 require(!lateNightShopOpen(180),"3:00 AM is closed");
 require(!lateNightShopOpen(480),"8:00 AM is not open");
 require(!lateNightShopOpen(0),"midnight is not open");
 // --- Chain state helpers ---
 {
  QuestLog log;
  require(lateNightChainStep(log)==0,"chain starts at Rumor");
  lateNightSetSawLight(log);
  require(lateNightChainStep(log)==1,"seeing the light advances to step 1");
  lateNightSetCooked(log);
  require(lateNightChainStep(log)==2,"cooking advances to step 2");
 }
 // --- Modal unit: wrong hour, then right hour, then cook, then branch ---
 {
  QuestLog log; LateNightModal m;
  require(!m.open(),"late-night modal starts closed");
  m.begin(LateNightStage::Rumor);
  require(has(m.text(beats13(),options13(),480),"ramen shop that opens at 2:13 AM") && has(m.text(beats13(),options13(),480),"Go at 2:13 AM"),"Rumor menu shows beat 1 and the go choice");
  auto r=m.step(inputWith(false),1,3,480,log);
  r=m.step(inputWith(true),1,3,480,log); require(r==LateNightOutcome::Open && m.stage==LateNightStage::Rumor && m.notHere && lateNightChainStep(log)==0,"going at 8:00 AM shows the empty street and does not advance");
  require(has(m.text(beats13(),options13(),480),"not here now") && has(m.text(beats13(),options13(),480),"2:13 AM"),"the not-here line names the hour to come back");
  // A further confirm at the wrong hour acknowledges it and leaves, so
  // the modal never traps the player (or a soak) at the wrong hour.
  {
   LateNightModal w; w.begin(LateNightStage::Rumor);
   r=w.step(inputWith(false),1,3,480,log);
   r=w.step(inputWith(true),1,3,480,log); require(r==LateNightOutcome::Open && w.notHere,"wrong hour shows the empty street");
   r=w.step(inputWith(false),1,3,480,log);
   r=w.step(inputWith(true),1,3,480,log); require(r==LateNightOutcome::Closed && w.deferredAt==3,"a further confirm at the wrong hour leaves");
  }
  // The clock reaches 2:13 AM; go again.
  r=m.step(inputWith(false),1,3,133,log);
  r=m.step(inputWith(true),1,3,133,log); require(r==LateNightOutcome::Open && m.stage==LateNightStage::Shop && lateNightChainStep(log)==1,"going at 2:13 AM advances to the Shop");
  require(has(m.text(beats13(),options13(),133),"light in a doorway") && has(m.text(beats13(),options13(),133),"Cook a bowl for the chef"),"Shop menu shows beat 2 and the cook choice");
  r=m.step(inputWith(false),1,3,133,log);
  r=m.step(inputWith(true),1,3,133,log); require(r==LateNightOutcome::CookRequested && m.openCooking && !m.open(),"cooking a bowl requests the cooking modal");
  // The Session would open the cooking modal; simulate the cooked bowl.
  lateNightSetCooked(log);
  m.begin(LateNightStage::Branch);
  require(has(m.text(beats13(),options13(),133),"tastes your bowl") && has(m.text(beats13(),options13(),133),"It was a pop-up") && has(m.text(beats13(),options13(),133),"underground competition"),"Branch menu shows the three outcomes");
  r=m.step(inputWith(false),1,3,133,log);
  r=m.step(inputWith(true),1,3,133,log); require(r==LateNightOutcome::Resolved && m.option==0,"confirming the pop-up resolves with option 0");
 }
 // --- Modal unit: deferral ("Not now") reopens next visit ---
 {
  QuestLog log; LateNightModal m;
  m.begin(LateNightStage::Rumor);
  auto r=m.step(inputWith(false),1,3,480,log);
  r=m.step(inputWith(false),1,3,480,log); // release the nav hold set by begin
  { auto nav=inputWith(false,1.f); r=m.step(nav,1,3,480,log); require(m.selection==1,"deferral moves to Not now"); }
  r=m.step(inputWith(false),1,3,480,log);
  r=m.step(inputWith(true),1,3,480,log); require(r==LateNightOutcome::Closed && m.deferredAt==3 && lateNightChainStep(log)==0,"Not now closes the modal, marks the visit, and leaves the chain at step 0");
 }
 // --- Integration: full chain through storyStep at 2:13 AM, the pop-up ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,3,StoryTrigger::Market);
  drainUntil(log,progress,3,StoryTrigger::Market,13);
  require(storyPendingQuest(log,3,StoryTrigger::Market)==13,"A: the late-night chain is pending at visit 3");
  require(has(storyText(log,3,StoryTrigger::Market,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition,&runtime.lateNight,480),"Go at 2:13 AM"),"A: the Rumor menu renders");
  // Wrong hour first: the modal opens but does not advance.
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,480),"A: late-night modal opens at the wrong hour");
  require(storyStep(runtime,inputWith(true),1,log,progress,3,StoryTrigger::Market,false,480),"A: going at 8:00 AM stays at Rumor");
  require(lateNightChainStep(log)==0,"A: the chain is still at step 0 at the wrong hour");
  // Right hour: go, see the light, cook.
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"A: release at 2:13 AM");
  require(storyStep(runtime,inputWith(true),1,log,progress,3,StoryTrigger::Market,false,133),"A: going at 2:13 AM advances");
  require(lateNightChainStep(log)==1,"A: the chain is at step 1 after seeing the light");
  require(has(storyText(log,3,StoryTrigger::Market,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition,&runtime.lateNight,133),"Cook a bowl for the chef"),"A: the Shop menu renders");
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"A: Shop release");
  require(!storyStep(runtime,inputWith(true),1,log,progress,3,StoryTrigger::Market,false,133),"A: cooking requested, the story modal closes");
  require(runtime.lateNight.openCooking,"A: the modal asked the Session to open the cooking modal");
  // Simulate the Session recording the cooked bowl.
  lateNightSetCooked(log);
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"A: Branch modal opens");
  require(has(storyText(log,3,StoryTrigger::Market,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition,&runtime.lateNight,133),"It was a pop-up"),"A: the Branch menu renders");
  require(storyStep(runtime,inputWith(true),1,log,progress,3,StoryTrigger::Market,false,133),"A: the pop-up chosen");
  require(log.stages[13]==3 && log.endings[13]==1,"A: the pop-up completes Happy");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Midnight)))!=0,"A: the pop-up grants After-Close Shoyu");
  require(has(storyText(log,4,StoryTrigger::Market,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition,&runtime.lateNight,133),"pop-up"),"A: the result shows on the next visit");
  require(!has(storyText(log,5,StoryTrigger::Market,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition,&runtime.lateNight,133),"pop-up"),"A: the result is gone the visit after");
  require(!storyChoose(log,progress,13,0,4,false),"A: a completed late-night shop cannot be chosen again");
 }
 // --- Integration: the underground competition (option 2) ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,3,StoryTrigger::Market);
  drainUntil(log,progress,3,StoryTrigger::Market,13);
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"B: modal opens at 2:13 AM");
  require(storyStep(runtime,inputWith(true),1,log,progress,3,StoryTrigger::Market,false,133),"B: saw the light");
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"B: Shop release");
  require(!storyStep(runtime,inputWith(true),1,log,progress,3,StoryTrigger::Market,false,133),"B: cooking requested");
  lateNightSetCooked(log);
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"B: Branch opens");
  require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"B: Branch release");
  for(int i=0;i<2;i++) { auto nav=inputWith(false,1.f); require(storyStep(runtime,nav,1,log,progress,3,StoryTrigger::Market,false,133),"B: nav to the underground competition"); require(storyStep(runtime,inputWith(false),1,log,progress,3,StoryTrigger::Market,false,133),"B: nav release"); }
  require(storyStep(runtime,inputWith(true),1,log,progress,3,StoryTrigger::Market,false,133),"B: the underground competition chosen");
  require(log.stages[13]==3 && log.endings[13]==4,"B: the underground competition completes Crazy");
  require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Midnight)))!=0,"B: the underground competition still grants After-Close Shoyu");
 }
 // --- Integration: event-gated, not visit-gated ---
 {
  QuestLog log; CampaignProgress progress; StoryQuestRuntime runtime;
  storySync(log,40,StoryTrigger::Market);
  drainUntil(log,progress,40,StoryTrigger::Market,13);
  require(storyPendingQuest(log,40,StoryTrigger::Market)==13,"C: the chain is still pending at visit 40");
  require(lateNightChainStep(log)==0,"C: many visits later, the chain has not advanced on its own");
  require(has(storyText(log,40,StoryTrigger::Market,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition,&runtime.lateNight,480),"Go at 2:13 AM"),"C: at visit 40 the modal is still at Rumor, not the branch");
  require(!has(storyText(log,40,StoryTrigger::Market,false,0,&runtime.debate,&runtime.restaurant,&runtime.competition,&runtime.lateNight,480),"It was a pop-up"),"C: the branch options are not shown before the chain is played");
 }
 // --- Session integration: the clock, the shop, the bowl, the branch ---
 {
  Session s=ready();
  s.world.area=AreaId::Market; s.clock.minuteOfDay=133; // 2:13 AM
  storySync(s.quests,3,StoryTrigger::Market);
  drainUntil(s.quests,s.progress,3,StoryTrigger::Market,13);
  require(storyPendingQuest(s.quests,3,StoryTrigger::Market)==13,"S: the late-night chain is pending");
  // The Market story check runs in the Session step (world.exploring, Market).
  s.world.visits[0]=3; s.storyQuests.lastMarketVisit=2;
  s.step(idle(15),15); // release
  require(s.storyQuests.lateNight.open(),"S: the late-night modal opens at 2:13 AM");
  s.step(withConfirm(0,15),15); // Rumor: Go at 2:13 AM
  require(lateNightChainStep(s.quests)==1,"S: saw the light at 2:13 AM");
  s.step(idle(15),15); s.step(withConfirm(0,15),15); // Shop: Cook a bowl for the chef
  require(s.cooking.open && s.cooking.lateNightEntry,"S: the cooking modal opens flagged as the late-night entry");
  auto pressConfirm=[&]() { s.step(idle(15),15); s.step(withConfirm(0,15),15); s.step(idle(15),15); };
  pressConfirm(); // Broth: Chintan (house lesson)
  pressConfirm(); // Noodles: Standard texture
  int guard=0;
  while(s.cooking.open && s.cooking.stage==CookingStage::Heat && guard++<2000) {
   auto in=idle(15);
   if(s.cooking.temperature<88) in[0].interact=true;
   s.step(in,15);
  }
  require(s.cooking.stage==CookingStage::Tare,"S: heat completes into the tare stage");
  pressConfirm(); // Tare: Shoyu
  pressConfirm(); // Assembly: finish the bowl
  require(lateNightChainStep(s.quests)==2,"S: the bowl is recorded as cooked");
  pressConfirm(); // Done: close the cooking modal
  require(!s.cooking.open,"S: the cooking modal closes");
  // The Branch opens via the Market story check.
  s.step(idle(15),15);
  require(s.storyQuests.lateNight.open() && s.storyQuests.lateNight.stage==LateNightStage::Branch,"S: the Branch opens after the bowl");
  s.step(withConfirm(0,15),15); // Branch: It was a pop-up (selection 0)
  require(s.quests.stages[13]==3 && s.quests.endings[13]==1 && (s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Midnight)))!=0,"S: the Session chain resolves to the pop-up and grants After-Close Shoyu");
 }
 std::cout<<"late_night checks="<<checks<<" PASS\n"; return 0;
}
