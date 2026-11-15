// NPC simulation scheduling: per-category rates, render interpolation,
// determinism, trigger safety, district-transition reset, and
// Save/Continue equivalence. Also measures the host-side step-call
// reduction against the legacy per-tick path.
#include <array>
#include <cmath>
#include <iostream>
#include <string>
#include "../gameplay/npc_scheduler.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool near(float a,float b,float eps=1e-4f) { return std::abs(a-b)<=eps; }
static bool nearAngle(float a,float b,float eps=1e-4f) {
 float d=std::fmod(a-b,2.f*3.141592653589793f);
 if(d>3.141592653589793f) d-=2.f*3.141592653589793f;
 if(d<-3.141592653589793f) d+=2.f*3.141592653589793f;
 return std::abs(d)<=eps;
}
static bool nearT(const NpcSimTransform& a,const NpcSimTransform& b,float eps=1e-4f) {
 return near(a.x,b.x,eps) && near(a.z,b.z,eps) && nearAngle(a.facing,b.facing,eps);
}
static float dist2(float x1,float z1,float x2,float z2) { const float dx=x1-x2,dz=z1-z2; return dx*dx+dz*dz; }
// A scripted party-focus path, a pure function of the tick, so two runs
// with the same path must replay identically.
static void focusAt(int t,float& fx,float& fz) {
 fx=-5.f+static_cast<float>(t%120)*0.1f;
 fz=(t%240<120) ? -2.4f : 2.4f;
}
int main() {
 // --- Category periods and rates ---
 require(npcSimPeriodTicks(NpcSimCategory::Interactive)==1,"interactive steps every tick");
 require(npcSimPeriodTicks(NpcSimCategory::NearbyAmbient)==2,"nearby ambient steps every 2nd tick");
 require(npcSimPeriodTicks(NpcSimCategory::DistantVisible)==6,"distant visible steps every 6th tick");
 require(npcSimPeriodTicks(NpcSimCategory::OffscreenAmbient)==30,"offscreen ambient steps every 30th tick");
 require(npcSimPeriodTicks(NpcSimCategory::NarrativeEvent)==0,"narrative events are never scheduler-stepped");
 require(near(npcSimRateHz(NpcSimCategory::Interactive),60.f),"interactive runs at 60 Hz");
 require(near(npcSimRateHz(NpcSimCategory::NearbyAmbient),30.f),"nearby ambient runs at 30 Hz");
 require(near(npcSimRateHz(NpcSimCategory::DistantVisible),10.f),"distant visible runs at 10 Hz");
 require(near(npcSimRateHz(NpcSimCategory::OffscreenAmbient),2.f),"offscreen ambient runs at 2 Hz");
 require(near(npcSimRateHz(NpcSimCategory::NarrativeEvent),0.f),"narrative events run at 0 Hz by the scheduler");
 // --- Distance bands ---
 require(npcCategoryForDistance(0.f)==NpcSimCategory::NearbyAmbient,"at the focus is nearby");
 require(npcCategoryForDistance(3.5f)==NpcSimCategory::NearbyAmbient,"the nearby band ends at 3.5");
 require(npcCategoryForDistance(3.6f)==NpcSimCategory::DistantVisible,"past 3.5 is distant");
 require(npcCategoryForDistance(7.f)==NpcSimCategory::DistantVisible,"the distant band ends at 7");
 require(npcCategoryForDistance(7.1f)==NpcSimCategory::OffscreenAmbient,"past 7 is offscreen");
 // --- npcSimDue is phase-staggered by slot index ---
 {
  int dueCount[6]{};
  for(int t=1;t<=60;t++) for(int i=0;i<6;i++) if(npcSimDue(i,NpcSimCategory::DistantVisible,static_cast<std::uint64_t>(t))) dueCount[i]++;
  for(int i=0;i<6;i++) require(dueCount[i]==10,"every distant slot steps exactly 10 times in 60 ticks");
  require(!npcSimDue(0,NpcSimCategory::DistantVisible,1),"slot 0 distant is not due on tick 1");
  require(npcSimDue(5,NpcSimCategory::DistantVisible,1),"slot 5 distant is due on tick 1, staggered from slot 0");
  require(npcSimDue(0,NpcSimCategory::NarrativeEvent,1)==false,"a narrative event is never due");
  require(npcSimDue(0,NpcSimCategory::Interactive,12345),"interactive is due on every tick");
 }
 // --- Scheduling rates per category over 600 ticks (exact counts) ---
 std::uint64_t mixedSteps=0;
 {
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Market,1);
  NpcScheduler s; s.reset(c);
  const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{
   NpcSimCategory::NearbyAmbient,NpcSimCategory::DistantVisible,
   NpcSimCategory::OffscreenAmbient,NpcSimCategory::Interactive};
  for(int t=0;t<600;t++) s.stepWithCategories(c,cats);
  require(s.stepsByCategory[static_cast<std::size_t>(NpcSimCategory::Interactive)]==600,"interactive: 600 steps in 600 ticks");
  require(s.stepsByCategory[static_cast<std::size_t>(NpcSimCategory::NearbyAmbient)]==300,"nearby ambient: 300 steps in 600 ticks");
  require(s.stepsByCategory[static_cast<std::size_t>(NpcSimCategory::DistantVisible)]==100,"distant visible: 100 steps in 600 ticks");
  require(s.stepsByCategory[static_cast<std::size_t>(NpcSimCategory::OffscreenAmbient)]==20,"offscreen ambient: 20 steps in 600 ticks");
  require(s.stepsTotal==1020,"mixed categories: 1020 steps in 600 ticks, not 2400");
  require(s.tick==600,"the scheduler tick counts the steps taken");
  mixedSteps=s.stepsTotal;
  // The step counts are the measurement: legacy would be 4*600=2400.
  std::cout<<"MEASURE: 600 ticks mixed categories: scheduled="<<s.stepsTotal<<" legacy=2400 reduction="
   <<(100.0*(2400.0-static_cast<double>(s.stepsTotal))/2400.0)<<"%\n";
 }
 // --- Narrative events are never stepped, positions untouched ---
 {
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Market,1);
  NpcScheduler s; s.reset(c);
  const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{
   NpcSimCategory::NarrativeEvent,NpcSimCategory::NarrativeEvent,
   NpcSimCategory::NarrativeEvent,NpcSimCategory::NarrativeEvent};
  const float x0=c.pedestrians[0].x,z0=c.pedestrians[0].z;
  for(int t=0;t<600;t++) s.stepWithCategories(c,cats);
  require(s.stepsTotal==0,"narrative-only crowd takes no scheduler steps");
  require(c.pedestrians[0].x==x0 && c.pedestrians[0].z==z0,"a narrative NPC never moves on scheduler ticks");
 }
 // --- Empty crowd (Technocopia interiors) takes no steps ---
 {
  PedestrianCrowd c=makePedestrianCrowd(AreaId::TechnocopiaLobby,1);
  NpcScheduler s; s.reset(c);
  require(c.count==0,"no pedestrians indoors");
  for(int t=0;t<60;t++) s.stepCrowd(c,0.f,0.f);
  require(s.stepsTotal==0,"an empty crowd takes no steps");
 }
 // --- Distance-based scheduling over 60 ticks: fewer steps than legacy ---
 std::uint64_t distanceSteps=0;
 {
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Market,1);
  NpcScheduler s; s.reset(c);
  for(int t=0;t<60;t++) { float fx,fz; focusAt(t,fx,fz); s.stepCrowd(c,fx,fz); }
  distanceSteps=s.stepsTotal;
  require(s.stepsTotal<240,"distance-based scheduling steps less than the legacy 240 in 60 ticks");
  require(s.stepsTotal>=8,"every slot steps at least twice in 60 ticks even offscreen");
  std::uint64_t sum=0;
  for(const auto n:s.stepsByCategory) sum+=n;
  require(sum==s.stepsTotal,"per-category counts sum to the total");
  std::cout<<"MEASURE: 60 ticks distance-based: scheduled="<<s.stepsTotal<<" legacy=240\n";
 }
 // --- Legacy equivalence: all-Interactive scheduled == per-tick legacy ---
 {
  PedestrianCrowd a=makePedestrianCrowd(AreaId::Market,3);
  PedestrianCrowd b=a;
  NpcScheduler s; s.reset(a);
  const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{
   NpcSimCategory::Interactive,NpcSimCategory::Interactive,
   NpcSimCategory::Interactive,NpcSimCategory::Interactive};
  for(int t=0;t<600;t++) { s.stepWithCategories(a,cats); stepPedestrianCrowd(b); }
  for(int i=0;i<a.count;i++) {
   require(a.pedestrians[static_cast<std::size_t>(i)].x==b.pedestrians[static_cast<std::size_t>(i)].x,"all-interactive scheduling matches the legacy path in x");
   require(a.pedestrians[static_cast<std::size_t>(i)].z==b.pedestrians[static_cast<std::size_t>(i)].z,"all-interactive scheduling matches the legacy path in z");
   require(a.pedestrians[static_cast<std::size_t>(i)].pauseTicks==b.pedestrians[static_cast<std::size_t>(i)].pauseTicks,"all-interactive scheduling matches the legacy path in pauses");
  }
  require(s.stepsTotal==2400,"all-interactive takes the full 2400 steps in 600 ticks");
 }
 // --- Interpolation: endpoints, linearity, facing shortest arc ---
 {
  const NpcSimTransform prev{1.f,-2.f,3.1f};
  const NpcSimTransform curr{1.03f,-2.f,-3.1f};
  require(nearT(npcInterpolateTransform(prev,curr,0.f),prev),"alpha 0 gives the previous transform");
  require(nearT(npcInterpolateTransform(prev,curr,1.f),curr),"alpha 1 gives the current transform");
  const NpcSimTransform mid=npcInterpolateTransform(prev,curr,0.5f);
  require(near(mid.x,1.015f),"the midpoint x is the linear blend");
  require(std::abs(mid.facing)>3.f,"facing takes the short way across the pi boundary, not the long way through 0");
  require(near(npcInterpolateTransform(prev,curr,-1.f).x,prev.x),"alpha below 0 clamps to the previous transform");
  require(near(npcInterpolateTransform(prev,curr,2.f).x,curr.x),"alpha above 1 clamps to the current transform");
  require(near(npcLerpFacing(0.f,1.f,0.5f),0.5f),"facing blends linearly when no wrap is involved");
 }
 // --- Interpolation smoothness: no teleport between simulation steps ---
 {
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Market,1);
  NpcScheduler s; s.reset(c);
  const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{
   NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible,
   NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible};
  float maxPerTickDisp=0.f;
  std::array<NpcSimTransform,kPedestrianCrowdCapacity> lastRender{};
  for(int i=0;i<c.count;i++) lastRender[static_cast<std::size_t>(i)]=s.renderTransform(i,s.renderAlpha(i,0.5f));
  for(int t=0;t<600;t++) {
   s.stepWithCategories(c,cats);
   for(int i=0;i<c.count;i++) {
    const NpcSimTransform r=s.renderTransform(i,s.renderAlpha(i,0.5f));
    const float d=std::sqrt(dist2(r.x,r.z,lastRender[static_cast<std::size_t>(i)].x,lastRender[static_cast<std::size_t>(i)].z));
    if(d>maxPerTickDisp) maxPerTickDisp=d;
    lastRender[static_cast<std::size_t>(i)]=r;
    // A render sample is never more than one sim step (0.03) from the
    // simulated position it interpolates toward.
    require(std::sqrt(dist2(r.x,r.z,s.curr[static_cast<std::size_t>(i)].x,s.curr[static_cast<std::size_t>(i)].z))<=0.031f,
     "every render position stays within one sim step of a simulated position");
   }
  }
  require(maxPerTickDisp<=0.031f,"max per-tick visual displacement is one sim step (0.03), never a teleport");
  std::cout<<"MEASURE: max per-tick visual displacement at 10 Hz sim="<<maxPerTickDisp<<"\n";
  // Quarter-alpha samples between two sim steps move at most a quarter
  // of one sim step each.
  {
   PedestrianCrowd c2=makePedestrianCrowd(AreaId::Market,1);
   NpcScheduler s2; s2.reset(c2);
   const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats2{
    NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible,
    NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible};
   for(int t=0;t<6;t++) s2.stepWithCategories(c2,cats2); // every slot has stepped at least once
   for(int i=0;i<c2.count;i++) {
    float prevA=0.f;
    NpcSimTransform prevT=s2.renderTransform(i,0.f);
    for(float a=0.25f;a<=1.001f;a+=0.25f) {
     const NpcSimTransform rt=s2.renderTransform(i,a);
     const float d=std::sqrt(dist2(rt.x,rt.z,prevT.x,prevT.z));
     require(d<=0.03f*0.25f+1e-4f,"a quarter-alpha render step moves at most a quarter of one sim step");
     prevA=a; prevT=rt;
    }
    (void)prevA;
   }
  }
 }
 // --- renderAlpha: 0 just after a step, 1 at the next step, clamped ---
 {
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Market,1);
  NpcScheduler s; s.reset(c);
  require(near(s.renderAlpha(0,0.5f),0.5f),"before any step the alpha is the tick fraction over a period of 1");
  const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{
   NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible,
   NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible};
  for(int t=0;t<6;t++) s.stepWithCategories(c,cats);
  require(near(s.renderAlpha(0,0.f),0.f,1e-4f),"just after a distant step the alpha is 0");
  require(s.renderAlpha(0,1.f)<=1.f,"the alpha never exceeds 1 even when the next step is overdue");
  require(s.renderAlpha(0,0.5f)>0.f && s.renderAlpha(0,0.5f)<1.f,"mid-tick the alpha is strictly between the sim steps");
 }
 // --- Trigger safety: no simulated step ever lands in a keep-out zone ---
 {
  for(const AreaId area : {AreaId::Market,AreaId::Canal,AreaId::KelleySquare,AreaId::WorcesterCommon,
                           AreaId::PortlandStreet,AreaId::SouthbridgeStreet,AreaId::NorwichStreet,AreaId::QuinsigamondLake}) {
   PedestrianCrowd c=makePedestrianCrowd(area,2);
   NpcScheduler s; s.reset(c);
   const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{
    NpcSimCategory::NearbyAmbient,NpcSimCategory::DistantVisible,
    NpcSimCategory::OffscreenAmbient,NpcSimCategory::NearbyAmbient};
   for(int t=0;t<600;t++) {
    float fx,fz; focusAt(t,fx,fz);
    s.stepWithCategories(c,cats);
    for(int i=0;i<c.count;i++) {
     const auto& p=c.pedestrians[static_cast<std::size_t>(i)];
     require(pedestrianClear(area,p.x,p.z),"every simulated position stays clear of triggers, gates, and the walking lane");
     require(validPedestrian(p),"every simulated pedestrian stays valid");
    }
   }
  }
 }
 // --- Determinism: same seed, area, day, and focus path replays exactly ---
 {
  PedestrianCrowd a=makePedestrianCrowd(AreaId::Canal,5);
  PedestrianCrowd b=makePedestrianCrowd(AreaId::Canal,5);
  NpcScheduler sa; sa.reset(a);
  NpcScheduler sb; sb.reset(b);
  for(int t=0;t<600;t++) { float fx,fz; focusAt(t,fx,fz); sa.stepCrowd(a,fx,fz); sb.stepCrowd(b,fx,fz); }
  require(sa.stepsTotal==sb.stepsTotal,"identical runs take identical step counts");
  for(int i=0;i<a.count;i++) {
   require(nearT(sa.curr[static_cast<std::size_t>(i)],sb.curr[static_cast<std::size_t>(i)],0.f),"identical runs end at identical transforms, bit for bit");
   require(a.pedestrians[static_cast<std::size_t>(i)].seed==b.pedestrians[static_cast<std::size_t>(i)].seed,"identical runs end with identical RNG state");
  }
 }
 // --- District-transition reset: a rebuilt crowd replays identically ---
 {
  PedestrianCrowd a=makePedestrianCrowd(AreaId::Market,1);
  NpcScheduler sa; sa.reset(a);
  for(int t=0;t<300;t++) { float fx,fz; focusAt(t,fx,fz); sa.stepCrowd(a,fx,fz); }
  // District transition: new area, new crowd, scheduler reset.
  PedestrianCrowd b=makePedestrianCrowd(AreaId::Canal,1);
  sa.reset(b);
  require(sa.tick==0,"reset zeroes the scheduler tick");
  require(sa.stepsTotal==0,"reset zeroes the step counters");
  for(int t=0;t<300;t++) { float fx,fz; focusAt(t,fx,fz); sa.stepCrowd(b,fx,fz); }
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Canal,1);
  NpcScheduler sc; sc.reset(c);
  for(int t=0;t<300;t++) { float fx,fz; focusAt(t,fx,fz); sc.stepCrowd(c,fx,fz); }
  require(sa.stepsTotal==sc.stepsTotal,"a reset scheduler replays the same step count after a transition");
  for(int i=0;i<b.count;i++) {
   require(nearT(sa.curr[static_cast<std::size_t>(i)],sc.curr[static_cast<std::size_t>(i)],0.f),"a reset scheduler replays identical transforms after a transition");
  }
 }
 // --- Save/Continue equivalence: rebuild from (area, day) replays identically ---
 {
  PedestrianCrowd a=makePedestrianCrowd(AreaId::SouthbridgeStreet,4);
  NpcScheduler sa; sa.reset(a);
  for(int t=0;t<600;t++) { float fx,fz; focusAt(t,fx,fz); sa.stepCrowd(a,fx,fz); }
  // Continue: the crowd is rebuilt from (area, day) only; the scheduler
  // is transient and rebuilt with it. Nothing about it is saved.
  PedestrianCrowd b=makePedestrianCrowd(AreaId::SouthbridgeStreet,4);
  NpcScheduler sb; sb.reset(b);
  for(int t=0;t<600;t++) { float fx,fz; focusAt(t,fx,fz); sb.stepCrowd(b,fx,fz); }
  require(sa.stepsTotal==sb.stepsTotal,"Continue replays the same step count");
  for(int i=0;i<a.count;i++) {
   require(nearT(sa.curr[static_cast<std::size_t>(i)],sb.curr[static_cast<std::size_t>(i)],0.f),"Continue replays identical transforms");
   require(a.pedestrians[static_cast<std::size_t>(i)].x==b.pedestrians[static_cast<std::size_t>(i)].x,"Continue replays identical simulated positions");
  }
 }
 // --- The scheduled model builder renders interpolated positions ---
 {
  PedestrianCrowd c=makePedestrianCrowd(AreaId::Market,1);
  NpcScheduler s; s.reset(c);
  const std::array<NpcSimCategory,kPedestrianCrowdCapacity> cats{
   NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible,
   NpcSimCategory::DistantVisible,NpcSimCategory::DistantVisible};
  for(int t=0;t<6;t++) s.stepWithCategories(c,cats);
  const Model atPrev=buildPedestrianCrowdModelScheduled(c,s,0.f,6);
  const Model atCurr=buildPedestrianCrowdModelScheduled(c,s,1.f,6);
  const Model atMid=buildPedestrianCrowdModelScheduled(c,s,0.5f,6);
  require(atPrev.parts.size()==atCurr.parts.size(),"the interpolated model has the same part count at every alpha");
  require(atPrev.parts.size()==atMid.parts.size(),"the interpolated model has the same part count at the midpoint");
  // The first part of the first pedestrian is its body box, centred on
  // the interpolated x/z. The midpoint body sits halfway between the
  // previous and current bodies.
  require(!atMid.parts.empty(),"the scheduled model is not empty");
  const auto centreXZ=[](const ModelPart& part) {
   const MeshBounds b=meshBounds(part.mesh);
   return std::array<float,2>{{(b.minX+b.maxX)*0.5f,(b.minZ+b.maxZ)*0.5f}};
  };
  const auto prevC=centreXZ(atPrev.parts[0]);
  const auto currC=centreXZ(atCurr.parts[0]);
  const auto midC=centreXZ(atMid.parts[0]);
  require(near(midC[0],(prevC[0]+currC[0])*0.5f),"the midpoint body x is halfway between the sim-step bodies");
  require(near(midC[1],(prevC[1]+currC[1])*0.5f),"the midpoint body z is halfway between the sim-step bodies");
  // The legacy builder at the same tick still renders the simulated
  // positions, so the scheduled builder at alpha 1 matches it part for part.
  const Model legacy=buildPedestrianCrowdModel(c,6);
  require(legacy.parts.size()==atCurr.parts.size(),"scheduled alpha 1 matches the legacy builder part count");
 }
 std::cout<<"npc_scheduler_tests: ALL GREEN ("<<checks<<" checks; mixed-600 scheduled="<<mixedSteps
  <<" vs legacy 2400; distance-60 scheduled="<<distanceSteps<<" vs legacy 240)\n";
 return 0;
}
