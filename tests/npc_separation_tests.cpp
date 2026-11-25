// NPC milestone, Batch 1: soft position awareness. Pins the separation
// solver (exact clusters, near clusters, fixed anchors, the clamp
// ladder, determinism, invalid input, the magnitude cap), the slot
// layout against the live tables, and the Session wiring: fixed
// figures never move, pedestrians yield, the clamp keeps figures out
// of every live trigger, and offsets are transient recomputation that
// never leaks across areas. Draw-only: talk routing is untouched and
// keeps reading authored positions (pinned by the existing suites).
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "npc separation assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
bool near(float a, float b, float eps = 0.001f) { return std::fabs(a - b) <= eps; }
float dist(float ax, float az, float bx, float bz) {
  const float dx = ax - bx, dz = az - bz;
  return std::sqrt(dx * dx + dz * dz);
}
float mag(const SeparationOffset& o) { return std::sqrt(o.dx * o.dx + o.dz * o.dz); }
bool clearAll(float, float) { return true; }

// The minimum pairwise distance among the solved positions.
float minPair(const std::vector<SeparationFigure>& figs,
              const std::array<SeparationOffset, kSeparationSlots>& out) {
  float m = 1e9f;
  for (std::size_t i = 0; i < figs.size(); i++)
    for (std::size_t j = i + 1; j < figs.size(); j++) {
      const auto& a = figs[i];
      const auto& b = figs[j];
      m = std::fmin(m, dist(a.x + out[static_cast<std::size_t>(a.slot)].dx,
                            a.z + out[static_cast<std::size_t>(a.slot)].dz,
                            b.x + out[static_cast<std::size_t>(b.slot)].dx,
                            b.z + out[static_cast<std::size_t>(b.slot)].dz));
    }
  return m;
}
bool offsetsEqual(const std::array<SeparationOffset, kSeparationSlots>& a,
                  const std::array<SeparationOffset, kSeparationSlots>& b) {
  for (int i = 0; i < kSeparationSlots; i++)
    if (a[static_cast<std::size_t>(i)].dx != b[static_cast<std::size_t>(i)].dx ||
        a[static_cast<std::size_t>(i)].dz != b[static_cast<std::size_t>(i)].dz)
      return false;
  return true;
}
}  // namespace
int main() {
  // --- Slot layout, pinned against the live tables ---
  require(kSeparationSlots == 57, "57 separation slots");
  require(kSeparationRosterBase == 0 && kSeparationSouthbridgeBase == kNpcCount,
          "roster then Southbridge slots");
  require(kSeparationWalkupBase == kNpcCount + kSouthbridgeNpcCount, "walkup slots follow");
  require(kSeparationMarketRegular == kSeparationWalkupBase + kWalkupSpeakerCount,
          "Market regular slot follows walkups");
  require(kSeparationMarketCook == kSeparationMarketRegular + 1, "cook slot follows regular");
  require(kSeparationPedestrianBase == kSeparationMarketCook + 1, "pedestrian slots follow");
  require(kSeparationPedestrianBase + kMaxPedestriansPerArea == kSeparationSlots,
          "pedestrian slots fill the table");
  require(kNpcCount == 9 && kSouthbridgeNpcCount == 4 && kWalkupSpeakerCount == 38 &&
              kMaxPedestriansPerArea == 4,
          "live table sizes are the ones the layout assumes");

  // --- Solver: empty, single, already-separated ---
  {
    const auto out = solveNpcSeparation({}, clearAll);
    for (int i = 0; i < kSeparationSlots; i++)
      require(out[static_cast<std::size_t>(i)].dx == 0.f &&
                  out[static_cast<std::size_t>(i)].dz == 0.f,
              "empty figure list yields zero offsets");
  }
  {
    const auto out = solveNpcSeparation({{7, 1.f, 1.f, false}}, clearAll);
    require(out[7].dx == 0.f && out[7].dz == 0.f, "a lone figure never moves");
  }
  {
    const std::vector<SeparationFigure> figs = {{0, 0.f, 0.f, true}, {53, 0.6f, 0.f, false}};
    const auto out = solveNpcSeparation(figs, clearAll);
    require(out[0].dx == 0.f && out[53].dx == 0.f, "figures already 0.6 apart never move");
  }

  // --- Solver: exact clusters separate exactly (ring seeding) ---
  for (int n = 2; n <= 6; n++) {
    std::vector<SeparationFigure> figs;
    for (int i = 0; i < n; i++)
      figs.push_back(SeparationFigure{i, 0.f, 0.f, false});
    const auto out = solveNpcSeparation(figs, clearAll);
    require(minPair(figs, out) >= kMinSeparation - 1e-4f,
            "exact coincident cluster separates to 0.5");
    for (int i = 0; i < n; i++)
      require(mag(out[static_cast<std::size_t>(i)]) <= kMaxSeparationOffset + 1e-6f,
              "ring offsets stay inside the cap");
  }
  // Seven coincident figures cannot all sit 0.5 apart inside a 0.5
  // cap (the ring chord at cap radius is 0.43): best effort, never
  // coincident, never over the cap.
  {
    std::vector<SeparationFigure> figs;
    for (int i = 0; i < 7; i++) figs.push_back(SeparationFigure{i, 0.f, 0.f, false});
    const auto out = solveNpcSeparation(figs, clearAll);
    require(minPair(figs, out) >= 0.35f, "seven coincident figures degrade gracefully");
    for (int i = 0; i < 7; i++)
      require(mag(out[static_cast<std::size_t>(i)]) <= kMaxSeparationOffset + 1e-6f,
              "seven-figure offsets stay inside the cap");
  }

  // --- Solver: fixed anchors never move; the movable figure yields ---
  {
    const std::vector<SeparationFigure> figs = {{0, 1.f, 1.f, true}, {53, 1.f, 1.f, false}};
    const auto out = solveNpcSeparation(figs, clearAll);
    require(out[0].dx == 0.f && out[0].dz == 0.f, "a fixed figure never moves");
    require(near(mag(out[53]), 0.5f), "the movable figure takes the full 0.5 push");
    require(near(dist(1.f, 1.f, 1.f + out[53].dx, 1.f + out[53].dz), 0.5f),
            "fixed plus movable end 0.5 apart");
  }
  for (int m = 2; m <= 4; m++) {
    std::vector<SeparationFigure> figs = {{0, 0.f, 0.f, true}};
    for (int i = 0; i < m; i++)
      figs.push_back(SeparationFigure{kSeparationPedestrianBase + i, 0.f, 0.f, false});
    const auto out = solveNpcSeparation(figs, clearAll);
    require(out[0].dx == 0.f && out[0].dz == 0.f, "the anchor stays put under a crowd");
    require(minPair(figs, out) >= kMinSeparation - 1e-4f,
            "movable crowd around a fixed anchor separates exactly");
  }
  {
    // Two fixed figures coincident: the authored layout forbids this
    // (pinned below), so the solver leaves the overlap rather than
    // moving an authored figure. No crash, no invented position.
    const std::vector<SeparationFigure> figs = {{0, 0.f, 0.f, true}, {1, 0.f, 0.f, true}};
    const auto out = solveNpcSeparation(figs, clearAll);
    require(out[0].dx == 0.f && out[1].dx == 0.f, "fixed plus fixed coincident stays put");
  }

  // --- Solver: near-coincident clusters fan out (no 1D trap) ---
  {
    std::vector<SeparationFigure> figs;
    for (int i = 0; i < 4; i++)
      figs.push_back(SeparationFigure{i, 0.01f * static_cast<float>(i), 0.f, false});
    const auto out = solveNpcSeparation(figs, clearAll);
    require(minPair(figs, out) >= 0.45f, "a near-coincident line fans out to ~0.5");
  }
  {
    std::vector<SeparationFigure> figs = {{0, 0.f, 0.f, true},
                                          {53, 0.f, 0.f, false},
                                          {54, 0.3f, 0.f, false}};
    const auto out = solveNpcSeparation(figs, clearAll);
    require(minPair(figs, out) >= 0.45f, "a fixed anchor plus near pair separates");
  }

  // --- Solver: invalid input is skipped, never fatal ---
  {
    const std::vector<SeparationFigure> figs = {
        {-1, 0.f, 0.f, false}, {57, 0.f, 0.f, false}, {100, 0.f, 0.f, false},
        {5, std::nanf(""), 0.f, false}, {6, 0.f, std::numeric_limits<float>::infinity(), false},
        {0, 0.f, 0.f, false}, {0, 5.f, 5.f, false},  // duplicate slot: first wins
        {53, 0.f, 0.f, false}};
    const auto out = solveNpcSeparation(figs, clearAll);
    require(out[5].dx == 0.f && out[6].dx == 0.f, "NaN and infinite figures are skipped");
    require(minPair({{0, 0.f, 0.f, false}, {53, 0.f, 0.f, false}}, out) >=
                kMinSeparation - 1e-4f,
            "valid figures still separate with invalid input present");
    // The duplicate slot kept the first position (0,0), not (5,5):
    // figure 0's offset pairs with figure 53 at the origin.
    require(near(dist(0.f + out[0].dx, 0.f + out[0].dz, 0.f + out[53].dx, 0.f + out[53].dz), 0.5f),
            "duplicate slots keep the first figure");
  }

  // --- Solver: determinism (bitwise) and input-order independence ---
  {
    const std::vector<SeparationFigure> figs = {{53, 0.f, 0.f, false},
                                                {0, 0.f, 0.f, true},
                                                {54, 0.2f, 0.1f, false},
                                                {13, 5.f, 2.f, true}};
    const auto a = solveNpcSeparation(figs, clearAll);
    const auto b = solveNpcSeparation(figs, clearAll);
    require(offsetsEqual(a, b), "the same input solves bitwise-identically");
    const std::vector<SeparationFigure> reordered = {figs[3], figs[1], figs[0], figs[2]};
    const auto c = solveNpcSeparation(reordered, clearAll);
    require(offsetsEqual(a, c), "input order does not change the solution");
  }
  // --- Solver: continuity away from the crossing singularity ---
  {
    const std::vector<SeparationFigure> base = {{53, 0.f, 0.f, false}, {54, 0.3f, 0.f, false}};
    const std::vector<SeparationFigure> nudged = {{53, 0.f, 0.f, false},
                                                  {54, 0.3001f, 0.f, false}};
    const auto a = solveNpcSeparation(base, clearAll);
    const auto b = solveNpcSeparation(nudged, clearAll);
    require(std::fabs(a[53].dx - b[53].dx) < 0.01f && std::fabs(a[54].dx - b[54].dx) < 0.01f,
            "a 1e-4 nudge moves offsets by less than 0.01 (no jitter)");
  }

  // --- Solver: the clamp ladder ---
  {
    // clear() rejects everything: every offset collapses to zero, even
    // for a coincident pair. The solver never invents a position.
    const std::vector<SeparationFigure> figs = {{53, 0.f, 0.f, false}, {54, 0.f, 0.f, false}};
    const auto out = solveNpcSeparation(figs, [](float, float) { return false; });
    require(out[53].dx == 0.f && out[54].dx == 0.f, "a fully blocked clamp yields zero offsets");
  }
  {
    // The ladder: solve with clear-all to learn the pushed position,
    // then accept only the half-scale point. The result must be
    // exactly the half-scale offset.
    const std::vector<SeparationFigure> figs = {{0, 0.f, 0.f, true}, {53, 0.f, 0.f, false}};
    const auto full = solveNpcSeparation(figs, clearAll);
    const float hx = full[53].dx * 0.5f, hz = full[53].dz * 0.5f;
    const auto half = solveNpcSeparation(figs, [&](float x, float z) {
      return near(x, hx, 1e-4f) && near(z, hz, 1e-4f);
    });
    require(near(half[53].dx, hx, 1e-4f) && near(half[53].dz, hz, 1e-4f),
            "the clamp ladder falls back to the half-scale offset");
    // Accept only the quarter-scale point.
    const float qx = full[53].dx * 0.25f, qz = full[53].dz * 0.25f;
    const auto quarter = solveNpcSeparation(figs, [&](float x, float z) {
      return near(x, qx, 1e-4f) && near(z, qz, 1e-4f);
    });
    require(near(quarter[53].dx, qx, 1e-4f) && near(quarter[53].dz, qz, 1e-4f),
            "the clamp ladder falls back to the quarter-scale offset");
  }
  {
    // The clamp invariant, over deterministic pseudo-random scenes
    // with disc obstacles: clear(authored) implies clear(final), and
    // no offset ever exceeds the cap.
    std::uint32_t seed = 20261114u;
    auto rnd = [&]() {
      seed = seed * 1664525u + 1013904223u;
      return static_cast<float>(seed >> 16) / 65535.f;
    };
    const float discs[3][3] = {{2.f, 0.f, 1.f}, {-3.f, 1.f, 0.8f}, {0.f, -2.f, 1.2f}};
    auto discClear = [&](float x, float z) {
      for (const auto& d : discs) {
        const float dx = x - d[0], dz = z - d[1];
        if (dx * dx + dz * dz < d[2] * d[2]) return false;
      }
      return true;
    };
    for (int t = 0; t < 200; t++) {
      std::vector<SeparationFigure> figs;
      const int n = 2 + (t % 6);
      for (int i = 0; i < n; i++)
        figs.push_back(SeparationFigure{i, rnd() * 10.f - 5.f, rnd() * 5.f - 2.5f, (i % 3) == 0});
      const auto out = solveNpcSeparation(figs, discClear);
      for (const auto& f : figs) {
        const auto& o = out[static_cast<std::size_t>(f.slot)];
        require(mag(o) <= kMaxSeparationOffset + 1e-6f, "property: offsets stay inside the cap");
        if (discClear(f.x, f.z))
          require(discClear(f.x + o.dx, f.z + o.dz),
                  "property: a clear authored spot stays clear after the offset");
      }
      // Determinism under the same scene.
      const auto again = solveNpcSeparation(figs, discClear);
      require(offsetsEqual(out, again), "property: the clamped solve is deterministic");
    }
  }

  // --- Session: the authored layout never stacks two fixed figures ---
  {
    Session s;
    const AreaId areas[10] = {AreaId::NorwichStreet, AreaId::WorcesterCommon,
                              AreaId::PortlandStreet, AreaId::Market, AreaId::Canal,
                              AreaId::KelleySquare, AreaId::SouthbridgeStreet,
                              AreaId::QuinsigamondLake, AreaId::TechnocopiaLobby,
                              AreaId::TechnocopiaResearch};
    for (const auto area : areas) {
      for (int h = 0; h < 24; h++) {
        s.world.area = area;
        s.clock.minuteOfDay = h * 60;
        s.npcs.step(s.clock, area);
        s.southbridgeNpcs.step(s.clock, area);
        const auto figs = s.separationFigures();
        for (std::size_t i = 0; i < figs.size(); i++) {
          if (!figs[i].fixed) continue;
          for (std::size_t j = i + 1; j < figs.size(); j++) {
            if (!figs[j].fixed) continue;
            require(dist(figs[i].x, figs[i].z, figs[j].x, figs[j].z) >= kMinSeparation,
                    "no two fixed figures stand within 0.5 in any area at any hour");
          }
        }
      }
    }
  }

  // --- Session: Vance stands on Bram's chat spot, but Bram is not drawn ---
  {
    const auto& vance = npcDef(NpcId::ExploitativeOwner);
    require(near(vance.x, 3.f) && near(vance.z, 2.f), "Vance authors at (3,2) in the Canal");
    require(vance.area == AreaId::Canal, "Vance authors in the Canal");
    Session s;
    s.world.area = AreaId::Canal;
    s.clock.minuteOfDay = 12 * 60;
    s.npcs.step(s.clock, AreaId::Canal);
    s.southbridgeNpcs.step(s.clock, AreaId::Canal);
    s.pedestrians = makePedestrianCrowd(AreaId::Canal, 1);
    require(s.npcs.present(NpcId::ExploitativeOwner), "Vance is present at noon");
    s.refreshNpcSeparation();
    const auto off = s.npcSeparationOffset(kSeparationRosterBase +
                                           static_cast<int>(NpcId::ExploitativeOwner));
    require(off.dx == 0.f && off.dz == 0.f, "Vance never moves: fixed anchors hold still");
    require(s.npcSeparationOffset(-1).dx == 0.f && s.npcSeparationOffset(57).dx == 0.f &&
                s.npcSeparationOffset(1000).dx == 0.f,
            "out-of-range slots read as zero offsets");
  }

  // --- Session: a pedestrian on top of Mara yields; Mara holds still ---
  {
    Session s;
    s.world.area = AreaId::Market;
    s.clock.minuteOfDay = 12 * 60;
    s.npcs.step(s.clock, AreaId::Market);
    s.southbridgeNpcs.step(s.clock, AreaId::Market);
    s.pedestrians = makePedestrianCrowd(AreaId::Market, 1);
    const auto& mara = npcDef(NpcId::KindEmployee);
    require(s.npcs.present(NpcId::KindEmployee), "Mara is present at noon");
    require(s.pedestrians.count > 0, "the Market has pedestrians");
    s.pedestrians.pedestrians[0].x = mara.x;
    s.pedestrians.pedestrians[0].z = mara.z;
    s.refreshNpcSeparation();
    const auto maraOff = s.npcSeparationOffset(kSeparationRosterBase +
                                               static_cast<int>(NpcId::KindEmployee));
    require(maraOff.dx == 0.f && maraOff.dz == 0.f, "Mara holds still when a pedestrian overlaps her");
    const auto pedOff = s.npcSeparationOffset(kSeparationPedestrianBase);
    const float fx = mara.x + pedOff.dx, fz = mara.z + pedOff.dz;
    require(dist(mara.x, mara.z, fx, fz) >= kMinSeparation - 1e-4f,
            "the pedestrian draws 0.5 from Mara");
    require(s.separationClear(fx, fz), "the pedestrian's drawn spot clears every live trigger");
    // Independent check: the drawn spot against the live predicates
    // directly (not through separationClear), mirroring the walk-up
    // placement pin.
    DistrictWorld w;
    w.area = AreaId::Market;
    w.walkers[0].x = fx;
    w.walkers[0].z = fz;
    require(!w.nearGate(0) && !w.nearGoldenRematch(0) && !w.nearTradingFloor(0) &&
                !w.nearGreenHillPark(0),
            "the drawn spot is outside the Market trigger rings");
    require(s.easterEggs.nearestEgg(fx, fz, AreaId::Market) < 0,
            "the drawn spot is outside every egg disc");
    require(std::abs(fx) <= 7.f && std::abs(fz) <= 6.1f, "the drawn spot stays in bounds");
    require(!(std::abs(fx) < 2.95f && fz < -5.2f), "the drawn spot stays out of the counter zone");
    // The simulated crowd is untouched: only the draw offset moved.
    require(s.pedestrians.pedestrians[0].x == mara.x && s.pedestrians.pedestrians[0].z == mara.z,
            "refreshing offsets never moves the simulated crowd");
  }

  // --- Session: offsets are transient recomputation, never area-leaking ---
  {
    Session a, b;
    for (auto* s : {&a, &b}) {
      s->world.area = AreaId::Market;
      s->clock.minuteOfDay = 12 * 60;
      s->npcs.step(s->clock, AreaId::Market);
      s->southbridgeNpcs.step(s->clock, AreaId::Market);
      s->pedestrians = makePedestrianCrowd(AreaId::Market, 1);
      s->refreshNpcSeparation();
    }
    require(offsetsEqual(a.npcSeparation, b.npcSeparation),
            "two identical sessions recompute identical offsets");
    // Travel: the Market figure slots go quiet and the Canal figures
    // take over; nothing from the Market leaks into the Canal.
    a.world.area = AreaId::Canal;
    a.npcs.step(a.clock, AreaId::Canal);
    a.southbridgeNpcs.step(a.clock, AreaId::Canal);
    a.pedestrians = makePedestrianCrowd(AreaId::Canal, 1);
    a.refreshNpcSeparation();
    require(a.npcSeparationOffset(kSeparationMarketRegular).dx == 0.f &&
                a.npcSeparationOffset(kSeparationMarketCook).dx == 0.f,
            "Market-only slots read zero in the Canal");
    bool canalWalkupSeen = false;
    for (int sIdx = 0; sIdx < kWalkupSpeakerCount; sIdx++) {
      const auto& spot = kWalkupSpots[static_cast<std::size_t>(sIdx)];
      if (spot.area != AreaId::Canal) continue;
      canalWalkupSeen = true;
      // Walkups are fixed anchors: zero offsets, but the slot is live
      // (the figure list includes them). Presence is proven by the
      // figure list, not the offset.
    }
    require(canalWalkupSeen, "the Canal has walk-up speakers");
    const auto canalFigs = a.separationFigures();
    bool hasVance = false, hasMarketRegular = false;
    for (const auto& f : canalFigs) {
      if (f.slot == kSeparationRosterBase + static_cast<int>(NpcId::ExploitativeOwner))
        hasVance = true;
      if (f.slot == kSeparationMarketRegular) hasMarketRegular = true;
    }
    require(hasVance && !hasMarketRegular,
            "the figure list follows the current area exactly");
    // Recomputing twice without stepping yields identical offsets:
    // refresh is idempotent on unchanged positions.
    const auto before = a.npcSeparation;
    a.refreshNpcSeparation();
    require(offsetsEqual(before, a.npcSeparation), "refresh is idempotent on still positions");
  }

  // --- Session: the clamp rejects every live trigger, spot-checked ---
  {
    Session s;
    s.world.area = AreaId::Canal;
    // The pressure house trigger center (Canal) must never clear.
    DistrictWorld w;
    w.area = AreaId::Canal;
    w.walkers[0].x = kPressureHouseX;
    w.walkers[0].z = kPressureHouseZ;
    require(w.nearPressureHouse(0), "the probe point is inside the pressure house trigger");
    require(!s.separationClear(kPressureHouseX, kPressureHouseZ),
            "the clamp rejects the pressure house trigger center");
    // A gate plate must never clear.
    const auto& def = kAreas[static_cast<std::size_t>(AreaId::Canal)];
    if (def.west != AreaId::Count) {
      w.walkers[0].x = def.westGateX;
      w.walkers[0].z = 0.f;
      require(w.nearGate(0), "the probe point is on the west gate plate");
      require(!s.separationClear(def.westGateX, 0.f), "the clamp rejects the gate plate");
    }
    // Open ground clears.
    require(s.separationClear(0.f, 0.f), "open ground at the district center clears");
    require(!s.separationClear(100.f, 100.f), "out-of-bounds never clears");
    require(!s.separationClear(std::nanf(""), 0.f), "NaN never clears");
  }

  std::cout << "npc separation tests: " << checks << " checks passed\n";
  return 0;
}
