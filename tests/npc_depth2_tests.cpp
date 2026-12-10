// Named NPC depth pass 2: weather and hour honesty. Walk-up speakers
// and Wave 2 residents stand their spots around the clock, roster and
// Southbridge locals keep windows, and before this pass no rotating
// line noticed rain or night. Pins: condition derivation (rain
// outranks night, 22:00-06:00 night), coda coverage and empty
// pattern per table, every coda unique and em-dash free, no boss
// names in Wave 2 liberated lines, no em dashes in Wave 2 or counter
// regular lines, and live Session talk appending the coda under rain
// and at night while dry daytime talk is unchanged.
#include <cstdlib>
#include <iostream>
#include <memory>
#include <set>
#include <string>
#include "gameplay/npc_conditions.h"
#include "gameplay/counter_regulars.h"
#include "gameplay/session.h"
#define HEAP_SESSION(name) std::unique_ptr<Session> name##__heap=std::make_unique<Session>(); Session& name=*name##__heap
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
using Inputs=std::array<Input,12>;
static Inputs idle() { Inputs in{}; for(auto& i:in) i.connected=true; return in; }
static void exploreIn(Session& s,AreaId area,unsigned presence=15) {
 s.opening.stage=OpeningStage::Fight;
 s.progress.beginRun(RunKind::Opening);
 s.arena=makeOpeningFight(); s.applyBuilds(); s.arena.setPresence(presence);
 s.meal.beginFight();
 s.progress.result=RunResult::Victory;
 s.world.enter(presence);
 s.world.area=area;
}
static void press(Session& s,unsigned presence=15) { auto go=idle(); go[0].interact=true; s.step(go,presence); }
static void settle(Session& s,unsigned presence=15) { s.step(idle(),presence); s.step(idle(),presence); }
static bool has(const std::string& text,const char* needle) { return text.find(needle)!=std::string::npos; }
int main() {
 // --- Condition derivation. ---
 require(npcConditionNow(false,12)==NpcCondition::None,"dry noon is no condition");
 require(npcConditionNow(true,12)==NpcCondition::Rain,"rain at noon is rain");
 require(npcConditionNow(false,22)==NpcCondition::Night,"22:00 starts night");
 require(npcConditionNow(false,5)==NpcCondition::Night,"05:00 is still night");
 require(npcConditionNow(false,6)==NpcCondition::None,"06:00 ends night");
 require(npcConditionNow(false,21)==NpcCondition::None,"21:00 is not night yet");
 require(npcConditionNow(true,23)==NpcCondition::Rain,"rain outranks night");

 // --- Coverage and empty pattern. ---
 int walkupRain=0,walkupNight=0;
 for(int i=0;i<kWalkupSpeakerCount;i++) {
  const bool indoor=(i>=12 && i<=17) || (i>=29 && i<=32);
  require((kWalkupRainCodas[static_cast<std::size_t>(i)][0]!='\0')==!indoor,"walk-up rain coda exactly for outdoor speakers");
  require(kWalkupNightCodas[static_cast<std::size_t>(i)][0]!='\0',"every walk-up speaker has a night coda");
  if(!indoor) walkupRain++;
  walkupNight++;
 }
 require(walkupRain==28 && walkupNight==38,"28 outdoor walk-up rain codas, 38 night codas");
 for(int i=0;i<kWave2ResidentCount;i++) {
  require(kWave2RainCodas[static_cast<std::size_t>(i)][0]!='\0',"every Wave 2 resident has a rain coda");
  require(kWave2NightCodas[static_cast<std::size_t>(i)][0]!='\0',"every Wave 2 resident has a night coda");
 }
 for(int i=0;i<kNpcCount;i++) {
  const bool outdoor=i==2 || i==4 || i==6 || i==7;
  require((kRosterRainCodas[static_cast<std::size_t>(i)][0]!='\0')==outdoor,"roster rain coda exactly for the outdoor four");
  require((kRosterNightCodas[static_cast<std::size_t>(i)][0]!='\0')==(i==8),"roster night coda only for Geno");
 }
 for(int i=0;i<kSouthbridgeNpcCount;i++)
  require(kSouthbridgeRainCodas[static_cast<std::size_t>(i)][0]!='\0',"every Southbridge local has a rain coda");
 require(npcConditionCoda(NpcCodaKind::Southbridge,0,NpcCondition::Night)[0]=='\0',"scheduled locals have no night coda");
 require(npcConditionCoda(NpcCodaKind::Walkup,-1,NpcCondition::Rain)[0]=='\0',"bad walk-up index degrades to silence");
 require(npcConditionCoda(NpcCodaKind::Wave2,99,NpcCondition::Night)[0]=='\0',"bad Wave 2 index degrades to silence");
 require(withNpcConditionCoda("line",NpcCodaKind::Walkup,0,NpcCondition::None)=="line","no condition leaves talk unchanged");
 require(withNpcConditionCoda("line",NpcCodaKind::Walkup,12,NpcCondition::Rain)=="line","indoor speaker rain talk unchanged");

 // --- Uniqueness, em dashes, boss names. ---
 std::set<std::string> seen;
 auto pin=[&](const char* coda) {
  if(!*coda) return;
  require(seen.insert(coda).second,"every condition coda is unique to its speaker");
  require(std::string(coda).find("\xE2\x80\x94")==std::string::npos,"no em dash in any coda");
 };
 for(const char* c:kWalkupRainCodas) pin(c);
 for(const char* c:kWalkupNightCodas) pin(c);
 for(const char* c:kWave2RainCodas) pin(c);
 for(const char* c:kWave2NightCodas) pin(c);
 for(const char* c:kRosterRainCodas) pin(c);
 for(const char* c:kRosterNightCodas) pin(c);
 for(const char* c:kSouthbridgeRainCodas) pin(c);
 require(static_cast<int>(seen.size())==28+38+8+8+4+1+4,"91 unique condition codas");
 for(const auto& r:kWave2Residents) {
  for(const char* line:r.lines)
   require(std::string(line).find("\xE2\x80\x94")==std::string::npos,"no em dash in Wave 2 lines");
  const std::string lib=r.liberatedLine;
  require(lib.find("\xE2\x80\x94")==std::string::npos,"no em dash in Wave 2 liberated lines");
  require(lib.find("Blizzard Broody")==std::string::npos && lib.find("Broth Broker")==std::string::npos && lib.find("the Broker")==std::string::npos,
          "Wave 2 liberated lines name no boss");
 }
 for(const auto& reg:kCounterRegulars) {
  require(std::string(reg.orderLine).find("\xE2\x80\x94")==std::string::npos,"no em dash in counter regular order lines");
  require(std::string(reg.praiseLine).find("\xE2\x80\x94")==std::string::npos,"no em dash in counter regular praise lines");
  require(std::string(reg.missLine).find("\xE2\x80\x94")==std::string::npos,"no em dash in counter regular miss lines");
 }

 // --- Live talk: walk-up Ruth, dry day vs rain vs night. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.world.walkers[0].x=3.5f; s.world.walkers[0].z=-0.5f;
  s.clock.minuteOfDay=12*60; s.weather.phase=WeatherPhase::Clear; s.weather.phaseTicks=0;
  settle(s); press(s);
  require(s.ambientText==std::string("Ruth: ")+walkupLine(0,0),"dry daytime walk-up talk unchanged");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.world.walkers[0].x=3.5f; s.world.walkers[0].z=-0.5f;
  s.clock.minuteOfDay=12*60; s.weather.phase=WeatherPhase::Rain; s.weather.phaseTicks=0;
  settle(s); press(s);
  require(has(s.ambientText,kWalkupRainCodas[0]),"rain appends Ruth's rain coda");
  require(has(s.ambientText,walkupLine(0,0)),"rain talk keeps the rotating line");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::WorcesterCommon);
  s.world.walkers[0].x=3.5f; s.world.walkers[0].z=-0.5f;
  s.clock.minuteOfDay=23*60; s.weather.phase=WeatherPhase::Clear; s.weather.phaseTicks=0;
  settle(s); press(s);
  require(has(s.ambientText,kWalkupNightCodas[0]),"night appends Ruth's night coda");
 }
 // --- Live talk: Wave 2 Maeve in rain, Southbridge June in rain. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::ElmPark);
  s.world.walkers[0].x=-4.8f; s.world.walkers[0].z=-3.2f;
  s.clock.minuteOfDay=12*60; s.weather.phase=WeatherPhase::Rain; s.weather.phaseTicks=0;
  settle(s); press(s);
  require(has(s.ambientText,kWave2RainCodas[4]),"rain appends Maeve's rain coda");
 }
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::SouthbridgeStreet);
  s.world.walkers[0].x=-2.5f; s.world.walkers[0].z=-2.f;
  s.clock.minuteOfDay=12*60; s.weather.phase=WeatherPhase::Rain; s.weather.phaseTicks=0;
  settle(s); press(s);
  require(has(s.ambientText,kSouthbridgeRainCodas[0]),"rain appends June's rain coda");
 }
 // --- Live talk: Geno at night carries his night coda. ---
 {
  HEAP_SESSION(s); exploreIn(s,AreaId::Market);
  s.world.walkers[0].x=-3.f; s.world.walkers[0].z=4.f;
  s.clock.minuteOfDay=23*60; s.weather.phase=WeatherPhase::Clear; s.weather.phaseTicks=0;
  settle(s); press(s);
  require(has(s.ambientText,"Night is for broth and patience"),"night appends Geno's night coda");
  require(has(s.ambientText,"Tenka Manmen no Hasha"),"Geno talk keeps his full title");
 }
 std::cout<<"npc_depth2: "<<checks<<" checks passed\n";
 return 0;
}
