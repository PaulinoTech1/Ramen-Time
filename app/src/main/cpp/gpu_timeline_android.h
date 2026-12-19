#pragma once
// Device side of the GPU completion timeline (gameplay/gpu_timeline.h).
//
// Per pass: one EGL native fence (EGL_ANDROID_native_fence_sync), flushed
// and dup'd to a sync_file fd. The kernel stamps the moment the fence
// signals; SYNC_IOC_FILE_INFO reads that stamp later without blocking, so
// no waiter thread is needed and polling latency adds no error.
// Per frame: EGL_ANDROID_get_frame_timestamps gives render-complete and
// display-present times for the frame GLSurfaceView swaps next.
// All timestamps are CLOCK_MONOTONIC nanoseconds.
//
// Active only while profiling (probe launches, the perfProfile extra, the
// PROFILE button). When it is off, nothing here runs and nothing is
// allocated. Fences add one glFlush per pass while profiling; the flush
// lands where each pass already ends (an FBO switch or the swap), so the
// tile-based GPU sees no extra render.
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <linux/sync_file.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>
#include <cstring>
#include <deque>
#include <vector>
#include "gameplay/gpu_timeline.h"
namespace ramen {
inline std::int64_t monotonicNs() {
 timespec t{}; clock_gettime(CLOCK_MONOTONIC,&t);
 return static_cast<std::int64_t>(t.tv_sec)*1000000000LL+t.tv_nsec;
}
// Signal time of a sync_file, without blocking: kGpuTimePending while it
// has not signalled, kGpuTimeInvalid on error.
inline std::int64_t syncFileSignalNs(int fd) {
 sync_file_info info{};
 if(ioctl(fd,SYNC_IOC_FILE_INFO,&info)<0 || info.num_fences==0) return kGpuTimeInvalid;
 if(info.status==0) return kGpuTimePending;
 if(info.status<0) return kGpuTimeInvalid;
 std::vector<sync_fence_info> fences(info.num_fences);
 info.sync_fence_info=reinterpret_cast<std::uintptr_t>(fences.data());
 if(ioctl(fd,SYNC_IOC_FILE_INFO,&info)<0) return kGpuTimeInvalid;
 std::int64_t latest=kGpuTimeInvalid;
 for(const auto& f:fences) {
  if(f.status==0) return kGpuTimePending;
  if(f.status<0) return kGpuTimeInvalid;
  latest=std::max(latest,static_cast<std::int64_t>(f.timestamp_ns));
 }
 return latest;
}
struct GpuTimeline {
 bool fencesSupported{},timestampsSupported{};
 PFNEGLCREATESYNCKHRPROC createSync{};
 PFNEGLDESTROYSYNCKHRPROC destroySync{};
 PFNEGLDUPNATIVEFENCEFDANDROIDPROC dupFence{};
 PFNEGLGETNEXTFRAMEIDANDROIDPROC nextFrameId{};
 PFNEGLGETFRAMETIMESTAMPSANDROIDPROC frameTimestamps{};
 EGLSurface timestampSurface{EGL_NO_SURFACE};
 struct Pending {
  GpuFrameMarks marks;
  std::array<int,kGpuPassCount> fd{-1,-1,-1};
  EGLuint64KHR frameId{};
  EGLSurface surface{EGL_NO_SURFACE};
  bool hasFrameId{},failed{};
  int age{};
 };
 static constexpr int kMaxAge=12; // frames to wait for a fence or a present before giving up
 std::deque<Pending> pending;
 Pending current;
 bool inFrame{};
 GpuTimelineWindow window;
 std::int64_t lastSignalNs{kGpuTimeInvalid};
 unsigned windows{};
 bool reportedFrameIdError{};
 unsigned timestampFailures{},timestampRearms{};
 static bool hasExtension(const char* list,const char* name) {
  if(!list) return false;
  const std::size_t n=std::strlen(name);
  for(const char* p=std::strstr(list,name);p;p=std::strstr(p+1,name)) if((p==list||p[-1]==' ') && (p[n]==' '||p[n]=='\0')) return true;
  return false;
 }
 // Called whenever the EGL context is (re)created.
 void initialize() {
  discardPending();
  window.reset(); lastSignalNs=kGpuTimeInvalid; inFrame=false; timestampSurface=EGL_NO_SURFACE;
  const char* ext=eglQueryString(eglGetCurrentDisplay(),EGL_EXTENSIONS);
  createSync=reinterpret_cast<PFNEGLCREATESYNCKHRPROC>(eglGetProcAddress("eglCreateSyncKHR"));
  destroySync=reinterpret_cast<PFNEGLDESTROYSYNCKHRPROC>(eglGetProcAddress("eglDestroySyncKHR"));
  dupFence=reinterpret_cast<PFNEGLDUPNATIVEFENCEFDANDROIDPROC>(eglGetProcAddress("eglDupNativeFenceFDANDROID"));
  nextFrameId=reinterpret_cast<PFNEGLGETNEXTFRAMEIDANDROIDPROC>(eglGetProcAddress("eglGetNextFrameIdANDROID"));
  frameTimestamps=reinterpret_cast<PFNEGLGETFRAMETIMESTAMPSANDROIDPROC>(eglGetProcAddress("eglGetFrameTimestampsANDROID"));
  fencesSupported=hasExtension(ext,"EGL_ANDROID_native_fence_sync") && hasExtension(ext,"EGL_KHR_fence_sync") && createSync && destroySync && dupFence;
  timestampsSupported=hasExtension(ext,"EGL_ANDROID_get_frame_timestamps") && nextFrameId && frameTimestamps;
  __android_log_print(ANDROID_LOG_INFO,"RamenGpu","native_fence_sync=%d get_frame_timestamps=%d",fencesSupported?1:0,timestampsSupported?1:0);
 }
 ~GpuTimeline() { discardPending(); }
 void discardPending() {
  for(auto& p:pending) closeFds(p);
  pending.clear();
  closeFds(current);
  current=Pending{};
 }
 static void closeFds(Pending& p) { for(int& fd:p.fd) if(fd>=0) { close(fd); fd=-1; } }
 void beginFrame() {
  if(!fencesSupported && !timestampsSupported) return;
  closeFds(current);
  current=Pending{};
  current.marks.cpuStartNs=monotonicNs();
  if(timestampsSupported) {
   EGLDisplay display=eglGetCurrentDisplay(); EGLSurface surface=eglGetCurrentSurface(EGL_DRAW);
   if(surface!=EGL_NO_SURFACE) {
    if(surface!=timestampSurface) {
     // (Re)arm on a new surface, and again after a failed query: the
     // surface is reconfigured while the window insets settle at start-up
     // (EGL_BAD_SURFACE on frame 3) and can keep its handle.
     if(eglSurfaceAttrib(display,surface,EGL_TIMESTAMPS_ANDROID,EGL_TRUE)!=EGL_TRUE) __android_log_print(ANDROID_LOG_WARN,"RamenGpu","EGL_TIMESTAMPS_ANDROID enable failed: 0x%x",eglGetError());
     timestampSurface=surface; ++timestampRearms;
    }
    current.hasFrameId=nextFrameId(display,surface,&current.frameId)==EGL_TRUE;
    if(!current.hasFrameId && !reportedFrameIdError) { reportedFrameIdError=true; __android_log_print(ANDROID_LOG_WARN,"RamenGpu","eglGetNextFrameIdANDROID failed: 0x%x",eglGetError()); }
    current.surface=surface;
   }
  }
  inFrame=true;
 }
 void markPass(int pass) {
  if(!inFrame || !fencesSupported || pass<0 || pass>=kGpuPassCount) return;
  const auto i=static_cast<std::size_t>(pass);
  if(current.fd[i]>=0) return; // one fence per pass per frame
  EGLDisplay display=eglGetCurrentDisplay();
  EGLSyncKHR sync=createSync(display,EGL_SYNC_NATIVE_FENCE_ANDROID,nullptr);
  if(sync==EGL_NO_SYNC_KHR) return;
  glFlush(); // the native fence fd exists only once the fence is flushed
  const int fd=dupFence(display,sync);
  destroySync(display,sync);
  if(fd<0) return;
  current.fd[i]=fd;
  current.marks.kickNs[i]=monotonicNs();
  current.marks.signalNs[i]=kGpuTimePending;
 }
 void endFrame() {
  if(!inFrame) return;
  inFrame=false;
  current.marks.cpuSubmitEndNs=monotonicNs();
  pending.push_back(current);
  current=Pending{}; // fds now belong to the pending entry
  while(pending.size()>static_cast<std::size_t>(kMaxAge)+4) { closeFds(pending.front()); pending.pop_front(); window.addUnresolved(); }
 }
 // Resolve finished frames in submission order; log a window every 120.
 void poll(int mode,int scene,int load) {
  for(auto& p:pending) {
   ++p.age;
   for(std::size_t i=0;i<static_cast<std::size_t>(kGpuPassCount);i++) {
    if(p.fd[i]<0) continue;
    const auto t=syncFileSignalNs(p.fd[i]);
    if(t==kGpuTimePending) continue;
    p.marks.signalNs[i]=t; close(p.fd[i]); p.fd[i]=-1;
   }
   // A frame is queued only when GLSurfaceView swaps after onDrawFrame
   // returns, so the frame just ended (age 1) has no timestamps yet and
   // querying it fails with EGL_BAD_ACCESS. Ask from age 2.
   if(p.hasFrameId && p.age>=2) {
    const EGLint names[2]={EGL_RENDERING_COMPLETE_TIME_ANDROID,EGL_DISPLAY_PRESENT_TIME_ANDROID};
    EGLnsecsANDROID values[2]{EGL_TIMESTAMP_PENDING_ANDROID,EGL_TIMESTAMP_PENDING_ANDROID};
    if(p.surface!=timestampSurface) p.hasFrameId=false;
    else if(frameTimestamps(eglGetCurrentDisplay(),p.surface,p.frameId,2,names,values)!=EGL_TRUE) {
     const EGLint error=eglGetError();
     if(++timestampFailures<=3) __android_log_print(ANDROID_LOG_WARN,"RamenGpu","eglGetFrameTimestampsANDROID failed: 0x%x (frame %llu, age %d); re-arming",error,static_cast<unsigned long long>(p.frameId),p.age);
     p.hasFrameId=false;
     timestampSurface=EGL_NO_SURFACE; // re-enable timestamps on the current surface next frame
    }
    else if(values[0]!=EGL_TIMESTAMP_PENDING_ANDROID && values[1]!=EGL_TIMESTAMP_PENDING_ANDROID) {
     p.marks.renderCompleteNs=values[0]>=0?values[0]:kGpuTimeInvalid;
     p.marks.presentNs=values[1]>=0?values[1]:kGpuTimeInvalid;
     p.hasFrameId=false;
    }
   }
  }
  while(!pending.empty()) {
   Pending& p=pending.front();
   bool waiting=p.hasFrameId; for(const int fd:p.fd) waiting|=fd>=0;
   if(waiting && p.age<=kMaxAge) break;
   if(waiting) { closeFds(p); window.addUnresolved(); }
   else lastSignalNs=window.addFrame(p.marks,lastSignalNs);
   pending.pop_front();
   if(window.full()) {
    __android_log_print(ANDROID_LOG_INFO,"RamenGpu","%s",gpuTimelineJson(window.summary(),mode,scene,load).c_str());
    window.reset(); ++windows;
   }
  }
 }
};
} // namespace ramen
