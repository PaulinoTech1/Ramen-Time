#pragma once
#include <array>
#include <chrono>
#include <cstdint>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
namespace ramen {
enum class ProfileMetric { Frame, CpuSimulation, GpuRendering, Input, Memory, Streaming, Npc, Physics, Thermal, Tpu, CpuRendering, BossAi, Collision, Count };
enum class ProfileScenario { Courtyard, Counter, Rain, FourPlayer, GoldenChickenFour, Streaming, Opening };
inline constexpr std::size_t kProfileMetrics=static_cast<std::size_t>(ProfileMetric::Count);
inline constexpr std::array<const char*,kProfileMetrics> kProfileNames{{"frame_callback","cpu_simulation","gpu_rendering","input_native_packet","memory_jvm_heap","streaming_cache_refresh","npc_counter_updates","physics_arena_inclusive","thermal","tpu_inference","cpu_render_submission","boss_ai","collision_separation"}};
inline constexpr std::array<const char*,7> kProfileScenarios{{"courtyard","counter","rain","four_player","golden_chicken_four","market_canal_streaming","opening"}};
inline bool profileAvailable(ProfileMetric metric) {
 const auto i=static_cast<std::size_t>(metric);
 return i<kProfileMetrics && metric!=ProfileMetric::GpuRendering && metric!=ProfileMetric::Thermal && metric!=ProfileMetric::Tpu;
}
struct ProfileCounter {
 std::uint64_t count{},total{},minimum{},maximum{},last{}; bool saturated{};
 void add(std::uint64_t value) noexcept {
  const auto limit=std::numeric_limits<std::uint64_t>::max();
  if(count==0) minimum=value; else if(value<minimum) minimum=value;
  if(value>maximum) maximum=value; last=value;
  if(count==limit) saturated=true; else ++count;
  if(value>limit-total) { total=limit; saturated=true; } else total+=value;
 }
};
// Diagnostic-only state. No save record, gameplay pointer, thresholds or feedback to simulation.
struct Profiler {
 bool enabled{}; ProfileScenario scenario{ProfileScenario::Courtyard};
 std::array<ProfileCounter,kProfileMetrics> counters{};
 void reset() noexcept { counters={}; }
 void setScenario(ProfileScenario next) noexcept { if(static_cast<std::size_t>(next)>=kProfileScenarios.size()) return; if(next!=scenario) { scenario=next; reset(); } }
 void record(ProfileMetric metric,std::uint64_t value) noexcept {
  if(!enabled || !profileAvailable(metric)) return;
  counters[static_cast<std::size_t>(metric)].add(value);
 }
 static std::uint64_t now() noexcept { return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count()); }
 std::uint64_t start() const noexcept { return enabled?now():0; }
 void finish(ProfileMetric metric,std::uint64_t begin) noexcept { if(begin==0 || !enabled) return; const auto end=now(); if(end>=begin) record(metric,end-begin); }
 std::string json() const {
  std::ostringstream out; out.imbue(std::locale::classic());
  out<<"{\"diagnostic_only\":true,\"persisted\":false,\"scenario\":\""<<kProfileScenarios[static_cast<std::size_t>(scenario)<kProfileScenarios.size()?static_cast<std::size_t>(scenario):0]<<"\",\"enabled\":"<<(enabled?"true":"false")<<",\"metrics\":[";
  for(std::size_t i=0;i<kProfileMetrics;i++) { const auto& c=counters[i]; if(i) out<<',';
   out<<"{\"name\":\""<<kProfileNames[i]<<"\",\"unit\":\""<<(i==static_cast<std::size_t>(ProfileMetric::Memory)?"jvm_used_bytes":i==static_cast<std::size_t>(ProfileMetric::Thermal)?"state_unavailable":"ns")<<"\",\"available\":"<<(profileAvailable(static_cast<ProfileMetric>(i))?"true":"false")<<",\"count\":"<<c.count;
   if(c.count==0 || !profileAvailable(static_cast<ProfileMetric>(i))) out<<",\"total\":null,\"min\":null,\"max\":null,\"last\":null";
   else out<<",\"total\":"<<c.total<<",\"min\":"<<c.minimum<<",\"max\":"<<c.maximum<<",\"last\":"<<c.last;
   out<<",\"saturated\":"<<(c.saturated?"true":"false")<<'}';
  }
  out<<"]}"; return out.str();
 }
 std::string text() const {
  if(!enabled) return "";
  std::ostringstream out; out.imbue(std::locale::classic()); out<<std::fixed<<std::setprecision(3);
  out<<"\nPROFILE | "<<kProfileScenarios[static_cast<std::size_t>(scenario)<kProfileScenarios.size()?static_cast<std::size_t>(scenario):0]<<" | diagnostic only / Pixel acceptance UNVERIFIED\nFrame=callback interval, CPU=wall scopes, NOT presented frame/GPU time. Memory=JVM used heap only, not RSS/native/GPU.\nLong-press PROFILE: reset; toggle: new window. Scenario changes reset counters.\n";
  for(std::size_t i=0;i<kProfileMetrics;i++) { const auto& c=counters[i]; out<<kProfileNames[i]<<": ";
   if(!profileAvailable(static_cast<ProfileMetric>(i))) out<<"UNAVAILABLE / not sampled (no backend)";
   else if(c.count==0) out<<"NOT SAMPLED";
   else if(c.saturated) out<<"SATURATED - reset (no valid mean)";
   else if(i==static_cast<std::size_t>(ProfileMetric::Memory)) out<<c.last<<" JVM used bytes, n="<<c.count;
   else out<<"mean "<<(static_cast<double>(c.total)/static_cast<double>(c.count)/1e6)<<" ms, min "<<static_cast<double>(c.minimum)/1e6<<", max "<<static_cast<double>(c.maximum)/1e6<<", n="<<c.count;
   out<<'\n';
  }
  out<<"Streaming=procedural LOD refresh, not disk I/O; NPC=counter cat/story; physics=whole Arena step incl combat/boss; boss_ai=GoldenChicken step; collision=player separation passes. Instrumentation has overhead; no FPS inference.";
  return out.str();
 }
};
struct ProfileSpan {
 Profiler* profile{}; ProfileMetric metric{}; std::uint64_t begin{};
 ProfileSpan(Profiler* p,ProfileMetric m) noexcept:profile(p),metric(m),begin(p?p->start():0) {}
 ~ProfileSpan() { if(profile) profile->finish(metric,begin); }
 ProfileSpan(const ProfileSpan&)=delete; ProfileSpan& operator=(const ProfileSpan&)=delete;
};
}