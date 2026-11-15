#pragma once
// Passive Pixel telemetry recorder (validation system P4).
//
// A bounded, fail-closed ring of per-window measurement records. It
// persists NOTHING by itself: Java drains it over JNI on a bounded
// cadence (the 600-callback FrameTiming window boundary + onPause) and
// appends the drained JSON lines to app-specific storage. It samples
// NOTHING by itself: the records summarize windows the existing
// instrumentation already aggregates (FrameStats 120-sample windows
// via a sink hook in gl_stats.h; FrameTiming windows and thermal
// samples are built Java-side from the existing Java collectors).
// The recorder is diagnostic-only: no save record, no gameplay
// pointer, no threshold, no feedback to the simulation, no network,
// no identifier. See docs/validation/telemetry-design.md.
//
// Threading: the ring is NOT internally synchronized. All access is
// under arenaMutex in native.cpp, the same lock that guards Profiler.
// The disabled path is a single branch: record attempts while
// disabled do no work, allocate nothing, and change no state.
//
// Schema: every record serializes to exactly one JSON object on one
// line, with field "v" naming the schema version. The Java-side
// record builders (TelemetryRecords.java) emit the same schema for
// the kinds they own. Bump kTelemetrySchemaVersion, the Java
// SCHEMA_VERSION, and the design doc together, never one alone.
#include <array>
#include <cstdint>
#include <iomanip>
#include <locale>
#include <sstream>
#include <string>
#include "profiler.h"
namespace ramen {
// Schema version shared with TelemetryRecords.java and
// tools/telemetry-summary.py. A reader MUST reject unknown versions.
inline constexpr int kTelemetrySchemaVersion=1;
// Ring capacity: 64 frame windows is ~128 seconds of play at 60 Hz
// (one window per 120 frames), far above the ~10 s drain cadence, so
// a missed drain never loses a window in normal play. A full ring
// drops the OLDEST record and counts it; it never blocks, never
// grows, and never fails a push.
inline constexpr std::size_t kTelemetryRingCapacity=64;
// Record kinds. Sequences are PER KIND, not global: the file is
// append-ordered, and tools/telemetry-summary.py groups by kind.
// FrameWindow records are built natively; TimingWindow and Thermal
// records are built Java-side (TelemetryRecords.java) and never pass
// through this ring. The enum lives here so both sides share the
// kind names ("frame_window", "timing_window", "thermal").
enum class TelemetryKind : std::uint8_t { FrameWindow=0, TimingWindow=1, Thermal=2 };
inline constexpr std::array<const char*,3> kTelemetryKindNames{{"frame_window","timing_window","thermal"}};
// One summarized window. Only the fields of the record's kind are
// meaningful; the rest are zero. Factories below are the only way to
// build a record, so the zero invariant holds by construction.
// Field meanings (all honest labels, matching the source collectors):
//  cpu_*_ms: FrameStats callback-interval percentiles over the window
//    (CPU wall time per rendered frame, NOT presented frame time).
//  gpu_span_mean_ms: mean disjoint-timer-query span, or -1 when no
//    GPU sample completed in the window (the FrameStats sentinel).
//  draws/uploads/upload_bytes: per-frame means of the counted GL
//    submission calls (CPU submission, NOT GPU execution).
//  scenario: the Profiler scenario in effect when the window closed.
struct TelemetryRecord {
 TelemetryKind kind{TelemetryKind::FrameWindow};
 std::uint64_t sequence{};
 std::uint32_t samples{};
 std::int32_t mode{}, scene{}, width{}, height{};
 double cpuMeanMs{}, cpuP95Ms{}, cpuP99Ms{}, cpuMaxMs{}, gpuSpanMeanMs{};
 std::uint32_t gpuSamples{};
 double drawsMean{}, uploadsMean{}, uploadBytesMean{};
 std::uint8_t scenario{};
};
// Summary of one completed FrameStats window, handed to the sink.
// Defined here (not in gl_stats.h) so the sink signature and the
// record factory share one plain struct with no GLES dependency.
struct FrameWindowSummary {
 double cpuMeanMs{}, cpuP95Ms{}, cpuP99Ms{}, cpuMaxMs{}, gpuSpanMeanMs{};
 std::uint32_t gpuSamples{};
 double drawsMean{}, uploadsMean{}, uploadBytesMean{};
 std::int32_t mode{}, scene{}, width{}, height{};
 std::uint32_t samples{};
};
inline TelemetryRecord makeFrameWindowRecord(const FrameWindowSummary& summary,ProfileScenario scenario) noexcept {
 TelemetryRecord record;
 record.kind=TelemetryKind::FrameWindow;
 record.samples=summary.samples;
 record.mode=summary.mode; record.scene=summary.scene; record.width=summary.width; record.height=summary.height;
 record.cpuMeanMs=summary.cpuMeanMs; record.cpuP95Ms=summary.cpuP95Ms; record.cpuP99Ms=summary.cpuP99Ms; record.cpuMaxMs=summary.cpuMaxMs;
 record.gpuSpanMeanMs=summary.gpuSpanMeanMs; record.gpuSamples=summary.gpuSamples;
 record.drawsMean=summary.drawsMean; record.uploadsMean=summary.uploadsMean; record.uploadBytesMean=summary.uploadBytesMean;
 record.scenario=static_cast<std::uint8_t>(scenario);
 return record;
}
struct TelemetryRing {
 bool enabled{};
 std::array<TelemetryRecord,kTelemetryRingCapacity> slots{};
 std::size_t head{}, count{};
 std::uint64_t nextSequence{1};
 std::uint64_t dropped{};
 bool isEnabled() const noexcept { return enabled; }
 void setEnabled(bool on) noexcept { enabled=on; }
 // Push stamps the per-kind sequence. While disabled this is a
 // no-op: no state changes, nothing is counted as dropped.
 void push(const TelemetryRecord& record) noexcept {
  if(!enabled) return;
  TelemetryRecord stamped=record;
  stamped.sequence=nextSequence++;
  if(count<kTelemetryRingCapacity) { slots[(head+count)%kTelemetryRingCapacity]=stamped; ++count; }
  else { slots[head]=stamped; head=(head+1)%kTelemetryRingCapacity; ++dropped; }
 }
 std::size_t size() const noexcept { return count; }
 std::uint64_t droppedCount() const noexcept { return dropped; }
 // Copy out in FIFO order and clear. Returns the number copied.
 // The caller supplies the buffer; at most capacity records exist.
 std::size_t drain(TelemetryRecord* out,std::size_t max) noexcept {
  const std::size_t n=count<max?count:max;
  for(std::size_t i=0;i<n;++i) out[i]=slots[(head+i)%kTelemetryRingCapacity];
  head=0; count=0;
  return n;
 }
 void reset() noexcept { slots={}; head=0; count=0; nextSequence=1; dropped=0; }
};
// One JSON object, no trailing newline. Field order is pinned: the
// host suite asserts exact strings, and tools/telemetry-summary.py
// parses by field name. Doubles print with %.6f (the FrameStats
// convention); the classic locale keeps the decimal point a '.'.
inline std::string telemetryRecordJson(const TelemetryRecord& record) {
 std::ostringstream out; out.imbue(std::locale::classic());
 out<<std::fixed<<std::setprecision(6);
 out<<"{\"v\":"<<kTelemetrySchemaVersion<<",\"kind\":\""<<kTelemetryKindNames[static_cast<std::size_t>(record.kind)]<<"\",\"seq\":"<<record.sequence;
 out<<",\"samples\":"<<record.samples<<",\"mode\":"<<record.mode<<",\"scene\":"<<record.scene<<",\"width\":"<<record.width<<",\"height\":"<<record.height;
 out<<",\"scenario\":\""<<kProfileScenarios[record.scenario<kProfileScenarios.size()?record.scenario:0]<<"\"";
 out<<",\"cpu_mean_ms\":"<<record.cpuMeanMs<<",\"cpu_p95_ms\":"<<record.cpuP95Ms<<",\"cpu_p99_ms\":"<<record.cpuP99Ms<<",\"cpu_max_ms\":"<<record.cpuMaxMs;
 out<<",\"gpu_span_mean_ms\":"<<record.gpuSpanMeanMs<<",\"gpu_samples\":"<<record.gpuSamples;
 out<<",\"draws_mean\":"<<record.drawsMean<<",\"uploads_mean\":"<<record.uploadsMean<<",\"upload_bytes_mean\":"<<record.uploadBytesMean<<"}";
 return out.str();
}
// Drain the ring and serialize every record, one JSON object per
// line with a trailing newline. Empty string when the ring is empty
// (including while disabled: nothing was ever recorded).
inline std::string telemetryDrainJson(TelemetryRing& ring) {
 std::array<TelemetryRecord,kTelemetryRingCapacity> batch{};
 const std::size_t n=ring.drain(batch.data(),batch.size());
 if(n==0) return "";
 std::string out;
 for(std::size_t i=0;i<n;++i) { out+=telemetryRecordJson(batch[i]); out+='\n'; }
 return out;
}
}
