// District identity depth pass 2: arrival banners and guide landmark
// lines must not overclaim against the historical registry
// (gameplay/historical_landmarks.h), and every district arrival line
// names something distinct about that district.
#include <iostream>
#include <string>
#include "gameplay/world.h"
#include "gameplay/historical_landmarks.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // Registry honesty: Elm Park is "one of the first" purchases; the
 // arrival line must not claim oldest/first outright.
 const auto elm=areaArrivalLine(AreaId::ElmPark,false);
 require(elm.find("oldest")==std::string::npos,"Elm Park arrival does not claim oldest");
 require(elm.find("one of the first")!=std::string::npos,"Elm Park arrival says one of the first");
 require(elm.find("1854")!=std::string::npos,"Elm Park arrival keeps 1854");
 // AAS guide line matches the registry: third society, first national.
 DistrictWorld w; w.exploring=true; w.area=AreaId::NorwichStreet;
 w.visited|=(1u<<static_cast<unsigned>(AreaId::NorwichStreet));
 w.visits[static_cast<std::size_t>(AreaId::NorwichStreet)]=2;
 const auto norwich=worldText(w,1);
 require(norwich.find("oldest historical society")==std::string::npos,"AAS guide line does not claim oldest");
 require(norwich.find("first historical society in America with a national scope")!=std::string::npos,"AAS guide line states first national scope");
 // Distinctness: Market and Kelley arrivals name their own landmarks.
 const auto market=areaArrivalLine(AreaId::Market,false);
 require(market.find("Kuru Kuru Ramen Counter")!=std::string::npos,"Market arrival keeps counter direction");
 require(market.find("Smiley")!=std::string::npos,"Market arrival names the Smiley plaque");
 const auto kelley=areaArrivalLine(AreaId::KelleySquare,false);
 require(kelley.find("Stuggle Brother")!=std::string::npos,"Kelley arrival keeps the Stuggle Brother");
 require(kelley.find("three-decker")!=std::string::npos,"Kelley arrival names the three-decker row");
 // Every area arrival line is non-empty and pairwise distinct.
 for(int i=0;i<12;i++) {
  const auto a=areaArrivalLine(static_cast<AreaId>(i),false);
  require(!a.empty(),"every district arrival line is non-empty");
  for(int j=i+1;j<12;j++)
   require(a!=areaArrivalLine(static_cast<AreaId>(j),false),"district arrival lines are pairwise distinct");
 }
 // Canal locks count stays as recorded (49 in-world; Boss decision).
 const auto* canal=historicalLandmarkById("blackstone_canal");
 require(canal!=nullptr && std::string(canal->fact).find("49 granite locks")!=std::string::npos,"canal locks count unchanged pending Boss");
 std::cout<<"district_identity2 checks="<<checks<<" PASS\n";
 return 0;
}
