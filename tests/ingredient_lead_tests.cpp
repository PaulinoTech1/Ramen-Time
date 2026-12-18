// Ingredient leads (2026-12-18): the Bowl Builder's Ingredients section
// counts what a player has found out of every ingredient and names one
// lead to a place: an open-air City Pantry stall in a visited district
// first, then an authored place hint. Never a level grant, never a boss.
#include <iostream>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
static bool contains(const std::string& t,const std::string& n) { return t.find(n)!=std::string::npos; }
static std::string ingredientsLine(const std::string& text) {
 const auto at=text.find(playerLabel(0)+" | Ingredients: ");
 if(at==std::string::npos) return "";
 return text.substr(at,text.find('\n',at)-at);
}
int main() {
 // The allowlisted place hints are real ingredients with place text,
 // never a level grant or a boss.
 for(const char* id:kIngredientPlaceLeads) {
  const int idx=ingredientIndex(id);
  require(idx>=0,std::string("place lead is a real ingredient: ")+id);
  if(idx<0) continue;
  const std::string u=kIngredients[static_cast<std::size_t>(idx)].unlock;
  require(u.rfind("Level",0)!=0 && u.rfind("Defeat",0)!=0 && u!="Tasting" && u.rfind("Starting",0)!=0,"place lead reads as a place: "+u);
 }
 Session s;
 s.builder.open=true; s.builder.section[0]=1; s.builder.cursor[0]=0;
 auto& l=s.loadouts[0];
 // A fresh loadout, Market visited: the lead is Auntie Lan's cart.
 l.ownedIngredients=0; grantIngredient(l,"shoyu_tare"); grantIngredient(l,"nori");
 auto line=ingredientsLine(bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,1u<<static_cast<unsigned>(AreaId::Market)));
 require(contains(line,"| 2/"+std::to_string(kIngredients.size())+" found"),"the section counts found ingredients: "+line);
 require(contains(line,"| Lead: Thin Alkaline Noodles: noodle press cart, Worcester Public Market, 6 AM to 11 AM"),"a visited district's stall is the lead: "+line);
 // Owned: the next stall in a visited district, else a place hint.
 grantIngredient(l,"thin_alkaline_noodles");
 line=ingredientsLine(bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,1u<<static_cast<unsigned>(AreaId::Market)));
 require(contains(line,"| Lead: Miso from a Canal counter"),"no other visited stall: the first place hint: "+line);
 require(!contains(line,"Wojtek") && !contains(line,"Kelley Square"),"an unvisited district is never named: "+line);
 const unsigned withCanal=(1u<<static_cast<unsigned>(AreaId::Market))|(1u<<static_cast<unsigned>(AreaId::Canal));
 line=ingredientsLine(bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,withCanal));
 require(contains(line,"| Lead: Tonkotsu Broth: bone broth cart, Canal District, in the rain"),"a newly visited district's stall leads: "+line);
 // Every lead text avoids level grants and boss names.
 for(int b=0;b<static_cast<int>(BossId::Count);b++) require(!contains(line,bossShortName(static_cast<BossId>(b))),"no boss is named: "+line);
 require(!contains(line,"Level 1") && !contains(line,"Level 2"),"no level grant is a lead: "+line);
 // All owned: the count reads full and no lead shows.
 for(std::size_t g=0;g<kIngredients.size();g++) l.ownedIngredients|=1u<<g;
 line=ingredientsLine(bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,~0u));
 require(contains(line,"| "+std::to_string(kIngredients.size())+"/"+std::to_string(kIngredients.size())+" found") && !contains(line,"Lead:"),"all found: no lead: "+line);
 // Other sections carry no count.
 s.builder.section[0]=0;
 line=bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,~0u);
 require(!contains(line," found") ,"only the Ingredients section counts");
 if(failures) { std::cout<<"ingredient_lead: "<<failures<<" failures\n"; return 1; }
 std::cout<<"ingredient_lead: "<<checks<<" checks passed\n";
 return 0;
}
