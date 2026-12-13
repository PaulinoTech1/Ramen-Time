// Fake-GL contract test for the 12-actor renderer cache (Phase I, D15).
// Drives the REAL GpuScene::cached / scatter / issue / issueDepth against
// recording GL stubs. Verifies CPU ownership, ordering, kind dispatch and
// VAO selection only; nothing here claims GPU behavior. The cache contract:
// every actor slot 0..11 renders its own model, never an egg, never another
// slot's model; uploads happen only when the revision changes; a queued
// slot is drained before its buffer is replaced.
#include <GLES3/gl3.h>
#include <android/log.h>

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <vector>

// ---- recording stubs. Defined BEFORE gl_stats.h: its trailing #defines
// rename glDrawArrays etc. to counted wrappers, so definitions must
// precede that include. The counted wrappers call ::gl* and land here. ----
static int checks;
static void require(bool v, const char* what) {
  ++checks;
  if (!v) {
    std::printf("FAIL: %s\n", what);
    std::fflush(stdout);
    std::abort();
  }
}

namespace rec {
struct Ev {
  int kind;  // 0 draw, 1 draw-instanced, 2 uniform3f, 3 uniform2f, 4 bufferData, 5 bufferSubData
  unsigned vao = 0;
  int count = 0;
  int instances = 0;
  int loc = 0;
  float a = 0, b = 0, c = 0;
  unsigned buf = 0;
  std::uint64_t hash = 0;
  std::size_t bytes = 0;
};
std::vector<Ev> events;
unsigned nextId = 1;
unsigned boundVao = 0;
unsigned boundBuffer = 0;
std::array<unsigned, 512> uploads{};
std::array<std::uint64_t, 512> lastHash{};
std::array<std::vector<unsigned char>, 512> lastBytes{};
std::uint64_t fnv(const void* data, std::size_t n) {
  const auto* p = static_cast<const unsigned char*>(data);
  std::uint64_t h = 1469598103934665603ull;
  for (std::size_t i = 0; i < n; i++) {
    h ^= p[i];
    h *= 1099511628211ull;
  }
  return h;
}
void clear() { events.clear(); }
}  // namespace rec

static FakeSync syncPool[32];
static unsigned syncAt = 0;

void glGenBuffers(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glGenVertexArrays(GLsizei n, GLuint* ids) {
  for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++;
}
void glBindBuffer(GLenum, GLuint b) { rec::boundBuffer = b; }
void glBindVertexArray(GLuint v) { rec::boundVao = v; }
void glBufferData(GLenum, GLsizeiptr size, const void* data, GLenum) {
  if (data == nullptr) return;  // orphan/initial sizing: not a model upload
  rec::Ev e;
  e.kind = 4;
  e.buf = rec::boundBuffer;
  e.bytes = static_cast<std::size_t>(size);
  e.hash = rec::fnv(data, e.bytes);
  rec::events.push_back(e);
  rec::uploads[rec::boundBuffer]++;
  rec::lastHash[rec::boundBuffer] = e.hash;
  rec::lastBytes[rec::boundBuffer].assign(static_cast<const unsigned char*>(data),
                                          static_cast<const unsigned char*>(data) + e.bytes);
}
void glBufferSubData(GLenum, GLintptr, GLsizeiptr size, const void*) {
  rec::Ev e;
  e.kind = 5;
  e.buf = rec::boundBuffer;
  e.bytes = static_cast<std::size_t>(size);
  rec::events.push_back(e);
}
GLenum glClientWaitSync(GLsync, GLbitfield, GLuint64) { return GL_ALREADY_SIGNALED; }
void glDeleteSync(GLsync) {}
GLsync glFenceSync(GLenum, GLbitfield) { return &syncPool[syncAt++ % 32]; }
void glDrawArrays(GLenum, GLint, GLsizei count) {
  rec::Ev e;
  e.kind = 0;
  e.vao = rec::boundVao;
  e.count = count;
  rec::events.push_back(e);
}
void glDrawArraysInstanced(GLenum, GLint, GLsizei count, GLsizei instances) {
  rec::Ev e;
  e.kind = 1;
  e.vao = rec::boundVao;
  e.count = count;
  e.instances = instances;
  rec::events.push_back(e);
}
// RT-11 (B): referenced by gfx.h drawStaticRange (indexed static caches, default OFF).
void glDrawElementsInstanced(GLenum, GLsizei count, GLenum, const void*, GLsizei instances) {
  rec::Ev e;
  e.kind = 1;
  e.vao = rec::boundVao;
  e.count = count;
  e.instances = instances;
  rec::events.push_back(e);
}
void glUseProgram(GLuint) {}
void glBindTexture(GLenum, GLuint) {}
void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) {}
void glEnableVertexAttribArray(GLuint) {}
void glDisableVertexAttribArray(GLuint) {}
void glVertexAttribDivisor(GLuint, GLuint) {}
GLenum glGetError() { return GL_NO_ERROR; }
void glUniform1f(GLint, GLfloat) {}
void glUniform1i(GLint, GLint) {}
void glUniform2f(GLint loc, GLfloat x, GLfloat y) {
  rec::Ev e;
  e.kind = 3;
  e.loc = loc;
  e.a = x;
  e.b = y;
  rec::events.push_back(e);
}
void glUniform3f(GLint loc, GLfloat x, GLfloat y, GLfloat z) {
  rec::Ev e;
  e.kind = 2;
  e.loc = loc;
  e.a = x;
  e.b = y;
  e.c = z;
  rec::events.push_back(e);
}
void glUniform4f(GLint, GLfloat, GLfloat, GLfloat, GLfloat) {}
void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const GLfloat*) {}
GLint glGetUniformLocation(GLuint, const GLchar*) { return 0; }
void glActiveTexture(GLenum) {}
void glDisable(GLenum) {}
void glEnable(GLenum) {}
void glDepthMask(GLboolean) {}
void glBlendFunc(GLenum, GLenum) {}

