#include <cstdio>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/quest_markers.h"
using namespace ramen;
static int fails=0,checks=0;
static void req(bool c,const char* m){checks++; if(!c){fails++; std::printf("FAIL %s\n",m);}}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
int main(){
 Narrative nar; nar.visits=30; HospitalVisitor hosp; FortuneEncounter fort; WinterRomance win;
 DistrictWorld world; world.visited=(1u<<kWorldAreas)-1; world.visits[0]=30;
 BossProgress bosses; CampaignProgress prog; std::array<PlayerLoadout,12> loadouts{};
 // Branch-pending active story quest: journal names objective + choice, marker too.
 QuestLog log; log.stages[8]=2;
 QuestDerivationInputs in{log,nar,hosp,fort,win,world};
 QuestJournalContext ctx{in,&bosses,&prog,&loadouts};
 const std::string journal=questJournalText(ctx);
 req(has(journal,"Next: The restaurant owner believes a recipe was leaked."),"journal branch objective");
 req(has(journal,"A choice is waiting."),"journal choice waiting");
 auto markers=questMapMarkers(in,&bosses);
 req(markers.size()==1,"one marker");
 if(!markers.empty()) req(has(markers[0].line,"A choice is waiting."),"marker choice waiting");
 // Beat-stage active quest: journal objective, no choice suffix.
 QuestLog log2; log2.stages[4]=2; Narrative nar2; nar2.visits=4;
 QuestDerivationInputs in2{log2,nar2,hosp,fort,win,world};
 QuestJournalContext ctx2{in2,&bosses,&prog,&loadouts};
 const std::string j2=questJournalText(ctx2);
 req(!has(j2,"Next: The mathematician predicts rain."),"beat entry shows beat text, no Next line");
 req(!has(j2,"A choice is waiting."),"no choice suffix at beat");
 auto m2=questMapMarkers(in2,&bosses);
 if(!m2.empty()) req(!has(m2[0].line,"A choice is waiting."),"marker no choice suffix at beat");
 // NPC reactions at branch stage, none undiscovered/completed.
 req(questDialogueOverrideForNpc(NpcId::RecipeBroker,in)!=nullptr,"Silas reacts to stolen broth branch");
 QuestLog log3; QuestDerivationInputs in3{log3,nar,hosp,fort,win,world};
 req(questDialogueOverrideForNpc(NpcId::RecipeBroker,in3)==nullptr,"no override undiscovered");
 QuestLog log4; log4.stages[8]=3; log4.choices[8]=1; log4.endings[8]=1;
 QuestDerivationInputs in4{log4,nar,hosp,fort,win,world};
 req(questDialogueOverrideForNpc(NpcId::RecipeBroker,in4)==nullptr,"no override completed");
 req(!kQuestDialogueOverrides.empty(),"overrides populated");
 for(const auto&e:kQuestDialogueOverrides){
  req(e.line!=nullptr&&e.line[0]!=0,"override line nonempty");
  req(e.quest>=0&&e.quest<kQuestCount,"override quest in range");
  const QuestRecord* rec=questRecord(e.quest);
  req(rec!=nullptr&&e.stageFirst==rec->dialogueHooks.branchStage&&e.stageLast==e.stageFirst,"override at branch stage only");
 }
 std::printf("quest_depth3 %d checks %d fails\n",checks,fails);
 return fails?1:0;
}
