// A long banner does not swallow Confirm. While a banner has pages
// left, Confirm turns its page only when the press would otherwise do
// nothing. Pets, Wave 2 residents, Wave 3 plaques, WooBoxes, lived-in
// markers, the Unclaimed Bowl sightings, Stolen Broth evidence, the
// booth, the mat and the Guard+Confirm rematch were missing from that
// rule: with any long banner up (a lore page, a monologue, an event
// line), Confirm beside them turned the page though the guide said
// "Press Confirm to pet ..." (928 spots in a fresh city). A banner a
// press posted at one of them still pages on Confirm at that same
// thing, so a long plaque or resident line reads through.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/city_pantry.h"
using namespace ramen;
using Inputs = std::array<Input, 12>;
namespace {
long checks = 0;
void require(bool v, const std::string& what) {
  ++checks;
  if (!v) {
    std::cerr << "long banner confirm assertion failed: " << what << "\n";
    std::exit(1);
  }
}
Inputs idle() {
  Inputs in{};
  for (auto& i : in) i.connected = true;
  return in;
}
std::unique_ptr<Session> explore(AreaId area, bool allDefeated) {
  auto s = std::make_unique<Session>();
  s->opening.stage = OpeningStage::Fight;
  s->progress.beginRun(RunKind::Opening);
  s->arena = makeOpeningFight();
  s->applyBuilds();
  s->arena.setPresence(1);
  s->meal.beginFight();
  s->progress.result = RunResult::Victory;
  s->progress.openingVictory = true;
  s->world.enter(1);
  s->world.area = area;
  if (allDefeated)
    for (auto& b : s->bossProgress.bosses) b.defeated = true;
  return s;
}
void place(Session& s, float x, float z) {
  s.world.walkers[0].x = x;
  s.world.walkers[0].z = z;
}
std::string confirmLine(const std::string& guide) {
  std::size_t p = 0;
  while (p < guide.size()) {
    std::size_t e = guide.find('\n', p);
    if (e == std::string::npos) e = guide.size();
    const std::string l = guide.substr(p, e - p);
    if (l.rfind("P1 (", 0) == 0 && l.find("Press Confirm") != std::string::npos &&
        l.find("Hold Guard") == std::string::npos)
      return l;
    p = e + 1;
  }
  return "";
}
std::string longNotice() {
  std::string t;
  for (int k = 0; k < 8; k++)
    t += "A long notice about the street that runs on so it needs more than one page to read. ";
  return t;
}
void pressAt(Session& s, float x, float z, bool guard = false) {
  auto in = idle();
  s.step(in, 1);
  place(s, x, z);
  in[0].interact = true;
  in[0].guard = guard;
  s.step(in, 1);
}
// The page on screen: a new banner shows from its first page.
int shownPage(const Session& s) { return s.ambientPageSource == s.ambientText ? s.ambientPage : 0; }
std::string where(int a, float x, float z) {
  return "area " + std::to_string(a) + " (" + std::to_string(x) + "," + std::to_string(z) + ")";
}
}  // namespace

