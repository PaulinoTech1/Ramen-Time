#pragma once
// Deterministic gameplay replay (validation system P2).
//
// A replay is a versioned, machine-readable record of one sim run: the
// named initial state, the boss LCG seed in effect, the presence mask,
// the dense per-tick input sequence, and the expected authoritative
// state hashes at checkpoint ticks. The driver rebuilds the initial
// state, feeds the recorded inputs through Session::step, and compares
// observed hashes against expected hashes. Same replay on the same
// build MUST produce identical hashes; any behavior change that moves
// authoritative state MUST move a hash.
//
// The framework is ADDITIVE: it reads state through the existing save
// writers and drives the sim through the existing step boundary. It
// changes no gameplay behavior, adds no serialized field, bumps no
// record version, and re-seeds nothing. Solo play is bit-identical
// with or without this header (pinned by tests/replay_tests.cpp).
//
// HASH SURFACE (v1): the replay state hash is FNV-1a over the
// length-framed canonical payloads of the existing save writers for
// every durable record the sim mutates: arena, world, quests,
// progress, clock, NPC memory, boss progress, domain, meal, levels,
// loadouts, mastery, opening, weather, winter, fortune, chats, cat,
// narrative, hospital, credit log, campaign, NPC roster, and every
// landmark/interior record, plus the regional-fight projection when a
// regional fight is active (encounter identity, boss health, defeat
// flag, boss position/state, and the regional arena payload). The
// writers are used read-only; no record format changes.
//
// EXCLUDED BY DESIGN (documented, pinned by tests where noted):
// - Cinematic/QTE transient state, INCLUDING the cinematicDef POINTER
//   (address-dependent; hashing it would break determinism).
// - Camera, viewAspect, reducedMotion: presentation, not gameplay.
// - Map overlay, builder/cooking/challenge/customer modal transient
//   state, tutorial, voice queue: transient UI; their OUTCOMES land in
//   durable records and hash there.
// - ProfileStore, slot bindings, host slot, legacy-write latch:
//   lobby/Java-side state, never mutated by Session::step.
// - Last-seen observation counters: derived mirrors of arena counters.
// - Regional-encounter boss INTERNALS (seed, attack timers): only the
//   accessors above are hashed. A change confined to boss internals
//   moves the hash when it changes an observable outcome (player
//   state, boss health/position), which is the correct sensitivity
//   boundary for v1. A dedicated per-boss projection is future work.
// - Profiler/wall-clock/thermal state: never gameplay inputs. The
//   driver always steps with profiler=nullptr.
// - R3 lock-on / L2 aim transient state (lockedOn, lock timers,
//   cooldown, aiming): never serialized, never hashed. Their EFFECTS
//   (facing, movement, egg trajectories) land in durable records and
//   hash there; the v2 input fields (lockToggle, aimHold) are what
//   make re-simulation reproduce them.
// - StoryQuestRuntime / FestivalModal runtime state: no saver exists;
//   their outcomes persist via RTQUEST marks/choices and are hashed
//   there.
//
// DETERMINISM SCOPE: hashes are comparable across revisions built with
// the SAME toolchain. Cross-toolchain float-text equality is NOT
// assumed: the checked-in golden replay is verified on every gate that
// runs the suite (MSVC + g++), and a toolchain divergence fails the
// suite loudly instead of being papered over.
//
// FORMAT (RAMENREPLAY v2, LF lines, single-space tokens, classic
// locale, max_digits10 floats; the writer emits canonical form and the
// parser accepts only this shape):
//   RAMENREPLAY 2
//   initial fresh-fight
//   seed 1380202309
//   presence 15
//   ticks 600
//   tick 0 <12 slots x 14 fields: x z aimX aimZ fire connected dodge charge cancel interact collect guard lockToggle aimHold>
//   ... one tick line per tick, tick numbers 0..ticks-1 in order ...
//   expect 60 1234567890
//   ... expect lines, ticks strictly increasing in [1, ticks], the
//   last one MUST equal ticks (the final state is always pinned) ...
// An expect tick T is the hash AFTER T steps (after tick lines 0..T-1).
// Inputs are DENSE: every tick carries all 12 slots, because release
// ticks are behaviorally significant (requireRelease semantics).
// Non-present slots carry default (all-zero) inputs.
//
// V1 READ SUPPORT: RAMENREPLAY 1 files (12 fields per slot, no
// lockToggle/aimHold) still parse and verify: the two v2 inputs read
// as false, so a v1 replay re-simulates exactly as it did before v2
// existed. A parsed v1 file re-serializes as v1, byte-identically; a
// parsed v2 file re-serializes as v2. The writer always emits the
// current version for new captures. Versions outside 1..2 are
// rejected.
//
// The seed line records the boss LCG seed read from the constructed
// initial state; the driver VERIFIES it before stepping and refuses to
// run on a mismatch. Replays build on the existing fixed per-boss LCG
// seeds (GoldenChicken 0x52414D45, Kettle Warden 0x4b455454, ...);
// nothing here re-seeds or injects randomness.
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <locale>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>
#include "checkpoint.h"
#include "session.h"
namespace ramen {
inline constexpr int kReplayFormatVersion{2};
inline constexpr int kReplayMinSupportedVersion{1}; // v1 files still load and verify; their lock/aim inputs read as false
inline constexpr const char* kReplayMagic{"RAMENREPLAY"};
inline constexpr const char* kReplayInitialFresh{"fresh"};
inline constexpr const char* kReplayInitialFreshFight{"fresh-fight"};
inline constexpr int kReplayMaxTicks{1000000};

// Incremental FNV-1a, identical parameters to mealHash/stateHash
// (offset basis 2166136261, prime 16777619). Equivalence with mealHash
// is pinned by tests/replay_tests.cpp on fixed vectors.
struct ReplayHasher {
 std::uint32_t state{2166136261u};
 void add(std::string_view text) { for (const unsigned char c : text) { state ^= static_cast<std::uint32_t>(c); state *= 16777619u; } }
 // Length-prefixed framing: record boundaries are unambiguous even if
 // a payload ever contains the separator bytes.
 void addRecord(std::string_view record) { add(std::to_string(record.size())); add(":"); add(record); }
 std::uint32_t finish() const { return state; }
};
inline std::uint32_t replayFNV(std::string_view text) { ReplayHasher h; h.add(text); return h.finish(); }

// Regional-fight projection: the encounter identity and the boss
// observables, in canonical text. Boss INTERNALS are excluded (see the
// header note); the regional arena payload is hashed separately.
inline std::string replayRegionalProjection(const RegionalFight& r) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s << std::setprecision(std::numeric_limits<float>::max_digits10);
 s << "R " << static_cast<int>(r.id()) << ' ' << r.bossHealth() << ' ' << (r.defeated() ? 1 : 0) << ' ' << r.bossX() << ' ' << r.bossZ() << ' ' << r.bossState();
 return s.str();
}

