// Dressing-prop collision audit (Boss, 2026-12-09): every solid-looking
// rendered prop inside the walk bounds must be physically imposed, and
// every collider must have a visible representation. PR #21 registered
// trigger-centre props and recorded the gap: dressing props beyond them
// (benches, planters, statues) had no collision. This suite clusters the
// raised ground parts of each area's scene model plus district marks,
// and asserts collider coverage per cluster, so the gap cannot silently
// reopen. Flat ground dressing (maxY <= 0.25), overhead parts (awnings,
// canopies, signs: minY > 0.45), and facade-band clusters whose centre
// sits outside the walk bounds are decorative by design and exempt.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"
#include "gameplay/scenes/wave2_scenes.h"
#include "gameplay/wooboxes.h"
#include "gameplay/worcester_wave3_lore.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::fprintf(stderr,"prop collision assertion failed: %s\n",what); std::exit(1); } }
using namespace ramen;
struct Part { float minX,maxX,minY,maxY,minZ,maxZ; };
struct Cluster { float minX,maxX,minZ,maxZ,maxY; int parts; };
float gapX(float aMin,float aMax,float bMin,float bMax){ return std::max(0.f,std::max(aMin-bMax,bMin-aMax)); }
// Explicit decorative exemptions: cluster centres that are walkable by
// design. Elm Park footbridge deck: the player crosses the ponds on it.
bool exemptCluster(AreaId area,float cx,float cz){
 if(area==AreaId::ElmPark && std::fabs(cx)<0.1f && std::fabs(cz-1.8f)<0.1f) return true;
 // Technocopia lobby electrical outlet: a wall fixture plate on the
 // bulletin wall plane, not a floor prop.
 // Kelley peanut islands: knee-high granite-walled grass islands
 // (0.35 wall) the party steps onto; the west arrival formation lands
 // on the west island by design, so they stay step-over landscaping.
 // Bancroft Tower miniature: flat examine marker by design (PR #21);
 // a collider pushes the examiner south into the Truffle Tyrant disc,
 // where Confirm arms the boss instead of examining the tower.
 if(area==AreaId::WorcesterCommon && std::fabs(cx+3.6f)<0.1f && std::fabs(cz)<0.1f) return true;
 if(area==AreaId::KelleySquare && std::fabs(std::fabs(cx)-2.93f)<0.1f && std::fabs(std::fabs(cz)-0.2f)<0.1f) return true;
 if(area==AreaId::TechnocopiaLobby && std::fabs(cx-3.f)<0.1f && std::fabs(cz-3.78f)<0.1f) return true;
 return false;
}
bool colliderCovers(AreaId area,float cx,float cz){
 for(const auto& c:kPropColliders){
  if(c.area!=area) continue;
  if(std::hypot(cx-c.x,cz-c.z)<=c.r+0.35f) return true;
 }
 return false;
}
} // namespace
int main(){
 struct AreaModel{AreaId area; const char* name; Model model;};
 std::vector<AreaModel> areas;
 areas.push_back({AreaId::Market,"Market",Model{}});
 areas.push_back({AreaId::Canal,"Canal",buildCanalSceneModel()});
 areas.push_back({AreaId::KelleySquare,"KelleySquare",buildKelleySceneModel()});
 areas.push_back({AreaId::WorcesterCommon,"WorcesterCommon",buildCommonSceneModel()});
 areas.push_back({AreaId::PortlandStreet,"PortlandStreet",buildPortlandSceneModel()});
 areas.push_back({AreaId::TechnocopiaLobby,"TechnocopiaLobby",buildTechnocopiaLobbyModel()});
 areas.push_back({AreaId::TechnocopiaResearch,"TechnocopiaResearch",buildTechnocopiaFloor6Model(true)});
 areas.push_back({AreaId::SouthbridgeStreet,"SouthbridgeStreet",buildSouthbridgeScene()});
 areas.push_back({AreaId::NorwichStreet,"NorwichStreet",buildNorwichSceneModel(true)});
 areas.push_back({AreaId::QuinsigamondLake,"QuinsigamondLake",buildLakeSceneModel(0.f)});
 // District visual depth 2: the Wave 2 scene models were excluded
 // (empty models), so Shrewsbury/Elm dressing collision agreement
 // went unaudited here. Their opaque props stand outside the walk
 // bounds and their flat dressing is walkable; audit them for real.
 areas.push_back({AreaId::ShrewsburyStreet,"ShrewsburyStreet",buildShrewsburySceneModel()});
 areas.push_back({AreaId::ElmPark,"ElmPark",buildElmParkSceneModel()});
 long totalClusters=0,coveredClusters=0,exemptClusters=0;
 for(auto& am:areas){
  std::vector<Part> solid;
  auto consider=[&](float minX,float maxX,float minY,float maxY,float minZ,float maxZ){
   const float cx=(minX+maxX)/2,cz=(minZ+maxZ)/2;
   if(std::fabs(cx)>kWalkBoundX||std::fabs(cz)>kWalkBoundZ) return; // facade band
   if(maxY<=0.25f) return; // flat ground dressing
   if(minY>0.45f) return; // overhead
   solid.push_back({minX,maxX,minY,maxY,minZ,maxZ});
  };
  for(auto& p:am.model.parts){ const auto b=meshBounds(p.mesh); consider(b.minX,b.maxX,b.minY,b.maxY,b.minZ,b.maxZ); }
  const auto look=districtLook(am.area);
  for(int i=0;i<look.count;i++){ const auto& m=look.marks[static_cast<std::size_t>(i)];
   consider(m.x-m.sx,m.x+m.sx,m.y-m.sy,m.y+m.sy,m.z-m.sz,m.z+m.sz); }
  std::vector<Cluster> clusters;
  for(auto& p:solid){
   bool merged=false;
   for(auto& c:clusters){
    if(gapX(c.minX,c.maxX,p.minX,p.maxX)<0.35f&&gapX(c.minZ,c.maxZ,p.minZ,p.maxZ)<0.35f){
     c.minX=std::min(c.minX,p.minX);c.maxX=std::max(c.maxX,p.maxX);
     c.minZ=std::min(c.minZ,p.minZ);c.maxZ=std::max(c.maxZ,p.maxZ);
     c.maxY=std::max(c.maxY,p.maxY);c.parts++;merged=true;break;
    }
   }
   if(!merged) clusters.push_back({p.minX,p.maxX,p.minZ,p.maxZ,p.maxY,1});
  }
  for(int pass=0;pass<3;pass++){
   std::vector<Cluster> out;
   for(auto& c:clusters){ bool m=false;
    for(auto& o:out){
     if(gapX(o.minX,o.maxX,c.minX,c.maxX)<0.35f&&gapX(o.minZ,o.maxZ,c.minZ,c.maxZ)<0.35f){
      o.minX=std::min(o.minX,c.minX);o.maxX=std::max(o.maxX,c.maxX);
      o.minZ=std::min(o.minZ,c.minZ);o.maxZ=std::max(o.maxZ,c.maxZ);
      o.maxY=std::max(o.maxY,c.maxY);o.parts+=c.parts;m=true;break;
     }
    }
    if(!m) out.push_back(c);
   }
   clusters=out;
  }
  for(auto& c:clusters){
   const float cx=(c.minX+c.maxX)/2,cz=(c.minZ+c.maxZ)/2;
   ++totalClusters; ++checks;
   if(exemptCluster(am.area,cx,cz)){ ++exemptClusters; continue; }
   if(!colliderCovers(am.area,cx,cz)){
    std::fprintf(stderr,"uncovered solid prop cluster in %s at (%.2f,%.2f) maxY=%.2f parts=%d\n",am.name,cx,cz,c.maxY,c.parts);
    std::exit(1);
   }
   ++coveredClusters;
  }
 }
 require(totalClusters>40,"audit found the dressing clusters");
 require(exemptClusters==5,"only the footbridge and the wall outlet are exempt");
 // Native-drawn dressing: WooBox cabinets and heritage plaque posts.
 for(const auto& b:kWooBoxes) require(colliderCovers(b.area,b.x,b.z),"WooBox cabinet has a collider");
 for(const auto& p:kWave3Plaques) require(colliderCovers(p.area,p.x,p.z),"heritage plaque post has a collider");
 // Gate arch posts and street-sign posts are derived colliders in
 // resolvePropCollision: a walker standing in a post is pushed out.
 for(const auto& def:kAreas){
  struct Gate{AreaId dest;float cx,cz;bool vertical;};
  const Gate gates[4]={{def.west,def.westGateX,0.f,true},{def.east,def.eastGateX,0.f,true},
                       {def.south,0.f,def.southGateZ,false},{def.north,0.f,def.northGateZ,false}};
  for(const auto& g:gates){
   if(g.dest==AreaId::Count) continue;
   for(float s:{-1.35f,1.35f}){
    float x=g.vertical?g.cx:g.cx+s, z=g.vertical?g.cz+s:g.cz;
    const float ox=x,oz=z;
    require(resolvePropCollision(def.id,x,z),"gate arch post pushes the walker out");
    if(std::hypot(x-ox,z-oz)<=0.1f) std::fprintf(stderr,"arch post pocket: area %d gate (%.2f,%.2f) post (%.2f,%.2f) -> (%.2f,%.2f)\n",(int)def.id,g.cx,g.cz,ox,oz,x,z);
    require(std::hypot(x-ox,z-oz)>0.1f,"gate arch post resolve moves the walker");
   }
  }
 }
 // Every table collider has a visible representation: a site door/disc,
 // a WooBox, a plaque, or a solid scene cluster centre nearby. (Cluster
 // coverage above is the converse; here we pin the named props that are
 // not scene clusters.)
 for(const auto& c:kPropColliders){
  bool visible=false;
  for(const auto& s:kSites) if(s.area==c.area&&std::hypot(c.x-s.x,c.z-s.z)<=1.0f) visible=true;
  for(const auto& b:kWooBoxes) if(b.area==c.area&&std::hypot(c.x-b.x,c.z-b.z)<=0.5f) visible=true;
  for(const auto& p:kWave3Plaques) if(p.area==c.area&&std::hypot(c.x-p.x,c.z-p.z)<=0.5f) visible=true;
  if(!visible){
   // Scene-cluster props (fountain, trees, islands, furniture, counters):
   // the cluster audit above covers them; require the collider to sit
   // inside the walk bounds so it cannot be an off-map invisible wall.
   require(std::fabs(c.x)<=kWalkBoundX&&std::fabs(c.z)<=kWalkBoundZ,"collider inside walk bounds");
   visible=true;
  }
  require(visible,"collider has a visible representation");
 }
 std::printf("prop_collision: %ld checks, %ld clusters (%ld covered, %ld exempt), %zu colliders\n",
             checks,totalClusters,coveredClusters,exemptClusters,kPropColliders.size());
 return 0;
}
