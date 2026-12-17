#pragma once
#include <string>
#include <vector>
#include "world.h"
namespace ramen {
// FOUR CHICKENS MONOLOGUE (Boss 2026-12-17). Marty Vale is a new
// named NPC: where Amos broke, Silas accused, and Vera worshipped,
// Marty cheers. Four feathered guards down is, to him, the
// revolution getting warmed up, and being cooked by the Golden
// Chicken was a rite of passage, not a loss. He stands on Norwich
// Street. Like Crowe, Amos, Silas, and Vera he is deliberately NOT
// a roster NPC (no NpcId, no memory record, no save state) and NOT
// a walk-up speaker: a standalone transient talk spot, repeatable,
// player-initiated, never forced. He only appears after the player
// has defeated at least four chickens, counted by sealCount
// (gameplay/boss_progress.h: defeated regional chickens, one seal
// each); before that there are not four birds down for him to
// celebrate and he is not there to prompt for.
// The monologue text below ships VERBATIM as Boss wrote it (1,049
// bytes, 180 words, 4 paragraphs), em dashes included as a Boss
// verbatim exception; do not edit, shorten, or paraphrase it.
// tests/four_chickens_monologue_tests.cpp pins its exact length
// and hash.
inline constexpr const char* kFourChickensName="Marty Vale";
inline constexpr const char* kFourChickensSpeaker="MARTY VALE";
inline constexpr AreaId kFourChickensArea=AreaId::NorwichStreet;
inline constexpr float kFourChickensX=0.f,kFourChickensZ=3.5f;
// Placement: Norwich Street south centre, clear of the machine
// shop trigger (3,3), the Antiquarian Society (0,-2), the walk-up
// corners Frank (-6.5,3.5), Molly (6.5,-3.5), Clara (-6.5,-3.5),
// and Hugo (6.5,3.5), the heritage plaque post (-4.2,4.8), and the
// film stand (5.4,3.5), so a Confirm press at his spot talks to
// him and nothing else claims it first (pinned in the test).
inline bool nearFourChickens(AreaId area,float x,float z) {
 if(area!=kFourChickensArea) return false;
 const float dx=x-kFourChickensX,dz=z-kFourChickensZ;
 return dx*dx+dz*dz<=4.f;
}
inline constexpr const char* kFourChickensMonologue=R"MONO(Hey! Look at that—this guy is actually making progress! Word on the street is he just defeated four chickens! Four of ’em! Held his ground, dodged the spurs, and took down four feathered guards right in the middle of the broth war!
Sure, okay, he was cooked by the golden chicken—I heard that part, crispy around the edges, whole ordeal—but come on! He never really had a chance there! Nobody has a chance against the golden chicken on their first boss fight! That bird is built out of pure twenty-four-karat wrath and boiling stock! Taking a hit from the golden chicken isn’t a loss—it’s a rite of passage!
And look where it’s taking us: from broth to bravery! We’re not just slurping in silence anymore. We’re standing up! We’re getting seasoned in the heat and coming out tougher!
And this won’t stop until the flock has retreated! Every last beak, every last wing, every last smug little hen back behind the coop walls where they belong! One man, four eggs, four birds down—and the revolution is just getting warmed up!)MONO";
// Paging: sentence-grouped pages of at most ~280 characters, so no
// single banner pins the screen. Splits only at sentence ends
// (". ", "! ", "? " and paragraph breaks); joining the pages with
// single spaces reproduces the monologue with paragraph breaks
// flattened, and every character of every sentence appears exactly
// once, in order (pinned in the test).
inline std::vector<std::string> fourChickensMonologuePages() {
 std::vector<std::string> sentences;
 const std::string text=kFourChickensMonologue;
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
// he will happily cheer again. Advance is player-initiated
// (Confirm at his spot); Dodge, walking away, leaving the area, or
// a disconnect ends it cleanly.
struct FourChickensMonologue {
 int page=-1;   // -1 idle, else 0-based page showing
 int owner=-1;  // listening player slot
 bool dodgeHeld=false;
 bool active() const { return page>=0; }
 int pageCount() const { return static_cast<int>(fourChickensMonologuePages().size()); }
 int advance(int player) {
  const int count=pageCount();
  if(page<0 || owner!=player) { page=0; owner=player; return page; }
  if(page+1>=count) { dismiss(); return -1; }
  return ++page;
 }
 void dismiss() { page=-1; owner=-1; }
 std::string pageText() const {
  if(page<0) return "";
  const auto pages=fourChickensMonologuePages();
  if(page>=static_cast<int>(pages.size())) return "";
  return pages[static_cast<std::size_t>(page)];
 }
 std::string bannerText() const {
  if(page<0) return "";
  return std::string("[!] ")+kFourChickensSpeaker+" (page "+std::to_string(page+1)+" of "+std::to_string(pageCount())+"):\n"+pageText()
   +"\n{Confirm} next page | {Dodge} walk away";
 }
 // Speech form: speaker prefix so the Java voice policy scopes the
 // cheering prosody to this NPC only (VoicePolicy).
 std::string speechText() const {
  if(page<0) return "";
  return std::string(kFourChickensSpeaker)+": "+pageText();
 }
};
} // namespace ramen