// The authoritative-state hash for one Arena: the FNV-1a of the
// canonical RTARENA payload (players, eggs, boss incl. seed, ticks).
// Reuses the checkpoint writer read-only; no format change.
inline std::uint32_t replayArenaHash(const Arena& a) { return replayFNV(saveArenaState(a)); }

// The authoritative-state hash for a whole Session: FNV-1a over the
// length-framed canonical payloads of every durable record in the v1
// surface (see the header note), in FIXED order. Pure: reads state
// only, through the existing const& save writers.
inline std::uint32_t replayStateHash(const Session& s) {
 ReplayHasher h;
 h.addRecord(saveArenaState(s.arena));
 h.addRecord(saveWorld(s.world));
 h.addRecord(saveQuests(s.quests));
 h.addRecord(saveProgress(s.progress));
 h.addRecord(saveWorldClock(s.clock));
 h.addRecord(saveNpcMemory(s.npcMemory));
 h.addRecord(saveBossProgress(s.bossProgress));
 h.addRecord(saveDomainState(s.domain));
 h.addRecord(saveMealState(s.meal));
 h.addRecord(saveLevels(s.levels));
 h.addRecord(saveLoadouts(s.loadouts));
 h.addRecord(saveMastery(s.mastery));
 h.addRecord(saveOpeningState(s.opening));
 h.addRecord(saveWeather(s.weather));
 h.addRecord(saveWinter(s.winter));
 h.addRecord(saveFortune(s.fortune));
 h.addRecord(saveChats(s.chats));
 h.addRecord(saveCat(s.cat));
 h.addRecord(saveNarrative(s.story));
 h.addRecord(saveHospital(s.hospital));
 h.addRecord(saveCreditLog(s.creditLog));
 h.addRecord(saveCampaign(s.campaign));
 h.addRecord(saveNpcRoster(s.npcs));
 h.addRecord(saveMissRamenExterior(s.missRamen));
 h.addRecord(saveMissRamenInterior(s.missInterior));
 h.addRecord(saveHurricaneBettysExterior(s.bettysExterior));
 h.addRecord(saveHurricaneBettysInterior(s.bettysInterior));
 h.addRecord(saveTotalityWall(s.totalityWall));
 h.addRecord(saveWorcesterCommon(s.worcesterCommon));
 h.addRecord(saveUnionStation(s.unionStation));
 h.addRecord(saveMechanicsHall(s.mechanicsHall));
 h.addRecord(saveBlackstoneCanal(s.blackstoneCanal));
 h.addRecord(saveBancroftTower(s.bancroftTower));
 h.addRecord(saveGreenHillPark(s.greenHillPark));
 h.addRecord(saveAntiquarianSociety(s.antiquarianSociety));
 h.addRecord(saveHistoricalEasterEggs(s.easterEggs));
 h.addRecord(saveHistoricalMap(s.historicalMap));
 h.addRecord(saveSouthbridgeNpcs(s.southbridgeNpcs));
 h.addRecord(saveHistoricalNpcs(s.historicalNpcs));
 h.addRecord(saveGear(s.gear));
 h.addRecord(saveConvergence(s.convergence));
 h.addRecord(saveBrothWalkers(s.brothWalkers));
 h.addRecord(saveStuggle(s.stuggle));
 h.addRecord(saveTurtleBoy(s.turtle));
 if (s.regional.has_value()) {
  h.addRecord(replayRegionalProjection(*s.regional));
  h.addRecord(saveArenaState(s.regional->arena()));
 } else {
  h.addRecord("NO-REGIONAL");
 }
 return h.finish();
}

