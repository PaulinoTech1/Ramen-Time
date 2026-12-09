#pragma once
#include "world.h"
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
inline constexpr int kPetAnimDurationTicks=90; // 1.5s happy tail-wag/purr + floating hearts
inline constexpr int kPetInteractCooldown=120;
struct StreetPets {
 AreaId area{AreaId::Count};
 int count{};
 int day{1};
 unsigned befriendedAreasMask{0u}; // AAA Wave 2 Slice 8: persistent-in-session pet recognition across districts
 unsigned befriendedPetsMask{0u}; // per-animal recognition: petting one pet never makes another claim to remember you
 static bool nightRest(int hour) { return hour>=22 || hour<6; }
 bool petRecognized(const StreetPet& pet) const {
  return pet.catalogIndex>=0 && pet.catalogIndex<32 && (befriendedPetsMask&(1u<<static_cast<unsigned>(pet.catalogIndex)))!=0u;
 }
 std::array<StreetPet,kMaxStreetPets> pets{};
 bool areaBefriended(AreaId a) const {
  const int idx=static_cast<int>(a);
  return idx>=0 && idx<16 && (befriendedAreasMask&(1u<<static_cast<unsigned>(idx)))!=0u;
 }
 // Keep pets out of street gates and the Market counter so they never crowd
 // doorways or steal a gate press.
 static bool petSpotClear(AreaId a,float x,float z) {
  if(std::abs(x)>5.6f || std::abs(z)>6.8f) return false;
  if(a==AreaId::Market && std::abs(x)<3.2f && z<-7.5f) return false;
  const auto& def=kAreas[static_cast<std::size_t>(a)];
  auto farFrom=[&](float gx,float gz){ const float dx=x-gx,dz=z-gz; return dx*dx+dz*dz>4.5f; };
  if(def.west!=AreaId::Count && !farFrom(def.westGateX,0.f)) return false;
  if(def.east!=AreaId::Count && !farFrom(def.eastGateX,0.f)) return false;
  if(def.south!=AreaId::Count && !farFrom(0.f,def.southGateZ)) return false;
  if(def.north!=AreaId::Count && !farFrom(0.f,def.northGateZ)) return false;
  return true;
 }
 void rebuildForArea(AreaId a,int dayIn=1) {
  area=a; day=dayIn;
  count=0;
  if(a==AreaId::TechnocopiaLobby || a==AreaId::TechnocopiaResearch || a==AreaId::Count) return;
  struct PetTemplate { PetKind kind; const char* name; const char* breed; float r,g,b,ar,ag,ab; float sx,sz; };
  static constexpr std::array<PetTemplate,12> kCatalog{{
   {PetKind::Cat,"Mochi","calico cat",      0.90f,0.62f,0.32f, 0.96f,0.94f,0.90f, -2.6f, 3.8f},
   {PetKind::Dog,"Woostah","golden retriever",0.86f,0.68f,0.34f, 0.94f,0.82f,0.52f,  2.8f,-4.2f},
   {PetKind::Cat,"Noodle","tuxedo cat",     0.18f,0.19f,0.22f, 0.95f,0.95f,0.96f, -3.2f,-4.4f},
   {PetKind::Dog,"Biscuit","corgi",         0.84f,0.54f,0.26f, 0.96f,0.94f,0.90f,  2.4f, 4.4f},
   {PetKind::Cat,"Broth","orange tabby",    0.92f,0.52f,0.18f, 0.98f,0.84f,0.58f, -2.0f, 4.6f},
   {PetKind::Dog,"Turtle","beagle",         0.62f,0.40f,0.24f, 0.95f,0.93f,0.89f,  3.4f, 3.6f},
   {PetKind::Cat,"Shoyu","black cat",       0.14f,0.14f,0.17f, 0.92f,0.78f,0.28f, -3.6f, 3.4f},
   {PetKind::Dog,"Elm","border collie",     0.18f,0.20f,0.24f, 0.96f,0.96f,0.96f,  2.2f,-4.8f},
   {PetKind::Cat,"Miso","siamese cat",      0.88f,0.82f,0.72f, 0.36f,0.28f,0.24f, -2.8f,-3.8f},
   {PetKind::Dog,"Grafton","shiba inu",     0.85f,0.48f,0.20f, 0.97f,0.92f,0.82f,  3.0f, 4.0f},
   {PetKind::Cat,"Yuzu","silver tabby",     0.66f,0.68f,0.72f, 0.88f,0.90f,0.92f, -1.8f,-4.6f},
   {PetKind::Dog,"Quinsig","husky",         0.52f,0.56f,0.64f, 0.96f,0.96f,0.98f,  3.2f,-3.6f},
  }};
  const int base=(static_cast<int>(a)*2)%static_cast<int>(kCatalog.size());
  // Spawn 1 cat and 1 dog in every outdoor district, plus a 3rd friend in Elm Park & Common!
  const int want=(a==AreaId::ElmPark || a==AreaId::WorcesterCommon || a==AreaId::ShrewsburyStreet)?3:2;
  for(int i=0;i<want && count<kMaxStreetPets;i++) {
   const auto& tpl=kCatalog[static_cast<std::size_t>((base+i)%static_cast<int>(kCatalog.size()))];
   StreetPet p{};
   p.kind=tpl.kind; p.name=tpl.name; p.breed=tpl.breed;
   p.coatR=tpl.r; p.coatG=tpl.g; p.coatB=tpl.b;
   p.accentR=tpl.ar; p.accentG=tpl.ag; p.accentB=tpl.ab;
   p.x=tpl.sx; p.z=tpl.sz;
   if(!petSpotClear(a,p.x,p.z)) { p.x=(i%2==0?-2.2f:2.2f); p.z=(i%2==0?4.2f:-4.2f); }
   p.catalogIndex=(base+i)%static_cast<int>(kCatalog.size());
   p.rng=static_cast<std::uint32_t>((static_cast<int>(a)+1)*7919 + day*31 + i*131);
   p.waitTicks=20+(i*25);
   pets[static_cast<std::size_t>(count++)]=p;
  }
 }
 void step(const float* playerX=nullptr,const float* playerZ=nullptr,unsigned presence=0u,int hour=12,bool raining=false) {
  for(int i=0;i<count;i++) {
   auto& p=pets[static_cast<std::size_t>(i)];
   if(p.petCooldown>0) --p.petCooldown;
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
  int best=-1; float bestD2=maxDist*maxDist;
  for(int i=0;i<count;i++) {
   const auto& p=pets[static_cast<std::size_t>(i)];
   const float dx=px-p.x,dz=pz-p.z,d2=dx*dx+dz*dz;
   if(d2<=bestD2) { bestD2=d2; best=i; }
  }
  return best;
 }
 std::string pet(int index,int player,bool raining=false,int hour=12,bool campaignComplete=false) {
  if(index<0 || index>=count) return "";
  auto& p=pets[static_cast<std::size_t>(index)];
  const int aIdx=static_cast<int>(area);
  const bool returning=petRecognized(p);
  if(aIdx>=0 && aIdx<16) befriendedAreasMask|=(1u<<static_cast<unsigned>(aIdx));
  if(p.catalogIndex>=0 && p.catalogIndex<32) befriendedPetsMask|=(1u<<static_cast<unsigned>(p.catalogIndex));
  p.petAnimTicks=kPetAnimDurationTicks;
  p.pettingPlayer=player;
  p.petCooldown=kPetInteractCooldown;
  if(p.kind==PetKind::Dog) { p.followPlayer=player; p.followTicks=240; }
  p.vx=0.f; p.vz=0.f;
  if(nightRest(hour)) {
   return std::string(p.name)+" the "+p.breed+" wakes, stretches, and leans into the petting before settling again.";
  }
  if(campaignComplete) {
   return std::string(p.name)+" the "+p.breed+" is calm and well fed. The city feels settled, and so does this corner of it.";
  }
  if(returning) {
   return std::string(p.name)+" the "+p.breed+" remembers your last visit and trots right over!";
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
  for(int i=0;i<count;i++) if(pets[static_cast<std::size_t>(i)].petAnimTicks>0 && pets[static_cast<std::size_t>(i)].pettingPlayer==player) return true;
  return false;
 }
};
} // namespace ramen
