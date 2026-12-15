// Post-defeat errand (Boss 2026-11-15): after losing the opening fight,
// the next step is world building, not another boss fight. Geno's
// guidance and the Recovery objective send the party to finish the tour at
// Miss Ramen on Southbridge Street, by the unguarded west route, and the
// errand completes when the Miss Ramen interior sequence is done. The
// derivation reads only durable records (RTPROGRESS defeats/opening
// victory, RTMISSIN interior sequence, RTWORLD area), so no save record
// changes and a save/reload reproduces the identical objective. These
// tests pin the full path: defeat -> clue shown -> task offered -> task
// state advances through play -> return -> retry. The retry path and the
// victory path are pinned unchanged.
#include <cmath>
#include <iostream>
#include <string>
#include <memory>
#include "gameplay/session.h"
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
// Drive a session into the opening fight.
static void startOpening(Session& s,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
}
// Lose the opening fight (all present players down) and step until the
// Defeat is observed, the player is forced outside, and the greeting fired.
static void loseFight(Session& s) {
 for(int i=0;i<4;i++) if(s.arena.players[i].present) s.arena.players[i].health=0;
 auto in=idle();
 for(int t=0;t<15 && !s.genoScene.active;t++) s.step(in,1);
 for(int t=0;t<390;t++) s.step(in,1);
 auto confirm=in; confirm[0].interact=true; s.step(confirm,1); s.step(in,1);
}
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static bool lacks(const std::string& text,const char* needle) { return text.find(needle)==std::string::npos; }
// Play-test 2026-12-13: the errand is cooking June's #812, not a tour. Drives the cooking modal:
// Confirm through each choice, hold Confirm to keep the pot in the band, Confirm on Done to close.
static void cookOpenBowl(Session& s,unsigned presence=1) {
 const auto tap=[&]() { auto in=idle(); in[0].interact=true; s.step(in,presence); s.step(idle(),presence); };
 for(int guard=0;guard<4000 && s.cooking.open && s.cooking.stage!=CookingStage::Done;guard++) {
  if(s.cooking.stage==CookingStage::Heat) { auto h=idle(); if(s.cooking.temperature<88) h[0].interact=true; s.step(h,presence); }
  else tap();
 }
 if(s.cooking.open && s.cooking.stage==CookingStage::Done) tap();
}
static void finishDinerTour(Session& s) {
  const auto press=[&]() {
   auto talk=idle(); talk[0].interact=true; s.step(talk,1); s.step(idle(),1);
  };
  press();
  require(s.shopVisit.active && s.shopVisit.isMiss(),"Confirm enters the diner after the exterior tour");
  for(int t=0;t<400 && !s.shopVisit.nearCounter(0);t++) {
   auto walk=idle(); walk[0].x=std::clamp(-s.shopVisit.x[0],-1.f,1.f); walk[0].z=-1.f; s.step(walk,1);
  }
  require(s.shopVisit.nearCounter(0),"reach June's counter from the entrance");
  require(has(s.questGuidance(),"choose Cook the #812 with June"),"the distinct interior quest names the menu action");
  press();
  require(s.shopVisit.menuOpen,"Confirm at the counter opens the menu");
  for(int t=0;t<40 && s.shopVisit.menuCursor!=0;t++) {
   auto down=idle(); down[0].z=1.f; s.step(down,1); s.step(idle(),1);
  }
  require(s.shopVisit.menuCursor==0,"select the cooking item at the counter");
  press();
  require(s.cooking.open && s.cooking.missRamenEntry,"choosing the item opens June's stove");
  cookOpenBowl(s);
  require(!s.cooking.open,"the finished bowl closes the stove");
}
int main() {
 // --- No defeat, no errand: the opening guides the player. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  require(s.explorationGoal()=="Next: Fight.","a fresh session names the opening step before the first defeat (Batch E)");
  require(s.objectiveState().phase==Session::ObjectivePhase::None,"the objective phase is None before the first defeat");
 }
 // --- Defeat -> clue shown: Geno's guidance + the objective line. ---
 {
  HEAP_SESSION(s); startOpening(s); loseFight(s);
  require(s.progress.result==RunResult::Defeat,"the opening fight is lost");
  require(s.world.exploring && s.world.area==AreaId::Market,"losing forces the player outside in the Market");
  require(s.progress.genoGreeted,"the greeting fired");
  require(has(s.ambientText,"Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)"),"the greeting carries Geno's full title");
  require(has(s.ambientText,"Miss Ramen") && has(s.ambientText,"Southbridge Street"),"the greeting names the shop and the street");
  require(has(s.ambientText,"west gate") && has(s.ambientText,"south gate"),"the greeting names the west route, gate by gate");
  require(has(s.ambientText,"#812"),"the greeting names the house bowl to fetch");
  require(has(s.ambientText,"sovereignty over the Sacred Ajitama"),"the greeting keeps the Sacred Ajitama return");
  require(lacks(s.ambientText,"Kettle Warden") && lacks(s.ambientText,"pressure house") && lacks(s.ambientText,"Canal District"),"the greeting never names the old boss-fight funnel");
  const auto goal=s.explorationGoal();
  require(has(goal,"The errand") && has(goal,"Miss Ramen") && has(goal,"Southbridge Street"),"the objective names the errand, the shop, and the street");
  require(has(goal,"Take the west gate"),"the objective gives the first gate from the Market");
  require(lacks(goal,"Kettle Warden") && lacks(goal,"pressure house") && lacks(goal,"Beat the"),"the objective never directs a boss fight");
  require(s.objectiveState().phase==Session::ObjectivePhase::Recovery,"the objective phase is Recovery after the defeat");
  require(s.objectiveArea()==AreaId::SouthbridgeStreet,"the objective destination is Southbridge Street");
  require(s.mapDestinationEffective()==AreaId::SouthbridgeStreet,"the map defaults to the errand destination");
  {
   const auto guide=s.explorationGuideText(1);
   const auto errandAt=guide.find("Next: The errand");
   const auto talkAt=guide.find("to talk");
   require(errandAt!=std::string::npos,"the guide still carries the errand clue");
   if(talkAt!=std::string::npos) require(talkAt<errandAt,"a person in reach leads; the errand encourages under them");
   else require(guide.rfind("Next: The errand",0)==0,"with nobody in reach the errand leads the guide");
  }
  const auto questGuide=s.explorationGuideText(1,true);
  require(has(questGuide,"Quest: The errand") && has(questGuide,"Take the west gate") && lacks(questGuide,"Next: The errand"),
          "the quest is distinguished in the guide without duplicating the objective");
  const auto post=progressText(s.progress,s.meal,1);
  require(has(post,"DEFEAT RECORDED") && has(post,"Cross: retry"),"the post-fight screen still offers the retry");
 }
 // --- The errand route is boss-free; the old route was guarded. ---
 {
  const BossProgress fresh;
  require(livingGateGuard(AreaId::Market,-1,fresh)==BossId::Count,"the Market west gate has no guard");
  require(livingGateGuard(AreaId::PortlandStreet,-2,fresh)==BossId::Count,"the Portland south gate has no guard");
  require(livingGateGuard(AreaId::QuinsigamondLake,-1,fresh)==BossId::Count,"the Lake west gate has no guard");
  require(livingGateGuard(AreaId::Canal,1,fresh)==BossId::KettleWarden,"the old Canal east route is guarded by the Warden");
 }
 // --- Errand beats by area, while the tour is incomplete. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1;
  require(has(s.explorationGoal(),"Take the west gate"),"the Market beat names the west gate");
  s.world.area=AreaId::PortlandStreet;
  require(has(s.explorationGoal(),"Take the south gate via Green Street and Franklin Street"),"the Portland beat names the south gate and its street");
  s.world.area=AreaId::QuinsigamondLake;
  require(has(s.explorationGoal(),"Take the west gate"),"the Lake beat names the west gate back to Southbridge");
  s.world.area=AreaId::SouthbridgeStreet;
  const auto atShop=s.explorationGoal();
  require(has(atShop,"west side") && has(atShop,"step inside and cook the #812 with June"),"the Southbridge beat tells the player what to do at the diner");
  s.world.area=AreaId::Canal;
  require(has(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"the Canal beat routes through the Collect retreat, not the guarded west gate");
  s.world.area=AreaId::KelleySquare;
  // RT-13 grid: Kelley has no east gate; the open way to Southbridge is
  // south by Grafton Street, round by Shrewsbury Street and the lake.
  require(has(s.explorationGoal(),"Take the south gate via Grafton Street") && lacks(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"the Kelley beat points south by Grafton Street, not back through the Market");
  s.world.area=AreaId::WorcesterCommon;
  require(has(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"the Common beat routes through the Collect retreat: the south gate is guarded");
  s.world.area=AreaId::NorwichStreet;
  // RT-13 grid: Southbridge Street is Norwich Street's east neighbour.
  require(has(s.explorationGoal(),"Take the east gate") && lacks(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"the Norwich beat points east to Southbridge; the hop is unguarded");
  s.world.area=AreaId::TechnocopiaLobby;
  require(has(s.explorationGoal(),"Exit to Portland Street, then take the south gate"),"the Technocopia beat names the exit and the south gate");
  s.world.area=AreaId::Market;
  require(s.objectiveArea()==AreaId::SouthbridgeStreet,"every errand beat plots Southbridge Street on the map");
 }
 // --- Task state advances through play: the full Miss Ramen tour. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet,1); s.progress.defeats=1;
  auto in=idle(); s.step(in,1); // clear the post-enter input hold
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f; // stand at the diner
  for(int e=0;e<5;e++) {
   auto talk=idle(); talk[0].interact=true; s.step(talk,1);
   for(int i=0;i<250;i++) s.step(idle(),1); // let the beat finish
  }
  require(s.missRamen.sequenceComplete,"five examines complete the exterior sequence");
  require(!s.missInterior.sequenceComplete,"the exterior alone does not complete the errand");
  require(s.objectiveArea()==AreaId::SouthbridgeStreet,"the errand still points at Southbridge Street mid-tour");
  finishDinerTour(s);
  require(s.missInterior.sequenceComplete,"five interior beats complete the tour");
  require(s.objectiveArea()==AreaId::Market,"the completed errand plots the Market");
  require(has(s.explorationGoal(),"The errand is done"),"the completed errand names the return");
  require(has(s.explorationGoal(),"Press Square (Collect) to return to the Market"),"the return beat names the Collect retreat");
  s.world.returnMarket();
  require(s.explorationGoal()=="Next: The errand is done. 1) Press Square (Collect) to open the ramen counter (anywhere else, Square returns you to the Market first; press it again there to open the counter). 2) Tickets: you started with 8, and the errand tour's #812 bowl needed no tickets; earn more by cooking (first cook +2 tickets), serving Mabel (first service +3 tickets), or winning fights. 3) On the counter's Kitchen & Regulars tab, talk to Mabel, ask her to clarify her order, cook a bowl grading 60 or better, and serve it to her. 4) Open the Bowl Builder (touch button or pause menu, with the counter open) to strengthen your bowl and equipment. 5) Eat until Satisfied (fullness 60 or more). 6) Choose \"Challenge the Golden Chicken again\" when ready; it is not gated by tickets, Level 2, or Satisfied. First cook 25 XP and Mabel's first service 25 XP reach Level 2.","back at the Market, the errand hands off to the retry line");
  // The retrieved bowls persist on the tray (RTMEAL), and eating them
  // does not regress the errand: completion keys on the tour, not the tray.
  auto& diner=s.meal.diners[0];
  require(orderMiss(diner,0)==MealResult::Ordered && diner.missTray[0]==1,"ordering the #812 puts it on the tray");
  Restaurant restoredMeal;
  require(loadMealState(saveMealState(s.meal),restoredMeal),"the meal record round-trips");
  require(restoredMeal.diners[0].missTray[0]==1,"the retrieved bowl survives a save and restore");
  require(eatMiss(diner,0)==MealResult::Ate && diner.missTrayCount()==0,"eating the bowl empties the tray");
  require(s.explorationGoal()=="Next: The errand is done. 1) Press Square (Collect) to open the ramen counter (anywhere else, Square returns you to the Market first; press it again there to open the counter). 2) Tickets: you started with 8, and the errand tour's #812 bowl needed no tickets; earn more by cooking (first cook +2 tickets), serving Mabel (first service +3 tickets), or winning fights. 3) On the counter's Kitchen & Regulars tab, talk to Mabel, ask her to clarify her order, cook a bowl grading 60 or better, and serve it to her. 4) Open the Bowl Builder (touch button or pause menu, with the counter open) to strengthen your bowl and equipment. 5) Eat until Satisfied (fullness 60 or more). 6) Choose \"Challenge the Golden Chicken again\" when ready; it is not gated by tickets, Level 2, or Satisfied. First cook 25 XP and Mabel's first service 25 XP reach Level 2.","eating the retrieved bowls does not resurrect the errand");
  // The retry path still works from the counter after the errand.
  require(s.openCounter(),"the counter opens after returning to the Market");
  s.restartFight(1);
  require(s.progress.result==RunResult::Active && s.arena.combat,"the retry restarts a live fight");
 }
 // --- The errand survives a save and restore, byte-identical guidance. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1); s.progress.defeats=1;
  s.progress.result=RunResult::Defeat; // the consistent post-defeat record (Victory with zero victories fails validProgress)
  // Walk the errand route through the production travel path: the west
  // gate to Portland Street, then the south gate to Southbridge Street.
  s.world.gateCooldown=0;
  s.world.walkers[0].x=kAreas[static_cast<std::size_t>(AreaId::Market)].westGateX; s.world.walkers[0].z=0.f;
  require(s.world.travel(0,1),"the party crosses the Market west gate");
  require(s.world.area==AreaId::PortlandStreet,"the west gate lands on Portland Street");
  s.world.gateCooldown=0;
  s.world.walkers[0].x=0.f; s.world.walkers[0].z=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].southGateZ;
  require(s.world.travel(0,1),"the party crosses the Portland south gate");
  require(s.world.area==AreaId::SouthbridgeStreet,"the south gate lands on Southbridge Street");
  // Five interior beats through the real state-machine entry point.
  for(int b=0;b<5;b++) require(s.missInterior.interact(0,1,1),"the interior beat registers");
  require(s.missInterior.sequenceComplete,"the interior beats complete the tour");
  const auto goalBefore=s.explorationGoal();
  const auto savedProgress=saveProgress(s.progress);
  const auto savedMiss=saveMissRamenInterior(s.missInterior);
  const auto savedWorld=saveWorld(s.world);
  require(savedProgress.rfind("RTPROGRESS 4 ",0)==0,"the progress record keeps its version");
  require(savedMiss.rfind("RTMISSIN 1 ",0)==0,"the interior record keeps its version");
  require(savedWorld.rfind("RTWORLD 8 ",0)==0,"the errand writes the current world format");
  HEAP_SESSION(r);
  require(loadProgress(savedProgress,r.progress),"the progress record restores");
  require(loadMissRamenInterior(savedMiss,r.missInterior),"the interior record restores");
  require(loadWorld(savedWorld,r.world),"the world record restores");
  require(r.explorationGoal()==goalBefore,"the restored session derives the identical objective");
  require(r.objectiveArea()==s.objectiveArea(),"the restored session plots the identical destination");
 }
 // --- The route is walkable end to end (Boss 2026-12-01 playtest:
 // "I couldn't get to miss ramen for the bowls on the first quest").
 // The blocks above teleport to gate centers; this block walks the
 // party through production Session::step inputs: Market spawn ->
 // west gate -> Portland Street -> south gate -> Southbridge Street
 // -> diner tour, asserting the guidance derivation names the correct
 // next action at every hop. Three route facts are pinned with it:
 // the north/south gate discs sit inside the walk rect (a disc
 // centered on the edge loses half its trigger to the clamp), the
 // wayfinding arrow stays up until the walker is inside the trigger
 // disc (hide range below the trigger radius), and a press in the
 // diner/west-gate overlap examines during the Recovery stay instead
 // of dying between the gate rule and the stay block.
 {
  require(kWayfindingArrowHideRange<1.f,"the arrow hides only inside the gate trigger radius");
  for(const auto& def:kAreas) {
   if(def.south!=AreaId::Count) require(def.southGateZ<=8.78f,"a south gate disc sits inside the walk rect");
   if(def.north!=AreaId::Count) require(def.northGateZ>=-8.78f,"a north gate disc sits inside the walk rect");
  }
  HEAP_SESSION(s); startOpening(s); loseFight(s);
  require(s.world.exploring && s.world.area==AreaId::Market,"the walk starts in the Market after the loss");
  auto walkTo=[&](float tx,float tz,int maxTicks) {
   for(int t=0;t<maxTicks;t++) {
    const auto& w=s.world.walkers[0];
    const float dx=tx-w.x,dz=tz-w.z,d=std::sqrt(dx*dx+dz*dz);
    if(d<0.1f) return true;
    auto in=idle(); in[0].x=dx/d; in[0].z=dz/d; s.step(in,1);
   }
   return false;
  };
  auto press=[&]() { auto in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1); };
  const auto& market=kAreas[static_cast<std::size_t>(AreaId::Market)];
  require(has(s.explorationGoal(),"Take the west gate"),"the Market hop names the west gate");
  float wx=0,wz=0;
  require(s.wayfindingWaypoint(wx,wz) && wx==market.westGateX && wz==0.f,"the Market waypoint is the west gate");
  require(walkTo(market.westGateX,0.f,3000),"the party walks to the Market west gate");
  require(s.world.nearGate(0) && s.world.gateSide(0)==-1,"the west gate trigger holds the walker");
  require(has(s.gatePromptLines(1),"to go."),"the west gate prompt names the press");
  press();
  require(s.world.area==AreaId::PortlandStreet,"the west gate press crosses to Portland Street");
  const auto& portland=kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)];
  require(has(s.explorationGoal(),"Take the south gate"),"the Portland hop names the south gate");
  require(s.wayfindingWaypoint(wx,wz) && wx==0.f && wz==portland.southGateZ,"the Portland waypoint is the south gate");
  require(walkTo(0.f,portland.southGateZ,4000),"the party walks to the Portland south gate");
  require(s.world.nearGate(0) && s.world.gateSide(0)==-2,"the south gate trigger holds the walker");
  require(has(s.gatePromptLines(1),"to go."),"the south gate prompt names the press");
  press();
  require(s.world.area==AreaId::SouthbridgeStreet,"the south gate press crosses to Southbridge Street");
  require(has(s.explorationGoal(),"west side"),"the Southbridge hop names the diner side");
  require(s.wayfindingWaypoint(wx,wz) && wx==kMissRamenX && wz==kMissRamenZ,"the Southbridge waypoint is the diner");
  require(walkTo(-6.f,-0.5f,4000),"the party walks to the diner/gate overlap");
  require(s.missRamen.nearDiner(s.world.walkers,0) && s.world.nearGate(0),"the overlap point is inside both triggers");
  press();
  require(s.world.area==AreaId::SouthbridgeStreet && s.shopVisit.active && s.shopVisit.isMiss(),"the overlap press steps inside during the stay instead of dying (PR4)");
  // PR4: the overlap press already stepped inside; cook from here.
  finishDinerTour(s);
  require(s.missRamen.sequenceComplete && s.missInterior.sequenceComplete,"the walked presses cook the #812 with June");
  require(has(s.explorationGoal(),"The errand is done"),"the completed walk names the return");
 }
 // --- Winning retires the errand, even mid-tour. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.progress.defeats=1; s.progress.openingVictory=true;
  const auto goal=s.explorationGoal();
  require(has(goal,"A seal holder waits in Canal District.") && has(goal,"Seals 0/14"),"victory advances the objective to the seal campaign");
  require(lacks(goal,"Geno's errand") && lacks(goal,"Miss Ramen"),"victory retires the errand line");
  require(s.objectiveState().phase==Session::ObjectivePhase::NextSeal,"the objective phase is NextSeal after victory");
  require(s.objectiveArea()==AreaId::Canal,"the seal campaign plots the Canal");
 }
 std::cout<<"post_defeat_errand: "<<checks<<" checks passed\n";
 return 0;
}
