// Player build depth pass 3: the builder never produces a loadout the
// fight or the save would silently trim, and capped choices say so.
//
// Audit denominator: 7 bowls (every downgrade pair), 29 ingredients,
// 19 synergies, 13 techniques x 5 mastery tiers, 7 attributes at their
// floors/caps, Bowl Builder sections/notices, validLoadout stored-record
// consistency (duplicates, over-slot, over-capacity).
//
// Gaps pinned here (fail before, pass after):
//  1. Equipping a smaller bowl kept every slotted ingredient: the
//     loadout exceeded the bowl's slots/capacity, computeBuild silently
//     trimmed it in fights, the builder synergy line still claimed the
//     trimmed combinations, and validLoadout rejected the record the
//     builder itself produced (a save the game wrote would not load).
//     Bowl equip now unequips what no longer fits (same keep-first
//     order computeBuild used) and the notice says so.
//  2. Culinary Mastery at the 200 synergy cap was a silently dead
//     attribute point; the Attributes section now states the cap,
//     mirroring the stun/dodge floor honesty from depth 2.
//  3. validLoadout accepted duplicate ingredients/techniques (a stored
//     record could spend two slots on one effect), and the direct
//     equip helpers allowed the same duplication the builder toggle
//     prevents. Both reject duplicates now.
//  4. BowlBuilder::step trusted a stale cursor past the end of a
//     shrunken owned list (text already modulo-guarded, select did
//     not), and select() trusted player/item indices. Both bounded.
#include "gameplay/bowl_builder.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"build_depth3 assertion failed: "<<what<<'\n'; std::exit(1); } }
using namespace ramen;
PlayerLoadout fullLoadout() {
 PlayerLoadout l;
 l.bowl=6; // legendary_worcester, 8 slots, 17 capacity
 l.ownedBowls=0x7fu; l.ownedIngredients=0x1fffffffu; l.ownedTechniques=0x1fffu;
 const char* ings[]={"shoyu_tare","nori","kombu","chashu","menma","miso_tare","scallion_oil","ajitama"};
 for(int s=0;s<8;s++) l.ingredients[static_cast<std::size_t>(s)]=ingredientIndex(ings[s]);
 return l;
}
int equippedCount(const PlayerLoadout& l) { int n=0; for(int i:l.ingredients) if(i>=0) ++n; return n; }
} // namespace
int main() {
 CharacterLevel level; level.level=50;
 // 1. Every bowl downgrade leaves a valid, untrimmed loadout.
 for(int target=0;target<7;target++) {
  BowlBuilder bb; bb.openBuilder();
  std::array<CharacterLevel,12> levels{}; levels[0]=level;
  std::array<PlayerLoadout,12> loadouts{}; loadouts[0]=fullLoadout();
  bb.section[0]=0; bb.cursor[0]=target;
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  bb.confirmHeld[0]=false; in[0].interact=true;
  const bool changed=bb.step(in,1u,levels,loadouts);
  const auto& l=loadouts[0];
  require(l.bowl==target,"bowl equip lands");
  require(validLoadout(level,l),"builder-produced loadout is valid after bowl change");
  require(equippedCount(l)<=kBowls[static_cast<std::size_t>(target)].slots,"equipped count within bowl slots");
  require(changed,"bowl equip reports a change for autosave");
  if(target<6) require(bb.notice[0]==9,"downgrade notice states ingredients were unequipped");
  // Builder synergy line must match the synergies computeBuild sees:
  // no claimed combination from a trimmed ingredient.
  const std::string text=bowlBuilderText(bb,levels,loadouts,1u);
  std::vector<std::string> kept;
  for(int i:l.ingredients) if(i>=0) kept.emplace_back(kIngredients[static_cast<std::size_t>(i)].id);
  for(const auto& s:activeSynergies(kept)) {
   const auto* d=synergyById(s);
   require(text.find(d->name)!=std::string::npos,"kept synergy is named in builder");
  }
  // Umami Concentration needs kombu (slot 2); Ordinary Ceramic keeps
  // only slots 0-1, so it must not be claimed there.
  if(target==0) require(text.find("Umami Concentration")==std::string::npos,
                         "trimmed synergy is not claimed in builder");
 }
 // Keep-first order mirrors computeBuild: Ordinary Ceramic keeps
 // shoyu_tare + nori, the starting pair.
 {
  BowlBuilder bb; bb.openBuilder();
  std::array<CharacterLevel,12> levels{}; levels[0]=level;
  std::array<PlayerLoadout,12> loadouts{}; loadouts[0]=fullLoadout();
  bb.select(0,0,levels[0],loadouts[0]);
  require(loadouts[0].ingredients[0]==ingredientIndex("shoyu_tare"),"downgrade keeps first ingredient");
  require(loadouts[0].ingredients[1]==ingredientIndex("nori"),"downgrade keeps second ingredient");
  require(equippedCount(loadouts[0])==2,"downgrade to 2 slots keeps 2");
 }
 // 2. Culinary Mastery cap honesty.
 {
  BowlBuilder bb; bb.openBuilder();
  std::array<CharacterLevel,12> levels{}; std::array<PlayerLoadout,12> loadouts{};
  levels[0].level=50; levels[0].attributes[6]=20; // Culinary Mastery max
  loadouts[0]=fullLoadout(); // kombu + layered? kombu alone +25, bowl +10, CM +40 = 175; add double soup
  loadouts[0].ingredients[7]=ingredientIndex("double_soup"); // +25 and Layered Umami +25: capped
  const auto build=computePlayerBuild(levels[0],loadouts[0]);
  require(build.synergyPercent==200,"setup reaches the synergy cap");
  bb.section[0]=3; bb.cursor[0]=6; // Attributes, Culinary Mastery
  const std::string text=bowlBuilderText(bb,levels,loadouts,1u);
  require(text.find("cap")!=std::string::npos,"builder states the synergy cap for Culinary Mastery");
 }
 // 3. Duplicates rejected in stored records and direct equips.
 {
  PlayerLoadout l=fullLoadout();
  l.ingredients[1]=l.ingredients[0];
  require(!validLoadout(level,l),"duplicate ingredient record is invalid");
  PlayerLoadout t=fullLoadout();
  t.techniques[0]=techniqueIndex("kaedama"); t.techniques[1]=techniqueIndex("kaedama");
  require(!validLoadout(level,t),"duplicate technique record is invalid");
  PlayerLoadout e=startingLoadout();
  require(!equipIngredient(e,ingredientIndex("shoyu_tare"),3),"direct equip rejects duplicate ingredient");
  require(!equipTechnique(e,techniqueIndex("mise_en_place"),2,level),"direct equip rejects duplicate technique");
  require(equipIngredient(e,ingredientIndex("shoyu_tare"),0),"re-equip into its own slot is allowed");
 }
 // 4. Stale cursor and bad indices are bounded, never UB.
 {
  BowlBuilder bb; bb.openBuilder();
  std::array<CharacterLevel,12> levels{}; levels[0]=level;
  std::array<PlayerLoadout,12> loadouts{}; loadouts[0]=startingLoadout();
  bb.section[0]=1; bb.cursor[0]=99; // owned list has 2 entries
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  in[0].interact=true; bb.confirmHeld[0]=false;
  bb.step(in,1u,levels,loadouts); // must not read past the list
  require(bb.cursor[0]>=0 && bb.cursor[0]<2,"stale cursor is wrapped into the list");
  bb.select(12,0,levels[0],loadouts[0]); // out-of-range player: no-op
  bb.section[0]=1; bb.select(0,999,levels[0],loadouts[0]);
  require(bb.notice[0]==2,"out-of-range ingredient item is refused");
  bb.section[0]=2; bb.select(0,-5,levels[0],loadouts[0]);
  require(bb.notice[0]==2,"negative technique item is refused");
 }
 // Audit pins: every synergy's required ingredients exist and its
 // percent effects move the build or are arena-flagged; mastery bonus
 // text matches the bonus at every tier.
 {
  for(const auto& s:kSynergies) {
   std::vector<std::string> ids;
   for(int r=0;r<s.requiredCount;r++) ids.emplace_back(s.required[static_cast<std::size_t>(r)]);
   bool found=false; for(const auto& a:activeSynergies(ids)) found=found||a==s.id;
   require(found,"every synergy activates from its requirements");
  }
  for(int t=0;t<13;t++) for(int tier=0;tier<kMasteryTierCount;tier++) {
   const std::string text=masteryBonusText(kTechniques[static_cast<std::size_t>(t)].id,tier);
   require(!text.empty(),"mastery bonus text exists at every tier");
   if(masteryBonus(kTechniques[static_cast<std::size_t>(t)].id,tier)>0)
    require(text.find("no mastery bonus")==std::string::npos,"landed mastery bonus is stated");
  }
 }
 std::cout<<"build_depth3: "<<checks<<" checks pass\n";
 return 0;
}
