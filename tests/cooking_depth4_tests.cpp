// Cooking depth pass 4 (2026-12-10): joiner edges, corrupt modal
// state fail-closed, grant actuals (presence-0, non-broth, corrupt
// counters), RTCOOK canonicality/consistency. Grid 216 re-pinned;
// calibrated/precision tares stay recorded dead (never offered).
#include <climits>
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
static std::array<PlayerLoadout,12> party() {
 std::array<PlayerLoadout,12> lo{};
 lo[0].ownedIngredients=(1u<<0)|(1u<<1)|(1u<<3)|(1u<<10)|(1u<<22)|(1u<<23);
 return lo;
}
int main() {
 int cells=0;
 const char* tares[3]={"shoyu_tare","shio_tare","miso_tare"};
 const char* noodles[4]={"thin_alkaline_noodles","thick_wavy_noodles","high_hydration_noodles","firm_low_hydration_noodles"};
 for(int b=0;b<kCookingBrothCount;b++) for(const char* tare:tares) for(const char* noodle:noodles) for(int target=0;target<3;target++) {
  const auto e=evaluateBowl(kCookingBrothIds[b],noodle,target,tare,true,true,0,100,100);
  require(e.overall>=60 && e.overall<=95,"every grid cell cooks a bounded bowl");
  cells++;
 }
 require(cells==216,"grid denominator 6x3x4x3=216");
 // Dead options stay dead: calibrated/precision tares owned, never offered.
 {
  auto lo=party();
  lo[0].ownedIngredients|=(1u<<ingredientIndex("calibrated_tare"))|(1u<<ingredientIndex("precision_tare_blueprint"));
  Cooking c; c.openCooking(lo,1,0);
  require(c.tareOptions.size()==2,"calibrated/precision tares are not offered");
 }
 // Joiner holding Dodge does not abandon the bowl on the first tick;
 // release-then-press still leaves.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.step(idle(1),1);
  auto in=idle(3); in[1].dodge=true;
  require(c.step(in,3)==CookingOutcome::None && c.open,"joiner holding dodge does not close the modal");
  require(c.step(idle(3),3)==CookingOutcome::None,"joiner dodge release is quiet");
  in=idle(3); in[1].dodge=true;
  require(c.step(in,3)==CookingOutcome::Closed,"fresh dodge press still leaves");
 }
 // Joiner becomes head (head left) holding Confirm: no advance on the
 // first tick; idle joiner's next press is not eaten.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.step(idle(1),1);
  auto in=idle(2); in[1].interact=true;
  c.step(in,2);
  require(c.headCook==1 && c.stage==CookingStage::Broth,"joiner head holding confirm does not advance");
  c.step(idle(2),2);
  in=idle(2); in[1].interact=true; c.step(in,2);
  require(c.stage==CookingStage::Noodles,"release-then-press advances");
 }
 // Cancel-gated hold manufactures no edge when cancel releases.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.step(idle(1),1);
  auto in=idle(1); in[0].interact=true; in[0].cancel=true; c.step(in,1);
  in=idle(1); in[0].interact=true; c.step(in,1);
  require(c.stage==CookingStage::Broth,"confirm held through cancel does not advance on release of cancel");
 }
 // Corrupt oil option renders Unknown, never out of range.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.stage=CookingStage::Tare; c.chosenBroth=22; c.oilOptions={-1,999}; c.oilCursor=1;
  require(has(cookingText(c,1),"Oil: Unknown"),"corrupt oil renders unknown");
 }
 // Corrupt stage fails closed in text and step.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.stage=static_cast<CookingStage>(99);
  require(cookingText(c,1).empty(),"corrupt stage renders nothing");
  require(c.step(idle(1),1)==CookingOutcome::Closed && !c.open,"corrupt stage closes instead of softlocking");
 }
 // Corrupt cursors/texture normalize on nav, no overflow.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.stage=CookingStage::Noodles; c.cursor=INT_MAX; c.textureTarget=INT_MAX;
  c.step(idle(1),1);
  auto in=idle(1); in[0].z=1.f; in[0].x=1.f; c.step(in,1);
  require(c.cursor>=0 && c.cursor<4,"corrupt cursor normalizes on nav");
  require(c.textureTarget>=0 && c.textureTarget<=2,"corrupt texture normalizes on nav");
 }
 // Corrupt evaluation inputs clamp.
 {
  const auto e=evaluateBowl("chintan_broth","thin_alkaline_noodles",INT_MIN,"shio_tare",false,false,INT_MIN,INT_MAX,1);
  require(e.texture>=50 && e.texture<=90,"corrupt texture target clamps");
  require(e.temperature==100,"negative peak scorch clamps to a clean pot");
  require(e.technique==100,"technique ratio clamps");
 }
 // Corrupt heat state cannot overflow.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.stage=CookingStage::Heat; c.chosenBroth=22; c.temperature=INT_MAX; c.doneness=INT_MAX; c.scorch=INT_MAX; c.heatParity=-7;
  c.heatTick(true);
  require(c.temperature<=100,"corrupt temperature clamps");
 }
 // Wrong-category choices earn no bowl: broth as topping, tare as noodle.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.chosenBroth=22; c.chosenNoodle=16; c.chosenTare=0;
  c.oilOptions={22}; c.oilCursor=0; c.toppingOptions={22}; c.cursor=0;
  c.finishBowl();
  require(c.chosenOil==-1 && c.chosenTopping==-1,"wrong-category oil/topping finish as none");
  Cooking d; d.openCooking(party(),1,0);
  d.chosenBroth=10; d.chosenNoodle=0; d.chosenTare=22; d.finishBowl();
  require(d.evaluation.overall==0,"non-broth/noodle/tare choices score nothing");
 }
 // Presence-0 grant consumes nothing.
 {
  Session s; s.cooking.completedBroth=22; s.cooking.evaluation.overall=90;
  s.grantCookingRewards(0);
  require(s.cooking.firstCookedMask==0 && s.cooking.bowlsCooked==0 && !s.cooking.firstBowlDone,"presence-0 grant consumes no milestone");
 }
 // Non-broth completion grants nothing; corrupt counters repair.
 {
  Session s; s.cooking.completedBroth=10; s.cooking.evaluation.overall=90;
  s.grantCookingRewards(1);
  require(s.cooking.bowlsCooked==0,"non-broth completion counts no bowl");
  Session t; t.cooking.completedBroth=22; t.cooking.evaluation.overall=999;
  t.cooking.bowlsCooked=-5; t.cooking.bestScore=999; t.cooking.firstCookedMask=-64;
  t.grantCookingRewards(1);
  require(t.cooking.bowlsCooked==1,"corrupt bowl count repairs before counting");
  require(t.cooking.bestScore<=100,"corrupt best score clamps");
  require(t.cooking.firstCookedMask>=0 && t.cooking.firstCookedMask<64,"corrupt mask repairs into range");
  require(validCooking(t.cooking),"grant leaves a valid record");
 }
 // RTCOOK canonicality and consistency.
 {
  Cooking c; c.firstBowlDone=true; c.firstCookedMask=5; c.bowlsCooked=3; c.bestScore=91;
  Cooking out;
  const std::string payload="01 5 3 91";
  require(!loadCooking("RTCOOK 1 "+std::to_string(mealHash(payload))+"\n"+payload,out),"leading-zero payload refused");
  const std::string inconsistent="0 5 0 -1";
  require(!loadCooking("RTCOOK 1 "+std::to_string(mealHash(inconsistent))+"\n"+inconsistent,out),"mask without a bowl refused");
  require(loadCooking(saveCooking(c),out) && out.bowlsCooked==3,"canonical record still loads");
  Cooking fresh; require(loadCooking(saveCooking(fresh),out),"fresh record loads");
 }
 std::cout<<"cooking_depth4 "<<checks<<" checks passed\n";
 return 0;
}
