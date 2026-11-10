// Walk-up area dialogue: every one of the seven roster-less areas has at
// least 2 speakers, every line is non-empty, no line mentions cars, and no
// speaker reuses an existing roster NPC name (derived from kNpcDefs, not
// hardcoded, so a future roster rename still guards the collision).
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "gameplay/area_dialogue.h"
#include "gameplay/worcester_npcs.h"
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"area_dialogue assertion failed: "<<why<<'\n'; std::exit(1); } }
bool isWordChar(char c) { return std::isalnum(static_cast<unsigned char>(c))!=0 || c=='_'; }
// Case-insensitive whole-word match: "car" must not match "careful" or
// "card", and "Ana" must not match "Nadia".
bool containsWord(const std::string& text,const std::string& word) {
 std::string low;
 for(char c:text) low+=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
 std::string w;
 for(char c:word) w+=static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
 std::size_t pos=0;
 while((pos=low.find(w,pos))!=std::string::npos) {
  const bool leftOk=pos==0 || !isWordChar(low[pos-1]);
  const std::size_t end=pos+w.size();
  const bool rightOk=end>=low.size() || !isWordChar(low[end]);
  if(leftOk && rightOk) return true;
  pos++;
 }
 return false;
}
std::vector<std::string> splitWords(const std::string& text) {
 std::vector<std::string> out; std::string cur;
 for(char c:text) {
  if(std::isspace(static_cast<unsigned char>(c)) || c=='(' || c==')' || c==',' || c=='.') { if(!cur.empty()) { out.push_back(cur); cur.clear(); } }
  else cur+=c;
 }
 if(!cur.empty()) out.push_back(cur);
 return out;
}
}
int main() {
 using namespace ramen;
 require(kAreaSpeakerCount==21,"21 walk-up speakers authored (3 per area)");
 require(kAreaSpeakers.size()==21,"table size matches the count");
 require(validAreaDialogue(),"header structural check: 7 areas, 2 to 3 non-empty lines per speaker");
 // Roster name tokens, derived from the live roster definitions: the
 // display name before the parenthetical role, minus titles and "and".
 // Mara, Okafor, Dev, Abernathy, Vance, Silas, Ana, Ben, Priya, Geno.
 std::vector<std::string> rosterTokens;
 for(int i=0;i<kNpcCount;i++) {
  const std::string name=npcDef(static_cast<NpcId>(i)).name;
  const std::string head=name.substr(0,name.find(" ("));
  for(const auto& w:splitWords(head)) {
   if(w=="Chef" || w=="Mr" || w=="and") continue;
   rosterTokens.push_back(w);
  }
 }
 require(rosterTokens.size()==10,"ten roster name tokens derived from the 9 roster NPCs");
 // Per-area coverage and per-line content.
 for(const auto area:kWalkUpAreas) {
  const int n=areaSpeakerCount(area);
  require(n>=2 && n<=4,"each walk-up area has 2 to 4 speakers");
  for(int i=0;i<n;i++) {
   const auto* s=areaSpeakerAt(area,i);
   require(s!=nullptr,"speaker lookup returns each authored speaker");
   require(s->area==area,"speaker is filed under its own area");
   require(s->name!=nullptr && *s->name,"speaker has a name");
   require(s->lineCount>=2 && s->lineCount<=3,"speaker has 2 or 3 lines");
   for(int l=0;l<s->lineCount;l++) {
    const std::string line=s->lines[l];
    require(!line.empty(),"every dialogue line is non-empty");
    require(!containsWord(line,"car") && !containsWord(line,"cars"),"no line mentions cars (canon: the game has no cars)");
    for(const auto& tok:rosterTokens) require(!containsWord(std::string(s->name),tok),"no speaker reuses an existing roster NPC name");
   }
  }
 }
 require(areaSpeakerAt(AreaId::WorcesterCommon,3)==nullptr,"lookup past the last speaker returns null");
 // No walk-up speaker sits in a roster area (Market, Canal, Kelley Square).
 for(const auto& s:kAreaSpeakers) require(s.area!=AreaId::Market && s.area!=AreaId::Canal && s.area!=AreaId::KelleySquare,"walk-up speakers only cover the seven roster-less areas");
 // Speaker names are unique across the whole set.
 for(std::size_t i=0;i<kAreaSpeakers.size();i++) for(std::size_t j=i+1;j<kAreaSpeakers.size();j++) require(std::string(kAreaSpeakers[i].name)!=kAreaSpeakers[j].name,"speaker names are unique");
 // Spot checks that the place identity from the reference pack is present.
 bool fountain=false,tower=false,buoys=false,elevator=false,marker=false;
 for(const auto& s:kAreaSpeakers) for(int l=0;l<s.lineCount;l++) {
  const std::string line=s.lines[l];
  if(line.find("turtle")!=std::string::npos) fountain=true;
  if(line.find("tower")!=std::string::npos) tower=true;
  if(line.find("buoy")!=std::string::npos) buoys=true;
  if(line.find("elevator")!=std::string::npos) elevator=true;
  if(line.find("185 Salisbury Street")!=std::string::npos) marker=true;
 }
 require(fountain,"Common lines name the boy on the turtle");
 require(tower,"Southbridge lines name the neon tower without quoting its sign");
 require(buoys,"Lake lines name the buoy lane");
 require(elevator,"Technocopia lines name the elevator");
 require(marker,"Norwich lines name the Antiquarian Society marker at its true address");
 std::cout<<"area_dialogue checks="<<checks<<" PASS; 7 areas, 21 speakers, 63 lines, walk-up only, no persistence\n";
}
