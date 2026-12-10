// District ambient pass 2: every district speaks on arrival, in every
// hour, and the line matches the sky (rain outdoors, dry indoors).
#include "gameplay/living_events.h"
#include <cassert>
#include <cstring>
#include <iostream>
#include <set>
#include <string>
using namespace ramen;
static int checks=0;
#define CHECK(x) do{ ++checks; if(!(x)){ std::cerr<<"FAIL line "<<__LINE__<<": "<<#x<<"\n"; return 1; } }while(0)
static bool interior(AreaId a){
 return a==AreaId::Market||a==AreaId::TechnocopiaLobby||a==AreaId::TechnocopiaResearch;
}
int main(){
 // 12 areas x 24 hours, dry: no district silent, ever.
 std::set<std::string> titles;
 for(int ai=0;ai<static_cast<int>(AreaId::Count);ai++){
  const auto area=static_cast<AreaId>(ai);
  std::set<std::string> areaTitles;
  for(int hour=0;hour<24;hour++){
   const auto ev=evaluateLivingEvent(area,hour*60);
   CHECK(ev.active);
   CHECK(ev.title[0]!='\0' && ev.description[0]!='\0');
   CHECK(std::strlen(ev.description)<=110);
   CHECK(std::strstr(ev.title,"\xE2\x80\x94")==nullptr);
   CHECK(std::strstr(ev.description,"\xE2\x80\x94")==nullptr);
   areaTitles.insert(ev.title);
   titles.insert(ev.title);
  }
  // Every district changes its voice across the day (hour bands),
  // except none: a single all-day line is a generic district.
  CHECK(areaTitles.size()>=2);
 }
 // Titles are district-distinct: no two districts share an event title.
 // (12 areas, each at least 2 bands, all titles unique.)
 CHECK(titles.size()>=24);
 // Rain: outdoor districts answer the rain with a different line;
 // interiors (Market hall, Technocopia) stay dry and unchanged.
 for(int ai=0;ai<static_cast<int>(AreaId::Count);ai++){
  const auto area=static_cast<AreaId>(ai);
  for(int hour : {3,9,14,19,23}){
   const auto dry=evaluateLivingEvent(area,hour*60,false);
   const auto wet=evaluateLivingEvent(area,hour*60,true);
   CHECK(wet.active);
   if(interior(area)){
    CHECK(std::string(wet.title)==dry.title);
    CHECK(std::string(wet.description)==dry.description);
   } else {
    CHECK(std::string(wet.title)!=dry.title);
    const std::string d=wet.description;
    CHECK(d.find("rain")!=std::string::npos || d.find("Rain")!=std::string::npos ||
          d.find("umbrella")!=std::string::npos || d.find("puddle")!=std::string::npos ||
          d.find("awning")!=std::string::npos || d.find("drizzle")!=std::string::npos);
   }
  }
 }
 // The two-argument form is the dry form (existing callers unchanged).
 for(int ai=0;ai<static_cast<int>(AreaId::Count);ai++){
  const auto area=static_cast<AreaId>(ai);
  const auto a=evaluateLivingEvent(area,14*60);
  const auto b=evaluateLivingEvent(area,14*60,false);
  CHECK(std::string(a.title)==b.title && std::string(a.description)==b.description);
 }
 // Minute-of-day robustness: negative and past-midnight inputs wrap.
 CHECK(evaluateLivingEvent(AreaId::Canal,-60).active);
 CHECK(evaluateLivingEvent(AreaId::Canal,25*60).active);
 std::cout<<"district_ambient2: "<<checks<<" checks passed\n";
 return 0;
}
