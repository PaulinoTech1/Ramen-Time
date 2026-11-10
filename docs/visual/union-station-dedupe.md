# Union Station dedupe analysis (Portland Street)

Worker: e01. Date: 2026-11-10. Base: main HEAD 10db7c0f.
Sources read (read-only, other workers' copies): `w11/gameplay/scenes/portland_scene.h`,
`w16/gameplay/vistas.h`, plus `03-scene-contract.md` section 5 and
`reference/areas.md` section 5 (including the Vistas section).

## Verdict: DUPLICATE

w11 and w16 each build the same landmark, Union Station on Washington Square,
as a pale classical twin-tower silhouette in Portland Street, from the same
source image (portland-02.jpg, CC BY 3.0). Same subject, same area, same
visual identity, same role (background-only distant vista). If both streams
merge and both are wired into the draw path, Portland Street will render two
copies of one building at two sizes on opposite sides of the street.

## Evidence

Triangle counts are verified two ways: counting `add.box` calls (each
`boxMesh` is 36 vertices, 12 triangles) and each worker's own test
(w16 `vistas_tests.cpp` asserts its Union vista is exactly 144 triangles;
w11 `portland_scene_tests.cpp` asserts its station is under the 400 budget
and prints the count).

| | w11 `buildUnionStationVistaModel()` | w16 `buildUnionStationVista()` |
|---|---|---|
| Triangles | 180 (15 boxes x 12) | 144 (12 boxes x 12) |
| Position | centre x 4, z +5.6 (south-east) | backdrop x 5, z -5.6 (north-east), scale 0.85 |
| Placed size | 5.0 wide, 2.95 high | 2.38 wide, 1.81 high (local 2.8 x 2.13 x 0.85) |
| Role | background silhouette inside the combined Portland scene model (`buildPortlandSceneModel`) | background-only distant vista in the generic registry (`kVistas`, `buildAreaVistaModel`) |
| Detail | base, main mass, pediment, twin towers with caps, arched entry, cornice, clock disc, 5-column colonnade | base, main mass, pediment, twin towers with caps, dark entry, 4 columns; no clock disc, no cornice |
| Palette | pale terra-cotta (0.88, 0.86, 0.80), entry shadow (0.25, 0.22, 0.20) | kit civic stone (0.86, 0.84, 0.78), granite curb trim (0.62, 0.62, 0.60), soot entry (0.12, 0.11, 0.10) |
| Provenance | portland-02.jpg and portland-06.jpg | portland-02.jpg |
| Real location label | Washington Square (comments, provenance) | Washington Square (label and `realLocation`) |
| Contract budget | inside the Portland scene, station sub-budget 400 | inside the vista budget 400 (`kVistaTriangleBudget`) |

Palette note: the two pale stone values differ by at most 0.02 per channel, so
the two copies would read as the same building, not as two different ones.
The w16 model is also the smaller and less detailed copy: about half the
width, about 60 percent of the height, missing the clock disc, the cornice,
and one colonnade column.

Computed Portland scene total (box counts, w11): Printers Building 1,656 +
Union vista 180 + ledger/platform dressing 300 = 2,136 triangles, under the
3,000 contract cap with 864 headroom.

## Placement rule check

Rule (contract section 5, areas.md section 5 and the Vistas section): Union
Station is a distant marker/vista, never relocated into the wrong block. It
stands on Washington Square, not Portland Street. In-game it is a reduced
silhouette at a believable distance on the opposite side of the street from
the Printers Building, never a full facade across the street. The contrast
(dark red-brown block on one side, pale classical station on the other) is
the area's character.

- w11: PASS. Vista at (4, +5.6), south-east, behind the south facade line
  (z 4.8), opposite the Printers Building (north facade, z -4.8). Reduced
  scale (5 wide, under 3 high), labelled as Washington Square, not presented
  as a building on Portland Street.
- w16: FAIL on side, PASS on everything else. Area is correct
  (PortlandStreet), the label and real location are correct (Washington
  Square), `distant` and `backgroundOnly` are true, and the backdrop sits
  outside the walk bounds. But backdropZ -5.6 puts it on the NORTH side,
  directly behind the 7-story Printers Building (14 wide, 6.85 high, at
  z -4.8). The vista (2.38 wide, 1.81 high) sits entirely inside the
  Printers Building silhouette, so it would be hidden behind the building it
  is meant to contrast with, and it breaks the contract's "pale station on
  the other side" composition. w16's own test only checks
  `fabs(backdropZ) > 3.8`, not the sign, so the wrong-side placement passes
  its tests silently. The examine point (5, -2) is shared by both and is not
  the issue: the examine is where the player stands, not where the vista
  sits, and `world.h` already carries that examine and its text
  ("Union Station (east): opened 1911...") in base main.

Neither model relocates the station into the wrong block as a building, so
the "never relocated" rule is not violated in the labelling sense; the w16
failure is the street side, not the claimed location.

## Recommendation: MERGE into one model (keep w11, drop w16 Union geometry)

Keep w11's `buildUnionStationVistaModel()` (180 triangles) as the single
canonical Union Station vista, owned by the Portland scene. Remove
`buildUnionStationVista()` and the `union_station` row from `kVistas` in
w16. Do not keep the w16 copy as a second rendering of the same landmark.

Why w11 wins: it is the more detailed model (clock disc, cornice, 5-column
colonnade), it is already correctly placed on the south-east side per the
contract, and it already lives inside the Portland scene budget. The w16
copy is smaller, plainer, and on the wrong side; keeping it would require
moving it to z +5.6 and rescaling it, at which point it is a worse copy of
the w11 model.

Integration work for the coordinator on this merge:

- Delete the `union_station` entry from `kVistas` and `buildUnionStationVista()`
  from `vistas.h`; `kVistaCount` goes 6 to 5.
- Update w16 tests: the Portland vista total assertion (144) becomes 0, the
  exact-count assertion for the Union vista goes away, and the Union-specific
  `validVistas()` checks (PortlandStreet area, Washington Square label) go
  away with it. The other five vistas are unaffected.
- Nothing else moves: the Union examine (5, -2), its text, the rail platform
  (5, 2), and the east gate (6.5, 0) all live in `world.h` in base main and
  are untouched by either worker file.

## Triangle impact of each option

All figures are static cached triangles in Portland Street. The contract cap
for the whole Portland scene is 3,000; the Union vista sub-budget is 400.

- Keep both (no action): Union cost 324 (180 + 144). Portland scene total
  2,136 + 144 = 2,280. Still under the 3,000 cap, but two copies of one
  landmark at two sizes on opposite sides of the street, one of them hidden
  behind the Printers Building. Not recommended.
- Merge, keep w11 only (recommended): Union cost 180. Portland scene total
  2,136. Saves 144 triangles versus keeping both, 0 versus w11 alone.
  Cross-area vista total drops from 1,008 to 864 (the other five vistas are
  unchanged).
- Keep w16 only: Union cost 144. Portland scene total 2,136 - 180 + 144 =
  2,100. Saves 180 versus keeping both and 36 versus the recommendation,
  but only after moving the vista to the south side (z +5.6) and rescaling
  it, and the result is the plainer model without the clock disc or cornice.
  Not recommended as-is; acceptable only if the coordinator prefers the
  vista registry to own all distant markers and is willing to fix the
  placement and accept the detail loss.

## Caveats

- Latent duplication: neither file exists in base main 10db7c0f. The
  duplication only materializes when both streams merge and both are wired
  into the draw path. No draw-path wiring for either model was verified in
  this analysis; the verdict is about the two models, not about a rendered
  frame.
- The Portland scene total 2,136 is computed here from box counts, not taken
  from a test printout. w11's test asserts only that the total is under
  3,000.
- The w16 occlusion claim is geometric (a 1.81-high vista directly behind a
  6.85-high, 14-wide facade on the same side), not render-verified on host
  or device.
- w16 also has `gameplay/union_station.h`, but it is dialogue and text only
  (Grand Hall description, companion lines). It builds no geometry and is
  not a third copy.
- No scene or vista code was changed. This file is the only file written.
