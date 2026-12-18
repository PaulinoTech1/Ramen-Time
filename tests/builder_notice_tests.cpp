// Builder notices (2026-12-18): a refused equip names the way out.
// "No free slot" says Confirm on an equipped item takes it off (and a
// bigger bowl, only when one is owned); the capacity refusal says the
// same. Techniques read their own wording.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool contains(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
int main() {
 Session s;
 auto& b=s.builder; b.open=true; b.section[0]=1;
 auto& l=s.loadouts[0];
 l=startingLoadout();
 const auto text=[&](){ return bowlBuilderText(b,s.levels,s.loadouts,1,&s.mastery); };
 // A fresh bowl's two slots are full: the first new ingredient is refused.
 grantIngredient(l,"shio_tare");
 b.select(0,ingredientIndex("shio_tare"),s.levels[0],l);
 require(b.notice[0]==4,"a full ceramic bowl refuses a third ingredient");
 auto t=text();
 require(contains(t,"| No free slot: Confirm an equipped ingredient to take it off") && !contains(t,"bigger bowl"),"no bigger bowl owned: only the take-off clause: "+t);
 // Owning a roomier bowl adds the bigger-bowl clause.
 grantBowl(l,"reinforced_street");
 t=text();
 require(contains(t,"| No free slot: Confirm an equipped ingredient to take it off, or equip a bigger bowl"),"a roomier bowl owned: both ways out: "+t);
 // The take-off the notice names works: Confirm on Nori frees a slot.
 b.select(0,ingredientIndex("nori"),s.levels[0],l);
 require(b.notice[0]==3,"Confirm on an equipped ingredient takes it off");
 b.select(0,ingredientIndex("shio_tare"),s.levels[0],l);
 require(b.notice[0]==1,"the freed slot takes the new ingredient");
 // Capacity: a cost-2 ingredient over the ceramic bowl's 3.
 l=startingLoadout(); l.ingredients.fill(-1); l.ingredients[0]=ingredientIndex("shoyu_tare");
 grantIngredient(l,"kombu"); grantIngredient(l,"chili_oil");
 b.select(0,ingredientIndex("chili_oil"),s.levels[0],l); // 1+2=3 fits
 require(b.notice[0]==1,"Chili Oil fits at 3 of 3");
 b.select(0,ingredientIndex("chili_oil"),s.levels[0],l); // off again
 b.select(0,ingredientIndex("shoyu_tare"),s.levels[0],l); // off: empty bowl
 b.select(0,ingredientIndex("chili_oil"),s.levels[0],l); // 2 of 3
 b.select(0,ingredientIndex("kombu"),s.levels[0],l); // 2+2 over 3
 require(b.notice[0]==5,"a cost over the bowl's capacity is refused");
 t=text();
 require(contains(t,"| Would exceed the bowl's capacity: take an ingredient off") && !contains(t,"bigger bowl"),"no roomier bowl: only the take-off clause: "+t);
 grantBowl(l,"reinforced_street");
 t=text();
 require(contains(t,"| Would exceed the bowl's capacity: take an ingredient off or equip a bigger bowl"),"a roomier bowl owned: both ways out: "+t);
 // A player already in the biggest owned bowl reads no bigger-bowl clause.
 equipBowl(l,bowlIndex("reinforced_street"));
 for(const char* id:{"nori","shoyu_tare","shio_tare"}) { grantIngredient(l,id); b.select(0,ingredientIndex(id),s.levels[0],l); }
 grantIngredient(l,"menma");
 b.select(0,ingredientIndex("menma"),s.levels[0],l);
 if(b.notice[0]==4) { t=text(); require(contains(t,"No free slot") && !contains(t,"bigger bowl"),"the biggest owned bowl reads no bigger-bowl clause: "+t); }
 else require(b.notice[0]==5,"a full roomier bowl refuses by slot or capacity");
 // Techniques: their own wording, no bowl.
 b.section[0]=2; b.notice[0]=4;
 t=text();
 require(contains(t,"| No free slot: Confirm an equipped technique to take it off") && !contains(t,"ingredient to take") && !contains(t,"bigger bowl"),"a technique refusal names techniques: "+t);
 // Switching sections clears the notice.
 BowlBuilder fresh; fresh.openBuilder(); fresh.notice[0]=4;
 std::array<Input,12> in{}; in[0].connected=true;
 fresh.step(in,1u,s.levels,s.loadouts); // the join tick latches and acts on nothing
 in[0].x=1.f;
 fresh.step(in,1u,s.levels,s.loadouts);
 require(fresh.notice[0]==0,"a section change clears the notice");
 std::cout<<(failures?"FAIL":"PASS")<<" builder_notice "<<(checks-failures)<<"/"<<checks<<"\n";
 return failures?1:0;
}
