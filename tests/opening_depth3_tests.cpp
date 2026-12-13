// Opening depth pass 3 (dual PR train, 2026-12-10): fresh-save first
// hour audit. Steps audited: arrival pages, outside walk, inside
// walk, counter dialogue choices, entrance teach, intended-loss
// recovery errand line, post-tour counter line, first-seal in-area
// line. Rule (first-hours pass): every prompt a first-time player
// reads names the control by name plus shape, screen-relative where
// it locates a door, and fight controls are taught before the fight
// on the skip-practice path too.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }

int main() {
 // 1. Arrival guidance names how to turn the page.
 {
  HEAP_SESSION(s);
  s.opening=MarketOpening::newGame();
  const std::string g=s.openingGuidanceLine();
  require(has(g,"Confirm (X)"),"arrival guidance names Confirm (X) to turn pages");
  require(has(g,"counter"),"arrival guidance still names the counter goal");
 }
 // 2. Inside guidance and inside prompt: Confirm shape, and the
 //    exit door located screen-relative, not by bare cardinal.
 {
  HEAP_SESSION(s);
  s.opening=MarketOpening::newGame();
  s.opening.arrivalPage=kArrivalPages;
  s.opening.stage=OpeningStage::InsideMarket;
  require(has(s.openingGuidanceLine(),"Confirm (X)"),"inside guidance names Confirm (X) to order");
  const std::string text=openingText(s.opening,1u);
  require(has(text,"far end"),"inside prompt locates counter at far end");
  require(!has(text,"South doorway"),"inside prompt avoids bare cardinal doorway");
  require(has(text,"behind you"),"inside prompt locates exit doorway behind the player");
 }
 // 3. Dialogue guidance at a choice line teaches choosing, not
 //    just confirming the default.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Dialogue;
  s.opening.line=kOpeningFirstChoiceLine;
  const std::string g=s.openingGuidanceLine();
  require(has(g,"choose"),"choice guidance says how to choose");
  require(has(g,"Confirm (X)"),"choice guidance names Confirm (X) to answer");
  s.opening.line=kOpeningSecondChoiceLine;
  require(has(s.openingGuidanceLine(),"choose"),"second choice guidance says how to choose");
  s.opening.line=0;
  require(has(s.openingGuidanceLine(),"Confirm (X)"),"plain dialogue guidance names Confirm (X)");
 }
 // 4. Entrance teach covers charge and guard too: a skip-practice
 //    player meets the intended-loss fight knowing every basic.
 {
  MarketOpening o;
  o.stage=OpeningStage::Entrance; o.line=kOpeningLineCount; o.ajitama=4;
  o.firstChoice=0; o.secondChoice=0; o.entranceTicks=200;
  const std::string text=openingText(o,1u);
  require(has(text,"Square"),"entrance names Square collect");
  require(has(text,"R1"),"entrance names R1 throw");
  require(has(text,"Circle"),"entrance names Circle dodge");
  require(has(text,"R2"),"entrance names R2 charge before the fight");
  require(has(text,"L1"),"entrance names L1 guard before the fight");
  HEAP_SESSION(s);
  s.opening=o;
  const std::string g=s.openingGuidanceLine();
  require(has(g,"Square") && has(g,"R1") && has(g,"Circle"),"entrance guidance names collect/throw/dodge");
 }
 // 5. Recovery errand line on Southbridge names Confirm shape.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.defeats=1;
  s.world.enter(1);
  s.world.area=AreaId::SouthbridgeStreet;
  s.world.gateCooldown=0;
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  s.step(in,1);
  const std::string goal=s.explorationGoal();
  require(has(goal,"#812"),"errand line names the #812 cook");
  require(has(goal,"Confirm (X)"),"errand line names Confirm (X) to examine");
 }
 // 6. First-seal in-area line names Confirm shape for the order.
 {
  HEAP_SESSION(s);
  s.progress.openingVictory=true;
  const auto o=s.objectiveState();
  require(o.phase==Session::ObjectivePhase::NextSeal,"fresh victory points at first seal");
  s.world.enter(1);
  s.world.area=o.area;
  const std::string goal=s.explorationGoal();
  require(has(goal,"walk to the counter"),"first-seal line names the walk-to-counter order");
  require(has(goal,"Seals 0/14"),"first-seal line keeps the seal count");
 }
 std::cout<<"opening_depth3: "<<checks<<" checks passed\n";
 return 0;
}
