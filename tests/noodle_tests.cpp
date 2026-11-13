// Noodle-category ingredient tests: four noodle types (Thin Alkaline,
// Thick Wavy, High-Hydration, Firm Low-Hydration) with distinct gameplay
// roles, four noodle synergies, level-gated ownership, and save
// compatibility. Existing ingredient ids are untouched (append-only), so
// older saves and ownership bitmasks keep working.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0;
static void require(bool ok,const std::string& msg) { if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static CharacterLevel atLevel(int level) { CharacterLevel c; c.level=level; return c; }
static PlayerLoadout withIngs(std::vector<std::string> ids) {
 PlayerLoadout l=startingLoadout();
 for(const auto& id:ids) grantIngredient(l,id.c_str());
 int slot=0;
 for(const auto& id:ids) { l.ingredients[static_cast<std::size_t>(slot++)]=ingredientIndex(id.c_str()); }
 return l;
}
// A loadout on the Reinforced Street bowl (3 slots / 5 capacity), for
// combinations that exceed the starting bowl's 3 capacity.
static PlayerLoadout withIngsBig(std::vector<std::string> ids) {
 PlayerLoadout l=startingLoadout();
 grantBowl(l,"reinforced_street"); l.bowl=bowlIndex("reinforced_street");
 for(const auto& id:ids) grantIngredient(l,id.c_str());
 int slot=0;
 for(const auto& id:ids) { l.ingredients[static_cast<std::size_t>(slot++)]=ingredientIndex(id.c_str()); }
 return l;
}
int main() {
 // --- The four noodles exist, in the Noodle category, append-only ---
 require(kIngredients.size()==29,"the catalog has 29 ingredients (16 + 4 noodles + 2 Technocopia + 5 broth foundations + 1 pressure broth + 1 emperor chashu)");
 require(ingredientIndex("thin_alkaline_noodles")==16,"Thin Alkaline is index 16");
 require(ingredientIndex("thick_wavy_noodles")==17,"Thick Wavy is index 17");
 require(ingredientIndex("high_hydration_noodles")==18,"High-Hydration is index 18");
 require(ingredientIndex("firm_low_hydration_noodles")==19,"Firm Low-Hydration is index 19");
 for(const char* id:{"thin_alkaline_noodles","thick_wavy_noodles","high_hydration_noodles","firm_low_hydration_noodles"}) {
  const auto* d=ingredientById(id);
  require(d && d->category==IngredientCategory::Noodle,std::string("noodle category for ")+id);
 }
 // Existing indices are unchanged (append-only).
 require(ingredientIndex("shoyu_tare")==0 && ingredientIndex("double_soup")==15,"existing ingredient indices are unchanged");
 // --- The two Technocopia research rewards (append-only, indices 20-21) ---
 require(ingredientIndex("calibrated_tare")==20,"Calibrated Tare is index 20");
 require(ingredientIndex("precision_tare_blueprint")==21,"Precision Tare Blueprint is index 21");
 require(ingredientById("calibrated_tare")->category==IngredientCategory::Tare,"Calibrated Tare is a tare");
 require(ingredientById("precision_tare_blueprint")->category==IngredientCategory::Tare,"Precision Tare Blueprint is a tare");
 {
  auto lvl=atLevel(1);
  auto base=computePlayerBuild(lvl,startingLoadout());
  auto cal=computePlayerBuild(lvl,withIngs({"calibrated_tare"}));
  require(cal.eggSpeedPercent==base.eggSpeedPercent+5,"Calibrated Tare adds +5% egg speed");
  auto prec=computePlayerBuild(lvl,withIngs({"precision_tare_blueprint"}));
  require(prec.chargePercent==base.chargePercent+5,"Precision Tare Blueprint adds +5% charge speed");
  require(cal.chargePercent==base.chargePercent && prec.eggSpeedPercent==base.eggSpeedPercent,"each Technocopia reward affects only its own stat");
 }
 require(validIngredients(),"the ingredient catalog validates");
 // --- The four noodle synergies exist and activate ---
 require(kSynergies.size()==19,"the synergy catalog has 19 synergies (15 + 4 noodle)");
 {
  auto s=activeSynergies({"thin_alkaline_noodles","shio_tare"});
  bool has=false; for(const auto& id:s) if(id=="precision_broth") has=true;
  require(has,"Precision Broth activates (Thin Alkaline + Shio Tare)");
  s=activeSynergies({"thick_wavy_noodles","miso_tare"});
  has=false; for(const auto& id:s) if(id=="heavy_miso") has=true;
  require(has,"Heavy Miso activates (Thick Wavy + Miso Tare)");
  s=activeSynergies({"high_hydration_noodles","scallion_oil"});
  has=false; for(const auto& id:s) if(id=="noodle_flow") has=true;
  require(has,"Noodle Flow activates (High-Hydration + Scallion Oil)");
  s=activeSynergies({"firm_low_hydration_noodles","chashu"});
  has=false; for(const auto& id:s) if(id=="iron_texture") has=true;
  require(has,"Iron Texture activates (Firm + Chashu)");
  // A synergy needs ALL required ingredients.
  s=activeSynergies({"thin_alkaline_noodles"});
  has=false; for(const auto& id:s) if(id=="precision_broth") has=true;
  require(!has,"Precision Broth needs both ingredients");
  // Duplicates count once.
  s=activeSynergies({"thin_alkaline_noodles","thin_alkaline_noodles","shio_tare"});
  int count=0; for(const auto& id:s) if(id=="precision_broth") ++count;
  require(count==1,"a duplicate ingredient does not activate a synergy twice");
 }
 // --- Noodle effects in computeBuild ---
 {
  CharacterLevel lvl=atLevel(1);
  // Thin Alkaline: +10% egg speed.
  auto thin=computePlayerBuild(lvl,withIngs({"thin_alkaline_noodles"}));
  auto base=computePlayerBuild(lvl,startingLoadout());
  require(thin.eggSpeedPercent==base.eggSpeedPercent+10,"Thin Alkaline adds +10% egg speed");
  // Thick Wavy: sets the heavyNoodle flag (charged +15% at impact).
  auto thick=computePlayerBuild(lvl,withIngs({"thick_wavy_noodles"}));
  require(thick.heavyNoodle,"Thick Wavy sets the heavyNoodle flag");
  require(!base.heavyNoodle,"the starting loadout has no heavyNoodle flag");
  // High-Hydration: +5% walk speed.
  auto hyd=computePlayerBuild(lvl,withIngs({"high_hydration_noodles"}));
  require(hyd.walkPercent==base.walkPercent+5,"High-Hydration adds +5% walk speed");
  // Firm Low-Hydration: -10% stun duration.
  auto firm=computePlayerBuild(lvl,withIngs({"firm_low_hydration_noodles"}));
  require(firm.stunPercent==base.stunPercent-10,"Firm Low-Hydration cuts 10% stun duration");
  // Precision Broth synergy: +10% more egg speed (thin +10, shio +10, precision +10).
  auto prec=computePlayerBuild(lvl,withIngs({"thin_alkaline_noodles","shio_tare"}));
  require(prec.eggSpeedPercent==base.eggSpeedPercent+30,"Precision Broth adds +10% egg speed on top of the noodle and Shio Tare");
  // Heavy Miso synergy: sets the heavyMiso flag (needs the Reinforced
  // Street bowl: Thick Wavy 2 + Miso Tare 2 = 4 capacity, over the 3 of
  // the starting bowl).
  auto hm=computePlayerBuild(lvl,withIngsBig({"thick_wavy_noodles","miso_tare"}));
  require(hm.heavyMiso,"Heavy Miso sets the heavyMiso flag");
  require(hm.heavyNoodle,"Heavy Miso keeps the noodle flag (both stack)");
  // Noodle Flow synergy: +10% more walk speed (hyd +5, scallion +5, flow +10).
  auto flow=computePlayerBuild(lvl,withIngs({"high_hydration_noodles","scallion_oil"}));
  require(flow.walkPercent==base.walkPercent+20,"Noodle Flow adds +10% walk speed on top of the noodle and Scallion Oil");
  // Iron Texture synergy: -10% more stun duration (firm -10, iron -10).
  auto iron=computePlayerBuild(lvl,withIngsBig({"firm_low_hydration_noodles","chashu"}));
  require(iron.stunPercent==base.stunPercent-20,"Iron Texture cuts 10% more stun duration on top of the noodle");
  require(validBuild(thin) && validBuild(thick) && validBuild(hm),"noodle builds are valid");
 }
 // --- Arena: heavyNoodle and heavyMiso add +15% each to charged eggs ---
 // The noodle bonus is applied at throw time (when the egg's damage is
 // computed), so these tests throw a fully charged egg and read its damage
 // field. Base fully charged egg damage is 30 (10 + 60/3).
 {
  auto throwChargedEgg=[&](const PlayerLoadout& loadout) {
   Arena a{true}; a.setPresence(1); a.targetHealth=600; a.phaseMaxHealth=600;
   a.players[0].connected=true; a.players[0].present=true;
   a.players[0].x=0; a.players[0].z=0; a.players[0].inventory=12;
   a.boss.x=0; a.boss.z=-2; a.boss.height=0;
   CharacterLevel lvl=atLevel(1);
   a.build[0]=computePlayerBuild(lvl,loadout);
   std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
   in[0].charge=true; in[0].aimX=0; in[0].aimZ=-1;
   for(int t=0;t<70;t++) a.step(in);
   in[0].charge=false; in[0].fire=true; in[0].aimX=0; in[0].aimZ=-1;
   a.step(in);
   int dmg=0;
   for(const auto& e:a.eggs) if(e.active) dmg=e.damage;
   return dmg;
  };
  CharacterLevel lvl=atLevel(1);
  require(throwChargedEgg(withIngs({"thick_wavy_noodles"}))==34,"Thick Wavy charged egg deals 34 (30 + 15%)");
  require(throwChargedEgg(withIngsBig({"thick_wavy_noodles","miso_tare"}))==39,"Heavy Miso charged egg deals 39 (30 + 15% + 15%)");
  // An uncharged egg gets no noodle bonus: throw without charging.
  Arena c{true}; c.setPresence(1); c.targetHealth=600; c.phaseMaxHealth=600;
  c.players[0].connected=true; c.players[0].present=true;
  c.players[0].x=0; c.players[0].z=0; c.players[0].inventory=12;
  c.boss.x=0; c.boss.z=-2; c.boss.height=0;
  c.build[0]=computePlayerBuild(lvl,withIngs({"thick_wavy_noodles"}));
  std::array<Input,12> in{}; for(auto& p:in) p.connected=true;
  in[0].fire=true; in[0].aimX=0; in[0].aimZ=-1;
  c.step(in);
  int dmg=0;
  for(const auto& e:c.eggs) if(e.active) dmg=e.damage;
  require(dmg==10,"an uncharged egg deals 10 (no noodle bonus)");
 }
 // --- Level rewards grant noodles at the right levels ---
 {
  Session s;
  s.grantLevelRewards(0,9);
  require(ingredientIndex("thin_alkaline_noodles")>=0 && (s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(ingredientIndex("thin_alkaline_noodles"))))==0,"no noodles before level 10");
  s.grantLevelRewards(0,10);
  require((s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(ingredientIndex("thin_alkaline_noodles"))))!=0,"Thin Alkaline is granted at level 10");
  s.grantLevelRewards(0,15);
  require((s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(ingredientIndex("thick_wavy_noodles"))))!=0,"Thick Wavy is granted at level 15");
  s.grantLevelRewards(0,20);
  require((s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(ingredientIndex("high_hydration_noodles"))))!=0,"High-Hydration is granted at level 20");
  s.grantLevelRewards(0,25);
  require((s.loadouts[0].ownedIngredients&(1u<<static_cast<unsigned>(ingredientIndex("firm_low_hydration_noodles"))))!=0,"Firm Low-Hydration is granted at level 25");
  // Grants are idempotent.
  const unsigned before=s.loadouts[0].ownedIngredients;
  s.grantLevelRewards(0,25);
  require(s.loadouts[0].ownedIngredients==before,"re-granting noodles is a no-op");
 }
 // --- Save compatibility: an old loadout (no noodles) still loads ---
 {
  Session s;
  // An old RTLOADOUT record (written before noodles existed) has no noodle
  // indices; it must still load and validate.
  PlayerLoadout old=startingLoadout();
  const std::string saved=saveLoadouts(std::array<PlayerLoadout,12>{old,startingLoadout(),startingLoadout(),startingLoadout()});
  std::array<PlayerLoadout,12> restored{};
  require(loadLoadouts(saved,s.levels,restored),"an old loadout without noodles still loads");
  require(restored[0].bowl==old.bowl,"the old loadout survives unchanged");
  // A new loadout with noodles roundtrips.
  PlayerLoadout withNoodles=withIngs({"thin_alkaline_noodles","thick_wavy_noodles"});
  const std::string saved2=saveLoadouts(std::array<PlayerLoadout,12>{withNoodles,startingLoadout(),startingLoadout(),startingLoadout()});
  std::array<PlayerLoadout,12> restored2{};
  require(loadLoadouts(saved2,s.levels,restored2),"a loadout with noodles roundtrips");
  require(restored2[0].ingredients[0]==ingredientIndex("thin_alkaline_noodles") && restored2[0].ingredients[1]==ingredientIndex("thick_wavy_noodles"),"noodle indices survive the roundtrip");
 }
 // --- The Bowl Builder lists owned noodles in the Ingredients section ---
 {
  Session s;
  s.loadouts[0]=withIngs({"thin_alkaline_noodles"});
  s.builder.open=true; s.builder.section[0]=1; s.builder.cursor[0]=0;
  const auto list=s.builder.currentList(s.loadouts[0],1);
  bool has=false; for(int i:list) if(i==ingredientIndex("thin_alkaline_noodles")) has=true;
  require(has,"an owned noodle appears in the Bowl Builder Ingredients section");
 }
 if(failures==0) std::cout<<"noodle checks=0 PASS; four noodle ingredients, four synergies, level-gated ownership, save compatibility\n";
 else std::cout<<"noodle checks FAILED: "<<failures<<" failures\n";
 return failures==0?0:1;
}
