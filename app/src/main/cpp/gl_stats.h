#pragma once
#include <GLES3/gl3.h>
#include <algorithm>
#include <android/log.h>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <sstream>
#include "gameplay/telemetry.h"
#include "gameplay/profiler.h"
namespace ramen {
// ShadowDepth (renderer R0): the shadow-map depth replay. Before R0 those
// draws carried no group and were counted under whatever group the scene
// set last (usually Guides, from a telegraph ring), which is why a 12-player
// Golden Chicken frame showed "guides 31": about 2 rings plus 29 depth draws.
enum DrawGroup {Boxes,Models,Shadows,Eggs,Rain,Guides,StaticWorld,Present,ShadowDepth};
struct GlStats {
 DrawGroup group=Models;std::array<unsigned,9> groups{};
  unsigned draws{}, instances{}, uploads{}, programs{}, vaos{}, buffers{}, textures{}, fbos{},
      allocations{};
  // Renderer R1: uniform calls that reached the driver, and state calls the
  // frame cache removed (0 when the cache is off). Both are per frame.
  unsigned uniforms{}, stateSkips{};
  unsigned long long uploadBytes{}, allocatedBytes{};
  double buildMs{}, packMs{}, boxMs{};
};
inline GlStats glStats;
struct GlState {
  bool enabled{};
  // Renderer R1, the frame cache: drops GL calls that would set a uniform,
  // texture-unit binding, blend/depth-test enable, depth mask or blend func
  // to the value it already holds. Its knowledge is scoped to ONE frame:
  // beginFrame() (from GpuScene::beginFrame, every GameActivity frame) and
  // reset() forget everything, so the next call of each kind always reaches
  // the driver. Sound because, between beginFrame() and the frame's last
  // tracked call, every GL call that changes this state is made from the
  // native.cpp translation unit, through the macros below. Code that calls GL
  // directly (gl_upscaler.cpp present(), Java) runs after the frame's last
  // tracked call or between frames. frameCache false (graphicsMode < 2, or
  // the debug.ramen.framecache=0 switch) is the previous behaviour, call for call.
  bool frameCache{};
  GLuint program = ~0u, vao = ~0u, arrayBuffer = ~0u;
  static constexpr unsigned kUnknown = ~0u;
  static constexpr std::size_t kUnits = 3; // GL_TEXTURE0..2: atlas, shadow map, logo
  static constexpr std::size_t kUniformSlots = 256; // power of two; ~40 live per frame
  struct UniformSlot {
    unsigned generation{};
    GLuint program{};
    GLint location{};
    unsigned words{};
    std::array<std::uint32_t, 16> bits{};
  };
  unsigned generation = 1; // UniformSlot.generation != generation means empty
  // glActiveTexture is lazy under the cache: the unit the code selected
  // (requested) reaches the driver only before a call that depends on it
  // (a texture bind that is not skipped, glTexParameteri, glTexImage2D,
  // glGenerateMipmap). uniforms() selects units 1 and 2 and back to 0 on
  // every draw only to re-bind textures that are already bound.
  bool requestedKnown{}, driverUnitKnown{};
  GLenum requestedUnit{}, driverUnit{};
  unsigned activeUnit = kUnknown; // unitIndex(requestedUnit): 0..2, or kUnknown (unknown, or a unit >= kUnits)
  std::array<GLuint, kUnits> texture2d{};
  std::array<bool, kUnits> textureKnown{};
  signed char blend = -1, depthTest = -1, depthMask = -1; // -1 unknown
  GLenum blendSrc = kUnknown, blendDst = kUnknown;
  std::array<UniformSlot, kUniformSlots> uniformSlots{};
  void forgetFrame() {
    if (++generation == 0)
      generation = 1, uniformSlots = {};
    requestedKnown = driverUnitKnown = false;
    activeUnit = kUnknown;
    textureKnown = {};
    blend = depthTest = depthMask = -1;
    blendSrc = blendDst = kUnknown;
  }
  void reset(bool use) {
    enabled = use;
    frameCache = use;
    program = vao = arrayBuffer = ~0u;
    forgetFrame();
  }
  // Start of a frame: assume nothing about GL state left by the previous
  // frame (gl_upscaler.cpp and Java may have changed it). No-op when the
  // frame cache is off, so the previous path keeps its exact call sequence.
  void beginFrame() {
    if (!frameCache)
      return;
    program = vao = arrayBuffer = ~0u;
    forgetFrame();
  }
  // The cache slot for `location` in the current program, or nullptr when
  // the call must reach the driver uncached (cache off, location -1, current
  // program unknown, table full).
  UniformSlot *uniformSlot(GLint location) {
    if (!frameCache || location < 0 || program == ~0u)
      return nullptr;
    std::size_t h = ((std::size_t(program) * 0x9E3779B1u) ^ (std::size_t(unsigned(location)) * 0x85EBCA77u)) &
                    (kUniformSlots - 1);
    for (std::size_t n = 0; n < kUniformSlots; n++, h = (h + 1) & (kUniformSlots - 1)) {
      auto &slot = uniformSlots[h];
      if (slot.generation != generation) {
        slot.generation = generation;
        slot.program = program;
        slot.location = location;
        slot.words = 0; // no value known yet
        return &slot;
      }
      if (slot.program == program && slot.location == location)
        return &slot;
    }
    return nullptr;
  }
  static unsigned unitIndex(GLenum unit) {
    return unit == GL_TEXTURE0 ? 0u : unit == GL_TEXTURE1 ? 1u : unit == GL_TEXTURE2 ? 2u : kUnknown;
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
// Renderer R1: issue the code's selected texture unit to the driver before a
// call that acts on the active unit. No-op when the cache is off (the
// unit then went to the driver at glActiveTexture time) or nothing changed.
inline void syncActiveTexture() {
  if (!glState.frameCache || !glState.requestedKnown)
    return;
  if (glState.driverUnitKnown && glState.driverUnit == glState.requestedUnit)
    return;
  ::glActiveTexture(glState.requestedUnit);
  --glStats.stateSkips; // countedActiveTexture counted this request as skipped
  glState.driverUnit = glState.requestedUnit;
  glState.driverUnitKnown = true;
}
inline void countedBindTexture(GLenum target, GLuint p) {
  if (glState.frameCache) {
    const unsigned u = glState.activeUnit;
    if (target == GL_TEXTURE_2D && u < GlState::kUnits) {
      if (glState.textureKnown[u] && glState.texture2d[u] == p) {
        ++glStats.stateSkips;
        return;
      }
      glState.textureKnown[u] = true;
      glState.texture2d[u] = p;
    } else if (target == GL_TEXTURE_2D) {
      glState.textureKnown = {}; // a unit we do not track, or an unknown one: trust none
    }
    syncActiveTexture();
  }
  ++glStats.textures;
  ::glBindTexture(target, p);
}
// Renderer R1 frame-cache wrappers (see GlState). Each skipped call is one
// whose value the driver already holds; everything else reaches ::gl*.
inline void countedActiveTexture(GLenum unit) {
  if (glState.frameCache) {
    // Deferred to syncActiveTexture(); counted as skipped until it is issued.
    ++glStats.stateSkips;
    glState.requestedUnit = unit;
    glState.requestedKnown = true;
    glState.activeUnit = GlState::unitIndex(unit);
    return;
  }
  ::glActiveTexture(unit);
}
inline void countedTexParameteri(GLenum target, GLenum name, GLint value) {
  syncActiveTexture();
  ::glTexParameteri(target, name, value);
}
inline void countedTexImage2D(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h,
                              GLint border, GLenum format, GLenum type, const void *pixels) {
  syncActiveTexture();
  ::glTexImage2D(target, level, internal, w, h, border, format, type, pixels);
}
inline void countedGenerateMipmap(GLenum target) {
  syncActiveTexture();
  ::glGenerateMipmap(target);
}
inline void countedDeleteTextures(GLsizei n, const GLuint *names) {
  // GL reverts a deleted texture's bindings to 0; forget any unit that held one.
  if (glState.frameCache)
    for (GLsizei i = 0; i < n; i++)
      for (std::size_t u = 0; u < GlState::kUnits; u++)
        if (glState.textureKnown[u] && glState.texture2d[u] == names[i])
          glState.textureKnown[u] = false;
  ::glDeleteTextures(n, names);
}
inline signed char *capabilityState(GLenum cap) {
  return cap == GL_BLEND ? &glState.blend : cap == GL_DEPTH_TEST ? &glState.depthTest : nullptr;
}
inline void countedEnable(GLenum cap) {
  if (auto *known = glState.frameCache ? capabilityState(cap) : nullptr) {
    if (*known == 1) {
      ++glStats.stateSkips;
      return;
    }
    *known = 1;
  }
  ::glEnable(cap);
}
inline void countedDisable(GLenum cap) {
  if (auto *known = glState.frameCache ? capabilityState(cap) : nullptr) {
    if (*known == 0) {
      ++glStats.stateSkips;
      return;
    }
    *known = 0;
  }
  ::glDisable(cap);
}
inline void countedDepthMask(GLboolean mask) {
  if (glState.frameCache) {
    const signed char value = mask ? 1 : 0;
    if (glState.depthMask == value) {
      ++glStats.stateSkips;
      return;
    }
    glState.depthMask = value;
  }
  ::glDepthMask(mask);
}
inline void countedBlendFunc(GLenum src, GLenum dst) {
  if (glState.frameCache) {
    if (glState.blendSrc == src && glState.blendDst == dst) {
      ++glStats.stateSkips;
      return;
    }
    glState.blendSrc = src;
    glState.blendDst = dst;
  }
  ::glBlendFunc(src, dst);
}
// True when a uniform call must reach the driver: the frame cache is off,
// cannot track it, or the current program's location holds other bits. The
// comparison is bitwise, so -0.0f vs 0.0f and NaN payloads are never merged.
// Location -1 (a uniform the driver's compiler removed) is skipped: GL
// defines such a call as silently ignored, with no error.
inline bool uniformNeeded(GLint location, const void *bits, unsigned words) {
  if (glState.frameCache && location == -1) {
    ++glStats.stateSkips;
    return false;
  }
  auto *slot = glState.uniformSlot(location);
  if (!slot)
    return true;
  if (slot->words == words && std::memcmp(slot->bits.data(), bits, words * 4u) == 0) {
    ++glStats.stateSkips;
    return false;
  }
  slot->words = words;
  std::memcpy(slot->bits.data(), bits, words * 4u);
  return true;
}
inline void countedUniform1f(GLint l, GLfloat x) {
  if (!uniformNeeded(l, &x, 1))
    return;
  ++glStats.uniforms;
  ::glUniform1f(l, x);
}
inline void countedUniform1i(GLint l, GLint x) {
  if (!uniformNeeded(l, &x, 1))
    return;
  ++glStats.uniforms;
  ::glUniform1i(l, x);
}
inline void countedUniform2f(GLint l, GLfloat x, GLfloat y) {
  const GLfloat v[2] = {x, y};
  if (!uniformNeeded(l, v, 2))
    return;
  ++glStats.uniforms;
  ::glUniform2f(l, x, y);
}
inline void countedUniform3f(GLint l, GLfloat x, GLfloat y, GLfloat z) {
  const GLfloat v[3] = {x, y, z};
  if (!uniformNeeded(l, v, 3))
    return;
  ++glStats.uniforms;
  ::glUniform3f(l, x, y, z);
}
inline void countedUniform4f(GLint l, GLfloat x, GLfloat y, GLfloat z, GLfloat w) {
  const GLfloat v[4] = {x, y, z, w};
  if (!uniformNeeded(l, v, 4))
    return;
  ++glStats.uniforms;
  ::glUniform4f(l, x, y, z, w);
}
inline void countedUniformMatrix4fv(GLint l, GLsizei count, GLboolean transpose, const GLfloat *m) {
  if (count == 1 && !transpose) {
    if (!uniformNeeded(l, m, 16))
      return;
  } else if (auto *slot = glState.uniformSlot(l)) {
    slot->words = 0; // an array or transposed upload: value no longer known
  }
  ++glStats.uniforms;
  ::glUniformMatrix4fv(l, count, transpose, m);
}
inline void countedLinkProgram(GLuint p) {
  // Linking resets a program's uniforms; initialization only, so forget the frame.
  if (glState.frameCache)
    glState.forgetFrame();
  ::glLinkProgram(p);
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
    sum.uploadBytes += glStats.uploadBytes;sum.allocations+=glStats.allocations;sum.allocatedBytes+=glStats.allocatedBytes;for(size_t i=0;i<sum.groups.size();i++) sum.groups[i]+=glStats.groups[i];
    sum.uniforms += glStats.uniforms;
    sum.stateSkips += glStats.stateSkips;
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
        "\"width\":%d,\"height\":%d,\"allocations_mean\":%.3f,\"allocated_bytes_mean\":%.3f,\"draws_by_group\":[%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f,%.3f],%s,%s,%s,\"players\":%d,"
        "\"uniform_calls_mean\":%.3f,\"state_skips_mean\":%.3f}",
        mode, scene, total / 120, cpu[113], cpu[118], cpu[119], gpuCount ? gpuSum / gpuCount : -1,
        gpuCount, sum.draws / 120., sum.uploads / 120., sum.uploadBytes / 120., sum.programs / 120.,
        sum.vaos / 120., sum.buffers / 120., sum.textures / 120., sum.fbos / 120.,
        sum.buildMs / 120, sum.packMs / 120, sum.boxMs / 120, w, h,sum.allocations/120.,sum.allocatedBytes/120.,sum.groups[0]/120.,sum.groups[1]/120.,sum.groups[2]/120.,sum.groups[3]/120.,sum.groups[4]/120.,sum.groups[5]/120.,sum.groups[6]/120.,sum.groups[7]/120.,sum.groups[8]/120.,sim.json("sim_ms").c_str(),sceneCpu.json("scene_cpu_ms").c_str(),presentWait.json("present_wait_ms").c_str(),players,
        sum.uniforms / 120., sum.stateSkips / 120.);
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
#define glActiveTexture ramen::countedActiveTexture
#define glTexParameteri ramen::countedTexParameteri
#define glTexImage2D ramen::countedTexImage2D
#define glGenerateMipmap ramen::countedGenerateMipmap
#define glDeleteTextures ramen::countedDeleteTextures
#define glEnable ramen::countedEnable
#define glDisable ramen::countedDisable
#define glDepthMask ramen::countedDepthMask
#define glBlendFunc ramen::countedBlendFunc
#define glUniform1f ramen::countedUniform1f
#define glUniform1i ramen::countedUniform1i
#define glUniform2f ramen::countedUniform2f
#define glUniform3f ramen::countedUniform3f
#define glUniform4f ramen::countedUniform4f
#define glUniformMatrix4fv ramen::countedUniformMatrix4fv
#define glLinkProgram ramen::countedLinkProgram
