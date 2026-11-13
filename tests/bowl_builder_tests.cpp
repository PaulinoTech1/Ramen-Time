#include "gameplay/session.h"
#include "gameplay/bowl_builder.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"bowl_builder assertion failed: "<<what<<'\n'; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
void tick(Session& s,const Inputs& in,unsigned presence=15) { s.arena.setPresence(presence); s.step(in,presence); }
void press(Session& s,int p,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(p)].interact=true; tick(s,in,presence); tick(s,idle(),presence); }
void navZ(Session& s,int p,float z,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(p)].z=z; tick(s,in,presence); tick(s,idle(),presence); }
void navX(Session& s,int p,float x,unsigned presence=15) { auto in=idle(); in[static_cast<std::size_t>(p)].x=x; tick(s,in,presence); tick(s,idle(),presence); }
// A Session at the ramen counter after a defeat, with the narrative closed
// (the progression_tests defeat-to-counter setup).

void acknowledgeGeno(ramen::Session& s,unsigned mask=15) {
 if(!s.genoScene.active)return;std::array<ramen::Input,12> input{};for(auto& p:input)p.connected=true;
 for(int t=0;t<390;t++)s.step(input,mask);input[0].interact=true;s.step(input,mask);input[0].interact=false;s.step(input,mask);
}
Session atCounter() {
 Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(1); s.arena.players[0].health=0; tick(s,idle(),1);
 require(s.progress.result==RunResult::Defeat,"defeat to reach the counter");
 acknowledgeGeno(s,1);require(s.openCounter(),"counter opens after the defeat cutscene");
 s.story.close();
 return s;
}
bool ownsBowl(const Session& s,int p,const char* id) { const int i=bowlIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedBowls&(1u<<static_cast<unsigned>(i)))!=0; }
bool ownsIngredient(const Session& s,int p,const char* id) { const int i=ingredientIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedIngredients&(1u<<static_cast<unsigned>(i)))!=0; }
bool ownsTechnique(const Session& s,int p,const char* id) { const int i=techniqueIndex(id); return i>=0 && (s.loadouts[static_cast<std::size_t>(p)].ownedTechniques&(1u<<static_cast<unsigned>(i)))!=0; }
}
int main() {
 // Accepted edits must signal Java's revision-triggered save immediately.
 {
  Session s=atCounter();
  require(s.openBowlBuilder(),"builder opens for autosave regression");
  tick(s,idle(),1);
  const int initial=s.progress.revision;
  navX(s,0,1.f,1); // ingredients
  require(s.progress.revision==initial,"navigation does not request a save");
  auto held=idle(); held[0].interact=true;
  tick(s,held,1); // unequip the starting Shoyu Tare
  require(s.progress.revision==initial+1,"loadout edit signals autosave before closing");
  const auto savedLoadouts=saveLoadouts(s.loadouts);
  tick(s,held,1);
  require(s.progress.revision==initial+1,"held confirm does not cause recurring saves");
  tick(s,idle(),1);
  navX(s,0,1.f,1); navX(s,0,1.f,1); // attributes
  press(s,0,1);
  require(s.progress.revision==initial+1,"rejected attribute spend does not request a save");
  s.levels[0].level=2;
  press(s,0,1);
  require(s.progress.revision==initial+2,"attribute edit signals autosave before closing");
  Session restored;
  require(loadLevels(saveLevels(s.levels),restored.levels),"edited level record restores");
  require(loadLoadouts(savedLoadouts,restored.levels,restored.loadouts),"edited loadout record restores");
  require(restored.levels[0].attributes[0]==1 && restored.levels[1].attributes[0]==0,"allocated point restores independently per player");
  require(restored.loadouts[0].ingredients[0]==-1,"unequipped ingredient remains unequipped after restore");
 }
 // --- The builder only opens from the counter, and is exclusive with the shop ---
 {
  Session fresh;
  require(!fresh.openBowlBuilder(),"no Bowl Builder on a fresh Session (counter closed)");
  Session s=atCounter();
  require(s.openBowlBuilder(),"Bowl Builder opens from the counter");
  tick(s,idle(),1); // release the anti-mash held flags after opening
  require(s.builder.open,"builder open flag set");
  require(!s.openSoy(),"soy shop cannot open while the builder is open");
  require(s.openBowlBuilder(),"second openBowlBuilder call closes the builder and returns true");
  require(!s.builder.open,"builder is closed after the toggle");
  require(s.openBowlBuilder(),"builder reopens");
  tick(s,idle(),1);
  // The builder consumes the frame: stepping with interact does not touch the meal.
  auto in=idle(); in[0].interact=true; tick(s,in,1); tick(s,idle(),1);
  require(s.builder.open && s.meal.counterOpen,"builder stays open and the counter is untouched while it runs");
  // Dodge closes it and re-applies the build.
  in=idle(); in[0].dodge=true; tick(s,in,1); tick(s,idle(),1);
  require(!s.builder.open,"dodge closes the builder");
 }
 // --- Bowl equip: grant Forged Iron, navigate the bowl list, confirm ---
 {
  Session s=atCounter();
  grantBowl(s.loadouts[0],"forged_iron");
  require(s.openBowlBuilder(),"builder opens");
  tick(s,idle(),1);
  // Bowl section (0) lists the owned bowls in catalog order: Ordinary, Forged Iron.
  require(ownedBowlList(s.loadouts[0]).size()==2,"two bowls owned");
  navZ(s,0,1.f,1); // down to Forged Iron
  press(s,0,1);
  require(s.loadouts[0].bowl==bowlIndex("forged_iron"),"confirm equips the Forged Iron Bowl");
  s.applyBuilds();
  require(s.arena.build[0].bossDamagePercent==90,"Forged Iron build takes 10% less boss damage");
  const auto text=bowlBuilderText(s.builder,s.levels,s.loadouts,1);
  require(text.find("BOWL BUILDER")!=std::string::npos && text.find("Forged Iron")!=std::string::npos,"builder text names the modal and the equipped bowl");
  require(text.find("HP")!=std::string::npos && text.find("Egg")!=std::string::npos,"builder text shows the build summary");
 }
 // --- Section switching: left/right moves between Bowl, Ingredients, Techniques ---
 {
  Session s=atCounter();
  require(s.openBowlBuilder(),"builder opens");
  tick(s,idle(),1);
  require(s.builder.section[0]==0,"starts on the Bowl section");
  navX(s,0,1.f,1);
  require(s.builder.section[0]==1,"right moves to Ingredients");
  navX(s,0,1.f,1);
  require(s.builder.section[0]==2,"right moves to Techniques");
  navX(s,0,-1.f,1);
  require(s.builder.section[0]==1,"left moves back to Ingredients");
  navX(s,0,-1.f,1); navX(s,0,-1.f,1);
  require(s.builder.section[0]==3,"section wraps from Bowl left to Attributes");
 }
 // --- Ingredient toggle, slot limit, and capacity limit ---
 {
  Session s=atCounter();
  grantIngredient(s.loadouts[0],"miso_tare");
  grantIngredient(s.loadouts[0],"kombu");
  grantIngredient(s.loadouts[0],"double_soup");
  require(s.openBowlBuilder(),"builder opens");
  tick(s,idle(),1);
  navX(s,0,1.f,1); // Ingredients section
  // Owned ingredients in catalog order: Shoyu Tare, Shio Tare (tasted on the
  // first counter visit), Miso Tare, Nori, Kombu, Double Soup.
  require(ownedIngredientList(s.loadouts[0]).size()==6,"six ingredients owned");
  // Cursor 0 is Shoyu Tare (equipped). Confirm unequips it.
  press(s,0,1);
  require(s.loadouts[0].ingredients[0]==-1 && s.builder.notice[0]==3,"confirm on an equipped ingredient unequips it");
  // Down twice to Miso Tare (cursor 2) and confirm: equips into the free slot 0.
  navZ(s,0,1.f,1); navZ(s,0,1.f,1); press(s,0,1);
  require(s.loadouts[0].ingredients[0]==ingredientIndex("miso_tare") && s.builder.notice[0]==1,"confirm equips Miso Tare into the free slot");
  // Both slots are now full (Miso, Nori). Down twice to Kombu (cursor 4) and confirm: no free slot.
  navZ(s,0,1.f,1); navZ(s,0,1.f,1); press(s,0,1);
  require(s.builder.notice[0]==4,"third ingredient is refused: no free slot (Ordinary Ceramic has 2)");
  require(s.loadouts[0].ingredients[0]==ingredientIndex("miso_tare") && s.loadouts[0].ingredients[1]==ingredientIndex("nori"),"refused equip leaves the loadout unchanged");
  // Up to Nori (cursor 3) and unequip it, then down twice to Double Soup
  // (cursor 5): Miso (2) + Double Soup (3) = 5 > Ordinary Ceramic capacity 3.
  navZ(s,0,-1.f,1); press(s,0,1);
  require(s.loadouts[0].ingredients[1]==-1,"Nori unequipped, one slot free");
  navZ(s,0,1.f,1); navZ(s,0,1.f,1); press(s,0,1);
  require(s.builder.notice[0]==5,"Double Soup is refused: would exceed the bowl's capacity");
  require(s.loadouts[0].ingredients[0]==ingredientIndex("miso_tare") && s.loadouts[0].ingredients[1]==-1,"capacity refusal leaves the loadout unchanged");
 }
 // --- Technique level gate and technique slot limit ---
 {
  Session s=atCounter();
  grantTechnique(s.loadouts[0],"tare_reduction");
  grantTechnique(s.loadouts[0],"broth_emulsification");
  grantTechnique(s.loadouts[0],"chintan_clarification");
  require(s.openBowlBuilder(),"builder opens");
  tick(s,idle(),1);
  navX(s,0,1.f,1); navX(s,0,1.f,1); // Techniques section
  // Owned techniques in catalog order: Mise en Place, Tare Reduction, Broth Emulsification, Chintan Clarification.
  require(ownedTechniqueList(s.loadouts[0]).size()==4,"four techniques owned");
  // Down to Chintan Clarification (cursor 3, minLevel 5) at level 1: refused.
  navZ(s,0,1.f,1); navZ(s,0,1.f,1); navZ(s,0,1.f,1); press(s,0,1);
  require(s.builder.notice[0]==2,"technique below its minLevel is refused at level 1");
  // Up to Tare Reduction (cursor 1, minLevel 1) and confirm: equips (2nd technique slot).
  navZ(s,0,-1.f,1); navZ(s,0,-1.f,1); press(s,0,1);
  require(s.builder.notice[0]==1 && s.loadouts[0].techniques[1]==techniqueIndex("tare_reduction"),"Tare Reduction equips at level 1");
  // Both level-1 technique slots are full. Broth Emulsification (cursor 2) is refused.
  navZ(s,0,1.f,1); press(s,0,1);
  require(s.builder.notice[0]==4,"third technique is refused: no free slot at level 1 (2 slots)");
  // Level up to 13 and the gate opens: minLevel 5 is met and the third
  // technique slot (2 at 1-12, 3 at 13-24) is free.
  s.levels[0].level=13;
  navZ(s,0,1.f,1); press(s,0,1);
  require(s.builder.notice[0]==1 && s.loadouts[0].techniques[2]==techniqueIndex("chintan_clarification"),"Chintan Clarification equips at level 13 (minLevel 5 met, third slot open)");
 }
 // --- Quest rewards: the mapping follows the catalog's unlock strings ---
 {
  Session s;
  s.grantStoryLoadoutRewards(7);
  require(ownsTechnique(s,0,"pressure_extraction") && ownsBowl(s,0,"forged_iron"),"Perfect Pressure grants Pressure Extraction and the Forged Iron Bowl");
  require(ownsTechnique(s,3,"pressure_extraction") && ownsBowl(s,3,"forged_iron"),"quest rewards go to all four players");
  s.grantStoryLoadoutRewards(8);
  require(ownsBowl(s,0,"artisan") && ownsIngredient(s,0,"black_garlic_mayu"),"Restaurant Owner grants the Artisan Bowl and Black Garlic Mayu");
  s.grantStoryLoadoutRewards(9);
  require(ownsIngredient(s,0,"kombu"),"Lab Researcher grants Kombu");
  s.grantStoryLoadoutRewards(15);
  require(ownsIngredient(s,0,"chashu"),"Struggling Restaurant grants Chashu");
  s.grantStoryLoadoutRewards(11);
  require(ownsIngredient(s,0,"chili_oil"),"Activists grant Chili Oil");
  s.grantStoryLoadoutRewards(17);
  require(ownsIngredient(s,0,"miso_tare"),"Delivery Riders grant Miso Tare");
  s.grantStoryLoadoutRewards(23);
  require(ownsBowl(s,0,"imperial"),"Last Bowl grants the Imperial Bowl");
  require(!ownsBowl(s,0,"legendary_worcester"),"Legendary bowl is NOT granted by one quest alone");
  for(const auto& def:kStoryQuests) s.quests.stages[static_cast<std::size_t>(def.quest)]=3;
  s.grantStoryLoadoutRewards(23);
  require(ownsBowl(s,0,"legendary_worcester"),"completing all 20 story quests grants the Legendary Worcester Bowl");
 }
 // --- Level-up rewards and the first-win bowl ---
 {
  Session s;
  s.grantLevelRewards(0,5);
  require(ownsTechnique(s,0,"chintan_clarification"),"level 5 learns Chintan Clarification");
  require(!ownsTechnique(s,0,"wok_hei"),"level 5 does not learn the level-10 Wok Hei yet");
  s.grantLevelRewards(0,20);
  require(ownsTechnique(s,0,"double_soup_tech") && ownsIngredient(s,0,"double_soup") && ownsBowl(s,0,"master_chef"),"level 20 grants the Advanced culinary challenge set");
  s.grantLevelRewards(0,50);
  require(ownsTechnique(s,0,"ajitama_equilibrium"),"level 50 learns Ajitama Equilibrium");
  Session win;
  require(!ownsBowl(win,0,"reinforced_street"),"Reinforced Street is not owned before the first win");
  win.awardVictoryXp(1,false);
  require(win.levels[0].level==2 && win.levels[0].bossWins==1,"first win grants 100 XP and levels to 2");
  require(ownsBowl(win,0,"reinforced_street"),"first boss win grants the Reinforced Street Bowl (Early progression)");
  win.awardVictoryXp(1,true);
  require(win.levels[0].xp==50 && win.levels[0].repeatWins==1,"repeat win grants half XP");
 }
 // --- Tasting: one new ingredient per counter visit, in catalog order ---
 {
  Session s=atCounter();
  require(ownsIngredient(s,0,"shio_tare"),"first counter visit tastes Shio Tare");
  s.meal.counterOpen=false; require(s.openCounter(),"counter reopens");
  require(ownsIngredient(s,0,"chicken_fat_oil"),"second counter visit tastes Chicken Fat Oil");
  for(int v=0;v<6;v++) { s.meal.counterOpen=false; require(s.openCounter(),"counter reopens"); }
  require(ownsIngredient(s,0,"wood_ear") && ownsIngredient(s,0,"narutomaki") && ownsIngredient(s,0,"ajitama"),"eight counter visits complete the tasting set");
  s.meal.counterOpen=false; require(s.openCounter(),"counter reopens after the set is complete");
  require(ownedIngredientList(s.loadouts[0]).size()==10,"no ninth tasting ingredient is invented (2 starting + 8 tasting)");
 }
 // --- The builder and the shop stay mutually exclusive in the Session step ---
 {
  Session s=atCounter();
  require(s.openSoy(),"soy shop opens from the counter");
  require(!s.openBowlBuilder(),"builder cannot open while the shop is open");
  s.openSoy(); // closes the shop
  require(s.openBowlBuilder(),"builder opens once the shop is closed");
  tick(s,idle(),1);
  require(!s.openSoy(),"shop cannot open while the builder is open");
 }
 std::cout<<"bowl_builder checks="<<checks<<" PASS\n";
 return 0;
}
