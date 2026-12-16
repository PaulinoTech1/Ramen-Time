// Boss shop entry (playtest fix 2026-12-12): Boss complaint verbatim:
// "the bosses are still just entry points into the boss fight instead
// of going to a ramen shop ordering ramen". First Confirm at a boss
// trigger steps inside the shop (walkable interior, existing
// bossShopInterior geometry); walk to the counter, menu cursor
// selects the signature bowl, ordering starts the fight, walking out
// the south door leaves without fighting. Design default (a):
// generic unnamed interior until discovered, named after discovery;
// entry alone does not discover. Covers 18/19 bosses (17 regionals +
// Golden rematch); Golden opening and Susano exceptions unchanged.
// Transient state only, no save change.
#include <bit>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.progress.openingVictory=true;
 s.world.enter(presence);
 s.world.area=area;
 s.world.gateCooldown=0;
 s.step(idle(),presence);
}
static void press(Session& s,unsigned slot=0,unsigned presence=1) {
 auto in=idle(); in[slot].interact=true; s.step(in,presence); s.step(idle(),presence);
}
static void walk(Session& s,float x,float z,int ticks,unsigned slot=0,unsigned presence=1) {
 for(int t=0;t<ticks && s.shopVisit.active;t++) { auto in=idle(); in[slot].x=x; in[slot].z=z; s.step(in,presence); }
}
static void walkToCounter(Session& s,unsigned slot=0,unsigned presence=1) {
 // Grid BFS over the room's real colliders, then walk the path: some
 // shops' differential props block naive straight lanes, and the
 // probe must prove a walkable route exists, not a lucky lane.
 const auto cols=s.shopVisit.colliders();
 constexpr float step=0.3f;
 constexpr int nx=46,nz=32;
 auto cellX=[&](int i){ return -6.75f+step*static_cast<float>(i); };
 auto cellZ=[&](int j){ return -4.05f+step*static_cast<float>(j); };
 auto blocked=[&](float px,float pz){
  for(int c=0;c<cols.count;c++)
   if(insideShopProp(cols.props[static_cast<std::size_t>(c)],px,pz,kShopVisitRadius)) return true;
  return false;
 };
 std::array<int,nx*nz> prev; prev.fill(-2);
 std::array<int,nx*nz> queue{}; int qh=0,qt=0;
 const int si=std::clamp(static_cast<int>((s.shopVisit.x[slot]+6.75f)/step+0.5f),0,nx-1);
 const int sj=std::clamp(static_cast<int>((s.shopVisit.z[slot]+4.05f)/step+0.5f),0,nz-1);
 prev[static_cast<std::size_t>(sj*nx+si)]=-1; queue[static_cast<std::size_t>(qt++)]=sj*nx+si;
 int goal=-1;
 while(qh<qt && goal<0) {
  const int cur=queue[static_cast<std::size_t>(qh++)];
  const int ci=cur%nx,cj=cur/nx;
  if(std::abs(cellX(ci))<=kShopVisitCounterHalfX && cellZ(cj)<=kShopVisitCounterZ) { goal=cur; break; }
  const int di[4]={1,-1,0,0},dj[4]={0,0,1,-1};
  for(int d=0;d<4;d++) {
   const int ni=ci+di[d],nj=cj+dj[d];
   if(ni<0||ni>=nx||nj<0||nj>=nz) continue;
   const int n=nj*nx+ni;
   if(prev[static_cast<std::size_t>(n)]!=-2) continue;
   if(blocked(cellX(ni),cellZ(nj))) { prev[static_cast<std::size_t>(n)]=-3; continue; }
   prev[static_cast<std::size_t>(n)]=cur; queue[static_cast<std::size_t>(qt++)]=n;
  }
 }
 require(goal>=0,"a walkable route to the counter exists");
 std::array<int,nx*nz> path{}; int plen=0;
 for(int cur=goal;cur>=0;cur=prev[static_cast<std::size_t>(cur)]) path[static_cast<std::size_t>(plen++)]=cur;
 for(int pi=plen-1;pi>=0 && s.shopVisit.active && !s.shopVisit.nearCounter(slot);pi--) {
  const float tx=cellX(path[static_cast<std::size_t>(pi)]%nx),tz=cellZ(path[static_cast<std::size_t>(pi)]/nx);
  for(int t=0;t<60 && s.shopVisit.active && !s.shopVisit.nearCounter(slot);t++) {
   const float dx=tx-s.shopVisit.x[slot],dz=tz-s.shopVisit.z[slot];
   if(dx*dx+dz*dz<0.02f) break;
   auto in=idle(); in[slot].x=std::clamp(dx*4.f,-1.f,1.f); in[slot].z=std::clamp(dz*4.f,-1.f,1.f);
   s.step(in,presence);
  }
 }
}
static void navTo(Session& s,int cursor,unsigned presence=1) {
 for(int t=0;t<20 && s.shopVisit.menuOpen && s.shopVisit.menuCursor!=cursor;t++) {
  auto in=idle(); in[0].z=1.f; s.step(in,presence); s.step(idle(),presence);
 }
}
int main() {
 // 1. Discovered boss: prompt teaches enter/walk/order; first
 //    Confirm steps inside (no fight); walk to counter; menu names
 //    chef and bowl; Look around; order starts the fight inside.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.bossProgress.bosses[static_cast<std::size_t>(BossId::Glassbeak)].discovered=true;
  s.world.walkers[0]={kGlassGardenX,kGlassGardenZ};
  const float streetX=s.world.walkers[0].x,streetZ=s.world.walkers[0].z;
  const std::string prompt=s.bossPromptLines(1);
  require(has(prompt,"The Conservatory") && has(prompt,"walk to the counter"),"prompt names shop and walk-to-counter order");
  require(!has(prompt,"twice"),"prompt no longer teaches press-twice");
  press(s);
  require(s.shopVisit.active && s.shopVisit.isBoss() && s.shopVisit.boss==BossId::Glassbeak,"first Confirm steps inside the boss shop");
  require(!s.regionalActive(),"entering starts no fight");
  require(s.world.walkers[0].x==streetX && s.world.walkers[0].z==streetZ,"street walker untouched while inside");
  require(has(s.ambientText,"Chef Hannah is behind the counter"),"named chef behind the counter after discovery");
  require(s.shopVisit.z[0]>2.f && s.shopVisit.z[0]<kShopVisitDoorZ,"spawn inside the south door");
  walkToCounter(s);
  require(s.shopVisit.nearCounter(0),"walk from door to counter");
  walk(s,0.f,-1.f,120);
  require(s.shopVisit.z[0]>-4.2f,"counter collision keeps the player out of the kitchen");
  press(s);
  require(s.shopVisit.menuOpen && has(s.ambientText,"Order the 1669 Common Shio Classic"),"menu cursor selects the signature bowl");
  require(has(s.ambientText,"Chef Hannah"),"chef greeting at the counter menu");
  navTo(s,1); press(s);
  require(has(s.ambientText,"Seedlings crowd"),"Look around shows the house detail");
  require(!s.regionalActive(),"looking around starts no fight");
  navTo(s,0); press(s);
  require(s.regionalActive() && s.regional->id()==BossId::Glassbeak,"ordering the signature bowl starts the fight");
  require(!s.shopVisit.active,"visit ends as the fight begins");
 }
 // 2. Undiscovered boss (default a): generic unnamed interior, no
 //    chef/shop/bowl names anywhere; walk out leaves undiscovered
 //    and unfought; ordering discovers through the fight starter.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal);
  s.world.walkers[0]={kPressureHouseX,kPressureHouseZ};
  press(s);
  require(s.shopVisit.active && !s.regionalActive(),"undiscovered entry steps inside, no fight");
  require(!has(s.ambientText,"Kettle") && !has(s.ambientText,"Marco") && !has(s.ambientText,"Miso"),"undiscovered interior names no boss, chef, or bowl");
  require(has(s.ambientText,"menu lists one bowl"),"generic one-bowl menu inside");
  walkToCounter(s); press(s);
  require(s.shopVisit.menuOpen && has(s.ambientText,"Order the house bowl"),"generic order item while undiscovered");
  require(!has(s.ambientText,"Kettle") && !has(s.ambientText,"Marco") && !has(s.ambientText,"Miso"),"counter menu keeps C2 while undiscovered");
  auto dg=idle(); dg[0].dodge=true; s.step(dg,1); s.step(idle(),1);
  require(s.shopVisit.active && !s.shopVisit.menuOpen,"Dodge backs from the counter, stays inside");
  walk(s,0.f,1.f,300);
  require(!s.shopVisit.active && !s.regionalActive(),"walking out leaves without fighting");
  require(!s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered,"entry and exit alone do not discover the boss");
  s.step(idle(),1); s.step(idle(),1);
  press(s); walkToCounter(s); press(s); press(s);
  require(s.regionalActive() && s.regional->id()==BossId::KettleWarden,"ordering the house bowl starts the undiscovered fight");
  require(s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered,"ordering discovers the boss");
 }
 // 3. All 18 covered bosses enter their own shop interior; Susano
 //    entry refuses (exception unchanged).
 {
  for(int i=0;i<kBossCount;i++) {
   const auto id=static_cast<BossId>(i);
   if(id==BossId::SusanoChicken) continue;
   HEAP_SESSION(s); exploreIn(s,AreaId::Market);
   s.bossProgress.bosses[static_cast<std::size_t>(id)].discovered=true;
   require(s.enterBossShopVisit(id,0,1),"every covered boss shop can be entered");
   require(s.shopVisit.boss==id && s.shopVisit.discovered,"visit carries the boss and discovery");
   const auto boxes=shopVisitInteriorBoxes(s.shopVisit);
   bool keeper=false,counter=false;
   for(const auto& b:boxes) {
    keeper|=b.kind==ShopInteriorKind::Shopkeeper && b.z<-4.6f;
    counter|=b.kind==ShopInteriorKind::Counter;
   }
   require(keeper && counter,"shop interior geometry with chef behind counter");
   // Spawn clear of every solid prop for a full party.
   HEAP_SESSION(t); exploreIn(t,AreaId::Market,4095);
   require(t.enterBossShopVisit(id,0,4095),"full party enters");
   const auto cols=t.shopVisit.colliders();
   for(unsigned slot=0;slot<12;slot++)
    for(int c=0;c<cols.count;c++)
     require(!insideShopProp(cols.props[static_cast<std::size_t>(c)],t.shopVisit.x[slot],t.shopVisit.z[slot],kShopVisitRadius),
             "12-player spawn clear of shop furniture");
  }
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  require(!s.enterBossShopVisit(BossId::SusanoChicken,0,1),"Susano shop entry refuses (exception unchanged)");
  require(!s.shopVisit.active,"refused Susano entry mutates nothing");
 }
 // 4. Golden rematch enters Kuru Kuru and orders the four-ajitama
 //    bowl; party formation and companions behave inside.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,15);
  for(int b=0;b<14;b++) { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(b)]; r.discovered=true; r.defeated=true; }
  s.world.walkers[0]={-5.f,-2.f};
  press(s,0,15);
  require(s.shopVisit.active && s.shopVisit.boss==BossId::GoldenChicken,"Golden rematch press steps inside Kuru Kuru");
  require(has(s.ambientText,"Kuru Kuru Ramen Counter"),"Golden shop named inside");
  for(unsigned i=0;i<4;i++)
   require(s.shopVisit.z[i]>1.f && s.shopVisit.z[i]<kShopVisitDoorZ,"party spawns in formation inside the door");
  walkToCounter(s,0,15); press(s,0,15);
  require(has(s.ambientText,"Order the The Four-Ajitama Bowl") || has(s.ambientText,"Four-Ajitama"),"menu orders the four-ajitama bowl");
  press(s,0,15);
  require(s.regionalActive() && s.regional->id()==BossId::GoldenChicken,"ordering starts the Golden rematch");
 }
 {
  HEAP_SESSION(s); s.setSoloOptions(true,false); exploreIn(s,AreaId::Canal,1);
  require(s.companions.mask!=0u,"crew active");
  s.world.walkers[0]={kPressureHouseX,kPressureHouseZ};
  press(s);
  require(s.shopVisit.active,"solo+crew entry");
  const unsigned comp=static_cast<unsigned>(std::countr_zero(s.companions.mask));
  require(s.shopVisit.z[comp]>2.f,"companion spawns inside");
  walkToCounter(s);
  for(int t=0;t<120;t++) s.step(idle(),1);
  const float dx=s.shopVisit.x[comp]-s.shopVisit.x[0],dz=s.shopVisit.z[comp]-s.shopVisit.z[0];
  require(dx*dx+dz*dz<9.f,"companion follows to the counter area");
  auto in=idle(); in[comp].interact=true; s.step(in,1); s.step(idle(),1);
  require(s.shopVisit.active && !s.shopVisit.menuOpen && !s.regionalActive(),"companion Confirm never opens the menu or orders");
 }
 // 5. Sparring: Guard+Confirm at a defeated venue steps inside;
 //    ordering at the counter starts the sparring rematch.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  auto& r=s.bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
  r.discovered=true; r.encountered=true; r.bestPhase=1; r.defeated=true;
  s.world.walkers[0]={kPressureHouseX,kPressureHouseZ};
  auto in=idle(); in[0].guard=true; in[0].interact=true; s.step(in,1); s.step(idle(),1);
  require(s.shopVisit.active && !s.regionalActive(),"sparring press steps inside, no instant fight");
  walkToCounter(s); press(s); press(s);
  require(s.regionalActive() && s.regional->id()==BossId::KettleWarden,"ordering starts the sparring rematch");
 }
 // 6. Every covered boss: enter, walk door to counter through its
 //    own differential furniture, order, fight starts.
 for(int i=0;i<kBossCount;i++) {
  const auto id=static_cast<BossId>(i);
  if(id==BossId::SusanoChicken) continue;
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.bossProgress.bosses[static_cast<std::size_t>(id)].discovered=true;
  if(id==BossId::GoldenChicken)
   for(int b=0;b<14;b++) { auto& r=s.bossProgress.bosses[static_cast<std::size_t>(b)]; r.discovered=true; r.defeated=true; }
  require(s.enterBossShopVisit(id,0,1),"enter for walk probe");
  walkToCounter(s);
  if(!s.shopVisit.nearCounter(0)) std::cerr<<"stuck boss "<<i<<" at "<<s.shopVisit.x[0]<<","<<s.shopVisit.z[0]<<"\n";
  require(s.shopVisit.nearCounter(0),"walk door to counter in every shop");
  press(s); press(s);
  require(s.regionalActive() && s.regional->id()==id,"ordering starts every covered boss fight");
 }
 // 7. Living Worcester remaining-items: distinct readable
 // arrangement per venue. Non-colliding furniture positions form a
 // unique layout signature for every boss visit and Miss Ramen;
 // colliding footprints (counter, tables, ticket machine) and the
 // shopkeeper stay exactly shared, stools stay in front of the
 // counter, and no arranged box enters the south exit lane.
 {
  const auto shared=bossShopInterior(BossId::GoldenChicken);
  std::string signatures[20];
  for(int i=0;i<20;i++) {
   ShopInteriorVisit v; v.active=true;
   if(i<kBossCount) { v.kind=ShopVisitKind::BossShop; v.boss=static_cast<BossId>(i); }
   else v.kind=ShopVisitKind::MissRamen;
   const auto boxes=shopVisitInteriorBoxes(v);
   for(std::size_t k=0;k<boxes.size();k++) {
    const auto& b=boxes[k];
    if(b.kind==ShopInteriorKind::Counter || b.kind==ShopInteriorKind::Table ||
       b.kind==ShopInteriorKind::TicketMachine || b.kind==ShopInteriorKind::Shopkeeper)
     require(b.x==shared[k].x && b.z==shared[k].z && b.hx==shared[k].hx && b.hz==shared[k].hz,
      "colliding footprints stay shared in every arrangement");
    if(b.kind==ShopInteriorKind::Stool)
     require(std::fabs(b.x)<=3.2f && b.z>=-4.1f && b.z<=-3.3f,
      "stools stay in front of the counter");
    require(b.z<1.0f || b.kind==ShopInteriorKind::Table,
     "arranged furniture stays out of the south exit lane");
    signatures[i]+=std::to_string(static_cast<int>(b.x*100))+","+
     std::to_string(static_cast<int>(b.y*100))+","+
     std::to_string(static_cast<int>(b.z*100))+";";
   }
  }
  for(int i=0;i<20;i++) for(int j=i+1;j<20;j++)
   require(signatures[i]!=signatures[j],"every venue arrangement layout is distinct");
 }
 std::cout<<"boss_shop_visit: "<<checks<<" checks passed\n";
 return 0;
}
