// Fight-feel refinements (autonomous run 2026-12-09): telegraph
// clarity audit across all 19 bosses and telegraph callout text.
// Telegraphs must read by shape/symbol/text, never hue alone (Boss
// red-green rule). Input buffering (6-tick dodge/throw) was built
// and measured here but moved HOST_BENCH_CHECKSUM off 3521, so it
// is recorded for Boss ack in the PR, not pushed.
#include <array>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include "gameplay/session.h"
#include "gameplay/bosses/kettle_warden.h"
#include "gameplay/bosses/census_hen.h"
#include "gameplay/bosses/glassbeak.h"
#include "gameplay/bosses/rail_conductor.h"
#include "gameplay/bosses/brine_matriarch.h"
#include "gameplay/bosses/chalk_comb.h"
#include "gameplay/bosses/lattice_bantam.h"
#include "gameplay/bosses/blizzard_broody.h"
#include "gameplay/bosses/orchard_hen.h"
#include "gameplay/bosses/chimney_rooster.h"
#include "gameplay/bosses/bellringer.h"
#include "gameplay/bosses/archivist_chick.h"
#include "gameplay/bosses/broth_broker.h"
#include "gameplay/bosses/lantern_fowl.h"
#include "gameplay/bosses/chashu_emperor.h"
#include "gameplay/bosses/tonkotsu_titan.h"
#include "gameplay/bosses/truffle_tyrant.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) { std::cerr << "fight feel assertion failed: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
std::array<CombatantView,12> views() {
  std::array<CombatantView,12> v{};
  v[0]={0,3.5f,true,false,100}; v[1]={2,3.5f,true,false,100};
  return v;
}
// Drive one boss until all three attacks have telegraphed; at each
// telegraph entry the floor must show the danger ground (zones > 0)
// and the code telegraph must match the registry.
template<typename B> void auditBoss(const char* owner) {
  B b; auto v = views(); std::set<int> seen; BossState prev = b.state;
  for (int t = 0; t < 30000 && (int)seen.size() < 3; ++t) {
    b.step(v);
    if (b.state == BossState::Telegraph && prev != BossState::Telegraph) {
      const int ord = (int)b.attack;
      if (!seen.count(ord)) {
        seen.insert(ord);
        int zones = -1;
        if constexpr (requires { b.visibleZones(); }) zones = b.visibleZones().count;
        else if constexpr (requires { b.visibleZone(); })
          zones = b.visibleZone().kind == BellringerZone::None ? 0 : 1;
        require(zones > 0, "every telegraph draws its danger ground");
        int idx = 0; const AttackDef* def = nullptr;
        for (const auto& d : kAttackDefs)
          if (std::string(d.ownerBossId) == owner) { if (idx == ord) def = &d; ++idx; }
        require(def != nullptr, "registry carries the attack");
        require(B::telegraphTicks(b.attack) == def->telegraphTicks,
                "code telegraph matches registry");
        require(def->telegraphTicks >= 30, "telegraph floor is 30 ticks (0.5s)");
      }
    }
    prev = b.state;
  }
  require((int)seen.size() == 3, "all three attacks telegraph");
}
} // namespace
int main() {
  // Registry floor across all 81 signature attacks (19 bosses).
  require(kAttackDefs.size() == 81, "81 signature attacks");
  for (const auto& d : kAttackDefs)
    require(d.telegraphTicks >= 30, "no telegraph under 30 ticks");

  // Telegraph ground + timing for the 14 regionals and 3 pigs.
  auditBoss<KettleWarden>("kettle_warden");
  auditBoss<CensusHen>("census_hen");
  auditBoss<Glassbeak>("glassbeak");
  auditBoss<RailConductor>("rail_conductor");
  auditBoss<BrineMatriarch>("brine_matriarch");
  auditBoss<ChalkComb>("chalk_comb");
  auditBoss<LatticeBantam>("lattice_bantam");
  auditBoss<BlizzardBroody>("blizzard_broody");
  auditBoss<OrchardHen>("orchard_hen");
  auditBoss<ChimneyRooster>("chimney_rooster");
  auditBoss<Bellringer>("bellringer");
  auditBoss<ArchivistChick>("archivist_chick");
  auditBoss<BrothBroker>("broth_broker");
  auditBoss<LanternFowl>("lantern_fowl");
  auditBoss<ChashuEmperor>("chashu_emperor");
  auditBoss<TonkotsuTitan>("tonkotsu_titan");
  auditBoss<TruffleTyrant>("truffle_tyrant");

  // Callout text: every regional/pig attack names itself with the
  // [!] symbol and a shape-based counter; no color words carry it.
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
      require(text.rfind("[!] ", 0) == 0, "callout carries the symbol");
      require(text.size() > 20, "callout names attack and counter");
      for (const char* color : {"red", "green", "amber", "gold ring", "purple"})
        require(text.find(color) == std::string::npos, "callout never signals by hue");
    }
  }
  require(callouts == 51, "51 regional/pig callouts");

  std::cout << "fight_feel: " << checks << " checks passed\n";
  return 0;
}
