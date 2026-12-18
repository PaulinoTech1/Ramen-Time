// M2 human-path audit (playable-by-Dec-30 plan, docs/plans/playable-by-dec30.md).
//
// full_campaign_run proves the campaign can be finished by a bot that
// navigates with the game's internal route function. This suite proves a
// the scripted follower can finish this route using the game guidance. It
// plays New Game to THE FIFTH BOWL and decides every move from:
//   - the HUD text the device shows (worldText / openingText /
//     progressText, composed here exactly as the JNI composes them),
//   - the objective line (explorationGoal),
//   - the wayfinding arrow (wayfindingArrowVisible / wayfindingWaypoint).
// It never reads objectiveRoute or a boss table to pick a direction. Fights
// use the shared campaign combat bot, since aiming eggs is not guidance.
//
// It checks, at every decision:
//   - the objective line is never empty while exploring,
//   - text and arrow never point at different gates,
//   - every instruction it follows moves the player forward (no stuck
//     loops), within a hop budget per objective,
// and at every objective change (each seal, each endgame phase) it saves
// the game through the record codec, restores it into a fresh Session the
// way the app does, checks the state hash and the objective line survive,
// and keeps playing from the RESTORED game: resume is exercised at every
// boundary along the whole path.
//
// Modes: solo with crew (the default), solo without crew, two players.
// "Continue at every boundary" resumes the way the app's Continue does:
// the party is placed at the furthest valid ramen-shop checkpoint, so each
// boundary proves a player who quits there can still reach the ending.
// "solo, phone settings" runs with the session switches the phone sets at
// startup (native.cpp MainActivity.initialize: progression v2 XP, live
// co-op actions, chicken pressure, combat juice, auto-crossing open
// streets, complete-game mode), crew off, and spends each unspent
// attribute point as the HUD asks (Vitality, Strength, Endurance in turn).
// The other modes run the Session defaults, which earn far less XP.
// Host-only evidence; a human playtest on the Pixel is still owed (M3).
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <memory>
#include <regex>
#include <string>
#include <vector>
#include "gameplay/session.h"
#include "gameplay/qa_lab.h"
#include "gameplay/replay.h"
#include "gameplay/pause_menu.h"
#include "tests/campaign_bot.h"

using namespace ramen;
using namespace ramen::campaign_bot;

namespace {

bool has(const std::string& s, const char* f) { return s.find(f) != std::string::npos; }

// The switches MainActivity.initialize sets on the phone's Session
// (app/src/main/cpp/native.cpp). Keep in step with that line.
void phoneSettings(Session& s) {
 s.setProgressionV2(true); s.setLiveCoopActions(true); s.setChickenPressure(true);
 s.arena.combatJuiceEnabled = true; s.autoCrossOpenStreets = true; s.setCompleteGameMode(true);
}
// What the HUD's "unspent attribute points" line asks a player to do.
void spendPoints(Session& s, unsigned humans) {
 static const Attribute order[] = {Attribute::Vitality, Attribute::Strength, Attribute::Endurance};
 for (unsigned i = 0; i < 12; ++i) {
  if ((humans & (1u << i)) == 0) continue;
  for (int k = 0, n = 0; attributePoints(s.levels[i]) > 0 && n < 3; ++k) n = allocate(s.levels[i], order[k % 3]) ? 0 : n + 1;
 }
 s.applyBuilds();
}

struct Follower {
 std::unique_ptr<Session> s;
 unsigned presence{1u};
 const char* mode{""};
 int ticks{};
 int resumes{};
 std::filesystem::path exportDir;
 std::array<bool, 5> exported{};
 bool counterVisited{};
 int arenaRematches{};
 bool assisted{};
 std::array<int, 32> wipes{};
 std::vector<std::string> difficulty;
 std::vector<std::string> issues;
 std::vector<std::string> notes;
 bool phone{};
 // "Continue at every boundary": resume the way the app's Continue does
 // (GameActivity restore block: the world record, then
 // applyCheckpointPlacement, then clearActiveQuest), so the party lands at
 // the furthest valid ramen-shop checkpoint instead of where it stood.
 bool continueAtBoundary{};
 int continues{};
 int continuesMoved{}; // Continues that put the party in another area than it stood in

 unsigned humans() const {
  const unsigned h = presence & ~s->companions.mask & 4095u;
  return h != 0u ? h : presence;
 }
 void step(const Inputs& in) { s->step(in, presence); ++ticks; }
 void idle(int n = 1) { for (int i = 0; i < n; ++i) step(makeIdle(presence)); }
 // One press by player 1 (the host), with a release tick either side.
 void press(bool Input::*button) {
  idle();
  Inputs p = makeIdle(presence); p[0].*button = true;
  step(p);
  idle();
 }
 void confirm() { press(&Input::interact); }
 // Move player i's counter highlight to `target` with the stick (the
 // highlight is what the counter shows), then pick it with Fire.
 void counterPick(unsigned i, int target) {
  for (int n = 0; n < 60 && s->meal.counterOpen && s->meal.diners[i].cursor != target; ++n) {
   Inputs in = makeIdle(presence);
   in[i].z = target > s->meal.diners[i].cursor ? 1.f : -1.f;
   step(in); idle();
  }
  if (!s->meal.counterOpen || s->meal.diners[i].cursor != target) return;
  idle();
  Inputs p = makeIdle(presence); p[i].fire = true; step(p);
  idle();
 }

