// Passive Pixel telemetry recorder (validation system P4): the ring
// holds per-window measurement summaries, drops the oldest when full,
// and does nothing at all while disabled. These tests pin the ring
// semantics (FIFO order, drop-oldest, per-kind sequences, drain
// clears), the JSON schema (exact field names, order, and values),
// the disabled-means-inert guarantee, and the overhead micro-benchmark
// (printed, not asserted: host timings bound the recorder cost; they
// are not device overhead claims).
#include <chrono>
#include <cmath>
#include <iostream>
#include <string>
#include "gameplay/telemetry.h"
static int checks{};
static void require(bool ok,const char* what) { checks++; if(!ok) { std::cout<<"FAIL: "<<what<<"\n"; std::exit(1); } }
using namespace ramen;
static FrameWindowSummary summary(double cpuMean,double gpuSpan=7.5) {
 FrameWindowSummary s{};
 s.cpuMeanMs=cpuMean; s.cpuP95Ms=cpuMean+1.0; s.cpuP99Ms=cpuMean+2.0; s.cpuMaxMs=cpuMean+3.0;
 s.gpuSpanMeanMs=gpuSpan; s.gpuSamples=30;
 s.drawsMean=410.5; s.uploadsMean=12.25; s.uploadBytesMean=274512.0;
 s.mode=2; s.scene=0; s.width=2243; s.height=1080; s.samples=120;
 return s;
}
static bool contains(const std::string& hay,const char* needle) { return hay.find(needle)!=std::string::npos; }
int main() {
 // Schema version: shared with TelemetryRecords.java and
 // tools/telemetry-summary.py. All three must move together.
 require(kTelemetrySchemaVersion==1,"schema version is 1");
 require(kTelemetryRingCapacity==64,"ring capacity is 64");
 require(std::string(kTelemetryKindNames[0])=="frame_window","kind 0 is frame_window");
 require(std::string(kTelemetryKindNames[1])=="timing_window","kind 1 is timing_window");
 require(std::string(kTelemetryKindNames[2])=="thermal","kind 2 is thermal");
 // Disabled means inert: pushes change nothing, drain nothing, and
 // no sequence is consumed, so enabling later starts at sequence 1.
 {
  TelemetryRing ring;
  require(!ring.isEnabled(),"ring starts disabled");
  for(int i=0;i<10;++i) ring.push(makeFrameWindowRecord(summary(16.0),ProfileScenario::Courtyard));
  require(ring.size()==0,"disabled pushes record nothing");
  require(ring.droppedCount()==0,"disabled pushes count nothing as dropped");
  require(telemetryDrainJson(ring).empty(),"disabled drain is empty");
  ring.setEnabled(true);
  ring.push(makeFrameWindowRecord(summary(16.0),ProfileScenario::Courtyard));
  std::array<TelemetryRecord,kTelemetryRingCapacity> batch{};
  require(ring.drain(batch.data(),batch.size())==1,"one record after enabling");
  require(batch[0].sequence==1,"first enabled push takes sequence 1");
 }
 // FIFO order, per-kind sequences, drain clears.
 {
  TelemetryRing ring; ring.setEnabled(true);
  for(int i=0;i<5;++i) ring.push(makeFrameWindowRecord(summary(10.0+i),ProfileScenario::Opening));
  require(ring.size()==5,"five pushes fill five slots");
  std::array<TelemetryRecord,kTelemetryRingCapacity> batch{};
  require(ring.drain(batch.data(),batch.size())==5,"drain returns five");
  for(int i=0;i<5;++i) {
   require(batch[i].sequence==static_cast<std::uint64_t>(i+1),"sequences are 1..5 in order");
   require(std::fabs(batch[i].cpuMeanMs-(10.0+i))<1e-9,"FIFO order preserved");
  }
  require(ring.size()==0,"drain clears the ring");
  require(ring.drain(batch.data(),batch.size())==0,"second drain is empty");
  ring.push(makeFrameWindowRecord(summary(1.0),ProfileScenario::Counter));
  require(ring.drain(batch.data(),batch.size())==1,"push after drain works");
  require(batch[0].sequence==6,"sequences stay monotonic across drains");
 }
 // Overflow drops the oldest and counts it; the ring never grows.
 {
  TelemetryRing ring; ring.setEnabled(true);
  for(int i=0;i<70;++i) ring.push(makeFrameWindowRecord(summary(static_cast<double>(i)),ProfileScenario::Rain));
  require(ring.size()==64,"ring caps at capacity");
  require(ring.droppedCount()==6,"six oldest records dropped");
  std::array<TelemetryRecord,kTelemetryRingCapacity> batch{};
  require(ring.drain(batch.data(),batch.size())==64,"drain returns capacity");
  require(batch[0].sequence==7,"oldest surviving record is sequence 7");
  require(batch[63].sequence==70,"newest surviving record is sequence 70");
  require(std::fabs(batch[0].cpuMeanMs-6.0)<1e-9,"oldest surviving record keeps its values");
 }
 // Disabling stops recording but keeps buffered records for the
 // final drain; re-enabling resumes with monotonic sequences.
 {
  TelemetryRing ring; ring.setEnabled(true);
  ring.push(makeFrameWindowRecord(summary(5.0),ProfileScenario::FourPlayer));
  ring.setEnabled(false);
  ring.push(makeFrameWindowRecord(summary(6.0),ProfileScenario::FourPlayer));
  require(ring.size()==1,"push while disabled after disable records nothing");
  std::string drained=telemetryDrainJson(ring);
  require(!drained.empty(),"buffered record survives disable for the final drain");
  require(contains(drained,"\"seq\":1"),"drained record keeps sequence 1");
  ring.setEnabled(true);
  ring.push(makeFrameWindowRecord(summary(7.0),ProfileScenario::FourPlayer));
  std::array<TelemetryRecord,kTelemetryRingCapacity> batch{};
  ring.drain(batch.data(),batch.size());
  require(batch[0].sequence==2,"sequence resumes monotonically after re-enable");
 }
 // Reset clears everything including sequences and drop counts.
 {
  TelemetryRing ring; ring.setEnabled(true);
  for(int i=0;i<70;++i) ring.push(makeFrameWindowRecord(summary(1.0),ProfileScenario::Courtyard));
  ring.reset();
  require(ring.size()==0 && ring.droppedCount()==0,"reset clears slots and drops");
  ring.push(makeFrameWindowRecord(summary(1.0),ProfileScenario::Courtyard));
  std::array<TelemetryRecord,kTelemetryRingCapacity> batch{};
  ring.drain(batch.data(),batch.size());
  require(batch[0].sequence==1,"reset restarts sequences at 1");
  require(ring.isEnabled(),"reset does not change the enabled flag");
 }
 // Factory: kind, scenario, and the unused-fields-zero invariant.
 {
  TelemetryRecord record=makeFrameWindowRecord(summary(16.5),ProfileScenario::GoldenChickenFour);
  require(record.kind==TelemetryKind::FrameWindow,"factory sets the frame-window kind");
  require(record.scenario==static_cast<std::uint8_t>(ProfileScenario::GoldenChickenFour),"factory stamps the scenario");
  require(record.sequence==0,"factory leaves sequencing to the ring");
  require(record.samples==120 && record.mode==2 && record.width==2243 && record.height==1080,"factory copies window geometry");
 }
 // JSON: exact schema, field order, values, determinism. The string
 // below is the contract tools/telemetry-summary.py parses.
 {
  TelemetryRing ring; ring.setEnabled(true);
  ring.push(makeFrameWindowRecord(summary(16.5),ProfileScenario::Courtyard));
  std::array<TelemetryRecord,kTelemetryRingCapacity> batch{};
  ring.drain(batch.data(),batch.size());
  std::string json=telemetryRecordJson(batch[0]);
  const char* expected="{\"v\":1,\"kind\":\"frame_window\",\"seq\":1,\"samples\":120,\"mode\":2,\"scene\":0,\"width\":2243,\"height\":1080,\"scenario\":\"courtyard\",\"cpu_mean_ms\":16.500000,\"cpu_p95_ms\":17.500000,\"cpu_p99_ms\":18.500000,\"cpu_max_ms\":19.500000,\"gpu_span_mean_ms\":7.500000,\"gpu_samples\":30,\"draws_mean\":410.500000,\"uploads_mean\":12.250000,\"upload_bytes_mean\":274512.000000}";
  require(json==expected,"frame-window JSON is exactly the pinned schema string");
  require(telemetryRecordJson(batch[0])==json,"serialization is deterministic");
 }
 // GPU sentinel: -1 survives serialization (no GPU sample completed).
 {
  TelemetryRecord record=makeFrameWindowRecord(summary(16.0,-1.0),ProfileScenario::Counter);
  record.gpuSamples=0;
  require(contains(telemetryRecordJson(record),"\"gpu_span_mean_ms\":-1.000000"),"GPU sentinel -1 serializes");
  require(contains(telemetryRecordJson(record),"\"gpu_samples\":0"),"zero GPU samples serializes");
 }
 // Drain JSON: one object per line, trailing newline, empty when empty.
 {
  TelemetryRing ring; ring.setEnabled(true);
  require(telemetryDrainJson(ring).empty(),"empty ring drains to empty string");
  ring.push(makeFrameWindowRecord(summary(1.0),ProfileScenario::Courtyard));
  ring.push(makeFrameWindowRecord(summary(2.0),ProfileScenario::Counter));
  std::string drained=telemetryDrainJson(ring);
  require(drained.back()=='\n',"drain output ends with a newline");
  std::size_t lines=0; for(char c:drained) if(c=='\n') ++lines;
  require(lines==2,"drain output has one line per record");
  require(contains(drained,"\"scenario\":\"courtyard\"") && contains(drained,"\"scenario\":\"counter\""),"drain keeps both scenarios in order");
  require(drained.find("\"scenario\":\"courtyard\"")<drained.find("\"scenario\":\"counter\""),"drain order is FIFO");
  require(ring.size()==0,"drain JSON consumes the ring");
 }
 // Overhead micro-benchmark (host only, printed not asserted). The
 // disabled call is the per-frame cost when telemetry is off: one
 // branch. The enabled push is the per-window cost: one push per 120
 // frames. The drain+serialize cost is paid at most once per 600
 // callbacks on the UI thread, never on the frame path.
 {
  TelemetryRing off;
  TelemetryRecord probe=makeFrameWindowRecord(summary(16.0),ProfileScenario::Courtyard);
  const int reps=1000000;
  auto start=std::chrono::steady_clock::now();
  for(int i=0;i<reps;++i) off.push(probe);
  auto end=std::chrono::steady_clock::now();
  double disabledNs=std::chrono::duration<double,std::nano>(end-start).count()/reps;
  TelemetryRing on; on.setEnabled(true);
  start=std::chrono::steady_clock::now();
  for(int i=0;i<reps;++i) on.push(probe);
  end=std::chrono::steady_clock::now();
  double enabledNs=std::chrono::duration<double,std::nano>(end-start).count()/reps;
  require(on.size()==64 && on.droppedCount()==static_cast<std::uint64_t>(reps-64),"benchmark ring overflow behaves");
  std::string drained;
  start=std::chrono::steady_clock::now();
  for(int i=0;i<1000;++i) { for(int j=0;j<64;++j) on.push(probe); drained=telemetryDrainJson(on); }
  end=std::chrono::steady_clock::now();
  double drainUs=std::chrono::duration<double,std::micro>(end-start).count()/1000.0;
  std::cout<<"telemetry overhead (host micro-benchmark, NOT device overhead): disabled push="<<(disabledNs<0.01?"<0.01 (below floor: the call compiles to no observable work)":std::to_string(disabledNs)+" ns")<<", enabled push="<<enabledNs<<" ns, drain+serialize 64 records="<<drainUs<<" us, drain bytes="<<drained.size()<<"\n";
  require(!drained.empty(),"benchmark drain produces output");
 }
 std::cout<<"telemetry_tests: "<<checks<<" checks passed\n";
 return 0;
}
