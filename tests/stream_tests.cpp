// Fake-GL contract test. This verifies CPU ownership/ordering, not GPU behavior.
#include "app/src/main/cpp/stream.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <vector>
static int checks, uploads, allocations, draws;
static unsigned bound, nextID = 1, syncAt;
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
  std::vector<unsigned char> full(size_t(s->capacity), 17);
  auto first = s->upload(full.data(), s->capacity);
  s->queue(draw, nullptr, first, 1, 17);
  unsigned char value = 19;
  auto offset = s->upload(&value, 1);
  require(s->wraps == 1);
  s->queue(draw, nullptr, offset, 1, 19);
  s->draw();
  s->end();
  require(draws == 42);
  bool rejected = false;
  try {
    s->upload(full.data(), s->capacity + 1);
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
  // Simulate old EGL context destruction before new IDs are assigned.
  nextID = 1;
  s->initialize();
  require(s->cursor == 0 && s->commandCount == 0);
  for (auto f : s->fences)
    require(f == nullptr);
  std::cout << checks << " stream contract checks passed\n";
}
