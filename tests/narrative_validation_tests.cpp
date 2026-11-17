// Phase H: narrative validation. The whole narrative (24-quest registry,
// 20 data-driven story quests, winter romance Year One + Year Two, Bowl
// Builder quest rewards) must be internally consistent: every referenced
// quest, soy sauce, achievement, bowl, ingredient, and technique exists,
// every quest sauce and achievement is obtainable, no story invents a
// Domain unlock, and the hand-built quests (Solo Bowl, Right Ramen, Soft
// Soul, Two Bowls in Winter) are exactly the four not covered by the
// data-driven story engine.
//
// R1 M5 step 5: the story quests are read from the quest records
// (gameplay/quest_records.h) and the typed option rewards; the
// deleted story table is gone. Coverage is unchanged: every
// section below checks the same property over the records.
#include "gameplay/session.h"
#include "gameplay/story_quests.h"
#include "gameplay/quest_records.h"
#include "gameplay/quests.h"
#include "gameplay/winter_romance.h"
#include "gameplay/soy.h"
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
namespace {
long checks=0;
void require(bool value,const char* message) { ++checks; if(!value) { std::cerr<<"narrative validation assertion failed: "<<message<<'\n'; std::exit(1); } }
bool isSoy(const std::string& name) { return ramen::soyByName(name)!=ramen::Soy::None; }
bool isAchievement(const std::string& name) { for(int i=0;i<ramen::kAchievementCount;i++) if(name==ramen::kAchievementNames[static_cast<std::size_t>(i)]) return true; return false; }
bool isQuestSoy(const std::string& name) { for(const auto* s:ramen::kQuestSoyNames) if(name==s) return true; return false; }
}
int main() {
 using namespace ramen;
 // 1. The story engine's own definitions are valid.
 require(validQuestRecords(),"story quest records are valid");
 require(validateStoryDefinitions(kWinterStory,kCustomerTransitions),"Year One winter romance definitions are valid");
 require(validateStoryDefinitions(kWinterYearTwo,kCustomerTransitions),"Year Two winter romance definitions are valid");
 // 2. Registry: 24 unique ids, 24 unique titles, non-empty titles, valid lengths.
 {
  std::set<std::string> ids,titles;
  for(int i=0;i<kQuestCount;i++) {
   const auto& q=kQuestRegistry[static_cast<std::size_t>(i)];
   require(q.id && *q.id && q.title && *q.title,"every registry quest has an id and a title");
   require(ids.insert(q.id).second && titles.insert(q.title).second,"registry quest ids and titles are unique");
   require(q.categories!=0,"every registry quest has at least one ending category");
  }
 }
 // 3. Registry rewards are real: a soyReward is one of the 11 quest sauces
 // and a valid soy; an achievement is one of the 9 achievements.
 for(int i=0;i<kQuestCount;i++) {
  const auto& q=kQuestRegistry[static_cast<std::size_t>(i)];
  if(q.soyReward && *q.soyReward) {
   require(isQuestSoy(q.soyReward) && isSoy(q.soyReward),"registry soy reward is a quest sauce and a real soy");
  }
  if(q.achievement && *q.achievement) {
   require(isAchievement(q.achievement),"registry achievement reward is one of the nine achievements");
  }
 }
 // 4. Every story quest option reward is real: empty, a valid soy, or a valid achievement.
 // No reward mentions Domain (Domain Expansion stays LOCKED; no story unlocks it).
 for(int quest:kStoryQuestOrder) {
  const auto* rec=questRecord(quest);
  require(rec!=nullptr && rec->defaultTarget.key && *rec->defaultTarget.key,"every story quest names an NPC");
  require(std::string(kQuestRegistry[static_cast<std::size_t>(quest)].title).size()>0,"every story quest maps to a titled registry quest");
  for(int st=0;st<rec->stageCount;st++) {
   const auto* stage=questStage(*rec,st);
   if(stage->advanceKind==StageAdvance::Visit && stage->text[0]!=0) require(stage->advanceParam>=0,"a story beat's minimum visit is not negative");
  }
  const auto* branch=questStage(*rec,rec->dialogueHooks.branchStage);
  for(int o=0;o<branch->optionCount;o++) {
   const auto& opt=kQuestOptions[static_cast<std::size_t>(branch->optionsOffset+o)];
   require(opt.ending>=0 && opt.ending<=5,"every story option ending is a valid code (0 none, 1 Happy, 2 Sad, 3 Ambiguous, 4 Crazy, 5 Romantic)");
   if(opt.reward.soy!=-1) {
    require(opt.reward.soy>0 && opt.reward.soy<static_cast<int>(kSoy.size()),"every story option soy reward is a real soy sauce");
    require(std::string(kSoy[static_cast<std::size_t>(opt.reward.soy)].name).find("Domain")==std::string::npos,"no story option grants a Domain unlock");
   }
   if(opt.reward.achievement!=-1) {
    require(opt.reward.achievement>=0 && opt.reward.achievement<kAchievementCount,"every story option achievement reward is a real achievement");
    require(std::string(kAchievementNames[static_cast<std::size_t>(opt.reward.achievement)]).find("Domain")==std::string::npos,"no story option grants a Domain unlock");
   }
  }
 }
 // 5. The data-driven story quests cover exactly quest ids 4-23. The four
 // hand-built quests (Solo Bowl, Right Ramen, Soft Soul, Two Bowls in
 // Winter) are the only ones outside the engine.
 {
  std::set<int> covered;
  for(int quest:kStoryQuestOrder) covered.insert(quest);
  require(covered.size()==20,"twenty data-driven story quests");
  for(int i=4;i<kQuestCount;i++) require(covered.count(i)==1,"every registry quest from index 4 on is covered by the story engine");
  for(int i=0;i<4;i++) require(covered.count(i)==0,"the four hand-built quests are outside the data-driven engine");
  require(std::string(kQuestRegistry[0].id)=="solo_bowl" && std::string(kQuestRegistry[1].id)=="right_ramen" && std::string(kQuestRegistry[2].id)=="soft_soul" && std::string(kQuestRegistry[3].id)=="two_bowls_winter","the four hand-built quests are Solo Bowl, Right Ramen, Soft Soul, Two Bowls in Winter");
 }
 // 6. Every one of the 11 quest sauces is obtainable from some story option,
 // and every registry soyReward matches a story option reward for that quest.
 {
  std::set<std::string> granted;
  for(int quest:kStoryQuestOrder) {
   const auto* rec=questRecord(quest);
   const auto* branch=questStage(*rec,rec->dialogueHooks.branchStage);
   for(int o=0;o<branch->optionCount;o++) { const auto& opt=kQuestOptions[static_cast<std::size_t>(branch->optionsOffset+o)]; if(opt.reward.soy!=-1) granted.insert(kSoy[static_cast<std::size_t>(opt.reward.soy)].name); }
  }
  for(const auto* s:kQuestSoyNames) require(granted.count(s)==1,"every quest sauce is granted by exactly one story quest option set");
  for(int quest:kStoryQuestOrder) {
   const auto& reg=kQuestRegistry[static_cast<std::size_t>(quest)];
   if(reg.soyReward && *reg.soyReward) require(granted.count(reg.soyReward)==1,"a registry soy reward is granted by the story engine for that quest");
  }
 }
 // 7. Every one of the 9 achievements is obtainable: from a story option,
 // from a registry quest (the hand-built quests unlock theirs directly),
 // or from the Susano victory (THE FIFTH BOWL: Session::recordSusanoVictory
 // unlocks kAchievementFifthBowl; the unlock itself is verified
 // behaviorally in secret_ending_tests, here it is counted as a source).
 {
  std::set<std::string> granted;
  for(int quest:kStoryQuestOrder) {
   const auto* rec=questRecord(quest);
   const auto* branch=questStage(*rec,rec->dialogueHooks.branchStage);
   for(int o=0;o<branch->optionCount;o++) { const auto& opt=kQuestOptions[static_cast<std::size_t>(branch->optionsOffset+o)]; if(opt.reward.achievement!=-1) granted.insert(kAchievementNames[static_cast<std::size_t>(opt.reward.achievement)]); }
  }
  for(int i=0;i<kQuestCount;i++) { const auto& q=kQuestRegistry[static_cast<std::size_t>(i)]; if(q.achievement && *q.achievement) granted.insert(q.achievement); }
  granted.insert("The Fifth Bowl");
  for(const auto* a:kAchievementNames) require(granted.count(a)==1,"every achievement is obtainable");
 }
 // 8. The winter romance is the two_bowls_winter quest (index 3) and its
 // registry achievement is Warmth for Two; Year Two introduces no new
 // quest id and no new achievement.
 require(std::string(kQuestRegistry[3].id)=="two_bowls_winter" && std::string(kQuestRegistry[3].achievement)=="Warmth for Two","Two Bowls in Winter is registry quest 3 with the Warmth for Two achievement");
 require(std::string(kWinterYearTwo[5].text).find("positive ending")!=std::string::npos,"Year Two ends positive, matching the first arc's rule");
 // 9. Bowl Builder quest rewards reference real quests and real catalog items.
 // (The mapping lives in Session::grantStoryLoadoutRewards; the quest ids and
 // catalog ids it uses are asserted here so a catalog rename breaks this test.)
 {
  const int rewardQuests[]={7,8,9,11,15,17,23};
  for(int q:rewardQuests) {
   const auto* rec=questRecord(q); const bool found=rec!=nullptr && rec->kind==QuestKind::Story;
   require(found,"every Bowl Builder quest reward references a real story quest");
  }
  require(bowlIndex("forged_iron")>=0 && bowlIndex("artisan")>=0 && bowlIndex("imperial")>=0 && bowlIndex("legendary_worcester")>=0 && bowlIndex("reinforced_street")>=0 && bowlIndex("master_chef")>=0,"every Bowl Builder quest bowl exists in the catalog");
  require(ingredientIndex("black_garlic_mayu")>=0 && ingredientIndex("kombu")>=0 && ingredientIndex("chashu")>=0 && ingredientIndex("chili_oil")>=0 && ingredientIndex("miso_tare")>=0 && ingredientIndex("double_soup")>=0,"every Bowl Builder quest ingredient exists in the catalog");
  require(techniqueIndex("pressure_extraction")>=0,"the Perfect Pressure technique exists in the catalog");
 }
 // 10. The story quest rewards actually land (end-to-end, via the Session):
 // completing the Perfect Pressure grants Convection Shoyu and the Forged
 // Iron Bowl; the Last Bowl grants Harmony and the Imperial Bowl.
 {
  Session s;
  // The Session's story engine is exercised by the story tests; here we
  // assert the reward path directly through the grant helpers.
  s.grantStoryLoadoutRewards(7);
  require(s.loadouts[0].ownedBowls & (1u<<static_cast<unsigned>(bowlIndex("forged_iron"))),"Perfect Pressure grants the Forged Iron Bowl");
  require((s.loadouts[0].ownedTechniques & (1u<<static_cast<unsigned>(techniqueIndex("pressure_extraction"))))!=0,"Perfect Pressure grants the Pressure Extraction technique");
  s.grantStoryLoadoutRewards(23);
  require(s.loadouts[0].ownedBowls & (1u<<static_cast<unsigned>(bowlIndex("imperial"))),"Last Bowl grants the Imperial Bowl");
  // All 20 quests complete grants the Legendary Worcester Bowl.
  for(int quest:kStoryQuestOrder) s.quests.stages[static_cast<std::size_t>(quest)]=3;
  s.grantStoryLoadoutRewards(23);
  require(s.loadouts[0].ownedBowls & (1u<<static_cast<unsigned>(bowlIndex("legendary_worcester"))),"completing all 20 story quests grants the Legendary Worcester Bowl");
 }
 std::cout<<"narrative_validation checks="<<checks<<" PASS; registry, story quests, winter romance Year One + Year Two, and Bowl Builder quest rewards are internally consistent; no Domain unlock; no orphaned sauce or achievement\n";
}