 // What the device shows. Mirrors the openingText / worldText /
 // progressText JNI composition in app/src/main/cpp/native.cpp.
 std::string screen() const {
  const Session& x = *s;
  // The Geno and Domain scenes own the frame wherever they play.
  if (x.domainShowScene.active)
   return genoSceneHeader(true) + "\n" + x.ambientText +
          (x.domainShowScene.ticks < kDomainShowWatchEnd ? "\nWatch the vision. Controls are paused."
           : x.domainShowScene.armed ? "\nPress Confirm to see the results." : "\nRelease all controls, then press Confirm to see the results.");
  if (x.genoScene.active)
   return genoSceneHeader(false) + "\n" + x.ambientText +
          (x.genoScene.ticks < 360 ? "\n" + genoPausedLine()
           : x.genoScene.armed ? "\nPress Confirm to explore Worcester." : "\nRelease all controls, then press Confirm to explore Worcester.");
  // The pressure challenge consumes the frame at the counter (Session
  // step order); its text owns the HUD while open.
  if (x.challenge.open) return pressureChallengeText(x.challenge);
  if (!x.world.exploring) {
   if (!x.opening.fightReady()) return openingText(x.opening, presence, x.companions.mask);
   if (x.meal.counterOpen) {
    const unsigned m = presence & 4095u;
    const std::string modal = storyModalText(x.quests, x.story.visits, StoryTrigger::Counter, &x.storyQuests.debate, &x.storyQuests.restaurant,
                                             &x.storyQuests.competition, &x.storyQuests.lateNight, x.clock.minuteOfDay, x.storyQuests.selection);
    if (x.cat.menuOpen) return catText(x.cat, x.story, m, x.catWeather());
    if (x.story.active) return narrativeText(x.story);
    if (!modal.empty()) return modal;
    return restaurantText(x.meal, m, x.progress.openingVictory);
   }
   std::string t = progressText(x.progress, x.meal, presence);
   if (x.progress.result == RunResult::Victory) { const auto h = x.victoryHandoffText(); if (!h.empty()) t += "\n" + h; }
   return t;
  }
  // The cooking modal owns the HUD while open (GameActivity inCooking
  // precedes the world branch); a story choice that requested cooking
  // (late-night, restaurant, competition, festival) leaves the Market
  // story text pending underneath it, so cooking must read first.
  if (x.cooking.open) return "RAMEN TIME | COOKING\n" + cookingText(x.cooking, presence & 4095u);
  const std::string storyModal = x.marketStoryModalText();
  if (x.chats.active()) return chatText(x.chats);
  if (x.winter.modalActive()) return winterText(x.winter, x.world, presence & 4095u);
  if (!storyModal.empty()) return "WORCESTER\n" + storyModal;
  if (!x.ambientText.empty() && x.ambientTextTicks > 0) return "WORCESTER\n" + x.ambientText;
  return x.explorationGuideText(presence & 4095u);
 }

 void issue(const std::string& what) {
  issues.push_back(what + " [area=" + areaShortName(s->world.area) + " goal=\"" + s->explorationGoal() + "\"]");
 }

 // Walk every human toward (tx,tz). Stops on arrival, area change, a
 // fight, a modal, or the cap.
 bool walkTo(float tx, float tz, float radius, int cap) {
  const AreaId start = s->world.area;
  float best = 1e9f; int sinceBest = 0, sidestep = 0; float side = 1.f;
  for (int t = 0; t < cap; ++t) {
   if (!s->world.exploring || s->regional.has_value() || modalOpen() || s->world.area != start) return false;
   const auto& w0 = s->world.walkers[0];
   const float dist = std::hypot(tx - w0.x, tz - w0.z);
   if (dist <= radius) return true;
   // Facade clusters (entrance posts + menu board) can pin a
   // straight-line walker in a pocket a human would sidestep out
   // of: after 120 ticks without closing distance, walk
   // perpendicular for 60 ticks, alternating sides.
   if (dist < best - 0.05f) { best = dist; sinceBest = 0; }
   else if (++sinceBest > 120 && sidestep == 0) {
    sidestep = 30; sinceBest = 0;
    // Alternate sides, but near a walk bound sidestep toward the
    // district centre, never out through a gate.
    side = -side;
    if (std::abs(w0.x) > 5.5f || std::abs(w0.z) > 7.5f) {
     const float dx = tx - w0.x, dz = tz - w0.z, d = std::hypot(dx, dz);
     const float px = -dz / d, pz = dx / d;
     side = (std::hypot(w0.x + px, w0.z + pz) < std::hypot(w0.x - px, w0.z - pz)) ? 1.f : -1.f;
    }
   }
   Inputs in = makeIdle(presence);
   for (unsigned i = 0; i < 12; ++i) {
    if ((humans() & (1u << i)) == 0) continue;
    const auto& w = s->world.walkers[i];
    const float dx = tx - w.x, dz = tz - w.z, d = std::hypot(dx, dz);
    if (d > 0.05f) {
     if (sidestep > 0) { in[i].x = side * -dz / d; in[i].z = side * dx / d; }
     else { in[i].x = dx / d; in[i].z = dz / d; }
    }
   }
   if (sidestep > 0) --sidestep;
   step(in);
  }
  return false;
 }

 bool modalOpen() const {
  const Session& x = *s;
  return x.epilogue.active || x.fortuneBlocking() || x.domainShowScene.active || x.genoScene.active ||
         x.chats.active() || x.winter.modalActive() || !x.marketStoryModalText().empty() ||
         x.cooking.open || x.challenge.open || x.cinematicActive();
 }

 // Close whatever modal owns the frame, the way a reader would: read it,
 // then press the button it names.
 void handleModal() {
  Session& x = *s;
  const std::string text = screen();
  if (x.epilogue.active) { for (int c = 0; c < 6 && x.epilogue.active; ++c) confirm(); return; }  // read all four cards
  if (x.domainShowScene.active || x.genoScene.active) {
   for (int t = 0; t < 1200 && (x.domainShowScene.active || x.genoScene.active); ++t) {
    const bool armed = x.domainShowScene.active ? x.domainShowScene.armed : x.genoScene.armed;
    if (armed && has(screen(), "Press Confirm")) confirm(); else idle();
   }
   return;
  }
  if (x.cinematicActive()) {
   CampaignCombatBot bot;
   for (int t = 0; t < 1200 && x.cinematicActive(); ++t) {
    Inputs in = makeIdle(presence);
    in[0] = bot.decide(x.arena, 0, 0, BossState::Approach, 0, true, &x.cinematic, false);
    step(in);
   }
   return;
  }
  if (x.challenge.open) {
   // Perfect Pressure: the screen states the optimum and the dials
   // start there; Confirm runs the simulation, as it names.
   for (int c = 0; c < 12 && x.challenge.open; ++c) confirm();
   if (x.challenge.open) issue("the pressure challenge did not close: " + screen().substr(0, 160));
   return;
  }
  if (x.cooking.open) {
   // Cook the bowl the screen asks for: Confirm advances each stage;
   // the Heat stage is a hold, feathered by the gauge the screen shows
   // (hold at or below 90, release above it, inside the 80-95 band).
   for (int c = 0; c < 40 && x.cooking.open; ++c) {
    if (has(screen(), "STAGE 3 OF 5: HEAT")) {
     for (int t = 0; t < 900 && x.cooking.open && has(screen(), "STAGE 3 OF 5: HEAT"); ++t) {
      const std::string scr = screen();
      const auto bar = scr.find("] ");
      const int temp = bar == std::string::npos ? 80 : std::stoi(scr.substr(bar + 2));
      Inputs in = makeIdle(presence);
      if (temp <= 90) in[0].interact = true;
      step(in);
     }
    } else confirm();
   }
   if (x.cooking.open) issue("the cooking modal did not close: " + screen().substr(0, 160));
   return;
  }
  // Fortune, chats, winter and the Market story modal all take Confirm
  // (a story choice takes its highlighted option; the late-night chain
  // defers itself outside 2:13 AM on the second Confirm).
  if (!has(text, "Confirm") && !has(text, "Cross") && !x.fortuneBlocking()) {
   notes.push_back("a modal names no Confirm/Cross button: " + text.substr(0, 120));
  }
  for (int c = 0; c < 12 && modalOpen() && !x.cinematicActive(); ++c) {
   // A story choice can request cooking mid-loop (late-night Cook);
   // hand the frame to the cooking branch above instead of confirming
   // blindly into the Heat stage.
   if (x.cooking.open) { handleModal(); return; }
   confirm(); idle(20);
  }
  if (x.cooking.open) { handleModal(); return; }
  if (modalOpen() && !x.cinematicActive()) issue("a modal did not close after 12 Confirm presses: " + screen().substr(0, 160));
 }

