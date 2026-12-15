#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include "gameplay/historical_landmarks.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <sstream>
#include <utility>
// Stack (C9-2): Session is 36656 bytes, and main() declares 25 of
// them across its blocks, plus the ready-fixture return
// temporaries and one default-constructed stack temporary.
// MSVC gives each declaration its own stack slot, with no cross-scope
// reuse, so the frame totals
// over 1 MB and overflows the default 1 MB stack (0xC00000FD, zero
// output; the same binary with an 8 MB stack passes all 4006126
// checks). Heap-allocate every test Session behind a reference,
// and fill the ready fixture into the heap object instead of
// returning it by value: use sites read unchanged, destruction
// still runs at scope end, and no test semantics change. The
// in-game Session is a global, so this was never a gameplay crash.
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"world assertion failed: "<<message<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
std::string record(const std::string& p) { return "RTWORLD 6 "+std::to_string(ramen::mealHash(p))+"\n"+p; }
void rejects(const std::string& text) { ramen::DistrictWorld w; w.enter(15); const auto before=ramen::saveWorld(w); require(!ramen::loadWorld(text,w),"invalid world rejected"); require(ramen::saveWorld(w)==before,"reject transaction preserves world"); }
void cache(const ramen::DistrictWorld& w) {
 int high=0,mid=0,low=0,unloaded=0;
 const auto& def=ramen::kAreas[static_cast<std::size_t>(w.area)];
 bool adjacent[10]={}; int neighbours=0;
 for(const auto n:{def.west,def.east,def.south,def.north}) if(n!=ramen::AreaId::Count && !adjacent[static_cast<int>(n)]) { adjacent[static_cast<int>(n)]=true; neighbours++; }
 for(int id=0;id<40;id++) {
  const auto l=w.lod[static_cast<std::size_t>(id)]; high+=l==ramen::WorldLod::High; mid+=l==ramen::WorldLod::Mid; low+=l==ramen::WorldLod::Low; unloaded+=l==ramen::WorldLod::Unloaded;
  const int a=id/4;
  if(a==static_cast<int>(w.area)) continue;
  if(adjacent[a]) require(l!=ramen::WorldLod::Unloaded,"an adjacent area stays loaded while the party is next door");
  else require(l==ramen::WorldLod::Unloaded,"an area beyond adjacent stays unloaded");
 }
 // Current area: exactly one High, one Mid, one Low, one Unloaded chunk.
 // Each adjacent area: four loaded chunks, at most one Mid among them.
 require(high==1 && mid>=1 && mid<=1+neighbours && low==1+4*neighbours-(mid-1) && unloaded==37-4*neighbours,"bounded high/mid/low/unloaded residency across the current area and its neighbours");
 require(w.details[0].count==8 && w.details[1].count==2,"actual generated high versus reduced mid geometry");
 require(w.details[0].chunk/4==static_cast<int>(w.area) && (w.details[1].chunk/4==static_cast<int>(w.area) || adjacent[w.details[1].chunk/4]),"detail slots follow the two closest chunks overall, never a beyond-adjacent area");
}
void settle(ramen::DistrictWorld& w,int ticks=31) { for(int t=0;t<ticks;t++) w.step(idle(),15); }
void walkToGate(ramen::DistrictWorld& w,unsigned player=0,int side=1) {
 const auto start=w.area;
 // Grid pathfinding around the solid props (the Common fountain and
 // the boss houses are colliders now): a player steers around them,
 // so the bot does too. BFS on a 0.5 grid, recomputed each tick for
 // the lead walker; the rest of the party follows the lead.
 auto blocked=[&](float x,float z) {
  for(const auto& c:ramen::kPropColliders) { if(c.area!=w.area) continue; const float dx=x-c.x,dz=z-c.z,rr=c.r+0.45f; if(dx*dx+dz*dz<rr*rr) return true; }
  return false;
 };
 for(int t=0;t<900;t++) {
  if(w.area!=start) return;
  const auto& def=ramen::kAreas[static_cast<std::size_t>(w.area)];
  // RT-13 grid: side -2/+2 walks to the south/north gate (the tour now
  // uses cross-streets where the old chain had west/east links).
  const float gx=side==-1?def.westGateX:side==1?def.eastGateX:0.f;
  const float gz=side==-2?def.southGateZ:side==2?def.northGateZ:0.f;
  if(w.gateSide(player)==side && w.gateCooldown==0) return;
  const auto& lead=w.walkers[player];
  // BFS from lead cell to gate cell.
  constexpr int NX=29,NZ=37;
  auto cellX=[](int i){ return -7.f+0.5f*static_cast<float>(i); };
  auto cellZ=[](int j){ return -9.f+0.5f*static_cast<float>(j); };
  auto nearest=[&](float v,float lo,int n){ return std::clamp(static_cast<int>(std::lround((v-lo)/0.5f)),0,n-1); };
  const int sx=nearest(lead.x,-7.f,NX),sz=nearest(lead.z,-9.f,NZ);
  const int tx=nearest(gx,-7.f,NX),tz=nearest(gz,-9.f,NZ);
  int prev[NX*NZ]; for(int i=0;i<NX*NZ;i++) prev[i]=-2;
  int queue[NX*NZ]; int qh=0,qt=0;
  prev[sz*NX+sx]=-1; queue[qt++]=sz*NX+sx;
  const int dirs[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
  while(qh<qt) { const int cur=queue[qh++]; if(cur==tz*NX+tx) break; const int cx=cur%NX,cz=cur/NX;
   for(const auto& d:dirs) { const int nx=cx+d[0],nz=cz+d[1]; if(nx<0||nx>=NX||nz<0||nz>=NZ) continue; const int ni=nz*NX+nx; if(prev[ni]!=-2) continue; if(blocked(cellX(nx),cellZ(nz)) && ni!=tz*NX+tx) continue; prev[ni]=cur; queue[qt++]=ni; } }
  float wx=gx,wz=gz;
  if(prev[tz*NX+tx]!=-2) { int cur=tz*NX+tx; int steps=0; while(prev[cur]!=-1 && prev[cur]!=sz*NX+sx && steps<200) { cur=prev[cur]; steps++; } wx=cellX(cur%NX); wz=cellZ(cur/NX); }
  auto in=idle();
  for(unsigned i=0;i<12;i++) if((15u&(1u<<i))!=0) { const auto& q=w.walkers[i];
   const float tx2=i==player?wx:lead.x, tz2=i==player?wz:lead.z;
   in[i].x=std::clamp((tx2-q.x)/.04f,-1.f,1.f); in[i].z=std::clamp((tz2-q.z)/.04f,-1.f,1.f); }
  w.step(in,15);
 }
 std::cerr<<"walkToGate stuck: area="<<static_cast<int>(w.area)<<" side="<<side<<" player="<<player<<" pos="<<w.walkers[player].x<<","<<w.walkers[player].z<<"\n";
 require(false,"gate reachable at walking speed");
}
void cross(ramen::DistrictWorld& w,unsigned player=0) { w.step(idle(),15); auto in=idle(); in[player].interact=true; w.step(in,15); w.step(idle(),15); }
void readyInto(ramen::Session& s) { s=std::move(*std::make_unique<ramen::Session>()); s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; }
ramen::Narrative completed() { ramen::Narrative n; for(int i=0;i<6;i++) { n.emit(ramen::StoryEvent::CounterVisit); n.talk(); require(n.emit(ramen::StoryEvent::Acknowledge),"six original quest encounters complete"); } return n; }
}
int main() {
 using namespace ramen;
 require(validWorldDefinitions() && kAreas.size()==12 && kAreas[0].east==AreaId::Canal && kAreas[1].west==AreaId::Market && kAreas[1].east==AreaId::KelleySquare && kAreas[2].west==AreaId::Canal && kAreas[2].east==AreaId::Count && kAreas[7].west==AreaId::NorwichStreet && kAreas[7].east==AreaId::QuinsigamondLake && kAreas[9].west==AreaId::SouthbridgeStreet && kAreas[9].east==AreaId::ShrewsburyStreet && kAreas[4].west==AreaId::WorcesterCommon && kAreas[3].east==AreaId::PortlandStreet && kAreas[3].west==AreaId::Count && kAreas[8].east==AreaId::SouthbridgeStreet && kAreas[8].west==AreaId::ElmPark && kAreas[5].west==AreaId::Count && kAreas[6].east==AreaId::Count && kAreas[3].south==AreaId::NorwichStreet && kAreas[8].north==AreaId::WorcesterCommon && kAreas[2].north==AreaId::Count && kAreas[7].north==AreaId::PortlandStreet && kAreas[4].south==AreaId::SouthbridgeStreet,"twelve named areas: the RT-13 grid links are bidirectional and the Technocopia interiors have no street gates");
 // Living Worcester section 26 test replacement. Original assertion:
 // every kWorldShops name contains "Ramen", plus Bay State present.
 // History: the 2026-11-07 flavor pass renamed real Worcester
 // businesses to sell ramen and cycled the list as the guide's
 // "nearest ramen shop" by chunk index. Superseded by Boss doc
 // sections 4 and 6 (2026-12-14): a name containing the product
 // proves nothing, five of the eight names had no venue, and the
 // chunk cycle presented them as spatial fact. Replacement: the
 // guide text of every area, in both footer forms, contains no
 // nearest-shop claim and none of the five venue-less names. This
 // protects the semantic property (the guide never invents a
 // nearby restaurant) instead of the spelling property.
 {
  const char* venueLess[]={"BirchTree Ramen Broth Company","Bay State Ramen and Soup Room",
   "Armsby Ramen Abbey","Polar Ramen Park","Union Ramen Station"};
  for(int a=0;a<kWorldAreas;a++) for(unsigned presence:{1u,15u}) {
   DistrictWorld guide; guide.enter(15); guide.area=static_cast<AreaId>(a);
   guide.visited=4095u; guide.visits.fill(2); guide.refresh();
   const std::string text=worldText(guide,presence);
   require(text.find("Nearest ramen shop")==std::string::npos,"guide never claims a nearest ramen shop");
   for(const char* name:venueLess)
    require(text.find(name)==std::string::npos,"guide never names a venue-less shop as nearby");
  }
 }
 DistrictWorld probe; probe.enter(15); const auto probeText=worldText(probe,15);
 require(probeText.find("Woostah")!=std::string::npos && probeText.find("508")!=std::string::npos,"district signage names Woostah and the 508");
 // Historical Easter eggs (M7): the Market names its two plaques until
 // they are in the field guide (eggsFound bits 0 smiley, 1 valentines).
 require(probeText.find("Smiley plaque")!=std::string::npos && probeText.find("Valentine plaque")!=std::string::npos,"Market text names the smiley and valentine plaques");
 const auto marketEggsFound=worldText(probe,15,false,false,false,false,false,false,false,false,false,false,false,false,false,3);
 require(marketEggsFound.find("Smiley plaque")==std::string::npos && marketEggsFound.find("in the field guide")!=std::string::npos,"found plaques leave the street text");
 require(probeText.find("Worcester Public Market")!=std::string::npos,"Market area carries its ramen name");
 require(probeText.find("city of 7 Bowls")!=std::string::npos,"Woostah is the city of 7 Bowls, not Seven Hills");
 // Green Hill Park (M14): examined from the Market's center-east,
 // clear of Mara, Okafor, Silas, the Golden rematch, and both plaques.
 require(probeText.find("Green Hill Park (east)")!=std::string::npos && probeText.find("almost 500 acres")!=std::string::npos,"Market text names Green Hill Park and the almost-500 acres");
 probe.walkers[0]={2.f,0.f}; require(probe.nearGreenHillPark(0) && !probe.nearGoldenRematch(0),"the park green is the Green Hill Park examine spot");
 probe.walkers[0]={0.f,-2.f}; require(!probe.nearGreenHillPark(0),"Mara's spot is not the park examine");
 probe.walkers[0]={3.f,-2.f}; require(!probe.nearGreenHillPark(0),"Okafor's spot is not the park examine");
 probe.walkers[0]={5.f,0.f}; require(!probe.nearGreenHillPark(0),"Silas's spot is not the park examine");
 probe.walkers[0]={0.f,2.f}; require(!probe.nearGreenHillPark(0),"the Smiley plaque is not the park examine");
 probe.walkers[0]={-5.f,-2.f}; require(!probe.nearGreenHillPark(0),"the Golden rematch spot is not the park examine");
 for(const auto& l:kWorldLandmarks) {
  require(l.name!=nullptr && *l.name && l.blurb!=nullptr && *l.blurb,"every landmark has a name and a blurb");
  // H-F8: the landmark list is cut from the guide, so no landmark name
  // or blurb appears in the district text (the table itself is kept).
  require(probeText.find(l.name)==std::string::npos,"H-F8: the guide names no landmark");
  require(probeText.find(l.blurb)==std::string::npos,"H-F8: the guide carries no landmark blurb");
 }
 // (H-F8: the old "tare bar, chashu collective and stock yard are on
 // the map" check is subsumed by the loop above: those three are
 // landmark-list names, now absent from the guide like the rest.)
 DistrictWorld w; require(validWorld(w) && !w.exploring && w.area==AreaId::Market,"old-save world defaults Market");
 w.enter(15); cache(w); require(!w.travel(0,15),"no remote teleport without walking to gate");
 w.walkers[3]={1.8f,5.f}; // clear slot 2's lane: this pin measures pure walk speed, and walker separation legitimately nudges a walker who reaches a teammate (pinned separately below)
 const float x=w.walkers[2].x; auto in=idle(); in[2].x=1; for(int t=0;t<60;t++) w.step(in,15);
 require(std::abs(w.walkers[2].x-x-kWalkSpeedPerTick*60.f)<.001f && w.walkers[0].x== -1.8f,"per-slot walking uses the configured speed");
 const auto before=w.walkers[1]; in=idle(); in[1].x=1; in[1].z=1; for(int t=0;t<60;t++) w.step(in,15);
 const float dx=w.walkers[1].x-before.x,dz=w.walkers[1].z-before.z; require(std::abs(std::sqrt(dx*dx+dz*dz)-kWalkSpeedPerTick*60.f)<.001f,"normalized diagonal speed");
 const auto stop=w.walkers[0]; in=idle(); in[0].x=1; in[0].connected=false; w.step(in,15); require(w.walkers[0].x==stop.x,"disconnect freezes walker");
 in[0].connected=true; w.step(in,14); require(w.walkers[0].x==stop.x,"absent slot cannot walk"); in[0].cancel=true; w.step(in,15); require(w.walkers[0].x==stop.x,"cancelled slot cannot walk");
 in=idle(); in[0].x=std::numeric_limits<float>::quiet_NaN(); in[0].z=std::numeric_limits<float>::infinity(); w.step(in,15); require(validWorld(w) && w.walkers[0].x==stop.x,"invalid input floats neutralized");
 w.walkers[0]={0,-8.33f}; in=idle(); in[0].z=-1; for(int t=0;t<60;t++) w.step(in,15); require(w.walkers[0].z>=-8.38f,"Market counter collision blocker");
 w.walkers[0]={0,0}; walkToGate(w); cross(w); require(w.area==AreaId::Canal && w.visited==3 && w.visits[1]==1,"walking to the Market east gate and pressing Confirm travels to the Canal with persistent visit"); cache(w);
 // nearGate still reads the gate zone: park at the Canal west gate with
 // the travel cooldown running, so standing there does not bounce back.
 w.walkers[0]={-6.5f,0}; require(w.nearGate(0),"the Canal west gate reads as a gate while the cooldown runs"); require(w.gateCooldown>0,"the travel cooldown is still running at the parked gate");
 require(worldText(w,15).find("BURIED canal")!=std::string::npos,"geography labels do not invent existing open canal");
 // Historical Easter eggs (M7): the Canal names the buried-canal marker
 // until it is found (eggsFound bit 5).
 require(worldText(w,15).find("Blackstone Canal marker")!=std::string::npos,"Canal text names the Blackstone Canal marker");
 require(worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,32).find("Blackstone Canal marker")==std::string::npos,"a found canal marker leaves the street text");
 // Blackstone Canal (Historical M12): the Harding Street trace names
 // the buried canal and is the canal examine spot.
 require(worldText(w,15).find("Blackstone Canal trace")!=std::string::npos,"Canal text names the Blackstone Canal trace");
 w.walkers[0]={-5.f,2.f}; require(w.nearBlackstoneCanal(0) && !w.nearBrothLab(0) && !w.nearPressureHouse(0),"the Harding Street trace is the canal examine spot");
 w.walkers[0]={-5.f,-2.f}; require(!w.nearBlackstoneCanal(0),"the broth lab is not the canal examine");
 w.walkers[0]={3.f,2.f}; require(!w.nearBlackstoneCanal(0),"Vance is not the canal examine");
 w.walkers[0]={0.f,2.f}; require(!w.nearBlackstoneCanal(0),"Priya is not the canal examine");
 w.walkers[0]={0.f,-2.f}; require(!w.nearBlackstoneCanal(0),"the canal marker is not the canal examine");
 walkToGate(w,3,-1); cross(w,3); require(w.area==AreaId::Market && w.visits[0]==2,"fourth player returns party to Market"); cache(w);
 // A held Confirm at a gate does not travel on its own: the travel
 // cooldown blocks the return while it runs, and crossing needs a
 // fresh Confirm press after a release.
 walkToGate(w); cross(w); w.walkers[0]={-6.5f,0}; in=idle(); in[0].interact=true; for(int t=0;t<26;t++) w.step(in,15); require(w.area==AreaId::Canal,"held interact inside the travel cooldown never retriggers"); w.step(in,15); require(w.area==AreaId::Canal,"a held Confirm after the cooldown still does not travel"); w.step(idle(),15); in=idle(); in[0].interact=true; for(int t=0;t<40 && w.area==AreaId::Canal;t++) { if(w.gateCooldown==0 && !w.confirmHeld[0]) { auto go=idle(); go[0].interact=true; w.step(go,15); } else w.step(idle(),15); } require(w.area==AreaId::Market,"a fresh Confirm press after the cooldown travels");
 // Southbridge Street (Historical Worcester M2): east of Kelley Square.
 walkToGate(w); cross(w); require(w.area==AreaId::Canal,"Market to Canal again");
 walkToGate(w); cross(w); require(w.area==AreaId::KelleySquare,"Canal to Kelley Square");
 // Historical Easter eggs (M7): Kelley Square names the three-decker row
 // until it is found (eggsFound bit 6).
 require(worldText(w,15).find("Three-decker row")!=std::string::npos,"Kelley Square text names the three-decker row");
 require(worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,64).find("Three-decker row")==std::string::npos,"a found three-decker row leaves the street text");
 // RT-13 grid: Kelley Square no longer has an east gate; Southbridge
 // Street is reached south to Shrewsbury Street, then west past the lake.
 walkToGate(w,0,-2); cross(w); require(w.area==AreaId::ShrewsburyStreet,"Kelley Square south to Shrewsbury Street");
 walkToGate(w,0,-1); cross(w); require(w.area==AreaId::QuinsigamondLake,"Shrewsbury Street west to the lake");
 walkToGate(w,0,-1); cross(w); require(w.area==AreaId::SouthbridgeStreet && w.visited==1671 && w.visits[7]==1,"the lake west to Southbridge Street with persistent visit");
 const auto southText=worldText(w,15);
 require(southText.find("Miss Ramen")!=std::string::npos && southText.find("Hurricane Betty's")!=std::string::npos,"Southbridge text names both establishments");
 require(southText.find(kHurricaneBettysSlogan)!=std::string::npos,"the Betty's slogan is exact on the street");
 require(southText.find("Press Confirm to examine it.")!=std::string::npos,"Southbridge text offers the exterior examine by default");
 require(southText.find("Totality wall")!=std::string::npos && southText.find("Press Confirm to examine the wall.")!=std::string::npos,"Southbridge text names the Totality wall (M3)");
 const auto southEnterable=worldText(w,15,false,false,false,false,false,false,false,true);
 require(southEnterable.find("Press Confirm to enter Miss Ramen.")!=std::string::npos && southEnterable.find("door stands open")!=std::string::npos,"once the exterior is complete the street offers entry (M4)");
 const auto southBettys=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,true);
 require(southBettys.find("Press Confirm to step inside.")!=std::string::npos && southBettys.find("Hurricane Betty's")!=std::string::npos,"once the Betty's exterior is complete the street offers entry (M5)");
 w.walkers[0]={-5.f,-2.f}; require(w.nearMissRamen(0) && !w.nearHurricaneBettys(0),"Miss Ramen spot is the west side");
 w.walkers[0]={5.f,-2.f}; require(w.nearHurricaneBettys(0) && !w.nearMissRamen(0),"Hurricane Betty's spot is the east side");
 w.walkers[0]={0,0}; require(!w.nearMissRamen(0) && !w.nearHurricaneBettys(0),"mid-street is neither establishment");
 w.walkers[0]={0.f,-2.f}; require(w.nearTotalityWall(0) && !w.nearMissRamen(0) && !w.nearHurricaneBettys(0),"Totality wall spot is the center");
 w.walkers[0]={0.f,2.f}; require(!w.nearTotalityWall(0),"four units south is not near the wall");
 walkToGate(w,0,1); cross(w,0); require(w.area==AreaId::QuinsigamondLake,"Southbridge Street returns east to the lake");
 // Norwich Street (Broth Walkers): west of Worcester Common, the west end
 // of the chain. Market -> Portland -> Common -> Norwich, then back east.
 walkToGate(w,0,2); cross(w,0); require(w.area==AreaId::Market,"the lake returns north to Market");
 walkToGate(w,0,-1); cross(w,0); require(w.area==AreaId::PortlandStreet,"Market returns west to Portland Street");
 // Historical Easter eggs (M7): Portland Street names the Salisbury
 // Mansion marker until it is found (eggsFound bit 4).
 require(worldText(w,15).find("Salisbury Mansion marker")!=std::string::npos,"Portland Street text names the Salisbury Mansion marker");
 require(worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,16).find("Salisbury Mansion marker")==std::string::npos,"a found mansion marker leaves the street text");
 // Union Station (Historical Worcester M10): examined from Portland
 // Street's east side north, clear of the ledger office, the Salisbury
 // marker, and the east gate.
 require(worldText(w,15).find("Union Station (east)")!=std::string::npos && worldText(w,15).find("opened 1911")!=std::string::npos,"Portland Street text names Union Station and the 1911 opening");
 w.walkers[0]={5.f,-2.f}; require(w.nearUnionStation(0) && !w.nearLedgerOffice(0),"the station side is the Union Station examine spot");
 w.walkers[0]={2.f,-2.f}; require(!w.nearUnionStation(0),"the Salisbury Mansion marker is not the station examine");
 w.walkers[0]={-5.f,2.f}; require(w.nearLedgerOffice(0) && !w.nearUnionStation(0),"the ledger office side is not the station examine");
 w.walkers[0]={0.f,0.f}; require(!w.nearUnionStation(0),"the street center is not the station examine");
 // Technocopia (Day 3 G4): the makerspace entrance on Portland Street's
 // north side, centred on the doorway stoop at (2,-6.8); the lobby exit
 // (left) and elevator (right) are the frozen interior triggers.
 w.walkers[0]={2.f,-9.28f}; require(w.nearTechnocopiaEntrance(0) && !w.nearUnionStation(0),"in front of the glass doorway is the Technocopia entrance");
 w.walkers[0]={2.f,-2.f}; require(!w.nearTechnocopiaEntrance(0),"the Salisbury Mansion marker is not the Technocopia entrance");
 w.walkers[0]={5.f,-2.f}; require(!w.nearTechnocopiaEntrance(0),"Union Station is not the Technocopia entrance");
 w.walkers[0]={0.f,0.f}; require(!w.nearTechnocopiaEntrance(0),"the street center is not the Technocopia entrance");
 // Placement rule: the entry centre is more than 2.0 from every other
 // Portland trigger centre (Salisbury 4.80, Union Station 5.66, rail
 // platform 9.30, ledger office 11.24, lantern house 8.49, gates 8.15+).
 {
  const float ex=kTechnocopiaEntranceX,ez=kTechnocopiaEntranceZ;
  auto d2=[&](float x,float z) { const float dx=ex-x,dz=ez-z; return dx*dx+dz*dz; };
  require(d2(2.f,-2.f)>4.f && d2(5.f,-2.f)>4.f && d2(5.f,2.f)>4.f && d2(-5.f,2.f)>4.f && d2(-5.f,-2.f)>4.f,"the entry centre clears every Portland landmark, plaque, and boss trigger by more than 2.0");
  require(d2(6.5f,0.f)>4.f && d2(-6.5f,0.f)>4.f && d2(0.f,9.28f)>4.f,"the entry centre clears every Portland gate by more than 2.0");
  require(d2(2.f,-2.f)>63.67f && d2(2.f,-2.f)<63.69f,"the entry centre sits exactly 7.98 from the Salisbury marker");
 }
 // The entry, exit, and elevator functions refuse the wrong state.
 {
  DistrictWorld closed; // never entered: not exploring
  require(!closed.enterTechnocopiaLobby(15),"entry needs exploration");
  require(!closed.takeElevator(15),"the elevator needs exploration");
  require(!closed.exitTechnocopia(15),"the exit needs exploration");
 }
 // The lobby exit and elevator triggers, and the floor 6 elevator.
 w.area=AreaId::TechnocopiaLobby;
 w.walkers[0]={-5.f,0.f}; require(w.nearTechnocopiaExit(0) && !w.nearTechnocopiaElevator(0),"the lobby's west side is the exit");
 w.walkers[0]={5.f,0.f}; require(w.nearTechnocopiaElevator(0) && !w.nearTechnocopiaExit(0),"the lobby's east side is the elevator");
 w.area=AreaId::TechnocopiaResearch;
 w.walkers[0]={5.f,0.f}; require(w.nearTechnocopiaElevator(0),"floor 6 shares the elevator trigger");
 w.walkers[0]={-5.f,0.f}; require(!w.nearTechnocopiaExit(0) && !w.nearTechnocopiaElevator(0),"floor 6 has no exit trigger on its west side");
 // No gate travel fires inside the interiors: the lobby has no gates.
 {
  DistrictWorld inner; inner.enter(15); inner.area=AreaId::TechnocopiaLobby; inner.visited|=(1u<<5u); inner.visits[5]=1;
  inner.walkers[0]={5.f,0.f};
  auto go=idle(); go[0].interact=true; inner.step(go,15);
  require(inner.area==AreaId::TechnocopiaLobby,"pressing interact at the lobby elevator does not travel");
  require(validWorld(inner),"the world stays valid inside the lobby");
 }
 w.area=AreaId::PortlandStreet; // restore: the walk west continues from Portland Street
 walkToGate(w,0,-1); cross(w,0); require(w.area==AreaId::WorcesterCommon,"Portland Street returns west to the Common");
 // Historical Easter eggs (M7): the Common names its three markers until
 // they are found (eggsFound bits 2 convention, 3 fountain plaque, 7 Elm Park).
 const auto commonText=worldText(w,15);
 require(commonText.find("1850 convention marker")!=std::string::npos && commonText.find("Burnside Fountain plaque")!=std::string::npos && commonText.find("Elm Park marker")!=std::string::npos,"Common text names the convention, fountain, and Elm Park markers");
 const auto commonEggsFound=worldText(w,15,false,false,false,false,false,false,false,false,false,false,false,false,false,140);
 require(commonEggsFound.find("1850 convention marker")==std::string::npos && commonEggsFound.find("Burnside Fountain plaque")==std::string::npos && commonEggsFound.find("Elm Park marker")==std::string::npos && commonEggsFound.find("in the field guide")!=std::string::npos,"found Common markers leave the street text");
 // Worcester Common itself (M9): examined from the City Hall steps on
 // the west side north, clear of Turtle Boy, the glass garden, the
 // truffle house, and the Convergence circle.
 require(commonText.find("City Hall steps")!=std::string::npos && commonText.find("since 1669")!=std::string::npos && commonText.find("Press Confirm to examine it.")!=std::string::npos,"Common text names the City Hall steps and the 1669 green");
 w.walkers[0]={-5.f,-2.f}; require(w.nearWorcesterCommon(0) && !w.nearTruffleHouse(0) && !w.nearConvergenceCircle(0),"the City Hall steps are the Common examine spot");
 w.walkers[0]={-5.f,2.f}; require(w.nearTruffleHouse(0) && !w.nearWorcesterCommon(0),"the truffle house side is not the Common examine");
 w.walkers[0]={5.f,-2.f}; require(w.nearConvergenceCircle(0) && !w.nearWorcesterCommon(0),"the Convergence circle side is not the Common examine");
 w.walkers[0]={0.f,0.f}; require(!w.nearWorcesterCommon(0),"Turtle Boy at the center is not the Common examine");
 // Mechanics Hall (M11): examined from the Common's north-center-east,
 // clear of Turtle Boy, the Convention marker, the Burnside plaque, and
 // the Convergence circle.
 require(commonText.find("Mechanics Hall (east)")!=std::string::npos && commonText.find("built 1857")!=std::string::npos,"Common text names Mechanics Hall and the 1857 hall");
 w.walkers[0]={2.f,-2.f}; require(w.nearMechanicsHall(0) && !w.nearWorcesterCommon(0) && !w.nearConvergenceCircle(0),"the hall side is the Mechanics Hall examine spot");
 w.walkers[0]={-2.f,-2.f}; require(!w.nearMechanicsHall(0),"the convention marker is not the hall examine");
 w.walkers[0]={2.f,1.f}; require(!w.nearMechanicsHall(0),"the Burnside plaque is not the hall examine");
 w.walkers[0]={0.f,0.f}; require(!w.nearMechanicsHall(0),"Turtle Boy at the center is not the hall examine");
 // Bancroft Tower (M13): examined from the Common's west side center,
 // clear of Turtle Boy, the Elm Park marker, the Common examine, and
 // the truffle house.
 require(commonText.find("Bancroft Tower (west)")!=std::string::npos && commonText.find("built 1900")!=std::string::npos,"Common text names Bancroft Tower and the 1900 tower");
 w.walkers[0]={-4.f,0.f}; require(w.nearBancroftTower(0) && !w.nearWorcesterCommon(0) && !w.nearTruffleHouse(0),"the tower side is the Bancroft Tower examine spot");
 w.walkers[0]={-2.f,2.f}; require(!w.nearBancroftTower(0),"the Elm Park marker is not the tower examine");
 w.walkers[0]={0.f,0.f}; require(!w.nearBancroftTower(0),"Turtle Boy at the center is not the tower examine");
 w.walkers[0]={-5.f,-2.f}; require(!w.nearBancroftTower(0),"the Common examine is not the tower examine");
 w.walkers[0]={-5.f,2.f}; require(!w.nearBancroftTower(0),"the truffle house is not the tower examine");
 walkToGate(w,0,-2); cross(w,0); require(w.area==AreaId::NorwichStreet && w.visited==1951 && w.visits[8]==1,"Common south to Norwich Street (Foster Street) with persistent visit");
 const auto norwichText=worldText(w,15);
 require(norwichText.find("Norwich Street")!=std::string::npos && norwichText.find("Dead City")!=std::string::npos,"Norwich text names the street and the filming history");
 // American Antiquarian Society (M14): examined from Norwich Street's
 // north-center, clear of the east gate. A separate probe world: the
 // main walker must keep walking from its arrival spot, because the
 // arrival gate cooldown only expires over the full walk to the gate.
 require(norwichText.find("American Antiquarian Society (north)")!=std::string::npos && norwichText.find("1812")!=std::string::npos,"Norwich text names the Antiquarian Society and 1812");
 DistrictWorld hallProbe; hallProbe.enter(15); hallProbe.area=AreaId::NorwichStreet;
 hallProbe.walkers[0]={0.f,-2.f}; require(hallProbe.nearAntiquarianSociety(0),"the hall side is the Antiquarian Society examine spot");
 hallProbe.walkers[0]={6.5f,0.f}; require(!hallProbe.nearAntiquarianSociety(0),"the east gate is not the hall examine");
 walkToGate(w,0,2); cross(w); require(w.area==AreaId::WorcesterCommon,"Norwich Street returns north to the Common");
 walkToGate(w); cross(w); require(w.area==AreaId::PortlandStreet,"Common returns east to Portland Street");
 walkToGate(w); cross(w); require(w.area==AreaId::Market,"Portland Street returns east to Market");
 // A v3 record (seven visit counts) migrates: Southbridge starts unvisited.
 {
  std::ostringstream v3p; v3p.imbue(std::locale::classic()); v3p<<std::setprecision(std::numeric_limits<float>::max_digits10);
  v3p<<"1 1 3 1 1 0 0 0 0 0"; DistrictWorld old; old.enter(15); for(int i=0;i<4;i++) v3p<<' '<<old.walkers[static_cast<std::size_t>(i)].x<<' '<<old.walkers[static_cast<std::size_t>(i)].z; /* v3 holds 4 walkers */ for(int i=0;i<4;i++) v3p<<" 1";
  const auto v3="RTWORLD 3 "+std::to_string(mealHash(v3p.str()))+"\n"+v3p.str();
  DistrictWorld migrated; require(loadWorld(v3,migrated),"a v3 world record still loads");
  require(migrated.area==AreaId::Canal && migrated.visits[7]==0 && (migrated.visited&128u)==0 && migrated.visits[8]==0 && (migrated.visited&256u)==0 && migrated.visits[9]==0 && (migrated.visited&512u)==0,"v3 migration leaves Southbridge and Norwich Streets and Quinsigamond Lake unvisited");
  require(saveWorld(migrated).rfind("RTWORLD 8 ",0)==0,"a migrated world re-saves as version 8");
 }
 // A v4 record (eight visit counts) migrates: Norwich Street starts unvisited.
 {
  std::ostringstream v4p; v4p.imbue(std::locale::classic()); v4p<<std::setprecision(std::numeric_limits<float>::max_digits10);
  v4p<<"1 1 3 1 1 0 0 0 0 0 0"; DistrictWorld old; old.enter(15); for(int i=0;i<4;i++) v4p<<' '<<old.walkers[static_cast<std::size_t>(i)].x<<' '<<old.walkers[static_cast<std::size_t>(i)].z; for(int i=0;i<4;i++) v4p<<" 1";
  const auto v4="RTWORLD 4 "+std::to_string(mealHash(v4p.str()))+"\n"+v4p.str();
  DistrictWorld migrated; require(loadWorld(v4,migrated),"a v4 world record still loads");
  require(migrated.area==AreaId::Canal && migrated.visits[8]==0 && (migrated.visited&256u)==0 && migrated.visits[9]==0 && (migrated.visited&512u)==0,"v4 migration leaves Norwich Street and Quinsigamond Lake unvisited");
  require(saveWorld(migrated).rfind("RTWORLD 8 ",0)==0,"a v4-migrated world re-saves as version 8");
 }
 // A v5 record (nine visit counts) migrates: Quinsigamond Lake starts unvisited.
 {
  std::ostringstream v5p; v5p.imbue(std::locale::classic()); v5p<<std::setprecision(std::numeric_limits<float>::max_digits10);
  v5p<<"1 1 3 1 1 0 0 0 0 0 0 0"; DistrictWorld old; old.enter(15); for(int i=0;i<4;i++) v5p<<' '<<old.walkers[static_cast<std::size_t>(i)].x<<' '<<old.walkers[static_cast<std::size_t>(i)].z; for(int i=0;i<4;i++) v5p<<" 1";
  const auto v5="RTWORLD 5 "+std::to_string(mealHash(v5p.str()))+"\n"+v5p.str();
  DistrictWorld migrated; require(loadWorld(v5,migrated),"a v5 world record still loads");
  require(migrated.area==AreaId::Canal && migrated.visits[9]==0 && (migrated.visited&512u)==0,"v5 migration leaves Quinsigamond Lake unvisited");
  require(saveWorld(migrated).rfind("RTWORLD 8 ",0)==0,"a v5-migrated world re-saves as version 8");
 }
 const auto saved=saveWorld(w); DistrictWorld restored; require(loadWorld(saved,restored) && saveWorld(restored)==saved,"area positions visits roundtrip"); cache(restored);
 const auto worldBefore=saveWorld(restored); restored.unload(); for(const auto& slot:restored.details) require(slot.chunk== -1 && slot.count==0,"detail payload actually evicted"); require(saveWorld(restored)==worldBefore,"eviction never deletes persistent records"); restored.refresh(15); cache(restored);
 for(auto& p:restored.walkers) p={-6,-3}; restored.refresh(15); const int near=restored.details[0].chunk; for(auto& p:restored.walkers) p={6,3}; restored.refresh(15); require(restored.details[0].chunk!=near,"walking focus selects different high-detail chunk"); cache(restored);
 rejects(""); rejects(std::string(1025,'x')); rejects("RTWORLD 7 0\n0");
 for(const char* p:{"2 0 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","1 2 3 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","0 1 3 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","1 1 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","1 0 5 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","1 0 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","1 1 3 1 -1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","1 1 3 1 100001 0 0 0 0 0 0 0 0 0 0 0 0 0 0 1 1 1 1","1 0 1 1 0 0 0 0 0 0 0 8 0 0 0 0 0 0 0 1 1 1 1","1 0 1 1 0 0 0 0 0 0 0 0 4 0 0 0 0 0 0 1 1 1 1","1 0 1 1 0 0 0 0 0 0 0 nan 0 0 0 0 0 0 0 1 1 1 1","1 0 1 1 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 trailing","1 0 1 1 0 0 0"}) rejects(record(p));
 for(std::size_t i=0;i<saved.size();i++) { auto bad=saved; bad[i]=bad[i]=='8'?'7':'8'; rejects(bad); }
 auto future=saved; future[8]='9'; rejects(future);
 HEAP_SESSION(fresh); require(!fresh.beginExploration(15),"opening cannot be bypassed"); fresh.opening=MarketOpening::afterOrder(); require(!fresh.beginExploration(15),"live fight cannot be bypassed");
 HEAP_SESSION(s); readyInto(s); s.story=completed(); s.cat.relationships[1].trust=65; s.cat.customerShared=true; require(s.cat.adopt(1,s.story)==CatResult::Adopted,"adoption fixture"); s.meal.diners[2].tray[1]=1; s.weather.phase=WeatherPhase::Rain; s.weather.wetness=777;
 s.story.talk(); require(!s.beginExploration(15),"cannot drop active customer dialogue"); s.story.close(); s.cat.menuOpen=true; require(!s.beginExploration(15),"cannot drop active cat menu"); s.cat.close();
 require(s.beginExploration(15),"postfight walking opens"); const auto arena=saveArenaState(s.arena),story=saveNarrative(s.story),meal=saveMealState(s.meal),cat=saveCat(s.cat); Weather expected=s.weather;
 auto cancelled=idle(); cancelled[0].cancel=true; s.prepareArenaFrame(cancelled,1); require(saveArenaState(s.arena)==arena,"world input/presence routing freezes encounter checkpoint even when controllers join/disconnect");
 // Session ownership keeps persistent actors and checkpoint data out of disposable chunk caches.
 for(int t=0;t<1200;t++) { auto input=idle(); input[0].x=t<600?1.f:-1.f; s.step(input,15); expected.step(); if(t%30==0) s.world.unload(); s.world.refresh(15); require(saveArenaState(s.arena)==arena,"unload retains complete three-phase fight checkpoint"); require(saveNarrative(s.story)==story && saveMealState(s.meal)==meal && saveCat(s.cat)==cat,"unload retains story food hunger cat trust/adoption"); require(saveWeather(s.weather)==saveWeather(expected),"weather continues once per walking tick"); }
 s.world.walkers[0]={6.5f,0}; s.world.gateCooldown=0; s.step(idle(),15); in=idle(); in[0].interact=true; s.step(in,15); require(s.world.area==AreaId::Canal,"Session travel wired"); require(!s.openCounter() && !s.openCat(),"Market-only interactions blocked in Canal");
 const auto worldSave=saveWorld(s.world); HEAP_SESSION(copy); readyInto(copy); require(loadArenaState(arena,copy.arena) && loadOpeningState(saveOpeningState(s.opening),copy.opening),"arena/opening records alongside world"); require(loadNarrative(story,copy.story) && loadMealState(meal,copy.meal) && loadCat(cat,copy.cat) && loadWeather(saveWeather(s.weather),copy.weather),"all prior records alongside world"); copy.beginWorldRestore(); require(copy.restoreWorldState(worldSave),"valid Canal world restore"); require(copy.world.area==AreaId::Canal && copy.cat.adopter==1 && copy.story.complete(),"restored unloaded Market still owns adopted cat/customer"); cache(copy.world);
 HEAP_SESSION(bad); readyInto(bad); bad.opening=MarketOpening{}; require(!bad.restoreWorldState(worldSave),"cannot restore exploration over opening"); bad=std::move(*std::make_unique<Session>()); bad.opening=MarketOpening::afterOrder(); require(!bad.restoreWorldState(worldSave),"cannot restore exploration over combat"); readyInto(bad); bad.openCounter(); require(!bad.restoreWorldState(worldSave),"cannot restore exploration over counter");
 walkToGate(copy.world,0,-1); copy.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].defeated=true; copy.refreshGateGuards(); // the Canal west return is guarded by the Tonkotsu Titan (gate-guard feature): the return leg defeats it first, so the restaurant-reconnect assertion keeps its meaning
 cross(copy.world); require(copy.world.area==AreaId::Market && copy.openCounter() && !copy.world.exploring,"return reconnects Market restaurant"); require(copy.cat.adopter==1 && copy.story.complete() && copy.weather.raining() && copy.catWeather()==CatWeather::Calm,"Market indoor cat sheltered while weather record and quest stay linked");
 require(copy.openCat() && catText(copy.cat,copy.story,15,copy.catWeather()).find(kCatSafetyNotice)!=std::string::npos,"exact feeding notice remains after reload"); copy.cat.close();
 // A restored counter visit can make several story branches eligible.
 // Resolve them through input before exercising travel again.
 for(std::size_t drain=0; drain<kStoryQuestOrder.size() && storyPendingQuest(copy.quests,copy.story.visits,StoryTrigger::Counter)!=-1; drain++) {
  copy.step(idle(),15);
  auto choose=idle(); choose[0].interact=true; copy.step(choose,15);
 }
 copy.meal.counterOpen=false; require(copy.beginExploration(15),"walk again"); copy.restartFight(15); require(!copy.world.exploring && copy.world.area==AreaId::Market && copy.cat.adopter==1,"explicit rematch unloads world without losing adoption");
 // --- Day 3 G1+G7: the exploration guide is live session state, not a
 // snapshot. explorationGuideText() is the single derivation the worldText
 // JNI falls back to; these are the adversarial transitions the
 // defect-discovery rule demands: area change, boss defeat, egg pickup,
 // endgame progression, door opening, walker arrival, gate proximity.
 // A stale guide would name a beaten boss as a challenge, a found plaque
 // as unread, or gates for the area the player just left.
 {
  HEAP_SESSION(snr); snr.world.enter(1);
  const auto market=snr.explorationGuideText(1);
  // Day 3 G9/G10: a fresh session prepends the opening-step line (Batch
  // E: the None phase names the counter) and the first-time hints; with
  // both hints cleared the guide is the opening line plus the clock
  // line plus the default world text.
  require(market=="Next: Order at the counter.\nPress Confirm (X) to continue.\n"+snr.hintLines()+"\n"+clockText(snr.clock)+"\n"+worldText(snr.world,1),"a fresh session's guide is the opening line plus the hints plus the clock line plus the default world text");
  snr.scooterMountedThisSession=true; snr.mapOpenedThisSession=true;
  require(snr.explorationGuideText(1)=="Next: Order at the counter.\nPress Confirm (X) to continue.\n"+clockText(snr.clock)+"\n"+worldText(snr.world,1),"with both hints cleared the guide is the opening line plus the clock line plus the default world text");
  require(market.find("WALKING | Worcester Public Market")!=std::string::npos,"the guide names the area");
  require(market.find("East gate (right, stone arch): ???.")!=std::string::npos,"D7-4: the guide names ??? for the unvisited east gate destination");
  require(market.find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fresh guide names no undiscovered boss challenge (C2)");
  require(market.find("Square to challenge")==std::string::npos && market.find("Square to examine")==std::string::npos && market.find("Square to read")==std::string::npos,"no guide challenge/examine/read line still names Square");
  require(market.find("Kuru Kuru Ramen Counter is the centre stall")!=std::string::npos && market.find("press Collect to open the counter")!=std::string::npos,"the arrival line names the venue and the Collect press");
  require(market.find("Smiley plaque (center)")!=std::string::npos && market.find("Valentine plaque (east)")!=std::string::npos,"the guide names both unread plaques");
  require(market.find("quiet now")==std::string::npos,"nothing is quiet before any victory");
  require(market.find(" walking")!=std::string::npos && market.find("AT GATE")==std::string::npos,"the guide shows the walker away from any gate");
  // C2: the challenge lines below need their bosses discovered.
  snr.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true;
  snr.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].discovered=true;
  snr.bossProgress.bosses[static_cast<std::size_t>(BossId::BrothBroker)].discovered=true;
  // Area change: the guide follows the player and drops Market-only lines.
  snr.world.area=AreaId::Canal; snr.world.refresh(1);
  const auto canal=snr.explorationGuideText(1);
  require(canal.find("Canal District")!=std::string::npos,"the guide follows the player to the Canal");
  require(canal.find("Broth Broker")==std::string::npos,"the Canal guide drops the Market-only Broker line");
  require(canal.find("Pressure house (east): the Kettle Warden enforces the three-ajitama rule here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")!=std::string::npos,"the Canal guide offers the Warden challenge");
  require(canal.find("Blackstone Canal marker")!=std::string::npos,"the Canal guide names the unread canal marker");
  snr.world.area=AreaId::ShrewsburyStreet; snr.world.refresh(1);
  require(snr.explorationGuideText(1).find("Broth Broker")!=std::string::npos,"entering Shrewsbury Street shows the Broker line");
  // Boss defeat flips only that boss's line.
  snr.world.area=AreaId::Canal; snr.world.refresh(1);
  snr.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated=true;
  const auto canalQuiet=snr.explorationGuideText(1);
  require(canalQuiet.find("Pressure house (east): quiet now. The Kettle Warden is beaten")!=std::string::npos,"a beaten Warden goes quiet");
  require(canalQuiet.find("Kettle Warden enforces the three-ajitama rule here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")==std::string::npos,"a beaten Warden offers no challenge");
  require(canalQuiet.find("Tonkotsu Titan stirs the underground laboratory here. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.")!=std::string::npos,"defeating one boss leaves the other challenge standing");
  snr.bossProgress.bosses[static_cast<std::size_t>(BossId::TonkotsuTitan)].defeated=true;
  require(snr.explorationGuideText(1).find("press Confirm to step inside, walk to the counter, and order")==std::string::npos,"a fully liberated Canal offers no challenge");
  // Egg pickup flips only that plaque's line.
  HEAP_SESSION(e); e.world.enter(1);
  require(e.explorationGuideText(1).find("Smiley plaque (center)")!=std::string::npos,"the smiley plaque is named until found");
  e.easterEggs.found[0]=true;
  const auto oneEgg=e.explorationGuideText(1);
  require(oneEgg.find("Smiley plaque (center)")==std::string::npos,"a found smiley plaque leaves the guide");
  require(oneEgg.find("Valentine plaque (east)")!=std::string::npos,"one found plaque leaves the other named");
  e.easterEggs.found[1]=true;
  require(e.explorationGuideText(1).find("Plaques: the smiley and the valentine are in the field guide.")!=std::string::npos,"both found plaques become one field-guide line");
  e.world.area=AreaId::Canal; e.world.refresh(1);
  e.easterEggs.found[5]=true;
  const auto canalEgg=e.explorationGuideText(1);
  require(canalEgg.find("Plaques: the canal marker is in the field guide.")!=std::string::npos && canalEgg.find("Blackstone Canal marker: 45 miles")==std::string::npos,"a found canal marker leaves the guide");
  // Endgame progression: rematch, Convergence, secret gate, Susano, in order.
  HEAP_SESSION(g); g.world.enter(1);
  for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") g.bossProgress.bosses[static_cast<std::size_t>(def.id)].defeated=true;
  require(g.explorationGuideText(1).find("All fourteen seals are collected.\nStep inside the Kuru Kuru Ramen Counter and press Confirm to step inside, walk to the counter, and order The Four-Ajitama Bowl for the final rematch.")!=std::string::npos,"fourteen seals open the final rematch in the guide");
  g.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)].defeated=true;
  const auto rematchDone=g.explorationGuideText(1);
  require(rematchDone.find("The Golden Chicken is beaten, but it returns for a rematch. Step inside the Kuru Kuru Ramen Counter and press Confirm to step inside, walk to the counter, and order The Four-Ajitama Bowl again.")!=std::string::npos,"a beaten Golden Chicken still offers its rematch");
  require(rematchDone.find("All fourteen seals are collected.\nStep inside the Kuru Kuru Ramen Counter and press Confirm to step inside, walk to the counter, and order The Four-Ajitama Bowl for the final rematch.")==std::string::npos,"the rematch line replaces the first-rematch line after defeat");
  g.world.area=AreaId::WorcesterCommon; g.world.refresh(1);
  require(g.explorationGuideText(1).find("Convergence circle (east): fourteen seals, one bowl. Press Confirm to begin the Ramen Convergence.")!=std::string::npos,"the completed campaign offers the Convergence in the guide");
  g.convergence.complete=true;
  const auto convDone=g.explorationGuideText(1);
  require(convDone.find("Convergence circle (east): fourteen seals rest here now. Limitless Ajitama is awake.")!=std::string::npos,"a completed Convergence rests in the guide");
  require(convDone.find("Press Confirm to begin the Ramen Convergence")==std::string::npos,"a completed Convergence offers no ritual");
  g.convergence.complete=false; g.domain.domainUnlocked=true; g.domain.domainActivatedOnFinalGolden=true; g.domain.domainLastSpentDay=1;
  const auto gateOpen=g.explorationGuideText(1);
  require(gateOpen.find("Convergence circle (east): the secret gate stands open where no gate was. Press Confirm to face the choice.")!=std::string::npos,"the open secret gate is named in the guide");
  g.bossProgress.susanoDefeated=true;
  const auto susanoDone=g.explorationGuideText(1);
  require(susanoDone.find("Convergence circle (east): the Susano Chicken has fallen. The crownless bowl is claimed")!=std::string::npos,"a fallen Susano closes the gate line");
  require(susanoDone.find("Press Confirm to face the choice")==std::string::npos,"a fallen Susano offers no choice");
  // Door opening: each establishment flips only on its own sequence.
  HEAP_SESSION(d); d.world.enter(1); d.world.area=AreaId::SouthbridgeStreet; d.world.refresh(1);
  require(d.explorationGuideText(1).find("Miss Ramen (west): a 1948 lunch car, now serving ramen. Blue pillar, striped awning, elevated railroad behind it. Press Confirm to examine it.")!=std::string::npos,"a closed Miss Ramen offers only an examine");
  require(d.explorationGuideText(1).find("door stands open")==std::string::npos,"no door stands open before its sequence completes");
  d.missRamen.sequenceComplete=true;
  require(d.explorationGuideText(1).find("Miss Ramen (west): a 1948 lunch car, now serving ramen. Blue pillar, striped awning, elevated railroad behind it. The door stands open. Press Confirm to enter Miss Ramen.")!=std::string::npos,"a completed exterior opens the Miss Ramen door in the guide");
  require(d.explorationGuideText(1).find("Hurricane Betty's (east): the only storefront that does not sell ramen. Its sign reads SAVING THE WORLD ONE BOWL AT A TIME. Press Confirm to examine it.")!=std::string::npos,"Betty's stays an examine until its own sequence completes");
  d.bettysExterior.sequenceComplete=true;
  require(d.explorationGuideText(1).find("The door stands open. Press Confirm to step inside.")!=std::string::npos,"a completed Betty's exterior opens its door in the guide");
  // Broth Walker arrival and departure flip the Norwich offer.
  HEAP_SESSION(n); n.world.enter(1); n.world.area=AreaId::NorwichStreet; n.world.refresh(1);
  require(n.explorationGuideText(1).find("offer a bowl")==std::string::npos,"no walker is offered a bowl while none is near");
  n.brothWalkers.stage=BrothWalkerStage::Shuffling;
  require(n.explorationGuideText(1).find("A hungry resident shuffles nearby, arms raised. Press Confirm to offer a bowl.")!=std::string::npos,"an active walker is offered a bowl in the guide");
  n.brothWalkers.stage=BrothWalkerStage::Despawn;
  require(n.explorationGuideText(1).find("offer a bowl")==std::string::npos,"a despawned walker leaves the guide");
  // Gate proximity: the per-player line follows the walker, not the area.
  HEAP_SESSION(p); p.world.enter(1);
  p.world.walkers[0]={6.5f,0.f};
  require(p.explorationGuideText(1).find("AT GATE - East street: ???. Walk east to go.")!=std::string::npos,"the guide marks a walker standing at the east gate");
  p.world.walkers[0]={0.f,0.f};
  const auto away=p.explorationGuideText(1);
  require(away.find("AT GATE")==std::string::npos && away.find(" walking")!=std::string::npos,"the guide drops the gate mark when the walker steps away");
  // --- Day 3 G5+G6: the arrival banner's lines and the gate prompt are
  // pure derivations of live state. The banner names the area just
  // entered; the gate prompt names the destination the walker stands at.
  {
   // gateDestination / gatePrompt / gateLine: every gate, every area.
   DistrictWorld wnr; wnr.enter(1);
   // Market: west -> Portland Street, east -> Canal.
   wnr.walkers[0]={-6.5f,0.f};
   require(wnr.gateSide(0)==-1 && wnr.gateDestination(0)==AreaId::PortlandStreet,"the Market west gate leads to Portland Street");
   require(wnr.gatePrompt(0)=="West street: ???. Walk west to go.","the west-gate prompt hides unvisited Portland Street behind ??? and asks for Confirm");
   wnr.walkers[0]={6.5f,0.f};
   require(wnr.gateDestination(0)==AreaId::Canal,"the Market east gate leads to the Canal");
   require(wnr.gatePrompt(0)=="East street: ???. Walk east to go.","the east-gate prompt hides the unvisited Canal behind ???");
   require(wnr.gateLine(0).find("AT GATE - East street: ???. Walk east to go.")!=std::string::npos,"the gate status line carries the prompt");
   // Away from any gate: no destination, no prompt, walking status.
   wnr.walkers[0]={0.f,0.f};
   require(wnr.gateSide(0)==0 && wnr.gateDestination(0)==AreaId::Count && wnr.gatePrompt(0).empty(),"away from a gate there is no destination or prompt");
   require(wnr.gateLine(0).find(" walking")!=std::string::npos && wnr.gateLine(0).find("AT GATE")==std::string::npos,"away from a gate the status line says walking");
   // Probe both sides of the trigger boundary without float rounding at equality.
   const float west=kAreas[static_cast<std::size_t>(wnr.area)].westGateX;
   wnr.walkers[0]={west+kGateTriggerRadius-.01f,0.f};
   require(wnr.gateDestination(0)==AreaId::PortlandStreet,"just inside the trigger shows the destination");
   wnr.walkers[0]={west+kGateTriggerRadius+.01f,0.f};
   require(wnr.gateDestination(0)==AreaId::Count,"one step outside the trigger clears the prompt");
   // Cross-street gates: Norwich Street north -> Common via Foster Street (RT-13 grid).
   wnr.area=AreaId::NorwichStreet; wnr.refresh(1);
   wnr.walkers[0]={0.f,-9.28f};
   require(wnr.gateSide(0)==2 && wnr.gateDestination(0)==AreaId::WorcesterCommon,"the Norwich Street north gate leads to the Common");
   require(wnr.gatePrompt(0)=="North street: ???. Walk north to go.","the north-gate prompt hides the unvisited Common behind ???");
   // Interiors have no street gates.
   wnr.area=AreaId::TechnocopiaLobby; wnr.refresh(1);
   wnr.walkers[0]={0.f,0.f};
   require(wnr.gateDestination(0)==AreaId::Count && wnr.gatePrompt(0).empty(),"the lobby has no gate prompt");
   // player>=12 is never a gate.
   require(wnr.gateDestination(12)==AreaId::Count && wnr.gatePrompt(12).empty() && wnr.gateLine(12).empty(),"player 12 is never at a gate");
   // areaArrivalLine: one line per area, and the Miss Ramen door flips Southbridge.
   require(areaArrivalLine(AreaId::Market,false).find("Kuru Kuru Ramen Counter")!=std::string::npos,"the Market arrival line names the counter");
   require(areaArrivalLine(AreaId::Canal,false).find("BURIED canal")!=std::string::npos,"the Canal arrival line names the buried canal");
   require(areaArrivalLine(AreaId::PortlandStreet,false).find("Technocopia entrance")!=std::string::npos,"the Portland arrival line names the Technocopia entrance");
   require(areaArrivalLine(AreaId::KelleySquare,false).find("Stuggle Brother")!=std::string::npos,"the Kelley arrival line names the Stuggle Brother");
   require(areaArrivalLine(AreaId::WorcesterCommon,false).find("Burnside Fountain")!=std::string::npos,"the Common arrival line names the fountain");
   require(areaArrivalLine(AreaId::SouthbridgeStreet,false).find("Press Confirm to examine it.")!=std::string::npos,"a closed Miss Ramen is only an examine on arrival");
   require(areaArrivalLine(AreaId::SouthbridgeStreet,true).find("The door stands open. Press Confirm to enter Miss Ramen.")!=std::string::npos,"an open Miss Ramen is an entry on arrival");
   require(areaArrivalLine(AreaId::NorwichStreet,false).find("Dead City filmed here")!=std::string::npos,"the Norwich arrival line names the filming location");
   require(areaArrivalLine(AreaId::QuinsigamondLake,false).find("four miles of still water")!=std::string::npos,"the Lake arrival line names the water");
   require(areaArrivalLine(AreaId::TechnocopiaLobby,false).find("Exit to Portland Street")!=std::string::npos,"the lobby arrival line names the exit");
   require(areaArrivalLine(AreaId::TechnocopiaResearch,false).find("Floor 6 research")!=std::string::npos,"the research arrival line names the floor");
   require(areaArrivalLine(AreaId::Count,false).empty(),"Count has no arrival line");
   // The guide's first area line is the arrival line for the area, so the
   // banner and the guide cannot disagree: the refactor must not move a byte.
   HEAP_SESSION(a); a.world.enter(1); a.world.area=AreaId::Canal; a.world.refresh(1);
   require(a.explorationGuideText(1).find(areaArrivalLine(AreaId::Canal,false))!=std::string::npos,"the Canal guide opens on its arrival line");
  }
  {
   // Phase I (I-D1): gateSide/nearGate serve every slot 0..11, so the
   // 3D gate highlight (native gateLive, now 0..11) and the HUD prompt
   // agree for walkers 4..11 too. Slot 0 pins exist above; slots 4..11
   // are the regression: gateLive used to loop i<4.
   DistrictWorld wnr; wnr.enter(4095u);
   for(unsigned slot=4; slot<12; slot++) {
    wnr.walkers[slot]={-6.5f,0.f};
    require(wnr.gateSide(slot)==-1 && wnr.nearGate(slot) && wnr.gateDestination(slot)==AreaId::PortlandStreet,"walker 4..11 at the west gate sees Portland Street");
    wnr.walkers[slot]={6.5f,0.f};
    require(wnr.gateSide(slot)==1 && wnr.nearGate(slot) && wnr.gateDestination(slot)==AreaId::Canal,"walker 4..11 at the east gate sees the Canal");
    wnr.walkers[slot]={0.f,0.f};
    require(wnr.gateSide(slot)==0 && !wnr.nearGate(slot) && wnr.gateDestination(slot)==AreaId::Count,"walker 4..11 away from a gate sees nothing");
   }
   require(wnr.gateSide(12)==0 && !wnr.nearGate(12) && wnr.gateDestination(12)==AreaId::Count,"slot 12 is out of range and sees no gate");
   // Independence: one walker at a gate does not light another slot.
   for(unsigned slot=0; slot<12; slot++) wnr.walkers[slot]={0.f,0.f};
   wnr.walkers[9]={-6.5f,0.f};
   for(unsigned slot=0; slot<12; slot++)
    require((slot==9)==wnr.nearGate(slot),"only the walker standing at the gate is near it");
  }
  {
   // Gate prompt prepend: a walker at a gate reads the prompt at the top
   // of the guide (after the objective), and it clears the moment they
   // step away. Two walkers at different gates get one line each.
   HEAP_SESSION(pnr); pnr.world.enter(1);
   pnr.world.walkers[0]={6.5f,0.f}; // Market east gate -> Canal
   const auto atGate=pnr.explorationGuideText(1);
   require(atGate.find("AT GATE - East street: ???. Walk east to go.")!=std::string::npos,"the guide prompts the east gate at the top");
   // The prompt sits above the area detail: before "WALKING |".
   require(atGate.find("AT GATE")<atGate.find("WALKING |"),"the gate prompt precedes the area detail");
   pnr.world.walkers[0]={0.f,0.f};
   const auto awaynr=pnr.explorationGuideText(1);
   require(awaynr.find("AT GATE")==std::string::npos,"the prompt clears the moment the walker leaves the trigger");
   // Two players, two gates, two lines with the right destinations.
   HEAP_SESSION(q); q.world.enter(3);
   q.world.walkers[0]={-6.5f,0.f}; // west -> Portland
   q.world.walkers[1]={6.5f,0.f};  // east -> Canal
   const auto both=q.explorationGuideText(3);
   require(both.find("West street: ???. Walk west to go.")!=std::string::npos && both.find("East street: ???. Walk east to go.")!=std::string::npos,"two walkers at two gates get one prompt line each");
   // A player outside presence gets no prompt line.
   const auto one=q.explorationGuideText(1);
   require(one.find("West street: ???. Walk west to go.")!=std::string::npos && one.find("East street: ???. Walk east to go.")==std::string::npos,"a player outside presence gets no prompt line");
   // Objective + gate prompt together: the objective stays line 1, the
   // gate prompt is line 2, the area detail follows.
   HEAP_SESSION(v); v.world.enter(1); v.progress.openingVictory=true;
   v.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2: the objective names the Warden only once discovered
   v.world.walkers[0]={6.5f,0.f}; // Market east gate -> Canal, the objective's area
   const auto og=v.explorationGuideText(1);
   require(og.find("The Kettle Warden")<og.find("AT GATE"),"the objective precedes the gate prompt");
   require(og.find("AT GATE")<og.find("WALKING |"),"the gate prompt precedes the area detail");
   require(og.find("East street: ???. Walk east to go.")!=std::string::npos,"the gate prompt hides the unvisited objective area behind ???");
  }
  // --- Day 3 G11: the boss-spot table is pinned to the triggers. Every
  // table position lies inside its own near* trigger, in the area the
  // map names for that boss (the Golden rematch lives in the Market).
  // Susano and Count have no spot.
  {
   const auto checkSpot=[&](BossId id,bool (DistrictWorld::*near)(unsigned) const,AreaId area) {
    float x=0,z=0;
    require(bossSpotPosition(id,x,z),"every boss spot has a table position");
    require(bossMapArea(id)==area,"the spot sits in the area the map names for that boss");
    DistrictWorld w; w.enter(1); w.area=area; w.refresh(1);
    w.walkers[0]={x,z};
    require((w.*near)(0),"the table position lies inside its own trigger");
   };
   checkSpot(BossId::KettleWarden,&DistrictWorld::nearPressureHouse,AreaId::Canal);
   checkSpot(BossId::CensusHen,&DistrictWorld::nearLedgerOffice,AreaId::PortlandStreet);
   checkSpot(BossId::Glassbeak,&DistrictWorld::nearGlassGarden,AreaId::WorcesterCommon);
   checkSpot(BossId::RailConductor,&DistrictWorld::nearRailPlatform,AreaId::PortlandStreet);
   checkSpot(BossId::BrineMatriarch,&DistrictWorld::nearLakeShallows,AreaId::QuinsigamondLake);
   checkSpot(BossId::ChalkComb,&DistrictWorld::nearGeometryHall,AreaId::WorcesterCommon);
   checkSpot(BossId::LatticeBantam,&DistrictWorld::nearMachineShop,AreaId::NorwichStreet);
   checkSpot(BossId::BlizzardBroody,&DistrictWorld::nearElmPark,AreaId::ElmPark);
   checkSpot(BossId::OrchardHen,&DistrictWorld::nearOrchard,AreaId::QuinsigamondLake);
   checkSpot(BossId::ChimneyRooster,&DistrictWorld::nearChimneyworks,AreaId::SouthbridgeStreet);
   checkSpot(BossId::Bellringer,&DistrictWorld::nearBellTower,AreaId::WorcesterCommon);
   checkSpot(BossId::ArchivistChick,&DistrictWorld::nearLibraryStacks,AreaId::KelleySquare);
   checkSpot(BossId::BrothBroker,&DistrictWorld::nearTradingFloor,AreaId::ShrewsburyStreet);
   checkSpot(BossId::LanternFowl,&DistrictWorld::nearLanternHouse,AreaId::PortlandStreet);
   checkSpot(BossId::GoldenChicken,&DistrictWorld::nearGoldenRematch,AreaId::Market);
   checkSpot(BossId::ChashuEmperor,&DistrictWorld::nearPorkHouse,AreaId::KelleySquare);
   checkSpot(BossId::TonkotsuTitan,&DistrictWorld::nearBrothLab,AreaId::Canal);
   checkSpot(BossId::TruffleTyrant,&DistrictWorld::nearTruffleHouse,AreaId::WorcesterCommon);
   float xnr=0,z=0;
   require(!bossSpotPosition(BossId::SusanoChicken,xnr,z),"Susano has no world trigger");
   require(!bossSpotPosition(BossId::Count,xnr,z),"Count has no spot");
   require(bossShortName(BossId::KettleWarden)=="Kettle Warden" && bossShortName(BossId::GoldenChicken)=="Golden Chicken" && bossShortName(BossId::Count).empty(),"the short name strips the leading The");
  }
  // --- Gate guards (Boss directive 2026-11-11): the guard table is the
  // single source of truth, and this block recomputes every boss/gate
  // circle overlap from the same constants the triggers use, so the
  // table cannot drift from the geometry. Overlap iff the centres are
  // 3.0 or less apart (trigger radius 2 + gate radius 1; the triggers
  // are inclusive, so discs touching at exactly 3.0 overlap too). No
  // pair sits on the boundary (pinned below), so the strict comparison
  // and the inclusive reading agree on today's geometry.
  {
   // Gate centres from kAreas, in gateSide order (west, east, south, north).
   const auto gateCentre=[&](AreaId area,int side,float& gx,float& gz) {
    const auto& def=kAreas[static_cast<std::size_t>(area)];
    if(side==-1 && def.west!=AreaId::Count) { gx=def.westGateX; gz=0.f; return true; }
    if(side==1 && def.east!=AreaId::Count) { gx=def.eastGateX; gz=0.f; return true; }
    if(side==-2 && def.south!=AreaId::Count) { gx=0.f; gz=def.southGateZ; return true; }
    if(side==2 && def.north!=AreaId::Count) { gx=0.f; gz=def.northGateZ; return true; }
    return false;
   };
   const auto inTable=[&](AreaId area,int side,BossId boss) {
    for(const auto& g:kGateGuards) if(g.area==area && g.side==side && g.boss==boss) return true;
    return false;
   };
   int overlapCount=0;
   bool goldenOverlapsGate=false;
   for(int b=0;b<kBossCount;b++) {
    const auto boss=static_cast<BossId>(b);
    float bx=0,bz=0;
    if(!bossSpotPosition(boss,bx,bz)) continue;
    const auto area=bossMapArea(boss);
    static constexpr int sides[4]={-1,1,-2,2};
    for(const int side:sides) {
     float gx=0,gz=0;
     if(!gateCentre(area,side,gx,gz)) continue;
     const float dxnr=bx-gx,dznr=bz-gz,d2=dxnr*dxnr+dznr*dznr;
     const bool overlap=d2<9.f;
     if(overlap) overlapCount++;
     if(boss==BossId::GoldenChicken) {
      // The named exclusion: the rematch overlaps the Market west gate
      // but guards nothing (availability-gated; see kGateGuards).
      if(overlap) goldenOverlapsGate=true;
      require(!inTable(area,side,boss),"the Golden rematch is excluded from the guard table");
     } else {
      require(overlap==inTable(area,side,boss),"the guard table matches the recomputed overlaps exactly");
     }
     // No boundary ambiguity: every pair is clearly in or clearly out.
     require(d2<8.4f || d2>9.6f,"no boss/gate pair sits on the overlap boundary");
    }
   }
   require(overlapCount==9,"nine boss/gate overlaps exist, Golden included (RT-13 grid: the Common has no west gate, so the truffle house overlaps none)");
   require(goldenOverlapsGate,"the Golden exclusion is meaningful: the rematch disc really overlaps the Market west gate");
   require(kGateGuards.size()==8,"eight guard entries: nine overlaps minus the Golden exclusion");
   // Portland Street's west gate has exactly two guards; every other
   // guarded gate has exactly one.
   int portlandWest=0;
   for(const auto& gnr:kGateGuards) if(gnr.area==AreaId::PortlandStreet && gnr.side==-1) portlandWest++;
   require(portlandWest==2,"Portland west has two guards (Census Hen, Lantern Fowl)");
   // The near-misses are absent: 3.16 and 6.51 clear the 3.0 sum.
   require(!inTable(AreaId::KelleySquare,2,BossId::ArchivistChick),"the Archivist Chick does not guard the Kelley north gate (6.51)");
   require(!inTable(AreaId::Market,1,BossId::BrothBroker),"the Broth Broker does not guard the Market east gate (3.16)");
   // livingGateGuard: fresh progress names the guard; defeat clears it;
   // Portland west names the Census Hen first, then the Lantern Fowl.
   BossProgress freshnr;
   require(livingGateGuard(AreaId::Canal,1,freshnr)==BossId::KettleWarden,"a fresh campaign names the Kettle Warden at the Canal east gate");
   require(livingGateGuard(AreaId::PortlandStreet,-1,freshnr)==BossId::CensusHen,"Portland west names the Census Hen first");
   require(livingGateGuard(AreaId::Market,1,freshnr)==BossId::Count,"an unguarded gate has no living guard");
   require(livingGateGuard(AreaId::Market,-1,freshnr)==BossId::Count,"the Market west gate has no guard (Golden exclusion)");
   freshnr.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated=true;
   require(livingGateGuard(AreaId::PortlandStreet,-1,freshnr)==BossId::LanternFowl,"Portland west names the Lantern Fowl once the Census Hen falls");
   freshnr.bosses[static_cast<std::size_t>(BossId::LanternFowl)].defeated=true;
   require(livingGateGuard(AreaId::PortlandStreet,-1,freshnr)==BossId::Count,"Portland west opens once both guards fall");
   // A9-5: the Golden Chicken rematch has a map area (the Market), so
   // the text map lists it and no caller needs a Golden special case.
   // Susano stays unplotted (hidden arena, no world trigger).
   require(bossMapArea(BossId::GoldenChicken)==AreaId::Market,"the Golden rematch maps to the Market");
   require(bossMapArea(BossId::SusanoChicken)==AreaId::Count,"Susano stays off the map");
   // A9-4 (investigated, no defect): the guard table really is in
   // ascending BossId order; Lantern Fowl (13) before the pigs
   // (15-17) is that order, not a violation. Pin it so the comment's
   // claim is checked on every build.
   for(std::size_t gi=1;gi<kGateGuards.size();gi++) require(static_cast<int>(kGateGuards[gi-1].boss)<static_cast<int>(kGateGuards[gi].boss),"the guard table is in ascending BossId order");
   // The stable short-name pointer agrees with the string form for
   // every boss, including the prefix-less Glassbeak and Count.
   for(int b=0;b<=kBossCount;b++) {
    const auto boss=static_cast<BossId>(b);
    require(std::string(bossShortNameCStr(boss))==bossShortName(boss),"bossShortNameCStr agrees with bossShortName");
   }
   // gateSideIndex: the mask/name slot mapping for every gateSide code.
   require(DistrictWorld::gateSideIndex(-1)==0 && DistrictWorld::gateSideIndex(1)==1 && DistrictWorld::gateSideIndex(-2)==2 && DistrictWorld::gateSideIndex(2)==3 && DistrictWorld::gateSideIndex(0)==-1,"gateSideIndex maps every side code");
   // A36 (Batch C): gateGuarded reads the mask bit for its side only;
   // the 3D barrier and the travel block read the same derivation.
   DistrictWorld guarded; guarded.enter(1);
   require(!guarded.gateGuarded(-1) && !guarded.gateGuarded(1) && !guarded.gateGuarded(-2) && !guarded.gateGuarded(2) && !guarded.gateGuarded(0),"a fresh world has no guarded gates");
   guarded.gateBlockMask=1u<<1u;
   require(guarded.gateGuarded(1) && !guarded.gateGuarded(-1) && !guarded.gateGuarded(-2) && !guarded.gateGuarded(2),"gateGuarded reads the east bit only");
   guarded.gateBlockMask=1u<<2u;
   require(guarded.gateGuarded(-2) && !guarded.gateGuarded(1),"gateGuarded reads the south bit only");
   guarded.gateBlockMask=15u;
   require(guarded.gateGuarded(-1) && guarded.gateGuarded(1) && guarded.gateGuarded(-2) && guarded.gateGuarded(2),"all four sides guard when all bits are set");
   // travel() honours the mask, and the prompt names the guard: set the
   // transient state directly (a standalone world has no Session).
   DistrictWorld wnr; wnr.enter(1); wnr.area=AreaId::Canal; wnr.refresh(1);
   require(wnr.gateBlockMask==0 && wnr.gateGuardName[0]==nullptr,"a fresh world has no guard blocks");
   wnr.walkers[0]={6.5f,0.f}; wnr.gateCooldown=0; // Canal east gate
   wnr.gateBlockMask=1u<<1u; wnr.gateGuardName[1]="Kettle Warden";
   require(wnr.gateGuarded(1),"the barrier reads the same bit the travel block reads");
   require(!wnr.travel(0,1),"a blocked gate does not open while its guard lives");
   require(wnr.area==AreaId::Canal,"the blocked crossing leaves the area unchanged");
   // D1 re-pin (justification: the guarded prompt now states that the
   // guard waits here in this district, so the requirement is located,
   // not just named; the guard, the destination, and the block are
   // unchanged).
   require(wnr.gatePrompt(0)=="The Kettle Warden guards the east street to ???. Step inside its ramen shop and press Confirm to step inside, walk to the counter, and order.","the guarded prompt names the guard and hides the unvisited destination");
   require(wnr.gateLine(0).find("The Kettle Warden guards the east street to ???")!=std::string::npos,"the status line carries the guard prompt too");
   wnr.gateBlockMask=0; wnr.gateGuardName[1]=nullptr; wnr.gateCooldown=0;
   require(wnr.gatePrompt(0)=="East street: ???. Walk east to go.","the prompt returns to normal once the guard falls");
   require(wnr.travel(0,1) && wnr.area==AreaId::KelleySquare,"an open gate travels");
   // The guard state is transient: it is never serialized. A save taken
   // with a block set restores to an open world, byte-identical to a
   // save taken without the block.
   DistrictWorld blocked; blocked.enter(1); blocked.area=AreaId::Canal; blocked.visited|=(1u<<static_cast<unsigned>(AreaId::Canal)); blocked.visits[static_cast<std::size_t>(AreaId::Canal)]=1; blocked.refresh(1);
   blocked.gateBlockMask=15u; blocked.gateGuardName[0]="Kettle Warden";
   const auto savedBlocked=saveWorld(blocked);
   DistrictWorld open; open.enter(1); open.area=AreaId::Canal; open.visited|=(1u<<static_cast<unsigned>(AreaId::Canal)); open.visits[static_cast<std::size_t>(AreaId::Canal)]=1; open.refresh(1);
   require(saveWorld(open)==savedBlocked,"the guard state leaves no trace in the save record");
   DistrictWorld loaded; require(loadWorld(savedBlocked,loaded),"the blocked save loads");
   require(loaded.gateBlockMask==0 && loaded.gateGuardName[0]==nullptr,"a load starts with open gates; Session refreshes from boss progress");
   // Progression reachability: the campaign graph with guards. An edge
   // is traversable once every guard of its gate is beatable from a
   // visited area; every guard's trigger sits in the area being left,
   // so a guard is beatable the moment its gate is reached. From the
   // Market, the fixpoint must reach every outdoor area: no guard
   // deadlocks required progression.
   {
    std::array<bool,10> reached{};
    reached[static_cast<std::size_t>(AreaId::Market)]=true;
    bool grew=true;
    while(grew) {
     grew=false;
     for(int a=0;a<10;a++) {
      if(!reached[static_cast<std::size_t>(a)]) continue;
      const auto area=static_cast<AreaId>(a);
      const auto& def=kAreas[static_cast<std::size_t>(a)];
      static constexpr int sides[4]={-1,1,-2,2};
      for(const int side:sides) {
       const auto dest=side==-1?def.west:side==1?def.east:side==-2?def.south:def.north;
       if(dest==AreaId::Count || reached[static_cast<std::size_t>(dest)]) continue;
       // Every guard of this gate lives in `area`, already reached.
       bool opennr=true;
       for(const auto& gnr:kGateGuards) if(gnr.area==area && gnr.side==side) { const auto guardArea=bossMapArea(gnr.boss); if(guardArea!=area) opennr=false; }
       if(opennr) { reached[static_cast<std::size_t>(dest)]=true; grew=true; }
      }
     }
    }
    for(const auto id:{AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake}) require(reached[static_cast<std::size_t>(id)],"every outdoor area stays reachable through the guarded gates");
    // Miss Ramen needs no defeat at all: Market west (unguarded) to
    // Portland, Portland south (unguarded) to Southbridge Street.
    require(livingGateGuard(AreaId::Market,-1,BossProgress{})==BossId::Count && livingGateGuard(AreaId::PortlandStreet,-2,BossProgress{})==BossId::Count,"Miss Ramen is reachable with zero defeats");
    // The first seal path needs no defeat either: Market east to Canal.
    require(livingGateGuard(AreaId::Market,1,BossProgress{})==BossId::Count,"the first seal path opens with zero defeats");
   }
  }
  // --- C9-1 safe return (world level): retreatToMarket moves the
  // party to the Market from any outdoor area, ignoring gates and
  // guards, following travel()'s arrival pattern. It refuses the
  // Market itself and the Technocopia interiors, and it leaves no
  // new save state: the arrival is ordinary world state.
  {
   DistrictWorld wnr; wnr.enter(1); wnr.area=AreaId::Canal;
   wnr.visited|=(1u<<static_cast<unsigned>(AreaId::Canal)); wnr.visits[static_cast<std::size_t>(AreaId::Canal)]=1;
   wnr.walkers[0]={6.5f,0.f}; wnr.gateCooldown=0;
   const int visitsBefore=wnr.visits[0];
   require(wnr.retreatToMarket(1),"the retreat leaves a pocket area");
   require(wnr.area==AreaId::Market && wnr.exploring,"the retreat lands in the Market, still exploring");
   for(int i=0;i<4;i++) require(wnr.walkers[static_cast<std::size_t>(i)].x==-1.8f+1.2f*static_cast<float>(i) && wnr.walkers[static_cast<std::size_t>(i)].z==1.5f,"the retreat arrives at the Market spawn formation");
   require(wnr.visits[0]==visitsBefore+1,"the retreat counts as a Market visit, like travel");
   require(wnr.gateCooldown==30 && wnr.confirmHeld[0],"the retreat sets the outbound cooldown and requires a release");
   require(validWorld(wnr),"the retreat arrival is valid saved state");
   require(!wnr.retreatToMarket(1),"a retreat from the Market is refused");
   require(wnr.area==AreaId::Market && wnr.visits[0]==visitsBefore+1,"the refused retreat changes nothing");
   // The Technocopia interiors recover via Collect like everywhere else.
   DistrictWorld t; t.enter(1); t.area=AreaId::TechnocopiaLobby;
   t.visited|=(1u<<static_cast<unsigned>(AreaId::TechnocopiaLobby)); t.visits[static_cast<std::size_t>(AreaId::TechnocopiaLobby)]=1;
   require(t.retreatToMarket(1),"the retreat recovers from the Technocopia lobby (playtest 2026-12-08)");
   require(t.area==AreaId::Market,"the interior retreat lands in the Market");
   // Not exploring: a fresh world refuses.
   DistrictWorld f;
   require(!f.retreatToMarket(1),"the retreat refuses a world that is not exploring");
   // Every outdoor area retreats: the gate geometry of the area is
   // irrelevant, because the retreat is not a gate crossing.
   for(const auto id:{AreaId::Canal,AreaId::PortlandStreet,AreaId::KelleySquare,AreaId::WorcesterCommon,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake}) {
    DistrictWorld a; a.enter(1); a.area=id;
    a.visited|=(1u<<static_cast<unsigned>(id)); a.visits[static_cast<std::size_t>(id)]=1;
    require(a.retreatToMarket(1) && a.area==AreaId::Market,"every outdoor area retreats to the Market");
   }
  }
  // --- Day 3 G3: the persistent objective line. explorationGoal() is the
  // single derivation the guide's first line, the pause menu, and the
  // map's default destination all read, so the three surfaces cannot
  // disagree. The adversarial cases the defect-discovery rule demands:
  // every campaign phase in order, out-of-order defeats, the direction
  // from each side of the map, manual destination override, the
  // not-exploring case, and a save/reload round-trip that must reproduce
  // the identical objective (it is pure over durable saved state).
  {
   HEAP_SESSION(f); f.world.enter(1);
   // Batch E: the None phase names the current opening step (the
   // default session is mid-dialogue), and plots the Market.
   require(f.explorationGoal()=="Next: Order at the counter. Press Confirm (X) to continue.","a fresh game names the opening step: order at the counter");
   require(f.objectiveArea()==AreaId::Market && f.mapDestinationEffective()==AreaId::Market,"a fresh game plots the Market as the default destination");
   // Day 3 G9/G10: with the opening line heading the guide, the hints
   // and the clock follow it, then the world text.
   require(f.explorationGuideText(1)=="Next: Order at the counter.\nPress Confirm (X) to continue.\n"+f.hintLines()+"\n"+clockText(f.clock)+"\n"+worldText(f.world,1),"the fresh guide is the opening line plus the hints plus the clock line plus the world text");
   // Victory, no seals: the first seal is the Kettle Warden, east of the Market.
   HEAP_SESSION(v); v.world.enter(1); v.progress.openingVictory=true;
   v.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2: the objective names the Warden only once discovered
   const auto first=v.explorationGoal();
   require(first.find("The Kettle Warden")!=std::string::npos && first.find("Seals 0/14")!=std::string::npos,"the first campaign objective names the Kettle Warden and the seal count");
   require(first.find("Take the east gate")!=std::string::npos,"the objective points east from the Market to the Canal");
   require(v.objectiveArea()==AreaId::Canal && v.mapDestinationEffective()==AreaId::Canal,"the objective area is the Canal and the map plots it by default");
   const auto vguide=v.explorationGuideText(1);
   // Guide head is sentence-per-line: the objective sentences lead.
   require(vguide.rfind("Next: The Kettle Warden holds a seal in Canal District.\nSeals 0/14.\n",0)==0,"the objective sentences are the first lines of the in-world guide");
   require(vguide.find("WALKING | Worcester Public Market")!=std::string::npos,"the guide keeps its area detail below the objective");
   // Standing in the target area names the fight, not a gate.
   v.world.area=AreaId::Canal; v.world.refresh(1);
   require(v.explorationGoal().find("The Kettle Warden holds a seal at the pressure house, here in the Canal District. Seals 0/14. Walk to the pressure house, step inside The Harding Kettle, and press Confirm (X) to step inside, walk to the counter, and order the Canal Miso-Tonkotsu.")!=std::string::npos,"the objective names the venue and the walk when the player stands in its area");
   // Out of order: defeating the last seal first does not move the objective.
   HEAP_SESSION(o); o.world.enter(1); o.progress.openingVictory=true;
   o.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2
   { auto& lf=o.bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)]; lf.defeated=true; lf.encountered=true; lf.bestPhase=1; } // a real defeat records encounter + phase
   require(o.explorationGoal().find("The Kettle Warden")!=std::string::npos && o.explorationGoal().find("Seals 1/14")!=std::string::npos,"an out-of-order last seal leaves the first seal as the objective");
   // All but the last seal: the objective is the one remaining boss.
   HEAP_SESSION(t); t.world.enter(1); t.progress.openingVictory=true;
   t.bossProgress.bosses[static_cast<std::size_t>(BossId::LanternFowl)].discovered=true; // C2: the objective names the Fowl only once discovered
   for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional" && def.id!=BossId::LanternFowl) { auto& r=t.bossProgress.bosses[static_cast<std::size_t>(def.id)]; r.defeated=true; r.encountered=true; r.bestPhase=1; }
   require(t.explorationGoal().find("The Lantern Fowl")!=std::string::npos && t.explorationGoal().find("Seals 13/14")!=std::string::npos,"thirteen seals leave the Lantern Fowl as the objective");
   require(t.objectiveArea()==AreaId::PortlandStreet,"the last seal's area is Portland Street");
   require(t.explorationGoal().find("Take the west gate")!=std::string::npos,"the last seal points west from the Market to Portland Street");
   // All fourteen seals: the final Golden rematch at the Market.
   HEAP_SESSION(r); r.world.enter(1); r.progress.openingVictory=true; r.world.area=AreaId::WorcesterCommon; r.world.refresh(1);
   for(const auto& def:kBossDefs) if(std::string(def.tier)=="regional") { auto& rec=r.bossProgress.bosses[static_cast<std::size_t>(def.id)]; rec.defeated=true; rec.encountered=true; rec.bestPhase=1; }
   require(r.explorationGoal().find("All fourteen seals are collected. Return to the Worcester Public Market, step inside the Kuru Kuru Ramen Counter, and order The Four-Ajitama Bowl again for the final Golden Chicken rematch.")!=std::string::npos,"fourteen seals open the final rematch objective");
   require(r.explorationGoal().find("Take the east gate")!=std::string::npos,"the rematch points east from the Common through Portland Street");
   require(r.objectiveArea()==AreaId::Market,"the rematch objective area is the Market");
   // Rematch beaten, Domain locked: the Convergence at the Common.
   { auto& gld=r.bossProgress.bosses[static_cast<std::size_t>(BossId::GoldenChicken)]; gld.defeated=true; gld.encountered=true; gld.bestPhase=3; }
   r.world.area=AreaId::Market; r.world.refresh(1);
   require(r.explorationGoal().find("Begin the Ramen Convergence at Worcester Common to wake the Domain. Seven bowls at the seven seats of the convergence disc on the east side.")!=std::string::npos,"a beaten Golden Chicken opens the Convergence objective");
   require(r.explorationGoal().find("Take the west gate")!=std::string::npos,"the Convergence points west from the Market through Portland Street");
   require(r.objectiveArea()==AreaId::WorcesterCommon,"the Convergence objective area is the Common");
   // Domain unlocked but the charge not yet spent on the final Golden:
   // the gate is not open, so the objective is the charge, not the gate.
   r.domain.domainUnlocked=true; r.domain.domainChargeAvailable=true; // unlockDomain grants the charge with the unlock
   require(r.explorationGoal().find("The Domain is awake. Order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter here in the Market, and press Confirm during the fight to spend the Domain charge. Winning with the charge spent opens the secret gate.")!=std::string::npos,"an unlocked Domain without a spent charge points at the charge, never at a closed gate");
   require(r.objectiveArea()==AreaId::Market,"the charge objective area is the Market");
   r.world.area=AreaId::WorcesterCommon; r.world.refresh(1);
   require(r.explorationGoal().find("The Domain is awake. Return to the Worcester Public Market, order The Four-Ajitama Bowl again at the Kuru Kuru Ramen Counter, and press Confirm during the fight to spend the Domain charge. Winning with the charge spent opens the secret gate. Take the east gate.")!=std::string::npos,"the charge objective points back east from the Common when the player is elsewhere");
   r.world.area=AreaId::Market; r.world.refresh(1);
   // Gate open: face Susano at the Common. Then the campaign is complete.
   r.domain.domainActivatedOnFinalGolden=true; r.domain.domainLastSpentDay=1;
   r.bossProgress.susanoDiscovered=true; // C2: the gate line names Susano only once the offer was shown
   require(r.explorationGoal().find("face the Susano Chicken.")!=std::string::npos,"the open gate names Susano");
   require(r.objectiveArea()==AreaId::WorcesterCommon,"the gate objective area is the Common");
   r.bossProgress.susanoDefeated=true; r.bossProgress.susanoDiscovered=true; r.bossProgress.susanoChallengeUnlocked=true; r.bossProgress.susanoBestStage=5;
   require(r.explorationGoal().find("The crownless bowl is claimed.")!=std::string::npos,"a fallen Susano closes the campaign with a completion line, not a next step");
   require(r.objectiveArea()==AreaId::Count && r.mapDestinationEffective()==AreaId::Count,"a complete campaign plots no default destination");
   // A manual destination always wins; clearing it restores the default.
   HEAP_SESSION(m); m.world.enter(1); m.progress.openingVictory=true;
   require(m.mapDestinationEffective()==AreaId::Canal,"the default destination is the objective area");
   m.map.destination=AreaId::KelleySquare;
   require(m.mapDestinationEffective()==AreaId::KelleySquare,"a manual destination overrides the objective default");
   m.map.destination=AreaId::Count;
   require(m.mapDestinationEffective()==AreaId::Canal,"clearing the manual destination restores the objective default");
   // Not exploring: the guide is the Triangle line and carries no objective.
   HEAP_SESSION(u); u.progress.openingVictory=true;
   u.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered=true; // C2
   require(u.explorationGuideText(1).find("Next:")==std::string::npos,"outside exploration the guide carries no objective line");
   require(u.explorationGoal().find("The Kettle Warden")!=std::string::npos,"the objective itself still exists outside exploration (the pause menu shows it)");
   // Save/reload: the objective is pure over durable records, so the
   // reloaded state derives the identical line and area. Seven seals,
   // Domain locked, standing on the Common.
   HEAP_SESSION(c); c.world.enter(1); c.progress.openingVictory=true; c.progress.victories=1; c.world.area=AreaId::WorcesterCommon; c.world.refresh(1);
   const BossId seven[7]={BossId::KettleWarden,BossId::CensusHen,BossId::Glassbeak,BossId::RailConductor,BossId::BrineMatriarch,BossId::ChalkComb,BossId::LatticeBantam};
   for(const auto id:seven) { auto& rnr=c.bossProgress.bosses[static_cast<std::size_t>(id)]; rnr.defeated=true; rnr.encountered=true; rnr.bestPhase=1; }
   c.bossProgress.bosses[static_cast<std::size_t>(BossId::BlizzardBroody)].discovered=true; // C2
   const auto cgoal=c.explorationGoal(); const auto carea=c.objectiveArea();
   require(cgoal.find("The Blizzard Broody")!=std::string::npos && cgoal.find("Seals 7/14")!=std::string::npos,"seven seals leave the Blizzard Broody as the objective");
   const auto savedBosses=saveBossProgress(c.bossProgress); const auto savedDomain=saveDomainState(c.domain); const auto savedProgress=saveProgress(c.progress);
   BossProgress lb{}; DomainState ld{}; CampaignProgress lp{};
   require(loadBossProgress(savedBosses,lb) && loadDomainState(savedDomain,ld) && loadProgress(savedProgress,lp),"the mid-campaign records round-trip");
   require(saveBossProgress(lb)==savedBosses && saveDomainState(ld)==savedDomain && saveProgress(lp)==savedProgress,"the round-trip is exact");
   HEAP_SESSION(c2); c2.bossProgress=lb; c2.domain=ld; c2.progress=lp; c2.world.area=AreaId::WorcesterCommon; c2.world.exploring=true;
   require(c2.explorationGoal()==cgoal,"the reloaded session derives the identical objective line");
   require(c2.objectiveArea()==carea,"the reloaded session plots the identical objective area");
   // The map's route text follows the existing visited-only rule: the
   // route shows for a visited objective area and stays hidden for an
   // unvisited one (the map never leaks an unvisited area), while the
   // guide's objective line names the destination either way.
   HEAP_SESSION(q); q.world.enter(1); q.progress.openingVictory=true;
   q.world.visited|=(1u<<static_cast<unsigned>(AreaId::Canal));
   const auto routed=mapText(q.world,q.bossProgress,q.mapDestinationEffective());
   require(routed.find("Route to Canal District")!=std::string::npos,"the map routes to a visited objective area");
   HEAP_SESSION(q2); q2.world.enter(1); q2.progress.openingVictory=true;
   const auto unrouted=mapText(q2.world,q2.bossProgress,q2.mapDestinationEffective());
   require(unrouted.find("Route to")==std::string::npos,"the map shows no route to an unvisited objective area");
   require(q2.explorationGoal().find("Canal District")!=std::string::npos,"the guide still names the unvisited objective destination");
  }
 }
 // Long movement/residency/save soak, bounded persistent records and input fuzz.
 DistrictWorld soak; soak.enter(15); std::uint32_t rng=531u;
 for(int t=0;t<100000;t++) {
  rng=rng*1664525u+1013904223u; auto input=idle();
  for(unsigned i=0;i<4;i++) { input[i].x=(rng&(1u<<i))?1.f:-1.f; input[i].z=(rng&(16u<<i))?.7f:-.7f; }
  // The soak oscillates Market <-> Canal (direction by area, so the new
  // Southbridge endpoint cannot strand it in a Kelley/Southbridge loop);
  // full-chain traversal is covered by the dedicated travel test above.
  if(t%700==0) { const auto& def=kAreas[static_cast<std::size_t>(soak.area)]; const bool goEast=soak.area==AreaId::Market || soak.area==AreaId::PortlandStreet || soak.area==AreaId::WorcesterCommon || soak.area==AreaId::NorwichStreet; float gx=0; if(goEast && def.east!=AreaId::Count) gx=def.eastGateX; else if(!goEast && def.west!=AreaId::Count) gx=def.westGateX; else gx=def.east!=AreaId::Count?def.eastGateX:def.westGateX; soak.walkers[0]={gx,0}; soak.gateCooldown=0; input[0].x=input[0].z=0; input[0].interact=true; }
  soak.step(input,15); require(validWorld(soak),"soak persistent bounds"); cache(soak);
  if(t%100==0) { DistrictWorld roundtrip; require(loadWorld(saveWorld(soak),roundtrip) && saveWorld(roundtrip)==saveWorld(soak),"soak exact restore and residency rebuild"); }
 }
 require(soak.visits[1]>50,"soak repeatedly traverses connected areas");
 {
  // Pixel 0.1.23: crossedGate marks the tick a gate crossing happens.
  ramen::DistrictWorld crossedW; crossedW.enter(15);
  require(!crossedW.crossedGate,"a fresh world has crossed no gate");
  crossedW.step(idle(),15);
  require(!crossedW.crossedGate,"a step with no travel crosses no gate");
  const auto& def=ramen::kAreas[static_cast<std::size_t>(crossedW.area)];
  for(int i=0;i<4;i++) crossedW.walkers[static_cast<std::size_t>(i)]={def.eastGateX,0.f};
  crossedW.gateCooldown=0;
  // Confirm to cross: an idle step at the gate no longer travels; the
  // crossing tick is a fresh Confirm press from a player at the gate.
  auto crossPress=idle(); crossPress[0].interact=true;
  crossedW.step(crossPress,15);
  require(crossedW.crossedGate && crossedW.area==def.east,"the travel tick sets crossedGate");
  ramen::DistrictWorld crossedRestored;
  require(loadWorld(saveWorld(crossedW),crossedRestored) && !crossedRestored.crossedGate,"crossedGate is transient: a restore carries no crossing");
  crossedW.step(idle(),15);
  require(!crossedW.crossedGate,"the next step clears crossedGate");
  const auto& def2=ramen::kAreas[static_cast<std::size_t>(crossedW.area)];
  for(int i=0;i<4;i++) crossedW.walkers[static_cast<std::size_t>(i)]={def2.eastGateX,0.f};
  crossedW.gateCooldown=30;
  // The cooldown blocks even a Confirm press, not just idle steps.
  auto blockedPress=idle(); blockedPress[0].interact=true;
  crossedW.step(blockedPress,15);
  require(!crossedW.crossedGate,"a cooldown-blocked gate sets no crossing");
  require(crossedW.retreatToMarket(15) && crossedW.area==ramen::AreaId::Market && !crossedW.crossedGate,"the safe return is not a gate crossing");
 }
 {
  // Walker separation (Boss-approved 2026-11-28): a moving walker
  // who reaches a stacked teammate is nudged apart; idle bodies
  // are obstacles and never displaced (the tether's idle rule);
  // separated walkers, absent slots, and non-exploring steps are
  // untouched. The push is a pure function of walkers + presence
  // + movers, so identical setups give bit-identical results.
  auto sepDist=[](const DistrictWorld& w,unsigned a,unsigned b) { const float dx=w.walkers[b].x-w.walkers[a].x,dz=w.walkers[b].z-w.walkers[a].z; return std::sqrt(dx*dx+dz*dz); };
  // One mover walks east out of an exact stack: the mover
  // separates, the idle teammate never moves.
  DistrictWorld sepW; sepW.enter(3); // two present players
  sepW.walkers[0]={0.f,0.f}; sepW.walkers[1]={0.f,0.f}; // exact stack
  auto east=idle(); east[0].x=1;
  sepW.step(east,3);
  require(sepDist(sepW,0,1)>kWalkSpeedPerTick,"separation: a mover leaves a stack faster than walking alone (walk step plus bounded push)");
  require(sepW.walkers[0].x<=kWalkSpeedPerTick+kWalkerSeparationMaxStep+1e-6f,"separation: one tick moves a walker at most the walk step plus the bounded push");
  require(sepW.walkers[1].x==0.f && sepW.walkers[1].z==0.f,"separation: the idle teammate is never displaced");
  for(int t=0;t<60;t++) sepW.step(east,3);
  require(sepDist(sepW,0,1)>=kWalkerSeparationDistance-0.02f,"separation: the mover ends clear of the stack");
  require(sepW.walkers[1].x==0.f && sepW.walkers[1].z==0.f,"separation: the idle teammate still has not moved");
  require(validWorld(sepW),"separation: pushed walkers stay in bounds");
  // Determinism: the same stack stepped the same way lands bit-identical.
  DistrictWorld sepW2; sepW2.enter(3);
  sepW2.walkers[0]={0.f,0.f}; sepW2.walkers[1]={0.f,0.f};
  for(int t=0;t<61;t++) sepW2.step(east,3);
  require(sepW2.walkers[0].x==sepW.walkers[0].x && sepW2.walkers[0].z==sepW.walkers[0].z && sepW2.walkers[1].x==sepW.walkers[1].x && sepW2.walkers[1].z==sepW.walkers[1].z,"separation: identical inputs give bit-identical positions");
  // Both movers stacked and walking together separate from each other.
  DistrictWorld pairW; pairW.enter(3);
  pairW.walkers[0]={0.f,0.f}; pairW.walkers[1]={0.f,0.f};
  auto bothEast=idle(); bothEast[0].x=1; bothEast[1].x=1;
  for(int t=0;t<60;t++) pairW.step(bothEast,3);
  require(sepDist(pairW,0,1)>=kWalkerSeparationDistance-0.02f,"separation: two movers walking together end separated");
  // Idle stack: nobody moves, so nobody is displaced.
  DistrictWorld idleStackW; idleStackW.enter(3);
  idleStackW.walkers[0]={0.f,0.f}; idleStackW.walkers[1]={0.f,0.f};
  for(int t=0;t<60;t++) idleStackW.step(idle(),3);
  require(idleStackW.walkers[0].x==0.f && idleStackW.walkers[1].x==0.f,"separation: an idle stack is left alone until someone moves");
  // Already separated: no movement at all.
  DistrictWorld farW; farW.enter(3);
  farW.walkers[0]={-2.f,0.f}; farW.walkers[1]={2.f,0.f};
  farW.step(east,3);
  require(std::abs(farW.walkers[0].x-(-2.f+kWalkSpeedPerTick))<1e-6f && farW.walkers[1].x==2.f,"separation: separated walkers get no push");
  // Absent slots neither push nor are pushed: one present player
  // on an absent player's spot walks the plain walk step.
  DistrictWorld soloW; soloW.enter(1);
  soloW.walkers[0]={0.f,0.f}; soloW.walkers[1]={0.f,0.f};
  soloW.step(east,1);
  require(std::abs(soloW.walkers[0].x-kWalkSpeedPerTick)<1e-6f && soloW.walkers[0].z==0.f,"separation: an absent slot does not push the present player");
  // Three-way moving stack spreads every pair.
  DistrictWorld trioW; trioW.enter(7);
  trioW.walkers[0]={1.f,1.f}; trioW.walkers[1]={1.f,1.f}; trioW.walkers[2]={1.f,1.f};
  auto trioEast=idle(); trioEast[0].x=1; trioEast[1].x=1; trioEast[2].x=1;
  // 60 ticks keeps the trio in open ground (x ~4.4). At 120 ticks the
  // Market's east bound (x=7, since the walking-space changes) pins all
  // three against the edge, where the wall clamp, not separation, decides
  // their spacing.
  for(int t=0;t<60;t++) trioW.step(trioEast,7);
  require(sepDist(trioW,0,1)>0.2f && sepDist(trioW,0,2)>0.2f && sepDist(trioW,1,2)>0.2f,"separation: a three-way moving stack spreads every pair");
  // Not exploring: step() returns early, no separation (menus and
  // the counter never reach the push; fights step the Arena).
  DistrictWorld idleW; idleW.enter(3); idleW.exploring=false;
  idleW.walkers[0]={0.f,0.f}; idleW.walkers[1]={0.f,0.f};
  idleW.step(east,3);
  require(idleW.walkers[0].x==0.f && idleW.walkers[1].x==0.f,"separation: a non-exploring step never separates");
 }
 // Deferred counter branch: a collapsed debate (or restaurant/
 // competition/late-night deferral) is not re-offered until the next
 // visit, and visits advance only at the counter, so exploration must
 // not refuse on it or the party soft-locks at the counter.
 for(int quest:{6,15,23,13}) {
  HEAP_SESSION(s); s.opening=MarketOpening::afterOrder(); s.progress.result=RunResult::Victory;
  s.story.visits=30; s.quests.stages[static_cast<std::size_t>(quest)]=2; s.meal.counterOpen=true;
  if(quest==6) s.storyQuests.debate.closedAt=30;
  if(quest==15) s.storyQuests.restaurant.deferredAt=30;
  if(quest==23) s.storyQuests.competition.deferredAt=30;
  if(quest==13) s.storyQuests.lateNight.deferredAt=30;
  require(s.exploreRefusalReason().empty(),"deferred counter branch does not refuse exploration");
  require(s.beginExploration(1),"deferred counter branch lets the party walk again");
 }
 { // Control: an undeferred pending branch still waits.
  HEAP_SESSION(s); s.opening=MarketOpening::afterOrder(); s.progress.result=RunResult::Victory;
  s.story.visits=30; s.quests.stages[6]=2; s.meal.counterOpen=true;
  require(!s.beginExploration(1),"undeferred pending branch still blocks exploration");
 }
 std::cout<<"world checks="<<checks<<" PASS; areas=10, detail slots=2, high props=8, mid props=2; no hardware/FPS measurement\n";
}
