// Operation Mathematical Advantage, Phase 0: reproducible renderer baseline.
// Drives the REAL GpuScene, GpuBoxes and VertexStream against recording GL
// stubs (the render_cache_tests precedent: no GPU, no shaders, no context),
// plus the REAL model builders, NPC mesh cache, LOD/culling selection and
// shadow-fit math. What this measures is CPU-side work only: geometry
// construction, pose generation, vertex packing, stream upload bytes, draw
// submission counts and GL state-change counts. It measures NO GPU execution
// time, NO presented frame time, NO thermal behavior and NO driver stalls:
// those are DEVICE-ONLY and stay PENDING in the Phase 0 report.
//
// Fixtures (directive Phase 0 scenarios A-G, reconciled with the validation
// profiler scenarios and the gfxProbe scenes into this ONE set; see
// docs/validation/mathadv-phase0-baseline.md for the mapping):
//   A minimal scene (dry Market hall only, 0 players)
//   B typical Market gameplay (hall, 4 players, 5 roster NPCs, 4 pedestrians)
//   C 12 active player models
//   D five-stage Susano Chicken encounter (plus the 3-phase Golden table)
//   E 25 visible NPCs (the npc_benchmark.h crowd: 20 ambient + 5 roster)
//   F dense environment + weather (largest area scene, neighbours, full rain)
//   G worst-case combination (synthetic union; NOT a reachable gameplay frame)
// Fixed fixture parameters: ticks=600, gameplay camera frame, aspect 2.226
// (Pixel 10 Pro XL landscape), renderQuality 1 Balanced, height cap 900,
// graphicsMode 2 (the default Pixel path: stream + resident actors + boxes +
// shadow map). Timings are printed, never asserted: counts and digests are
// asserted (determinism + cache invariants), so the suite is a regression
// fixture on every host while the numbers stay comparable across revisions
// through the printed table. Run: ctest -R mathadv_baseline -V, or
// tools/mathadv-baseline.sh. No em dashes in this file.
#include <GLES3/gl3.h>
#include <android/log.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// ---- recording GL stubs. Defined BEFORE gl_stats.h: its trailing #defines
// rename glDrawArrays etc. to counted wrappers, so definitions must precede
// that include. The counted wrappers call ::gl* and land here. Uniform and
// vertex-attrib calls are NOT counted by glStats, so the stub log is the
// source of truth for per-draw uniform/attrib churn. ----
namespace rec {
struct Counters {
  unsigned long long draws{}, drawVerts{}, instancedDraws{}, instancedVerts{}, instancedCount{};
  unsigned long long elemDraws{}, elemInstances{};
  unsigned long long bufferDataCalls{}, bufferDataBytes{}, bufferSubDataCalls{}, bufferSubDataBytes{};
  unsigned long long streamSubDataCalls{}, streamSubDataBytes{};
  unsigned long long useProgram{}, bindVao{}, bindBuffer{}, bindTexture{}, bindFramebuffer{};
  unsigned long long uniform1f{}, uniform1i{}, uniform2f{}, uniform3f{}, uniform4f{}, uniformMatrix{};
  unsigned long long attribPointer{}, enableAttrib{}, attribDivisor{};
  unsigned long long activeTexture{}, blendFunc{}, depthMask{}, enableCalls{}, disableCalls{};
  unsigned long long legacyDraws{};
  std::uint64_t uploadHash{1469598103934665603ull};
  bool operator==(const Counters& o) const {
    return draws == o.draws && drawVerts == o.drawVerts && instancedDraws == o.instancedDraws &&
        instancedVerts == o.instancedVerts && instancedCount == o.instancedCount &&
        elemDraws == o.elemDraws && elemInstances == o.elemInstances &&
        bufferDataCalls == o.bufferDataCalls && bufferDataBytes == o.bufferDataBytes &&
        bufferSubDataCalls == o.bufferSubDataCalls && bufferSubDataBytes == o.bufferSubDataBytes &&
        streamSubDataCalls == o.streamSubDataCalls && streamSubDataBytes == o.streamSubDataBytes &&
        useProgram == o.useProgram && bindVao == o.bindVao && bindBuffer == o.bindBuffer &&
        bindTexture == o.bindTexture && bindFramebuffer == o.bindFramebuffer &&
        uniform1f == o.uniform1f && uniform1i == o.uniform1i && uniform2f == o.uniform2f &&
        uniform3f == o.uniform3f && uniform4f == o.uniform4f && uniformMatrix == o.uniformMatrix &&
        attribPointer == o.attribPointer && enableAttrib == o.enableAttrib &&
        attribDivisor == o.attribDivisor && activeTexture == o.activeTexture &&
        blendFunc == o.blendFunc && depthMask == o.depthMask && enableCalls == o.enableCalls &&
        disableCalls == o.disableCalls && legacyDraws == o.legacyDraws && uploadHash == o.uploadHash;
  }
};
Counters total;
unsigned nextId = 1;
unsigned boundBuffer = 0;
unsigned streamIds[3] = {0, 0, 0};
void hashBytes(const void* data, std::size_t n) {
  const auto* p = static_cast<const unsigned char*>(data);
  for (std::size_t i = 0; i < n; i++) {
    total.uploadHash ^= p[i];
    total.uploadHash *= 1099511628211ull;
  }
}
bool isStreamBuffer(unsigned id) { return id == streamIds[0] || id == streamIds[1] || id == streamIds[2]; }
void clear() { total = Counters{}; }
}  // namespace rec

static FakeSync syncPool[64];
static unsigned syncAt = 0;
static unsigned uniformLocNext = 100;
static unsigned programNext = 500;

