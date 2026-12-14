// Batch F host equivalent: the map pass cycles the destination through
// all 12 areas, and fullrun_verify.py depends on the report fields, the
// destination order, and the BUTTON_1 map binding. This suite pins the
// host side of that contract: the 12-step cycle, the map order, and the
// route to every destination from the Market. The BUTTON_1 binding
// itself (DEFAULT_KEYS[8] == KEYCODE_BUTTON_1) is pinned in the Java
// chaos checks, which compile the production Controllers class.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/world_map.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "fullrun map expansion assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
bool near(float a, float b, float eps = 0.01f) { return std::fabs(a - b) <= eps; }
}  // namespace
int main() {
  // --- Destination indices: 0..11 are areas, 12 clears (mapDestination(12)) ---
  {
    for (int i = 0; i <= 12; ++i)
      require(mapDestinationIndexValid(i), "destination indices 0..12 are valid");
    require(!mapDestinationIndexValid(-1) && !mapDestinationIndexValid(13),
            "destination indices outside 0..12 are invalid, never clamped");
    require(mapDestinationIndexValid(static_cast<int>(AreaId::Count)),
            "index 12 is Count: the clear destination");
  }
  // --- Navigation follows the same visited-only destination rule as manual picks ---
  {
    MapState map;
    const unsigned visited=(1u<<static_cast<unsigned>(AreaId::Market)) |
        (1u<<static_cast<unsigned>(AreaId::PortlandStreet));
    require(openMap(map,1),"player 2 opens the map");
    require(!cycleMapDestination(map,0,AreaId::Market,visited,1),"another player cannot change the route");
    require(!cycleMapDestination(map,1,AreaId::Market,visited,0),"a neutral direction does not move the route");
    require(cycleMapDestination(map,1,AreaId::Market,visited,1) && map.destination==AreaId::PortlandStreet,
            "forward navigation skips undiscovered districts");
    require(cycleMapDestination(map,1,AreaId::Market,visited,-1) && map.destination==AreaId::PortlandStreet,
            "reverse navigation wraps over undiscovered districts");
    require(cycleMapDestination(map,1,AreaId::Count,visited,1) && map.destination==AreaId::PortlandStreet,
            "the default route with no destination starts at the first visited area in map order");
    require(closeMap(map,1) && !cycleMapDestination(map,1,AreaId::Market,visited,1),
            "a closed map cannot accept navigation");
  }
  // --- With every district visited, the cycle follows the map order ---
  {
    MapState map;
    constexpr int count=static_cast<int>(AreaId::Count);
    constexpr unsigned allVisited=(1u<<count)-1;
    require(openMap(map,0),"player 1 opens the map");
    for (int index=0;index<count;++index) {
      require(cycleMapDestination(map,0,map.destination,allVisited,1) &&
              map.destination==kMapOrder[static_cast<std::size_t>(index)],"navigation visits each area in map order");
    }
    require(cycleMapDestination(map,0,map.destination,allVisited,1) &&
            map.destination==kMapOrder[0],"forward navigation wraps to the first area on the map");
    require(cycleMapDestination(map,0,map.destination,allVisited,-1) &&
            map.destination==AreaId::TechnocopiaResearch,"reverse navigation wraps to the last area on the map");
  }
  // --- The map lists all 12 areas west to east, in one fixed order ---
  {
    DistrictWorld w;
    w.area = AreaId::Market;
    w.visited = (1u << static_cast<unsigned>(AreaId::Count)) - 1u;
    BossProgress bp;
    const std::string text = mapText(w, bp);
    // RT-13 grid: north row, then south row, each west to east.
    const char* order[12] = {"Worcester Common -", "Portland Street -", "Worcester Public Ramen Market",
                             "Canal Ramen District -", "Kelley Square -", "Elm Park -", "Norwich Street -",
                             "Southbridge Street -", "Quinsigamond Lake -",
                             "Shrewsbury Street -", "Technocopia Lobby -",
                             "Technocopia Ramen Research -"};
    std::size_t at = 0;
    for (const auto* name : order) {
      const auto pos = text.find(name, at);
      require(pos != std::string::npos, "the map lists every area in order");
      require(pos >= at, "the map order is row by row, west to east");
      at = pos + 1;
    }
    require(text.find("Seals: 0/14") != std::string::npos, "the map header carries the seal count");
  }
  // --- A route exists from the Market to every destination, with pinned distances ---
  {
    const std::pair<AreaId, float> pinned[12] = {
        {AreaId::Market, 0},          {AreaId::Canal, 13},
        {AreaId::KelleySquare, 26},   {AreaId::PortlandStreet, 13},
        {AreaId::WorcesterCommon, 26}, {AreaId::NorwichStreet, 26 + kMapEdgeNorthSouth},
        {AreaId::SouthbridgeStreet, 13 + kMapEdgeNorthSouth}, {AreaId::QuinsigamondLake, kMapEdgeNorthSouth},
        {AreaId::ShrewsburyStreet, 26 + kMapEdgeNorthSouth}, {AreaId::ElmPark, 39 + kMapEdgeNorthSouth},
        {AreaId::TechnocopiaLobby, 15}, {AreaId::TechnocopiaResearch, 17},
    };
    for (const auto& [dest, dist] : pinned) {
      const auto r = mapRoute(AreaId::Market, dest);
      require(!r.path.empty() && r.path.front() == AreaId::Market &&
                  r.path.back() == dest,
              "the Market reaches every destination");
      require(near(r.distance, dist), "the Market route distance is pinned");
      require(near(r.walkSeconds, dist / 3.6f), "the walk time is distance / 3.6");
      require(near(r.scooterSeconds, dist / 7.2f), "the scooter time is distance / 7.2");
    }
    // RT-13 grid: the Norwich route runs west through Portland Street and
    // the Common, so the first hop out of the Market is the west gate.
    require(firstHopGateText(AreaId::Market, AreaId::NorwichStreet) == "Take the west gate",
            "the first hop toward Norwich is the west gate");
  }
  // --- The route line fullrun_verify.py screenshots: fields and rounding ---
  {
    DistrictWorld w;
    w.area = AreaId::Market;
    w.visited = (1u << static_cast<unsigned>(AreaId::Count)) - 1u;
    BossProgress bp;
    const std::string toCanal = mapText(w, bp, AreaId::Canal);
    require(toCanal.find("Route to Canal Ramen District: Worcester Public Ramen Market -> Canal Ramen District | walk 4s | scooter 2s") !=
                std::string::npos,
            "the route line names the destination and the hops");
    require(toCanal.find("walk 4s") != std::string::npos,
            "the 13-unit walk reads 4s (13/3.6 rounds to 4)");
    require(toCanal.find("scooter 2s") != std::string::npos,
            "the 13-unit scooter ride reads 2s (13/7.2 rounds to 2)");
    const std::string toResearch = mapText(w, bp, AreaId::TechnocopiaResearch);
    require(toResearch.find("Route to Technocopia Ramen Research: Worcester Public Ramen Market -> Portland Street -> Technocopia Lobby -> Technocopia Ramen Research") != std::string::npos,
            "the route line reaches the research floor");
    require(toResearch.find("walk 5s") != std::string::npos,
            "the 17-unit walk reads 5s (17/3.6 rounds to 5)");
    // No destination set: no route line at all.
    const std::string noDest = mapText(w, bp);
    require(noDest.find("Route to ") == std::string::npos,
            "no destination means no route line");
  }
  std::cout << "fullrun_map_expansion tests: " << checks << " checks passed\n";
  return 0;
}
