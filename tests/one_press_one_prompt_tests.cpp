// One press, one prompt. The guide may show a player at most one
// "Press Confirm" line, and that line is the branch the press takes.
// Before this, 115 spots in a fresh city showed two lines: a walk-up
// speaker and the pet at their feet, a monologue speaker and a
// WooBox or plaque, June's line beside the Miss Ramen door, Bram's
// chat beside a resident. The press always did the first; the second
// was a promise Confirm never kept. The Stuggle Brother also answered
// any player's press whenever anyone stood beside him; now only the
// player beside him talks to him, and the guide says so.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
using namespace ramen;
using Inputs = std::array<Input, 12>;
namespace {
long checks = 0;
void require(bool v, const std::string& what) {
  ++checks;
  if (!v) {
    std::cerr << "one press one prompt assertion failed: " << what << "\n";
    std::exit(1);
  }
}
Inputs idle() {
  Inputs in{};
  for (auto& i : in) i.connected = true;
  return in;
}
std::unique_ptr<Session> explore(AreaId area, unsigned presence, bool allDefeated, int hour) {
  auto s = std::make_unique<Session>();
  s->opening.stage = OpeningStage::Fight;
  s->progress.beginRun(RunKind::Opening);
  s->arena = makeOpeningFight();
  s->applyBuilds();
  s->arena.setPresence(presence);
  s->meal.beginFight();
  s->progress.result = RunResult::Victory;
  s->progress.openingVictory = true;
  s->world.enter(presence);
  s->world.area = area;
  s->clock.minuteOfDay = hour * 60;
  if (allDefeated)
    for (auto& b : s->bossProgress.bosses) b.defeated = true;
  return s;
}
void place(Session& s, unsigned player, float x, float z) {
  s.world.walkers[player].x = x;
  s.world.walkers[player].z = z;
}
// Settle two idle ticks at a spot, then pin the walker back on it.
void settle(Session& s, unsigned presence, float x, float z, unsigned players) {
  for (unsigned p = 0; p < players; p++) place(s, p, x, z);
  s.step(idle(), presence);
  s.step(idle(), presence);
  for (unsigned p = 0; p < players; p++) place(s, p, x, z);
}
void press(Session& s, unsigned player, unsigned presence) {
  auto in = idle();
  s.step(in, presence);
  in[player].interact = true;
  s.step(in, presence);
}
// The player's "Press Confirm" lines in the guide, Hold Guard lines
// (a different button) left out.
std::vector<std::string> confirmLines(const std::string& guide, unsigned player) {
  std::string label;
  appendPlayerLabel(label, player);
  label += ": ";
  std::vector<std::string> out;
  std::size_t p = 0;
  while (p < guide.size()) {
    std::size_t e = guide.find('\n', p);
    if (e == std::string::npos) e = guide.size();
    const std::string line = guide.substr(p, e - p);
    if (line.rfind(label, 0) == 0 && line.find("Press Confirm") != std::string::npos &&
        line.find("Hold Guard") == std::string::npos)
      out.push_back(line);
    p = e + 1;
  }
  return out;
}
bool anyPetted(const Session& s) {
  for (const auto& pet : s.streetPets.pets)
    if (pet.petCooldown > 0) return true;
  return false;
}
std::string where(AreaId a, float x, float z) {
  return "area " + std::to_string(static_cast<int>(a)) + " (" + std::to_string(x) + "," +
         std::to_string(z) + ")";
}
}  // namespace

