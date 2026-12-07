// NPC density integration + benchmark scenario: the 25-NPC benchmark
// crowd in the Market, the extended look set, flat normal densities
// (4 outdoors, 0 indoors; the 25-NPC tree's graded 4/3/2/1 table was
// dropped at merge: a visible population cut with no performance
// justification), placement validity, deterministic simulation,
// benchmark determinism, and 4-player movement clearance.
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/npc_benchmark.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool near(float a,float b,float eps=1e-4f) { return std::abs(a-b)<=eps; }
static const std::array<AreaId,8> kOutdoor{{
 AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,
 AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake,
}};
int main() {
 // --- Normal density is flat: 4 outdoors, 0 in the Technocopia interiors ---
 require(kMaxPedestriansPerArea==4,"the normal per-area cap is still 4");
 for(const auto area:kOutdoor) {
  require(pedestrianCountForArea(area)==4,"an outdoor area holds 4 pedestrians");
  const auto c=makePedestrianCrowd(area,1);
  require(c.count==4,"the crowd count matches the cap");
  require(validPedestrianCrowd(c),"a fresh normal crowd is valid");
 }
 require(pedestrianCountForArea(AreaId::TechnocopiaLobby)==0,"no pedestrians in the Technocopia lobby");
 require(pedestrianCountForArea(AreaId::TechnocopiaResearch)==0,"no pedestrians on the research floor");
 // --- Look set: 24 looks, indices 0-7 byte-identical to the original 8 ---
 require(kPedestrianLookCount==24,"the look set holds 24 variants");
 static const std::array<PedestrianLook,8> kOriginalLooks{{
  {0.75f,0.20f,0.15f,1.00f,0.27f,3},
  {0.15f,0.55f,0.55f,0.92f,0.25f,1},
  {0.85f,0.65f,0.15f,1.08f,0.30f,2},
  {0.55f,0.25f,0.55f,0.95f,0.26f,4},
  {0.20f,0.45f,0.25f,1.02f,0.32f,5},
  {0.25f,0.35f,0.60f,0.90f,0.25f,6},
  {0.80f,0.40f,0.15f,1.06f,0.28f,7},
  {0.85f,0.80f,0.70f,0.97f,0.27f,0},
 }};
 for(int i=0;i<8;i++) {
  const auto& a=kPedestrianLooks[static_cast<std::size_t>(i)];
  const auto& b=kOriginalLooks[static_cast<std::size_t>(i)];
  require(near(a.r,b.r) && near(a.g,b.g) && near(a.b,b.b) && near(a.height,b.height)
   && near(a.width,b.width) && a.accessory==b.accessory,"looks 0-7 are byte-identical to the original set");
 }
 for(int i=0;i<kPedestrianLookCount;i++) {
  require(validPedestrianLook(kPedestrianLooks[static_cast<std::size_t>(i)]),"every look is valid");
  for(int j=0;j<i;j++) {
   const auto& a=kPedestrianLooks[static_cast<std::size_t>(i)];
   const auto& b=kPedestrianLooks[static_cast<std::size_t>(j)];
   require(!(a.r==b.r && a.g==b.g && a.b==b.b),"no two looks share a coat colour");
   require(!(a.r==b.r && a.g==b.g && a.b==b.b && a.accessory==b.accessory),"no two looks share coat and accessory");
  }
 }
 // --- Roster presence at the benchmark hour ---
 {
  std::array<NpcId,kNpcCount> roster{};
  require(benchmarkRosterIds(AreaId::Market,kBenchmarkHour,roster)==5,"all five Market roster NPCs are present at hour 11");
  bool sawGeno=false;
  for(int i=0;i<5;i++) if(roster[static_cast<std::size_t>(i)]==NpcId::Geno) sawGeno=true;
  require(sawGeno,"Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen) is present at hour 11");
  require(benchmarkRosterIds(AreaId::Market,7,roster)==2,"Abernathy and Geno are present in the Market at hour 7 (PLAY-SOLO-1 Phase 2)");
 }
 // --- Benchmark allocation: 25 NPCs, 20 ambient + 5 roster ---
 {
  const auto b=makeBenchmarkCrowd(AreaId::Market,1);
  require(b.count==kBenchmarkTotalNpcs,"the benchmark crowd holds 25 NPCs");
  require(b.ambient.count==kBenchmarkAmbientCount,"the benchmark crowd holds 20 ambient pedestrians");
  require(benchmarkTotalNpcs(b)==25,"benchmarkTotalNpcs is 25");
  require(benchmarkVisibleNpcs(b)==25,"all 25 benchmark NPCs are inside the drawn-scene bounds");
  require(validateBenchmarkPlacement(b),"the benchmark placement is valid");
  require(benchmarkLaneClear(b),"the four traversal lanes are clear");
  int walking=0,stationary=0;
  for(int i=0;i<b.ambient.count;i++) {
   if(b.npcs[static_cast<std::size_t>(i)].walking) walking++;
   else stationary++;
  }
  require(walking==kBenchmarkWalkingCount,"14 benchmark pedestrians walk");
  require(stationary==kBenchmarkAmbientCount-kBenchmarkWalkingCount,"6 benchmark pedestrians stand still");
 }
 // --- Placement validity, every day: clear, separated, gates and lanes open ---
 for(int day=1;day<=7;day++) {
  const auto b=makeBenchmarkCrowd(AreaId::Market,day);
  require(validateBenchmarkPlacement(b),"the benchmark placement is valid on every day");
  require(b.minSeparation>=0.45f,"no two benchmark pedestrians are closer than the 0.45 fallback");
  require(std::abs(b.minSeparation-benchmarkMinAmbientSeparation(b))<1e-4f,"the stored minimum separation matches a recomputation");
  const auto& def=kAreas[static_cast<std::size_t>(AreaId::Market)];
  for(int i=0;i<b.ambient.count;i++) {
   const auto& p=b.ambient.pedestrians[static_cast<std::size_t>(i)];
   require(pedestrianClear(AreaId::Market,p.x,p.z),"every benchmark pedestrian position is clear");
   require(std::abs(p.z)>=1.2f,"no benchmark pedestrian enters the central lane");
   require(std::sqrt(p.x*p.x+p.z*p.z)>=1.5f,"no benchmark pedestrian enters the central circle");
   const float dwx=p.x-def.westGateX,dwz=p.z;
   require(dwx*dwx+dwz*dwz>=1.69f,"no benchmark pedestrian blocks the west gate");
   const float dex=p.x-def.eastGateX,dez=p.z;
   require(dex*dex+dez*dez>=1.69f,"no benchmark pedestrian blocks the east gate");
   for(const auto& k:kPedestrianKeepOuts) {
    if(k.area!=AreaId::Market) continue;
    const float dx=p.x-k.x,dz=p.z-k.z;
    require(dx*dx+dz*dz>=4.f,"no benchmark pedestrian enters a trigger or talk spot");
   }
   for(int j=i+1;j<b.ambient.count;j++) {
    const auto& q=b.ambient.pedestrians[static_cast<std::size_t>(j)];
    const float dx=p.x-q.x,dz=p.z-q.z;
    require(dx*dx+dz*dz>=0.45f*0.45f,"no two benchmark pedestrians overlap");
   }
  }
  require(benchmarkLaneClear(b),"the four traversal lanes are clear on every day");
 }
 // --- Distinctness: looks, facings, phases, distances ---
 {
  const auto b=makeBenchmarkCrowd(AreaId::Market,1);
  bool facingSeen[8]{};
  int distinctFacings=0;
  bool phaseSeen[60]{};
  int distinctPhases=0;
  float minX=1e9f,maxX=-1e9f;
  bool bandSeen[6]{};
  int distinctDistances=0;
  bool distanceSeen[40]{};
  for(int i=0;i<b.ambient.count;i++) {
   const auto& e=b.npcs[static_cast<std::size_t>(i)];
   const int fi=static_cast<int>(std::round(e.facing/(1.5707963f/2.f)))%8;
   if(!facingSeen[fi]) { facingSeen[fi]=true; distinctFacings++; }
   if(!phaseSeen[e.phase]) { phaseSeen[e.phase]=true; distinctPhases++; }
   minX=std::min(minX,e.x); maxX=std::max(maxX,e.x);
   const int band=e.z<-2.8f?0:(e.z<-2.f?1:(e.z<-1.2f?2:(e.z<2.f?3:(e.z<2.8f?4:5))));
   bandSeen[band]=true;
   const int di=static_cast<int>(std::sqrt(e.x*e.x+e.z*e.z)*2.f);
   if(di>=0 && di<40 && !distanceSeen[di]) { distanceSeen[di]=true; distinctDistances++; }
  }
  require(distinctFacings>=4,"the benchmark crowd uses at least four facings");
  require(distinctPhases>=3,"the benchmark crowd uses at least three animation phases");
  require(maxX-minX>=8.f,"the benchmark crowd spans at least 8 units east-west");
  int bands=0;
  for(bool seen:bandSeen) if(seen) bands++;
  require(bands>=3,"the benchmark crowd occupies at least three z bands");
  require(distinctDistances>=5,"the benchmark crowd stands at at least five distinct distances");
 }
 // --- Deterministic simulation: same seed, same crowd, same trajectory ---
 {
  auto a=makeBenchmarkCrowd(AreaId::Market,1);
  auto b=makeBenchmarkCrowd(AreaId::Market,1);
  for(int t=0;t<600;t++) {
   stepBenchmarkCrowd(a);
   stepBenchmarkCrowd(b);
   for(int i=0;i<a.ambient.count;i++) {
    require(a.ambient.pedestrians[static_cast<std::size_t>(i)].x==b.ambient.pedestrians[static_cast<std::size_t>(i)].x
     && a.ambient.pedestrians[static_cast<std::size_t>(i)].z==b.ambient.pedestrians[static_cast<std::size_t>(i)].z,
     "the same seed steps identically, tick for tick");
   }
  }
  bool anyMoved=false;
  for(int i=0;i<kBenchmarkWalkingCount;i++) {
   const auto& p=a.ambient.pedestrians[static_cast<std::size_t>(i)];
   require(validPedestrian(p),"a walking pedestrian stays valid after 600 ticks");
   require(pedestrianClear(AreaId::Market,p.x,p.z),"a walking pedestrian stays clear after 600 ticks");
   require(std::abs(p.z)>=1.2f,"a walking pedestrian never enters the lane after 600 ticks");
  }
  {
   const auto ref=makeBenchmarkCrowd(AreaId::Market,1);
   for(int i=0;i<kBenchmarkWalkingCount;i++) {
    if(a.ambient.pedestrians[static_cast<std::size_t>(i)].x!=ref.ambient.pedestrians[static_cast<std::size_t>(i)].x
     || a.ambient.pedestrians[static_cast<std::size_t>(i)].z!=ref.ambient.pedestrians[static_cast<std::size_t>(i)].z) anyMoved=true;
   }
  }
  require(anyMoved,"the walking pedestrians actually move over 600 ticks");
  for(int i=kBenchmarkWalkingCount;i<a.ambient.count;i++) {
   const auto& p=a.ambient.pedestrians[static_cast<std::size_t>(i)];
   const auto refCrowd=makeBenchmarkCrowd(AreaId::Market,1);
   const auto& ref=refCrowd.ambient.pedestrians[static_cast<std::size_t>(i)];
   require(p.x==ref.x && p.z==ref.z,"a stationary pedestrian stays put over 600 ticks");
  }
  const auto other=makeBenchmarkCrowd(AreaId::Market,2);
  bool dayDiffers=false;
  for(int i=0;i<other.ambient.count;i++) {
   if(other.ambient.pedestrians[static_cast<std::size_t>(i)].x!=a.ambient.pedestrians[static_cast<std::size_t>(i)].x
    || other.ambient.pedestrians[static_cast<std::size_t>(i)].z!=a.ambient.pedestrians[static_cast<std::size_t>(i)].z) dayDiffers=true;
  }
  require(dayDiffers,"a different day builds a different benchmark crowd");
 }
 // --- 4-player movement clearance, explicit: four lanes, west gate to east gate ---
 {
  const auto b=makeBenchmarkCrowd(AreaId::Market,3);
  static constexpr std::array<float,4> kLanes{{-0.6f,-0.2f,0.2f,0.6f}};
  for(const float lane:kLanes) {
   for(float x=-6.f;x<=6.001f;x+=0.25f) {
    for(int i=0;i<b.ambient.count;i++) {
     const auto& p=b.ambient.pedestrians[static_cast<std::size_t>(i)];
     const float dx=x-p.x,dz=lane-p.z;
     require(dx*dx+dz*dz>=kBenchmarkLaneClearance*kBenchmarkLaneClearance,"a player on a traversal lane stays clear of every ambient pedestrian");
    }
   }
  }
  // Roster NPCs are authored talk spots, not lane blockers: Silas
  // stands at (5, 0) in the lane by authorship and players walk up
  // to him, so the lane test above covers the ambient crowd only.
  require(npcDef(NpcId::RecipeBroker).x==5.f && npcDef(NpcId::RecipeBroker).z==0.f,"Silas stands at (5, 0) by authorship");
 }
 // --- Models: every benchmark NPC renders as a valid figure ---
 {
  const auto b=makeBenchmarkCrowd(AreaId::Market,1);
  const Model all=buildBenchmarkAmbientModel(b,10);
  long parts=0;
  for(int i=0;i<b.ambient.count;i++) {
   const auto& e=b.npcs[static_cast<std::size_t>(i)];
   const Model one=buildPedestrianModel(b.ambient.pedestrians[static_cast<std::size_t>(i)],
    b.ambient.looks[static_cast<std::size_t>(i)],10+e.phase,e.facing);
   require(one.parts.size()>=4,"one benchmark pedestrian is at least a body, a head, and two feet");
   for(const auto& part:one.parts) require(validMesh(part.mesh),"one benchmark pedestrian figure is valid meshes");
   parts+=static_cast<long>(one.parts.size());
  }
  require(all.parts.size()==static_cast<std::size_t>(parts),"the merged ambient model holds every pedestrian's parts");
  std::array<NpcId,kNpcCount> roster{};
  const int rosterCount=benchmarkRosterIds(AreaId::Market,kBenchmarkHour,roster);
  for(int i=0;i<rosterCount;i++) {
   const auto id=roster[static_cast<std::size_t>(i)];
   const auto& def=npcDef(id);
   const Model one=buildNpcModel(def.x,def.z,npcLook(id),10);
   require(one.parts.size()>=4,"one roster NPC is a full figure");
   for(const auto& part:one.parts) require(validMesh(part.mesh),"one roster NPC figure is valid meshes");
  }
 }
 // --- Harness: A (baseline) vs B (25 unoptimized), C marked for integration ---
 {
  const NpcBenchmarkConfig configA{AreaId::Market,1,kBenchmarkHour,60,false,BenchmarkPath::Naive};
  const NpcBenchmarkConfig configB{AreaId::Market,1,kBenchmarkHour,60,true,BenchmarkPath::Naive};
  const auto a1=runNpcBenchmark(configA);
  const auto a2=runNpcBenchmark(configA);
  const auto b1=runNpcBenchmark(configB);
  const auto b2=runNpcBenchmark(configB);
  require(a1.available && b1.available,"configurations A and B are measurable in this copy");
  require(a1.visibleNpcs==9,"configuration A shows 4 ambient plus 5 roster NPCs");
  require(a1.renderedNpcs==9,"configuration A renders 9 NPCs");
  require(a1.ambientCount==4 && a1.rosterCount==5,"configuration A counts 4 ambient and 5 roster");
  require(a1.drawCallsPerFrame==6,"configuration A uses 1 crowd draw call plus 5 roster draw calls");
  require(a1.modelBuildsPerFrame==9,"configuration A builds 9 models per frame");
  require(a1.pedestrianStepsPerFrame==4,"configuration A steps 4 pedestrians per tick");
  require(b1.visibleNpcs==25,"configuration B shows 25 NPCs");
  require(b1.renderedNpcs==25,"configuration B renders 25 NPCs");
  require(b1.ambientCount==20 && b1.rosterCount==5,"configuration B counts 20 ambient and 5 roster");
  require(b1.drawCallsPerFrame==6,"configuration B still uses 1 crowd draw call plus 5 roster draw calls");
  require(b1.modelBuildsPerFrame==25,"configuration B builds 25 models per frame");
  require(b1.pedestrianStepsPerFrame==20,"configuration B steps 20 pedestrians per tick");
  require(b1.meshConstructionsPerFrame>a1.meshConstructionsPerFrame,"25 NPCs build more meshes per frame than 4");
  require(b1.simOpsPerFrame>a1.simOpsPerFrame,"25 NPCs cost more sim ops per frame than the baseline");
  require(b1.meshConstructionsTotal==b1.meshConstructionsPerFrame*b1.frames,"configuration B totals are per-frame times frames");
  require(a1.meshConstructionsTotal==a1.meshConstructionsPerFrame*a1.frames,"configuration A totals are per-frame times frames");
  // Benchmark determinism: same seed, same harness numbers.
  require(a1.visibleNpcs==a2.visibleNpcs && a1.renderedNpcs==a2.renderedNpcs
   && a1.drawCallsPerFrame==a2.drawCallsPerFrame && a1.meshConstructionsPerFrame==a2.meshConstructionsPerFrame
   && a1.meshConstructionsTotal==a2.meshConstructionsTotal && a1.modelBuildsPerFrame==a2.modelBuildsPerFrame
   && a1.pedestrianStepsPerFrame==a2.pedestrianStepsPerFrame && a1.simOpsPerFrame==a2.simOpsPerFrame,
   "configuration A is deterministic across runs");
  require(b1.visibleNpcs==b2.visibleNpcs && b1.renderedNpcs==b2.renderedNpcs
   && b1.drawCallsPerFrame==b2.drawCallsPerFrame && b1.meshConstructionsPerFrame==b2.meshConstructionsPerFrame
   && b1.meshConstructionsTotal==b2.meshConstructionsTotal && b1.modelBuildsPerFrame==b2.modelBuildsPerFrame
   && b1.pedestrianStepsPerFrame==b2.pedestrianStepsPerFrame && b1.simOpsPerFrame==b2.simOpsPerFrame,
   "configuration B is deterministic across runs");
  std::cout<<"harness A: visible="<<a1.visibleNpcs<<" rendered="<<a1.renderedNpcs
   <<" drawCalls="<<a1.drawCallsPerFrame<<" meshPerFrame="<<a1.meshConstructionsPerFrame
   <<" buildsPerFrame="<<a1.modelBuildsPerFrame<<" stepsPerFrame="<<a1.pedestrianStepsPerFrame
   <<" simOpsPerFrame="<<a1.simOpsPerFrame<<"\n";
  std::cout<<"harness B: visible="<<b1.visibleNpcs<<" rendered="<<b1.renderedNpcs
   <<" drawCalls="<<b1.drawCallsPerFrame<<" meshPerFrame="<<b1.meshConstructionsPerFrame
   <<" buildsPerFrame="<<b1.modelBuildsPerFrame<<" stepsPerFrame="<<b1.pedestrianStepsPerFrame
   <<" simOpsPerFrame="<<b1.simOpsPerFrame<<"\n";
  // Configuration C: no optimized backend in this copy.
  const NpcBenchmarkConfig configC{AreaId::Market,1,kBenchmarkHour,60,true,BenchmarkPath::Optimized};
  const auto c1=runNpcBenchmark(configC);
  require(!c1.available,"configuration C is not measurable until an optimized backend is registered");
  require(c1.unavailableReason!=nullptr && *c1.unavailableReason,"configuration C names why it is unavailable");
  // The hook works: a stub backend makes C measurable, clearing it restores the marker.
  setBenchmarkOptimizedBackend([](const NpcBenchmarkConfig& cfg) {
   NpcBenchmarkResult r;
   r.available=true;
   r.frames=cfg.frames;
   r.visibleNpcs=25;
   r.renderedNpcs=25;
   r.drawCallsPerFrame=2;
   r.meshConstructionsPerFrame=7;
   r.meshConstructionsTotal=7*cfg.frames;
   r.modelBuildsPerFrame=2;
   r.pedestrianStepsPerFrame=20;
   r.simOpsPerFrame=29;
   r.ambientCount=20;
   r.rosterCount=5;
   return r;
  });
  const auto c2=runNpcBenchmark(configC);
  require(c2.available && c2.visibleNpcs==25 && c2.meshConstructionsPerFrame==7,"a registered backend makes configuration C measurable");
  clearBenchmarkOptimizedBackend();
  const auto c3=runNpcBenchmark(configC);
  require(!c3.available,"clearing the backend marks configuration C unavailable again");
 }
 std::cout<<"npc_density checks="<<checks<<" PASS\n"; return 0;
}
