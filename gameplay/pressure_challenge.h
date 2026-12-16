#pragma once
#include <algorithm>
#include <array>
#include <string>
#include "arena.h"
namespace ramen {
// The Perfect Pressure cooking-engineering challenge (quest 7). The two
// engineers have a pressure cooker and a spreadsheet titled OPTIMAL RAMEN.
// The player adjusts four parameters and the simulation estimates a quality
// score. The quest's gameplay rewards (Pressure Extraction + Forged Iron
// Bowl) are earned by completing the challenge, not automatically granted
// after the dialogue. The Boiler Tare (the narrative reward for the
// dialogue choice) is granted by the story system as before.
// The model is a simple physical approximation, not CFD:
//  * Pressure (1-3 atm, optimal 2): higher pressure cooks faster, but
//    high pressure with a long duration overcooks.
//  * Duration (5-20 minutes, optimal 12): too short is undercooked, too
//    long is mushy.
//  * Heating power (1-5, optimal 3): too high with too little broth burns;
//    too low with a short duration undercooks.
//  * Broth volume (2-6 cups, optimal 4): more broth is more thermally
//    stable but takes more energy to heat.
// Quality is 0-100. Success is >= 70. The player can retry as many times
// as they want; the challenge stays pending until it succeeds.
inline constexpr int kPressureMin{1}, kPressureMax{3}, kPressureOptimal{2};
inline constexpr int kDurationMin{5}, kDurationMax{20}, kDurationOptimal{12};
inline constexpr int kPowerMin{1}, kPowerMax{5}, kPowerOptimal{3};
inline constexpr int kVolumeMin{2}, kVolumeMax{6}, kVolumeOptimal{4};
inline constexpr int kPressureQualityThreshold{70};
inline constexpr int kPressureMaxAttempts{3};
struct PressureChallenge {
 int pressure{3};
 int duration{16};
 int power{4};
 int volume{2};
 bool open{};
 bool failed{};
 int attempts{};
 int cursor{}; // 0 pressure, 1 duration, 2 power, 3 volume
 int notice{}; // 0 none, 1 success, 2 try again (quality too low), 3 blown seal (failed)
 int lastQuality{-1};
 std::array<bool,12> confirmHeld{}, navHeld{}, xHeld{};
 void requireRelease() { confirmHeld.fill(true); navHeld.fill(true); xHeld.fill(true); }
 // Open the modal for a fresh attempt: parameters start off-spec so the player
 // tunes the cooker (up to 3 test batches before the safety seal blows).
 void openChallenge() {
  pressure=3; duration=16; power=4; volume=2;
  attempts=0; failed=false; cursor=0; notice=0; lastQuality=-1; open=true; requireRelease();
 }
 // Quality score 0-100. Penalties are proportional to the distance from
 // the optimal value, plus interaction penalties for bad combinations.
 int quality() const {
  int score=100;
  score-=std::abs(pressure-kPressureOptimal)*15;
  score-=std::abs(duration-kDurationOptimal)*4;
  score-=std::abs(power-kPowerOptimal)*12;
  score-=std::abs(volume-kVolumeOptimal)*8;
  if(pressure==kPressureMax && duration>=16) score-=15; // overcooked under pressure
  if(power>=4 && volume<=3) score-=15; // burning: high heat, little broth
  if(power<=2 && duration<=8) score-=15; // undercooked: low heat, short time
  return std::clamp(score,0,100);
 }
 bool success() const { return quality()>=kPressureQualityThreshold; }
 // A short hint about what went wrong (empty when the quality is good).
 std::string hint() const {
  if(success()) return "The broth is clear, the noodles are firm, the engineers nod.";
  if(pressure==kPressureMax && duration>=16) return "Overcooked under pressure: the noodles fell apart.";
  if(power>=4 && volume<=3) return "Burnt: high heat with too little broth scorched the pot.";
  if(power<=2 && duration<=8) return "Undercooked: low heat and a short time left the noodles hard.";
  if(std::abs(pressure-kPressureOptimal)>=1) return "The pressure is off: try 2 atm.";
  if(std::abs(duration-kDurationOptimal)>=4) return "The timing is off: try around 12 minutes.";
  if(std::abs(power-kPowerOptimal)>=2) return "The heat is off: try power 3.";
  if(std::abs(volume-kVolumeOptimal)>=2) return "The broth volume is off: try 4 cups.";
  return "Close, but not quite: adjust one parameter at a time.";
 }
 // Adjust the parameter under the cursor by delta, clamped to its range.
 void adjust(int delta) {
  if(cursor==0) pressure=std::clamp(pressure+delta,kPressureMin,kPressureMax);
  else if(cursor==1) duration=std::clamp(duration+delta,kDurationMin,kDurationMax);
  else if(cursor==2) power=std::clamp(power+delta,kPowerMin,kPowerMax);
  else volume=std::clamp(volume+delta,kVolumeMin,kVolumeMax);
 }
 // Step the modal. Up/down moves the cursor, left/right adjusts the value,
 // confirm runs the simulation, dodge closes (without granting rewards).
 // Returns true when the challenge succeeded on this step.
 bool step(const std::array<Input,12>& in,unsigned presence) {
  for(unsigned i=0;i<12;i++) {
   bool active=(presence&(1u<<i))!=0 && in[i].connected && !in[i].cancel;
   if(active && in[i].dodge) { open=false; return false; }
   bool down=active && (in[i].interact || in[i].fire), edge=down && !confirmHeld[i];
   confirmHeld[i]=down;
   const float x=active?Arena::safe(in[i].x):0.f;
   const int xDirection=x<-.5f?-1:x>.5f?1:0;
   if(xDirection!=0 && !xHeld[i]) { adjust(xDirection); notice=0; }
   xHeld[i]=std::abs(x)>.3f;
   const float z=active?Arena::safe(in[i].z):0.f;
   const int zDirection=z<-.5f?-1:z>.5f?1:0;
   if(zDirection!=0 && !navHeld[i]) { cursor=(cursor+zDirection+4)%4; notice=0; }
   navHeld[i]=std::abs(z)>.3f;
   if(edge) {
    ++attempts;
    lastQuality=quality();
    if(success()) { notice=1; open=false; return true; }
    if(attempts>=kPressureMaxAttempts) { failed=true; notice=3; open=false; return false; }
    notice=2;
   }
  }
  return false;
 }
};
inline std::string pressureChallengeText(const PressureChallenge& c) {
 if(!c.open) return "";
 const int left=std::max(0,kPressureMaxAttempts-c.attempts);
 std::string text="[The Perfect Pressure] Batch "+std::to_string(c.attempts+1)+" of "+std::to_string(kPressureMaxAttempts)+" ("+std::to_string(left)+" left) | Up/Down: dial | Left/Right: adjust | Confirm: run | Circle: close\n";
 text+="Tune the cooker to 70+ quality before the safety seal blows on 3 bad batches.\n";
 const char* names[4]={"Pressure (atm)","Duration (min)","Heating power","Broth volume (cups)"};
 const int values[4]={c.pressure,c.duration,c.power,c.volume};
 for(int i=0;i<4;i++) {
  text+=(i==c.cursor?"> ":"  ")+std::string(names[i])+": "+std::to_string(values[i])+"\n";
 }
 if(c.lastQuality>=0) {
  text+="Last run: quality "+std::to_string(c.lastQuality)+"/100";
  text+=c.lastQuality>=kPressureQualityThreshold?" (success)":" (need 70)";
  text+=" | "+c.hint()+"\n";
 } else {
  text+="Optimal is near 2 atm, 12 minutes, power 3, 4 cups. Quality 70+ succeeds.\n";
 }
 return text;
}
}
