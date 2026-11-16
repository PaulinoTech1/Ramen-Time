// GPU completion timeline (Boss 2026-11-15: GPU time per pass without GL
// timer queries, which this Pixel's driver does not expose).
// gameplay/gpu_timeline.h turns fence signal times (one native fence per
// pass, timestamped by the kernel) and EGL frame timestamps into per-pass
// GPU milliseconds and 120-frame window summaries. These tests pin the
// arithmetic; the device side only collects timestamps.
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include "gameplay/gpu_timeline.h"
namespace {
long checks=0;
void require(bool v,const char* what) { ++checks; if(!v) { std::cerr<<"gpu_timeline assertion failed: "<<what<<"\n"; std::exit(1); } }
bool near(double a,double b,double eps=1e-9) { return std::fabs(a-b)<=eps; }
using namespace ramen;
constexpr std::int64_t ms(double v) { return static_cast<std::int64_t>(v*1000000.0); }
GpuFrameMarks frame(std::int64_t start,std::array<std::int64_t,kGpuPassCount> kick,std::array<std::int64_t,kGpuPassCount> signal) {
 GpuFrameMarks f; f.cpuStartNs=start; f.kickNs=kick; f.signalNs=signal; f.cpuSubmitEndNs=kick[kGpuPassCount-1]; return f;
}
void testIdleGpuBetweenPasses() {
 // shadow kicked 0, done 1; scene kicked 2, done 5; present kicked 6, done 6.5.
 const auto t=gpuPassTimes(frame(0,{ms(0),ms(2),ms(6)},{ms(1),ms(5),ms(6.5)}),-1);
 require(t.ok,"a fully signalled frame resolves");
 require(near(t.ms[0],1) && near(t.ms[1],3) && near(t.ms[2],.5),"an idle GPU starts each pass at its kick");
 require(near(t.busyMs,4.5),"busy time is the sum of pass times, not the wall span");
 require(t.lastSignalNs==ms(6.5),"the frame's last signal is carried to the next frame");
}
void testQueuedPassStartsWhenPreviousEnds() {
 // scene kicked at 0.1 while the shadow pass runs until 1: the scene starts at 1.
 const auto t=gpuPassTimes(frame(0,{ms(0),ms(.1),ms(.2)},{ms(1),ms(4),ms(4.25)}),-1);
 require(t.ok && near(t.ms[1],3) && near(t.ms[2],.25),"a queued pass starts when the GPU finishes the work before it");
}
void testPreviousFrameStillRunning() {
 // last frame's work finished at 2; this frame's shadow pass was kicked at 0.
 const auto t=gpuPassTimes(frame(0,{ms(0),ms(3),ms(5)},{ms(2.5),ms(4),ms(5.5)}),ms(2));
 require(t.ok && near(t.ms[0],.5),"a pass queued behind the previous frame starts when that frame's work ends");
}
void testSkippedPass() {
 // graphics mode 0: no shadow pass is marked.
 const auto t=gpuPassTimes(frame(0,{-1,ms(1),ms(3)},{-1,ms(2),ms(3.5)}),-1);
 require(t.ok && !t.valid[0] && t.valid[1] && t.valid[2],"an unmarked pass is skipped, not failed");
 require(near(t.busyMs,1.5),"a skipped pass adds no time");
}
void testPendingAndDisorderFail() {
 require(!gpuPassTimes(frame(0,{ms(0),ms(1),ms(2)},{ms(1),kGpuTimePending,ms(3)}),-1).ok,"a pending fence leaves the frame unresolved");
 require(!gpuPassTimes(frame(0,{ms(0),ms(1),ms(2)},{ms(1),kGpuTimeInvalid,ms(3)}),-1).ok,"a failed fence fails the frame");
 require(!gpuPassTimes(frame(0,{ms(0),ms(1),ms(2)},{ms(3),ms(2),ms(4)}),-1).ok,"fences signalling out of submission order fail the frame");
 require(!gpuPassTimes(frame(0,{ms(0),ms(5),ms(6)},{ms(1),ms(4),ms(7)}),-1).ok,"a fence signalled before its own kick fails the frame");
}
void testPercentile() {
 std::vector<double> v; for(int i=1;i<=100;i++) v.push_back(i);
 require(near(percentile(v,.5),51) && near(percentile(v,.95),96) && near(percentile(v,.99),100) && near(percentile(v,1),100),"nearest-rank percentiles over a sorted copy");
 require(percentile({},.5)<0,"an empty series reports -1");
}
void testWindow() {
 GpuTimelineWindow w;
 std::int64_t last=-1,t0=0;
 for(unsigned i=0;i<GpuTimelineWindow::kFrames;i++) {
  GpuFrameMarks f=frame(t0,{t0,t0+ms(1),t0+ms(3)},{t0+ms(.5),t0+ms(2.5),t0+ms(3.25)});
  f.cpuSubmitEndNs=t0+ms(3);
  f.renderCompleteNs=t0+ms(3.25);
  f.presentNs=t0+ms(10)+(i==60?ms(16.6667):0); // one late present
  require(!w.full(),"the window is not full before 120 frames");
  last=w.addFrame(f,last);
  t0+=ms(16.6667);
 }
 require(w.full(),"120 frames fill the window");
 require(w.resolved==120 && w.unresolved==0,"all frames resolved");
 const auto s=w.summary();
 require(near(s.passMean[0],.5,1e-6) && near(s.passMean[1],1.5,1e-6) && near(s.passMean[2],.25,1e-6),"per-pass means");
 require(near(s.busyMean,2.25,1e-6) && near(s.busyMax,2.25,1e-6),"busy mean and max");
 require(near(s.completeAfterSubmitMean,.25,1e-6),"render-complete latency after the last submit");
 require(s.presentIntervals==119,"119 intervals between 120 presents");
 require(s.presentOver1_5Vsync==1,"the late present counts once (33 ms); the early one after it is short, not long");
 require(near(s.presentMax,33.3334,1e-3),"the late interval is the max");
 const std::string json=gpuTimelineJson(s,2,8,1);
 for(const char* key:{"\"mode\":2","\"scene\":8","\"load\":1","\"resolved\":120","\"busy_ms\"","\"pass_ms\"","\"shadow\"","\"scene_pass\"","\"present_pass\"","\"present_interval_ms\"","\"over_1_5_vsync\":1"})
  require(json.find(key)!=std::string::npos,"the JSON line carries every field");
 w.addUnresolved();
 require(w.unresolved==1,"unresolved frames are counted, not dropped silently");
 w.reset();
 require(!w.full() && w.resolved==0 && w.unresolved==0 && w.summary().presentIntervals==0,"reset empties the window");
}
void testPresentChainBreaks() {
 GpuTimelineWindow w; std::int64_t last=-1;
 GpuFrameMarks a=frame(0,{0,ms(1),ms(2)},{ms(.5),ms(1.5),ms(2.5)}); a.presentNs=ms(10);
 GpuFrameMarks b=frame(ms(16),{ms(16),ms(17),ms(18)},{ms(16.5),ms(17.5),ms(18.5)}); b.presentNs=kGpuTimeInvalid;
 GpuFrameMarks c=frame(ms(33),{ms(33),ms(34),ms(35)},{ms(33.5),ms(34.5),ms(35.5)}); c.presentNs=ms(43);
 last=w.addFrame(a,last); last=w.addFrame(b,last); last=w.addFrame(c,last);
 require(w.summary().presentIntervals==0,"a frame with no present breaks the interval chain instead of inventing a 33 ms interval");
}
}
int main() {
 testIdleGpuBetweenPasses();
 testQueuedPassStartsWhenPreviousEnds();
 testPreviousFrameStillRunning();
 testSkippedPass();
 testPendingAndDisorderFail();
 testPercentile();
 testWindow();
 testPresentChainBreaks();
 std::cout<<"gpu_timeline tests passed ("<<checks<<" checks)\n";
 return 0;
}
