#pragma once
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// AJITAMA OR DEATH MONOLOGUE (Boss 2026-12-17). Marisol Vega is
// a new named NPC: where Amos broke, Silas accused, Vera
// worshipped, and Marty cheered, Marisol revolts. Four chickens
// down means, to her, the famine of ajitama is over and abundance
// is a demand, not a hope. She stands on Portland Street. Like
// Crowe, Amos, Silas, Vera, and Marty she is deliberately NOT a
// roster NPC (no NpcId, no memory record, no save state) and NOT
// a walk-up speaker: a standalone transient talk spot, repeatable,
// player-initiated, never forced. She only appears after the
// player has defeated at least four chickens, counted by
// sealCount (gameplay/boss_progress.h: defeated regional
// chickens, one seal each); before that there is no revolution
// for her to declare and she is not there to prompt for. At
// eight defeated chickens she disappears (Boss continuity
// 2026-12-17): the Golden Chicken ripped her apart with a black
// hole, as Walter Pruitt recounts in the eight chickens
// monologue, so she stands only from four to seven seals.
// The monologue text below ships VERBATIM as Boss wrote it (441
// bytes, 82 words, 3 paragraphs), em dashes included as a Boss
// verbatim exception; do not edit, shorten, or paraphrase it.
// tests/ajitama_or_death_monologue_tests.cpp pins its exact
// length and hash.
inline constexpr const char* kAjitamaOrDeathName="Marisol Vega";
inline constexpr const char* kAjitamaOrDeathSpeaker="MARISOL VEGA";
inline constexpr AreaId kAjitamaOrDeathArea=AreaId::PortlandStreet;
inline constexpr float kAjitamaOrDeathX=0.f,kAjitamaOrDeathZ=3.5f;
// Placement: Portland Street south centre, clear of the walk-up
// speakers Sal (-3.5,0), Denise (0,-3.5), Walt (6.5,3.5),
// Bea (-6.5,-3.5), and Ray (-6.5,3.5), the Ledger Office (-5,2),
// the rail platform (5,2), the Lantern House (-5,-2), the
// Salisbury Mansion marker (2,-2), and Union Station (5,-2), so a
// Confirm press at her spot talks to her and nothing else claims
// it first (pinned in the test).
inline bool nearAjitamaOrDeath(AreaId area,float x,float z) {
 if(area!=kAjitamaOrDeathArea) return false;
 const float dx=x-kAjitamaOrDeathX,dz=z-kAjitamaOrDeathZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kAjitamaOrDeathMonologue=R"MONO(Look at what one man did with a single bowl—he didn’t just eat, he woke us up!
We have scraped by long enough! Half an egg here, a rationed yolk there, bowing our heads over thin broth while the coop hoards the gold! Well, no more! The famine of ajitama is over!
We’re done begging for crumbs on the edge of the bowl! From this day forward, every bowl, every simmer, every table stands for abundance—give us ajitama or give us death!)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen. Splits only at sentence ends
// (". ", "! ", "? " and paragraph breaks); joining the pages with
// single spaces reproduces the monologue with paragraph breaks
// flattened, and every character of every sentence appears exactly
// once, in order (pinned in the test).
inline std::vector<std::string> ajitamaOrDeathMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kAjitamaOrDeathMonologue;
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
// she will happily declare again. Advance is player-initiated
// (Confirm at his spot); Dodge, walking away, leaving the area, or
// a disconnect ends it cleanly.
struct AjitamaOrDeathMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(ajitamaOrDeathMonologuePages().size()); }
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=ajitamaOrDeathMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kAjitamaOrDeathSpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // cheering prosody to this NPC only (VoicePolicy).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kAjitamaOrDeathSpeaker)+": "+pageText();
 }
};
} // namespace ramen
