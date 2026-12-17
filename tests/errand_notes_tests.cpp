// Errand notes (playability fix, 2026-12-17). Four story quests send
// the party across the city after the counter brief, and the brief
// named every stop once, in a modal. storyErrandLines repeats the open
// stops, in the brief's own words, wherever the party is. This suite
// pins:
//  - nothing shows unless an errand is under way,
//  - each line counts what is done and lists exactly the stops still
//    open (the courier's trail names only its next stop),
//  - with every stop done, the line sends the party to the counter,
//  - the Session's guide head and voice carry it away from the Market.
#include <array>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"

using namespace ramen;
using Inputs=std::array<Input,12>;

static int checks{};
static void require(bool ok,const std::string& what) { ++checks; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
static bool has(const std::string& text,const std::string& needle) { return text.find(needle)!=std::string::npos; }
static int bits(int n) { int c=0; while(n) { c+=n&1; n>>=1; } return c; }

int main() {
 // Nothing under way: no lines, whatever the marks say, while the
 // quests are not live.
 for(int m=0;m<256;m++) {
  QuestLog log; for(const int q:{kNoodleQuest,kBrothCaseQuest,kRecipeQuest,kBowlQuest}) log.marks[static_cast<std::size_t>(q)]=static_cast<std::uint8_t>(m);
  require(storyErrandLines(log).empty(),"no live quest: no errand line (marks "+std::to_string(m)+")");
  for(const int q:{kNoodleQuest,kBrothCaseQuest,kRecipeQuest,kBowlQuest}) log.stages[static_cast<std::size_t>(q)]=2;
  for(const int q:{kNoodleQuest,kBrothCaseQuest,kRecipeQuest,kBowlQuest}) log.choices[static_cast<std::size_t>(q)]=1;
  require(storyErrandLines(log).empty(),"chosen quests: no errand line");
 }
 // The Last Noodle: every sample set.
 for(int set=0;set<16;set++) {
  QuestLog log; log.stages[kNoodleQuest]=2; noodleStartCollecting(log);
  for(int k=0;k<kNoodleSampleCount;k++) if(set&(1<<k)) noodleTakeSample(log,k);
  const std::string line=storyErrandLines(log);
  const std::string tag="noodle set "+std::to_string(set);
  require(has(line,"The Last Noodle: "+std::to_string(bits(set))+" of 4 samples."),tag+": counts the samples ("+line+")");
  for(int k=0;k<kNoodleSampleCount;k++) require(has(line,kNoodleSamples[static_cast<std::size_t>(k)].where)==((set&(1<<k))==0),tag+": lists exactly the makers still to visit");
  require(has(line,"back to the counter")==(set==15),tag+": sends the party back only with every sample");
  require(line.find('\n')==std::string::npos,tag+": one line");
 }
 // The Stolen Broth: every evidence set.
 for(int set=0;set<8;set++) {
  QuestLog log; log.stages[kBrothCaseQuest]=2; brothCaseStart(log);
  for(int e=0;e<kBrothEvidenceCount;e++) if(set&(1<<e)) brothCaseTake(log,e);
  const std::string line=storyErrandLines(log);
  const std::string tag="broth set "+std::to_string(set);
  require(has(line,"The Stolen Broth: "+std::to_string(bits(set))+" of 3 leads followed."),tag+": counts the leads");
  for(int e=0;e<kBrothEvidenceCount;e++) require(has(line,kBrothEvidence[static_cast<std::size_t>(e)].lead)==((set&(1<<e))==0),tag+": lists exactly the open leads");
  require(has(line,"to the counter")==(set==7),tag+": sends the party back only with every lead");
 }
 // The Recipe of Someone Who Is Gone: every trace set.
 for(int set=0;set<16;set++) {
  QuestLog log; log.stages[kRecipeQuest]=2; recipeStartSearch(log);
  for(int t=0;t<kRecipeTraceCount;t++) if(set&(1<<t)) recipeMarkTrace(log,t);
  const std::string line=storyErrandLines(log);
  const std::string tag="recipe set "+std::to_string(set);
  require(has(line,"The Recipe of Someone Who Is Gone: "+std::to_string(bits(set))+" of 4 places found."),tag+": counts the places");
  for(int t=0;t<kRecipeTraceCount;t++) require(has(line,kRecipeTraces[static_cast<std::size_t>(t)].memory)==((set&(1<<t))==0),tag+": lists exactly the places still on the napkin");
  require(has(line,"back to the counter")==(set==15),tag+": sends the party back only with every place");
 }
 // The Ramen That Never Arrived: the trail, in order, names only its
 // next stop.
 for(int found=0;found<=kBowlSightingCount;found++) {
  QuestLog log; log.stages[kBowlQuest]=2; bowlStartTrail(log);
  for(int s=0;s<found;s++) bowlMarkSighting(log,s);
  require(bowlSightingsFound(log)==found,"the trail advances in order");
  const std::string line=storyErrandLines(log);
  const std::string tag="bowl found "+std::to_string(found);
  require(has(line,"The Ramen That Never Arrived: "+std::to_string(found)+" of 3 stops."),tag+": counts the stops");
  for(int s=0;s<kBowlSightingCount;s++) require(has(line,kBowlSightings[static_cast<std::size_t>(s)].lead)==(s==found),tag+": names only the next stop");
  require(has(line,"back to the counter")==(found==kBowlSightingCount),tag+": sends the party back at the end of the trail");
 }
 // Two errands at once: two lines, in a fixed order.
 {
  QuestLog log; log.stages[kNoodleQuest]=2; noodleStartCollecting(log); log.stages[kBowlQuest]=2; bowlStartTrail(log);
  const std::string lines=storyErrandLines(log);
  require(lines.find('\n')!=std::string::npos && lines.find("The Last Noodle")<lines.find("The Ramen That Never Arrived"),"two errands: two lines, noodle first");
 }
 // End to end: the noodle errand away from the Market.
 {
  Session s; s.opening=MarketOpening::afterOrder(); s.arena.setPresence(1); for(auto& p:s.arena.players) p.health=0;
  s.fortune.campaign=true; s.fortune.page=3; s.beginExploration(1);
  s.world.area=AreaId::Market;
  for(int i=0;i<4;i++) { Inputs in{}; in[0].connected=true; s.step(in,1); }
  require(!has(s.explorationGuideText(1),"The Last Noodle:"),"no errand, no line in the guide");
  s.quests.stages[kNoodleQuest]=2; noodleStartCollecting(s.quests); noodleTakeSample(s.quests,0);
  s.world.area=AreaId::KelleySquare;
  const std::string guide=s.explorationGuideText(1);
  require(has(guide,"The Last Noodle: 1 of 4 samples. Still to get: ") && has(guide,kNoodleSamples[1].where) && !has(guide,kNoodleSamples[0].where),"the guide names the open makers in Kelley Square");
  require(has(voiceGuideText(s,1),"The Last Noodle: 1 of 4 samples."),"voice says it too");
 }
 std::cout<<"errand_notes: "<<checks<<" checks passed\n";
 return 0;
}
