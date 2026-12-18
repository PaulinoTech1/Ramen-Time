// Save depth pass (2026-12-10): bundle validation fails closed on
// empty/swapped/foreign/duplicate records and on slot metadata that
// disagrees with the boss record; Continue formation for a full
// 12-player party stands outside every checkpoint shop's order
// trigger; derived slot metadata always round-trips.
#include <cmath>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include "gameplay/save_slots.h"
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
int main() {
 // 1. Bundle validation fail-closed matrix.
 {
  BossProgress p;
  auto& kettle=p.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  kettle.discovered=kettle.encountered=kettle.defeated=true; kettle.bestPhase=1; kettle.victoryCount=1;
  std::map<std::string,std::string> good;
  good["slot"]=saveSlotMeta(slotMetaFor(0,p,3));
  good["boss"]=saveBossProgress(p);
  good["world"]="RTWORLD 8 0\nx";
  good["levels"]="RTLEVEL 1 0\nx"; // legacy personal stays grandfathered
  require(validSlotBundle(good,0),"well-formed bundle validates");
  auto bad=good; bad["boss"]="";
  require(!validSlotBundle(bad,0),"empty boss record fails closed");
  bad=good; bad["world"]="";
  require(!validSlotBundle(bad,0),"empty record fails closed");
  bad=good; bad["boss"]="RTWORLD 8 0\nx"; bad["world"]=saveBossProgress(p);
  require(!validSlotBundle(bad,0),"swapped boss/world records fail closed");
  bad=good; bad["profile"]="RTPROFILE 1 0\nx";
  require(!validSlotBundle(bad,0),"profile record in campaign bundle fails closed");
  bad=good; bad["journal"]="RTJOURNAL 1 0\nx";
  require(!validSlotBundle(bad,0),"migration record in campaign bundle fails closed");
  bad=good; bad["boss2"]=saveBossProgress(p);
  require(!validSlotBundle(bad,0),"duplicate record magic fails closed");
  bad=good; bad["slot2"]=saveSlotMeta(slotMetaFor(1,p,3));
  require(!validSlotBundle(bad,0),"second slot record fails closed");
  bad=good; bad["boss"]=saveBossProgress(BossProgress{});
  require(!validSlotBundle(bad,0),"metadata disagreeing with boss record fails closed");
  std::map<std::string,std::string> empty;
  SaveSlotMeta e; e.slot=2;
  empty["slot"]=saveSlotMeta(e);
  require(validSlotBundle(empty,2),"empty slot bundle validates");
  empty["boss"]=saveBossProgress(p);
  require(!validSlotBundle(empty,2),"unoccupied slot carrying campaign records fails closed");
 }
 // 2. Derived metadata always round-trips, even at clock extremes.
 {
  BossProgress p;
  for(int day:{-5,0,1,100000,100001,2000000000}) {
   SaveSlotMeta back;
   require(loadSlotMeta(saveSlotMeta(slotMetaFor(0,p,day)),back),"derived metadata round-trips at day extremes");
   require(back.day>=1&&back.day<=100000,"derived day inside valid range");
  }
 }
 // 3. Continue placement: every checkpoint shop, party sizes
 //    1/4/12, every walker outside the radius-2 order trigger and
 //    inside walk bounds.
 for(int party:{1,4,12}) {
  const unsigned presence=party==12?0xfffu:((1u<<party)-1u);
  for(int i=0;i<kBossCount;i++) {
   const BossId id=static_cast<BossId>(i);
   if(id==BossId::SusanoChicken) continue;
   auto s=std::make_unique<Session>();
   s->opening=MarketOpening::afterOrder(); // a defeated seal means the opening is long done (D21: no placement before it)
   s->bossProgress.bosses[static_cast<std::size_t>(i)].defeated=true;
   s->world.enter(presence);
   s->applyCheckpointPlacement(presence);
   float sx=0,sz=0;
   require(bossSpotPosition(id,sx,sz),"checkpoint shop has a spot");
   for(int w=0;w<party;w++) {
    const float dx=s->world.walkers[static_cast<std::size_t>(w)].x-sx;
    const float dz=s->world.walkers[static_cast<std::size_t>(w)].z-sz;
    require(std::sqrt(dx*dx+dz*dz)>2.0f,"Continue walker outside order trigger");
    require(std::abs(s->world.walkers[static_cast<std::size_t>(w)].x)<=kWalkBoundX&&
            std::abs(s->world.walkers[static_cast<std::size_t>(w)].z)<=kWalkBoundZ,
            "Continue walker inside walk bounds");
   }
  }
 }
 std::cout<<"save_depth: "<<checks<<" checks passed\n";
 return 0;
}
