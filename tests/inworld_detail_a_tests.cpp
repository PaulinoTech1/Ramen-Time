// In-world detail pass A (autonomous run, 2026-12-09): boss shops
// feel like their own place before the fight (chef greeting, house
// detail), and the Wave 2 districts (Shrewsbury Street, Elm Park)
// carry Shell Shock reactions like every other district. Canon
// pins: Kuru Kuru is number one bar none and only Geno's counters
// may say so (boast-correction rule); Geno carries his full title;
// four ajitama; poltriology spelling; Shell Shock the common name.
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
 s.step(idle(),presence);
}
int main() {
 // 1. Every shop has its own chef greeting and house detail, all
 //    distinct, no placeholder text, chefs distinct except Geno at
 //    his two counters.
 {
  std::set<std::string> greetings,details,chefs;
  for(int i=0;i<kBossCount;i++) {
   const auto& s=kBossShopSpecs[static_cast<std::size_t>(i)];
   require(s.chefGreeting&&s.chefGreeting[0],"every chef greets the player");
   require(s.houseDetail&&s.houseDetail[0],"every shop has a house detail");
   const std::string g=s.chefGreeting,d=s.houseDetail;
   require(g.size()>=20&&g.size()<=140,"greeting is a line, not a paragraph");
   require(d.size()>=30&&d.size()<=180,"house detail is a line, not a paragraph");
   require(!has(g,"TODO")&&!has(d,"TODO")&&!has(g,"Lorem")&&!has(d,"Lorem"),"no placeholder text");
   greetings.insert(g); details.insert(d); chefs.insert(s.chefName);
  }
  require(static_cast<int>(greetings.size())==kBossCount,"every chef greeting is distinct");
  require(static_cast<int>(details.size())==kBossCount,"every house detail is distinct");
  require(static_cast<int>(chefs.size())==kBossCount-1,"chefs distinct except Geno at two counters");
 }
 // 2. Canon: Kuru Kuru number one, only Geno's counters claim it;
 //    Geno's full title at both; nobody else claims to be the best.
 {
  const auto& golden=bossShopSpec(BossId::GoldenChicken);
  const auto& susano=bossShopSpec(BossId::SusanoChicken);
  require(has(golden.chefName,"Tenka Manmen no Hasha"),"Geno full title at Kuru Kuru");
  require(has(susano.chefName,"Tenka Manmen no Hasha"),"Geno full title at the Fifth Bowl Counter");
  const std::string goldenText=std::string(golden.chefGreeting)+" "+golden.houseDetail+" "+golden.menuLine;
  require(has(goldenText,"umber one"),"Kuru Kuru is number one, said out loud");
  for(int i=0;i<kBossCount;i++) {
   const auto& s=kBossShopSpecs[static_cast<std::size_t>(i)];
   if(s.id==BossId::GoldenChicken||s.id==BossId::SusanoChicken) continue;
   const std::string text=std::string(s.chefGreeting)+" "+s.houseDetail+" "+s.menuLine;
   require(!has(text,"number one")&&!has(text,"the best"),"no other shop claims to be the best");
  }
 }
 // 3. The arm line experiences the shop as a shop: greeting, menu,
 //    house detail, then the order confirmation. Undiscovered
 //    shops leak none of it (C2).
 {
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   const auto& s=kBossShopSpecs[static_cast<std::size_t>(i)];
   const std::string arm=bossShopOrderArmLine(id,true);
   require(has(arm,s.chefGreeting),"arm line carries the chef greeting");
   require(has(arm,s.houseDetail),"arm line carries the house detail");
   require(has(arm,"confirm the order"),"arm line still explains the confirmation");
   const std::string hidden=bossShopOrderArmLine(id,false);
   require(!has(hidden,s.chefGreeting)&&!has(hidden,s.houseDetail),"undiscovered shop leaks no greeting or detail");
   require(!has(hidden,s.shopName),"undiscovered shop leaks no shop name");
  }
 }
 // 4. Wave 2 districts carry Shell Shock: two speakers each in
 //    Shrewsbury Street and Elm Park, tiers shift, absent pre-loss.
 {
  require(validAjitamaLore(),"lore table valid across all 12 areas");
  int perArea[12]={};
  for(const auto& e:kAjitamaLore) perArea[static_cast<int>(e.area)]++;
  for(int a=0;a<12;a++) require(perArea[a]==2,"two lore NPCs in every one of the 12 areas");
  require(ajitamaLoreLine(AjitamaSpeakerKind::Wave2,0,false,0).empty(),"no Wave 2 lore before the loss");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Wave2,0,true,0),"Shell Shock"),"Nonno Gianni carries Shell Shock");
  require(has(ajitamaLoreLine(AjitamaSpeakerKind::Wave2,4,true,0),"poltriology"),"Maeve carries the poltriology verdict");
  const auto early=ajitamaLoreLine(AjitamaSpeakerKind::Wave2,1,true,0);
  const auto late=ajitamaLoreLine(AjitamaSpeakerKind::Wave2,1,true,7);
  require(late!=early&&late.size()>early.size(),"Wave 2 reactions shift as seals fall");
 }
 // 5. Session wiring: talking to a Wave 2 resident after the loss
 //    appends their reaction; before the loss it does not.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ShrewsburyStreet);
  s.world.walkers[0]={-5.0f,-3.2f}; // Nonno Gianni
  auto in=idle(); in[0].interact=true; s.step(in,1);
  require(has(s.ambientText,"NONNO GIANNI")&&!has(s.ambientText,"Shell Shock"),"Gianni silent on it before the loss");
  HEAP_SESSION(t); exploreIn(t,AreaId::ShrewsburyStreet);
  t.progress.defeats=1;
  t.world.walkers[0]={-5.0f,-3.2f};
  t.step(in,1);
  require(has(t.ambientText,"Shell Shock"),"Gianni carries Shell Shock after the loss");
  HEAP_SESSION(u); exploreIn(u,AreaId::ElmPark);
  u.progress.defeats=1;
  u.world.walkers[0]={-4.8f,-3.2f}; // Maeve
  u.step(in,1);
  require(has(u.ambientText,"poltriology"),"Maeve carries her reaction after the loss");
 }
 std::cout<<"inworld_detail_a: "<<checks<<" checks passed\n";
 return 0;
}
