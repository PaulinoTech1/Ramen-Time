#pragma once
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// VISIONARY MONOLOGUE (Boss 2026-12-17). Vera Lumen is a new named
// NPC: where Brother Amos Tally broke and Silas Vane accused, Vera
// worships. To her the four-ajitama order is a visionary act that
// demotes Einstein and Warhol to footnotes, paradigm shifted by a
// man who said "Four." That is her character belief, not continuity:
// the protagonist still ordered four first, and she is reacting to
// that first order, never claiming anyone ordered four before.
// She stands on the Worcester Common south lawn. Like Crowe, Amos,
// and Silas she is deliberately NOT a roster NPC (no NpcId, no
// memory record, no save state) and NOT a walk-up speaker: a
// standalone transient talk spot, repeatable, player-initiated,
// never forced. She only appears after the opening four-egg order
// has resolved (opening victory or a defeat), because before that
// order there is no visionary act for her to worship.
// The monologue text below ships VERBATIM as Boss wrote it (1,051
// bytes, 170 words, 6 paragraphs), em dashes and ellipsis included
// as a Boss verbatim exception; do not edit, shorten, or paraphrase
// it. tests/visionary_monologue_tests.cpp pins its exact length
// and hash.
inline constexpr const char* kVisionaryName="Vera Lumen";
inline constexpr const char* kVisionarySpeaker="VERA LUMEN";
inline constexpr AreaId kVisionaryArea=AreaId::WorcesterCommon;
inline constexpr float kVisionaryX=0.f,kVisionaryZ=4.5f;
// Placement: Worcester Common south lawn, clear of the Burnside
// Fountain basin (0,0), Ruth (3.5,-0.5), Marcus (-6.5,3.5), Owen
// (6.5,3.5), the tree planter (2.5,3.5), the WooBox cabinet
// (4.5,5.2), the heritage plaque post (-4.5,5.2), the Convergence
// circle (5,-2), and the City Hall steps (-5,-2), so a Confirm
// press at her spot talks to her and nothing else claims it first
// (pinned in the test against live positions).
inline bool nearVisionary(AreaId area,float x,float z) {
 if(area!=kVisionaryArea) return false;
 const float dx=x-kVisionaryX,dz=z-kVisionaryZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kVisionaryMonologue=R"MONO(Wow.
Just… wow. Sometimes visionaries bring about change—and today we’re watching history get slurped into existence in real time!
One man. One bowl. Four eggs.
So revolutionary. So inspiring. People like to talk about the great minds who changed the world—Einstein bending space and time, Andy Warhol turning a soup can into high art—and they’re fine, sure, cute little footnotes. But most of all, this one guy! Because Einstein never stared down a coop and Andy Warhol didn’t have the guts to stack four soy-marinated, jammy-centered globes of pure umami into a single ceramic bowl!
Everyone else was sitting around debating rules and boundaries and "pecking orders," and he just walked in and said, "Four." Boom. Paradigm shifted. Broth reimagined. A whole civilization forced to look at a bowl and ask itself what’s actually possible when nobody’s holding the spoon back!
You don’t get breakthroughs from people playing it safe with one egg. You get them from visionaries who look at a bowl and see an empire waiting to happen.)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen. Splits only at sentence ends
// (". ", "! ", "? " and paragraph breaks); joining the pages with
// single spaces reproduces the monologue with paragraph breaks
// flattened, and every character of every sentence appears exactly
// once, in order (pinned in the test).
inline std::vector<std::string> visionaryMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kVisionaryMonologue;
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
struct VisionaryMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(visionaryMonologuePages().size()); }
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=visionaryMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kVisionarySpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // awestruck prosody to this NPC only (VoicePolicy).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kVisionarySpeaker)+": "+pageText();
 }
};
} // namespace ramen
