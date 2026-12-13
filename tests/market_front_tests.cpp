// The Market front after a chicken loss (Boss play-test 2026-12-13): a
// Golden Chicken defeat places the party outside the Worcester Public Market
// at 160 Green Street, Chef Geno's established lesson plays there, and the
// party walks into the hall through the lit center doorway. These tests pin
// the placement, the lesson, the walk-in hand-off, the guide text, and that
// the older direct-to-hall placement is unchanged with the option off.
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
static void startOpening(Session& s,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
}
// Lose until the defeat is observed and Geno's lesson is up.
static void loseUntilLesson(Session& s) {
 for(int i=0;i<12;i++) if(s.arena.players[i].present) s.arena.players[i].health=0;
 auto in=idle();
 for(int t=0;t<60 && !s.genoScene.active;t++) s.step(in,1);
}
// Sit through the lesson's forced read and release gate, then press Confirm.
static void dismissLesson(Session& s) {
 auto in=idle();
 for(int t=0;t<400 && !s.genoScene.armed;t++) s.step(in,1);
 auto confirm=in; confirm[0].interact=true; s.step(confirm,1); s.step(in,1);
}
static void walkP1(Session& s,float x,float z,int ticks) {
 for(int t=0;t<ticks && s.marketFront.active;t++) { auto in=idle(); in[0].x=x; in[0].z=z; s.step(in,1); }
}
int main() {
 // --- A loss places the party at the Market front with Geno's lesson. ---
 {
  HEAP_SESSION(s); s.marketFrontOnDefeat=true; startOpening(s); loseUntilLesson(s);
  require(s.progress.result==RunResult::Defeat,"the opening fight is lost");
  require(s.genoScene.active,"Geno's lesson plays");
  require(s.marketFront.active,"the lesson plays at the Market front");
  require(s.marketFront.walk.stage==OpeningStage::OutsideMarket && !s.marketFront.walk.arrivalActive(),"the front is the opening exterior, without the new-game arrival story");
  require(s.world.exploring && s.world.area==AreaId::Market,"the world is still the Market, so the walk-in lands in the hall");
  require(has(s.ambientText,"Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen)"),"the established lesson carries Geno's full title");
  require(has(s.ambientText,"That chicken can wait.") && has(s.ambientText,"Miss Ramen") && has(s.ambientText,"#812"),"the established lesson text is unchanged");
  require(s.outdoors(),"the front is outdoors");
  // The lesson owns the frame: walking input does nothing until it is dismissed.
  const auto before=s.marketFront.walk.walkers[0];
  { auto in=idle(); in[0].z=-1.f; for(int t=0;t<30;t++) s.step(in,1); }
  require(s.marketFront.walk.walkers[0].z==before.z,"nobody walks during the lesson");
  dismissLesson(s);
  require(!s.genoScene.active && s.progress.genoGreeted,"Confirm dismisses the lesson and records the greeting");
  require(s.marketFront.active,"the party is still outside after the lesson");
  // The guide names the place and the way in, with the errand quest.
  const auto text=s.marketFrontText();
  require(has(text,"WORCESTER PUBLIC MARKET | 160 Green Street"),"the guide names the Market front");
  require(has(text,"lit center doorway"),"the guide names the way in");
  require(s.marketFront.genoOutside && has(text,"Chef Geno waits by the doors"),"after the loss, Geno waits outside");
  require(has(text,"Quest: "),"the guide keeps the active quest");
  // Walking moves the front walker, not the hall walker.
  const auto hall=s.world.walkers[0];
  walkP1(s,1.f,0.f,20);
  require(s.marketFront.walk.walkers[0].x>before.x,"the left stick walks the party along the facade");
  require(s.world.walkers[0].x==hall.x && s.world.walkers[0].z==hall.z,"the hall walker waits inside");
  // The facade wall blocks everywhere but the doorway.
  walkP1(s,1.f,0.f,80); walkP1(s,0.f,-1.f,200);
  require(s.marketFront.active && s.marketFront.walk.walkers[0].z>=-3.3f,"the wall beside the doorway does not let the party in");
  // Line up with the doorway and walk in.
  for(int t=0;t<400 && std::abs(s.marketFront.walk.walkers[0].x)>.2f;t++) { auto in=idle(); in[0].x=s.marketFront.walk.walkers[0].x>0?-1.f:1.f; in[0].z=.3f; s.step(in,1); }
  walkP1(s,0.f,-1.f,400);
  require(!s.marketFront.active,"the lit doorway takes the party inside");
  require(s.world.exploring && s.world.area==AreaId::Market,"inside is the Market hall, where the errand starts");
  require(s.world.nearMarketFrontDoor(0) || std::abs(s.world.walkers[0].z-(kMarketFrontDoorZ-1.6f))<.01f,"walking in lands just inside the Green Street doors");
  require(std::abs(s.world.walkers[0].x-(kMarketFrontDoorX-.9f))<.01f,"the lead walker stands at the doors");
  require(has(s.explorationGoal(),"Take the west gate"),"the errand route starts from the hall as before");
 }

 // --- The Market front is a place to return to: the Green Street doors in the hall. ---
 {
  HEAP_SESSION(s); s.marketFrontOnDefeat=true; startOpening(s); loseUntilLesson(s); dismissLesson(s);
  // Walk in, then go back out through the Green Street doors.
  for(int t=0;t<400 && std::abs(s.marketFront.walk.walkers[0].x)>.2f;t++) { auto in=idle(); in[0].x=s.marketFront.walk.walkers[0].x>0?-1.f:1.f; in[0].z=.3f; s.step(in,1); }
  walkP1(s,0.f,-1.f,400);
  require(!s.marketFront.active && s.world.area==AreaId::Market,"inside the hall");
  s.world.walkers[0].x=kMarketFrontDoorX; s.world.walkers[0].z=kMarketFrontDoorZ;
  require(s.world.nearMarketFrontDoor(0),"the Green Street doors trigger at their spot");
  require(std::string(siteLineAt(AreaId::Market,kMarketFrontDoorX,kMarketFrontDoorZ,0u,false)).find("Green Street doors")==0,"the doors read as a site with their own prompt");
  for(int t=0;t<5;t++) s.step(idle(),1);
  auto confirm=idle(); confirm[0].interact=true; s.step(confirm,1); s.step(idle(),1);
  require(s.marketFront.active,"Confirm at the doors steps out to the Market front");
  require(!s.marketFront.genoOutside && has(s.marketFrontText(),"go back inside"),"a return visit finds Geno inside and names the way back");
  require(s.marketFront.walk.walkers[0].z>-3.3f && s.marketFront.walk.walkers[0].z<-1.5f,"the party stands just outside the doorway");
  // Straight back in through the doorway.
  walkP1(s,0.f,-1.f,200);
  require(!s.marketFront.active && s.world.area==AreaId::Market,"the doorway walks the party back into the hall");
  require(std::abs(s.world.walkers[0].z-(kMarketFrontDoorZ-1.6f))<.01f,"back inside at the Green Street doors");
 }
 // --- The doors keep clear of the hall's other spots. ---
 {
  const float gx=kMarketFrontDoorX,gz=kMarketFrontDoorZ;
  require(std::hypot(gx-0.f,gz-8.78f)>3.2f,"the doors sit outside the lake gate's approach");
  require(std::hypot(gx-(-3.f),gz-4.f)>2.5f,"the doors sit outside Geno's talk radius");
  require(siteReachable(gx,gz),"the doors are inside the walkable hall");
 }

 // --- Green Street reaches the rest of Worcester: west to Portland Street, east to the Canal. ---
 {
  HEAP_SESSION(s); s.marketFrontOnDefeat=true; startOpening(s); loseUntilLesson(s); dismissLesson(s);
  require(has(s.marketFrontText(),"Green Street runs west to") && has(s.marketFrontText(),"walk off either end"),"the front names its side exits");
  walkP1(s,-1.f,0.f,400);
  require(!s.marketFront.active,"walking off the west end leaves the front");
  require(s.world.exploring && s.world.area==AreaId::PortlandStreet,"the west end is the Market's west gate: Portland Street");
 }
 {
  HEAP_SESSION(s); s.marketFrontOnDefeat=true; startOpening(s); loseUntilLesson(s); dismissLesson(s);
  const bool eastGuarded=livingGateGuard(AreaId::Market,1,s.bossProgress)!=BossId::Count;
  walkP1(s,1.f,0.f,400);
  if(eastGuarded) {
   require(s.marketFront.active && s.world.area==AreaId::Market,"a guarded east end refuses, like the hall's east gate");
   require(has(s.marketFrontText(),"[LOCKED GATE]"),"the refusal is announced with the locked-gate marker");
  } else {
   require(!s.marketFront.active && s.world.area==kAreas[static_cast<std::size_t>(AreaId::Market)].east,"the east end is the Market's east gate");
  }
 }
 // --- Leaving the Market by any other path ends the front scene. ---
 {
  HEAP_SESSION(s); s.marketFrontOnDefeat=true; startOpening(s); loseUntilLesson(s); dismissLesson(s);
  require(s.marketFront.active,"outside after the lesson");
  s.world.area=AreaId::PortlandStreet; // e.g. a fast travel or retreat moved the party
  s.step(idle(),1);
  require(!s.marketFront.active,"a party moved elsewhere is no longer at the front");
 }
 // --- A save restore never resumes outside. ---
 {
  HEAP_SESSION(s); s.marketFrontOnDefeat=true; startOpening(s); loseUntilLesson(s);
  require(s.marketFront.active,"outside during the lesson");
  s.beginProgressRestore();
  require(!s.marketFront.active,"a restore clears the transient front");
 }
 // --- Option off: the older direct-to-hall placement is unchanged. ---
 {
  HEAP_SESSION(s); startOpening(s); loseUntilLesson(s);
  require(s.genoScene.active && !s.marketFront.active,"without the option the lesson plays in the hall");
 }
 // --- The on-screen quest is the current step, not the whole objective (play-test 2026-12-13). ---
 {
  HEAP_SESSION(s); s.marketFrontOnDefeat=true; startOpening(s); loseUntilLesson(s); dismissLesson(s);
  s.marketFront.end(); s.missInterior.sequenceComplete=true;
  const auto goal=s.explorationGoal();
  require(goal.find(" 2) ")!=std::string::npos && goal.size()>400,"the post-errand objective is the long numbered list");
  const auto step=Session::compactQuestStep(goal);
  require(step.rfind("The errand is done. Press Square (Collect)",0)==0,"the quest shows the lead and step 1, unnumbered");
  require(step.find(" 2) ")==std::string::npos && step.find("Mabel")==std::string::npos,"later steps leave the HUD");
  require(step.find("More steps: Pause > Quest Journal.")!=std::string::npos,"a cut quest says where the rest lives");
  require(step.size()<goal.size()/2,"the quest line is a fraction of the objective");
  require(Session::compactQuestStep("Next: Walk to the counter.")=="Walk to the counter.","a short goal is unchanged apart from the Next prefix");
  require(Session::compactQuestStep("").empty(),"no goal, no quest");
 }
 std::cout<<"market front checks="<<checks<<" PASS\n";
}
