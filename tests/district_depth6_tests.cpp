// District depth pass 6: gates, connectors, landmarks, colliders,
// walkability. Audited denominator: 12 districts, 30 directed gate
// crossings, 33 walk-to sites, 175 prop colliders, BFS walkability
// of every area (0.2 grid, colliders + deep water + Market counter
// as blockers, seeded from spawn/arrival/interior formations).
// Found: a slot joining at a gate holding Confirm crossed it unread
// on its first tick (the absent latch cleared every tick, unlike
// Dodge); areaNeighborOffset indexed kAreas out of bounds on a
// corrupt from and offset a Count non-neighbour by a full tile
// (Count matched an endpoint's empty link); worldText indexed
// kAreas/visits out of bounds on a corrupt area; a corrupt INT_MIN
// gateCooldown overflowed on decrement and a huge one pinned every
// gate shut; resolvePropCollision reported pushed for a NaN walker
// and left it NaN; RTWORLD v8 accepted non-canonical payloads with
// a matching hash. All 30 gates and 33 sites BFS-reachable.
#include <cmath>
#include <iostream>
#include <limits>
#include <queue>
#include <string>
#include <vector>
#include "gameplay/district_identity.h"
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
int main(){
 require(validWorldDefinitions(),"world definitions reciprocal and named");
 // Joiner rule at the gate: joining holding Confirm must release
 // first; release-then-press still crosses.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::Market; w.gateCooldown=0;
  w.walkers[0]={0.f,0.f}; w.walkers[1]={-6.f,0.f};
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  for(int t=0;t<3;t++) w.step(in,1);
  in[1].interact=true; w.step(in,3);
  require(w.area==AreaId::Market,"joining holding Confirm does not cross the gate unread");
  w.step(in,3);
  require(w.area==AreaId::Market,"still holding Confirm does not cross");
  in[1].interact=false; w.step(in,3);
  in[1].interact=true; w.step(in,3);
  require(w.area==AreaId::PortlandStreet,"release-then-press crosses the gate");
 }
 // Seen slot press still crosses (no regression for present party).
 {
  DistrictWorld w; w.enter(3); w.area=AreaId::Market; w.gateCooldown=0;
  w.walkers[1]={-6.f,0.f};
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  w.step(in,3); in[1].interact=true; w.step(in,3);
  require(w.area==AreaId::PortlandStreet,"present slot Confirm crosses");
 }
 // Neighbour offsets: real neighbours tile, everything else zero.
 {
  require(areaNeighborOffset(AreaId::Market,AreaId::Canal)==std::pair<float,float>{16.f,0.f},"east neighbour +16");
  require(areaNeighborOffset(AreaId::NorwichStreet,AreaId::WorcesterCommon)==std::pair<float,float>{0.f,-21.56f},"north neighbour -21.56");
  for(int bad:{12,-1,99}){
   require(areaNeighborOffset(static_cast<AreaId>(bad),AreaId::Market)==std::pair<float,float>{0.f,0.f},"corrupt from offsets zero");
   require(areaNeighborOffset(AreaId::Market,static_cast<AreaId>(bad))==std::pair<float,float>{0.f,0.f},"corrupt to offsets zero");
  }
  require(areaNeighborOffset(AreaId::ElmPark,AreaId::Count)==std::pair<float,float>{0.f,0.f},"Count is not Elm Park's west neighbour");
  require(areaNeighborOffset(AreaId::TechnocopiaLobby,AreaId::Count)==std::pair<float,float>{0.f,0.f},"Count is not the lobby's neighbour");
  require(areaNeighborOffset(AreaId::ShrewsburyStreet,AreaId::Count)==std::pair<float,float>{0.f,0.f},"Count is not Shrewsbury's east neighbour");
 }
 // Corrupt area guide fails closed; valid guide unchanged shape.
 for(int bad:{12,-1,99}){
  DistrictWorld w; w.enter(1); w.area=static_cast<AreaId>(bad);
  require(worldText(w,1).empty(),"corrupt area guide is empty");
 }
 {
  DistrictWorld w; w.enter(1);
  require(worldText(w,1).find("WALKING | Worcester Public Market")!=std::string::npos,"Market guide names the district");
 }
 // Corrupt cooldowns clamp, never overflow, never pin forever.
 {
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true;
  DistrictWorld w; w.enter(1); w.gateCooldown=std::numeric_limits<int>::min();
  w.step(in,1); require(w.gateCooldown==0,"INT_MIN cooldown clamps to zero");
  w.gateCooldown=std::numeric_limits<int>::max(); w.step(in,1);
  require(w.gateCooldown==99999,"huge cooldown clamps to the cap");
  w.gateCooldown=15; w.step(in,1); require(w.gateCooldown==14,"authored cooldown decrements by one");
 }
 // NaN walker: prop resolve fails closed, step still repairs.
 {
  float x=std::numeric_limits<float>::quiet_NaN(),z=0.f;
  require(!resolvePropCollision(AreaId::WorcesterCommon,x,z),"NaN walker is not pushed");
  float ix=std::numeric_limits<float>::infinity(),iz=0.f;
  require(!resolvePropCollision(AreaId::WorcesterCommon,ix,iz),"infinite walker is not pushed");
  DistrictWorld w; w.enter(1);
  w.walkers[0]={std::numeric_limits<float>::quiet_NaN(),0.f};
  std::array<Input,12> in{}; for(auto& i:in) i.connected=true; in[0].x=1.f;
  for(int t=0;t<10;t++) w.step(in,1);
  require(std::isfinite(w.walkers[0].x) && validWorld(w),"step repairs a NaN walker to a valid world");
 }
 // Corrupt arrival side: default grid, inside bounds, no gate disc.
 for(int bad:{0,3,-3,99}){
  const auto f=DistrictWorld::arrivalFormation(bad,kAreas[0]);
  for(const auto& wk:f) require(std::abs(wk.x)<=kWalkBoundX && std::abs(wk.z)<=kWalkBoundZ,"corrupt-side formation inside walk bounds");
 }
 // RTWORLD v8 canonicality; refusal mutates nothing.
 {
  DistrictWorld w; w.enter(1); w.area=AreaId::Canal; w.visited=3; w.visits[1]=1;
  const std::string s=saveWorld(w);
  DistrictWorld d; require(loadWorld(s,d) && d.area==AreaId::Canal,"canonical v8 loads");
  const auto nl=s.find('\n'); const std::string payload=s.substr(nl+1);
  const std::string variants[]={"0"+payload,"+"+payload,payload+" ",payload+"\n"};
  for(const auto& v:variants){
   const std::string forged="RTWORLD 8 "+std::to_string(mealHash(v))+"\n"+v;
   DistrictWorld keep; keep.enter(1);
   require(!loadWorld(forged,keep),"non-canonical v8 refused");
   require(keep.area==AreaId::Market,"refused load mutates nothing");
  }
  const std::string badHeader="RTWORLD 08 "+std::to_string(mealHash(payload))+"\n"+payload;
  DistrictWorld keep; require(!loadWorld(badHeader,keep),"non-canonical header refused");
 }
 // Landmarks: every district has an identity with sign + landmark.
 {
  int named=0;
  for(const auto& def:kAreas){
   const auto* id=districtIdentity(def.id);
   require(id!=nullptr && id->signText && *id->signText && id->landmark && *id->landmark,"every district sign and landmark named");
   ++named;
  }
  require(named==12,"12 district identities");
  require(districtIdentity(AreaId::Count)==nullptr,"Count has no identity");
 }
 // Colliders: 166 (grok RT-13 grid 157 + 9 Living Worcester
 // entrance posts/menu boards; main 178 - 12 removed gate arch
 // posts), all finite, named, in a real area, sane radius.
 {
  require(kPropColliders.size()==166,"166 prop colliders (RT-13 grid + Living Worcester entrances)");
  for(const auto& c:kPropColliders){
   const int a=static_cast<int>(c.area);
   require(a>=0 && a<kWorldAreas && std::isfinite(c.x) && std::isfinite(c.z) && c.r>0.f && c.r<=2.f && c.name && *c.name,"collider finite, named, real area");
  }
 }
 // Walkability BFS: every gate disc and every site reachable.
 {
  const float step=0.2f; const int NX=71,NZ=94;
  auto blocked=[](AreaId area,float x,float z){
   if(area==AreaId::Market && std::abs(x)<2.95f && z<-8.38f) return true;
   for(const auto& c:kPropColliders) if(c.area==area){ const float dx=x-c.x,dz=z-c.z,rr=c.r+0.32f; if(dx*dx+dz*dz<rr*rr) return true; }
   for(const auto& r:kDeepWaterRects) if(r.area==area && insideWaterRect(r,x,z,0.32f) && !insideWaterRect(kFootbridgeRect,x,z,0.f)) return true;
   return false;
  };
  int directed=0,sites=0;
  for(const auto& def:kAreas){
   std::vector<char> seen(static_cast<std::size_t>(NX*NZ),0);
   std::queue<std::pair<int,int>> q;
   std::vector<std::pair<float,float>> seeds{{0.f,0.f}};
   const struct{int side;AreaId dest;} sides[4]={{-1,def.west},{1,def.east},{-2,def.south},{2,def.north}};
   for(const auto& sd:sides) if(sd.dest!=AreaId::Count){
    const auto f=DistrictWorld::arrivalFormation(-sd.side,def);
    for(const auto& wk:f) seeds.push_back({wk.x,wk.z});
   }
   if(def.id==AreaId::TechnocopiaLobby || def.id==AreaId::TechnocopiaResearch){
    const auto f=DistrictWorld::elevatorFormation();
    for(const auto& wk:f) seeds.push_back({wk.x,wk.z});
   }
   if(def.id==AreaId::PortlandStreet){
    const auto f=DistrictWorld::portlandExitFormation();
    for(const auto& wk:f) seeds.push_back({wk.x,wk.z});
   }
   auto cell=[&](float x,float z){ return std::pair<int,int>{static_cast<int>(std::lround((x+7.f)/step)),static_cast<int>(std::lround((z+9.28f)/step))}; };
   for(const auto& s:seeds){
    const auto [ix,iz]=cell(s.first,s.second);
    if(ix<0||ix>=NX||iz<0||iz>=NZ) continue;
    if(blocked(def.id,-7.f+ix*step,-9.28f+iz*step) || seen[static_cast<std::size_t>(iz*NX+ix)]) continue;
    seen[static_cast<std::size_t>(iz*NX+ix)]=1; q.push({ix,iz});
   }
   while(!q.empty()){
    const auto [ix,iz]=q.front(); q.pop();
    const int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    for(const auto& dd:d){
     const int jx=ix+dd[0],jz=iz+dd[1];
     if(jx<0||jx>=NX||jz<0||jz>=NZ || seen[static_cast<std::size_t>(jz*NX+jx)]) continue;
     if(blocked(def.id,-7.f+jx*step,-9.28f+jz*step)) continue;
     seen[static_cast<std::size_t>(jz*NX+jx)]=1; q.push({jx,jz});
    }
   }
   auto reachable=[&](auto&& pred){
    for(int iz=0;iz<NZ;iz++) for(int ix=0;ix<NX;ix++)
     if(seen[static_cast<std::size_t>(iz*NX+ix)] && pred(-7.f+ix*step,-9.28f+iz*step)) return true;
    return false;
   };
   for(const auto& sd:sides){
    if(sd.dest==AreaId::Count) continue;
    ++directed;
    require(reachable([&](float x,float z){ DistrictWorld probe; probe.area=def.id; probe.walkers[0]={x,z}; return probe.gateSide(0)==sd.side; }),"every gate disc walk-reachable");
   }
   for(const auto& site:kSites){
    if(site.area!=def.id) continue;
    ++sites;
    require(reachable([&](float x,float z){ const float dx=x-site.x,dz=z-site.z; return dx*dx+dz*dz<=4.f; }),"every site trigger walk-reachable");
   }
  }
  require(directed==24,"24 directed crossings walk-audited (RT-13 grid)");
  require(sites==34,"34 sites walk-audited (the Green Street doors joined 2026-12-13)");
 }
 std::cout<<"district_depth6 "<<checks<<" checks pass\n";
 return 0;
}
