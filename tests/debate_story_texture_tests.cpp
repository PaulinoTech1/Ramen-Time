// Debate and story texture (autonomous refinement, 2026-12-09):
// the city argues with itself, and the argument cannot be mashed.
// Ajitama lore audit: every covered area carries two different
// opinions, lines are rumor rather than exposition, late codas are
// not pure gratitude, and canon (four ajitama, no rival "best" or
// "number one" claim outside Geno's counters) holds. Debate audit:
// the rewarded argument is not the default cursor path, evidence
// order does not mirror position order, and every mismatched
// support collapses with a rebuttal in the opposing team's voice.
#include <array>
#include <cstdlib>
#include <iostream>
#include <set>
#include <string>
#include "gameplay/session.h"
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const char* f) { return s.find(f)!=std::string::npos; }
static std::array<Input,12> inputWith(bool interact,float z=0.f) {
 std::array<Input,12> in{}; in[0].connected=true; in[0].interact=interact; in[0].z=z; return in;
}
// Drive the modal to a chosen position and support; returns outcome.
static DebateOutcome argue(int position,int support,Debate& d) {
 d.begin();
 d.step(inputWith(false),1,7);
 for(int i=0;i<position;i++) { d.step(inputWith(false,1.f),1,7); d.step(inputWith(false),1,7); }
 d.step(inputWith(true),1,7); // argue the position
 d.step(inputWith(false),1,7);
 for(int i=0;i<support;i++) { d.step(inputWith(false,1.f),1,7); d.step(inputWith(false),1,7); }
 return d.step(inputWith(true),1,7); // present the evidence
}
int main() {
 // --- Ajitama lore: coverage and diversity on main ---
 // 24 speakers over all 12 areas (Shrewsbury Street and Elm Park
 // speakers landed with the in-world pass).
 require(validAjitamaLore(),"ajitama lore table is structurally valid");
 int perOpinion[4]={}; int perName[5]={};
 std::set<std::string> codas;
 for(const auto& e:kAjitamaLore) {
  perOpinion[static_cast<int>(e.opinion)]++;
  perName[static_cast<int>(e.eventName)]++;
  require(codas.insert(e.mid).second,"every mid coda is distinct");
  require(codas.insert(e.late).second,"every late coda is distinct");
  require(std::string(e.mid)!=e.late,"mid and late codas differ per speaker");
 }
 for(int o=0;o<4;o++) require(perOpinion[o]==6,"six speakers per opinion");
 require(perName[static_cast<int>(AjitamaEventName::ShellShock)]==10,"Shell Shock 10/24 plurality, under half (Boss 2026-12-15)");
 require(perName[static_cast<int>(AjitamaEventName::HumanitysLastBowl)]==2,"the nihilist name stays rarest at 2/24");
 // No covered area argues with one voice: its two speakers differ.
 for(int a=0;a<12;a++) {
  int seen=-1; int count=0;
  for(const auto& e:kAjitamaLore) if(static_cast<int>(e.area)==a) {
   count++;
   require(seen<0 || seen!=static_cast<int>(e.opinion),"each area carries two different opinions");
   seen=static_cast<int>(e.opinion);
  }
  require(count==2,"two lore speakers per covered area");
 }
 // Rumor form, not exposition: every line blames a person heard
 // about, and none lectures like a wiki entry.
 const char* rumor[]={"guy","man ","Man ","fellow","greedy","somebody","Somebody","someone","Someone","people call"};
 const char* exposition[]={"as you know","legend says","long ago","it is said","the prophecy","in ancient times"};
 int fourCount=0;
 for(const auto& e:kAjitamaLore) {
  const std::string line=e.line;
  bool rumorForm=false;
  for(const char* r:rumor) rumorForm=rumorForm||has(line,r);
  require(rumorForm,"every lore line is rumor about a person, not a lecture");
  for(const char* x:exposition) require(!has(line,x),"no lore line uses exposition framing");
  if(has(line,"four")||has(line,"Four")) fourCount++;
  // Boast correction: no lore speaker claims best / number one;
  // that ground is Geno's counters only.
  require(!has(line,"number one") && !has(line,"Number one"),"no lore line claims number one");
  require(!has(line,"the best"),"no lore line claims the best");
 }
 require(fourCount>=12,"four ajitama is canon in the majority of lines");
 // Late codas are not all gratitude: unease, cost, and caution
 // markers ride the majority of them.
 const char* caution[]={"nervous","watching","sorry","cost","alarming","endure","crack","head","fame","footprints","funeral","gossip","expect","wake","scares","rule to break","composition","panic"};
 int cautious=0;
 for(const auto& e:kAjitamaLore) {
  bool marked=false;
  for(const char* c:caution) marked=marked||has(e.late,c);
  if(marked) cautious++;
 }
 require(cautious>=10,"late reactions are not pure gratitude");
 // --- Debate: reasoning cannot be mashed ---
 require(validDebate(),"debate evidence remains a bijection");
 require(!(kDebateCorrectSupport[0]==0 && kDebateCorrectSupport[1]==1 && kDebateCorrectSupport[2]==2),
         "evidence order does not mirror position order");
 {
  // Mash Confirm from the opening cursor: position 0, support 0.
  // That must not reach the rewarded outcome.
  Debate d; const DebateOutcome r=argue(0,0,d);
  require(r!=DebateOutcome::Resolved,"confirm-mashing does not win the debate");
 }
 const std::array<const char*,3> positions{{
  "The restriction is unjustified: no harm was established",
  "The restriction is reasonable: almost nobody needs four",
  "The chickens are the problem"}};
 std::set<std::string> rebuttals;
 for(int p=0;p<3;p++) {
  int resolved=0;
  for(int s=0;s<3;s++) {
   Debate d; const DebateOutcome r=argue(p,s,d);
   if(s==kDebateCorrectSupport[static_cast<std::size_t>(p)]) {
    require(r==DebateOutcome::Resolved,"the matching evidence resolves the argument");
    resolved++;
   } else {
    require(r==DebateOutcome::Collapsed,"mismatched evidence collapses the argument");
    const std::string text=d.text(positions);
    require(has(text,"falls apart"),"collapse notice still reads as a collapse");
    require(has(text,"team"),"collapse is answered in a team's voice, not generic exposition");
    require(!has(text,kDebateEvidence[static_cast<std::size_t>(kDebateCorrectSupport[static_cast<std::size_t>(p)])]),
            "the rebuttal does not hand over the correct evidence");
    require(rebuttals.insert(text).second,"every mismatch gets its own rebuttal");
   }
  }
  require(resolved==1,"exactly one support resolves each position");
 }
 require(rebuttals.size()==6,"six distinct rebuttals for six mismatches");
 std::cout<<"debate_story_texture: "<<checks<<" checks passed\n";
}
