# Visual Overhaul: Meshes, Models, Environment, Lighting

The visual overhaul (Cinematic Combat and Visual Overhaul, M6-M10,
Sections 17-20). This is a DOCUMENTED PLACEHOLDER for the art pass, not
a finished art pass: every mesh is generated in code from primitives,
never loaded from an asset, so the game stays offline-first and ~5 MB.
Stylized, never photorealistic.

## Files

- `gameplay/mesh.h` — `Mesh`, `MeshVertex`, the builders (box, sphere,
  cylinder, cone), transforms, merge, bounds, `Model`.
- `gameplay/models.h` — `buildPlayerModel`, `buildChickenModel`, the
  phase colours.
- `app/src/main/cpp/native.cpp` — `drawMesh`, `drawModel`, and the
  player/chicken draw calls.
- Tests: `tests/mesh_tests.cpp` (22 checks), `tests/models_tests.cpp`
  (32 checks).

## The mesh pipeline (M6)

A `Mesh` is a triangle list. A vertex carries a position, a unit normal
(for the M10 lighting model), and a shade. The builders:

| Builder | Vertices | Notes |
|---|---|---|
| `boxMesh(hx, hy, hz)` | 36 | face normals; the shades reproduce the current `box()` face shades exactly |
| `sphereMesh(r, lat, lon)` | lat*lon*6 | radial normals; flat shade 1 (M10 shades it from the normal) |
| `cylinderMesh(r, h, seg)` | seg*12 | side + caps |
| `coneMesh(r, h, seg)` | seg*6 | side + base |

`transformMesh` translates, rotates about Y, and scales (the normal
rotates with the mesh). `mergeMeshes` concatenates. A `Model` is a list
of mesh parts, each with its own colour. `drawMesh` projects the mesh
through the same oblique projection and camera frame as `box()`, in
1024-vertex chunks that fit the VBO (34,560 floats). `drawModel` draws
each part.

## Player models (M7)

`buildPlayerModel(i, p, ticks)` reproduces the current player visuals
part for part (same positions, sizes, and colours), plus a spherical
head (not a box) and a small walk bob while the player moves. Parts:
body (player colour, dimmed when disconnected), head (skin-toned
sphere), feet, held egg (along the facing direction), poison indicator,
revive progress, charge progress, dodge ghost, health bar (red under 35
HP), and the player's number as a 7-segment glyph in the player colour
on a dark plate (which identifies each player independently of colour). A downed player is a low body plus a white
cross.

## Golden Chicken models (M8)

`buildChickenModel(boss, targetHealth, ticks)` reproduces the current
chicken visuals part for part, plus a spherical body and head, a cone
crest, and a wind-up pose while telegraphing (wings raise 0.3, head dips
0.15). Parts: body (phase colour), head, beak, eyes, crest, tail, wings
(the flap is a sine on the tick; Poltriumph does not flap), health bar.
Phase colours: golden (phase 1), black flames (phase 2, plus six
orbiting flame parts), green (phase 3). Self-stunned stars (three yellow
boxes) appear when self-stunned. The ground shadow ring, the telegraph
rings, and the farewell (ordinary) chicken stay as `box()` calls in
native.cpp: they are markers and post-fight animation, not the model.

## Environment (M9) and lighting (M10)

M9 converts the market hall and the ramen counter to models:
`buildMarketHallModel(wet, tileWet)` (floor, wet sheen and puddles,
24 checker tiles, back wall, four stalls) and `buildCounterModel(r,
presence)` (counter, menu board, ticket machine, seated diners with
fullness bars and food trays). Both reproduce the current `box()`
compositions part for part, and both are wired into native.cpp
(`drawMarketHall`, `drawCounter`). The district (`drawDistrict`) stays as
`box()` calls: it is deeply session-dependent (details, LOD chunks,
gates, NPCs, walkers, the winter cat), and converting it is a larger
native.cpp rewrite than fits this milestone without a compile check; the
pattern here is the one to follow for it.

M10 replaces the per-face shades with a light model computed from the
vertex normals. The light is directional (from above, slightly from +x
and +z) plus ambient: shade = 0.6 + 0.4 * max(0, dot(normal, toLight)).
The six axis-aligned box faces land within 0.1 of the old fixed shades,
so the look is preserved, and curved surfaces (the chicken body, the
player heads, the spheres) now shade smoothly instead of flat. The
vertex's stored shade is a material multiplier (1 for every builder
today); `drawMesh` multiplies it by the light. `litShade` and
`kDefaultLight` live in `gameplay/mesh.h`; the light is verified by
`tests/mesh_tests.cpp` (28 checks).

## Known gaps

- The `drawMesh`/`drawModel` renderer code and the player/chicken/environment draw
  call sites are UNVERIFIED on device until Boss builds on the Pixel
  (the mesh, model, and environment data are host-tested; the GL calls are stub-checked
  for syntax and chunking only).
- The district (`drawDistrict`) is still drawn with `box()` calls (see
  M9 above).
- No textures, no normal maps, no shadows beyond the existing ground
  shadow ring. The procedural pipeline is the documented placeholder.
