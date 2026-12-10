// Lore depth pass 3 (2026-12-10): Shell Shock canon honesty.
// Gaps fixed: the accepted-order line read "Shell Shock, all over
// again" forever, including sparring orders after Susano fell and
// the city settled; two Wave 3 plaque quips, readable before the
// opening loss, treated a four-ajitama order as ordinary lunch,
// against the sacred rule the whole event turns on. Canon pins:
// 24 lore entries, six per opinion, every line names its event,
// silent pre-loss, settled codas distinct, Geno's full title at
// both counters, Kuru Kuru number one.
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include "gameplay/worcester_wave3_lore.h"
#include "gameplay/ajitama_lore.h"
#include "gameplay/boss_shops.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
int main() {
 // Accepted order across all 19 boss shops, three eras.
 int shops=0;
 for(int i=0;i<static_cast<int>(BossId::Count);++i) {
  const BossId id=static_cast<BossId>(i);
  ++shops;
  require(!has(bossShopOrderAcceptedLine(id,false),"Shell Shock"),
          "pre-loss order claims no Shell Shock");
  require(has(bossShopOrderAcceptedLine(id,true),"Shell Shock, all over again"),
          "post-loss order carries Shell Shock");
  const std::string settled=bossShopOrderAcceptedLine(id,true,true);
  require(has(settled,"Shell Shock is history now"),
          "settled-city order names Shell Shock as history");
  require(!has(settled,"all over again"),
          "settled-city order is not a recurrence");
  require(has(settled,"sets down"),"settled order still spoken");
 }
 require(shops==19,"19 boss shops audited");
 // Plaque quips never normalize the broken rule.
 std::set<std::string> quips;
 for(const auto& p:kWave3Plaques) {
  require(quips.insert(p.quip).second,"plaque quips distinct");
  require(!has(p.quip,"four ajitama") && !has(p.quip,"four-ajitama"),
          "no plaque treats four ajitama as ordinary");
 }
 require(kWave3Plaques.size()==8,"8 plaques audited");
 // Lore table canon.
 require(validAjitamaLore(),"lore table valid");
 int perOpinion[4]={};
 std::set<std::string> settledCodas;
 for(const auto& e:kAjitamaLore) {
  perOpinion[static_cast<int>(e.opinion)]++;
  require(has(e.line,ajitamaEventNameText(e.eventName)) ||
          (e.eventName==AjitamaEventName::FourIsTheCharm && has(e.line,"Four is the charm")),
          "every lore line names its event");
  require(settledCodas.insert(e.settled).second,"settled codas distinct per speaker");
  require(ajitamaLoreLine(e.kind,e.key,false,0).empty(),"silent before the loss");
  require(ajitamaLoreLine(e.kind,e.key,false,14,true).empty(),
          "silent before the loss even at completion flags");
  const std::string mid=ajitamaLoreLine(e.kind,e.key,true,3);
  require(has(mid,e.mid) && !has(mid,e.late),"mid tier coda at 1-6 seals");
  const std::string late=ajitamaLoreLine(e.kind,e.key,true,7);
  require(has(late,e.late),"late tier coda at 7+ seals");
  const std::string done=ajitamaLoreLine(e.kind,e.key,true,14,true);
  require(has(done,e.settled) && !has(done,e.late),"settled coda after Susano");
 }
 for(int o=0;o<4;++o) require(perOpinion[o]==6,"six speakers per opinion");
 // Geno and Kuru Kuru canon at both counters.
 const auto& golden=bossShopSpec(BossId::GoldenChicken);
 require(has(golden.chefName,"Tenka Manmen no Hasha") &&
         has(golden.chefName,"Ajitama Mus"),"Geno full title at Kuru Kuru");
 require(has(golden.chefGreeting,"Number one shop"),"Kuru Kuru number one");
 const auto& susano=bossShopSpec(BossId::SusanoChicken);
 require(has(susano.chefName,"Tenka Manmen no Hasha") &&
         has(susano.chefName,"Ajitama Mus"),"Geno full title at Fifth Bowl");
 std::cout<<"lore_depth3: "<<checks<<" checks passed\n";
}
