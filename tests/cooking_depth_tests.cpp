// Cooking depth pass (autonomous run 2026-12-09): cooking as a system a
// player understands. Dead-choice measurement over the evaluation grid,
// effect legibility before commitment at every stage, milestone stated
// before the bowl is cooked, owned topping actually offered, mastery
// tier progress and bonus stated in the Bowl Builder, hunger buff
// effect stated where the player eats.
#include <iostream>
#include <string>
#include "../gameplay/cooking.h"
#include "../gameplay/restaurant.h"
#include "../gameplay/bowl_builder.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
using namespace ramen;
int main() {
 // --- Dead-choice measurement: the evaluation grid, pinned ---
 // 6 broths x 3 tares: exactly two harmonious pairings per broth, and
 // every broth reaches the same perfect-cook ceiling, so no broth is a
 // dead choice and none dominates.
 const char* tares[3]={"shoyu_tare","shio_tare","miso_tare"};
 int ceiling=-1;
 for(int b=0;b<kCookingBrothCount;b++) {
  int harmonious=0;
  for(const char* tare:tares) {
   const auto e=evaluateBowl(kCookingBrothIds[b],"thin_alkaline_noodles",0,tare,true,true,0,100,100);
   if(cookingHarmonious(kCookingBrothIds[b],tare)) { harmonious++; require(e.balance==85,"harmonious pairing scores balance 85"); }
   else require(e.balance==70,"non-harmonious pairing still cooks: balance 70, not zero");
   if(cookingHarmonious(kCookingBrothIds[b],tare)) {
    if(ceiling<0) ceiling=e.overall;
    require(e.overall==ceiling,"every broth reaches the same perfect-cook ceiling");
   }
  }
  require(harmonious==2,"each broth pairs harmoniously with exactly two tares");
 }
 require(ceiling>=90,"the perfect-cook ceiling is Exceptional");
 // Noodle texture: ideal 90, one step off 75, two steps off 60. The
 // choice matters and is now stated in the modal (below).
 const char* noodles[4]={"thin_alkaline_noodles","thick_wavy_noodles","high_hydration_noodles","firm_low_hydration_noodles"};
 for(const char* noodle:noodles) {
  const int ideal=cookingNoodleIdeal(noodle);
  for(int target=0;target<3;target++) {
   const auto e=evaluateBowl("chintan_broth",noodle,target,"shio_tare",true,true,0,100,100);
   const int want=target==ideal?90:(std::abs(target-ideal)==1?75:60);
   require(e.texture==want,"texture score follows distance from the noodle's ideal");
  }
 }
 // Composition: none 60, oil 70, topping 75, both 100. "None" is a
 // plainer bowl, never a hidden trap; the modal states it (below).
 require(evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"shio_tare",false,false,0,100,100).composition==60,"no oil, no topping: composition 60");
 require(evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"shio_tare",true,false,0,100,100).composition==70,"oil only: composition 70");
 require(evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"shio_tare",false,true,0,100,100).composition==75,"topping only: composition 75");
 require(evaluateBowl("chintan_broth","thin_alkaline_noodles",0,"shio_tare",true,true,0,100,100).composition==100,"oil and topping: composition 100");

 // --- Modal legibility before commitment ---
 std::array<PlayerLoadout,12> loadouts{};
 loadouts[0].ownedIngredients=(1u<<0)|(1u<<10)|(1u<<22)|(1u<<28); // shoyu, nori, chintan, emperor chashu
 Cooking c;
 c.openCooking(loadouts,1,0);
 require(c.open,"cooking opens with an owned broth and tare");
 // The emperor's cut is a culinary trophy; owning it must offer it.
 bool emperorOffered=false;
 for(int t:c.toppingOptions) if(t==28) emperorOffered=true;
 require(emperorOffered,"owned Emperor Chashu is offered as a topping");
 // Broth stage states the first-bowl milestone before commitment.
 std::string text=cookingText(c,1);
 require(has(text,"first bowl +25 XP"),"broth stage states the first-bowl XP milestone");
 c.firstCookedMask=1; // chintan already cooked
 text=cookingText(c,1);
 require(!has(text,"first bowl +25 XP"),"cooked broth no longer advertises the milestone");
 c.firstCookedMask=0;
 // Noodle stage states each noodle's ideal texture.
 c.stage=CookingStage::Noodles;
 text=cookingText(c,1);
 require(has(text,"Thin Alkaline Noodles | cooks best Firm"),"thin noodles state their ideal texture");
 require(has(text,"Thick Wavy Noodles | cooks best Soft"),"thick noodles state their ideal texture");
 require(has(text,"High-Hydration Noodles | cooks best Standard"),"high-hydration noodles state their ideal texture");
 require(has(text,"Firm Low-Hydration Noodles | cooks best Firm"),"firm noodles state their ideal texture");
 // Tare stage states the cook's harmonious pairing for the chosen broth.
 c.stage=CookingStage::Tare; c.chosenBroth=22; // chintan
 text=cookingText(c,1);
 require(has(text,"pairs best with Shio Tare or Shoyu Tare"),"tare stage states the harmonious pairing");
 require(has(text,"still cooks"),"tare stage states a non-harmonious tare still cooks");
 // Assembly states the composition rule.
 c.stage=CookingStage::Assembly;
 text=cookingText(c,1);
 require(has(text,"Composition"),"assembly stage names Composition");
 require(has(text,"oil and a topping"),"assembly stage states oil plus topping raise Composition");
 // Cancel safety from a mid stage: dodge closes, grants nothing.
 const int bowlsBefore=c.bowlsCooked;
 std::array<Input,12> in{}; in[0].connected=true; in[0].dodge=true;
 require(c.step(in,1)==CookingOutcome::Closed,"dodge closes the cooking modal");
 require(c.bowlsCooked==bowlsBefore,"abandoned bowl grants nothing");

 // --- Mastery legibility: bonus text for every technique and tier ---
 for(int t=0;t<13;t++) {
  const char* id=kTechniques[static_cast<std::size_t>(t)].id;
  require(!masteryBonusText(id,4).empty(),"every technique states its Master bonus");
  require(has(masteryBonusText(id,0),"no mastery bonus yet"),"Apprentice states no bonus yet");
 }
 require(has(masteryBonusText("tare_reduction",2),"+10%"),"tare reduction Skilled bonus is +10%");
 require(has(masteryBonusText("kaedama",1),"Skilled"),"kaedama states its first bonus lands at Skilled");
 require(has(masteryBonusText("kaedama",4),"+2"),"kaedama Master bonus is +2 eggs");
 require(has(masteryBonusText("blanch_and_shock",2),"poison immunity"),"blanch and shock states poison immunity");
 // Bowl Builder technique line: tier, XP progress, and bonus together.
 {
  BowlBuilder b; b.open=true; b.section[0]=2; b.cursor[0]=0;
  std::array<CharacterLevel,12> levels{}; levels[0].level=10;
  std::array<PlayerLoadout,12> party{};
  party[0].ownedTechniques=(1u<<1); // tare_reduction
  std::array<TechniqueMastery,12> mastery{};
  mastery[0].xp[1]=30; // Skilled, next tier at 70
  const std::string builder=bowlBuilderText(b,levels,party,1,&mastery);
  require(has(builder,"Mastery Skilled"),"builder states the mastery tier");
  require(has(builder,"30/70"),"builder states mastery XP progress to the next tier");
  require(has(builder,"+10%"),"builder states the current mastery bonus");
 }

 // --- Hunger buff legibility where the player eats ---
 {
  Diner d; d.missTray[0]=1; d.fullness=40; // Miss eat rows read missTray (46c833ce)
  const std::string label=actionLabel(d,kFoodCount); // eat menu item 0
  require(has(label,"fullness"),"eat action states the fullness it grants");
  d.last=MealResult::Ate; d.lastItem=0; d.fullness=70; // SATISFIED
  const std::string result=resultText(d);
  require(has(result,"SATISFIED"),"eat result names the hunger tier");
  require(has(result,"14 eggs"),"eat result states the fight-start egg count");
  d.fullness=10; // STARVING
  const std::string starving=resultText(d);
  require(has(starving,"STARVING") && has(starving,"9 eggs"),"starving eat result states its fight start");
 }
 std::cout<<"cooking_depth "<<checks<<" checks passed\n";
 return 0;
}
