// District depth pass 4: arrival detail reaches the player.
// Depth 3 wired sign/landmark/routine into the arrival banner, but
// the Market sign was unreachable (visits starts at 1 and the banner
// only fires on an area change, so the first return reads visits=2),
// a claimed transient line on the travel tick lost the detail
// forever, the settled routine repeated on every arrival, the three
// interior districts' rain lines were dead (localWeather is clear
// indoors), two signs disagreed with gate topology, and the detail
// banner ran 341-424 chars in a fixed 420 ticks (49-61 chars/sec
// against the 20 chars/sec reading budget in text_presentation.h).
// Canal 49 vs NPS 48 stays the recorded Boss call, unchanged.
#include <iostream>
#include <memory>
#include <string>
#include "gameplay/session.h"
#include "gameplay/living_chatter.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what){checks++;if(!ok){std::cout<<"FAIL: "<<what<<"\n";std::exit(1);}}
using namespace ramen;
static bool has(const std::string&s,const char*sub){return s.find(sub)!=std::string::npos;}
static void exploreIn(Session& s,AreaId area){
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(1);
 s.meal.beginFight(); s.progress.result=RunResult::Victory;
 s.world.enter(1); s.world.area=area;
}
static void arrive(Session& s){ s.ambientText.clear(); s.ambientTextTicks=0; s.showArrivalBanner(1u); }
static Weather at(WeatherPhase phase,int ticks,int wetness=0){ Weather w; w.phase=phase; w.phaseTicks=ticks; w.wetness=wetness; return w; }
int main(){
 // Signs agree with gate topology: the Common's Main Street gate is
 // its south gate, Shrewsbury's Grafton Street gate is its north.
 require(has(districtSignText(AreaId::WorcesterCommon),"Main Street south"),"Common sign names Main Street at its south gate");
 require(has(districtSignText(AreaId::ShrewsburyStreet),"Grafton Street north"),"Shrewsbury sign names Grafton Street at its north gate");
 // Interior rain lines live: roof, wet footprints, window rain.
 for(AreaId a:{AreaId::Market,AreaId::TechnocopiaLobby,AreaId::TechnocopiaResearch}){
  const auto* d=districtIdentity(a);
  const std::string wet=districtAtmosphereNote(a,13,at(WeatherPhase::Rain,0,1000),true);
  require(has(wet,d->rain),"interior district rain line shows in felt rain");
  const std::string damp=districtAtmosphereNote(a,13,at(WeatherPhase::Clear,0,1000),true);
  require(!has(damp,"Wet ground")&&!has(damp,"still wet"),"interior claims no wet ground after rain");
  const std::string gather=districtAtmosphereNote(a,13,at(WeatherPhase::Gathering,1,0),true);
  require(!has(gather,d->rain),"interior claims no rain at drizzle");
 }
 // Market sign reachable on the first return (visits=2), once.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market); s.world.visits[0]=2;
  arrive(s);
  require(has(s.ambientText,"Sign: WORCESTER PUBLIC MARKET - 160 Green Street"),"Market sign shows on first return");
  require(has(s.ambientText,"number one, bar none"),"Market landmark names Kuru Kuru number one");
  require(s.ambientTextTicks==bannerDwellTicks(s.ambientText,420),"detail banner dwell follows reading budget");
  require(s.ambientTextTicks<=360,"detail banner inside the E2 6s ceiling (was >420)");
  arrive(s);
  require(!has(s.ambientText,"Sign:"),"sign shows once per session");
  require(s.ambientTextTicks==240,"repeat arrival keeps the authored 240");
  s.longerPrompts=true; arrive(s);
  require(s.ambientTextTicks==360,"longer prompts extends the repeat arrival dwell");
 }
 // A claimed line delays the detail, never loses it.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Canal); s.world.visits[1]=1;
  s.ambientText="A claimed line."; s.ambientTextTicks=100; s.showArrivalBanner(1u);
  require(s.ambientText=="A claimed line.","claimed line still wins the travel tick");
  s.world.visits[1]=2; arrive(s);
  require(has(s.ambientText,"Sign: CANAL DISTRICT"),"yielded sign shows on the next arrival");
 }
 // Long-time districts do not re-read the sign every session.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ElmPark); s.world.visits[11]=9;
  arrive(s);
  require(!has(s.ambientText,"Sign:"),"well-known district adds no sign detail");
 }
 // Settled routine once per district per session.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ElmPark); s.world.visits[11]=5;
  s.bossProgress.susanoDefeated=true;
  arrive(s);
  require(has(s.ambientText,"Settled city:"),"settled routine shows after completion");
  arrive(s);
  require(!has(s.ambientText,"Settled city:"),"settled routine does not repeat every arrival");
 }
 // Interior arrival banner carries the rain line in felt rain.
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::TechnocopiaLobby);
  s.weather=at(WeatherPhase::Rain,0,1000);
  arrive(s);
  require(has(s.ambientText,districtIdentity(AreaId::TechnocopiaLobby)->rain),"lobby arrival names the rain outside");
 }
 std::cout<<"district_depth4 "<<checks<<" checks pass\n";
}
