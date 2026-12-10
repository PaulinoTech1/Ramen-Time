// NPC simulation scheduling (25-NPC optimization, stream 4).
//
// What this is: separates NPC simulation frequency from the fixed 60 Hz
// main tick. The main tick rate never changes; the scheduler decides, per
// NPC per tick, whether that NPC gets a full simulation step this tick.
// NPCs that step rarely still render smoothly: the scheduler keeps the
// previous and current simulation transforms per NPC and the renderer
// interpolates between them, so a 10 Hz simulation never teleports a
// character between steps.
//
// Categories (initial values; retune only with a test behind the change):
//   Interactive       60 Hz, every tick. Roster NPCs the player can talk
//                     to or trigger on. Not used by the ambient crowd.
//   NearbyAmbient     30 Hz, every 2nd tick. Ambient NPCs near the party.
//   DistantVisible    10 Hz, every 6th tick. Ambient NPCs visible but far.
//   OffscreenAmbient   2 Hz, every 30th tick. Ambient NPCs out of view.
//   NarrativeEvent    event-driven only. Never stepped by the scheduler;
//                     the caller steps these on world-time events.
// The crowd classifies by distance to the party focus (centroid of the
// present walkers); an explicit-category overload exists for callers
// that already know visibility (renderer culling, roster wiring).
//
// Determinism: scheduling is a pure function of (scheduler tick, slot
// index, category, positions). Same tick history always produces the
// same result. Phase-staggering by slot index spreads the work across
// ticks instead of bunching every NPC onto the same tick.
//
// Safety (unchanged from gameplay/pedestrians.h):
// - pedestrianClear is still enforced on every simulated step, inside
//   stepPedestrian; the scheduler never moves a pedestrian itself.
// - Interpolated positions are render-only. They are never used for
//   clearance, trigger, or dialogue checks; those always read the
//   simulated (current) transform.
// - NPCs in unloaded districts are never simulated: the scheduler only
//   ever sees the crowd for the loaded area.
// - Scheduler state is transient and never saved. A district transition
//   or day change rebuilds the crowd and calls reset(), so a Continue
//   replays identically from (area, day).
//
// Wiring: Session owns one NpcScheduler next to its PedestrianCrowd and
// calls stepPedestrianCrowdScheduled instead of stepPedestrianCrowd at
// the single crowd-step call site in gameplay/session.h. The legacy
// per-tick stepPedestrianCrowd stays available unchanged for comparison
// and for tests. Rendering uses buildPedestrianCrowdModelScheduled with
// the frame's interpolation alpha (see renderTransform).
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include "pedestrians.h"
namespace ramen {
// Simulation categories, ordered cheapest-first by step frequency.
enum class NpcSimCategory : int {
 Interactive=0,   // 60 Hz, every tick
 NearbyAmbient=1, // 30 Hz, every 2nd tick
 DistantVisible=2,// 10 Hz, every 6th tick
 OffscreenAmbient=3, // 2 Hz, every 30th tick
 NarrativeEvent=4 // event-driven only, never scheduler-stepped
};
inline constexpr int kNpcSimCategoryCount=5;
// Simulation period in ticks (60 ticks per second). 0 means the
// scheduler never steps this category.
inline int npcSimPeriodTicks(NpcSimCategory cat) {
 switch(cat) {
  case NpcSimCategory::Interactive: return 1;
  case NpcSimCategory::NearbyAmbient: return 2;
  case NpcSimCategory::DistantVisible: return 6;
  case NpcSimCategory::OffscreenAmbient: return 30;
  case NpcSimCategory::NarrativeEvent: return 0;
 }
 return 0;
}
// Effective simulation rate in Hz at the fixed 60 Hz tick.
inline float npcSimRateHz(NpcSimCategory cat) {
 const int period=npcSimPeriodTicks(cat);
 return period>0 ? 60.f/static_cast<float>(period) : 0.f;
}
// Distance bands for the ambient crowd, measured from the party focus
// (centroid of the present walkers). A district is 13 by 7 units, so a
// pedestrian more than 7 units from the focus is outside any view that
// still shows the focus.
inline constexpr float kNpcNearbyDistance=3.5f;
inline constexpr float kNpcDistantDistance=7.f;
inline NpcSimCategory npcCategoryForDistance(float distance) {
 if(!(distance>=0.f)) return NpcSimCategory::OffscreenAmbient; // corrupt/NaN (depth 6)
 if(distance<=kNpcNearbyDistance) return NpcSimCategory::NearbyAmbient;
 if(distance<=kNpcDistantDistance) return NpcSimCategory::DistantVisible;
 return NpcSimCategory::OffscreenAmbient;
}
// Whether slot `index` in category `cat` gets a full simulation step on
// scheduler tick `tick`. Phase-staggered by slot index so slots in the
// same category do not all step on the same tick. Pure function of its
// inputs: no RNG, no hidden state.
inline bool npcSimDue(int index,NpcSimCategory cat,std::uint64_t tick) {
 if(index<0) return false; // corrupt slot phase (depth 6)
 const int period=npcSimPeriodTicks(cat);
 if(period<=0) return false;
 if(period==1) return true;
 return (tick+static_cast<std::uint64_t>(index%period))%static_cast<std::uint64_t>(period)==0;
}
// One simulation transform: the position the simulation last produced,
// plus the facing the NPC had there. Facing is radians, atan2(dz,dx) in
// world space; pedestrians have no stored facing, so it is derived from
// the direction of travel and carried forward while paused or arrived.
struct NpcSimTransform { float x{},z{},facing{}; };
inline float npcFacingOf(const AmbientPedestrian& p,float fallbackFacing) {
 const float dx=p.waypointX-p.x,dz=p.waypointZ-p.z;
 // NaN delta fabricated a NaN facing (depth 6).
 if(!std::isfinite(dx) || !std::isfinite(dz) || dx*dx+dz*dz<1e-6f)
  return std::isfinite(fallbackFacing) ? fallbackFacing : 0.f;
 return std::atan2(dz,dx);
}
inline NpcSimTransform npcSimTransformOf(const AmbientPedestrian& p,float fallbackFacing) {
 return NpcSimTransform{p.x,p.z,npcFacingOf(p,fallbackFacing)};
}
// Shortest-arc blend of two facings, alpha in [0,1]. 0 gives `from`,
// 1 gives `to`, and the turn never takes the long way around.
inline float npcLerpFacing(float from,float to,float alpha) {
 // Corrupt inputs fail closed (depth 6): NaN alpha/endpoints
 // poisoned the render transform.
 if(!std::isfinite(from)) from=0.f;
 if(!std::isfinite(to)) to=from;
 alpha=std::isfinite(alpha) ? std::clamp(alpha,0.f,1.f) : 0.f;
 float d=std::fmod(to-from,2.f*3.141592653589793f);
 if(d>3.141592653589793f) d-=2.f*3.141592653589793f;
 if(d<-3.141592653589793f) d+=2.f*3.141592653589793f;
 return from+d*alpha;
}
// Interpolated render transform between two simulation transforms.
// Alpha is clamped to [0,1]; position lerps linearly, facing takes the
// shortest arc. Host-testable without GL: pure arithmetic on floats.
inline NpcSimTransform npcInterpolateTransform(const NpcSimTransform& prev,const NpcSimTransform& curr,float alpha) {
 const float a=std::isfinite(alpha) ? std::clamp(alpha,0.f,1.f) : 0.f;
 auto finiteOr=[](float v,float fallback) { return std::isfinite(v) ? v : fallback; };
 const float px=finiteOr(prev.x,finiteOr(curr.x,0.f)),pz=finiteOr(prev.z,finiteOr(curr.z,0.f));
 const float cx=finiteOr(curr.x,px),cz=finiteOr(curr.z,pz);
 return NpcSimTransform{px+(cx-px)*a,pz+(cz-pz)*a,npcLerpFacing(prev.facing,curr.facing,a)};
}
// The scheduler: transient per-crowd state. Own one per crowd (Session
// owns one next to its PedestrianCrowd). Never saved; reset() on every
// crowd rebuild (district entry, day change) re-derives it from the
// crowd, so a Continue replays identically.
struct NpcScheduler {
 std::uint64_t tick{}; // scheduler ticks since reset (1 on the first step call)
 std::array<NpcSimTransform,kPedestrianCrowdCapacity> prev{};
 std::array<NpcSimTransform,kPedestrianCrowdCapacity> curr{};
 // Ticks since each slot last took a simulation step, and the period
 // that step used. Drives the render alpha: how far the renderer is
 // between the previous and current simulation transforms.
 std::array<int,kPedestrianCrowdCapacity> ticksSinceStep{};
 std::array<int,kPedestrianCrowdCapacity> lastPeriod{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
 // Step accounting, for the host-side cost measurement and tests.
 std::uint64_t stepsTotal{};
 std::array<std::uint64_t,kNpcSimCategoryCount> stepsByCategory{};
 // Rebuild from a crowd: tick and counters zero, both transforms at the
 // crowd's current (spawn) positions. Deterministic in the crowd.
 void reset(const PedestrianCrowd& c) {
  tick=0;
  stepsTotal=0;
  stepsByCategory.fill(0);
  for(int i=0;i<kPedestrianCrowdCapacity;i++) {
   ticksSinceStep[static_cast<std::size_t>(i)]=0;
   lastPeriod[static_cast<std::size_t>(i)]=1;
   if(i<pedestrianCrowdStepCount(c)) {
    prev[static_cast<std::size_t>(i)]=npcSimTransformOf(c.pedestrians[static_cast<std::size_t>(i)],0.f);
    curr[static_cast<std::size_t>(i)]=prev[static_cast<std::size_t>(i)];
   } else {
    prev[static_cast<std::size_t>(i)]=NpcSimTransform{};
    curr[static_cast<std::size_t>(i)]=NpcSimTransform{};
   }
  }
 }
 // Category of one slot from its distance to the party focus.
 NpcSimCategory categoryForSlot(const PedestrianCrowd& c,int index,float focusX,float focusZ) const {
  if(index<0 || index>=kPedestrianCrowdCapacity) return NpcSimCategory::OffscreenAmbient; // corrupt slot (depth 5)
  const auto& p=c.pedestrians[static_cast<std::size_t>(index)];
  const float dx=p.x-focusX,dz=p.z-focusZ;
  return npcCategoryForDistance(std::sqrt(dx*dx+dz*dz));
 }
 // Render alpha for a slot: fraction of the way from its previous to
 // its current simulation transform, given the fraction of the current
 // tick already elapsed (0 at the tick boundary, 1 just before the next
 // tick). Clamped to [0,1]; a slot stepped this tick is at alpha 0
 // until the next tick's fraction accrues, and a slot whose next step
 // is overdue never extrapolates past its current transform.
 float renderAlpha(int index,float tickFraction) const {
  if(index<0 || index>=kPedestrianCrowdCapacity) return 0.f; // corrupt slot (depth 5)
  const std::size_t i=static_cast<std::size_t>(index);
  const int period=lastPeriod[i]>0 ? lastPeriod[i] : 1;
  const float fraction=std::isfinite(tickFraction) ? std::clamp(tickFraction,0.f,1.f) : 0.f;
  const float since=std::clamp(static_cast<float>(ticksSinceStep[i]),0.f,100000.f);
  return std::clamp((since+fraction)/static_cast<float>(period),0.f,1.f);
 }
 // Interpolated render transform for a slot at this frame's alpha.
 // Render-only: never feed the result back into simulation, clearance,
 // or trigger checks.
 NpcSimTransform renderTransform(int index,float alpha) const {
  if(index<0 || index>=kPedestrianCrowdCapacity) return NpcSimTransform{}; // corrupt slot (depth 5)
  const std::size_t i=static_cast<std::size_t>(index);
  return npcInterpolateTransform(prev[i],curr[i],alpha);
 }
 // One scheduler tick over the crowd with explicit per-slot categories.
 // Slots whose category is not due this tick keep their current
 // transform and accrue ticksSinceStep; due slots take exactly one
 // stepPedestrian step (clearance enforced there, as before).
 void stepWithCategories(PedestrianCrowd& c,const std::array<NpcSimCategory,kPedestrianCrowdCapacity>& categories) {
  tick++;
  for(int i=0;i<pedestrianCrowdStepCount(c);i++) {
   const std::size_t s=static_cast<std::size_t>(i);
   const NpcSimCategory cat=categories[s];
   const int period=npcSimPeriodTicks(cat);
   if(period<=0 || !npcSimDue(i,cat,tick)) { if(ticksSinceStep[s]<100000) ticksSinceStep[s]++; continue; } // saturate: a never-due slot accrues forever otherwise
   lastPeriod[s]=period;
   ticksSinceStep[s]=0;
   prev[s]=curr[s];
   stepPedestrian(c.area,c.pedestrians[s]);
   curr[s]=npcSimTransformOf(c.pedestrians[s],prev[s].facing);
   stepsTotal++;
   stepsByCategory[static_cast<std::size_t>(cat)]++;
  }
 }
 // One scheduler tick over the crowd, categories from distance to the
 // party focus. This is the call-site form used by Session.
 void stepCrowd(PedestrianCrowd& c,float focusX,float focusZ) {
  std::array<NpcSimCategory,kPedestrianCrowdCapacity> categories{};
  for(int i=0;i<pedestrianCrowdStepCount(c);i++) categories[static_cast<std::size_t>(i)]=categoryForSlot(c,i,focusX,focusZ);
  stepWithCategories(c,categories);
 }
};
// Scheduled crowd step: the drop-in replacement for stepPedestrianCrowd
// at the Session call site. The legacy per-tick stepPedestrianCrowd is
// unchanged and remains available for comparison and for tests.
// The scheduler must have been reset() on the crowd first (Session does
// this on every crowd rebuild); calling step on a scheduler reset for a
// different crowd re-derives nothing, so a stale scheduler would render
// stale transforms until its next reset, which is why reset is tied to
// the same rebuild branch as the crowd itself.
inline void stepPedestrianCrowdScheduled(PedestrianCrowd& c,NpcScheduler& scheduler,float focusX,float focusZ) {
 scheduler.stepCrowd(c,focusX,focusZ);
}
// Build the crowd's figure from interpolated render transforms instead
// of raw simulation positions. `alpha` is the frame's interpolation
// alpha (see NpcScheduler::renderAlpha, or an explicit value in [0,1]
// from the renderer); `ticks` drives the walk bob, as before. The
// interpolated positions are render-only: pause state (and therefore
// the bob) still comes from the simulated pedestrian.
inline Model buildPedestrianCrowdModelScheduled(const PedestrianCrowd& c,const NpcScheduler& scheduler,float alpha,int ticks) {
 Model out;
 for(int i=0;i<pedestrianCrowdStepCount(c);i++) {
  const std::size_t s=static_cast<std::size_t>(i);
  AmbientPedestrian renderPed=c.pedestrians[s];
  const NpcSimTransform t=scheduler.renderTransform(i,alpha);
  renderPed.x=t.x;
  renderPed.z=t.z;
  const Model one=buildPedestrianModel(renderPed,c.looks[s],ticks);
  out.parts.insert(out.parts.end(),one.parts.begin(),one.parts.end());
 }
 return out;
}
} // namespace ramen
