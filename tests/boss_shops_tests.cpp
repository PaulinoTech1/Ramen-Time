// Boss ramen shops (Boss design batch, 2026-12-08 23:40 EST): every
// boss fight takes place inside an actual ramen shop, ordering a
// bowl initiates it, and each arena carries a named differential
// from its boss's name and theme. The PR #21 two-press protection
// and PR #27 companion guard hold in order form: first Confirm
// steps inside and reads the menu, second confirms the order;
// companions never order; one press never starts a fight.
#include <algorithm>
#include <bit>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/boss_shops.h"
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
// Walk to the counter inside, open the menu, order the signature bowl.
static void orderAtCounter(Session& s,unsigned presence=1) {
 for(int t=0;t<1500 && s.shopVisit.active && !s.shopVisit.nearCounter(0);t++) {
  auto in=idle(); in[0].z=-1.f; in[0].x=std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f)-s.shopVisit.x[0],-1.f,1.f); s.step(in,presence);
 }
 press(s,0,presence); s.step(idle(),presence); press(s,0,presence);
}
int main() {
 // 1. Every boss has a shop: unique shop, chef, signature bowl,
 //    menu line, and named differential. No two bosses share a
 //    differential pattern, so no two fight spaces are the same
 //    layout with a palette swap.
 {
  std::set<std::string> shops,bowls,differentials;
  std::set<int> patterns;
  for(int i=0;i<kBossCount;i++) {
   const auto& s=kBossShopSpecs[static_cast<std::size_t>(i)];
   require(s.id==static_cast<BossId>(i),"shop spec order matches boss registry");
   require(s.shopName&&s.shopName[0]&&s.chefName&&s.chefName[0],"shop and chef named");
   require(s.signatureBowl&&s.signatureBowl[0]&&s.menuLine&&s.menuLine[0],"signature bowl and menu line present");
   require(s.differentialName&&s.differentialName[0]&&s.differentialNote&&s.differentialNote[0],"differential named and explained");
   shops.insert(s.shopName); bowls.insert(s.signatureBowl);
   differentials.insert(s.differentialName);
   patterns.insert(static_cast<int>(s.pattern));
  }
  require(static_cast<int>(shops.size())==kBossCount,"every boss shop is distinct");
  require(static_cast<int>(bowls.size())==kBossCount,"every signature bowl is distinct");
  require(static_cast<int>(differentials.size())==kBossCount,"every arena differential is distinct");
  require(static_cast<int>(patterns.size())==kBossCount,"every differential layout pattern is distinct");
 }
 // 2. The interior reads as a ramen shop for every boss: counter,
 //    menu board, noren, stools, steam pots, shopkeeper behind the
 //    counter. Differential prop geometry differs boss to boss.
 {
  std::set<std::string> geometries;
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   const auto interior=bossShopInterior(id);
   std::set<int> kinds;
   for(const auto& b:interior) kinds.insert(static_cast<int>(b.kind));
   for(auto k:{ShopInteriorKind::Counter,ShopInteriorKind::MenuBoard,ShopInteriorKind::Noren,
               ShopInteriorKind::Stool,ShopInteriorKind::SteamPot,ShopInteriorKind::Shopkeeper,
               ShopInteriorKind::Table,ShopInteriorKind::Lantern})
    require(kinds.count(static_cast<int>(k))==1,"shop interior carries counter, menu, noren, stools, pots, shopkeeper, tables, lanterns");
   const auto props=bossShopDifferentialProps(id);
   std::string key;
   for(const auto& p:props) key+=std::to_string(int(p.x*10))+","+std::to_string(int(p.z*10))+","+std::to_string(int(p.hx*10))+","+std::to_string(int(p.hz*10))+";";
   geometries.insert(key);
  }
  require(static_cast<int>(geometries.size())==kBossCount,"differential prop geometry differs for every boss");
 }
 // 3. Order flow at a regional shop (Glassbeak, Worcester Common):
 //    prompt names the shop and the bowl; first Confirm steps
 //    inside and reads the menu without starting anything; second
 //    Confirm confirms the order and the fight begins inside.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered=true;
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  const std::string prompt=s.bossPromptLines(1);
  require(has(prompt,"Glass Garden Ramen Conservatory"),"prompt names the ramen shop");
  require(has(prompt,"order the 1669 Common Shio Classic"),"prompt names the bowl to order");
  press(s,0);
  require(!s.regionalActive(),"first Confirm (step inside, read menu) does not start the fight");
  require(has(s.ambientText,"Chef Hannah"),"first Confirm meets the chef at the counter");
  require(s.shopVisit.active && has(s.ambientText,"Walk to the counter"),"first Confirm steps inside and teaches walk-to-counter");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::Glassbeak,"ordering at the counter starts the Glassbeak fight");
 }
 // 4. Undiscovered boss: the shop is discoverable, the boss and
 //    bowl stay hidden until the order is confirmed (C2).
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.world.walkers[0]={kPressureHouseX,kPressureHouseZ};
  const std::string prompt=s.bossPromptLines(1);
  require(has(prompt,"ramen shop"),"undiscovered prompt still reads as a ramen shop");
  require(!has(prompt,"Kettle")&&!has(prompt,"Miso"),"undiscovered prompt hides boss and bowl");
  press(s,0);
  require(!s.regionalActive(),"one press inside an undiscovered shop starts nothing");
  require(!has(s.ambientText,"Kettle"),"menu reading hides the undiscovered boss");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::KettleWarden,"ordering at the counter starts the Kettle Warden fight");
 }
 // 5. A companion can never order: companion-slot Confirm at a shop
 //    arms nothing and starts nothing (PR #27 guard, order form).
 {
  HEAP_SESSION(s); s.setSoloOptions(true,false);
  exploreIn(s,AreaId::WorcesterCommon);
  require(s.companions.mask!=0u,"crew companions are active");
  const unsigned comp=static_cast<unsigned>(std::countr_zero(s.companions.mask));
  s.world.walkers[0]={-6.f,-6.f};
  s.world.walkers[comp]={kTruffleHouseX,kTruffleHouseZ};
  press(s,comp); s.step(idle(),1); press(s,comp); s.step(idle(),1); press(s,comp);
  require(!s.regionalActive(),"companion-slot Confirm never orders a fight");
  require(!s.shopVisit.active,"companion-slot Confirm never enters the shop");
 }
 // 6. Truffle Tyrant and Rail Conductor order flows: the named
 //    differentials from Boss's examples carry their own shops.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::TruffleTyrant)].discovered=true;
  s.world.walkers[0]={kTruffleHouseX,kTruffleHouseZ};
  require(has(s.bossPromptLines(1),"Luxury Truffle Tasting Room"),"Truffle prompt names its tasting room shop");
  press(s,0); require(!s.regionalActive() && s.shopVisit.active,"Truffle first press steps inside");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::TruffleTyrant,"Truffle order confirmation starts the fight");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::RailConductor)].discovered=true;
  s.world.walkers[0]={kRailPlatformX,kRailPlatformZ};
  require(has(s.bossPromptLines(1),"Union Express Ramen Counter"),"Rail prompt names its station ramen counter");
  press(s,0); require(!s.regionalActive() && s.shopVisit.active,"Rail first press steps inside");
  orderAtCounter(s);
  require(s.regionalActive()&&s.regional->id()==BossId::RailConductor,"Rail order confirmation starts the fight");
 }
 // 7. Golden Chicken rematch prompt orders the four-ajitama bowl
 //    again at the Kuru Kuru counter; Susano's shop spec orders
 //    THE FIFTH BOWL (the ending encounter itself is unchanged).
 {
  const std::string golden=bossShopPromptLine(BossId::GoldenChicken,true);
  require(has(golden,"Kuru Kuru Ramen Counter"),"Golden rematch happens at the Kuru Kuru counter");
  require(has(golden,"Four-Ajitama"),"Golden rematch order is the four-ajitama bowl");
  const auto& susano=bossShopSpec(BossId::SusanoChicken);
  require(std::string(susano.signatureBowl)=="THE FIFTH BOWL","Susano order is THE FIFTH BOWL");
  require(has(bossShopOrderAcceptedLine(BossId::Glassbeak,true),"Shell Shock"),"accepted order carries the Shell Shock weight");
  require(!has(bossShopOrderAcceptedLine(BossId::Glassbeak,false),"Shell Shock"),"accepted order claims no Shell Shock before the loss");
 }
 // Living Worcester PR3: The Harding Kettle name agreement and C2.
 {
  const auto& spec=bossShopSpec(BossId::KettleWarden);
  require(std::string(spec.shopName)=="The Harding Kettle","boss shop spec names The Harding Kettle");
  require(has(bossShopPromptLine(BossId::KettleWarden,true),"Step inside The Harding Kettle"),"discovered prompt names The Harding Kettle");
  const std::string hidden=bossShopPromptLine(BossId::KettleWarden,false);
  require(!has(hidden,"Harding") && !has(hidden,"Marco") && !has(hidden,"Canal Miso"),"undiscovered prompt leaks no name, chef, or bowl (C2)");
  bool district=false;
  for(const auto& shop:kDistrictRamenShops) if(shop.requiredBoss==BossId::KettleWarden) {
   district=true;
   require(std::string(shop.shopName)=="The Harding Kettle","liberated district shop agrees on the name");
   require(has(districtShopPrompt(shop),"Press Confirm to eat at The Harding Kettle"),"liberated eat prompt names The Harding Kettle");
  }
  require(district,"the Canal district shop exists");
  // Interior arrangement differs from the shared Golden geometry
  // while counter/shopkeeper stay in their readable places.
  ShopInteriorVisit v; v.kind=ShopVisitKind::BossShop; v.boss=BossId::KettleWarden; v.active=true;
  const auto kettle=shopVisitInteriorBoxes(v);
  const auto golden=bossShopInterior(BossId::GoldenChicken);
  int differ=0; bool keeper=false,counter=false,bigVessel=false;
  for(std::size_t i=0;i<kettle.size();i++) {
   const auto& a=kettle[i]; const auto& b=golden[i];
   if(a.x!=b.x||a.y!=b.y||a.z!=b.z||a.hx!=b.hx||a.hy!=b.hy) ++differ;
   keeper|=a.kind==ShopInteriorKind::Shopkeeper && a.z<-4.6f;
   counter|=a.kind==ShopInteriorKind::Counter && a.x==b.x && a.z==b.z;
   bigVessel|=a.kind==ShopInteriorKind::SteamPot && a.hx>0.6f;
  }
  require(differ>=8 && keeper && counter && bigVessel,"kettle interior: industrial arrangement, Marco and counter readable");
 }
 std::cout<<"boss_shops: "<<checks<<" checks passed\n";
 return 0;
}
