// Market story set-aside line: a branch walked away from or left idle
// reads as set aside until the next Market visit, not Ready.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence) {
 s.fortune.page=3; s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.world.enter(presence); s.world.area=area;
}
static bool retreats(Session& s,unsigned presence) {
 s.step(idle(),presence);
 auto sq=idle(); sq[0].collect=true; s.step(sq,presence);
 s.step(idle(),presence);
 return s.world.area==AreaId::Market;
}
// Visit 10 brings quest 12 (the Alleyway Chairman) up first, and it is a
// walking event now that never opens the branch, so settle it the way a
// player would before the generic quest 13 branch is tested.
static void settleChairman(Session& s) {
 s.quests.discover(12); s.quests.activate(12);
 chairmanRecord(s.quests,true,0,false);
 storyChoose(s.quests,s.progress,12,0,3,false);
}
static Inputs stick(float x,float z) { auto in=idle(); in[0].x=x; in[0].z=z; return in; }
// Ticks of a held stick until the Market branch is gone; -1 if still open after n.
static int holdUntilDeferred(Session& s,unsigned presence,float x,float z,int n) {
 for(int t=0;t<n;t++) { s.step(stick(x,z),presence); if(!s.marketStoryModalOpen()) return t+1; }
 return -1;
}
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
int main() {
 // 1. Walk away: the Ready line becomes the set-aside line once the
 //    ambient note fades, and the guide shows it, not "Ready".
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  require(retreats(s,3),"retreat reaches the Market");
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"the branch opens on arrival");
  require(s.marketSignalLine()=="[?] Ready at the Market: a story choice is waiting.","open branch reads Ready");
  require(holdUntilDeferred(s,3,1.f,0.f,200)>0,"a held stick sets the branch aside");
  for(int t=0;t<400;t++) s.step(idle(),3);
  require(!s.marketStoryModalOpen(),"the branch stays closed this visit");
  const std::string aside="[?] Set aside: the story choice you left reopens on your next Market visit. Leave through any gate and come back.";
  require(s.marketSignalLine()==aside,"set-aside line replaces Ready");
  const auto guide=s.explorationGuideText(3);
  require(has(guide,aside.c_str()) && !has(guide,"Ready at the Market: a story choice is waiting"),"the guide reads the set-aside line");
  require(aside.size()<=140,"the line fits the HUD");
  // Leave and come back: the branch re-opens and Ready returns.
  const int v=s.world.visits[0];
  s.world.area=AreaId::Canal; s.world.refresh(3);
  require(retreats(s,3),"retreat back into the Market");
  require(s.world.visits[0]==v+1,"coming back is a new Market visit");
  s.step(idle(),3);
  for(int t=0;t<5;t++) s.step(idle(),3);
  require(!has(s.marketSignalLine(),"Set aside") && has(s.marketSignalLine(),"[?] Ready at the Market"),"the next visit reads Ready again (here the Chairman's crate)");
 }
 // 2. The same quest re-opens on the next visit (quest 13, always at its branch).
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  s.world.visits[0]=10; s.storyQuests.lastMarketVisit=10;
  settleChairman(s); require(s.quests.discover(13) && s.quests.activate(13),"q13 active");
  require(retreats(s,3),"retreat reaches the Market");
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"q13 opens");
  require(holdUntilDeferred(s,3,0.f,1.f,200)>0,"q13 set aside");
  for(int t=0;t<300;t++) s.step(idle(),3);
  require(has(s.marketSignalLine(),"Set aside"),"q13 reads set aside");
  s.world.visits[0]++; s.step(idle(),3);
  require(s.marketStoryModalOpen() && !has(s.marketSignalLine(),"Set aside"),"q13 re-opens on the next visit and the set-aside line goes");
 }
 // 3. Idle defer (20 s with the branch open and no input) also reads set aside.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,3);
  require(retreats(s,3),"retreat reaches the Market");
  s.step(idle(),3);
  require(s.marketStoryModalOpen(),"the branch opens");
  for(int t=0;t<4000 && s.marketStoryModalOpen();t++) s.step(idle(),3);
  require(!s.marketStoryModalOpen(),"an idle branch defers");
  require(has(s.marketSignalLine(),"Set aside"),"idle defer reads set aside");
 }
 std::cout<<"story_aside_tests: "<<checks<<"/"<<checks<<" PASS\n";
 return 0;
}
