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
//   the tracked text is a no-op: re-deriving the same line every frame
//   never restarts the utterance. Different text replaces the tracked
//   text and bumps sequence: the Java side flushes the old utterance
//   and speaks the new one, which is the advance-interrupts behavior
//   (advancing a conversation changes the line, so the new line cuts
//   in).
// - DELTA (TTS limit fix, Boss playthrough 2026-11-14): the spoken
//   utterance is NOT always the whole new text. When the new text
//   shares leading and trailing lines with the tracked text, only the
//   changed middle lines speak: moving a menu cursor re-speaks only
//   the newly selected line, never the whole page. The tracked text
//   (the full derivation) stays the change-detection key, so the
//   delta never causes a re-announcement loop: the next identical
//   frame is still a no-op. The first announcement after silence
//   speaks whole (there is nothing to diff against), a change with no
//   shared lines speaks whole, and a pure deletion (lines removed,
//   nothing added or changed) falls back to the whole new text.
// - stop(): clears the queue and bumps stopSequence, for dismissal
//   events that need silence even when the derivation is not refreshed.
//   Idempotent: stopping an empty queue bumps nothing. A stop clears
//   the tracked text too, so the next announcement speaks whole.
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
#include <vector>
namespace ramen {
// The changed-lines delta between two consecutive full speakables:
// the new text's lines between the longest shared leading run and the
// longest shared trailing run. Returns the whole new text when there is
// no old text, when nothing is shared, when the changed middle covers
// the whole new text, when the middle is empty (a pure deletion), or
// when the middle is whitespace-only (a whitespace-only change). Pure
// and host-tested; the queue is its only caller.
inline std::string voiceDeltaText(const std::string& oldFull,const std::string& newFull) {
 if(oldFull.empty()) return newFull;
 auto split=[](const std::string& text) {
  std::vector<std::string> lines;
  for(std::size_t at=0;at<text.size();) {
   const auto nl=text.find('\n',at);
   if(nl==std::string::npos) { lines.push_back(text.substr(at)); break; }
   lines.push_back(text.substr(at,nl-at));
   at=nl+1;
  }
  if(!text.empty() && text.back()=='\n' && !lines.empty() && lines.back().empty()) lines.pop_back();
  return lines;
 };
 const std::vector<std::string> oldLines=split(oldFull);
 const std::vector<std::string> newLines=split(newFull);
 std::size_t prefix=0;
 while(prefix<oldLines.size() && prefix<newLines.size() && oldLines[prefix]==newLines[prefix]) ++prefix;
 std::size_t suffix=0;
 while(suffix<oldLines.size()-prefix && suffix<newLines.size()-prefix && oldLines[oldLines.size()-1-suffix]==newLines[newLines.size()-1-suffix]) ++suffix;
 const std::size_t middleBegin=prefix;
 const std::size_t middleEnd=newLines.size()-suffix;
 if(middleBegin>=middleEnd) return newFull;
 if(middleBegin==0 && middleEnd==newLines.size()) return newFull;
 std::string out;
 for(std::size_t i=middleBegin;i<middleEnd;i++) { if(!out.empty()) out+="\n"; out+=newLines[i]; }
 bool blank=true;
 for(const char ch:out) if(ch!=' ' && ch!='\t' && ch!='\n' && ch!='\r') { blank=false; break; }
 if(blank) return newFull;
 return out;
}
struct VoiceQueue {
 std::uint64_t sequence{};
 std::uint64_t stopSequence{};
 std::string text; // the last spoken utterance (the delta, or the whole text)
 std::string tracked; // the last full derivation (the change-detection key)
 std::string announcedQuest;
 void announceFrame(std::string_view dialogue,std::string_view quest) {
  if(!dialogue.empty()) { announce(dialogue); return; }
  if(quest.empty()) { stop(); return; }
  if(quest==announcedQuest) {
   if(tracked!=quest) stop();
   return;
  }
  announcedQuest=quest;
  tracked=quest;
  text=quest;
  ++sequence;
 }
 void announce(std::string_view current,bool repeat=false) {
  if(current.empty()) { stop(); return; }
  if(!repeat && current==tracked) return;
  text=repeat?std::string(current):voiceDeltaText(tracked,std::string(current));
  tracked=std::string(current);
  ++sequence;
 }
 void stop() {
  if(text.empty() && tracked.empty()) return;
  text.clear();
  tracked.clear();
  ++stopSequence;
 }
};
} // namespace ramen
