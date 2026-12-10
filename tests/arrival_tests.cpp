#include "gameplay/session.h"
#include <iostream>
#include <cstdlib>
using namespace ramen;
static int checks{};
static void require(bool value,const char* why) { ++checks;if(!value){std::cerr<<"FAIL: "<<why<<'\n';std::exit(1);} }
int main() {
 auto opening=MarketOpening::newGame();std::array<Input,12> in{};in[0].connected=true;
 const float start=opening.walkers[0].z;in[0].z=-1;
 for(int t=0;t<120;t++)opening.step(in,1);
 require(opening.walkers[0].z==start,"arrival story happens before free movement");
 require(openingText(opening).find("came for lunch")!=std::string::npos,"opening establishes the party's reason to be here");
 in[0].fire=true;for(int t=0;t<400;t++)opening.step(in,1);
 require(opening.arrivalPage==1,"holding confirmation advances one beat and cannot skip the story");
 in[0].fire=false;for(int t=0;t<90;t++)opening.step(in,1);in[0].fire=true;opening.step(in,1);
 MarketOpening copy;require(loadOpeningState(saveOpeningState(opening),copy) && copy.arrivalPage==2,"arrival resumes at the saved beat");
 auto legacy=saveOpeningState(opening);auto payload=legacy.substr(legacy.find('\n')+1);
// RTOPEN 3 predates the 12-player expansion: 9 scalars + 4 walkers (17 tokens), no arrival page.
int kept=0;for(std::size_t i=0;i<payload.size();i++) if(payload[i]==' ' && ++kept==17) { payload.resize(i+1); break; }
 require(loadOpeningState("RTOPEN 3 "+std::to_string(openingHash(payload))+"\n"+payload,copy) && copy.arrivalPage==kArrivalPages,"existing walking saves do not replay the new introduction");
 auto broken=opening;broken.arrivalPage=99;auto before=saveOpeningState(copy);
 require(!loadOpeningState(saveOpeningState(broken),copy) && saveOpeningState(copy)==before,"invalid arrival beat is rejected transactionally");
 Session story;story.opening=MarketOpening::newGame();story.opening.walkers[0].x=0;story.fortune=FortuneEncounter::mainStory();
 auto quiet=in;quiet[0].x=quiet[0].z=0;quiet[0].fire=false;
 for(int page=0;page<kArrivalPages;page++) {for(int t=0;t<kArrivalReadTicks;t++)story.step(quiet,1);auto press=quiet;press[0].interact=true;story.step(press,1);story.step(quiet,1);}
 require(!story.opening.arrivalActive() && !story.world.exploring,"arrival gives back Market movement without prematurely unlocking the whole world");
 auto walk=quiet;walk[0].z=-1;for(int t=0;t<160;t++)story.step(walk,1);
 require(story.opening.stage==OpeningStage::InsideMarket && !story.fortuneBlocking(),"guided route reaches the Market without an early fortune interruption");
 story.opening.walkers[0]={0,-2};story.step(quiet,1);auto press=quiet;press[0].interact=true;story.step(press,1);
 require(story.opening.stage==OpeningStage::Dialogue,"the counter starts the existing ordering story");
 for(int line=0;line<kOpeningLineCount;line++) {for(int t=0;t<kOpeningMinLineTicks;t++)story.step(quiet,1);story.step(press,1);story.step(quiet,1);}
 for(int t=0;t<600 && !story.opening.fightReady();t++)story.step(quiet,1);
 require(story.opening.fightReady() && story.opening.ajitama==4 && !story.world.exploring,"four-ajitama consequence leads into the real, winnable boss fight");
 story.arena.players[0].health=0;story.step(quiet,1);
 require(story.genoScene.active && story.world.exploring,"a loss leads to Geno's protected story handoff");
 for(int t=0;t<390;t++)story.step(quiet,1);story.step(press,1);story.step(quiet,1);
 require(!story.genoScene.active && story.progress.genoGreeted,"Geno gives the player freedom after acknowledgement");
 auto roaming=quiet;roaming[0].x=1;const float x=story.world.walkers[0].x;story.step(roaming,1);
 require(story.world.walkers[0].x>x,"the player can explore after the guided story");
 // A23: a press during the read gate is remembered, and the footer
 // shows the page number and the gate state.
 {
  auto o=MarketOpening::newGame();
  std::array<Input,12> gateIn{}; gateIn[0].connected=true;
  require(openingText(o).find("Page 1 of 3")!=std::string::npos && openingText(o).find("reading...")!=std::string::npos,"the first page shows its number and the read gate");
  for(int t=0;t<10;t++) o.step(gateIn,1);
  require(o.arrivalPage==0,"no advance before the gate without a press");
  auto gatePress=gateIn; gatePress[0].interact=true; o.step(gatePress,1);
  require(o.arrivalPage==0 && o.arrivalConfirmQueued,"a press during the gate is queued, not dropped");
  require(openingText(o).find("press received, turning the page...")!=std::string::npos,"the footer confirms the queued press");
  for(int t=0;t<80;t++) o.step(gateIn,1);
  require(o.arrivalPage==1,"the queued press turns the page when the gate opens, with no second press");
  require(openingText(o).find("Page 2 of 3")!=std::string::npos,"the second page shows its number");
  for(int t=0;t<90;t++) o.step(gateIn,1);
  require(o.arrivalPage==1,"the gate alone does not turn the page");
  require(openingText(o).find("Press Confirm (X) to continue.")!=std::string::npos,"an open gate invites the press");
  o.step(gatePress,1);
  require(o.arrivalPage==2 && openingText(o).find("Page 3 of 3")!=std::string::npos,"a press on an open gate turns the page at once");
  for(int t=0;t<100;t++) o.step(gatePress,1);
  require(o.arrivalPage==2,"holding Confirm cannot skip the last page");
 }
 std::cout<<"arrival: "<<checks<<" checks PASS\n";
}
