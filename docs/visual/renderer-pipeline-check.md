# Renderer pipeline check (c01, 2026-11-10)

Worker c01 verification of the upgraded renderer pipeline in the c01 copy
(base main HEAD 10db7c0f plus the in-flight renderer files). No protected
file was edited. Commands used targeted single-file g++ builds only.

## Verdict: READY FOR INTEGRATION, with two follow-ups

The host-side pipeline is complete and green. The w03 player-model work
compiles unchanged against this copy's mesh.h. Two items must land with or
after integration, neither blocks it because every path fails closed to
the old flat look:

1. `tests/render_cost_tests.cpp` hardcodes the old player-model size. When
   the w03 `models.h` lands, its 900-vertex and 3828-vertex assertions will
   fail until updated to 1620 and 6708 (see section 4). Both new values
   stay inside the 8190-vertex scratch capacity.
2. Atlas texture sampling is live on the GLES path but not yet on the
   Vulkan path (see section 5). Until the Vulkan descriptor plumbing
   lands, textured kit parts render flat there, which is the safe
   fallback, not a break.

Device verification on the Pixel is still outstanding and stays Boss's hand.

## 1. mesh.h: UVs present, ModelPart takes the w03 call

`MeshVertex` fields, in order:

- position: `float x, y, z`
- normal: `float nx, ny, nz` (unit length, enforced by `validMesh`)
- `float shade{1.f}` (material multiplier; the M10 light model supplies
  per-face variation)
- texture coordinates: `float u, v` (0..1 across each primitive face,
  enforced by `validMesh`)

Yes, it has UVs. All four primitive builders emit them: box (planar per
face), sphere (u wraps longitude, v spans pole to pole), cylinder (u wraps
around, v runs up the height), cone (same scheme, apex at mid-u).

`ModelPart` is an aggregate with NO constructor, 7 fields in order:

```cpp
struct ModelPart { Mesh mesh; float r{}, g{}, b{}; float roughness{0.85f}, metalness{0.f}; int textureSlot{-1}; };
```

Defaults reproduce the old flat-colour look exactly: no texture, rough
dielectric. `Model` is a list of parts; `mergeModels`, `modelBounds`,
`transformMesh`, and `mergeMeshes` are present.

## 2. material_kit.h: material params

`KitMaterial { int tex; float rough; float metal; }`, where tex is an
atlas tile index or -1 for flat. Named materials:

- kMatFlat {-1, 0.85, 0.0}, kMatBrick {0, 0.95, 0.0}, kMatStone {1, 0.9, 0.0}
- kMatWood {2, 0.85, 0.0}, kMatSteel {3, 0.5, 0.8}, kMatStainless {3, 0.35, 0.9}
- kMatGround {4, 1.0, 0.0}, kMatWater {5, 0.25, 0.0}, kMatFoliage {6, 1.0, 0.0}
- kMatGlass {7, 0.2, 0.05}

33 builders in `kKitBuilders`, no vehicle names. One combined static model
per area, one cached draw per frame, zero per-frame upload bytes, one GPU
slot (slot 0 of 6). Per-area budgets total 25000 triangles; the kit builds
12652. Pink granite appears only in the fountain basin. No save format
change, RTWORLD stays version 6, no cars anywhere.

## 3. procedural_textures.h: compiles standalone

Standalone TU (include only this header, build the atlas twice, check dims
and determinism, check one tile UV): build exit 0, run exit 0.

Atlas: one 256x256 RGBA8 image, 4x4 grid of 64x64 tiles, 8 tiles used
(Brick 0, Stone 1, Wood 2, Metal 3, Ground 4, Water 5, Foliage 6, Glass 7),
tiles 8..15 spare. Tiles are detail maps (luminance carries structure, the
part base colour carries hue; water and foliage carry their own tint).
Generation is deterministic (coordinate hash, no RNG state), rows written
bottom-up so v=0 is the bottom of the tile as GL sees it. No GL calls in
the header, so the host suite can verify it. `mesh.h` and
`material_kit.h` also pass `-fsyntax-only` (only the expected `#pragma
once in main file` warning).

## 4. render_cost_tests.cpp: 2844 checks passed, exit 0

Command: `g++ -std=c++20 -I . tests/render_cost_tests.cpp -o
/tmp/c01_render_cost_tests`, then run. Build exit 0, run exit 0.

