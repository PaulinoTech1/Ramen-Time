// NPC soft position awareness (NPC milestone, Batch 1): runtime-only
// draw offsets that keep drawn NPC figures from completely overlapping.
// The solver is a pure function of the figure list: same input, same
// output, every tick, so offsets never jitter. Authored positions,
// triggers, and dialogue are untouched: the offsets apply at draw time
// only (see Session::refreshNpcSeparation and drawDistrict), and talk
// routing keeps reading authored positions verbatim.
//
// Slot layout: one slot per DRAWN figure. Chat speakers (Bram, Mira,
// Eli) hold no slots because they have no draw calls; the Stuggle
// Brother and the Broth Walker hold no slots because they are not
// drawn either; the Established Couple's partner draws relative to the
// couple slot, so it holds no slot of its own. The layout is pinned
// against the live tables in tests/npc_separation_tests.cpp.
//   0..8    roster NPCs (NpcId order)
//   9..12   Southbridge locals (SouthbridgeNpcId order)
//   13..50  walk-up speakers (kWalkupSpots order)
//   51      Market regular
//   52      Market cook
//   53..56  pedestrians (crowd index order)
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace ramen {
inline constexpr int kSeparationRosterBase = 0;
inline constexpr int kSeparationSouthbridgeBase = 9;
inline constexpr int kSeparationWalkupBase = 13;
inline constexpr int kSeparationMarketRegular = 51;
inline constexpr int kSeparationMarketCook = 52;
inline constexpr int kSeparationPedestrianBase = 53;
inline constexpr int kSeparationSlots = 57;

// Two figures closer than this are pushed apart. 0.5 keeps figures
// visibly distinct (a figure is ~0.5 wide) without shoving anyone
// across the street.
inline constexpr float kMinSeparation = 0.5f;
// No figure ever draws farther than this from its authored spot.
inline constexpr float kMaxSeparationOffset = 0.5f;
// Push-apart relaxation passes, after ring seeding. Eight passes
// converge near-coincident clusters to within 2% of full separation
// (pinned by the near-cluster tests); exact clusters are already exact
// from the seed and the passes only refine cross-cluster pairs.
inline constexpr int kSeparationIterations = 8;
// Below this pair distance the relaxation uses the deterministic hash
// direction instead of the pair's own delta direction: a nearly
// coincident pair's delta is numerically meaningless, and pushing
// along it traps a line of near-coincident figures in one dimension
// (they can never fan out to full separation). The hash direction is
// stable for a given slot pair, so the escape is deterministic.
inline constexpr float kNearCoincident = 0.05f;

struct SeparationFigure {
  int slot{-1};
  float x{};
  float z{};
  // A fixed figure never moves: it is an anchor (roster NPC, local,
  // speaker, Market figure). A movable figure yields the full push
  // when paired with a fixed one. Two fixed figures that coincide are
  // left overlapped: the authored layout guarantees that never
  // happens (pinned by the static-static test), and silently moving an
  // authored figure would be worse than leaving the overlap.
  bool fixed{false};
};

struct SeparationOffset {
  float dx{};
  float dz{};
};

// Solve draw offsets for the given figures. `clear(x, z)` answers
// whether a figure may stand at that point: it must reject every
// trigger ring, gate plate, and the counter zone (the Session clamp
// reuses the live near* predicates, so the solver can never invent a
// position the game itself would treat as a trigger). The clamp tries
// scales 1, 0.5, 0.25, then 0: the first scale whose position clears
// wins, and scale 0 (the authored position) always wins as the
// fallback, so the clamp never moves a figure to a worse position
// than authored. Figures with out-of-range slots, non-finite
// positions, or duplicate slots are skipped (first wins); figures
// absent from the list get zero offsets. Deterministic: the figures
// are sorted by slot, pairs resolve in slot order, and every
// direction the geometry does not define comes from a hash of the
// slot pair, never from randomness or time.
//
// Algorithm: (1) ring seeding: figures at bitwise-identical positions
// are placed on a ring around their shared spot (radius chosen so
// adjacent ring members sit exactly kMinSeparation apart, capped at
// kMaxSeparationOffset; a group containing a fixed figure rings at the
// full cap so the movable members clear the anchor too). Ring seeding
// is what makes exact clusters separate exactly: pure relaxation
// stalls on symmetric clusters. (2) Pairwise relaxation with a
// per-pass magnitude cap, which resolves near-coincidences and
// cross-group pairs. (3) Final cap plus the clamp ladder above.
// Stability: the solver is a pure function of the figure list, so a
// figure standing still keeps a constant offset (no jitter). The only
// discontinuity is the crossing singularity: two figures passing
// through the same point must swap sides, which flips the push
// direction for one tick. That flip is bounded by the cap and happens
// at most once per crossing; figures never oscillate.
namespace separation_detail {
// A small integer avalanche: consecutive slot pairs must scatter
// around the circle, not march in step (a linear hash pushed every
// member of a cluster in nearly the same direction).
inline unsigned separationHash(unsigned x) {
  x ^= x >> 16;
  x *= 0x7feb352du;
  x ^= x >> 15;
  x *= 0x846ca68bu;
  x ^= x >> 16;
  return x;
}
}  // namespace separation_detail

template <typename ClearFn>
std::array<SeparationOffset, kSeparationSlots> solveNpcSeparation(
    const std::vector<SeparationFigure>& figures, ClearFn&& clear) {
  std::array<SeparationOffset, kSeparationSlots> out{};
  std::vector<SeparationFigure> fs;
  fs.reserve(figures.size());
  std::array<bool, kSeparationSlots> seen{};
  for (const auto& f : figures) {
    if (f.slot < 0 || f.slot >= kSeparationSlots) continue;
    if (!std::isfinite(f.x) || !std::isfinite(f.z)) continue;
    if (seen[static_cast<std::size_t>(f.slot)]) continue;
    seen[static_cast<std::size_t>(f.slot)] = true;
    fs.push_back(f);
  }
  std::sort(fs.begin(), fs.end(),
            [](const SeparationFigure& a, const SeparationFigure& b) { return a.slot < b.slot; });
  std::vector<float> ox(fs.size(), 0.f), oz(fs.size(), 0.f);
  const float minD2 = kMinSeparation * kMinSeparation;
  // (1) Ring seeding for exact-coincidence groups. After the slot
  // sort, identical positions sit consecutively.
  constexpr float kPi = 3.1415926535f;
  for (std::size_t g = 0; g < fs.size();) {
    std::size_t h = g + 1;
    while (h < fs.size() && fs[h].x == fs[g].x && fs[h].z == fs[g].z) h++;
    if (h - g > 1) {
      std::vector<std::size_t> movable;
      int fixedCount = 0;
      for (std::size_t k = g; k < h; k++) {
        if (fs[k].fixed) fixedCount++;
        else movable.push_back(k);
      }
      if (!movable.empty()) {
        const int m = static_cast<int>(movable.size());
        const float radius =
            fixedCount > 0
                ? kMaxSeparationOffset
                : std::min(kMaxSeparationOffset,
                           kMinSeparation / (2.f * std::sin(kPi / static_cast<float>(m))));
        const float phase =
            static_cast<float>(separation_detail::separationHash(
                                   static_cast<unsigned>(fs[g].slot) * 2654435761u) %
                               360) *
            kPi / 180.f;
        for (int k = 0; k < m; k++) {
          const float ang = phase + 2.f * kPi * static_cast<float>(k) / static_cast<float>(m);
          ox[movable[static_cast<std::size_t>(k)]] = radius * std::cos(ang);
          oz[movable[static_cast<std::size_t>(k)]] = radius * std::sin(ang);
        }
      }
    }
    g = h;
  }
  // (2) Pairwise relaxation with a per-pass cap: capping only at the
  // end would collapse the separation the passes built.
  for (int it = 0; it < kSeparationIterations; it++) {
    for (std::size_t i = 0; i < fs.size(); i++) {
      for (std::size_t j = i + 1; j < fs.size(); j++) {
        if (fs[i].fixed && fs[j].fixed) continue;
        const float ax = fs[i].x + ox[i], az = fs[i].z + oz[i];
        const float bx = fs[j].x + ox[j], bz = fs[j].z + oz[j];
        float dx = bx - ax, dz = bz - az;
        const float d2 = dx * dx + dz * dz;
        if (d2 >= minD2) continue;
        const float d = std::sqrt(d2);
        if (d < kNearCoincident) {
          // Near-coincident: the delta direction is meaningless, so
          // use the slot-pair hash direction (the deficit still comes
          // from the true distance).
          const unsigned hh = separation_detail::separationHash(
              static_cast<unsigned>(fs[i].slot * 31 + fs[j].slot * 17 + 7));
          const float ang = static_cast<float>(hh % 360) * kPi / 180.f;
          dx = std::cos(ang);
          dz = std::sin(ang);
        } else {
          dx /= d;
          dz /= d;
        }
        const float deficit = kMinSeparation - d;
        if (fs[i].fixed) {
          ox[j] += dx * deficit;
          oz[j] += dz * deficit;
        } else if (fs[j].fixed) {
          ox[i] -= dx * deficit;
          oz[i] -= dz * deficit;
        } else {
          const float half = deficit * 0.5f;
          ox[i] -= dx * half;
          oz[i] -= dz * half;
          ox[j] += dx * half;
          oz[j] += dz * half;
        }
      }
    }
    for (std::size_t k = 0; k < fs.size(); k++) {
      const float m2 = ox[k] * ox[k] + oz[k] * oz[k];
      if (m2 > kMaxSeparationOffset * kMaxSeparationOffset) {
        const float m = std::sqrt(m2);
        ox[k] = ox[k] / m * kMaxSeparationOffset;
        oz[k] = oz[k] / m * kMaxSeparationOffset;
      }
    }
  }
  // Cap, then clamp. The cap runs before the clamp so the clamp tests
  // the position that would actually draw.
  const float scales[4] = {1.f, 0.5f, 0.25f, 0.f};
  for (std::size_t k = 0; k < fs.size(); k++) {
    float mx = ox[k], mz = oz[k];
    const float m2 = mx * mx + mz * mz;
    if (m2 > kMaxSeparationOffset * kMaxSeparationOffset) {
      const float m = std::sqrt(m2);
      mx = mx / m * kMaxSeparationOffset;
      mz = mz / m * kMaxSeparationOffset;
    }
    float chosen = 0.f;
    for (int s = 0; s < 3; s++) {
      const float cx = fs[k].x + mx * scales[s];
      const float cz = fs[k].z + mz * scales[s];
      if (std::isfinite(cx) && std::isfinite(cz) && clear(cx, cz)) {
        chosen = scales[s];
        break;
      }
    }
    // Scale 0 (chosen stays 0) is the fallback: the authored position,
    // accepted even when clear() rejects it, because the authored
    // layout is sacred and the solver must never invent a position.
    out[static_cast<std::size_t>(fs[k].slot)] = SeparationOffset{mx * chosen, mz * chosen};
  }
  return out;
}
}  // namespace ramen
