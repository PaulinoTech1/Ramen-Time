// Quest depth pass 6 (2026-12-10). Audit: 24 quests lifecycles,
// branch permanence (20 story quests), rewards, markers/targets.
// Gaps: a choice recorded before activation loaded valid, then
// storySync activated the quest into a permanently stuck active
// state (choice already set, so no branch, no completion, ever); resultDue ignored the option count, so a
// corrupt choice past the options rendered an empty result line;
// targetAreaVisited shifted the visited mask by a corrupt area
// (UB) and targetBossDiscovered indexed past the boss table;
// a corrupt legacy area poisoned NPC resolution; marker text
// crashed on a null title; the active-quest map destination
// returned corrupt areas verbatim. Quest 7/H4/Leave untouched.
#include <cstdio>
#include <string>
#include "gameplay/quest_active.h"
using namespace ramen;
static int fails=0,checks=0;
static void req(bool c,const char* m){checks++; if(!c){fails++; std::printf("FAIL %s\n",m);}}
static std::string payload(int quest,int stage,int ending,int choice,int mark,int chosen){
 std::string p;
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==quest?stage:0)+" ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==quest?ending:0)+" ";
 p+="0 ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==quest?choice:0)+" ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==quest?mark:0)+" ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==quest?chosen:0)+" ";
 return p;
}
static bool tryLoad(const std::string& p,QuestLog& q){
 return loadQuests("RTQUEST 2 "+std::to_string(mealHash(p))+"\n"+p,q);
}
int main(){
 // Pre-activation branch state never loads; refusal mutates nothing.
 for(int stage=0;stage<2;stage++){
  QuestLog keep; keep.stages[1]=2;
  req(!tryLoad(payload(4,stage,0,1,0,0),keep),"choice before activation rejected");
  req(keep.stages[1]==2 && keep.stages[4]==0,"refused load mutates nothing");
 }
 // Marks/chosenAt before activation stay representable (story
 // roundtrip fixture); only the choice wedges the quest.
 { QuestLog q; req(tryLoad(payload(13,0,0,0,2,0),q),"chain marks before activation still load"); }
 { QuestLog q; req(tryLoad(payload(4,0,0,0,0,9),q),"chosenAt before activation still loads"); }
 // Active and completed branch state still loads (depth 5 fixture).
 { QuestLog q; req(tryLoad(payload(4,2,0,1,0,9),q),"active quest with choice still loads"); }
 { QuestLog q; req(tryLoad(payload(4,3,1,1,0,9),q),"completed quest with choice loads"); }
 { QuestLog q; req(tryLoad(payload(13,2,0,0,2,0),q),"active chain quest with marks loads"); }
 // The stuck state is unreachable through the loader, and a clean
 // log still syncs, branches, chooses once, and cannot re-choose.
 {
  QuestLog log; CampaignProgress prog;
  storySync(log,100,StoryTrigger::Counter);
  req(log.stages[4]==2 && storyAtBranch(4,100,log),"clean quest reaches branch");
  req(storyChoose(log,prog,4,0,100,true),"first choice resolves");
  req(!storyChoose(log,prog,4,1,101,true),"branch choice is permanent");
  req(log.choices[4]==1,"recorded choice unchanged");
 }
 // Result due only for a choice inside the option range.
 for(int quest:kStoryQuestOrder){
  QuestLog log; const auto q=static_cast<std::size_t>(quest);
  log.stages[q]=3; log.endings[q]=1; log.chosenAt[q]=10;
  log.choices[q]=1;
  req(storyQuestState(log,quest,11).resultDue,"valid choice result due next visit");
  log.choices[q]=static_cast<std::uint8_t>(storyOptionCount(quest)+1);
  if(log.choices[q]<=5){
   req(!storyQuestState(log,quest,11).resultDue,"choice past options never result-due");
   req(storyText(log,11,questRecord(quest)->trigger==QuestTrigger::Market?StoryTrigger::Market:StoryTrigger::Counter,false,0).find("] \n")==std::string::npos,"no empty result line");
  }
 }
 // Corrupt marker/target inputs fail closed, never UB.
 {
  DistrictWorld world; world.visited=(1u<<kWorldAreas)-1;
  QuestTargetContext ctx{&world,nullptr,AreaId::Count,false};
  req(targetAreaVisited(ctx,AreaId::Market),"visited area reads visited");
  req(!targetAreaVisited(ctx,(AreaId)99),"corrupt area not visited");
  req(!targetAreaVisited(ctx,(AreaId)-3),"negative area not visited");
  BossProgress bosses;
  QuestTargetContext bctx{&world,&bosses,AreaId::Count,false};
  req(!targetBossDiscovered(bctx,(BossId)99),"corrupt boss not discovered");
  req(!targetBossDiscovered(bctx,(BossId)-1),"negative boss not discovered");
  // Legacy NPC key under a corrupt legacy area: name resolves, no place.
  QuestTarget t{}; t.kind=TargetKind::Npc; t.table=4; t.ref=-1; t.key="Someone Named";
  QuestTargetContext lctx{&world,nullptr,(AreaId)99,false};
  const ResolvedTarget r=resolveQuestTarget(t,lctx);
  req(r.resolved && r.area==AreaId::Count,"corrupt legacy area carries no place");
  // Recovery marker under a corrupt area is suppressed.
  QuestLog log; Narrative nar; HospitalVisitor hosp; FortuneEncounter fort; WinterRomance win;
  QuestDerivationInputs in{log,nar,hosp,fort,win,world};
  req(questMapMarkers(in,&bosses,-1,(AreaId)99,"errand").empty(),"corrupt recovery area no marker");
  req(questMapMarkers(in,&bosses,-1,AreaId::Market,"errand").size()==1,"valid recovery marker kept");
 }
 // Marker text with a corrupt record renders nothing, never crashes.
 {
  QuestRecord rec{}; rec.title=nullptr; rec.objectiveTemplate="Go {target}";
  QuestStageView view{0,2,0,&rec,nullptr,false,false};
  ResolvedTarget res; res.resolved=true; res.name="X"; res.marker="[place]";
  req(questMarkerText(rec,view,res).empty(),"null title marker empty");
 }
 // Active-quest map destination never returns a corrupt area.
 req(activeEffectiveMapDestination(AreaId::Canal,true,AreaId::Market,true,AreaId::Market,AreaId::Market)==AreaId::Canal,"manual destination wins");
 req(activeEffectiveMapDestination((AreaId)99,true,AreaId::Canal,true,AreaId::Market,AreaId::Market)==AreaId::Canal,"corrupt manual ignored for target");
 req(activeEffectiveMapDestination(AreaId::Count,true,(AreaId)99,true,AreaId::Market,AreaId::Canal)==AreaId::Canal,"corrupt target falls to campaign");
 req(activeEffectiveMapDestination(AreaId::Count,true,AreaId::Canal,false,(AreaId)-3,AreaId::Market)==AreaId::Market,"corrupt current falls to campaign");
 req(activeEffectiveMapDestination(AreaId::Count,false,AreaId::Canal,true,AreaId::Market,(AreaId)77)==AreaId::Count,"corrupt campaign is no destination");
 // All 24 lifecycles move forward only.
 for(int quest=0;quest<kQuestCount;quest++){
  QuestLog log;
  req(!log.activate(quest) && !log.complete(quest,1),"no skipping discovery");
  req(log.discover(quest) && !log.discover(quest),"discover once");
  req(log.activate(quest) && !log.activate(quest),"activate once");
  req(log.complete(quest,1) && !log.complete(quest,2),"complete once, ending permanent");
  req(log.endings[static_cast<std::size_t>(quest)]==1,"first ending kept");
 }
 std::printf("quest_depth6 %d checks %d fails\n",checks,fails);
 return fails?1:0;
}
