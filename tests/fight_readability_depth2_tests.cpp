// Fight readability depth 2 (2026-12-10): the telegraph callout
// channel and the overhead health bar, audited end to end.
//
// Gap 1: telegraph callouts never showed in a regional fight. The
// intro banner dwell is at least 240 ticks, the callout gate required
// ambientTextTicks <= 90, and ambient ticks never decremented inside
// stepRegionalFight (the regional branch returns before the
// exploration decrement), so the intro pinned for the whole fight and
// every attack went unnamed. Probe on base main 4d322a9a: Kettle
// Warden telegraphs 1-3 all unnamed, ambientTicks stuck at 600.
// Fix: ambient dwell decrements in the live regional fight, and a
// callout merges as its own line under a longer banner instead of
// being dropped (mergeTelegraphCallout).
//
// Gap 2: the overhead health bar read health/100 while build
// maxHealth runs past 100 (100 + 4/Vitality + bowl/synergy). At
// 140 HP the fill was 1.4x the track width, spilling both sides, and
// 70/140 read as 70% full. Fix: maxHealth plumbs through the model
// builders and actorBarFractions; every bar fraction clamps to
// [0,1]. The low-health diamond and party-line "!" stay at the
// absolute 35 HP threshold (one decision, two homes, unchanged).
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/actor_pose.h"
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { std::cerr << "fight readability depth2 assertion failed: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
bool near(float a, float b, float eps = 0.001f) { return std::fabs(a - b) <= eps; }
bool has(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }
float partWidth(const ModelPart& part) {
  float mn = 1e9f, mx = -1e9f;
  for (const auto& v : part.mesh.vertices) { mn = std::min(mn, v.x); mx = std::max(mx, v.x); }
  return mx - mn;
}
// The health fill is the green (.3,.9,.3) part; the backdrop is the
// dark track (.38 half-extent, .76 wide) at the same height.
float healthFillWidth(const Model& m) {
  float w = -1.f;
  for (const auto& part : m.parts)
    if (near(part.r, .3f) && near(part.g, .9f) && near(part.b, .3f)) w = partWidth(part);
  return w;
}
} // namespace
int main() {
  // --- Merge policy: a callout is never dropped for a busy banner ---
  {
    const std::string callout = "[!] PRESSURE DEBT! Step off the marked panels before they burst.";
    auto merged = mergeTelegraphCallout("", 0, callout);
    require(merged.first == callout && merged.second == bannerDwellTicks(callout,150), "empty banner takes the callout (text depth 4: reading-budget dwell, was fixed 150)");
    merged = mergeTelegraphCallout("routine line", 90, callout);
    require(merged.first == callout && merged.second == bannerDwellTicks(callout,150), "short banner yields to the callout");
    merged = mergeTelegraphCallout("The Kettle Warden: intro line.", 600, callout);
    require(has(merged.first, "intro line.") && has(merged.first, callout),
            "long banner keeps its line and gains the callout line");
    require(merged.second == 600, "merged banner keeps the longer dwell");
    const std::string next = "[!] VACUUM SNAP! The snap fires in a cone. Move to the boss's side.";
    merged = mergeTelegraphCallout(merged.first, merged.second, next);
    require(has(merged.first, "intro line.") && has(merged.first, next) && !has(merged.first, "PRESSURE DEBT"),
            "a new callout replaces the old callout line, banner line kept");
    merged = mergeTelegraphCallout("banner", 300, "");
    require(merged.first == "banner" && merged.second == 300, "empty callout changes nothing");
    merged = mergeTelegraphCallout(callout, 400, next);
    require(merged.first == next && merged.second == 400, "a lone callout banner is replaced whole");
  }
  // --- Denominator: all 51 regional/pig callouts merge under a banner ---
  {
    int callouts = 0;
    for (int i = 0; i < kBossCount; ++i) {
      const auto id = static_cast<BossId>(i);
      const auto* def = bossDef(id);
      for (int ord = 0; ord < def->attackCount; ++ord) {
        const std::string text = telegraphCallout(id, ord);
        if (id == BossId::GoldenChicken || id == BossId::SusanoChicken) {
          require(text.empty(), "Golden/Susano keep their own callout paths");
          continue;
        }
        ++callouts;
        const auto merged = mergeTelegraphCallout("intro banner", 600, text);
        require(has(merged.first, text), "every callout survives a busy banner");
      }
    }
    require(callouts == 51, "51 regional/pig callouts audited");
  }
  // --- Live fight: intro dwell decrements, telegraphs get named ---
  {
    auto storage = std::make_unique<Session>();
    Session& s = *storage;
    std::array<Input, 12> in{};
    for (auto& p : in) p.connected = true;
    require(s.startRegionalFight(BossId::KettleWarden, 1), "the Kettle fight starts");
    const int introTicks = s.ambientTextTicks;
    require(introTicks >= 240, "the intro banner carries a long dwell");
    int prev = -1, telegraphs = 0, named = 0;
    bool sawDecrement = false;
    for (int t = 0; t < 4000 && s.regionalActive() && telegraphs < 3; ++t) {
      s.step(in, 1);
      if (!s.regionalActive()) break;
      if (s.ambientTextTicks < introTicks) sawDecrement = true;
      const int st = s.regional->bossState();
      if (st == static_cast<int>(BossState::Telegraph) && prev != static_cast<int>(BossState::Telegraph)) {
        ++telegraphs;
        if (has(s.ambientText, "[!]")) ++named;
      }
      prev = st;
    }
    require(telegraphs == 3, "three telegraphs observed");
    require(named == 3, "every telegraph names its attack in the banner");
    require(sawDecrement, "ambient dwell decrements inside the regional fight");
  }
  // --- Health bar fraction is health/maxHealth, clamped ---
  {
    Player p;
    p.present = true; p.connected = true;
    p.health = 140;
    require(near(actorBarFractions(p, 140)[0], 1.f), "full leveled HP reads a full bar");
    p.health = 70;
    require(near(actorBarFractions(p, 140)[0], .5f), "70/140 reads half, not 70 percent");
    p.health = 200;
    require(near(actorBarFractions(p, 140)[0], 1.f), "over-max HP clamps to the track");
    p.health = -5;
    require(near(actorBarFractions(p, 140)[0], 0.f), "negative HP clamps to empty");
    p.health = 50;
    require(near(actorBarFractions(p)[0], .5f), "default max 100 keeps the baseline reading");
    require(near(actorBarFractions(p, 0)[0], .5f), "non-positive max falls back to 100");
    p.chargeTime = 1.4f; p.reviveTicks = 180;
    const auto bars = actorBarFractions(p, 100);
    require(near(bars[1], 1.f) && near(bars[2], 1.f), "charge and revive fractions clamp to the track");
    p.chargeTime = -0.2f; p.reviveTicks = -10;
    const auto bars2 = actorBarFractions(p, 100);
    require(near(bars2[1], 0.f) && near(bars2[2], 0.f), "charge and revive fractions clamp at empty");
  }
  // --- Model fill width follows the true fraction, never past the track ---
  {
    Player p;
    p.present = true; p.connected = true;
    p.health = 140;
    require(near(healthFillWidth(buildPlayerModel(0, p, 0, true, false, 0, false, 140)), .76f),
            "140/140 fill spans exactly the track");
    p.health = 70;
    require(near(healthFillWidth(buildPlayerModel(0, p, 0, true, false, 0, false, 140)), .38f),
            "70/140 fill spans half the track");
    p.health = 100;
    require(near(healthFillWidth(buildPlayerModel(0, p, 0, true)), .76f),
            "baseline 100/100 fill unchanged");
    // Low-health diamond: shape at the absolute 35 threshold, both builders.
    p.health = 34;
    const std::size_t lowParts = buildPlayerModel(0, p, 0, true).parts.size();
    p.health = 35;
    const std::size_t okParts = buildPlayerModel(0, p, 0, true).parts.size();
    require(lowParts == okParts + 1, "the diamond appears below 35 HP and only there");
  }
  std::cout << "fight_readability_depth2: " << checks << " checks passed\n";
  return 0;
}
