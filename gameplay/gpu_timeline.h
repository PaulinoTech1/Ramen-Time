#pragma once
// GPU completion timeline (Boss 2026-11-15).
//
// This Pixel's GLES driver exposes no timer queries
// (GL_EXT_disjoint_timer_query is absent), its PowerVR counters are blocked
// for Android GPU Inspector, and it registers no Perfetto render stages for
// a GLES app. It does expose native fence syncs and
// EGL_ANDROID_get_frame_timestamps. The device side
// (app/src/main/cpp/gpu_timeline_android.h) drops one native fence after
// each pass and reads the kernel's signal timestamp later, without
// blocking; it also reads each frame's render-complete and present times.
// This header holds the arithmetic, so the host tests can pin it.
//
// Pass time from fence signals: a pass starts when it was kicked (the CPU
// flushed it) or when the GPU finished the work queued before it,
// whichever is later, and it ends when its fence signals. This is exact
// when the GPU runs passes back to back in submission order, which a
// single GLES context does. Fence wake-up is not involved: the signal
// timestamp is the kernel's, so polling latency adds no error.
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>
namespace ramen {
inline constexpr int kGpuPassCount=3; // shadow, scene, present (blit or upscale)
inline constexpr const char* kGpuPassNames[kGpuPassCount]={"shadow","scene_pass","present_pass"};
inline constexpr std::int64_t kGpuTimeInvalid=-1;
inline constexpr std::int64_t kGpuTimePending=-2;
inline constexpr double kGpuVsyncMs=1000.0/60.0;
struct GpuFrameMarks {
 std::int64_t cpuStartNs{kGpuTimeInvalid};
 std::int64_t cpuSubmitEndNs{kGpuTimeInvalid};
 // kick < 0: the pass was not marked this frame (graphics mode 0 has no shadow pass).
 std::array<std::int64_t,kGpuPassCount> kickNs{kGpuTimeInvalid,kGpuTimeInvalid,kGpuTimeInvalid};
 std::array<std::int64_t,kGpuPassCount> signalNs{kGpuTimeInvalid,kGpuTimeInvalid,kGpuTimeInvalid};
 std::int64_t renderCompleteNs{kGpuTimeInvalid}; // EGL_RENDERING_COMPLETE_TIME_ANDROID
 std::int64_t presentNs{kGpuTimeInvalid};        // EGL_DISPLAY_PRESENT_TIME_ANDROID
};
struct GpuPassTimes {
 std::array<double,kGpuPassCount> ms{};
 std::array<bool,kGpuPassCount> valid{};
 double busyMs{};
 bool ok{true};
 std::int64_t lastSignalNs{kGpuTimeInvalid};
};
// previousLastSignalNs: when the GPU finished the previous frame's last
// marked pass (kGpuTimeInvalid if unknown).
inline GpuPassTimes gpuPassTimes(const GpuFrameMarks& f,std::int64_t previousLastSignalNs) {
 GpuPassTimes out;
 std::int64_t previous=previousLastSignalNs;
 for(int i=0;i<kGpuPassCount;i++) {
  const auto kick=f.kickNs[static_cast<std::size_t>(i)],signal=f.signalNs[static_cast<std::size_t>(i)];
  if(kick<0) continue;
  if(signal<0 || signal<kick || (previous>=0 && signal<previous)) { out.ok=false; out.lastSignalNs=previousLastSignalNs; return out; }
  const auto start=std::max(kick,previous);
  out.ms[static_cast<std::size_t>(i)]=static_cast<double>(signal-start)/1e6;
  out.valid[static_cast<std::size_t>(i)]=true;
  out.busyMs+=out.ms[static_cast<std::size_t>(i)];
  previous=signal;
 }
 out.lastSignalNs=previous;
 return out;
}
// Nearest-rank percentile over a sorted copy; -1 for an empty series.
inline double percentile(std::vector<double> values,double p) {
 if(values.empty()) return -1;
 std::sort(values.begin(),values.end());
 const auto n=values.size();
 const auto index=std::min(n-1,static_cast<std::size_t>(p*static_cast<double>(n)));
 return values[index];
}
inline double meanOf(const std::vector<double>& values) {
 if(values.empty()) return -1;
 double total=0; for(const double v:values) total+=v;
 return total/static_cast<double>(values.size());
}
inline double maxOf(const std::vector<double>& values) { return values.empty()?-1:*std::max_element(values.begin(),values.end()); }
struct GpuTimelineSummary {
 unsigned resolved{},unresolved{};
 std::array<double,kGpuPassCount> passMean{},passP95{},passMax{};
 double busyMean{-1},busyP50{-1},busyP95{-1},busyP99{-1},busyMax{-1};
 double completeAfterSubmitMean{-1},completeAfterSubmitP95{-1},completeAfterSubmitMax{-1};
 unsigned presentIntervals{},presentOver1_5Vsync{};
 double presentP50{-1},presentP95{-1},presentP99{-1},presentMax{-1};
};
struct GpuTimelineWindow {
 static constexpr unsigned kFrames=120;
 std::array<std::vector<double>,kGpuPassCount> pass{};
 std::vector<double> busy,completeAfterSubmit,presentInterval;
 std::int64_t lastPresentNs{kGpuTimeInvalid};
 unsigned resolved{},unresolved{};
 bool full() const { return resolved+unresolved>=kFrames; }
 void addUnresolved() { ++unresolved; lastPresentNs=kGpuTimeInvalid; }
 // Returns the GPU's last signal time to feed the next frame.
 std::int64_t addFrame(const GpuFrameMarks& f,std::int64_t previousLastSignalNs) {
  const GpuPassTimes t=gpuPassTimes(f,previousLastSignalNs);
  if(t.ok) {
   ++resolved;
   for(std::size_t i=0;i<static_cast<std::size_t>(kGpuPassCount);i++) if(t.valid[i]) pass[i].push_back(t.ms[i]);
   busy.push_back(t.busyMs);
  } else ++unresolved;
  if(f.renderCompleteNs>=0 && f.cpuSubmitEndNs>=0) completeAfterSubmit.push_back(static_cast<double>(f.renderCompleteNs-f.cpuSubmitEndNs)/1e6);
  if(f.presentNs>=0 && lastPresentNs>=0) presentInterval.push_back(static_cast<double>(f.presentNs-lastPresentNs)/1e6);
  lastPresentNs=f.presentNs>=0?f.presentNs:kGpuTimeInvalid;
  return t.lastSignalNs;
 }
 GpuTimelineSummary summary() const {
  GpuTimelineSummary s;
  s.resolved=resolved; s.unresolved=unresolved;
  for(std::size_t i=0;i<static_cast<std::size_t>(kGpuPassCount);i++) { s.passMean[i]=meanOf(pass[i]); s.passP95[i]=percentile(pass[i],.95); s.passMax[i]=maxOf(pass[i]); }
  s.busyMean=meanOf(busy); s.busyP50=percentile(busy,.5); s.busyP95=percentile(busy,.95); s.busyP99=percentile(busy,.99); s.busyMax=maxOf(busy);
  s.completeAfterSubmitMean=meanOf(completeAfterSubmit); s.completeAfterSubmitP95=percentile(completeAfterSubmit,.95); s.completeAfterSubmitMax=maxOf(completeAfterSubmit);
  s.presentIntervals=static_cast<unsigned>(presentInterval.size());
  for(const double v:presentInterval) if(v>kGpuVsyncMs*1.5) ++s.presentOver1_5Vsync;
  s.presentP50=percentile(presentInterval,.5); s.presentP95=percentile(presentInterval,.95); s.presentP99=percentile(presentInterval,.99); s.presentMax=maxOf(presentInterval);
  return s;
 }
 void reset() { *this=GpuTimelineWindow{}; }
};
// One logcat line (tag RamenGpu) per window. load is the probe's GPU load
// multiplier (1 = normal); see the gfxGpuLoad launch extra.
inline std::string gpuTimelineJson(const GpuTimelineSummary& s,int mode,int scene,int load) {
 std::array<char,1536> b{};
 int n=std::snprintf(b.data(),b.size(),
  "{\"mode\":%d,\"scene\":%d,\"load\":%d,\"resolved\":%u,\"unresolved\":%u,"
  "\"busy_ms\":{\"mean\":%.3f,\"p50\":%.3f,\"p95\":%.3f,\"p99\":%.3f,\"max\":%.3f},\"pass_ms\":{",
  mode,scene,load,s.resolved,s.unresolved,s.busyMean,s.busyP50,s.busyP95,s.busyP99,s.busyMax);
 std::string out(b.data(),static_cast<std::size_t>(std::max(0,n)));
 for(std::size_t i=0;i<static_cast<std::size_t>(kGpuPassCount);i++) {
  n=std::snprintf(b.data(),b.size(),"%s\"%s\":{\"mean\":%.3f,\"p95\":%.3f,\"max\":%.3f}",i?",":"",kGpuPassNames[i],s.passMean[i],s.passP95[i],s.passMax[i]);
  out.append(b.data(),static_cast<std::size_t>(std::max(0,n)));
 }
 n=std::snprintf(b.data(),b.size(),
  "},\"complete_after_submit_ms\":{\"mean\":%.3f,\"p95\":%.3f,\"max\":%.3f},"
  "\"present_interval_ms\":{\"n\":%u,\"p50\":%.3f,\"p95\":%.3f,\"p99\":%.3f,\"max\":%.3f,\"over_1_5_vsync\":%u}}",
  s.completeAfterSubmitMean,s.completeAfterSubmitP95,s.completeAfterSubmitMax,
  s.presentIntervals,s.presentP50,s.presentP95,s.presentP99,s.presentMax,s.presentOver1_5Vsync);
 out.append(b.data(),static_cast<std::size_t>(std::max(0,n)));
 return out;
}
} // namespace ramen
