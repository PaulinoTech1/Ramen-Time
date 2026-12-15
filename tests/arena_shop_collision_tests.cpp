// Arena shop prop collision, area-edge representation, and water
// imposition (audit remainder queue, 2026-12-09). Pins:
//  1. Solid shop props (counter, stools, tables, ticket machine,
//     chef, solid differentials) block player and boss entry in
//     regional fights; flat/overhead dressing does not; spawn pads
//     inside differential footprints are never shoved.
//  2. Every outdoor district edge is represented in-world with gaps
//     only at gate mouths, inside a bounded box budget.
//  3. Deep water (Elm Park ponds) blocks walkers; the footbridge
//     and the Lake shallows stay crossable.
#include "gameplay/boss_encounter.h"
#include "gameplay/boss_shops.h"
#include "gameplay/world.h"
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
namespace {
using namespace ramen;
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"arena_shop_collision assertion failed: "<<why<<"\n"; std::exit(1); } }

void colliderDerivation() {
 require(bossShopColliders(BossId::GoldenChicken,true).count==
         bossShopColliders(BossId::GoldenChicken).count-2,"opening omits exactly two Golden racks from collision");
 for(std::size_t i=0;i<kBossShopDifferentialCount;++i) {
  require(bossShopDifferentialVisible(BossId::GoldenChicken,i,true)==(i!=2 && i!=3),
          "opening leaves only the middle gap in each rack row");
  require(bossShopDifferentialVisible(BossId::GoldenChicken,i,false),"rematch retains all Golden racks");
 }
 int totalSolid=0,totalDrawn=0;
 for(int i=0;i<kBossCount;i++) {
  const auto id=static_cast<BossId>(i);
  const auto colliders=bossShopColliders(id);
  require(colliders.count>0,"every boss shop has solid props");
  require(colliders.count<=kBossShopColliderMax,"collider count bounded");
  // Interior furniture always solid: counter, 2 tables, ticket
  // machine = 4. Stools step-over, chef behind the counter.
  int interior=0;
  for(int c=0;c<colliders.count;c++) {
   const auto& p=colliders.props[static_cast<std::size_t>(c)];
   if(p.z<-3.f || std::abs(p.x)>5.5f) interior++;
  }
  require(interior>=4,"counter/tables/ticket machine all collide");
  totalSolid+=colliders.count;
  totalDrawn+=kBossShopInteriorCount+kBossShopDifferentialCount;
 }
 std::cout<<"shop props: "<<totalSolid<<" solid colliders of "<<totalDrawn<<" drawn boxes across "<<kBossCount<<" bosses\n";
 // Flat differentials do not collide: RailConductor sleepers and
 // ChalkComb triangles add nothing beyond the 9 interior props.
 // RT-9: venue cover now collides too (Rail +2 barriers, Chalk +3 steps,
 // Kettle +3 main and valves); the flat and overhead differentials still add nothing.
 require(bossShopColliders(BossId::RailConductor).count==4+2,"flat track sleepers do not collide");
 require(bossShopColliders(BossId::ChalkComb).count==4+3,"flat chalk triangles do not collide");
 require(bossShopColliders(BossId::KettleWarden).count==4+3,"overhead steam pipes do not collide");
 // Solid differentials do: CensusHen queue rails, Glassbeak shards.
 require(bossShopColliders(BossId::CensusHen).count==10+4,"queue rails collide"); // RT-9: +4 booths and desks
 require(bossShopColliders(BossId::Glassbeak).count==10+3,"prism shards collide"); // RT-9: +prism and 2 panes
}

