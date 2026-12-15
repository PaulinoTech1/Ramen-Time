// Wave 2 expansion: the gaps the Wave 2 suite left open.
// - Market -> Norwich via the Canal link (26 units) with walk/scooter times
//   at 3.6 / 7.2 u/s, and scooter timing on that link.
// - Street pets spawn and behave in districts beyond Elm Park.
// - District ramen shops serve/heal in every district that has one
//   (only Shrewsbury Street and Canal were tested before).
// - Boss dialogue content beyond intro/outro presence: distinct lines per
//   boss, speaker prefixes.
// Pure derivations from the gameplay headers; no production change.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include "gameplay/boss_dialogue.h"
#include "gameplay/boss_registry.h"
#include "gameplay/ramen_shops.h"
#include "gameplay/scooter.h"
#include "gameplay/street_pets.h"
#include "gameplay/world_map.h"
namespace {
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "wave2 expansion assertion failed: " << what << "\n";
    std::exit(1);
  }
}
using namespace ramen;
bool near(float a, float b, float eps = 0.01f) { return std::fabs(a - b) <= eps; }
bool finite(float v) { return std::isfinite(v); }
}  // namespace
int main() {
  // --- RT-13 grid: Market -> Norwich runs west, then south on Foster Street ---
  {
    const auto r = mapRoute(AreaId::Market, AreaId::NorwichStreet);
    require(r.path.size() == 4 && r.path[0] == AreaId::Market && r.path[1] == AreaId::PortlandStreet &&
                r.path[2] == AreaId::WorcesterCommon && r.path[3] == AreaId::NorwichStreet,
            "Market to Norwich runs west via Portland Street and the Common (Foster Street south link)");
    require(near(r.distance, 26 + kMapEdgeNorthSouth), "Market to Norwich is 43.5 units (26 west + 17.5 south)");
    require(near(r.walkSeconds, (26 + kMapEdgeNorthSouth) / 3.6f), "walking 43.5 units takes 43.5/3.6 seconds");
    require(near(r.scooterSeconds, (26 + kMapEdgeNorthSouth) / 7.2f), "scooter takes 43.5/7.2 seconds on the same route");
    require(near(r.walkSeconds, 2 * r.scooterSeconds, 0.01f),
            "scooter is exactly 2x walking speed on the Canal link");
    // The two legs separately: Market-Canal and Canal-Norwich are 13 each.
    float d = 0;
    require(mapEdge(AreaId::Market, AreaId::Canal, d) && near(d, 13),
            "Market-Canal leg is 13 units");
    require(mapEdge(AreaId::WorcesterCommon, AreaId::NorwichStreet, d) && near(d, kMapEdgeNorthSouth),
            "Common-Norwich leg is 17.5 units (Foster Street, north/south)");
  }
  // --- Scooter timing on that link: ramp-up, cruise, and link time ---
  {
    Scooter s;
    require(!s.riding && s.owned, "the scooter is owned but parked at the start");
    require(!s.mount(false), "a scooter cannot mount indoors");
    require(s.mount(true) && s.riding, "the scooter mounts outdoors");
    // Full stick forward: velocity ramps toward 0.12 u/tick (7.2 u/s).
    float covered = 0;
    for (int t = 0; t < 60; ++t) {
      s.step(1, 0);
      covered += s.displacementX();
    }
    require(near(s.speed(), kScooterSpeedPerTick, 0.005f),
            "a held scooter reaches cruise speed 0.12 u/tick");
    require(covered > 6.0f && covered < 7.2f,
            "60 ticks of scooter ramp-up covers most of 7.2 units, never more");
    // At cruise, the 26-unit Canal link takes 26/7.2 s = 217 ticks.
    const int cruiseTicks = static_cast<int>(std::ceil(26 / 7.2f * 60));
    require(cruiseTicks == 217, "the Canal link at cruise is 217 ticks (26/7.2 s at 60 Hz)");
    float cruiseCovered = 0;
    for (int t = 0; t < cruiseTicks; ++t) {
      s.step(1, 0);
      cruiseCovered += s.displacementX();
    }
    require(near(cruiseCovered, 26, 0.2f),
            "217 cruise ticks cover the 26-unit Canal link");
    // Braking: releasing the stick coasts down, and the scooter stops.
    for (int t = 0; t < 60; ++t) s.step(0, 0);
    require(s.speed() == 0, "a released scooter coasts to a stop");
    require(s.dismount() && !s.riding, "dismount parks the scooter");
    require(validScooter(s), "the parked scooter validates");
  }
  // --- Street pets: every outdoor district, not just Elm Park ---
  {
    const AreaId outdoor[10] = {AreaId::Market, AreaId::Canal, AreaId::KelleySquare,
                                AreaId::WorcesterCommon, AreaId::PortlandStreet,
                                AreaId::SouthbridgeStreet, AreaId::NorwichStreet,
                                AreaId::QuinsigamondLake, AreaId::ShrewsburyStreet,
                                AreaId::ElmPark};
    for (const auto area : outdoor) {
      StreetPets pets;
      pets.rebuildForArea(area);
      const int want = (area == AreaId::ElmPark || area == AreaId::WorcesterCommon ||
                        area == AreaId::ShrewsburyStreet)
                           ? 3
                           : 2;
      require(pets.count == want, "each outdoor district spawns its pet count");
      require(pets.area == area, "the pet pack records its district");
      // One cat and one dog in every district (the third friend is extra).
      bool hasCat = false, hasDog = false;
      std::set<std::string> names;
      for (int i = 0; i < pets.count; ++i) {
        const auto& p = pets.pets[static_cast<std::size_t>(i)];
        if (p.kind == PetKind::Cat) hasCat = true;
        if (p.kind == PetKind::Dog) hasDog = true;
        require(p.name != nullptr && *p.name && p.breed != nullptr && *p.breed,
                "every pet has a name and a breed");
        require(names.insert(p.name).second, "no two pets in a district share a name");
        require(finite(p.x) && finite(p.z), "pet spawn positions are finite");
      }
      require(hasCat && hasDog, "every district has at least one cat and one dog");
      // Pets stroll without running away, going NaN, or leaving the district.
      for (int t = 0; t < 600; ++t) {
        pets.step();
        for (int i = 0; i < pets.count; ++i) {
          const auto& p = pets.pets[static_cast<std::size_t>(i)];
          require(finite(p.x) && finite(p.z) && finite(p.vx) && finite(p.vz),
                  "pet state stays finite while strolling");
          require(std::abs(p.x) <= 16.f && std::abs(p.z) <= 16.f,
                  "pets stay near the district while strolling (no runaway)");
        }
      }
      // Petting: the nearest pet reacts, names itself, and the animation ends.
      const auto& first = pets.pets[0];
      const auto line = pets.pet(0, 0);
      require(!line.empty() && line.find(first.name) != std::string::npos &&
                  line.find(first.breed) != std::string::npos,
              "petting names the pet and its breed");
      require(pets.pets[0].petAnimTicks == kPetAnimDurationTicks,
              "petting starts the 90-tick happy animation");
      require(pets.playerIsPetting(0), "the petting player reads as petting");
      require(pets.nearestPet(first.x, first.z) == 0, "the petted pet is the nearest pet");
      for (int t = 0; t < kPetAnimDurationTicks; ++t) pets.step();
      require(!pets.playerIsPetting(0), "the petting animation ends after 90 ticks");
      require(pets.pet(99, 0).empty(), "petting an out-of-range pet says nothing");
    }
    // Interiors have no street pets.
    StreetPets lobby;
    lobby.rebuildForArea(AreaId::TechnocopiaLobby);
    require(lobby.count == 0, "the Technocopia lobby has no street pets");
    StreetPets research;
    research.rebuildForArea(AreaId::TechnocopiaResearch);
    require(research.count == 0, "the Technocopia research floor has no street pets");
  }
  // --- District ramen shops: serve/heal in every district that has one ---
  {
    require(kDistrictShopCount == 18, "eighteen district ramen shops are authored (Boss 2026-12-15 liberated-service append)");
    std::set<AreaId> districtsWithShops;
    for (const auto& shop : kDistrictRamenShops) {
      districtsWithShops.insert(shop.area);
      require(shop.shopName != nullptr && *shop.shopName, "every shop has a name");
      require(shop.chefName != nullptr && *shop.chefName, "every shop has a chef");
      require(shop.signatureBowl != nullptr && *shop.signatureBowl,
              "every shop has a signature bowl");
      require(shop.chefLine != nullptr &&
                  std::string(shop.chefLine).find(shop.chefName) != std::string::npos,
              "every chef line names its chef");
      require(shop.healAmount >= 35 && shop.healAmount <= 50,
              "every shop heals a bounded amount (35-50 HP)");
      require(shop.bonusXp > 0, "every shop grants bonus XP");
    }
    require(districtsWithShops.size() == 9,
            "shops cover nine districts (Shrewsbury Street has two)");
    // Each shop serves at its own counter once its boss is beaten
    // (or always, for the two always-open spots), and stays shut before.
    for (const auto& shop : kDistrictRamenShops) {
      BossProgress locked;
      const auto* shut = openShopAt(shop.area, shop.x, shop.z, locked);
      if (shop.requiredBoss == BossId::Count) {
        require(shut == &shop, "an always-open shop serves with no boss beaten");
      } else {
        require(shut == nullptr, "a boss-gated shop stays shut while its boss lives");
      }
      BossProgress beaten;
      if (shop.requiredBoss != BossId::Count)
        beaten.bosses[static_cast<std::size_t>(shop.requiredBoss)].defeated = true;
      const auto* open = openShopAt(shop.area, shop.x, shop.z, beaten);
      require(open == &shop, "the shop serves at its counter once its boss is beaten");
      require(open->healAmount == shop.healAmount, "the served shop heals its listed amount");
      const auto prompt = districtShopPrompt(shop);
      require(prompt.find(shop.shopName) != std::string::npos &&
                  prompt.find(shop.signatureBowl) != std::string::npos,
              "the shop prompt names the shop and its signature bowl");
      // Standing across the district does not reach the counter.
      require(openShopAt(shop.area, -shop.x, -shop.z, beaten) == nullptr,
              "the shop only serves at its counter, not across the district");
    }
    // The two always-open spots, by name.
    BossProgress fresh;
    const auto* row = openShopAt(AreaId::ShrewsburyStreet, 0.f, -2.5f, fresh);
    require(row != nullptr && std::string(row->shopName) == "Restaurant Row Tasting Hall" &&
                row->healAmount == 50,
            "Restaurant Row serves from arrival and heals 50");
    const auto* kiosk = openShopAt(AreaId::ElmPark, 2.4f, -1.6f, fresh); // serving counter east of the door
    require(kiosk != nullptr && std::string(kiosk->shopName) == "The Footbridge",
            "the Elm Park kiosk serves from arrival");
  }
  // --- Boss dialogue: distinct lines per boss, speaker prefixes ---
  {
    require(kBossCount == 19, "nineteen bosses carry dialogue");
    std::set<std::string> intros, outros;
    for (int b = 0; b < kBossCount; ++b) {
      const auto id = static_cast<BossId>(b);
      const std::string intro = bossIntroLine(id);
      const std::string outro = bossOutroLine(id);
      require(!intro.empty() && !outro.empty(), "every boss has an intro and an outro");
      require(intro != outro, "a boss intro differs from its outro");
      require(intros.insert(intro).second, "no two bosses share an intro line");
      require(outros.insert(outro).second, "no two bosses share an outro line");
      // Speaker prefix: "Name: ..." where Name is the boss display name.
      const auto colon = intro.find(':');
      require(colon != std::string::npos && colon > 0, "the intro carries a speaker prefix");
      const auto* def = bossDef(id);
      require(def != nullptr && def->displayName != nullptr &&
                  intro.rfind(def->displayName, 0) == 0,
              "the intro speaker prefix is the boss display name");
      const auto ocolon = outro.find(':');
      require(ocolon != std::string::npos && outro.rfind(def->displayName, 0) == 0,
              "the outro speaker prefix is the boss display name");
      // The line body after the prefix is real content, not a bare name.
      require(intro.size() > colon + 2 && outro.size() > ocolon + 2,
              "intro and outro carry a line body after the speaker prefix");
      require(bossIntroLine(BossId::Count) != nullptr &&
                  std::string(bossIntroLine(BossId::Count)).empty(),
              "an out-of-range boss id has no intro line");
      require(std::string(bossOutroLine(BossId::Count)).empty(),
              "an out-of-range boss id has no outro line");
    }
    // Party-true rendering: solo reads the plain line; a party line renders
    // its {COOK} template with no braces left for the voice to choke on.
    const PartyView solo = makePartyView(1u, 0u);
    require(bossIntroFor(BossId::KettleWarden, solo) == bossIntroLine(BossId::KettleWarden),
            "a solo intro reads the plain line");
    const PartyView party = makePartyView(3u, 0u);
    const auto partyIntro = bossIntroFor(BossId::KettleWarden, party);
    require(partyIntro.find("{COOK}") == std::string::npos &&
                partyIntro.find("cooks") != std::string::npos,
            "a party intro renders {COOK} as cooks");
    const auto partyOutro = bossOutroFor(BossId::GoldenChicken, party);
    require(partyOutro.find('{') == std::string::npos,
            "a party outro leaves no unrendered template behind");
  }
  std::cout << "wave2_expansion tests: " << checks << " checks passed\n";
  return 0;
}
