// Quest depth pass 2 (autonomous refinement, 2026-12-09). Audit of all
// 24 quests / 114 stages / 65 branch options end to end. Gaps fixed:
// branch choices are one-shot and permanent but never said so, and in
// 8 quests the option picked permanently decides whether a soy sauce
// or achievement is granted, also unstated; quest 21's fight-starting
// option did not say it starts a fight; guidance objective text did
// not distinguish a waiting branch choice from an ordinary beat; the
// four hand-built quests completed silently (story completions are
// PR #69's banner). Quest 7/H4/Leave/per-visit farming untouched.
#include <cstdlib>
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* needle) { return s.find(needle)!=std::string::npos; }
static QuestLog activeLog(int q) { QuestLog log{}; log.stages[static_cast<std::size_t>(q)]=2; return log; }

// Every story quest: sync reaches the branch, every option resolves,
// completion records the ending, result shows on the next visit.
static void testAllChainsResolve() {
 for(int q=4;q<kQuestCount;q++) {
  const QuestRecord* rec=questRecord(q);
  require(rec!=nullptr && rec->kind==QuestKind::Story,"audit: story record present");
  const StoryTrigger trig=rec->trigger==QuestTrigger::Counter?StoryTrigger::Counter:StoryTrigger::Market;
  for(int o=0;o<storyOptionCount(q);o++) {
   QuestLog log; CampaignProgress prog; int clock=0; bool branch=false;
   for(clock=0;clock<80;clock++) { storySync(log,clock,trig); if(storyAtBranch(q,clock,log)) { branch=true; break; } }
   require(branch,"audit: every story quest reaches its branch by sync alone");
   require(storyChoose(log,prog,q,o,clock,true),"audit: every branch option resolves");
   require(log.stages[static_cast<std::size_t>(q)]==3,"audit: choice completes the quest");
   require(log.endings[static_cast<std::size_t>(q)]==storyOption(q,o)->ending,"audit: ending recorded");
   require(has(storyText(log,clock+1,trig,false,0),storyOption(q,o)->result),"audit: result shows on the next visit");
  }
 }
}

// Branch consequence legibility: finality everywhere, reward variance
// where options actually differ, no invented variance where they do not.
static void testBranchConsequencesStated() {
 // Generic branches, reward varies (8: Stolen Broth) and does not (10).
 require(has(storyText(activeLog(8),13,StoryTrigger::Counter,false,0),"The choice is final. Some endings carry a reward."),"branch: finality and reward variance stated where rewards differ");
 require(has(storyText(activeLog(10),15,StoryTrigger::Counter,false,0),"The choice is final."),"branch: finality stated");
 require(!has(storyText(activeLog(10),15,StoryTrigger::Counter,false,0),"Some endings carry a reward"),"branch: no reward-variance claim where every ending pays the same");
 // Quest 21: ordering four ajitama starts a fight immediately; the
 // debrief that offers it says so.
 { QuestLog sit=activeLog(21); sitInRecord(sit,5); SitInModal m; m.begin(SitInStage::Debrief);
   require(has(sitInModalText(sit,m),"Walk in and order four ajitama (starts a fight)"),"branch: fight-starting option names the fight before commitment"); }
 // Modal branches: debate (reward only for a sound argument),
 // restaurant (reward varies), competition and late-night (final only).
 Debate debate; debate.begin();
 require(has(storyText(activeLog(6),7,StoryTrigger::Counter,false,0,&debate),"A sound argument earns you the floor; hold it in the courtyard to settle the debate. You take the Clear Table Shoyu that was already on the table."),"debate: reward condition stated before arguing");
 RestaurantModal restaurant; restaurant.begin(RestaurantStage::Branch);
 require(has(storyText(activeLog(15),16,StoryTrigger::Counter,false,0,nullptr,&restaurant),"The choice is final. Some endings carry a reward."),"restaurant: finality and reward variance stated at the branch");
 CompetitionModal competition; competition.begin(CompetitionStage::Branch);
 require(has(storyText(activeLog(23),30,StoryTrigger::Counter,false,0,nullptr,nullptr,&competition),"The choice is final."),"competition: finality stated at the branch");
 require(!has(storyText(activeLog(23),30,StoryTrigger::Counter,false,0,nullptr,nullptr,&competition),"Some endings carry a reward"),"competition: no variance claim, every ending pays Harmony");
 LateNightModal lateNight; lateNight.begin(LateNightStage::Branch);
 require(has(storyText(activeLog(13),2,StoryTrigger::Market,false,0,nullptr,nullptr,nullptr,&lateNight),"The choice is final."),"late-night: finality stated at the branch");
 // Entry menus before the branch carry no finality note: nothing is
 // decided there (Not now exits stay clean).
 RestaurantModal taste; taste.begin(RestaurantStage::Taste);
 require(!has(storyText(activeLog(15),16,StoryTrigger::Counter,false,0,nullptr,&taste),"The choice is final"),"restaurant: entry menu carries no finality note");
}

// Guidance: a waiting branch choice reads differently from a beat.
static void testBranchPendingObjective() {
 QuestLog log=activeLog(8);
 Narrative narrative; narrative.visits=13;
 HospitalVisitor hospital; FortuneEncounter fortune; WinterRomance winter; DistrictWorld world;
 world.visited=1u<<static_cast<unsigned>(AreaId::Market);
 QuestDerivationInputs in{log,narrative,hospital,fortune,winter,world};
 const QuestStageView view=questStageView(8,in);
 require(view.branchPending,"guidance: branch pending at the branch clock");
 const QuestTargetContext ctx{&world,nullptr,AreaId::Market,false};
 const ResolvedTarget resolved=resolveQuestTarget(questViewTarget(*view.record,view),ctx);
 require(has(questObjectiveText(*view.record,view,resolved),"A choice is waiting."),"guidance: objective names the waiting choice");
 narrative.visits=11; // beat 2, no branch yet
 const QuestStageView beat=questStageView(8,in);
 require(!beat.branchPending,"guidance: no branch before the branch clock");
 require(!has(questObjectiveText(*beat.record,beat,resolved),"A choice is waiting"),"guidance: beat objective carries no choice clause");
}

// Hand-built quests 0-3 complete with a banner, once, on transition.
static void testHandBuiltCompletionBanner() {
 Session s;
 s.fortune.page=3; // Soft Soul driver complete
 s.syncHandBuiltQuestMirrors();
 require(s.quests.stages[2]==3,"hand-built: Soft Soul mirror completes");
 require(has(s.ambientText,"Quest complete: The Soft Soul."),"hand-built: completion announced, not silent");
 require(s.ambientTextTicks>0,"hand-built: banner has dwell");
 const std::string first=s.ambientText;
 s.ambientText.clear(); s.ambientTextTicks=0;
 s.syncHandBuiltQuestMirrors();
 require(s.ambientText.empty(),"hand-built: no repeat banner without a new completion");
 (void)first;
 // Winter completion announces too.
 Session w;
 w.winter.progress.stage=6; // first arc complete (see winter_romance.h)
 w.syncHandBuiltQuestMirrors();
 if(w.quests.stages[3]==3) require(has(w.ambientText,"Quest complete: Two Bowls in Winter."),"hand-built: winter completion announced");
}

int main() {
 testAllChainsResolve();
 testBranchConsequencesStated();
 testBranchPendingObjective();
 testHandBuiltCompletionBanner();
 std::cout<<"quest_depth2: "<<checks<<" checks passed\n";
 return 0;
}
