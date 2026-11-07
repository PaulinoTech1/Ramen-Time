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
HP), and i+1 white number markers (which identify each player
independently of colour). A downed player is a low body plus a white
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

Not yet built. M9 replaces the market-hall, district, and counter
`box()` compositions with model-based environment geometry. M10 replaces
the per-face shades with a light model computed from the vertex normals
(a directional light plus ambient); the normals are already carried by
every mesh for exactly this.

## Known gaps

- The `drawMesh`/`drawModel` renderer code and the player/chicken draw
  call sites are UNVERIFIED on device until Boss builds on the Pixel
  (the mesh and model data are host-tested; the GL calls are stub-checked
  for syntax and chunking only).
- No textures, no normal maps, no shadows beyond the existing ground
  shadow ring. The procedural pipeline is the documented placeholder.
