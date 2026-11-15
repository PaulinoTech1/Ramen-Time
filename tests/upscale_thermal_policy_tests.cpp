#include "gameplay/upscale/thermal_policy.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"upscale thermal policy assertion failed: "<<what<<"\n"; std::exit(1); } }
using namespace ramen::upscale;
} // namespace
int main() {
 // --- Raw tier mapping ---
 require(rawThermalTier({0,-1.f})==ThermalTier::Nominal && rawThermalTier({1,-1.f})==ThermalTier::Warm && rawThermalTier({2,-1.f})==ThermalTier::Warm && rawThermalTier({3,-1.f})==ThermalTier::Hot && rawThermalTier({4,-1.f})==ThermalTier::Critical && rawThermalTier({5,-1.f})==ThermalTier::Critical && rawThermalTier({6,-1.f})==ThermalTier::Critical,"status maps to tiers");
 require(rawThermalTier({0,.84f})==ThermalTier::Nominal && rawThermalTier({0,.85f})==ThermalTier::Warm && rawThermalTier({0,.99f})==ThermalTier::Warm && rawThermalTier({0,1.f})==ThermalTier::Hot && rawThermalTier({0,5.f})==ThermalTier::Hot,"headroom forecasts warm and hot but never critical");
 require(rawThermalTier({0,std::nanf("")})==ThermalTier::Nominal && rawThermalTier({0,std::numeric_limits<float>::infinity()})==ThermalTier::Nominal,"unknown or non-finite headroom is ignored");
 require(rawThermalTier({3,.2f})==ThermalTier::Hot && rawThermalTier({1,1.2f})==ThermalTier::Hot && rawThermalTier({4,.1f})==ThermalTier::Critical,"the higher of status and headroom wins");
 require(rawThermalTier(ThermalSample{})==ThermalTier::Nominal,"a default sample is nominal");
 // --- Hysteresis ---
 ThermalPolicy p;
 require(p.tier()==ThermalTier::Nominal && p.modelAllowed() && p.tierChanges()==0,"starts nominal with the model allowed");
 p.update({4,-1.f});
 require(p.tier()==ThermalTier::Critical && !p.modelAllowed() && p.tierChanges()==1,"the tier rises immediately and critical disallows the model");
 for(int i=0;i<kThermalHoldUpdates-1;i++) p.update({0,-1.f});
 require(p.tier()==ThermalTier::Critical,"a cooler reading must hold before the tier falls");
 p.update({0,-1.f});
 require(p.tier()==ThermalTier::Hot && p.modelAllowed(),"the tier falls one step at a time");
 for(int i=0;i<kThermalHoldUpdates-1;i++) p.update({0,-1.f});
 p.update({3,-1.f});
 for(int i=0;i<kThermalHoldUpdates-1;i++) p.update({0,-1.f});
 require(p.tier()==ThermalTier::Hot,"a reading at the current tier restarts the hold");
 p.update({0,-1.f});
 require(p.tier()==ThermalTier::Warm,"then it falls");
 p.update({99,-1.f}); p.update({-1,2.f});
 require(p.tier()==ThermalTier::Warm,"an out-of-range status is ignored");
 for(int i=0;i<kThermalHoldUpdates;i++) p.update({0,-1.f});
 require(p.tier()==ThermalTier::Nominal && p.tierChanges()==4,"it returns to nominal and counts every change");
 {
  ThermalPolicy jump;
  jump.update({0,.9f});
  require(jump.tier()==ThermalTier::Warm && jump.modelAllowed(),"the headroom forecast alone raises the tier before the status changes");
  jump.update({0,1.1f});
  require(jump.tier()==ThermalTier::Hot && jump.tierChanges()==2,"it keeps rising with the forecast");
  for(int i=0;i<kThermalHoldUpdates-1;i++) jump.update({0,.5f});
  for(int i=0;i<5;i++) jump.update({99,-1.f});
  require(jump.tier()==ThermalTier::Hot,"ignored samples do not advance the hold");
  jump.update({0,.5f});
  require(jump.tier()==ThermalTier::Warm,"and do not reset it either");
  for(int i=0;i<kThermalHoldUpdates;i++) jump.update({1,.5f});
  require(jump.tier()==ThermalTier::Warm,"a reading at the current tier holds it indefinitely");
 }
 require(std::strcmp(thermalTierName(ThermalTier::Nominal),"nominal")==0 && std::strcmp(thermalTierName(ThermalTier::Warm),"warm")==0 && std::strcmp(thermalTierName(ThermalTier::Hot),"hot")==0 && std::strcmp(thermalTierName(ThermalTier::Critical),"critical")==0,"tiers have display names");
 std::cout<<"upscale thermal policy tests passed: "<<checks<<" checks\n";
 return 0;
}
