#pragma once
// RT-11 (A): parallel rebuild of resident (graphicsMode >= 2) player models.
//
// The GL player cache in native.cpp rebuilds a slot only when its ActorKey
// changes (native.cpp drawPlayer). When several of the 12 slots go stale in the
// same frame (first frame, area entry, several players changing pose state),
// the serial path builds them one after another on the GL thread. This helper
// builds the stale slots on the engine JobPool (gameplay/job_pool.h), one slot
// per job, then commits them on the calling thread in ascending slot order.
//
// Determinism: each job writes only built[k]; the commit writes only slot
// jobs[k].index and applies exactly what the serial path applies (same builder
// arguments: buildPlayerModel(index, actorBase(player), 0, showHealth,
// bossDefeated, 0, true), same key, valid=true, ++revision). So the cache after
// a prefetch equals the cache the serial path would hold after drawing those
// players, whichever thread built which slot. With pool == nullptr, a pool with
// no workers, parallel == false, or fewer than 2 stale slots, it runs serially.
//
// Walk-cycle players (drawWalker) use walkingPlayerBase and a walking key; the
// caller leaves them to the serial path. Mode < 2 rebuilds per draw and is not
// covered here.
#include <algorithm>
#include <array>
#include <cstddef>
#include <utility>

#include "gameplay/actor_pose.h"
#include "gameplay/job_pool.h"
#include "gameplay/models.h"

namespace ramen {

struct PlayerCacheEntry {
  bool valid{};
  ActorKey key{};
  Model model;
  unsigned long long revision{};
};

struct PlayerRebuildStats {
  int rebuilt{};      // stale slots rebuilt by the last call
  bool parallel{};    // the last call used worker threads
};

class PlayerRebuild {
 public:
  static constexpr int kSlots = 12;
  std::array<PlayerCacheEntry, kSlots> entries{};

  // Marks and rebuilds stale present, non-walking slots. breathStepOf(i, p)
  // must be the same derivation drawPlayer uses for its key.
  template <class BreathStepOf>
  PlayerRebuildStats prefetchResident(JobPool* pool, bool parallel,
                                      const std::array<Player, 12>& players, bool showHealth,
                                      bool bossDefeated, BreathStepOf&& breathStepOf) {
    struct Job { int index; ActorKey key; const Player* player; };
    std::array<Job, kSlots> jobs{};
    int n = 0;
    for (int i = 0; i < kSlots; ++i) {
      const auto& p = players[static_cast<std::size_t>(i)];
      if (!p.present) continue;
      const int breath = breathStepOf(i, p);
      const ActorKey key = actorKey(p, showHealth, bossDefeated, breath, false);
      const auto& e = entries[static_cast<std::size_t>(i)];
      if (e.valid && e.key == key) continue;
      jobs[static_cast<std::size_t>(n++)] = Job{i, key, &p};
    }
    stats_ = PlayerRebuildStats{n, false};
    if (n == 0) return stats_;
    auto build = [&](int k) {
      const auto& j = jobs[static_cast<std::size_t>(k)];
      built_[static_cast<std::size_t>(k)] =
          buildPlayerModel(j.index, actorBase(*j.player), 0, showHealth, bossDefeated, 0, true);
    };
    if (parallel && pool && pool->workers() > 0 && n >= 2) {
      stats_.parallel = true;
      pool->parallelForGuided(n, build, 1, 2);
    } else {
      for (int k = 0; k < n; ++k) build(k);
    }
    for (int k = 0; k < n; ++k) {
      const auto& j = jobs[static_cast<std::size_t>(k)];
      auto& e = entries[static_cast<std::size_t>(j.index)];
      e.model = std::move(built_[static_cast<std::size_t>(k)]);
      e.key = j.key;
      e.valid = true;
      ++e.revision;
    }
    return stats_;
  }

  // The serial drawPlayer cache step, unchanged, for slots the prefetch left
  // alone (and for every slot when the prefetch is off). Returns true when it
  // rebuilt the slot.
  bool ensureSerial(int index, const Player& player, bool showHealth, bool bossDefeated,
                    int breathStep, bool walking) {
    auto& e = entries.at(static_cast<std::size_t>(index));
    const ActorKey key = actorKey(player, showHealth, bossDefeated, breathStep, walking);
    if (e.valid && e.key == key) return false;
    e.model = walking ? walkingPlayerBase(index, player)
                      : buildPlayerModel(index, actorBase(player), 0, showHealth, bossDefeated, 0, true);
    e.key = key;
    e.valid = true;
    ++e.revision;
    return true;
  }

  PlayerRebuildStats lastStats() const { return stats_; }

 private:
  std::array<Model, kSlots> built_{};
  PlayerRebuildStats stats_{};
};

}  // namespace ramen