struct ReplayExpectation { int tick{0}; std::uint32_t hash{0}; };
struct ReplayFile {
 int version{kReplayFormatVersion};
 std::string initial{kReplayInitialFreshFight};
 std::uint32_t seed{0};
 unsigned presence{0};
 int ticks{0};
 std::vector<std::array<Input,12>> inputs;
 std::vector<ReplayExpectation> expects;
};

inline std::string replayFormatFloat(float v) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s << std::setprecision(std::numeric_limits<float>::max_digits10) << v;
 return s.str();
}
inline bool replayParseFloat(const std::string& token, float& out) {
 if (token.empty()) return false;
 const char* begin = token.c_str();
 char* end = nullptr;
 const float v = std::strtof(begin, &end);
 if (end == begin || *end != '\0' || !std::isfinite(v)) return false;
 out = v;
 return true;
}
inline bool replayParseBool(const std::string& token, bool& out) {
 if (token == "0") { out = false; return true; }
 if (token == "1") { out = true; return true; }
 return false;
}
inline bool replayParseUint(const std::string& token, unsigned long long& out) {
 if (token.empty()) return false;
 const char* begin = token.c_str();
 char* end = nullptr;
 const unsigned long long v = std::strtoull(begin, &end, 10);
 if (end == begin || *end != '\0') return false;
 out = v;
 return true;
}

