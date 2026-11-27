#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
#include <limits>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"weather assertion failed: "<<message<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
std::string record(const std::string& p) { return "RTWEATHER 1 "+std::to_string(ramen::mealHash(p))+"\n"+p; }
void rejects(const std::string& text) { ramen::Weather w; w.phase=ramen::WeatherPhase::Rain; w.wetness=500; const auto before=ramen::saveWeather(w); require(!ramen::loadWeather(text,w),"invalid weather rejected"); require(ramen::saveWeather(w)==before,"reject transaction leaves weather intact"); }
ramen::Narrative completed() { ramen::Narrative n; for(int i=0;i<6;i++) { n.emit(ramen::StoryEvent::CounterVisit); n.talk(); require(n.emit(ramen::StoryEvent::Acknowledge),"original quest completes"); } return n; }
void checkBatch(const ramen::Weather& w,float aspect) {
 const auto batch=ramen::rainBatch(w,aspect);
 require(batch.count==w.particleCount()*2 && batch.count>=0 && batch.count<=ramen::kRainMax*2 && batch.count%2==0,"bounded renderer line batch");
 for(int i=0;i<batch.count*4;i++) require(std::isfinite(batch.vertices[static_cast<std::size_t>(i)]),"finite projected rain vertices");
}
}
int main() {
 using namespace ramen;
 Weather w; require(validWeather(w) && w.phase==WeatherPhase::Clear && !w.raining() && w.wetness==0 && w.particleCount()==0,"clear defaults");
 for(int t=0;t<1799;t++) w.step(); require(w.phase==WeatherPhase::Clear && w.phaseTicks==1799,"clear hold exact duration");
 w.step(); require(w.phase==WeatherPhase::Gathering && w.phaseTicks==0 && w.intensity()==0,"gather starts dry");
 int last=0;
 for(int t=0;t<300;t++) { w.step(); require(w.intensity()>=last && w.intensity()<=1000,"rain ramps monotonically"); last=w.intensity(); }
 require(w.phase==WeatherPhase::Rain && w.intensity()==1000 && w.particleCount()==96 && w.wetness>0,"full rain entered");
 for(int t=0;t<1800;t++) w.step(); require(w.phase==WeatherPhase::Easing && w.intensity()==1000 && w.wetness==1000,"rain hold and saturated ground");
 last=1000;
 for(int t=0;t<300;t++) { w.step(); require(w.intensity()<=last && w.intensity()>=0,"rain eases monotonically"); last=w.intensity(); }
 require(w.phase==WeatherPhase::Clear && !w.raining() && w.wetness>0,"clear leaves wet ground");
 const int wet=w.wetness; w.step(); require(w.wetness==wet-1,"ground dries gradually");
 for(int t=0;t<1100;t++) w.step(); require(w.wetness==0,"ground eventually dry");
 w.phase=WeatherPhase::Rain; w.phaseTicks=83; w.wetness=780; w.particleTick=777;
 require(w.surfaceWetness(0,2)==.78f && w.surfaceWetness(4.8f,-2.95f)==0,"wet exposed floor dry cat shelter");
 require(w.surfaceWetness(0,-1.5f)>0 && w.surfaceWetness(0,-1.51f)==0 && w.surfaceWetness(9,2)==0,"exposure boundaries");
 require(w.surfaceWetness(std::numeric_limits<float>::quiet_NaN(),0)==0 && w.surfaceWetness(0,std::numeric_limits<float>::infinity())==0,"invalid surface coordinates safe");
 checkBatch(w,1.f); checkBatch(w,2.1f); checkBatch(w,.5f); checkBatch(w,0.f); checkBatch(w,std::numeric_limits<float>::quiet_NaN());
 require(rainBatch(Weather{},2.f).count==0,"clear draws no rain");
 const auto d=w.drop(4); w.step(); require(w.drop(4).y!=d.y,"rain falls with active tick");
 for(int i=0;i<kRainMax;i++) { const auto p=w.drop(i); require(Weather::exposed(p.x,p.z) && p.y>0 && p.y<=6,"rain never spawned under back canopy"); }
 require(w.drop(-1).x==0 && w.drop(96).y==0,"invalid particle index safe");
 const auto saved=saveWeather(w); Weather restored; require(loadWeather(saved,restored) && saveWeather(restored)==saved,"exact weather roundtrip");
 for(int t=0;t<8400;t++) { w.step(); restored.step(); require(saveWeather(w)==saveWeather(restored),"two-cycle deterministic resume"); }
 for(int phase=0;phase<4;phase++) { Weather a; a.phase=static_cast<WeatherPhase>(phase); a.phaseTicks=a.duration()-1; a.wetness=500; Weather b; require(loadWeather(saveWeather(a),b),"boundary phase saved"); a.step(); b.step(); require(saveWeather(a)==saveWeather(b),"restored transition fires exactly once"); }
 rejects(""); rejects(std::string(1025,'x')); rejects("RTWEATHER 2 0\n0 0 0 0"); rejects("RTWEATHER 1 0\n0 0 0 0");
 for(const char* p:{"-1 0 0 0","4 0 0 0","0 -1 0 0","0 1800 0 0","1 300 0 0","3 300 0 0","0 0 -1 0","0 0 1001 0","0 0 0 -1","0 0 0 3600","0 0 0 0 extra","0 0 nan 0","0 0 0"}) rejects(record(p));
 for(std::size_t i=0;i<saved.size();i++) { auto bad=saved; bad[i]=bad[i]=='7'?'6':'7'; rejects(bad); }
 auto future=saved; future.replace(10,1,"2"); rejects(future);
 Session s; const auto opening=saveOpeningState(s.opening); s.step(idle(),0); require(s.weather.phaseTicks==1 && saveOpeningState(s.opening)!=opening,"weather and opening each use existing fixed-step tick");
 const auto weatherBefore=saveWeather(s.weather); s.restartFight(1); require(saveWeather(s.weather)==weatherBefore,"fight restart does not reset weather");
 s.beginWeatherRestore(); require(saveWeather(s.weather)==saveWeather(Weather{}),"missing weather fresh clear defaults");
 s.opening=MarketOpening::newGame(); s.weather.phase=WeatherPhase::Rain; s.weather.wetness=500; s.story=completed(); s.cat.relationships[3].trust=60; require(s.cat.adopt(3,s.story)==CatResult::Adopted,"adopt same customer stray");
 require(s.catWeather()==CatWeather::Inclement && s.cat.activity(s.catWeather())==CatActivity::Shelter,"live weather bridges dormant shelter hook");
 require(s.cat.offsetX(s.catWeather())==0 && s.cat.offsetZ(s.catWeather())<0 && s.weather.surfaceWetness(4.8f,-2.7f+s.cat.offsetZ(s.catWeather()))==0,"cat seeks dry familiar tile under canopy");
 require(s.cat.activity(s.catWeather(),true)==CatActivity::Company && s.cat.offsetZ(s.catWeather(),true)==0,"dialogue anchors cat beside customer");
 require(s.cat.open(s.story),"cat UI opens while raining"); require(catText(s.cat,s.story,15,s.catWeather()).find("sheltering at familiar warm tile")!=std::string::npos,"cat HUD reports shelter");
 require(catText(s.cat,s.story,15,s.catWeather()).find(kCatSafetyNotice)!=std::string::npos,"safety notice unchanged in rain"); s.cat.close();
 s.opening=MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; require(s.openCounter(),"wet counter opens");
 Session clear=s; clear.weather=Weather{};
 for(int t=0;t<600;t++) { s.step(idle(),15); clear.step(idle(),15); require(saveCat(s.cat)==saveCat(clear.cat),"rain does not mutate trust adoption or hunger rules"); require(saveNarrative(s.story)==saveNarrative(clear.story),"rain cannot alter narrative facts"); require(saveMealState(s.meal)==saveMealState(clear.meal),"rain cannot alter restaurant economy"); require(saveArenaState(s.arena)==saveArenaState(clear.arena),"rain cannot alter fight checkpoint"); }
 Session copy; require(loadArenaState(saveArenaState(s.arena),copy.arena),"RTARENA alongside weather"); require(loadOpeningState(saveOpeningState(s.opening),copy.opening),"RTOPEN alongside weather"); require(loadMealState(saveMealState(s.meal),copy.meal),"RTMEAL alongside weather"); require(loadNarrative(saveNarrative(s.story),copy.story),"RTSTORY alongside weather"); require(loadCat(saveCat(s.cat),copy.cat),"RTCAT alongside weather"); copy.beginWeatherRestore(); require(loadWeather(saveWeather(s.weather),copy.weather),"combined weather restore");
 require(copy.cat.adopter==3 && copy.weather.raining() && copy.catWeather()==CatWeather::Calm && copy.story.complete(),"restore keeps outdoor rain but indoor cat sheltered and quest intact");
 // Entire six-scene quest remains readable and completable during rain.
 Session quest; quest.opening=MarketOpening::afterOrder(); quest.arena.setPresence(1); quest.arena.players[0].health=0; quest.weather.phase=WeatherPhase::Rain;
 for(int scene=0;scene<6;scene++) {
  quest.meal.counterOpen=false; require(quest.openCounter(),"rainy quest counter visit"); quest.story.talk(); for(int t=0;t<21;t++) quest.step(idle(),1);
  const auto text=narrativeText(quest.story);
  if(scene==1) require(text.find("Sorry, it's all gone.")!=std::string::npos && text.find("slurps loudly")!=std::string::npos,"original refusal/slurp in rainy scene");
  if(scene==4) require(text.find(kCatSafetyNotice)!=std::string::npos,"last share still fictional safe");
  auto in=idle(); in[0].interact=true; quest.step(in,1); quest.step(idle(),1); require(quest.story.stage==scene+1,"rain never skips customer encounters");
 }
 require(quest.story.complete() && quest.cat.customerShared,"customer sharing still fires on same cat");
 // Long bounded state/geometry/persistence soak, >47 complete weather cycles.
 Weather soak;
 for(int t=0;t<200000;t++) {
  soak.step(); require(validWeather(soak),"weather soak state bounds"); require(soak.particleCount()>=0 && soak.particleCount()<=96,"weather soak pool cap");
  Weather roundtrip; require(loadWeather(saveWeather(soak),roundtrip) && saveWeather(roundtrip)==saveWeather(soak),"weather soak persistence");
  if(t%1000==0) checkBatch(soak,2.f);
 }
 // Wetness rebuild quantization: endpoints exact, monotone, value
 // error at most half a quantum, and a full wet/dry cycle rebuilds
 // at most 101 times instead of every tick.
 require(quantizedWetnessKey(0)==0 && quantizedWetnessValue(0)==0.f,"dry stays dry under quantization");
 require(quantizedWetnessKey(1000)==50 && quantizedWetnessValue(1000)==1.f,"saturated stays saturated under quantization");
 require(quantizedWetnessKey(-5)==0 && quantizedWetnessKey(5000)==50,"quantization clamps out-of-range wetness");
 for(int w=0;w<1000;w++) {
  require(quantizedWetnessKey(w)<=quantizedWetnessKey(w+1),"quantized key is monotone");
  require(std::abs(quantizedWetnessValue(w)-static_cast<float>(w)/1000.f)<=0.0101f,"quantized value stays within half a quantum");
 }
 {
  Weather cycle; int rebuilds=0,lastKey=-1;
  for(int t=0;t<20000;t++) {
   cycle.step();
   const int key=quantizedWetnessKey(cycle.wetness);
   if(key!=lastKey) { rebuilds++; lastKey=key; }
  }
  require(rebuilds<=505,"20000 ticks rebuild at most 101 times per wet/dry cycle under quantization");
 }
 std::cout<<"weather checks="<<checks<<" PASS; max rain lines=96, vertex upload=3072 bytes; no hardware/FPS measurement\n";
}