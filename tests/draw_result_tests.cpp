// drawModel(expression) in native.cpp must not deep-copy a Model that already
// exists (gameplay/draw_result.h). native.cpp is Android-only, so this test
// checks two things on the host:
//  1. its drawModel macro and drawBuilt binding are, word for word, the ones
//     exercised below, and
//  2. that form draws an lvalue in place, a built value once, and never keeps
//     a reference to a temporary.
#include "gameplay/draw_result.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

namespace {
long checks = 0;
void require(bool v, const char *what) {
  ++checks;
  if (!v) { std::cerr << "draw result assertion failed: " << what << "\n"; std::exit(1); }
}

int copies = 0, moves = 0, destroyed = 0;
struct Counted {
  std::vector<int> parts{1, 2, 3};
  Counted() = default;
  Counted(const Counted &o) : parts(o.parts) { ++copies; }
  Counted(Counted &&o) noexcept : parts(std::move(o.parts)) { ++moves; }
  ~Counted() { ++destroyed; }
};
struct Holder { Counted model; };

const Counted *drawnAt = nullptr;
int destroyedBeforeDraw = -1;
// Recorded at draw time: drawBuilt's local is gone once drawBuilt returns,
// so reading drawnAt after the call would dereference a dead object.
size_t drawnParts = 0;
void drawCounted(const Counted &m) { drawnAt = &m; destroyedBeforeDraw = destroyed; drawnParts = m.parts.size(); }

// The same binding as native.cpp's drawBuilt.
template<class Builder> void drawBuilt(Builder make) {
  decltype(auto) model = make();
  drawCounted(model);
}
// The same macro as native.cpp, under a test name.
#define drawModelUnderTest(expression) drawBuilt([&]()->ramen::DrawResult<decltype((expression))>{ return (expression); })

Counted build() { return Counted{}; }
const Counted &cachedStatic() { static Counted c; return c; }
Holder makeHolder() { return Holder{}; }

void reset() { copies = moves = 0; destroyed = 0; drawnAt = nullptr; destroyedBeforeDraw = -1; drawnParts = 0; }

std::string repoRoot() {
  std::string f = __FILE__;
  for (int up = 0; up < 2; up++) { const auto at = f.find_last_of("/\\"); f = at == std::string::npos ? std::string() : f.substr(0, at); }
  return f.empty() ? std::string(".") : f;
}
std::string readFile(const std::string &path) {
  std::ifstream in(path, std::ios::binary);
  std::stringstream ss; ss << in.rdbuf();
  return ss.str();
}
} // namespace

int main() {
  static_assert(std::is_same_v<ramen::DrawResult<Counted &>, Counted &>);
  static_assert(std::is_same_v<ramen::DrawResult<const Counted &>, const Counted &>);
  static_assert(std::is_same_v<ramen::DrawResult<Counted>, Counted>);
  static_assert(std::is_same_v<ramen::DrawResult<Counted &&>, Counted>);
  static_assert(std::is_same_v<ramen::DrawResult<const Counted &&>, Counted>);

  // --- native.cpp still uses exactly this form ---
  const std::string native = readFile(repoRoot() + "/app/src/main/cpp/native.cpp");
  require(!native.empty(), "native.cpp is readable");
  require(native.find("#define drawModel(expression) drawBuilt([&]()->ramen::DrawResult<decltype((expression))>{ return (expression); })") != std::string::npos,
          "native.cpp's drawModel macro keeps an existing Model as a reference");
  require(native.find(" decltype(auto) model=make();") != std::string::npos,
          "native.cpp's drawBuilt binds the result without copying it");
  require(native.find("#include \"gameplay/draw_result.h\"") != std::string::npos, "native.cpp includes draw_result.h");

  // --- An existing Model is drawn in place ---
  reset();
  Counted vista;
  drawModelUnderTest(vista);
  require(copies == 0 && moves == 0, "a named Model is drawn without a copy or move");
  require(drawnAt == &vista, "a named Model is drawn from its own storage");

  reset();
  std::vector<Counted> models(3);
  reset();
  drawModelUnderTest(models[1]);
  require(copies == 0 && drawnAt == &models[1], "an element of a model array is drawn in place");

  reset();
  Counted *weather = &vista;
  drawModelUnderTest(*weather);
  require(copies == 0 && drawnAt == &vista, "a dereferenced pointer is drawn in place");

  reset();
  drawModelUnderTest(cachedStatic());
  require(copies == 0 && drawnAt == &cachedStatic(), "a cached Model returned by reference is drawn in place");

  // --- A built Model is made once and drawn ---
  reset();
  drawModelUnderTest(build());
  require(copies == 0, "a freshly built Model is never copied");
  require(destroyedBeforeDraw == 0, "a freshly built Model is still alive when it is drawn");

  // --- A member of a temporary is moved out, never referenced after it dies ---
  reset();
  drawModelUnderTest(makeHolder().model);
  require(copies == 0, "a member of a temporary is not copied");
  require(moves == 1, "a member of a temporary is moved into a value");
  require(destroyedBeforeDraw >= 1, "the temporary holder was gone before the draw, so a reference would have dangled");
  require(drawnAt != nullptr && drawnParts == 3u, "the moved-out Model is intact when drawn");

  // --- The old macro, for contrast: it copied the named Model every time ---
  reset();
  drawBuilt([&]{ return vista; });
  require(copies == 1, "the previous deduced-return lambda copied a named Model (the cost this fixes)");

  std::cout << "draw result tests passed: " << checks << " checks\n";
  return 0;
}
