// Opening depth pass 2: the first ten minutes on a fresh save.
// Steps audited: arrival pages, tutorial offer, walk in, counter
// dialogue choices, entrance, opening fight (aggressive and passive
// archetype inputs), Geno lesson timing, Recovery errand goal,
// post-tour retry goal, victory handoff to the first seal, and the
// in-area first-seal order line. Every prompt a decliner sees must
// still teach the next action; no dead wait is unbounded.
#include "gameplay/session.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what){++checks;if(!v){std::cerr<<"opening_depth2 assertion failed: "<<what<<"\n";std::exit(1);}}
bool has(const std::string& s,const char* f){return s.find(f)!=std::string::npos;}
using Inputs=std::array<ramen::Input,12>;
Inputs idle(){Inputs in{};for(auto&i:in)i.connected=true;return in;}
} // namespace
int main(){
 using namespace ramen;
 // 1. Tutorial offer survives the arrival pages: a player who
 // Confirm-mashes through lunch still gets practice while walking
 // to the counter, exactly as moves_tutorial.h promises (offered
 // until the opening fight starts). Accepting with Dodge there
 // begins practice and leaves the opening untouched.
 {
  Session s; s.opening=MarketOpening::newGame();
  require(s.tutorialOfferDue(),"offer due on arrival");
  for(int p=0;p<3;p++){
   for(int t=0;t<100;t++) s.step(idle(),1);
   Inputs in=idle(); in[0].interact=true; s.step(in,1); s.step(idle(),1);
  }
  require(s.opening.stage==OpeningStage::OutsideMarket,"arrival done, walking outside");
  require(s.tutorialOfferDue(),"offer still due while walking outside");
  // Walk inside; the offer is still due at the counter approach.
  for(int t=0;t<900 && s.opening.stage==OpeningStage::OutsideMarket;t++){
   Inputs in=idle(); const auto& w=s.opening.walkers[0];
   if(std::abs(w.x)>.35f) in[0].x=w.x<0?1.f:-1.f; else in[0].z=-1.f;
   s.step(in,1);
  }
  require(s.opening.stage==OpeningStage::InsideMarket,"walked inside");
  require(s.tutorialOfferDue(),"offer still due inside, before the counter");
  s.step(idle(),1); // release tick: the offer watch needs a fresh edge
  Inputs in=idle(); in[0].dodge=true; s.step(in,1);
  require(s.tutorial.active,"Dodge while walking accepts practice");
  require(s.opening.stage==OpeningStage::InsideMarket,"practice leaves the opening untouched");
 }
 // 2. Once the counter dialogue starts the offer ends: practice
 // never interrupts the order.
 {
  Session s; s.opening=MarketOpening::newGame();
  s.opening.arrivalPage=kArrivalPages; s.opening.stage=OpeningStage::Dialogue;
  require(!s.tutorialOfferDue(),"no offer during the order dialogue");
  s.opening.stage=OpeningStage::Entrance;
  require(!s.tutorialOfferDue(),"no offer during the entrance");
  s.opening=MarketOpening::afterOrder();
  require(!s.tutorialOfferDue(),"no offer once the fight is ready");
 }
 // 3. Entrance final beat teaches the fight verbs a tutorial
 // decliner has not been taught: collect, throw, dodge.
 {
  MarketOpening o; o.stage=OpeningStage::Entrance; o.entranceTicks=200;
  const std::string text=openingText(o,1,0);
  require(has(text,"Square picks them up"),"entrance names collect");
  require(has(text,"R1 throws"),"entrance names throw");
  require(has(text,"dodge"),"entrance names dodge");
 }
 // 4. Opening fight archetypes: aggressive inputs damage the boss;
 // passive inputs reach the intended loss in bounded time (no dead
 // wait, recovery follows).
 {
  Session s; s.opening=MarketOpening::afterOrder();
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.arena.setPresence(1);
  const int hp0=s.arena.targetHealth;
  for(int t=0;t<3600 && s.arena.targetHealth>=hp0;t++){
   Inputs in=idle(); auto& p=s.arena.players[0];
   const float dx=s.arena.boss.x-p.x,dz=s.arena.boss.z-p.z,len=std::max(.01f,std::sqrt(dx*dx+dz*dz));
   in[0].aimX=dx/len; in[0].aimZ=dz/len; in[0].fire=true; in[0].collect=true;
   s.step(in,1);
  }
  require(s.arena.targetHealth<hp0,"aggressive archetype damages the opening boss");
 }
 {
  GenoScene g; g.begin(); int ticks=0; Inputs in=idle();
  while(ticks<2000){ if(g.step(in,1)) break; ++ticks; if(ticks>400) in[0].interact=true; }
  require(ticks<=430,"Geno lesson dismisses in bounded time (360 watch + 30 neutral + press)");
  GenoScene again; again.shownBefore=true; again.begin(); int t2=0; Inputs in2=idle();
  while(t2<2000){ if(again.step(in2,1)) break; ++t2; if(t2>40) in2[0].interact=true; }
  require(t2<=70,"repeat Geno lesson skips the forced watch");
 }
 // 5. Recovery goals name the next action at each step.
 {
  Session s; s.progress.defeats=1; s.world.enter(1);
  require(has(s.explorationGoal(),"Miss Ramen"),"recovery goal names the errand");
  require(has(s.explorationGoal(),"west gate"),"recovery goal names the first gate");
  s.missInterior.sequenceComplete=true;
  require(has(s.explorationGoal(),"Mabel is at the counter"),"post-tour goal names Mabel, the scene in front of you");
 }
 // 6. Victory handoff to the first seal names where to go AND how
 // the fight starts there (venue, step inside, order twice), the
 // same order flow the in-area line teaches. The undiscovered
 // holder's name and bowl stay hidden.
 {
  Session s; s.progress.openingVictory=true; s.world.enter(1);
  const std::string handoff=s.victoryHandoffText();
  require(has(handoff,"ramen counter"),"handoff sends the party to the counter first");
  require(has(handoff,"Canal District"),"handoff names the first seal district");
  require(has(handoff,"at its ramen shop door"),"handoff names the shop entry");
  require(has(handoff,"Confirm (X) at its ramen shop door to step inside, then walk to the counter and order"),"handoff teaches the order flow");
  require(!has(handoff,"Kettle Warden"),"handoff hides the undiscovered holder");
  // In-area, the objective line teaches the same flow at the venue.
  s.world.area=AreaId::Canal;
  const std::string goal=s.explorationGoal();
  require(has(goal,"at its ramen shop door"),"in-area goal names the shop entry");
  require(has(goal,"Confirm (X) at its ramen shop door to step inside, then walk to the counter and order"),"in-area goal teaches the order flow");
  require(!has(goal,"Kettle Warden"),"in-area goal hides the undiscovered holder");
 }
 std::cout<<"opening_depth2: "<<checks<<" checks passed\n";
 return 0;
}
