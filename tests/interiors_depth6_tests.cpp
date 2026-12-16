// Interiors depth pass 6: the joiner rule reaches the Kuru Kuru
// counter and the Miss Ramen ordering menu (a slot joining holding
// Confirm/Dodge/nav acted on its first tick), interior tour beats
// require a present player and fail closed on corrupt counts/step,
// counter/menu text states clamped actuals, and a district-shop
// heal/cooldown banner survives corrupt health/cooldown values.
#include <climits>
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
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
int main() {
 // 1. Counter joiner: slot 1 absent while the counter opens, then
 //    joins holding Confirm. The joining press must not order.
 {
  Restaurant r; r.open(); r.openTicks=kCounterMinTicks;
  auto in=idle(); r.step(in,1); // slot 0 present, releases
  in=idle(); in[1].interact=true;
  r.step(in,3); // slot 1 joins holding Confirm
  require(r.diners[1].tickets==kStartTickets && r.diners[1].trayCount()==0,"counter joiner confirm does not order");
  in=idle(); r.step(in,3);
  in[1].interact=true; r.step(in,3);
  require(r.diners[1].trayCount()==0 && r.diners[1].tickets<kStartTickets,"counter joiner orders and eats at once after release and fresh press (46c833ce)");
 }
 // 1b. Counter joiner holding Dodge must not close the counter
 //     for everyone; holding nav must not move their cursor.
 {
  Restaurant r; r.open(); r.openTicks=kCounterDodgeMinTicks;
  auto in=idle(); r.step(in,1);
  in=idle(); in[1].dodge=true; in[1].z=1.f;
  r.step(in,3);
  require(r.counterOpen,"counter joiner dodge does not close the counter");
 }
 // 2. Miss order joiner: same rule on the shared menu.
 {
  Restaurant r; MissRamenInterior m;
  require(m.beginOrder(0),"miss menu opens");
  m.orderTicks=kCounterDodgeMinTicks;
  auto in=idle(); m.stepOrder(in,1,r);
  in=idle(); in[1].interact=true;
  m.stepOrder(in,3,r);
  require(r.diners[1].tickets==kStartTickets && r.diners[1].missTrayCount()==0,"miss joiner confirm does not order");
  in=idle(); m.stepOrder(in,3,r);
  in[1].interact=true; m.stepOrder(in,3,r);
  require(r.diners[1].missTrayCount()==0 && r.diners[1].fullness>0 && r.diners[1].tickets<kStartTickets,"miss joiner orders and eats at once after release and fresh press (46c833ce)");
 }
 {
  Restaurant r; MissRamenInterior m;
  require(m.beginOrder(0),"miss menu opens for joiner dodge");
  m.orderTicks=kCounterDodgeMinTicks;
  auto in=idle(); m.stepOrder(in,1,r);
  in=idle(); in[1].dodge=true; in[1].z=1.f;
  m.stepOrder(in,3,r);
  require(m.ordering,"miss joiner dodge does not leave");
 }
 // 3. Interior beats require a present player; corrupt counts and
 //    step fail closed instead of rendering the final beat.
 {
  MissRamenInterior m;
  require(!m.interact(1,0,1),"miss beat refuses an absent player");
  require(!m.active && m.totalInteractions==0,"refused miss beat mutates nothing");
  HurricaneBettysInterior b;
  require(!b.interact(0,0,0),"betty beat refuses presence-0");
  require(!b.active && b.totalInteractions==0,"refused betty beat mutates nothing");
  MissRamenInterior c; c.active=true; c.activePlayer=0; c.step=-1;
  require(c.text(1).empty(),"miss corrupt step renders empty");
  HurricaneBettysInterior d; d.active=true; d.activePlayer=0; d.step=99;
  require(d.text(1).empty(),"betty corrupt step renders empty");
  MissRamenInterior e; e.lastVisit=0; e.interactionsThisVisit=-5; e.totalInteractions=-9;
  require(e.interact(0,0,1),"miss beat repairs corrupt counts");
  require(e.step==0 && e.interactionsThisVisit==1 && e.totalInteractions==1,"miss counts repair into range");
  HurricaneBettysInterior f; f.lastVisit=0; f.interactionsThisVisit=INT_MAX; f.totalInteractions=INT_MAX;
  require(f.interact(0,0,1),"betty beat saturates corrupt counts");
  require(f.step==HurricaneBettysInterior::stepCount()-1 && f.interactionsThisVisit<=100000,"betty counts saturate");
  MissRamenInterior g; g.active=true; g.activePlayer=0; g.dialogueTicks=INT_MIN;
  g.stepInteraction();
  require(!g.active,"miss corrupt dialogue ticks end the beat");
 }
 // 4. Counter and Miss menu text state clamped actuals, never
 //    corrupt fullness/tickets/tray counts.
 {
  Restaurant r; r.open();
  r.diners[0].fullness=999; r.diners[0].tickets=-4; r.diners[0].tray[0]=99;
  const std::string text=restaurantText(r,1);
  require(has(text,"Fullness 100"),"counter text clamps fullness");
  require(has(text,"Tickets 0"),"counter text clamps tickets");
  require(!has(text,"x99"),"counter text clamps tray counts");
  MissRamenInterior m; require(m.beginOrder(0),"miss menu opens for text");
  const std::string mtext=m.orderText(r,1);
  require(has(mtext,"Fullness 100") && has(mtext,"Tickets 0") && !has(mtext,"x99"),"miss text clamps actuals");
 }
 // 5. District-shop heal with corrupt health and cooldown: no
 //    overflow, health lands at max, banner states sane seconds.
 {
  HEAP_SESSION(s);
  s.opening.stage=OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
  s.meal.beginFight();
  s.progress.result=RunResult::Victory;
  s.progress.openingVictory=true;
  s.world.enter(1);
  s.world.area=AreaId::ShrewsburyStreet;
  s.world.gateCooldown=0;
  s.step(idle(),1);
  s.world.walkers[0]={0.f,-2.5f}; // Restaurant Row Tasting Hall, no boss gate
  s.arena.players[0].health=INT_MAX;
  for(auto& cd:s.shopCooldownTicks) cd=INT_MAX;
  auto in=idle(); in[0].interact=true; s.step(in,1);
  require(s.arena.players[0].health<=s.arena.build[0].maxHealth,"district shop heal clamps corrupt health");
  require(has(s.ambientText,"again in 60s"),"district shop banner clamps corrupt cooldown");
 }
 std::cout<<"interiors_depth6: "<<checks<<" checks passed\n";
 return 0;
}