int main() {
  // --- The sweep: one Confirm line per player, everywhere ---
  {
    long spots = 0, prompted = 0;
    for (int state = 0; state < 2; state++)
      for (int hour : {8, 13, 21})
        for (unsigned players : {1u, 2u}) {
          const unsigned presence = players == 1 ? 1u : 3u;
          for (int a = 0; a < kWorldAreas; a++)
            for (float x = -7.f; x <= 7.f; x += 0.5f)
              for (float z = -5.f; z <= 9.f; z += 0.5f) {
                auto s = explore(static_cast<AreaId>(a), presence, state == 1, hour);
                settle(*s, presence, x, z, players);
                const std::string g = s->explorationGuideText(presence);
                for (unsigned p = 0; p < players; p++) {
                  const auto lines = confirmLines(g, p);
                  ++spots;
                  if (!lines.empty()) ++prompted;
                  std::string all;
                  for (const auto& l : lines) all += " | " + l;
                  require(lines.size() <= 1, where(static_cast<AreaId>(a), x, z) + " hour " +
                                                 std::to_string(hour) + " P" + std::to_string(p + 1) +
                                                 " shows " + std::to_string(lines.size()) +
                                                 " Confirm lines" + all);
                }
              }
        }
    require(prompted > 1000, "the sweep reaches many prompted spots (" + std::to_string(prompted) + ")");
    std::cout << "sweep: " << spots << " player-spots, " << prompted << " with one Confirm line\n";
  }

  // --- Former double spots: the kept line is the press ---
  // A walk-up or monologue speaker standing over a pet: the guide
  // names the speaker, and the press pets nobody.
  {
    struct Spot { AreaId area; float x, z; };
    const Spot spots[] = {{AreaId::Market, 1.5f, -5.f},
                          {AreaId::Canal, -3.f, -3.5f},
                          {AreaId::KelleySquare, -3.5f, 4.f},
                          {AreaId::WorcesterCommon, -2.f, 4.5f}};
    for (const auto& sp : spots) {
      auto s = explore(sp.area, 1u, false, 8);
      settle(*s, 1u, sp.x, sp.z, 1);
      const auto lines = confirmLines(s->explorationGuideText(1u), 0);
      require(lines.size() == 1, where(sp.area, sp.x, sp.z) + " shows one Confirm line");
      require(lines[0].find("Press Confirm to talk to") != std::string::npos,
              where(sp.area, sp.x, sp.z) + " names the speaker: " + lines[0]);
      require(lines[0].find(" to pet ") == std::string::npos, "no pet line at a speaker");
      press(*s, 0, 1u);
      require(!anyPetted(*s), where(sp.area, sp.x, sp.z) + " the press pets nobody");
    }
  }
  // June beside the Miss Ramen door: the door line stays, June's line
  // goes, and the press steps inside.
  {
    auto s = explore(AreaId::SouthbridgeStreet, 1u, false, 8);
    settle(*s, 1u, -4.5f, -2.f, 1);
    const auto lines = confirmLines(s->explorationGuideText(1u), 0);
    require(lines.size() == 1 && lines[0].find("step inside Miss Ramen") != std::string::npos,
            "the Miss Ramen door shows only the door line");
    press(*s, 0, 1u);
    require(s->shopVisit.active, "the press steps inside Miss Ramen");
  }
  // Bram's chat over a Southbridge resident: the chat line stays.
  for (AreaId a : {AreaId::QuinsigamondLake, AreaId::ShrewsburyStreet}) {
    auto s = explore(a, 1u, false, 8);
    settle(*s, 1u, 2.f, 2.5f, 1);
    const auto lines = confirmLines(s->explorationGuideText(1u), 0);
    if (lines.empty()) continue;  // Bram walks; the sweep already holds the count
    require(lines.size() == 1, where(a, 2.f, 2.5f) + " shows one Confirm line");
  }

  // --- The Stuggle Brother answers the player beside him ---
  {
    auto s = explore(AreaId::KelleySquare, 3u, false, 13);
    auto& chashu = s->bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)];
    chashu.discovered = chashu.encountered = chashu.defeated = true;
    s->step(idle(), 3u);
    require(s->stuggle.present, "the Stuggle Brother is present at 13:00");
    // Let the VIBE CHECK run out so a press reaches the talk branch.
    place(*s, 0, s->stuggle.x, s->stuggle.z);
    place(*s, 1, -3.f, -3.f);
    s->step(idle(), 3u);
    for (int t = 0; t < 160; t++) s->step(idle(), 3u);
    require(!s->stuggle.encounterActive && s->stuggle.cooldownTicks > 0, "the encounter is over");
    s->stuggle.x = 5.5f;
    s->stuggle.z = -2.5f;
    place(*s, 0, 5.5f, -2.5f);
    place(*s, 1, -3.f, -3.f);
    require(!s->atOpenShopDoor(0) && s->talkCandidates(0).empty(), "P1 stands only by the brother");
    const std::string g = s->explorationGuideText(3u);
    const auto p1 = confirmLines(g, 0);
    const auto p2 = confirmLines(g, 1);
    require(p1.size() == 1 && p1[0].find("talk to the Stuggle Brother") != std::string::npos,
            "the guide tells P1 to talk to the brother");
    require(p2.empty(), "P2, across the square, is offered nothing");
    // P2's press across the square does not reach him.
    press(*s, 1, 3u);
    require(s->stuggle.activity != StuggleActivity::TalkToPlayer,
            "a press across the square does not talk to the brother");
    place(*s, 0, 5.5f, -2.5f);
    place(*s, 1, -3.f, -3.f);
    s->stuggle.x = 5.5f;
    s->stuggle.z = -2.5f;
    require(confirmLines(s->explorationGuideText(3u), 0).size() == 1, "P1 is still offered the brother");
    press(*s, 0, 3u);
    require(s->stuggle.activity == StuggleActivity::TalkToPlayer, "P1's press talks to the brother");
  }
  // Another player's paged banner does not take the press: P2 starts
  // Brother Amos Tally's sermon (five pages) across the square, and
  // P1's press beside the Stuggle Brother still talks to him, not
  // turns P2's page.
  {
    auto s = explore(AreaId::KelleySquare, 3u, false, 13);
    auto& chashu = s->bossProgress.bosses[static_cast<std::size_t>(BossId::ChashuEmperor)];
    chashu.discovered = chashu.encountered = chashu.defeated = true;
    s->step(idle(), 3u);
    place(*s, 0, s->stuggle.x, s->stuggle.z);
    place(*s, 1, -3.f, 3.f);
    s->step(idle(), 3u);
    for (int t = 0; t < 160; t++) s->step(idle(), 3u);
    s->stuggle.x = 5.5f;
    s->stuggle.z = -2.5f;
    place(*s, 0, 5.5f, -2.5f);
    place(*s, 1, -3.f, 3.f);
    press(*s, 1, 3u);
    require(s->ambientText.find("AMOS TALLY") != std::string::npos, "P2's press starts the sermon");
    place(*s, 0, 5.5f, -2.5f);
    place(*s, 1, -3.f, 3.f);
    s->stuggle.x = 5.5f;
    s->stuggle.z = -2.5f;
    const auto p1 = confirmLines(s->explorationGuideText(3u), 0);
    require(p1.size() == 1 && p1[0].find("Stuggle Brother") != std::string::npos,
            "during the sermon the guide still offers P1 the brother");
    press(*s, 0, 3u);
    require(s->stuggle.activity == StuggleActivity::TalkToPlayer,
            "P1's press talks to the brother, not turns P2's page");
  }

  std::cout << "one press one prompt tests: " << checks << " checks passed\n";
  return 0;
}