- Output: `render_cost: 2844 checks passed`
- Demo: 2528 triangles, 7584 vertices, inside the 8190-vertex scratch
- Ten area kits total 12652 triangles, under the 25000 budget; heaviest
  area kit 6228 vertices, 373680 static bytes once per GL context
- `LitVertex` is 15 floats, 60 bytes (`gameplay/visuals.h` packs position,
  normal, colour, shade, UV, texSlot, roughness, metalness)
- Flat-path preservation asserted: player, hall, counter, dress, and
  Golden Chicken parts all stay at textureSlot -1
- Host build of 10 area kits plus demo took 84 ms in this run (host timing
  only, not device timing). GPU execution time stays UNAVAILABLE, never
  zero, per docs/performance.md

## 5. Shaders: PBR-lite present, Vulkan atlas sampling not yet wired

Files live at `app/src/main/cpp/game.vert` and `app/src/main/cpp/game.frag`,
not at the repo root.

- `game.vert` takes UV (location 5) and material (location 6: x atlas tile,
  y roughness, z metalness), passes both through, and computes PBR-lite
  lighting: dielectric diffuse scaled by (1 - metalness), Blinn-Phong
  specular from roughness/metalness, cheap contact AO.
- `game.frag` declares the atlas sampler and samples it only when
  `vMaterial.x >= 0` and `u.options.z > 0.5`. Its own comment states the
  Vulkan side has no descriptor set for the sampler yet and options.z is
  never set above 0 there, so the flat path is the current behaviour.
- Verified in `app/src/main/cpp/vk_game.cpp`: `camera()` sets push
  options to `{0, indoor, 0, 0}`, options[2] is never set, and no
  descriptor set or atlas binding appears. The GLES path
  (`app/src/main/cpp/gfx.h`) is wired: `GpuScene::initialize` builds the
  atlas with `buildAlbedoAtlas`, uploads it once with `glTexImage2D`, and
  a failed upload leaves `hasAtlas` false so every part renders flat.

## 6. w03 player-model dependency: COMPATIBLE, compiles clean

The w03 `models.h` was copied unmodified into this copy as
`gameplay/models_w03_check.h` (check-only input, not part of the pipeline;
delete before integration). A TU including it plus `gameplay/mesh.h`
compiled with `g++ -std=c++20 -I .` with exit 0 and ran with exit 0. No
error. The 7-element form w03 uses is its `place()` lambda at w03
`models.h:65`:

```cpp
ModelPart{transformMesh(mesh, p.x, 0.f, p.z, rotate ? rotY : 0.f), cr, cg, cb, rough, metal, -1}
```

That is mesh + 3 colour floats + rough + metal + textureSlot, which matches
the 7-field `ModelPart` aggregate in this copy exactly. The only w03
explicit material is the June spoon / Sol ladle metal (rough 0.35, metal
0.8); every other w03 part is flat (textureSlot -1, verified: all 21 parts
of the max-part player are flat).

Caveat, measured: the w03 player model is bigger than the c01 one the
harness was written against.

- c01 max-part player (charging, poison 3, revive, dodge, player 3):
  15 parts, 900 vertices (the value hardcoded in render_cost_tests.cpp)
- w03 max-part player, same state: 21 parts, 1620 vertices
- w03 plain player 0: 14 parts, 1332 vertices; w03 chicken: 12 parts,
  1236 vertices

Recomputed worst dynamic flush with the w03 model: 4 x 1620 + 36 (boss
box) + 192 (rain) = 6708 vertices, still inside the 8190-vertex scratch.
So the budget holds, but the harness constants must be updated when w03
lands: 900 to 1620, 3828 to 6708. The c01 `models.h` is the older, simpler
player model (no apron, pose, hat, or back-item parts); integration should
take the w03 `models.h`, not the c01 one.

## Files touched in this copy

- Created: `docs/visual/renderer-pipeline-check.md` (this file)
- Created: `gameplay/models_w03_check.h` (byte-identical copy of the w03
  `models.h`, check input only, not part of the pipeline)
- No protected file was edited: `mesh.h`, `material_kit.h`,
  `procedural_textures.h`, `game.vert` / `game.frag`,
  `render_cost_tests.cpp` untouched. No commit, no push.
