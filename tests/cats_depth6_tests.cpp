// Cats depth pass 6 (2026-12-10 dual PR train batch 3; depth 5
// landed as PR #229). Audit findings pinned here:
// - The Market Cat menu had no joiner rule: a slot absent since the
//   menu opened joining holding Confirm and stick fed the cat unread
//   on its first tick (cursor moved and the action fired together).
// - Corrupt Market Cat state was not fail-closed: catText indexed
//   the 4-action table with a corrupt cursor (UBSan OOB), stated
//   Hunger 999/100, Trust 999, and adopter P100; a negative clock
//   stayed negative, hungerTicks at INT_MAX overflowed on tick,
//   corrupt trust stayed negative after petting/feeding, and a
//   corrupt adopter read as already-home forever.
// - RTCAT accepted non-canonical payloads/headers with a matching
//   hash (leading zeros), unlike RTCLOCK/RTWEATHER.
// - Street pet corrupt state never repaired: a NaN pet was
//   unfindable forever, huge anim/cooldown/follow timers pinned
//   effectively forever, walkPhase inf fed NaN stride math, an
//   empty name produced " the calico cat remembers...", and
//   playerIsPetting(-1) matched the no-petter sentinel.
// - Session guide dereferenced a null pet name, and a refused
//   petting (corrupt identity, empty line) still healed +5 HP and
//   printed a bare "(+5 HP)".
// - Native drew pets by raw count, not the bounded petCount().
#include "gameplay/session.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <string>

using namespace ramen;
static long checks = 0;
static void require(bool ok, const char* msg) {
  ++checks;
  if (!ok) { std::fprintf(stderr, "FAIL: %s\n", msg); std::exit(1); }
}
static bool has(const std::string& s, const char* needle) {
  return s.find(needle) != std::string::npos;
}
static Narrative completedStory() {
  Narrative n;
  for (int i = 0; i < 6; i++) {
    n.emit(StoryEvent::CounterVisit);
    n.talk();
    n.emit(StoryEvent::Acknowledge);
  }
  return n;
}