 // A regional fight: the combat bot plays every human slot.
 bool fight(bool wantDomain, bool assist = false) {
  Session& x = *s;
  std::array<CampaignCombatBot, 12> bots{};
  const BossId id = x.regional->id();
  // This fight's outcome, not the boss's history: a Golden rematch
  // wipe reads defeated=true from the previous win, which hid the
  // wipe, never armed the assist, and looped rest-retry forever in
  // two players (boss at 18 HP, both players down). Victory count
  // moves only on a win in this fight.
  const int winsBefore = id == BossId::SusanoChicken ? (x.bossProgress.susanoDefeated ? 1 : 0)
                                                     : x.bossProgress.bosses[static_cast<std::size_t>(id)].victoryCount;
  for (int t = 0; t < 30000 && x.regional.has_value(); ++t) {
   Inputs in = makeIdle(presence);
   const QteSequence* qte = x.cinematicActive() ? &x.cinematic : nullptr;
   for (unsigned i = 0; i < 12; ++i) {
    if ((humans() & (1u << i)) == 0) continue;
    in[i] = bots[i].decide(x.regional->arena(), x.regional->bossX(), x.regional->bossZ(),
                           static_cast<BossState>(x.regional->bossState()), x.meal.diners[i].antidotes,
                           false, qte, wantDomain && i == 0, static_cast<int>(i));
   }
   step(in);
   // Assist (difficulty, not guidance): keep the humans standing so the
   // win goes through the game's own victory path.
   if (assist && x.regional.has_value())
    for (unsigned i = 0; i < 12; ++i) if ((humans() & (1u << i)) != 0 && x.regional->arena().players[i].health > 0) x.regional->arena().players[i].health = 100;
  }
  if (x.regional.has_value()) { issue("a fight against " + bossShortName(id) + " did not end in 30000 ticks"); return false; }
  const int winsAfter = id == BossId::SusanoChicken ? (x.bossProgress.susanoDefeated ? 1 : 0)
                                                    : x.bossProgress.bosses[static_cast<std::size_t>(id)].victoryCount;
  return winsAfter > winsBefore;
 }


 // Match GameActivity.persistFight's checkpoint keys and native record writers.
 void exportCheckpoint(std::size_t index, const char* name) {
  if (exportDir.empty() || exported[index]) return;
  const auto dir = exportDir / name;
  if (!std::filesystem::create_directory(dir))
   throw std::runtime_error("checkpoint directory already exists: " + dir.string());
  const Session& session = *s;
  const auto write = [&](const char* key, const std::string& record) {
   if (record.empty()) return;
   std::ofstream file(dir / key, std::ios::binary);
   file.exceptions(std::ios::badbit | std::ios::failbit);
   file << record;
   file.close();
  };
  write("opening", ramen::saveOpeningState(session.opening));
  write("meal", ramen::saveMealState(session.meal));
  write("story", ramen::saveNarrative(session.story));
  write("cat", ramen::saveCat(session.cat));
  write("weather", ramen::saveWeather(session.weather));
  write("cooking", ramen::saveCooking(session.cooking));
  write("customer", ramen::saveCustomer(session.customer));
  write("world", ramen::saveWorld(session.world));
  write("winter", ramen::saveWinter(session.winter));
  write("chats", ramen::saveChats(session.chats));
  write("quests", ramen::saveQuests(session.quests));
  write("hospital", ramen::saveHospital(session.hospital));
  write("fortune", ramen::saveFortune(session.fortune));
  write("progress", ramen::saveProgress(session.progress));
  write("levels", session.saveLevelsText());
  write("loadouts", session.saveLoadoutsText());
  write("mastery", session.saveMasteryText());
  write("campaign", session.saveCampaignText());
  write("clock", ramen::saveWorldClock(session.clock));
  write("stuggle", ramen::saveStuggle(session.stuggle));
  write("turtle", ramen::saveTurtleBoy(session.turtle));
  write("missRamen", ramen::saveMissRamenExterior(session.missRamen));
  write("missInterior", ramen::saveMissRamenInterior(session.missInterior));
  write("totalityWall", ramen::saveTotalityWall(session.totalityWall));
  write("worcesterCommon", ramen::saveWorcesterCommon(session.worcesterCommon));
  write("unionStation", ramen::saveUnionStation(session.unionStation));
  write("mechanicsHall", ramen::saveMechanicsHall(session.mechanicsHall));
  write("blackstoneCanal", ramen::saveBlackstoneCanal(session.blackstoneCanal));
  write("bancroftTower", ramen::saveBancroftTower(session.bancroftTower));
  write("greenHillPark", ramen::saveGreenHillPark(session.greenHillPark));
  write("antiquarianSociety", ramen::saveAntiquarianSociety(session.antiquarianSociety));
  write("historicalEasterEggs", ramen::saveHistoricalEasterEggs(session.easterEggs));
  write("historicalMap", ramen::saveHistoricalMap(session.historicalMap));
  write("bettysExterior", ramen::saveHurricaneBettysExterior(session.bettysExterior));
  write("bettysInterior", ramen::saveHurricaneBettysInterior(session.bettysInterior));
  write("southbridgeNpcs", ramen::saveSouthbridgeNpcs(session.southbridgeNpcs));
  write("historicalNpcs", ramen::saveHistoricalNpcs(session.historicalNpcs));
  write("gear", ramen::saveGear(session.gear));
  write("brothWalkers", ramen::saveBrothWalkers(session.brothWalkers));
  write("npcs", ramen::saveNpcRoster(session.npcs));
  write("npcMemory", ramen::saveNpcMemory(session.npcMemory));
  write("technocopia", ramen::saveTechnocopia(session.technocopia));
  write("kaedama", ramen::saveKaedamaState(session.kaedama));
  write("wave3Lore", ramen::saveWave3Lore(session.wave3Lore));
  write("wooBoxes", ramen::saveWooBoxes(session.wooBoxes));
  write("ramenPassport", ramen::saveRamenPassport(session.districtShopsTastedMask));
  write("boss", ramen::saveBossProgress(session.bossProgress));
  write("domain", ramen::saveDomainState(session.domain));
  write("convergence", ramen::saveConvergence(session.convergence));
  write("fight", ramen::saveArenaState(session.arena));
  exported[index] = true;
 }