void resolveRules() {
 // Walking north into the counter from the fight floor is blocked
 // at the counter face (z=-4.15) minus player radius.
 float x=0.f,z=-3.9f;
 require(resolveBossShopCollision(BossId::KettleWarden,0.f,-3.7f,x,z,0.32f),"counter entry blocked");
 require(std::abs(z-(-3.83f))<0.01f,"pushed out to counter face");
 // Sliding along the counter: diagonal move keeps the x component.
 x=2.5f; z=-3.9f;
 resolveBossShopCollision(BossId::KettleWarden,2.f,-3.7f,x,z,0.32f);
 require(x==2.5f && std::abs(z-(-3.83f))<0.01f,"diagonal slides along counter");
 // Starting inside a footprint (spawn pad in a queue rail) is free
 // to leave and is never shoved.
 x=-4.5f; z=0.5f;
 require(!resolveBossShopCollision(BossId::CensusHen,-4.5f,0.5f,x,z,0.32f),"spawn inside rail not shoved");
 require(x==-4.5f && z==0.5f,"spawn position untouched");
 // Open floor is untouched.
 x=1.f; z=1.f;
 require(!resolveBossShopCollision(BossId::KettleWarden,0.f,1.f,x,z,0.32f),"open floor free");
}

template<typename Enc>
void playerBlockedByCounter(BossId id,const char* name) {
 Enc e(id,1);
 e.arena.players[0].x=0.f; e.arena.players[0].z=-3.0f;
 e.arena.players[0].health=100000; // survive the probe window
 for(int t=0;t<240;t++) {
  std::array<Input,12> in{};
  in[0].connected=true; in[0].z=-1.f; // walk north into the counter
  e.step(in);
 }
 require(e.arena.players[0].z>=-3.84f,name);
}

void bossBlockedByProps() {
 // CensusHen queue rails at x=-0.9/0.9, z=0: the boss chasing a
 // player south of the rails must not end a tick inside a rail.
 CensusHenEncounter e(BossId::CensusHen,1);
 e.arena.players[0].x=0.f; e.arena.players[0].z=3.5f;
 e.arena.players[0].health=100000;
 const auto colliders=bossShopColliders(BossId::CensusHen);
 for(int t=0;t<1800;t++) {
  std::array<Input,12> in{};
  in[0].connected=true;
  const float prevX=e.boss.x,prevZ=e.boss.z;
  e.step(in);
  if(e.boss.height>0.6f) continue; // airborne: over the furniture
  for(int c=0;c<colliders.count;c++) {
   const auto& p=colliders.props[static_cast<std::size_t>(c)];
   if(!p.blocksBoss) continue; // boss blocked only by the counter
   if(insideShopProp(p,prevX,prevZ,0.55f)) continue; // started inside
   require(!insideShopProp(p,e.boss.x,e.boss.z,0.55f),"boss never enters the counter");
  }
 }
}

void edgeRepresentation() {
 int outdoor=0,totalBoxes=0;
 for(int i=0;i<static_cast<int>(AreaId::Count);i++) {
  const auto area=static_cast<AreaId>(i);
  const auto segs=areaEdgeSegments(area);
  if(!areaHasEdgeRepresentation(area)) {
   require(segs.count==0,"interiors keep their scene walls, no edge pass");
   continue;
  }
  outdoor++;
  const auto& def=kAreas[static_cast<std::size_t>(area)];
  const int gates=(def.west!=AreaId::Count)+(def.east!=AreaId::Count)+
                  (def.south!=AreaId::Count)+(def.north!=AreaId::Count);
  require(segs.count==4+gates,"every bound represented, split only at gates");
  require(areaEdgeBoxCount(area)<=40,"edge draw inside box budget");
  totalBoxes+=areaEdgeBoxCount(area);
  // Coverage probe: sample each bound; every sample is either on a
  // segment or inside a gate mouth.
  auto covered=[&](float x,float z) {
   for(int s=0;s<segs.count;s++) {
    const auto& g=segs.segments[static_cast<std::size_t>(s)];
    if(std::abs(x-g.x)<=g.hx+0.01f && std::abs(z-g.z)<=g.hz+0.01f) return true;
   }
   return false;
  };
  for(float v=-9.f;v<=9.f;v+=0.5f) {
   require(covered(-kWalkBoundX-0.18f,v)||(def.west!=AreaId::Count&&std::abs(v)<kGateMouthHalf),"west bound represented or gate mouth");
   require(covered( kWalkBoundX+0.18f,v)||(def.east!=AreaId::Count&&std::abs(v)<kGateMouthHalf),"east bound represented or gate mouth");
  }
  for(float v=-6.5f;v<=6.5f;v+=0.5f) {
   require(covered(v, kWalkBoundZ+0.18f)||(def.south!=AreaId::Count&&std::abs(v)<kGateMouthHalf),"south bound represented or gate mouth");
   require(covered(v,-kWalkBoundZ-0.18f)||(def.north!=AreaId::Count&&std::abs(v)<kGateMouthHalf),"north bound represented or gate mouth");
  }
  // No segment intrudes on walkable floor.
  for(int s=0;s<segs.count;s++) {
   const auto& g=segs.segments[static_cast<std::size_t>(s)];
   require(std::abs(g.x)-g.hx>=kWalkBoundX-0.01f||std::abs(g.z)-g.hz>=kWalkBoundZ-0.01f,
           "edge segment inner face on the bound");
  }
 }
 require(outdoor==10,"ten outdoor districts represented");
 std::cout<<"area edges: "<<outdoor<<" districts, "<<totalBoxes<<" boxes total if all drawn\n";
}

