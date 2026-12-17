#pragma once
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// FALSE FLAG MONOLOGUE (Boss 2026-12-17). Silas Vane is a new named
// NPC: where Brother Amos Tally preached mathematical impossibility
// and broke, Silas never believed the order happened by accident at
// all. To him the four-ajitama order was staged, a false flag and
// pretext for a poultry offensive planned for months, and somebody
// pulled the lever. That is his character belief, not continuity:
// the protagonist still ordered four first, and Silas is arguing
// about who scripted it, never claiming anyone ordered four before.
// He stands on the Elm Park east edge watching the skies over the
// ponds. Like Crowe and Amos he is deliberately NOT a roster NPC
// (no NpcId, no memory record, no save state) and NOT a walk-up
// speaker: a standalone transient talk spot, repeatable,
// player-initiated, never forced. He only appears after the opening
// four-egg order has resolved (opening victory or a defeat),
// because before that order there is no incident for him to dispute.
// The monologue text below ships VERBATIM as Boss wrote it (1,517
// bytes, 246 words, 5 paragraphs), em dashes included as a Boss
// verbatim exception; do not edit, shorten, or paraphrase it.
// tests/false_flag_monologue_tests.cpp pins its exact length and
// hash.
inline constexpr const char* kFalseFlagName="Silas Vane";
inline constexpr const char* kFalseFlagSpeaker="SILAS VANE";
inline constexpr AreaId kFalseFlagArea=AreaId::ElmPark;
inline constexpr float kFalseFlagX=6.5f,kFalseFlagZ=3.5f;
// Placement: Elm Park east edge, clear of the east gate disc (6,0)
// and its arch posts, the east pond, Tessa (2.6,3.4), Arthur
// (4.6,-3), Ren's pantry basket (-0.5,1), the footbridge (0,1.8),
// the Blizzard Broody snowfield (0,-3.5), and the woobox (4.2,4.8),
// so a Confirm press at his spot talks to him and nothing else
// claims it first (pinned in the test against live positions).
inline bool nearFalseFlag(AreaId area,float x,float z) {
 if(area!=kFalseFlagArea) return false;
 const float dx=x-kFalseFlagX,dz=z-kFalseFlagZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kFalseFlagMonologue=R"MONO(Don’t you dare tell me some random guy walked into a stall and ordered four ajitama in one bowl. Do not insult my intelligence with that fairy tale.
There is no way the chickens merely wanted a reason to assault the world! Look at the skies—coordinated dive-bombing, synchronized flock formations, targeted strikes on the tare vaults—that’s a military campaign that’s been in motion for months! You don’t launch a planetary poultry offensive just because a bird woke up grumpy! They needed a pretext, a false flag, a smokescreen to justify the invasion, and someone handed them a convenient rumor on a silver platter!
And let’s get real about the "ignorant diner" angle: there is no way someone is that ignorant of poultryology! Even a toddler in this world knows the pecking order, the laying cycle, the sacred ratio of shell to soy! You don’t accidentally stumble into four ajitama without knowing what every single syllable of that order means! Nobody is that clueless unless they’re reading from a script!
Besides, face the facts—this is a theologically divergent event! It breaks canonical doctrine! It violates the liturgy of the simmer! A true believer doesn’t just rewrite sacred bowl orthodoxy over lunch without high-level orchestration behind the scenes!
The hens didn’t snap over a bowl of noodles, and no fool just "accidentally" broke theology. Someone staged the whole thing to light the fuse—and I’m going to find out who pulled the lever before the whole broth boils over.)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen. Splits only at sentence ends
// (". ", "! ", "? " and paragraph breaks); joining the pages with
// single spaces reproduces the monologue with paragraph breaks
// flattened, and every character of every sentence appears exactly
// once, in order (pinned in the test).
inline std::vector<std::string> falseFlagMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kFalseFlagMonologue;
 std::size_t start=0;
 for(std::size_t i=0;i<text.size();i++) {
  const bool paraBreak=text[i]=='\n';
  const bool sentenceEnd=(text[i]=='.' || text[i]=='!' || text[i]=='?') && i+1<text.size() && (text[i+1]==' ' || text[i+1]=='\n');
  if(paraBreak || sentenceEnd) {
   const std::size_t end=paraBreak?i:i+1;
   if(end>start) sentences.push_back(text.substr(start,end-start));
   start=paraBreak?i+1:i+2;
   if(sentenceEnd) i++;
  }
 }
 if(start<text.size()) sentences.push_back(text.substr(start));
 std::vector<std::string> pages;
 std::string page;
 for(const auto& s:sentences) {
  if(!page.empty() && page.size()+1+s.size()>280) { pages.push_back(page); page.clear(); }
  if(!page.empty()) page+=' ';
  page+=s;
 }
 if(!page.empty()) pages.push_back(page);
 return pages;
}
// Transient delivery state: which page is showing and who is
// listening. Never saved; a Continue restarts him at page one, and
// he will happily accuse again. Advance is player-initiated
// (Confirm at his spot); Dodge, walking away, leaving the area, or
// a disconnect ends it cleanly.
struct FalseFlagMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(falseFlagMonologuePages().size()); }
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=falseFlagMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kFalseFlagSpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // conspiracy prosody to this NPC only (VoicePolicy).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kFalseFlagSpeaker)+": "+pageText();
 }
};
} // namespace ramen
