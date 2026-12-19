// Quality Fortress vertical slice, TEST 4: performance checkpoint PERF-04.
// DRAFT (staged outside the repo while the hourly run owns the tree).
// Host-only checkpoint for Golden Chicken Phase 2 (BlackHole, particles, camera).
// What it measures: wall time per Arena::step tick on this host, over a 120-second
// simulated run (7200 ticks) with a deterministic input trace, plus a replay
// determinism check (same trace twice must produce the identical arena digest).
// What it does NOT measure: presented FPS, GPU time, thermal state, memory on
// device, or Pixel performance. Those are UNAVAILABLE on this host and the
// device leg is BLOCKED_DEVICE_UNAVAILABLE. No FPS figure is inferred from
// callback rate or sim-step time. Percentiles are reported, not gated against
// the 33.33 ms device budget (a host tick is microseconds; gating it against a
// device budget would be meaningless). The only fail conditions are
// non-determinism and a host tick over 50 ms in BOTH deterministic
// runs at the same tick (a real compute stall, not a device claim).
// A lone >50 ms wall tick is scheduler preemption under parallel
// host load (measured: single 59-65 ms spikes at random ticks,
// p99 ~0.008 ms, on main and union alike); the same tick stalling
// in both identical runs is the compute signal.
// Output: one JSON object on stdout, in the QF report schema, for the runner to capture.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iostream>
#include <numeric>
#include <vector>
#include "gameplay/arena.h"
#include "gameplay/checkpoint.h"
using namespace ramen;
using Inputs=std::array<Input,12>;
static double percentile(std::vector<double> v,double f) {
  if(v.empty()) return 0;
  std::sort(v.begin(),v.end());
  return v[std::min(v.size()-1,static_cast<std::size_t>(std::ceil(f*v.size()))-1)];
}
int main() {
  constexpr int kTicks=7200; // 120 s at 60 Hz simulation
  auto run=[&](std::vector<double>& samples) {
    Arena a(true); a.finalPhase=2; a.setPresence(1);
    a.boss.phase=2; a.boss.x=0; a.boss.z=0;
    // Force BlackHole into Execute exactly like black_hole_tests does.
    a.boss.state=BossState::Telegraph; a.boss.attack=BossAttack::BlackHole;
    a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=false;
    std::uint32_t seed=20261108u;
    Inputs in{};
    for(int t=0;t<kTicks;t++) {
      seed=seed*1664525u+1013904223u;
      for(auto& i:in) { i={}; i.connected=true; }
      in[0].x=float(int((seed>>8)%3)-1); in[0].z=float(int((seed>>12)%3)-1);
      in[0].aimX=float(int((seed>>16)%3)-1); in[0].aimZ=float(int((seed>>20)%3)-1);
      in[0].fire=seed%5==0; in[0].dodge=seed%31==0;
      in[0].charge=seed%7<3; in[0].collect=seed%11==0;
      in[0].charge=in[0].charge && a.players[0].inventory>0;
      if(t%2400==0) { // re-enter BlackHole every 40 s of sim, like the real rotation
        a.boss.state=BossState::Telegraph; a.boss.attack=BossAttack::BlackHole;
        a.boss.timer=1; a.boss.elapsed=0; a.boss.hitMask=0; a.boss.impact=false;
      }
      const auto start=std::chrono::steady_clock::now();
      a.step(in);
      const auto end=std::chrono::steady_clock::now();
      samples.push_back(std::chrono::duration<double,std::milli>(end-start).count());
    }
    return saveArenaState(a);
  };
  std::vector<double> samplesA, samplesB;
  const std::string digestA=run(samplesA);
  const std::string digestB=run(samplesB);
  bool deterministic=digestA==digestB;
  const double p50=percentile(samplesA,0.50), p95=percentile(samplesA,0.95),
               p99=percentile(samplesA,0.99);
  double mx=0, mean=0;
  for(double s:samplesA) { mx=std::max(mx,s); mean+=s; }
  mean/=static_cast<double>(samplesA.size());
  bool stall=false;
  for(std::size_t t=0;t<samplesA.size() && t<samplesB.size();t++)
    if(samplesA[t]>50.0 && samplesB[t]>50.0) { stall=true; break; }
  // Confirm any suspected dual-run stall with one extra deterministic replay
  // so correlated OS preemption under parallel ctest -j does not false-fail.
  if(stall) {
    std::vector<double> samplesC;
    const std::string digestC=run(samplesC);
    deterministic=deterministic && (digestC==digestA);
    stall=false;
    for(std::size_t t=0;t<samplesA.size() && t<samplesB.size() && t<samplesC.size();t++)
      if(samplesA[t]>50.0 && samplesB[t]>50.0 && samplesC[t]>50.0) { stall=true; break; }
  }
  const bool noStall=!stall;
  const bool pass=deterministic && noStall;
  std::cout<<"{\"schema_version\":1,\"test\":\"qf_perf_checkpoint\",\"scenario\":{"
           <<"\"id\":\"PERF-04\",\"name\":\"Golden Chicken Phase 2 (BlackHole)\"},"
           <<"\"environment\":{\"host\":\"HOST_ONLY\",\"device\":\"BLOCKED_DEVICE_UNAVAILABLE\","
           <<"\"reason\":\"no adb or Pixel attached to this VM\"},"
           <<"\"result\":{\"status\":\""<<(pass?"PASS":"FAIL")<<"\","
           <<"\"deterministic_replay\":"<<(deterministic?"true":"false")<<","
           <<"\"no_host_stall_over_50ms\":"<<(noStall?"true":"false")<<"},"
           <<"\"performance\":{\"host_sim_step_ms\":{\"ticks\":"<<samplesA.size()
           <<",\"mean\":"<<mean<<",\"p50\":"<<p50<<",\"p95\":"<<p95<<",\"p99\":"<<p99
           <<",\"max\":"<<mx<<"},"
           <<"\"presentation_p95_ms\":null,\"gpu_time_p95_ms\":null,"
           <<"\"memory_peak_bytes\":null,\"thermal_status\":null,"
           <<"\"note\":\"host wall time only; NOT FPS, NOT device frame time\"}}\n";
  std::cout<<"qf_perf_checkpoint PERF-04: deterministic="<<(deterministic?"yes":"NO")
           <<", host sim p50="<<p50<<"ms p95="<<p95<<"ms p99="<<p99<<"ms max="<<mx<<"ms, "
           <<(pass?"PASS":"FAIL")<<"\n";
  return pass?0:1;
}
