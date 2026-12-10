#pragma once
#include <algorithm>
#include <cmath>
namespace ramen {
// SCOOTERS. Permanent world canon: there are no cars in Ramen Time. No
// drivable cars, no parked cars, no car traffic, no car assets. People travel
// on foot or by scooter. The scooter is the faster form: approximately twice
// walking speed, with acceleration/deceleration (momentum) and a wider turning
// feel than walking. Scooters cannot be ridden indoors (Technocopia,
// restaurant counter, elevators); entering an interior auto-dismounts and
// parks the scooter, and ownership is never lost by leaving a district.
// Each player owns and rides independently. The scooter is the player's from
// the opening (parked at the Market); there is no boss gate or grind to obtain
// basic mobility.
inline constexpr float kWalkSpeedPerTick=0.06f; // 3.6 world units/sec at 60 ticks/sec (opened up for smoother travel).
inline constexpr float kScooterSpeedPerTick=0.12f; // 7.2 units/sec: 2.0x walking.
inline constexpr float kScooterAccel=0.22f; // snappier ramp-up toward target velocity.
inline constexpr float kScooterBrake=0.80f; // tighter coast-down so stopping at gates/landmarks is crisp.
struct Scooter {
 bool owned{true};
 bool riding{};
 // Post-dismount coast (depth pass 2): dismounting at speed keeps a
 // walking-capped velocity that decays over a few ticks instead of a
 // dead stop. Distinct from walking, which stays direct: releasing
 // the stick while walking still stops at once.
 bool coast{};
 float vx{},vz{};
 float speedPerTick() const { return riding?kScooterSpeedPerTick:kWalkSpeedPerTick; }
 // Mount only outdoors (never inside Technocopia or another interior).
 // Momentum carries over: mounting at full walking speed must never
 // dip slower than walking (measured 0.0264/tick on main).
 bool mount(bool outdoors) { if(!owned || !outdoors || riding) return false; riding=true; coast=false; capSpeed(kScooterSpeedPerTick); return true; }
 bool dismount() { if(!riding) return false; riding=false; capSpeed(kWalkSpeedPerTick); coast=owned && speed()>0.f; return true; } // depth 6: dismounting a corrupt unowned ride must not mint an unowned coast (invalid state)
 // Depth 6: corrupt combinations fail closed instead of propagating.
 // An unowned scooter cannot be ridden or coasting (mount already
 // refuses; a state that says otherwise is corrupt), and coast is a
 // dismount remnant, never simultaneous with riding. Valid states
 // are untouched.
 void normalize() { if(!owned) { riding=false; coast=false; } if(riding) coast=false; }
 // Park fully: interiors, retreat, and the counter end the ride with
 // no residual motion at all.
 void park() { riding=false; coast=false; vx=0; vz=0; }
 void capSpeed(float cap) { if(!std::isfinite(vx) || !std::isfinite(vz)) { vx=0; vz=0; return; } const float s=speed(); if(s>cap && s>0.f) { vx*=cap/s; vz*=cap/s; } }
 // Advance one tick. Input (x,z) is already normalized to length <= 1.
 // Walking is direct and responsive; the scooter accelerates toward its
 // target velocity and coasts down when the input is released, which gives
 // it momentum and a wider turning radius than walking.
 void step(float x,float z) {
  normalize(); // depth 6: unowned riding/coast and riding+coast never move anyone
  if(!std::isfinite(x)) x=0.f; // non-finite input fails closed (depth pass 4)
  if(!std::isfinite(z)) z=0.f;
  capSpeed(riding?kScooterSpeedPerTick:kWalkSpeedPerTick); // corrupt velocity in state fails closed too (depth 5): NaN zeroes, overspeed caps, before it can reach the walker
  const float length=std::hypot(x,z); // hypot: huge finite input keeps direction instead of overflowing to zero (depth 5)
  if(length>1.f) { x/=length; z/=length; } // diagonal input never exceeds cruising speed (depth pass 3)
  if(!riding) {
   if(x==0.f && z==0.f && coast) { vx*=kScooterBrake; vz*=kScooterBrake; if(std::abs(vx)<0.0005f) vx=0; if(std::abs(vz)<0.0005f) vz=0; if(vx==0.f && vz==0.f) coast=false; return; }
   coast=false; vx=x*kWalkSpeedPerTick; vz=z*kWalkSpeedPerTick; return;
  }
  const float tx=x*kScooterSpeedPerTick,tz=z*kScooterSpeedPerTick;
  if(x==0.f && z==0.f) { vx*=kScooterBrake; vz*=kScooterBrake; if(std::abs(vx)<0.0005f) vx=0; if(std::abs(vz)<0.0005f) vz=0; }
  else { vx+=(tx-vx)*kScooterAccel; vz+=(tz-vz)*kScooterAccel; }
 }
 float displacementX() const { return vx; }
 float displacementZ() const { return vz; }
 float speed() const { return std::sqrt(vx*vx+vz*vz); }
};
inline bool validScooter(const Scooter& s) {
 if(!std::isfinite(s.vx) || !std::isfinite(s.vz)) return false;
 if(std::abs(s.vx)>kScooterSpeedPerTick*1.5f || std::abs(s.vz)>kScooterSpeedPerTick*1.5f) return false;
 if(s.speed()>kScooterSpeedPerTick*1.05f) return false; // diagonal over-speed is not a reachable state (depth pass 3)
 if(s.riding && !s.owned) return false;
 if(s.riding && s.coast) return false;
 if(s.coast && (!s.owned || s.speed()==0.f)) return false; // coast is a dismount remnant: owned and moving (depth 5)
 if(s.coast && s.speed()>kWalkSpeedPerTick*1.05f) return false; // depth 6: dismount caps coast at walking speed; faster is unreachable
 if(!s.riding && s.speed()>kWalkSpeedPerTick*1.5f) return false;
 return true;
}
}
