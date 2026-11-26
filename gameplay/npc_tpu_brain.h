// Option 1B: Tensor G5 (buenos_b0) SRAM-Resident NPC Social Brain Interface &
// Power-Envelope Governor.
//
// Hardware-grounded contract (from buenos_b0_config.binarypb & Pixel 10 Pro XL ODPM):
//   - Model: ramen_npc_brain_1b_int8_Google_Tensor_G5.tflite
//            (L=4, D=384, H=6, FF=1024, ~5.74M params, ~5.5 MiB INT8 weights).
//            Stays strictly below the 7.50 MiB empirical SRAM cliff and inside
//            AC0's 9 MiB Narrow SRAM (0 mW DDR spill overhead).
//   - Input:  [16, 64] float32 (16 semantic context tokens -> 1:1 across 4x4=16 tiles).
//   - Output: [1, 552] float32 unified multi-task vector:
//               [0..511]   512 semantic dialogue bank logits
//               [512..517] 6 BubbleTone logits
//               [518..522] 5 transient mood logits (-2..+2)
//               [523..526] 4 voice prosody targets (pitch, speed, warmth, emphasis)
//               [527..542] 16 culinary/bowl critique logits
//               [543..551] 9 district gossip/topic affinity logits
//   - Zero TOPK_V2 on TPU (CPU applies hard canon/speaker/area/cooldown masks over
//     512 floats in <5 us).
//
// Power-envelope & canon safety invariants (docs/hardware/tpu_capabilities.md):
//   1. Bursty only: whole-core rail shut-off (support_tpu_core_rail_shut_off=true,
//      support_multiple_power_islands=false) means the TPU must stay IDLE during
//      combat and sustained walking. Hard burst cap (default 250 ms = <=4 Hz max)
//      keeps average TPU rail <25 mW and DDR delta ~0 mW with 0% missed 60 Hz frames.
//   2. Thermal gate: halts TPU dispatch at Android thermal status >= 2 (MODERATE+).
//   3. Combat lock: zero TPU NPC dispatches while arena combat is active.
//   4. Proximity pre-warm + cancellation: begins async dispatch at radius <= 4.5
//      units (before interact radius 2.0) and cancels if the party walks past 5.5.
//   5. Canon & save authority: NEVER overrides RequiredStory / Unresolved /
//      QuestOutcome / Recent memory lines (memoryDialogue() always wins), NEVER
//      mutates RTNPC / RTCUST / RTNPCMEM / RTCHAT save state, and degrades
//      instantly to deterministic authored lines when TPU is unavailable.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include "conversations.h"
#include "npc_memory.h"
#include "worcester_npcs.h"

