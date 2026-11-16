// Deterministic gameplay replay (validation system P2). Pins the
// replay format, the state-hash surface, the recorder/driver, and one
// worked end-to-end replay (tests/replays/opening_fight_600.replay).
// The framework is additive: the driver feeds Session::step and reads
// state through the existing save writers, so solo play is
// bit-identical with or without it (pinned below: driver-run vs
// manual-run final hashes are equal).
//
// Regenerating the golden replay (only after a Boss-approved behavior
// change, never to paper over a divergence):
//   replay_tests --capture tests/replays/opening_fight_600.replay
// Capture mode writes the file, re-parses it, verifies it, and exits
// nonzero unless the fresh capture verifies clean.
//
// Format versions: v2 (current) records lockToggle + aimHold per slot
// (14 fields); v1 files (12 fields) still parse and verify, with the
// two v2 inputs reading as false. The v1 fixture
// tests/replays/opening_fight_600_v1.replay pins v1 reads; the
// checked-in golden is v2. Regenerating the golden emits v2.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include "gameplay/replay.h"
static int checks{};
static void require(bool ok, const char* what) { ++checks; if (!ok) { std::cout << "FAIL: " << what << "\n"; std::exit(1); } }
using namespace ramen;
using Inputs = std::array<Input,12>;
// Session is 16680 bytes; heap-allocate every test Session (C9-2).
static std::unique_ptr<Session> freshFight(unsigned presence = 15) {
 auto heap = std::make_unique<Session>();
 require(setupReplayInitial(*heap, kReplayInitialFreshFight, presence), "fresh-fight setup succeeds");
 return heap;
}
static std::string readFile(const std::string& path, bool& okOut) {
 std::ifstream in(path, std::ios::binary);
 if (!in) { okOut = false; return ""; }
 std::ostringstream ss; ss << in.rdbuf();
 okOut = true;
 return ss.str();
}
// The worked-replay scenario: the profile_bench cooperative() LCG
// program (seed 17, slots 0-3, presence 15), 600 ticks. Same draws,
// same churn (movement, aim, fire, dodge, charge, interact, collect,
// disconnects), so the replay exercises the arena the way the bench
// workload does. Slots 4-11 carry default (disconnected) inputs.
static constexpr int kWorkedTicks{600};
static constexpr unsigned kWorkedPresence{15};
static constexpr int kWorkedHashEvery{60};
static std::vector<Inputs> openingFightInputs(int ticks) {
 std::vector<Inputs> out;
 out.reserve(static_cast<std::size_t>(ticks));
 std::uint32_t seed = 17;
 for (int t = 0; t < ticks; ++t) {
  Inputs in{};
  for (int slot = 0; slot < 4; ++slot) {
   auto& i = in[static_cast<std::size_t>(slot)];
   seed = seed * 1664525u + 1013904223u;
   i = Inputs::value_type{};
   i.connected = seed % 19 != 0;
   i.x = static_cast<float>(static_cast<int>((seed >> 8) % 3) - 1);
   i.z = static_cast<float>(static_cast<int>((seed >> 12) % 3) - 1);
   i.aimX = static_cast<float>(static_cast<int>((seed >> 16) % 3) - 1);
   i.aimZ = static_cast<float>(static_cast<int>((seed >> 20) % 3) - 1);
   i.fire = seed % 5 == 0;
   i.dodge = seed % 31 == 0;
   i.charge = seed % 7 < 3;
   i.interact = seed % 3 == 0;
   i.collect = seed % 11 == 0;
  }
  out.push_back(in);
 }
 return out;
}
static std::string captureWorked() {
 return captureReplayText(kReplayInitialFreshFight, kWorkedPresence, openingFightInputs(kWorkedTicks), kWorkedHashEvery);
}
// Sensitivity: mutating one field of a hashed record MUST move the
// hash. Exclusion: mutating an excluded field MUST NOT move it.
template<class F> static void sensitivity(const char* name, F&& mutate) {
 auto s = freshFight();
 const std::uint32_t before = replayStateHash(*s);
 mutate(*s);
 require(replayStateHash(*s) != before, name);
}
template<class F> static void exclusion(const char* name, F&& mutate) {
 auto s = freshFight();
 const std::uint32_t before = replayStateHash(*s);
 mutate(*s);
 require(replayStateHash(*s) == before, name);
}
static void formatTests() {
 // Round-trip: serialize -> parse -> serialize is byte-identical, and
 // parsed fields (incl. tricky floats, bit-exact) survive.
 ReplayFile f;
 f.initial = kReplayInitialFreshFight; f.seed = 0x52414D45u; f.presence = 15; f.ticks = 3;
 Inputs a{}; a[0].x = 0.1f; a[0].z = -1.0f; a[0].aimX = 1e-7f; a[0].aimZ = 123456.75f; a[0].connected = true; a[0].fire = true; a[0].lockToggle = true;
 Inputs b{}; b[3].x = -0.0f; b[3].connected = true; b[3].guard = true; b[3].aimHold = true;
 Inputs c{}; c[0].connected = true; c[0].charge = true; c[0].x = 3.4028235e38f;
 f.inputs = {a, b, c};
 f.expects = {{2, 111u}, {3, 222u}};
 const std::string text = serializeReplay(f);
 ReplayFile parsed; std::string error;
 require(parseReplay(text, parsed, error), "canonical replay text parses");
 require(serializeReplay(parsed) == text, "serialize(parse(serialize(f))) is byte-identical");
 require(parsed.initial == f.initial && parsed.seed == f.seed && parsed.presence == f.presence && parsed.ticks == 3, "parsed header fields match");
 require(parsed.inputs[0][0].x == 0.1f && parsed.inputs[0][0].aimX == 1e-7f && parsed.inputs[0][0].aimZ == 123456.75f, "floats round-trip exactly");
 require(std::memcmp(&parsed.inputs[1][3].x, &b[3].x, sizeof(float)) == 0, "negative zero round-trips bit-exactly");
 require(parsed.inputs[2][0].x == 3.4028235e38f, "largest finite float round-trips");
 require(parsed.expects.size() == 2 && parsed.expects[1].tick == 3 && parsed.expects[1].hash == 222u, "parsed expects match");
 require(text.rfind("RAMENREPLAY 2\n", 0) == 0, "the writer emits the current version (v2)");
 require(parsed.version == kReplayFormatVersion && parsed.version == 2, "parsed version is the current version (2)");
 require(parsed.inputs[0][0].lockToggle && parsed.inputs[1][3].aimHold, "v2 lock/aim inputs round-trip");
 // CRLF tolerance: the same text with CRLF endings parses identically.
 std::string crlf;
 for (char ch : text) { if (ch == '\n') crlf += "\r\n"; else crlf += ch; }
 ReplayFile parsedCrlf;
 require(parseReplay(crlf, parsedCrlf, error), "CRLF replay text parses");
 require(serializeReplay(parsedCrlf) == text, "CRLF input canonicalizes to LF on serialize");
 // Rejections: every malformed shape fails with a line number.
 const auto rejects = [&text](const std::string& bad, const char* what) {
  ReplayFile out; std::string err;
  require(!parseReplay(bad, out, err) && !err.empty(), what);
 };
 rejects("", "empty file rejected");
 rejects("RAMENREPLAY 3\ninitial fresh-fight\nseed 1\npresence 1\nticks 1\n", "version 3 rejected");
 rejects("RAMENREPLAY 0\ninitial fresh-fight\nseed 1\npresence 1\nticks 1\n", "version 0 rejected");
 rejects("RAMENREPLAY 1\ninitial fresh-fight\nseed 4294967296\npresence 1\nticks 1\n", "seed over uint32 rejected");
 rejects("RAMENREPLAY 1\ninitial fresh-fight\nseed 1\npresence 4096\nticks 1\n", "presence over 4095 rejected");
 rejects("RAMENREPLAY 1\ninitial fresh-fight\nseed 1\npresence 1\nticks 0\n", "ticks 0 rejected");
 {
  // One tick line short.
  std::string bad = serializeReplay(f);
  const auto pos = bad.find("tick 2 ");
  bad.erase(pos, bad.find('\n', pos) - pos + 1);
  rejects(bad, "missing tick line rejected");
 }
 {
  // Misnumbered tick.
  std::string bad = serializeReplay(f);
  const auto pos = bad.find("tick 1 ");
  bad[pos + 5] = '7';
  rejects(bad, "misnumbered tick rejected");
 }
 {
  // Non-finite float.
  std::string bad = serializeReplay(f);
  const auto pos = bad.find("0.100000001");
  require(pos != std::string::npos, "round-trip float token found for the nan test");
  bad.replace(pos, 11, "nan");
  rejects(bad, "nan input rejected");
 }
 {
  // Bad bool token: the first " 1 " after "tick 0 " is slot 0's fire
  // bool (the float tokens before it contain no " 1 " substring).
  std::string bad = serializeReplay(f);
  const auto pos = bad.find(" 1 ", bad.find("tick 0 "));
  require(pos != std::string::npos, "bool token found for the bad-bool test");
  bad[pos + 1] = '2';
  rejects(bad, "bool token 2 rejected");
 }
 {
  // Expect tick out of range / not increasing / final != ticks.
  ReplayFile g = f; g.expects = {{4, 1u}};
  rejects(serializeReplay(g), "expect tick beyond ticks rejected");
  g.expects = {{2, 1u}, {2, 2u}, {3, 3u}};
  rejects(serializeReplay(g), "non-increasing expect ticks rejected");
  g.expects = {{2, 1u}};
  rejects(serializeReplay(g), "final expect tick != ticks rejected");
  g.expects = {};
  rejects(serializeReplay(g), "empty expect list rejected");
 }
 {
  // Trailing garbage.
  rejects(text + "garbage\n", "trailing garbage rejected");
 }
 {
  // v1: 12 fields per slot, no lock/aim inputs. A v1 file parses,
  // reads both v2 inputs as false, and re-serializes as v1,
  // byte-identically (per-version round-trip).
  ReplayFile v1 = f; v1.version = 1;
  const std::string v1text = serializeReplay(v1);
  require(v1text.rfind("RAMENREPLAY 1\n", 0) == 0, "a version-1 file serializes with the v1 magic");
  ReplayFile parsedV1;
  require(parseReplay(v1text, parsedV1, error), "v1 replay text parses");
  require(parsedV1.version == 1, "parsed v1 version is 1");
  require(serializeReplay(parsedV1) == v1text, "v1 serialize(parse(serialize(f))) is byte-identical");
  bool anyLock = false;
  for (const auto& tick : parsedV1.inputs) for (const auto& slot : tick) anyLock = anyLock || slot.lockToggle || slot.aimHold;
  require(!anyLock, "v1 inputs read lockToggle/aimHold as false");
  // Version/field-count mismatches are rejected, not misparsed.
  std::string v2header = v1text;
  v2header.replace(0, 13, "RAMENREPLAY 2"); // same 12-field tick lines, v2 magic
  rejects(v2header, "v2 magic with 12-field tick lines rejected");
  std::string v1extra = v1text;
  const auto tickPos = v1extra.find("tick 0 ");
  const auto eol = v1extra.find('\n', tickPos);
  v1extra.insert(eol, " 0 0"); // 14-field tick line, v1 magic
  rejects(v1extra, "v1 magic with 14-field tick lines rejected");
 }
}
static void hasherTests() {
 // FNV equivalence with mealHash, one-shot and incremental.
 require(replayFNV("") == mealHash(""), "empty FNV matches mealHash");
 require(replayFNV("RTARENA 6 123\n1 2 3 ") == mealHash("RTARENA 6 123\n1 2 3 "), "FNV matches mealHash on a record-shaped vector");
 {
  ReplayHasher h; h.add("abc"); h.add("def"); h.add("ghi");
  require(h.finish() == mealHash("abcdefghi"), "incremental FNV matches one-shot mealHash");
  ReplayHasher framed; framed.addRecord("AB"); framed.addRecord("C");
  ReplayHasher framed2; framed2.addRecord("A"); framed2.addRecord("BC");
  require(framed.finish() != framed2.finish(), "length framing separates record boundaries");
 }
 // Determinism: two identical setups hash identically, twice.
 {
  auto a = freshFight();
  auto b = freshFight();
  require(replayStateHash(*a) == replayStateHash(*b), "identical setups hash identically");
  require(replayStateHash(*a) == replayStateHash(*a), "repeat hash of one state is stable");
  require(replayArenaHash(a->arena) == replayArenaHash(b->arena), "arena hashes match across identical setups");
 }
 // Seed pin: the fixed Golden LCG seed, never re-seeded.
 {
  auto s = freshFight();
  require(s->arena.boss.seed == 0x52414D45u, "opening boss seed is the fixed 0x52414D45");
 }
 // Sensitivity: one mutation per hashed record moves the hash.
 sensitivity("arena health moves the hash", [](Session& s) { s.arena.players[0].health -= 1; });
 sensitivity("world visits move the hash", [](Session& s) { s.world.visits[0]++; });
 sensitivity("quest stage moves the hash", [](Session& s) { s.quests.stages[0] = 1; });
 sensitivity("progress victories move the hash", [](Session& s) { s.progress.victories++; });
 sensitivity("clock minute moves the hash", [](Session& s) { s.clock.minuteOfDay++; });
 sensitivity("NPC memory facts move the hash", [](Session& s) { s.npcMemory.records[0].facts++; });
 sensitivity("boss discovery moves the hash", [](Session& s) { s.bossProgress.bosses[0].discovered = true; });
 sensitivity("domain day moves the hash", [](Session& s) { s.domain.worldDay++; });
 sensitivity("meal tickets move the hash", [](Session& s) { s.meal.diners[0].tickets++; });
 sensitivity("level XP moves the hash", [](Session& s) { s.levels[0].xp++; });
 sensitivity("loadout bowl moves the hash", [](Session& s) { s.loadouts[0].bowl++; });
 sensitivity("mastery XP moves the hash", [](Session& s) { s.mastery[0].xp[0]++; });
 sensitivity("opening arrival page moves the hash", [](Session& s) { s.opening.arrivalPage = 0; });
 sensitivity("weather phase ticks move the hash", [](Session& s) { s.weather.phaseTicks++; });
 sensitivity("winter visit moves the hash", [](Session& s) { s.winter.lastCanalVisit++; });
 sensitivity("fortune page moves the hash", [](Session& s) { s.fortune.page++; });
 sensitivity("chat talks move the hash", [](Session& s) { s.chats.talks[0]++; });
 sensitivity("cat hunger moves the hash", [](Session& s) { s.cat.hunger++; });
 sensitivity("narrative visits move the hash", [](Session& s) { s.story.visits++; });
 sensitivity("hospital observations move the hash", [](Session& s) { s.hospital.observations++; });
 sensitivity("credit log ids move the hash", [](Session& s) { s.creditLog.ids.push_back(12345); });
 sensitivity("campaign id moves the hash", [](Session& s) { s.campaign.campaignId = 7; });
 sensitivity("NPC roster events move the hash", [](Session& s) { s.npcs.npcs[0].knownEvents++; });
 sensitivity("Miss Ramen exterior moves the hash", [](Session& s) { s.missRamen.interactionsThisVisit++; });
 sensitivity("Miss Ramen interior moves the hash", [](Session& s) { s.missInterior.interactionsThisVisit++; });
 sensitivity("Betty exterior moves the hash", [](Session& s) { s.bettysExterior.interactionsThisVisit++; });
 sensitivity("Betty interior moves the hash", [](Session& s) { s.bettysInterior.interactionsThisVisit++; });
 sensitivity("totality wall moves the hash", [](Session& s) { s.totalityWall.interactionsThisVisit++; });
 sensitivity("Worcester Common moves the hash", [](Session& s) { s.worcesterCommon.interactionsThisVisit++; });
 sensitivity("Union Station moves the hash", [](Session& s) { s.unionStation.interactionsThisVisit++; });
 sensitivity("Mechanics Hall moves the hash", [](Session& s) { s.mechanicsHall.interactionsThisVisit++; });
 sensitivity("Blackstone Canal moves the hash", [](Session& s) { s.blackstoneCanal.interactionsThisVisit++; });
 sensitivity("Bancroft Tower moves the hash", [](Session& s) { s.bancroftTower.interactionsThisVisit++; });
 sensitivity("Green Hill Park moves the hash", [](Session& s) { s.greenHillPark.interactionsThisVisit++; });
 sensitivity("Antiquarian Society moves the hash", [](Session& s) { s.antiquarianSociety.interactionsThisVisit++; });
 sensitivity("easter egg found moves the hash", [](Session& s) { s.easterEggs.found[0] = true; });
 sensitivity("historical map found moves the hash", [](Session& s) { s.historicalMap.found[0] = true; });
 sensitivity("Southbridge familiarity moves the hash", [](Session& s) { s.southbridgeNpcs.npcs[0].familiarity++; });
 sensitivity("historical told mask moves the hash", [](Session& s) { s.historicalNpcs.toldMask++; });
 sensitivity("convergence steps move the hash", [](Session& s) { s.convergence.stepsDone++; });
 sensitivity("broth walker seed moves the hash", [](Session& s) { s.brothWalkers.spawnSeed++; });
 sensitivity("Stuggle position moves the hash", [](Session& s) { s.stuggle.x += 1.0f; });
 sensitivity("Turtle Boy moves the hash", [](Session& s) { s.turtle.interactionsThisVisit++; });
 // Exclusions: presentation/transient/pointer state MUST NOT move it.
 exclusion("view aspect does not move the hash", [](Session& s) { s.viewAspect = 1.5f; });
 exclusion("camera moves do not move the hash", [](Session& s) { s.camera.holdCloseUp(1.0f, 2.0f, 1.6f); });
 exclusion("cinematicDef pointer does not move the hash", [](Session& s) { s.cinematicDef = &Session::closeQteDef(); });
 exclusion("map overlay does not move the hash", [](Session& s) { s.map.open = true; });
 exclusion("builder modal does not move the hash", [](Session& s) { s.builder.open = true; });
 exclusion("lock-on transient state does not move the hash", [](Session& s) { s.arena.players[0].lockedOn = true; s.arena.players[0].lockTimerTicks = 180; s.arena.players[0].lockCooldownTicks = 120; s.arena.players[0].lockOverrideTicks = 30; s.arena.players[0].lockPrevHealth = 50; s.arena.players[0].aiming = true; });
 // Regional boundary: encounter boss INTERNALS are excluded, the
 // accessors + regional arena are hashed.
 {
  auto a = freshFight();
  require(a->startRegionalFight(BossId::KettleWarden, 15), "regional fight starts");
  const std::uint32_t before = replayStateHash(*a);
  std::get<KettleWardenEncounter>(a->regional->enc).boss.seed += 1;
  require(replayStateHash(*a) == before, "regional boss seed (internal) does not move the hash");
  a->regional->setBossHealth(a->regional->bossHealth() - 1);
  require(replayStateHash(*a) != before, "regional boss health (accessor) moves the hash");
  auto b = freshFight();
  require(replayStateHash(*a) != replayStateHash(*b), "an active regional fight hashes differently from none");
 }
}
static void workedReplayTests() {
 bool okFile = false;
 const std::string text = readFile("tests/replays/opening_fight_600.replay", okFile);
 require(okFile, "checked-in replay file is readable (run from the repo root)");
 ReplayFile file; std::string error;
 require(parseReplay(text, file, error), "checked-in replay parses");
 require(file.version == kReplayFormatVersion && file.version == 2, "checked-in replay is the current format version (v2)");
 require(file.ticks == kWorkedTicks && file.presence == kWorkedPresence && file.initial == kReplayInitialFreshFight, "checked-in replay header matches the scenario");
 require(file.expects.size() == 10 && file.expects.front().tick == 60 && file.expects.back().tick == 600, "checked-in replay has 10 checkpoints, 60..600");
 const ReplayOutcome outcome = verifyReplay(file);
 std::cout << formatReplayLog("opening_fight_600", file.ticks, outcome);
 require(outcome.ok, "checked-in replay verifies: every checkpoint hash matches");
 require(outcome.firstDivergentTick < 0, "no divergent checkpoint in the worked replay");
 // The file is exactly what current capture produces: format drift or
 // a stale golden fails here instead of silently passing.
 require(captureWorked() == text, "capture reproduces the checked-in file byte-for-byte");
 // Double run: identical observed hashes, no cross-run state.
 const ReplayOutcome again = verifyReplay(file);
 require(again.ok, "second verification run passes");
 bool same = again.checkpoints.size() == outcome.checkpoints.size();
 for (std::size_t i = 0; same && i < outcome.checkpoints.size(); ++i) same = again.checkpoints[i].observed == outcome.checkpoints[i].observed;
 require(same, "two runs produce identical observed hashes");
 // Driver vs manual: the driver is only step calls, so a manual loop
 // over the same inputs reaches the identical final hash (additive pin).
 {
  auto heap = std::make_unique<Session>();
  Session& s = *heap;
  require(setupReplayInitial(s, file.initial, file.presence), "manual setup succeeds");
  for (const auto& in : file.inputs) s.step(in, file.presence);
  require(replayStateHash(s) == outcome.checkpoints.back().observed, "manual loop reaches the driver final hash");
 }
 // Video cutscenes: the driver never arms video, so the golden needs
 // no regeneration. A fresh Session and a setupReplayInitial Session
 // both default unarmed with nothing pending, and an ARMED manual run
 // over the golden inputs reaches the identical final hash with the
 // video phase never entered (the golden run never reaches a phase
 // transition, so arming is inert for it).
 {
  auto fresh = std::make_unique<Session>();
  require(!fresh->videoArmed && fresh->videoPending == 0, "a fresh Session defaults unarmed with no pending video");
  auto setup = std::make_unique<Session>();
  require(setupReplayInitial(*setup, file.initial, file.presence), "replay setup succeeds for the video-default probe");
  require(!setup->videoArmed && setup->videoPending == 0, "a setupReplayInitial Session defaults unarmed with no pending video");
  auto armed = std::make_unique<Session>();
  require(setupReplayInitial(*armed, file.initial, file.presence), "replay setup succeeds for the armed run");
  armed->videoArmed = true;
  for (const auto& in : file.inputs) armed->step(in, file.presence);
  require(armed->videoPending == 0, "the armed golden run never enters the video phase");
  require(armed->videoArmed, "arming survives the golden run untouched");
  require(replayStateHash(*armed) == outcome.checkpoints.back().observed, "an armed run over the golden inputs reaches the identical final hash");
 }
 // Comparison direction: a wrong expected hash fails at that tick.
 {
  ReplayFile wrong = file;
  wrong.expects[1].hash += 1; // tick 120
  const ReplayOutcome bad = verifyReplay(wrong);
  require(!bad.ok && bad.firstDivergentTick == 120, "a wrong expected hash fails at its own tick");
 }
 // Input direction: perturbing one tick's input diverges at the next
 // checkpoint. Tick 100 slot 0 is forced to a full-press input that
 // differs from the recorded one (measured: the recorded input at
 // tick 100 is not this combination, and slot 0 is live then).
 {
  ReplayFile perturbed = file;
  auto& slot0 = perturbed.inputs[100][0];
  slot0.x = 1.0f; slot0.z = 1.0f; slot0.fire = true; slot0.charge = true; slot0.connected = true;
  const ReplayOutcome diverged = verifyReplay(perturbed);
  require(!diverged.ok && diverged.firstDivergentTick == 120, "one perturbed input diverges at the next checkpoint (120)");
 }
 // Seed direction: a re-seeded replay file is refused before stepping.
 {
  ReplayFile reseeded = file;
  reseeded.seed += 1;
  const ReplayOutcome refused = verifyReplay(reseeded);
  require(!refused.ok && !refused.error.empty() && refused.checkpoints.empty(), "seed mismatch refuses the run before stepping");
 }
 // v1 read support: the preserved v1 golden still parses, verifies,
 // and produces the identical checkpoint hashes as the v2 golden
 // (same scenario; v1 inputs read lock/aim as false).
 {
  bool okV1 = false;
  const std::string v1text = readFile("tests/replays/opening_fight_600_v1.replay", okV1);
  require(okV1, "preserved v1 replay fixture is readable");
  ReplayFile v1file; std::string v1error;
  require(parseReplay(v1text, v1file, v1error), "v1 replay parses");
  require(v1file.version == 1, "v1 fixture reports version 1");
  require(serializeReplay(v1file) == v1text, "v1 fixture re-serializes byte-identically");
  bool anyLock = false;
  for (const auto& tick : v1file.inputs) for (const auto& slot : tick) anyLock = anyLock || slot.lockToggle || slot.aimHold;
  require(!anyLock, "v1 fixture inputs read lock/aim as false");
  const ReplayOutcome v1outcome = verifyReplay(v1file);
  require(v1outcome.ok, "v1 replay verifies: every checkpoint hash matches");
  bool sameExpects = v1file.expects.size() == file.expects.size();
  for (std::size_t i = 0; sameExpects && i < file.expects.size(); ++i) sameExpects = v1file.expects[i].tick == file.expects[i].tick && v1file.expects[i].hash == file.expects[i].hash;
  require(sameExpects, "v1 and v2 goldens pin the identical checkpoint hashes");
  bool sameObserved = v1outcome.checkpoints.size() == outcome.checkpoints.size();
  for (std::size_t i = 0; sameObserved && i < outcome.checkpoints.size(); ++i) sameObserved = v1outcome.checkpoints[i].observed == outcome.checkpoints[i].observed;
  require(sameObserved, "v1 and v2 replays observe identical hashes");
 }
 // v2 with lock inputs: a scenario that presses R3 and holds L2
 // captures as v2, verifies, and re-simulates identically by hand.
 // The same scenario with only the lock/aim inputs removed hashes
 // differently, proving the v2 fields are live inputs, not padding.
 {
  std::vector<Inputs> locked = openingFightInputs(120);
  locked[0][0].lockToggle = true; locked[0][0].connected = true;
  for (int t = 10; t < 20; ++t) { locked[static_cast<std::size_t>(t)][0].aimHold = true; locked[static_cast<std::size_t>(t)][0].connected = true; }
  locked[60][0].lockToggle = true; locked[60][0].connected = true;
  std::vector<Inputs> unlocked = locked;
  unlocked[0][0].lockToggle = false;
  for (int t = 10; t < 20; ++t) unlocked[static_cast<std::size_t>(t)][0].aimHold = false;
  unlocked[60][0].lockToggle = false;
  const std::string lockedText = captureReplayText(kReplayInitialFreshFight, kWorkedPresence, locked, 60);
  require(!lockedText.empty(), "lock-input capture produces a replay");
  ReplayFile lockedFile; std::string lockedError;
  require(parseReplay(lockedText, lockedFile, lockedError), "lock-input replay parses");
  require(lockedFile.version == 2, "lock-input replay is v2");
  require(lockedFile.inputs[0][0].lockToggle && lockedFile.inputs[10][0].aimHold && lockedFile.inputs[60][0].lockToggle, "parsed lock inputs match the scenario");
  require(serializeReplay(lockedFile) == lockedText, "v2 lock-input replay round-trips byte-identically");
  const ReplayOutcome lockedOutcome = verifyReplay(lockedFile);
  require(lockedOutcome.ok, "lock-input replay verifies");
  auto heap = std::make_unique<Session>();
  Session& s = *heap;
  require(setupReplayInitial(s, lockedFile.initial, lockedFile.presence), "lock-input manual setup succeeds");
  for (const auto& in : lockedFile.inputs) s.step(in, lockedFile.presence);
  require(replayStateHash(s) == lockedOutcome.checkpoints.back().observed, "manual loop reaches the lock-input driver final hash");
  const std::string unlockedText = captureReplayText(kReplayInitialFreshFight, kWorkedPresence, unlocked, 60);
  ReplayFile unlockedFile; std::string unlockedError;
  require(parseReplay(unlockedText, unlockedFile, unlockedError), "no-lock replay parses");
  const ReplayOutcome unlockedOutcome = verifyReplay(unlockedFile);
  require(unlockedOutcome.ok, "no-lock replay verifies");
  require(unlockedOutcome.checkpoints.back().observed != lockedOutcome.checkpoints.back().observed, "lock inputs move the final hash (v2 fields are live)");
 }
}
int main(int argc, char** argv) {
 // Capture mode: regenerate the golden file (see the header note).
 if (argc == 3 && std::string(argv[1]) == "--capture") {
  const std::string captured = captureWorked();
  if (captured.empty()) { std::cout << "FAIL: capture produced no replay\n"; return 1; }
  ReplayFile file; std::string error;
  if (!parseReplay(captured, file, error) || !verifyReplay(file).ok) { std::cout << "FAIL: fresh capture does not verify\n"; return 1; }
  std::ofstream out(argv[2], std::ios::binary | std::ios::trunc);
  if (!out) { std::cout << "FAIL: cannot write " << argv[2] << "\n"; return 1; }
  out << captured;
  std::cout << "replay capture: wrote " << argv[2] << " (" << captured.size() << " bytes, " << file.ticks << " ticks, " << file.expects.size() << " checkpoints)\n";
  return 0;
 }
 if (argc != 1) { std::cout << "usage: replay_tests [--capture <path>]\n"; return 1; }
 formatTests();
 hasherTests();
 workedReplayTests();
 std::cout << "replay_tests: " << checks << " checks passed\n";
 return 0;
}
