#include "gameplay/session.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <memory>

using namespace ramen;

static int gChecks = 0;
static void require(bool ok, const char* msg) {
 ++gChecks;
 if (!ok) {
  std::fprintf(stderr, "FAIL: %s\n", msg);
  std::exit(1);
 }
}

static bool farFromGates(AreaId area, float x, float z) {
 const auto& def = kAreas[static_cast<std::size_t>(area)];
 auto ok = [&](float gx, float gz) {
  const float dx = x - gx, dz = z - gz;
  return dx * dx + dz * dz > 4.0f;
 };
 if (def.west != AreaId::Count && !ok(def.westGateX, 0.f)) return false;
 if (def.east != AreaId::Count && !ok(def.eastGateX, 0.f)) return false;
 if (def.south != AreaId::Count && !ok(0.f, def.southGateZ)) return false;
 if (def.north != AreaId::Count && !ok(0.f, def.northGateZ)) return false;
 return true;
}

int main() {
 // 1. All 8 Wave 3 Worcester landmarks are SourceVerified with zero banned operating-status claims
 require(validWave3Landmarks(), "all 8 Wave 3 Worcester landmarks valid and SourceVerified");
 require(std::string(kWave3Plaques[0].body).find("1916") != std::string::npos &&
         std::string(kWave3Plaques[0].body).find("tail") != std::string::npos,
         "East Park Griffins plaque includes 1916 mismatched-tail quirk");
 require(std::string(kWave3Plaques[1].area == AreaId::ElmPark ? "ok" : "") == "ok", "Elm Park red bridges plaque sits inside Elm Park");
 require(std::string(kWave3Plaques[2].body).find("1926") != std::string::npos, "Goddard plaque cites 1926 launch");
 require(std::string(kWave3Plaques[3].body).find("1909") != std::string::npos, "Freud Clark plaque cites 1909 lectures");
 require(std::string(kWave3Plaques[4].body).find("2008") != std::string::npos, "Major Taylor plaque cites 2008 dedication");
 require(std::string(kWave3Plaques[5].body).find("1841") != std::string::npos, "Coes wrench plaque cites 1841 patent");

 // 2. All 8 Wave 3 plaques and 10 WooBoxes sit clear of street gates (> 2.0u)
 for (const auto& p : kWave3Plaques) {
  require(farFromGates(p.area, p.x, p.z), "Wave 3 plaque clear of street gates");
 }
 for (const auto& b : kWooBoxes) {
  require(farFromGates(b.area, b.x, b.z), "WooBox clear of street gates");
 }

 // 3. Save/load roundtrips for RTWORCESTER 1 and RTWOOBOX 1
 {
  Wave3LoreState st{};
  PartyView solo = makePartyView(1u, 0u);
  const std::string line = st.examine(0, solo);
  require(line.find("East Park Griffins") != std::string::npos && st.foundCount() == 1, "examine records plaque");
  const std::string saved = saveWave3Lore(st);
  Wave3LoreState loaded{};
  require(loadWave3Lore(saved, loaded) && loaded.foundMask == st.foundMask && loaded.totalExamined == 1, "RTWORCESTER 1 roundtrip");
  std::string bad = saved; bad.back() = (bad.back() == '1') ? '2' : '1';
  Wave3LoreState untouched{};
  require(!loadWave3Lore(bad, untouched) && untouched.foundMask == 0, "corrupt RTWORCESTER 1 rejected");
 }
 {
  WooBoxState wb{};
  bool newlyFound = false;
  for (int i = 0; i < kWooBoxCount; ++i) {
   const std::string txt = wb.inspect(i, newlyFound);
   require(newlyFound && txt.find("WOOBOX") != std::string::npos, "each WooBox discovered once");
  }
  require(wb.allFound() && std::string(wb.curatorTitle()) == "508 Street Curator", "all 10 WooBoxes unlock 508 Street Curator title");
  const std::string saved = saveWooBoxes(wb);
  WooBoxState loaded{};
  require(loadWooBoxes(saved, loaded) && loaded.foundMask == wb.foundMask && loaded.allFound(), "RTWOOBOX 1 roundtrip");
 }

 // 4. Live Session interaction on Shrewsbury Street & Elm Park
 {
  auto s = std::make_unique<Session>();
  s->opening.stage = OpeningStage::Fight;
  s->progress.openingVictory = true;
  s->world.enter(1u);
  s->world.area = AreaId::ShrewsburyStreet;
  s->world.confirmHeld.fill(false);
  s->world.walkers[0] = {kWave3Plaques[0].x, kWave3Plaques[0].z};
  std::array<Input, 12> in{};
  in[0].connected = true;
  in[0].interact = true;
  s->step(in, 1u);
  require(s->wave3Lore.foundCount() == 1 && s->ambientText.find("East Park Griffins") != std::string::npos,
          "Session examines East Park Griffins plaque on Shrewsbury Street");
 }

 std::cout << "worcester_lore_audit_tests: " << gChecks << " checks PASS\n";
 return 0;
}
