// World topology and travel consistency (RT-12, Grok Bot, 2026-12-14).
// Host test that pins the travel rules of the district graph:
//  - kAreas is indexed by AreaId, every street gate leads to a real area,
//    and every connection is two-way with the matching opposite side;
//  - gate positions sit on the side they are named for (west x<0, east
//    x>0, south z>0, north z<0), so compass words, labels and geometry agree;
//  - the gate prompt names the gate's own compass side and the area the
//    gate actually leads to;
//  - crossing any of the 24 directed gates lands every party slot at the
//    matching gate on the other side, outside every gate trigger, inside
//    the walk bounds and not inside a solid prop;
//  - every area is reachable from the Market (street gates, Technocopia
//    door and elevator), and Collect returns to the Market from anywhere;
//  - route hops, hop sides and the first-hop text agree with kAreas;
//  - from the Technocopia interiors the direction clause names the same
//    Portland gate as the guard-aware route from Portland Street, and the
//    research floor names the elevator down to the lobby.
//  - RT-13: every gate agrees with one flat world grid (kAreaGrid), the
//    route length is the street's block length, and the 3D map schematic
//    plots the same grid with no overlapping blocks.
#include <array>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/world_map.h"
static int checks{};
static int failures{};
static void require(bool ok,const std::string& what) { checks++; if(!ok) { failures++; std::cout<<"FAIL: "<<what<<"\n"; } }
using namespace ramen;
static std::string nm(AreaId a) { return mapAreaValid(a)?areaShortName(a):std::string("none"); }
static const int kSides[4]={-1,1,-2,2};
static AreaId sideDest(const AreaDefinition& d,int s) { return s==-1?d.west:s==1?d.east:s==-2?d.south:d.north; }
static bool outdoor(AreaId a) { return a!=AreaId::TechnocopiaLobby && a!=AreaId::TechnocopiaResearch && mapAreaValid(a); }

