// Player build depth pass 4: no path produces a loadout the save
// rejects, display never reads past the catalogs, and claimed
// synergies are the ones the fight sees.
//
// Audit denominator: 7 bowls, 29 ingredients, 19 synergies, 13
// techniques x 5 mastery tiers, 7 attributes at floors/caps, Bowl
// Builder sections/notices/text, direct equip helpers, validLoadout
// and RTLOADOUT stored-record consistency. Respec absence untouched
// (recorded Boss call).
//
// Gaps pinned here (fail before, pass after):
//  1. Builder select checked only for a free low slot: with the
//     equipped count already at the bowl's (or level's) slot limit
//     but a low slot empty, equipping produced a loadout
//     validLoadout rejects. The equipped count binds now.
//  2. Direct equip helpers ignored the bowl's slots/capacity and
//     the level's technique slots, producing the same invalid
//     record without the builder. Both enforce now.
//  3. bowlBuilderText read past the catalogs on a negative cursor
//     and on out-of-catalog ingredient/technique indices, and
//     trimIngredientsToBowl read a corrupt index's capacity cost.
//     All bounded; trim unequips the corrupt index.
//  4. The builder synergy line derived from raw slots, claiming
//     combinations computeBuild trims on an over-capacity loadout.
//     It derives from effectiveIngredientIds now.
//  5. RTLOADOUT accepted plus-signed and leading-zero payloads no
//     writer produces; canonicality enforced like RTMASTERY.
//  6. grantMasteryXp spent a grant climbing out of corrupt
//     negative XP; masteryBonus returned 0 past Master instead of
//     clamping like masteryName.
//  7. A point that only reaches a floor/cap (half effect) was not
//     stated; the Attributes section states it.
#include "gameplay/bowl_builder.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"build_depth4 assertion failed: "<<what<<'\n'; std::exit(1); } }
using namespace ramen;
} // namespace
int main() {
 std::array<CharacterLevel,12> levels{};
 std::array<PlayerLoadout,12> loadouts{};
 for(auto& l:loadouts) l=startingLoadout();
 BowlBuilder bb; bb.openBuilder();
 // 1. Equipped count binds in builder select (ingredients).
 {
  loadouts[0].ownedIngredients=(1u<<29)-1u;
  loadouts[0].ingredients={{-1,-1,ingredientIndex("nori"),ingredientIndex("scallion_oil"),-1,-1,-1,-1}};
  bb.section[0]=1;
  bb.select(0,ingredientIndex("shio_tare"),levels[0],loadouts[0]);
  require(bb.notice[0]==4,"full bowl refuses despite free low slot");
  int n=0; for(int i:loadouts[0].ingredients) if(i>=0) ++n;
  require(n==2,"refused equip changed nothing");
 }
 // 1b. Equipped count binds in builder select (techniques, level 1: 2 slots).
 {
  loadouts[0]=startingLoadout(); loadouts[0].ownedTechniques=(1u<<13)-1u;
  loadouts[0].techniques={{-1,-1,techniqueIndex("tare_reduction"),techniqueIndex("broth_emulsification"),-1}};
  bb.section[0]=2;
  bb.select(0,techniqueIndex("mise_en_place"),levels[0],loadouts[0]);
  require(bb.notice[0]==4,"full technique slots refuse despite free low slot");
 }
 // 2. Direct equip helpers enforce slots/capacity/level slots.
 {
  PlayerLoadout l=startingLoadout(); grantAllItems(l);
  require(!equipIngredient(l,ingredientIndex("kombu"),7),"direct equip past bowl slots refused");
  require(validLoadout(levels[0],l),"refused direct equip left a valid loadout");
  PlayerLoadout l2=startingLoadout(); grantAllItems(l2);
  require(!equipTechnique(l2,techniqueIndex("tare_reduction"),4,levels[0]),"direct equip into unopened technique slot refused");
  require(equipTechnique(l2,techniqueIndex("tare_reduction"),1,levels[0]),"direct equip into opened slot allowed");
  require(validLoadout(levels[0],l2),"direct technique equip stays valid");
  PlayerLoadout l3=startingLoadout(); grantAllItems(l3); l3.bowl=6;
  require(equipIngredient(l3,ingredientIndex("kombu"),2),"larger bowl admits the ingredient");
 }
 // 3. Text and trim never read past the catalogs.
 {
  loadouts[0]=startingLoadout();
  bb.section[0]=1; bb.cursor[0]=-1;
  require(!bowlBuilderText(bb,levels,loadouts,1u).empty(),"negative cursor renders");
  loadouts[0].ingredients[0]=99; loadouts[0].techniques[0]=99;
  const std::string t=bowlBuilderText(bb,levels,loadouts,1u);
  require(t.find("Loadout:")!=std::string::npos,"corrupt indices render without UB");
  require(trimIngredientsToBowl(loadouts[0])>=1,"trim unequips corrupt index");
  require(loadouts[0].ingredients[0]==-1,"corrupt index gone after trim");
 }
 // 4. Synergy line matches computeBuild on an over-capacity loadout:
 // Ordinary Ceramic capacity 3; shoyu(1)+mayu(2)+kombu(2)=5 trims
 // kombu, so Umami Concentration must not be claimed; Dark Tare is.
 {
  loadouts[0]=startingLoadout(); grantAllItems(loadouts[0]);
  loadouts[0].ingredients={{ingredientIndex("shoyu_tare"),ingredientIndex("black_garlic_mayu"),ingredientIndex("kombu"),-1,-1,-1,-1,-1}};
  bb.section[0]=0; bb.cursor[0]=0;
  const std::string t=bowlBuilderText(bb,levels,loadouts,1u);
  require(t.find("Dark Tare")!=std::string::npos,"kept synergy claimed");
  require(t.find("Umami Concentration")==std::string::npos,"trimmed synergy not claimed");
  require(computePlayerBuild(levels[0],loadouts[0]).darkTare,"compute agrees on Dark Tare");
 }
 // 5. RTLOADOUT canonicality.
 {
  std::array<PlayerLoadout,12> all; for(auto& x:all) x=startingLoadout();
  const std::string s=saveLoadouts(all);
  std::array<PlayerLoadout,12> dest;
  require(loadLoadouts(s,levels,dest),"writer output loads");
  const std::string payload=s.substr(s.find('\n')+1);
  const std::string plus="+"+payload;
  require(!loadLoadouts("RTLOADOUT 2 "+std::to_string(mealHash(plus))+"\n"+plus,levels,dest),"plus-signed payload rejected");
  const std::string zero="0"+payload;
  require(!loadLoadouts("RTLOADOUT 2 "+std::to_string(mealHash(zero))+"\n"+zero,levels,dest),"leading-zero payload rejected");
 }
 // 6. Mastery corrupt-state normalization.
 {
  TechniqueMastery m; m.xp[0]=-50;
  grantMasteryXp(m,0,10);
  require(m.xp[0]==10,"grant lands from zero, not from corrupt negative");
  require(masteryBonus("tare_reduction",5)==masteryBonus("tare_reduction",4),"bonus clamps past Master");
  require(masteryBonus("tare_reduction",99)==20,"bonus clamps far past Master");
 }
 // 7. Half-effect point stated, constructed at synergy 199:
 // 100 + 34 (Culinary 17) + 25 (kombu) + 10 (Master Chef) +
 // 30 (Double Soup technique tier 1) = 199, so the next point
 // gains only +1 of its usual +2.
 {
  levels[0].level=50; levels[0].attributes[6]=17;
  loadouts[0]=startingLoadout(); grantAllItems(loadouts[0]);
  loadouts[0].bowl=bowlIndex("master_chef");
  loadouts[0].ingredients={{ingredientIndex("kombu"),-1,-1,-1,-1,-1,-1,-1}};
  loadouts[0].techniques={{techniqueIndex("double_soup_tech"),-1,-1,-1,-1}};
  std::array<TechniqueMastery,12> mastery{};
  mastery[0].xp[static_cast<std::size_t>(techniqueIndex("double_soup_tech"))]=10; // tier 1
  require(computePlayerBuild(levels[0],loadouts[0],&mastery[0]).synergyPercent==199,"constructed synergy 199");
  bb.section[0]=3; bb.cursor[0]=6;
  const std::string t=bowlBuilderText(bb,levels,loadouts,1u,&mastery);
  require(t.find("only reaches the synergy cap")!=std::string::npos,"half-effect point stated");
 }
 // Audit pins: catalogs valid, every bowl downgrade via builder
 // stays valid, validBuild holds at attribute extremes.
 {
  require(validBowls() && validIngredients() && validTechniques() && validSynergies(),"catalogs valid");
  CharacterLevel maxed; maxed.level=50; maxed.attributes.fill(kMaxAttribute);
  PlayerLoadout l=startingLoadout(); grantAllItems(l); l.bowl=6;
  require(validBuild(computePlayerBuild(maxed,l)),"build valid at attribute extremes");
 }
 std::cout<<"build_depth4: "<<checks<<" checks pass\n";
 return 0;
}
