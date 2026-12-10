#pragma once
#include "world.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
namespace ramen {
// Street Pets: friendly neighborhood Worcester cats and dogs that stroll
// around outdoor districts with a non-blocking petting animation.
// Strictly non-disruptive: pets steer clear of gates, boss triggers, and the
// Market counter, have zero collision blocking, and route at the LOWEST
// interaction priority (after gates, bosses, shops, landmarks, and NPCs).
enum class PetKind : std::uint8_t { Cat=0, Dog=1 };
struct StreetPet {
 PetKind kind{PetKind::Cat};
 const char* name{"Mochi"};
 const char* breed{"calico cat"};
 float x{},z{};
 float vx{},vz{};
 float dirX{1.f},dirZ{};
 float coatR{0.85f},coatG{0.58f},coatB{0.30f};
 float accentR{0.96f},accentG{0.93f},accentB{0.88f};
 float walkPhase{};
 int waitTicks{};
 int petAnimTicks{}; // >0 while happily reacting to being petted (non-blocking)
 int pettingPlayer{-1};
 int petCooldown{};
 int followPlayer{-1}; // AAA Slice 3.3: dogs trot happily alongside a player briefly after petting
 int followTicks{};
 int catalogIndex{-1}; // stable identity across districts for recognition
 std::uint32_t rng{1u};
 std::uint32_t nextRand() { rng=rng*1664525u+1013904223u; return rng; }
 float rand01() { return static_cast<float>((nextRand()>>8)&0xFFFFu)/65535.f; }
};
inline constexpr int kMaxStreetPets=3;
inline constexpr int kPetCatalogSize=23; // named pets across the 10 outdoor districts
inline constexpr int kPetAnimDurationTicks=90; // 1.5s happy tail-wag/purr + floating hearts
inline constexpr int kPetInteractCooldown=120;
struct StreetPets {
 AreaId area{AreaId::Count};
 int count{};
 int day{1};
 unsigned befriendedAreasMask{0u}; // AAA Wave 2 Slice 8: persistent-in-session pet recognition across districts
 unsigned befriendedPetsMask{0u}; // per-animal recognition by anyone: petting one pet never makes another claim to remember you
 // Per player and per animal (cats depth 3 over depth 2): P2's first
 // petting is a first meeting even after P1 befriended the animal, and
 // the same animal remembers each player across districts.
 std::array<unsigned,12> befriendedPetsByPlayer{};
 static bool nightRest(int hour) { const int h=((hour%24)+24)%24; return h>=22 || h<6; }
 bool petRecognized(const StreetPet& pet) const {
  return pet.catalogIndex>=0 && pet.catalogIndex<kPetCatalogSize && (befriendedPetsMask&(1u<<static_cast<unsigned>(pet.catalogIndex)))!=0u;
 }
 bool petRecognizedBy(const StreetPet& pet,int player) const {
  return player>=0 && player<12 && pet.catalogIndex>=0 && pet.catalogIndex<kPetCatalogSize &&
   (befriendedPetsByPlayer[static_cast<std::size_t>(player)]&(1u<<static_cast<unsigned>(pet.catalogIndex)))!=0u;
 }
 std::array<StreetPet,kMaxStreetPets> pets{};
 // Corrupt count never reads past the array (cats depth 5).
 int petCount() const { return count<0?0:(count>kMaxStreetPets?kMaxStreetPets:count); }
 bool areaBefriended(AreaId a) const {
  const int idx=static_cast<int>(a);
  return idx>=0 && idx<static_cast<int>(AreaId::Count) && (befriendedAreasMask&(1u<<static_cast<unsigned>(idx)))!=0u;
 }
 // Keep pets out of street gates and the Market counter so they never crowd
 // doorways or steal a gate press.
 static bool petSpotClear(AreaId a,float x,float z) {
  // Fail closed on corrupt area/position: kAreas has no Count entry
  // and NaN comparisons would otherwise read as clear (depth 5).
  if(static_cast<int>(a)<0 || a>=AreaId::Count) return false;
  if(!std::isfinite(x) || !std::isfinite(z)) return false;
  if(std::abs(x)>5.6f || std::abs(z)>6.8f) return false;
  // Boss/landmark trigger discs (radius 2 in world.h): a pet standing in
  // one crowds the shop counter a Confirm press orders at, and its prompt
  // would be suppressed there anyway. Keep pets on open ground.
  struct Disc { AreaId area; float x,z; };
  static constexpr Disc kDiscs[]={
   {AreaId::Market,kGoldenRematchX,kGoldenRematchZ},
   {AreaId::Canal,kPressureHouseX,kPressureHouseZ},{AreaId::Canal,kBrothLabX,kBrothLabZ},
   {AreaId::KelleySquare,kPorkHouseX,kPorkHouseZ},{AreaId::KelleySquare,kLibraryStacksX,kLibraryStacksZ},
   {AreaId::WorcesterCommon,kGlassGardenX,kGlassGardenZ},{AreaId::WorcesterCommon,kTruffleHouseX,kTruffleHouseZ},
   {AreaId::WorcesterCommon,kConvergenceX,kConvergenceZ},{AreaId::WorcesterCommon,kGeometryHallX,kGeometryHallZ},
   {AreaId::WorcesterCommon,kBellTowerX,kBellTowerZ},
   {AreaId::PortlandStreet,kLedgerOfficeX,kLedgerOfficeZ},{AreaId::PortlandStreet,kRailPlatformX,kRailPlatformZ},
   {AreaId::PortlandStreet,kLanternHouseX,kLanternHouseZ},
   {AreaId::SouthbridgeStreet,kChimneyworksX,kChimneyworksZ},{AreaId::SouthbridgeStreet,kMissRamenX,kMissRamenZ},
   {AreaId::SouthbridgeStreet,kHurricaneBettysX,kHurricaneBettysZ},
   {AreaId::NorwichStreet,kMachineShopX,kMachineShopZ},
   {AreaId::QuinsigamondLake,kLakeShallowsX,kLakeShallowsZ},{AreaId::QuinsigamondLake,kOrchardX,kOrchardZ},
   {AreaId::ShrewsburyStreet,kTradingFloorX,kTradingFloorZ},
   {AreaId::ElmPark,kElmParkX,kElmParkZ},
   // Landmark read discs route above pets too (cats depth 5): a pet
   // standing in one crowds the landmark press the guide cannot
   // promise as a pet press.
   {AreaId::Market,kGreenHillParkX,kGreenHillParkZ},
   {AreaId::Canal,kBlackstoneCanalX,kBlackstoneCanalZ},
   {AreaId::WorcesterCommon,kWorcesterCommonX,kWorcesterCommonZ},
   {AreaId::WorcesterCommon,kMechanicsHallX,kMechanicsHallZ},
   {AreaId::WorcesterCommon,kBancroftTowerX,kBancroftTowerZ},
   {AreaId::PortlandStreet,kUnionStationX,kUnionStationZ},
   {AreaId::PortlandStreet,kTechnocopiaEntranceX,kTechnocopiaEntranceZ},
   {AreaId::SouthbridgeStreet,kTotalityWallX,kTotalityWallZ},
   {AreaId::NorwichStreet,kAntiquarianX,kAntiquarianZ}};
  for(const auto& d:kDiscs) if(d.area==a) { const float dx=x-d.x,dz=z-d.z; if(dx*dx+dz*dz<=4.f) return false; }
  const auto& def=kAreas[static_cast<std::size_t>(a)];
  auto farFrom=[&](float gx,float gz){ const float dx=x-gx,dz=z-gz; return dx*dx+dz*dz>4.5f; };
  if(def.west!=AreaId::Count && !farFrom(def.westGateX,0.f)) return false;
  if(def.east!=AreaId::Count && !farFrom(def.eastGateX,0.f)) return false;
  if(def.south!=AreaId::Count && !farFrom(0.f,def.southGateZ)) return false;
  if(def.north!=AreaId::Count && !farFrom(0.f,def.northGateZ)) return false;
  return true;
 }
 void rebuildForArea(AreaId a,int dayIn=1) {
  // Corrupt area indexes no slot table (cats depth 5).
  if(static_cast<int>(a)<0 || a>=AreaId::Count) { area=AreaId::Count; count=0; return; }
  area=a; day=dayIn<0?0:(dayIn>100000?100000:dayIn);
  count=0;
  if(a==AreaId::TechnocopiaLobby || a==AreaId::TechnocopiaResearch || a==AreaId::Count) return;
  struct PetTemplate { PetKind kind; const char* name; const char* breed; float r,g,b,ar,ag,ab; float sx,sz; };
  // 23 named pets, one set per district slot: no named pet lives in two
  // districts at once. Order: Market, Canal, Kelley, Common, Portland,
  // Southbridge, Norwich, Lake, Shrewsbury, Elm Park.
  static constexpr std::array<PetTemplate,23> kCatalog{{
   {PetKind::Cat,"Mochi","calico cat",      0.90f,0.62f,0.32f, 0.96f,0.94f,0.90f, -2.6f, 3.8f},
   {PetKind::Dog,"Woostah","golden retriever",0.86f,0.68f,0.34f, 0.94f,0.82f,0.52f,  2.8f,-4.2f},
   {PetKind::Cat,"Noodle","tuxedo cat",     0.18f,0.19f,0.22f, 0.95f,0.95f,0.96f, -3.2f,-4.4f},
   {PetKind::Dog,"Biscuit","corgi",         0.84f,0.54f,0.26f, 0.96f,0.94f,0.90f,  2.4f, 4.4f},
   {PetKind::Cat,"Broth","orange tabby",    0.92f,0.52f,0.18f, 0.98f,0.84f,0.58f, -2.0f, 4.6f},
   {PetKind::Dog,"Turtle","beagle",         0.62f,0.40f,0.24f, 0.95f,0.93f,0.89f,  3.4f, 3.6f},
   {PetKind::Cat,"Shoyu","black cat",       0.14f,0.14f,0.17f, 0.92f,0.78f,0.28f, -3.2f, 4.2f},
   {PetKind::Dog,"Elm","border collie",     0.18f,0.20f,0.24f, 0.96f,0.96f,0.96f,  2.2f,-4.8f},
   {PetKind::Cat,"Miso","siamese cat",      0.88f,0.82f,0.72f, 0.36f,0.28f,0.24f, -2.8f,-3.8f},
   {PetKind::Cat,"Depot","brown tabby",     0.55f,0.42f,0.30f, 0.90f,0.85f,0.78f, -2.8f,-3.8f},
   {PetKind::Dog,"Grafton","shiba inu",     0.85f,0.48f,0.20f, 0.97f,0.92f,0.82f,  3.0f, 4.0f},
   {PetKind::Cat,"Menma","cream tabby",     0.94f,0.86f,0.66f, 0.80f,0.62f,0.40f, -3.2f,-4.4f},
   {PetKind::Dog,"Franklin","dachshund",    0.45f,0.28f,0.16f, 0.85f,0.65f,0.42f,  2.4f, 4.4f},
   {PetKind::Cat,"Foster","grey shorthair",  0.50f,0.52f,0.56f, 0.92f,0.92f,0.94f, -2.0f, 4.6f},
   {PetKind::Dog,"Union","labrador",        0.25f,0.22f,0.20f, 0.60f,0.55f,0.50f,  2.6f,-4.4f},
   {PetKind::Cat,"Regatta","white cat",     0.96f,0.95f,0.93f, 0.70f,0.75f,0.80f, -3.6f, 3.4f},
   {PetKind::Dog,"Paddle","spaniel",        0.70f,0.45f,0.25f, 0.96f,0.93f,0.88f,  1.8f,-4.8f},
   {PetKind::Cat,"Shio","pale tabby",       0.90f,0.84f,0.70f, 0.65f,0.55f,0.42f, -2.8f,-3.8f},
   {PetKind::Dog,"Tonkotsu","pug",          0.88f,0.78f,0.60f, 0.35f,0.30f,0.28f,  3.0f, 4.0f},
   {PetKind::Cat,"Mayu","black-and-white cat",0.20f,0.20f,0.23f, 0.95f,0.95f,0.95f, -1.8f,-4.6f},
   {PetKind::Cat,"Yuzu","silver tabby",     0.66f,0.68f,0.72f, 0.88f,0.90f,0.92f, -1.8f,-4.6f},
   {PetKind::Dog,"Quinsig","husky",         0.52f,0.56f,0.64f, 0.96f,0.96f,0.98f,  3.2f,-3.6f},
   {PetKind::Cat,"Highland","longhair cat", 0.60f,0.48f,0.38f, 0.94f,0.90f,0.84f, -2.6f, 3.8f},
  }};
  static constexpr std::array<int,12> kSlotOffset{{0,2,4,6,9,0,0,11,13,15,17,20}};
  const int base=kSlotOffset[static_cast<std::size_t>(a)];
  // Spawn 1 cat and 1 dog in every outdoor district, plus a 3rd friend in Elm Park & Common!
  const int want=(a==AreaId::ElmPark || a==AreaId::WorcesterCommon || a==AreaId::ShrewsburyStreet)?3:2;
  for(int i=0;i<want && count<kMaxStreetPets;i++) {
   const auto& tpl=kCatalog[static_cast<std::size_t>(base+i)];
   StreetPet p{};
   p.kind=tpl.kind; p.name=tpl.name; p.breed=tpl.breed;
   p.coatR=tpl.r; p.coatG=tpl.g; p.coatB=tpl.b;
   p.accentR=tpl.ar; p.accentG=tpl.ag; p.accentB=tpl.ab;
   p.x=tpl.sx; p.z=tpl.sz;
   if(!petSpotClear(a,p.x,p.z)) {
    // Fallback spots are searched, not assumed: a fixed fallback can sit
    // inside a trigger disc (the lake shallows cover (2.2,4.2)).
    static constexpr float kFallback[][2]={{-2.2f,4.2f},{2.2f,-4.2f},{0.f,5.f},{0.f,-5.f},{-4.f,0.f},{4.f,0.f},{0.f,0.f}};
    for(const auto& f:kFallback) if(petSpotClear(a,f[0],f[1])) { p.x=f[0]; p.z=f[1]; break; }
   }
   p.catalogIndex=(base+i)%static_cast<int>(kCatalog.size());
   p.rng=static_cast<std::uint32_t>((static_cast<int>(a)+1)*7919 + day*31 + i*131);
   p.waitTicks=20+(i*25);
   pets[static_cast<std::size_t>(count++)]=p;
  }
 }
 void step(const float* playerX=nullptr,const float* playerZ=nullptr,unsigned presence=0u,int hour=12,bool raining=false) {
  // Corrupt state repairs at step entry (cats depth 6): legit pets
  // always stand on clear ground with bounded timers, finite phase,
  // and catalog colors, so anything else is corruption. A NaN pet
  // was unfindable and undrawable forever; huge timers pinned the
  // animation/cooldown/follow effectively forever.
  befriendedAreasMask&=(1u<<12)-1u;
  befriendedPetsMask&=(1u<<kPetCatalogSize)-1u;
  for(auto& m:befriendedPetsByPlayer) m&=(1u<<kPetCatalogSize)-1u;
  if(static_cast<int>(area)<0 || area>=AreaId::Count) { count=0; return; }
  for(int i=0;i<petCount();i++) {
   auto& p=pets[static_cast<std::size_t>(i)];
   if(p.kind!=PetKind::Dog) p.kind=PetKind::Cat;
   p.petCooldown=std::clamp(p.petCooldown,0,kPetInteractCooldown);
   p.petAnimTicks=std::clamp(p.petAnimTicks,0,kPetAnimDurationTicks);
   p.waitTicks=std::clamp(p.waitTicks,0,100000);
   p.followTicks=std::clamp(p.followTicks,0,240);
   if(p.followPlayer<0 || p.followPlayer>=12) { p.followPlayer=-1; p.followTicks=0; }
   if(p.pettingPlayer<-1 || p.pettingPlayer>=12) p.pettingPlayer=-1;
   if(!std::isfinite(p.walkPhase)) p.walkPhase=0.f;
   else p.walkPhase=std::fmod(p.walkPhase,6.2831853f);
   if(!std::isfinite(p.vx) || !std::isfinite(p.vz) || std::abs(p.vx)>0.1f || std::abs(p.vz)>0.1f) { p.vx=0.f; p.vz=0.f; }
   if(!std::isfinite(p.dirX) || !std::isfinite(p.dirZ)) { p.dirX=1.f; p.dirZ=0.f; }
   auto channel=[](float v){ return std::isfinite(v)?std::clamp(v,0.f,1.f):0.5f; };
   p.coatR=channel(p.coatR); p.coatG=channel(p.coatG); p.coatB=channel(p.coatB);
   p.accentR=channel(p.accentR); p.accentG=channel(p.accentG); p.accentB=channel(p.accentB);
   if(!petSpotClear(area,p.x,p.z)) {
    static constexpr float kFallback[][2]={{-2.2f,4.2f},{2.2f,-4.2f},{0.f,5.f},{0.f,-5.f},{-4.f,0.f},{4.f,0.f},{0.f,0.f}};
    for(const auto& f:kFallback) if(petSpotClear(area,f[0],f[1])) { p.x=f[0]; p.z=f[1]; break; }
    p.vx=0.f; p.vz=0.f;
   }
   if(p.petCooldown>0) --p.petCooldown;
   // The follow window is sim ticks: it elapses during the petting
   // animation and through night rest, so a dog petted at dusk does
   // not resume following a stale player at dawn (cats depth 4).
   if(p.kind==PetKind::Dog && p.followTicks>0 &&
      (p.petAnimTicks>0 || nightRest(hour))) {
    if(--p.followTicks==0) p.followPlayer=-1;
   }
   if(p.petAnimTicks>0) {
    --p.petAnimTicks;
    p.walkPhase+=0.35f; // excited tail wag / purr bounce
    if(p.petAnimTicks==0) p.pettingPlayer=-1;
    continue;
   }
   // Night rest and rain shelter: pets settle instead of strolling at
   // 3 AM, and cats wait out rain (their petting line already claims a
   // dry awning). Dogs still trot in rain. Petting animation above
   // still plays, so a night press wakes the pet briefly.
   if(nightRest(hour) || (raining && p.kind==PetKind::Cat)) { p.vx=0.f; p.vz=0.f; continue; }
   if(p.kind==PetKind::Dog && p.followTicks>0) {
    --p.followTicks;
    if(p.followTicks==0) p.followPlayer=-1;
    else if(playerX!=nullptr && playerZ!=nullptr && p.followPlayer>=0 && p.followPlayer<12 && ((presence&(1u<<static_cast<unsigned>(p.followPlayer)))!=0u)) {
     const float dx=playerX[p.followPlayer]-p.x,dz=playerZ[p.followPlayer]-p.z;
     const float dist=std::sqrt(dx*dx+dz*dz);
     if(dist>1.25f && dist<7.5f) {
      const float inv=1.f/dist;
      const float stepSpd=0.036f;
      const float nx=p.x+dx*inv*stepSpd,nz=p.z+dz*inv*stepSpd;
      if(petSpotClear(area,nx,nz)) {
       p.x=nx; p.z=nz;
       p.dirX=dx*inv; p.dirZ=dz*inv;
       p.walkPhase+=0.30f;
       p.waitTicks=0;
       continue;
      }
     }
    }
   }
   if(p.waitTicks>0) {
    --p.waitTicks;
    p.vx=0.f; p.vz=0.f;
    continue;
   }
   if(p.vx==0.f && p.vz==0.f) {
    const float angle=p.rand01()*6.2831853f;
    const float speed=(p.kind==PetKind::Dog)?0.022f:0.015f;
    p.vx=std::cos(angle)*speed; p.vz=std::sin(angle)*speed;
    p.dirX=std::cos(angle); p.dirZ=std::sin(angle);
   }
   const float nx=p.x+p.vx,nz=p.z+p.vz;
   if(petSpotClear(area,nx,nz)) {
    p.x=nx; p.z=nz;
    p.walkPhase+=(p.kind==PetKind::Dog)?0.24f:0.18f;
    if((p.nextRand()%180u)==0u) { p.vx=0.f; p.vz=0.f; p.waitTicks=40+static_cast<int>(p.nextRand()%80u); }
   } else {
    p.vx=0.f; p.vz=0.f; p.waitTicks=20;
   }
  }
 }
 int nearestPet(float px,float pz,float maxDist=1.65f) const {
  if(!std::isfinite(px) || !std::isfinite(pz) || !std::isfinite(maxDist) || maxDist<0.f) return -1;
  int best=-1; float bestD2=maxDist*maxDist;
  for(int i=0;i<petCount();i++) {
   const auto& p=pets[static_cast<std::size_t>(i)];
   const float dx=px-p.x,dz=pz-p.z,d2=dx*dx+dz*dz;
   if(d2<=bestD2) { bestD2=d2; best=i; }
  }
  return best;
 }
 std::string pet(int index,int player,bool raining=false,bool shellShock=false,int hour=12,bool campaignComplete=false) {
  if(index<0 || index>=petCount() || player<0 || player>=12) return "";
  auto& p=pets[static_cast<std::size_t>(index)];
  if(p.name==nullptr || p.breed==nullptr || !*p.name || !*p.breed) return ""; // corrupt identity pets nothing
  const int aIdx=static_cast<int>(area);
  const bool returning=petRecognizedBy(p,player);
  if(aIdx>=0 && aIdx<static_cast<int>(AreaId::Count)) befriendedAreasMask|=(1u<<static_cast<unsigned>(aIdx));
  if(p.catalogIndex>=0 && p.catalogIndex<kPetCatalogSize) {
   befriendedPetsMask|=(1u<<static_cast<unsigned>(p.catalogIndex));
   befriendedPetsByPlayer[static_cast<std::size_t>(player)]|=(1u<<static_cast<unsigned>(p.catalogIndex));
  }
  p.petAnimTicks=kPetAnimDurationTicks;
  p.pettingPlayer=player;
  p.petCooldown=kPetInteractCooldown;
  if(p.kind==PetKind::Dog) { p.followPlayer=player; p.followTicks=240; }
  p.vx=0.f; p.vz=0.f;
  if(nightRest(hour)) {
   // Night lines keep recognition, weather, and era (cats depth 4):
   // the generic wake-up read the same in every era.
   std::string line=std::string(p.name)+" the "+p.breed+" wakes";
   if(returning) line+=", recognizes you,";
   line+=" and leans into the petting";
   if(raining) line+=", shaking rain off first";
   if(campaignComplete) line+=". The settled city sleeps easy, and so do they.";
   else if(shellShock) line+=", one ear on the sky for chickens since Shell Shock, then settles again.";
   else line+=" before settling again.";
   return line;
  }
  const char* comesOver=p.kind==PetKind::Dog?"trots":"pads";
  if(campaignComplete) {
   // Settled city: Susano has fallen, the sky-checking era is over.
   if(returning)
    return std::string(p.name)+" the "+p.breed+" remembers your last visit and "+comesOver+" right over"+
     (raining?" through the rain":"")+". The settled city suits them.";
   return p.kind==PetKind::Dog
    ? std::string("You pet ")+p.name+" the "+p.breed+". Tail wagging in the settled city, no sky-checking."+(raining?" Wet fur, unbothered.":"")
    : std::string("You pet ")+p.name+" the "+p.breed+". Purring in the settled city, no sky-checking."+(raining?" Shakes rain off a whisker first.":"");
  }
  if(shellShock) {
   // Shell Shock era: the animals watch the sky too.
   if(returning)
    return std::string(p.name)+" the "+p.breed+" remembers your last visit and "+comesOver+" right over"+
     (raining?" through the rain":"")+", still checking the sky for chickens since Shell Shock.";
   return p.kind==PetKind::Dog
    ? std::string("You pet ")+p.name+" the "+p.breed+". Tail wagging, one eye on the sky for chickens since Shell Shock."
    : std::string("You pet ")+p.name+" the "+p.breed+". One ear stays turned to the sky for chickens since Shell Shock, but the purr wins.";
  }
  if(returning) {
   return std::string(p.name)+" the "+p.breed+" remembers your last visit and "+comesOver+" right over"+
    (raining?" through the rain":"")+"!";
  }
  if(p.kind==PetKind::Dog)
   return raining
    ? std::string("You pet ")+p.name+" the "+p.breed+". Wet fur, happy tail wagging right through the Worcester rain!"
    : std::string("You pet ")+p.name+" the "+p.breed+". Happy tail wagging at full speed!";
  return raining
   ? std::string("You pet ")+p.name+" the "+p.breed+". Shakes rain off a whisker and purrs under the dry awning!"
   : std::string("You pet ")+p.name+" the "+p.breed+". Purring softly in the Worcester breeze!";
 }
 bool playerIsPetting(int player) const {
  if(player<0 || player>=12) return false;
  for(int i=0;i<petCount();i++) if(pets[static_cast<std::size_t>(i)].petAnimTicks>0 && pets[static_cast<std::size_t>(i)].pettingPlayer==player) return true;
  return false;
 }
};
} // namespace ramen
