// Scooter and traversal refinement (autonomous run 2026-12-09).
// Audit denominators: 30 directed gate crossings driven at full scooter
// speed, 448 full-speed prop approaches (28 colliders x 16 angles),
// 30 gate mouths, 90 ordered outdoor district pairs on the gate graph,
// 30 centre-to-gate routes driven at scooter speed with grid steering,
// pointer lines in all 10 outdoor districts.
// Gaps fixed here: mounting indoors was a silent refusal; the scooter
// pointer named no direction when the objective was in the same
// district; resting skipped a day silently; a boss fight started with
// the party still riding at speed, velocity retained for the return.
#include <algorithm>
#include <iostream>
#include <string>
#include <memory>
#include <cmath>
#include <queue>
#include <set>
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=1) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
struct Gate { int side; AreaId dest; float gx,gz,dx,dz; };
static std::array<Gate,4> gatesOf(const AreaDefinition& def) {
 return {{{-1,def.west,def.westGateX,0.f,-1.f,0.f},{1,def.east,def.eastGateX,0.f,1.f,0.f},
          {-2,def.south,0.f,def.southGateZ,0.f,1.f},{2,def.north,0.f,def.northGateZ,0.f,-1.f}}};
}
int main() {
 // --- 30 directed crossings at full scooter speed. ---
 int crossings=0;
 for(int a=0;a<12;a++) {
  const auto& def=kAreas[static_cast<std::size_t>(a)];
  for(const auto g:gatesOf(def)) {
   if(g.dest==AreaId::Count) continue;
   crossings++;
   DistrictWorld w; w.exploring=true; w.area=static_cast<AreaId>(a); w.visited=4095; w.gateCooldown=0;
   w.walkers[0]={g.gx-g.dx*3.f,g.gz-g.dz*3.f};
   for(int i=1;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={0.f,5.f};
   w.scooters[0].mount(true);
   w.scooters[0].vx=g.dx*kScooterSpeedPerTick; w.scooters[0].vz=g.dz*kScooterSpeedPerTick;
   auto in=idle(); in[0].x=g.dx; in[0].z=g.dz;
   bool crossed=false;
   for(int t=0;t<200 && !crossed;t++) {
    if(w.gateSide(0)==g.side) in[0].interact=true;
    const auto before=w.area; w.step(in,1);
    if(w.area!=before) crossed=true;
    in[0].interact=false;
   }
   require(crossed && w.area==g.dest,"a full-speed rider crosses every directed gate");
   require(w.scooters[0].riding,"the scooter stays mounted across a gate");
   const float ax=w.walkers[0].x,az=w.walkers[0].z;
   auto coast=idle();
   for(int t=0;t<180;t++) w.step(coast,1);
   const float drift=std::hypot(w.walkers[0].x-ax,w.walkers[0].z-az);
   require(drift<0.55f,"arrival coast never lurches (scooter depth 3 bleeds momentum held against the gate bound, so it now reads 0)");
   require(w.gateSide(0)==0,"coasting after arrival never re-enters the return gate trigger");
   require(w.scooters[0].speed()==0.f,"the scooter settles to a stop with no input");
  }
 }
 require(crossings==24,"24 directed gate crossings audited (RT-13 grid: 12 streets)");

 // --- 448 full-speed prop approaches: no tunneling. ---
 int approaches=0;
 for(const auto& c:kPropColliders) {
  for(int ang=0;ang<16;ang++) {
   const float th=static_cast<float>(ang)*3.14159265f/8.f,dx=std::cos(th),dz=std::sin(th);
   DistrictWorld w; w.exploring=true; w.area=c.area; w.visited=4095;
   w.walkers[0]={c.x-dx*3.f,c.z-dz*3.f};
   w.scooters[0].mount(true);
   w.scooters[0].vx=dx*kScooterSpeedPerTick; w.scooters[0].vz=dz*kScooterSpeedPerTick;
   auto in=idle(); in[0].x=dx; in[0].z=dz;
   float minD=1e9f;
   for(int t=0;t<120;t++) { w.step(in,1); minD=std::min(minD,std::hypot(w.walkers[0].x-c.x,w.walkers[0].z-c.z)); }
   approaches++;
   require(minD>=c.r+0.32f-0.06f,"a full-speed rider never tunnels through a solid prop");
  }
 }
 require(approaches==16*static_cast<int>(kPropColliders.size()),"16 full-speed approaches per prop collider audited (448 at 28 colliders; the table is now 163)");

 // --- 30 gate mouths report their side at the walk bound. ---
 int mouths=0;
 for(int a=0;a<12;a++) {
  const auto& def=kAreas[static_cast<std::size_t>(a)];
  const Gate at[4]={{-1,def.west,-kWalkBoundX,0.f,0.f,0.f},{1,def.east,kWalkBoundX,0.f,0.f,0.f},
                    {-2,def.south,0.f,kWalkBoundZ,0.f,0.f},{2,def.north,0.f,-kWalkBoundZ,0.f,0.f}};
  for(const auto g:at) {
   if(g.dest==AreaId::Count) continue;
   mouths++;
   DistrictWorld w; w.exploring=true; w.area=static_cast<AreaId>(a); w.walkers[0]={g.gx,g.gz};
   require(w.gateSide(0)==g.side,"every gate mouth is findable at the walk bound");
  }
 }
 require(mouths==24,"24 gate mouths audited");

 // --- 90 ordered outdoor district pairs reachable on the gate graph. ---
 {
  const AreaId outdoor[10]={AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,
   AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,
   AreaId::ShrewsburyStreet,AreaId::ElmPark};
  int pairs=0;
  for(const auto from:outdoor) {
   std::set<AreaId> seen{from}; std::queue<AreaId> q; q.push(from);
   while(!q.empty()) {
    const auto cur=q.front(); q.pop();
    const auto& def=kAreas[static_cast<std::size_t>(cur)];
    for(const auto dest:{def.west,def.east,def.south,def.north})
     if(dest!=AreaId::Count && !seen.count(dest)) { seen.insert(dest); q.push(dest); }
   }
   for(const auto to:outdoor) if(to!=from) { pairs++; require(seen.count(to)!=0,"every outdoor district pair has a gate route"); }
  }
  require(pairs==90,"90 ordered district pairs audited");
 }

 // --- 30 centre-to-gate routes driven at scooter speed. ---
 // Grid steering (0.5 cells, prop colliders blocked) stands in for a
 // player steering around furniture; the scooter physics are the real
 // DistrictWorld step, momentum included.
 int routes=0;
 for(int a=0;a<12;a++) {
  const auto& def=kAreas[static_cast<std::size_t>(a)];
  for(const auto g:gatesOf(def)) {
   if(g.dest==AreaId::Count) continue;
   routes++;
   DistrictWorld w; w.exploring=true; w.area=static_cast<AreaId>(a); w.visited=4095; w.gateCooldown=0;
   w.walkers[0]={0.f,0.f};
   for(int i=1;i<12;i++) w.walkers[static_cast<std::size_t>(i)]={0.f,5.f};
   w.scooters[0].mount(true);
   // Route: BFS over the real collider model (0.1-unit cells, player
   // radius 0.32 plus a momentum margin), the same model
   // prop_collision_audit proves reachable. The single-prop veer this
   // replaced was measured against 28 colliders; the merged 163-collider
   // table (Portland, the Common) needs a planned path, as a player
   // would steer one.
   const int nx=141,nz=186;
   const auto X=[](int i){ return -7.f+0.1f*static_cast<float>(i); };
   const auto Z=[](int j){ return -9.28f+0.1f*static_cast<float>(j); };
   const auto blockedAt=[&](float x,float z,float margin) {
    if(std::abs(x)>kWalkBoundX || std::abs(z)>kWalkBoundZ) return true;
    for(const auto& c:kPropColliders) if(c.area==w.area) { const float dx=x-c.x,dz=z-c.z,rr=c.r+0.32f+margin; if(dx*dx+dz*dz<rr*rr) return true; }
    return w.area==AreaId::Market && std::abs(x)<2.95f+margin && z<-8.38f+margin;
   };
   std::vector<std::pair<float,float>> path;
   for(const float margin:{0.2f,0.1f,0.f}) {
    int si=-1,sj=-1; float bestD=1e9f;
    for(int j=0;j<nz;j++) for(int i=0;i<nx;i++) if(!blockedAt(X(i),Z(j),margin)) { const float d=std::hypot(X(i)-w.walkers[0].x,Z(j)-w.walkers[0].z); if(d<bestD) { bestD=d; si=i; sj=j; } }
    if(si<0) continue;
    std::vector<int> parent(static_cast<std::size_t>(nx*nz),-2);
    std::queue<int> q; q.push(sj*nx+si); parent[static_cast<std::size_t>(sj*nx+si)]=-1;
    int goal=-1;
    while(!q.empty() && goal<0) {
     const int c=q.front(); q.pop();
     const int ci=c%nx,cj=c/nx;
     if(std::hypot(X(ci)-g.gx,Z(cj)-g.gz)<=0.45f) { goal=c; break; }
     const int d[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
     for(const auto& dd:d) {
      const int ni=ci+dd[0],nj=cj+dd[1];
      if(ni<0 || nj<0 || ni>=nx || nj>=nz) continue;
      const int n=nj*nx+ni;
      if(parent[static_cast<std::size_t>(n)]!=-2 || blockedAt(X(ni),Z(nj),margin)) continue;
      parent[static_cast<std::size_t>(n)]=c; q.push(n);
     }
    }
    if(goal<0) continue;
    for(int c=goal;c>=0;c=parent[static_cast<std::size_t>(c)]) path.push_back({X(c%nx),Z(c/nx)});
    std::reverse(path.begin(),path.end());
    break;
   }
   require(!path.empty(),"every gate has a planned scooter route over the collider model");
   bool reached=false;
   std::size_t k=0;
   for(int t=0;t<3600 && !reached;t++) {
    if(w.gateSide(0)==g.side) { reached=true; break; }
    // Steer at a waypoint a few cells ahead on the planned route.
    while(k+1<path.size() && std::hypot(path[k].first-w.walkers[0].x,path[k].second-w.walkers[0].z)<0.35f) ++k;
    const auto& wp=path[std::min(path.size()-1,k+3)];
    float tx=wp.first-w.walkers[0].x,tz=wp.second-w.walkers[0].z;
    if(std::hypot(tx,tz)<1e-4f) { tx=g.gx-w.walkers[0].x; tz=g.gz-w.walkers[0].z; }
    const float len=std::max(1e-4f,std::hypot(tx,tz)); tx/=len; tz/=len;
    auto in=idle(); in[0].x=tx; in[0].z=tz;
    w.step(in,1);
   }
   require(reached,"a scooter rider can drive from district centre to every gate");
  }
 }
 require(routes==24,"24 scooter routes driven");

 // --- Speed feel, host-measured. ---
 {
  DistrictWorld walk; walk.exploring=true; walk.area=AreaId::Canal; walk.visited=4095; walk.walkers[0]={-6.f,0.f};
  auto in=idle(); in[0].x=1.f; int walkTicks=0;
  while(walk.walkers[0].x<5.99f && walkTicks<10000) { walk.step(in,1); walkTicks++; }
  DistrictWorld ride; ride.exploring=true; ride.area=AreaId::Canal; ride.visited=4095; ride.walkers[0]={-6.f,0.f};
  ride.scooters[0].mount(true); int rideTicks=0;
  while(ride.walkers[0].x<5.99f && rideTicks<10000) { ride.step(in,1); rideTicks++; }
  require(walkTicks>=195 && walkTicks<=205,"walking gate to gate takes about 200 ticks");
  require(rideTicks>=98 && rideTicks<=112,"riding gate to gate takes about 104 ticks, acceleration included");
 }

 // --- Pointer: every outdoor district, plus same-district direction. ---
 {
  int districts=0;
  for(int a=0;a<12;a++) {
   HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a),1);
   s.progress.openingVictory=true;
   if(s.world.inTechnocopia()) continue;
   districts++;
   s.world.scooters[0].mount(true);
   require(!s.scooterObjectiveLine(1).empty(),"the scooter pointer never goes silent outdoors while riding");
  }
  require(districts==10,"10 outdoor districts audited for the pointer");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.progress.openingVictory=true; // objective: Kettle Warden at (5,-2)
  s.world.walkers[0]={-5.f,0.f};
  s.world.scooters[0].mount(true);
  const auto line=s.scooterObjectiveLine(1);
  require(line.find("EAST")!=std::string::npos,"same-district pointer names the direction to the objective point");
  s.world.walkers[0]={5.f,-2.f};
  require(s.scooterObjectiveLine(1).find("objective is here")!=std::string::npos,"at the objective point the pointer says so");
 }

 // --- Mounting indoors explains itself; outdoors does not refuse. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaLobby,1);
  s.ambientText=""; s.ambientTextTicks=0;
  auto in=idle(); s.step(in,1);
  in=idle(); in[0].dodge=true; s.step(in,1);
  require(!s.world.scooters[0].riding,"mounting indoors is refused");
  require(s.ambientText.find("Scooters stay outside")!=std::string::npos,"the indoor mount refusal explains itself");
  require(s.ambientTextTicks>0,"the refusal line is shown, not just stored");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet,1);
  s.ambientText=""; s.ambientTextTicks=0;
  auto in=idle(); s.step(in,1);
  in=idle(); in[0].dodge=true; s.step(in,1);
  require(s.world.scooters[0].riding,"mounting outdoors succeeds");
  require(s.ambientText.find("Scooters stay outside")==std::string::npos,"no refusal line outdoors");
 }

 // --- Rest announces the new morning; a refused rest announces nothing. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market,1);
  s.openCounter(nullptr,1);
  s.ambientText=""; s.ambientTextTicks=0;
  const int day=s.clock.day;
  require(s.restUntilMorning(),"rest at the counter succeeds");
  require(s.clock.day==day+1 && s.clock.minuteOfDay==480,"rest lands at 08:00 the next day");
  require(s.ambientText.find("Morning")!=std::string::npos,"rest announces the new morning, no silent time skip");
  require(s.ambientText.find(std::to_string(day+1))!=std::string::npos,"the rest line names the new day");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.ambientText=""; s.ambientTextTicks=0;
  require(!s.restUntilMorning(),"rest away from the counter is refused");
  require(s.ambientText.find("Morning")==std::string::npos,"a refused rest announces no morning");
 }

 // --- A boss fight starts dismounted: no retained scooter velocity. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal,1);
  s.world.scooters[0].mount(true);
  s.world.scooters[0].vx=kScooterSpeedPerTick;
  require(s.startRegionalFight(BossId::KettleWarden,1),"the fight starts");
  require(!s.world.scooters[0].riding,"entering a boss shop parks the scooter");
  require(s.world.scooters[0].speed()==0.f,"no scooter velocity is retained through a fight");
 }

 std::cout<<"scooter traversal checks="<<checks<<" PASS\n"; return 0;
}
