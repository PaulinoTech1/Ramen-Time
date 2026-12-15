// Lore depth pass 4 (2026-12-10): attribution and canon pins.
// Gaps fixed: the four Wave 2 lore residents speak with a NAME:
// prefix in their line, mid, and late codas, but their settled
// codas dropped the prefix, so after Susano fell the coda read as
// unattributed narration appended to their talk. Canon pins: event
// name tiers across 24 speakers (Shell Shock plurality 10/24,
// minority names distributed), four opinions present, late codas not all
// gratitude, Geno titled wherever a counter or roster line names
// him, Kuru Kuru number one, boast correction present.
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/worcester_wave3_lore.h"
#include "gameplay/ajitama_lore.h"
#include "gameplay/boss_shops.h"
#include "gameplay/worcester_npcs.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
int main() {
 require(validAjitamaLore(),"lore table valid");
 int perName[5]={}; int perOpinion[4]={};
 for(const auto& e:kAjitamaLore) {
  perName[static_cast<int>(e.eventName)]++;
  perOpinion[static_cast<int>(e.opinion)]++;
  // Attribution: a NAME: prefix on the line carries through every coda.
  const std::string line=e.line;
  const auto colon=line.find(": ");
  if(colon!=std::string::npos && colon<24) {
   const std::string prefix=line.substr(0,colon+2);
   require(has(e.mid,prefix.c_str()),"mid coda keeps speaker prefix");
   require(has(e.late,prefix.c_str()),"late coda keeps speaker prefix");
   require(has(e.settled,prefix.c_str()),"settled coda keeps speaker prefix");
  }
  // Settled line through the public API keeps attribution too.
  const std::string done=ajitamaLoreLine(e.kind,e.key,true,14,true);
  require(has(done,e.settled),"settled coda served after Susano");
  // No exposition: lore never defines the Ramenomy or the rule.
  require(!has(line,"Ramenomy is") && !has(line,"the rule is"),
          "lore stays implicit, no definition");
 }
 // Name tiers (Boss 2026-12-15): Shell Shock most common at
 // 10/24 = 41.7%, not a majority; rest distributed 4/4/4/2.
 require(perName[static_cast<int>(AjitamaEventName::ShellShock)]==10,"10 Shell Shock speakers");
 require(perName[static_cast<int>(AjitamaEventName::TareNightmare)]==4,"4 Tare Nightmare speakers");
 require(perName[static_cast<int>(AjitamaEventName::InevitableRevolt)]==4,"4 Inevitable Revolt speakers");
 require(perName[static_cast<int>(AjitamaEventName::FourIsTheCharm)]==4,"4 Four is the charm speakers");
 require(perName[static_cast<int>(AjitamaEventName::HumanitysLastBowl)]==2,"2 Humanity's Last Bowl speakers");
 for(int o=0;o<4;++o) require(perOpinion[o]==6,"six speakers per opinion");
 // Late codas are not all gratitude: unease markers present.
 int uneasy=0;
 for(const auto& e:kAjitamaLore) {
  const std::string late=e.late;
  if(has(late,"nervous")||has(late,"watching")||has(late,"cost")||
     has(late,"endure")||has(late,"crack")||has(late,"alarming")||
     has(late,"head")||has(late,"fame")||has(late,"Fame")) ++uneasy;
 }
 require(uneasy>=6,"late seal reactions not all positive");
 // Geno titled at both counters and in roster name composition.
 for(BossId id:{BossId::GoldenChicken,BossId::SusanoChicken}) {
  const auto& s=bossShopSpec(id);
  require(has(s.chefName,"Tenka Manmen no Hasha"),"Geno title part one at counter");
  require(has(s.chefName,"Ajitama Mus"),"Geno title part two at counter");
 }
 require(has(genoTitledName(),"Tenka Manmen no Hasha"),"genoTitledName carries title");
 require(has(bossShopSpec(BossId::GoldenChicken).chefGreeting,"Number one shop"),
         "Kuru Kuru number one");
 // Boast correction: Okafor's best-broth claim is answered in-world.
 bool boast=false,correction=false;
 for(const auto& npc:kNpcDefs) for(const char* l:npc.lines) {
  if(l==nullptr) continue;
  if(has(l,"My broth is the best")) boast=true;
  if(has(l,"best in the Market") && has(l,"Tenka Manmen no Hasha")) correction=true;
 }
 require(boast,"boast present in world");
 require(correction,"boast corrected against Geno's title");
 std::cout<<"lore_depth4: "<<checks<<" checks passed\n";
}
