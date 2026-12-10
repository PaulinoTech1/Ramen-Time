// Interiors depth pass 3: rooms with memory. Interior and counter text
// must not claim a time, weather, or campaign state that is not true.
#include "../gameplay/ramen_shops.h"
#include "../gameplay/restaurant.h"
#include "../gameplay/miss_ramen_interior.h"
#include "../gameplay/technocopia.h"
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"interiors-depth3 assertion failed: "<<message<<"\n"; std::exit(1); } }
bool contains(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
}
int main() {
 using namespace ramen;
 // District chefs: no false time or weather claims, any hour, dry or rain.
 for(int i=0;i<kDistrictShopCount;i++) {
  for(int hour : {0,3,6,12,17,21,23}) {
   for(bool rain : {false,true}) {
    const std::string line=districtShopChefLine(i,hour,rain);
    require(!line.empty(),"every district chef speaks in every condition");
    require(line.find(kDistrictRamenShops[static_cast<std::size_t>(i)].chefName)!=std::string::npos,"the chef line names its chef");
    const bool night=hour>=22||hour<6;
    if(!night) require(!contains(line,"Quiet night"),"Dev never claims a quiet night in daytime");
    if(night||rain) require(!contains(line,"Sunlight"),"Hannah never claims sunlight at night or in rain");
    if(rain) require(!contains(line,"breeze"),"Mei never claims a park breeze in the rain");
    if(night) require(!contains(line,"breeze"),"Mei never claims a park breeze at night");
   }
  }
 }
 // The authored lines survive in the conditions they describe.
 require(contains(districtShopChefLine(6,23,false),"Quiet night"),"Dev keeps his night line at night");
 require(contains(districtShopChefLine(3,12,false),"Sunlight"),"Hannah keeps her sunlight line on a dry midday");
 require(contains(districtShopChefLine(9,12,false),"breeze"),"Mei keeps her breeze line on a dry midday");
 require(districtShopChefLine(0,12,false)==kDistrictRamenShops[0].chefLine,"condition-neutral chefs keep their authored line");
 require(districtShopChefLine(-1,12,false).empty()&&districtShopChefLine(99,12,false).empty(),"an invalid shop index speaks nothing");
 // Counter cook: the greeting remembers seals and completion, hunger still dominates.
 Restaurant r;
 require(contains(cookGreeting(r,1,true,0,false),"regulars are still talking"),"opening victory greeting unchanged early");
 require(contains(cookGreeting(r,1,true,7,false),"Seven seals"),"the cook notices halfway");
 require(!contains(cookGreeting(r,1,true,14,true),"still talking about that fight"),"after Susano the cook stops retelling the opening fight");
 require(contains(cookGreeting(r,1,true,14,true),"settled"),"after Susano the cook names the settled city");
 Restaurant starving; starving.diners[0].fullness=0;
 require(contains(cookGreeting(starving,1,true,14,true),"starving"),"hunger dominates even after completion");
 require(contains(restaurantText(r,1,true,14,true),"settled"),"restaurantText forwards campaign state");
 // June at Miss Ramen: the order greeting notices rain, night, seals, completion.
 MissRamenInterior m; require(m.beginOrder(0),"the order menu opens");
 require(contains(m.orderText(r,1,12,false,0,false),"Three bowls"),"June default greeting unchanged");
 require(contains(m.orderText(r,1,12,true,0,false),"rain"),"June notices the rain");
 require(contains(m.orderText(r,1,2,false,0,false),"Late"),"June notices the late hour");
 require(contains(m.orderText(r,1,12,false,7,false),"Seven seals"),"June notices halfway");
 require(contains(m.orderText(r,1,12,false,14,true),"settled"),"June names the settled city after Susano");
 require(contains(m.orderText(r,1,2,true,14,true),"settled"),"completion outranks weather and hour for June");
 // Technocopia rooms: lobby and floor 6 notice night and completion.
 require(contains(technocopiaLobbyLine(12,false),"elevator to floor 6"),"lobby line names the elevator by day");
 require(contains(technocopiaLobbyLine(2,false),"night"),"lobby line notices the night");
 require(contains(technocopiaLobbyLine(12,true),"settled"),"lobby line names the settled city after Susano");
 require(contains(technocopiaFloor6Line(12,false),"floor 6"),"floor 6 line names the floor by day");
 require(contains(technocopiaFloor6Line(2,false),"night"),"floor 6 line notices the night");
 require(contains(technocopiaFloor6Line(12,true),"settled"),"floor 6 line names the settled city after Susano");
 std::cout<<"interiors_depth3: "<<checks<<" checks passed\n";
 return 0;
}
