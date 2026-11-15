# Ramen Forge coordination

Stage E, 2026-11-14. Coordination only. This document reconciles
the game-side art contract (the style guide, section 11) with
Ramen Forge's engine contract (contract v2), records the Boss
decisions that govern the boundary, and describes the future
integration surface as DESIGN ONLY. Stage E writes no
integration code, no pipeline code, and no Forge code in the
game repo, and it modifies no Forge file. The Forge reference
copy used for this reconciliation (`~/workspace/ramen-forge-copy`)
was read only.

## 1. What Ramen Forge is

Ramen Forge (private repo `PaulinoTech1/Ramen-Forge`, pushed
2026-11-14) is Boss's local-first desktop asset studio
(Electron + React + three.js + TypeScript) for this game. It is
an independent app: never built into the game, never deployed
to the phone, never modifies the game repo. It reads a checkout
of the game repo to verify exports.

Pipeline: editable `AssetDoc` source (template params, per-part
overrides, user parts, materials, animation clips) plus geometry
backends (box, superellipsoid, lathe, tube, extrude, plate, OBJ
import) plus a compatibility compiler (triangle-list expansion,
autosmooth normals, validation, budgets, LitVertex hash) plus
Mode A C++ codegen (`ramen::forge::build<Name>()` returning
`ramen::Model`). Verification compiles the export against the
real engine headers (MSVC host harness: `validMesh()` plus a
bit-identical LitVertex hash) and runs an NDK syntax check.
90 tests. 16 assets ship in the included project: all 12
players, three Golden Chicken phases, and one owner blank
asset, with immutable revision history.

Animation: an IK pose rig plus clips (idle, walk, dodge, throw
charge, throw for players; idle plus attacks for bosses),
exported as baked keyframes (`pose<Name>(clip, seconds)`
returning `ramen::Model`), verified with `validMesh()`. The
Forge docs record the animation surface in `core/anim.ts` and
`core/animExport.ts`; see section 2 for one doc discrepancy.

## 2. Contract reconciliation

Style guide section 11 (game side) against Forge contract v2
(`docs/compatibility-spec.md`, audited from game main at
`b4391ea2`, 2026-11-13). "Match" means the two contracts state
the same values; it is not a claim that any export was run.

| Area | Reconciliation |
|---|---|
| Vertex layout (`mesh.h`) | Match. `MeshVertex` is 36 bytes: position, unit normal (0.99 to 1.01), shade in [0,1], UV in [0,1] within 0.0001. Triangle list, no index buffer. |
| Model/material | Match. One flat base colour per part; `ModelPart{mesh, r, g, b, roughness, metalness, textureSlot}`; slot -1 is flat colour, slots 0-7 are atlas tiles, 8-15 spare. Slot 16 is reserved for the Kuru Kuru logo texture (GL_TEXTURE2, engine-only, `kLogoTextureSlot`); Forge exports must never emit it. GPU packing is `LitVertex`, 15 floats / 60 bytes. |
| Atlas | Match. One procedural 256x256 RGBA8 atlas, 4x4 tiles of 64 px, detail maps (luminance carries structure, part colour carries hue, except water/foliage). Forge's TypeScript atlas port is byte-identical (FNV-1a64 `7e6a6c2f7617efe2`, checked by the probe). |
| Coordinates/transforms | Match. Right-handed, Y up, front +Z, base y=0, centred in x/z. Uniform scale, rotate about Y, translate. No face culling; winding still CCW-outward. Oblique camera per `camera.h`/`gfx.h`. |
| Lighting | Match. Sun (0.35, 1.0, 0.65), 3-band toon (1 / 0.68 / 0.42), indoor/outdoor ambient, three lantern pools, rim, Blinn-Phong specular from roughness/metalness, 1024^2 shadow map with 2x2 PCF. |
| Draw paths/limits | Match. `GpuScene::model()` dynamic (rebuilt + uploaded every frame, scratch flush every 8,190 vertices); `cached()` static slots 0-1 (65,536 packed-vertex bound); actor slots 2-13 (12, vertex-shader pose by part index). |
| Budgets | SUPERSEDED on both sides. See section 3. |
| Animation | DOC DRIFT, Forge side (observed, not fixed here). Compatibility spec section 7 says Forge "exports static models only" and reports `animation: none_exported`, but the animation export exists and is tested (`pose<Name>` baked keyframes, `core/animExport.ts`, animation harness). Reconciling that section is Forge-side work. The engine facts in section 7 are correct: no skeletal animation, no skinning; players animate through shader tags keyed by part index; bosses animate by rebuilding the model each frame in C++. |
| Mode A export | Match. Generated header with deduplicated arrays expanding into `ramen::Model` through `mesh.h`; function `ramen::forge::build<AssetId>()`; probe plus host harness plus NDK check; source export warns above 1.5 MB, refuses above 8 MB. |
| Fingerprinted headers | `gameplay/mesh.h`, `visuals.h`, `render_cache.h`, `procedural_textures.h`, `shadow_map.h`, `camera.h`, `actor_pose.h`, `app/src/main/cpp/gfx.h`. The fingerprint is recorded in every export manifest. See section 4 for drift. |