int main() {
  const Narrative done = completedStory();
  const float nan = std::numeric_limits<float>::quiet_NaN();
  const float inf = std::numeric_limits<float>::infinity();

  // Joiner rule, every slot: absent since open, joining holding
  // Confirm and stick neither moves the cursor nor acts; release
  // then press acts.
  for (int slot = 0; slot < 12; ++slot) {
    MarketCat c;
    Restaurant meal;
    require(c.open(done), "cat menu opens");
    std::array<Input, 12> in{};
    for (auto& p : in) p.connected = true;
    const unsigned others = 4095u & ~(1u << static_cast<unsigned>(slot));
    for (int t = 0; t < 30; ++t) c.stepMenu(in, others, done, meal);
    in[static_cast<std::size_t>(slot)].interact = true;
    in[static_cast<std::size_t>(slot)].z = 1.f;
    c.stepMenu(in, 4095u, done, meal);
    require(c.cursor[static_cast<std::size_t>(slot)] == 0, "joiner stick does not move cursor");
    require(c.result[static_cast<std::size_t>(slot)] == CatResult::None, "joiner Confirm does not act");
    require(c.relationships[static_cast<std::size_t>(slot)].trust == 0, "joiner gains no trust unread");
    in[static_cast<std::size_t>(slot)].interact = false;
    in[static_cast<std::size_t>(slot)].z = 0.f;
    c.stepMenu(in, 4095u, done, meal);
    in[static_cast<std::size_t>(slot)].interact = true;
    c.stepMenu(in, 4095u, done, meal);
    require(c.result[static_cast<std::size_t>(slot)] == CatResult::Petted,
            "release-then-press pets");
  }
  // Disconnected/cancelled slots latch the same way.
  {
    MarketCat c;
    Restaurant meal;
    require(c.open(done), "cat menu opens for latch checks");
    std::array<Input, 12> in{};
    for (auto& p : in) p.connected = true;
    for (int t = 0; t < 30; ++t) c.stepMenu(in, 4095u, done, meal);
    in[2].connected = false;
    in[2].interact = true;
    c.stepMenu(in, 4095u, done, meal);
    in[2].connected = true;
    c.stepMenu(in, 4095u, done, meal);
    require(c.result[2] == CatResult::None, "reconnect holding Confirm does not act");
  }

  // Corrupt Market Cat state repairs / fails closed.
  {
    MarketCat c;
    c.clock = -5;
    c.hunger = 999;
    c.hungerTicks = std::numeric_limits<int>::max();
    c.relationships[0].trust = -50;
    c.relationships[0].petCooldown = std::numeric_limits<int>::max();
    c.relationships[0].feedCooldown = -9;
    c.tickCompanion();
    require(c.clock >= 0 && c.clock < 7200, "negative clock repairs into range");
    require(c.hunger >= 0 && c.hunger <= 100, "hunger clamps on tick");
    require(c.hungerTicks >= 0 && c.hungerTicks < kCatHungerTicks, "hungerTicks bounded");
    require(c.relationships[0].trust == 0, "corrupt trust repairs to zero");
    require(c.relationships[0].petCooldown <= kCatPetCooldown, "pet cooldown bounded");
    require(validCat(c), "repaired cat is valid");
    require(std::abs(c.offsetX()) <= 0.4f, "offset bounded for any clock");
    MarketCat corrupt;
    corrupt.clock = -123456;
    require(corrupt.activity() == CatActivity::Rest ||
            corrupt.activity() == CatActivity::Wander, "activity defined for corrupt clock");
    require(std::abs(corrupt.offsetX()) <= 0.4f, "offset bounded for corrupt clock");
  }
  {
    MarketCat c;
    c.relationships[0].trust = -50;
    require(c.pet(0) == CatResult::Petted, "pet after corrupt trust");
    require(c.relationships[0].trust == 5, "trust gain starts from repaired zero");
    Restaurant meal;
    c.hunger = 999;
    const int tickets = meal.diners[0].tickets;
    require(c.feed(0, CatFood::FictionalSafe, meal) == CatResult::Fed, "feed after corrupt hunger");
    require(c.hunger == 70, "hunger clamps to 100 before the meal");
    require(meal.diners[0].tickets == tickets - 1, "one ticket spent");
    MarketCat adopted;
    adopted.adopter = 99;
    adopted.relationships[0].trust = 100;
    require(adopted.adopt(0, done) == CatResult::NotReady, "corrupt adopter fails closed");
    require(adopted.adopter == 99, "corrupt adopter not overwritten");
    adopted.adopter = -5;
    require(adopted.adopt(0, done) == CatResult::NotReady, "negative corrupt adopter fails closed");
  }
  // catText states actuals only and never indexes past the actions.
  {
    MarketCat c;
    require(c.open(done), "cat menu opens for text");
    c.adopter = 99;
    c.hunger = 999;
    c.relationships[0].trust = 999;
    c.cursor[0] = 99;
    const std::string text = catText(c, done, 1u);
    require(has(text, "Hunger 100/100"), "hunger stated clamped");
    require(has(text, "Trust 100"), "trust stated clamped");
    require(!has(text, "P100"), "corrupt adopter never named");
    require(has(text, "Return to restaurant menu"), "corrupt cursor clamps to last action");
    c.cursor[0] = -7;
    require(has(catText(c, done, 1u), "Pet gently"), "negative cursor clamps to first action");
  }
  // RTCAT canonicality: matching hash does not bless respelling.
  {
    MarketCat c;
    c.relationships[1].trust = 55;
    const std::string saved = saveCat(c);
    MarketCat back;
    require(loadCat(saved, back) && back.relationships[1].trust == 55, "canonical RTCAT loads");
    const auto nl = saved.find('\n');
    std::string payload = saved.substr(nl + 1);
    payload.replace(2, 2, "055"); // hunger 55 -> 055
    const std::string respelled =
        "RTCAT 2 " + std::to_string(mealHash(payload)) + "\n" + payload;
    MarketCat guard;
    guard.relationships[2].trust = 30;
    const std::string before = saveCat(guard);
    require(!loadCat(respelled, guard), "non-canonical RTCAT payload refused");
    require(saveCat(guard) == before, "refusal mutates nothing");
    const std::string header =
        "RTCAT 02 " + std::to_string(mealHash(saved.substr(nl + 1))) + "\n" + saved.substr(nl + 1);
    require(!loadCat(header, guard), "non-canonical RTCAT header refused");
    require(saveCat(guard) == before, "header refusal mutates nothing");
  }

  // Street pet corrupt state repairs at step entry.
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    auto& p = pets.pets[0];
    p.x = nan;
    p.z = inf;
    p.vx = nan;
    p.dirX = nan;
    p.walkPhase = inf;
    p.petAnimTicks = 1000000000;
    p.petCooldown = 1000000000;
    p.waitTicks = std::numeric_limits<int>::max();
    p.followTicks = 1000000000;
    p.followPlayer = 99;
    p.pettingPlayer = 99;
    p.coatR = nan;
    p.coatG = 7.f;
    pets.befriendedPetsMask |= (1u << 30);
    pets.befriendedAreasMask |= (1u << 20);
    pets.step(nullptr, nullptr, 0u, 12, false);
    require(std::isfinite(p.x) && std::isfinite(p.z), "NaN pet position repairs finite");
    require(StreetPets::petSpotClear(AreaId::Market, p.x, p.z), "repaired pet on clear ground");
    require(p.petAnimTicks <= kPetAnimDurationTicks, "anim ticks bounded");
    require(p.petCooldown <= kPetInteractCooldown, "cooldown bounded");
    require(p.followTicks == 0 && p.followPlayer == -1, "corrupt follow clears");
    require(std::isfinite(p.walkPhase), "walk phase finite");
    require(p.coatR >= 0.f && p.coatR <= 1.f && p.coatG == 1.f, "coat channels in gamut");
    require((pets.befriendedPetsMask & (1u << 30)) == 0u, "mask bits past catalog cleared");
    require((pets.befriendedAreasMask & (1u << 20)) == 0u, "mask bits past areas cleared");
    require(pets.nearestPet(p.x, p.z) == 0, "repaired pet findable again");
    require(!pets.playerIsPetting(-1), "no-petter sentinel is not a player");
    require(!pets.playerIsPetting(12), "player 12 is not petting");
    // Wander from repaired state stays clear and finite.
    for (int t = 0; t < 900; ++t) pets.step(nullptr, nullptr, 0u, 12, false);
    require(StreetPets::petSpotClear(AreaId::Market, p.x, p.z), "repaired pet wanders clear");
  }
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    pets.pets[0].name = "";
    require(pets.pet(0, 0).empty(), "empty name pets nothing");
    pets.pets[0].name = "Mochi";
    pets.pets[0].breed = "";
    require(pets.pet(0, 0).empty(), "empty breed pets nothing");
    require(StreetPets::nightRest(24), "hour 24 wraps to midnight rest");
    require(StreetPets::nightRest(23) && StreetPets::nightRest(5), "night hours rest");
    require(!StreetPets::nightRest(12) && !StreetPets::nightRest(36), "corrupt hour wraps into day");
  }
  {
    StreetPets pets;
    pets.rebuildForArea(AreaId::Market);
    pets.area = static_cast<AreaId>(99);
    pets.step(nullptr, nullptr, 0u, 12, false);
    require(pets.count == 0, "corrupt area steps to no pets");
  }

  // Session: guide survives corrupt identity; refused petting heals nothing.
  {
    Session s;
    s.opening.stage = OpeningStage::Fight;
    s.progress.beginRun(RunKind::Opening);
    s.arena = makeOpeningFight();
    s.applyBuilds();
    s.arena.setPresence(1u);
    s.meal.beginFight();
    s.progress.result = RunResult::Victory;
    s.progress.openingVictory = true;
    s.world.enter(1u);
    s.world.area = AreaId::Market;
    s.world.visited |= (1u << static_cast<unsigned>(AreaId::Market));
    s.world.gateCooldown = 0;
    s.world.confirmHeld.fill(false);
    std::array<Input, 12> idle{};
    idle[0].connected = true;
    for (int t = 0; t < 5; ++t) s.step(idle, 1u);
    s.streetPets.pets[0].x = 0.f;
    s.streetPets.pets[0].z = 5.f;
    s.streetPets.pets[0].vx = 0.f;
    s.streetPets.pets[0].vz = 0.f;
    s.streetPets.pets[0].waitTicks = 100000;
    s.streetPets.pets[0].petCooldown = 0;
    s.streetPets.pets[0].name = nullptr;
    s.streetPets.pets[0].breed = nullptr;
    s.world.walkers[0] = {0.5f, 5.f};
    const std::string guide = s.explorationGuideText(1u);
    require(has(guide, "pet your friend the friend"), "guide falls back for corrupt identity");
    const int maxHp = s.arena.build[0].maxHealth;
    s.arena.players[0].health = maxHp - 10;
    std::array<Input, 12> press = idle;
    press[0].interact = true;
    s.step(press, 1u);
    require(s.arena.players[0].health == maxHp - 10, "refused petting grants no heal");
    require(!has(s.ambientText, "HP)"), "refused petting claims no heal");
    // A real pet still heals, stated.
    s.streetPets.pets[0].name = "Mochi";
    s.streetPets.pets[0].breed = "calico cat";
    s.streetPets.pets[0].petCooldown = 0;
    s.step(idle, 1u);
    s.world.confirmHeld.fill(false);
    s.step(press, 1u);
    require(s.arena.players[0].health == maxHp - 5, "real petting heals five");
    require(has(s.ambientText, "(+5 HP)"), "real petting states the heal");
  }

  std::printf("cats_depth6_tests: %ld checks passed\n", checks);
  return 0;
}
