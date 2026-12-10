// Player build depth pass 5: joining hands never act on the builder,
// corrupt builder state agrees between text and select, and no edit
// path leaves a loadout the save rejects.
//
// Audit denominator: 7 bowls, 29 ingredients, 19 synergies, 13
// techniques x 5 mastery tiers, 7 attributes, Bowl Builder
// sections/cursor/notices/text/step edges, direct equip helpers,
// trim, validLoadout, attribute points, mastery grants. Respec
// absence untouched (recorded Boss call).
//
// Gaps pinned here (fail before, pass after):
//  1. Joiner edge: a slot joining (or reconnecting) while holding
//     Confirm equipped on its first tick, holding Dodge closed the
//     builder for everyone, and holding a direction switched
//     section/moved the cursor. Absent slots latch held; the first
//     active tick only latches, release-then-press acts.
//  2. Corrupt section disagreed: text/currentList read section 99
//     as Attributes while select treated it as Techniques. Section
//     normalizes into 0..3 everywhere.
//  3. trimIngredientsToBowl left negative-corrupt slots (<-1) and
//     duplicates in place, so a bowl change could leave a loadout
//     validLoadout rejects. Trim repairs both, keep-first.
//  4. Builder unequip removed only the first duplicate copy,
//     leaving the duplicate the save rejects. Toggle removes all.
//  5. attributePoints overflowed on corrupt attributes/level and
//     stated hundreds of points; allocate spent into a corrupt
//     negative attribute. Points clamp to the level cap, corrupt
//     records refuse allocation mutating nothing.
//  6. grantMasteryXp overflowed on a huge amount with XP banked.
#include "gameplay/bowl_builder.h"
#include <climits>
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"build_depth5 assertion failed: "<<what<<'\n'; std::exit(1); } }
using namespace ramen;
} // namespace
int main() {
 require(kBowls.size()==7 && kIngredients.size()==29 && kSynergies.size()==19 && kTechniques.size()==13,"catalog denominator");
 std::array<CharacterLevel,12> levels{};
 std::array<PlayerLoadout,12> loadouts{};
 for(auto& l:loadouts) l=startingLoadout();
 std::array<Input,12> in{};
 // 1. Joiner edges: player 1 absent, then joins holding inputs.
 {
  BowlBuilder bb; bb.openBuilder();
  in[0].connected=true;
  bb.step(in,1u,levels,loadouts); // player 0 present, idle
  in[1].connected=true; in[1].interact=true; in[1].x=1.f; in[1].z=1.f;
  bb.step(in,3u,levels,loadouts); // player 1 joins holding confirm+dirs
  require(bb.notice[1]==0,"joiner confirm does not equip");
  require(bb.section[1]==0 && bb.cursor[1]==0,"joiner directions do not move");
  bb.step(in,3u,levels,loadouts); // still holding: nothing
  require(bb.notice[1]==0 && bb.section[1]==0,"held joiner inputs stay latched");
  in[1].interact=false; in[1].x=0.f; in[1].z=0.f;
  bb.step(in,3u,levels,loadouts); // release
  in[1].interact=true;
  bb.step(in,3u,levels,loadouts); // fresh press equips the bowl
  require(bb.notice[1]==1,"release-then-press acts");
  // Joiner holding Dodge must not close the builder for everyone.
  in[2].connected=true; in[2].dodge=true;
  bb.step(in,7u,levels,loadouts);
  require(bb.open,"joiner dodge does not close");
  bb.step(in,7u,levels,loadouts);
  require(bb.open,"held joiner dodge stays latched");
  in[2].dodge=false; bb.step(in,7u,levels,loadouts);
  in[2].dodge=true; bb.step(in,7u,levels,loadouts);
  require(!bb.open,"fresh dodge press closes");
 }
 // 1b. Reconnect holding Confirm is a joiner too.
 {
  BowlBuilder bb; bb.openBuilder();
  in[0]=Input{}; in[0].connected=true;
  bb.step(in,1u,levels,loadouts);
  in[0].connected=false; in[0].interact=true;
  bb.step(in,1u,levels,loadouts); // disconnected while holding
  in[0].connected=true;
  bb.step(in,1u,levels,loadouts); // reconnect holding confirm
  require(bb.notice[0]==0,"reconnect confirm does not equip");
 }
 // 2. Corrupt section: text and select agree (99 -> 3 Attributes,
 // -1 -> 3 Attributes, 5 -> 1 Ingredients).
 {
  BowlBuilder bb; bb.openBuilder();
  loadouts[0]=startingLoadout(); levels[0]=CharacterLevel{}; levels[0].level=5;
  bb.section[0]=99;
  const std::string t=bowlBuilderText(bb,levels,loadouts,1u);
  require(t.find("| Attributes:")!=std::string::npos,"section 99 renders Attributes");
  bb.select(0,0,levels[0],loadouts[0]);
  require(bb.notice[0]==6 && levels[0].attributes[0]==1,"section 99 select spends attribute, not technique");
  bb.section[0]=5; // wraps to Ingredients
  bb.select(0,ingredientIndex("nori"),levels[0],loadouts[0]);
  require(bb.notice[0]==3,"section 5 select toggles ingredient");
  bb.section[0]=-4; // wraps to Bowl
  bb.select(0,0,levels[0],loadouts[0]);
  require(bb.notice[0]==1,"section -4 select equips bowl");
 }
 // 3. Trim repairs negative-corrupt slots and duplicates.
 {
  PlayerLoadout l=startingLoadout(); grantAllItems(l);
  l.ingredients={{ingredientIndex("shoyu_tare"),ingredientIndex("shoyu_tare"),-5,-1,-1,-1,-1,-1}};
  require(!validLoadout(levels[0],l),"duplicate+corrupt starts invalid");
  trimIngredientsToBowl(l);
  require(validLoadout(levels[0],l),"trim leaves a loadout the save accepts");
  require(l.ingredients[0]==ingredientIndex("shoyu_tare"),"trim keeps first copy");
 }
 // 4. Toggle unequip removes every duplicate copy.
 {
  BowlBuilder bb; bb.openBuilder();
  loadouts[0]=startingLoadout(); grantAllItems(loadouts[0]);
  loadouts[0].techniques={{techniqueIndex("mise_en_place"),techniqueIndex("mise_en_place"),-1,-1,-1}};
  bb.section[0]=2;
  bb.select(0,techniqueIndex("mise_en_place"),levels[0],loadouts[0]);
  require(bb.notice[0]==3,"duplicate technique unequips");
  require(validLoadout(levels[0],loadouts[0]),"no duplicate left behind");
  loadouts[0].ingredients={{ingredientIndex("nori"),ingredientIndex("nori"),-1,-1,-1,-1,-1,-1}};
  bb.section[0]=1;
  bb.select(0,ingredientIndex("nori"),levels[0],loadouts[0]);
  require(validLoadout(levels[0],loadouts[0]),"no ingredient duplicate left behind");
 }
 // 5. Attribute points clamp; corrupt allocation refuses.
 {
  CharacterLevel c; c.level=999;
  require(attributePoints(c)==kMaxLevel-1,"points clamp at level cap");
  c.level=10; c.attributes[0]=INT_MIN; c.attributes[1]=INT_MIN;
  require(attributePoints(c)>=0 && attributePoints(c)<=kMaxLevel-1,"corrupt attributes do not overflow points");
  CharacterLevel d; d.level=5; d.attributes[0]=-3;
  require(!allocate(d,Attribute::Vitality),"allocate into corrupt negative refuses");
  require(d.attributes[0]==-3,"refused allocate mutates nothing");
  CharacterLevel e; e.level=5; e.attributes[1]=99;
  require(!allocate(e,Attribute::Vitality),"allocate beside corrupt over-cap refuses");
  CharacterLevel f; f.level=5;
  require(allocate(f,Attribute::Vitality) && f.attributes[0]==1,"valid allocate still works");
  // Builder surface agrees: corrupt record gets cannot-equip, no spend.
  BowlBuilder bb; bb.openBuilder(); bb.section[0]=3;
  levels[0]=d;
  bb.select(0,0,levels[0],loadouts[0]);
  require(bb.notice[0]==2 && levels[0].attributes[0]==-3,"builder refuses corrupt attribute record");
 }
 // 6. Mastery grant cannot overflow.
 {
  TechniqueMastery m; m.xp[0]=100;
  grantMasteryXp(m,0,INT_MAX);
  require(m.xp[0]==kMasteryMaxXp,"huge mastery grant clamps at max");
 }
 std::cout<<"build_depth5 checks="<<checks<<"\n";
 return 0;
}
