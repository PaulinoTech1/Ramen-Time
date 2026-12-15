// RAMEN QA LAB host suite (validation system P5).
//
// Pins the native check semantics the Lab relies on: the golden
// replay asset is byte-identical to the checked-in golden, a
// single replay run completes with the recorded checkpoints, two
// runs agree (determinism), a mismatched seed refuses the run,
// the 1 MiB text cap is enforced, the codec round-trips all 44
// records from two scratch states with hash equality and
// corruption rejection, and the result-line format stays
// parseable single-line key=value text. The checks take no live
// state: they cannot mutate a Session they never receive (pinned
// by hashing a Session across both checks).
//
// The golden-vs-observed comparison IS asserted on the host:
// g++/MSVC agreement for this file was measured by P2 (all 10
// checkpoint hashes identical). That assertion pins the measured
// g++/MSVC agreement and does NOT extend to NDK clang: the
// device Lab records the comparison as evidence only, never as
// its verdict.
#include <chrono>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "gameplay/qa_lab.h"
namespace {
int failures = 0;
void check(bool ok, const std::string& name) {
 if (!ok) { ++failures; std::cout << "FAIL: " << name << "\n"; }
}
std::string readFile(const std::string& path) {
 std::ifstream in(path, std::ios::binary);
 std::ostringstream body;
 body << in.rdbuf();
 return body.str();
}
bool hasField(const std::string& line, const std::string& key) {
 return line.find(key + "=") != std::string::npos;
}
std::string fieldValue(const std::string& line, const std::string& key) {
 const std::string needle = key + "=";
 const std::size_t at = line.find(needle);
 if (at == std::string::npos) return "";
 const std::size_t start = at + needle.size();
 const std::size_t end = line.find(';', start);
 return line.substr(start, end == std::string::npos ? std::string::npos : end - start);
}
std::vector<std::string> splitComma(const std::string& value) {
 std::vector<std::string> parts;
 std::size_t at = 0;
 while (true) {
  const std::size_t comma = value.find(',', at);
  if (comma == std::string::npos) { parts.push_back(value.substr(at)); break; }
  parts.push_back(value.substr(at, comma - at));
  at = comma + 1;
 }
 return parts;
}
}
int main() {
 using namespace ramen;
 // --- golden asset identity -------------------------------------
 const std::string golden = readFile("tests/replays/opening_fight_600.replay");
 const std::string asset = readFile("app/src/main/assets/replays/opening_fight_600.replay");
 check(!golden.empty(), "golden replay readable");
 check(!asset.empty(), "asset replay readable");
 check(golden == asset, "asset replay is byte-identical to the checked-in golden");
 check(golden.size() == 210440, "golden replay size is 210,440 bytes"); // re-captured 2026-12-15 union (Grok 5-egg/signatures/arenas over main RTGEAR+Collect+5; hashes only, inputs byte-identical to main and Grok; was 210,438) // re-captured 2026-12-14 (RTGEAR joins the replay hash surface, PR #322; hashes only; was 210,439); re-captured 2026-12-14 (Collect +5, Boss-acked checksum 2749; hashes only; was 210,437); re-captured 2026-12-12 (per-encounter hunger: decayTicks no longer ticks; hashes only; was 210,439); earlier: re-captured 2026-12-09 (owner OK; checkpoint hashes only, inputs unchanged; was 210,436, Scorched Earth retune)
 // --- single replay run -----------------------------------------
 const auto started = std::chrono::steady_clock::now();
 const QaReplayRun run1 = qaRunReplayOnceText(golden);
 const QaReplayRun run2 = qaRunReplayOnceText(golden);
 const auto elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - started).count();
 std::cout << "qa_lab: two replay runs took " << elapsedMs << " ms (informational, not asserted)\n";
 check(run1.ok, "single replay run completes");
 check(run1.error.empty(), "single replay run has no error");
 check(run1.ticks == 600, "replay run reports 600 ticks");
 check(run1.observed.size() == 10, "replay run reports 10 checkpoint hashes");
 check(run1.golden.size() == 10, "replay run reports 10 golden hashes");
 check(run2.ok, "second replay run completes");
 check(run1.observed == run2.observed, "two runs agree on every checkpoint hash (determinism)");
 check(run1.observed == run1.golden, "host run matches the golden hashes (measured g++/MSVC agreement)");
 // --- video defaults: the Lab's scratch Sessions never arm video ---
 {
  auto fresh = std::make_unique<Session>();
  check(!fresh->videoArmed && fresh->videoPending == 0, "a fresh Session defaults unarmed with no pending video");
  auto setup = std::make_unique<Session>();
  if (setupReplayInitial(*setup, kReplayInitialFreshFight, 15)) {
   check(!setup->videoArmed && setup->videoPending == 0, "a setupReplayInitial Session defaults unarmed with no pending video");
  } else {
   check(false, "video-default probe setup");
  }
  // Replay-twice determinism is unchanged by the video code: the two
  // runs above already agree, and neither run can enter the video
  // phase (the driver never arms it), so no video state exists to
  // diverge between them.
  const QaReplayRun run3 = qaRunReplayOnceText(golden);
  check(run3.ok && run3.observed == run1.observed, "a third replay run agrees with the first two (determinism unchanged)");
 }
 // --- seed refusal ----------------------------------------------
 std::string wrongSeed = golden;
 const std::string seedLine = "seed 1380011333";
 const std::size_t seedAt = wrongSeed.find(seedLine);
 check(seedAt != std::string::npos, "golden seed line found for the refusal probe");
 if (seedAt != std::string::npos) {
  wrongSeed.replace(seedAt, seedLine.size(), "seed 1380011334");
  const QaReplayRun refused = qaRunReplayOnceText(wrongSeed);
  check(!refused.ok, "mismatched seed refuses the run");
  check(!refused.error.empty(), "refused run carries an error");
  check(refused.observed.empty(), "refused run reports no checkpoint hashes");
 }
 // --- malformed input -------------------------------------------
 check(!qaRunReplayOnceText("").ok, "empty replay text fails");
 check(!qaRunReplayOnceText("NOT A REPLAY").ok, "garbage replay text fails");
 std::string truncated = golden.substr(0, golden.size() / 2);
 check(!qaRunReplayOnceText(truncated).ok, "truncated replay text fails");
 // --- size cap ---------------------------------------------------
 check(qaRunReplayOnceText(std::string(kQaLabMaxReplayBytes + 1, 'x')).error.find("cap") != std::string::npos,
       "text over the 1 MiB cap is refused by the cap");
 check(!qaRunReplayOnceText(std::string(kQaLabMaxReplayBytes, 'x')).error.empty() &&
       qaRunReplayOnceText(std::string(kQaLabMaxReplayBytes, 'x')).error.find("cap") == std::string::npos,
       "text at exactly the cap reaches the parser (cap is a size check, not a content check)");
 // --- result-line format ----------------------------------------
 const std::string replayLine = qaReplayResultLine(run1);
 check(replayLine.find('\n') == std::string::npos, "replay result line has no newline");
 check(hasField(replayLine, "ok") && hasField(replayLine, "ticks") && hasField(replayLine, "checkpoints") &&
       hasField(replayLine, "hashes") && hasField(replayLine, "golden"), "replay result line carries every field");
 check(fieldValue(replayLine, "ok") == "1", "replay result line ok=1");
 check(fieldValue(replayLine, "ticks") == "600", "replay result line ticks=600");
 check(splitComma(fieldValue(replayLine, "hashes")).size() == 10, "replay result line hashes list has 10 entries");
 // --- codec round-trip ------------------------------------------
 const QaCodecOutcome codec = qaCodecRoundTrip();
 check(codec.ok, "codec round-trip succeeds");
 check(codec.error.empty(), "codec round-trip has no setup error");
 check(codec.passed == 88, "codec round-trip passes 88 records (44 x 2 states; RTGEAR added 2026-12-14)");
 check(codec.failed == 0, "codec round-trip fails 0 records");
 check(codec.hashMatch, "whole-session hash matches after a full reload");
 check(codec.detail.find("arena:ok;") != std::string::npos, "codec detail pins the arena record");
 check(codec.detail.find("turtle:ok;") != std::string::npos, "codec detail pins the last record");
 check(codec.detail.find("corrupt-arena:rejected;") != std::string::npos, "corruption probe rejects a flipped arena record");
 check(codec.detail.find("corrupt-quests:rejected;") != std::string::npos, "corruption probe rejects a flipped quests record");
 check(codec.detail.find("corrupt-totalityWall:rejected;") != std::string::npos, "corruption probe rejects a flipped totality wall record");
 check(codec.detail.find("campaign-unborn:rejected;") != std::string::npos, "an unborn campaign (id 0) has no valid record and is rejected");
 check(codec.detail.find("opening-skipped:rejected;") != std::string::npos, "the skipped-dialogue fixture opening is rejected as a real-save value");
 const std::string codecLine = qaCodecResultLine(codec);
 check(codecLine.find('\n') == std::string::npos, "codec result line has no newline");
 check(fieldValue(codecLine, "ok") == "1", "codec result line ok=1");
 check(fieldValue(codecLine, "passed") == "88", "codec result line passed=88");
 check(fieldValue(codecLine, "hash_match") == "1", "codec result line hash_match=1");
 // --- single-record helpers --------------------------------------
 {
  Session s;
  Session d;
  std::string detail;
  check(qaCodecOne("arena", s.arena, d.arena, saveArenaState, loadArenaState, detail), "single-record round-trip succeeds");
  check(detail == "arena:ok;", "single-record detail is exactly arena:ok;");
  std::string probes;
  check(qaCodecCorrupt("arena", s.arena, saveArenaState, loadArenaState, probes), "single-record corruption probe rejects");
  check(probes == "corrupt-arena:rejected;", "single-record probe detail is exactly corrupt-arena:rejected;");
 }
 // --- scratch isolation ------------------------------------------
 {
  auto live = std::make_unique<Session>();
  if (setupReplayInitial(*live, kReplayInitialFreshFight, 15)) {
   for (int t = 0; t < 30; ++t) live->step(qaCodecStepInput(t), 15);
   const std::uint32_t before = replayStateHash(*live);
   (void)qaRunReplayOnceText(golden);
   (void)qaCodecRoundTrip();
   check(replayStateHash(*live) == before, "the checks leave an unrelated Session untouched (they take no live state)");
  } else {
   check(false, "isolation probe setup");
  }
 }
 if (failures == 0) std::cout << "qa_lab_tests: all checks passed\n";
 return failures == 0 ? 0 : 1;
}
