#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace ramen {
struct Egg { float x{}, z{}, vx{}, vz{}, age{}; bool active{}; };
struct Simulation {
 float x{}, z{3}, facingX{}, facingZ{-1};
 int inventory{}, health{100};
 float pickupTimer{};
 std::array<Egg,32> eggs{};
 void step(float mx, float mz, bool fire) {
  constexpr float dt=1.f/60.f;
  if (!std::isfinite(mx) || !std::isfinite(mz)) return;
  const float length=std::sqrt(mx*mx+mz*mz);
  if(length>1) { mx/=length; mz/=length; }
  x=std::clamp(x+mx*4*dt,-7.f,7.f); z=std::clamp(z+mz*4*dt,-5.f,5.f);
  if(length>0.1f) { facingX=mx/(length>1?1:length); facingZ=mz/(length>1?1:length); }
  pickupTimer=std::max(0.f,pickupTimer-dt);
  if(pickupTimer==0 && x*x+(z-3)*(z-3)<1 && inventory<8) { ++inventory; pickupTimer=1; }
  if(fire && inventory>0) for(auto& e:eggs) if(!e.active) { e={x,z,facingX*12,facingZ*12,0,true}; --inventory; break; }
  for(auto& e:eggs) if(e.active) {
   e.x+=e.vx*dt; e.z+=e.vz*dt; e.age+=dt;
   if(e.x*e.x+(e.z+2)*(e.z+2)<1.5f && health>0) { health=std::max(0,health-10); e.active=false; }
   if(e.age>2 || std::abs(e.x)>8 || std::abs(e.z)>6) e.active=false;
  }
 }
};
}