void waterRules() {
 // Deep pond entry blocked, axis-separated.
 float x=-3.2f,z=0.2f;
 require(resolveDeepWater(AreaId::ElmPark,-3.2f,-0.5f,x,z),"pond entry blocked");
 require(z==-0.5f,"pond-blocked axis reverts");
 // Footbridge crossing allowed.
 x=0.f; z=1.8f;
 require(!resolveDeepWater(AreaId::ElmPark,0.f,1.0f,x,z),"footbridge crossable");
 // Lake shallows crossable: no deep rect in the Lake.
 x=4.6f; z=0.f;
 require(!resolveDeepWater(AreaId::QuinsigamondLake,2.f,0.f,x,z),"lake shallows crossable");
 // Walker-level: drive a walker south into the west pond.
 DistrictWorld w;
 w.area=AreaId::ElmPark; w.exploring=true; w.refresh(1);
 w.walkers[0]={-3.2f,-1.f};
 // Re-pin (human traversal sweep 2026-12-11): a stick held straight
 // into the pond used to stop the walker on the rim forever; the shore
 // slide now carries it round the pond's nearer end. What this pins is
 // unchanged in spirit: no tick ever puts the walker in the deep water.
 bool wet=false;
 for(int t=0;t<240;t++) {
  std::array<Input,12> in{};
  in[0].connected=true; in[0].z=1.f;
  w.step(in,1);
  if(insideWaterRect(kDeepWaterRects[0],w.walkers[0].x,w.walkers[0].z,0.32f) && !insideWaterRect(kFootbridgeRect,w.walkers[0].x,w.walkers[0].z,0.f)) wet=true;
 }
 require(!wet,"walker never enters the pond");
 require(w.walkers[0].z>0.4f && std::abs(w.walkers[0].x+3.2f)>=1.9f+0.32f,"walker pushing into the pond is carried round its end");
 // And across the footbridge.
 DistrictWorld b;
 b.area=AreaId::ElmPark; b.exploring=true; b.refresh(1);
 b.walkers[0]={0.f,0.f};
 for(int t=0;t<240;t++) {
  std::array<Input,12> in{};
  in[0].connected=true; in[0].z=1.f;
  b.step(in,1);
 }
 require(b.walkers[0].z>3.2f,"walker crosses footbridge between ponds");
 // Pond rim representation bounded.
 require(pondRimSegments().count==10,"pond rim segments");
}
} // namespace
int main() {
 colliderDerivation();
 resolveRules();
 playerBlockedByCounter<KettleWardenEncounter>(BossId::KettleWarden,"player blocked by shop counter (kettle)");
 playerBlockedByCounter<CensusHenEncounter>(BossId::CensusHen,"player blocked by shop counter (census)");
 playerBlockedByCounter<GlassbeakEncounter>(BossId::Glassbeak,"player blocked by shop counter (glassbeak)");
 bossBlockedByProps();
 edgeRepresentation();
 waterRules();
 std::cout<<"arena_shop_collision: "<<checks<<" checks passed\n";
 return 0;
}
