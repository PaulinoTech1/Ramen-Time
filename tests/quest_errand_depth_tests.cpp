// Quest and errand depth audit (autonomous refinement, 2026-12-09).
// Denominator: all 24 quests, 114 stages, 65 branch options, 12 areas.
// Invariants: every quest states an objective and a target (or a stated
// no-target reason); every option states its result; completing a story
// quest announces completion and names every granted reward part plus
// XP in the ambient banner (no silent grants); every outdoor district
// carries side content (street pets) so no district is only a boss
// and a gate. Canon pins: Kuru Kuru is the first shop; quest triggers
// stay Counter/Market/World as authored.
#include "gameplay/session.h"
#include <iostream>
#include <cstdlib>
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"quest_errand_depth assertion failed: "<<why<<'\n'; std::exit(1); } }
bool has(const std::string& s,const char* needle) { return s.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 require(kQuestCount==24 && kQuestStageCount==114 && kQuestOptionCount==65,"audit denominator is 24 quests, 114 stages, 65 options");
 for(int q=0;q<kQuestCount;q++) {
  const auto& r=kQuestRecords[static_cast<std::size_t>(q)];
  require(r.title && *r.title && r.description && *r.description,"every quest has a title and description");
  require(r.objectiveTemplate && *r.objectiveTemplate,"every quest states an objective");
  require(has(r.objectiveTemplate,"{target}") || r.defaultTarget.kind!=TargetKind::None || (r.noTargetReason && *r.noTargetReason),
          "every objective resolves to a target or states why it has none");
  for(int s=0;s<r.stageCount;s++) {
   const auto& st=kQuestStages[static_cast<std::size_t>(r.stageOffset+s)];
   for(int o=0;o<st.optionCount;o++) {
    const auto& op=kQuestOptions[static_cast<std::size_t>(st.optionsOffset+o)];
    require(op.text && *op.text && op.result && *op.result,"every branch option states its choice and result");
   }
  }
 }
 // Completion feedback: choosing completes the quest and grants rewards;
 // the banner must say so, naming each granted part. Quest 6 grants
 // Clear Table Shoyu through the option; quest 8 also grants loadout
 // parts (Artisan Ramen Bowl, Black Garlic Mayu) through the record.
 {
  Session s; s.setProgressionV2(true);
  s.quests.stages[6]=2;
  require(storyChoose(s.quests,s.progress,6,0,7,true),"debate choice completes quest 6");
  s.storyQuests.lastChoiceQuest=6; s.storyQuests.lastChoiceOption=0;
  s.storyChoiceFight(1u);
  require(has(s.ambientText,"Quest complete"),"completion is announced, not silent");
  require(has(s.ambientText,"The Great Ramen Debate"),"banner names the completed quest");
  require(has(s.ambientText,"Clear Table Shoyu"),"banner names the granted soy");
  require(has(s.ambientText,"250 XP"),"banner states the XP grant");
  require(s.ambientTextTicks>0,"banner rides the ambient channel with a lifetime");
  require(s.counterQuestCompletionText()==s.ambientText,"counter HUD receives the reward banner");
  s.ambientTextTicks=0;
  require(s.counterQuestCompletionText().empty(),"counter HUD stops showing the expired banner");
 }
 {
  Session s; s.setProgressionV2(true);
  s.quests.stages[8]=2;
  require(storyChoose(s.quests,s.progress,8,0,13,true),"stolen broth choice completes quest 8");
  s.storyQuests.lastChoiceQuest=8; s.storyQuests.lastChoiceOption=0;
  s.storyChoiceFight(1u);
  require(has(s.ambientText,"Quest complete") && has(s.ambientText,"The Stolen Broth"),"quest 8 completion announced");
  require(has(s.ambientText,"Supplier's Shoyu"),"banner names option soy");
  require(has(s.ambientText,"Artisan Ramen Bowl"),"banner names record bowl reward");
  require(has(s.ambientText,"Black Garlic Mayu"),"banner names record ingredient reward");
 }
 // A quest with no reward still announces completion and XP, and does
 // not invent a reward line. Quest 10 (Listening Bowl) has kNoReward.
 {
  Session s; s.setProgressionV2(true);
  s.quests.stages[10]=2;
  require(storyChoose(s.quests,s.progress,10,0,15,true),"listening choice completes quest 10");
  s.storyQuests.lastChoiceQuest=10; s.storyQuests.lastChoiceOption=0;
  s.storyChoiceFight(1u);
  require(has(s.ambientText,"Quest complete") && has(s.ambientText,"The Listening Bowl"),"rewardless completion still announced");
  require(!has(s.ambientText,"Reward:"),"no invented reward line for a rewardless quest");
 }
 // District side-content floor: every outdoor district has street pets
 // to meet between bosses; interiors are exempt by design.
 {
  int outdoor=0;
  for(int a=0;a<kWorldAreas;a++) {
   const auto area=static_cast<AreaId>(a);
   if(area==AreaId::TechnocopiaLobby || area==AreaId::TechnocopiaResearch) continue;
   ++outdoor;
   StreetPets pets; pets.rebuildForArea(area);
   require(pets.count>=2,"every outdoor district carries at least two street pets");
  }
  require(outdoor==10,"ten outdoor districts audited");
 }
 std::cout<<"quest_errand_depth: "<<checks<<" checks passed\n";
 return 0;
}