namespace ramen {

inline constexpr int kNpcBrainTokens = 16;
inline constexpr int kNpcBrainTokenDim = 64;
inline constexpr int kNpcBrainInputFloats = kNpcBrainTokens * kNpcBrainTokenDim; // 1024
inline constexpr int kNpcBrainDialogueCount = 512;
inline constexpr int kNpcBrainToneCount = 6;
inline constexpr int kNpcBrainMoodCount = 5;
inline constexpr int kNpcBrainProsodyCount = 4;
inline constexpr int kNpcBrainCulinaryCount = 16;
inline constexpr int kNpcBrainGossipCount = 9;
inline constexpr int kNpcBrainOutputFloats =
    kNpcBrainDialogueCount + kNpcBrainToneCount + kNpcBrainMoodCount +
    kNpcBrainProsodyCount + kNpcBrainCulinaryCount + kNpcBrainGossipCount; // 552
inline constexpr int kNpcBrainSpeakerSlots = 64;

// Canonical speaker slot assignment matching train_and_export_npc_brain_1b.py:
//   0..8   : 9 NpcId roster NPCs (worcester_npcs.h)
//   9..14  : 6 NpcChats speakers (conversations.h)
//   15..52 : 38 Walkup speakers (walkup_speakers.h)
//   53     : Mabel (customer.h)
//   54..59 : 6 Technocopia researchers
//   60     : Stuggle Brother
//   61..63 : Reserved ambient Worcester slots
inline int npcBrainSlotForRoster(NpcId id) {
  const int v = static_cast<int>(id);
  return (v >= 0 && v < kNpcCount) ? v : -1;
}
inline int npcBrainSlotForChat(int chatSpeaker) {
  return (chatSpeaker >= 0 && chatSpeaker < kChatSpeakers) ? (9 + chatSpeaker) : -1;
}
inline int npcBrainSlotForWalkup(int walkupIndex) {
  return (walkupIndex >= 0 && walkupIndex < 38) ? (15 + walkupIndex) : -1;
}
inline constexpr int kNpcBrainSlotMabel = 53;
inline constexpr int kNpcBrainSlotStuggle = 60;

// Compact immutable snapshot of live world/NPC state encoded into [16, 64] float32.
struct NpcBrainContext {
  int speakerSlot{-1};         // 0..63
  int speakerTier{0};          // 0..3 (NpcMemoryTier)
  int areaIdx{0};              // 0..9
  bool areaLiberated{false};
  int familiarity{0};          // 0..10
  int trust{5};                // 0..10
  int respect{5};              // 0..10
  int resentment{0};           // 0..10
  int mood{0};                 // -2..+2
  std::uint32_t knownFacts{0}; // 16-bit NpcFact mask
  std::uint32_t rumoredFacts{0};
  int clockHour{8};            // 0..23
  int clockMinute{0};          // 0..59
  int worldDay{1};             // 1..
  int weatherPhase{0};         // 0=Clear, 1=Gathering, 2=Rain, 3=Easing
  float wetness{0.f};          // 0..1
  bool outdoors{true};
  int playerCount{1};          // 1..4
  bool scooterMounted{false};
  bool goldenVictory{false};
  float bossProgressRatio{0.f}; // 0..1
  int culinaryTag{0};          // 0=none, 1=chintan_shio, 2=rich_broth, 3=high_grade, 4=low_grade
  float bowlClarity{0.5f};     // 0..1
  float bowlSalinity{0.5f};    // 0..1
  float bowlGrade{0.5f};       // 0..1
  int variationPhase{0};       // 0..47 (e.g. talk counter / visit index)
};

// Deterministic [16, 64] float32 encoder matching train_and_export_npc_brain_1b.py.
inline void encodeNpcBrainInput(const NpcBrainContext& ctx,
                                std::array<float, kNpcBrainInputFloats>& out) {
  out.fill(0.f);
  auto at = [&](int tok, int dim) -> float& {
    return out[static_cast<std::size_t>(tok * kNpcBrainTokenDim + dim)];
  };

  const int slot = std::clamp(ctx.speakerSlot, 0, kNpcBrainSpeakerSlots - 1);
  const int aidx = std::clamp(ctx.areaIdx, 0, 9);
  const float fam = std::clamp(static_cast<float>(ctx.familiarity) / 10.f, 0.f, 1.f);
  const float tru = std::clamp(static_cast<float>(ctx.trust) / 10.f, 0.f, 1.f);
  const float res = std::clamp(static_cast<float>(ctx.respect) / 10.f, 0.f, 1.f);
  const float rsn = std::clamp(static_cast<float>(ctx.resentment) / 10.f, 0.f, 1.f);
  const float md = std::clamp(static_cast<float>(ctx.mood) / 2.f, -1.f, 1.f);
  const float wet = std::clamp(ctx.wetness, 0.f, 1.f);

  // Token 0: Speaker one-hot
  at(0, slot) = 1.f;

  // Token 1: Speaker tier, relationship, mood, speaker area
  at(1, 0) = std::clamp(static_cast<float>(ctx.speakerTier) / 3.f, 0.f, 1.f);
  at(1, 1) = fam;
  at(1, 2) = tru;
  at(1, 3) = res;
  at(1, 4) = rsn;
  at(1, 5) = md;
  at(1, 6 + aidx) = 1.f;

  // Token 2: Known facts (0..15) + Rumored facts (16..31)
  for (int b = 0; b < 16; ++b) {
    const std::uint32_t bit = 1u << static_cast<unsigned>(b);
    at(2, b) = (ctx.knownFacts & bit) ? 1.f : 0.f;
    at(2, 16 + b) = (ctx.rumoredFacts & bit) ? 1.f : 0.f;
  }

  // Token 3: Relationship/weather/time/culinary nuance + fine variation bucket
  const int relPref = (ctx.resentment >= 7) ? 3 : (ctx.trust >= 7 ? 2 : (ctx.trust <= 3 ? 1 : 0));
  const int weatherPref = (ctx.weatherPhase == 2 || wet >= 0.5f) ? 2 : (ctx.weatherPhase == 0 ? 1 : 0);
  const int timePref = (ctx.clockHour < 12) ? 1 : (ctx.clockHour < 17 ? 2 : 3);
  const int ctag = std::clamp(ctx.culinaryTag, 0, 4);
  at(3, 0) = ctx.areaLiberated ? 1.f : 0.f;
  at(3, 1) = static_cast<float>(relPref) / 3.f;
  at(3, 2) = static_cast<float>(weatherPref) / 2.f;
  at(3, 3) = static_cast<float>(timePref) / 3.f;
  at(3, 4) = static_cast<float>(ctag) / 4.f;
  at(3, 5 + ((ctx.variationPhase % 48 + 48) % 48)) = 1.f;

  // Token 4: Area one-hot, liberation, WorldClock (sin/cos hour, day), Weather
  at(4, aidx) = 1.f;
  at(4, 10) = ctx.areaLiberated ? 1.f : 0.f;
  const float hourF = static_cast<float>(std::clamp(ctx.clockHour, 0, 23)) +
                      static_cast<float>(std::clamp(ctx.clockMinute, 0, 59)) / 60.f;
  constexpr float kTwoPi = 6.2831853071795864769f;
  at(4, 11) = std::sin(kTwoPi * hourF / 24.f);
  at(4, 12) = std::cos(kTwoPi * hourF / 24.f);
  at(4, 13) = std::clamp(static_cast<float>(ctx.worldDay % 30) / 30.f, 0.f, 1.f);
  at(4, 14 + std::clamp(ctx.weatherPhase, 0, 3)) = 1.f;
  at(4, 18) = wet;
  at(4, 19) = ctx.outdoors ? 1.f : 0.f;

  // Token 5: Party & Combat state
  const int pc = std::clamp(ctx.playerCount, 1, 4);
  at(5, pc - 1) = 1.f;
  at(5, 4) = ctx.scooterMounted ? 1.f : 0.f;
  at(5, 5) = ctx.goldenVictory ? 1.f : 0.f;
  at(5, 6) = std::clamp(ctx.bossProgressRatio, 0.f, 1.f);

  // Token 6: Culinary / Bowl state
  at(6, ctag) = 1.f;
  at(6, 8) = std::clamp(ctx.bowlClarity, 0.f, 1.f);
  at(6, 9) = std::clamp(ctx.bowlSalinity, 0.f, 1.f);
  at(6, 10) = std::clamp(ctx.bowlGrade, 0.f, 1.f);

  // Tokens 7..15: 9 district gossip/context slots
  for (int d = 0; d < 9; ++d) {
    const int tok = 7 + d;
    at(tok, d) = 1.f;
    at(tok, 9) = (d == aidx) ? 1.f : 0.f;
    at(tok, 10) = (ctx.areaLiberated && d == aidx) ? 1.f : 0.f;
    at(tok, 11) = (d == aidx) ? wet : 0.f;
    at(tok, 12) = (d == aidx) ? fam : 0.25f;
  }
}

// Metadata for one dialogue bank entry used during CPU-side canon masking.
struct NpcBrainBankMeta {
  int speakerSlot{-1};
  int areaIdx{0};
  bool liberatedOnly{false};
};

// Decoded, bounded advisory output from the TPU Social Brain.
// Purely advisory: NEVER mutates save state or overrides authoritative story lines.
struct NpcBrainDecision {
  bool valid{false};
  int dialogueId{-1};            // 0..511, or -1 if no masked candidate valid
  float dialogueScore{0.f};
  BubbleTone tone{BubbleTone::Neutral};
  int moodShift{0};              // -2..+2
  float pitchScale{1.f};         // clamped [0.80, 1.25]
  float speedScale{1.f};         // clamped [0.80, 1.25]
  float warmth{0.5f};            // clamped [0.00, 1.00]
  float emphasis{0.3f};          // clamped [0.00, 1.00]
  int culinaryClass{0};          // 0..15
  int gossipDistrict{0};         // 0..8
};

// Canon-safe CPU mask & argmax over the 552-float TPU output (<5 us on ARM64).
// Enforces:
//   - Hard speaker match (an NPC never speaks another character's line).
//   - Hard liberation gate (liberated lines never leak before liberation).
//   - Recent-line cooldown penalty (prevents immediate repeats).
//   - Authoritative memoryDialogue() priority protection: if an authoritative
//     non-Ambient memory line is active, the TPU never overrides it.
inline NpcBrainDecision decodeNpcBrainOutput(
    const std::array<float, kNpcBrainOutputFloats>& raw,
    const NpcBrainContext& ctx,
    const NpcBrainBankMeta* bankMeta,
    int bankCount,
    const std::array<int, 4>& recentDialogueIds,
    bool authoritativeMemoryLineActive) {
  NpcBrainDecision dec;
  if (authoritativeMemoryLineActive || bankMeta == nullptr || bankCount <= 0) {
    return dec;
  }
  const int count = std::min(bankCount, kNpcBrainDialogueCount);
  int bestId = -1;
  float bestScore = -1e30f;

  for (int i = 0; i < count; ++i) {
    const auto& m = bankMeta[i];
    if (m.speakerSlot != ctx.speakerSlot) continue;
    if (m.liberatedOnly && !ctx.areaLiberated) continue;
    float s = raw[static_cast<std::size_t>(i)];
    if (!std::isfinite(s)) continue;
    // Soft cooldown penalty for recently spoken lines so dialogue stays fresh
    for (int r : recentDialogueIds) {
      if (r == i) { s -= 6.0f; break; }
    }
    if (s > bestScore) {
      bestScore = s;
      bestId = i;
    }
  }
  if (bestId < 0) return dec;

  auto argmaxSlice = [&](int offset, int len) -> int {
    int bi = 0;
    float bv = -1e30f;
    for (int k = 0; k < len; ++k) {
      const float v = raw[static_cast<std::size_t>(offset + k)];
      if (std::isfinite(v) && v > bv) { bv = v; bi = k; }
    }
    return bi;
  };

  dec.valid = true;
  dec.dialogueId = bestId;
  dec.dialogueScore = bestScore;
  dec.tone = static_cast<BubbleTone>(argmaxSlice(kNpcBrainDialogueCount, kNpcBrainToneCount));
  dec.moodShift = argmaxSlice(518, kNpcBrainMoodCount) - 2;
  dec.pitchScale = std::clamp(std::isfinite(raw[523]) ? raw[523] : 1.f, 0.80f, 1.25f);
  dec.speedScale = std::clamp(std::isfinite(raw[524]) ? raw[524] : 1.f, 0.80f, 1.25f);
  dec.warmth = std::clamp(std::isfinite(raw[525]) ? raw[525] : 0.5f, 0.0f, 1.0f);
  dec.emphasis = std::clamp(std::isfinite(raw[526]) ? raw[526] : 0.3f, 0.0f, 1.0f);
  dec.culinaryClass = argmaxSlice(527, kNpcBrainCulinaryCount);
  dec.gossipDistrict = argmaxSlice(543, kNpcBrainGossipCount);
  return dec;
}

// ============================================================================
// Tensor G5 Power-Envelope & Proximity Pre-Warm Governor
// ============================================================================
// Enforces the measured Pixel 10 Pro XL ODPM budget:
//   - Burst interval >= 250 ms (<= 4 Hz max sustained; keeps TPU rail < 25 mW
//     and DDR delta ~0 mW while allowing whole-core rail shut-off between bursts).
//   - Combat lock: 0 dispatches during live boss combat (0.0 mW TPU rail).
//   - Thermal gate: pauses TPU dispatch at Android thermal status >= 2.
//   - Proximity pre-warm: triggers async dispatch at <= 4.5 units (before talk
//     radius 2.0), cancels if party walks > 5.5 units away.
enum class NpcTpuDispatchAction : std::uint8_t {
  Idle = 0,
  StartPrewarm = 1,
  KeepPending = 2,
  CancelPending = 3,
  UseCached = 4,
  FallbackDeterministic = 5,
};

struct NpcTpuPowerBudget {
  std::uint64_t minDispatchIntervalMs{250}; // <= 4 Hz sustained burst cap
  int maxThermalStatus{1};                  // 0=NONE, 1=LIGHT allowed; >=2 throttles off
  float prewarmRadius{4.5f};                // start async job before talk radius (2.0)
  float cancelRadius{5.5f};                 // hysteresis cancel radius
  std::uint64_t cacheTtlMs{8000};           // cached pre-warmed line lifetime
  std::uint64_t maxRunLatencyMs{50};        // hard watchdog (G5 runs in ~1-3 ms)
};

struct NpcTpuGovernorState {
  std::uint64_t lastDispatchMs{0};
  bool hasDispatchedOnce{false};
  bool jobPending{false};
  int pendingSpeakerSlot{-1};
  std::uint64_t pendingStartMs{0};

