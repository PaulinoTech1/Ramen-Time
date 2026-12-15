// Lore depth pass 5 (2026-12-10): corrupt lore state fails closed.
// Denominator: 24 ajitama speakers (5 name tiers, 4 opinions, seal
// codas), 8 Wave 3 plaques/landmarks, district ZIPs for 12 areas,
// RTWORCESTER save record, Geno title counters, implicit Ramenomy.
// Gaps fixed: a corrupt event-name tier read as "Shell Shock" (the
// majority name fabricated for an unknown tier); a corrupt area
// fabricated ZIP 01608; RTWORCESTER accepted non-canonical payloads
// (leading zeros, plus sign, version 01) with a matching hash and a
// mask/total pair no play can produce (all 8 found, 0 examined);
// examine() left a corrupt negative totalExamined negative, so the
// next save was unloadable. Canon pins: name tiers, opinions, late
// codas not all gratitude, Geno titled at both counters, lore stays
// implicit (no Ramenomy definition in any speaker line).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/worcester_wave3_lore.h"
#include "gameplay/ajitama_lore.h"
#include "gameplay/boss_shops.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static std::string record(const std::string& payload) {
 return "RTWORCESTER 1 "+std::to_string(mealHash(payload))+"\n"+payload;
}
int main() {
 require(validAjitamaLore(),"lore table valid");
 require(validWave3Landmarks(),"wave3 landmarks valid");
 int perName[5]={}; int perOpinion[4]={}; int ramenomy=0;
 for(const auto& e:kAjitamaLore) {
  perName[static_cast<int>(e.eventName)]++;
  perOpinion[static_cast<int>(e.opinion)]++;
  require(has(e.line,ajitamaEventNameText(e.eventName)),"line names event as speaker names it");
  // Implicit: the Ramenomy is felt, never defined.
  for(const char* s:{e.line,e.mid,e.late,e.settled}) {
   if(has(s,"Ramenomy")) ++ramenomy;
   require(!has(s,"Ramenomy is") && !has(s,"Ramenomy means"),"ramenomy never defined");
   require(!has(s,"transfer and consumption"),"no wiki exposition in lines");
  }
 }
 require(perName[0]==10 && perName[1]==4 && perName[2]==4 && perName[3]==4 && perName[4]==2,"name tiers 10/4/4/4/2, Shell Shock plurality under half");
 for(int o=0;o<4;o++) require(perOpinion[o]==6,"opinions 6 each");
 require(ramenomy>=8,"ramenomy felt across speakers");
 // Seal reactions not all gratitude: some late codas push back.
 int pushback=0;
 for(const auto& e:kAjitamaLore)
  if(has(e.late,"nervous")||has(e.late,"sorry")||has(e.late,"cost")||has(e.late,"endure")||has(e.late,"alarming")||has(e.late,"scares")||has(e.late,"crack")) ++pushback;
 require(pushback>=4,"late codas not all gratitude");
 // Geno titled at both counters.
 require(has(bossShopSpec(BossId::GoldenChicken).chefName,"Tenka Manmen no Hasha"),"golden counter geno title");
 require(has(bossShopSpec(BossId::SusanoChicken).chefName,"Tenka Manmen no Hasha"),"susano counter geno title");
 // Corrupt name tier fabricates nothing.
 require(std::string(ajitamaEventNameText(static_cast<AjitamaEventName>(99))).empty(),"corrupt name tier empty");
 require(std::string(ajitamaEventNameText(static_cast<AjitamaEventName>(-1))).empty(),"negative name tier empty");
 require(std::string(ajitamaEventNameText(AjitamaEventName::ShellShock))=="Shell Shock","shell shock still named");
 // Corrupt area fabricates no ZIP; all 12 real areas answer.
 require(std::string(districtZipCode(static_cast<AreaId>(99))).empty(),"corrupt area no zip");
 require(std::string(districtZipCode(static_cast<AreaId>(-3))).empty(),"negative area no zip");
 for(int a=0;a<12;a++) require(std::string(districtZipCode(static_cast<AreaId>(a))).size()==5,"real area zip");
 // RTWORCESTER canonical + consistent only.
 Wave3LoreState st;
 require(loadWave3Lore(record("7 3"),st) && st.foundMask==7 && st.totalExamined==3,"canonical load");
 Wave3LoreState keep; keep.foundMask=5; keep.totalExamined=9;
 require(!loadWave3Lore(record("007 3"),keep) && keep.foundMask==5 && keep.totalExamined==9,"leading zero refused, untouched");
 require(!loadWave3Lore(record("+7 3"),keep),"plus sign refused");
 require(!loadWave3Lore(record("7 03"),keep),"leading zero total refused");
 std::string v01="RTWORCESTER 01 "+std::to_string(mealHash("7 3"))+"\n7 3";
 require(!loadWave3Lore(v01,keep),"version 01 refused");
 require(!loadWave3Lore(record("255 0"),keep),"all found zero examined refused");
 require(!loadWave3Lore(record("255 7"),keep),"total below found refused");
 require(loadWave3Lore(record("255 8"),st) && st.allFound(),"all found eight examined loads");
 require(loadWave3Lore(record("0 0"),st),"fresh record loads");
 // examine repairs corrupt totals into saveable range.
 PartyView party{};
 Wave3LoreState neg; neg.totalExamined=-50;
 require(!neg.examine(0,party).empty() && neg.totalExamined==1,"negative total repaired");
 Wave3LoreState back;
 require(loadWave3Lore(saveWave3Lore(neg),back) && back.totalExamined==1,"repaired state roundtrips");
 Wave3LoreState huge; huge.totalExamined=200000;
 huge.examine(0,party);
 require(huge.totalExamined==100000,"huge total saturates");
 require(neg.examine(-1,party).empty() && neg.examine(99,party).empty(),"corrupt plaque index empty");
 require(neg.nearestPlaque(AreaId::ShrewsburyStreet,NAN,NAN)==-1,"nan position no plaque");
 // Lore line tiers by seals, empty pre-loss.
 require(ajitamaLoreLine(AjitamaSpeakerKind::Roster,0,false,14,true).empty(),"pre-loss silent");
 require(has(ajitamaLoreLine(AjitamaSpeakerKind::Roster,0,true,0),"Shell Shock"),"post-loss line");
 require(has(ajitamaLoreLine(AjitamaSpeakerKind::Roster,0,true,7),"breathing again"),"late coda at 7");
 require(has(ajitamaLoreLine(AjitamaSpeakerKind::Roster,0,true,14,true),"count eggs once"),"settled coda");
 require(ajitamaLoreLine(static_cast<AjitamaSpeakerKind>(99),0,true,7).empty(),"corrupt kind silent");
 std::cout<<"lore_depth5 "<<checks<<" checks pass\n";
 return 0;
}
