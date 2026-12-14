// First-hours polish (autonomous refinement run, 2026-12-09): a new
// player with no outside help, fresh save, controller only, from the
// arrival story through the opening order, the entrance, and the
// first fight hand-off, plus the errand guidance that follows the
// Geno lesson. The audit is understandability, not just
// completability: every prompt a first-time player reads must name
// the control it wants (shape plus name, never a bare letter or a
// bare cardinal), movement must be taught before it is required on
// the skip-practice path, choices must say how to choose, and the
// fight controls must be named before the fight starts. Passive and
// stochastic archetype drives prove a confused player who only
// follows the prompts still reaches the counter and the fight.
#include <cmath>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/moves_tutorial.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }

int main() {
 // 1. Arrival story: the advance prompt names the button by name
 //    and shape, matching the Confirm language used everywhere else.
 {
  MarketOpening o=MarketOpening::newGame();
  Inputs in=idle();
  for(int t=0;t<kArrivalReadTicks+2;t++) o.step(in,1u);
  const std::string text=openingText(o,1u);
  require(has(text,"Confirm"),"arrival footer names Confirm, not a bare letter");
  require(has(text,"Page 1 of 3"),"arrival footer keeps the page count");
 }
 // 2. The practice offer names the Dodge shape, so a player who has
 //    never seen the mapping can find the button.
 require(has(tutorialOfferLine(),"{Dodge}"),"practice offer names the Dodge button as its token (drawn as the pad's own symbol)");
 require(has(tutorialOfferLine(),"moves practice"),"practice offer still offers moves practice");
 // 3. Outside the Market, movement is taught before it is required:
 //    a player who skipped practice reads how to walk.
 {
  MarketOpening o=MarketOpening::newGame();
  o.arrivalPage=kArrivalPages;
  const std::string text=openingText(o,1u);
  require(has(text,"left stick"),"outside prompt teaches the left stick");
  require(has(text,"doorway"),"outside prompt still names the doorway");
 }
 // 4. Inside, the counter direction is screen-relative, not a bare
 //    cardinal a first-time player cannot orient by.
 {
  MarketOpening o=MarketOpening::newGame();
  o.arrivalPage=kArrivalPages;
  o.stage=OpeningStage::InsideMarket;
  const std::string text=openingText(o,1u);
  require(has(text,"far end"),"inside prompt locates the counter at the far end");
  // Near the counter the order prompt names Confirm and its shape.
  o.walkers[0]={0.f,-2.f};
  const std::string near=openingText(o,1u);
  require(has(near,"Confirm"),"counter prompt names Confirm");
  require(has(near,"order"),"counter prompt says order");
 }
 // 5. Dialogue choices say how to choose and how to answer.
 {
  MarketOpening o; // Dialogue, line 0
  o.line=kOpeningFirstChoiceLine; o.ajitama=0;
  const std::string text=openingText(o,1u);
  require(has(text,"choose"),"choice prompt says how to choose");
  require(has(text,"Confirm"),"choice prompt names Confirm to answer");
  require(has(text,"Shoyu ramen"),"choice options still listed");
 }
 // 6. The entrance teaches the fight controls before the fight:
 //    collect, throw, and dodge are all named with their shapes.
 {
  MarketOpening o;
  o.stage=OpeningStage::Entrance; o.line=kOpeningLineCount; o.ajitama=4;
  o.firstChoice=0; o.secondChoice=0; o.entranceTicks=200;
  const std::string text=openingText(o,1u);
  require(has(text,"Square"),"entrance names Square to pick up eggs");
  require(has(text,"R1"),"entrance names R1 to throw");
  require(has(text,"Circle"),"entrance names Circle to dodge");
 }
 // 7. Guide head during the opening names a next step at every
 //    stage and locates the counter in screen terms.
 {
  HEAP_SESSION(s);
  s.opening=MarketOpening::newGame();
  require(has(s.openingGuidanceLine(),"counter"),"arrival guidance names the counter goal");
  s.opening.arrivalPage=kArrivalPages;
  require(has(s.openingGuidanceLine(),"doorway"),"outside guidance names the doorway");
  s.opening.stage=OpeningStage::InsideMarket;
  const std::string inside=s.openingGuidanceLine();
  require(has(inside,"far end"),"inside guidance locates the counter at the far end");
  require(has(inside,"Confirm"),"inside guidance names Confirm to order");
 }
 // 8. Errand guidance after the Geno lesson uses plain words: no
 //    "examines" jargon in the remaining-press counter.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.defeats=1; // Geno lesson done: Recovery errand phase
  s.world.enter(1);
  s.world.area=AreaId::SouthbridgeStreet;
  s.world.gateCooldown=0;
  s.step(idle(),1);
  const std::string goal=s.explorationGoal();
  require(has(goal,"#812"),"errand guidance names the #812 cook");
  require(!has(goal,"examines"),"errand counter avoids examines jargon");
  require(has(goal,"step inside"),"errand guidance sends the party through the diner door");
  require(!has(goal,"of 5"),"errand guidance has no examine counter (Living Worcester PR4)");
 }
 // 9. Passive archetype: a player who only presses Confirm (the
 //    prompt the footer teaches) advances the arrival story and the
 //    order dialogue, and the opening still forces four ajitama.
 {
  MarketOpening o=MarketOpening::newGame();
  Inputs in=idle();
  bool held=false;
  for(int t=0;t<20000 && o.stage!=OpeningStage::Entrance;t++) {
   // Walk north when walking stages require it; the passive player
   // follows the doorway/counter prompts with the stick held up.
   in[0].z=-1.f; in[0].x=std::clamp(-o.walkers[0].x,-1.f,1.f); // steer to the center doorway / counter
   const bool press=(t%40)<4;
   in[0].interact=press && !held; held=press;
   o.step(in,1u);
  }
  require(o.stage==OpeningStage::Entrance,"passive prompt-following player reaches the entrance");
  require(o.ajitama==4,"passive path still forces four ajitama");
 }
 // 10. Stochastic archetype: seeded sloppy play (stick jitter,
 //     mistimed confirms) still reaches the counter dialogue and
 //     the entrance; no soft-lock in the opening.
 {
  std::mt19937 rng(20261209u);
  std::uniform_real_distribution<float> jitter(-0.6f,0.6f);
  std::uniform_int_distribution<int> coin(0,9);
  MarketOpening o=MarketOpening::newGame();
  Inputs in=idle();
  bool reachedDialogue=false;
  for(int t=0;t<60000 && o.stage!=OpeningStage::Entrance;t++) {
   in[0].x=std::clamp(-o.walkers[0].x+jitter(rng),-1.f,1.f); // sloppy steering toward the doorway/counter
   in[0].z=-1.f+jitter(rng)*0.5f; // mostly toward the counter
   in[0].interact=coin(rng)<3;
   o.step(in,1u);
   if(o.stage==OpeningStage::Dialogue) reachedDialogue=true;
  }
  require(reachedDialogue,"stochastic player reaches the counter dialogue");
  require(o.stage==OpeningStage::Entrance,"stochastic player reaches the entrance, no soft-lock");
  require(o.ajitama==4,"stochastic path still forces four ajitama");
 }
 std::cout<<"first_hours: "<<checks<<" checks passed\n";
 return 0;
}
