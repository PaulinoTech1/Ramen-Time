#include "gameplay/box_batch.h"
#include "gameplay/box_instance.h"
#include <cstdlib>
#include <iostream>
using namespace ramen;
static unsigned checks;
static void require(bool b) {
  ++checks;
  if (!b)
    std::abort();
}
int main() {
  constexpr auto cube = indexedCube();
  for (int i = 0; i < 36; i++) {
    auto at = cube.indices[i];
    require(at < 24);
    for (int axis = 0; axis < 3; axis++)
      require(cube.vertices[at * 4 + axis] == kCubeCorners[kCubeFaces[i]][axis]);
    require(cube.vertices[at * 4 + 3] == kCubeShade[i / 6]);
  }
  // Compare all old projected vertices with the shader's compact-instance math.
  for (int test = 0; test < 200; test++) {
    CameraFrame c{};
    c.panX = float(test % 7) - 3;
    c.panZ = float(test % 5) - 2;
    c.offsetY = .1f * float(test % 4);
    const float aspect = .5f + .03f * float(test), half = 6.4f;
    BoxInstance b{float(test % 13) - 6,
                  .1f * float(test % 10),
                  float(test % 17) - 8,
                  .1f + float(test % 3),
                  .5f,
                  .9f,
                  1,
                  .5f,
                  .2f};
    BoxBatch<> batch;
    batch.addBox(b.x, b.y, b.z, b.sx, b.sy, b.sz, b.r, b.g, b.b, c, aspect, half);
    for (int i = 0; i < 36; i++) {
      auto at = cube.indices[i];
      const float x = b.x + cube.vertices[at * 4] * b.sx,
                  y = b.y + cube.vertices[at * 4 + 1] * b.sy,
                  z = b.z + cube.vertices[at * 4 + 2] * b.sz;
      const float projected[] = {(x - c.panX) / (half * aspect),
                                 (y * c.tiltY - (z - c.panZ) * c.tiltZ + c.offsetY) / half,
                                 (-(z - c.panZ) * c.tiltY - y * c.tiltZ) / 20};
      for (int axis = 0; axis < 3; axis++)
        require(std::abs(projected[axis] - batch.vertices[i * 4 + axis]) < .00001f);
    }
    bool anyInside = false;
    for (int i = 0; i < 36; i++)
      if (std::abs(batch.vertices[i * 4]) <= 1 && std::abs(batch.vertices[i * 4 + 1]) <= 1 &&
          std::abs(batch.vertices[i * 4 + 2]) <= 1)
        anyInside = true;
    if (anyInside)
      require(boxVisible(b, c, aspect, half));
  }
  CameraFrame c{};
  require(!boxVisible({1000, 0, 0, 1, 1, 1, 1, 1, 1}, c, 2, 6.4f));
  require(boxVisible({0, 0, 0, 1000, 1, 1000, 1, 1, 1}, c, 2, 6.4f));
  require(boxVisible({0, 0, 0, 0, 0, 0, 1, 1, 1}, c, 2, 6.4f));
  std::cout << checks << " box instance checks passed\n";
}
