#pragma once
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// FOUR LIVES MONOLOGUE (Boss 2026-12-17). Odell Fenn is a new
// named NPC: where Marty Vale cheers four birds down, Odell counts
// fours and does the arithmetic out loud: four ajitama, four
// chickens, maybe four lives, and the Golden Chicken still takes
// them all. He stands on Shrewsbury Street. Like Crowe, Amos,
// Silas, and Vera he is deliberately NOT a roster NPC (no NpcId,
// no memory record, no save state) and NOT a walk-up speaker: a
// standalone transient talk spot, repeatable, player-initiated,
// never forced. He only appears after the player has defeated at
// least four chickens, counted by sealCount
// (gameplay/boss_progress.h: defeated regional chickens, one seal
// each); before that there is no tally of fours for him to count.
// The monologue text below ships VERBATIM as Boss wrote it (893
// bytes, 150 words, 4 paragraphs), em dashes and ellipsis included
// as a Boss verbatim exception; do not edit, shorten, or
// paraphrase it. tests/four_lives_monologue_tests.cpp pins its
// exact length and hash.
inline constexpr const char* kFourLivesName="Odell Fenn";
inline constexpr const char* kFourLivesSpeaker="ODELL FENN";
inline constexpr AreaId kFourLivesArea=AreaId::ShrewsburyStreet;
inline constexpr float kFourLivesX=0.f,kFourLivesZ=2.9f;
// Placement: Shrewsbury Street south centre, clear of the
// tasting hall counter (0,-2.5), the patio tables (-3.6,2.6) and
// (3.6,2.6), the pasta window (-2.5,0), the Broth Broker shop
// (5,3), the WooBox cabinet (4.2,-4.8), and the heritage plaque
// post (-4.2,4.2), and out of reach of the Unclaimed Bowl's bus
// shelter (0,6.5), so a Confirm press at his spot talks to him
// and nothing else claims it first (pinned in the test).
inline bool nearFourLives(AreaId area,float x,float z) {
 if(area!=kFourLivesArea) return false;
 const float dx=x-kFourLivesX,dz=z-kFourLivesZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kFourLivesMonologue=R"MONO(This guy really likes the number four, huh? Four ajitama in one bowl. Now four chickens taken down in the street. What’s next—four bowls of extra-thick noodles, four hours of overtime at the broth vat?
Honestly, I’m starting to wonder: does this man have four lives? Because if he’s collecting fours like loyalty stamps, maybe he’s got a spare tucked under his apron. Maybe he’s got four heartbeats ticking in time with the simmer!
Though, let’s be real—it doesn’t even matter. Four lives, forty lives, a whole carton’s worth of extra chances—the golden chicken will take them all. That bird doesn’t count by fours. It counts in heat, ash, and finality. One flash of those golden wings and your tally hits zero real quick.
Still… four ajitama, four chickens, four lives? Kind of catchy, right? Shame nobody’s going to live long enough to see if he makes it to five.)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen. Splits only at sentence ends
// (". ", "! ", "? " and paragraph breaks); joining the pages with
// single spaces reproduces the monologue with paragraph breaks
// flattened, and every character of every sentence appears exactly
// once, in order (pinned in the test).
inline std::vector<std::string> fourLivesMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kFourLivesMonologue;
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
// he will happily count again. Advance is player-initiated
// (Confirm at his spot); Dodge, walking away, leaving the area, or
// a disconnect ends it cleanly.
struct FourLivesMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(fourLivesMonologuePages().size()); }
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=fourLivesMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kFourLivesSpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // awestruck prosody to this NPC only (VoicePolicy).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kFourLivesSpeaker)+": "+pageText();
 }
};
} // namespace ramen
