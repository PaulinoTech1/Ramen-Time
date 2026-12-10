// Cooking depth pass 2 (2026-12-10): grid honesty. Non-head serve,
// grade-true cook line, pot restated at assembly, bowl named on Done,
// grants announced on the Done screen, scorch recovery stated as coded,
// selection wrap and finish bounds fail safe.
#include <iostream>
#include <string>
#include "../gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle(unsigned presence) { Inputs in{}; for(unsigned i=0;i<12;i++) in[i].connected=(presence&(1u<<i))!=0; return in; }
int main() {
 // Grid denominator: 6 broths x 3 tares x 4 noodles x 3 textures, every
 // cell cooks a bounded bowl; no cell is a trap or an overflow.
 const char* tares[3]={"shoyu_tare","shio_tare","miso_tare"};
 const char* noodles[4]={"thin_alkaline_noodles","thick_wavy_noodles","high_hydration_noodles","firm_low_hydration_noodles"};
 int cells=0;
 for(int b=0;b<kCookingBrothCount;b++) for(const char* tare:tares) for(const char* noodle:noodles) for(int target=0;target<3;target++) {
  const auto e=evaluateBowl(kCookingBrothIds[b],noodle,target,tare,true,true,0,100,100);
  require(e.overall>=60 && e.overall<=95,"every grid cell cooks a bounded bowl");
  cells++;
 }
 require(cells==216,"grid denominator 6x3x4x3=216");
 // Party loadouts: options are the union across present players only.
 {
  std::array<PlayerLoadout,12> lo{};
  lo[0].ownedIngredients=(1u<<0)|(1u<<10); // shoyu, nori; no broth owned
  lo[1].ownedIngredients=(1u<<1)|(1u<<23)|(1u<<3); // shio, paitan, black garlic mayu
  lo[2].ownedIngredients=(1u<<2)|(1u<<24); // miso, tonkotsu (absent)
  Cooking c; c.openCooking(lo,3,0);
  require(c.open,"cooking opens for the present party");
  bool paitan=false,tonkotsu=false,shio=false,miso=false,oil=false;
  for(int i:c.brothOptions) { paitan|=i==23; tonkotsu|=i==24; }
  for(int i:c.tareOptions) { shio|=i==1; miso|=i==2; }
  for(int i:c.oilOptions) oil|=i==3;
  require(paitan && shio && oil,"present party union offers paitan, shio, and the oil");
  require(!tonkotsu && !miso,"absent player's broth and tare are not offered");
  require(c.houseLesson,"house Chintan lesson offered when nobody present owns it");
 }
 // Non-head confirm cannot serve or close the Done screen; head can.
 {
  std::array<PlayerLoadout,12> lo{}; lo[0].ownedIngredients=(1u<<0)|(1u<<10)|(1u<<22);
  Cooking c; c.openCooking(lo,3,0);
  c.stage=CookingStage::Done; c.serveOffered=true;
  c.step(idle(3),3);
  auto in=idle(3); in[1].interact=true;
  require(c.step(in,3)==CookingOutcome::None && c.open,"non-head confirm does not serve the bowl");
  c.step(idle(3),3);
  in=idle(3); in[0].interact=true;
  require(c.step(in,3)==CookingOutcome::Served,"head cook confirm serves");
 }
 // Assembly restates the pot, oil included; Done names the bowl.
 {
  std::array<PlayerLoadout,12> lo{}; lo[0].ownedIngredients=(1u<<0)|(1u<<3)|(1u<<10)|(1u<<22);
  Cooking c; c.openCooking(lo,1,0);
  c.chosenBroth=22; c.chosenNoodle=16; c.textureTarget=0; c.chosenTare=0; c.oilCursor=1;
  c.stage=CookingStage::Assembly;
  const std::string assembly=cookingText(c,1);
  require(has(assembly,"In the pot: Chintan Broth, Thin Alkaline Noodles (Firm), Shoyu Tare, oil: Black Garlic Mayu"),"assembly restates broth, noodle, texture, tare, and oil");
  c.cursor=1; // nori
  c.finishBowl();
  const std::string done=cookingText(c,1);
  require(has(done,"The bowl: Chintan Broth, Thin Alkaline Noodles (Firm), Shoyu Tare, oil: Black Garlic Mayu, topping: Nori"),"done screen names the finished bowl");
 }
 // Cook line follows the grade; no high praise for a poor bowl.
 {
  std::array<PlayerLoadout,12> lo{}; lo[0].ownedIngredients=(1u<<0)|(1u<<10)|(1u<<22);
  Cooking c; c.openCooking(lo,1,0); c.stage=CookingStage::Done;
  c.evaluation=evaluateBowl("chintan_broth","thin_alkaline_noodles",2,"miso_tare",false,false,90,10,100);
  require(!has(cookingText(c,1),"high praise"),"edible bowl does not read as high praise");
  c.evaluation=evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"shio_tare",true,true,0,100,100);
  require(has(cookingText(c,1),"high praise"),"exceptional bowl keeps the high praise line");
 }
 // Heat text states scorch recovery as coded: below the band only.
 {
  std::array<PlayerLoadout,12> lo{}; lo[0].ownedIngredients=(1u<<0)|(1u<<10)|(1u<<22);
  Cooking c; c.openCooking(lo,1,0); c.stage=CookingStage::Heat; c.chosenBroth=22;
  require(has(cookingText(c,1),"cool below the band to recover scorch"),"heat stage states where scorch recovers");
  c.temperature=90; c.scorch=10; c.heatTick(false);
  require(c.scorch==10,"sitting in the band does not recover scorch, as stated");
 }
 // Selection wrap and finish bounds fail safe, never index out of range.
 {
  std::array<PlayerLoadout,12> lo{}; lo[0].ownedIngredients=(1u<<0)|(1u<<10)|(1u<<22);
  Cooking c; c.openCooking(lo,1,0);
  c.cursor=-1;
  require(c.selectedBroth()>=0 && c.selectedTare()>=0 && c.selectedTopping()>=0,"negative cursor wraps to a real option");
  c.chosenBroth=-1; c.chosenNoodle=16; c.chosenTare=0;
  c.finishBowl();
  require(c.stage==CookingStage::Done && c.evaluation.overall==0,"invalid chosen broth finishes as a zero bowl, no UB");
 }
 // Grants announced on the Done screen, actual XP with the shop buff.
 {
  Session s;
  s.cooking.open=true; s.cooking.stage=CookingStage::Done;
  s.cooking.completedBroth=22; s.cooking.completedWasHouseLesson=true; s.cooking.evaluation.overall=90;
  s.activeShopBuff=ShopBuffKind::BonusXp; s.activeShopBuffTicks=600;
  s.grantCookingRewards(3);
  require(s.levels[0].xp==30,"shop buff raises the first-bowl grant to 30 XP");
  require(has(s.cooking.grantNote,"Chintan Broth learned"),"house lesson grant announced");
  require(has(s.cooking.grantNote,"+30 XP to each present player"),"actual buffed XP announced, not the nominal 25");
  require(has(cookingText(s.cooking,3),"+30 XP"),"grant note renders on the Done screen");
  s.cooking.completedBroth=22; s.cooking.completedWasHouseLesson=false;
  s.grantCookingRewards(3);
  require(s.cooking.grantNote.empty(),"repeat bowl announces no grant it did not pay");
 }
 std::cout<<"cooking_depth2 "<<checks<<" checks passed\n";
 return 0;
}
