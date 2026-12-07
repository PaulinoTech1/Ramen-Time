#pragma once
#include <array>
#include <cstdint>
namespace ramen {
// AAA Wave 2 Slice 9: Non-blocking 1..12 player floating co-op emotes.
enum class CoopEmoteKind : std::uint8_t {
 None = 0,
 OverHere = 1,
 NeedEggs = 2,
 RamenTime = 3,
 NiceDodge = 4,
};

inline constexpr int kCoopEmoteDurationTicks = 90;

struct CoopEmotes {
 std::array<CoopEmoteKind, 12> active{};
 std::array<int, 12> ticks{};

 void trigger(int player, CoopEmoteKind kind) {
  if (player < 0 || player >= 12 || kind == CoopEmoteKind::None) return;
  active[static_cast<std::size_t>(player)] = kind;
  ticks[static_cast<std::size_t>(player)] = kCoopEmoteDurationTicks;
 }

 void tick() {
  for (int i = 0; i < 12; ++i) {
   if (ticks[static_cast<std::size_t>(i)] > 0) {
    --ticks[static_cast<std::size_t>(i)];
    if (ticks[static_cast<std::size_t>(i)] == 0) {
     active[static_cast<std::size_t>(i)] = CoopEmoteKind::None;
    }
   }
  }
 }

 static const char* label(CoopEmoteKind kind) {
  switch (kind) {
   case CoopEmoteKind::OverHere:  return "OVER HERE!";
   case CoopEmoteKind::NeedEggs:  return "NEED EGGS!";
   case CoopEmoteKind::RamenTime: return "RAMEN TIME!";
   case CoopEmoteKind::NiceDodge: return "NICE DODGE!";
   default: return "";
  }
 }
};
} // namespace ramen
