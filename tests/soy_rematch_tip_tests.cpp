// Build-up tip (2026-12-12): the fourteen-seal cook line, the counter
// greeting right before the Golden rematch is ordered, points to the three
// shop sauces that cut the rematch's fire, electric and scream-stun damage
// and to Endurance. The fight itself is unchanged. These checks pin the
// tip's names, effects, prices and button labels to the code they describe,
// so the tip cannot drift from the game.
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include "gameplay/restaurant.h"
#include "gameplay/soy.h"
#include "gameplay/bowl_builder.h"
#include "gameplay/build.h"
namespace {
int checks{};
void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
std::string repoRoot() {
 std::string f=__FILE__;
 for(int up=0;up<2;up++) { const auto at=f.find_last_of("/\\"); f=at==std::string::npos?std::string():f.substr(0,at); }
 return f.empty()?std::string("."):f;
}
std::string readFile(const std::string& path) { std::ifstream in(path,std::ios::binary); std::stringstream ss; ss<<in.rdbuf(); return ss.str(); }
const ramen::SoyInfo& soy(ramen::Soy s) { return ramen::kSoy[static_cast<std::size_t>(s)]; }
}
using namespace ramen;
int main() {
 Restaurant r;
 // Where the tip shows.
 const std::string ready=cookGreeting(r,1,true,14,false);
 require(has(ready,kSoyRematchTip),"fourteen seals before Susano: the cook adds the soy tip");
 require(ready.find("Golden Chicken is waiting")<ready.find(kSoyRematchTip),"the rematch line still leads and the tip follows it");
 require(has(restaurantText(r,1,true,14,false),kSoyRematchTip),"the counter text carries the tip");
 require(!has(cookGreeting(r,1,true,13,false),kSoyRematchTip),"thirteen seals: no tip yet");
 require(!has(cookGreeting(r,1,true,14,true),kSoyRematchTip),"after Susano: the settled-city line has no tip");
 Restaurant starving; starving.diners[0].fullness=0;
 require(!has(cookGreeting(starving,1,true,14,false),kSoyRematchTip) && has(cookGreeting(starving,1,true,14,false),"starving"),"hunger still dominates at fourteen seals");
 // What the tip says matches the sauces.
 const std::string tip=kSoyRematchTip;
 require(has(tip,soy(Soy::Dark).name) && resistantDamage(Soy::Dark,100,true,false)<100,"Dark Shoyu is named and does cut fire damage");
 require(has(tip,soy(Soy::Tamari).name) && resistantDamage(Soy::Tamari,100,false,true)<100,"Tamari is named and does cut electric damage");
 require(has(tip,soy(Soy::White).name) && has(soy(Soy::White).effect,"scream stun"),"White Shoyu is named and its effect is the scream stun");
 for(const Soy s:{Soy::Dark,Soy::Tamari,Soy::White}) {
  require(soy(s).quest[0]==0,"each named sauce is a shop sauce, not a quest reward");
  require(soy(s).price==5 || soy(s).price==6,"each named sauce sells for 5 or 6 tickets, as the tip says");
 }
 // Endurance is the Bowl Builder's label, and a point of it shortens stuns.
 require(has(tip,kBuilderAttributeNames[static_cast<std::size_t>(Attribute::Endurance)]),"the tip names Endurance as the Bowl Builder labels it");
 CharacterLevel base,more; Loadout l{};
 more.attributes[static_cast<std::size_t>(Attribute::Endurance)]=3;
 require(computeBuild(more,l).stunPercent<computeBuild(base,l).stunPercent,"Endurance points shorten stuns");
 // The tip names the on-screen buttons exactly as the app labels them.
 const std::string activity=readFile(repoRoot()+"/app/src/main/java/com/ramentime/game/controllers/GameActivity.java");
 require(!activity.empty(),"GameActivity.java is readable from the test");
 require(has(tip,"SOY SAUCES") && has(activity,"setText(\"SOY SAUCES\")"),"the SOY SAUCES button is named as labeled");
 require(has(tip,"BOWL BUILDER") && has(activity,"setText(\"BOWL BUILDER\")"),"the BOWL BUILDER button is named as labeled");
 std::cout<<"soy_rematch_tip: "<<checks<<" checks passed\n";
}
