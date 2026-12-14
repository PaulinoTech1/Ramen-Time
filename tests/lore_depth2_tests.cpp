// Lore depth pass 2 (autonomous run 2026-12-09): Shell Shock told
// right at the counter where it started. The boss-shop accepted-order
// line carried the event's weight in text but had no production
// caller, and lore talk banners dwelled a fixed 240 ticks however
// long the rumor ran. Canon pins: Geno's full title at both his
// counters, four ajitama in the Golden bowl, Kuru Kuru number one,
// mid/late codas distinct per speaker.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(1);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),1);
 s.step(idle(),1);
}
static void pressInteract(Session& s) {
 auto in=idle(); in[0].interact=true; s.step(in,1);
 s.step(idle(),1); // release, so the next press is a fresh edge
}
// Order the Kettle Warden's bowl (boss-shop interior flow,
// 2026-12-12): Confirm steps inside, walk to the counter, menu,
// order the signature bowl. Counter position is fixture-placed;
// walkable route is proven in boss_shop_visit.
static void orderKettle(Session& s) {
 s.world.walkers[0]={kPressureHouseX,kPressureHouseZ};
 pressInteract(s); // step inside, no fight
 s.shopVisit.x[0]=0.f; s.shopVisit.z[0]=kShopVisitCounterZ;
 pressInteract(s); // counter menu
 pressInteract(s); // order: the fight begins
}
int main() {
 // Canon pins.
 {
  const auto& golden=bossShopSpec(BossId::GoldenChicken);
  require(has(golden.chefName,"Tenka Manmen no Hasha"),"Geno carries his full title at Kuru Kuru");
  require(has(golden.signatureBowl,"Four-Ajitama"),"four ajitama is the Golden bowl");
  require(has(golden.shopName,"Kuru Kuru"),"Kuru Kuru is the first shop");
  const auto& susano=bossShopSpec(BossId::SusanoChicken);
  require(has(susano.chefName,"Tenka Manmen no Hasha"),"Geno carries his full title at the Fifth Bowl");
  std::set<std::string> codas;
  for(const auto& e:kAjitamaLore) {
   require(codas.insert(e.mid).second,"every mid coda is distinct");
   require(codas.insert(e.late).second,"every late coda is distinct");
   require(std::string(e.mid)!=e.late,"mid and late codas differ per speaker");
  }
 }
 // Accepted order, post-loss: the shop goes quiet, Shell Shock
 // named, in production ambient text.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.progress.defeats=1;
  orderKettle(s);
  require(s.regional.has_value(),"the order starts the Kettle fight");
  require(has(s.ambientText,"sets down"),"the accepted order is spoken in production");
  require(has(s.ambientText,"Shell Shock"),"post-loss order carries Shell Shock");
 }
 // Accepted order, opening won and no defeat yet: the event has
 // not been named by the world, so the order must not claim it.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.progress.openingVictory=true;
  orderKettle(s);
  require(s.regional.has_value(),"the order starts the Kettle fight after an opening win");
  require(has(s.ambientText,"sets down"),"the accepted order is spoken after an opening win");
  require(!has(s.ambientText,"Shell Shock"),"no Shell Shock claim before the loss names it");
 }
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::Market);
  s.progress.defeats=1;
  for(int i=0;i<kSealCount;++i) s.bossProgress.bosses[static_cast<std::size_t>(i)].defeated=true;
  s.world.walkers[0].x=-5.f; s.world.walkers[0].z=-2.f;
  pressInteract(s); // step inside Kuru Kuru
  s.shopVisit.x[0]=0.f; s.shopVisit.z[0]=kShopVisitCounterZ;
  pressInteract(s); pressInteract(s); // counter menu, order
  require(s.regionalActive(),"the Market interaction starts the final Golden rematch");
  require(has(s.ambientText,"final rematch"),"Market rematch context survives");
  require(has(s.ambientText,"sets down") && has(s.ambientText,"Shell Shock"),
          "Market order preserves Geno's post-loss accepted-order line");
 }
 // Lore talk dwell scales with the rumor's length: a long lore
 // line outlasts the fixed 240-tick banner.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.progress.defeats=1;
  s.world.walkers[0]={3.5f,-0.5f}; // Ruth
  pressInteract(s);
  require(has(s.ambientText,"Tare Nightmare"),"Ruth carries the event after the loss");
  require(s.ambientText.size()>240,"the lore talk text is long");
  require(s.ambientTextTicks>240,"lore talk dwell outlasts the fixed banner");
 }
 std::cout<<"lore_depth2: "<<checks<<" checks passed\n";
}
