// Cooking depth pass 3 (2026-12-10): head authority, refused-open
// entry flags, milestone XP single claim, corrupt option bounds.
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
 lo[0].ownedIngredients=(1u<<0)|(1u<<1)|(1u<<3)|(1u<<10)|(1u<<22)|(1u<<23); // shoyu, shio, mayu, nori, chintan, paitan
 return lo;
}
int main() {
 // Grid denominator re-pinned: 6 broths x 3 tares x 4 noodles x 3 textures.
 int cells=0;
 const char* tares[3]={"shoyu_tare","shio_tare","miso_tare"};
 const char* noodles[4]={"thin_alkaline_noodles","thick_wavy_noodles","high_hydration_noodles","firm_low_hydration_noodles"};
 for(int b=0;b<kCookingBrothCount;b++) for(const char* tare:tares) for(const char* noodle:noodles) for(int target=0;target<3;target++) {
  const auto e=evaluateBowl(kCookingBrothIds[b],noodle,target,tare,true,true,0,100,100);
  require(e.overall>=60 && e.overall<=95,"every grid cell cooks a bounded bowl");
  cells++;
 }
 require(cells==216,"grid denominator 6x3x4x3=216");
 // Head authority: a non-head scroll on the head's confirm tick cannot
 // change the choice being confirmed (only the head moves the cursor).
 {
  Cooking c; c.openCooking(party(),3,0);
  require(c.open && c.brothOptions.size()==2,"two broths offered");
  c.step(idle(3),3);
  auto in=idle(3); in[1].z=1.f; in[0].interact=true;
  c.step(in,3);
  require(c.stage==CookingStage::Noodles && c.chosenBroth==22,"non-head scroll cannot change the confirmed broth");
 }
 // Refused open clears entry/serve flags the caller set before opening,
 // so a later plain bowl cannot inherit a competition entry.
 {
  std::array<PlayerLoadout,12> lo{}; lo[0].ownedIngredients=(1u<<10); // nori only, no tare
  Cooking c; c.festivalEntry=true; c.competitionEntry=true; c.restaurantEntry=true; c.lateNightEntry=true;
  c.serveOffered=true; c.orderHint="stale";
  c.openCooking(lo,1,0);
  require(!c.open,"no tare owned refuses to open");
  require(!c.festivalEntry && !c.competitionEntry && !c.restaurantEntry && !c.lateNightEntry,"refused open clears entry flags");
  require(!c.serveOffered && c.orderHint.empty(),"refused open clears serve offer and hint");
 }
 // Milestone XP claimed once, at the actual buffed amount, in complete mode.
 {
  Session s; s.completeGameMode=true;
  s.cooking.open=true; s.cooking.stage=CookingStage::Done;
  s.cooking.completedBroth=22; s.cooking.evaluation.overall=90;
  s.activeShopBuff=ShopBuffKind::BonusXp; s.activeShopBuffTicks=600;
  s.grantCookingRewards(1);
  require(s.levels[0].xp==30,"buffed first-bowl grant banks 30 XP");
  require(has(s.cooking.grantNote,"+30 XP"),"actual XP announced");
  require(!has(s.cooking.grantNote,"+25 XP"),"milestone does not re-claim the nominal 25 XP");
  require(has(s.cooking.grantNote,"Tickets"),"milestone tickets still announced");
 }
 // A non-milestone first cook names the next kitchen unlock.
 {
  auto cook=[](Session& s,const char* id) {
   s.cooking.open=true; s.cooking.stage=CookingStage::Done;
   s.cooking.completedBroth=ingredientIndex(id); s.cooking.evaluation.overall=90;
   s.grantCookingRewards(1);
  };
  {
   Session s; s.completeGameMode=true;
   cook(s,"chintan_broth");
   require(has(s.cooking.grantNote,"One more new broth unlocks Paitan Broth for the Bowl Builder."),"first new broth names the Paitan unlock");
   require(!has(s.cooking.grantNote,": try"),"no broth to suggest when none is owned");
   require(has(s.ambientText,"One more new broth unlocks Paitan Broth"),"the banner carries it too");
  }
  {
   Session s; s.completeGameMode=true; grantIngredient(s.loadouts[0],"tonkotsu_broth");
   cook(s,"chintan_broth");
   require(has(s.cooking.grantNote,"for the Bowl Builder: try Tonkotsu Broth."),"an owned, uncooked broth is suggested");
   cook(s,"tonkotsu_broth");
   require(has(s.cooking.grantNote,"KITCHEN MILESTONE: Unlocked Paitan Broth"),"the second new broth is the milestone");
   require(!has(s.cooking.grantNote,"One more new broth"),"the milestone shows no next-unlock line");
   grantIngredient(s.loadouts[0],"vegetable_broth");
   cook(s,"vegetable_broth");
   require(has(s.cooking.grantNote,"One more new broth unlocks Chicken Broth for the Bowl Builder: try Paitan Broth."),"third new broth names the Chicken unlock and the Paitan just granted");
   cook(s,"paitan_broth");
   require(has(s.cooking.grantNote,"KITCHEN MILESTONE: Unlocked Chicken Broth"),"the fourth new broth is the milestone");
   grantIngredient(s.loadouts[0],"pressure_broth");
   cook(s,"pressure_broth");
   require(!has(s.cooking.grantNote,"One more new broth"),"nothing past the last kitchen milestone");
  }
  {
   Session s; s.completeGameMode=true; grantIngredient(s.loadouts[0],"paitan_broth");
   cook(s,"chintan_broth");
   require(!has(s.cooking.grantNote,"One more new broth"),"no promise of a broth the party already owns");
  }
  {
   Session s;
   cook(s,"chintan_broth");
   require(!has(s.cooking.grantNote,"One more new broth"),"outside the campaign no milestone is promised");
  }
 }
 // Corrupt option indices render and finish fail-safe, never out of range.
 {
  Cooking c; c.openCooking(party(),1,0);
  c.brothOptions={22,999}; c.cursor=1;
  require(has(cookingText(c,1),"Unknown"),"corrupt broth option renders as unknown");
  c.stage=CookingStage::Tare; c.tareOptions={999}; c.cursor=0;
  require(has(cookingText(c,1),"Unknown"),"corrupt tare option renders as unknown");
  c.chosenBroth=22; c.chosenNoodle=16; c.chosenTare=0;
  c.oilOptions={999}; c.oilCursor=0; c.toppingOptions={999}; c.cursor=0;
  c.finishBowl();
  require(c.chosenOil==-1 && c.chosenTopping==-1,"invalid oil/topping finish as none");
  require(c.evaluation.composition==60,"invalid oil/topping earn no composition credit");
 }
 // Negative noodle cursor wraps to a real noodle, never kombu (15).
 {
  Cooking c; c.openCooking(party(),1,0);
  c.stage=CookingStage::Noodles; c.chosenBroth=22; c.cursor=-1; c.step(idle(1),1);
  auto in=idle(1); in[0].interact=true; c.step(in,1);
  require(c.chosenNoodle>=16 && c.chosenNoodle<=19,"negative cursor wraps into the noodle range");
 }
 std::cout<<"cooking_depth3 "<<checks<<" checks passed\n";
 return 0;
}
