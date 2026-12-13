// Renderer R5 (forgemorph) contract, GL side: drives the REAL
// GpuScene::forgeMorph / issue / issueDepth against recording GL stubs.
// Pins the upload economics that motivated R5 (a Forge boss streamed
// ~300 KiB every frame): the base buffer uploads once per asset, each
// keyframe uploads once on first use, and a frame whose keyframes are
// resident uploads nothing. Also pins draw dispatch (morph VAO, vertex
// count, payload), the drain before buffers are re-specified, and that
// the shadow pass draws the morph too. Nothing here claims GPU output;
// forge_morph_tests proves the shader math equals the CPU pose.
#include <GLES3/gl3.h>
#include <android/log.h>

#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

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
  int kind;  // 0 draw, 4 bufferData(with data), 5 bufferSubData, 6 uniform4f
  unsigned vao = 0, buf = 0;
  int count = 0;
  std::size_t bytes = 0;
  float a = 0, b = 0, c = 0, d = 0;
};
std::vector<Ev> events;
unsigned nextId = 1, boundVao = 0, boundBuffer = 0;
}  // namespace rec

static FakeSync syncPool[32];
static unsigned syncAt = 0;
void glGenBuffers(GLsizei n, GLuint* ids) { for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++; }
void glGenVertexArrays(GLsizei n, GLuint* ids) { for (GLsizei i = 0; i < n; i++) ids[i] = rec::nextId++; }
void glBindBuffer(GLenum, GLuint b) { rec::boundBuffer = b; }
void glBindVertexArray(GLuint v) { rec::boundVao = v; }
void glBufferData(GLenum, GLsizeiptr size, const void* data, GLenum) {
  if (data == nullptr) return;  // stream orphan/initial sizing: not an upload
  rec::Ev e{4};
  e.buf = rec::boundBuffer;
  e.bytes = static_cast<std::size_t>(size);
  rec::events.push_back(e);
}
void glBufferSubData(GLenum, GLintptr, GLsizeiptr size, const void*) {
  rec::Ev e{5};
  e.buf = rec::boundBuffer;
  e.bytes = static_cast<std::size_t>(size);
  rec::events.push_back(e);
}
GLenum glClientWaitSync(GLsync, GLbitfield, GLuint64) { return GL_ALREADY_SIGNALED; }
void glDeleteSync(GLsync) {}
GLsync glFenceSync(GLenum, GLbitfield) { return &syncPool[syncAt++ % 32]; }
void glDrawArrays(GLenum, GLint, GLsizei count) {
  rec::Ev e{0};
  e.vao = rec::boundVao;
  e.count = count;
  rec::events.push_back(e);
}
void glDrawArraysInstanced(GLenum, GLint, GLsizei, GLsizei) {}
// RT-11 (B): referenced by gfx.h drawStaticRange (indexed static caches, default OFF).
void glDrawElementsInstanced(GLenum, GLsizei, GLenum, const void*, GLsizei) {}
void glUseProgram(GLuint) {}
void glBindTexture(GLenum, GLuint) {}
void glVertexAttribPointer(GLuint, GLint, GLenum, GLboolean, GLsizei, const void*) {}
void glEnableVertexAttribArray(GLuint) {}
void glDisableVertexAttribArray(GLuint) {}
void glVertexAttribDivisor(GLuint, GLuint) {}
GLenum glGetError() { return GL_NO_ERROR; }
void glUniform1f(GLint, GLfloat) {}
void glUniform1i(GLint, GLint) {}
void glUniform2f(GLint, GLfloat, GLfloat) {}
void glUniform3f(GLint, GLfloat, GLfloat, GLfloat) {}
void glUniform4f(GLint loc, GLfloat x, GLfloat y, GLfloat z, GLfloat w) {
  rec::Ev e{6};
  e.count = loc;
  e.a = x; e.b = y; e.c = z; e.d = w;
  rec::events.push_back(e);
}
void glUniformMatrix4fv(GLint, GLsizei, GLboolean, const GLfloat*) {}
GLint glGetUniformLocation(GLuint, const GLchar*) { return 0; }
void glActiveTexture(GLenum) {}
void glDisable(GLenum) {}
void glEnable(GLenum) {}
void glDepthMask(GLboolean) {}
void glBlendFunc(GLenum, GLenum) {}

