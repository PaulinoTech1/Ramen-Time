// Prompt trim tests: the collapsed guide ends an over-budget prompt at
// its last sentence or clause break, not mid-clause with an ellipsis.
#include <algorithm>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/guidance_policy.h"
#include "gameplay/opening.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/pause_menu.h"
#include "gameplay/session.h"
#include "gameplay/world_map.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* frag) { return s.find(frag)!=std::string::npos; }
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static bool lacks(const std::string& s,const char* frag) { return s.find(frag)==std::string::npos; }
static bool lacks(const std::string& s,const std::string& frag) { return s.find(frag)==std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void defeatRecord(Session& s,BossId id,bool discovered=true) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(id)];
 r.discovered=discovered; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=1; r.victoryCount=1;
}
static void grantSeals(Session& s,int count=14) {
 int n=0;
 for(const auto& def:kBossDefs) {
  if(std::string(def.tier)!="regional" || n>=count) continue;
  defeatRecord(s,def.id); ++n;
 }
}
static void grantGoldenDefeat(Session& s) {
 auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)];
 r.discovered=true; r.encountered=true; r.defeated=true; r.restaurantLiberated=true; r.rewardClaimed=true; r.bestPhase=3; r.victoryCount=1;
}
static Session* atDoor(std::unique_ptr<Session>& h,BossId id) {
 h=std::make_unique<Session>(); Session& s=*h;
 float x=0,z=0; require(bossSpotPosition(id,x,z),"boss has a door");
 exploreIn(s,bossMapArea(id),1); s.progress.openingVictory=true; grantSeals(s,1); s.world.visited=0xffffu;
 s.bossProgress.bosses[static_cast<std::size_t>(id)].discovered=true;
 s.guidanceShowTicksLeft=0; s.guidanceIgnoredTicks=0;
 s.world.walkers[0].x=x; s.world.walkers[0].z=z;
 return &s;
}
int main() {
 // Unit: fits, clause break, sentence break, no break.
 require(guidancePromptTrim("short",80)=="short","short prompt unchanged");
 const std::string door="P1 (June): Step inside Ledger & Ladle. Press Confirm to enter, walk to the counter, and order the Commuter Shoyu Express.";
 require(guidancePromptTrim(door,80)=="P1 (June): Step inside Ledger & Ladle. Press Confirm to enter.","door prompt ends at the clause break");
 const std::string gate="P1 (June) NEAR STREET - East street: Kelley Square ahead. A boss waits just inside. Press Square to return.";
 require(guidancePromptTrim(gate,80)=="P1 (June) NEAR STREET - East street: Kelley Square ahead.","gate prompt ends at the sentence break");
 const std::string one(120,'x');
 require(guidancePromptTrim(one,80)==guidanceBudgetTrim(one,80),"no break falls back to the word cut");
 const std::string early="A, "+std::string(100,'y');
 require(guidancePromptTrim(early,80)==guidanceBudgetTrim(early,80),"a break before half the budget is not used");
 for(std::size_t b:{40u,60u,80u,96u}) require(guidancePromptTrim(door,b).size()<=b,"never over budget");
 // In game: every boss door prompt in the collapsed guide.
 int doors=0;
 for(int b=0;b<kBossCount;b++) {
  const auto id=static_cast<BossId>(b); float x=0,z=0;
  if(!bossSpotPosition(id,x,z) || bossMapArea(id)==AreaId::Count) continue;
  std::unique_ptr<Session> h; Session& s=*atDoor(h,id);
  const auto full=s.bossPromptLines(1);
  if(full.find("Press Confirm to enter")==std::string::npos) continue;
  require(s.guidanceCollapsed(),"guide collapsed after seal 1");
  const auto coll=s.collapsedGuideText(1);
  const auto line=coll.substr(0,coll.find('\n'));
  require(has(line,"Press Confirm to enter"),"collapsed door prompt names the press");
  require(line.size()>=2 && line.back()=='.' && line.substr(line.size()-3)!="...","collapsed door prompt ends on a full stop, not an ellipsis");
  require(line.size()<=kPromptBudget,"collapsed door prompt within the prompt budget");
  require(lacks(coll,"walk to the..."),"no mid-clause cut");
  require(lacks(coll,"to the..."),"no dangling article");
  ++doors;
 }
 require(doors>=12,"checked the regional doors");
 // The wipe retry line in the collapsed guide ends at a clause too.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::KelleySquare,1); s.progress.openingVictory=true; grantSeals(s,1); s.world.visited=0xffffu;
  s.guidanceShowTicksLeft=0; s.guidanceIgnoredTicks=0;
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::ArchivistChick)].discovered=true;
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::ArchivistChick)].defeatCount=1;
  s.regionalWipeRetry=BossId::ArchivistChick; s.regionalWipeRetryArmed=false;
  s.meal.diners[0].fullness=10; s.meal.diners[0].tickets=20;
  const auto wipe=s.regionalWipeRetryLine(1);
  require(wipe.size()>kCurrentStepBudget,"the hungry wipe line runs past the step budget");
  const auto coll=s.collapsedGuideText(1);
  const auto head=coll.substr(0,coll.find('\n'));
  require(has(head,"Press Confirm to retry the fight."),"collapsed wipe line keeps the retry press");
  require(head.back()=='.' && head.substr(head.size()-3)!="...","collapsed wipe line ends on a full stop");
  require(head.size()<=kCurrentStepBudget,"collapsed wipe line within the step budget");
 }
 // The expanded guide still carries the whole prompt.
 { std::unique_ptr<Session> h; Session& s=*atDoor(h,BossId::CensusHen);
   require(has(s.bossPromptLines(1),"walk to the counter, and order the"),"full prompt keeps the order");
   s.guidanceShowTicksLeft=600; require(!s.guidanceCollapsed(),"recall expands the guide"); }
 std::cout<<"prompt_trim_tests: "<<checks<<"/"<<checks<<" passed\n";
}
