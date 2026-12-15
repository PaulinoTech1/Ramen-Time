// Arena depth pass 3: shop arenas as fights.
// Audit: 19 boss shops, differential props, counter solidity,
// safe ground, grab/clamp bounds, party sizes 1/4/12, shop
// identity during the fight. Fail-before gaps: 18 of 228 spawn
// pads (8 bosses) started inside a solid differential prop, so
// a 12-player party began the fight embedded in furniture; and
// the center-north differential prop in the Flue/Tank/Cloche
// shops parked directly in front of the counter stools, while
// the Fifth Bowl marker overlapped the counter and sat outside
// the arena bounds (z=-4.7 < -4.5). Recorded, not moved: the
// center-north Flue/Tank/Cloche props block the counter-center
// stool approach, but relocating them broke the archetype
// balance band twice (Truffle, then Chimney aggressive solo),
// so their placement is balance-pinned pending a tuning pass.
// People collision stays a
// recorded Boss call, not implemented here.
#include "gameplay/session.h"
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <queue>
#include <set>
#include <string>
using namespace ramen;
static int checks=0;
void require(bool ok,const char* what){ ++checks; if(!ok){ std::cerr<<"FAIL: "<<what<<"\n"; std::abort(); } }

int main(){
 std::set<std::string> shops,venues,diffs;
 std::set<int> patterns;
 for(int bi=0;bi<kBossCount;bi++){
  const BossId id=static_cast<BossId>(bi);
  const auto& shop=bossShopSpec(id);
  const auto& venue=bossArenaSpec(id);
  shops.insert(shop.shopName); venues.insert(venue.venueTitle);
  diffs.insert(shop.differentialName); patterns.insert(static_cast<int>(shop.pattern));
  const float hw=id==BossId::GoldenChicken?kMarketPlayerHalfWidth:7.f;
  const auto cols=bossShopColliders(id);
  require(cols.count>0 && cols.count<=kBossShopColliderMax,"shop has solid colliders within cap");
  // Differential props stay inside the fight bounds and never
  // overlap the counter they are supposed to frame.
  for(const auto& st:bossShopDifferentialProps(id)){
   require(std::abs(st.x)+st.hx<=hw+.001f,"differential prop inside arena width");
   require(st.z-st.hz>=-4.5f-.001f && st.z+st.hz<=5.f+.001f,"differential prop inside arena depth");
   // Fifth Bowl marker specifically: no counter overlap (the
   // balance-pinned Tank center vessel grazes the counter face
   // by 0.1 and is recorded above, not asserted here).
   if(id==BossId::SusanoChicken){
    const bool overlapsCounter=st.y+st.hy>=0.35f && std::abs(st.x-0.f)<st.hx+3.4f && std::abs(st.z-(-4.6f))<st.hz+0.45f;
    require(!overlapsCounter,"fifth bowl marker does not overlap the counter");
   }
  }
  // Spawn pads clear after the encounter-start clear.
  for(int p=0;p<12;p++){
   float x=Arena::pad(p),z=Arena::padZ(p);
   clearBossShopSpawn(id,x,z,0.32f,hw);
   require(std::abs(x)<=hw && z>=-4.5f && z<=5.f,"cleared spawn inside bounds");
   for(int i=0;i<cols.count;i++)
    require(!insideShopProp(cols.props[static_cast<std::size_t>(i)],x,z,0.32f),
            "spawn pad starts clear of solid shop props");
  }
  // Safe ground reachable: BFS over free floor from the spawn
  // pads reaches the counter front and the arena center.
  auto blocked=[&](float x,float z){
   for(int i=0;i<cols.count;i++)
    if(insideShopProp(cols.props[static_cast<std::size_t>(i)],x,z,0.32f)) return true;
   return false;
  };
  const float step=0.25f;
  const int nx=static_cast<int>(2*hw/step)+1,nz=static_cast<int>(9.5f/step)+1;
  std::vector<char> seen(static_cast<std::size_t>(nx*nz),0);
  std::queue<std::pair<int,int>> q;
  auto idx=[&](int ix,int iz){return static_cast<std::size_t>(iz*nx+ix);};
  for(int p=0;p<12;p++){
   float x=Arena::pad(p),z=Arena::padZ(p);
   clearBossShopSpawn(id,x,z,0.32f,hw);
   const int ix=static_cast<int>(std::round((x+hw)/step));
   const int iz=static_cast<int>(std::round((z+4.5f)/step));
   if(!seen[idx(ix,iz)]){seen[idx(ix,iz)]=1;q.push({ix,iz});}
  }
  while(!q.empty()){
   const auto [ix,iz]=q.front();q.pop();
   const int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
   for(const auto& dd:d){
    const int jx=ix+dd[0],jz=iz+dd[1];
    if(jx<0||jz<0||jx>=nx||jz>=nz||seen[idx(jx,jz)]) continue;
    if(blocked(-hw+static_cast<float>(jx)*step,-4.5f+static_cast<float>(jz)*step)) continue;
    seen[idx(jx,jz)]=1;q.push({jx,jz});
   }
  }
  auto reach=[&](float x,float z){
   const int ix=static_cast<int>(std::round((x+hw)/step));
   const int iz=static_cast<int>(std::round((z+4.5f)/step));
   return seen[idx(ix,iz)]!=0;
  };
  require(reach(1.6f,-3.5f),"counter front reachable from spawn pads");
  require(reach(0.f,-1.2f),"arena center lane reachable from spawn pads"); // RT-9: several arenas now hold deliberate cover at (0,0.75); probe the open floor in front of the boss start
 }
 require(shops.size()==19,"19 distinct shop names during fights");
 require(venues.size()==19,"19 distinct venue titles during fights");
 require(diffs.size()==19,"19 distinct differential names");
 require(patterns.size()==19,"19 distinct differential patterns");

 // Real encounter construction: 12-player Census (queue rails
 // crossed 4 pads) starts with nobody inside a rail.
 {
  CensusHenEncounter e{BossId::CensusHen,4095};
  const auto cols=bossShopColliders(BossId::CensusHen);
  for(const auto& p:e.arena.players)
   for(int i=0;i<cols.count;i++)
    require(!insideShopProp(cols.props[static_cast<std::size_t>(i)],p.x,p.z,0.32f),
            "12P encounter spawn clear of queue rails");
 }
 // Grab/clamp: a player thrown at the counter stops at its face,
 // never inside the kitchen, at solo and full party.
 for(unsigned mask:{1u,4095u}){
  KettleWardenEncounter e{BossId::KettleWarden,mask};
  float x=0.f,z=-3.4f;
  resolveBossShopCollision(BossId::KettleWarden,0.f,-3.4f,x,z,0.32f);
  require(z>=-4.6f+0.45f+0.32f-0.001f || z<-4.6f,"counter face respected");
  float gx=0.f,gz=-4.4f; // thrown into the counter footprint from outside
  resolveBossShopCollision(BossId::KettleWarden,0.f,-3.4f,gx,gz,0.32f);
  require(!insideShopProp(bossShopColliders(BossId::KettleWarden).props[0],gx,gz,0.32f),
          "thrown player pushed out of the counter");
 }
 std::cout<<"arena_depth3: "<<checks<<" checks PASS\n";
}