#include "app/src/main/cpp/gl_stats.h"
#include "app/src/main/cpp/gfx.h"
#include "gameplay/forge_boss_models.h"

namespace {
std::size_t uploadedBytes(std::size_t from) {
  std::size_t n = 0;
  for (std::size_t i = from; i < rec::events.size(); i++)
    if (rec::events[i].kind == 4 || rec::events[i].kind == 5) n += rec::events[i].bytes;
  return n;
}
int draws(std::size_t from, unsigned vao) {
  int n = 0;
  for (std::size_t i = from; i < rec::events.size(); i++)
    if (rec::events[i].kind == 0 && rec::events[i].vao == vao) n++;
  return n;
}
ramen::ForgeBossFrame frameOf(ramen::BossId id, ramen::BossState st, int ticks, float flash = 0) {
  ramen::ForgeBossFrame f;
  require(ramen::forgeBossFrame(id, 0, 0, st, ticks, flash, 1.5f, 0.f, -2.f, f), "boss frame resolves");
  return f;
}
}  // namespace

int main() {
  using namespace ramen;
  auto stream = std::make_unique<VertexStream>();
  auto g = std::make_unique<GpuScene>();
  stream->initialize();
  g->stream = stream.get();
  // Location 0 from the stub: every uniform "exists".
  g->morphLocations[0] = g->morphLocations[1] = {0, 0, 0, 0};
  const auto frame = [&] { stream->end(); stream->begin(); g->beginFrame(); g->uploadBytes = 0; rec::events.clear(); };
  frame();

  // ---- 1. Not ready: refused, nothing queued, nothing uploaded ----
  require(kKindForgeMorph != kKindSeatBatch && kKindForgeMorph != kKindBoss && !isActorKind(kKindForgeMorph) &&
              !isDistrictKind(kKindForgeMorph) && !isNpcKind(kKindForgeMorph) && kKindForgeMorph != kKindEggs,
          "the morph kind collides with no other command kind");
  const auto idle0 = frameOf(BossId::KettleWarden, BossState::Approach, 0);
  require(!g->forgeMorph(idle0), "not ready: the caller draws the CPU model");
  require(stream->commandCount == 0 && uploadedBytes(0) == 0 && g->uploadBytes == 0, "not ready: nothing queued or uploaded");

  // ---- 2. First frame: base once, two keyframes, one command ----
  g->morphReady = true;
  const auto* kettle = forgeMorphAsset(forgeBossAssetIndex(BossId::KettleWarden, 0));
  const std::size_t verts = kettle->engineVertices;
  const std::size_t base = verts * sizeof(GpuScene::GpuVertex), key = verts * kForgeMorphKeyStride;
  require(idle0.fa != idle0.fb, "tick 0 of the idle loop blends two keyframes");
  require(g->forgeMorph(idle0), "ready: the morph is queued");
  require(g->uploadBytes == base + 2 * key && uploadedBytes(0) == base + 2 * key, "first frame uploads the base and two keyframes");
  require(stream->commandCount == 1, "one command for the whole boss");
  const auto& c = stream->commands[0];
  require(c.kind == kKindForgeMorph && c.count == static_cast<GLsizei>(verts), "command draws every engine vertex");
  require(c.r == 1.5f && c.g == 0.f && c.b == -2.f && c.a == idle0.w && c.d == 0.f, "payload: placement, weight, flash");
  require(int(c.e) == idle0.fa && int(c.f) == idle0.fb, "payload: the two keyframes");
  std::size_t at = rec::events.size();
  stream->replayDepth(GpuScene::issueDepth);
  require(draws(at, g->morphVao) == 1, "the shadow pass draws the morph (posed shadow)");
  at = rec::events.size();
  stream->draw();
  require(draws(at, g->morphVao) == 1, "the colour pass draws the morph from its VAO");
  bool sawPose = false;
  for (std::size_t i = at; i < rec::events.size(); i++)
    if (rec::events[i].kind == 6 && rec::events[i].a == 1.5f && rec::events[i].c == -2.f && rec::events[i].d == idle0.w) sawPose = true;
  require(sawPose, "the draw sets placement and weight");
  require(g->uploadBytes == base + 2 * key, "drawing uploads no boss vertices (the stream carries none)");

  // ---- 3. Resident keyframes: zero bytes per frame ----
  frame();
  const auto idle1 = frameOf(BossId::KettleWarden, BossState::Approach, 1);
  require(idle1.fa == idle0.fa && idle1.fb == idle0.fb && idle1.w > idle0.w, "tick 1 blends the same keyframes");
  require(g->forgeMorph(idle1) && g->uploadBytes == 0 && uploadedBytes(0) == 0, "a resident frame uploads nothing");
  stream->draw();

  // ---- 4. A whole idle loop uploads each keyframe once; the next loop nothing ----
  const int idleFrames = kettle->clips[0].frames;
  const int loopTicks = static_cast<int>(kettle->clips[0].duration * 60.f + .5f);
  std::size_t loopBytes = 0;
  for (int t = 2; t < 2 + loopTicks; t++) {
    frame();
    require(g->forgeMorph(frameOf(BossId::KettleWarden, BossState::Approach, t)), "idle frame queues");
    loopBytes += g->uploadBytes;
    stream->draw();
  }
  require(loopBytes == static_cast<std::size_t>(idleFrames - 2) * key, "first idle loop uploads each remaining keyframe exactly once");
  std::size_t secondLoop = 0;
  for (int t = 2 + loopTicks; t < 2 + 2 * loopTicks; t++) {
    frame();
    require(g->forgeMorph(frameOf(BossId::KettleWarden, BossState::Approach, t)), "idle frame queues");
    secondLoop += g->uploadBytes;
    stream->draw();
  }
  require(secondLoop == 0, "steady state: an idle boss uploads 0 bytes per frame");

  // ---- 5. An attack clip loads its own keyframes once, with hit flash ----
  frame();
  const auto tele = frameOf(BossId::KettleWarden, BossState::Telegraph, 30, .6f);
  require(tele.fa >= idleFrames, "attack keyframes follow the idle clip");
  require(g->forgeMorph(tele) && g->uploadBytes == (tele.fa == tele.fb ? 1 : 2) * key, "attack keyframes upload on first use");
  require(stream->commands[0].d == .6f, "hit flash rides the command");
  stream->draw();
  frame();
  require(g->forgeMorph(tele) && g->uploadBytes == 0, "and are resident afterwards");
  stream->draw();

  // ---- 6. Asset switch: queued draws drain before buffers are re-specified ----
  frame();
  require(g->forgeMorph(frameOf(BossId::KettleWarden, BossState::Approach, 0)), "kettle queued");
  const auto chalk = frameOf(BossId::ChalkComb, BossState::Approach, 0);
  const auto* chalkData = forgeMorphAsset(forgeBossAssetIndex(BossId::ChalkComb, 0));
  const std::size_t chalkBase = chalkData->engineVertices * sizeof(GpuScene::GpuVertex), chalkKey = chalkData->engineVertices * kForgeMorphKeyStride;
  require(g->forgeMorph(chalk), "a different boss queues");
  std::size_t firstDraw = rec::events.size(), firstUpload = rec::events.size();
  for (std::size_t i = 0; i < rec::events.size(); i++) {
    if (rec::events[i].kind == 0 && firstDraw == rec::events.size()) firstDraw = i;
    if (rec::events[i].kind == 4 && firstUpload == rec::events.size()) firstUpload = i;
  }
  require(firstDraw < firstUpload, "the queued kettle drew before the base was re-specified");
  require(g->uploadBytes == chalkBase + 2 * chalkKey, "switch uploads the new base and its two keyframes");
  require(stream->commandCount == 1 && stream->commands[0].count == static_cast<GLsizei>(chalkData->engineVertices), "only the new boss remains queued");
  stream->draw();
  frame();
  require(g->forgeMorph(chalk) && g->uploadBytes == 0, "the new boss is resident on its next frame");
  stream->draw();

  // ---- 7. Malformed frames are refused (the caller falls back) ----
  frame();
  auto bad = chalk;
  bad.fb = chalkData->frames;
  require(!g->forgeMorph(bad) && stream->commandCount == 0, "out-of-range keyframe refused");
  bad = chalk;
  bad.data = nullptr;
  require(!g->forgeMorph(bad) && stream->commandCount == 0, "missing data refused");

  std::printf("forge_morph_gpu checks=%d PASS; idle loop %zu KiB once, then 0 B/frame (was %zu KiB/frame streamed)\n", checks,
              loopBytes / 1024, base / 1024);
  return 0;
}