// Canonical serialization: byte-identical round-trips are a test
// invariant (serialize(parse(serialize(f))) == serialize(f)).
inline std::string serializeReplay(const ReplayFile& f) {
 std::ostringstream s; s.imbue(std::locale::classic());
 s << kReplayMagic << ' ' << f.version << '\n';
 s << "initial " << f.initial << '\n';
 s << "seed " << f.seed << '\n';
 s << "presence " << f.presence << '\n';
 s << "ticks " << f.ticks << '\n';
 for (int t = 0; t < f.ticks; ++t) {
  s << "tick " << t;
  const auto& in = f.inputs[static_cast<std::size_t>(t)];
  for (int slot = 0; slot < 12; ++slot) {
   const auto& i = in[static_cast<std::size_t>(slot)];
   s << ' ' << replayFormatFloat(i.x) << ' ' << replayFormatFloat(i.z) << ' ' << replayFormatFloat(i.aimX) << ' ' << replayFormatFloat(i.aimZ)
     << ' ' << (i.fire ? 1 : 0) << ' ' << (i.connected ? 1 : 0) << ' ' << (i.dodge ? 1 : 0) << ' ' << (i.charge ? 1 : 0)
     << ' ' << (i.cancel ? 1 : 0) << ' ' << (i.interact ? 1 : 0) << ' ' << (i.collect ? 1 : 0) << ' ' << (i.guard ? 1 : 0);
   if (f.version >= 2) s << ' ' << (i.lockToggle ? 1 : 0) << ' ' << (i.aimHold ? 1 : 0); // v2 only: v1 files keep 12 fields per slot
  }
  s << '\n';
 }
 for (const auto& e : f.expects) s << "expect " << e.tick << ' ' << e.hash << '\n';
 return s.str();
}

