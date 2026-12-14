#pragma once
#include <cmath>
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// CRAZY NPC MONOLOGUE (Boss 2026-12-14). Professor Anselm Crowe is a
// new named NPC: a former broth mathematician in the Canal District
// who delivers Boss's verbatim monologue on the four-ajitama order,
// in the Humanity's Last Bowl nihilist register, at full volume.
// He is deliberately NOT a roster NPC (no NpcId, no memory record, no
// save state) and NOT a walk-up speaker (the 38-speaker tables and
// their pinned counts are untouched): a standalone transient talk
// spot, repeatable, player-initiated, never forced. The monologue
// text below ships VERBATIM as Boss wrote it (3,212 characters, 515
// words, 4 paragraphs); do not edit, shorten, or paraphrase it.
// tests/crazy_npc_monologue_tests.cpp pins its exact length and hash.
inline constexpr const char* kCrazyNpcName="Professor Anselm Crowe";
inline constexpr const char* kCrazyNpcSpeaker="ANSELM CROWE";
inline constexpr AreaId kCrazyNpcArea=AreaId::Canal;
inline constexpr float kCrazyNpcX=-1.f,kCrazyNpcZ=-3.5f;
// Placement: Canal south walk, clear of Dev (-3,0), Priya (0,2),
// Vance (3,2), Irene the walk-up (2,-3.5), the pressure house
// (5,-2), the broth lab (-5,-2), the canal marker (-5,2), and both
// gates, so a Confirm press at his spot talks to him and nothing
// else claims it first (pinned in the test against live positions).
inline bool nearCrazyNpc(AreaId area,float x,float z) {
 if(area!=kCrazyNpcArea) return false;
 const float dx=x-kCrazyNpcX,dz=z-kCrazyNpcZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kCrazyNpcMonologue=R"MONO(Listen, you ambulatory broth accident, you ambulatory proof that entropy is not merely a thermodynamic principle but an active, cackling agent with a preference for irony. I was once the sort of man who could derive the trajectory of a civilization from the viscosity of a single tonkotsu emulsion and the particular shade of oxidation on a chef's knife. I solved problems the way other men solved crosswords. Then a single man walked in, ordered four ajitama in one bowl, and the problems solved me. Now I am reduced to this: a mouth that still remembers the difference between anaphora and epistrophe while the sky turns to feathers and the rest of the apparatus has elected to practice applied nihilism as a contact sport.
Your best recourse, which is to say the only recourse that does not require the further expenditure of hope humanity no longer possesses, is to abandon the entire premise of continued interspecies cooperation. Hope is not a strategy. Hope is the residual chemical byproduct of a prefrontal cortex that has not yet registered the score. The score is that one man demanded four marinated casualties bobbing in a solitary basin of pork collagen, thereby voiding the ancient, unspoken armistice between mankind and the poultry kingdom. The chickens have descended, and they are not your livestock. They are an eternal, airborne concentration of hollow bones, serrated beaks, and generational grievance. Commence the counter-assault at the earliest practical hour, preferably before the roosters finish crowing and thereby achieve the temporary illusion of air superiority. Do not wait for a precipitating incident. The precipitating incident was egg number four sliding beneath the nori.
Once the immediate kinetic phase has concluded, and assuming you retain both the inclination and the necessary dentition, conclude the day with unstrained grease-trap sediment and pulverized eggshells. This is not metaphor. This is not a literary flourish. This is the logical terminus of a closed system in which every higher-order culinary value has been demonstrated, by empirical observation and by the simple arithmetic of four yolks in one bowl, to be a temporary accounting fiction. The material is locally available, requires no supply chain, and constitutes the final, unambiguous statement that the organism has ceased to negotiate with the menu. It is, in the strictest sense, a digestive act of resignation.
I do not recommend this course because I believe it will improve outcomes. Outcomes were settled the instant a grown man looked across a counter and revoked his species' right to peace for a grotesque surplus of jammy yolks. I recommend it because the alternative is to spend the remaining daylight hours refining apologies that will be interrupted by a descending Rhode Island Red who decided, earlier than you, that the food chain was a temporary convenience rather than a binding constraint. You may, of course, continue to debate the finer points of reasonable toppings while the storefront window is still intact. That debate will not survive contact with the first flock that has already performed the calculation and found the residual value of human survival to be negative.)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen for minutes. Splits only at sentence
// ends (". " and paragraph breaks); joining the pages with single
// spaces reproduces the monologue with paragraph breaks flattened,
// and every character of every sentence appears exactly once, in
// order (pinned in the test).
inline std::vector<std::string> crazyNpcMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kCrazyNpcMonologue;
 std::size_t start=0;
 for(std::size_t i=0;i<text.size();i++) {
  const bool paraBreak=text[i]=='\n';
  const bool sentenceEnd=text[i]=='.' && i+1<text.size() && (text[i+1]==' ' || text[i+1]=='\n');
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
// he will happily rant again. Advance is player-initiated (Confirm
// at his spot); Dodge, walking away, leaving the area, or a
// disconnect ends it cleanly.
struct CrazyNpcMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(crazyNpcMonologuePages().size()); }
 // Start or advance. Returns the page now showing, or -1 when the
 // advance past the last page ends the rant (repeatable: the next
 // talk starts again at page one).
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=crazyNpcMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 // Banner form: shape/symbol/text header with page position, the
 // verbatim page, and the advance/dismiss affordance. The header
 // and footer are chrome; the page between them is Boss's text.
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kCrazyNpcSpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // angry prosody to this NPC only (VoicePolicy.characterPitch/Rate).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kCrazyNpcSpeaker)+": "+pageText();
 }
};
} // namespace ramen
