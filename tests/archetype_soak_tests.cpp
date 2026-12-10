// Archetype soak (autonomous refinement run, 2026-12-09): long
// stochastic emulated-controller runs hunting what only long runs find.
// Every stochastic failure reproduces from its seed: seed, presence,
// and tick are printed on any failure. Policies produce only Input
// frames through Session::step, decided at human cadence (held 5
// ticks), with directed exploration headings so parties actually
// cross gates and reach shops instead of wandering one district.
//
// Lanes:
//  1. Exploration soak: many seeds, presence cycle, crew on some;
//     finite walkers, valid area, guidance never blank while
//     exploring, save/load round-trip of the campaign records at
//     random exploration points.
//  2. Fight soak: every regional boss, several seeds, stochastic
//     party aiming at the real boss position (RegionalFight::bossX/Z,
//     never the arena's Golden decoy); fight must resolve inside the
//     budget and party+boss HP must never freeze for 6000 ticks.
//  3. Presence churn + restore equivalence: pads drop and rejoin;
//     full 43-record restore must reproduce the replay hash
//     immediately, and core progression records must still match
//     after 600 identical input ticks. (Transient state such as
//     confirm-held and walker velocity is not persisted by design,
//     so exact post-step equality is not asserted.)
//  4. Companion soak: 12-player mixed stochastic party, directed
//     headings, gate crossings counted, party spread bounded.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include "gameplay/session.h"
#include "gameplay/qa_lab.h"
#include "gameplay/replay.h"

namespace {
long checks = 0;
[[noreturn]] void fail(const std::string& what) {
  std::cerr << "archetype_soak assertion failed: " << what << "\n";
  std::exit(1);
}
void require(bool v, const std::string& what) {
  ++checks;
  if (!v) fail(what);
}
using namespace ramen;
using Inputs = std::array<Input, 12>;

void skipToExploring(Session& s, unsigned presence) {
  s.opening = MarketOpening::afterOrder();
  s.progress.result = RunResult::Defeat;
  s.progress.defeats = 1;
  s.progress.genoGreeted = true;
  s.world.enter(presence);
}

float headingX = 1.f, headingZ = 0.f;
Input randFrame(std::mt19937& rng, bool inFight) {
  std::uniform_real_distribution<float> u(0.f, 1.f);
  std::uniform_real_distribution<float> ax(-1.f, 1.f);
  Input in{};
  in.connected = true;
  const float roll = u(rng);
  if (roll < 0.55f) {
    in.x = headingX + ax(rng) * 0.35f;
    in.z = headingZ + ax(rng) * 0.35f;
  } else if (roll < 0.8f) {
    in.x = ax(rng);
    in.z = ax(rng);
  }
  in.aimX = ax(rng);
  in.aimZ = ax(rng);
  if (u(rng) < (inFight ? 0.35f : 0.04f)) in.fire = true;
  if (u(rng) < 0.10f) in.interact = true;
  if (u(rng) < 0.05f) in.cancel = true;
  if (u(rng) < 0.08f) in.dodge = true;
  if (u(rng) < 0.08f) in.guard = true;
  if (u(rng) < 0.08f) in.collect = true;
  if (u(rng) < 0.06f) in.charge = true;
  if (u(rng) < 0.03f) in.lockToggle = true;
  if (u(rng) < 0.03f) in.aimHold = true;
  return in;
}
void rotateHeading(int seed, int tick) {
  const int dir = (tick / 1500 + seed) % 4;
  headingX = dir == 0 ? 1.f : dir == 1 ? -1.f : 0.f;
  headingZ = dir == 2 ? 1.f : dir == 3 ? -1.f : 0.f;
}
std::string ctx(const std::string& lane, int seed, int tick) {
  return std::string(lane) + " seed=" + std::to_string(seed) +
         " tick=" + std::to_string(tick);
}
}  // namespace

