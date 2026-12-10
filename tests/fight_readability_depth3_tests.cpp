// Fight readability depth 3 (2026-12-10): bars tell the truth under
// builds, announcements never eat each other, safe zones differ by
// shape. Audited denominator: 51 regional/pig callouts, 3 Golden
// pressure callouts, 6 phase/stage lines + 1 enrage line, 6 QTE
// actions (glyph census in PromptLabels, all mapped), 4 bars
// (health/charge/revive/boss), 6 zone kinds, 3 safe zones.
//
// Gap 1: the health threshold tick stayed at the old health/100 edge
// (x + .133) after depth 2 moved the fill to health/maxHealth, so a
// 140-max player crossed the tick at 49 HP while the diamond waits
// for 35. Tick now stands at x + .38 * 35/maxHealth.
// Gap 2: the charge bar read raw chargeTicks/60 while fullCharge
// reads effective charge (chargePercent); a 120% build fired the
// charge-ready event at an 83% bar. Bar reads effective charge;
// baseline 100% unchanged.
// Gap 3: phase and enrage announcements overwrote the whole banner;
// Golden crossing both on one hit showed only ENRAGED, and a live
// [!] callout died under any announcement. Both lines read now, the
// callout rides under the announcement.
// Gap 4: Golden pressure callouts overwrote the banner at 150 ticks,
// cutting longer banners short. Merge discipline like depth 2.
// Gap 5: the safe wedge (Tonkotsu weak sector) drew the identical
// solid ray fan as the danger wedge (Golden wing sweep); hue alone
// told stand-here from get-out. Safe wedges dash + center cross in
// native drawZoneShape (host census below pins both wedges exist).
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/actor_pose.h"
#include "gameplay/models.h"
#include "gameplay/session.h"
#include "gameplay/bosses/tonkotsu_titan.h"
#include "gameplay/bosses/golden_chicken.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { std::cerr << "fight readability depth3 assertion failed: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
bool near(float a, float b, float eps = 0.002f) { return std::fabs(a - b) <= eps; }
bool has(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }
float partCenterX(const ModelPart& part) {
  float mn = 1e9f, mx = -1e9f;
  for (const auto& v : part.mesh.vertices) { mn = std::min(mn, v.x); mx = std::max(mx, v.x); }
  return (mn + mx) / 2.f;
}
} // namespace
int main() {
  // --- Gap 1: tick at the 35 HP fill edge for every max ---
  for (int maxHp : {100, 120, 140, 200, 35, 20}) {
    Model m;
    appendPlayerHealthBar(m, 0.f, 0.f, 1.57f, 50, false, maxHp);
    require(m.parts.size() == 3, "backdrop, fill, tick above the threshold");
    const float want = .38f * std::min(1.f, 35.f / static_cast<float>(maxHp));
    require(near(partCenterX(m.parts[2]), want), "tick stands at the 35 HP edge");
    // The fill right edge at exactly 35 HP meets the tick.
    Model at;
    appendPlayerHealthBar(at, 0.f, 0.f, 1.57f, 35, false, maxHp);
    float fillRight = -1e9f;
    for (const auto& v : at.parts[1].mesh.vertices) fillRight = std::max(fillRight, v.x);
    require(near(fillRight, partCenterX(at.parts[2])), "35 HP fill edge meets the tick");
  }
  {
    Model m;
    appendPlayerHealthBar(m, 2.f, 0.f, 1.57f, 50, false, 0);
    require(near(partCenterX(m.parts[2]), 2.f + .133f), "non-positive max keeps the baseline tick");
  }
  // --- Gap 2: charge bar reads effective charge ---
  for (int percent : {100, 110, 120, 150}) {
    Arena a;
    a.players[0].present = true; a.players[0].connected = true; a.players[0].inventory = 5;
    a.build[0].chargePercent = percent;
    std::array<Input, 12> in{};
    in[0].connected = true; in[0].charge = true;
    int readyTick = -1;
    for (int t = 1; t <= 60 && readyTick < 0; ++t) {
      a.step(in);
      if (a.players[0].events & 16u) readyTick = t;
    }
    require(readyTick > 0, "charge-ready event fires");
    require(near(a.players[0].chargeTime, 1.f), "bar is full when charge-ready fires");
    require(near(actorBarFractions(a.players[0])[1], 1.f), "resident fraction agrees");
  }
  {
    // Halfway effective reads halfway: 120% at 25 ticks = eff 30.
    Arena a;
    a.players[0].present = true; a.players[0].connected = true; a.players[0].inventory = 5;
    a.build[0].chargePercent = 120;
    std::array<Input, 12> in{};
    in[0].connected = true; in[0].charge = true;
    for (int t = 0; t < 25; ++t) a.step(in);
    require(near(a.players[0].chargeTime, .5f), "bar fraction is effective charge over 60");
  }
  // --- Gap 3: announcement merge ---
  {
    const std::string phase = bossPhaseLine(BossId::GoldenChicken, 3);
    const std::string enrage = bossEnrageLine(BossId::GoldenChicken);
    require(!phase.empty() && !enrage.empty(), "Golden phase 3 and enrage lines exist");
    auto merged = mergeFightAnnouncement("intro", 600, phase + "\n" + enrage);
    require(has(merged.first, "Phase 3") && has(merged.first, "ENRAGED"), "phase and enrage both read");
    require(merged.second == bannerDwellTicks(merged.first,240), "announcement dwell follows the reading budget (text depth 4, was fixed 240)");
    const std::string callout = "[!] PRESSURE DEBT! Step off the marked panels before they burst.";
    merged = mergeFightAnnouncement("intro banner\n" + callout, 600, phase);
    require(has(merged.first, "Phase 3") && has(merged.first, callout), "live callout rides under the announcement");
    require(!has(merged.first, "intro banner"), "stale banner line yields to the announcement");
    merged = mergeFightAnnouncement(callout, 150, phase);
    require(has(merged.first, "Phase 3") && has(merged.first, callout), "lone callout survives the announcement");
    merged = mergeFightAnnouncement("banner", 300, "");
    require(merged.first == "banner" && merged.second == 300, "empty announcement changes nothing");
    // Denominator: every phase/stage line merges without losing a callout.
    int lines = 0;
    for (int p = 2; p <= 5; ++p)
      for (BossId id : {BossId::GoldenChicken, BossId::SusanoChicken}) {
        const std::string line = bossPhaseLine(id, p);
        if (line.empty()) continue;
        ++lines;
        const auto m2 = mergeFightAnnouncement("banner\n" + callout, 600, line);
        require(has(m2.first, line) && has(m2.first, callout), "every phase line keeps the callout");
      }
    require(lines == 6, "6 phase/stage lines audited");
  }
  // --- Gap 4: pressure callout merge ---
  {
    const std::string wing = "WING SWEEP! The wing knocks you flying, then a shock ring spreads.\nHit by the wing? DODGE to break the suck-back.";
    const std::string hole = "BLACK HOLE! It pulls everyone in.\nWalk out from the rim; DODGE out near the core.";
    auto merged = mergePressureCallout("", 0, wing);
    require(merged.first == wing && merged.second == bannerDwellTicks(wing,150), "empty banner takes the callout (text depth 4: reading-budget dwell, was fixed 150)");
    merged = mergePressureCallout("routine", 90, wing);
    require(merged.first == wing && merged.second == bannerDwellTicks(wing,150), "short banner yields");
    merged = mergePressureCallout("The Golden Chicken: intro line.", 600, wing);
    require(has(merged.first, "intro line.") && has(merged.first, wing), "long banner keeps its line");
    require(merged.second == 600, "long banner dwell not cut to 150");
    merged = mergePressureCallout(merged.first, merged.second, hole);
    require(has(merged.first, "intro line.") && has(merged.first, hole) && !has(merged.first, "WING SWEEP"),
            "newer pressure callout replaces the old block, banner kept");
    merged = mergePressureCallout(wing, 400, hole);
    require(merged.first == hole && merged.second == bannerDwellTicks(hole,150), "lone pressure callout replaced whole");
    merged = mergePressureCallout("banner", 300, "");
    require(merged.first == "banner" && merged.second == 300, "empty callout changes nothing");
  }
  // --- Gap 5 census: both wedge vocabularies exist ---
  {
    // Danger wedge: Golden wing sweep telegraph.
    GoldenChicken g;
    g.state = BossState::Telegraph;
    g.attack = BossAttack::WingSweep;
    bool dangerWedge = false;
    const auto gz = g.visibleZones();
    for (int i = 0; i < gz.count; ++i)
      if (gz.shapes[static_cast<std::size_t>(i)].kind == ZoneKind::Wedge &&
          !gz.shapes[static_cast<std::size_t>(i)].safe) dangerWedge = true;
    require(dangerWedge, "Golden wing sweep is a danger wedge");
    // Safe wedge: Tonkotsu collagen cage weak sector (drawn dashed +
    // cross in native; shape, never hue alone).
    TonkotsuTitan t;
    t.state = BossState::Telegraph;
    t.attack = TonkotsuAttack::CollagenCage;
    t.cageActive = true;
    bool safeWedge = false, dangerCircle = false;
    const auto tz = t.visibleZones();
    for (int i = 0; i < tz.count; ++i) {
      const auto& s = tz.shapes[static_cast<std::size_t>(i)];
      if (s.kind == ZoneKind::Wedge && s.safe) safeWedge = true;
      if (s.kind == ZoneKind::Circle && !s.safe) dangerCircle = true;
    }
    require(safeWedge && dangerCircle, "collagen cage pairs a safe wedge with a danger circle");
  }
  std::cout << "fight_readability_depth3: " << checks << " checks passed\n";
  return 0;
}
