#pragma once
#include <GLES3/gl3.h>
#include <array>
#include <cstring>
#include <stdexcept>
namespace ramen {
// Three bounded stores. Poll ownership fences once with timeout zero; if the
// driver is still reading every store, orphan one rather than wait on the CPU.
// STORAGE: the staging store below is 4MiB inline, so sizeof(VertexStream) is
// ~4.2MB. Never declare one as a stack local: the Windows default stack is
// 1MB (2MB under mingw) and a stack instance segfaults with
// STATUS_STACK_OVERFLOW (render_cache_tests, 2026-11-15). File scope
// (native.cpp) or heap (std::make_unique, as in stream_tests.cpp) only.
struct VertexStream {
  static constexpr GLsizeiptr capacity = 4 * 1024 * 1024;
  std::array<GLuint, 3> buffers{};
  std::array<GLsync, 3> fences{};
  unsigned current{}, orphans{}, wraps{};
  GLintptr cursor{};
  // Upload watermark (Engine Round 2, Finding 2): staging bytes
  // [0, uploaded) are already present in buffers[current] for this
  // buffer generation. uploaded <= cursor always; both reset
  // together in initialize()/begin()/drain(). draw() and
  // replayDepth() share uploadPending(), so a shadow frame uploads
  // the staged range once and the color pass consumes the same
  // uploaded range.
  GLintptr uploaded{};
  bool enabled{};
  void (*beforeColorDraw)(){}; // runs before any color replay, including a mid-frame drain
  struct Command {
    void (*run)(void *, const Command &);
    void *owner;
    GLintptr offset;
    GLsizei count;
    int kind;
    float r{}, g{}, b{}, a{}, d{};
    float e{}, f{}, h{}; // resident bar fractions (health, charge, revive) for actor kinds
    float i{}; // breath lift for actor kinds (upper-body y only, never limb swing)
  };
  std::array<Command, 2048> commands{};
  size_t commandCount{};
  std::array<unsigned char, capacity> staging{};
  void queue(void (*run)(void *, const Command &), void *owner, GLintptr offset, GLsizei count,
             int kind, float r = 0, float g = 0, float b = 0, float a = 0, float d = 0,
             float e = 1, float f = 1, float h = 1, float i = 0) {
    if (commandCount == commands.size())
      drain();
    commands[commandCount++] = {run, owner, offset, count, kind, r, g, b, a, d, e, f, h, i};
  }
  // Renderer R2 (coalesce): when the last queued command has the same run,
  // owner and kind, carries no payload, and its vertices end exactly at
  // `offset`, grow it by `count` vertices instead of queueing another draw.
  // Only for non-instanced commands of `stride`-byte vertices: the merged
  // draw rasterizes the same primitives, in the same order, with the same
  // state. A drain in between leaves no last command, so nothing merges
  // across one.
  bool extendLast(void (*run)(void *, const Command &), const void *owner, int kind, GLintptr offset,
                  GLsizei count, GLsizeiptr stride) {
    if (!commandCount)
      return false;
    auto &last = commands[commandCount - 1];
    if (last.run != run || last.owner != owner || last.kind != kind)
      return false;
    if (last.r != 0 || last.g != 0 || last.b != 0 || last.a != 0 || last.d != 0)
      return false;
    if (last.offset + GLintptr(last.count) * stride != offset)
      return false;
    last.count += count;
    return true;
  }
  void initialize() {
    buffers = {};
    fences = {};
    current = 0;
    cursor = 0;
    uploaded = 0;
    commandCount = 0;
    orphans = wraps = 0;
    glGenBuffers(3, buffers.data());
    for (auto b : buffers) {
      glBindBuffer(GL_ARRAY_BUFFER, b);
      glBufferData(GL_ARRAY_BUFFER, capacity, nullptr, GL_STREAM_DRAW);
    }
  }
  void begin() {
    unsigned selected = (current + 1) % 3;
    bool found = false;
    for (unsigned n = 0; n < 3; n++) {
      unsigned i = (selected + n) % 3;
      auto result = fences[i] ? glClientWaitSync(fences[i], 0, 0) : GL_ALREADY_SIGNALED;
      if (result == GL_WAIT_FAILED)
        throw std::runtime_error("GL stream fence poll failed");
      if (result == GL_ALREADY_SIGNALED || result == GL_CONDITION_SATISFIED) {
        selected = i;
        found = true;
        break;
      }
    }
    current = selected;
    glBindBuffer(GL_ARRAY_BUFFER, buffers[current]);
    if (!found) {
      glBufferData(GL_ARRAY_BUFFER, capacity, nullptr, GL_STREAM_DRAW);
      ++orphans;
    }
    if (fences[current]) {
      glDeleteSync(fences[current]);
      fences[current] = nullptr;
    }
    cursor = 0;
    uploaded = 0;
    commandCount = 0;
  }
  GLintptr upload(const void *data, GLsizeiptr bytes) {
    if (bytes < 0 || bytes > capacity)
      throw std::runtime_error("GL upload exceeds bounded stream");
    if (commandCount == commands.size() || cursor + bytes > capacity)
      drain();
    const auto offset = cursor;
    if (bytes > 0)
      std::memcpy(staging.data() + cursor, data, bytes);
    cursor = (cursor + bytes + 15) & ~GLintptr(15);
    return offset;
  }
  // Uploads only the staging tail not yet present in the current
  // buffer, then advances the watermark. Called by both draw() and
  // replayDepth(): whichever runs first uploads [0, cursor), and the
  // second uploads only bytes staged after the first (none on the
  // production frame, where all queueing precedes the shadow pass).
  // Safe because nothing writes buffers[current] between the two
  // passes: the depth commands only bind and draw, and the shadow
  // hook's epilogue restores state without touching the buffer.
  void uploadPending() {
    glBindBuffer(GL_ARRAY_BUFFER, buffers[current]);
    if (cursor > uploaded) {
      glBufferSubData(GL_ARRAY_BUFFER, uploaded, cursor - uploaded,
                      staging.data() + uploaded);
      uploaded = cursor;
    }
  }
  void draw() {
    if (beforeColorDraw)
      beforeColorDraw();
    uploadPending();
    for (size_t i = 0; i < commandCount; i++)
      commands[i].run(commands[i].owner, commands[i]);
    commandCount = 0;
  }
  // Depth-only replay for the shadow map (AAA lighting, Phase 1A).
  // Uploads the staged vertices (via the shared uploadPending()
  // watermark, so the color pass does not re-upload them), then runs
  // the depth variant of each queued command WITHOUT clearing the
  // queue: the color pass still runs them via draw(). Commands
  // drained mid-frame by queue()/drain() are already gone and cast no
  // shadow that frame; the drain path is not on the normal frame.
  void replayDepth(void (*depthRun)(void *, const Command &)) {
    uploadPending();
    for (size_t i = 0; i < commandCount; i++)
      depthRun(commands[i].owner, commands[i]);
  }
  // Color replay WITHOUT clearing the queue: the GPU timeline load test
  // (probe launches only) renders the scene pass several times per frame.
  void replayColor() {
    if (beforeColorDraw)
      beforeColorDraw();
    uploadPending();
    for (size_t i = 0; i < commandCount; i++)
      commands[i].run(commands[i].owner, commands[i]);
  }
  void drain() {
    draw();
    glBindBuffer(GL_ARRAY_BUFFER, buffers[current]);
    glBufferData(GL_ARRAY_BUFFER, capacity, nullptr, GL_STREAM_DRAW);
    cursor = 0;
    uploaded = 0;
    ++wraps;
  }
  void end() {
    if (fences[current]) {
      glDeleteSync(fences[current]);
      fences[current] = nullptr;
    }
    fences[current] = glFenceSync(GL_SYNC_GPU_COMMANDS_COMPLETE, 0);
    if (!fences[current])
      throw std::runtime_error("GL stream fence allocation failed");
  }
};
} // namespace ramen
