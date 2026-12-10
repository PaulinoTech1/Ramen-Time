// Interiors depth pass 5: the armed order must not leak an
// undiscovered shop's name (C2), the Miss Ramen order label must not
// claim the ordering player's tray or tickets for whoever confirms
// (depth 4 fixed the eat label only), corrupt cursors must fail
// closed instead of indexing the menu out of bounds, and an interior
// beat with no active player must not shift by a negative slot.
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
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void press(Session& s,unsigned slot,unsigned presence=1) {
 auto in=idle(); in[slot].interact=true; s.step(in,presence);
}
int main() {
 // 1. Armed order at an undiscovered boss: the prompt reads armed
 //    but names no shop (C2). The plain prompt and the arm line
 //    already keep the secret; the armed prompt leaked it.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  require(!s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered,"glassbeak starts undiscovered");
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  press(s,0);
  require(s.pendingBossChallenge.has_value(),"first Confirm arms the order");
  const std::string prompt=s.bossPromptLines(1);
  require(has(prompt,"Order armed"),"armed prompt says the order is armed");
  require(!has(prompt,bossShopSpec(BossId::Glassbeak).shopName),"armed prompt leaks no undiscovered shop name");
  require(!has(prompt,bossShopSpec(BossId::Glassbeak).signatureBowl),"armed prompt leaks no undiscovered bowl");
  require(has(prompt,"walk away"),"armed prompt names the walk-away cancel");
 }
 // 1b. Discovered boss keeps the named armed prompt.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered=true;
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  press(s,0);
  require(has(s.bossPromptLines(1),bossShopSpec(BossId::Glassbeak).shopName),"discovered armed prompt names the shop");
 }
 // 2. Miss Ramen order label: any present player confirms on their
 //    own tickets and tray, so the shared cursor label must not
 //    claim the ordering player's tray-full or ticket shortfall.
 {
  Restaurant r; MissRamenInterior m;
  require(m.beginOrder(0),"miss order menu opens");
  r.diners[0].tickets=0;
  r.diners[0].tray[0]=kTrayCapacity; // ordering player's tray full
  r.diners[1].tickets=99;
  m.orderCursor=0;
  const std::string text=m.orderText(r,3);
  require(!has(text,"(tray full)"),"order label does not claim the ordering player's full tray");
  require(!has(text,"more)"),"order label does not claim the ordering player's ticket shortfall");
  require(has(text,"Order #812"),"order label still names the bowl and price");
 }
 // 3. Corrupt Miss cursor fails closed: no out-of-bounds menu read
 //    in the label, the result text, or a confirm press.
 {
  Restaurant r; MissRamenInterior m;
  require(m.beginOrder(0),"miss order menu opens for corrupt cursor");
  m.orderCursor=-1;
  const std::string label=MissRamenInterior::missActionLabel(r.diners[0],-1);
  require(!label.empty(),"negative miss action renders a label");
  require(MissRamenInterior::missResultText(MealResult::BadItem,-1,r.diners[0]).empty(),"bad miss item renders no result");
  require(MissRamenInterior::missResultText(MealResult::Ordered,99,r.diners[0]).empty(),"oversize miss item renders no result");
  m.orderTicks=kCounterMinTicks;
  auto in=idle(); in[0].interact=true;
  m.stepOrder(in,1,r); // held from beginOrder: no edge yet
  in=idle(); m.stepOrder(in,1,r);
  in[0].interact=true; m.stepOrder(in,1,r);
  require(m.orderCursor>=0 && m.orderCursor<MissRamenInterior::missActionCount(),"corrupt miss cursor normalized on step");
  require(r.diners[0].tickets==kStartTickets,"corrupt miss cursor spends nothing");
 }
 // 4. Corrupt counter cursor fails closed: navigation wraps into
 //    range instead of persisting a negative cursor forever.
 {
  Restaurant r; r.open();
  r.diners[0].cursor=-3;
  r.openTicks=kCounterMinTicks;
  auto in=idle(); in[0].z=-1.f;
  r.step(in,1); // held from open(): nav not yet edged
  in=idle(); r.step(in,1);
  in[0].z=-1.f; r.step(in,1);
  require(r.diners[0].cursor>=0 && r.diners[0].cursor<r.actionCount(),"corrupt counter cursor normalized on nav");
  r.diners[0].cursor=999;
  in=idle(); r.step(in,1);
  in[0].z=1.f; r.step(in,1);
  require(r.diners[0].cursor>=0 && r.diners[0].cursor<r.actionCount(),"oversize counter cursor normalized on nav");
 }
 // 5. Interior beat text with no active player renders empty
 //    instead of shifting by a negative slot.
 {
  MissRamenInterior m; m.active=true; m.activePlayer=-1; m.step=0;
  require(m.text(1).empty(),"miss beat with no player renders empty");
  HurricaneBettysInterior b; b.active=true; b.activePlayer=-1; b.step=0;
  require(b.text(1).empty(),"betty beat with no player renders empty");
  MissRamenInterior m2; m2.active=true; m2.activePlayer=12; m2.step=0;
  require(m2.text(1).empty(),"miss beat past the party renders empty");
 }
 std::cout<<"interiors_depth5: "<<checks<<" checks passed\n";
 return 0;
}
