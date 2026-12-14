// Midgame depth pass 3 (autonomous run 2026-12-10): heal stops on
// the seals 4-10 legs. Audit found the heal guidance disagreed with
// the wayfinding arrow and with the route the objective names:
//  - healGuidanceLine used an absolute 35 HP threshold while the
//    waypoint intent (midgame depth 2) steers to a shop below 50%
//    of build maxHealth, so at 45/100 or 60/140 the arrow pointed
//    at a shop the guide never mentioned.
//  - In a destination district whose shop is shut until its boss
//    falls (seals 5, 7, 10 destinations), the heal line sent the
//    party Collecting to the Market even when an open heal shop
//    sat one visited gate away (Norwich -> Elm Park kiosk,
//    Southbridge -> Lake shack), and the arrow routed to the boss.
//  - Two-hop legs through a stop district (seal 5 via the Market,
//    seal 7 via Elm Park) named no stop: longRouteClause only
//    spoke at three or more hops.
//  - The unspent-points guide line said "Spend them" for one point.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "midgame_depth3 assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
bool has(const std::string& s, const char* frag) {
  return s.find(frag) != std::string::npos;
}
std::unique_ptr<Session> midgame(int seals, AreaId area, unsigned visited) {
  auto s = std::make_unique<Session>();
  s->progress.openingVictory = true;
  for (int i = 0; i < seals; i++)
    s->bossProgress.bosses[static_cast<std::size_t>(i)].defeated = true;
  s->world.area = area;
  s->world.visited = visited;
  return s;
}
unsigned mask(std::initializer_list<AreaId> areas) {
  unsigned m = 0;
  for (auto a : areas) m |= 1u << static_cast<unsigned>(a);
  return m;
}
}  // namespace
int main() {
  const unsigned all = (1u << 12) - 1u;
  // --- Heal threshold is percent of build maxHealth, like the arrow. ---
  {
    auto s = midgame(6, AreaId::ElmPark, all);
    s->arena.players[0].health = 45;  // 45/100: below half
    require(has(s->healGuidanceLine(1), "low on health"),
            "45/100 heal line speaks");
    require(has(s->healGuidanceLine(1), "Highland Footbridge Ramen Kiosk"),
            "45/100 heal line names the open kiosk");
    s->arena.players[0].health = 50;  // exactly half: not below
    require(s->healGuidanceLine(1).empty(), "50/100 heal line silent");
    // Vitality build: 60/140 is below half, 70/140 is exactly half.
    s->levels[0].level = 11;
    s->levels[0].attributes[0] = 10;
    s->applyBuilds();
    require(s->arena.build[0].maxHealth == 140, "vitality maxHealth 140");
    s->arena.players[0].health = 60;
    require(has(s->healGuidanceLine(1), "low on health"),
            "60/140 heal line speaks");
    s->arena.players[0].health = 70;
    require(s->healGuidanceLine(1).empty(), "70/140 heal line silent");
  }
  // --- Adjacent open heal shop beats the Market Collect fallback. ---
  {
    // Seal 7 destination: Norwich shop shut until Lattice falls,
    // Elm Park kiosk always open one gate west.
    auto s = midgame(6, AreaId::NorwichStreet, all);
    s->arena.players[0].health = 20;
    const std::string line = s->healGuidanceLine(1);
    require(has(line, "Highland Footbridge Ramen Kiosk"),
            "Norwich heal line names the Elm Park kiosk");
    require(has(line, "Elm Park"), "Norwich heal line names Elm Park");
    require(!has(line, "Collect"), "Norwich heal line drops Collect");
    float x = 0, z = 0;
    Session::WaypointIntent intent{};
    require(s->wayfindingIntentWaypoint(1, x, z, intent),
            "Norwich waypoint resolves");
    require(intent == Session::WaypointIntent::NearestShop,
            "Norwich arrow steers to the heal gate, not the boss");
    require(x < 0, "Norwich heal gate is the west gate");
    // Unvisited Elm Park is never named; Market fallback stands.
    auto u = midgame(6, AreaId::NorwichStreet,
                     mask({AreaId::Market, AreaId::NorwichStreet}));
    u->arena.players[0].health = 20;
    const std::string uline = u->healGuidanceLine(1);
    require(!has(uline, "Elm Park"), "unvisited heal district unnamed");
    require(has(uline, "Market"), "unvisited fallback is the Market");
  }
  {
    // Seal 10 destination: Southbridge shop shut until Chimney
    // falls. RT-13 grid: Norwich Street is now Southbridge's west
    // neighbour, so its broth stand (one gate west) is the pick; the
    // Lake shack one gate east is the other open shop.
    auto s = midgame(9, AreaId::SouthbridgeStreet, all);
    s->arena.players[0].health = 20;
    const std::string line = s->healGuidanceLine(1);
    require(has(line, "Dead City Midnight Broth Stand"),
            "Southbridge heal line names the Norwich stand");
    require(has(line, "Norwich Street, one gate west"),
            "Southbridge heal line names Norwich Street and the gate");
    require(!has(line, "Collect"), "Southbridge heal line drops Collect");
    float x = 0, z = 0;
    Session::WaypointIntent intent{};
    require(s->wayfindingIntentWaypoint(1, x, z, intent),
            "Southbridge waypoint resolves");
    require(intent == Session::WaypointIntent::NearestShop,
            "Southbridge arrow steers to the heal gate");
    require(x < 0, "Southbridge heal gate is the west gate");
  }
  // --- Two-hop legs name the stop district they pass through. ---
  {
    // Seal 5: Portland -> Market -> Lake.
    auto s = midgame(4, AreaId::PortlandStreet, all);
    const std::string goal = s->explorationGoal();
    require(has(goal, "Market counter is on the way"),
            "seal 5 goal names the Market stop");
    require(!has(goal, "districts away"),
            "two-hop leg carries no route-length clause");
    // Seal 7: Common -> Elm Park -> Norwich.
    auto t = midgame(6, AreaId::WorcesterCommon, all);
    const std::string tgoal = t->explorationGoal();
    // RT-13 grid: Common -> Norwich is one hop south by Foster Street
    // (Common-Elm is gone), so no stop sits on the way.
    require(!has(tgoal, "Highland Footbridge Ramen Kiosk"),
            "seal 7 goal names no Elm Park stop on the direct hop");
    require(!has(tgoal, "on the way"), "seal 7 direct hop marks no stop");
    // Unvisited intermediate: no stop advertised.
    auto u = midgame(4, AreaId::PortlandStreet,
                     mask({AreaId::PortlandStreet, AreaId::QuinsigamondLake}));
    require(!has(u->explorationGoal(), "on the way"),
            "unvisited two-hop intermediate advertises no stop");
  }
  // --- Journey sweep: every midgame destination heal line resolves
  // to a named open stop or the Market, never silence at 20 HP. ---
  for (int seal = 4; seal <= 10; seal++) {
    auto s = midgame(seal - 1, bossMapArea(static_cast<BossId>(seal - 1)), all);
    s->arena.players[0].health = 20;
    const std::string line = s->healGuidanceLine(1);
    require(has(line, "low on health"), "destination heal line speaks");
    require(has(line, "Eat at") || has(line, "Market"),
            "destination heal line names a stop");
  }
  // --- Unspent points grammar: one point is "it", many are "them". ---
  {
    auto s = midgame(3, AreaId::Market, all);
    s->opening.stage = OpeningStage::Fight;
    s->progress.result = RunResult::Victory;
    s->world.enter(1);
    s->levels[0].level = 2;  // one unspent point
    const std::string guide = s->explorationGuideText(1);
    require(has(guide, "1 unspent attribute point. Spend it in the Bowl Builder"),
            "singular unspent point reads Spend it");
    s->levels[0].level = 4;  // three unspent points
    require(has(s->explorationGuideText(1), "Spend them in the Bowl Builder"),
            "plural unspent points read Spend them");
  }
  std::cout << "midgame_depth3: " << checks << " checks passed\n";
  return 0;
}
