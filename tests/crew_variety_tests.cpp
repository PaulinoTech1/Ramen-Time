// Crew line variety (2026-12-18): with two crew members each spoke one
// victory line and one wipe line all campaign, so the same sentence came
// back on every other seal. Each identity now has three victory and three
// wipe lines; the speaker still rotates by seed, and the line moves on
// once every crew member has spoken.
#include <iostream>
#include <set>
#include <string>
#include "gameplay/crew_voice.h"
using namespace ramen;
static int failures=0, checks=0;
static void require(bool ok,const std::string& msg) { ++checks; if(!ok) { ++failures; std::cout<<"FAIL: "<<msg<<"\n"; } }
int main() {
 // Variant 0 is the original line for every moment.
 for(auto m:{CrewMoment::Victory,CrewMoment::Wipe,CrewMoment::Arrival,CrewMoment::Counter})
  for(int slot=0;slot<12;slot++) require(std::string(crewMomentLine(m,slot,0))==crewMomentLine(m,slot),"variant 0 is the original line");
 // Arrival and Counter keep one line.
 for(auto m:{CrewMoment::Arrival,CrewMoment::Counter})
  for(int slot=0;slot<12;slot++) for(int v=1;v<3;v++) require(std::string(crewMomentLine(m,slot,v))==crewMomentLine(m,slot),"arrival and counter keep one line");
 // Victory and Wipe: 3 distinct lines per identity, 72 distinct overall,
 // none shared with any other moment, no em dashes, short enough to read.
 std::set<std::string> all;
 for(auto m:{CrewMoment::Arrival,CrewMoment::Counter}) for(int slot=0;slot<12;slot++) all.insert(crewMomentLine(m,slot));
 for(auto m:{CrewMoment::Victory,CrewMoment::Wipe})
  for(int slot=0;slot<12;slot++) for(int v=0;v<3;v++) {
   const std::string line=crewMomentLine(m,slot,v);
   require(!line.empty(),"every variant has a line");
   require(all.insert(line).second,"no variant is shared: "+line);
   require(line.find("\xE2\x80\x94")==std::string::npos,"no em dashes: "+line);
   require(line.size()<=80,"fits on one HUD line: "+line);
  }
 require(all.size()==96,"96 distinct crew lines (72 victory/wipe + 24 arrival/counter)");
 // Variant wraps and tolerates negatives.
 require(std::string(crewMomentLine(CrewMoment::Victory,1,3))==crewMomentLine(CrewMoment::Victory,1,0),"variant 3 wraps to 0");
 require(std::string(crewMomentLine(CrewMoment::Victory,1,-1))==crewMomentLine(CrewMoment::Victory,1,2),"variant -1 wraps to 2");
 require(std::string(crewMomentLine(CrewMoment::Victory,12,1)).empty(),"bad slot is empty");
 // Two crew (Theo, Wren): the 14 seals read Theo/Wren in turn, and no
 // line comes back within six wins.
 const unsigned crew=6u;
 std::string prev[6];
 for(int seed=0;seed<14;seed++) {
  const std::string t=crewMomentText(CrewMoment::Victory,crew,seed);
  require(t.rfind(seed%2==0?"Theo: ":"Wren: ",0)==0,"speaker rotates: "+t);
  for(int back=1;back<6 && back<=seed;back++) require(prev[(seed-back)%6]!=t,"no repeat within six wins: "+t);
  prev[seed%6]=t;
 }
 require(crewMomentText(CrewMoment::Victory,crew,0)==crewMomentText(CrewMoment::Victory,crew,6),"cycle of six");
 require(crewMomentText(CrewMoment::Victory,crew,0)=="Theo: That is how you close a kitchen. Clean plates, everyone standing.","seed 0 reads the original Theo line");
 require(crewMomentText(CrewMoment::Victory,crew,2)=="Theo: Wipe the counter, stack the stools. We earned the quiet.","seed 2 reads Theo's second line");
 // Wipes rotate the same way and keep the honest rule.
 std::set<std::string> wipes;
 for(int seed=0;seed<6;seed++) { const auto t=crewMomentText(CrewMoment::Wipe,crew,seed); require(t.find("No progress was lost.")!=std::string::npos,"wipe keeps the rule"); wipes.insert(t); }
 require(wipes.size()==6,"six distinct wipe lines over six losses");
 // One crew member: every win moves to the next line.
 const unsigned one=1u<<5; // Pax
 require(crewMomentText(CrewMoment::Victory,one,0)!=crewMomentText(CrewMoment::Victory,one,1),"solo crew: consecutive wins differ");
 require(crewMomentText(CrewMoment::Victory,one,0)==crewMomentText(CrewMoment::Victory,one,3),"solo crew: cycle of three");
 // Negative seed stays safe.
 require(!crewMomentText(CrewMoment::Victory,crew,-1).empty(),"negative seed speaks");
 require(crewMomentText(CrewMoment::Victory,0u,3).empty(),"no crew stays silent");
 std::cout<<(checks-failures)<<"/"<<checks<<" PASS\n";
 return failures?1:0;
}