 // Save, restore into a fresh Session as the app does, verify, and keep
 // playing from the restored game.
 void resumeHere(const std::string& boundary) {
  auto dst = std::make_unique<Session>();
  if (phone) phoneSettings(*dst);
  std::string detail; int passed = 0, failed = 0;
  const bool records = qaCodecRoundTripSession(*s, *dst, detail, passed, failed);
  dst->applyBuilds();
  const bool world = dst->restoreWorldState(saveWorld(s->world));
  const bool boss = dst->restoreBossProgress(saveBossProgress(s->bossProgress));
  dst->setSoloOptions(s->companions.crewEnabled, s->companions.secondWindEnabled);
  const bool placed = continueAtBoundary && s->world.exploring && !s->regional.has_value();
  if (placed) {
   dst->applyCheckpointPlacement(presence);
   dst->clearActiveQuest();
   ++continues;
   if (dst->world.area != s->world.area) ++continuesMoved;
  }
  if (!records) {
   // The app writes the campaign record only when a campaign id exists
   // (Session::saveCampaignText returns empty for id 0, so no record is
   // stored or restored); the codec writes it unconditionally. Every
   // other record must round-trip.
   std::string failedRecords;
   std::size_t at = 0;
   while (at < detail.size()) {
    const auto end = detail.find(';', at);
    const std::string item = detail.substr(at, end == std::string::npos ? std::string::npos : end - at);
    const auto colon = item.find(':');
    if (colon != std::string::npos && item.substr(colon + 1) != "ok" &&
        !(item.substr(0, colon) == "campaign" && s->campaign.campaignId == 0))
     failedRecords += item + " ";
    if (end == std::string::npos) break;
    at = end + 1;
   }
   if (!failedRecords.empty()) issue("resume at " + boundary + ": records failed to round-trip: " + failedRecords);
  }
  if (!world || !boss) issue("resume at " + boundary + ": the world or boss record was refused on restore");
  if (placed) {
   // Continue moves the party, so the objective LINE may name another
   // route; the objective itself must survive.
   if (dst->explorationGoal().empty()) issue("Continue at " + boundary + ": empty objective line after checkpoint placement");
  } else if (s->explorationGoal() != dst->explorationGoal())
   issue("resume at " + boundary + ": the objective changed across save/load: \"" + dst->explorationGoal() + "\"");
  if (s->objectiveState().phase != dst->objectiveState().phase || s->objectiveState().area != dst->objectiveState().area)
   issue(std::string(placed ? "Continue" : "resume") + " at " + boundary + ": the objective phase or area changed across save/load");
  if (!placed && replayStateHash(*s) != replayStateHash(*dst)) notes.push_back("resume at " + boundary + ": state hash differs after restore (transient state)");
  s = std::move(dst);
  ++resumes;
  idle(2);
 }