// ---- renderer headers under test ----
#include "app/src/main/cpp/gl_stats.h"
#include "app/src/main/cpp/gfx.h"

namespace {
// Last uniform3f/2f value for a location strictly before event index `upto`.
bool lastU3(std::size_t upto, int loc, float& x, float& y, float& z) {
  for (std::size_t i = upto; i-- > 0;) {
    const auto& e = rec::events[i];
    if (e.kind == 2 && e.loc == loc) {
      x = e.a;
      y = e.b;
      z = e.c;
      return true;
    }
  }
  return false;
}
bool lastU2(std::size_t upto, int loc, float& x, float& y) {
  for (std::size_t i = upto; i-- > 0;) {
    const auto& e = rec::events[i];
    if (e.kind == 3 && e.loc == loc) {
      x = e.a;
      y = e.b;
      return true;
    }
  }
  return false;
}
int countKind(std::size_t from, int kind) {
  int n = 0;
  for (std::size_t i = from; i < rec::events.size(); i++)
    if (rec::events[i].kind == kind) n++;
  return n;
}
}  // namespace

int main() {
  using namespace ramen;
  // ---- 1. Pure kind mapping (render_cache.h) ----
  require(kRenderCacheStaticSlots == 2, "two static slots");
  require(kRenderCacheActorSlots == 12, "twelve actor slots");
  require(kRenderCacheDistrictSlots == 12, "twelve district slots, one per area (kWorldAreas)");
  require(kRenderCacheSlots == 26, "twenty-six cache slots total");
  require(kKindEggs == 29, "eggs at kind 29, past all twelve district kinds");
  require(!isActorKind(kKindEggs), "eggs are not an actor kind");
  require(!isDistrictKind(kKindEggs), "eggs are not a district kind");
  for (int slot = 0; slot < 12; slot++) {
    const unsigned idx = actorCacheIndex(static_cast<unsigned>(slot));
    require(idx == 2u + static_cast<unsigned>(slot), "actor cache index is 2+slot");
    require(isActorCacheIndex(idx), "actor cache index recognized");
    const int kind = kindForCacheIndex(idx);
    require(kind == 5 + slot, "actor kind is 5+slot");
    require(isActorKind(kind), "actor kind recognized");
    require(kind != kKindEggs, "no actor slot maps to the egg kind");
    require(cacheIndexForKind(kind) == static_cast<int>(idx), "kind/index round trip");
  }
  require(kindForCacheIndex(actorCacheIndex(6)) == 11, "slot 6 kind is 11, never eggs");
  require(kindForCacheIndex(0) == 3 && kindForCacheIndex(1) == 4, "static kinds 3..4");
  require(kindForCacheIndex(13) == 16, "last actor kind is 16");
  require(!isActorCacheIndex(0) && !isActorCacheIndex(1), "static indices are not actor indices");
  require(!isActorKind(0) && !isActorKind(1) && !isActorKind(2) && !isActorKind(3) && !isActorKind(4),
          "kinds 0..4 are not actor kinds");
  require(!isActorKind(17) && !isActorKind(28) && !isActorKind(29),
          "district and egg kinds are not actor kinds");
  // District slots: kinds 17..28, one per AreaId ordinal for ALL
  // twelve areas, never an actor kind, never the egg kind.
  for (int area = 0; area < 12; area++) {
    const unsigned idx = districtCacheIndex(static_cast<unsigned>(area));
    require(idx == 14u + static_cast<unsigned>(area), "district cache index is 14+area");
    require(isDistrictCacheIndex(idx), "district cache index recognized");
    require(!isActorCacheIndex(idx), "district index is not an actor index");
    const int kind = kindForCacheIndex(idx);
    require(kind == 17 + area, "district kind is 17+area");
    require(isDistrictKind(kind), "district kind recognized");
    require(!isActorKind(kind), "district kind is not an actor kind");
    require(kind != kKindEggs, "no district slot maps to the egg kind");
    require(cacheIndexForKind(kind) == static_cast<int>(idx), "district kind/index round trip");
  }
  require(kindForCacheIndex(districtCacheIndex(0)) == 17, "first district kind is 17");
  require(kindForCacheIndex(districtCacheIndex(11)) == 28, "last district kind is 28");
  // Playtest regression (2026-12-12): with only ten district slots,
  // Shrewsbury Street (area 10) mapped to the egg kind, so the egg
  // scatter drew in exploration and the Shrewsbury scene never did;
  // Elm Park (area 11) mapped onto NPC mesh-cache slot 0. Both areas
  // must own district slots that collide with neither.
  require(kindForCacheIndex(districtCacheIndex(10)) != kKindEggs,
          "Shrewsbury Street (area 10) is not the egg kind");
  require(isDistrictCacheIndex(districtCacheIndex(10)) &&
              isDistrictCacheIndex(districtCacheIndex(11)),
          "areas 10 and 11 own district cache slots");
  require(!isNpcCacheIndex(districtCacheIndex(11)) &&
              districtCacheIndex(11) != npcCacheIndex(0),
          "Elm Park (area 11) is not NPC mesh-cache slot 0");
  require(!isNpcKind(kindForCacheIndex(districtCacheIndex(11))),
          "Elm Park kind is not an NPC kind");
  require(!isDistrictCacheIndex(0) && !isDistrictCacheIndex(1) && !isDistrictCacheIndex(2) &&
              !isDistrictCacheIndex(13),
          "static and actor indices are not district indices");
  require(!isDistrictKind(0) && !isDistrictKind(4) && !isDistrictKind(5) && !isDistrictKind(16) &&
              !isDistrictKind(29),
          "non-district kinds are not district kinds");
  require(cacheNeedsUpload(false, 0, 1), "invalid slot needs upload");
  require(cacheNeedsUpload(true, 1, 2), "revision change needs upload");
  require(!cacheNeedsUpload(true, 1, 1), "same revision needs no upload");
  // 1-4 identity: the pre-change actor kinds are unchanged.
  require(kindForCacheIndex(actorCacheIndex(0)) == 5, "slot 0 keeps kind 5");
  require(kindForCacheIndex(actorCacheIndex(1)) == 6, "slot 1 keeps kind 6");
  require(kindForCacheIndex(actorCacheIndex(2)) == 7, "slot 2 keeps kind 7");
  require(kindForCacheIndex(actorCacheIndex(3)) == 8, "slot 3 keeps kind 8");

  // ---- 2. Scene setup (no initialize(): no GPU, no shaders) ----
  // The stream lives on the heap, never the stack: VertexStream owns a
  // 4MiB staging store inline (sizeof is 4,309,072 bytes), and
  // stack-allocating it segfaulted this suite on both Windows compilers
  // with STATUS_STACK_OVERFLOW (0xC00000FD; the Windows default stack is
  // 1MB, 2MB under mingw) while passing on Linux (8MB stack).
  // Production keeps its stream at file scope (native.cpp);
  // stream_tests.cpp heap-allocates the same way. The tripwire below
  // fails the build if the struct ever shrinks enough to make this
  // look unnecessary, so the reason is re-examined rather than lost.
  static_assert(sizeof(VertexStream) > 1024 * 1024,
                "VertexStream exceeds the Windows default stack: heap or static storage only");
  GpuScene gpu;
  auto streamOwned = std::make_unique<VertexStream>();
  VertexStream& stream = *streamOwned;
  stream.initialize();
  gpu.stream = &stream;
  gpu.lit = 10;
  gpu.eggs = 20;
  gpu.depth = 30;
  gpu.locations[0].actor = 101;
  gpu.locations[0].facing = 102;
  gpu.locations[1].actor = 111;
  gpu.locations[1].facing = 112;
  gpu.depthLocations.actor = 121;
  gpu.depthLocations.facing = 122;
  gpu.eggVao = 900;
  gpu.eggInstances = 901;
  gpu.eggCount = 7;

  auto modelFor = [](int slot, int variant) {
    Player p{};
    p.connected = true;
    p.health = 100 - slot * 5 - variant * 7;
    p.charging = (slot % 3 == 0);
    p.chargeTime = 0.25f * static_cast<float>(slot + variant);
    p.poisonDoses = (slot + variant) % 2;
    return buildPlayerModel(slot, actorBase(p), 0, true);
  };
  std::array<Model, 12> models;
  for (int s = 0; s < 12; s++) models[static_cast<std::size_t>(s)] = modelFor(s, 0);
  for (int s = 0; s < 12; s++)
    require(!models[static_cast<std::size_t>(s)].parts.empty(), "model has parts");

  // Distinct per-slot pose values, carried on the command and asserted
  // at the uniform call before each draw.
  auto pose = [](int slot, float& x, float& z, float& bob, float& fx, float& fz) {
    x = 10.f + static_cast<float>(slot);
    z = 20.f + static_cast<float>(slot);
    bob = 0.5f + static_cast<float>(slot);
    fx = 0.1f * static_cast<float>(slot + 1);
    fz = -0.1f * static_cast<float>(slot + 1);
  };

  // ---- 3. Frame 1: first use uploads all 12, dispatches per-slot ----
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int s = 0; s < 12; s++) {
    float x, z, bob, fx, fz;
    pose(s, x, z, bob, fx, fz);
    gpu.cached(models[static_cast<std::size_t>(s)], actorCacheIndex(static_cast<unsigned>(s)), 1, x, z, bob,
               fx, fz, true);
  }
  require(stream.commandCount == 12u, "frame 1 queues 12 commands");
  for (int s = 0; s < 12; s++) {
    const auto& c = stream.commands[static_cast<std::size_t>(s)];
    float x, z, bob, fx, fz;
    pose(s, x, z, bob, fx, fz);
    require(c.kind == 5 + s, "queued kind is 5+slot");
    require(c.count > 0, "queued command has vertices");
    require(c.r == x && c.g == z && c.b == bob && c.a == fx && c.d == fz,
            "command carries pose uniforms");
  }
  const std::size_t frame1Mark = rec::events.size();
  stream.draw();
  stream.end();
  // Uploads: exactly one per slot, distinct buffers, distinct content.
  require(countKind(0, 4) == 12, "frame 1 uploads exactly 12 buffers");
  for (int s = 0; s < 12; s++) {
    const auto& c = gpu.caches[actorCacheIndex(static_cast<unsigned>(s))];
    require(c.valid && c.revision == 1ull && c.count > 0, "slot cache valid after upload");
    require(c.vao != 0 && c.vbo != 0, "slot cache has GL handles");
    require(c.vao != gpu.eggVao, "slot VAO is never the egg VAO");
    require(rec::uploads[c.vbo] == 1u, "slot buffer uploaded once");
    for (int t = s + 1; t < 12; t++) {
      const auto& o = gpu.caches[actorCacheIndex(static_cast<unsigned>(t))];
      require(c.vao != o.vao && c.vbo != o.vbo, "slots own distinct handles");
      require(rec::lastHash[c.vbo] != rec::lastHash[o.vbo], "slots hold distinct content");
    }
  }
  // Draws: one per slot, correct VAO + count, actor uniforms set.
  require(countKind(frame1Mark, 0) == 12, "frame 1 draws 12 models");
  require(countKind(frame1Mark, 1) == 0, "frame 1 draws no instanced eggs");
  {
    int seen = 0;
    for (std::size_t i = frame1Mark; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind != 0) continue;
      const int s = seen++;
      const auto& c = gpu.caches[actorCacheIndex(static_cast<unsigned>(s))];
      require(e.vao == c.vao, "draw binds its own slot VAO");
      require(e.count == c.count, "draw uses its own slot count");
      float x, z, bob, fx, fz;
      pose(s, x, z, bob, fx, fz);
      float ux, uy, uz, vx, vy;
      require(lastU3(i, 101, ux, uy, uz) && ux == x && uy == z && uz == bob,
              "actor uniform carries the slot pose");
      require(lastU2(i, 102, vx, vy) && vx == fx && vy == fz, "facing uniform carries the slot facing");
    }
    require(seen == 12, "all 12 draws seen in order");
  }

  // ---- 4. Frame 2: steady state, zero re-uploads ----
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int s = 0; s < 12; s++) {
    float x, z, bob, fx, fz;
    pose(s, x, z, bob, fx, fz);
    gpu.cached(models[static_cast<std::size_t>(s)], actorCacheIndex(static_cast<unsigned>(s)), 1, x, z, bob,
               fx, fz, true);
  }
  const std::size_t frame2Mark = rec::events.size();
  stream.draw();
  stream.end();
  require(countKind(0, 4) == 0, "steady state uploads nothing");
  require(countKind(frame2Mark, 0) == 12, "steady state still draws all 12");

  // ---- 5. Invalidation: changing slot 5 re-uploads only slot 5 ----
  const Model changed5 = modelFor(5, 3);
  const GLuint vao5Before = gpu.caches[actorCacheIndex(5)].vao;
  const std::uint64_t hash5Before = rec::lastHash[gpu.caches[actorCacheIndex(5)].vbo];
  std::array<std::uint64_t, 12> hashesBefore{};
  for (int s = 0; s < 12; s++) hashesBefore[static_cast<std::size_t>(s)] = rec::lastHash[gpu.caches[actorCacheIndex(static_cast<unsigned>(s))].vbo];
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int s = 0; s < 12; s++) {
    float x, z, bob, fx, fz;
    pose(s, x, z, bob, fx, fz);
    const Model& m = (s == 5) ? changed5 : models[static_cast<std::size_t>(s)];
    gpu.cached(m, actorCacheIndex(static_cast<unsigned>(s)), s == 5 ? 2 : 1, x, z, bob, fx, fz, true);
  }
  stream.draw();
  stream.end();
  require(countKind(0, 4) == 1, "one slot change uploads once");
  require(gpu.caches[actorCacheIndex(5)].vao == vao5Before, "re-upload reuses the slot VAO");
  require(rec::lastHash[gpu.caches[actorCacheIndex(5)].vbo] != hash5Before, "slot 5 content replaced");
  for (int s = 0; s < 12; s++) {
    if (s == 5) continue;
    require(rec::lastHash[gpu.caches[actorCacheIndex(static_cast<unsigned>(s))].vbo] ==
                hashesBefore[static_cast<std::size_t>(s)],
            "untouched slot content unchanged");
  }

  // ---- 6. Revision is the invalidation signal: same revision, new model -> no upload ----
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  gpu.cached(modelFor(7, 9), actorCacheIndex(7), 1, 0, 0, 0, 0, 0, true);
  stream.draw();
  stream.end();
  require(countKind(0, 4) == 0, "same revision never re-uploads");
  require(rec::lastHash[gpu.caches[actorCacheIndex(7)].vbo] == hashesBefore[7],
          "stale model stays until the caller bumps the revision");

  // ---- 7. Drain before replace: a queued slot replaced mid-frame drains first ----
  rec::clear();
  const std::size_t wrapsBefore = stream.wraps;
  gpu.beginFrame();
  stream.begin();
  gpu.cached(models[3], actorCacheIndex(3), 1, 13, 23, 3.5f, 0.4f, -0.4f, true);
  require(stream.commandCount == 1u, "slot 3 queued");
  gpu.cached(modelFor(3, 4), actorCacheIndex(3), 5, 13, 23, 3.5f, 0.4f, -0.4f, true);
  require(stream.wraps == wrapsBefore + 1, "mid-frame replacement drains the queue");
  require(stream.commandCount == 1u, "replacement re-queues one command");
  stream.draw();
  stream.end();
  {
    // Order: drain draw (old content) .. upload .. final draw (new content).
    std::size_t firstDraw = rec::events.size(), uploadAt = rec::events.size(), lastDraw = rec::events.size();
    const GLuint vao3 = gpu.caches[actorCacheIndex(3)].vao;
    const GLuint vbo3 = gpu.caches[actorCacheIndex(3)].vbo;
    for (std::size_t i = 0; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind == 0 && e.vao == vao3 && firstDraw == rec::events.size()) firstDraw = i;
      if (e.kind == 4 && e.buf == vbo3) uploadAt = i;
      if (e.kind == 0 && e.vao == vao3) lastDraw = i;
    }
    require(firstDraw < uploadAt && uploadAt < lastDraw, "drain draw precedes upload precedes final draw");
  }

  // ---- 8. Slot 6 never renders eggs; scatter dispatches to the egg VAO ----
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  gpu.cached(models[6], actorCacheIndex(6), 1, 16, 26, 6.5f, 0.7f, -0.7f, true);
  gpu.scatter(0.5f);
  require(stream.commandCount == 2u, "slot 6 + scatter queue two commands");
  require(stream.commands[0].kind == 11, "slot 6 queues kind 11");
  require(stream.commands[1].kind == kKindEggs, "scatter queues the egg kind");
  const std::size_t eggMark = rec::events.size();
  stream.draw();
  stream.end();
  {
    int draws = 0, instanced = 0;
    for (std::size_t i = eggMark; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind == 0) {
        draws++;
        require(e.vao == gpu.caches[actorCacheIndex(6)].vao, "slot 6 draw binds the slot VAO, not eggs");
        require(e.count == gpu.caches[actorCacheIndex(6)].count, "slot 6 draw uses the slot count");
      }
      if (e.kind == 1) {
        instanced++;
        require(e.vao == gpu.eggVao, "egg draw binds the egg VAO");
        require(e.count == gpu.eggCount, "egg draw uses the egg count");
        require(e.instances == kDecorativeEggs, "egg draw instances the decorative eggs");
      }
    }
    require(draws == 1 && instanced == 1, "one actor draw and one egg draw");
  }
  // Scatter steady state: same progress uploads no new positions.
  const std::size_t subBefore = rec::events.size();
  gpu.beginFrame();
  stream.begin();
  gpu.scatter(0.5f);
  stream.draw();
  stream.end();
  int eggSubs = 0;
  for (std::size_t i = subBefore; i < rec::events.size(); i++)
    if (rec::events[i].kind == 5 && rec::events[i].buf == gpu.eggInstances) eggSubs++;
  require(eggSubs == 0, "unchanged scatter progress uploads no positions");
  gpu.beginFrame();
  stream.begin();
  gpu.scatter(0.6f);
  stream.draw();
  stream.end();
  eggSubs = 0;
  for (std::size_t i = subBefore; i < rec::events.size(); i++)
    if (rec::events[i].kind == 5 && rec::events[i].buf == gpu.eggInstances) eggSubs++;
  require(eggSubs == 1, "changed scatter progress uploads positions once");

  // ---- 9. Depth replay: actors cast posed shadows, eggs cast none ----
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int s = 0; s < 12; s++) {
    float x, z, bob, fx, fz;
    pose(s, x, z, bob, fx, fz);
    gpu.cached(models[static_cast<std::size_t>(s)], actorCacheIndex(static_cast<unsigned>(s)),
               s == 5 ? 2 : (s == 3 ? 5 : 1), x, z, bob, fx, fz, true);
  }
  gpu.scatter(0.6f);
  require(stream.commandCount == 13u, "depth frame queues 12 actors + eggs");
  const std::size_t depthMark = rec::events.size();
  stream.replayDepth(GpuScene::issueDepth);
  require(stream.commandCount == 13u, "depth replay does not consume the queue");
  {
    int draws = 0;
    for (std::size_t i = depthMark; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind != 0) continue;
      draws++;
      require(e.vao != gpu.eggVao, "depth pass never draws eggs");
      const int slot = draws - 1;
      const auto& c = gpu.caches[actorCacheIndex(static_cast<unsigned>(slot))];
      require(e.vao == c.vao, "depth draw binds the slot VAO");
      float x, z, bob, fx, fz;
      pose(slot, x, z, bob, fx, fz);
      float ux, uy, uz, vx, vy;
      require(lastU3(i, 121, ux, uy, uz) && ux == x && uy == z && uz == bob,
              "depth actor uniform carries the slot pose");
      require(lastU2(i, 122, vx, vy) && vx == fx && vy == fz, "depth facing uniform carries the slot facing");
    }
    require(draws == 12, "depth pass draws exactly the 12 actors");
  }
  const std::size_t colorMark = rec::events.size();
  stream.draw();
  stream.end();
  require(countKind(colorMark, 0) == 12 && countKind(colorMark, 1) == 1,
          "color pass still runs all 13 commands after depth replay");
  require(stream.commandCount == 0u, "color pass consumes the queue");

  // ---- 9b. Contact-shadow run: 12 player blobs + boss blob coalesce ----
  // Sprint item 4 queues the regional blobs adjacently (pads, blobs,
  // players), the Golden actorbatch order. The run must stay one
  // kKindShadowBlob command, depth replay must draw none of it, and
  // coalesce off must fall back to one command per blob.
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int s = 0; s < 12; s++)
    gpu.shadow(float(s), -1.0f, 0.48f, 0.32f);
  gpu.shadow(0.0f, -2.0f, 1.1f, 0.7f, 0.28f);
  require(stream.commandCount == 1u, "13 adjacent blobs coalesce into one command");
  require(stream.commands[0].kind == kKindShadowBlob, "blob run queues the shadow-blob kind");
  require(stream.commands[0].count == 13 * 60, "blob run carries 13 discs of 60 vertices");
  {
    const std::size_t blobDepthMark = rec::events.size();
    stream.replayDepth(GpuScene::issueDepth);
    require(countKind(blobDepthMark, 0) == 0, "depth replay draws no contact blobs");
    require(stream.commandCount == 1u, "blob depth replay does not consume the queue");
  }
  {
    const std::size_t blobColorMark = rec::events.size();
    stream.draw();
    require(countKind(blobColorMark, 0) == 1, "color pass draws the blob run once");
  }
  stream.end();
  require(stream.commandCount == 0u, "blob color pass consumes the queue");
  gpu.coalesce = false;
  gpu.beginFrame();
  stream.begin();
  for (int s = 0; s < 12; s++)
    gpu.shadow(float(s), -1.0f, 0.48f, 0.32f);
  gpu.shadow(0.0f, -2.0f, 1.1f, 0.7f, 0.28f);
  require(stream.commandCount == 13u, "coalesce off queues one command per blob");
  stream.draw();
  stream.end();
  gpu.coalesce = true;

  // ---- 10. No-stream fallback: cached() draws immediately ----
  rec::clear();
  gpu.stream = nullptr;
  const Model solo = modelFor(2, 1);
  gpu.cached(solo, actorCacheIndex(2), 9, 12, 22, 2.5f, 0.3f, -0.3f, true);
  require(countKind(0, 4) == 1, "no-stream upload happens immediately");
  require(countKind(0, 0) == 1, "no-stream draw happens immediately");
  for (const auto& e : rec::events)
    if (e.kind == 0) {
      require(e.vao == gpu.caches[actorCacheIndex(2)].vao, "no-stream draw binds the slot VAO");
      require(e.count == gpu.caches[actorCacheIndex(2)].count, "no-stream draw uses the slot count");
    }
  gpu.stream = &stream;

  // ---- 11. Static slots 0/1: kinds 3/4, no actor transform ----
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  gpu.cached(models[0], 0, 1, 99, 99, 9, 9, 9, false);
  gpu.cached(models[1], 1, 1, 98, 98, 8, 8, 8, false);
  require(stream.commands[0].kind == 3, "cache index 0 queues kind 3");
  require(stream.commands[1].kind == 4, "cache index 1 queues kind 4");
  const std::size_t staticMark = rec::events.size();
  stream.draw();
  stream.end();
  {
    int draws = 0;
    for (std::size_t i = staticMark; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind != 0) continue;
      const unsigned idx = static_cast<unsigned>(draws++);
      require(e.vao == gpu.caches[idx].vao, "static draw binds its own VAO");
      float ux, uy, uz, vx, vy;
      require(lastU3(i, 101, ux, uy, uz) && ux == 0 && uy == 0 && uz == 0,
              "static draw carries no actor offset");
      require(lastU2(i, 102, vx, vy) && vx == 0 && vy == 0, "static draw carries no facing");
    }
    require(draws == 2, "two static draws");
  }

  // ---- 12. District slots (Engine Round 1): cached translation ----
  // Synthetic district models: two parts with distinct authored
  // positions and flat shade 1.0. The upload must hold the authored
  // positions verbatim; the neighbour offset rides on the uniforms.
  auto districtModel = [](int area) {
    Model m;
    const float s = 1.f + 0.1f * static_cast<float>(area);
    m.parts.push_back({boxMesh(s, s, s), 0.2f, 0.3f, 0.4f});
    m.parts.push_back({transformMesh(boxMesh(0.5f, 0.5f, 0.5f), 2.f, 0.f, -1.f, 0), 0.5f, 0.6f, 0.7f});
    return m;
  };
  const int dAreas[5] = {1, 2, 3, 4, 5};
  const float dOffs[5][2] = {{-8.f, 0.f}, {8.f, 0.f}, {0.f, 6.f}, {0.f, -6.f}, {0.f, 0.f}};
  std::array<Model, 5> dmodels;
  for (int i = 0; i < 5; i++) dmodels[static_cast<std::size_t>(i)] = districtModel(dAreas[i]);
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int i = 0; i < 5; i++)
    gpu.cached(dmodels[static_cast<std::size_t>(i)],
               districtCacheIndex(static_cast<unsigned>(dAreas[i])), 1, dOffs[i][0], dOffs[i][1]);
  require(stream.commandCount == 5u, "district frame queues 5 commands");
  for (int i = 0; i < 5; i++) {
    const auto& c = stream.commands[static_cast<std::size_t>(i)];
    require(c.kind == 17 + dAreas[i], "district command kind is 17+area");
    require(c.r == dOffs[i][0] && c.g == dOffs[i][1] && c.b == 0 && c.a == 0 && c.d == 0,
            "district command carries offset-only uniforms");
  }
  const unsigned staticBefore = glStats.groups[StaticWorld];
  const std::size_t dMark = rec::events.size();
  stream.draw();
  stream.end();
  require(countKind(0, 4) == 5, "first district use uploads 5 buffers");
  require(glStats.groups[StaticWorld] == staticBefore + 5, "district draws count as StaticWorld");
  {
    int seen = 0;
    for (std::size_t i = dMark; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind != 0) continue;
      const int at = seen++;
      const auto& c = gpu.caches[districtCacheIndex(static_cast<unsigned>(dAreas[at]))];
      require(e.vao == c.vao, "district draw binds its own slot VAO");
      require(e.count == c.count, "district draw uses its own slot count");
      float ux, uy, uz, vx, vy;
      require(lastU3(i, 101, ux, uy, uz) && ux == dOffs[at][0] && uy == dOffs[at][1] && uz == 0,
              "district actor uniform carries the neighbour offset");
      require(lastU2(i, 102, vx, vy) && vx == 0 && vy == 0, "district facing uniform stays zero");
    }
    require(seen == 5, "all 5 district draws seen in order");
  }
  // Steady state with CHANGED offsets (the player walked to a new
  // area, so the same districts sit at new offsets): geometry did not
  // change, so nothing re-uploads, but the draws carry the new offsets.
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int i = 0; i < 5; i++)
    gpu.cached(dmodels[static_cast<std::size_t>(i)],
               districtCacheIndex(static_cast<unsigned>(dAreas[i])), 1, -dOffs[i][0], -dOffs[i][1]);
  const std::size_t dMark2 = rec::events.size();
  stream.draw();
  stream.end();
  require(countKind(0, 4) == 0, "offset change without geometry change uploads nothing");
  require(countKind(dMark2, 0) == 5, "offset change still draws all 5 districts");
  {
    int seen = 0;
    for (std::size_t i = dMark2; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind != 0) continue;
      const int at = seen++;
      float ux, uy, uz;
      require(lastU3(i, 101, ux, uy, uz) && ux == -dOffs[at][0] && uy == -dOffs[at][1] && uz == 0,
              "redrawn district carries the new offset");
    }
    require(seen == 5, "all 5 redrawn districts seen");
  }
  // Invalidation: a revision bump on one district re-uploads only it.
  std::array<std::uint64_t, 5> dHashes{};
  for (int i = 0; i < 5; i++)
    dHashes[static_cast<std::size_t>(i)] =
        rec::lastHash[gpu.caches[districtCacheIndex(static_cast<unsigned>(dAreas[i]))].vbo];
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int i = 0; i < 5; i++) {
    Model m = dmodels[static_cast<std::size_t>(i)];
    if (i == 2) m.parts[0].r = 0.9f;  // changed geometry on one district
    gpu.cached(m, districtCacheIndex(static_cast<unsigned>(dAreas[i])), i == 2 ? 2 : 1, dOffs[i][0],
               dOffs[i][1]);
  }
  stream.draw();
  stream.end();
  require(countKind(0, 4) == 1, "one district change uploads once");
  require(rec::lastHash[gpu.caches[districtCacheIndex(3)].vbo] != dHashes[2],
          "changed district content replaced");
  for (int i = 0; i < 5; i++) {
    if (i == 2) continue;
    require(rec::lastHash[gpu.caches[districtCacheIndex(static_cast<unsigned>(dAreas[i]))].vbo] ==
                dHashes[static_cast<std::size_t>(i)],
            "untouched district content unchanged");
  }

  // ---- 13. District uploads hold untransformed tag-0 vertices; depth translates ----
  {
    const auto& c = gpu.caches[districtCacheIndex(1)];
    std::vector<LitVertex> authored;
    for (const auto& part : dmodels[0].parts)
      for (const auto& v : part.mesh.vertices) authored.push_back(litVertex(v, part));
    const auto& bytes = rec::lastBytes[c.vbo];
    require(bytes.size() == authored.size() * sizeof(g5::CompactLitVertex),
            "district upload size matches the packed compact model");
    require(bytes.size() > 0, "district upload is non-empty");
    const auto* packed = reinterpret_cast<const g5::CompactLitVertex*>(bytes.data());
    for (std::size_t i = 0; i < authored.size(); ++i) {
      require(packed[i].x == authored[i].x && packed[i].y == authored[i].y && packed[i].z == authored[i].z,
              "district compact upload keeps fp32 positions");
      require(packed[i].flags == 0, "district compact upload is tag 0");
      float nx = 0, ny = 0, nz = 0;
      g5::decodeOctNormal(packed[i].octNx, packed[i].octNy, nx, ny, nz);
      const float alen = std::sqrt(authored[i].nx * authored[i].nx + authored[i].ny * authored[i].ny + authored[i].nz * authored[i].nz);
      if (alen > 1e-5f) {
        const float dot = nx * (authored[i].nx / alen) + ny * (authored[i].ny / alen) + nz * (authored[i].nz / alen);
        require(dot > 0.99999f, "district octahedral normal stays within the compact error bound");
      }
    }
    for (const auto& v : authored)
      require(v.shade == 1.f, "district authored shade is flat 1.0 (tag 0)");
  }
  // Depth replay: district shadows translate with the offset; eggs cast none.
  rec::clear();
  gpu.beginFrame();
  stream.begin();
  for (int i = 0; i < 5; i++)
    gpu.cached(dmodels[static_cast<std::size_t>(i)],
               districtCacheIndex(static_cast<unsigned>(dAreas[i])), i == 2 ? 2 : 1, dOffs[i][0],
               dOffs[i][1]);
  gpu.scatter(0.6f);
  require(stream.commandCount == 6u, "district depth frame queues 5 districts + eggs");
  const std::size_t ddMark = rec::events.size();
  stream.replayDepth(GpuScene::issueDepth);
  require(stream.commandCount == 6u, "district depth replay does not consume the queue");
  {
    int draws = 0;
    for (std::size_t i = ddMark; i < rec::events.size(); i++) {
      const auto& e = rec::events[i];
      if (e.kind != 0) continue;
      draws++;
      require(e.vao != gpu.eggVao, "district depth pass never draws eggs");
      const int at = draws - 1;
      const auto& c = gpu.caches[districtCacheIndex(static_cast<unsigned>(dAreas[at]))];
      require(e.vao == c.vao, "district depth draw binds the slot VAO");
      float ux, uy, uz, vx, vy;
      require(lastU3(i, 121, ux, uy, uz) && ux == dOffs[at][0] && uy == dOffs[at][1] && uz == 0,
              "depth actor uniform carries the district offset");
      require(lastU2(i, 122, vx, vy) && vx == 0 && vy == 0, "depth facing uniform stays zero");
    }
    require(draws == 5, "depth pass draws exactly the 5 districts");
  }
  const std::size_t dcMark = rec::events.size();
  stream.draw();
  stream.end();
  require(countKind(dcMark, 0) == 5 && countKind(dcMark, 1) == 1,
          "color pass still runs all 6 commands after district depth replay");

  std::printf("render_cache_tests: %d checks passed\n", checks);
  return 0;
}
