// Reading voice utterance queue (Voice milestone, C4; Boss decision
// 2026-11-14: on-device TTS, one voice for everything).
//
// The queue holds ONE current utterance: the text the player is reading
// right now, as derived by speakableText() (gameplay/voice_text.h) from
// live Session state once per rendered frame. It is transient Session
// state, never saved, never part of any save record: a Continue
// re-derives from the restored session on the next frame, so no stale
// utterance can survive a load.
//
// Semantics (pinned by tests/voice_tests.cpp):
// - announce(text): the frame's speakable text. Empty text clears the
//   queue and bumps stopSequence (speech must stop). Text identical to
//   the queued text is a no-op: re-deriving the same line every frame
//   never restarts the utterance. Different text replaces the queue and
//   bumps sequence: the Java side flushes the old utterance and speaks
//   the new one, which is the advance-interrupts behavior (advancing a
//   conversation changes the line, so the new line cuts in).
// - stop(): clears the queue and bumps stopSequence, for dismissal
//   events that need silence even when the derivation is not refreshed.
//   Idempotent: stopping an empty queue bumps nothing.
// - sequence/stopSequence are monotonic within a session and restart at
//   0 with a fresh Session. The Java poll compares against its last
//   seen values with !=, so a restart is observed as a change and the
//   fresh (empty) queue stops any in-flight speech. Sequence 0 always
//   pairs with empty text: the first announcement bumps to 1.
// - The queue never decides audibility: the Java VoiceSpeaker applies
//   the voice toggle and the music mute. The queue only reports what
//   the player is reading.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>
namespace ramen {
struct VoiceQueue {
 std::uint64_t sequence{};
 std::uint64_t stopSequence{};
 std::string text;
 void announce(std::string_view current) {
  if(current.empty()) { stop(); return; }
  if(current==text) return;
  text=std::string(current);
  ++sequence;
 }
 void stop() {
  if(text.empty()) return;
  text.clear();
  ++stopSequence;
 }
};
} // namespace ramen