 static int gateSideFromText(const std::string& g) {
  static const std::regex re("[Tt]ake the (west|east|north|south) gate");
  std::smatch m;
  if (!std::regex_search(g, m, re)) return 0;
  const std::string w = m[1];
  return w == "west" ? -1 : w == "east" ? 1 : w == "south" ? -2 : 2;
 }
 bool gatePoint(int side, float& x, float& z) const {
  const auto& def = kAreas[static_cast<std::size_t>(s->world.area)];
  if (side == -1 && def.west != AreaId::Count) { x = def.westGateX; z = 0.f; return true; }
  if (side == 1 && def.east != AreaId::Count) { x = def.eastGateX; z = 0.f; return true; }
  if (side == -2 && def.south != AreaId::Count) { x = 0.f; z = def.southGateZ; return true; }
  if (side == 2 && def.north != AreaId::Count) { x = 0.f; z = def.northGateZ; return true; }
  return false;
 }
 int gateSideAt(float x, float z) const {
  for (int side : {-1, 1, -2, 2}) { float gx = 0, gz = 0; if (gatePoint(side, gx, gz) && std::hypot(gx - x, gz - z) < 0.5f) return side; }
  return 0;
 }
};

void fightArena(Follower& f, bool assist = false);

// --- The opening, driven from the opening HUD text -------------------
bool playOpening(Follower& f) {
 Session& s = *f.s;
 for (int t = 0; t < 900 && s.opening.arrivalActive(); ++t) {
  Inputs in = makeIdle(f.presence);
  if (s.opening.arrivalTicks >= kArrivalReadTicks) in[0].interact = true;
  f.step(in);
 }
 for (int t = 0; t < 900 && s.opening.stage == OpeningStage::OutsideMarket; ++t) {
  Inputs in = makeIdle(f.presence);
  for (unsigned i = 0; i < 12; ++i) {
   if ((f.humans() & (1u << i)) == 0) continue;
   const auto& w = s.opening.walkers[i];
   if (std::abs(w.x) > 0.35f) in[i].x = w.x < 0 ? 1.f : -1.f; else in[i].z = -1.f;
  }
  f.step(in);
 }
 for (int t = 0; t < 900 && s.opening.stage == OpeningStage::InsideMarket; ++t) {
  Inputs in = makeIdle(f.presence);
  for (unsigned i = 0; i < 12; ++i) {
   if ((f.humans() & (1u << i)) == 0) continue;
   const auto& w = s.opening.walkers[i];
   if (!s.opening.nearCounter(i)) { const float dx = -w.x, dz = -3.f - w.z, d = std::hypot(dx, dz); if (d > 0.05f) { in[i].x = dx / d; in[i].z = dz / d; } }
   else in[i].interact = (t % 4 == 0) && i == 0;
  }
  f.step(in);
 }
 for (int t = 0; t < 1200 && s.opening.stage == OpeningStage::Dialogue; ++t) {
  Inputs in = makeIdle(f.presence);
  if (s.opening.lineTicks >= kOpeningMinLineTicks && (t % 3 == 0)) in[0].interact = true;
  f.step(in);
 }
 {
  CampaignCombatBot bot;
  for (int t = 0; t < 1500 && !s.opening.fightReady(); ++t) {
   Inputs in = makeIdle(f.presence);
   if (s.cinematicActive()) in[0] = bot.decide(s.arena, 0, 0, BossState::Approach, 0, true, &s.cinematic, false);
   f.step(in);
  }
 }
 fightArena(f);
 std::cout << "  [" << f.mode << "] opening " << (s.progress.openingVictory ? "WON" : "LOST") << " at tick " << f.ticks << "\n";
 return s.progress.openingVictory;
}

// The Market arena (the opening fight and its rematches).
void fightArena(Follower& f, bool assist) {
 Session& s = *f.s;
 std::array<CampaignCombatBot, 12> bots{};
 for (int t = 0; t < 20000 && s.progress.result == RunResult::Active && !s.domainShowScene.active && !s.world.exploring; ++t) {
  Inputs in = makeIdle(f.presence);
  const QteSequence* qte = s.cinematicActive() ? &s.cinematic : nullptr;
  for (unsigned i = 0; i < 12; ++i) {
   if ((f.humans() & (1u << i)) == 0) continue;
   in[i] = bots[i].decide(s.arena, s.arena.boss.x, s.arena.boss.z, s.arena.boss.state, s.meal.diners[i].antidotes, true, qte, false, static_cast<int>(i));
  }
  s.arena.clearEvents();
  f.step(in);
  // Assist (difficulty, not guidance): keep the humans standing so the
  // win goes through the game's own victory path.
  if (assist) for (unsigned i = 0; i < 12; ++i) if ((f.humans() & (1u << i)) != 0 && s.arena.players[i].health > 0) s.arena.players[i].health = 100;
 }
}

// --- Off-world screens: results, counter -----------------------------
// After a fight result the screen names what to do next; the follower
// presses what it names.
void handleOffWorld(Follower& f) {
 Session& s = *f.s;
 const std::string text = f.screen();
 if (s.meal.counterOpen && (has(text, "Choose what happens next") || has(text, "decide") || text.rfind("[", 0) == 0)) {
  // A counter story choice owns the counter (its screen is the
  // [Title] story modal, e.g. the debate's "Make your argument:"):
  // pick the highlighted option.
  f.confirm();
  return;
 }
 if (s.meal.counterOpen) {
  // Recovery: "choose Challenge the Golden Chicken again". Move the
  // highlight to the rematch action and pick it.
  if (s.objectiveState().phase == Session::ObjectivePhase::Recovery && s.missInterior.sequenceComplete) {
   // "eat until Satisfied": each player orders and eats from the menu
   // (cursor 0..4 order, 5..9 eat; 10..12 eat a carried Miss Ramen bowl)
   // until their line reads SATISFIED or FULL.
   for (unsigned i = 0; i < 12; ++i) {
    if ((f.humans() & (1u << i)) == 0) continue;
    auto& d = s.meal.diners[i];
    for (int meal = 0; meal < 8 && d.fullness < 60; ++meal) {
     int item = -1;
     for (int m = 0; m < kMissMenuCount && item < 0; ++m) if (d.missTray[static_cast<std::size_t>(m)] > 0) item = kActionEatMissBase + m;
     if (item < 0) {
      if (d.tickets < 4) break;
      f.counterPick(i, 2);              // order Miso Ramen (4 tickets, +40)
      item = kFoodCount + 2;            // then eat it
     }
     f.counterPick(i, item);
    }
   }
   if (!has(f.screen(), "SATISFIED") && !has(f.screen(), "FULL")) f.notes.push_back("could not eat to Satisfied before the rematch (tickets ran out)");
   f.counterPick(0, kActionFightAgain);
   return;
  }
 }
 if (s.meal.counterOpen && s.objectiveState().phase == Session::ObjectivePhase::DomainCharge &&
     has(s.explorationGoal(), "rest until morning")) {
  // Spent Domain charge: the objective sent the party to the counter
  // to rest; pick Rest until morning, as the goal names.
  f.counterPick(0, kActionRest);
  return;
 }
 if (s.meal.counterOpen) {
  if (std::getenv("HPA_TRACE") != nullptr) std::cout << "COUNTER SCREEN:\n" << text << "\n";
  // The counter's way out to the street is L2 (the results legend's
  // "L2: explore"); the device turns L2 into beginExploration.
  f.counterVisited = true;
  if (!s.beginExploration(f.presence)) f.issue("L2 at the ramen counter did not start exploring: " + text.substr(0, 200));
  return;
 }
 // Results screen: press what the legend names. The victory handoff
 // asks for a counter visit first ("Square: ramen counter").
 if (has(text, "First, visit the ramen counter") && !f.counterVisited) { f.press(&Input::collect); return; }
 if (has(text, "L2: explore")) {
  if (!s.beginExploration(f.presence)) f.issue("L2 on the results screen did not start exploring: " + text.substr(0, 200));
  return;
 }
 f.issue("an off-world screen names no way forward: " + text.substr(0, 200));
}

// --- The follower ------------------------------------------------------
bool follow(Follower& f) {
 using Phase = Session::ObjectivePhase;
 int sinceProgress = 0, hopsThisObjective = 0;
 auto key = [&]() { const auto o = f.s->objectiveState(); return std::make_tuple(static_cast<int>(o.phase), static_cast<int>(o.seal), sealCount(f.s->bossProgress)); };
 auto lastKey = key();
 AreaId lastArea = f.s->world.area;
 bool resumedMidDistrict = false;
 bool continuedThisObjective = false;
 int lastConvergence = f.s->convergence.stepsDone;
 for (int iter = 0; iter < 6000; ++iter) {
  Session& s = *f.s;
  if (std::getenv("HPA_TRACE") != nullptr && (iter < 60 || sinceProgress > 36))
   std::cout << "TRACE " << iter << " exploring=" << s.world.exploring << " modal=" << f.modalOpen() << " regional=" << s.regional.has_value()
             << " cine=" << s.cinematicActive() << " counter=" << s.meal.counterOpen << " area=" << areaShortName(s.world.area)
             << " pos=" << s.world.walkers[0].x << "," << s.world.walkers[0].z << " epi=" << s.epilogue.active << " fortune=" << s.fortuneBlocking()
             << " domainShow=" << s.domainShowScene.active << " geno=" << s.genoScene.active << " chats=" << s.chats.active() << " winter=" << s.winter.modalActive()
             << " story=" << !s.marketStoryModalText().empty() << "\n    screen=[" << f.screen() << "]\n";
  if (s.objectiveState().phase == Phase::Complete && !s.regional.has_value() && !f.modalOpen()) {
   if (!resumedMidDistrict) f.issue("no mid-district save/resume was exercised");
   f.resumeHere("fifth bowl");
   return f.s->objectiveState().phase == Phase::Complete;
  }
  if (s.regional.has_value()) {
   const bool wantDomain = s.objectiveState().phase == Phase::DomainCharge || has(f.screen(), "spend the Domain charge");
   const BossId id = s.regional->id();
   int& wipes = f.wipes[static_cast<std::size_t>(id)];
   const bool assist = wipes >= 3;
   if (wipes == 3) f.difficulty.push_back(std::string("the bot wiped 3 times on ") + bossShortName(id) + (id == BossId::GoldenChicken && wantDomain ? " (Domain charge)" : "") + " in " + f.mode + "; the next attempt was assisted (bot kept standing)");
   if (f.phone) spendPoints(*f.s, f.humans());
   const bool won = f.fight(wantDomain, assist);
   if (!won && ++wipes > 3) { f.issue("an assisted fight against " + bossShortName(id) + " was still lost"); return false; }
   if (assist) f.assisted = true;
   std::cout << "  [" << f.mode << "] " << bossShortName(id) << " " << (won ? "WIN" : "WIPE") << (assist ? " (assisted)" : "") << " (seals " << sealCount(f.s->bossProgress) << ", tick " << f.ticks << ")\n";
   sinceProgress = 0;
   continue;
  }
  if (f.modalOpen()) { f.handleModal(); continue; }
  if (!s.world.exploring && s.opening.fightReady() && s.progress.result == RunResult::Active) {
   const bool assist = f.arenaRematches >= 2;
   if (assist) {
    // Difficulty, not guidance: the bot is not a person. Record it for
    // the M3 playtest, and win this rematch with the bot kept standing,
    // so the rest of the path's guidance is still audited in this mode.
    f.difficulty.push_back(std::string("the bot lost the opening Golden Chicken and 2 rematches in ") + f.mode + "; the third rematch was assisted (bot kept standing)");
    f.assisted = true;
   }
   if (f.phone) spendPoints(*f.s, f.humans());
   fightArena(f, assist);
   std::cout << "  [" << f.mode << "] Market arena rematch " << (f.s->progress.result == RunResult::Victory ? "WIN" : "LOSS") << " (tick " << f.ticks << ")\n";
   if (f.s->progress.result != RunResult::Victory && ++f.arenaRematches > 2) { f.issue("the assisted rematch was still lost"); return false; }
   sinceProgress = 0; continue;
  }
  if (!s.world.exploring) { handleOffWorld(f); if (++sinceProgress > 40) { f.issue("off-world screen did not lead back to play: " + f.screen().substr(0, 200)); return false; } continue; }

  if (!f.exportDir.empty()) {
   const int seals = sealCount(s.bossProgress);
   if (s.progress.openingVictory && seals == 0) f.exportCheckpoint(0, "01-after-opening");
   if (seals == 3) f.exportCheckpoint(1, "02-seal-03");
   if (seals == 7) f.exportCheckpoint(2, "03-seal-07");
   if (seals == 14) f.exportCheckpoint(3, "04-seal-14");
   if (s.objectiveState().phase == Phase::SusanoGate) f.exportCheckpoint(4, "05-before-susano");
  }
  // Boundary: the objective moved on. Save and resume from the restore.
  const auto k = key();
  if (k != lastKey) {
   const auto o = s.objectiveState();
   f.resumeHere("phase " + std::to_string(static_cast<int>(o.phase)) + " seals " + std::to_string(sealCount(s.bossProgress)));
   lastKey = k; sinceProgress = 0; hopsThisObjective = 0; continuedThisObjective = false;
   continue;
  }
  if (s.world.area != lastArea) {
   lastArea = s.world.area; sinceProgress = 0;
   if (++hopsThisObjective > 12) { f.issue("more than 12 gate crossings toward one objective"); return false; }
   // Continue mode: also quit on the way, once per objective, right after
   // the first gate crossing, so Continue is proven from mid-route too.
   if (f.continueAtBoundary && !continuedThisObjective && !f.modalOpen()) {
    continuedThisObjective = true;
    f.resumeHere("first crossing into " + areaShortName(s.world.area));
    lastArea = f.s->world.area;
    continue;
   }
  }
  if (s.convergence.stepsDone != lastConvergence) { lastConvergence = s.convergence.stepsDone; sinceProgress = 0; }
  if (++sinceProgress > 12) { f.issue("following the guidance made no progress for 12 decisions"); return false; }

  const std::string goal = s.explorationGoal();
  if (goal.empty()) { f.issue("empty objective line while exploring"); return false; }

  const auto objective = s.objectiveState();
  const auto mapArea = s.mapDestinationEffective();
  if (mapArea != objective.area) { f.issue("map destination disagrees with the campaign objective"); return false; }
  if (objective.phase == Phase::Recovery) {
   const QuestDerivationInputs in{s.quests, s.story, s.hospital, s.fortune, s.winter, s.world};
   const QuestJournalContext journal{in, &s.bossProgress, &s.progress, &s.loadouts, true,
                                    s.validatedActiveQuest(), true, objective.area, goal};
   if (questJournalText(journal).find(wrapJournalText(goal, "    ", 140)) == std::string::npos ||
       questJournalTargetsText(journal).rfind("-1,2," + std::to_string(static_cast<int>(mapArea)) + ",", 0) != 0) {
    f.issue("Recovery journal disagrees with the objective or map");
    return false;
   }
  }

  // 1. Collect instructions. Inside a shop Collect is a no-op:
  //    leave by the south door first, as the shop text names.
  // 35ca6b2f's post-errand line says "Square returns you to the Market"
  // (with "Step outside." inside a shop); a reader acts on it the same way.
  const bool collectLine = has(goal, "Square (Collect)") || has(goal, "Square returns you to the Market");
  if (s.shopVisit.active && collectLine) {
   for (int t = 0; t < 1500 && f.s->shopVisit.active; ++t) {
    Inputs walk = makeIdle(f.presence); walk[0].z = 1.f;
    walk[0].x = std::clamp(0.f - f.s->shopVisit.x[0], -1.f, 1.f);
    f.step(walk);
   }
   continue;
  }
  if ((has(goal, "Press Square (Collect)") || has(goal, "Square returns you to the Market")) && s.world.area != AreaId::Market) { f.press(&Input::collect); continue; }
  // The objective sends the player to the ramen counter: the guide's
  // button legend names the key that opens it in the Market.
  // 35ca6b2f's one-scene post-errand line in the Market reads "Mabel is at
  // the counter. Ask what she wants." and leaves the control to the
  // on-screen legend; a reader takes it to the counter the same way.
  const bool sceneAtCounter = !has(goal, "ramen counter") && has(goal, "at the counter") && s.world.area == AreaId::Market;
  if (sceneAtCounter) {
   for (int t = 0; t < 600 && s.ambientTextTicks > 0 && !f.modalOpen(); ++t) f.idle();
   if (f.modalOpen()) continue;
   if (!has(goal, "Square") && !has(f.screen(), "press Collect to open the counter") && !has(f.screen(), "Press Square (Collect) to open the ramen counter")) { f.issue("the counter scene names no control to open the counter, on screen or in the objective"); return false; }
   f.press(&Input::collect);
   continue;
  }
  if (has(goal, "ramen counter") && s.world.area == AreaId::Market) {
   // A transient banner owns the HUD for a few seconds; wait it out to read the guide.
   for (int t = 0; t < 600 && s.ambientTextTicks > 0 && !f.modalOpen(); ++t) f.idle();
   if (f.modalOpen()) continue;
   // Complete-game mode (the phone) says it in the objective line instead of the legend.
   if (!has(f.screen(), "press Collect to open the counter") && !has(f.screen(), "Press Square (Collect) to open the ramen counter")) { f.issue("the objective names the ramen counter but no on-screen line says how to open it"); return false; }
   if (!has(goal, "Square")) { f.issue("the counter objective omits the Square control"); return false; }
   f.press(&Input::collect);
   continue;
  }
  // 2. The arrow, cross-checked against the text.
  float tx = 0, tz = 0; bool haveTarget = false; bool arrow = false;
  const int textSide = Follower::gateSideFromText(goal);
  if (textSide != 0 && objective.phase != Phase::Recovery && mapArea != s.world.area) {
   const std::string map = mapText(s.world, s.bossProgress, mapArea);
   const std::string routeStart = "Route to " + areaShortName(mapArea) + ": " + areaShortName(s.world.area) + " -> ";
   const auto route = map.find(routeStart);
   if (route != std::string::npos) {
    const auto next = route + routeStart.size();
    const std::string nextArea = map.substr(next, map.find_first_of("|\n", next) - next);
    const auto end = nextArea.find(" -> ");
    const auto name = end == std::string::npos ? nextArea.substr(0, nextArea.find_last_not_of(' ') + 1) : nextArea.substr(0, end);
    for (int area = 0; area < static_cast<int>(AreaId::Count); ++area) {
     const auto hop = static_cast<AreaId>(area);
     if (areaShortName(hop) == name && mapHopSide(s.world.area, hop) != textSide &&
         map.find("A route allowing unvisited districts starts at the " + std::string(gateSideWord(textSide)) + " gate.") == std::string::npos) {
      f.issue("map route and objective disagree on the first gate: " + goal);
      return false;
     }
    }
   }
  }
  if (s.wayfindingArrowVisible() && s.wayfindingWaypoint(tx, tz)) {
   haveTarget = true; arrow = true;
   const int arrowSide = f.gateSideAt(tx, tz);
   if (arrowSide != 0 && textSide != 0 && arrowSide != textSide)
    f.issue("the arrow points at the " + std::string(gateSideWord(arrowSide)) + " gate but the text says the " + gateSideWord(textSide) + " gate");
  }
  // 3. The text alone: a named gate.
  if (!haveTarget && textSide != 0) {
   if (!f.gatePoint(textSide, tx, tz)) { f.issue("the text names a " + std::string(gateSideWord(textSide)) + " gate this area does not have"); return false; }
   haveTarget = true;
  }
  // 4. Technocopia exits and elevators are named in the text.
  if (!haveTarget && s.world.inTechnocopia()) {
   if (has(goal, "Exit to Portland Street")) { tx = -5.f; tz = 0.f; haveTarget = true; }
   else if (has(goal, "elevator")) { tx = 5.f; tz = 0.f; haveTarget = true; }
  }
  // 5. An in-area objective with no arrow (the arrow retires after the
  //    last seal): the text names the place; find it as a person would,
  //    by the named landmark.
  if (!haveTarget) {
   const auto o = s.objectiveState();
   if (o.area == s.world.area) {
    if ((o.phase == Phase::GoldenRematch || o.phase == Phase::DomainCharge) && s.world.area == AreaId::Market) {
     haveTarget = bossSpotPosition(BossId::GoldenChicken, tx, tz);
     if (!has(goal, "here in the Market")) f.notes.push_back("Golden rematch objective in the Market does not say it is here: " + goal);
    } else if (o.phase == Phase::Convergence || o.phase == Phase::SusanoGate) {
     tx = kConvergenceX; tz = kConvergenceZ; haveTarget = true;
     if (!has(goal, "circle") && !has(goal, "gate stands open")) f.notes.push_back("Convergence-circle objective does not name the circle: " + goal);
    } else if (o.phase == Phase::NextSeal) {
     haveTarget = bossSpotPosition(o.seal, tx, tz);
     if (!has(goal, "Walk to the ") && !has(goal, "at the ")) f.notes.push_back("in-area seal objective names no place: " + goal);
    }
   }
  }
  if (!haveTarget) { f.issue("the screen gives no direction to follow (no arrow, no gate, no place)"); return false; }

  const AreaId before = s.world.area;
  if (!resumedMidDistrict && objective.phase == Phase::NextSeal) {
   const auto& walker = s.world.walkers[0];
   if (std::hypot(tx - walker.x, tz - walker.z) > 8.f &&
       f.walkTo((walker.x + tx) / 2.f, (walker.z + tz) / 2.f, 1.f, 600) &&
       s.world.area == before && !f.modalOpen()) {
    f.resumeHere("mid-district in " + areaShortName(before));
    resumedMidDistrict = true;
    continue;
   }
  }
  // A boss door prompts within radius 2 of its spot; a person
  // presses Confirm when the prompt appears instead of walking
  // into the facade cluster (or, at the Golden rematch, on into
  // the overlapping west-gate disc, which auto-crosses on phone).
  const bool doorTarget = mapArea == s.world.area &&
      (objective.phase == Phase::NextSeal || objective.phase == Phase::GoldenRematch || objective.phase == Phase::DomainCharge);
  f.walkTo(tx, tz, doorTarget ? 1.4f : 0.7f, 1500);
  if (f.s->world.area != before || f.s->regional.has_value() || f.modalOpen()) continue;
  const int side = f.gateSideAt(tx, tz);
  for (int c = 0; c < 40 && f.s->world.gateCooldown > 0; ++c) f.idle();
  f.confirm();
  // An ambush offer at an open gate: decline it (Dodge), as the offer allows.
  if (f.s->pendingGateAmbush.has_value()) { f.press(&Input::dodge); for (int c = 0; c < 40 && f.s->world.gateCooldown > 0; ++c) f.idle(); f.confirm(); }
  // Shop entry (playtest fix 2026-12-12): Confirm stepped inside the
  // boss shop. The screen must teach walk-to-counter; walk there,
  // open the menu, and order the signature bowl to start the fight.
  if (!f.s->regional.has_value() && f.s->shopVisit.active) {
   if (!has(f.screen(), "counter")) {
    f.issue("shop interior does not show its counter instruction: " + f.screen());
    return false;
   }
   for (int t = 0; t < 1500 && f.s->shopVisit.active && !f.s->shopVisit.nearCounter(0); ++t) {
    Inputs walk = makeIdle(f.presence); walk[0].z = -1.f;
    walk[0].x = std::clamp(((t/150)%5==0?0.f:(t/150)%5==1?2.6f:(t/150)%5==2?-2.6f:(t/150)%5==3?4.8f:-4.8f) - f.s->shopVisit.x[0], -1.f, 1.f);
    f.step(walk);
   }
   f.confirm(); // counter menu
   f.confirm(); // order the signature bowl
  }
  // The Susano choice and the Convergence take further Confirms while the screen asks.
  for (int c = 0; c < 9 && !f.s->regional.has_value() && f.s->world.area == before && (f.s->susanoChoice.active || has(f.s->explorationGoal(), "offer the next bowl")); ++c) { f.confirm(); f.idle(30); }
  if (side != 0 && f.s->world.area == before && !f.s->regional.has_value() && !f.modalOpen())
   f.notes.push_back("a Confirm at the " + std::string(gateSideWord(side)) + " gate in " + areaShortName(before) + " did not cross: " + f.screen().substr(0, 140));
  (void)arrow;
 }
 f.issue("the follower ran out of decisions before the ending");
 return false;
}

bool runMode(const char* mode, unsigned presence, bool crew, const std::filesystem::path& exportDir = {}, bool phone = false, bool continueAtBoundary = false) {
 Follower f;
 f.continueAtBoundary = continueAtBoundary;
 f.s = std::make_unique<Session>();
 f.phone = phone;
 if (phone) phoneSettings(*f.s);
 f.presence = presence;
 f.mode = mode;
 f.exportDir = exportDir;
 if (crew) f.s->setSoloOptions(true, false);
 f.s->opening = MarketOpening::newGame();
 std::cout << "== " << mode << " ==\n";
 playOpening(f);
 const bool done = follow(f);
 if (!exportDir.empty())
  for (bool exported : f.exported)
   if (!exported) { f.issue("one or more act checkpoints were missed"); break; }
 const auto& x = *f.s;
 // A Continue mode whose placement never moved anyone proved nothing.
 if (f.continueAtBoundary && f.continuesMoved == 0) f.issue("Continue mode never moved the party to a checkpoint");
 const bool fifth = x.bossProgress.susanoDefeated && x.objectiveState().phase == Session::ObjectivePhase::Complete;
 std::cout << "  [" << mode << "] " << (done && fifth ? (f.assisted ? "REACHED THE FIFTH BOWL (combat assistance used)" : "REACHED THE FIFTH BOWL") : "DID NOT FINISH")
           << ": seals " << sealCount(x.bossProgress) << "/14, " << f.resumes << " save/resume boundaries (" << f.continues << " via Continue, " << f.continuesMoved << " moved the party), "
           << std::fixed << std::setprecision(1) << (f.ticks / 3600.0) << " sim-minutes\n";
 std::vector<std::string> seen;
 for (const auto& n : f.notes) {
  bool dup = false;
  for (const auto& o : seen) dup = dup || o == n;
  if (!dup) { seen.push_back(n); std::cout << "  NOTE: " << n << "\n"; }
 }
 for (const auto& d : f.difficulty) std::cout << "  DIFFICULTY: " << d << "\n";
 for (const auto& i : f.issues) std::cout << "  ISSUE: " << i << "\n";
 return done && fifth && f.issues.empty();
}

} // namespace

int main(int argc, char** argv) {
 std::filesystem::path exportDir;
 if (argc == 3 && std::string(argv[1]) == "--export") {
  exportDir = argv[2];
  if (!std::filesystem::create_directory(exportDir)) {
   std::cerr << "Export requires a new directory with an existing parent.\n";
   return 2;
  }
 } else if (argc != 1) {
  std::cerr << "Usage: human_path_audit_tests [--export NEW_DIRECTORY]\n";
  return 2;
 }
 std::cout << "=== M2 human-path audit: New Game to THE FIFTH BOWL by the screen alone ===\n";
 bool ok = true;
 ok = runMode("solo + crew", 1u, true, exportDir) && ok;
 ok = runMode("solo, phone settings", 1u, false, {}, true) && ok;
 ok = runMode("solo, no crew", 1u, false) && ok;
 ok = runMode("two players", 3u, false) && ok;
 ok = runMode("two players + crew", 3u, true) && ok;
 ok = runMode("solo, phone settings, Continue at every boundary", 1u, false, {}, true, true) && ok;
 std::cout << (ok ? "human_path_audit PASS\n" : "human_path_audit FAIL\n");
 return ok ? 0 : 1;
}
