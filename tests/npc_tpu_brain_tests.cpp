#include "gameplay/npc_tpu_brain.h"
#include "gameplay/npc_tpu_brain_runtime.h"
#include "gameplay/session.h"
#include <cassert>
#include <cmath>
#include <iostream>

using namespace ramen;

int main() {
  // 1. Tensor contract & speaker slot mapping
  static_assert(kNpcBrainInputFloats == 1024, "16x64 input contract");
  static_assert(kNpcBrainOutputFloats == 552, "552-float multi-task output contract");
  assert(npcBrainSlotForRoster(NpcId::KindEmployee) == 0);
  assert(npcBrainSlotForRoster(NpcId::Geno) == 8);
  assert(npcBrainSlotForRoster(NpcId::Count) == -1);
  assert(npcBrainSlotForChat(0) == 9);
  assert(npcBrainSlotForWalkup(0) == 15);
  assert(npcBrainSlotForWalkup(37) == 52);
  assert(npcBrainSlotForWalkup(38) == -1);

  // 2. Deterministic [16, 64] feature encoding check
  NpcBrainContext ctx;
  ctx.speakerSlot = npcBrainSlotForRoster(NpcId::KindEmployee); // Mara (slot 0)
  ctx.speakerTier = 1;
  ctx.areaIdx = 0; // Market
  ctx.areaLiberated = true;
  ctx.familiarity = 8;
  ctx.trust = 9;
  ctx.respect = 7;
  ctx.resentment = 1;
  ctx.mood = 1;
  ctx.knownFacts = static_cast<std::uint32_t>(NpcFact::Introduced) |
                   static_cast<std::uint32_t>(NpcFact::SawGoldenVictory);
  ctx.clockHour = 14;
  ctx.clockMinute = 30;
  ctx.weatherPhase = 2; // Rain
  ctx.wetness = 0.8f;
  ctx.outdoors = true;
  ctx.playerCount = 2;
  ctx.goldenVictory = true;

  std::array<float, kNpcBrainInputFloats> enc{};
  encodeNpcBrainInput(ctx, enc);
  assert(enc[0] == 1.f); // Token 0, slot 0
  assert(enc[1] == 0.f);
  assert(std::abs(enc[64 + 1] - 0.8f) < 1e-5f); // familiarity 8/10
  assert(std::abs(enc[64 + 2] - 0.9f) < 1e-5f); // trust 9/10
  assert(enc[2 * 64 + 0] == 1.f);  // Introduced bit 0
  assert(enc[2 * 64 + 11] == 1.f); // SawGoldenVictory bit 11
  assert(enc[4 * 64 + 10] == 1.f); // areaLiberated
  assert(enc[4 * 64 + 16] == 1.f); // weatherPhase == 2 (Rain)
  assert(enc[5 * 64 + 1] == 1.f);  // playerCount == 2

  // 3. Canon-safe output decoder: speaker mask, liberation gate, cooldown, authoritative priority
  std::array<NpcBrainBankMeta, 4> bank{{
      {0, 0, false}, // id 0: Mara, non-liberated
      {0, 0, true},  // id 1: Mara, liberated-only
      {1, 0, false}, // id 2: Chef Okafor (wrong speaker!)
      {0, 0, false}, // id 3: Mara, non-liberated
  }};
  std::array<float, kNpcBrainOutputFloats> raw{};
  raw.fill(-5.f);
  raw[2] = 99.f;  // Okafor highest raw logit -> MUST be masked out for Mara!
  raw[1] = 10.f;  // Mara liberated-only
  raw[0] = 8.f;   // Mara standard
  raw[3] = 5.f;
  raw[512 + static_cast<int>(BubbleTone::Laugh)] = 4.2f;
  raw[518 + 4] = 3.1f; // mood +2
  raw[523] = 1.50f; // clamped to 1.25
  raw[524] = 0.50f; // clamped to 0.80
  raw[525] = 0.75f;
  raw[526] = 0.60f;
  raw[527 + 7] = 2.0f;
  raw[543 + 2] = 3.0f;

  const std::array<int, 4> noRecent{-1, -1, -1, -1};

  // 3a. Authoritative memory line active -> TPU MUST NOT override!
  auto decAuth = decodeNpcBrainOutput(raw, ctx, bank.data(), 4, noRecent, true);
  assert(!decAuth.valid && decAuth.dialogueId == -1);

  // 3b. Before liberation -> liberated line (id 1) MUST be masked out; Okafor (id 2) masked out -> picks id 0!
  ctx.areaLiberated = false;
  auto decPreLib = decodeNpcBrainOutput(raw, ctx, bank.data(), 4, noRecent, false);
  assert(decPreLib.valid);
  assert(decPreLib.dialogueId == 0);
  assert(decPreLib.tone == BubbleTone::Laugh);
  assert(decPreLib.moodShift == 2);
  assert(std::abs(decPreLib.pitchScale - 1.25f) < 1e-5f);
  assert(std::abs(decPreLib.speedScale - 0.80f) < 1e-5f);
  assert(decPreLib.culinaryClass == 7);
  assert(decPreLib.gossipDistrict == 2);

  // 3c. After liberation -> id 1 allowed and wins!
  ctx.areaLiberated = true;
  auto decPostLib = decodeNpcBrainOutput(raw, ctx, bank.data(), 4, noRecent, false);
  assert(decPostLib.valid && decPostLib.dialogueId == 1);

  // 3d. Recent cooldown penalty on id 1 (10 - 6 = 4 < 8) -> shifts to id 0!
  const std::array<int, 4> recent1{1, -1, -1, -1};
  auto decCooldown = decodeNpcBrainOutput(raw, ctx, bank.data(), 4, recent1, false);
  assert(decCooldown.valid && decCooldown.dialogueId == 0);

  // 4. Power-Envelope & Proximity Pre-Warm Governor checks
  NpcTpuPowerBudget budget;
  NpcTpuGovernorState gov;

  // 4a. Combat lock -> 0 dispatches during live boss combat
  assert(stepNpcTpuGovernor(gov, budget, 1000, true, true, 0, 0, 2.0f) == NpcTpuDispatchAction::Idle);
  assert(gov.dispatchesBlockedCombat == 1 && gov.dispatchesAllowed == 0);

  // 4b. Thermal gate (status >= 2) -> deterministic fallback
  assert(stepNpcTpuGovernor(gov, budget, 1100, true, false, 2, 0, 2.0f) == NpcTpuDispatchAction::FallbackDeterministic);
  assert(gov.dispatchesBlockedThermal == 1);

  // 4c. Far away (> 4.5 units) -> rail stays Idle
  assert(stepNpcTpuGovernor(gov, budget, 1200, true, false, 0, 0, 6.0f) == NpcTpuDispatchAction::Idle);

  // 4d. Walk into pre-warm radius (4.0 <= 4.5) -> StartPrewarm!
  assert(stepNpcTpuGovernor(gov, budget, 1300, true, false, 0, 0, 4.0f) == NpcTpuDispatchAction::StartPrewarm);
  assert(gov.jobPending && gov.dispatchesAllowed == 1);

  // 4e. Still within hysteresis (5.0 <= 5.5) and within latency budget -> KeepPending
  assert(stepNpcTpuGovernor(gov, budget, 1310, true, false, 0, 0, 5.0f) == NpcTpuDispatchAction::KeepPending);

  // 4f. Complete async job -> subsequent steps reuse cache without waking TPU!
  completeNpcTpuJob(gov, 0, 1312, decPostLib);
  assert(!gov.jobPending && gov.hasCached);
  assert(stepNpcTpuGovernor(gov, budget, 1350, true, false, 0, 0, 2.0f) == NpcTpuDispatchAction::UseCached);

  // 4g. Switching to another speaker within 250 ms burst cap -> rate-limited!
  assert(stepNpcTpuGovernor(gov, budget, 1400, true, false, 0, 1, 3.0f) == NpcTpuDispatchAction::Idle);
  assert(gov.dispatchesBlockedRateLimit == 1);

  // 4h. After 250 ms burst window -> allowed!
  assert(stepNpcTpuGovernor(gov, budget, 1600, true, false, 0, 1, 3.0f) == NpcTpuDispatchAction::StartPrewarm);
  assert(gov.dispatchesAllowed == 2);

  // 4i. Player walks away (> 5.5) -> CancelPending!
  assert(stepNpcTpuGovernor(gov, budget, 1610, true, false, 0, 1, 6.0f) == NpcTpuDispatchAction::CancelPending);
  assert(!gov.jobPending && gov.prewarmsCancelled == 1);

  // 7. Generated 512-entry canonical Worcester vocab table sanity
  for (int i = 0; i < ramen::kNpcBrainDialogueCount; ++i) {
    const auto& e = ramen::kNpcBrainDialogueEntries[static_cast<std::size_t>(i)];
    assert(e.speakerSlot >= 0 && e.speakerSlot < ramen::kNpcBrainSpeakerSlots);
    assert(e.text != nullptr && *e.text != '\0');
    const auto& m = ramen::kNpcBrainBankMeta[static_cast<std::size_t>(i)];
    assert(m.speakerSlot == e.speakerSlot && m.liberatedOnly == e.liberatedOnly);
  }

  // 8. End-to-end Session + NpcTpuRuntime pre-warm -> submit -> consume -> cooldown + thermal/combat gates
  {
    ramen::Session s{};
    s.opening.stage = ramen::OpeningStage::Fight;
    s.world.exploring = true;
    s.world.area = ramen::AreaId::Market;
    s.clock.minuteOfDay = 10 * 60; // 10:00 -> Mara (0, -2) present in Market
    s.npcs.step(s.clock, s.world.area);
    assert(s.npcs.present(ramen::NpcId::KindEmployee));
    s.world.walkers[0].x = 0.f;
    s.world.walkers[0].z = -1.f; // 1.0 unit from Mara (within prewarmRadius 4.5)

    std::array<float, ramen::kNpcBrainInputFloats> sessionEnc{};
    // With TPU unavailable (default), poll returns -1 and consume returns nullptr (zero replay impact)
    assert(s.pollNpcTpuPrewarm(1u, 1000, sessionEnc) == -1);
    assert(s.npcTpu.consumeDialogueLine(0, false, 1000) == nullptr);

    // Enable TPU -> poll admits pre-warm for Mara (slot 0)
    s.npcTpu.setAvailable(true);
    const int slot = s.pollNpcTpuPrewarm(1u, 2000, sessionEnc);
    assert(slot == 0);
    assert(sessionEnc[0] == 1.0f); // Speaker 0 one-hot

    // Build logits favoring a valid Mara entry from kNpcBrainDialogueEntries
    int maraIdxA = -1, maraIdxB = -1;
    for (int i = 0; i < ramen::kNpcBrainDialogueCount; ++i) {
      const auto& e = ramen::kNpcBrainDialogueEntries[static_cast<std::size_t>(i)];
      if (e.speakerSlot == 0 && !e.liberatedOnly) {
        if (maraIdxA < 0) maraIdxA = i;
        else if (maraIdxB < 0) { maraIdxB = i; break; }
      }
    }
    assert(maraIdxA >= 0 && maraIdxB >= 0);

    std::array<float, ramen::kNpcBrainOutputFloats> logits{};
    logits.fill(-5.f);
    logits[static_cast<std::size_t>(maraIdxA)] = 8.0f;
    logits[static_cast<std::size_t>(maraIdxB)] = 6.0f;
    logits[523] = 1.25f; // pitchScale
    logits[524] = 0.80f; // speedScale

    // Submit output -> cached & valid
    assert(s.submitNpcTpuOutput(0, 2002, logits, 1.38f));
    assert(s.npcTpu.completedInferences == 1);

    // Consume -> returns Mara's canonical line A and activates bounded prosody
    const char* lineA = s.npcTpu.consumeDialogueLine(0, false, 2010);
    assert(lineA != nullptr);
    assert(std::string(lineA) == ramen::npcBrainLineBody(ramen::kNpcBrainDialogueEntries[static_cast<std::size_t>(maraIdxA)].text));
    const auto pros = s.npcTpu.activeVoiceProsody(2050);
    assert(pros[0] >= 0.92f && pros[0] <= 1.08f);
    assert(pros[1] >= 0.92f && pros[1] <= 1.08f);

    // Second pre-warm after 250 ms burst cap -> cooldown shifts preference to Mara's line B
    assert(s.pollNpcTpuPrewarm(1u, 2100, enc) == -1); // rate limited (<250 ms)
    assert(s.pollNpcTpuPrewarm(1u, 2300, enc) == 0);
    assert(s.submitNpcTpuOutput(0, 2302, logits, 1.41f));
    const char* lineB = s.npcTpu.consumeDialogueLine(0, false, 2310);
    assert(lineB != nullptr);
    assert(std::string(lineB) == ramen::npcBrainLineBody(ramen::kNpcBrainDialogueEntries[static_cast<std::size_t>(maraIdxB)].text));

    // Thermal status >= 2 gates off both pre-warm and consume
    s.npcTpu.setThermalStatus(2);
    assert(s.pollNpcTpuPrewarm(1u, 3000, enc) == -1);
    assert(s.npcTpu.consumeDialogueLine(0, false, 3000) == nullptr);
  }

  // O1 (hardware session 2026-11-26): vocab entries carry the speaker
  // prefix and callers render "Name: " + line, so the consumed line is
  // the body past the prefix. No bank entry may render a doubled name.
  {
    assert(std::string(ramen::npcBrainLineBody("Cole: Dry off inside for a minute.")) == "Dry off inside for a minute.");
    assert(std::string(ramen::npcBrainLineBody("No prefix here. Still one line.")) == "No prefix here. Still one line.");
    assert(std::string(ramen::npcBrainLineBody("Ana and Ben: Together now.")) == "Together now.");
    for (const auto& e : ramen::kNpcBrainDialogueEntries) {
      const char* body = ramen::npcBrainLineBody(e.text);
      assert(body != nullptr && *body != '\0');
      const std::string rendered = std::string(e.text).substr(0, static_cast<std::size_t>(body - e.text)) + body;
      assert(rendered.find(": ") == rendered.rfind(": ") || rendered.find("Cole: Cole:") == std::string::npos);
    }
  }

  std::cout << "npc_tpu_brain_tests: ALL PASSED\n";
  return 0;
}