int main() {
 // 1. Table indexing and two-way connections.
 for(int a=0;a<kWorldAreas;a++) {
  const auto& d=kAreas[static_cast<std::size_t>(a)];
  require(static_cast<int>(d.id)==a,"kAreas["+std::to_string(a)+"] holds its own AreaId");
  if(!outdoor(static_cast<AreaId>(a))) continue;
  for(int s:kSides) {
   const AreaId to=sideDest(d,s);
   if(to==AreaId::Count) continue;
   require(outdoor(to),nm(d.id)+" gate leads to an outdoor area");
   const auto& e=kAreas[static_cast<std::size_t>(to)];
   require(sideDest(e,-s)==d.id,"two-way: "+nm(d.id)+" side "+std::to_string(s)+" -> "+nm(to)+" returns by the opposite side");
   // Gate geometry agrees with the compass word.
   if(s==-1) require(d.westGateX<0.f,nm(d.id)+" west gate is on the west side (x<0)");
   if(s==1) require(d.eastGateX>0.f,nm(d.id)+" east gate is on the east side (x>0)");
   if(s==-2) require(d.southGateZ>0.f,nm(d.id)+" south gate is on the south side (z>0)");
   if(s==2) require(d.northGateZ<0.f,nm(d.id)+" north gate is on the north side (z<0)");
  }
 }

 // 2. Gate prompts name their own side and the real destination.
 for(int a=0;a<kWorldAreas;a++) {
  if(!outdoor(static_cast<AreaId>(a))) continue;
  const auto& d=kAreas[static_cast<std::size_t>(a)];
  for(int s:kSides) {
   const AreaId to=sideDest(d,s);
   if(to==AreaId::Count) continue;
   DistrictWorld w; w.enter(1u); w.area=static_cast<AreaId>(a);
   w.visited=0xfffu; // every destination visited, so the prompt may name it
   const float gx=s==-1?d.westGateX:s==1?d.eastGateX:0.f;
   const float gz=s==-2?d.southGateZ:s==2?d.northGateZ:0.f;
   w.walkers[0]={gx,gz};
   require(w.gateSide(0)==s,nm(d.id)+" standing at its side "+std::to_string(s)+" gate reads that side");
   require(w.gateDestination(0)==to,nm(d.id)+" side "+std::to_string(s)+" gate destination is "+nm(to));
   const std::string p=w.gatePrompt(0);
   const std::string side=gateSideWord(s);
   std::string cap=side; cap[0]=static_cast<char>(cap[0]-'a'+'A');
   const bool namesSide=p.find(side+" street")!=std::string::npos || p.rfind(cap+" street",0)==0;
   require(namesSide,nm(d.id)+" side "+std::to_string(s)+" prompt names the "+side+" gate: "+p);
   const std::string full=kAreas[static_cast<std::size_t>(to)].name;
   const std::string shortName=full.substr(0,full.find(" - "));
   require(p.find(shortName)!=std::string::npos,nm(d.id)+" side "+std::to_string(s)+" prompt names "+shortName+": "+p);
   require(mapHopSide(d.id,to)==s,"mapHopSide agrees with kAreas for "+nm(d.id)+" -> "+nm(to));
  }
 }

 // 3. Arrivals: matching gate, outside triggers, in bounds, clear of props.
 int directed=0;
 for(int a=0;a<kWorldAreas;a++) {
  if(!outdoor(static_cast<AreaId>(a))) continue;
  const auto& d=kAreas[static_cast<std::size_t>(a)];
  for(int s:kSides) {
   const AreaId to=sideDest(d,s);
   if(to==AreaId::Count) continue;
   directed++;
   DistrictWorld w; w.enter(1u); w.area=static_cast<AreaId>(a);
   const float gx=s==-1?d.westGateX:s==1?d.eastGateX:0.f;
   const float gz=s==-2?d.southGateZ:s==2?d.northGateZ:0.f;
   for(auto& wk:w.walkers) wk={gx,gz};
   std::array<Input,12> idle{};
   for(int k=0;k<60;k++) w.step(idle,1u);
   const bool ok=w.travel(0,1u);
   require(ok && w.area==to,"travel "+nm(d.id)+" side "+std::to_string(s)+" reaches "+nm(to));
   if(!ok || w.area!=to) continue;
   const auto& e=kAreas[static_cast<std::size_t>(to)];
   const int rs=-s;
   const float agx=rs==-1?e.westGateX:rs==1?e.eastGateX:0.f;
   const float agz=rs==-2?e.southGateZ:rs==2?e.northGateZ:0.f;
   for(int i=0;i<12;i++) {
    const auto& p=w.walkers[static_cast<std::size_t>(i)];
    const std::string who="arrival slot "+std::to_string(i)+" in "+nm(to)+" from "+nm(d.id);
    require(w.gateSide(static_cast<unsigned>(i))==0,who+" is outside every gate trigger");
    require(std::fabs(p.x)<=kWalkBoundX+0.001f && std::fabs(p.z)<=kWalkBoundZ+0.001f,who+" is inside the walk bounds");
    const float dist=std::hypot(p.x-agx,p.z-agz);
    require(dist<=6.0f,who+" stands by the matching gate (dist "+std::to_string(dist)+")");
    // On the inside of the arrival gate, not past it.
    if(rs==-1) require(p.x>agx,who+" is inside the west arrival gate");
    if(rs==1) require(p.x<agx,who+" is inside the east arrival gate");
    if(rs==-2) require(p.z<agz,who+" is inside the south arrival gate");
    if(rs==2) require(p.z>agz,who+" is inside the north arrival gate");
    for(const auto& c:kPropColliders) {
     if(c.area!=to) continue;
     require(std::hypot(p.x-c.x,p.z-c.z)>=c.r+0.32f-0.02f,who+" is not inside "+c.name);
    }
   }
  }
 }
 require(directed==24,"twenty-four directed street gates (RT-13 grid: 12 two-way streets)");
 // 3b. RT-13 grid (Boss 2026-12-14, "expand the map to resolve stacked
 // areas"): every gate agrees with one flat world grid. A west gate
 // leads to a district on the same row further west (east, south and
 // north likewise), no district stands in the street between, and no
 // two outdoor districts share a block. The 3D map schematic plots the
 // same grid, so the map and the gates cannot disagree.
 require(worldGridConsistent(),"every street gate agrees with the world grid");
 for(int a=0;a<kWorldAreas;a++) {
  const auto id=static_cast<AreaId>(a);
  if(!outdoor(id)) continue;
  const auto& d=kAreas[static_cast<std::size_t>(a)];
  const auto& p=kAreaGrid[static_cast<std::size_t>(a)];
  for(int b=a+1;b<kWorldAreas;b++) if(outdoor(static_cast<AreaId>(b))) require(p.x!=kAreaGrid[static_cast<std::size_t>(b)].x || p.z!=kAreaGrid[static_cast<std::size_t>(b)].z,nm(id)+" and "+nm(static_cast<AreaId>(b))+" sit on different blocks");
  const AreaId nb[4]={d.west,d.east,d.south,d.north};
  const int sx[4]={-1,1,0,0},sz[4]={0,0,1,-1};
  const char* word[4]={"west","east","south","north"};
  for(int k=0;k<4;k++) {
   if(nb[k]==AreaId::Count) continue;
   const auto& q=kAreaGrid[static_cast<std::size_t>(nb[k])];
   const int len=gridStreetBlocks(id,nb[k]);
   require(len>=1 && len<=2,nm(id)+" "+word[k]+" street spans one or two blocks");
   require(q.x-p.x==sx[k]*len && q.z-p.z==sz[k]*len,nm(id)+" "+word[k]+" gate leads "+word[k]+" on the grid to "+nm(nb[k]));
   float dist=0;
   require(mapEdge(id,nb[k],dist) && std::fabs(dist-(k<2?kMapEdgeOutdoor:kMapEdgeNorthSouth)*static_cast<float>(len))<1e-3f,nm(id)+" "+word[k]+" route length is its block length");
   const auto sa=mapSchematicPos(id),sb=mapSchematicPos(nb[k]);
   if(k==0) require(sb.x<sa.x && std::fabs(sb.z-sa.z)<1e-4f,nm(id)+" west neighbour is drawn west on the 3D map");
   if(k==1) require(sb.x>sa.x && std::fabs(sb.z-sa.z)<1e-4f,nm(id)+" east neighbour is drawn east on the 3D map");
   if(k==2) require(sb.z>sa.z && std::fabs(sb.x-sa.x)<1e-4f,nm(id)+" south neighbour is drawn south on the 3D map");
   if(k==3) require(sb.z<sa.z && std::fabs(sb.x-sa.x)<1e-4f,nm(id)+" north neighbour is drawn north on the 3D map");
  }
 }
 // The schematic blocks never overlap (half-extents 0.68 x 0.72).
 for(int a=0;a<kWorldAreas;a++) for(int b=a+1;b<kWorldAreas;b++) {
  const auto pa=mapSchematicPos(static_cast<AreaId>(a)),pb=mapSchematicPos(static_cast<AreaId>(b));
  require(std::fabs(pa.x-pb.x)>=1.36f || std::fabs(pa.z-pb.z)>=1.44f,"3D map blocks "+nm(static_cast<AreaId>(a))+" and "+nm(static_cast<AreaId>(b))+" do not overlap");
 }

 // 4. Reachability from the Market, including Technocopia.
 {
  unsigned seen=1u<<static_cast<unsigned>(AreaId::Market);
  bool grew=true;
  while(grew) { grew=false;
   for(int a=0;a<kWorldAreas;a++) {
    if((seen&(1u<<a))==0) continue;
    const auto& d=kAreas[static_cast<std::size_t>(a)];
    for(AreaId n:{d.west,d.east,d.south,d.north}) if(n!=AreaId::Count && (seen&(1u<<static_cast<unsigned>(n)))==0) { seen|=1u<<static_cast<unsigned>(n); grew=true; }
    float dist=0;
    for(int b=0;b<kWorldAreas;b++) if(mapEdge(static_cast<AreaId>(a),static_cast<AreaId>(b),dist) && (seen&(1u<<b))==0) { seen|=1u<<b; grew=true; }
   }
  }
  for(int a=0;a<kWorldAreas;a++) require((seen&(1u<<a))!=0,nm(static_cast<AreaId>(a))+" is reachable from the Market");
  for(int a=0;a<kWorldAreas;a++) {
   if(static_cast<AreaId>(a)==AreaId::Market) continue;
   DistrictWorld w; w.enter(1u); w.area=static_cast<AreaId>(a);
   require(w.retreatToMarket(1u) && w.area==AreaId::Market,"Collect returns to the Market from "+nm(static_cast<AreaId>(a)));
  }
 }

 // 5. Routes: every hop is a real edge, hop sides agree, first-hop text names that side.
 BossProgress fresh{};
 for(int f=0;f<kWorldAreas;f++) for(int t=0;t<kWorldAreas;t++) {
  if(f==t) continue;
  const auto from=static_cast<AreaId>(f); const auto to=static_cast<AreaId>(t);
  const std::array<MapRoute,1> routesA{mapRoute(from,to)}; const auto objR=objectiveRoute(from,to,fresh); std::vector<std::vector<AreaId>> routes{routesA[0].path,objR.path}; for(const auto& path:routes) {
   require(!path.empty() && path.front()==from && path.back()==to,"route "+nm(from)+" -> "+nm(to)+" joins its ends");
   for(std::size_t h=0;h+1<path.size();h++) {
    float dist=0;
    require(mapEdge(path[h],path[h+1],dist),"route hop "+nm(path[h])+" -> "+nm(path[h+1])+" is a real edge");
   }
  }
  const auto mr=mapRoute(from,to);
  if(outdoor(from) && mr.path.size()>=2) {
   const int side=mapHopSide(from,mr.path[1]);
   const std::string text=firstHopGateText(from,to);
   if(side!=0) require(text.find(std::string("the ")+gateSideWord(side)+" gate")!=std::string::npos,"first-hop text "+nm(from)+" -> "+nm(to)+" names the "+gateSideWord(side)+" gate: "+text);
  }
 }

 // 6. Technocopia direction clause follows the guard-aware route from Portland.
 for(int allBeaten=0;allBeaten<2;allBeaten++) for(AreaId here:{AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch}) for(int t=0;t<kWorldAreas;t++) {
  const auto target=static_cast<AreaId>(t);
  if(target==here) continue;
  auto s=std::make_unique<Session>();
  s->opening=MarketOpening::afterOrder(); s->progress.openingVictory=true; s->progress.genoGreeted=true;
  s->world.enter(1u); s->world.area=here;
  if(allBeaten) for(auto& b:s->bossProgress.bosses) { b.defeated=true; b.discovered=true; }
  const std::string clause=s->directionClause(target);
  const std::string tag=std::string(allBeaten?"[all beaten] ":"[fresh] ")+nm(here)+" -> "+nm(target)+": "+clause;
  if(here==AreaId::TechnocopiaResearch) require(clause.find("elevator")!=std::string::npos,tag+" names the elevator");
  if(target==AreaId::TechnocopiaLobby || target==AreaId::PortlandStreet) continue;
  const auto route=objectiveRoute(AreaId::PortlandStreet,target,s->bossProgress);
  if(route.path.size()<2) continue;
  const int side=mapHopSide(AreaId::PortlandStreet,route.path[1]);
  if(side==0) continue;
  require(clause.find(std::string(gateSideWord(side))+" gate")!=std::string::npos,tag+" names the guard-aware "+gateSideWord(side)+" gate");
 }

 std::cout<<"world_topology checks="<<checks<<(failures?" FAILED: ":" PASS failures=")<<failures<<"\n";
 return failures?1:0;
}
