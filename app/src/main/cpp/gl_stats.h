#pragma once
#include <GLES3/gl3.h>
#include <algorithm>
#include <android/log.h>
#include <array>
#include <chrono>
#include <sstream>
#include "gameplay/telemetry.h"
#include "gameplay/profiler.h"
namespace ramen {
enum DrawGroup {Boxes,Models,Shadows,Eggs,Rain,Guides,StaticWorld,Present};
struct GlStats {
 DrawGroup group=Models;std::array<unsigned,8> groups{};
  unsigned draws{}, instances{}, uploads{}, programs{}, vaos{}, buffers{}, textures{}, fbos{},
      allocations{};
  unsigned long long uploadBytes{}, allocatedBytes{};
  double buildMs{}, packMs{}, boxMs{};
};
inline GlStats glStats;
struct GlState {
  bool enabled{};
  GLuint program = ~0u, vao = ~0u, arrayBuffer = ~0u;
  void reset(bool use) {
    enabled = use;
    program = vao = arrayBuffer = ~0u;
  }
};
inline GlState glState;
inline double gfxNow() {
  return std::chrono::duration<double, std::milli>(
             std::chrono::steady_clock::now().time_since_epoch())
      .count();
}
inline void countedDrawArrays(GLenum mode, GLint first, GLsizei count) {
  ++glStats.draws;++glStats.groups[glStats.group];
  ::glDrawArrays(mode, first, count);
}
inline void countedDrawArraysInstanced(GLenum mode, GLint first, GLsizei count, GLsizei instances) {
  ++glStats.draws;++glStats.groups[glStats.group];
  glStats.instances += instances;
  ::glDrawArraysInstanced(mode, first, count, instances);
}
inline void countedDrawElementsInstanced(GLenum mode, GLsizei count, GLenum type,
                                         const void *indices, GLsizei instances) {
  ++glStats.draws;++glStats.groups[glStats.group];
  glStats.instances += instances;
  ::glDrawElementsInstanced(mode, count, type, indices, instances);
}
inline void countedBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size,
                                 const void *data) {
  ++glStats.uploads;
  glStats.uploadBytes += size;
  ::glBufferSubData(target, offset, size, data);
}
inline void countedBufferData(GLenum target, GLsizeiptr size, const void *data, GLenum usage) {
  ++glStats.allocations;
  glStats.allocatedBytes += size;
  if (data) {
    ++glStats.uploads;
    glStats.uploadBytes += size;
  }
  ::glBufferData(target, size, data, usage);
}
inline void countedUseProgram(GLuint p) {
  if (glState.enabled && glState.program == p)
    return;
  glState.program = p;
  ++glStats.programs;
  ::glUseProgram(p);
}
inline void countedBindVertexArray(GLuint p) {
  if (glState.enabled && glState.vao == p)
    return;
  glState.vao = p;
  ++glStats.vaos;
  ::glBindVertexArray(p);
}
inline void countedBindBuffer(GLenum target, GLuint p) {
  if (target == GL_ARRAY_BUFFER) {
    if (glState.enabled && glState.arrayBuffer == p)
      return;
    glState.arrayBuffer = p;
  }
  ++glStats.buffers;
  ::glBindBuffer(target, p);
}
inline void countedBindTexture(GLenum target, GLuint p) {
  ++glStats.textures;
  ::glBindTexture(target, p);
}
inline void countedBindFramebuffer(GLenum target, GLuint p) {
  ++glStats.fbos;
  ::glBindFramebuffer(target, p);
}
struct FrameStats {
  // Per-frame spans in ms, filled by the frame path before record(): simulation ticks, scene draw submission up to
  // the final blit or upscale, and from there to the end of the render scope (where the window-buffer wait lands).
  SpanWindow sim, sceneCpu, presentWait;
  int players{};
  std::array<double, 120> cpu{};
  unsigned count{};
  GlStats sum{};
  double gpuSum{};
  unsigned gpuCount{};
  // Passive-telemetry sink (validation P4): when set, each completed
  // 120-sample window summary is handed to the sink after the logcat
  // lines below are written. Null by default: zero overhead (one null
  // check per completed window). Set/cleared only by native.cpp under
  // arenaMutex (see refreshFrameStatsSink); frameStats={} resets clear
  // it, and native.cpp re-arms it after every reset.
  void (*sink)(const FrameWindowSummary&, void*) = nullptr;
  void* sinkContext = nullptr;
  void record(double ms,const double* gpu,unsigned gpuReady,int mode,int scene,int w,int h) {
    cpu[count++] = ms;
    sum.draws += glStats.draws;
    sum.uploads += glStats.uploads;
    sum.uploadBytes += glStats.uploadBytes;sum.allocations+=glStats.allocations;sum.allocatedBytes+=glStats.allocatedBytes;for(size_t i=0;i<8;i++) sum.groups[i]+=glStats.groups[i];
    sum.programs += glStats.programs;
    sum.vaos += glStats.vaos;
    sum.buffers += glStats.buffers;
    sum.textures += glStats.textures;
    sum.fbos += glStats.fbos;
    sum.buildMs += glStats.buildMs;
    sum.packMs += glStats.packMs;
    sum.boxMs += glStats.boxMs;
    for(unsigned i=0;i<gpuReady;i++) {gpuSum+=gpu[i];++gpuCount;}
    if (count < cpu.size())
      return;
    double total = 0;
    for (auto value : cpu)
      total += value;
    std::sort(cpu.begin(), cpu.end());
    FrameWindowSummary summary;
    summary.cpuMeanMs = total / 120;
    summary.cpuP95Ms = cpu[113];
    summary.cpuP99Ms = cpu[118];
    summary.cpuMaxMs = cpu[119];
    summary.gpuSpanMeanMs = gpuCount ? gpuSum / gpuCount : -1;
    summary.gpuSamples = gpuCount;
    summary.drawsMean = sum.draws / 120.;
    summary.uploadsMean = sum.uploads / 120.;
    summary.uploadBytesMean = sum.uploadBytes / 120.;
    summary.mode = mode;
    summary.scene = scene;
    summary.width = w;
    summary.height = h;
    summary.samples = 120;
    __android_log_print(
        ANDROID_LOG_INFO, "RamenFrame",
        "{\"mode\":%d,\"scene\":%d,\"samples\":120,\"cpu_mean_ms\":%.6f,\"cpu_p95_ms\":%.6f,\"cpu_"
        "p99_ms\":%.6f,\"cpu_max_ms\":%.6f,\"gpu_span_mean_ms\":%.6f,\"gpu_samples\":%u,\"draws_"
        "mean\":%.3f,\"uploads_mean\":%.3f,\"upload_bytes_mean\":%.3f,\"program_calls_mean\":%.3f,"
        "\"vao_calls_mean\":%.3f,\"buffer_calls_mean\":%.3f,\"texture_calls_mean\":%.3f,\"fbo_"
        "calls_mean\":%.3f,\"build_mean_ms\":%.6f,\"pack_mean_ms\":%.6f,\"box_mean_ms\":%.6f,"
        "\"width\":%d,\"height\":%d,\"allocations_mean\":%.3f,\"allocated_bytes_mean\":%.3f,\"draws_by_group\":[%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f],%s,%s,%s,\"players\":%d}",
        mode, scene, total / 120, cpu[113], cpu[118], cpu[119], gpuCount ? gpuSum / gpuCount : -1,
        gpuCount, sum.draws / 120., sum.uploads / 120., sum.uploadBytes / 120., sum.programs / 120.,
        sum.vaos / 120., sum.buffers / 120., sum.textures / 120., sum.fbos / 120.,
        sum.buildMs / 120, sum.packMs / 120, sum.boxMs / 120, w, h,sum.allocations/120.,sum.allocatedBytes/120.,sum.groups[0]/120.,sum.groups[1]/120.,sum.groups[2]/120.,sum.groups[3]/120.,sum.groups[4]/120.,sum.groups[5]/120.,sum.groups[6]/120.,sum.groups[7]/120.,sim.json("sim_ms").c_str(),sceneCpu.json("scene_cpu_ms").c_str(),presentWait.json("present_wait_ms").c_str(),players);
    sim.clear(); sceneCpu.clear(); presentWait.clear();
    std::ostringstream raw;
    raw << "{\"cpu_ms\":[";
    for (size_t i = 0; i < cpu.size(); i++) {
      if (i)
        raw << ',';
      raw << cpu[i];
    }
    raw << "]}";
    __android_log_write(ANDROID_LOG_INFO, "RamenTimes", raw.str().c_str());
    if (sink)
      sink(summary, sinkContext);
    count = 0;
    sum = {};
    gpuSum = 0;
    gpuCount = 0;
  }
};
} // namespace ramen
#define glDrawArrays ramen::countedDrawArrays
#define glDrawArraysInstanced ramen::countedDrawArraysInstanced
#define glDrawElementsInstanced ramen::countedDrawElementsInstanced
#define glBufferSubData ramen::countedBufferSubData
#define glBufferData ramen::countedBufferData
#define glUseProgram ramen::countedUseProgram
#define glBindVertexArray ramen::countedBindVertexArray
#define glBindBuffer ramen::countedBindBuffer
#define glBindTexture ramen::countedBindTexture
#define glBindFramebuffer ramen::countedBindFramebuffer