## 3. Vertex budgets: DECIDED

Boss decision, 2026-11-14: **players 5000 vertices, bosses
4000 vertices.** This supersedes the old numbers on both sides:
`docs/visual/render-budgets.md` section 5 (player 750-1500, boss
800-1200) and Forge's `engineContract.ts` / compatibility spec
section 6 (same numbers, citing the same doc). Reconciling
Forge's stated numbers is Forge-side work; reconciling
`render-budgets.md` is recorded there as a dated Stage E note.

Consequences, stated plainly:

- Stage B June measures 5112 vertices (max part, Hurt
  expression). That is **112 over** the new 5000 player budget.
  The trim is owed in Stage F. Stage E trims nothing, and the
  render-cost harness cap stays at the 5400 precedent until
  Stage F trims and re-pins. No silent threshold change.
- Stage C Golden Phase 1 measures 3612 calm / 3756 worst case,
  inside the new 4000 boss budget.
- Forge's own assets measure inside the new budgets: players
  1287-1500 at detail 1.0 (June is 2031 at Boss's detail 1.4
  setting, still inside 5000); bosses 1056-1188.
- Cost caution (Forge's own note, repeated here because it
  governs integration): the dynamic path re-uploads roughly
  88-120 KB per animated player per frame at detail 1.4.
  Device performance has not been measured. Frame time is
  never predicted from polygon counts; it is measured on
  device (style guide section 12).

## 4. Contract drift audit

Forge's `engine-ref` is pinned at game main `b4391ea2`
(2026-11-13). Stage E diffed the fingerprinted headers from
`b4391ea2` to Stage D main (`3b41c4bf`, via the Stage C
endpoint; the Stage D push touched no fingerprinted header):

- `gameplay/mesh.h`: additive only (the `applyHitFlash` helper,
  Feel Alive Batch B). No layout change.
- `gameplay/actor_pose.h`: Stage B's 11-float `ActorKey`
  (expression element) plus the part-11 hair tag.
- `app/src/main/cpp/gfx.h`: one call-site line (the
  `actorPartTag` call gains the anime-layout argument). No GLSL
  change, no lighting change, no `LitVertex` change.

Stage E moves the fingerprint again: `ActorKey` grows to 12
floats (the breathing step, element 11) and the part-11 tag
contract is unchanged. No vertex-layout, GLSL, lighting, or
atlas value changed in any of this drift, so the probed
contract values hold, but the fingerprint differs: exports
verified against the pinned `engine-ref` are verified against
old headers. Owed on the Forge side: re-point `engine-ref` at
current main and re-run the probe. Stage E makes no claim that
the probe passes; the probe is the proof. Exports need
re-verification against current main before any integration.

## 5. Integration surface: DESIGN ONLY

No integration code ships in Stage E. The surface below is
recorded from Forge's `AGENTS.md` ("Known limitations / open
work", item 1) so the later milestone starts from an agreed
design, not a rediscovery.

- **The call site.** One owner-approved call site in
  `native.cpp`: choose the clip from player state (moving to
  walk, `dodgeTime > 0` to dodge, `charging` to throw_charge,
  throw event to throw) and draw `pose<Name>(clip, t)` via
  `GpuScene::model()` (the dynamic path).
- **Why the actor-cache path cannot take baked poses as-is.**
  The resident path poses parts by index through vertex-shader
  tags (`actor_pose.h`): tag 1 bobs and rotates with facing,
  tag 2 is the held egg, tags 3/4 swing legs, tags 5/6 swing
  arms, with one colour per part and the pose computed in the
  shader from the `actor`/`facing` uniforms. A baked pose is a
  whole model per frame with the pose already in the vertices;
  it has no part-index tag layout for the shader to pose, and
  forcing one through the cache would double-apply the pose
  and break the depth-program parity (posed shadows must match
  posed models). The dynamic path draws the model as built, so
  it is the only existing path that can carry baked poses
  without a shader or cache redesign.
