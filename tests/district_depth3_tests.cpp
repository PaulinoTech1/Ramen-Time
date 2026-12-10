// District depth pass 3: identity sign/landmark/routine reach the
// player (first-visit arrival detail, completion coda), Elm Park
// anchor wording honest. Canal 49 vs NPS 48 stays recorded.
#include <iostream>
#include <string>
#include "../gameplay/living_chatter.h"
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
static bool has(const std::string&s,const std::string&sub){return s.find(sub)!=std::string::npos;}
int main(){
 for(int i=0;i<kWorldAreas;i++){
  const auto area=static_cast<AreaId>(i);
  const auto* d=districtIdentity(area);
  const std::string first=districtArrivalDetail(area,true,false);
  require(has(first,d->signText),"first visit shows the street sign");
  require(has(first,d->landmark),"first visit names the landmark");
  require(districtArrivalDetail(area,false,false).empty(),"repeat visit before completion adds no detail");
  const std::string done=districtArrivalDetail(area,false,true);
  require(has(done,d->routine),"completion arrival names the district routine");
  require(!has(done,d->signText),"completion repeat does not re-read the sign");
  const std::string both=districtArrivalDetail(area,true,true);
  require(has(both,d->signText)&&has(both,d->routine),"first visit after completion shows sign and routine");
 }
 require(districtArrivalDetail(AreaId::Count,true,true).empty(),"no detail past last area");
 const std::string elm=areaArrivalLine(AreaId::ElmPark,false,0);
 require(!has(elm,"oldest"),"Elm Park makes no oldest-park overclaim");
 require(has(elm,"1854"),"Elm Park keeps its 1854 anchor");
 require(has(elm,"red footbridge"),"Elm Park keeps footbridge guidance");
 std::cout<<"district_depth3 "<<checks<<" checks pass\n";
}
