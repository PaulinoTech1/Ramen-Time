#pragma once
#include <EGL/egl.h>
#include <GLES2/gl2ext.h>
#include <GLES3/gl3.h>
#include <array>
#include <cstring>
namespace ramen {
// Optional, nonblocking instrumentation. Pending query storage is never reused.
struct GpuClock {
  PFNGLGENQUERIESEXTPROC gen{};
  PFNGLBEGINQUERYEXTPROC beginQuery{};
  PFNGLENDQUERYEXTPROC endQuery{};
  PFNGLGETQUERYOBJECTUIVEXTPROC available{};
  PFNGLGETQUERYOBJECTUI64VEXTPROC result{};
  struct Slot {
    GLuint id{};
    bool pending{};
    unsigned epoch{};
  };
  std::array<Slot, 8> slots{};
  unsigned frame{}, epoch{}, disjoints{}, skips{};
  int active = -1;
  double sample = -1;
  bool supported{};std::array<double,8> completed{};unsigned completedCount{};
  void initialize() {
    slots = {};
    frame = epoch = disjoints = skips = 0;
    active = -1;
    sample = -1;
    supported = false;
    GLint n = 0;
    glGetIntegerv(GL_NUM_EXTENSIONS, &n);
    for (GLint i = 0; i < n; i++) { const auto *ext = reinterpret_cast<const char *>(glGetStringi(GL_EXTENSIONS, i));
      if (ext && std::strcmp(ext,
                      "GL_EXT_disjoint_timer_query") == 0)
        supported = true; }
    if (!supported)
      return;
    gen = reinterpret_cast<PFNGLGENQUERIESEXTPROC>(eglGetProcAddress("glGenQueriesEXT"));
    beginQuery = reinterpret_cast<PFNGLBEGINQUERYEXTPROC>(eglGetProcAddress("glBeginQueryEXT"));
    endQuery = reinterpret_cast<PFNGLENDQUERYEXTPROC>(eglGetProcAddress("glEndQueryEXT"));
    available = reinterpret_cast<PFNGLGETQUERYOBJECTUIVEXTPROC>(
        eglGetProcAddress("glGetQueryObjectuivEXT"));
    result = reinterpret_cast<PFNGLGETQUERYOBJECTUI64VEXTPROC>(
        eglGetProcAddress("glGetQueryObjectui64vEXT"));
    supported = gen && beginQuery && endQuery && available && result;
    if (!supported)
      return;
    auto queryInfo = reinterpret_cast<PFNGLGETQUERYIVEXTPROC>(eglGetProcAddress("glGetQueryivEXT"));
    GLint bits = 0;
    if (queryInfo)
      queryInfo(GL_TIME_ELAPSED_EXT, GL_QUERY_COUNTER_BITS_EXT, &bits);
    if (bits == 0) {
      supported = false;
      return;
    }
    GLuint ids[8]{};
    gen(8, ids);
    for (unsigned i = 0; i < 8; i++)
      slots[i].id = ids[i];
  }
  void begin() {
    sample = -1;completedCount=0;
    if (!supported)
      return;
    GLint disjoint = 0;
    glGetIntegerv(GL_GPU_DISJOINT_EXT, &disjoint);
    if (disjoint) {
      ++epoch;
      ++disjoints;
    }
    for (auto &s : slots)
      if (s.pending) {
        GLuint ready = 0;
        available(s.id, GL_QUERY_RESULT_AVAILABLE_EXT, &ready);
        if (!ready)
          continue;
        GLuint64 ns = 0;
        result(s.id, GL_QUERY_RESULT_EXT, &ns);
        s.pending = false;
        if (s.epoch == epoch && !disjoint && ns>0) {sample=double(ns)/1e6;completed[completedCount++]=sample;}
      }
    if (++frame % 4)
      return;
    for (unsigned i = 0; i < slots.size(); i++)
      if (!slots[i].pending) {
        active = int(i);
        slots[i].epoch = epoch;
        beginQuery(GL_TIME_ELAPSED_EXT, slots[i].id);
        return;
      }
    ++skips;
  }
  void end() {
    if (active >= 0) {
      endQuery(GL_TIME_ELAPSED_EXT);
      slots[active].pending = true;
      active = -1;
    }
  }
};
} // namespace ramen
