// World human traversal + locked-area guidance (Boss 2026-12-11: "make
// sure the world is human traversible ... let the player [know] if
// there is an area they have not unlocked yet").
//
// Human traversal. Reachability was already proven (every standable
// cell can walk back to a gate). This suite drives a simple human
// instead: hold the stick straight at the thing you want; only when
// the character visibly stops (under 0.25 units in 40 ticks) swing
// the stick 60-90 degrees for 40 ticks and aim again. From every
// entrance of every area (each gate's arrival formation, the
// Technocopia arrival, and the centre) it walks to every gate and
// every solid prop (shops, landmarks, plaques, WooBoxes, counters),
// walking and on the scooter, with the real DistrictWorld::step.
// Before this pass every district passed except Elm Park: the deep
// ponds were straight walls with no slide, so holding the stick at
// anything across a pond (the WooBox from the east arrival, the east
// gate from the centre, the south gate from the east arrival) pinned
// the player on the shore, and the pond-water circles bulged past the
// drawn rim into a bump where push-out and slide fought. The shore now
// carries a head-on push round the nearer end, committed per walker
// (area_edges.h resolveDeepWater shoreSlide), and the circles sit
// inside the water rects. The sweep also found the footbridge was a
// back door onto the water: its walkable deck ran 0.52 past each
// shore, and a walker on that stub counted as "already in the pond"
// (free to leave), so stepping off it walked onto deep water (1711 of
// 60000 random ticks ended wet). The deck now covers the land gap
// only, and standing on it never counts as being in the water.
//
// Locked areas. Boss-guarded gates are the world's only locks, and
// each district keeps an unguarded way round (Collect always returns
// to the Market), so the map now says which gates of visited
// districts are shut and what opens each, counts explored areas, and
// would mark a ??? row locked if a district ever had no open way.
#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "gameplay/world.h"
#include "gameplay/world_map.h"
namespace {
int checks = 0;
void require(bool ok, const std::string& what) {
  ++checks;
  if (!ok) {
    std::cout << "FAIL: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
struct Target {
  float x, z, r;
  std::string name;
};
std::vector<Target> targetsFor(AreaId area) {
  std::vector<Target> t;
  const auto& def = kAreas[static_cast<std::size_t>(area)];
  const float gateR = kGateTriggerRadius - 0.1f;
  if (def.west != AreaId::Count) t.push_back({def.westGateX, 0.f, gateR, "west gate"});
  if (def.east != AreaId::Count) t.push_back({def.eastGateX, 0.f, gateR, "east gate"});
  if (def.south != AreaId::Count) t.push_back({0.f, def.southGateZ, gateR, "south gate"});
  if (def.north != AreaId::Count) t.push_back({0.f, def.northGateZ, gateR, "north gate"});
  if (area == AreaId::TechnocopiaLobby) {
    t.push_back({kTechnocopiaLobbyExitX, 0.f, 1.9f, "lobby exit"});
    t.push_back({kTechnocopiaElevatorX, 0.f, 1.9f, "elevator"});
  }
  if (area == AreaId::TechnocopiaResearch) t.push_back({kTechnocopiaElevatorX, 0.f, 1.9f, "elevator"});
  for (const auto& c : kPropColliders) {
    if (c.area != area) continue;
    const std::string name = c.name;
    if (name == "gate arch post" || name.find("pond water") != std::string::npos) continue;
    // A prop beyond the walk bound is reached at the bound.
    const float tx = std::clamp(c.x, -kWalkBoundX, kWalkBoundX);
    const float tz = std::clamp(c.z, -kWalkBoundZ, kWalkBoundZ);
    const float edge = std::hypot(tx - c.x, tz - c.z);
    t.push_back({c.x, c.z, std::max(c.r + 0.32f + 0.45f, edge + 0.6f), name});
  }
  return t;
}
struct Drive {
  bool reached;
  int ticks;
  int swings;
};
Drive humanDrive(AreaId area, float sx, float sz, float tx, float tz, float r, bool scooter) {
  DistrictWorld w;
  w.enter(1u);
  w.area = area;
  w.gateCooldown = 0;
  w.scooters[0].owned = true;
  w.walkers[0].x = sx;
  w.walkers[0].z = sz;
  std::array<Input, 12> in{};
  in[0].connected = true;
  if (scooter && !w.inTechnocopia()) {
    w.step(in, 1u);  // release the entry latch
    in[0].dodge = true;
    w.step(in, 1u);
    in[0].dodge = false;
    require(w.scooters[0].riding, "scooter mounts for the sweep");
  }
  std::array<std::pair<float, float>, 40> hist{};
  float best = 1e9f;
  int sinceBest = 0, swingTicks = 0, swings = 0;
  float swingAngle = 0.f;
  for (int t = 0; t < 1800; ++t) {
    const auto& p = w.walkers[0];
    const float dx = tx - p.x, dz = tz - p.z, d = std::hypot(dx, dz);
    if (d <= r) return {true, t, swings};
    if (d < best - 0.05f) {
      best = d;
      sinceBest = 0;
    } else {
      ++sinceBest;
    }
    if (t == 0) hist.fill({p.x, p.z});
    const auto old = hist[static_cast<std::size_t>(t % 40)];
    hist[static_cast<std::size_t>(t % 40)] = {p.x, p.z};
    const bool stopped = t >= 40 && std::hypot(p.x - old.first, p.z - old.second) < 0.25f;
    float ax = dx / d, az = dz / d;
    if (swingTicks == 0 && (stopped || sinceBest > 150)) {
      ++swings;
      swingTicks = 40;
      swingAngle = ((swings % 2) ? 1.f : -1.f) * (swings > 2 ? 1.5708f : 1.0472f);
      sinceBest = 0;
    }
    if (swingTicks > 0) {
      --swingTicks;
      const float c = std::cos(swingAngle), s = std::sin(swingAngle);
      const float rx = ax * c - az * s, rz = ax * s + az * c;
      ax = rx;
      az = rz;
    }
    in[0].x = ax;
    in[0].z = az;
    w.step(in, 1u);
  }
  return {false, 1800, swings};
}
// Entrances: where travel() really lands a party arriving through each
// gate, the Technocopia arrival, and the area centre.
std::vector<std::pair<float, float>> entrancesFor(AreaId area) {
  std::vector<std::pair<float, float>> starts;
  const auto& def = kAreas[static_cast<std::size_t>(area)];
  const int sides[4] = {-1, 1, -2, 2};
  for (const int s : sides) {
    const AreaId back = s == -1 ? def.west : s == 1 ? def.east : s == -2 ? def.south : def.north;
    if (back == AreaId::Count) continue;
    DistrictWorld w;
    w.enter(1u);
    w.area = back;
    w.gateCooldown = 0;
    const auto& bdef = kAreas[static_cast<std::size_t>(back)];
    const int bs = bdef.west == area ? -1 : bdef.east == area ? 1 : bdef.south == area ? -2 : 2;
    w.walkers[0].x = bs == -1 ? bdef.westGateX : bs == 1 ? bdef.eastGateX : 0.f;
    w.walkers[0].z = bs == -2 ? bdef.southGateZ : bs == 2 ? bdef.northGateZ : 0.f;
    require(w.travel(0, 1u) && w.area == area, std::string("a party can cross into ") + def.name);
    starts.push_back({w.walkers[0].x, w.walkers[0].z});
  }
  if (area == AreaId::TechnocopiaLobby || area == AreaId::TechnocopiaResearch)
    starts.push_back({kTechnocopiaElevatorX - 1.5f, 0.f});
  starts.push_back({0.4f, 0.6f});
  return starts;
}
void humanSweep(bool scooter) {
  int trips = 0, awkward = 0;
  for (int a = 0; a < kWorldAreas; ++a) {
    const auto area = static_cast<AreaId>(a);
    const auto starts = entrancesFor(area);
    for (const auto& tg : targetsFor(area)) {
      for (const auto& st : starts) {
        ++trips;
        const auto r = humanDrive(area, st.first, st.second, tg.x, tg.z, tg.r, scooter);
        require(r.reached, std::string(scooter ? "scooter" : "walking") + ": a player holding the stick at the " +
                               tg.name + " in " + kAreas[static_cast<std::size_t>(area)].name + " from (" +
                               std::to_string(st.first) + "," + std::to_string(st.second) + ") gets there");
        if (r.swings > 0) {
          ++awkward;
          std::cout << "awkward: " << kAreas[static_cast<std::size_t>(area)].name << " " << tg.name << " swings=" << r.swings << "\n";
        }
      }
    }
  }
  // RT-13 grid: 24 directed gates (was 30), so the sweep has fewer
  // entrances; 441 trips cover every area, entrance and target (measured union).
  require(trips >= 400, "the sweep covers every area, entrance and target (" + std::to_string(trips) + " trips)");
  require(awkward == 0, std::string(scooter ? "scooter" : "walking") +
                            ": no trip needs the stick swung off the target (was 5 in Elm Park before the shore slide)");
  std::cout << (scooter ? "scooter" : "walking") << " trips=" << trips << " awkward=" << awkward << "\n";
}
// The three Elm Park trips that pinned before, pinned directly.
void elmParkShore() {
  struct Trip { float sx, sz, tx, tz, r; const char* what; };
  const Trip trips[] = {
      {3.25f, -0.90f, 4.2f, 4.8f, 1.07f, "east arrival to the WooBox across the east pond"},
      {3.25f, -0.90f, 0.f, 8.78f, kGateTriggerRadius - 0.1f, "east arrival to the south gate past the east pond"},
      {0.4f, 0.6f, 6.f, 0.f, kGateTriggerRadius - 0.1f, "centre to the east gate"},
  };
  for (const auto& t : trips) {
    for (const bool scooter : {false, true}) {
      const auto r = humanDrive(AreaId::ElmPark, t.sx, t.sz, t.tx, t.tz, t.r, scooter);
      require(r.reached && r.swings == 0 && r.ticks < 400,
              std::string("Elm Park ") + t.what + (scooter ? " (scooter)" : " (walking)") +
                  ": straight stick, no swing, under 400 ticks (took " + std::to_string(r.ticks) + ")");
    }
  }
  // The pond-water circles sit inside a deep-water rect: no bulge past
  // the drawn rim.
  int circles = 0;
  for (const auto& c : kPropColliders) {
    if (std::string(c.name).find("pond water") == std::string::npos) continue;
    ++circles;
    bool inside = false;
    for (const auto& r : kDeepWaterRects)
      if (r.area == c.area && c.x - c.r >= r.x - r.hx - 1e-4f && c.x + c.r <= r.x + r.hx + 1e-4f &&
          c.z - c.r >= r.z - r.hz - 1e-4f && c.z + c.r <= r.z + r.hz + 1e-4f)
        inside = true;
    require(inside, "pond-water circle at (" + std::to_string(c.x) + "," + std::to_string(c.z) + ") stays inside its pond rect");
  }
  require(circles == 6, "six pond-water circles");
}
// The slide never puts anyone in the water and the bridge still crosses.
void shoreSafety() {
  DistrictWorld w;
  w.enter(1u);
  w.area = AreaId::ElmPark;
  w.gateCooldown = 0;
  w.scooters[0].owned = true;
  for (auto& wk : w.walkers) { wk.x = 0.f; wk.z = -4.f; }  // the default grid puts slot 0 in the west pond
  unsigned seed = 12345u;
  auto rnd = [&]() { seed = seed * 1664525u + 1013904223u; return static_cast<float>((seed >> 8) & 0xFFFF) / 65535.f; };
  std::array<Input, 12> in{};
  in[0].connected = true;
  int wet = 0;
  for (int t = 0; t < 60000; ++t) {
    if (t % 45 == 0) {
      const float ang = rnd() * 6.2831853f;
      in[0].x = std::cos(ang);
      in[0].z = std::sin(ang);
      in[0].dodge = rnd() < 0.08f;
    } else {
      in[0].dodge = false;
    }
    // Aim at a pond centre now and then: the hardest push for the slide.
    if (t % 600 < 90) {
      const float px = (t / 600) % 2 ? 3.2f : -3.2f;
      const float dx = px - w.walkers[0].x, dz = 1.8f - w.walkers[0].z, d = std::hypot(dx, dz);
      if (d > 1e-3f) { in[0].x = dx / d; in[0].z = dz / d; }
    }
    w.step(in, 1u);
    if (w.area != AreaId::ElmPark) { w.area = AreaId::ElmPark; w.walkers[0].x = 0.f; w.walkers[0].z = -4.f; }
    for (const auto& r : kDeepWaterRects)
      if (r.area == AreaId::ElmPark && insideWaterRect(r, w.walkers[0].x, w.walkers[0].z, 0.32f) &&
          !insideWaterRect(kFootbridgeRect, w.walkers[0].x, w.walkers[0].z, 0.f))
        ++wet;
  }
  require(wet == 0, "60000 random ticks (stick, scooter, pond pushes): nobody ends a tick in deep water");
  // The gap between the ponds and the footbridge still cross north-south.
  const auto r = humanDrive(AreaId::ElmPark, 0.f, -0.5f, 0.f, 6.f, 0.5f, false);
  require(r.reached && r.swings == 0, "walking straight across between the ponds still works");
  // Direct resolver calls (no shoreSlide) keep the old rule exactly.
  float x = -3.2f, z = 0.2f;
  require(resolveDeepWater(AreaId::ElmPark, -3.2f, -0.5f, x, z) && z == -0.5f && x == -3.2f,
          "a direct call without shoreSlide is unchanged: blocked, axis reverted, no slide");
}
void lockedAreaGuidance() {
  // No district is ever fully locked with the current guard table:
  // every one has an unguarded way from the Market (Collect) or from
  // wherever the party stands, whatever has been beaten.
  for (int f = 0; f < kWorldAreas; ++f)
    for (int t = 0; t < kWorldAreas; ++t) {
      BossProgress fresh;
      require(!areaLock(static_cast<AreaId>(f), static_cast<AreaId>(t), fresh).locked,
              std::string("fresh campaign: ") + kAreas[static_cast<std::size_t>(t)].name + " is reachable without a guarded gate");
    }
  // Map header: explored count.
  DistrictWorld w;
  w.enter(1u);
  w.area = AreaId::Market;
  w.visited = 1u;
  BossProgress p;
  const std::string fresh = mapText(w, p);
  require(fresh.find("Explored: 1/12 areas; ??? rows are still to find.\n") != std::string::npos,
          "fresh map counts the explored areas and says ??? rows are still to find");
  require(fresh.find("(locked:") == std::string::npos, "the Market has no shut gate, so the fresh map marks none");
  require(fresh.find("> Worcester Public Market - Green Street food hall\n") != std::string::npos, "the Market row is unchanged");
  // Canal visited, guards undiscovered: the row names both shut gates;
  // no boss is named (C2).
  w.area = AreaId::Canal;
  w.visited |= 1u << static_cast<unsigned>(AreaId::Canal);
  const std::string canal = mapText(w, p);
  require(canal.find("Explored: 2/12 areas") != std::string::npos, "two areas explored");
  require(canal.find("> Canal District - Green / Harding link (locked: west and east gates)\n") != std::string::npos,
          "Canal row: both guarded gates read locked");
  require(canal.find("Kettle Warden") == std::string::npos && canal.find("Tonkotsu") == std::string::npos,
          "undiscovered guards stay unnamed");
  // A discovered guard's line names the gate it holds.
  p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].discovered = true;
  const std::string named = mapText(w, p);
  require(named.find("Kettle Warden (seal challenge)") != std::string::npos && named.find("- east gate") != std::string::npos,
          "a discovered guard says which gate it holds shut");
  // Beaten: that gate opens and leaves the row; its line drops the clause.
  p.bosses[static_cast<std::size_t>(BossId::KettleWarden)].defeated = true;
  const std::string open = mapText(w, p);
  require(open.find("> Canal District - Green / Harding link (locked: west gate)\n") != std::string::npos,
          "the beaten guard's gate leaves the row; the other still reads locked");
  require(open.find("Kettle Warden (seal beaten)") != std::string::npos, "a beaten guard holds no gate");
  // Portland's west gate has two guards: the gate stays locked until both
  // fall, and each living guard's line says so.
  w.area = AreaId::PortlandStreet;
  w.visited |= 1u << static_cast<unsigned>(AreaId::PortlandStreet);
  BossProgress q;
  q.bosses[static_cast<std::size_t>(BossId::CensusHen)].discovered = true;
  q.bosses[static_cast<std::size_t>(BossId::LanternFowl)].discovered = true;
  q.bosses[static_cast<std::size_t>(BossId::CensusHen)].defeated = true;
  const std::string port = mapText(w, q);
  require(port.find("(locked: west and east gates)") != std::string::npos,
          "Portland west stays locked with one of its two guards beaten");
  require(port.find("Lantern Fowl (seal challenge) - west gate") != std::string::npos ||
              port.find("Lantern Fowl (optional challenge) - west gate") != std::string::npos,
          "the remaining west guard says it holds the west gate");
  q.bosses[static_cast<std::size_t>(BossId::LanternFowl)].defeated = true;
  q.bosses[static_cast<std::size_t>(BossId::RailConductor)].defeated = true;
  require(mapText(w, q).find("> Portland Street - Union Station link, Technocopia\n") != std::string::npos,
          "every Portland guard beaten: the Portland row no longer reads locked");
  // Every map line stays short.
  std::size_t at = 0, longest = 0;
  const std::string all = mapText(w, q);
  while (at < all.size()) {
    const auto end = all.find('\n', at);
    longest = std::max(longest, (end == std::string::npos ? all.size() : end) - at);
    if (end == std::string::npos) break;
    at = end + 1;
  }
  require(longest < 120, "every map line stays under 120 chars");
}
}  // namespace
int main() {
  elmParkShore();
  shoreSafety();
  humanSweep(false);
  humanSweep(true);
  lockedAreaGuidance();
  std::cout << "world_human_traversal checks=" << checks << " PASS\n";
  return 0;
}
