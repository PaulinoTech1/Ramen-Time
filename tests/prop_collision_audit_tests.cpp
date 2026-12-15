// Prop collision audit (Boss host-testing direction 2026-12-09):
// objects graphically represented must be physically imposed, and
// colliders must have a visible representation. Before this batch
// kPropColliders held 28 entries: WooBoxes, heritage plaques, the
// Shrewsbury tasting counter, Elm Park kiosk, Kelley peanut islands,
// Technocopia furniture, gate arch posts, and more were drawn solid
// but walk-through, while 12 boss-spot colliders had no visible prop
// at their centre (invisible walls). This suite pins the repaired
// state: every named solid object centre sits inside a collider,
// every boss spot carries its counter collider, gate posts collide,
// and reachability of gates/sites/bosses survives the new colliders.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <queue>
#include <string>
#include <vector>
#include "gameplay/session.h"
using namespace ramen;
static int checks{};
static void require(bool ok,const std::string& what){checks++; if(!ok){std::cout<<"FAIL: "<<what<<"\n"; std::exit(1);}}
static bool covered(AreaId area,float x,float z){
 for(const auto& c:kPropColliders) if(c.area==area && std::hypot(x-c.x,z-c.z)<=c.r) return true;
 return false;
}
static bool blocked(AreaId area,float x,float z){
 for(const auto& c:kPropColliders) if(c.area==area){float dx=x-c.x,dz=z-c.z,rr=c.r+0.32f; if(dx*dx+dz*dz<rr*rr) return true;}
 if(area==AreaId::Market && std::abs(x)<2.95f && z<-8.38f) return true;
 return false;
}
int main(){
 // WooBoxes and heritage plaques are solid cabinets/posts in every district.
 for(const auto& wb:kWooBoxes) require(covered(wb.area,wb.x,wb.z),std::string("WooBox collides: ")+wb.title);
 for(const auto& pq:kWave3Plaques) require(covered(pq.area,pq.x,pq.z),std::string("plaque collides: ")+pq.title);
 // District shop counters and patio furniture (districtLook marks).
 require(covered(AreaId::ShrewsburyStreet,0.f,-2.5f),"tasting hall counter collides");
 require(covered(AreaId::ShrewsburyStreet,-3.6f,2.6f),"patio table west collides");
 require(covered(AreaId::ShrewsburyStreet,3.6f,2.6f),"patio table east collides");
 require(covered(AreaId::ElmPark,2.4f,-1.6f),"Elm Park serving counter collides");
 // Market planters, Common furniture, Kelley peanut islands/planters.
 require(covered(AreaId::Market,-6.f,3.5f)&&covered(AreaId::Market,6.f,3.5f),"Market planters collide");
 require(covered(AreaId::WorcesterCommon,-2.f,-2.f),"Common pedestal SW collides");
 require(covered(AreaId::WorcesterCommon,2.f,1.f),"Common pedestal E collides");
 require(covered(AreaId::WorcesterCommon,-2.f,2.f),"Common pedestal NW collides");
 require(covered(AreaId::WorcesterCommon,-3.6f,0.f),"Common wall collides");
 // Union with PR #56 (2026-12-09): the Bancroft miniature stays a flat
 // examine marker; a collider there pushes the examiner south into the
 // Truffle Tyrant disc (PR #56 proof). The Common wall beside it collides.
 require(!covered(AreaId::WorcesterCommon,-4.f,0.f),"Bancroft miniature exempt per PR #56");
 // Kelley peanut islands are low step-up medians the arrival
 // formation stands on; the planters on them collide (below).
 require(covered(AreaId::KelleySquare,-4.25f,0.9f)&&covered(AreaId::KelleySquare,1.3f,-1.1f),"Kelley planters collide");
 // Canal Copper Spoon table, Portland canopy post, Norwich lamps, Lake dock.
 require(covered(AreaId::Canal,-3.f,2.2f),"Copper Spoon table collides");
 require(covered(AreaId::PortlandStreet,3.5f,-2.5f),"Portland canopy post collides");
 require(covered(AreaId::NorwichStreet,-2.2f,-1.8f)&&covered(AreaId::NorwichStreet,2.4f,1.4f),"Norwich lamp posts collide");
 require(covered(AreaId::NorwichStreet,5.4f,3.5f),"Norwich film sign collides");
 require(covered(AreaId::QuinsigamondLake,2.f,1.4f),"Lake dock collides");
 // Technocopia interiors: reception desk, columns, elevator, benches.
 require(covered(AreaId::TechnocopiaLobby,0.f,-2.6f),"lobby reception desk collides");
 require(covered(AreaId::TechnocopiaLobby,-3.f,2.5f)&&covered(AreaId::TechnocopiaLobby,3.f,2.5f),"lobby columns collide");
 require(covered(AreaId::TechnocopiaLobby,6.6f,0.f),"lobby elevator housing collides");
 require(covered(AreaId::TechnocopiaResearch,6.6f,0.f),"floor6 elevator housing collides");
 for(float bx:{-6.f,-3.f,0.f,3.f,6.f}) require(covered(AreaId::TechnocopiaResearch,bx,-3.f),"floor6 bench collides");
 require(covered(AreaId::TechnocopiaResearch,0.f,2.8f),"floor6 column collides");
 // Every boss spot carries a counter collider at its centre (the
 // counter itself is drawn in native drawDistrict at the same spot,
 // so no collider is an invisible wall and no counter is walk-through).
 for(int b=0;b<kBossCount;b++){
  auto bid=(BossId)b; float x,z; if(!bossSpotPosition(bid,x,z)) continue;
  AreaId area=bossMapArea(bid);
  bool atCentre=false;
  for(const auto& c:kPropColliders) if(c.area==area && std::hypot(x-c.x,z-c.z)<=0.1f) atCentre=true;
  require(atCentre,std::string("boss spot counter collider: ")+bossDef(bid)->displayName);
 }
 // Gate arch posts collide on every gate of every area.
 for(int ai=0;ai<12;ai++){
  const auto& def=kAreas[ai]; AreaId area=(AreaId)ai;
  if(def.west!=AreaId::Count) require(covered(area,def.westGateX,-1.35f)&&covered(area,def.westGateX,1.35f),"west gate posts collide");
  if(def.east!=AreaId::Count) require(covered(area,def.eastGateX,-1.35f)&&covered(area,def.eastGateX,1.35f),"east gate posts collide");
  if(def.south!=AreaId::Count) require(covered(area,-1.35f,def.southGateZ)&&covered(area,1.35f,def.southGateZ),"south gate posts collide");
  if(def.north!=AreaId::Count) require(covered(area,-1.35f,def.northGateZ)&&covered(area,1.35f,def.northGateZ),"north gate posts collide");
  // Union with PR #56 (2026-12-09): street-sign posts stay decorative;
  // 0.43 from a gate arch post, the two discs form a pin pocket (PR #56
  // geometry hall sweep). Thin posts are brushed past, not imposed.
  if(def.north!=AreaId::Count) require(!covered(area,1.35f,-8.35f),"north sign post exempt per PR #56");
  if(def.south!=AreaId::Count) require(!covered(area,-1.35f,8.35f),"south sign post exempt per PR #56");
 }
 // Reachability survives: BFS over the real collider model reaches
 // every gate disc, site, and boss trigger in every area.
 for(int ai=0;ai<12;ai++){
  AreaId area=(AreaId)ai;
  const int nx=141,nz=186;
  std::vector<char> reach(nx*nz,0);
  auto X=[&](int i){return -7.f+0.1f*i;}; auto Z=[&](int j){return -9.28f+0.1f*j;};
  int si=70,sj=93; double best=1e9;
  for(int j=0;j<nz;j++)for(int i=0;i<nx;i++) if(!blocked(area,X(i),Z(j))){double d=X(i)*X(i)+Z(j)*Z(j); if(d<best){best=d;si=i;sj=j;}}
  std::queue<std::pair<int,int>> q; q.push({si,sj}); reach[sj*nx+si]=1;
  const int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
  while(!q.empty()){auto [i,j]=q.front();q.pop(); for(auto&dd:d){int ni=i+dd[0],nj=j+dd[1];
   if(ni<0||nj<0||ni>=nx||nj>=nz||reach[nj*nx+ni]||blocked(area,X(ni),Z(nj)))continue;
   reach[nj*nx+ni]=1; q.push({ni,nj});}}
  auto canReach=[&](float tx,float tz,float r){
   for(int j=0;j<nz;j++)for(int i=0;i<nx;i++) if(reach[j*nx+i]&&std::hypot(X(i)-tx,Z(j)-tz)<=r) return true;
   return false;};
  const auto& def=kAreas[ai];
  if(def.west!=AreaId::Count) require(canReach(def.westGateX,0,1.45f),"west gate reachable");
  if(def.east!=AreaId::Count) require(canReach(def.eastGateX,0,1.45f),"east gate reachable");
  if(def.south!=AreaId::Count) require(canReach(0,def.southGateZ,1.45f),"south gate reachable");
  if(def.north!=AreaId::Count) require(canReach(0,def.northGateZ,1.45f),"north gate reachable");
  for(const auto& s:kSites) if(s.area==area) require(canReach(s.x,s.z,2.f),std::string("site reachable: ")+s.line);
  for(int b=0;b<kBossCount;b++){auto bid=(BossId)b; if(bossMapArea(bid)!=area)continue; float x,z;
   if(bossSpotPosition(bid,x,z)) require(canReach(x,z,2.f),std::string("boss reachable: ")+bossDef(bid)->displayName);}
 }
 std::cout<<"prop_collision_audit: "<<checks<<" checks passed\n";
 return 0;
}