int main() {
  long offered = 0, ownPaged = 0;
  for (int state = 0; state < 2; state++)
    for (int a = 0; a < kWorldAreas; a++)
      for (float x = -7.f; x <= 7.f; x += 0.5f)
        for (float z = -5.f; z <= 9.f; z += 0.5f) {
          // Someone else's long banner: the guide's offer is the press.
          {
            auto s = explore(static_cast<AreaId>(a), state == 1);
            place(*s, x, z);
            s->step(idle(), 1);
            s->step(idle(), 1);
            place(*s, x, z);
            const std::string line = confirmLine(s->explorationGuideText(1));
            if (line.empty()) continue;
            const std::string notice = longNotice();
            s->ambientText = notice;
            s->ambientTextTicks = 5000;
            s->step(idle(), 1);
            require(s->ambientPaging(), "the notice pages");
            const int page = s->ambientPage;
            pressAt(*s, x, z);
            ++offered;
            require(!(s->ambientText == notice && s->ambientPage != page),
                    where(a, x, z) + " Confirm turned the page though the guide said: " + line);
          }
          // A long banner posted at one of the low-priority things reads
          // on with Confirm at that same thing.
          {
            auto s = explore(static_cast<AreaId>(a), state == 1);
            place(*s, x, z);
            s->step(idle(), 1);
            s->step(idle(), 1);
            place(*s, x, z);
            if (s->laterChainObjectAt(s->world.area, x, z) < 0) continue;
            // Only where the press reaches that thing, not a speaker or door above it.
            if (s->talkLevelClaimsPress(0) || s->atOpenShopDoor(0)) continue;
            if (confirmLine(s->explorationGuideText(1)).empty()) continue;
            pressAt(*s, x, z);
            if (!s->ambientPaging()) continue;
            const std::string text = s->ambientText;
            const int page = s->ambientPage;
            pressAt(*s, x, z);
            require(s->ambientText == text && s->ambientPage == page + 1,
                    where(a, x, z) + " a long line posted here reads on with Confirm");
            ++ownPaged;
          }
        }
  require(offered > 3000, "the sweep reaches many offers (" + std::to_string(offered) + ")");
  require(ownPaged > 50, "the sweep reaches long lines at their own spot (" + std::to_string(ownPaged) + ")");
  std::cout << "offers kept under a long banner: " << offered << "; own long lines paged: " << ownPaged << "\n";

  // A monologue page or a pantry vendor's first line that runs past one
  // screen reads through on Confirm before the next page or line.
  // "Confirm: more" used to skip to the speaker's next page, so half of
  // Crowe's, Amos's, Silas's and Vera's pages went unread, and a
  // vendor's new Bowl Builder ingredient note was cut off.
  {
    long monologuePages = 0, vendorLines = 0;
    for (int a = 0; a < kWorldAreas; a++)
      for (float x = -7.f; x <= 7.f; x += 0.5f)
        for (float z = -5.f; z <= 9.f; z += 0.5f) {
          auto s = explore(static_cast<AreaId>(a), true);
          place(*s, x, z);
          s->step(idle(), 1);
          s->step(idle(), 1);
          place(*s, x, z);
          if (confirmLine(s->explorationGuideText(1)).empty()) continue;
          const bool vendor = nearestPantryVendor(s->world.area, x, z) >= 0;
          pressAt(*s, x, z);
          const bool monologue = s->ambientText.rfind("[!] ", 0) == 0;
          if (!monologue && !vendor) continue;
          if (vendor && !monologue && s->ambientText.find(": ") == std::string::npos) continue;
          for (int guard = 0; guard < 40 && s->ambientTextTicks > 0; guard++) {
            const std::string text = s->ambientText;
            if (text.empty()) break;
            const int pages = s->ambientPageCount();
            for (int page = 0; page + 1 < pages; page++) {
              require(s->ambientText == text && shownPage(*s) == page,
                      where(a, x, z) + " page " + std::to_string(page + 1) + " of a long line shows");
              pressAt(*s, x, z);
              require(s->ambientText == text && shownPage(*s) == page + 1,
                      where(a, x, z) + " Confirm shows the rest of: " + text.substr(0, 60));
            }
            if (pages > 1) (monologue ? monologuePages : vendorLines)++;
            if (!monologue) break;
            pressAt(*s, x, z);  // the next monologue page, or the end
            if (s->ambientText == text) break;
          }
        }
    require(monologuePages > 20, "long monologue pages read through (" + std::to_string(monologuePages) + ")");
    require(vendorLines > 0, "a long vendor line reads through (" + std::to_string(vendorLines) + ")");
    std::cout << "long monologue pages read through: " << monologuePages << "; vendor lines: " << vendorLines << "\n";
  }

  // Guard+Confirm at a liberated venue starts the rematch visit even
  // while a long banner is up, at every spot that offers one.
  {
    long venues = 0;
    for (int a = 0; a < kWorldAreas; a++)
      for (float x = -7.f; x <= 7.f; x += 0.5f)
        for (float z = -5.f; z <= 9.f; z += 0.5f) {
          auto s = explore(static_cast<AreaId>(a), true);
          place(*s, x, z);
          s->step(idle(), 1);
          place(*s, x, z);
          if (s->rematchableBossAt(0) == BossId::Count) continue;
          auto t = explore(static_cast<AreaId>(a), true);
          place(*t, x, z);
          t->step(idle(), 1);
          pressAt(*t, x, z, true);
          if (!t->shopVisit.active) continue;  // the rematch is not this spot's press
          ++venues;
          s->ambientText = longNotice();
          s->ambientTextTicks = 5000;
          s->step(idle(), 1);
          require(s->ambientPaging(), "the notice pages at the venue");
          pressAt(*s, x, z, true);
          require(s->shopVisit.active, where(a, x, z) + " Guard+Confirm starts the rematch visit under a long banner");
        }
    require(venues > 0, "liberated venue spots exist");
    std::cout << "rematch spots checked under a long banner: " << venues << "\n";
  }

  std::cout << "long banner confirm tests: " << checks << " checks passed\n";
  return 0;
}
