#pragma once
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// EIGHT CHICKENS MONOLOGUE (Boss 2026-12-17). Walter Pruitt is a
// new named NPC: where Marty cheered the revolution at four birds
// down and Marisol Vega preached ajitama or death, Walter counts
// the cost at eight. Marisol is gone by then, ripped apart by a
// black hole made by the Golden Chicken (Boss continuity), and
// Walter wants his atoms where they belong. He stands in the
// Canal District. Like Crowe, Amos, Silas, Vera, and Marty he is
// deliberately NOT a roster NPC (no NpcId, no memory record, no
// save state) and NOT a walk-up speaker: a standalone transient
// talk spot, repeatable, player-initiated, never forced. He only
// appears after the player has defeated at least eight chickens,
// counted by sealCount (gameplay/boss_progress.h: defeated
// regional chickens, one seal each); before that there are not
// eight birds down for him to reckon with.
// The monologue text below ships VERBATIM as Boss wrote it (931
// bytes, 156 words, 5 paragraphs), em dashes included as a Boss
// verbatim exception; do not edit, shorten, or paraphrase it.
// tests/eight_chickens_monologue_tests.cpp pins its exact length
// and hash.
inline constexpr const char* kEightChickensName="Walter Pruitt";
inline constexpr const char* kEightChickensSpeaker="WALTER PRUITT";
inline constexpr AreaId kEightChickensArea=AreaId::Canal;
inline constexpr float kEightChickensX=0.f,kEightChickensZ=3.5f;
// Placement: Canal District south centre, clear of Anselm Crowe
// (-1,-3.5), Irene the walk-up (2,-3.5), the Blackstone Canal
// marker (0,-2) and trace (-5,2), and the Kettle Warden venue
// (5,-2), so a Confirm press at his spot talks to him and
// nothing else claims it first (pinned in the test).
inline bool nearEightChickens(AreaId area,float x,float z) {
 if(area!=kEightChickensArea) return false;
 const float dx=x-kEightChickensX,dz=z-kEightChickensZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kEightChickensMonologue=R"MONO(Wow.
Eight chickens down now—eight!—and everyone’s acting like the whole alley’s a parade. Well, let me set one thing straight: the other guy who chose death over ajitama doesn’t speak for us!
Did you even see what happened to him?! He was ripped apart by a black hole made by the golden chicken! One second he was waving a soup spoon and screaming about glory, and the next second gravity folded like a wet napkin and pulled him into a pinpoint of cosmic nothingness! No funeral, no broth, no leftover noodles—just gone!
Such a fool! And honestly, his death was emboldened by that reckless guy who started the war with his four-ajitama stunt! None of us would be standing ankle-deep in space-time anomalies if one lunatic hadn’t kicked the hornet’s nest—or, well, the coop—and turned a peaceful noodle district into a warzone!
Keep your "ajitama or death" slogans. I’d rather keep my atoms where they belong.)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen. Splits only at sentence ends
// (". ", "! ", "? " and paragraph breaks); joining the pages with
// single spaces reproduces the monologue with paragraph breaks
// flattened, and every character of every sentence appears exactly
// once, in order (pinned in the test).
inline std::vector<std::string> eightChickensMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kEightChickensMonologue;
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
// he will happily reckon again. Advance is player-initiated
// (Confirm at his spot); Dodge, walking away, leaving the area, or
// a disconnect ends it cleanly.
struct EightChickensMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(eightChickensMonologuePages().size()); }
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=eightChickensMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kEightChickensSpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // reckoning prosody to this NPC only (VoicePolicy).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kEightChickensSpeaker)+": "+pageText();
 }
};
} // namespace ramen
