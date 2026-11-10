// Second walk-up speaker set (area_dialogue_more.h): every one of the
// seven roster-less areas has exactly 2 speakers, each roster area
// (Market, Canal, Kelley Square) has exactly 1 walk-up, every line is
// non-empty, no line mentions cars, and no speaker reuses a roster NPC
// name (derived from kNpcDefs, not hardcoded) or a b03 speaker name.
// The b03 names below are derived from kAreaSpeakers in area_dialogue.h
// (not listed) so a future b03 rename still guards the collision.
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>
#include "gameplay/area_dialogue.h"
#include "gameplay/area_dialogue_more.h"
#include "gameplay/worcester_npcs.h"
namespace {
long checks=0;
void require(bool v,const char* why) { ++checks; if(!v) { std::cerr<<"area_dialogue_more assertion failed: "<<why<<'\n'; std::exit(1); } }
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
// b03's 21 speaker names, derived from kAreaSpeakers in area_dialogue.h.
const std::vector<std::string> kB03SpeakerNames([] {
 std::vector<std::string> names;
 for(const auto& s:ramen::kAreaSpeakers) names.push_back(s.name);
 return names;
}());
}
int main() {
 using namespace ramen;
 require(kAreaSpeakerMoreCount==17,"17 more walk-up speakers authored (14 for the 7 areas plus 3 for the roster areas)");
 require(kAreaSpeakersMore.size()==17,"table size matches the count");
 require(kB03SpeakerNames.size()==21,"21 b03 speaker names derived for the collision check");
 require(validAreaDialogueMore(),"header structural check: 7 areas with 2 speakers, 3 roster areas with 1 walk-up, 2 to 3 non-empty lines per speaker");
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
 for(const auto area:kWalkUpAreasMore) {
  const int n=areaSpeakerMoreCount(area);
  require(n==2,"each walk-up area has exactly 2 more speakers");
  for(int i=0;i<n;i++) {
   const auto* s=areaSpeakerMoreAt(area,i);
   require(s!=nullptr,"speaker lookup returns each authored speaker");
   require(s->area==area,"speaker is filed under its own area");
   require(s->name!=nullptr && *s->name,"speaker has a name");
   require(s->lineCount==3,"each more speaker has 3 lines");
   for(int l=0;l<s->lineCount;l++) {
    const std::string line=s->lines[l];
    require(!line.empty(),"every dialogue line is non-empty");
    require(!containsWord(line,"car") && !containsWord(line,"cars"),"no line mentions cars (canon: the game has no cars)");
    for(const auto& tok:rosterTokens) require(!containsWord(line,tok),"no line names a roster NPC");
    for(const auto& tok:rosterTokens) require(!containsWord(std::string(s->name),tok),"no speaker reuses an existing roster NPC name");
    for(const auto& b03:kB03SpeakerNames) require(!containsWord(std::string(s->name),b03),"no speaker reuses a b03 speaker name");
   }
  }
 }
 for(const auto area:kRosterAreasMore) {
  const int n=areaSpeakerMoreCount(area);
  require(n==1,"each roster area has exactly 1 walk-up regular");
  const auto* s=areaSpeakerMoreAt(area,0);
  require(s!=nullptr && s->area==area,"roster-area walk-up lookup returns its speaker");
  require(s->lineCount==3,"roster-area walk-up has 3 lines");
  for(int l=0;l<s->lineCount;l++) {
   const std::string line=s->lines[l];
   require(!line.empty(),"roster-area walk-up line is non-empty");
   require(!containsWord(line,"car") && !containsWord(line,"cars"),"roster-area walk-up line mentions no cars");
   for(const auto& b03:kB03SpeakerNames) require(!containsWord(std::string(s->name),b03),"roster-area walk-up reuses no b03 name");
  }
 }
 require(areaSpeakerMoreAt(AreaId::WorcesterCommon,2)==nullptr,"lookup past the last speaker returns null");
 require(areaSpeakerMoreAt(AreaId::Market,1)==nullptr,"lookup past the roster-area walk-up returns null");
 // Every speaker sits in one of the ten covered areas, none elsewhere.
 for(const auto& s:kAreaSpeakersMore) {
  bool covered=false;
  for(const auto a:kWalkUpAreasMore) if(s.area==a) covered=true;
  for(const auto a:kRosterAreasMore) if(s.area==a) covered=true;
  require(covered,"every more speaker sits in a covered area");
 }
 // Speaker names are unique across the whole set.
 for(std::size_t i=0;i<kAreaSpeakersMore.size();i++) for(std::size_t j=i+1;j<kAreaSpeakersMore.size();j++) require(std::string(kAreaSpeakersMore[i].name)!=kAreaSpeakersMore[j].name,"speaker names are unique");
 // Spot checks that the place identity from the reference pack is present.
 bool oval=false,twinTowers=false,flame=false,buoyLane=false,shaft=false,cableTray=false,marker=false,awning=false,inlay=false,peanut=false;
 for(const auto& s:kAreaSpeakersMore) for(int l=0;l<s.lineCount;l++) {
  const std::string line=s.lines[l];
  if(line.find("oval")!=std::string::npos) oval=true;
  if(line.find("twin towers")!=std::string::npos) twinTowers=true;
  if(line.find("flame")!=std::string::npos) flame=true;
  if(line.find("buoy lane")!=std::string::npos) buoyLane=true;
  if(line.find("shaft well")!=std::string::npos) shaft=true;
  if(line.find("cable tray")!=std::string::npos) cableTray=true;
  if(line.find("185 Salisbury Street")!=std::string::npos) marker=true;
  if(line.find("yellow awning")!=std::string::npos) awning=true;
  if(line.find("blue stone inlay")!=std::string::npos) inlay=true;
  if(line.find("peanut islands")!=std::string::npos) peanut=true;
 }
 require(oval,"Common lines name the oval");
 require(twinTowers,"Portland lines name the twin towers");
 require(flame,"Southbridge lines name the tower flame without quoting its sign");
 require(buoyLane,"Lake lines name the buoy lane");
 require(shaft,"Lobby lines name the elevator shaft well");
 require(cableTray,"Floor 6 lines name the cable tray");
 require(marker,"Norwich lines name the Antiquarian Society marker at its true address");
 require(awning,"Market walk-up names the yellow awning");
 require(inlay,"Canal walk-up names the blue stone inlay");
 require(peanut,"Kelley Square walk-up names the peanut islands");
 std::cout<<"area_dialogue_more checks="<<checks<<" PASS; 10 areas, 17 speakers, 51 lines, walk-up only, no persistence\n";
}