void glGenBuffers(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenVertexArrays(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenTextures(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenFramebuffers(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenRenderbuffers(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glDeleteTextures(GLsizei, const GLuint*) {}
void glDeleteFramebuffers(GLsizei, const GLuint*) {}
void glDeleteRenderbuffers(GLsizei, const GLuint*) {}
void glBindBuffer(GLenum, GLuint b) {
  rec::boundBuffer = b;
  ++rec::total.bindBuffer;
}
void glBindVertexArray(GLuint) { ++rec::total.bindVao; }
void glBindTexture(GLenum, GLuint) { ++rec::total.bindTexture; }
void glBindFramebuffer(GLenum, GLuint) { ++rec::total.bindFramebuffer; }
void glBindRenderbuffer(GLenum, GLuint) {}
void glBufferData(GLenum, GLsizeiptr size, const void* data, GLenum) {
  ++rec::total.bufferDataCalls;
  rec::total.bufferDataBytes += static_cast<unsigned long long>(size);
  if (data != nullptr) rec::hashBytes(data, static_cast<std::size_t>(size));
}
void glBufferSubData(GLenum, GLintptr, GLsizeiptr size, const void* data) {
  ++rec::total.bufferSubDataCalls;
  rec::total.bufferSubDataBytes += static_cast<unsigned long long>(size);
  if (rec::isStreamBuffer(rec::boundBuffer)) {
    ++rec::total.streamSubDataCalls;
    rec::total.streamSubDataBytes += static_cast<unsigned long long>(size);
  }
  if (data != nullptr) rec::hashBytes(data, static_cast<std::size_t>(size));
}
GLenum glClientWaitSync(GLsync, GLbitfield, GLuint64) { return GL_ALREADY_SIGNALED; }
void glDeleteSync(GLsync) {}
GLsync glFenceSync(GLenum, GLbitfield) { return &syncPool[syncAt++ % 64]; }
void glDrawArrays(GLenum, GLint, GLsizei count) {
  ++rec::total.draws;
  rec::total.drawVerts += static_cast<unsigned long long>(count);
}
void glDrawArraysInstanced(GLenum, GLint, GLsizei count, GLsizei instances) {
  ++rec::total.instancedDraws;
  rec::total.instancedVerts += static_cast<unsigned long long>(count);
  rec::total.instancedCount += static_cast<unsigned long long>(instances);
}
void glDrawElementsInstanced(GLenum, GLsizei, GLenum, const void*, GLsizei instances) {
  ++rec::total.elemDraws;
  rec::total.elemInstances += static_cast<unsigned long long>(instances);
}
void glUseProgram(GLuint) { ++rec::total.useProgram; }
void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) {
  ++rec::total.attribPointer;
}
void glEnableVertexAttribArray(GLuint) { ++rec::total.enableAttrib; }
void glDisableVertexAttribArray(GLuint) {}
void glVertexAttribDivisor(GLuint, GLuint) { ++rec::total.attribDivisor; }
GLenum glGetError() { return GL_NO_ERROR; }
void glUniform1f(GLint, GLfloat) { ++rec::total.uniform1f; }
void glUniform1i(GLint, GLint) { ++rec::total.uniform1i; }
void glUniform2f(GLint, GLfloat, GLfloat) { ++rec::total.uniform2f; }
void glUniform3f(GLint, GLfloat, GLfloat, GLfloat) { ++rec::total.uniform3f; }
void glUniform4f(GLint, GLfloat, GLfloat, GLfloat, GLfloat) { ++rec::total.uniform4f; }
void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const GLfloat*) { ++rec::total.uniformMatrix; }
GLint glGetUniformLocation(GLuint, const GLchar*) { return static_cast<GLint>(uniformLocNext++); }
void glActiveTexture(GLenum) { ++rec::total.activeTexture; }
void glTexParameteri(GLenum, GLenum, GLint) {}
void glTexImage2D(GLenum, GLint, GLint, GLsizei, GLsizei, GLint, GLenum, GLenum, const void*) {}
void glGenerateMipmap(GLenum) {}
void glFramebufferTexture2D(GLenum, GLenum, GLenum, GLuint, GLint) {}
void glDrawBuffers(GLsizei, const GLenum*) {}
void glReadBuffer(GLenum) {}
GLenum glCheckFramebufferStatus(GLenum) { return GL_FRAMEBUFFER_COMPLETE; }
void glGetIntegerv(GLenum, GLint* v) { *v = 0; }
GLboolean glIsEnabled(GLenum) { return GL_TRUE; }
void glViewport(GLint, GLint, GLsizei, GLsizei) {}
void glDisable(GLenum) { ++rec::total.disableCalls; }
void glEnable(GLenum) { ++rec::total.enableCalls; }
void glDepthMask(GLboolean) { ++rec::total.depthMask; }
void glColorMask(GLboolean, GLboolean, GLboolean, GLboolean) {}
void glDeleteBuffers(GLsizei, const GLuint*) {}
void glBlendFunc(GLenum, GLenum) { ++rec::total.blendFunc; }
void glFinish() {}
GLuint glCreateProgram() { return programNext++; }
void glAttachShader(GLuint, GLuint) {}
void glLinkProgram(GLuint) {}
void glDeleteShader(GLuint) {}
void glDeleteProgram(GLuint) {}
void glGetProgramiv(GLuint, GLenum, GLint* v) { *v = 1; }
void glGetProgramInfoLog(GLuint, GLsizei, GLsizei*, GLchar*) {}
GLuint glCreateShader(GLenum) { return programNext++; }
void glShaderSource(GLuint, GLsizei, const GLchar* const*, const GLint*) {}
void glCompileShader(GLuint) {}
void glGetShaderiv(GLuint, GLenum, GLint* v) { *v = 1; }
void glGetShaderInfoLog(GLuint, GLsizei, GLsizei*, GLchar*) {}
void glTexStorage2D(GLenum, GLsizei, GLenum, GLsizei, GLsizei) {}
void glRenderbufferStorage(GLenum, GLenum, GLsizei, GLsizei) {}
void glFramebufferRenderbuffer(GLenum, GLenum, GLenum, GLuint) {}

// ---- renderer headers under test ----
#include "app/src/main/cpp/gl_stats.h"
#include "app/src/main/cpp/gfx.h"
#include "app/src/main/cpp/boxes.h"

// ---- gameplay headers under test ----
#include "gameplay/display_scaling.h"
#include "gameplay/environment.h"
#include "gameplay/market_space.h"
#include "gameplay/models.h"
#include "gameplay/npc_benchmark.h"
#include "gameplay/npc_lod.h"
#include "gameplay/npc_mesh_cache.h"
#include "gameplay/npc_models.h"
#include "gameplay/opening.h"
#include "gameplay/pedestrians.h"
#include "gameplay/polish_kit.h"
#include "gameplay/vistas.h"
#include "gameplay/walkup_speakers.h"
#include "gameplay/weather.h"
#include "gameplay/bosses/regional_models_a.h"
#include "gameplay/bosses/regional_models_b.h"
#include "gameplay/bosses/regional_models_c.h"
#include "gameplay/bosses/susano_model.h"
#include "gameplay/scenes/canal_scene.h"
#include "gameplay/scenes/common_scene.h"
#include "gameplay/scenes/kelley_scene.h"
#include "gameplay/scenes/lake_scene.h"
#include "gameplay/scenes/market_interior.h"
#include "gameplay/scenes/market_scene.h"
#include "gameplay/scenes/norwich_scene.h"
#include "gameplay/scenes/portland_scene.h"
#include "gameplay/scenes/southbridge_scene.h"
#include "gameplay/scenes/technocopia_scene.h"

namespace {
using namespace ramen;
long checks = 0;
void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::cerr << "mathadv_baseline assertion failed: " << what << "\n";
    std::exit(1);
  }
}
volatile std::uint64_t sink = 0;

// Fixed fixture parameters (see the file header).
constexpr int kTicks = 600;
constexpr float kAspect = 2.226f;  // Pixel 10 Pro XL landscape, 2992x1344
constexpr float kHalfHeightExplore = 6.4f;
constexpr float kEggScatterProgress = 0.5f;

std::size_t modelVerts(const Model& m) {
  std::size_t n = 0;
  for (const auto& p : m.parts) n += p.mesh.vertices.size();
  return n;
}
std::uint64_t modelDigest(const Model& m) {
  std::uint64_t h = 1469598103934665603ull;
  for (const auto& p : m.parts)
    for (const auto& v : p.mesh.vertices) {
      const float vals[9] = {v.x, v.y, v.z, v.nx, v.ny, v.nz, v.shade, v.u, v.v};
      for (float f : vals) {
        std::uint32_t bits = 0;
        std::memcpy(&bits, &f, sizeof(bits));
        h ^= bits;
        h *= 1099511628211ull;
      }
    }
  return h;
}
double nowMs() { return gfxNow(); }

// Median per-iteration milliseconds over 5 timed reps of `iters`
// iterations, after 2 warmup reps. fn(i) returns a digest mixed into
// the sink so the work cannot be eliminated.
template <typename F>
double benchPerIter(F fn, int iters, std::uint64_t& digestOut) {
  std::uint64_t digest = 0;
  for (int w = 0; w < 2; w++)
    for (int i = 0; i < iters; i++) digest ^= fn(i);
  std::array<double, 5> ms{};
  for (int r = 0; r < 5; r++) {
    const double start = nowMs();
    for (int i = 0; i < iters; i++) digest ^= fn(i);
    ms[static_cast<std::size_t>(r)] = (nowMs() - start) / static_cast<double>(iters);
  }
  std::sort(ms.begin(), ms.end());
  digestOut = digest;
  sink += digest;
  return ms[2];
}
void printMs(const char* scenario, const char* metric, double ms) {
  std::cout << "MATHADV " << scenario << " " << metric << " " << ms << " ms_per_iter\n";
}
void printCount(const char* scenario, const char* metric, unsigned long long v) {
  std::cout << "MATHADV " << scenario << " " << metric << " " << v << "\n";
}

// The shadow-pass dispatcher, verbatim logic from native.cpp:
// GpuScene commands replay through issueDepth, GpuBoxes commands
// through GpuBoxes::issueDepth, legacy commands never touch the map.
void issueDepthCommand(void* owner, const VertexStream::Command& c) {
  if (c.run == GpuScene::issue) GpuScene::issueDepth(owner, c);
  else if (c.run == GpuBoxes::issue) GpuBoxes::issueDepth(owner, c);
}
// Legacy-path draw (rain lines, guides): one counted draw in the
// Rain group. The stub records the count; the primitive type on
// device is GL_LINES, the count is what this fixture measures.
void legacyDraw(void*, const VertexStream::Command& c) {
  glStats.group = Rain;
  glDrawArrays(GL_TRIANGLES, 0, c.count);
  ++rec::total.legacyDraws;
}
GLuint fakeCompile(GLenum, const char*) { return programNext++; }

// One mode-2 frame drive: stream + GpuScene + GpuBoxes, set up the
// way native.cpp initialize() + onSurfaceCreated leave them (fake
// program ids, every uniform location live as in the RESIDENT_ACTORS
// shader, atlas present, logo absent, shadow map ready in steady
// state). No initialize(): no GPU, no shaders.
// FrameDrive is ~0.5 MB (GpuScene scratch plus GpuBoxes; the 4.3 MB
// VertexStream is heap-owned inside it). Two stack instances in one
// scope exceed the 1 MB Windows default stack, because both
// destructors run at scope end: the first MSVC gate run segfaulted
// on exactly that shape (two drives in runDeterministic). Every
// construction site heap-allocates the drive. The static_assert
// below is the tripwire: if the drive ever shrinks well below the
// danger line, the allocation discipline can be revisited
// deliberately, not silently.
struct FrameDrive {
  static_assert(sizeof(VertexStream) > 1024 * 1024,
                "VertexStream exceeds the Windows default stack: heap or static storage only");
  GpuScene gpu;
  GpuBoxes boxes;
  std::unique_ptr<VertexStream> owned;
  VertexStream& stream;
  FrameDrive() : owned(std::make_unique<VertexStream>()), stream(*owned) {
    stream.initialize();
    rec::streamIds[0] = stream.buffers[0];
    rec::streamIds[1] = stream.buffers[1];
    rec::streamIds[2] = stream.buffers[2];
    gpu.stream = &stream;
    gpu.residentActors = true;
    gpu.lit = 10;
    gpu.eggs = 20;
    gpu.depth = 30;
    gpu.vao = 50;
    gpu.vbo = 51;
    gpu.hallVao = 52;
    gpu.hallVbo = 53;
    gpu.eggVao = 900;
    gpu.eggMeshVbo = 901;
    gpu.eggInstances = 902;
    gpu.eggCount = 192;  // sphereMesh(1,4,8): 4*8*6 vertices
    gpu.albedoAtlas = 700;
    gpu.hasAtlas = true;
    gpu.hasLogo = false;
    gpu.logoTex = 0;
    gpu.shadowTex = 800;
    gpu.shadowFbo = 801;
    gpu.shadowReady = true;
    for (int k = 0; k < 2; k++) {
      auto& loc = gpu.locations[static_cast<std::size_t>(k)];
      const GLint base = 101 + k * 20;
      loc.cam = base + 0; loc.projection = base + 1; loc.indoor = base + 2; loc.shadow = base + 3;
      loc.actor = base + 4; loc.facing = base + 5; loc.atlas = base + 6; loc.texturesOn = base + 7;
      loc.shadowMatrix = base + 8; loc.shadowMap = base + 9; loc.shadowOn = base + 10;
      loc.logoTex = base + 11; loc.logoOn = base + 12;
    }
    gpu.depthLocations.shadowMatrix = 141;
    gpu.depthLocations.actor = 142;
    gpu.depthLocations.facing = 143;
    gpu.camera = gameplayCameraFrame();
    gpu.aspect = kAspect;
    gpu.halfHeight = kHalfHeightExplore;
    gpu.indoor = false;
    const ShadowFit fit = shadowFit(gpu.camera, kAspect, kHalfHeightExplore, kShadowMapSize);
    require(fit.valid, "shadow fit is valid for the fixture frame");
    gpu.shadowMatrix = fit.matrix;
    require(boxes.initialize(fakeCompile, &stream), "GpuBoxes initializes against stubs");
    boxes.camera = gpu.camera;
    boxes.aspect = kAspect;
    boxes.half = kHalfHeightExplore;
    boxes.shadowMatrix = fit.matrix;
    boxes.shadowTex = gpu.shadowTex;
    boxes.shadowReady = true;
    glState.reset(true);  // mode 2 dedup on, as native.cpp initialize() sets it
  }
  GlStats depthStats{}, colorStats{};
  rec::Counters frameMark{}, frameTotals{};
  void beginFrame() {
    glStats = {};
    npcMeshCacheBeginFrame();
    gpu.beginFrame();
    stream.begin();
    frameMark = rec::total;
  }
  // Shadow replay, then the color pass, then end: the native.cpp
  // frame order (renderShadowMap, vertexStream.draw, vertexStream.end).
  // Returns {depthPassCounters, colorPassCounters} as stub deltas and
  // records the per-pass glStats deltas in depthStats/colorStats.
  std::pair<rec::Counters, rec::Counters> finishFrame() {
    const rec::Counters beforeDepth = rec::total;
    const GlStats beforeDepthStats = glStats;
    stream.replayDepth(issueDepthCommand);
    const rec::Counters afterDepth = rec::total;
    const GlStats afterDepthStats = glStats;
    stream.draw();
    const rec::Counters afterColor = rec::total;
    const GlStats afterColorStats = glStats;
    stream.end();
    auto deltaStats = [](const GlStats& a, const GlStats& b) {
      GlStats d;
      d.draws = b.draws - a.draws;
      d.instances = b.instances - a.instances;
      d.uploads = b.uploads - a.uploads;
      d.programs = b.programs - a.programs;
      d.vaos = b.vaos - a.vaos;
      d.buffers = b.buffers - a.buffers;
      d.textures = b.textures - a.textures;
      d.fbos = b.fbos - a.fbos;
      d.allocations = b.allocations - a.allocations;
      d.uploadBytes = b.uploadBytes - a.uploadBytes;
      d.allocatedBytes = b.allocatedBytes - a.allocatedBytes;
      for (std::size_t i = 0; i < d.groups.size(); i++) d.groups[i] = b.groups[i] - a.groups[i];
      return d;
    };
    depthStats = deltaStats(beforeDepthStats, afterDepthStats);
    colorStats = deltaStats(afterDepthStats, afterColorStats);
    auto delta = [](const rec::Counters& a, const rec::Counters& b) {
      rec::Counters d;
      d.draws = b.draws - a.draws; d.drawVerts = b.drawVerts - a.drawVerts;
      d.instancedDraws = b.instancedDraws - a.instancedDraws;
      d.instancedVerts = b.instancedVerts - a.instancedVerts;
      d.instancedCount = b.instancedCount - a.instancedCount;
      d.elemDraws = b.elemDraws - a.elemDraws; d.elemInstances = b.elemInstances - a.elemInstances;
      d.bufferDataCalls = b.bufferDataCalls - a.bufferDataCalls;
      d.bufferDataBytes = b.bufferDataBytes - a.bufferDataBytes;
      d.bufferSubDataCalls = b.bufferSubDataCalls - a.bufferSubDataCalls;
      d.bufferSubDataBytes = b.bufferSubDataBytes - a.bufferSubDataBytes;
      d.streamSubDataCalls = b.streamSubDataCalls - a.streamSubDataCalls;
      d.streamSubDataBytes = b.streamSubDataBytes - a.streamSubDataBytes;
      d.useProgram = b.useProgram - a.useProgram; d.bindVao = b.bindVao - a.bindVao;
      d.bindBuffer = b.bindBuffer - a.bindBuffer; d.bindTexture = b.bindTexture - a.bindTexture;
      d.bindFramebuffer = b.bindFramebuffer - a.bindFramebuffer;
      d.uniform1f = b.uniform1f - a.uniform1f; d.uniform1i = b.uniform1i - a.uniform1i;
      d.uniform2f = b.uniform2f - a.uniform2f; d.uniform3f = b.uniform3f - a.uniform3f;
      d.uniform4f = b.uniform4f - a.uniform4f; d.uniformMatrix = b.uniformMatrix - a.uniformMatrix;
      d.attribPointer = b.attribPointer - a.attribPointer;
      d.enableAttrib = b.enableAttrib - a.enableAttrib; d.attribDivisor = b.attribDivisor - a.attribDivisor;
      d.activeTexture = b.activeTexture - a.activeTexture; d.blendFunc = b.blendFunc - a.blendFunc;
      d.depthMask = b.depthMask - a.depthMask; d.enableCalls = b.enableCalls - a.enableCalls;
      d.disableCalls = b.disableCalls - a.disableCalls; d.legacyDraws = b.legacyDraws - a.legacyDraws;
      d.uploadHash = b.uploadHash;
      return d;
    };
    frameTotals = delta(frameMark, afterColor);
    return {delta(beforeDepth, afterDepth), delta(afterDepth, afterColor)};
  }
};
static_assert(sizeof(FrameDrive) > 256 * 1024,
              "FrameDrive is too large for two stack instances; heap-allocate every instance");
void printPass(const char* scenario, const char* pass, const rec::Counters& c, const GlStats& s) {
  std::cout << "MATHADV " << scenario << " " << pass
            << "_draws=" << c.draws + c.instancedDraws + c.elemDraws
            << " color_draws=" << c.draws << " instanced_draws=" << c.instancedDraws
            << " box_draws=" << c.elemDraws << " box_instances=" << c.elemInstances
            << " draw_verts=" << c.drawVerts << " programs=" << c.useProgram
            << " vaos=" << c.bindVao << " buffers=" << c.bindBuffer << " textures=" << c.bindTexture
            << " uniforms=" << (c.uniform1f + c.uniform1i + c.uniform2f + c.uniform3f + c.uniform4f + c.uniformMatrix)
            << " attrib_pointers=" << c.attribPointer
            << " buffer_data_calls=" << c.bufferDataCalls << " buffer_data_bytes=" << c.bufferDataBytes
            << " buffer_subdata_calls=" << c.bufferSubDataCalls << " buffer_subdata_bytes=" << c.bufferSubDataBytes
            << " stream_subdata_calls=" << c.streamSubDataCalls << " stream_subdata_bytes=" << c.streamSubDataBytes
            << " glstats_draws=" << s.draws << " glstats_uploads=" << s.uploads
            << " glstats_upload_bytes=" << s.uploadBytes << "\n";
}

// Mirrors native.cpp buildAreaSceneModel (same builders, same mapping):
// the function lives in native.cpp, which never host-compiles, so the
// fixture repeats its 10-line switch. Keep in sync with native.cpp:240.
Model areaSceneModel(AreaId area, float wet, bool highDetail) {
  switch (area) {
    case AreaId::Canal: return buildCanalSceneModel();
    case AreaId::KelleySquare: return buildKelleySceneModel();
    case AreaId::WorcesterCommon: return buildCommonSceneModel();
    case AreaId::PortlandStreet: return buildPortlandSceneModel();
    case AreaId::SouthbridgeStreet: return buildSouthbridgeScene();
    case AreaId::NorwichStreet: return buildNorwichSceneModel(true);
    case AreaId::QuinsigamondLake: return buildLakeSceneModel(wet);
    case AreaId::TechnocopiaLobby: return buildTechnocopiaLobbyModel();
    case AreaId::TechnocopiaResearch: return buildTechnocopiaFloor6Model(highDetail);
    case AreaId::Market: return Model{};
    case AreaId::Count: return Model{};
  }
  return Model{};
}
const char* areaName(AreaId area) {
  return kAreas[static_cast<std::size_t>(area)].name;
}
Model marketHallModel() {
  std::array<float, kMarketHallTiles.size()> tileWet{};
  return mergeModels(buildMarketHallModel(0.f, tileWet),
                     mergeModels(buildMarketSceneModel(), buildMarketPolishModel()));
}
Player fixturePlayer(int slot) {
  Player p{};
  p.present = true;
  p.connected = true;
  p.x = -5.5f + static_cast<float>(slot);
  p.z = (slot % 2 == 0) ? -1.5f : 1.5f;
  p.facingX = 0.f;
  p.facingZ = 1.f;
  p.vx = (slot % 3 == 0) ? 0.5f : 0.f;
  p.health = 100 - slot * 3;
  p.poisonDoses = slot % 2;
  p.charging = (slot % 4 == 0);
  p.chargeTime = 0.25f * static_cast<float>(slot);
  p.dodgeTime = (slot == 5) ? 0.2f : 0.f;
  p.dodgeX = (slot == 5) ? 1.f : 0.f;
  p.inventory = 6;
  return p;
}
// The drawPlayer cache mirror: same key derivation, same actorBase
// build, same revision discipline as native.cpp drawPlayer.
struct PlayerCacheMirror {
  struct Entry {
    bool valid{};
    ActorKey key{};
    Model model;
    unsigned long long revision{};
  };
  std::array<Entry, 12> entries{};
  void draw(FrameDrive& drive, int slot, const Player& p, int ticks, bool showHealth) {
    auto& e = entries[static_cast<std::size_t>(slot)];
    const int breath = breathStepFor(p, ticks, usesAnimeFigure(slot), false);
    const ActorKey key = actorKey(p, showHealth, false, breath);
    if (!e.valid || e.key != key) {
      e.model = buildPlayerModel(slot, actorBase(p), 0, showHealth, false, breath);
      e.key = key;
      e.valid = true;
      ++e.revision;
    }
    drive.gpu.cached(e.model, actorCacheIndex(static_cast<unsigned>(slot)), e.revision, p.x, p.z,
                     actorBob(p, ticks), p.facingX, p.facingZ, p.health > 0);
  }
};
void addFixtureBoxes(FrameDrive& drive, int count) {
  for (int i = 0; i < count; i++) {
    const float x = -6.f + static_cast<float>(i % 13) * 1.f;
    const float z = -3.5f + static_cast<float>((i / 13) % 8) * 1.f;
    drive.boxes.add(BoxInstance{x, 0.5f, z, 0.4f, 0.4f, 0.4f, 0.6f, 0.5f, 0.4f});
  }
}

// ---- cache mirrors: the model-side rebuild discipline of native.cpp ----
// (drawCachedAreaScene / drawCachedNeighborScene / drawCachedCounter keep
// the model + revision in function statics; the fixture keeps them here.)
struct SlotMirror {
  Model model;
  bool valid{};
  unsigned long long revision{};
  unsigned long long key{};
};
struct MeasuredFrame {
  rec::Counters depth{};
  rec::Counters color{};
  GlStats depthStats{};
  GlStats colorStats{};
  unsigned long long buildPrimitives{};
  unsigned long long buildVerts{};
  unsigned long long posedVerts{};
  unsigned long long posedUploadBytes{};
  unsigned long long cacheHits{};
  unsigned long long cacheMisses{};
  unsigned long long cacheBuilds{};
  unsigned long long cacheEvictions{};
  unsigned long long frameMeshBuilds{};
  rec::Counters frame{};
  std::size_t commands{};
  GLintptr peakCursor{};
  unsigned wraps{};
  unsigned orphans{};
  std::uint64_t uploadHash{};
};
NpcMeshCacheStats statsBaseline{};
void captureBuildStats(MeasuredFrame& m) {
  m.buildPrimitives = meshBuildCounters.primitives;
  m.buildVerts = meshBuildCounters.vertices;
  const auto& s = npcMeshCacheStats();
  m.posedVerts = s.frameVerticesPosed;
  m.posedUploadBytes = s.frameUploadBytes;
  // Lifetime fields are baselined: only this frame's deltas are reported.
  m.cacheHits = s.hits - statsBaseline.hits;
  m.cacheMisses = s.misses - statsBaseline.misses;
  m.cacheBuilds = s.builds - statsBaseline.builds;
  m.cacheEvictions = s.evictions - statsBaseline.evictions;
  m.frameMeshBuilds = s.frameMeshBuilds;
}
// Cold reset: drop the NPC cache (a first-frame measurement).
// Warm reset: reset per-frame counters only, keeping cache contents
// (a steady-state measurement). Confusing the two silently turns a
// steady frame into a cold frame.
void resetCold() {
  meshBuildCountersReset();
  npcMeshCacheInvalidate();
  rec::clear();
  statsBaseline = npcMeshCacheStats();
}
void resetWarm() {
  meshBuildCountersReset();
  npcMeshCacheBeginFrame();
  rec::clear();
  statsBaseline = npcMeshCacheStats();
}

// Scenario A: minimal scene. A0 is the empty-stream floor (zero
// commands); A1 is the dry Market hall only, first frame (one-time
// hall upload) and steady frame (zero upload).
MeasuredFrame scenarioA(FrameDrive& drive) {
  std::cout << "=== Scenario A: minimal scene (dry Market hall, 0 players) ===\n";
  const Model hall = marketHallModel();
  printCount("A", "hall_verts", modelVerts(hall));
  printCount("A", "hall_parts", hall.parts.size());
  // A0: empty frame.
  drive.beginFrame();
  const auto empty = drive.finishFrame();
  require(drive.stream.commandCount == 0, "A0: empty frame queues no commands");
  require(empty.first.draws == 0 && empty.second.draws == 0, "A0: empty frame draws nothing");
  printCount("A", "empty_frame_draws", 0);
  // A1 cold: the hall uploads once.
  resetCold();
  drive.beginFrame();
  drive.gpu.hall(hall);
  const auto cold = drive.finishFrame();
  const unsigned long long coldUpload = drive.frameTotals.bufferDataBytes + drive.frameTotals.bufferSubDataBytes;
  printCount("A", "cold_frame_upload_bytes", coldUpload);
  require(coldUpload == modelVerts(hall) * sizeof(g5::CompactLitVertex), "A1: cold hall upload is verts*32 compact vertices");
  // A1 steady: the hall draws from its VAO, zero upload.
  resetWarm();
  drive.beginFrame();
  const GlStats before = glStats;
  (void)before;
  drive.gpu.hall(hall);
  MeasuredFrame m;
  m.commands = drive.stream.commandCount;
  m.peakCursor = drive.stream.cursor;
  const auto passes = drive.finishFrame();
  m.depth = passes.first;
  m.color = passes.second;
  m.depthStats = drive.depthStats;
  m.colorStats = drive.colorStats;
  m.frame = drive.frameTotals;
  m.wraps = drive.stream.wraps;
  m.orphans = drive.stream.orphans;
  m.uploadHash = rec::total.uploadHash;
  captureBuildStats(m);
  require(m.frame.bufferDataBytes == 0 && m.frame.bufferSubDataBytes == 0,
          "A1: steady hall frame uploads zero bytes");
  require(m.color.draws == 1, "A1: steady hall frame draws once (color)");
  require(m.depth.draws == 1, "A1: steady hall frame draws once (depth)");
  printPass("A", "depth", m.depth, m.depthStats);
  printPass("A", "color", m.color, m.colorStats);
  return m;
}

// Scenario B: typical Market gameplay, hour 11, exploration frame.
struct ScenarioBState {
  PlayerCacheMirror players{};
  std::array<Player, 4> roster{};
  PedestrianCrowd crowd{};
  std::array<NpcId, 5> npcIds{};
  int npcCount{};
  ScenarioBState() {
    for (int i = 0; i < 4; i++) roster[static_cast<std::size_t>(i)] = fixturePlayer(i);
    crowd = makePedestrianCrowd(AreaId::Market, 1);
    std::array<NpcId, kNpcCount> ids{};
    npcCount = benchmarkRosterIds(AreaId::Market, kBenchmarkHour, ids);
    for (int i = 0; i < npcCount; i++) npcIds[static_cast<std::size_t>(i)] = ids[static_cast<std::size_t>(i)];
  }
};
void drawScenarioBFrame(FrameDrive& drive, ScenarioBState& st, const Model& hall, int& visibleNpcs) {
  addFixtureBoxes(drive, 40);
  drive.boxes.flush();
  drive.gpu.hall(hall);
  for (int i = 0; i < 4; i++) {
    const auto& p = st.roster[static_cast<std::size_t>(i)];
    drive.gpu.shadow(p.x, p.z, 0.48f, 0.32f);
    st.players.draw(drive, i, p, kTicks, false);
  }
  visibleNpcs = 0;
  const CameraFrame frame = gameplayCameraFrame();
  for (int i = 0; i < st.npcCount; i++) {
    const NpcId id = st.npcIds[static_cast<std::size_t>(i)];
    const auto& def = npcDef(id);
    const NpcLook look = npcLook(id);
    if (!npcVisible(def.x, def.z, look.height, frame, kAspect, false)) continue;
    ++visibleNpcs;
    drive.gpu.model(cachedNpcModel(def.x, def.z, look, kTicks));
  }
  drive.gpu.model(cachedPedestrianCrowdModel(st.crowd, kTicks));
  drive.gpu.scatter(kEggScatterProgress);
}
MeasuredFrame scenarioB(FrameDrive& drive) {
  std::cout << "=== Scenario B: typical Market gameplay (4 players, 5 roster NPCs, 4 pedestrians) ===\n";
  const Model hall = marketHallModel();
  ScenarioBState st;
  require(st.npcCount == 5, "B: hour 11 has 5 Market roster NPCs");
  require(st.crowd.count == 4, "B: normal Market crowd is 4 pedestrians");
  int visible = 0;
  // Cold frame: player slots + hall upload; NPC cache misses build.
  resetCold();
  drive.beginFrame();
  drawScenarioBFrame(drive, st, hall, visible);
  const auto cold = drive.finishFrame();
  const unsigned long long coldUpload = drive.frameTotals.bufferDataBytes + drive.frameTotals.bufferSubDataBytes;
  printCount("B", "cold_frame_upload_bytes", coldUpload);
  require(visible == 5, "B: all 5 roster NPCs visible at zoom 1");
  // Steady frame.
  resetWarm();
  drive.beginFrame();
  drawScenarioBFrame(drive, st, hall, visible);
  MeasuredFrame m;
  m.commands = drive.stream.commandCount;
  m.peakCursor = drive.stream.cursor;
  const auto passes = drive.finishFrame();
  m.depth = passes.first;
  m.color = passes.second;
  m.depthStats = drive.depthStats;
  m.colorStats = drive.colorStats;
  m.frame = drive.frameTotals;
  m.wraps = drive.stream.wraps;
  m.orphans = drive.stream.orphans;
  m.uploadHash = rec::total.uploadHash;
  captureBuildStats(m);
  require(m.frame.bufferDataBytes == 0, "B: steady frame has no static-buffer uploads");
  require(m.color.streamSubDataCalls + m.depth.streamSubDataCalls == 1,
          "B: Finding 2 holds, one stream upload shared by both passes");
  require(m.frameMeshBuilds == 0, "B: steady frame builds zero NPC meshes");
  require(m.posedVerts > 0, "B: steady frame still poses NPC vertices every frame");
  printCount("B", "steady_frame_upload_bytes",
             m.frame.bufferDataBytes + m.frame.bufferSubDataBytes);
  printCount("B", "steady_frame_posed_verts", m.posedVerts);
  printCount("B", "steady_frame_posed_upload_bytes", m.posedUploadBytes);
  printCount("B", "steady_frame_commands", m.commands);
  printCount("B", "steady_frame_peak_cursor_bytes", static_cast<unsigned long long>(m.peakCursor));
  printPass("B", "depth", m.depth, m.depthStats);
  printPass("B", "color", m.color, m.colorStats);
  return m;
}

// Scenario C: 12 active player models.
MeasuredFrame scenarioC(FrameDrive& drive) {
  std::cout << "=== Scenario C: 12 active player models ===\n";
  const Model hall = marketHallModel();
  PlayerCacheMirror mirror;
  std::array<Player, 12> players{};
  for (int i = 0; i < 12; i++) players[static_cast<std::size_t>(i)] = fixturePlayer(i);
  auto drawFrame = [&]() {
    drive.gpu.hall(hall);
    for (int i = 0; i < 12; i++) {
      const auto& p = players[static_cast<std::size_t>(i)];
      drive.gpu.shadow(p.x, p.z, 0.48f, 0.32f);
      mirror.draw(drive, i, p, kTicks, true);
    }
    drive.gpu.scatter(kEggScatterProgress);
  };
  // Cold frame uploads all 12 slots.
  resetCold();
  drive.beginFrame();
  drawFrame();
  const auto cold = drive.finishFrame();
  printCount("C", "cold_frame_upload_bytes",
             drive.frameTotals.bufferDataBytes + drive.frameTotals.bufferSubDataBytes);
  // Steady frame: zero player re-uploads.
  resetWarm();
  drive.beginFrame();
  drawFrame();
  MeasuredFrame m;
  m.commands = drive.stream.commandCount;
  m.peakCursor = drive.stream.cursor;
  const auto passes = drive.finishFrame();
  m.depth = passes.first;
  m.color = passes.second;
  m.depthStats = drive.depthStats;
  m.colorStats = drive.colorStats;
  m.frame = drive.frameTotals;
  m.wraps = drive.stream.wraps;
  m.orphans = drive.stream.orphans;
  m.uploadHash = rec::total.uploadHash;
  captureBuildStats(m);
  require(m.frame.bufferDataBytes == 0, "C: steady 12-player frame has no static uploads");
  printCount("C", "steady_frame_upload_bytes",
             m.frame.bufferDataBytes + m.frame.bufferSubDataBytes);
  printCount("C", "steady_frame_commands", m.commands);
  printPass("C", "depth", m.depth, m.depthStats);
  printPass("C", "color", m.color, m.colorStats);
  // Mode<2 counterfactual: all 12 players rebuilt every frame.
  std::uint64_t digest = 0;
  const double rebuildMs = benchPerIter(
      [&](int) {
        std::uint64_t d = 0;
        for (int i = 0; i < 12; i++) {
          const Model mod = buildPlayerModel(i, players[static_cast<std::size_t>(i)], kTicks, true);
          d ^= modelDigest(mod);
        }
        return d;
      },
      50, digest);
  printMs("C", "rebuild_all_12_players_per_frame", rebuildMs);
  // Mode 2 key-change cost: one player takes damage, one slot rebuilds.
  Player hurt = players[0];
  hurt.health -= 10;
  const double oneRebuildMs = benchPerIter(
      [&](int) {
        const Model mod = buildPlayerModel(0, actorBase(hurt), 0, true, false, 0);
        return modelDigest(mod);
      },
      200, digest);
  printMs("C", "rebuild_one_player_slot", oneRebuildMs);
  // Breathing-step quantization: distinct steps over 60 ticks.
  {
    Player idle = fixturePlayer(1);
    idle.vx = 0.f;
    idle.vz = 0.f;
    idle.charging = false;
    int distinct = 0;
    int prev = -1;
    for (int t = 0; t < 60; t++) {
      const int s = breathStepFor(idle, t, true, false);
      if (s != prev) {
        ++distinct;
        prev = s;
      }
    }
    printCount("C", "breath_steps_distinct_in_60_ticks", static_cast<unsigned long long>(distinct));
    require(distinct >= 2 && distinct <= 5, "C: breathing quantizes to a few steps per second");
  }
  return m;
}

// Scenario D: Susano, one steady frame per stage, plus the Golden table.
void bossTableRow(const char* name, const Model& m, double buildMs) {
  std::cout << "MATHADV D boss_build name=" << name << " parts=" << m.parts.size()
            << " verts=" << modelVerts(m) << " build_ms=" << buildMs << "\n";
}
template <typename Boss, typename Builder>
void bossRow(const char* name, Builder build) {
  Boss b{};
  const Model probe = build(b);
  require(!probe.parts.empty(), "D: boss model is non-empty");
  std::uint64_t digest = 0;
  const double ms = benchPerIter([&](int) { return modelDigest(build(b)); }, 100, digest);
  bossTableRow(name, probe, ms);
}
void goldenTable() {
  Arena a = makeOpeningFight();
  for (int phase = 1; phase <= 3; phase++) {
    a.boss.phase = phase;
    const Model probe = buildChickenModel(a.boss, 600, kTicks, 0.f, true, 600);
    std::uint64_t digest = 0;
    const double ms = benchPerIter(
        [&](int) { return modelDigest(buildChickenModel(a.boss, 600, kTicks, 0.f, true, 600)); },
        100, digest);
    std::cout << "MATHADV D golden_build phase=" << phase << " parts=" << probe.parts.size()
              << " verts=" << modelVerts(probe) << " build_ms=" << ms << "\n";
  }
}
void allBossBuildTable() {
  std::cout << "--- Boss builder table: every boss rebuilt every frame on the live path ---\n";
  goldenTable();
  bossRow<KettleWarden>("kettle_warden", [](const KettleWarden& b) { return buildKettleWardenModel(b, kTicks); });
  bossRow<CensusHen>("census_hen", [](const CensusHen& b) { return buildCensusHenModel(b, kTicks); });
  bossRow<Glassbeak>("glassbeak", [](const Glassbeak& b) { return buildGlassbeakModel(b, kTicks); });
  bossRow<RailConductor>("rail_conductor", [](const RailConductor& b) { return buildRailConductorModel(b, kTicks); });
  bossRow<BrineMatriarch>("brine_matriarch", [](const BrineMatriarch& b) { return buildBrineMatriarchModel(b, kTicks); });
  bossRow<ChalkComb>("chalk_comb", [](const ChalkComb& b) { return buildChalkCombModel(b, kTicks); });
  bossRow<LatticeBantam>("lattice_bantam", [](const LatticeBantam& b) { return buildLatticeBantamModel(b, kTicks); });
  bossRow<BlizzardBroody>("blizzard_broody", [](const BlizzardBroody& b) { return buildBlizzardBroodyModel(b, kTicks); });
  bossRow<OrchardHen>("orchard_hen", [](const OrchardHen& b) { return buildOrchardHenModel(b, kTicks); });
  bossRow<ChimneyRooster>("chimney_rooster", [](const ChimneyRooster& b) { return buildChimneyRoosterModel(b, kTicks); });
  bossRow<Bellringer>("bellringer", [](const Bellringer& b) { return regionalModelsC::buildBellringerModel(b, kTicks); });
  bossRow<ArchivistChick>("archivist_chick", [](const ArchivistChick& b) { return regionalModelsC::buildArchivistChickModel(b, kTicks); });
  bossRow<BrothBroker>("broth_broker", [](const BrothBroker& b) { return regionalModelsC::buildBrothBrokerModel(b, kTicks); });
  bossRow<LanternFowl>("lantern_fowl", [](const LanternFowl& b) { return regionalModelsC::buildLanternFowlModel(b, kTicks); });
  bossRow<ChashuEmperor>("chashu_emperor", [](const ChashuEmperor& b) { return regionalModelsC::buildChashuEmperorModel(b, kTicks); });
  bossRow<TonkotsuTitan>("tonkotsu_titan", [](const TonkotsuTitan& b) { return regionalModelsC::buildTonkotsuTitanModel(b, kTicks); });
  bossRow<TruffleTyrant>("truffle_tyrant", [](const TruffleTyrant& b) { return regionalModelsC::buildTruffleTyrantModel(b, kTicks); });
  for (int stage = 1; stage <= 5; stage++) {
    SusanoChicken s;
    s.stage = stage;
    s.enraged = (stage == 5);
    const Model probe = buildSusanoModel(s, kTicks);
    require(probe.parts.size() == kSusanoModelParts, "D: Susano part layout is fixed at 20");
    std::uint64_t digest = 0;
    const double ms = benchPerIter([&](int) { return modelDigest(buildSusanoModel(s, kTicks)); }, 100, digest);
    std::cout << "MATHADV D susano_build stage=" << stage << " parts=" << probe.parts.size()
              << " verts=" << modelVerts(probe) << " build_ms=" << ms << "\n";
  }
}
MeasuredFrame scenarioD(FrameDrive& drive) {
  std::cout << "=== Scenario D: five-stage Susano Chicken encounter ===\n";
  allBossBuildTable();
  // Fight projection: the market half-height, as native.cpp sets it
  // for non-exploration frames.
  drive.gpu.halfHeight = marketViewHalfHeight(kAspect);
  drive.boxes.half = marketViewHalfHeight(kAspect);
  PlayerCacheMirror mirror;
  std::array<Player, 4> players{};
  for (int i = 0; i < 4; i++) players[static_cast<std::size_t>(i)] = fixturePlayer(i);
  MeasuredFrame last;
  for (int stage = 1; stage <= 5; stage++) {
    SusanoChicken susano;
    susano.stage = stage;
    susano.enraged = (stage == 5);
    susano.x = 0.f;
    susano.z = -2.f;
    susano.directionZ = 1.f;
    auto drawFrame = [&]() {
      addFixtureBoxes(drive, 64);  // two 32-box state rings
      drive.boxes.flush();
      for (int i = 0; i < 4; i++) {
        const auto& p = players[static_cast<std::size_t>(i)];
        drive.gpu.shadow(p.x, p.z, 0.48f, 0.32f);
        mirror.draw(drive, i, p, kTicks, true);
      }
      drive.gpu.shadow(susano.x, susano.z, 1.2f, 1.0f);
      drive.gpu.model(buildSusanoModel(susano, kTicks));
    };
    resetWarm();
    drive.beginFrame();
    drawFrame();
    const auto cold = drive.finishFrame();
    (void)cold;
    // Steady frame: players cached, Susano rebuilt (production behavior).
    resetWarm();
    drive.beginFrame();
    drawFrame();
    MeasuredFrame m;
    m.commands = drive.stream.commandCount;
    m.peakCursor = drive.stream.cursor;
    const auto passes = drive.finishFrame();
    m.depth = passes.first;
    m.color = passes.second;
    m.depthStats = drive.depthStats;
    m.colorStats = drive.colorStats;
    m.frame = drive.frameTotals;
    m.wraps = drive.stream.wraps;
    m.orphans = drive.stream.orphans;
    m.uploadHash = rec::total.uploadHash;
    captureBuildStats(m);
    require(m.buildVerts > 0, "D: steady Susano frame builds boss geometry every frame");
    std::cout << "MATHADV D stage=" << stage << " steady_upload_bytes="
              << (m.frame.bufferDataBytes + m.frame.bufferSubDataBytes)
              << " build_verts=" << m.buildVerts << " commands=" << m.commands << "\n";
    printPass("D", "depth", m.depth, m.depthStats);
    printPass("D", "color", m.color, m.colorStats);
    last = m;
  }
  return last;
}

// Scenario E: 25 visible NPCs, the npc_benchmark.h crowd, live cached path.
MeasuredFrame scenarioE(FrameDrive& drive) {
  std::cout << "=== Scenario E: 25 visible NPCs (20 ambient + 5 roster, live cached path) ===\n";
  const BenchmarkCrowd crowd = makeBenchmarkCrowd(AreaId::Market, 1);
  require(validateBenchmarkPlacement(crowd), "E: benchmark placement is valid");
  require(benchmarkLaneClear(crowd), "E: benchmark traversal lanes are clear");
  require(crowd.count == kBenchmarkTotalNpcs, "E: benchmark crowd holds 25 NPCs");
  require(crowd.ambient.count == kBenchmarkAmbientCount, "E: benchmark crowd holds 20 ambient");
  const Model hall = marketHallModel();
  auto drawFrame = [&]() {
    drive.gpu.hall(hall);
    const CameraFrame frame = gameplayCameraFrame();
    for (int i = kBenchmarkAmbientCount; i < crowd.count; i++) {
      const auto& e = crowd.npcs[static_cast<std::size_t>(i)];
      const NpcLook look = npcLook(e.rosterId);
      if (!npcVisible(e.x, e.z, look.height, frame, kAspect, false)) continue;
      drive.gpu.model(cachedNpcModel(e.x, e.z, look, kTicks));
    }
    drive.gpu.model(cachedPedestrianCrowdModel(crowd.ambient, kTicks));
  };
  // Cold frame: 25 cache misses build 25 local models.
  resetCold();
  drive.beginFrame();
  drawFrame();
  const auto cold = drive.finishFrame();
  const auto& coldStats = npcMeshCacheStats();
  printCount("E", "cold_frame_cache_misses", coldStats.misses - statsBaseline.misses);
  printCount("E", "cold_frame_cache_builds", coldStats.builds - statsBaseline.builds);
  printCount("E", "cold_frame_upload_bytes",
             drive.frameTotals.bufferDataBytes + drive.frameTotals.bufferSubDataBytes);
  require(coldStats.misses - statsBaseline.misses == 25, "E: cold frame misses once per distinct look");
  // Steady frame: zero mesh builds, pose + upload remain. The cache
  // is already warm from the cold frame; reset only the counters.
  resetWarm();
  drive.beginFrame();
  drawFrame();
  MeasuredFrame m;
  m.commands = drive.stream.commandCount;
  m.peakCursor = drive.stream.cursor;
  const auto passes = drive.finishFrame();
  m.depth = passes.first;
  m.color = passes.second;
  m.depthStats = drive.depthStats;
  m.colorStats = drive.colorStats;
  m.frame = drive.frameTotals;
  m.wraps = drive.stream.wraps;
  m.orphans = drive.stream.orphans;
  m.uploadHash = rec::total.uploadHash;
  captureBuildStats(m);
  require(m.frameMeshBuilds == 0, "E: steady frame builds zero meshes");
  require(m.posedVerts > 0, "E: steady frame poses every NPC vertex every frame");
  printCount("E", "steady_frame_upload_bytes",
             m.frame.bufferDataBytes + m.frame.bufferSubDataBytes);
  printCount("E", "steady_frame_posed_verts", m.posedVerts);
  printCount("E", "steady_frame_commands", m.commands);
  printPass("E", "depth", m.depth, m.depthStats);
  printPass("E", "color", m.color, m.colorStats);
  // Naive counterfactual (Stream 5 configuration B): every model
  // rebuilt from scratch every frame, no cache, no pose reuse.
  {
    meshBuildCountersReset();
    std::uint64_t d = 0;
    const Model naiveAmbient = buildBenchmarkAmbientModel(crowd, kTicks);
    d ^= modelDigest(naiveAmbient);
    for (int i = kBenchmarkAmbientCount; i < crowd.count; i++) {
      const auto& e = crowd.npcs[static_cast<std::size_t>(i)];
      d ^= modelDigest(buildNpcModel(e.x, e.z, npcLook(e.rosterId), kTicks));
    }
    sink += d;
    printCount("E", "naive_frame_primitives_built", meshBuildCounters.primitives);
    printCount("E", "naive_frame_verts_built", meshBuildCounters.vertices);
    std::uint64_t digest = 0;
    const double naiveMs = benchPerIter(
        [&](int) {
          std::uint64_t dd = modelDigest(buildBenchmarkAmbientModel(crowd, kTicks));
          for (int i = kBenchmarkAmbientCount; i < crowd.count; i++) {
            const auto& e = crowd.npcs[static_cast<std::size_t>(i)];
            dd ^= modelDigest(buildNpcModel(e.x, e.z, npcLook(e.rosterId), kTicks));
          }
          return dd;
        },
        20, digest);
    printMs("E", "naive_rebuild_all_25_per_frame", naiveMs);
    const double cachedMs = benchPerIter(
        [&](int) {
          std::uint64_t dd = modelDigest(cachedPedestrianCrowdModel(crowd.ambient, kTicks));
          for (int i = kBenchmarkAmbientCount; i < crowd.count; i++) {
            const auto& e = crowd.npcs[static_cast<std::size_t>(i)];
            dd ^= modelDigest(cachedNpcModel(e.x, e.z, npcLook(e.rosterId), kTicks));
          }
          return dd;
        },
        20, digest);
    printMs("E", "cached_pose_all_25_per_frame", cachedMs);
  }
  return m;
}
// Capacity probe: the whole cast (54 NPC/walk-up looks + 24 pedestrian
// looks) through the 64-entry cache, then re-request the evicted head.
void capacityProbe() {
  std::cout << "--- NPC mesh cache capacity probe: 78 distinct looks vs 64 entries ---\n";
  npcMeshCacheInvalidate();
  std::vector<NpcLook> npcLooks;
  for (int i = 0; i < kNpcCount; i++) npcLooks.push_back(npcLook(static_cast<NpcId>(i)));
  for (int i = 0; i < 4; i++) npcLooks.push_back(southbridgeNpcLook(static_cast<SouthbridgeNpcId>(i)));
  npcLooks.push_back(marketRegularLook());
  npcLooks.push_back(marketCookLook());
  npcLooks.push_back(couplePartnerLook());
  for (int i = 0; i < kWalkupSpeakerCount; i++) npcLooks.push_back(walkupLook(i));
  require(npcLooks.size() == 54, "capacity: 54 NPC/walk-up looks presented");
  const auto before = npcMeshCacheStats();
  for (const auto& look : npcLooks) (void)npcMeshCacheEntryNpc(look);
  for (const auto& look : kPedestrianLooks) (void)npcMeshCacheEntryPedestrian(look);
  const auto& s = npcMeshCacheStats();
  printCount("E", "capacity_presented_looks", 78);
  printCount("E", "capacity_cache_entries", npcMeshCacheSize());
  printCount("E", "capacity_misses", s.misses - before.misses);
  printCount("E", "capacity_evictions", s.evictions - before.evictions);
  printCount("E", "capacity_cached_vertex_bytes", npcMeshCacheVertexBytes());
  require(npcMeshCacheSize() == 64, "capacity: the cache fills to its 64-entry cap");
  require(s.evictions - before.evictions == 14, "capacity: presenting 78 looks into 64 entries evicts 14");
  const unsigned long long missesBefore = s.misses;
  for (int i = 0; i < 10; i++) (void)npcMeshCacheEntryNpc(npcLooks[static_cast<std::size_t>(i)]);
  const unsigned long long remiss = npcMeshCacheStats().misses - missesBefore;
  printCount("E", "capacity_remiss_first_10_looks", remiss);
  require(remiss > 0, "capacity: evicted looks miss again on re-request");
}

// Scenario F: dense environment + weather.
void areaTable() {
  std::cout << "--- Area scene table: build cost per district (low detail + vista) ---\n";
  for (int a = 0; a < static_cast<int>(AreaId::Count); a++) {
    const AreaId area = static_cast<AreaId>(a);
    if (area == AreaId::Market) continue;
    const Model scene = areaSceneModel(area, 0.f, false);
    const Model vista = buildAreaVistaModel(area);
    std::uint64_t digest = 0;
    const double ms = benchPerIter([&](int) { return modelDigest(areaSceneModel(area, 0.f, false)); },
                                   50, digest);
    std::cout << "MATHADV F area_scene name=" << areaName(area) << " parts=" << scene.parts.size()
              << " verts=" << modelVerts(scene) << " vista_verts=" << modelVerts(vista)
              << " build_ms=" << ms << "\n";
  }
  const Model high = areaSceneModel(AreaId::TechnocopiaResearch, 0.f, true);
  const Model low = areaSceneModel(AreaId::TechnocopiaResearch, 0.f, false);
  std::cout << "MATHADV F technocopia_floor6 high_verts=" << modelVerts(high)
            << " low_verts=" << modelVerts(low) << "\n";
  const std::array<float, kMarketHallTiles.size()> tileWet{};
  const Model wetHall = mergeModels(buildMarketHallModel(1.f, tileWet),
                                    mergeModels(buildMarketSceneModel(), buildMarketPolishModel()));
  std::cout << "MATHADV F wet_hall_verts=" << modelVerts(wetHall) << "\n";
  Restaurant restaurant;
  const Model counter = mergeModels(
      mergeModels(buildCounterModel(restaurant, 15), buildMarketCounterPropsModel()),
      buildMarketInteriorModel());
  std::cout << "MATHADV F counter_default_verts=" << modelVerts(counter)
            << " counter_default_parts=" << counter.parts.size() << "\n";
}
MeasuredFrame scenarioF(FrameDrive& drive) {
  std::cout << "=== Scenario F: dense environment + weather (full rain) ===\n";
  areaTable();
  // Current area: the heaviest connected district (max scene + vista
  // verts among areas with at least one gate neighbour).
  AreaId current = AreaId::Canal;
  std::size_t bestVerts = 0;
  for (int a = 0; a < static_cast<int>(AreaId::Count); a++) {
    const AreaId area = static_cast<AreaId>(a);
    if (area == AreaId::Market) continue;
    const auto& def = kAreas[static_cast<std::size_t>(area)];
    if (def.east == AreaId::Count && def.west == AreaId::Count && def.north == AreaId::Count &&
        def.south == AreaId::Count)
      continue;
    const std::size_t v = modelVerts(areaSceneModel(area, 1.f, false)) + modelVerts(buildAreaVistaModel(area));
    if (v > bestVerts) {
      bestVerts = v;
      current = area;
    }
  }
  std::cout << "MATHADV F current_area=" << areaName(current) << "\n";
  const auto& def = kAreas[static_cast<std::size_t>(current)];
  std::vector<std::pair<AreaId, std::pair<float, float>>> neighbours;
  if (def.east != AreaId::Count) neighbours.push_back({def.east, {13.f, 0.f}});
  if (def.west != AreaId::Count) neighbours.push_back({def.west, {-13.f, 0.f}});
  if (def.north != AreaId::Count) neighbours.push_back({def.north, {0.f, -7.6f}});
  if (def.south != AreaId::Count) neighbours.push_back({def.south, {0.f, 7.6f}});
  require(!neighbours.empty(), "F: the current area has neighbours");
  SlotMirror currentSlot;
  std::array<SlotMirror, 10> districtSlots{};
  PlayerCacheMirror mirror;
  std::array<Player, 4> players{};
  for (int i = 0; i < 4; i++) players[static_cast<std::size_t>(i)] = fixturePlayer(i);
  Weather weather;
  weather.phase = WeatherPhase::Rain;
  weather.phaseTicks = 0;
  weather.wetness = 1000;
  weather.particleTick = 0;
  require(weather.particleCount() == kRainMax, "F: full rain has 96 particles");
  const RainBatch batch = rainBatch(weather, kAspect);
  require(batch.count == 192, "F: full rain batch is 192 vertices");
  std::uint64_t digest = 0;
  const double rainMs = benchPerIter(
      [&](int) {
        const RainBatch b = rainBatch(weather, kAspect);
        return static_cast<std::uint64_t>(b.count * 31 + static_cast<int>(b.vertices[0] * 1000.f));
      },
      200, digest);
  printMs("F", "rain_batch_full", rainMs);
  printCount("F", "rain_batch_bytes_max", static_cast<unsigned long long>(batch.count) * 16ull);
  auto drawFrame = [&]() {
    addFixtureBoxes(drive, 40);
    drive.boxes.flush();
    const unsigned long long key =
        static_cast<unsigned long long>(current) * 1000000ull +
        (current == AreaId::QuinsigamondLake ? 1000ull : 0ull);
    if (!currentSlot.valid || currentSlot.key != key) {
      currentSlot.model = areaSceneModel(current, 1.f, true);
      currentSlot.key = key;
      currentSlot.valid = true;
      ++currentSlot.revision;
    }
    drive.gpu.cached(currentSlot.model, kKitSlotIndex, currentSlot.revision);
    for (const auto& n : neighbours) {
      auto& slot = districtSlots[static_cast<std::size_t>(n.first)];
      const unsigned long long nkey =
          static_cast<unsigned long long>(n.first) * 1000000ull +
          (n.first == AreaId::QuinsigamondLake ? 1000ull : 0ull);
      if (!slot.valid || slot.key != nkey) {
        slot.model = mergeModels(areaSceneModel(n.first, 1.f, false), buildAreaVistaModel(n.first));
        slot.key = nkey;
        slot.valid = true;
        ++slot.revision;
      }
      drive.gpu.cached(slot.model, districtCacheIndex(static_cast<unsigned>(n.first)), slot.revision,
                       n.second.first, n.second.second);
    }
    for (int i = 0; i < 4; i++) {
      const auto& p = players[static_cast<std::size_t>(i)];
      drive.gpu.shadow(p.x, p.z, 0.48f, 0.32f);
      mirror.draw(drive, i, p, kTicks, false);
    }
    const auto offset = drive.stream.upload(batch.vertices.data(),
                                            static_cast<GLsizeiptr>(batch.count * 4 * sizeof(float)));
    drive.stream.queue(legacyDraw, nullptr, offset, static_cast<GLsizei>(batch.count), 1);
  };
  resetCold();
  drive.beginFrame();
  drawFrame();
  const auto cold = drive.finishFrame();
  printCount("F", "cold_frame_upload_bytes",
             drive.frameTotals.bufferDataBytes + drive.frameTotals.bufferSubDataBytes);
  resetWarm();
  drive.beginFrame();
  drawFrame();
  MeasuredFrame m;
  m.commands = drive.stream.commandCount;
  m.peakCursor = drive.stream.cursor;
  const auto passes = drive.finishFrame();
  m.depth = passes.first;
  m.color = passes.second;
  m.depthStats = drive.depthStats;
  m.colorStats = drive.colorStats;
  m.frame = drive.frameTotals;
  m.wraps = drive.stream.wraps;
  m.orphans = drive.stream.orphans;
  m.uploadHash = rec::total.uploadHash;
  captureBuildStats(m);
  require(m.frame.bufferDataBytes == 0, "F: steady frame has no static-buffer uploads");
  printCount("F", "steady_frame_upload_bytes",
             m.frame.bufferDataBytes + m.frame.bufferSubDataBytes);
  printCount("F", "steady_frame_commands", m.commands);
  printPass("F", "depth", m.depth, m.depthStats);
  printPass("F", "color", m.color, m.colorStats);
  return m;
}

// Scenario G: worst-case combination. SYNTHETIC UNION: a Susano arena,
// the 25-NPC Market crowd, 12 players, full rain and a 250-box
// telegraph spike never co-occur in one gameplay frame. G bounds the
// pipeline; it is not a reachable frame.
MeasuredFrame scenarioG(FrameDrive& drive) {
  std::cout << "=== Scenario G: worst-case combination (synthetic union) ===\n";
  const BenchmarkCrowd crowd = makeBenchmarkCrowd(AreaId::Market, 1);
  const Model hall = marketHallModel();
  PlayerCacheMirror mirror;
  std::array<Player, 12> players{};
  for (int i = 0; i < 12; i++) players[static_cast<std::size_t>(i)] = fixturePlayer(i);
  SusanoChicken susano;
  susano.stage = 5;
  susano.enraged = true;
  susano.x = 0.f;
  susano.z = -2.f;
  susano.directionZ = 1.f;
  Weather weather;
  weather.phase = WeatherPhase::Rain;
  weather.wetness = 1000;
  const RainBatch batch = rainBatch(weather, kAspect);
  SlotMirror district;
  auto drawFrame = [&]() {
    addFixtureBoxes(drive, 250);  // documented Phoenix-phase spike (box_batch.h)
    drive.boxes.flush();
    drive.gpu.hall(hall);
    if (!district.valid) {
      district.model =
          mergeModels(areaSceneModel(AreaId::Canal, 1.f, false), buildAreaVistaModel(AreaId::Canal));
      district.valid = true;
      ++district.revision;
    }
    drive.gpu.cached(district.model, districtCacheIndex(static_cast<unsigned>(AreaId::Canal)),
                     district.revision, 13.f, 0.f);
    for (int i = 0; i < 12; i++) {
      const auto& p = players[static_cast<std::size_t>(i)];
      drive.gpu.shadow(p.x, p.z, 0.48f, 0.32f);
      mirror.draw(drive, i, p, kTicks, true);
    }
    drive.gpu.shadow(susano.x, susano.z, 1.2f, 1.0f);
    drive.gpu.model(buildSusanoModel(susano, kTicks));
    const CameraFrame frame = gameplayCameraFrame();
    for (int i = kBenchmarkAmbientCount; i < crowd.count; i++) {
      const auto& e = crowd.npcs[static_cast<std::size_t>(i)];
      const NpcLook look = npcLook(e.rosterId);
      if (!npcVisible(e.x, e.z, look.height, frame, kAspect, false)) continue;
      drive.gpu.model(cachedNpcModel(e.x, e.z, look, kTicks));
    }
    drive.gpu.model(cachedPedestrianCrowdModel(crowd.ambient, kTicks));
    const auto offset = drive.stream.upload(batch.vertices.data(),
                                            static_cast<GLsizeiptr>(batch.count * 4 * sizeof(float)));
    drive.stream.queue(legacyDraw, nullptr, offset, static_cast<GLsizei>(batch.count), 1);
    drive.gpu.scatter(kEggScatterProgress);
  };
  resetCold();
  drive.beginFrame();
  drawFrame();
  const auto cold = drive.finishFrame();
  printCount("G", "cold_frame_upload_bytes",
             drive.frameTotals.bufferDataBytes + drive.frameTotals.bufferSubDataBytes);
  resetWarm();
  drive.beginFrame();
  drawFrame();
  MeasuredFrame m;
  m.commands = drive.stream.commandCount;
  m.peakCursor = drive.stream.cursor;
  const auto passes = drive.finishFrame();
  m.depth = passes.first;
  m.color = passes.second;
  m.depthStats = drive.depthStats;
  m.colorStats = drive.colorStats;
  m.frame = drive.frameTotals;
  m.wraps = drive.stream.wraps;
  m.orphans = drive.stream.orphans;
  m.uploadHash = rec::total.uploadHash;
  captureBuildStats(m);
  require(m.wraps == 0 && m.orphans == 0, "G: the worst-case frame fits the stream without wrap/orphan");
  printCount("G", "steady_frame_upload_bytes",
             m.frame.bufferDataBytes + m.frame.bufferSubDataBytes);
  printCount("G", "steady_frame_build_verts", m.buildVerts);
  printCount("G", "steady_frame_posed_verts", m.posedVerts);
  printCount("G", "steady_frame_commands", m.commands);
  printCount("G", "steady_frame_peak_cursor_bytes", static_cast<unsigned long long>(m.peakCursor));
  printCount("G", "stream_capacity_bytes", static_cast<unsigned long long>(VertexStream::capacity));
  printPass("G", "depth", m.depth, m.depthStats);
  printPass("G", "color", m.color, m.colorStats);
  return m;
}

// M2: per-draw uniform/attrib churn, one dynamic command vs one cached
// command, color pass and depth pass separately.
void churnProbe() {
  std::cout << "--- M2: per-draw uniform and vertex-attrib churn ---\n";
  const Model player = buildPlayerModel(0, actorBase(fixturePlayer(0)), 0, true, false, 0);
  {
    auto driveStorage = std::make_unique<FrameDrive>();
    FrameDrive& drive = *driveStorage;
    resetWarm();
    drive.beginFrame();
    drive.gpu.model(player);
    require(drive.stream.commandCount == 1, "M2: one player model is one dynamic command");
    const auto passes = drive.finishFrame();
    const rec::Counters& c = passes.second;
    const rec::Counters& d = passes.first;
    std::cout << "MATHADV M2 dynamic_color uniforms="
              << (c.uniform1f + c.uniform1i + c.uniform2f + c.uniform3f + c.uniform4f + c.uniformMatrix)
              << " attrib_pointers=" << c.attribPointer << " programs=" << c.useProgram
              << " vaos=" << c.bindVao << " buffers=" << c.bindBuffer << " textures=" << c.bindTexture
              << " draws=" << c.draws << "\n";
    std::cout << "MATHADV M2 dynamic_depth uniforms="
              << (d.uniform1f + d.uniform1i + d.uniform2f + d.uniform3f + d.uniform4f + d.uniformMatrix)
              << " attrib_pointers=" << d.attribPointer << " programs=" << d.useProgram
              << " vaos=" << d.bindVao << " draws=" << d.draws << "\n";
    require(c.attribPointer == 7, "M2: a dynamic color draw re-specifies the 7 compact attrib pointers");
    require(d.attribPointer == 7, "M2: a dynamic depth draw re-specifies the 7 compact attrib pointers");
  }
  {
    auto driveStorage = std::make_unique<FrameDrive>();
    FrameDrive& drive = *driveStorage;
    resetWarm();
    drive.beginFrame();
    drive.gpu.cached(player, actorCacheIndex(0), 1, 0.f, 0.f, 0.f, 0.f, 1.f, true);
    (void)drive.finishFrame();
    resetWarm();
    drive.beginFrame();
    drive.gpu.cached(player, actorCacheIndex(0), 1, 0.f, 0.f, 0.f, 0.f, 1.f, true);
    const auto passes = drive.finishFrame();
    const rec::Counters& c = passes.second;
    const rec::Counters& d = passes.first;
    std::cout << "MATHADV M2 cached_color uniforms="
              << (c.uniform1f + c.uniform1i + c.uniform2f + c.uniform3f + c.uniform4f + c.uniformMatrix)
              << " attrib_pointers=" << c.attribPointer << " programs=" << c.useProgram
              << " vaos=" << c.bindVao << " buffers=" << c.bindBuffer << " textures=" << c.bindTexture
              << " draws=" << c.draws << " upload_bytes=" << c.bufferSubDataBytes << "\n";
    std::cout << "MATHADV M2 cached_depth uniforms="
              << (d.uniform1f + d.uniform1i + d.uniform2f + d.uniform3f + d.uniform4f + d.uniformMatrix)
              << " attrib_pointers=" << d.attribPointer << " draws=" << d.draws << "\n";
    require(c.attribPointer == 0, "M2: a cached draw specifies no attrib pointers");
    require(c.bufferSubDataBytes == 0, "M2: a steady cached draw uploads zero bytes");
  }
}

// M3: allocation inventory, computed from the shipped constants and
// the live cache contents after the scenario runs.
void allocationTable() {
  std::cout << "--- M3: native and GPU buffer allocation inventory (computed, host) ---\n";
  std::cout << "MATHADV M3 sizeof_vertex_stream=" << sizeof(VertexStream) << "\n";
  std::cout << "MATHADV M3 stream_buffers_bytes=" << (3ull * static_cast<unsigned long long>(VertexStream::capacity)) << "\n";
  std::cout << "MATHADV M3 stream_staging_bytes=" << static_cast<unsigned long long>(VertexStream::capacity) << "\n";
  std::cout << "MATHADV M3 gpu_scene_scratch_bytes=" << (8190ull * sizeof(LitVertex)) << "\n";
  std::cout << "MATHADV M3 shadow_map_bytes=" << (static_cast<unsigned long long>(kShadowMapSize) * static_cast<unsigned long long>(kShadowMapSize) * 2ull) << "\n";
  const unsigned long long atlasBase = static_cast<unsigned long long>(kAtlasSize) * static_cast<unsigned long long>(kAtlasSize) * 4ull;
  std::cout << "MATHADV M3 albedo_atlas_base_bytes=" << atlasBase << "\n";
  std::cout << "MATHADV M3 albedo_atlas_with_mipmaps_bytes=" << (atlasBase * 4ull / 3ull) << "\n";
  std::cout << "MATHADV M3 egg_mesh_bytes=" << (192ull * sizeof(LitVertex)) << "\n";
  std::cout << "MATHADV M3 egg_instance_bytes=" << (static_cast<unsigned long long>(kDecorativeEggs) * 3ull * 4ull) << "\n";
  std::cout << "MATHADV M3 box_mesh_bytes=" << (24ull * 4ull * 4ull) << "\n";
  std::cout << "MATHADV M3 box_index_bytes=36\n";
  std::cout << "MATHADV M3 box_pending_bytes=" << (512ull * sizeof(BoxInstance)) << "\n";
  std::cout << "MATHADV M3 lit_vertex_bytes=" << sizeof(LitVertex) << "\n";
  std::cout << "MATHADV M3 mesh_vertex_bytes=" << sizeof(MeshVertex) << "\n";
  std::cout << "MATHADV M3 npc_mesh_cache_entries=" << npcMeshCacheSize() << "\n";
  std::cout << "MATHADV M3 npc_mesh_cache_vertex_bytes=" << npcMeshCacheVertexBytes() << "\n";
  std::cout << "MATHADV M3 sizeof_gpu_scene=" << sizeof(GpuScene) << "\n";
  std::cout << "MATHADV M3 sizeof_gpu_boxes=" << sizeof(GpuBoxes) << "\n";
}

// M4: stream capacity behavior under a synthetic overflow (mirror of
// stream_tests: one upload larger than the 4 MiB staging store).
void streamCapacityProbe() {
  std::cout << "--- M4: stream wrap behavior under synthetic overflow ---\n";
  auto driveStorage = std::make_unique<FrameDrive>();
  FrameDrive& drive = *driveStorage;
  drive.beginFrame();
  std::vector<unsigned char> full(static_cast<std::size_t>(VertexStream::capacity), 17);
  const auto first = drive.stream.upload(full.data(), VertexStream::capacity);
  drive.stream.queue(legacyDraw, nullptr, first, 1, 0);
  unsigned char value = 19;
  (void)drive.stream.upload(&value, 1);
  require(drive.stream.wraps == 1, "M4: overflowing the staging store wraps exactly once");
  (void)drive.finishFrame();
  printCount("M4", "overflow_wraps", drive.stream.wraps);
  printCount("M4", "overflow_orphans", drive.stream.orphans);
}

bool sameGlStats(const GlStats& a, const GlStats& b) {
  if (a.draws != b.draws || a.instances != b.instances || a.uploads != b.uploads ||
      a.programs != b.programs || a.vaos != b.vaos || a.buffers != b.buffers ||
      a.textures != b.textures || a.fbos != b.fbos || a.allocations != b.allocations ||
      a.uploadBytes != b.uploadBytes || a.allocatedBytes != b.allocatedBytes)
    return false;
  for (std::size_t i = 0; i < a.groups.size(); i++)
    if (a.groups[i] != b.groups[i]) return false;
  return true;
}
void requireSameFrame(const MeasuredFrame& a, const MeasuredFrame& b, const char* what) {
  require(a.depth == b.depth && a.color == b.color && a.frame == b.frame, what);
  require(sameGlStats(a.depthStats, b.depthStats) && sameGlStats(a.colorStats, b.colorStats), what);
  require(a.buildVerts == b.buildVerts && a.posedVerts == b.posedVerts &&
              a.commands == b.commands && a.peakCursor == b.peakCursor && a.wraps == b.wraps &&
              a.orphans == b.orphans && a.uploadHash == b.uploadHash,
          what);
}
template <typename F>
void runDeterministic(const char* name, F fn) {
  auto firstStorage = std::make_unique<FrameDrive>();
  FrameDrive& first = *firstStorage;
  const MeasuredFrame a = fn(first);
  resetCold();
  auto secondStorage = std::make_unique<FrameDrive>();
  FrameDrive& second = *secondStorage;
  const MeasuredFrame b = fn(second);
  requireSameFrame(a, b, "determinism: two identical runs produce identical frame counts");
  std::cout << "MATHADV " << name << " deterministic=yes\n";
}
}  // namespace

int main() {
  std::cout << std::fixed << std::setprecision(6);
  std::cout << "MATHADV_BASELINE host-only CPU measurement; no GPU time, no presented frame time, no thermal data\n";
#if defined(_MSC_VER)
  std::cout << "MATHADV env compiler=MSVC " << _MSC_VER << "\n";
#elif defined(__clang__)
  std::cout << "MATHADV env compiler=clang " << __clang_major__ << "." << __clang_minor__ << "\n";
#elif defined(__GNUC__)
  std::cout << "MATHADV env compiler=gcc " << __VERSION__ << "\n";
#else
  std::cout << "MATHADV env compiler=unknown\n";
#endif
#ifdef NDEBUG
  std::cout << "MATHADV env build=release\n";
#else
  std::cout << "MATHADV env build=debug\n";
#endif
  const RenderTarget target = renderTargetSize(2992, 1344, 1, 900);
  std::cout << "MATHADV fixture ticks=" << kTicks << " aspect=" << kAspect
            << " render_quality=1 height_cap=900 graphics_mode=2"
            << " window=2992x1344 render_target=" << target.w << "x" << target.h << "\n";
  std::cout << "MATHADV fixture shadow_map=" << kShadowMapSize << " pcf_taps=" << kShadowPcfTaps
            << " lit_vertex_bytes=" << sizeof(LitVertex) << "\n";
  runDeterministic("A", scenarioA);
  runDeterministic("B", scenarioB);
  runDeterministic("C", scenarioC);
  runDeterministic("D", scenarioD);
  runDeterministic("E", scenarioE);
  runDeterministic("F", scenarioF);
  runDeterministic("G", scenarioG);
  capacityProbe();
  churnProbe();
  allocationTable();
  streamCapacityProbe();
  std::cout << "MATHADV_CHECKS_PASSED=" << checks << "\n";
  std::cout << "MATHADV_SINK=" << sink << "\n";
  return 0;
}
