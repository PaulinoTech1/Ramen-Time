#include "gameplay/session.h"
#include <iostream>
#include <iomanip>
#include <algorithm>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#endif
namespace {
volatile std::uint64_t sink{};
using Inputs=std::array<ramen::Input,12>;
std::uint64_t weather(int ticks) { ramen::Weather w; for(int t=0;t<ticks;t++) w.step(); return static_cast<std::uint64_t>(w.phaseTicks+w.wetness+w.particleTick+static_cast<int>(w.phase)); }
std::uint64_t world(int ticks) {
 ramen::DistrictWorld w; w.enter(15); std::uint32_t seed=531u;
 for(int t=0;t<ticks;t++) { seed=seed*1664525u+1013904223u; Inputs in{};
  for(unsigned i=0;i<4;i++) { in[i].connected=true; in[i].x=(seed&(1u<<i))?1.f:-1.f; in[i].z=(seed&(16u<<i))?.7f:-.7f; }
  if(t%700==0) { const auto& def=ramen::kAreas[static_cast<std::size_t>(w.area)]; const float gx=def.east!=ramen::AreaId::Count?def.eastGateX:def.westGateX; w.walkers[0]={gx,0}; w.gateCooldown=0; in[0].x=in[0].z=0; in[0].interact=true; }
  w.step(in,15);
 }
 return static_cast<std::uint64_t>(w.visits[0])*100000u+static_cast<std::uint64_t>(w.visits[1])+static_cast<std::uint64_t>(std::abs(w.walkers[0].x)*1000.f);
}
// The bench measures the SAME 4-player population as before the
// 12-player expansion (Phase D decision D16): the LCG seed stream
// draws for slots 0-3 only, presence stays 15, and the digest sums
// present players only. Widening the seed draws or the digest sum
// would move HOST_BENCH_CHECKSUM without any behavior change; the
// 12-player soak (tests/twelve_player_soak_tests.cpp) covers the
// full roster instead. Do not "fix" the 4s below without a
// Boss-approved re-baseline.
std::uint64_t cooperative(int ticks) {
 ramen::Arena a(true); std::uint32_t seed=17; Inputs in{};
 for(int t=0;t<ticks;t++) {
  if(t%1200==0) { a=ramen::Arena(true); a.setPresence(15); }
  for(int slot=0;slot<4;slot++) { auto& i=in[static_cast<std::size_t>(slot)]; seed=seed*1664525u+1013904223u; i={}; i.connected=seed%19!=0; i.x=float(int((seed>>8)%3)-1); i.z=float(int((seed>>12)%3)-1); i.aimX=float(int((seed>>16)%3)-1); i.aimZ=float(int((seed>>20)%3)-1); i.fire=seed%5==0; i.dodge=seed%31==0; i.charge=seed%7<3; i.interact=seed%3==0; i.collect=seed%11==0; }
  a.clearEvents(); a.step(in);
 }
 std::uint64_t digest=a.ticks+static_cast<std::uint64_t>(a.targetHealth); for(const auto& p:a.players) if(p.present) digest+=static_cast<std::uint64_t>(p.health+p.inventory); return digest;
}
void run(const char* name,int ticks,std::uint64_t (*work)(int)) {
 sink=sink^work(1000); // warmup, not timed
 std::array<double,5> milliseconds{}; std::uint64_t expected=0;
 for(int repeat=0;repeat<5;repeat++) {
  const auto start=std::chrono::steady_clock::now(); const auto digest=work(ticks); const auto end=std::chrono::steady_clock::now(); sink=sink^digest;
  if(repeat==0) expected=digest; else if(digest!=expected) { std::cerr<<"HOST BENCH deterministic digest mismatch\n"; std::exit(1); }
  const double ms=std::chrono::duration<double,std::milli>(end-start).count(); milliseconds[static_cast<std::size_t>(repeat)]=ms;
  std::cout<<"HOST_ONLY,"<<name<<",repeat="<<repeat+1<<",ticks="<<ticks<<",elapsed_ms="<<ms<<",us_per_tick="<<ms*1000.0/static_cast<double>(ticks)<<",digest="<<digest<<'\n';
 }
 std::sort(milliseconds.begin(),milliseconds.end());
 std::cout<<"HOST_ONLY_SUMMARY,"<<name<<",ticks="<<ticks<<",repeats=5,min_ms="<<milliseconds[0]<<",median_ms="<<milliseconds[2]<<",max_ms="<<milliseconds[4]<<'\n';
}
}
int main() {
 std::cout<<std::fixed<<std::setprecision(6);
 std::cout<<"HOST CPU WALL TIME ONLY - Windows native /O2; no Pixel/GPU/display/thermal/power/FPS measurement\n";
 std::cout<<"Work includes fixture setup + updates + final digest; excludes compilation, correctness assertions and paired replay; profiler OFF. Warmup1000 updates,5 repeats each.\n";
 run("weather_200k",200000,weather); run("world_traversal_100k",100000,world); run("cooperative_arena_60k",60000,cooperative);
#ifdef _WIN32
 PROCESS_MEMORY_COUNTERS memory{}; memory.cb=sizeof(memory);
 if(GetProcessMemoryInfo(GetCurrentProcess(),&memory,sizeof(memory))) std::cout<<"HOST_ONLY_PROCESS_WORKING_SET_BYTES="<<static_cast<std::uint64_t>(memory.WorkingSetSize)<<" (single sample after all workloads; includes harness/runtime; NOT Android/JVM/GPU memory)\n";
 else std::cout<<"HOST_ONLY_PROCESS_MEMORY=UNAVAILABLE\n";
#endif
 std::cout<<"HOST_BENCH_CHECKSUM="<<sink<<"; no optimization decision or device advantage inferred\n";
}