int main() {
  long long totalTicks = 0;
  const unsigned presences[4] = {1u, 15u, 4095u, 3u};

  // Lane 1: exploration soak.
  {
    int crossings = 0, saveChecks = 0, guideChecks = 0, fights = 0;
    for (int seed = 1; seed <= 24; ++seed) {
      const unsigned presence = presences[seed % 4];
      auto s = std::make_unique<Session>();
      s->setSoloOptions(seed % 4 == 0, seed % 8 == 0);
      s->assignFreshCampaignId(static_cast<std::uint64_t>(seed));
      skipToExploring(*s, presence);
      std::array<std::mt19937, 12> rngs;
      for (int i = 0; i < 12; ++i) rngs[i].seed(seed * 1000u + i);
      Inputs held{};
      AreaId lastArea = s->world.area;
      bool inFight = false;
      for (int t = 0; t < 30000; ++t) {
        if (t % 1500 == 0) rotateHeading(seed, t);
        if (t % 5 == 0)
          for (int i = 0; i < 12; ++i)
            if (presence & (1u << i))
              held[i] = randFrame(rngs[i], s->regional.has_value());
        s->step(held, presence);
        ++totalTicks;
        for (int i = 0; i < 12; ++i) {
          const auto& w = s->world.walkers[i];
          require(std::isfinite(w.x) && std::isfinite(w.z),
                  ctx("exploration finite walker", seed, t));
        }
        require(static_cast<int>(s->world.area) <
                    static_cast<int>(AreaId::Count),
                ctx("exploration valid area", seed, t));
        if (s->world.area != lastArea) {
          ++crossings;
          lastArea = s->world.area;
        }
        if (s->regional.has_value() && !inFight) {
          inFight = true;
          ++fights;
        } else if (!s->regional.has_value()) {
          inFight = false;
        }
        if (t % 120 == 0 && s->world.exploring && !s->regional.has_value()) {
          ++guideChecks;
          require(!s->explorationGuideText(presence).empty(),
                  ctx("exploration guidance never blank", seed, t));
        }
        if (t % 2000 == 1999 && !s->regional.has_value()) {
          ++saveChecks;
          auto dst = std::make_unique<Session>();
          dst->setSoloOptions(seed % 4 == 0, false);
          std::string detail;
          int passed = 0, failed = 0;
          require(qaCodecRoundTripSession(*s, *dst, detail, passed, failed),
                  ctx("exploration full save restore: " + detail, seed, t));
          require(replayStateHash(*s) == replayStateHash(*dst),
                  ctx("exploration restore hash equality", seed, t));
        }
      }
    }
    require(crossings > 100, "exploration soak actually crosses gates");
    std::cout << "exploration: 24 seeds x 30000 ticks, crossings=" << crossings
              << " fightsEntered=" << fights << " saveChecks=" << saveChecks
              << " guideChecks=" << guideChecks << "\n";
  }

  // Lane 2: fight soak, every regional boss.
  {
    int fights = 0, resolved = 0;
    for (int b = 0; b < 14; ++b) {
      for (int seed = 1; seed <= 4; ++seed) {
        const unsigned presence = presences[(b + seed) % 4];
        auto s = std::make_unique<Session>();
        s->setSoloOptions(seed % 4 == 0, false);
        skipToExploring(*s, presence);
        require(s->startRegionalFight(static_cast<BossId>(b), presence),
                "fight soak boss " + std::to_string(b) + " starts");
        s->regionalCinematicDoneThisFight = true;
        ++fights;
        std::array<std::mt19937, 12> rngs;
        for (int i = 0; i < 12; ++i)
          rngs[i].seed(seed * 7919u + b * 131u + i);
        Inputs held{};
        int lastHp = -1, stale = 0;
        bool done = false;
        for (int t = 0; t < 30000; ++t) {
          if (t % 5 == 0)
            for (int i = 0; i < 12; ++i)
              if (presence & (1u << i)) {
                held[i] = randFrame(rngs[i], true);
                if (s->regional.has_value()) {
                  const auto& a = s->regional->arena();
                  const auto& p = a.players[i];
                  const float dx = s->regional->bossX() - p.x;
                  const float dz = s->regional->bossZ() - p.z;
                  const float d = std::hypot(dx, dz);
                  if (d > 0.01f) {
                    held[i].aimX = dx / d;
                    held[i].aimZ = dz / d;
                  }
                  if ((rngs[i]() % 2u) == 0 && d > 3.f) {
                    held[i].x = dx / d;
                    held[i].z = dz / d;
                  }
                  if (p.inventory == 0)
                    held[i].collect = (rngs[i]() % 3u) == 0;
                }
              }
          s->step(held, presence);
          ++totalTicks;
          if (!s->regional.has_value()) {
            done = true;
            ++resolved;
            break;
          }
          int hp = s->regional->bossHealth();
          const auto& a = s->regional->arena();
          for (int i = 0; i < 12; ++i) {
            const auto& p = a.players[i];
            require(std::isfinite(p.x) && std::isfinite(p.z) &&
                        p.health >= 0 && p.inventory >= 0,
                    ctx("fight arena invariant", seed, t) +
                        " boss=" + std::to_string(b));
            hp += p.health;
          }
          if (hp == lastHp) {
            ++stale;
          } else {
            stale = 0;
            lastHp = hp;
          }
          require(stale <= 6000,
                  ctx("fight HP never freezes 6000 ticks", seed, t) +
                      " boss=" + std::to_string(b));
        }
        require(done, "fight soak resolves boss=" + std::to_string(b) +
                          " seed=" + std::to_string(seed));
      }
    }
    std::cout << "fights: " << fights << " resolved=" << resolved << "\n";
  }

  // Lane 3: presence churn + restore equivalence.
  {
    int equivChecks = 0, presenceChanges = 0;
    for (int seed = 1; seed <= 12; ++seed) {
      auto s = std::make_unique<Session>();
      s->setSoloOptions(seed % 3 == 0, false);
      s->assignFreshCampaignId(static_cast<std::uint64_t>(seed));
      unsigned presence = 15u;
      skipToExploring(*s, presence);
      std::mt19937 rng(seed * 31337u);
      std::array<std::mt19937, 12> rngs;
      for (int i = 0; i < 12; ++i) rngs[i].seed(seed * 1000u + i);
      Inputs held{};
      for (int t = 0; t < 20000; ++t) {
        if (t % 700 == 699) {
          const unsigned next = 1u | (rng() & 4094u);
          if (next != presence) {
            presence = next;
            ++presenceChanges;
          }
        }
        if (t % 1500 == 0) rotateHeading(seed, t);
        if (t % 5 == 0)
          for (int i = 0; i < 12; ++i)
            if (presence & (1u << i))
              held[i] = randFrame(rngs[i], s->regional.has_value());
        s->step(held, presence);
        ++totalTicks;
        for (int i = 0; i < 12; ++i) {
          const auto& w = s->world.walkers[i];
          require(std::isfinite(w.x) && std::isfinite(w.z),
                  ctx("churn finite walker", seed, t));
        }
        if (t % 3000 == 2999 && !s->regional.has_value() &&
            s->world.exploring) {
          ++equivChecks;
          auto dst = std::make_unique<Session>();
          dst->setSoloOptions(seed % 3 == 0, false);
          std::string detail;
          int passed = 0, failed = 0;
          require(qaCodecRoundTripSession(*s, *dst, detail, passed, failed),
                  ctx("churn full restore: " + detail, seed, t));
          require(replayStateHash(*s) == replayStateHash(*dst),
                  ctx("churn restore hash equality", seed, t));
          std::array<std::mt19937, 12> r1 = rngs;
          Inputs h1 = held;
          for (int k = 0; k < 600; ++k) {
            if (k % 5 == 0)
              for (int i = 0; i < 12; ++i)
                if (presence & (1u << i))
                  h1[i] = randFrame(r1[i], s->regional.has_value());
            s->step(h1, presence);
            dst->step(h1, presence);
            totalTicks += 2;
          }
          // Core progression must not diverge across a restore.
          // Domain worldDay is excluded: it syncs from the clock,
          // whose tick phase is transient, so a day boundary can
          // land a few ticks apart across a restore. Quest stages
          // are excluded: discovery routes on Confirm edges, and
          // confirm-held state is deliberately not persisted (a
          // button held across a restart must not confirm), so the
          // same press can discover in one copy and not the other.
          require(saveProgress(s->progress) == saveProgress(dst->progress),
                  ctx("churn core progress stable", seed, t));
          require(saveBossProgress(s->bossProgress) ==
                      saveBossProgress(dst->bossProgress),
                  ctx("churn core boss progress stable", seed, t));
          require(saveLevels(s->levels) == saveLevels(dst->levels),
                  ctx("churn core levels stable", seed, t));
        }
      }
    }
    std::cout << "churn: 12 seeds x 20000 ticks, presenceChanges="
              << presenceChanges << " equivChecks=" << equivChecks << "\n";
  }

  // Lane 4: companion soak, 12-player mixed stochastic party.
  {
    int crossings = 0;
    float maxSpread = 0.f;
    for (int seed = 1; seed <= 4; ++seed) {
      auto s = std::make_unique<Session>();
      s->setSoloOptions(false, false);
      skipToExploring(*s, 4095u);
      std::array<std::mt19937, 12> rngs;
      for (int i = 0; i < 12; ++i) rngs[i].seed(seed * 5557u + i);
      Inputs held{};
      AreaId lastArea = s->world.area;
      for (int t = 0; t < 20000; ++t) {
        if (t % 1500 == 0) rotateHeading(seed, t);
        if (t % 5 == 0)
          for (int i = 0; i < 12; ++i)
            held[i] = randFrame(rngs[i], s->regional.has_value());
        s->step(held, 4095u);
        ++totalTicks;
        if (s->world.area != lastArea) {
          ++crossings;
          lastArea = s->world.area;
        }
        if (t % 30 == 0 && !s->regional.has_value())
          for (int i = 0; i < 12; ++i)
            for (int j = i + 1; j < 12; ++j) {
              const float d = std::hypot(s->world.walkers[i].x -
                                             s->world.walkers[j].x,
                                         s->world.walkers[i].z -
                                             s->world.walkers[j].z);
              require(std::isfinite(d),
                      ctx("companion spread finite", seed, t));
              if (d > maxSpread) maxSpread = d;
            }
      }
    }
    require(crossings > 0, "12-player party crosses gates under soak");
    require(maxSpread < 14.f, "12-player party spread stays bounded");
    std::cout << "companions: 4 seeds x 20000 ticks, crossings=" << crossings
              << " maxSpread=" << maxSpread << "\n";
  }

  std::cout << "archetype_soak tests: " << checks << " checks passed, "
            << totalTicks << " ticks soaked\n";
  return 0;
}
