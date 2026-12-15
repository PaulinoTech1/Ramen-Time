#pragma once
// RAMEN QA LAB native checks (validation system P5).
//
// On-device checks that run ONLY on an explicit tap from the QA Lab
// panel (see docs/validation/qa-lab-design.md). Everything here runs
// against scratch state built inside the call: a heap Session the
// check constructs, steps, serializes, and discards. Nothing here
// references the live session or arena globals, calls a restore
// path, touches SharedPreferences, files, or the network, or
// changes any gameplay behavior. The header is ADDITIVE: no
// production code includes it except the QA JNI bridge in
// native.cpp, no save format changes, and the 132/139 JNI frame
// contract is untouched.
//
// Checks:
//  - qaRunReplayOnceText: parse one RAMENREPLAY v1/v2 text (strict P2
//    parser, 1 MiB cap) and run it once through verifyReplay on a
//    scratch Session. The Lab calls it twice and compares the two
//    runs' checkpoint hashes: determinism is run-vs-run agreement,
//    never a cross-toolchain claim (the golden comparison is
//    reported as evidence, not asserted: P2's determinism scope
//    is same-toolchain only and NDK clang agreement is unmeasured).
//  - qaCodecRoundTrip: serialize all 43 records of the P2 hash
//    surface from two scratch states (default-constructed and a
//    fresh-fight state stepped 60 ticks on fixed scripted inputs),
//    load each back into a fresh scratch Session, re-serialize,
//    and require byte-identity per record plus whole-session hash
//    equality. Corruption probes (flipped payload byte, empty and
//    garbage input) must be rejected by the loaders. Two records
//    need valid constructed values, because their defaults have
//    no valid record BY DESIGN: an unborn campaign (id 0) is
//    rejected by loadCampaign, and the replay fixture's
//    skipped-dialogue opening is rejected by loadOpeningState.
//    The check pins both rejections as probes, then completes
//    the scratch states with valid values (a campaign id, and
//    MarketOpening::afterOrder()) before round-tripping.
// Result lines are single-line key=value text (no newlines, no
// semicolons inside values): Java parses them without a JSON
// library, and the host suite pins the format.
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "replay.h"
namespace ramen {
// Hard cap on replay text handed to the parser, enforced BEFORE
// parsing. The golden file is 181,638 bytes; 1 MiB leaves headroom
// for longer future goldens while keeping the parse + run bounded.
inline constexpr std::size_t kQaLabMaxReplayBytes = 1024 * 1024;

// ---------------------------------------------------------------- replay

struct QaReplayRun {
 bool ok{false};
 std::string error; // parse/seed/invariant failure; empty when the run completed
 int ticks{0};
 std::vector<std::uint32_t> observed; // checkpoint hashes, in expect order
 std::vector<std::uint32_t> golden; // the file's expected hashes, in expect order
};

inline QaReplayRun qaRunReplayOnceText(const std::string& text) {
 QaReplayRun run;
 if (text.size() > kQaLabMaxReplayBytes) { run.error = "replay text exceeds the 1 MiB cap"; return run; }
 ReplayFile file;
 std::string parseError;
 if (!parseReplay(text, file, parseError)) { run.error = parseError; return run; }
 run.ticks = file.ticks;
 for (const auto& e : file.expects) run.golden.push_back(e.hash);
 const ReplayOutcome outcome = verifyReplay(file);
 if (!outcome.error.empty()) { run.error = outcome.error; return run; }
 if (outcome.checkpoints.size() != file.expects.size()) { run.error = "checkpoint count mismatch"; return run; }
 for (const auto& c : outcome.checkpoints) run.observed.push_back(c.observed);
 run.ok = true;
 return run;
}

// Values never contain ';' or '\n': the error is sanitized, hashes
// are decimal. Format: ok=1;error=;ticks=600;checkpoints=10;
// hashes=1,2,3;golden=1,2,3  (empty hashes/golden lists when the
// run did not complete; error= carries the failure reason).
inline std::string qaReplayResultLine(const QaReplayRun& run) {
 std::string error = run.error;
 for (char& c : error) if (c == ';' || c == '\n' || c == '\r') c = ' ';
 std::string line = std::string("ok=") + (run.ok ? "1" : "0") + ";error=" + error;
 line += ";ticks=" + std::to_string(run.ticks);
 line += ";checkpoints=" + std::to_string(run.observed.size());
 line += ";hashes=";
 for (std::size_t i = 0; i < run.observed.size(); ++i) { if (i) line += ","; line += std::to_string(run.observed[i]); }
 line += ";golden=";
 for (std::size_t i = 0; i < run.golden.size(); ++i) { if (i) line += ","; line += std::to_string(run.golden[i]); }
 return line;
}

// ----------------------------------------------------------------- codec

struct QaCodecOutcome {
 bool ok{false};
 int passed{0};
 int failed{0};
 bool hashMatch{false};
 std::string detail; // "arena:ok;world:ok;..." plus corruption probes; single line
 std::string error; // setup failure (stepped state invalid); empty otherwise
};

// One record round-trip: save the source field, load into the
// destination field, re-save, require byte-identity. Appends one
// "name:status;" entry to detail. Returns false on any failure.
// The save/load callables are generic (function pointers or
// lambdas) so call sites pass the codec functions directly.
template <typename T, typename SaveFn, typename LoadFn>
bool qaCodecOne(const char* name, const T& src, T& dst,
                SaveFn&& save, LoadFn&& load,
                std::string& detail) {
 const std::string first = save(src);
 if (!load(first, dst)) { detail += name; detail += ":load-fail;"; return false; }
 if (save(dst) != first) { detail += name; detail += ":bytes-differ;"; return false; }
 detail += name; detail += ":ok;";
 return true;
}

// Fixed scripted inputs for the stepped codec state: slots 0-3
// connected, small deterministic movement, one fire and one dodge.
// No randomness: the same inputs build the same state every run.
inline std::array<Input, 12> qaCodecStepInput(int tick) {
 std::array<Input, 12> in{};
 for (int slot = 0; slot < 4; ++slot) {
  in[static_cast<std::size_t>(slot)].connected = true;
  in[static_cast<std::size_t>(slot)].x = (tick % 20 < 10) ? 0.5f : -0.5f;
  in[static_cast<std::size_t>(slot)].z = (tick % 30 < 15) ? 0.25f : 0.0f;
  in[static_cast<std::size_t>(slot)].fire = (tick == 10);
  in[static_cast<std::size_t>(slot)].dodge = (tick == 20);
 }
 return in;
}

// Round-trips every record of the P2 hash surface (replayStateHash
// order) from src into dst. Levels load before loadouts (the
// loadouts loader needs the levels). Returns false if any record
// fails; detail carries the per-record table.
inline bool qaCodecRoundTripSession(const Session& src, Session& dst, std::string& detail, int& passed, int& failed) {
 bool all = true;
 const auto one = [&](const char* name, const auto& s, auto& d, const auto& save, const auto& load) {
  if (qaCodecOne(name, s, d, save, load, detail)) ++passed;
  else { ++failed; all = false; }
 };
 one("arena", src.arena, dst.arena, saveArenaState, loadArenaState);
 one("world", src.world, dst.world, saveWorld, loadWorld);
 one("quests", src.quests, dst.quests, saveQuests, loadQuests);
 one("progress", src.progress, dst.progress, saveProgress, loadProgress);
 one("clock", src.clock, dst.clock, saveWorldClock, loadWorldClock);
 one("npcMemory", src.npcMemory, dst.npcMemory, saveNpcMemory, loadNpcMemory);
 one("bossProgress", src.bossProgress, dst.bossProgress, saveBossProgress, loadBossProgress);
 one("domain", src.domain, dst.domain, saveDomainState, loadDomainState);
 one("meal", src.meal, dst.meal, saveMealState, loadMealState);
 one("levels", src.levels, dst.levels, saveLevels, loadLevels);
 // Loadouts load against the destination's (already loaded) levels.
 if (qaCodecOne("loadouts", src.loadouts, dst.loadouts, saveLoadouts,
                [&](const std::string& text, std::array<PlayerLoadout, 12>& out) { return loadLoadouts(text, dst.levels, out); },
                detail)) ++passed;
 else { ++failed; all = false; }
 one("mastery", src.mastery, dst.mastery, saveMastery, loadMastery);
 one("opening", src.opening, dst.opening, saveOpeningState, loadOpeningState);
 one("weather", src.weather, dst.weather, saveWeather, loadWeather);
 one("winter", src.winter, dst.winter, saveWinter, loadWinter);
 one("fortune", src.fortune, dst.fortune, saveFortune, loadFortune);
 one("chats", src.chats, dst.chats, saveChats, loadChats);
 one("cat", src.cat, dst.cat, saveCat, loadCat);
 one("narrative", src.story, dst.story, saveNarrative, loadNarrative);
 one("hospital", src.hospital, dst.hospital, saveHospital, loadHospital);
 one("creditLog", src.creditLog, dst.creditLog, saveCreditLog, loadCreditLog);
 one("campaign", src.campaign, dst.campaign, saveCampaign, loadCampaign);
 one("npcs", src.npcs, dst.npcs, saveNpcRoster, loadNpcRoster);
 one("missRamen", src.missRamen, dst.missRamen, saveMissRamenExterior, loadMissRamenExterior);
 one("missInterior", src.missInterior, dst.missInterior, saveMissRamenInterior, loadMissRamenInterior);
 one("bettysExterior", src.bettysExterior, dst.bettysExterior, saveHurricaneBettysExterior, loadHurricaneBettysExterior);
 one("bettysInterior", src.bettysInterior, dst.bettysInterior, saveHurricaneBettysInterior, loadHurricaneBettysInterior);
 one("totalityWall", src.totalityWall, dst.totalityWall, saveTotalityWall, loadTotalityWall);
 one("worcesterCommon", src.worcesterCommon, dst.worcesterCommon, saveWorcesterCommon, loadWorcesterCommon);
 one("unionStation", src.unionStation, dst.unionStation, saveUnionStation, loadUnionStation);
 one("mechanicsHall", src.mechanicsHall, dst.mechanicsHall, saveMechanicsHall, loadMechanicsHall);
 one("blackstoneCanal", src.blackstoneCanal, dst.blackstoneCanal, saveBlackstoneCanal, loadBlackstoneCanal);
 one("bancroftTower", src.bancroftTower, dst.bancroftTower, saveBancroftTower, loadBancroftTower);
 one("greenHillPark", src.greenHillPark, dst.greenHillPark, saveGreenHillPark, loadGreenHillPark);
 one("antiquarianSociety", src.antiquarianSociety, dst.antiquarianSociety, saveAntiquarianSociety, loadAntiquarianSociety);
 one("easterEggs", src.easterEggs, dst.easterEggs, saveHistoricalEasterEggs, loadHistoricalEasterEggs);
 one("historicalMap", src.historicalMap, dst.historicalMap, saveHistoricalMap, loadHistoricalMap);
 one("southbridgeNpcs", src.southbridgeNpcs, dst.southbridgeNpcs, saveSouthbridgeNpcs, loadSouthbridgeNpcs);
 one("historicalNpcs", src.historicalNpcs, dst.historicalNpcs, saveHistoricalNpcs, loadHistoricalNpcs);
 one("gear", src.gear, dst.gear, saveGear, loadGear);
 one("convergence", src.convergence, dst.convergence, saveConvergence, loadConvergence);
 one("brothWalkers", src.brothWalkers, dst.brothWalkers, saveBrothWalkers, loadBrothWalkers);
 one("stuggle", src.stuggle, dst.stuggle, saveStuggle, loadStuggle);
 one("turtle", src.turtle, dst.turtle, saveTurtleBoy, loadTurtleBoy);
 return all;
}

// Corruption probe for one record: a flipped payload byte, an empty
// input, and garbage input must ALL be rejected. Appends one
// "corrupt-<name>:rejected;" or "corrupt-<name>:accepted;" entry.
template <typename T, typename SaveFn, typename LoadFn>
bool qaCodecCorrupt(const char* name, const T& src,
                    SaveFn&& save, LoadFn&& load,
                    std::string& detail) {
 const std::string text = save(src);
 T scratch{};
 std::string flipped = text;
 if (!flipped.empty()) {
  const std::size_t at = flipped.size() / 2;
  flipped[at] = static_cast<char>(flipped[at] ^ 0x01);
 }
 const bool flippedRejected = !load(flipped, scratch);
 const bool emptyRejected = !load("", scratch);
 const bool garbageRejected = !load("NOT A RECORD", scratch);
 const bool ok = flippedRejected && emptyRejected && garbageRejected;
 detail += "corrupt-";
 detail += name;
 detail += ok ? ":rejected;" : ":accepted;";
 return ok;
}

inline QaCodecOutcome qaCodecRoundTrip() {
 QaCodecOutcome outcome;
 // State 1: default-constructed. State 2: fresh-fight stepped 60
 // ticks on fixed inputs (the arena invariant must hold throughout;
 // a setup failure is an error, not a codec verdict).
 auto fresh = std::make_unique<Session>();
 auto fight = std::make_unique<Session>();
 if (!setupReplayInitial(*fight, kReplayInitialFreshFight, 15)) { outcome.error = "fresh-fight setup failed"; return outcome; }
 for (int t = 0; t < 60; ++t) {
  fight->step(qaCodecStepInput(t), 15);
  if (!validState(fight->arena)) { outcome.error = "stepped state violated the arena invariant"; return outcome; }
 }
 // Loader-strictness probes on values the loaders MUST reject:
 // an unborn campaign (id 0) has no valid record by design, and
 // the replay fixture's skipped-dialogue opening is not a
 // loadable real-save value. Pin both rejections BEFORE the
 // scratch states are completed with valid values below.
 std::string strictProbes;
 bool strictOk = true;
 {
  CampaignSave unborn;
  CampaignSave scratch;
  const bool unbornRejected = !loadCampaign(saveCampaign(unborn), scratch);
  if (!unbornRejected) strictOk = false;
  strictProbes += "campaign-unborn:";
  strictProbes += unbornRejected ? "rejected;" : "accepted;";
  MarketOpening skipped;
  const bool skippedRejected = !loadOpeningState(saveOpeningState(fight->opening), skipped);
  if (!skippedRejected) strictOk = false;
  strictProbes += "opening-skipped:";
  strictProbes += skippedRejected ? "rejected;" : "accepted;";
 }
 // Complete both scratch states with valid values for the two
 // records whose defaults/fixture values have no valid record.
 // Distinct campaign ids prove the id itself round-trips.
 fresh->campaign.campaignId = 1;
 fight->campaign.campaignId = 2;
 fight->opening = MarketOpening::afterOrder();
 const Session* sources[2] = {fresh.get(), fight.get()};
 bool allRecords = true;
 bool allHashes = true;
 for (const Session* src : sources) {
  auto dst = std::make_unique<Session>();
  if (!qaCodecRoundTripSession(*src, *dst, outcome.detail, outcome.passed, outcome.failed)) allRecords = false;
  if (replayStateHash(*src) != replayStateHash(*dst)) allHashes = false;
 }
 outcome.hashMatch = allHashes;
 outcome.detail += strictProbes;
 // Corruption probes on the stepped state (non-default values).
 std::string probes;
 bool probesOk = true;
 if (!qaCodecCorrupt("arena", fight->arena, saveArenaState, loadArenaState, probes)) probesOk = false;
 if (!qaCodecCorrupt("quests", fight->quests, saveQuests, loadQuests, probes)) probesOk = false;
 if (!qaCodecCorrupt("totalityWall", fight->totalityWall, saveTotalityWall, loadTotalityWall, probes)) probesOk = false;
 outcome.detail += probes;
 outcome.ok = allRecords && allHashes && probesOk && strictOk && outcome.error.empty();
 return outcome;
}

// Format: ok=1;passed=86;failed=0;hash_match=1;detail=arena:ok;...
// The detail carries the per-record table plus corruption probes;
// it never contains a newline.
inline std::string qaCodecResultLine(const QaCodecOutcome& outcome) {
 std::string line = std::string("ok=") + (outcome.ok ? "1" : "0");
 line += ";passed=" + std::to_string(outcome.passed);
 line += ";failed=" + std::to_string(outcome.failed);
 line += ";hash_match=" + std::string(outcome.hashMatch ? "1" : "0");
 std::string error = outcome.error;
 for (char& c : error) if (c == ';' || c == '\n' || c == '\r') c = ' ';
 line += ";error=" + error;
 line += ";detail=" + outcome.detail;
 return line;
}
}
