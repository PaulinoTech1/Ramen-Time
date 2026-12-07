// Live session runtime bridge for Option 1B (Tensor G5 SRAM-resident NPC Social Brain).
//
// Transient only: NEVER persisted to any save record (RTNPC, RTCUST, RTNPCMEM, RTCHAT,
// RTWORLD stay 100% untouched). When tpuAvailable==false (non-Tensor phones, host tests,
// deterministic replays), consumeDialogueLine() returns nullptr in a single branch so
// gameplay output and replay hashes stay bit-for-bit identical.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include "npc_tpu_brain.h"
#include "npc_tpu_brain_vocab.h"
#include "party_address.h"

namespace ramen {

// Vocab dialogue entries carry their speaker prefix ("Cole: ...") because
// the bank is also the training/eval corpus. Callers render
// "Name: " + line, so consumeDialogueLine returns the body past the
// prefix; returning the raw entry doubled the name on device
// ("Cole: Cole: ...", hardware finding O1, 2026-11-26). The prefix is
// the text before the first ": " when it reads as a name (no sentence
// punctuation, bounded length); anything else returns unchanged.
inline const char* npcBrainLineBody(const char* text) {
  if (text == nullptr) return nullptr;
  for (int i = 0; text[i] != '\0' && i < 48; ++i) {
    if (text[i] == '.' || text[i] == '!' || text[i] == '?') return text;
    if (text[i] == ':' && text[i + 1] == ' ') return text + i + 2;
  }
  return text;
}

struct NpcTpuRuntime {
  bool tpuAvailable{false};
  int thermalStatus{0}; // Android PowerManager thermal status (0=NONE..6=SHUTDOWN)
  std::uint64_t lastPollMs{0};
  NpcTpuPowerBudget budget{};
  NpcTpuGovernorState gov{};

  // In-flight context snapshot (held while the single async TPU burst runs)
  NpcBrainContext pendingContext{};
  bool pendingContextValid{false};

  // Cooldown ring buffer (prevents immediate repeats across talks)
  std::array<int, 4> recentDialogueIds{{-1, -1, -1, -1}};
  int recentCursor{0};

  // Active dialogue advisory metadata (for optional VoiceSpeaker prosody / diagnostics)
  NpcBrainDecision activeDecision{};
  std::uint64_t activeDecisionMs{0};

  // Diagnostic counters (never saved)
  std::uint64_t completedInferences{0};
  std::uint64_t dialogueLinesServed{0};
  float lastLatencyMs{0.f};

  void setAvailable(bool available) {
    tpuAvailable = available;
    if (!available) {
      gov.jobPending = false;
      gov.pendingSpeakerSlot = -1;
      gov.hasCached = false;
      gov.cachedSpeakerSlot = -1;
      pendingContextValid = false;
    }
  }

  void setThermalStatus(int status) {
    thermalStatus = std::clamp(status, 0, 6);
    if (thermalStatus > budget.maxThermalStatus) {
      gov.jobPending = false;
      gov.pendingSpeakerSlot = -1;
      pendingContextValid = false;
    }
  }

  // Admits a bounded, proximity-gated, non-combat, thermally-safe TPU pre-warm burst.
  // Returns true and fills outInput [16, 64] only when the governor transitions to StartPrewarm.
  bool tryStartPrewarm(
      std::uint64_t nowMs,
      bool inActiveCombat,
      int nearestSpeakerSlot,
      float nearestDistance,
      const NpcBrainContext& ctx,
      std::array<float, kNpcBrainInputFloats>& outInput) {
    lastPollMs = nowMs;
    const auto action = stepNpcTpuGovernor(
        gov, budget, nowMs, tpuAvailable, inActiveCombat, thermalStatus,
        nearestSpeakerSlot, nearestDistance);
    if (action == NpcTpuDispatchAction::CancelPending) {
      pendingContextValid = false;
      return false;
    }
    if (action != NpcTpuDispatchAction::StartPrewarm) {
      return false;
    }
    pendingContext = ctx;
    pendingContextValid = true;
    encodeNpcBrainInput(ctx, outInput);
    return true;
  }

