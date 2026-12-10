// Cats and street life depth 2: night rest, rain shelter, per-animal
// recognition, completion line, day rollover identity.
#include "gameplay/street_pets.h"
#include <cmath>
#include <cstdio>
#include <string>
using namespace ramen;
static int checks=0,failures=0;
static void require(bool ok,const char* what){ ++checks; if(!ok){ ++failures; std::printf("FAIL: %s\n",what); } }
int main(){
 const AreaId outdoor[10]={AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,
  AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,
  AreaId::ShrewsburyStreet,AreaId::ElmPark};
 // Denominator: 10 districts x 24 hours x dry/rain. Night pets never move;
 // rain cats never move; state stays finite and inside pet bounds.
 for(auto area:outdoor) for(int hour=0;hour<24;hour++) for(int rain=0;rain<2;rain++){
  StreetPets pets; pets.rebuildForArea(area,1);
  float x0[3],z0[3];
  for(int i=0;i<pets.count;i++){ x0[i]=pets.pets[i].x; z0[i]=pets.pets[i].z; }
  for(int t=0;t<300;t++) pets.step(nullptr,nullptr,0u,hour,rain!=0);
  for(int i=0;i<pets.count;i++){
   const auto& p=pets.pets[static_cast<std::size_t>(i)];
   require(std::isfinite(p.x)&&std::isfinite(p.z),"pet state finite");
   require(StreetPets::petSpotClear(area,p.x,p.z),"pet stays in clear bounds");
   if(StreetPets::nightRest(hour))
    require(p.x==x0[i]&&p.z==z0[i],"night pets rest in place");
   if(rain && p.kind==PetKind::Cat)
    require(p.x==x0[i]&&p.z==z0[i],"rain cats shelter in place");
  }
 }
 // Daytime dry pets do stroll somewhere (not frozen by the new rules).
 {
  StreetPets pets; pets.rebuildForArea(AreaId::ElmPark,1);
  float moved=0.f; float x0[3],z0[3];
  for(int i=0;i<pets.count;i++){ x0[i]=pets.pets[i].x; z0[i]=pets.pets[i].z; }
  for(int t=0;t<600;t++) pets.step(nullptr,nullptr,0u,12,false);
  for(int i=0;i<pets.count;i++) moved+=std::hypot(pets.pets[i].x-x0[i],pets.pets[i].z-z0[i]);
  require(moved>0.5f,"daytime dry pets stroll");
 }
 // Recognition is per animal: petting one pet never makes a different
 // pet claim to remember you; the same animal does, even in a new district.
 {
  StreetPets pets; pets.rebuildForArea(AreaId::ElmPark,1);
  require(pets.count>=2,"Elm Park has multiple pets");
  pets.pet(0,0,false,false,12,false);
  const std::string other=pets.pet(1,0,false,false,12,false);
  require(other.find("remembers") == std::string::npos,"different pet does not claim recognition");
  const std::string again=pets.pet(0,0,false,false,12,false);
  require(again.find("remembers your last visit") != std::string::npos,"same pet recognizes");
  const int idx=pets.pets[0].catalogIndex;
  require(idx>=0,"catalog identity recorded");
  // Find another district hosting the same catalog animal.
  bool crossChecked=false;
  for(auto area:outdoor){
   StreetPets other2; other2.befriendedPetsMask=pets.befriendedPetsMask;
   other2.rebuildForArea(area,1);
   for(int i=0;i<other2.count;i++) if(other2.pets[i].catalogIndex==idx && area!=AreaId::ElmPark){
    require(other2.petRecognized(other2.pets[i]),"recognition follows the animal across districts");
    crossChecked=true;
   }
  }
  // Each district now hosts its own animals (kSlotOffset into the
  // catalog), so an animal may appear in only one district. When it
  // does not reappear, recognition must not leak to any other
  // district's animals either.
  if(!crossChecked) {
   for(auto area:outdoor){
    if(area==AreaId::ElmPark) continue;
    StreetPets other3; other3.befriendedPetsMask=pets.befriendedPetsMask;
    other3.rebuildForArea(area,1);
    for(int i=0;i<other3.count;i++)
     require(other3.pets[i].catalogIndex==idx || !other3.petRecognized(other3.pets[i]),"recognition does not leak to another district's animals");
   }
  }
 }
 // Night and completion lines state their state; day lines unchanged shape.
 {
  StreetPets pets; pets.rebuildForArea(AreaId::WorcesterCommon,1);
  const std::string night=pets.pet(0,0,false,false,3,false);
  require(night.find("wakes") != std::string::npos,"night petting names the wake");
  const std::string done=pets.pet(0,0,false,false,12,true);
  require(done.find("settled") != std::string::npos,"completion petting names the settled city");
  const std::string day=pets.pet(1,0,false,false,12,false);
  require(!day.empty(),"day petting still speaks");
 }
 // Day rollover: rebuild records the new day, recognition survives.
 {
  StreetPets pets; pets.rebuildForArea(AreaId::ElmPark,1);
  pets.pet(0,0,false,false,12,false);
  const unsigned mask=pets.befriendedPetsMask;
  pets.rebuildForArea(AreaId::ElmPark,2);
  require(pets.day==2,"rebuild records day");
  require(pets.befriendedPetsMask==mask && mask!=0u,"recognition survives day rollover");
 }
 std::printf("cats_depth2: %d checks, %d failures\n",checks,failures);
 return failures?1:0;
}
