#pragma once
#include "arena.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <string>
namespace ramen {
// AAA Wave 2 Slice 9: 30-second Ajitama Accuracy Challenge minigame
// with golden 3x windows, scaling target speed, per-player scores, and winner crown.
inline constexpr int kTargetChallengeDurationTicks = 1800; // 30 s @ 60 Hz

struct TargetChallenge {
 bool active{false};
 bool finished{false};
 int ticksRemaining{0};
 int ticksElapsed{0};
 float targetX{0.f}, targetZ{-2.f};
 bool goldenWindow{false};
 std::array<int,12> scores{};
 int lastScoringPlayer{-1};

 void start() {
  active = true;
  finished = false;
  ticksRemaining = kTargetChallengeDurationTicks;
  ticksElapsed = 0;
  targetX = 0.f;
  targetZ = -2.f;
  goldenWindow = false;
  scores.fill(0);
  lastScoringPlayer = -1;
 }

 void stop() {
  active = false;
  finished = false;
 }

 int winnerPlayer() const {
  int best = -1, bestScore = 0;
  for (int i = 0; i < 12; ++i) {
   if (scores[static_cast<std::size_t>(i)] > bestScore) {
    bestScore = scores[static_cast<std::size_t>(i)];
    best = i;
   }
  }
  return best;
 }

 void step(Arena& arena, unsigned presence, bool reducedMotion = false) {
  if (!active) return;
  if(ticksElapsed<100000) ++ticksElapsed; // soak depth 4: corrupt round length cannot overflow the clock
  if (ticksRemaining > 0) --ticksRemaining;
  // Golden 3x window for 150 ticks every 420 ticks
  goldenWindow = ((ticksElapsed % 420) >= 270);
  // Scaling speed across the 30s round (calm under reduced motion)
  const float progress = static_cast<float>(ticksElapsed) / static_cast<float>(kTargetChallengeDurationTicks);
  const float freq = reducedMotion ? 0.014f : (0.028f + 0.032f * progress);
  const float ampX = reducedMotion ? 1.8f : 3.8f;
  targetX = std::sin(static_cast<float>(ticksElapsed) * freq) * ampX;
  targetZ = -2.0f + std::cos(static_cast<float>(ticksElapsed) * freq * 1.4f) * (reducedMotion ? 0.3f : 1.0f);

  for (auto& e : arena.eggs) {
   if (!e.active) continue;
   const float nx = e.x + e.vx * kStep, nz = e.z + e.vz * kStep;
   const float nh = e.heightAt(e.age + kStep);
   if (hitsChicken3D({e.x, e.heightAt(e.age), e.z}, {nx, nh, nz}, targetX, targetZ, 0.f)) {
    if (e.owner >= 0 && e.owner < 12 && (presence & (1u << static_cast<unsigned>(e.owner))) != 0u) {
     const int pts = (e.fullCharge ? 2 : 1) * (goldenWindow ? 3 : 1);
     scores[static_cast<std::size_t>(e.owner)] += pts;
     lastScoringPlayer = e.owner;
    }
    e.active = false;
   }
  }

  if (ticksRemaining <= 0) {
   active = false;
   finished = true;
  }
 }

 std::string bannerText() const {
  if (!active && !finished) return "";
  if (finished) {
   const int w = winnerPlayer();
   if (w >= 0) {
    return "AJITAMA CHALLENGE COMPLETE! Crown: P" + std::to_string(w + 1) + " (" + std::to_string(scores[static_cast<std::size_t>(w)]) + " pts)";
   }
   return "AJITAMA CHALLENGE COMPLETE!";
  }
  const int sec = (ticksRemaining + 59) / 60;
  std::string out = "AJITAMA CHALLENGE " + std::to_string(sec) + "s";
  if (goldenWindow) out += " [GOLDEN 3X!]";
  for (int i = 0; i < 12; ++i) {
   const int s = scores[static_cast<std::size_t>(i)];
   if (s > 0) out += " P" + std::to_string(i + 1) + ":" + std::to_string(s);
  }
  return out;
 }
};
} // namespace ramen