// Strict parser: fixed line order, exact tick counts, exact token
// counts, finite floats, 0/1 bools, increasing expect ticks in range,
// final expect tick == ticks. Any violation fails with the line
// number and reason; nothing is defaulted or skipped.
inline bool parseReplay(const std::string& text, ReplayFile& out, std::string& error) {
 std::vector<std::string> lines;
 {
  std::istringstream in(text); in.imbue(std::locale::classic());
  std::string line;
  while (std::getline(in, line)) {
   if (!line.empty() && line.back() == '\r') line.pop_back(); // tolerate CRLF files; the writer emits LF
   lines.push_back(line);
  }
 }
 const auto fail = [&error](int lineNo, const std::string& why) { error = "replay line " + std::to_string(lineNo) + ": " + why; return false; };
 if (lines.size() < 5) return fail(1, "file too short for a replay header");
 int fileVersion = 0;
 {
  std::istringstream ls(lines[0]); ls.imbue(std::locale::classic()); ls.imbue(std::locale::classic()); std::string magic, token; unsigned long long v = 0;
  if (!(ls >> magic >> token) || magic != kReplayMagic || !replayParseUint(token, v) || v < static_cast<unsigned long long>(kReplayMinSupportedVersion) || v > static_cast<unsigned long long>(kReplayFormatVersion) || (ls >> magic))
   return fail(1, "bad magic/version (want '" + std::string(kReplayMagic) + " " + std::to_string(kReplayMinSupportedVersion) + "' or '" + std::string(kReplayMagic) + " " + std::to_string(kReplayFormatVersion) + "')");
  fileVersion = static_cast<int>(v);
 }
 ReplayFile f;
 f.version = fileVersion;
 {
  std::istringstream ls(lines[1]); ls.imbue(std::locale::classic()); std::string key, name;
  if (!(ls >> key >> name) || key != "initial" || name.empty() || (ls >> key)) return fail(2, "bad initial line");
  f.initial = name;
 }
 {
  std::istringstream ls(lines[2]); ls.imbue(std::locale::classic()); std::string key, token; unsigned long long v = 0;
  if (!(ls >> key >> token) || key != "seed" || !replayParseUint(token, v) || v > 4294967295ull || (ls >> key)) return fail(3, "bad seed line");
  f.seed = static_cast<std::uint32_t>(v);
 }
 {
  std::istringstream ls(lines[3]); ls.imbue(std::locale::classic()); std::string key, token; unsigned long long v = 0;
  if (!(ls >> key >> token) || key != "presence" || !replayParseUint(token, v) || v > 4095ull || (ls >> key)) return fail(4, "bad presence line");
  f.presence = static_cast<unsigned>(v);
 }
 {
  std::istringstream ls(lines[4]); ls.imbue(std::locale::classic()); std::string key, token; unsigned long long v = 0;
  if (!(ls >> key >> token) || key != "ticks" || !replayParseUint(token, v) || v < 1 || v > static_cast<unsigned long long>(kReplayMaxTicks) || (ls >> key)) return fail(5, "bad ticks line");
  f.ticks = static_cast<int>(v);
 }
 if (lines.size() < static_cast<std::size_t>(5 + f.ticks + 1)) return fail(5 + f.ticks, "missing tick or expect lines");
 f.inputs.reserve(static_cast<std::size_t>(f.ticks));
 for (int t = 0; t < f.ticks; ++t) {
  const int lineNo = 6 + t;
  std::istringstream ls(lines[static_cast<std::size_t>(lineNo - 1)]); ls.imbue(std::locale::classic());
  std::string key, token;
  if (!(ls >> key) || key != "tick") return fail(lineNo, "want a tick line");
  unsigned long long tickNo = 0;
  if (!(ls >> token) || !replayParseUint(token, tickNo) || tickNo != static_cast<unsigned long long>(t)) return fail(lineNo, "tick lines must be numbered 0..ticks-1 in order");
  std::array<Input,12> in{};
  for (int slot = 0; slot < 12; ++slot) {
   auto& i = in[static_cast<std::size_t>(slot)];
   float* floats[4] = {&i.x, &i.z, &i.aimX, &i.aimZ};
   for (float* dst : floats) { if (!(ls >> token) || !replayParseFloat(token, *dst)) return fail(lineNo, "bad input float"); }
   bool* bools[8] = {&i.fire, &i.connected, &i.dodge, &i.charge, &i.cancel, &i.interact, &i.collect, &i.guard};
   for (bool* dst : bools) { if (!(ls >> token) || !replayParseBool(token, *dst)) return fail(lineNo, "bad input bool (want 0/1)"); }
   if (f.version >= 2) { // v2 appends lockToggle + aimHold; v1 files leave both false (Input{} default)
    bool* v2bools[2] = {&i.lockToggle, &i.aimHold};
    for (bool* dst : v2bools) { if (!(ls >> token) || !replayParseBool(token, *dst)) return fail(lineNo, "bad input bool (want 0/1)"); }
   }
  }
  if (ls >> token) return fail(lineNo, "extra tokens on a tick line");
  f.inputs.push_back(in);
 }
 int prevExpect = 0;
 for (std::size_t li = static_cast<std::size_t>(5 + f.ticks); li < lines.size(); ++li) {
  const int lineNo = static_cast<int>(li) + 1;
  std::istringstream ls(lines[li]); ls.imbue(std::locale::classic());
  std::string key, tickTok, hashTok; unsigned long long tickV = 0, hashV = 0;
  if (!(ls >> key >> tickTok >> hashTok) || key != "expect" || !replayParseUint(tickTok, tickV) || !replayParseUint(hashTok, hashV) || hashV > 4294967295ull || (ls >> key))
   return fail(lineNo, "bad expect line");
  if (tickV < 1 || tickV > static_cast<unsigned long long>(f.ticks) || tickV <= static_cast<unsigned long long>(prevExpect)) return fail(lineNo, "expect ticks must increase within [1, ticks]");
  prevExpect = static_cast<int>(tickV);
  f.expects.push_back(ReplayExpectation{static_cast<int>(tickV), static_cast<std::uint32_t>(hashV)});
 }
 if (f.expects.empty() || f.expects.back().tick != f.ticks) return fail(static_cast<int>(lines.size()), "the final expect tick must equal ticks");
 out = std::move(f);
 return true;
}