- **Foot sliding (Forge-side open work).** The jog clip's feet
  cover about 1.8 u/s while the game moves at 4 u/s. Either
  scale playback by speed at the call site (documented in the
  clip notes) or author a longer run stride. Leg reach is
  about 0.46 units and IK clamps beyond it. Unresolved; a
  device read decides.
- **Technocopia interiors: DECIDED.** Boss decision,
  2026-11-14: Forge-built assets will fill the Technocopia
  interiors (the pre-existing rendering gap: players, roster,
  and pedestrians are not drawn indoors). Game-side
  integration remains gated; the gap itself is unchanged by
  Stage E, and no interior work in Stage E depends on it.

## 6. Non-goals (explicit)

- No Mode B binary package importer in the game repo. Mode B
  is design-only in Forge (`docs/package-format.md`), gated
  until an engine importer exists; turning it on needs a
  separately authorized engine change plus its own benchmark
  plus a contract version bump. Mode A does not depend on it.
- No pipeline, converter, or asset-processing code in the
  game repo. Ramen Forge is the pipeline. Stage E builds no
  competing pipeline.
- No Forge code in the game repo (Forge's hard rule 1, honoured
  from this side too).
- No integration code in Stage E: no code that imports, loads,
  or draws Forge-generated assets. The hand-authored Stage B/C/D
  prototypes stay the shipped art until Boss authorizes the
  call site.
- No asset files in the game repo. The game stays offline-first
  with procedural geometry; generated headers, if the call site
  ever lands, arrive through the Mode A export with provenance
  recorded per asset (style guide section 11.4).
- No silent threshold changes. Budgets, caps, and pins move
  only on Boss decisions recorded in `DECISIONS.md`.

## 7. Open questions for Boss

- **Palette divergence (open, do not resolve here).** Forge's
  latest boss direction (mythic art plus the phase-2
  yellow/fire correction) requires a poised regal gold phase 1,
  a clearly yellow phase 2 with dark accents and moving black
  flames, and a deranged green phase 3. This deliberately
  differs from the engine's Phoenix / Poltriumph phase
  palettes, and Stage C kept the legacy Phase 1 colours and
  materials. Which palette is canon is Boss's call.
- **Template-5 rename (approved in principle, new name owed).**
  The provisional name Noor is shared by the game's
  `kCharacterTemplates` and Forge's `PLAYER_PRESETS`. A rename
  touches both repos and must land in the same step.
- **APK size budget (approved in principle, number owed).**
  The standing target is about 5 MB; real textures and authored
  meshes will exceed it. Forge export sizes (source-header
  bytes, per-pose upload bytes) feed the number when Boss sets
  it.
- **Integration authorization.** The call site in section 5
  lands only on Boss's explicit word for that specific change.
  Until then, Forge stays assets-only.

## 8. What Stage E changed on the game side

For Forge's next audit, the complete list of game-side changes
in Stage E that touch the contract surface:

- `ActorKey`: 11 to 12 floats (breathing step, element 11).
  The tag layout is unchanged; the part-11 hair tag is
  unchanged.
- Breathing channel: `breathStepFor` / `breathLift` in
  `anime_kit.h`, threaded through `drawPlayer` in `native.cpp`
  to the cache key and both player builders. No shader change.
- Shared validation helper `modelPartsValid` in `anime_kit.h`,
  used by all three sculpted-model validators. No
  accept/reject behaviour change.
- `faceMesh` renamed to `animeFaceMesh` (naming consistency;
  no geometry change).
- No geometry change, no vertex-count change, no part-count
  change, no shader change, no save change, no JNI change.

## 9. Verification status

This document is a paper reconciliation plus code reads. Stage
E ran no Forge export, no Forge test, and no probe, and it
makes no compatibility claim beyond the header diff in section
4. "Compatible" means the export compiled against the engine
headers and passed the harness (Forge's hard rule 5); a
three.js preview is not proof, and neither is this document.
The drift diff was verified by reading both revisions of each
fingerprinted header from the game repo. Device behaviour of
every Anime Worcester prototype remains unverified; visual
approval is Boss's eyes on a real build and is outstanding.
