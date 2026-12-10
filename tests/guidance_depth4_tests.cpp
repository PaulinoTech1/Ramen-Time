// Guidance depth pass 4: direction agreement on the surfaces depth 3
// did not sweep. The spoken map summary must agree with the map text
// destination line (here, unvisited, and visited-but-no-visited-route
// destinations are stated, never silent, and an district is unvisited is
// never named), and suite mode must not leak campaign directions: the
// guide goal names the suite step, so the scooter pointer, ground
// arrow, and map default destination must not point at the campaign
// objective underneath it.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/voice_text.h"
#define HEAP_SESSION(name) auto name##Storage=std::make_unique<Session>(); Session& name=*name##Storage
static int checks{};
static void require(bool ok,const char* what) { ++checks; if(!ok) { std::cerr<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static bool has(const std::string& s,const std::string& frag) { return s.find(frag)!=std::string::npos; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.world.enter(presence);
 s.world.area=area;
}
int main() {
 // Spoken map, objective destination unvisited: the first seal waits
 // in the Canal District, unvisited from a fresh Market. The map text
 // states the unvisited destination with its first hop and never
 // names it; the spoken summary must say the same, not fall silent.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market); s.progress.openingVictory=true;
  require(s.mapDestinationEffective()==AreaId::Canal,"objective destination is the Canal");
  require((s.world.visited&(1u<<static_cast<unsigned>(AreaId::Canal)))==0,"Canal unvisited");
  const std::string voice=voiceMapText(s);
  require(has(voice,"district is unvisited"),"spoken map states the unvisited destination");
  require(has(voice,"east gate"),"spoken map names the first hop gate");
  require(!has(voice,"Canal"),"spoken map never names the district is unvisited");
 }
 // Spoken map, destination here: the map text states it, so does voice.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal); s.progress.openingVictory=true;
  s.world.visited|=(1u<<static_cast<unsigned>(AreaId::Canal));
  require(s.mapDestinationEffective()==AreaId::Canal,"destination is here");
  require(has(voiceMapText(s),"you are here"),"spoken map states destination here");
 }
 // Spoken map, visited destination with no visited-street route: from
 // the Market to a visited Elm Park through unvisited streets. Voice
 // mirrors the map text wording and first hop.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market); s.progress.openingVictory=true;
  s.world.visited|=(1u<<static_cast<unsigned>(AreaId::ElmPark));
  s.map.destination=AreaId::ElmPark;
  const std::string voice=voiceMapText(s);
  require(has(voice,"No visited-street route to Elm Park"),"spoken map states no visited-street route");
  require(has(voice,"east gate"),"spoken map names the first hop toward Elm Park");
 }
 // Spoken map from the Technocopia interiors toward an unvisited
 // objective: the first hop is the exit, as the guide and map text say.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaResearch); s.progress.openingVictory=true;
  s.world.visited|=(1u<<static_cast<unsigned>(AreaId::TechnocopiaResearch));
  const std::string voice=voiceMapText(s);
  require(has(voice,"district is unvisited"),"interior spoken map states the unvisited destination");
  require(has(voice,"elevator to the lobby"),"interior spoken map names the elevator hop");
  require(!has(voice,"Canal"),"interior spoken map never names the district is unvisited");
 }
 // Suite mode: the guide goal is the suite step. No campaign scooter
 // pointer under it, no campaign ground arrow, no campaign map
 // default destination. A manual destination still wins.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::PortlandStreet); s.progress.openingVictory=true;
  s.suite.active=true; s.world.scooters[0].riding=true;
  require(has(s.explorationGoal(),"Pick a boss"),"suite goal names the suite step");
  require(s.scooterObjectiveLine(15).empty(),"no campaign scooter pointer in suite mode");
  require(!s.wayfindingArrowVisible(),"no campaign ground arrow in suite mode");
  require(s.mapDestinationEffective()==AreaId::Count,"no campaign map default in suite mode");
  s.map.destination=AreaId::Market;
  require(s.mapDestinationEffective()==AreaId::Market,"manual destination still wins in suite mode");
  const std::string guide=s.explorationGuideText(15);
  require(!has(guide,"Scooter -> objective"),"suite guide head carries no campaign scooter line");
 }
 // Agreement sweep, spoken map: 12 areas, objective destination
 // elsewhere always speaks a destination or route line; the current
 // area always speaks. Night and rain change nothing spoken.
 for(int a=0;a<12;a++) {
  HEAP_SESSION(s); exploreIn(s,static_cast<AreaId>(a)); s.progress.openingVictory=true;
  s.world.visited|=(1u<<static_cast<unsigned>(a));
  const std::string voice=voiceMapText(s);
  require(has(voice,"Current area:"),"spoken map names the current area");
  if(s.mapDestinationEffective()!=static_cast<AreaId>(a))
   require(has(voice,"Route to")||has(voice,"district is unvisited")||has(voice,"No visited-street route"),
           "spoken map never silent about an elsewhere destination");
  HEAP_SESSION(night); exploreIn(night,static_cast<AreaId>(a)); night.progress.openingVictory=true;
  night.world.visited|=(1u<<static_cast<unsigned>(a));
  night.clock.minuteOfDay=180; night.weather.phase=WeatherPhase::Rain;
  require(voiceMapText(night)==voice,"night rain spoken map agrees");
 }
 std::cout<<"guidance_depth4: "<<checks<<" checks passed\n";
 return 0;
}