// Named initial states. "fresh" is a default-constructed Session.
// "fresh-fight" mirrors the opening-fight test setup exactly (opening
// stage, run begun, opening arena, builds applied, presence set,
// hunger applied): the same construction every opening-fight suite
// uses, so replays start from the identical state the tests pin.
inline bool setupReplayInitial(Session& s, const std::string& initial, unsigned presence) {
 if (initial == kReplayInitialFresh) return true;
 if (initial == kReplayInitialFreshFight) {
  s.opening.stage = OpeningStage::Fight;
  s.progress.beginRun(RunKind::Opening);
  s.arena = makeOpeningFight();
  s.applyBuilds();
  s.arena.setPresence(presence);
  s.meal.beginFight();
  return true;
 }
 return false;
}

// Input recorder: accumulates dense per-tick inputs plus checkpoint
// hashes and serializes the canonical replay text. The recorder never
// steps the sim and never invents inputs: callers record exactly the
// inputs they fed (scripted scenarios) or observed (future live
// capture), and checkpoint exactly the hashes they measured.
struct ReplayRecorder {
 std::string initial{kReplayInitialFreshFight};
 unsigned presence{0};
 std::uint32_t seed{0};
 std::vector<std::array<Input,12>> inputs;
 std::vector<ReplayExpectation> expects;
 void begin(const std::string& initialName, unsigned presenceMask, std::uint32_t seedValue) {
  initial = initialName; presence = presenceMask; seed = seedValue;
  inputs.clear(); expects.clear();
 }
 void record(const std::array<Input,12>& in) { inputs.push_back(in); }
 void checkpoint(int tick, std::uint32_t hash) { expects.push_back(ReplayExpectation{tick, hash}); }
 ReplayFile file() const {
  ReplayFile f; f.initial = initial; f.seed = seed; f.presence = presence;
  f.ticks = static_cast<int>(inputs.size()); f.inputs = inputs; f.expects = expects;
  return f;
 }
 std::string finish() const { return serializeReplay(file()); }
};

struct ReplayCheckpointResult { int tick{0}; std::uint32_t expected{0}; std::uint32_t observed{0}; bool match{false}; };
struct ReplayOutcome {
 bool ok{false};
 std::string error; // setup/seed/invariant failure; empty when the run completed
 std::vector<ReplayCheckpointResult> checkpoints;
 int firstDivergentTick{-1}; // -1 when every checkpoint matched
};

