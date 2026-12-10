// Endgame depth pass 5 (2026-12-10): the ending doors need a human
// present, corrupt transient/durable state fails closed instead of
// overflowing or wedging the ritual, a refused rest moves nothing,
// and the endgame records load canonical payloads only.
#include <climits>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <memory>
#include <string>
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { std::cerr << "FAIL: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
bool has(const std::string& h, const char* n) { return h.find(n) != std::string::npos; }
BossProgress earnedProgress() {
  BossProgress p;
  for (auto& r : p.bosses) {
    r.discovered = r.encountered = r.defeated = true;
    r.bestPhase = 3; r.victoryCount = 1;
  }
  return p;
}
std::unique_ptr<Session> endgameSession() {
  auto s = std::make_unique<Session>();
  s->setCompleteGameMode(true);
  s->opening.stage = OpeningStage::Fight;
  s->bossProgress = earnedProgress();
  s->domain.domainUnlocked = true;
  s->domain.domainActivatedOnFinalGolden = true;
  s->domain.domainLastSpentDay = 1;
  return s;
}
std::string hashed(const char* magic, const std::string& payload) {
  return std::string(magic) + " 1 " + std::to_string(mealHash(payload)) + "\n" + payload;
}
}  // namespace
int main() {
  const BossProgress earned = earnedProgress();
  // 1. Convergence needs its player present; corrupt step count
  // refuses mutating nothing (presence-0 seventh bowl unlocked the
  // Domain for an empty party; steps 99 wedged invalid-incomplete).
  {
    Convergence c; c.stepsDone = 6; DomainState d;
    require(!c.interact(0, 0u, const_cast<BossProgress&>(earned), d),
            "presence-0 seventh bowl refused");
    require(!c.complete && !d.domainUnlocked && c.stepsDone == 6,
            "presence-0 refusal mutates nothing");
    Convergence c2; DomainState d2;
    require(!c2.interact(3, 1u, const_cast<BossProgress&>(earned), d2),
            "absent player cannot offer a bowl");
    Convergence c3; c3.stepsDone = 99; DomainState d3;
    require(!c3.interact(0, 1u, const_cast<BossProgress&>(earned), d3),
            "corrupt stepsDone 99 refused");
    require(c3.stepsDone == 99 && !c3.complete, "corrupt refusal mutates nothing");
    Convergence c4; c4.stepsDone = -3; DomainState d4;
    require(!c4.interact(0, 1u, const_cast<BossProgress&>(earned), d4),
            "negative stepsDone refused");
    // Valid path unchanged: seven bowls, unlock on the seventh.
    Convergence c5; DomainState d5; BossProgress p = earned;
    for (int i = 0; i < 7; ++i) {
      require(c5.interact(0, 1u, p, d5), "valid bowl offered");
      c5.active = false; c5.activePlayer = -1;
    }
    require(c5.complete && d5.domainUnlocked && d5.domainChargeAvailable,
            "seventh bowl still unlocks once");
  }
  // 2. Corrupt dialogue timers close instead of overflowing.
  {
    Convergence c; c.active = true; c.activePlayer = 0; c.dialogueTicks = INT_MIN;
    c.stepInteraction();
    require(!c.active && c.dialogueTicks == 0, "convergence INT_MIN ticks close cleanly");
    SusanoChoice sc; sc.active = true; sc.activePlayer = 0; sc.dialogueTicks = INT_MIN;
    sc.stepChoice();
    require(!sc.active && sc.dialogueTicks == 0, "Susano choice INT_MIN ticks close cleanly");
  }
  // 3. Epilogue corrupt card closes on Confirm; roll call clamps
  // counts to their totals and the ledger percent cannot overflow.
  {
    FifthBowlEpilogue ep; ep.open(); ep.card = INT_MAX;
    std::array<Input, 12> in{}; in[0].connected = true;
    ep.step(in, 1u);
    in[0].interact = true; ep.step(in, 1u);
    require(!ep.active, "corrupt epilogue card closes instead of overflowing");
    WorcesterLedger ledger; ledger.seals = 99; ledger.pigs = INT_MAX;
    require(ledger.completionPercent() >= 0 && ledger.completionPercent() <= 100,
            "ledger percent bounded on corrupt counts");
    const auto roll = ep.cardText(1, makePartyView(1u, 0u), ledger, KaedamaState{}, 0);
    require(has(roll, "Seals: 14/14"), "roll call clamps seals to total");
    require(has(roll, "Pigs: 3/3"), "roll call clamps pigs to total");
  }
  // 4. Domain spend/rest refuse corrupt state; a refused rest
  // moves neither record (sync used to restore the charge anyway).
  {
    DomainState d; d.domainUnlocked = true; d.domainChargeAvailable = true; d.worldDay = -5;
    require(!canUseDomain(d), "corrupt domain state cannot spend");
    require(!spendDomainCharge(d) && d.domainChargeAvailable, "corrupt spend refused, charge kept");
    DomainState d2; d2.domainUnlocked = true; d2.worldDay = -5;
    require(!restForNewDay(d2, true, false, false), "corrupt day rest refused");
    require(d2.worldDay == -5 && !d2.domainChargeAvailable, "corrupt rest mutates nothing");
    DomainState d3; d3.domainUnlocked = true; d3.worldDay = 1; d3.domainLastSpentDay = 1;
    WorldClock clock; clock.day = 5;
    require(!restAtCounter(d3, clock, false, false, false), "rest away from counter refused");
    require(d3.worldDay == 1 && !d3.domainChargeAvailable && clock.day == 5,
            "refused rest moves neither record");
    require(restAtCounter(d3, clock, true, false, false), "valid rest still works");
    require(d3.worldDay == 6 && clock.day == 6 && d3.domainChargeAvailable,
            "valid rest catches up and advances both");
  }
  // 5. Endgame records load canonical payloads only.
  {
    DomainState d;
    require(!loadDomainState(hashed("RTDOMAIN", "01 1 0 0 0"), d),
            "RTDOMAIN leading-zero payload refused");
    require(loadDomainState(saveDomainState(DomainState{}), d), "RTDOMAIN roundtrip loads");
    BossProgress bp;
    std::string payload = saveBossProgress(earned);
    payload = payload.substr(payload.find('\n') + 1);
    payload[0] = '1'; payload.insert(1, "");  // keep shape; mutate below
    std::string nonCanon = "0" + payload;
    require(!loadBossProgress(hashed("RTBOSS", nonCanon), bp),
            "RTBOSS non-canonical payload refused");
    require(loadBossProgress(saveBossProgress(earned), bp), "RTBOSS roundtrip loads");
    Convergence c;
    const std::string cpayload = std::to_string(kConvergenceX) + " " +
                                 std::to_string(kConvergenceZ) + " 3 0";
    require(loadConvergence(hashed("RTCONVERGE", cpayload), c) && c.stepsDone == 3,
            "RTCONVERGE canonical payload loads");
    require(!loadConvergence(hashed("RTCONVERGE",
              std::to_string(kConvergenceX) + " " + std::to_string(kConvergenceZ) + " 03 0"), c),
            "RTCONVERGE leading-zero payload refused");
  }
  // 6. Domain show corrupt timers saturate; NaN visual inputs stay
  // finite.
  {
    DomainShowScene scene; scene.active = true;
    scene.ticks = INT_MAX; scene.neutralTicks = INT_MAX;
    std::array<Input, 12> in{}; in[0].connected = true;
    scene.step(in, 1u);
    require(scene.neutralTicks == kDomainShowNeutralTicks && scene.armed,
            "corrupt neutral timer saturates and arms");
    DomainShowScene neg; neg.active = true; neg.ticks = -100;
    neg.step(in, 1u);
    require(neg.ticks == 1, "negative scene timer restarts the watch");
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const Model blade = buildDomainBladeModel(nan, nan, nan, nan, nan);
    bool finite = true;
    for (const auto& part : blade.parts)
      for (const auto& v : part.mesh.vertices)
        finite = finite && std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
    require(finite, "NaN blade inputs build a finite model");
    const Model tipped = tipDomainShowModel(blade, nan);
    finite = true;
    for (const auto& part : tipped.parts)
      for (const auto& v : part.mesh.vertices)
        finite = finite && std::isfinite(v.y) && std::isfinite(v.z);
    require(finite, "NaN fall tips nothing");
  }
  // 7. Golden rematch and Susano doors need a human; Susano attempt
  // counter saturates instead of overflowing into invalid state.
  {
    auto s = endgameSession();
    require(!s->startGoldenRematch(0u) && !s->regional.has_value(),
            "presence-0 Golden rematch refused");
    require(!s->startSusanoFight(0u) && !s->regional.has_value(),
            "presence-0 Susano fight refused");
    require(s->bossProgress.susanoAttemptCount == 0, "refused Susano start counts no attempt");
    s->bossProgress.susanoAttemptCount = INT_MAX;
    require(s->startSusanoFight(1u), "valid Susano start still works");
    require(s->bossProgress.susanoAttemptCount == 100000,
            "attempt counter saturates at the durable cap");
  }
  // 8. Corrupt Chef's Special modifier cycles to Standard and never
  // latches as an active bonus.
  {
    const auto corrupt = static_cast<BossModifier>(99);
    require(!validBossModifier(corrupt), "modifier 99 invalid");
    require(cycleBossModifier(corrupt) == BossModifier::Standard,
            "corrupt modifier cycles to Standard");
    auto s = endgameSession();
    s->bossModifier = corrupt;
    auto& rec = s->bossProgress.bosses[static_cast<std::size_t>(BossId::KettleWarden)];
    rec.defeated = true;
    require(s->startOpenWorldRematch(BossId::KettleWarden, 1u), "sparring starts");
    require(s->activeSparringModifier == BossModifier::Standard,
            "corrupt modifier latches Standard, no phantom bonus");
  }
  std::cout << "endgame_depth5: " << checks << " checks passed\n";
  return 0;
}
