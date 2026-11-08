// Bowl Builder display tests: the improved interface shows ingredient
// slots and capacity used, active synergies, technique mastery tiers,
// attribute values, and unspent points, so the player can see what an
// item does, whether it is equipped, why it cannot be equipped, and how
// much stronger the character becomes.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0;
static void require(bool ok,const std::string& msg) { if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool contains(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
int main() {
 Session s;
 s.levels[0].level=20;
 // Equip a bowl with known slots/capacity and two ingredients that form a
 // synergy, plus a technique with a mastery tier.
 grantBowl(s.loadouts[0],"reinforced_street"); s.loadouts[0].bowl=bowlIndex("reinforced_street");
 grantIngredient(s.loadouts[0],"thin_alkaline_noodles"); grantIngredient(s.loadouts[0],"shio_tare");
 s.loadouts[0].ingredients[0]=ingredientIndex("thin_alkaline_noodles");
 s.loadouts[0].ingredients[1]=ingredientIndex("shio_tare");
 grantTechnique(s.loadouts[0],"pressure_extraction");
 s.loadouts[0].techniques[0]=techniqueIndex("pressure_extraction");
 s.mastery[0].xp[kTechPressureExtraction]=30; // Skilled
 s.levels[0].attributes[0]=6; // Vitality 6
 s.levels[0].attributes[1]=3; // Strength 3
 s.builder.open=true; s.builder.section[0]=2; s.builder.cursor[0]=1; // Techniques, cursor on Pressure Extraction (owned list: Mise en Place, Pressure Extraction)
 const std::string text=bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery);
 // Slots and capacity used: Reinforced Street is 3 slots / 5 capacity;
 // Thin Alkaline (1) + Shio Tare (1) = 2 slots, 2 capacity.
 require(contains(text,"Slots 2/3"),"the loadout line shows ingredient slots used");
 require(contains(text,"Capacity 2/5"),"the loadout line shows capacity used");
 // Active synergy: Precision Broth (Thin Alkaline + Shio Tare).
 require(contains(text,"Precision Broth"),"the synergies line shows Precision Broth");
 require(contains(text,"Synergies:"),"the synergies line is present");
 // Mastery tier: Pressure Extraction is Skilled (30 XP).
 require(contains(text,"Pressure Extraction (Skilled)"),"the loadout line shows the technique mastery tier");
 require(contains(text,"Mastery Skilled"),"the cursor line shows the mastery tier");
 // Attribute values and unspent points.
 require(contains(text,"Vitality 6"),"the attributes line shows Vitality 6");
 require(contains(text,"Strength 3"),"the attributes line shows Strength 3");
 require(contains(text,"Unspent"),"the build line shows unspent points");
 // Derived stats are present.
 require(contains(text,"HP"),"the build line shows HP");
 require(contains(text,"Egg speed"),"the build line shows egg speed");
 // Without mastery (nullptr), the text still renders (Apprentice baseline).
 const std::string noMastery=bowlBuilderText(s.builder,s.levels,s.loadouts,1,nullptr);
 require(contains(noMastery,"Pressure Extraction"),"the text renders without a mastery record");
 require(!contains(noMastery,"Skilled"),"no mastery tier is shown without a mastery record");
 // A player with no synergies sees "none".
 Session empty;
 empty.builder.open=true; empty.builder.section[0]=1; empty.builder.cursor[0]=0;
 const std::string emptyText=bowlBuilderText(empty.builder,empty.levels,empty.loadouts,1,&empty.mastery);
 require(contains(emptyText,"Synergies: none"),"a player with no synergies sees none");
 require(contains(emptyText,"Slots 2/2"),"the starting loadout shows 2/2 slots (Shoyu Tare + Nori in Ordinary Ceramic)");
 require(contains(emptyText,"Capacity 2/3"),"the starting loadout shows 2/3 capacity");
 if(failures==0) std::cout<<"bowl-builder-display checks=0 PASS; slots/capacity, synergies, mastery tiers, attributes, unspent points\n";
 else std::cout<<"bowl-builder-display checks FAILED: "<<failures<<" failures\n";
 return failures==0?0:1;
}
