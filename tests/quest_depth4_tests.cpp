// Quest depth pass 4 (2026-12-10). Audit: 24 quests x lifecycles
// 1/2/3 journal+markers, branch permanence, rewards, completion
// banners, NPC overrides. Gaps: branch-pending journal/marker said
// "A choice is waiting." twice (objective already appends it);
// hand-built completion banner never named the achievement granted,
// and simultaneous completions overwrote each other; story banner
// never named the Legendary Worcester Bowl granted when the last of
// the 20 story quests completes. Quest 7/H4/Leave/farming untouched.
#include <cstdio>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
using namespace ramen;
static int fails=0,checks=0;
static void req(bool c,const char* m){checks++; if(!c){fails++; std::printf("FAIL %s\n",m);}}
static bool has(const std::string&s,const std::string&n){return s.find(n)!=std::string::npos;}
static int cnt(std::string s,const std::string&n){for(auto&c:s) if(c=='\n'||c=='\t') c=' '; std::string t; bool sp=true; for(char c:s){if(c==' '){if(!sp)t+=c; sp=true;}else{t+=c;sp=false;}} int k=0;size_t p=0;while((p=t.find(n,p))!=std::string::npos){k++;p+=n.size();}return k;}
int main(){
 // Every branch-pending story quest: journal and marker say it once.
 int branchQuests=0;
 for(int q=4;q<kQuestCount;q++){
  Narrative nar; nar.visits=40; HospitalVisitor hosp; FortuneEncounter fort; WinterRomance win;
  DistrictWorld world; world.visited=(1u<<kWorldAreas)-1; world.visits[0]=40;
  BossProgress bosses; CampaignProgress prog; std::array<PlayerLoadout,12> lo{};
  QuestLog log; log.stages[static_cast<size_t>(q)]=2;
  // Chain quests 13/15/23 reach branch at marks step 2.
  if(q==13||q==15||q==23) log.marks[static_cast<size_t>(q)]=2;
  QuestDerivationInputs in{log,nar,hosp,fort,win,world};
  if(!questStageView(q,in).branchPending) continue;
  branchQuests++;
  QuestJournalContext ctx{in,&bosses,&prog,&lo};
  req(cnt(questJournalText(ctx),"A choice is waiting.")==1,"journal choice waiting once");
  auto markers=questMapMarkers(in,&bosses);
  req(markers.size()==1,"one marker per branch quest");
  if(!markers.empty()) req(cnt(markers[0].line,"A choice is waiting.")==1,"marker choice waiting once");
 }
 req(branchQuests==20,"all 20 story quests reach branch pending");
 // Hand-built completion names its achievement.
 {
  Session s; s.fortune.page=3; s.syncHandBuiltQuestMirrors();
  req(has(s.ambientText,"Quest complete: The Soft Soul."),"soft soul banner");
  req(has(s.ambientText,"Quiet Kindness achievement"),"soft soul banner names achievement");
 }
 // Simultaneous hand-built completions: both named, neither overwritten.
 {
  Session s; s.fortune.page=3; s.winter.progress.stage=6; s.syncHandBuiltQuestMirrors();
  if(s.quests.stages[3]==3){
   req(has(s.ambientText,"The Soft Soul"),"simultaneous: soft soul named");
   req(has(s.ambientText,"Two Bowls in Winter"),"simultaneous: winter named");
   req(has(s.ambientText,"Warmth for Two achievement"),"simultaneous: winter achievement named");
  }
 }
 // Last story quest completion names the legendary bowl it grants.
 {
  Session s;
  for(int q:kStoryQuestOrder) if(q!=10){ s.quests.stages[static_cast<size_t>(q)]=3; s.quests.endings[static_cast<size_t>(q)]=1; s.quests.choices[static_cast<size_t>(q)]=1; }
  s.quests.stages[10]=3; s.quests.endings[10]=1; s.quests.choices[10]=1;
  s.storyQuests.lastChoiceQuest=10; s.storyQuests.lastChoiceOption=0;
  s.storyChoiceFight(1u);
  req(has(s.ambientText,"Quest complete: The Listening Bowl."),"last story banner");
  req(has(s.ambientText,"Legendary Worcester Bowl"),"last story banner names legendary bowl");
  const int idx=bowlIndex("legendary_worcester");
  req(idx>=0 && (s.loadouts[0].ownedBowls&(1u<<static_cast<unsigned>(idx)))!=0,"legendary bowl granted");
 }
 std::printf("quest_depth4 %d checks %d fails\n",checks,fails);
 return fails?1:0;
}