  // Receives the 552-float TPU output from the background NPU worker thread, applies
  // hard CPU canon/speaker/liberation/cooldown masks (<5 us), and caches the result.
  bool submitLogits(
      int speakerSlot,
      std::uint64_t nowMs,
      const std::array<float, kNpcBrainOutputFloats>& rawLogits,
      float latencyMs,
      bool authoritativeMemoryLineActive) {
    lastPollMs = nowMs;
    if (!pendingContextValid || !gov.jobPending || gov.pendingSpeakerSlot != speakerSlot) {
      return false;
    }
    const auto dec = decodeNpcBrainOutput(
        rawLogits,
        pendingContext,
        kNpcBrainBankMeta.data(),
        kNpcBrainDialogueCount,
        recentDialogueIds,
        authoritativeMemoryLineActive);
    pendingContextValid = false;
    completeNpcTpuJob(gov, speakerSlot, nowMs, dec);
    completedInferences++;
    if (std::isfinite(latencyMs) && latencyMs >= 0.f) lastLatencyMs = latencyMs;
    return dec.valid;
  }

  // Called on actual NPC talk after authoritative memoryDialogue() and quest overrides
  // have already had first priority. Returns a canon-masked canonical Worcester line
  // belonging to speakerSlot if a fresh pre-warmed TPU decision is ready, else nullptr.
  // Post-ranking party-size agreement filter (PLAY-SOLO-1): rejects lines that presume
  // a group when partySize <= 1 so callers fall back cleanly to deterministic npcs.talk().
  // Input feature partySize stays clamped 1..4 (4 = "4+"), preserving the model contract.
  const char* consumeDialogueLine(int speakerSlot, bool areaLiberated, std::uint64_t nowMs, int partySize = 1) {
    if (!tpuAvailable || thermalStatus > budget.maxThermalStatus) return nullptr;
    if (!gov.hasCached || gov.cachedSpeakerSlot != speakerSlot || !gov.cachedDecision.valid) return nullptr;
    if (nowMs < gov.cachedAtMs || (nowMs - gov.cachedAtMs) > budget.cacheTtlMs) {
      gov.hasCached = false;
      gov.cachedSpeakerSlot = -1;
      return nullptr;
    }
    const int id = gov.cachedDecision.dialogueId;
    if (id < 0 || id >= kNpcBrainDialogueCount) return nullptr;
    const auto& entry = kNpcBrainDialogueEntries[static_cast<std::size_t>(id)];
    if (entry.speakerSlot != speakerSlot) return nullptr;
    if (entry.liberatedOnly && !areaLiberated) return nullptr;
    if (entry.text == nullptr || !*entry.text) return nullptr;
    const char* body = npcBrainLineBody(entry.text);
    if (body == nullptr || !*body) return nullptr;
    if (!npcBrainLinePartyAgrees(body, partySize)) {
      gov.hasCached = false;
      gov.cachedSpeakerSlot = -1;
      return nullptr;
    }

    recentDialogueIds[static_cast<std::size_t>(recentCursor % 4)] = id;
    recentCursor = (recentCursor + 1) % 4;
    activeDecision = gov.cachedDecision;
    activeDecisionMs = nowMs;
    dialogueLinesServed++;
    // Invalidate cache after consumption so the next interaction after cooldown picks a fresh line.
    gov.hasCached = false;
    gov.cachedSpeakerSlot = -1;
    return body;
  }

  // Bounded subtle prosody multipliers around VoiceSpeaker's baseline (rate=1.25x, pitch=1.0).
  // Kept tightly clamped to [0.92, 1.08] so the single-voice identity stays natural.
  // Returns {1.0f, 1.0f} when no recent TPU NPC decision is active.
  std::array<float, 2> activeVoiceProsody(std::uint64_t nowMs) const {
    if (!activeDecision.valid || nowMs < activeDecisionMs || (nowMs - activeDecisionMs) > 6000u) {
      return {1.0f, 1.0f};
    }
    const float rateMul = std::clamp(1.0f + (activeDecision.speedScale - 1.0f) * 0.32f, 0.92f, 1.08f);
    const float pitchMul = std::clamp(1.0f + (activeDecision.pitchScale - 1.0f) * 0.32f, 0.92f, 1.08f);
    return {rateMul, pitchMul};
  }

  std::string statusText() const {
    std::string out = tpuAvailable ? "npcTpu=ready" : "npcTpu=off";
    out += " thermal=" + std::to_string(thermalStatus);
    out += " calls=" + std::to_string(completedInferences);
    out += " served=" + std::to_string(dialogueLinesServed);
    out += " blocked=" + std::to_string(gov.dispatchesBlockedCombat) + "/" +
           std::to_string(gov.dispatchesBlockedThermal) + "/" +
           std::to_string(gov.dispatchesBlockedRateLimit);
    return out;
  }
};

} // namespace ramen
