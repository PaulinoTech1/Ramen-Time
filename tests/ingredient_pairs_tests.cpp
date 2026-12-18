// Ingredient pairings (2026-12-18): the Bowl Builder's Ingredients row
// names one synergy the selected ingredient belongs to that is not
// already live, with its effect and partners. A pairing whose
// partners are all owned wins; otherwise the one with the fewest
// partners still to find. Never names a boss.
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
static int cursorFor(const BowlBuilder& b,const PlayerLoadout& l,const char* id) {
 const auto list=b.currentList(l,1);
 for(std::size_t p=0;p<list.size();p++) if(list[p]==ingredientIndex(id)) return static_cast<int>(p);
 return -1;
}
int main() {
 Session s;
 s.builder.open=true; s.builder.section[0]=1;
 auto& l=s.loadouts[0];
 l=startingLoadout();
 const unsigned market=1u<<static_cast<unsigned>(AreaId::Market);
 const auto line=[&](){ return ingredientsLine(bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,market)); };
 // Fresh save, Shoyu Tare selected: Dark Tare first (one partner to
 // find; catalog order breaks the tie).
 s.builder.cursor[0]=cursorFor(s.builder,l,"shoyu_tare");
 require(s.builder.cursor[0]>=0,"Shoyu Tare is in the owned list");
 auto t=line();
 require(contains(t,"> Shoyu Tare |"),"Shoyu Tare is selected: "+t);
 require(contains(t,"| Pairs with Black Garlic Mayu (not found yet) for Dark Tare: +15% charged egg damage |"),"the selected ingredient names its pairing: "+t);
 require(t.find("| Pairs with")<t.find(" found"),"the pairing reads before the found count: "+t);
 // Nori selected: its own pairing, not Shoyu Tare's.
 s.builder.cursor[0]=cursorFor(s.builder,l,"nori");
 t=line();
 require(contains(t,"> Nori |"),"Nori is selected: "+t);
 require(contains(t,"| Pairs with Scallion Oil (not found yet) for Swift Garnish: -10% dodge cooldown and +5% walk speed |"),"Nori names its first pairing: "+t);
 // Owning a partner moves that pairing first and drops "not found yet".
 grantIngredient(l,"chicken_fat_oil");
 s.builder.cursor[0]=cursorFor(s.builder,l,"nori");
 t=line();
 require(contains(t,"| Pairs with Chicken Fat Oil for Featherlight Bowl: -15% dodge cooldown |"),"an owned partner's pairing comes first: "+t);
 // Once both are equipped the pairing is live and leaves the row (the
 // Synergies line lists it).
 l.ingredients.fill(-1);
 l.bowl=0;
 l.ingredients[0]=ingredientIndex("nori");
 l.ingredients[1]=ingredientIndex("chicken_fat_oil");
 s.builder.cursor[0]=cursorFor(s.builder,l,"nori");
 const auto full=bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,market);
 require(contains(full,"Synergies: Featherlight Bowl"),"the pair is live: "+full);
 t=ingredientsLine(full);
 require(!contains(t,"Featherlight Bowl"),"a live synergy is not offered again: "+t);
 require(contains(t,"| Pairs with Scallion Oil (not found yet) for Swift Garnish:"),"the next pairing reads instead: "+t);
 // Several partners join with commas and "and".
 s.builder.cursor[0]=cursorFor(s.builder,l,"chicken_fat_oil");
 t=line();
 require(contains(t,"> Chicken Fat Oil |"),"Chicken Fat Oil is selected: "+t);
 require(contains(t,"| Pairs with Double Soup (not found yet), Black Garlic Mayu (not found yet) and Kombu (not found yet) for Grand Emulsion: Take 40% less damage while charging, and every fully charged egg deals +25% |"),"three partners read as a list: "+t);
 // An ingredient in no synergy shows no Pairs clause.
 int lone=-1;
 for(std::size_t g=0;g<kIngredients.size() && lone<0;g++) {
  bool member=false;
  for(const auto& syn:kSynergies) for(int r=0;r<syn.requiredCount;r++) if(std::string(syn.required[static_cast<std::size_t>(r)])==kIngredients[g].id) member=true;
  if(!member) lone=static_cast<int>(g);
 }
 if(lone>=0) {
  require(ingredientPairingText(lone,l).empty(),std::string("an ingredient in no synergy has no pairing: ")+kIngredients[static_cast<std::size_t>(lone)].name);
  l.ownedIngredients|=1u<<static_cast<unsigned>(lone);
  s.builder.cursor[0]=cursorFor(s.builder,l,kIngredients[static_cast<std::size_t>(lone)].id);
  t=line();
  require(contains(t,std::string("> ")+kIngredients[static_cast<std::size_t>(lone)].name) && !contains(t,"Pairs with"),"no Pairs clause for it: "+t);
 }
 // Every ingredient in a synergy reads a pairing on a fresh-owned
 // loadout, and no pairing names a boss (C2) at any ownership.
 for(int pass=0;pass<2;pass++) {
  PlayerLoadout probe=startingLoadout();
  if(pass==1) probe.ownedIngredients=(1u<<kIngredients.size())-1u;
  probe.ingredients.fill(-1);
  for(std::size_t g=0;g<kIngredients.size();g++) {
   const auto p=ingredientPairingText(static_cast<int>(g),probe);
   bool member=false;
   for(const auto& syn:kSynergies) for(int r=0;r<syn.requiredCount;r++) if(std::string(syn.required[static_cast<std::size_t>(r)])==kIngredients[g].id) member=true;
   require(member==!p.empty(),std::string("a member reads a pairing, a non-member none: ")+kIngredients[g].name);
   if(pass==1) require(!contains(p,"not found yet"),"with everything owned nothing reads as not found: "+p);
   for(int bi=0;bi<kBossCount;bi++) {
    const auto* d=bossDef(static_cast<BossId>(bi));
    if(d!=nullptr && d->displayName!=nullptr) require(!contains(p,d->displayName),"no boss is named: "+p);
   }
  }
 }
 // A corrupt id reads nothing.
 require(ingredientPairingText(-1,l).empty() && ingredientPairingText(static_cast<int>(kIngredients.size()),l).empty(),"a corrupt id reads no pairing");
 // Other sections show no pairing.
 for(int sec:{0,2,3}) {
  s.builder.section[0]=sec; s.builder.cursor[0]=0;
  require(!contains(bowlBuilderText(s.builder,s.levels,s.loadouts,1,&s.mastery,0,0,market),"Pairs with"),"no pairing outside Ingredients, section "+std::to_string(sec));
 }
 std::cout<<(failures?"FAIL":"PASS")<<" ingredient_pairs "<<(checks-failures)<<"/"<<checks<<"\n";
 return failures?1:0;
}
