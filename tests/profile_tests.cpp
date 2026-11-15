#include "gameplay/session.h"
#include "gameplay/checkpoint.h"
#include <cstdlib>
#include <iostream>
namespace {
long checks=0;
void require(bool v,const char* message) { ++checks; if(!v) { std::cerr<<"profile assertion failed: "<<message<<"\n"; std::exit(1); } }
using Inputs=std::array<ramen::Input,12>;
Inputs idle() { Inputs in{}; for(auto& p:in) p.connected=true; return in; }
ramen::Session ready() { ramen::Session s; s.opening=ramen::MarketOpening::afterOrder(); s.arena.setPresence(15); for(auto& p:s.arena.players) p.health=0; return s; }
void equal(const ramen::Session& a,const ramen::Session& b) {
 require(ramen::saveProgress(a.progress)==ramen::saveProgress(b.progress),"profiling never changes equipment or recorded outcomes");
 require(ramen::saveArenaState(a.arena)==ramen::saveArenaState(b.arena),"profiling never changes encounter state");
 require(ramen::saveOpeningState(a.opening)==ramen::saveOpeningState(b.opening),"profiling never changes opening");
 require(ramen::saveMealState(a.meal)==ramen::saveMealState(b.meal),"profiling never changes economy/hunger");
 require(ramen::saveNarrative(a.story)==ramen::saveNarrative(b.story),"profiling never changes six-scene quest");
 require(ramen::saveCat(a.cat)==ramen::saveCat(b.cat),"profiling never changes cat adoption/relationships");
 require(ramen::saveWeather(a.weather)==ramen::saveWeather(b.weather),"profiling never changes weather");
 require(ramen::saveWorld(a.world)==ramen::saveWorld(b.world),"profiling never changes traversal records");
}
}
int main() {
 using namespace ramen;
 {
  // Frame-span windows (live-gameplay measurement): percentiles over a full window, null when unsampled.
  SpanWindow w; require(w.json("sim_ms")=="\"sim_ms\":null","an unsampled span serialises as null, not zero");
  for(int i=120;i>=1;i--) w.add(static_cast<double>(i));
  const auto s=w.summary(); require(s.samples==120 && s.mean==60.5 && s.p95==114.0 && s.p99==119.0 && s.max==120.0,"a window of 1..120 ms reports mean 60.5, p95 114, p99 119, max 120");
  require(w.json("sim_ms")=="\"sim_ms\":{\"mean\":60.500,\"p95\":114.000,\"p99\":119.000,\"max\":120.000}","a sampled span serialises its four figures in ms");
  w.add(500.0); require(w.summary().samples==120 && w.summary().max==120.0,"a full window ignores further samples until cleared");
  w.clear(); require(w.summary().samples==0 && w.json("x")=="\"x\":null","clearing empties the window");
  w.add(2.0); w.add(4.0); const auto partial=w.summary(); require(partial.samples==2 && partial.mean==3.0 && partial.p95==4.0 && partial.max==4.0,"a partial window summarises what it has");
  w.add(-1.0); w.add(std::numeric_limits<double>::quiet_NaN()); require(w.summary().samples==2,"negative and non-finite spans are rejected");
 }
 Profiler p; require(!p.enabled && p.start()==0 && p.text().empty(),"off by default and no clock sampling");
 p.record(ProfileMetric::Frame,16); require(p.counters[0].count==0,"off ignores samples"); p.enabled=true;
 p.record(ProfileMetric::Frame,10); p.record(ProfileMetric::Frame,30); p.record(ProfileMetric::Frame,20);
 const auto c=p.counters[0]; require(c.count==3 && c.total==60 && c.minimum==10 && c.maximum==30 && c.last==20,"count/min/max/sum update");
 p.record(ProfileMetric::Memory,1234); require(p.counters[4].last==1234,"byte counter records only explicit sample");
 for(auto metric:{ProfileMetric::GpuRendering,ProfileMetric::Thermal,ProfileMetric::Tpu}) { p.record(metric,99999); require(!profileAvailable(metric) && p.counters[static_cast<std::size_t>(metric)].count==0,"unsupported backend cannot fabricate samples"); }
 p.record(static_cast<ProfileMetric>(999),99); require(!profileAvailable(static_cast<ProfileMetric>(999)),"invalid metric rejected safely");
 const auto json=p.json(); require(json.find("\"persisted\":false")!=std::string::npos && json.find("\"available\":false")!=std::string::npos && json.find(":nan")==std::string::npos && json.find(":inf")==std::string::npos && json.find(":-inf")==std::string::npos,"bounded diagnostic JSON not a gameplay save");
 require(p.text().find("UNAVAILABLE / not sampled")!=std::string::npos && p.text().find("NOT presented frame/GPU time")!=std::string::npos,"honest scope and unsupported fields");
 p.reset(); for(const auto& counter:p.counters) require(counter.count==0 && counter.total==0 && !counter.saturated,"reset clears every field"); require(p.enabled,"reset keeps opt-in enabled");
 const auto limit=std::numeric_limits<std::uint64_t>::max(); ProfileCounter overflow; overflow.count=limit-1; overflow.total=limit-1; overflow.add(42); require(overflow.count==limit && overflow.total==limit && overflow.saturated,"saturate rather than wrap"); overflow.add(limit); require(overflow.count==limit && overflow.total==limit && overflow.last==limit,"repeated overflow bounded");
 p.counters[0]=overflow; require(p.text().find("SATURATED - reset")!=std::string::npos,"overflow cannot show a misleading mean"); p.setScenario(ProfileScenario::Counter); require(p.counters[0].count==0 && p.scenario==ProfileScenario::Counter,"scenario change resets window"); p.record(ProfileMetric::Input,1); p.setScenario(ProfileScenario::Counter); require(p.counters[3].count==1,"same scenario retains window"); p.setScenario(static_cast<ProfileScenario>(999)); require(p.scenario==ProfileScenario::Counter,"invalid scenario ignored");
 for(int i=0;i<7;i++) { p.setScenario(static_cast<ProfileScenario>(i)); require(p.json().find(kProfileScenarios[static_cast<std::size_t>(i)])!=std::string::npos,"all future representative scenario labels supported"); }
 { ProfileSpan span(&p,ProfileMetric::Input); } require(p.counters[3].count>0,"real host scope counts even if timer resolution produces zero duration");
 p.reset(); Session counter=ready(),off=counter; counter.openCounter(); off.openCounter(); p.setScenario(ProfileScenario::Counter);
 for(int t=0;t<30;t++) { counter.step(idle(),15,&p); off.step(idle(),15); }
 require(p.counters[1].count==30 && p.counters[6].count==60 && p.counters[7].count==0,"counter simulation and cat/story scopes, no physics"); equal(counter,off);
 Session stream=ready(); stream.beginExploration(15); off=stream; p.reset(); p.setScenario(ProfileScenario::Streaming);
 for(int t=0;t<1000;t++) { auto input=idle(); input[0].x=t<500?1.f:-1.f; stream.step(input,15,&p); off.step(input,15); }
 require(p.counters[1].count==1000 && p.counters[5].count==1000,"procedural streaming refresh scopes update"); equal(stream,off);
 // Saturated telemetry remains observational under changing combat input and normal gameplay.
 Session combat; combat.opening=MarketOpening::afterOrder(); combat.arena.setPresence(15); off=combat; p.reset(); p.counters[1]=overflow;
 std::uint32_t seed=17; std::uint64_t physicsCalls=0;
 for(int t=0;t<60000;t++) {
  auto input=idle(); for(auto& i:input) { seed=seed*1664525u+1013904223u; i.x=float(int((seed>>8)%3)-1); i.z=float(int((seed>>12)%3)-1); i.fire=seed%5==0; i.dodge=seed%31==0; i.charge=seed%7<3; i.interact=seed%3==0; }
  auto beforeTicks=combat.arena.ticks; combat.step(input,15,&p); off.step(input,15); if(combat.arena.ticks==beforeTicks+1) ++physicsCalls;
  require(p.counters[1].count==limit && p.counters[1].saturated,"overflow remains saturated, never feedback to combat");
  if(t%300==0) equal(combat,off);
 }
 equal(combat,off); require(p.counters[7].count==physicsCalls && physicsCalls>0,"physics scope counts actual Arena steps, excluding resolved defeat and retry transition");
 // Phase I: appended BossAi/Collision metrics keep every existing index and record combat scopes.
 require(static_cast<std::size_t>(ProfileMetric::Frame)==0 && static_cast<std::size_t>(ProfileMetric::CpuSimulation)==1 && static_cast<std::size_t>(ProfileMetric::Physics)==7 && static_cast<std::size_t>(ProfileMetric::CpuRendering)==10,"appended metrics preserve every existing index");
 require(static_cast<std::size_t>(ProfileMetric::BossAi)==11 && static_cast<std::size_t>(ProfileMetric::Collision)==12 && static_cast<std::size_t>(ProfileMetric::Count)==13,"BossAi/Collision appended before Count");
 require(profileAvailable(ProfileMetric::BossAi) && profileAvailable(ProfileMetric::Collision),"new combat metrics are available backends");
 require(std::string(kProfileNames[11])=="boss_ai" && std::string(kProfileNames[12])=="collision_separation","new metrics named in order");
 p.reset(); p.enabled=true; p.record(ProfileMetric::BossAi,40); p.record(ProfileMetric::Collision,25);
 require(p.counters[11].count==1 && p.counters[11].total==40 && p.counters[12].count==1 && p.counters[12].total==25,"new metrics record samples");
 require(p.json().find("\"name\":\"boss_ai\"")!=std::string::npos && p.json().find("\"name\":\"collision_separation\"")!=std::string::npos,"new metrics appear in diagnostic JSON");
 require(p.text().find("boss_ai:")!=std::string::npos && p.text().find("collision_separation:")!=std::string::npos,"new metrics appear in diagnostic text");
 { Session scoped; scoped.opening=MarketOpening::afterOrder(); scoped.startHungryFight(15); Profiler q; q.enabled=true; for(int t=0;t<60;t++) scoped.step(idle(),15,&q); require(q.counters[7].count>0 && q.counters[11].count==q.counters[7].count && q.counters[12].count==q.counters[7].count,"boss_ai/collision count every physics tick in a live fight"); }
 const auto snapshot=saveArenaState(combat.arena); p.reset(); p.enabled=false; { ProfileSpan span(&p,ProfileMetric::CpuSimulation); } require(p.counters[1].count==0 && saveArenaState(combat.arena)==snapshot,"disable/reset cannot mutate gameplay");
 std::cout<<"PROFILE_TEST_JSON={\"synthetic_test_data\":true,\"profile\":"<<p.json()<<"}\n";
 std::cout<<"profile checks="<<checks<<" PASS; diagnostics not persisted; GPU/thermal/TPU unavailable; synthetic counter values are NOT device measurements\n";
}