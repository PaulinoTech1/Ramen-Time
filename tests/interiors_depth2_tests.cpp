// Interiors depth pass 2: inside the shops, second pass after PR #83
// (diner doors, bulletin signage, Betty beat parity). This pass audits
// the counter flow surfaces PR #83 did not touch: the Miss Ramen order
// menu's own instructions, Hurricane Betty's after the tour, district
// shop result honesty, first-time hints indoors, and chef line text.
#include <iostream>
#include <memory>
#include <string>
#include "../gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool contains(const std::string& t,const char* n) { return t.find(n)!=std::string::npos; }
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
int main() {
 // --- Audit denominator: interiors and counter surfaces ---
 // Market hall counter, Technocopia lobby, Technocopia floor 6,
 // Miss Ramen interior + ordering, Hurricane Betty's interior,
 // 18 district shops: the two liberated pig venues plus the six
 // seal venues liberated by Boss decision 2026-12-15 (indices 12-17).
 require(kDistrictShopCount==18,"district shop catalog includes pig venues and the six 2026-12-15 liberated seal venues");
 require(MissRamenInterior::stepCount()==5 && HurricaneBettysInterior::stepCount()==5,"both diner tours audited");

 // --- 1. Miss Ramen order menu states how to choose and how to leave ---
 {
  MissRamenInterior m; Restaurant meal;
  require(m.beginOrder(0),"order menu opens");
  const std::string text=m.orderText(meal,1);
  require(contains(text,"MISS RAMEN"),"order menu names the diner");
  require(contains(text,"Step back outside") || contains(text,"Dodge"),"order menu states how to leave without hunting the cursor");
  require(contains(text,"choose") || contains(text,"Up/down") || contains(text,"stick"),"order menu states how to move the cursor");
 }

 // --- 2. Betty's after the tour: a return visit reads as a return ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::SouthbridgeStreet);
  s.bettysExterior.sequenceComplete=true;
  s.bettysInterior.sequenceComplete=true;
  s.bettysInterior.totalInteractions=5;
  s.world.walkers[0]={kHurricaneBettysX,kHurricaneBettysZ};
  s.step(idle(),1); // clear the post-enter input hold
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(contains(s.ambientText,"Betty"),"return press still speaks for Betty's");
  require(!contains(s.ambientText,"Warm in here"),"return visit does not replay the first step inside as if new");
  require(contains(s.ambientText,"again") || contains(s.ambientText,"Back") || contains(s.ambientText,"return"),"return visit is named as a return");
 }

 // --- 2b. Betty exterior beats are physical inspection ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::SouthbridgeStreet);
  s.world.walkers[0]={kHurricaneBettysX,kHurricaneBettysZ};
  s.step(idle(),1);
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(s.bettysExterior.interactionsThisVisit==0 && !s.bettysExterior.sequenceComplete,
   "a press at the trigger centre consumes no inspection beat");
  require(contains(s.ambientText,"sign on the west post"),
   "the hint names the next feature and where it stands");
  float fx=0.f,fz=0.f;
  HurricaneBettysExterior::featureSpot(0,fx,fz);
  s.world.walkers[0]={fx,fz};
  s.step(idle(),1); s.step(press,1);
  require(s.bettysExterior.interactionsThisVisit==1 && s.bettysExterior.step==0,
   "a press at the sign inspects the sign beat");
  require(contains(s.ambientText,"SAVING THE WORLD ONE BOWL AT A TIME"),
   "the sign beat text is unchanged");
 }
 // --- 3. District shop result states actuals, cooldown included ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::ElmPark);
  const auto& shop=kDistrictRamenShops[9]; // Highland Footbridge kiosk, always open
  // South of Mei's serving counter, east of the kiosk door: the
  // eat centre sits outside the Blizzard Broody trigger disc, so
  // the eat prompt and press are unambiguous.
  s.world.walkers[0]={shop.x,shop.z+1.7f};
  s.arena.players[0].health=50;
  s.step(idle(),1); // clear the post-enter input hold
  auto press=idle(); press[0].interact=true;
  s.step(press,1);
  require(s.arena.players[0].health==50+shop.healAmount,"kiosk heal lands");
  require(contains(s.ambientText,std::to_string(shop.healAmount).c_str()),"result banner states the heal amount granted");
  require(contains(s.ambientText,"XP"),"result banner states the XP treat");
  // Second press inside the XP cooldown: heal still lands, XP does not,
  // and the banner must say so instead of repeating the first claim.
  s.arena.players[0].health=50;
  auto release=idle(); s.step(release,1);
  s.ambientText.clear(); s.ambientTextTicks=0; // D18: Confirm on a paged line turns the page; this press tests the next bowl
  s.step(press,1);
  require(contains(s.ambientText,"cooldown") || contains(s.ambientText,"again in"),"repeat press inside cooldown says the XP treat is cooling down");
 }
 // --- 3b. Elm Park: eat counter and kiosk door are two places ---
 {
  const auto& shop=kDistrictRamenShops[9];
  const float dx=shop.x-kElmParkX,dz=shop.z-kElmParkZ;
  require(dx*dx+dz*dz>4.f,"eat centre stands outside the boss trigger disc");
  HEAP_SESSION(s);
  exploreIn(s,AreaId::ElmPark);
  s.world.walkers[0]={shop.x,shop.z+1.7f};
  s.step(idle(),1);
  require(contains(s.explorationGuideText(1),"Press Confirm to eat at The Footbridge"),
   "at the serving counter the prompt is the eat prompt, boss undefeated");
  s.world.walkers[0]={kElmParkX,kElmParkZ+0.9f};
  s.step(idle(),1);
  require(!contains(s.explorationGuideText(1),"Press Confirm to eat at The Footbridge"),
   "at the kiosk door the eat prompt does not compete");
 }

 // --- 4. First-time scooter hint does not teach mounting indoors ---
 {
  HEAP_SESSION(s);
  exploreIn(s,AreaId::TechnocopiaLobby);
  require(!contains(s.hintLines(),"scooter"),"no scooter mount tip inside Technocopia, where mounting is refused");
  s.world.area=AreaId::PortlandStreet;
  require(contains(s.hintLines(),"scooter"),"scooter tip still teaches outdoors");
 }

 // --- 5. Chef lines carry no em dashes (player-facing text rule) ---
 for(const auto& shop:kDistrictRamenShops) {
  require(std::string(shop.chefLine).find("\xE2\x80\x94")==std::string::npos,"district chef line has no em dash");
  require(std::string(shop.shopName).find("\xE2\x80\x94")==std::string::npos,"shop name has no em dash");
 }

 std::cout<<"interiors_depth2: "<<checks<<" checks passed\n";
 return 0;
}
