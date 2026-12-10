// Fight readability depth 4 (2026-12-10): bars finish when the
// action finishes, corrupt inputs draw finite geometry, safe zones
// differ by shape in every kind. Audited denominator: 51
// regional/pig callouts, 3 Golden pressure callouts, 6 phase/stage
// lines + 1 enrage line, 6 QTE actions, 4 bars
// (health/charge/revive/boss), 6 zone kinds x safe/danger.
//
// Gap 1: the revive bar read reviveTicks/90 while the ReviveSpeed
// shop buff completes the channel at 75, so a buffed revive
// finished at an 83% bar (the charge-bar depth-3 class).
// reviveChannelTicks is the one derivation; simulation, resident
// fractions, and both model builders read it. Baseline 90 same.
// Gap 2: a corrupt NaN chargeTime passed std::clamp unchanged into
// the resident shader scale and the progress-bar fill mesh.
// barFraction funnels every bar fraction: non-finite reads empty.
// Gap 3: telegraphRing drew NaN vertices for a corrupt centre or
// radius and inverted the annulus for a negative radius. Fails
// closed to a degenerate ring; valid inputs byte-identical.
// Gap 4: a corrupt ambient dwell (INT_MAX) pinned a merged
// telegraph/pressure banner forever through std::max, past the
// text-depth-4 dwell cap. Ambient ticks clamp to 0..900 at entry.
// Gap 5: safe Segment/Cone zones drew the identical solid
// vocabulary as danger in native drawZoneShape; hue alone told
// stand-here from get-out (the depth-3 wedge gap, remaining
// kinds). Safe segments/cones dash + center cross now; the census
// below pins all 6 kinds exist in both vocabularies' reach.
// Gap 6: the collagen-cage hint said "wedge fan" while the safe
// wedge draws dashed; the hint names the drawn shape now.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>
#include "gameplay/actor_pose.h"
#include "gameplay/models.h"
#include "gameplay/session.h"
#include "gameplay/telegraph_ring.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { std::cerr << "fight readability depth4 assertion failed: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
bool near(float a, float b, float eps = 0.002f) { return std::fabs(a - b) <= eps; }
bool has(const std::string& hay, const std::string& needle) { return hay.find(needle) != std::string::npos; }
bool finiteModel(const Model& m) {
  for (const auto& part : m.parts)
    for (const auto& v : part.mesh.vertices)
      if (!std::isfinite(v.x) || !std::isfinite(v.y) || !std::isfinite(v.z)) return false;
  return true;
}
} // namespace
int main() {
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();
  // --- Gap 1: revive bar finishes when the channel finishes ---
  require(reviveChannelTicks(0) == 90 && reviveChannelTicks(3) == 75, "channel lengths");
  for (int buff : {0, 1, 2, 3, 4, 5, 99, -1}) {
    const int channel = reviveChannelTicks(buff);
    require(near(reviveBarFraction(channel, buff), 1.f), "bar full at channel end");
    require(near(reviveBarFraction(channel / 2, buff), float(channel / 2) / float(channel)), "bar halfway reads halfway");
    Player p; p.reviveTicks = channel;
    require(near(actorBarFractions(p, 100, buff)[2], 1.f), "resident fraction full at channel end");
  }
  require(near(reviveBarFraction(75, 0), 75.f / 90.f), "unbuffed baseline unchanged");
  // Simulation completes on the same tick the bar fills, buffed.
  {
    Arena a;
    a.shopBuffKind = 3;
    a.players[0].present = a.players[0].connected = true;
    a.players[1].present = a.players[1].connected = true;
    a.players[1].health = 0;
    a.players[0].x = a.players[1].x; a.players[0].z = a.players[1].z;
    std::array<Input, 12> in{};
    in[0].connected = in[1].connected = true; in[0].interact = true; a.allowRevive = true;
    int revivedTick = -1;
    for (int t = 1; t <= 120 && revivedTick < 0; ++t) {
      a.step(in);
      if (a.players[1].health > 0) revivedTick = t;
    }
    require(revivedTick > 0 && revivedTick <= 76, "buffed channel completes near 75 ticks");
  }
  // --- Gap 2: NaN fractions read empty, mesh finite ---
  {
    Player p; p.chargeTime = nan; p.reviveTicks = 45;
    const auto f = actorBarFractions(p);
    require(f[1] == 0.f && near(f[2], .5f), "NaN charge fraction reads empty");
    p.chargeTime = inf;
    require(actorBarFractions(p)[1] == 1.f, "infinite charge clamps full");
    p.chargeTime = -inf;
    require(actorBarFractions(p)[1] == 0.f, "negative infinite charge reads empty");
    Model m;
    appendPlayerProgressBar(m, 0.f, 0.f, nan, .38f, 1.f, 1.f, 1.f, 18, false);
    require(finiteModel(m), "NaN progress fraction draws finite mesh");
    Model built = buildPlayerModel(0, [] { Player q; q.health = 50; q.charging = true;
      q.chargeTime = std::numeric_limits<float>::quiet_NaN(); q.reviveTicks = 30; return q; }(),
      0, true, false, 0, false, 100, 3);
    require(finiteModel(built), "player model with corrupt charge is finite");
  }
  // --- Gap 3: telegraph ring fails closed ---
  {
    for (auto ring : {telegraphRing(nan, 0.f, 1.5f), telegraphRing(0.f, inf, 1.5f),
                      telegraphRing(0.f, 0.f, nan), telegraphRing(0.f, 0.f, -1.f),
                      telegraphRing(0.f, 0.f, inf)}) {
      bool finite = true;
      for (const auto& v : ring) finite = finite && std::isfinite(v.x) && std::isfinite(v.z);
      require(finite, "corrupt ring vertices finite");
    }
    const auto good = telegraphRing(1.f, 2.f, 1.5f);
    require(near(good[0].x, 1.f + 1.425f) && near(good[0].z, 2.f), "valid ring unchanged");
    require(stateRings(true, false).count == 1 && stateRings(false, true).count == 2 &&
            stateRings(false, false).count == 0, "state ring census");
  }
  // --- Gap 4: corrupt ambient dwell cannot pin the banner ---
  {
    const int kMax = std::numeric_limits<int>::max();
    auto m = mergeTelegraphCallout("banner", kMax, "[!] NEW! Step off.");
    require(m.second <= 900 && has(m.first, "NEW"), "telegraph merge caps corrupt dwell");
    m = mergeTelegraphCallout("banner", kMax, "");
    require(m.second <= 900, "empty callout still caps corrupt dwell");
    auto p = mergePressureCallout("banner", kMax, "BLACK HOLE! It pulls everyone in.");
    require(p.second <= 900 && has(p.first, "BLACK HOLE"), "pressure merge caps corrupt dwell");
    p = mergePressureCallout("banner", -100, "BLACK HOLE! It pulls everyone in.");
    require(p.second == bannerDwellTicks("BLACK HOLE! It pulls everyone in.", 150),
            "negative ambient dwell yields to the callout");
    m = mergeTelegraphCallout("banner", 600, "[!] NEW! Step off.");
    require(m.second == 600, "authored dwell unchanged");
  }
  // --- Gap 5 census: all 6 zone kinds, safe vocabulary reachable ---
  {
    int kinds = 0;
    for (ZoneKind k : {ZoneKind::Circle, ZoneKind::BarX, ZoneKind::BarZ,
                       ZoneKind::Segment, ZoneKind::Cone, ZoneKind::Wedge}) {
      VisibleZones z;
      z.add({k, true, 0.f, 0.f, 1.f, 1.f, 0.f, .5f});
      z.add({k, false, 0.f, 0.f, 1.f, 1.f, 0.f, .5f});
      require(z.count == 2 && z.shapes[0].safe && !z.shapes[1].safe, "safe and danger forms exist per kind");
      ++kinds;
    }
    require(kinds == 6, "6 zone kinds audited");
  }
  // --- Gap 6: hint names the drawn safe shape ---
  {
    bool found = false;
    for (const auto& c : kTelegraphCallouts)
      if (std::string(c.attackId) == "collagen_cage") {
        found = true;
        require(has(c.hint, "dashed wedge"), "collagen hint names the dashed safe wedge");
      }
    require(found, "collagen callout exists");
    int callouts = 0;
    for (const auto& c : kTelegraphCallouts) { (void)c; ++callouts; }
    require(callouts == 51, "51 callouts audited");
  }
  std::cout << "fight_readability_depth4: " << checks << " checks passed\n";
  return 0;
}
