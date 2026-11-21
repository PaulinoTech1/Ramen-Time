// Fake-GL contract test. This verifies CPU ownership/ordering, not GPU behavior.
#include "app/src/main/cpp/stream.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>
static int checks, uploads, allocations, draws;
static unsigned bound, nextID = 1, syncAt;
static GLintptr lastSubOffset = -1;
static GLsizeiptr lastSubSize = -1;
static FakeSync syncs[32];
static std::vector<unsigned char> stores[16];
static void require(bool v) {
  ++checks;
  if (!v)
    std::abort();
}
void glGenBuffers(GLsizei n, GLuint *ids) {
  while (n--)
    *ids++ = nextID++;
}
void glBindBuffer(GLenum, GLuint id) {
  require(id < 16);
  bound = id;
}
void glBufferData(GLenum, GLsizeiptr size, const void *data, GLenum) {
  ++allocations;
  stores[bound].assign(size, 0);
  if (data)
    std::memcpy(stores[bound].data(), data, size);
}
void glBufferSubData(GLenum, GLintptr offset, GLsizeiptr size, const void *data) {
  require(offset >= 0 && size >= 0 && size_t(offset + size) <= stores[bound].size());
  std::memcpy(stores[bound].data() + offset, data, size);
  ++uploads;
  lastSubOffset = offset;
  lastSubSize = size;
}
GLenum glClientWaitSync(GLsync sync, GLbitfield flags, GLuint64 timeout) {
  require(flags == 0 && timeout == 0);
  return sync->ready ? GL_ALREADY_SIGNALED : GL_TIMEOUT_EXPIRED;
}
void glDeleteSync(GLsync) {}
GLsync glFenceSync(GLenum, GLbitfield) {
  require(syncAt < 32);
  return &syncs[syncAt++];
}
static void draw(void *, const ramen::VertexStream::Command &c) {
  require(stores[bound][size_t(c.offset)] == static_cast<unsigned char>(c.kind));
  ++draws;
}
int main() {
  auto s = std::make_unique<ramen::VertexStream>();
  s->initialize();
  require(allocations == 3);
  for (int frame = 0; frame < 4; frame++) {
    s->begin();
    int old = uploads;
    for (int n = 0; n < 10; n++) {
      unsigned char value = static_cast<unsigned char>(n);
      auto offset = s->upload(&value, 1);
      require(offset % 16 == 0);
      s->queue(draw, nullptr, offset, 1, n);
    }
    require(uploads == old);
    s->draw();
    require(uploads == old + 1);
    s->end();
  }
  require(draws == 40 && s->orphans == 1);
  s->begin();
  std::vector<unsigned char> wrapFull(size_t(s->capacity), 17);
  auto wrapFirst = s->upload(wrapFull.data(), s->capacity);
  s->queue(draw, nullptr, wrapFirst, 1, 17);
  unsigned char wrapValue = 19;
  auto wrapOffset = s->upload(&wrapValue, 1);
  require(s->wraps == 1);
  s->queue(draw, nullptr, wrapOffset, 1, 19);
  s->draw();
  s->end();
  require(draws == 42);
  bool rejected = false;
  try {
    s->upload(wrapFull.data(), s->capacity + 1);
  } catch (const std::runtime_error &) {
    rejected = true;
  }
  require(rejected);
  s->begin();
  for (int i = 0; i < 2050; i++) {
    unsigned char v = 3;
    auto at = s->upload(&v, 1);
    s->queue(draw, nullptr, at, 1, 3);
  }
  s->draw();
  s->end();
  require(draws == 2092);
  // Engine Round 2, Finding 2: replayDepth + draw uploads the staged
  // range exactly once. The depth pass uploads [0, cursor); the color
  // pass consumes the same uploaded range and uploads nothing new.
  s->begin();
  require(s->uploaded == 0);
  {
    const int oldUploads = uploads;
    const int oldDraws = draws;
    for (int n = 0; n < 10; n++) {
      unsigned char value = static_cast<unsigned char>(n);
      auto offset = s->upload(&value, 1);
      s->queue(draw, nullptr, offset, 1, n);
    }
    const auto staged = s->cursor;
    s->replayDepth(draw);
    require(uploads == oldUploads + 1);
    require(lastSubOffset == 0 && lastSubSize == staged);
    require(draws == oldDraws + 10);
    require(s->uploaded == staged);
    s->draw();
    require(uploads == oldUploads + 1);
    require(draws == oldDraws + 20);
    require(s->commandCount == 0);
  }
  s->end();
  // Bytes staged after the depth pass upload as a tail only, without
  // re-uploading or clobbering the range the depth pass already sent.
  s->begin();
  {
    const int oldUploads = uploads;
    unsigned char a = 7;
    auto o1 = s->upload(&a, 1);
    s->queue(draw, nullptr, o1, 1, 7);
    s->replayDepth(draw);
    require(uploads == oldUploads + 1);
    const auto watermark = s->uploaded;
    require(watermark == s->cursor);
    unsigned char b = 9;
    auto o2 = s->upload(&b, 1);
    s->queue(draw, nullptr, o2, 1, 9);
    s->draw();
    require(uploads == oldUploads + 2);
    require(lastSubOffset == watermark && lastSubSize == s->cursor - watermark);
    require(stores[bound][size_t(o1)] == 7 && stores[bound][size_t(o2)] == 9);
  }
  s->end();
  // A second replay uploads nothing, and replay never consumes the queue.
  s->begin();
  {
    const int oldUploads = uploads;
    unsigned char v = 5;
    auto at = s->upload(&v, 1);
    s->queue(draw, nullptr, at, 1, 5);
    s->replayDepth(draw);
    s->replayDepth(draw);
    require(uploads == oldUploads + 1);
    require(s->commandCount == 1u);
    s->draw();
    require(uploads == oldUploads + 1);
    require(s->commandCount == 0u);
  }
  s->end();
  // An empty frame uploads nothing in either pass.
  s->begin();
  {
    const int oldUploads = uploads;
    s->replayDepth(draw);
    s->draw();
    require(uploads == oldUploads);
  }
  s->end();
  // A drain resets the watermark with the cursor: the orphaned buffer
  // holds nothing, so the next draw re-uploads from offset 0.
  s->begin();
  {
    std::vector<unsigned char> full(size_t(s->capacity), 17);
    auto first = s->upload(full.data(), s->capacity);
    s->queue(draw, nullptr, first, 1, 17);
    s->replayDepth(draw);
    require(s->uploaded == s->capacity);
    const unsigned wrapsBefore = s->wraps;
    const int uploadsBefore = uploads;
    unsigned char value = 19;
    auto offset = s->upload(&value, 1);
    require(s->wraps == wrapsBefore + 1);
    require(s->uploaded == 0 && s->cursor == 16);
    require(uploads == uploadsBefore);
    s->queue(draw, nullptr, offset, 1, 19);
    s->draw();
    require(uploads == uploadsBefore + 1);
    require(lastSubOffset == 0 && lastSubSize == 16);
  }
  s->end();
  // Simulate old EGL context destruction before new IDs are assigned.
  nextID = 1;
  s->initialize();
  require(s->cursor == 0 && s->commandCount == 0 && s->uploaded == 0);
  for (auto f : s->fences)
    require(f == nullptr);
  std::cout << checks << " stream contract checks passed\n";
}
