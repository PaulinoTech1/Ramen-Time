// Street connectivity (Historical Worcester M8, RT-13 grid): north/south
// cross-streets join the two grid rows: Foster Street between Worcester
// Common and Norwich Street (RT-13 replaced Main Street, which could not
// lie flat on the grid), and Green Street and Franklin Street between
// Southbridge Street and Portland Street. North/south gates are walkable, route planning uses
// them, the street text names them, and a press at the Southbridge north
// gate travels instead of examining the Totality wall 1.8 units away.
#include "gameplay/session.h"
#include "gameplay/world_map.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"street connectivity assertion failed: "<<message<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
bool near(float a,float b,float eps=0.001f) { return std::fabs(a-b)<=eps; }
void walkToCrossGate(ramen::DistrictWorld& w,unsigned player=0,int side=2) {
 // side +2 north (0,-6.1), -2 south (0,6.1). Walks in x and z; the
 // west/east helper in world_tests only walks x.
 const auto start=w.area;
 for(int t=0;t<500;t++) {
  if(w.area!=start) return; // travel during the walk is unexpected after Confirm-to-cross
  const auto& p=w.walkers[player];
  const float tz=side>0?-9.28f:9.28f;
  const float dx=0.f-p.x,dz=tz-p.z;
  if(w.gateSide(player)==side && w.gateCooldown==0) return; // in the cross-gate trigger zone (travel's own rule): separated bodies cannot share the exact gate centre
  auto in=idle();
  // The player tether (gameplay/tether.h) blocks a lone player from
  // crossing while the group is far behind, so the whole present party
  // walks to the cross gate together.
  for(unsigned i=0;i<12;i++) if((15u&(1u<<i))!=0) { const auto& q=w.walkers[i]; in[i].x=std::clamp((0.f-q.x)/.04f,-1.f,1.f); in[i].z=std::clamp((tz-q.z)/.04f,-1.f,1.f); }
  w.step(in,15);
 }
 require(false,"cross-street gate reachable at walking speed");
}
void cross(ramen::DistrictWorld& w,unsigned player=0) { w.step(idle(),15); auto in=idle(); in[player].interact=true; w.step(in,15); w.step(idle(),15); }
ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; return s; }
} // namespace
int main() {
 // --- The two links exist, are reciprocal, and are named ---
 require(validWorldDefinitions(),"the area definitions are valid with the cross-street links");
 require(kAreas[static_cast<std::size_t>(AreaId::WorcesterCommon)].south==AreaId::NorwichStreet,"the Common's south gate goes to Norwich Street (RT-13 grid)");
 require(std::string(kAreas[static_cast<std::size_t>(AreaId::WorcesterCommon)].southStreet)=="Foster Street","the Common-to-Norwich link is Foster Street");
 require(kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)].north==AreaId::WorcesterCommon,"Norwich Street's north gate goes to the Common");
 require(std::string(kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)].northStreet)=="Foster Street","the Norwich-to-Common link is Foster Street");
 require(kAreas[static_cast<std::size_t>(AreaId::KelleySquare)].north==AreaId::Count,"RT-13 grid: Kelley Square has no north gate (Main Street is not a gate)");
 require(kAreas[static_cast<std::size_t>(AreaId::SouthbridgeStreet)].north==AreaId::PortlandStreet,"Southbridge Street's north gate goes to Portland Street");
 require(std::string(kAreas[static_cast<std::size_t>(AreaId::SouthbridgeStreet)].northStreet)=="Green Street and Franklin Street","the Southbridge-to-Portland link is Green Street and Franklin Street");
 require(kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].south==AreaId::SouthbridgeStreet,"Portland Street's south gate goes to Southbridge Street");
 require(std::string(kAreas[static_cast<std::size_t>(AreaId::PortlandStreet)].southStreet)=="Green Street and Franklin Street","the Portland-to-Southbridge link is Green Street and Franklin Street");
 require(kAreas[static_cast<std::size_t>(AreaId::Market)].south==AreaId::QuinsigamondLake,"the Market connects to the lake");
 require(kAreas[static_cast<std::size_t>(AreaId::Canal)].south==AreaId::Count,"RT-13 grid: the Canal has no south gate");
 require(kAreas[static_cast<std::size_t>(AreaId::KelleySquare)].south==AreaId::ShrewsburyStreet,"Kelley Square connects to Shrewsbury Street");
 require(kAreas[static_cast<std::size_t>(AreaId::NorwichStreet)].west==AreaId::ElmPark,"Norwich Street connects west to Elm Park");
 // --- gateSide: -2 south, +2 north, 0 where there is no cross gate ---
 {
  DistrictWorld w; w.enter(15); w.area=AreaId::SouthbridgeStreet;
  w.walkers[0]={0.f,-9.28f}; require(w.gateSide(0)==2 && w.nearGate(0),"the Southbridge north gate reads +2");
  w.walkers[0]={0.f,9.28f}; require(w.gateSide(0)==0 && !w.nearGate(0),"Southbridge Street has no south gate");
  w.walkers[0]={0.f,0.f}; require(w.gateSide(0)==0,"mid-street is no gate");
  w.area=AreaId::PortlandStreet; w.walkers[0]={0.f,9.28f}; require(w.gateSide(0)==-2 && w.nearGate(0),"the Portland south gate reads -2");
  w.area=AreaId::NorwichStreet; w.walkers[0]={0.f,-9.28f}; require(w.gateSide(0)==2,"the Norwich north gate reads +2");
  w.area=AreaId::WorcesterCommon; w.walkers[0]={0.f,9.28f}; require(w.gateSide(0)==-2,"the Common south gate reads -2");
  w.area=AreaId::Market; w.walkers[0]={0.f,-9.28f}; require(w.gateSide(0)==0,"the Market has no north gate");
  w.area=AreaId::TechnocopiaLobby; w.walkers[0]={0.f,-9.28f}; require(w.gateSide(0)==0,"the interiors have no gates at all");
 }
 // --- Walking the cross-streets: both links, both directions ---
 {
  DistrictWorld w; w.enter(15);
  // West to Portland Street, then south to Southbridge Street (RT-13 grid).
  auto walkEast=[&](int side=1) {
   const auto start=w.area;
   for(int t=0;t<500;t++) { if(w.area!=start) return; const auto& def=kAreas[static_cast<std::size_t>(w.area)]; const float gx=side<0?def.westGateX:def.eastGateX; const auto& p=w.walkers[0]; const float dx=gx-p.x; if(w.gateSide(0)==side && w.gateCooldown==0) return; auto in=idle(); /* gate trigger zone arrival, as in walkToCrossGate */ for(unsigned i=0;i<12;i++) if((15u&(1u<<i))!=0) { const auto& q=w.walkers[i]; in[i].x=std::clamp((gx-q.x)/.04f,-1.f,1.f); in[i].z=std::clamp(-q.z/.04f,-1.f,1.f); } w.step(in,15); }
   require(false,"east/west gate reachable");
  };
  walkEast(-1); cross(w); require(w.area==AreaId::PortlandStreet && w.visits[4]==1,"Market west to Portland Street");
  walkToCrossGate(w,0,-2); cross(w);
  require(w.area==AreaId::SouthbridgeStreet && w.visited==145 && w.visits[7]==1,"Portland Street south to Southbridge Street with persistent visit");
  require(near(w.walkers[0].z,-6.03f,0.01f),"arrival is inside the Southbridge north gate");
  // Southbridge Street north to Portland Street via Green and Franklin.
  walkToCrossGate(w,0,2); cross(w);
  require(w.area==AreaId::PortlandStreet && (w.visited&16u)!=0 && w.visits[4]==2,"Southbridge Street north to Portland Street with persistent visit");
  require(near(w.walkers[0].z,6.03f,0.01f) && std::abs(w.walkers[0].x)<=0.91f,"arrival is inside the Portland south gate, clear of boss discs");
  // Back south to Southbridge Street.
  walkToCrossGate(w,0,-2); cross(w);
  require(w.area==AreaId::SouthbridgeStreet && w.visits[7]==2,"Portland Street south returns to Southbridge Street");
  require(near(w.walkers[0].z,-6.03f,0.01f),"arrival is inside the Southbridge north gate, clear of boss discs");
  // A held interact at a cross gate never causes travel on its own: the
  // travel cooldown blocks crossing while it runs, and a fresh Confirm
  // edge is required after it expires. Step clear of the gate before the
  // cooldown expires, so the block below still starts in Southbridge Street.
  w.walkers[0]={0.f,-9.28f}; auto in=idle(); in[0].interact=true; for(int t=0;t<26;t++) w.step(in,15);
  require(w.area==AreaId::SouthbridgeStreet,"held interact inside the travel cooldown never travels at a cross gate");
  w.walkers[0]={0.f,0.f}; for(int t=0;t<5;t++) w.step(in,15);
  require(w.area==AreaId::SouthbridgeStreet,"stepping clear of the gate keeps the party in Southbridge Street");
  // Norwich Street north to the Common via Foster Street, and back south.
  walkEast( -1); cross(w); require(w.area==AreaId::NorwichStreet && w.visits[8]==1,"Southbridge Street west to Norwich Street (RT-13 grid)");
  walkToCrossGate(w,0,2); cross(w);
  require(w.area==AreaId::WorcesterCommon && (w.visited&8u)!=0 && w.visits[3]==1,"Norwich Street north to the Common via Foster Street");
  walkToCrossGate(w,0,-2); cross(w);
  require(w.area==AreaId::NorwichStreet && w.visits[8]==2,"the Common south returns to Norwich Street via Foster Street");
  require(saveWorld(w).rfind("RTWORLD 8 ",0)==0,"cross-street travel writes the current world format");
  DistrictWorld restored; require(loadWorld(saveWorld(w),restored) && saveWorld(restored)==saveWorld(w),"cross-street world round-trips");
 }
 // --- Route planning uses the cross-streets ---
 {
  float e=0;
  require(mapEdge(AreaId::NorwichStreet,AreaId::WorcesterCommon,e) && near(e,kMapEdgeNorthSouth),"Norwich Street and the Common are joined by Foster Street (north/south, 17.5 units)");
  require(mapEdge(AreaId::WorcesterCommon,AreaId::NorwichStreet,e) && near(e,kMapEdgeNorthSouth),"the Foster Street edge is reciprocal");
  require(!mapEdge(AreaId::KelleySquare,AreaId::WorcesterCommon,e),"RT-13 grid: Kelley Square and the Common are not joined");
  require(mapEdge(AreaId::SouthbridgeStreet,AreaId::PortlandStreet,e) && near(e,kMapEdgeNorthSouth),"Southbridge Street and Portland Street are joined by Green Street and Franklin Street (13 units)");
  require(!mapEdge(AreaId::Market,AreaId::SouthbridgeStreet,e),"Market and Southbridge Street are still not directly joined");
  const auto s=mapRoute(AreaId::Market,AreaId::SouthbridgeStreet);
  require(s.path.size()==3 && s.path[0]==AreaId::Market && s.path[1]==AreaId::PortlandStreet && s.path[2]==AreaId::SouthbridgeStreet,"the Market-to-Southbridge route now goes via Portland Street, not the long way round");
  require(near(s.distance,13+kMapEdgeNorthSouth),"the Market-to-Southbridge route is 30.5 units via the cross-street (13 west + 17.5 south, RT-13)");
  require(near(s.walkSeconds,(13+kMapEdgeNorthSouth)/(kWalkSpeedPerTick*60.f),0.01f),"the route ETA uses the configured walking speed");
  require(near(s.scooterSeconds,s.walkSeconds/2,0.01f),"a scooter halves the Southbridge walk");
  const auto ns=mapRoute(AreaId::NorwichStreet,AreaId::SouthbridgeStreet);
  require(ns.path.size()==2 && ns.path[1]==AreaId::SouthbridgeStreet,"the Norwich-to-Southbridge route is one east hop on the south row (RT-13 grid)");
  require(near(ns.distance,13),"the Norwich-to-Southbridge route is 13 units");
  const auto k=mapRoute(AreaId::Market,AreaId::KelleySquare);
  require(k.path.size()==3 && near(k.distance,26),"the Market-to-Kelley route is unchanged at 26 units via the Canal");
  const auto n=mapRoute(AreaId::Market,AreaId::NorwichStreet);
  require(n.path.size()==4 && n.path[1]==AreaId::PortlandStreet && n.path[2]==AreaId::WorcesterCommon && near(n.distance,26+kMapEdgeNorthSouth),"the Market-to-Norwich route goes west through Portland Street and the Common, then south on Foster Street, in 43.5 units (RT-13 grid)");
 }
 // --- The street text and the map name the cross-streets ---
 {
  DistrictWorld w; w.enter(15);
  w.area=AreaId::NorwichStreet; const auto norwichText=worldText(w,15);
  require(norwichText.find("North gate (top, stone arch)")!=std::string::npos && norwichText.find("Foster Street")!=std::string::npos,"Norwich Street text names the Foster Street north gate");
  w.area=AreaId::WorcesterCommon; const auto commonText=worldText(w,15);
  require(commonText.find("South gate (bottom, stone arch)")!=std::string::npos && commonText.find("Foster Street")!=std::string::npos,"Common text names the Foster Street south gate");
  w.area=AreaId::SouthbridgeStreet; const auto southText=worldText(w,15);
  require(southText.find("North gate (top, stone arch)")!=std::string::npos && southText.find("Green Street")!=std::string::npos && southText.find("Franklin Street")!=std::string::npos,"Southbridge text names the Green Street and Franklin Street north gate");
  w.area=AreaId::PortlandStreet; const auto portlandText=worldText(w,15);
  require(portlandText.find("South gate (bottom, stone arch)")!=std::string::npos && portlandText.find("Franklin Street")!=std::string::npos,"Portland text names the Franklin Street south gate");
  w.area=AreaId::Market; const auto marketText=worldText(w,15);
  require(marketText.find("North gate")==std::string::npos && marketText.find("South gate")!=std::string::npos && marketText.find("Shrewsbury Street")!=std::string::npos,"the Market names its south cross-street");
  require(marketText.find("Cross-streets: Foster Street")!=std::string::npos,"the street header names both cross-streets");
  DistrictWorld m; m.enter(15); m.visited|=(1u<<static_cast<unsigned>(AreaId::NorwichStreet))|(1u<<static_cast<unsigned>(AreaId::WorcesterCommon));
  BossProgress p; const auto map=mapText(m,p);
  require(map.find("Cross-street: south on Foster Street to Norwich Street")!=std::string::npos,"the map names the Foster Street link from the Common");
  require(map.find("Cross-street: north on Foster Street to Worcester Common")!=std::string::npos,"the map names the Foster Street link from Norwich Street");
 }
 // --- Session: walking into the north gate travels; a wall press still examines ---
 {
  Session s=ready();
  require(s.beginExploration(15),"postfight walking opens");
  s.world.area=AreaId::SouthbridgeStreet; s.world.visited|=1u<<7; s.world.visits[7]=1;
  for(int i=0;i<4;i++) s.world.walkers[static_cast<std::size_t>(i)]={0.f,-9.28f}; s.world.gateCooldown=0;
  s.step(idle(),15); auto in=idle(); in[0].interact=true; s.step(in,15);
  require(s.world.area==AreaId::PortlandStreet,"a press at the Southbridge north gate travels to Portland Street");
  require(s.totalityWall.interactionsThisVisit==0,"the gate press did not examine the Totality wall");
  s.step(idle(),15);
  s.world.walkers[0]={0.f,-2.f}; s.world.gateCooldown=0;
  s.step(idle(),15); in=idle(); in[0].interact=true; s.step(in,15);
  require(s.world.area==AreaId::PortlandStreet,"standing at the wall in Portland Street does nothing to the area");
  // Walk back south, then examine the wall from the wall itself.
  for(int i=0;i<4;i++) s.world.walkers[static_cast<std::size_t>(i)]={0.f,9.28f}; s.world.gateCooldown=0;
  s.step(idle(),15); in=idle(); in[0].interact=true; s.step(in,15);
  require(s.world.area==AreaId::SouthbridgeStreet,"Portland Street south returns to Southbridge Street");
  s.step(idle(),15);
  s.world.walkers[0]={0.f,-2.f}; s.world.gateCooldown=0;
  s.step(idle(),15); in=idle(); in[0].interact=true; s.step(in,15);
  require(s.world.area==AreaId::SouthbridgeStreet && s.totalityWall.interactionsThisVisit==1,"standing at the wall still examines it");
 }
 std::cout<<"street connectivity checks="<<checks<<" PASS\n";
}
