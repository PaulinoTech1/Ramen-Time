#pragma once
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// EGG PREACHER MONOLOGUE (Boss 2026-12-17). Brother Amos Tally is a
// new named NPC: for thirty years he preached that four ajitama was
// a mathematical impossibility and drew the proofs on grease-stained
// napkins. The protagonist ordering four broke him, and his sermon
// now names the real rationers: the chickens, holding civilization
// hostage behind a beak. He stands on the Kelley Square peanut
// islands preaching at traffic and hens alike. Like Professor
// Anselm Crowe he is deliberately NOT a roster NPC (no NpcId, no
// memory record, no save state) and NOT a walk-up speaker: a
// standalone transient talk spot, repeatable, player-initiated,
// never forced. He only appears after the opening four-egg order
// has resolved (opening victory or a defeat), because before that
// order his sermon has not happened yet. The monologue text below
// ships VERBATIM as Boss wrote it (1,051 bytes, 168 words, 5
// paragraphs), em dashes and the "(Whispering, eyes locked on the
// hens)" stage direction included as a Boss verbatim exception; do
// not edit, shorten, or paraphrase it.
// tests/egg_preacher_monologue_tests.cpp pins its exact length and
// hash.
inline constexpr const char* kEggPreacherName="Brother Amos Tally";
inline constexpr const char* kEggPreacherSpeaker="AMOS TALLY";
inline constexpr AreaId kEggPreacherArea=AreaId::KelleySquare;
inline constexpr float kEggPreacherX=-3.f,kEggPreacherZ=3.5f;
// Placement: Kelley Square south-west, clear of Otis the walk-up
// (0,3.5), Ana and Ben (0,0), the pork house (-5,-2), the library
// stacks (3,-3), the three-decker plaque (2,2), Wojtek's pantry
// window (1,-6), and both gates, so a Confirm press at his spot
// talks to him and nothing else claims it first (pinned in the
// test against live positions).
inline bool nearEggPreacher(AreaId area,float x,float z) {
 if(area!=kEggPreacherArea) return false;
 const float dx=x-kEggPreacherX,dz=z-kEggPreacherZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kEggPreacherMonologue=R"MONO(Four ajitama in one bowl. And the sky didn’t fall. The broth didn’t boil dry. Reality just sat there and took it.
For thirty years I preached that four was a mathematical impossibility—an asymptotic wall in the laws of ramen nature! I drew proofs on grease-stained napkins, swore the geometry of a bowl couldn’t bear a fourth amber yolk without collapsing the universe! I trusted the numbers. I trusted the math.
And then he orders four—and the eternal peace is gone. The equilibrium of the entire world just shattered on contact! No siren, no lightning strike—just quiet, catastrophic structural failure of everything we held sacred!
Because it wasn’t the math! (Whispering, eyes locked on the hens) The math didn’t stop him. The universe didn’t care. It was them—the chickens—rationing the jammy centers all along, holding the whole delicate balance of civilization hostage behind a beak while I bowed to a lie!
We weren’t living in harmony. We were living under a feathered extortion ring—and the equilibrium just snapped.)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen. Splits only at sentence ends
// (". ", "! ", "? " and paragraph breaks); joining the pages with
// single spaces reproduces the monologue with paragraph breaks
// flattened, and every character of every sentence appears exactly
// once, in order (pinned in the test).
inline std::vector<std::string> eggPreacherMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kEggPreacherMonologue;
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
// he will happily preach again. Advance is player-initiated
// (Confirm at his spot); Dodge, walking away, leaving the area, or
// a disconnect ends it cleanly.
struct EggPreacherMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(eggPreacherMonologuePages().size()); }
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=eggPreacherMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kEggPreacherSpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // preacher prosody to this NPC only (VoicePolicy).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kEggPreacherSpeaker)+": "+pageText();
 }
};
} // namespace ramen