  bool hasCached{false};
  int cachedSpeakerSlot{-1};
  std::uint64_t cachedAtMs{0};
  NpcBrainDecision cachedDecision{};

  // Telemetry counters (diagnostic only, never persisted)
  std::uint64_t dispatchesAllowed{0};
  std::uint64_t dispatchesBlockedCombat{0};
  std::uint64_t dispatchesBlockedThermal{0};
  std::uint64_t dispatchesBlockedRateLimit{0};
  std::uint64_t prewarmsCancelled{0};
  std::uint64_t fallbacksUsed{0};
};

inline NpcTpuDispatchAction stepNpcTpuGovernor(
    NpcTpuGovernorState& st,
    const NpcTpuPowerBudget& budget,
    std::uint64_t nowMs,
    bool tpuAvailable,
    bool inActiveCombat,
    int thermalStatus,
    int nearestSpeakerSlot,
    float nearestDistance) {
  // 1. Hardware unavailable -> deterministic fallback
  if (!tpuAvailable) {
    if (st.jobPending) { st.jobPending = false; st.pendingSpeakerSlot = -1; st.prewarmsCancelled++; }
    st.fallbacksUsed++;
    return NpcTpuDispatchAction::FallbackDeterministic;
  }

  // 2. Active boss combat -> lock TPU rail completely idle (0.0 mW)
  if (inActiveCombat) {
    if (st.jobPending) { st.jobPending = false; st.pendingSpeakerSlot = -1; st.prewarmsCancelled++; }
    st.dispatchesBlockedCombat++;
    return NpcTpuDispatchAction::Idle;
  }

  // 3. Thermal envelope guard (Android PowerManager thermal status >= 2)
  if (thermalStatus > budget.maxThermalStatus) {
    if (st.jobPending) { st.jobPending = false; st.pendingSpeakerSlot = -1; st.prewarmsCancelled++; }
    st.dispatchesBlockedThermal++;
    return NpcTpuDispatchAction::FallbackDeterministic;
  }

  // 4. Pending job check (cancel if player walked past hysteresis radius or watchdog expired)
  if (st.jobPending) {
    const bool walkedAway = (nearestSpeakerSlot != st.pendingSpeakerSlot) ||
                            (nearestDistance > budget.cancelRadius);
    const bool timedOut = (nowMs >= st.pendingStartMs) &&
                          (nowMs - st.pendingStartMs > budget.maxRunLatencyMs);
    if (walkedAway || timedOut) {
      st.jobPending = false;
      st.pendingSpeakerSlot = -1;
      st.prewarmsCancelled++;
      return NpcTpuDispatchAction::CancelPending;
    }
    return NpcTpuDispatchAction::KeepPending;
  }

  // 5. No speaker within pre-warm radius -> rail stays idle
  if (nearestSpeakerSlot < 0 || nearestSpeakerSlot >= kNpcBrainSpeakerSlots ||
      nearestDistance > budget.prewarmRadius) {
    return NpcTpuDispatchAction::Idle;
  }

  // 6. Valid fresh cached decision for this speaker -> reuse without waking TPU
  if (st.hasCached && st.cachedSpeakerSlot == nearestSpeakerSlot &&
      nowMs >= st.cachedAtMs && (nowMs - st.cachedAtMs) <= budget.cacheTtlMs &&
      st.cachedDecision.valid) {
    return NpcTpuDispatchAction::UseCached;
  }

  // 7. Burst rate-limit guard (protects <25 mW average TPU rail envelope)
  if (st.hasDispatchedOnce && nowMs >= st.lastDispatchMs &&
      (nowMs - st.lastDispatchMs) < budget.minDispatchIntervalMs) {
    st.dispatchesBlockedRateLimit++;
    return NpcTpuDispatchAction::Idle;
  }

  // 8. Admit async TPU pre-warm burst
  st.hasDispatchedOnce = true;
  st.lastDispatchMs = nowMs;
  st.jobPending = true;
  st.pendingSpeakerSlot = nearestSpeakerSlot;
  st.pendingStartMs = nowMs;
  st.dispatchesAllowed++;
  return NpcTpuDispatchAction::StartPrewarm;
}

inline void completeNpcTpuJob(NpcTpuGovernorState& st, int speakerSlot,
                              std::uint64_t nowMs, const NpcBrainDecision& decision) {
  if (!st.jobPending || st.pendingSpeakerSlot != speakerSlot) return;
  st.jobPending = false;
  st.pendingSpeakerSlot = -1;
  st.hasCached = decision.valid;
  st.cachedSpeakerSlot = decision.valid ? speakerSlot : -1;
  st.cachedAtMs = nowMs;
  st.cachedDecision = decision;
}

} // namespace ramen
