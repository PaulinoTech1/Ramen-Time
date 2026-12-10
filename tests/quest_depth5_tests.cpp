// Quest depth pass 5 (2026-12-10). Audit: 24 quests lifecycles,
// branch permanence, rewards, markers, banners. Gaps: RTQUEST load
// narrowed integers before range-checking, so 259/257/261 wrapped to
// a valid completed quest with a choice; storyChoose had no branch
// gate, so choosing before the branch clock completed the quest and
// skipped every beat, and a negative clock wrapped chosenAt so the
// result visit never came due; quest-complete banners used a fixed
// 300-tick dwell, under half the reading budget for a long banner
// and ignoring Longer prompts. Quest 7/H4/Leave untouched.
#include <cstdio>
#include <string>
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
using namespace ramen;
static int fails=0,checks=0;
static void req(bool c,const char* m){checks++; if(!c){fails++; std::printf("FAIL %s\n",m);}}
static std::string payload(int stage0,int ending0,long long ach,int choice0,int mark0,int chosen0){
 std::string p;
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==0?stage0:0)+" ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==0?ending0:0)+" ";
 p+=std::to_string(ach)+" ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==0?choice0:0)+" ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==0?mark0:0)+" ";
 for(int i=0;i<kQuestCount;i++) p+=std::to_string(i==0?chosen0:0)+" ";
 return p;
}
static bool tryLoad(const std::string& p,QuestLog& q){
 return loadQuests("RTQUEST 2 "+std::to_string(mealHash(p))+"\n"+p,q);
}
int main(){
 // Wrapped integers never load as a valid quest state, and a
 // refused load leaves the destination untouched.
 {
  QuestLog keep; keep.stages[1]=2;
  req(!tryLoad(payload(259,257,0,261,0,0),keep),"wrapped stage/ending/choice rejected");
  req(keep.stages[1]==2 && keep.stages[0]==0,"refused load mutates nothing");
  req(!tryLoad(payload(-253,1,0,0,0,0),keep),"negative stage rejected");
  req(!tryLoad(payload(0,0,512,0,0,0),keep),"achievement bit 9 rejected");
  req(!tryLoad(payload(0,0,-1,0,0,0),keep),"negative achievements rejected");
  req(!tryLoad(payload(3,1,0,0,256,0),keep),"wrapped marks rejected");
  req(!tryLoad(payload(3,1,0,1,0,256),keep),"wrapped chosenAt rejected");
  // A choice recorded on an active quest stays representable (the
  // story roundtrip fixture carries one); only out-of-range values
  // are rejected.
  QuestLog active;
  req(tryLoad(payload(2,0,0,3,0,9),active) && active.choices[0]==3,"active quest with choice still loads");
  // Legitimate records still load, including a completed story
  // quest with its choice and a chain quest mid-chain (marks, no
  // choice yet).
  QuestLog q;
  req(tryLoad(payload(3,1,1,2,0,13),q),"completed quest with choice loads");
  req(q.stages[0]==3 && q.choices[0]==2 && q.chosenAt[0]==13,"completed record intact");
  QuestLog chain;
  req(tryLoad(payload(2,0,0,0,2,0),chain),"active quest with marks loads");
  QuestLog fresh;
  req(tryLoad(payload(0,0,0,0,0,0),fresh),"fresh record loads");
 }
 // Branch permanence gate: no choice before the branch clock, no
 // wrapped chosenAt, refusal mutates nothing; at the branch every
 // story quest still resolves.
 {
  QuestLog log; CampaignProgress prog; log.stages[8]=2;
  req(storyBranchClock(8)>0,"quest 8 has a branch clock");
  req(!storyChoose(log,prog,8,0,0,true),"choice before branch refused");
  req(log.stages[8]==2 && log.choices[8]==0 && log.chosenAt[8]==0,"early refusal mutates nothing");
  req(!storyChoose(log,prog,8,0,-5,true),"negative clock refused");
  req(log.stages[8]==2 && log.chosenAt[8]==0,"negative-clock refusal mutates nothing");
  int resolved=0;
  for(int quest:kStoryQuestOrder){
   QuestLog l; CampaignProgress p; l.stages[static_cast<std::size_t>(quest)]=2;
   const int clock=storyBranchClock(quest);
   if(storyChoose(l,p,quest,storyFirstSelectableOption(quest,true),clock,true)) resolved++;
   req(l.stages[static_cast<std::size_t>(quest)]==3,"branch choice completes");
   req(storyQuestState(l,quest,clock+1).resultDue,"result due next visit");
  }
  req(resolved==20,"all 20 story quests resolve at their branch");
 }
 // Completion banner dwell follows the reading budget and Longer
 // prompts, on the story, hand-built, and Solo Bowl banners.
 {
  Session s; s.progressionV2Enabled=true;
  for(int quest:kStoryQuestOrder){ s.quests.stages[static_cast<std::size_t>(quest)]=3; s.quests.endings[static_cast<std::size_t>(quest)]=1; s.quests.choices[static_cast<std::size_t>(quest)]=1; }
  s.storyQuests.lastChoiceQuest=23; s.storyQuests.lastChoiceOption=0;
  s.storyChoiceFight(1u);
  req(s.ambientTextTicks==bannerDwellTicks(s.ambientText,300,false),"story banner dwell is reading-budget");
  req(s.ambientTextTicks>300,"long story banner outlives the old fixed dwell");
 }
 {
  Session s; s.longerPrompts=true; s.fortune.page=3; s.winter.progress.stage=6;
  s.syncHandBuiltQuestMirrors();
  req(s.ambientTextTicks==bannerDwellTicks(s.ambientText,300,true),"hand-built banner dwell honors Longer prompts");
  req(s.ambientTextTicks>300,"simultaneous completions get reading time");
 }
 std::printf("quest_depth5 %d checks %d fails\n",checks,fails);
 return fails?1:0;
}
