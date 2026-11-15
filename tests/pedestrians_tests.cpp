// Ambient pedestrians as visual ambience only: waypoint walking, pauses,
// clearance from triggers, gates, and the primary walking lane, the
// per-area cap, distinct looks, deterministic seeded stepping, and the
// figure model built from the player-model pattern.
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/pedestrians.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool near(float a,float b,float eps=1e-4f) { return std::abs(a-b)<=eps; }
static const std::array<AreaId,8> kOutdoor{{
 AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,
 AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,
}};
int main() {
 // --- Cap: 4 per outdoor area, 0 in the Technocopia interiors ---
 require(kMaxPedestriansPerArea==4,"the per-area pedestrian cap is 4");
 for(const auto area:kOutdoor) {
  require(pedestrianCountForArea(area)==4,"an outdoor area holds 4 pedestrians");
  const auto c=makePedestrianCrowd(area,1);
  require(c.count==4,"the crowd count matches the cap");
  require(validPedestrianCrowd(c),"a fresh crowd is valid");
 }
 require(pedestrianCountForArea(AreaId::TechnocopiaLobby)==0,"no pedestrians in the Technocopia lobby");
 require(pedestrianCountForArea(AreaId::TechnocopiaResearch)==0,"no pedestrians on the research floor");
 require(makePedestrianCrowd(AreaId::TechnocopiaLobby,1).count==0,"an interior crowd is empty");
 // --- Spawn: valid and clear in every area, on many days ---
 for(int day=1;day<=7;day++) {
  for(int a=0;a<10;a++) {
   const auto area=static_cast<AreaId>(a);
   const auto c=makePedestrianCrowd(area,day);
   require(c.count==pedestrianCountForArea(area),"spawn count matches the area cap");
   require(validPedestrianCrowd(c),"a spawned crowd is valid in every area and day");
  }
 }
 // --- Looks: distinct within a crowd, distinct coat colours overall ---
 {
  // With 24 looks sharing 8 accessory kinds, accessories repeat by
  // design; what stays distinct is the (coat colour, accessory) pair,
  // so no two on-screen pedestrians share a look.
  for(int i=0;i<kPedestrianLookCount;i++) {
   require(validPedestrianLook(kPedestrianLooks[static_cast<std::size_t>(i)]),"every look is valid");
   for(int j=0;j<i;j++) {
    const auto& a=kPedestrianLooks[static_cast<std::size_t>(i)];
    const auto& b=kPedestrianLooks[static_cast<std::size_t>(j)];
    require(!(a.r==b.r && a.g==b.g && a.b==b.b),"no two looks share a coat colour");
    require(!(a.r==b.r && a.g==b.g && a.b==b.b && a.accessory==b.accessory),"no two looks share coat and accessory");
   }
  }
  const auto c=makePedestrianCrowd(AreaId::Market,3);
  for(int i=0;i<c.count;i++) for(int j=0;j<i;j++) {
   const auto& a=c.looks[static_cast<std::size_t>(i)];
   const auto& b=c.looks[static_cast<std::size_t>(j)];
   require(!(a.r==b.r && a.g==b.g && a.b==b.b && a.accessory==b.accessory),"no two pedestrians on screen share a look");
  }
 }
 // --- Stepping: pedestrians move along waypoints, 0.03 per tick ---
 {
  AmbientPedestrian p;
  p.x=-2.5f; p.z=-2.5f; p.waypointX=-3.f; p.waypointZ=-2.5f; p.seed=7;
  require(pedestrianClear(AreaId::Market,p.x,p.z),"the walk test start is clear");
  require(pedestrianClear(AreaId::Market,p.waypointX,p.waypointZ),"the walk test waypoint is clear");
  stepPedestrian(AreaId::Market,p);
  require(near(p.x,-2.53f) && near(p.z,-2.5f),"one step moves 0.03 toward the waypoint");
  for(int i=0;i<20;i++) stepPedestrian(AreaId::Market,p);
  require(p.x<-2.53f,"repeated steps keep moving along the waypoint");
 }
 // --- Pausing: arrival pauses as defined, pause ticks count down ---
 {
  // Find a seed whose next draw pauses (draw % 100 < 25) and one that
  // does not, by scanning the LCG directly.
  std::uint32_t pauseSeed=0,walkSeed=0;
  for(std::uint32_t s=1;s<10000 && (pauseSeed==0 || walkSeed==0);s++) {
   const unsigned draw=(s*1664525u+1013904223u)>>16;
   if(draw%100u<25 && pauseSeed==0) pauseSeed=s;
   if(draw%100u>=25 && walkSeed==0) walkSeed=s;
  }
  require(pauseSeed!=0 && walkSeed!=0,"pause and walk seeds found");
  AmbientPedestrian p;
  p.x=-2.5f; p.z=-2.5f; p.waypointX=-2.5f; p.waypointZ=-2.5f; p.seed=pauseSeed;
  stepPedestrian(AreaId::Market,p);
  require(p.pauseTicks>=60 && p.pauseTicks<=180,"arrival pauses 60 to 180 ticks");
  const float px=p.x,pz=p.z;
  const int paused=p.pauseTicks;
  stepPedestrian(AreaId::Market,p);
  require(p.pauseTicks==paused-1 && p.x==px && p.z==pz,"a paused pedestrian counts down and does not move");
  AmbientPedestrian q;
  q.x=-2.5f; q.z=-2.5f; q.waypointX=-2.5f; q.waypointZ=-2.5f; q.seed=walkSeed;
  stepPedestrian(AreaId::Market,q);
  require(q.pauseTicks==0,"a non-pausing arrival picks a new waypoint instead");
  require(pedestrianClear(AreaId::Market,q.waypointX,q.waypointZ),"the new waypoint is clear");
  require((q.waypointZ>=0.f)==(q.z>=0.f),"the new waypoint stays in the same sidewalk band");
 }
 // --- Clearance: 2000 ticks in every outdoor area, never inside a
 // trigger, a gate plate, the central lane, or the central circle ---
 {
  for(const auto area:kOutdoor) {
   auto c=makePedestrianCrowd(area,1);
   const auto& def=kAreas[static_cast<std::size_t>(area)];
   for(int t=0;t<2000;t++) {
    stepPedestrianCrowd(c);
    require(c.count==4,"the cap holds while stepping");
    for(int i=0;i<c.count;i++) {
     const auto& p=c.pedestrians[static_cast<std::size_t>(i)];
     require(validPedestrian(p),"the pedestrian stays valid while stepping");
     require(pedestrianClear(area,p.x,p.z),"the pedestrian stays clear while stepping");
     require(std::abs(p.z)>=1.2f,"the pedestrian never enters the 2.4 wide primary lane");
     require(std::sqrt(p.x*p.x+p.z*p.z)>=1.5f,"the pedestrian never enters the central circle");
     for(const auto& k:kPedestrianKeepOuts) {
      if(k.area!=area) continue;
      const float dx=p.x-k.x,dz=p.z-k.z;
      require(dx*dx+dz*dz>=4.f,"the pedestrian never enters a radius-2 trigger or talk spot");
     }
     auto gateOk=[&](float gx,float gz) {
      const float dx=p.x-gx,dz=p.z-gz;
      return dx*dx+dz*dz>=1.69f;
     };
     if(def.west!=AreaId::Count) require(gateOk(def.westGateX,0.f),"the pedestrian stays 0.3 clear of the west gate plate");
     if(def.east!=AreaId::Count) require(gateOk(def.eastGateX,0.f),"the pedestrian stays 0.3 clear of the east gate plate");
     if(def.south!=AreaId::Count) require(gateOk(0.f,def.southGateZ),"the pedestrian stays 0.3 clear of the south gate plate");
     if(def.north!=AreaId::Count) require(gateOk(0.f,def.northGateZ),"the pedestrian stays 0.3 clear of the north gate plate");
    }
   }
   require(validPedestrianCrowd(c),"the crowd is still valid after 2000 ticks");
  }
 }
 // --- Determinism: same area and day replays identically; days differ ---
 {
  auto a=makePedestrianCrowd(AreaId::Market,1);
  auto b=makePedestrianCrowd(AreaId::Market,1);
  for(int t=0;t<600;t++) { stepPedestrianCrowd(a); stepPedestrianCrowd(b); }
  for(int i=0;i<a.count;i++) {
   const auto& pa=a.pedestrians[static_cast<std::size_t>(i)];
   const auto& pb=b.pedestrians[static_cast<std::size_t>(i)];
   require(pa.x==pb.x && pa.z==pb.z && pa.waypointX==pb.waypointX && pa.waypointZ==pb.waypointZ && pa.pauseTicks==pb.pauseTicks,"seeded stepping replays identically");
  }
  bool anyDayDiffers=false;
  const auto ref=makePedestrianCrowd(AreaId::Market,1);
  for(int day=2;day<=5;day++) {
   const auto other=makePedestrianCrowd(AreaId::Market,day);
   for(int i=0;i<other.count;i++) {
    if(other.pedestrians[static_cast<std::size_t>(i)].x!=ref.pedestrians[static_cast<std::size_t>(i)].x
     || other.pedestrians[static_cast<std::size_t>(i)].z!=ref.pedestrians[static_cast<std::size_t>(i)].z) anyDayDiffers=true;
   }
  }
  require(anyDayDiffers,"the day seeds the crowd: another day spawns differently");
 }
 // --- Movement over time: a crowd actually walks, it does not stand still ---
 {
  auto c=makePedestrianCrowd(AreaId::Canal,2);
  float startX[4],startZ[4];
  for(int i=0;i<4;i++) { startX[i]=c.pedestrians[static_cast<std::size_t>(i)].x; startZ[i]=c.pedestrians[static_cast<std::size_t>(i)].z; }
  for(int t=0;t<600;t++) stepPedestrianCrowd(c);
  bool anyMoved=false;
  for(int i=0;i<4;i++) {
   if(c.pedestrians[static_cast<std::size_t>(i)].x!=startX[i] || c.pedestrians[static_cast<std::size_t>(i)].z!=startZ[i]) anyMoved=true;
  }
  require(anyMoved,"the crowd walks over 600 ticks");
 }
 // --- Model: one figure per pedestrian, valid meshes, in-bounds parts ---
 {
  const auto c=makePedestrianCrowd(AreaId::Market,1);
  const Model all=buildPedestrianCrowdModel(c,10);
  require(!all.parts.empty(),"the crowd model has parts");
  for(const auto& part:all.parts) {
   require(validMesh(part.mesh),"every crowd part is a valid mesh");
   require(part.r>=0.f && part.r<=1.f && part.g>=0.f && part.g<=1.f && part.b>=0.f && part.b<=1.f,"every crowd part colour is in range");
   require(part.roughness>=0.f && part.roughness<=1.f && part.metalness>=0.f && part.metalness<=1.f,"every crowd part carries PBR-lite params in range");
  }
  const auto bounds=modelBounds(all);
  require(bounds.minX>=-7.f && bounds.maxX<=7.f && bounds.minZ>=-3.8f && bounds.maxZ<=3.8f,"the crowd model stays inside the walk bounds");
  require(bounds.maxY<=2.f,"the crowd model stays below the player marker height");
  for(int i=0;i<c.count;i++) {
   const Model one=buildPedestrianModel(c.pedestrians[static_cast<std::size_t>(i)],c.looks[static_cast<std::size_t>(i)],10);
   require(one.parts.size()>=4,"one pedestrian is at least a body, a head, and two feet");
   for(const auto& part:one.parts) require(validMesh(part.mesh),"one pedestrian figure is valid meshes");
  }
  const Model tall=buildPedestrianModel(c.pedestrians[0],kPedestrianLooks[2],0);
  const Model shortOne=buildPedestrianModel(c.pedestrians[0],kPedestrianLooks[1],0);
  require(modelBounds(tall).maxY>modelBounds(shortOne).maxY,"looks differ in height, not just colour");
 }
 std::cout<<"pedestrians checks="<<checks<<" PASS\n"; return 0;
}
