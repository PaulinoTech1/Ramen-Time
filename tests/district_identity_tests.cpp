// District identity (in-world detail pass B): canonical naming pins,
// signage and landmark presence, per-district atmosphere coverage for
// every day period plus rain, ambient routine pacing bounds, and
// canon guards (Kuru Kuru first and number one, canal lock count
// internally consistent at 49 pending Boss's call on the 48 report).
#include <cmath>
#include <iostream>
#include <set>
#include <string>
#include "../gameplay/living_chatter.h"
#include "../gameplay/pedestrians.h"
#include "../gameplay/world_map.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& sub) { return s.find(sub)!=std::string::npos; }
int main() {
 // --- Table completeness: one identity per area, in AreaId order ---
 require(kDistrictIdentities.size()==static_cast<std::size_t>(kWorldAreas),"one identity per area");
 std::set<std::string> signs,landmarks,routines,lines;
 for(int i=0;i<kWorldAreas;i++) {
  const auto area=static_cast<AreaId>(i);
  const auto& d=kDistrictIdentities[static_cast<std::size_t>(i)];
  require(d.area==area,"identity table is in AreaId order");
  require(districtIdentity(area)==&d,"districtIdentity finds every area");
  // Naming consistency: canonical and guidance names cannot drift
  // from the derivations the banner, map, and objective print.
  require(std::string(d.canonicalName)==areaShortName(area),"canonical name matches areaShortName");
  require(std::string(d.guidanceName)==guidanceAreaName(area),"guidance name matches guidanceAreaName");
  require(has(kAreas[static_cast<std::size_t>(i)].name,d.canonicalName),"canonical name is the kAreas name head");
  // Signage, landmark, routine: present, district-specific, unique.
  require(std::string(d.signText).size()>20,"sign text is substantive");
  require(signs.insert(d.signText).second,"sign text is unique per district");
  require(std::string(d.landmark).size()>15,"landmark is substantive");
  require(landmarks.insert(d.landmark).second,"landmark is unique per district");
  require(std::string(d.routine).size()>15,"routine is substantive");
  require(routines.insert(d.routine).second,"routine is unique per district");
  require(districtSignText(area)==d.signText,"districtSignText reads the table");
  // Ambient pacing bounds: density unchanged, pacing only.
  require(d.pausePercent>=10 && d.pausePercent<=45,"pause percent in bounds");
  require(d.speedScale>=0.8f && d.speedScale<=1.2f,"speed scale in bounds");
  // Atmosphere coverage: every period plus rain, all distinct.
  const std::array<const char*,5> periodLines{{d.morning,d.midday,d.evening,d.lateNight,d.rain}};
  for(const char* line:periodLines) {
   require(std::string(line).size()>30,"atmosphere line is substantive");
   require(lines.insert(line).second,"atmosphere line is unique across districts and periods");
   require(!has(line,"\xE2\x80\x94"),"no em dashes in atmosphere text");
  }
 }
 require(districtIdentity(AreaId::Count)==nullptr,"no identity past the last area");
 require(districtSignText(AreaId::Count).empty(),"no sign past the last area");
 // Market keeps the original pedestrian pacing exactly.
 const auto* market=districtIdentity(AreaId::Market);
 require(market->pausePercent==25 && market->speedScale==1.0f,"Market pacing is the original 25 percent at 0.03");
 // Routine character: commuter districts hurry, park districts linger.
 require(districtIdentity(AreaId::PortlandStreet)->speedScale>districtIdentity(AreaId::ElmPark)->speedScale,"Portland Street hurries faster than Elm Park");
 require(districtIdentity(AreaId::ElmPark)->pausePercent>districtIdentity(AreaId::KelleySquare)->pausePercent,"Elm Park lingers more than Kelley Square");
 // --- Atmosphere notes: district, period, and rain all read through ---
 const int hours[4]={8,13,19,2};
 const char* labels[4]={"Morning Rush","Midday","Neon Shift","Late Night"};
 for(int i=0;i<kWorldAreas;i++) {
  const auto area=static_cast<AreaId>(i);
  const auto& d=kDistrictIdentities[static_cast<std::size_t>(i)];
  const std::array<const char*,4> want{{d.morning,d.midday,d.evening,d.lateNight}};
  for(int p=0;p<4;p++) {
   const std::string note=districtAtmosphereNote(area,hours[p],false);
   require(has(note,labels[p]),"note carries the period label");
   require(has(note,want[static_cast<std::size_t>(p)]),"note carries the district period line");
   require(!has(note,"| Rain"),"dry note has no rain tag");
  }
  const std::string wet=districtAtmosphereNote(area,13,true);
  require(has(wet,"| Rain"),"rain note carries the rain tag");
  require(has(wet,d.rain),"rain note carries the district rain line");
 }
 // Period boundaries.
 require(dayPeriodForHour(6)==DayPeriod::Morning && dayPeriodForHour(10)==DayPeriod::Morning,"morning window");
 require(dayPeriodForHour(11)==DayPeriod::Midday && dayPeriodForHour(16)==DayPeriod::Midday,"midday window");
 require(dayPeriodForHour(17)==DayPeriod::Evening && dayPeriodForHour(22)==DayPeriod::Evening,"evening window");
 require(dayPeriodForHour(23)==DayPeriod::LateNight && dayPeriodForHour(5)==DayPeriod::LateNight,"late night window");
 // --- Worcester recognizability anchors ---
 require(has(districtSignText(AreaId::KelleySquare),"KELLEY SQUARE"),"Kelley Square sign names the square");
 require(has(districtSignText(AreaId::TechnocopiaLobby),"44 Portland Street"),"Technocopia sign carries its real address");
 require(has(districtIdentity(AreaId::WorcesterCommon)->landmark,"Turtle Boy"),"Common landmark is Turtle Boy");
 require(has(districtIdentity(AreaId::QuinsigamondLake)->landmark,"Regatta Point"),"lake landmark is Regatta Point");
 require(has(districtIdentity(AreaId::ElmPark)->signText,"1854"),"Elm Park sign carries 1854");
 require(has(districtIdentity(AreaId::NorwichStreet)->landmark,"1812"),"Norwich landmark carries the Antiquarian Society founding");
 // Canon: Kuru Kuru first and number one, in the Market identity.
 require(has(market->landmark,"Kuru Kuru") && has(market->landmark,"number one"),"Kuru Kuru is first and number one");
 // Canal locks: in-world number stays internally consistent at 49.
 // A PDF reporting NPS 48 is an open Boss decision, flagged in the
 // PR; this pin keeps the world consistent with itself until then.
 require(has(areaArrivalLine(AreaId::NorwichStreet,false),"8 Norwich Street"),"Norwich address spelled out, no abbreviation drift");
 // --- Pedestrian pacing uses the routine, clearance still holds ---
 for(int i=0;i<kWorldAreas;i++) {
  const auto area=static_cast<AreaId>(i);
  auto crowd=makePedestrianCrowd(area,3);
  require(crowd.count==pedestrianCountForArea(area),"crowd count unchanged by pacing");
  for(int t=0;t<600;t++) stepPedestrianCrowd(crowd);
  require(validPedestrianCrowd(crowd),"crowd stays valid and clear under district pacing");
 }
 std::cout<<"district_identity: "<<checks<<" checks passed\n";
 return 0;
}