// Runs a parsed replay headlessly: rebuilds the initial state,
// verifies the recorded seed against the live initial state (a
// mismatch refuses the run: replays never run against a re-seeded
// build), feeds the recorded inputs through Session::step with no
// profiler, checks the arena invariant after every step, and compares
// observed hashes at every expect tick. The Session is heap-allocated
// (16 KB; the C9-2 stack rule).
inline ReplayOutcome verifyReplay(const ReplayFile& file) {
 ReplayOutcome outcome;
 if (file.version < kReplayMinSupportedVersion || file.version > kReplayFormatVersion) { outcome.error = "unsupported replay version"; return outcome; }
 if (file.ticks < 1 || static_cast<int>(file.inputs.size()) != file.ticks) { outcome.error = "input count does not match ticks"; return outcome; }
 if (file.expects.empty() || file.expects.back().tick != file.ticks) { outcome.error = "expect list must end at ticks"; return outcome; }
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 if (!setupReplayInitial(s, file.initial, file.presence)) { outcome.error = "unknown initial state: " + file.initial; return outcome; }
 if (s.arena.boss.seed != file.seed) {
  outcome.error = "seed mismatch: replay records " + std::to_string(file.seed) + " but the initial state seeds " + std::to_string(s.arena.boss.seed);
  return outcome;
 }
 std::size_t expectIdx = 0;
 for (int t = 0; t < file.ticks; ++t) {
  s.step(file.inputs[static_cast<std::size_t>(t)], file.presence);
  if (!validState(s.arena)) { outcome.error = "arena invariant violated after tick " + std::to_string(t); return outcome; }
  const int done = t + 1;
  while (expectIdx < file.expects.size() && file.expects[expectIdx].tick == done) {
   const std::uint32_t observed = replayStateHash(s);
   const bool match = observed == file.expects[expectIdx].hash;
   outcome.checkpoints.push_back(ReplayCheckpointResult{done, file.expects[expectIdx].hash, observed, match});
   if (!match && outcome.firstDivergentTick < 0) outcome.firstDivergentTick = done;
   ++expectIdx;
  }
 }
 outcome.ok = outcome.error.empty() && outcome.firstDivergentTick < 0 && outcome.checkpoints.size() == file.expects.size();
 return outcome;
}

// Capture mode: runs the given scripted inputs through a fresh
// initial state, records every input, hashes every hashEvery ticks
// plus the final tick, and returns the complete replay text. The seed
// line is READ from the constructed initial state, never injected:
// capture cannot re-seed. hashEvery<=0 means "final tick only".
inline std::string captureReplayText(const std::string& initial, unsigned presence, const std::vector<std::array<Input,12>>& inputs, int hashEvery) {
 auto heap = std::make_unique<Session>();
 Session& s = *heap;
 if (!setupReplayInitial(s, initial, presence)) return "";
 ReplayRecorder rec;
 rec.begin(initial, presence, s.arena.boss.seed);
 const int ticks = static_cast<int>(inputs.size());
 for (int t = 0; t < ticks; ++t) {
  rec.record(inputs[static_cast<std::size_t>(t)]);
  s.step(inputs[static_cast<std::size_t>(t)], presence);
  const int done = t + 1;
  if (done == ticks || (hashEvery > 0 && done % hashEvery == 0)) rec.checkpoint(done, replayStateHash(s));
 }
 return rec.finish();
}

// Machine-readable replay log for the gate-report generator (see
// docs/validation/gate-report-schema.md, report_version 2). One
// header line, one line per checkpoint, one result line, in order.
// A run that errored before stepping emits the header (0
// checkpoints) plus a FAIL result line: the failure is evidence, not
// an absent section.
inline std::string formatReplayLog(const std::string& name, int ticks, const ReplayOutcome& outcome) {
 int passed = 0;
 for (const auto& c : outcome.checkpoints) if (c.match) ++passed;
 const int failed = static_cast<int>(outcome.checkpoints.size()) - passed;
 std::ostringstream s; s.imbue(std::locale::classic());
 s << "REPLAY name=" << name << " ticks=" << ticks << " checkpoints=" << outcome.checkpoints.size() << " passed=" << passed << " failed=" << failed << '\n';
 for (const auto& c : outcome.checkpoints)
  s << "REPLAY_CHECKPOINT tick=" << c.tick << " expected=" << c.expected << " observed=" << c.observed << " result=" << (c.match ? "PASS" : "FAIL") << '\n';
 s << "REPLAY_RESULT result=" << (outcome.ok ? "PASS" : "FAIL") << " reason=";
 if (outcome.ok) s << "ok";
 else if (!outcome.error.empty()) s << outcome.error;
 else s << "diverged at tick " << outcome.firstDivergentTick;
 s << '\n';
 return s.str();
}
}
