#pragma once
// Thermal tiers for the upscaler and the future fidelity governor. The GPU
// and TPU heat the same chip, so sustained play is the case that counts. A
// tier rises immediately and falls only after a cooler reading has held, so
// the image does not oscillate around a threshold. Pure state machine.
#include <cmath>
#include <cstdint>
namespace ramen::upscale {
enum class ThermalTier : std::uint8_t { Nominal, Warm, Hot, Critical };
inline constexpr int kThermalHoldUpdates=3; // consecutive cooler updates (about 30 s at the game's 10 s thermal sample) before stepping down one tier
inline constexpr float kHeadroomWarm=.85f,kHeadroomHot=1.f;
// status: Android PowerManager THERMAL_STATUS_* (0 none, 1 light, 2 moderate,
// 3 severe, 4 critical, 5 emergency, 6 shutdown).
// headroom: PowerManager.getThermalHeadroom forecast, 1.0 = severe throttling;
// negative, NaN or infinite = unknown.
struct ThermalSample { int status{}; float headroom{-1.f}; };
inline bool thermalSampleValid(ThermalSample sample) { return sample.status>=0 && sample.status<=6; }
// The tier this one sample asks for, before hysteresis. Headroom is a forecast
// and never yields Critical on its own.
inline ThermalTier rawThermalTier(ThermalSample sample) {
 ThermalTier tier=ThermalTier::Nominal;
 if(sample.status>=4) tier=ThermalTier::Critical; else if(sample.status==3) tier=ThermalTier::Hot; else if(sample.status>=1) tier=ThermalTier::Warm;
 if(std::isfinite(sample.headroom) && sample.headroom>=0.f) {
  const ThermalTier forecast=sample.headroom>=kHeadroomHot?ThermalTier::Hot:sample.headroom>=kHeadroomWarm?ThermalTier::Warm:ThermalTier::Nominal;
  if(forecast>tier) tier=forecast;
 }
 return tier;
}
inline const char* thermalTierName(ThermalTier tier) {
 switch(tier) { case ThermalTier::Warm: return "warm"; case ThermalTier::Hot: return "hot"; case ThermalTier::Critical: return "critical"; case ThermalTier::Nominal: break; }
 return "nominal";
}
class ThermalPolicy {
public:
 // Call about once a second. A sample with an out-of-range status is ignored.
 void update(ThermalSample sample) {
  if(!thermalSampleValid(sample)) return;
  const ThermalTier raw=rawThermalTier(sample);
  if(raw>tier_) { tier_=raw; cooler_=0; ++changes_; return; }
  if(raw==tier_) { cooler_=0; return; }
  if(++cooler_>=kThermalHoldUpdates) { tier_=static_cast<ThermalTier>(static_cast<std::uint8_t>(tier_)-1); cooler_=0; ++changes_; }
 }
 ThermalTier tier() const { return tier_; }
 // False only at Critical: the model is switched off, the internal resolution is not raised.
 bool modelAllowed() const { return tier_!=ThermalTier::Critical; }
 std::uint64_t tierChanges() const { return changes_; }
private:
 ThermalTier tier_{ThermalTier::Nominal};
 int cooler_{};
 std::uint64_t changes_{};
};
}
