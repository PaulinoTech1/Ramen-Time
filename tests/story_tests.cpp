// Data-driven story quests (Living Worcester Phases C-G): beat gating,
// branch choices, per-option rewards, the Topology of Rain log, the
// Fourth Egg victory gate, and Session integration (counter + Market).
#include <iostream>
#include <string>
#include "../gameplay/session.h"
#include "../gameplay/story_quests.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
// A fresh log synced straight to a late visit has every earlier branch
// pending at once; the modal serves them in table order, so resolve each
// earlier branch with its first option that needs no victory, stopping
// when the wanted quest is the pending one. This mirrors the real flow,
// where the player resolves each branch as it appears.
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
static ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(15); return s; }
static void leaveCounter(ramen::Session& s) { s.meal.counterOpen=false; }
static std::array<ramen::Input,12> inputWith(bool interact) { std::array<ramen::Input,12> in{}; in[0].connected=true; in[0].interact=interact; return in; }
int main() {
 using namespace ramen;
 require(validQuestDefs() && validQuestRecords(),"story quest records valid (20 quests, >=2 options, branch after first beat)");
 // --- Beat gating is a pure function of the clock ---
 QuestLog log; CampaignProgress progress;
 storySync(log,1,StoryTrigger::Counter);
 require(log.stages[7]==2 && log.stages[6]==0,"visit 1: Perfect Pressure active, Debate undiscovered");
 require(has(storyText(log,1,StoryTrigger::Counter,false,0),"OPTIMAL RAMEN"),"visit 1: Perfect Pressure beat 1");
 require(!has(storyText(log,1,StoryTrigger::Counter,false,0),"Great Ramen Debate"),"visit 1: Debate not shown yet");
 require(has(storyText(log,2,StoryTrigger::Counter,false,0),"parameterized"),"visit 2: Perfect Pressure beat 2");
 require(has(storyText(log,3,StoryTrigger::Counter,false,0),"spreadsheet"),"visit 3: Perfect Pressure beat 3");
 require(!has(storyText(log,3,StoryTrigger::Counter,false,0),"Choose"),"visit 3: no branch yet");
 const std::string branch=storyText(log,4,StoryTrigger::Counter,false,0);
 require(has(branch,"Choose") && has(branch,"Add tasting data") && has(branch,"Ask a chef"),"visit 4: Perfect Pressure branch shows all options");
 require(storyPendingQuest(log,4,StoryTrigger::Counter)==7,"visit 4: Perfect Pressure is pending");
 // --- Choice + reward (Boiler Tare) ---
 panelRecord(log,0); // the tasting panel batch (pressure_panel_tests) is run; the counter press tells the cook
 StoryQuestRuntime runtime;
 require(storyStep(runtime,inputWith(false),1,log,progress,4,StoryTrigger::Counter,false),"story modal consumes the frame while a choice is pending");
 require(storyStep(runtime,inputWith(true),1,log,progress,4,StoryTrigger::Counter,false),"confirming the choice succeeds");
 require(log.stages[7]==3 && log.endings[7]==1,"Perfect Pressure completes Happy");
 require((progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Convection)))!=0,"Boiler Tare granted to every player");
 require(has(storyText(log,5,StoryTrigger::Counter,false,0),"column for taste"),"visit 5: the result shows once");
 require(!has(storyText(log,6,StoryTrigger::Counter,false,0),"column for taste"),"visit 6: the result is gone");
 require(!storyChoose(log,progress,7,0,6,false),"a completed quest cannot be chosen again");
 // --- Debate: the reasoned victory grants Dialectic, the stalemate does not ---
 QuestLog debate; CampaignProgress debateProgress;
 storySync(debate,7,StoryTrigger::Counter);
 // A fresh log synced straight to visit 7 still has Perfect Pressure
 // pending (branch clock 4, never chosen); resolve it first, then the
 // Debate is the pending branch.
 require(storyPendingQuest(debate,7,StoryTrigger::Counter)==7,"visit 7: Perfect Pressure is pending first");
 require(storyChoose(debate,debateProgress,7,0,7,false),"Perfect Pressure resolved before the Debate");
 require(storyPendingQuest(debate,7,StoryTrigger::Counter)==6,"visit 7: the Debate is pending");
 StoryQuestRuntime debateRuntime;
 require(storyStep(debateRuntime,inputWith(false),1,debate,debateProgress,7,StoryTrigger::Counter,false),"debate modal opens");
 { auto nav=inputWith(false); nav[0].z=1.f; require(storyStep(debateRuntime,nav,1,debate,debateProgress,7,StoryTrigger::Counter,false),"debate position moves to the reasonable case"); }
 require(storyStep(debateRuntime,inputWith(true),1,debate,debateProgress,7,StoryTrigger::Counter,false),"debate position argued");
 require(storyStep(debateRuntime,inputWith(false),1,debate,debateProgress,7,StoryTrigger::Counter,false),"debate support release");
 require(storyStep(debateRuntime,inputWith(true),1,debate,debateProgress,7,StoryTrigger::Counter,false),"stalemate chosen with the need count");
 require(debateOnFloor(debate) && debate.stages[6]==2 && debateFloorPosition(debate)==1,"the need count earns the floor for the reasonable case");
 require(storyDebateFloorWon(debate,debateProgress,7,false),"holding the floor settles the stalemate");
 require(debate.stages[6]==3 && debate.endings[6]==3,"stalemate completes Ambiguous");
 require((debateProgress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))==0,"stalemate grants no Clear Table Shoyu");
 QuestLog debateWin; CampaignProgress debateWinProgress; StoryQuestRuntime debateWinRuntime;
 storySync(debateWin,7,StoryTrigger::Counter);
 require(storyChoose(debateWin,debateWinProgress,7,0,7,false),"Perfect Pressure resolved before the reasoned victory");
 require(storyStep(debateWinRuntime,inputWith(false),1,debateWin,debateWinProgress,7,StoryTrigger::Counter,false),"reasoned victory modal opens");
 require(storyStep(debateWinRuntime,inputWith(true),1,debateWin,debateWinProgress,7,StoryTrigger::Counter,false),"reasoned victory position argued");
 require(storyStep(debateWinRuntime,inputWith(false),1,debateWin,debateWinProgress,7,StoryTrigger::Counter,false),"reasoned victory support release");
 for(int i=0;i<2;i++) { auto nav=inputWith(false); nav[0].z=1.f; require(storyStep(debateWinRuntime,nav,1,debateWin,debateWinProgress,7,StoryTrigger::Counter,false),"reasoned victory support moves to the harm question"); require(storyStep(debateWinRuntime,inputWith(false),1,debateWin,debateWinProgress,7,StoryTrigger::Counter,false),"reasoned victory support nav release"); }
 require(storyStep(debateWinRuntime,inputWith(true),1,debateWin,debateWinProgress,7,StoryTrigger::Counter,false),"reasoned victory chosen");
 require(debateOnFloor(debateWin) && storyDebateFloorWon(debateWin,debateWinProgress,7,false),"the reasoned victory earns the floor, and holding it settles the debate");
 require(debateWin.endings[6]==1 && (debateWinProgress.owned[0]&(1u<<static_cast<unsigned>(Soy::Dialectic)))!=0,"reasoned victory grants Clear Table Shoyu");
 // --- Fourth Egg: liberation needs a victory over the Golden Chicken ---
 QuestLog egg; CampaignProgress eggProgress;
 storySync(egg,15,StoryTrigger::Counter);
 drainUntil(egg,eggProgress,15,StoryTrigger::Counter,11);
 require(storyPendingQuest(egg,15,StoryTrigger::Counter)==11,"visit 15: Fourth Egg is pending");
 require(!storyChoose(egg,eggProgress,11,0,15,false),"liberation rejected without a victory");
 require(egg.stages[11]==2 && egg.choices[11]==0,"rejected choice leaves the quest active");
 require(storyChoose(egg,eggProgress,11,0,15,true),"liberation accepted with a victory");
 require((eggProgress.owned[0]&(1u<<static_cast<unsigned>(Soy::Static)))!=0,"liberation grants Four-Egg Tare");
 // --- Topology of Rain: the log is the lesson ---
 QuestLog rain; CampaignProgress rainProgress;
 storySync(rain,4,StoryTrigger::Counter);
 require(rain.stages[4]==2,"visit 4: Topology of Rain active");
 // The log comes from the gutter survey (rain_survey_tests); the
 // weather at a visit no longer writes quest 4's marks.
 require(rain.marks[4]==0,"the weather at a visit writes nothing");
 require(has(storyText(rain,6,StoryTrigger::Counter,false,0),"Show him the log"),"branch lists the options");
 require(storyChoose(rain,rainProgress,4,0,6,false),"show him the log");
 require(rain.endings[4]==3 && (rain.achievements&(1u<<2))!=0,"show-him-the-log completes Ambiguous and unlocks Base Rate");
 // --- Last Bowl: five options, any ending grants Harmony ---
 QuestLog bowl; CampaignProgress bowlProgress;
 storySync(bowl,34,StoryTrigger::Counter);
 drainUntil(bowl,bowlProgress,34,StoryTrigger::Counter,23);
 require(storyPendingQuest(bowl,34,StoryTrigger::Counter)==23 && storyOptionCount(23)==5,"visit 34: Last Bowl pending with five options");
 require(storyChoose(bowl,bowlProgress,23,4,34,false),"your bowl earns the highest praise");
 require(bowl.endings[23]==1 && (bowlProgress.owned[0]&(1u<<static_cast<unsigned>(Soy::Harmony)))!=0,"highest praise grants The Old Chef's Shoyu");
 // --- Chicken sit-in: the combat option grants Shellguard ---
 QuestLog sitin; CampaignProgress sitinProgress;
 storySync(sitin,6,StoryTrigger::Market);
 drainUntil(sitin,sitinProgress,6,StoryTrigger::Market,21);
 require(storyPendingQuest(sitin,6,StoryTrigger::Market)==21,"Market visit 6: the sit-in is pending");
 require(storyChoose(sitin,sitinProgress,21,2,6,false),"order four ajitama");
 require(sitin.endings[21]==4 && (sitinProgress.owned[0]&(1u<<static_cast<unsigned>(Soy::Shellguard)))!=0,"ordering four ajitama grants Counter-Lip Shoyu");
 // --- RTQUEST v2 roundtrip, corruption, v1 migration ---
 QuestLog saved; saved.discover(7); saved.activate(7); saved.choices[7]=1; saved.marks[4]=2; saved.chosenAt[7]=4; saved.unlockAchievement(2);
 // Phase 10 (save persistence): the Phase 6/8/9 chain bytes round-trip too.
 saved.marks[13]=2; saved.marks[15]=3; saved.marks[23]=6;
 const std::string record=saveQuests(saved);
 QuestLog restored; require(loadQuests(record,restored) && restored.choices[7]==1 && restored.marks[4]==2 && restored.chosenAt[7]==4 && (restored.achievements&(1u<<2))!=0 && restored.marks[13]==2 && restored.marks[15]==3 && restored.marks[23]==6,"RTQUEST 2 roundtrip keeps choices, marks (incl. the 2:13 AM, restaurant, and competition chains), chosenAt, achievements");
 std::string corrupt=record; corrupt[corrupt.size()-1]=corrupt.back()=='0'?'1':'0';
 require(!loadQuests(corrupt,restored),"corrupted RTQUEST 2 rejected transactionally");
 require(!loadQuests("RTQUEST 3 0\n0",restored),"wrong-version quest records rejected");
 { std::ostringstream payload; for(int i=0;i<24;i++) payload<<"0 "; for(int i=0;i<24;i++) payload<<"0 "; payload<<"0";
   const std::string v1="RTQUEST 1 "+std::to_string(mealHash(payload.str()))+"\n"+payload.str();
   QuestLog migrated; require(loadQuests(v1,migrated) && migrated.choices[7]==0 && migrated.marks[4]==0 && migrated.chosenAt[7]==0,"RTQUEST 1 migrates with choices/marks/chosenAt zeroed"); }
 QuestLog invalid; invalid.choices[7]=6; require(!validQuestLog(invalid),"choice 6 rejected by validation");
 // --- Session integration: counter visits drive the story; the choice is a modal ---
 Session s=ready();
 require(s.openCounter(),"first counter opening");
 require(s.story.visits==1 && s.quests.stages[7]==2,"visit 1: Perfect Pressure active in the Session");
 leaveCounter(s); require(s.openCounter() && s.story.visits==2,"second opening");
 leaveCounter(s); require(s.openCounter() && s.story.visits==3,"third opening");
 leaveCounter(s); require(s.openCounter() && s.story.visits==4,"fourth opening");
 require(storyPendingQuest(s.quests,4,StoryTrigger::Counter)!=-1,"visit 4: the branch is pending in the Session");
 panelRecord(s.quests,0); // the tasting panel batch (pressure_panel_tests) is run; the counter press tells the cook
 s.step(inputWith(false),15);
 s.step(inputWith(true),15);
 require(s.quests.stages[7]==3 && (s.progress.owned[0]&(1u<<static_cast<unsigned>(Soy::Convection)))!=0,"Session step chooses the branch and grants Convection");
 require(has(storyText(s.quests,5,StoryTrigger::Counter,false,0),"column for taste"),"Session: the result shows on the next visit");
 // --- Session integration: the Market sit-in starts a fight ---
 Session m=ready();
 m.world.visits[0]=6; m.storyQuests.lastMarketVisit=5;
 m.step(inputWith(false),15);
 // The earlier Market branches (the cat, the 2:13 shop) are pending first;
 // resolve them so the sit-in is the pending branch.
 drainUntil(m.quests,m.progress,6,StoryTrigger::Market,21);
 require(storyPendingQuest(m.quests,6,StoryTrigger::Market)==21,"Market visit 6: the sit-in is pending in the Session");
 // The sit-in is an event now (chicken_sitin_tests drives the eggs).
 // With five eggs saved, Confirm at the ring opens the debrief, and its
 // first option orders four ajitama.
 require(!m.marketStoryModalOpen(),"the sit-in waits at the protesters' ring, not on a menu");
 sitInRecord(m.quests,5);
 m.world.walkers[0]={kSitInX,kSitInZ+1.2f};
 m.step(inputWith(false),15);
 m.step(inputWith(true),15);
 m.step(inputWith(false),15);
 require(m.storyQuests.sitIn.stage==SitInStage::Debrief,"Confirm at the ring opens the sit-in debrief");
 m.step(inputWith(true),15);
 require(m.quests.stages[21]==3 && m.storyQuests.lastChoiceQuest==-1,"sit-in chosen; the choice marker is cleared by the fight trigger");
 require(m.progress.kind==RunKind::Rematch && m.arena.combat,"ordering four ajitama starts a rematch fight");
 std::cout<<"story checks="<<checks<<" PASS\n"; return 0;
}
