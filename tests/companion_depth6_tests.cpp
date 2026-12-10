// Companion depth pass 6 (2026-12-10): corrupt companion state fails
// closed. Audited: crew AI priorities, revive/cure triage, zone escape,
// damage-cap gate/accounting, callouts, never-start-fights (pinned by
// companion_boss_challenge), no-human hold (coop_depth4), Second Wind,
// exploration/opening formation. Valid state is byte-identical; only
// corrupt mask bits, cap arithmetic, zone counts, callout enums, timers,
// and non-finite positions change behavior.
#include <climits>
#include <cmath>
#include <cstdio>
#include <string>
#include "gameplay/opening.h"
#include "gameplay/companions.h"
using namespace ramen;
static int checks = 0;
#define CHECK(cond, msg) do { ++checks; if (!(cond)) { std::printf("FAIL [%d]: %s\n", __LINE__, msg); return 1; } } while (0)

static CompanionState crew2() {
 CompanionState cs{};
 cs.crewEnabled = true;
 cs.syncSlots(1u, false); // companions 1,2
 cs.resetForFight(1000);
 return cs;
}

int main() {
 // --- Mask bits past slot 11 are not party members: they leaked into
 // effective presence (a 21st "player") and survived syncSlots. ---
 {
  CompanionState cs{};
  cs.crewEnabled = true;
  cs.mask = 0b110u | (1u << 20);
  CHECK(cs.effectivePresence(1u) == 0b111u,
        "effective presence carries no slot past 11");
  cs.syncSlots(1u, true);
  CHECK(cs.mask == 0b110u, "syncSlots drops corrupt mask bits");
 }
 // --- Damage-cap arithmetic cannot overflow or go negative: a huge
 // boss HP wrapped the 35% cap, negative dealt let the crew commit
 // past the cap, and a corrupt in-flight egg wrapped the projection
 // back under it. The protagonist cap is the invariant. ---
 {
  CompanionState cs = crew2();
  cs.resetForFight(INT_MAX);
  CHECK(cs.maxAllowedDamage() == static_cast<int>(
            static_cast<long long>(INT_MAX) * 35 / 100),
        "cap of a huge boss HP does not overflow");
  cs.resetForFight(1000); // cap 350
  cs.companionDamageDealt = -1000;
  Arena a{};
  CHECK(!cs.canDeal(a, 500, 0),
        "negative dealt does not buy cap headroom");
  CHECK(cs.projectedDamage(a) == 0, "projection floors dealt at zero");
  cs.companionDamageDealt = 0;
  a.eggs[0].active = true; a.eggs[0].owner = 1;
  a.eggs[0].damage = INT_MAX; a.eggs[0].stacked = true;
  CHECK(cs.projectedDamage(a) > 350,
        "corrupt stacked egg saturates the projection, never wraps under");
  CHECK(!cs.canDeal(a, 10, 0), "cap gate refuses past a saturated projection");
  CHECK(CompanionState::worstEggDamage(a, 99, true, true) > 350,
        "corrupt slot reserves more than any cap, never indexes the build");
  CHECK(CompanionState::worstEggDamage(a, -1, false, false) > 350,
        "negative slot reserves more than any cap");
 }
 // --- observeBossDamage saturates instead of overflowing dealt. ---
 {
  CompanionState cs = crew2();
  Arena a{};
  a.players[1].events |= 4u;
  cs.companionDamageDealt = INT_MAX - 5;
  cs.observeBossDamage(a, 1000, 0);
  CHECK(cs.companionDamageDealt >= INT_MAX - 5,
        "dealt saturates at the top, never wraps negative");
 }
 // --- Zone margin reads only the 12 shape slots and treats a
 // non-finite point as danger, not safe ground. ---
 {
  VisibleZones vz{};
  vz.count = 99;
  vz.shapes[0].kind = ZoneKind::Circle;
  vz.shapes[0].x = 0.f; vz.shapes[0].z = 0.f; vz.shapes[0].radius = 2.f;
  const float m = CompanionState::zoneMargin(vz, 5.f, 0.f);
  CHECK(std::isfinite(m) && m > 0.f, "corrupt zone count clamps to the table");
  const float nan = std::nanf("");
  CHECK(CompanionState::zoneMargin(vz, nan, 0.f) < 0.f,
        "non-finite point is danger, never safe ground");
 }
 // --- Corrupt callout enum never speaks a routine line. ---
 {
  CompanionState cs = crew2();
  cs.noteCallout(static_cast<CompanionState::CrewCallout>(99));
  CHECK(cs.takeCallout().empty(), "corrupt callout event queues nothing");
  cs.pendingCallout = static_cast<CompanionState::CrewCallout>(-3);
  CHECK(cs.takeCallout().empty(), "corrupt pending callout speaks nothing");
  CHECK(cs.pendingCallout == CompanionState::CrewCallout::None,
        "corrupt pending callout clears");
 }
 // --- Second Wind timer cannot overflow past the revive: a corrupt
 // INT_MAX timer wrapped negative and the solo human never revived. ---
 {
  CompanionState cs{};
  cs.secondWindEnabled = true;
  cs.secondWindTimer = INT_MAX;
  Arena a{};
  a.players[0].health = 0;
  CHECK(cs.stepSecondWind(a, 1u), "second wind still holds off defeat");
  CHECK(a.players[0].health == 50, "corrupt timer revives instead of wrapping");
 }
 // --- Non-finite companion position repairs instead of persisting:
 // exploration formation snapped only on distance, and NaN distance
 // never snapped, so the crew member was lost for the session. ---
 {
  CompanionState cs = crew2();
  DistrictWorld w{};
  w.exploring = true;
  w.area = AreaId::Market;
  w.walkers[0].x = 0.f; w.walkers[0].z = 0.f;
  w.walkers[1].x = std::nanf(""); w.walkers[1].z = 0.f;
  cs.stepExplorationFormation(w, 1u);
  CHECK(std::isfinite(w.walkers[1].x) && std::isfinite(w.walkers[1].z),
        "NaN companion walker snaps back to the formation");
 }
 // --- Combat synthesis with a non-finite companion or boss position
 // emits a neutral input, never NaN movement/aim into the arena. ---
 {
  CompanionState cs = crew2();
  Arena a{};
  a.players[0].health = 100;
  a.players[1].health = 100; a.players[1].x = std::nanf("");
  a.players[1].inventory = 6;
  a.players[2].health = 100; a.players[2].inventory = 6;
  std::array<Input, 12> in{};
  cs.synthesizeCombatInputs(in, a, 1u, std::nanf(""), 0.f,
                            BossState::Approach, true, true);
  for (int c = 1; c <= 2; ++c) {
   const Input& i = in[static_cast<std::size_t>(c)];
   CHECK(std::isfinite(i.x) && std::isfinite(i.z) &&
         std::isfinite(i.aimX) && std::isfinite(i.aimZ),
         "synthesized companion input is always finite");
  }
 }
 // --- Channel stand point with a corrupt target fails closed. ---
 {
  CompanionState cs = crew2();
  Arena a{};
  float x = 9.f, z = 9.f;
  cs.channelStandPoint(a, true, std::nanf(""), 0.f, 0.f, 0.f, x, z);
  CHECK(std::isfinite(x) && std::isfinite(z),
        "channel stand point is finite for a corrupt target");
  CHECK(cs.assignedHelper(a, std::nanf(""), 0.f) == -1,
        "no helper assigned to a corrupt target point");
 }
 std::printf("companion_depth6: %d checks passed\n", checks);
 return 0;
}
