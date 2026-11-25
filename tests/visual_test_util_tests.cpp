// Template suite for the shared visual-test helper (tests/visual_test_util.h).
// Verifies the helper itself against synthetic Models built in this file,
// so the helper stands alone: no other visual stream's code is needed.
// Conventions follow tests/geno_tests.cpp: a require() counter, exit(1)
// on the first failure, and a "<runner>: N checks passed" summary line.
// No em dashes in this file by convention.
#include <iostream>
#include <string>
#include <vector>
#include "visual_test_util.h"

static int checks{};
static void require(bool ok, const char* what) {
  checks++;
  if (!ok) { std::cout << "FAIL: " << what << "\n"; std::exit(1); }
}
using namespace ramen;
using namespace ramen::visual_test;

// One box part (12 triangles) in the given colour.
static Model oneBox(float r, float g, float b) {
  Model m;
  m.parts.push_back(ModelPart{boxMesh(0.5f, 0.5f, 0.5f), r, g, b});
  return m;
}
// One sphere part (8x12 segments, 192 triangles) in the given colour.
static Model oneSphere(float r, float g, float b) {
  Model m;
  m.parts.push_back(ModelPart{sphereMesh(1.f, 8, 12), r, g, b});
  return m;
}

int main() {
  // Triangle counting follows the mesh builders: box 12, sphere 192.
  {
    require(modelTriangles(oneBox(1.f, 0.f, 0.f)) == 12, "one box part is 12 triangles");
    require(modelTriangles(oneSphere(1.f, 0.f, 0.f)) == 192, "8x12 sphere is 192 triangles");
    Model both = mergeModels(oneBox(1.f, 0.f, 0.f), oneSphere(0.f, 1.f, 0.f));
    require(modelTriangles(both) == 204, "merged model counts both parts");
    require(modelTriangles(Model{}) == 0, "empty model is 0 triangles");
  }
  // Budget: part count, triangle count, mesh validity, colour range.
  {
    require(assertModelWithinBudget(oneBox(0.8f, 0.2f, 0.2f), 12, 1), "box fits a 12 triangle, 1 part budget");
    require(assertModelWithinBudget(oneBox(0.8f, 0.2f, 0.2f), 100, 4), "box fits a generous budget");
    require(!assertModelWithinBudget(oneBox(0.8f, 0.2f, 0.2f), 11, 1), "box fails an 11 triangle budget");
    require(!assertModelWithinBudget(oneBox(0.8f, 0.2f, 0.2f), 12, 0), "box fails a 0 part budget");
    require(assertModelWithinBudget(Model{}, 0, 0), "empty model fits a zero budget");
    require(!assertModelWithinBudget(oneSphere(0.2f, 0.2f, 0.8f), 100, 1), "sphere fails a 100 triangle budget");
    require(assertModelWithinBudget(oneSphere(0.2f, 0.2f, 0.8f), 192, 1), "sphere fits its exact 192 triangle budget");
    // A part whose mesh is not a multiple of 3 vertices is invalid.
    Model broken = oneBox(0.5f, 0.5f, 0.5f);
    broken.parts[0].mesh.vertices.pop_back();
    require(!assertModelWithinBudget(broken, 100, 4), "mesh with a dangling vertex fails the budget check");
    // A part with a zero-length normal is invalid.
    Model flat = oneBox(0.5f, 0.5f, 0.5f);
    flat.parts[0].mesh.vertices[0].nx = 0.f;
    flat.parts[0].mesh.vertices[0].ny = 0.f;
    flat.parts[0].mesh.vertices[0].nz = 0.f;
    require(!assertModelWithinBudget(flat, 100, 4), "mesh with a zero normal fails the budget check");
    // A part colour outside [0,1] fails.
    require(!assertModelWithinBudget(oneBox(1.5f, 0.2f, 0.2f), 100, 4), "colour above 1 fails the budget check");
    require(!assertModelWithinBudget(oneBox(0.2f, -0.1f, 0.2f), 100, 4), "colour below 0 fails the budget check");
  }
  // Trigger clearance: strictly inside the radius fails, on it passes.
  {
    const std::vector<Vec2> triggers{{0.f, 0.f}, {5.f, -2.f}};
    require(!assertNoPropInTrigger({{0.f, 0.f}}, triggers), "prop on a trigger fails");
    require(!assertNoPropInTrigger({{1.9f, 0.f}}, triggers), "prop 1.9 from a trigger fails");
    require(assertNoPropInTrigger({{2.f, 0.f}}, triggers), "prop exactly on the radius-2 boundary passes");
    require(assertNoPropInTrigger({{2.5f, 0.f}}, triggers), "prop 2.5 from a trigger passes");
    require(!assertNoPropInTrigger({{5.f, -0.5f}}, triggers), "prop near the second trigger fails");
    require(assertNoPropInTrigger({{0.f, 0.f}}, {}), "no triggers means no trigger violation");
    require(assertNoPropInTrigger({}, triggers), "no props means no trigger violation");
    require(!assertNoPropInTrigger({{3.f, 0.f}}, triggers, 4.f), "a stricter radius catches a prop at 3.0");
    require(assertNoPropInTrigger({{3.f, 0.f}}, triggers, 2.f), "the same prop passes the default radius");
  }
  // Gate clearance against the standard gates (-6.5,0), (6.5,0),
  // (0,-6.1), (0,6.1), plus the explicit-gates overload.
  {
    require(!assertClearOfGates({{6.5f, 0.f}}), "prop on the east gate fails");
    require(!assertClearOfGates({{-6.5f, 0.f}}), "prop on the west gate fails");
    require(!assertClearOfGates({{0.f, 6.1f}}), "prop on the south gate fails");
    require(!assertClearOfGates({{0.f, -6.1f}}), "prop on the north gate fails");
    require(!assertClearOfGates({{6.29f, 0.f}}), "prop 0.29 from a gate fails");
    require(assertClearOfGates({{6.2f, 0.f}}), "prop exactly 0.3 from a gate passes");
    require(assertClearOfGates({{0.f, 0.f}}), "prop at the centre passes");
    require(assertClearOfGates({{0.f, 3.4f}}), "prop 0.4 from the south gate passes");
    const std::vector<Vec2> customGates{{1.f, 1.f}};
    require(!assertClearOfGates({{1.f, 1.f}}, customGates), "prop on a custom gate fails");
    require(assertClearOfGates({{1.4f, 1.f}}, customGates), "prop 0.4 from a custom gate passes");
    require(assertClearOfGates({}, customGates), "no props means no gate violation");
  }
  // Palette distinction: same colour multiset fails, any difference passes.
  {
    require(assertDistinctPalettes({oneBox(0.8f, 0.2f, 0.2f), oneBox(0.2f, 0.2f, 0.8f)}), "red and blue models are distinct");
    require(!assertDistinctPalettes({oneBox(0.8f, 0.2f, 0.2f), oneBox(0.8f, 0.2f, 0.2f)}), "two identical red models are not distinct");
    Model redBlue = mergeModels(oneBox(0.8f, 0.2f, 0.2f), oneBox(0.2f, 0.2f, 0.8f));
    Model blueRed = mergeModels(oneBox(0.2f, 0.2f, 0.8f), oneBox(0.8f, 0.2f, 0.2f));
    require(!assertDistinctPalettes({redBlue, blueRed}), "same colours in a different part order are not distinct");
    Model twoRed = mergeModels(oneBox(0.8f, 0.2f, 0.2f), oneBox(0.8f, 0.2f, 0.2f));
    require(assertDistinctPalettes({oneBox(0.8f, 0.2f, 0.2f), twoRed}), "one red part versus two red parts is distinct");
    require(assertDistinctPalettes({oneBox(0.8f, 0.2f, 0.2f)}), "a single model is trivially distinct");
    require(assertDistinctPalettes({}), "an empty model list is trivially distinct");
    require(assertDistinctPalettes({oneBox(0.8f, 0.2f, 0.2f), oneBox(0.2f, 0.8f, 0.2f), oneBox(0.2f, 0.2f, 0.8f)}), "three different palettes are distinct");
  }
  // Determinism: a fixed builder passes, a builder that changes between
  // calls fails, whether it changes colour or part count.
  {
    require(assertDeterministic([] { return oneBox(0.8f, 0.2f, 0.2f); }), "fixed builder is deterministic");
    require(assertDeterministic([] { return mergeModels(oneBox(0.8f, 0.2f, 0.2f), oneSphere(0.2f, 0.2f, 0.8f)); }), "fixed two-part builder is deterministic");
    int calls = 0;
    require(!assertDeterministic([&calls] {
      calls++;
      return oneBox(0.8f, calls == 1 ? 0.2f : 0.9f, 0.2f);
    }), "builder that changes colour between calls is not deterministic");
    int counted = 0;
    require(!assertDeterministic([&counted] {
      counted++;
      Model m = oneBox(0.8f, 0.2f, 0.2f);
      if (counted > 1) m.parts.push_back(ModelPart{boxMesh(0.2f, 0.2f, 0.2f), 0.2f, 0.2f, 0.8f});
      return m;
    }), "builder that adds a part on the second call is not deterministic");
  }
  // sameModel: identical builds match, any change breaks the match.
  {
    require(sameModel(oneBox(0.8f, 0.2f, 0.2f), oneBox(0.8f, 0.2f, 0.2f)), "identical models match");
    require(!sameModel(oneBox(0.8f, 0.2f, 0.2f), oneBox(0.8f, 0.2f, 0.9f)), "a colour change breaks the match");
    require(!sameModel(oneBox(0.8f, 0.2f, 0.2f), oneSphere(0.8f, 0.2f, 0.2f)), "a mesh change breaks the match");
    Model moved = oneBox(0.8f, 0.2f, 0.2f);
    moved.parts[0].mesh.vertices[0].x += 0.01f;
    require(!sameModel(oneBox(0.8f, 0.2f, 0.2f), moved), "a vertex move breaks the match");
    Model retextured = oneBox(0.8f, 0.2f, 0.2f);
    retextured.parts[0].textureSlot = 3;
    require(!sameModel(oneBox(0.8f, 0.2f, 0.2f), retextured), "a texture slot change breaks the match");
  }
  std::cout << "visual-test-util: " << checks << " checks passed\n";
  return 0;
}
