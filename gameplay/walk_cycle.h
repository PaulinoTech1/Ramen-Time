#pragma once
#include <algorithm>
#include <cmath>

namespace ramen {
// Transient presentation state. Distance is measured after movement clamps.
struct WalkCycle {
 float facingX{}, facingZ{1.f}, phase{}, weight{};

 void step(float dx,float dz,bool onFoot,float fullStep) {
  const float distance=std::hypot(dx,dz);
  if(distance>.0001f) {
   facingX=dx/distance;
   facingZ=dz/distance;
   if(onFoot) phase=std::fmod(phase+distance*(6.2831853f/.96f),6.2831853f);
  }
  if(!onFoot) { weight=0.f; return; }
  const float target=distance>.0001f?std::min(1.f,distance/fullStep):0.f;
  weight+=std::clamp(target-weight,-.22f,.24f);
 }
};

struct WalkPose { float swing{}, leftLift{}, rightLift{}, bodyScale{1.f}; };

inline WalkPose walkingPose(const WalkCycle& cycle,float bodyScale,bool reducedMotion) {
 if(reducedMotion || cycle.weight==0.f) return {0.f,0.f,0.f,bodyScale};
 const float lift=std::sin(cycle.phase);
 return {.22f*cycle.weight*std::cos(cycle.phase),
         .12f*cycle.weight*std::max(0.f,lift),
         .12f*cycle.weight*std::max(0.f,-lift),bodyScale};
}
} // namespace ramen
