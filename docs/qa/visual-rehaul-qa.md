# Visual re-haul QA: before/after, QA matrix, device checklist, gaps

Status: DOCS ONLY. Written 2026-11-10 by worker w23 (visual QA evidence stream).
No code was written, built, or changed. No push, no commit.

Scope: the Ramen Time visual re-haul, all 10 `AreaId` values. Target device is the
Pixel 10 Pro XL. Gameplay, save formats, trigger coordinates, gates, NPC positions,
walk bounds, and the fixed oblique camera are frozen; the re-haul changes visuals only.

How to read the "After" column: it states what the scene contract
(`03-scene-contract.md`) and the visual guide PDF specify the re-haul streams
to deliver. It is NOT a claim that the work is done. This worker's copy
(`~/workspace/ramen-time-workers/w23`) contains no re-haul code: a search of
`app/src/main/cpp` and `gameplay` for `WRS_BRICK_A` returns nothing, so every
"After" entry below is contract-specified planned work, not verified delivery.
A later QA pass must confirm each "After" item against the actual merged code
and against device screenshots before any pass/fail is recorded.

Sources used, and nothing else:

- `01-audit.md` (Sprint A audit, repo main 10db7c0f, 2026-11-10)
- `02-fact-register.md` (Worcester facts vs design targets vs game fiction)
- `03-scene-contract.md` (per-area scene contract, geometry budgets)
- `05-city-life-gaps.md` (non-graphics half of the boss-hall critique)
- `Ramen_Time_Visual_Guide_0_euuo.pdf` (27 pages, prepared 2026-11-09; QA matrix
  is section 19, p. 24; acceptance shots are section 18, p. 23; per-area work
  orders are pp. 7-20)
- `reference/manifest.md` and `reference/areas.md` (reference pack, 50 images,
  gathered 2026-11-10)
- `docs/qa/performance-checkpoints.md` (PERF-01 through PERF-20) and
  `docs/qa/release-criteria.md` in this repo copy

Global invariants that apply to every area (03-scene-contract.md, global rules;
PDF p. 4): no cars anywhere (permanent canon); playable ground stays 16 by 7.6
units with walk bounds x +/-7, z +/-3.8; facades sit outside walk bounds at
z about +/-4.8; primary walking lanes keep at least 2.4 units clear; no new
opaque prop may sit inside a radius-2 trigger or within 0.3 units of a gate
plate; boss telegraphs and the 4-player HUD must stay readable from the fixed
oblique camera; weather is outdoor only, interiors stay dry; the `worldText`
"Detail: high1 / mid1 / low1 / unloaded5" literal is stale and, if kept, must
be computed from `DistrictWorld::lod`, not hardcoded.

Renderer ceiling (01-audit.md section 1): OpenGL ES 3.0 core only, one fixed
oblique camera (`CameraFrame` tiltY 0.8, tiltZ 0.55, offsetY -1.6), one vertex
shader with per-vertex directional light plus ambient, no textures, no normal
maps, no per-pixel lighting, procedural meshes only, no asset or texture
loader. Material identity must come from geometry, silhouette, and flat
colour until a shader change lands. The fragment shader adds only procedural
tile grout lines on floors.

## (a) Per-area before/after notes

### 1. Market (P0)

Before (01-audit.md section 2): the only Model-based environment in the game.
The hall is 5 stalls, each a counter box, an awning box, a sign box, and a
lantern box, all identical; no vendor identity differs between stalls. The
counter is cached by diner/fullness key. The area has no street face at all
(reference/areas.md section 1): no yellow awning identity, no brick facade,
no loft floors, no sidewalk. `drawDistrict` draws one generic NPC figure at
(5,2) plus the Cook behind the counter.

After (03-scene-contract.md section 1; PDF p. 7, work order 01): a Green Street
food hall face. Staggered brick storefront mass, projecting metal-framed bays,
a real pedestrian-scale doorway, a vertical stack of fictional shop signs.
Inside: roof span with shallow trusses or beams, clerestory glazing, five
visibly separate counter bays, warm ceiling light pools. Material families:
WRS_BRICK_A, WRS_STONE_A, WRS_STEEL_A, WRS_GLASS_A, WRS_MARKET_A,
WRS_GROUND_A. Crompton loom motif only as a fictional steel rail or stamped
floor plate, never asserted as a surviving artifact. Budget: hall shell and
stalls as one cached static model, target under 2,500 triangles; counter props
as a second cached model, target under 800 triangles. Frozen gameplay: opening
walk and fight, counter AABB, Golden rematch trigger (-5,-2), Broth Broker
trading floor (5,3), Green Hill Park examine (2,0), smiley plaque (0,2),
valentine plaque (3,2), NPCs Mara (0,-2), Okafor (3,-2), Abernathy (-4,2),
Silas (5,0), Geno (-3,4), the Cook and Mabel at the counter, fortune panel,
cat panel, west gate (-6.5,0), east gate (6.5,0). The 240 decorative eggs and
the 5 stalls stay where they are.

Reference grounding: market-04.jpg and market-05.jpg (yellow awning and trim,
tan/gray brick, red flanking awnings, 160 Green Street); aerial-downtown.jpg;
osm-canal-z17.png (same tile covers the Market). Gap: no Market interior photo
exists in the pack; see section (d).

PDF acceptance (p. 7): the forced four-ajitama order, counter menu, cat panel,
Mabel talk/cook/serve, indoor weather restriction, and Golden rematch all work;
no portal blocked; no new opaque props hide chicken telegraphs or the
four-player HUD.

### 2. Canal District (P0)

Before (01-audit.md section 2): the non-Market branch of `drawDistrict` runs
here, identical to the other 8 non-Market areas: a blue buried-canal paving
line, a Kelley Square direction marker, a Copper Spoon table with two seated
figures, and (winter stage 3+) a stray cat. No mill canyon, no window-grid
rhythm, no parapet variation (reference/areas.md section 2). The in-game Canal
marker text says "45 miles, 49 locks, last toll 1848" (02-fact-register.md);
see the open 48 vs 49 dispute in section (d).

After (03-scene-contract.md section 2; PDF pp. 8-9, work order 02): a tight
mill street canyon. Heavy brick mill frontage, narrow service passages,
regular multi-pane steel window grids, staggered parapets, older 3-4 story
masses, sporadic newer retail glazing at street level. The buried canal reads
as a blue stone inlay tracing the canal alignment in the paving, not as open
water. Kettle Warden pressure house: thermally stained vent hood, boiler
gauges, jacketed pipes, lockwheel, pressure placard, puddle stains below a
drain. Tonkotsu lab: battered lower service stair, riveted access lid,
schematic signs. Material families: WRS_BRICK_A, WRS_STONE_A, WRS_STEEL_A,
WRS_GROUND_A, WRS_HISTORY_A (stone direction plaque, interpretation panel for
horse-towed barges and the 48/49 lock-count note). Budget: two reusable
industrial facades plus one storefront variant, cached per area, target under
3,500 triangles total; 8 micro-props (drain, meter, plaque, conduit, loading
sill, vent, gutter, patched brick) as instanced repeats, target under 400
triangles. Frozen gameplay: pressure house (5,-2), broth lab (-5,-2), canal
examine (-5,2), canal marker egg (0,-2), NPCs Dev (-3,0), Vance (3,2),
Priya (0,2), west and east gates.

Reference grounding: canal-01.jpg, canal-02.jpg, canal-03.jpg (stonework,
towpath, water colour); osm-canal-z17.png; aerial-downtown.jpg. Gap: no
street-level photo of Harding Street itself; see section (d).

PDF acceptance (p. 9): player can visually distinguish the buried canal from
a river, locate both boss entrances, and read the canal marker; no NPC overlap
with trigger radius, notably near Vance and Dev.

### 3. Kelley Square (P1)

Before (01-audit.md sections 2 and 4): same generic boxes as every other area.
The blue canal paving and the Copper Spoon table appear here although they
belong to other areas, and the Kelley Square direction marker appears here and
in every other area. No granite median walls, no paver crossings, no painted
wall signs, no three-decker (reference/areas.md section 3).

After (03-scene-contract.md section 3; PDF p. 10, work order 03): the peanut
without cars. Two joined irregular oval plaza islands with a narrow waist,
pedestrian cut-through, short curved curbs, converging routes; the doubled loop
must read instantly from the default camera. Granite block median walls with
ornamental grasses, red brick paver crosswalks with yellow tactile strips,
painted KELLEY SQ. PIZZA wall sign and Coca-Cola roundel on a red brick mill
building, small storefronts (Chef Empanada, Golden Pockets, Shawarma), one
three-decker silhouette with stacked porches, side-entry stair, roof eave.
Scooter rack and rail. Material families: WRS_GROUND_A, WRS_BRICK_A,
WRS_STEEL_A, WRS_MARKET_A. Budget: peanut floor and island kit as one cached
model, target under 1,500 triangles; perimeter shopfronts as a second cached
model, target under 2,000 triangles; three-decker background silhouette,
target under 300 triangles. Frozen gameplay: Chashu Emperor pork house (-5,-2),
Archivist Chick library stacks (3,-3), Ana and Ben (0,0), Stuggle Brother
afternoon wander, west and east gates, north gate to the Common (0,-3.8, Main
Street). The north gate is the only cross-street link here; peanut geometry
must not block it.

Reference grounding: kelley-02.jpg (visually confirmed: granite block median
walls, red brick paver crosswalk, yellow tactile strip, three-decker, painted
mill sign, storefronts, green highway signs); kelley-01.png (OSM-derived
junction diagram); kelley-03.jpg; osm-kelley-z17.png. Best-covered area in the
pack; no major reference gap.

PDF acceptance (p. 10): a local player recognizes the distinctive double-oval
organization without cars; scooters cannot clip through island boundaries;
north/south and west/east gates remain traversable. PDF requires a grayscale
screenshot validation for the peanut form.

### 4. Worcester Common (P1)

Before (01-audit.md sections 2 and 4): same generic boxes; no fountain
identity, no City Hall silhouette, no oval. The densest area for triggers:
5 bosses plus 4 landmark examines plus 3 plaques in one 16 by 7.6 space, so
the lawn reads as an arena floor rather than a civic green
(reference/areas.md section 4). The blue canal paving and Copper Spoon table
also appear here, where they do not belong.

After (03-scene-contract.md section 4; PDF p. 11, work order 04): civic lawn
and paved oval bordered by mature trees, a tall City Hall mass beyond the west
edge, low stone monument forms, the Burnside Fountain at an identifiable focal
point. The fountain must read as a boy on a turtle atop a rectangular
pink-granite basin, not as a generic fountain. Trees as low-poly canopies on
trunks, not billboards. Convergence circle: seven recessed bowl seats in an
original stone and bronze ritual disc, iconography hidden until legitimately
discovered. Interpretive model or relief for Bancroft Tower at (-4,0), small
model or elevation for Mechanics Hall at (2,-2), plaques for the 1850
convention and the fountain. Material families: WRS_STONE_A, WRS_GROUND_A,
WRS_HISTORY_A. Budget: fountain and City Hall silhouette as one cached model,
target under 1,200 triangles; paths, monuments, and tree canopies as a second
cached model, target under 2,500 triangles; Convergence disc as a separate
gated model, target under 400 triangles, hidden until unlocked. Frozen
gameplay: Turtle Boy (0,0), Glassbeak glass garden (5,2), Truffle Tyrant
truffle house (-5,2), Chalk Comb geometry hall (0,3), Blizzard Broody snowfield
(0,-3.5), Bellringer bell tower (-4,4.5), Convergence circle (5,-2), Common
examine (-5,-2), Mechanics Hall examine (2,-2), Bancroft Tower examine (-4,0),
1850 convention marker (-2,-2), Burnside plaque (2,1), Elm Park marker (-2,2),
west and east gates, south gate to Kelley Square (0,3.8, Main Street). New
geometry must keep a clear visual ring around each trigger; do not add props
between triggers that are 2.24 units apart (truffle house to Bancroft Tower,
Common examine to Bancroft Tower).

Reference grounding: common-01.jpg, common-02.jpg, common-03.jpg (lawn,
trees, City Hall mass); osm-common-z17.png; bancroft-01/02/03.jpg and
mechanics-01/02/03.jpg as vista references only (never relocated buildings).
Gap: no Burnside Fountain close-up; see section (d).

PDF acceptance (p. 11): statue reads as a boy on turtle atop a rectangular
stone basin; civic ground is recognizable without copying a photograph; all
boss telegraphs remain visible on grass and paving, including for colorblind
players.

### 5. Portland Street (P1)

Before (01-audit.md section 2): same generic boxes. The station is a text
marker, not a vista, and the printing block has no window rhythm
(reference/areas.md section 5). The blue canal paving and Copper Spoon table
appear here, where they do not belong.

After (03-scene-contract.md section 5; PDF pp. 12-13, work order 05):
contrast. A deep red-brown seven-story brick printing block with repetitive
steel-sash rhythm on one side, a bright pale classical Union Station vista in
the distance on the other. The station is a reduced silhouette at a believable
distance, never a full facade across the street. Rail platform strip: metal
platform edge, low warning markers, wayfinding signs. Census Hen ledger
office: framed window with ledgers behind glass, brass label slots, municipal
file drawers. Material families: WRS_BRICK_A, WRS_STEEL_A, WRS_STONE_A,
WRS_GROUND_A, WRS_HISTORY_A. Budget: Printers Building side elevation as one
cached model, target under 2,000 triangles (2-3 repeated module variants for
the window rhythm); Union Station vista as a background silhouette, target
under 400 triangles; ledger office and platform dressing, target under 600
triangles. Frozen gameplay: Technocopia entrance (44 Portland Street, enter by
interaction), Union Station examine (5,-2), Rail Conductor platform (5,2),
Census Hen ledger office (-5,2), Lantern Fowl lantern house (-5,-2), Salisbury
Mansion marker (2,-2), west and east gates, south gate to Southbridge Street
(0,3.8, Green Street and Franklin Street). The Union examine (5,-2) and the
rail platform (5,2) are 4.0 apart and the east gate is 2.5 from the Union
examine; new props must not break the existing gate rule.

Reference grounding: portland-04.jpg (Printers Building 7-story brick mass,
repetitive window rhythm); portland-02.jpg and portland-06.jpg (Union Station
white terra-cotta facade, tower mass); portland-03.jpg (station interior,
vista reference); portland-05.webp (street-level entrance, glass doors).
Note: portland-05.webp is WEBP data, not JPEG; convert before use in the
texture pipeline (reference/manifest.md).

PDF acceptance (p. 13): player visually distinguishes printing loft from
station; Technocopia entry is obvious; existing portal to sixth-floor chain
works; the rail encounter remains unobstructed.

### 6. Technocopia lobby (P1)

Before (01-audit.md section 2): the non-Market branch of `drawDistrict` runs
here, so the interior currently uses the same district boxes as the outdoors,
including the blue canal paving line, the Kelley Square direction marker, and
the Copper Spoon table, all geographically wrong indoors. There is no entry or
elevator identity and no workfloor character (reference/areas.md section 8).

After (03-scene-contract.md section 6; PDF p. 14, work order 06): a narrow
industrial building entry. Double-height suggestion where possible, dark
stair-core door, modern reception table, visible elevator shaft and well.
Lo-fi industrial age with modern safety equipment, not a science-fiction
cleanroom. Cementitious floor, rubber walk-off mat, flush metal elevator jamb,
sprinkler pipe with clips, ventilation register, electrical outlet and cover
plate, wall-mounted directory with fictional names only. Atmospheric props:
closed delivery tote, spare cardboard, folded event sign, rolling stool,
lightweight bulletin board with original fictional workshop flyers (no real
member information). Material families: WRS_GROUND_A, WRS_STEEL_A,
WRS_INDUSTRY_A, WRS_HISTORY_A (directory only). Budget: modular shell, door
kit, and elevator as one cached model, target under 1,800 triangles; five
reusable interior props as instanced repeats, target under 300 triangles.
Frozen gameplay: enter from Portland Street, elevator trigger (right side),
exit to Portland Street (left side). Both paths stay clear. No street gates.
Scooters auto-dismount on entry; no scooter geometry indoors. Interiors stay
dry: no rain draw masks, puddles, or wet actors inside.

Reference grounding: portland-04.jpg and portland-05.webp (exterior and
entrance only). The real lobby layout is UNVERIFIED (02-fact-register.md);
the playable lobby is an authored transition space, not a verified model.
Gap: no interior photo exists; see section (d).

PDF acceptance (p. 14): player can find the lift without UI guessing; does not
confuse the sixth-floor makerspace with the ground-level lobby; no
unauthorized real security/access details are modeled.

### 7. Technocopia floor 6 (P1)

Before (01-audit.md section 2): same as the lobby. The non-Market branch
draws the canal line, the Kelley marker, and the Copper Spoon table inside the
research floor. No workbench modules, no cable tray, no task zones.

After (03-scene-contract.md section 7; PDF pp. 15-16, work order 07): a bright
practical workfloor. Robust square columns, high industrial glazing, visible
workbench modules, overhead cable tray, clearly bounded task zones. The ramen
lab is an adapted fictional bench, not a spotless pharmaceutical lab. Five
research stations (electronics, fabrication, cooling, broth, notebook), each
with a low and a high-detail variant. Food research props are their own family
(hot plate, pressure-rated pot silhouette with gauge, tiled spill tray,
stainless thermometer probe, laminated ratio chart, pH-testing kit). Colour
coding must never rely on hue alone: every chemical or gameplay indication
needs numbers, text, or icon patterns as well. Material families:
WRS_INDUSTRY_A, WRS_STEEL_A. Budget: target under 800 triangles per station,
under 3,000 total cached. Stations must leave room for 1-4 players to gather
without hiding controls. Workbench tops about 0.9-1.0 high, aisles at least
2.4 wide, tabletop props at most 0.25 high so the oblique camera keeps sight
lines, overhead ducts at least 2.3 above the floor.

Reference grounding: none for the interior itself. The facility program
(laser lab, electronics benches, woodworking shop, design/textile, classroom,
kitchen, shared project tables, 10,000+ sq ft) is verified from Technocopia
sources [S14] in the PDF; the floorplan is not. Gap: no floor 6 interior
photo; see section (d).

PDF acceptance (p. 16): players can visually identify scientific functions
without relying on wall text; pH and ratio activities are readable; co-op
navigation and save/Continue are intact.

### 8. Southbridge Street (P1)

Before (01-audit.md section 2): same generic boxes. The current street has
no neon identity and no lunch-car silhouette; the three sites are generic
facades (reference/areas.md section 6). The neon tower is the single
highest-recognition element in the whole pack and it is missing.

After (03-scene-contract.md section 8; PDF p. 17, work order 08): a narrow
food corridor of mixed brick storefronts and projecting signs. One warm
neon-inspired fixture, one compact stainless-sided lunch car, one wide
mural-bearing wall with original placeholder art. Each of the three sites must
be identifiable from a 900p screenshot without reading labels (PDF p. 17).
George's analog: projecting blade sign with warm tube-like emissive trim and
shadowed backing, invented lettering only; do not copy the trademarked
George's wording or exact sign graphics. Miss Ramen: rounded roof corners,
ribbed or polished metal cladding, strip windows, flush entry steps, riveted
edge seam, service hatch. Totality wall at (0,-2): layered brick and painted
primer, original geometric placeholder art, never the protected original
mural; the mural rights status must be tracked as an asset field. Hurricane
Betty's at (5,-2): understated fictional facade, generic awning, opaque
glazing, deliberate privacy; no gratuitous sexualised visual assets; no
operating-status claim and no reference to real recent events in any
player-facing text (02-fact-register.md). Material families: WRS_BRICK_A,
WRS_STEEL_A, WRS_SIGN_A, WRS_GROUND_A. Budget: three independent facade
silhouettes, target under 1,200 triangles each, under 3,000 total cached; the
lunch car is the most complex single prop, keep it under 800 triangles. Frozen
gameplay: Miss Ramen (-5,-2, with interior entry), Totality wall (0,-2),
Hurricane Betty's (5,-2, with interior entry), Chimney Rooster chimneyworks
(0,3), west and east gates, north gate to Portland Street (0,-3.8, Green
Street and Franklin Street).

Reference grounding: southbridge-02.jpg (Miss Worcester Diner exterior: cream
lunch-car body, blue pillar, striped blue-and-white awning); southbridge-01.jpg
(diner interior, stainless counter and stools); southbridge-03.jpg and
southbridge-04.jpg (night/twilight neon palette, private-build use only);
aerial-southbridge.jpg; osm-southbridge-z17.png. The George's mural rights are
NOT cleared (02-fact-register.md); the social post in the manifest confirms a
large colourful mural of a stylised face on the wall adjacent to George's.

PDF acceptance (p. 17): Totality interaction shows factual attribution while
rendering original placeholder; no business ownership/operating-status claim;
mural/replacement rights tracked and all three triggers usable.

### 9. Norwich Street (P2, build last in Sprint C)

Before (01-audit.md section 2): same generic boxes; no side-street canyon
feel and no closing vista (reference/areas.md section 9). The AAS examine
marker stands here as a condensed-map stand-in.

After (03-scene-contract.md section 9; PDF p. 18, work order 09): a short
older downtown side street. Restrained brick and stone facades, narrow
sidewalk, service doors, daylight slicing into the corridor, a closing vista
toward broader Main Street. It must read like a normal street, not a permanent
zombie set. Museum-style framed historical drawing or map panel for the 1910
Antiquarian Hall, explicitly labelled with its true 185 Salisbury Street
location. Film easter egg only as a discreet removable interpretive stand or
torn fictional production notice identifying the 2024 temporary production.
Never permanent subway entrances, barricades, or fictional NY signage.
Material families: WRS_BRICK_A, WRS_STEEL_A, WRS_GROUND_A, WRS_HISTORY_A.
Budget: two facades, one alley module, one placard, one optional film stand,
target under 2,000 triangles total cached. Lowest priority. Frozen gameplay:
American Antiquarian Society examine (0,-2), Lattice Bantam machine shop
(3,3), east gate to the Common (6.5,0). West endpoint is closed (no west
gate). The AAS marker has no nearby landmark, egg, or NPC, so its radius-2
trigger is uncontested; keep it that way.

Reference grounding: norwich-02.jpg and norwich-03.jpg (downtown Worcester
facades standing in for the streetscape); osm-norwich-z17.png;
aerial-downtown.jpg. Gap: no photo of Norwich Street itself; see section (d).

PDF acceptance (p. 18): the area reads like actual downtown Worcester rather
than a zombie movie set; AAS location is correctly contextualised; west
endpoint remains closed, east gate works.

### 10. Quinsigamond Lake (P1)

Before (01-audit.md section 2): same generic boxes, including the blue canal
paving and the Copper Spoon table, which belong to other areas. There is no
water plane identity and no far shore (reference/areas.md section 7).

After (03-scene-contract.md section 10; PDF p. 19, work order 10): open
horizontal water plane and a layered opposite shore with trees and low
buildings. A sloping gravelly and grass bank, a modest low dock or testing
platform at the east-south trigger. The navigable land must be clearly
separated from lake water. Water: low-frequency surface normal variation or
inexpensive animated strips, muted blue-green-gray, depth fade toward shore.
No physically implausible open-ocean waves, no costly full-scene planar
reflection, no GPU readbacks. One distant buoy lane (the 2,000-meter rowing
course; the north basin uses a semi-permanent gridded buoy system). Brine
Matriarch lab at (5,2): raised non-slip metal-grate testing deck, low
guardrail, ceramic sampling jars, hydrometer-style gauge, brine-stained stone,
drain tray. Material families: WRS_LAKE_A, WRS_GROUND_A, WRS_STEEL_A. Budget:
water and shore material as one cached model, target under 1,000 triangles;
bank kit and one distance-LOD buoy set, target under 800 triangles; Brine
platform dressing, target under 500 triangles. Telegraph contrast against
water must be validated in clear and rain. Frozen gameplay: Brine Matriarch
shallows (5,2), Orchard Hen orchard (3,-3), west gate to Southbridge Street
(-6.5,0). No other landmark, egg, or fixed NPC is on the lake. The water must
not gain collision or physics; the trigger stays on land.

Reference grounding: aerial-lake.jpg (open water plane, shoreline, Regatta
Point and Lake Park access); lake-01.jpg, lake-02.jpg, lake-03.jpg (water
colour, boats, opposite-shore houses and tree line); osm-lake-z17.png.

PDF acceptance (p. 19): lake reads as long, inland, and navigable; boss is
legible without relying on coloured water; no seamless geography claim; no
physically impossible waterfront stairs or uncovered underwater trigger.

### Cross-area before/after summary

Before, whole game (01-audit.md): `drawDistrict` makes 28 `box()` calls and
zero `drawModel` calls; that is the whole outdoor city. Detail chunks build at
most 8 props for High, 2 for Mid, and 2 for Low (the PDF says 1 for Low; the
code gives Low 2). Only 2 detail slots are resident across 40 chunks. Players
are 5-10 part models with identity by colour and marker count only; the 14
regional bosses and the pigs are one generic amber/red box each; only the
Golden Chicken has a real articulated model. NPCs have no individual models;
`drawDistrict` draws exactly one generic NPC figure per area. The ambient
pedestrian system is defined but never stepped or drawn. Boss density is 19
bosses across 10 areas (5 on the Common, 3 on Portland, 2 each on Canal,
Kelley, and the Lake, 1 each on Market, Southbridge, and Norwich).

After, whole game (03-scene-contract.md, cross-area budget summary; PDF
section 18, p. 23): total new static cached geometry across all 10 areas,
target under 25,000 triangles, uploaded once per GL context, not per frame.
Per-frame dynamic geometry stays as it is: 4 player models, 1 boss model or
box, eggs (instanced), rain (outdoor and raining only), HUD. No new per-frame
rebuilt model is in scope for Sprint A or B. Sprint B delivers Market, Canal,
and Kelley with three 900p screenshots unmistakably different and unchanged
gameplay. Sprint C delivers Common, Portland, Southbridge, the lake, and
Technocopia kits, low-risk Norwich last, plus A/B visual checks and full
regression. Player and boss model upgrades and NPC visual identity (one
distinguishing part per roster NPC) are Sprint B work per 05-city-life-gaps.md
section 2E, not Sprint A; ambient pedestrians are a separate city-life
increment, not a visual-sprint deliverable.

## (b) QA matrix (adapted from PDF section 19, p. 24)

The Pass/Fail column is intentionally blank. It is filled only by device runs
on the Pixel, never from host tests or from this document. A blank cell means
NOT RUN, not passed. Per `docs/qa/release-criteria.md`, if the device or
metric is unavailable, the check is UNVERIFIED, never passing. Per the PDF
(p. 24), regression tripwires include: area enum, world discovery masks, save
versioned codes, and the old no-area sentinel unchanged unless a migration is
explicitly required; existing positional triggers keep their effective physical
distance and are not stolen by props, NPCs, or scenery; weather stays outdoor
only; pause, settings, map, and UI text stay readable at actual phone size,
including a red-green colour-vision deficiency check; facades must not remove
any prior character or narrative beat; no new nonrecoverable JNI/GL or Android
lifecycle behaviour; all new GL resources released and recreated on context
loss; GPU resources must not hold raw pointers into ephemeral world data.

| Area / subsystem | Must stay true | Proof required | Pass / Fail (device run) |
|---|---|---|---|
| Market | Opening order, Mabel, fortune, cat, rematch, counter help | Native tests plus walkthrough and screenshots |  |
| Market | Five stalls visibly distinct; yellow awning and brick facade read at 900p; no opaque prop hides chicken telegraphs or the 4-player HUD | Before/after screenshots, boss-telegraph screenshot, Mabel stool/serve screenshot |  |
| Canal | Warden/Titan, Vance, canal plaque have clean interaction radii | Trigger route tests plus in-game Square checks |  |
| Canal | Buried canal reads as inlay, not a river; both boss entrances locatable; canal marker readable | Rainy Canal screenshot with canal line; trigger route tests |  |
| Kelley | Peanut readability, Chashu entry, all gates | Grayscale shot plus controller traversal |  |
| Kelley | Double-oval organisation recognised without cars; scooters cannot clip island boundaries | Grayscale top-oblique screenshot; controller traversal |  |
| Common | Statue not obscured, all 3 encounter markers, Convergence hidden until unlocked | Quest flags plus event screenshot |  |
| Common | Fountain reads as boy on turtle atop rectangular pink-granite basin; telegraphs visible on grass and paving, including for colourblind players | Fountain screenshot with readable banner; grayscale and colour-vision simulation shots |  |
| Portland | Union marker, Rail Conductor, Census Hen, Tech entry independent | Multiple interaction route checks |  |
| Portland | Printing loft visually distinct from station vista; Technocopia entry obvious; rail encounter unobstructed | Portland screenshot (printing block plus distant station) |  |
| Technocopia lobby | Entrance to lobby to floor 6 to lobby to outside works | Transition and save/Continue smoke |  |
| Technocopia lobby | Lift findable without UI guessing; lobby not confused with floor 6; no real security/access details modelled | Transition screenshots; content inspection |  |
| Technocopia floor 6 | Five stations identifiable without wall text; pH and ratio activities readable; co-op navigation and save/Continue intact | Station screenshots; mini-game readability check; save/Continue smoke |  |
| Southbridge | Miss Ramen, Totality, Betty's interaction independent | Tap/controller tests plus rights manifest |  |
| Southbridge | Each of the three sites identifiable from a 900p screenshot without reading labels; Totality shows factual attribution with original placeholder art | Three-site lineup screenshot; rights manifest check |  |
| Norwich | AAS marker true-location context, no false movie set | Plaque textual/content inspection |  |
| Norwich | Reads as normal downtown Worcester; AAS labelled with true 185 Salisbury Street location; west endpoint closed, east gate works | Plaque screenshot; traversal check |  |
| Lake | Water safe, Brine trigger, west gate visible | Rain telegraph screenshot plus traversal |  |
| Lake | Lake reads as long, inland, navigable; boss legible without relying on coloured water; no water collision added | Shore-with-boss screenshot, clear and rain; traversal check |  |
| All regions | No cars, no collision clipping, no rights violations | Asset scan plus host and Pixel smoke |  |
| All regions | No material P95/P99 regression without documented trade-off; no new per-frame rebuilt geometry | PERF checkpoints (see section c); render-cost harness output |  |
| All regions | HUD and telegraphs readable at 900, 720, and 540 internal rendering heights; grayscale and red-green deficiency simulation pass | Screenshots at all three heights, grayscale, and simulation |  |

Minimum visual acceptance shots (PDF section 18, p. 23), each at 900p Balanced,
720p Performance, and 540p thermal fallback where supported; day and rain for
exterior; nighttime if the game clock supports it; clean screenshot and HUD-on
screenshot: Market entrance from exterior; Market counter/Mabel close shot;
Golden Chicken phase telegraph; rainy Canal with canal line; Kelley peanut
top-oblique; Common fountain with readable banner; Portland printing block
plus distant station; Technocopia ground and Floor 6; Southbridge three-site
lineup; Norwich plaque; Quinsigamond shore with boss. Test single player and
four visible actors in a fixture; physical two-controller input for smoke,
physical four-controller isolation only if hardware is available.

Definition of done per region (PDF section 20, p. 25), applied to each row
above: topology (portals, story interactions, fight triggers still reachable);
recognition (a Worcester-aware viewer can recognise at least one genuine local
physical cue without a label); material (joins, drainage, wear follow causal
physical logic); narrative (new props do not leak spoilers or alter established
characters); accessibility (readability with grayscale/colour-vision simulation
and low resolution); performance (no material P95/P99 regression without
documented trade-off); source/IP (fact citations recorded; only original or
cleared art shipped); device (Pixel acceptance reported truthfully; never
relabel host tests as device tests).

## (c) Device-verification checklist (Pixel only)

Every item below is marked IMPLEMENTED_UNVERIFIED. That is the honest status:
none of it has been verified on the Pixel in this docs-only pass, and no item
may be relabelled as verified from host tests. Host regression is not device
verification (PDF section 20, p. 25; `docs/qa/release-criteria.md`).

Frame-time checkpoints (from `docs/qa/performance-checkpoints.md`; sustained
target 30 FPS, 33.33 ms frame budget; provisional device targets P50 and P95
at or below 33.33 ms, investigate P99 above 50 ms; protocol is 60 s warmup,
120 s measure, repeat 3 times, record commit, APK SHA256, device model,
Android version, resolution, refresh rate, player/controller counts, weather,
RNG seed, battery, charging, thermal status; never compare charging and
discharging runs as equivalent):

- [ ] PERF-01 Market exterior, idle, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-02 Market interior and counter, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-03 Opening Golden Chicken, Phase 1, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-04 Golden Chicken, Phase 2. Host only to date; device BLOCKED. IMPLEMENTED_UNVERIFIED
- [ ] PERF-05 Golden Chicken, Phase 3, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-06 Four-player Golden Chicken, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-07 District transition, Market to Canal, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-08 Repeated world traversal. Host only to date; not a device checkpoint yet. IMPLEMENTED_UNVERIFIED
- [ ] PERF-09 Heavy rain outdoors, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-10 Indoor transition during rain, on device (interiors must stay dry). IMPLEMENTED_UNVERIFIED
- [ ] PERF-11 Worcester Common, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-12 Historical map with discoveries, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-13 Technocopia research interaction, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-14 Bowl Builder, four players, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-15 Regional boss encounter, on device. Note: listed as BLOCKED_CONTENT_NOT_IMPLEMENTED for 11 of 14 bosses in the checkpoints file; that status is about content, not visuals, and must be rechecked before this item is run. IMPLEMENTED_UNVERIFIED
- [ ] PERF-16 Susano, stages 1 through 5. Synthetic fixture only; campaign reachability not proven. IMPLEMENTED_UNVERIFIED
- [ ] PERF-17 Broth Walker encounter, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-18 NPC-heavy environment, on device. IMPLEMENTED_UNVERIFIED
- [ ] PERF-19 Mural-heavy downtown. Listed as BLOCKED_CONTENT_NOT_IMPLEMENTED (downtown geography missing); must be rechecked before this item is run. IMPLEMENTED_UNVERIFIED
- [ ] PERF-20 Extended gameplay soak, 30 min thermal/memory, on device. IMPLEMENTED_UNVERIFIED

Thermal behaviour (no device measurement exists in the audit; the audit quotes
short, frozen, charging probes only, thermal status 0, which do not establish
live behaviour):

- [ ] Thermal status and headroom over a 30 minute live session, not a frozen fixture, on device. IMPLEMENTED_UNVERIFIED
- [ ] Render scaling fallback verified live: normal height cap 900, mild thermal 720, severe 540 at 30 FPS, with HUD text staying at window resolution (01-audit.md section 1, citing `docs/gfx.md`). IMPLEMENTED_UNVERIFIED
- [ ] No sustained thermal-related frame loss across a full area traversal in rain. IMPLEMENTED_UNVERIFIED

Visual check from the fixed oblique camera (the camera is one fixed oblique
`CameraFrame`, tiltY 0.8, tiltZ 0.55, offsetY -1.6; there is no per-area camera,
no orbit, no interior camera):

- [ ] Each of the 10 areas recognisable from the default camera at 900p without reading labels (Southbridge explicitly required by PDF p. 17; same test applied to all areas). IMPLEMENTED_UNVERIFIED
- [ ] Kelley peanut double-oval reads instantly from the default camera, confirmed by grayscale screenshot (PDF p. 10). IMPLEMENTED_UNVERIFIED
- [ ] Common fountain reads as boy on turtle atop a rectangular pink-granite basin from the default camera (PDF p. 11). IMPLEMENTED_UNVERIFIED
- [ ] Boss telegraphs (ground rings) and the 4-player HUD stay readable in every area with new geometry, in clear and rain, at 900, 720, and 540 heights. IMPLEMENTED_UNVERIFIED
- [ ] No new prop occludes a trigger, a gate plate, an NPC talk spot, or a boss telegraph from the fixed camera angle. IMPLEMENTED_UNVERIFIED
- [ ] Grayscale and red-green colour-vision deficiency simulation pass for telegraphs, route affordances, and research puzzle indications in every area (PDF p. 4; PDF p. 24 tripwire). IMPLEMENTED_UNVERIFIED
- [ ] Technocopia floor 6 tabletop props (at most 0.25 high) and overhead ducts (at least 2.3 above floor) keep sight lines from the oblique camera; 1-4 players can gather at a station without hiding controls. IMPLEMENTED_UNVERIFIED
- [ ] Lake telegraph contrast against water validated in clear and rain (03-scene-contract.md section 10). IMPLEMENTED_UNVERIFIED
- [ ] Day and rain states captured for every exterior area; nighttime captured if the game clock supports it (PDF p. 23). IMPLEMENTED_UNVERIFIED
- [ ] Interiors verified dry on device: no rain draw masks, puddles, or wet actors inside the Market hall or either Technocopia interior, including during an indoor transition while it rains outside (PERF-10). IMPLEMENTED_UNVERIFIED

Controller input:

- [ ] Physical two-controller input smoke on device for traversal and interaction in each re-hauled area (PDF p. 23). IMPLEMENTED_UNVERIFIED
- [ ] Physical four-controller isolation only if hardware is available (PDF p. 23). IMPLEMENTED_UNVERIFIED
- [ ] Four visible actors in a fixture, plus single-player fixture, on device (PDF p. 23). IMPLEMENTED_UNVERIFIED
- [ ] Scooters cannot clip through Kelley island boundaries; scooter mount/dismount on dodge still works with new geometry; scooters still auto-dismount indoors (03-scene-contract.md sections 3 and 6). IMPLEMENTED_UNVERIFIED

Save and Continue with new visuals:

- [ ] Save/Continue intact after the visual re-haul on device: no save format change, no migration required (PDF p. 24 tripwire; PDF section 18 exit condition for Sprint C). IMPLEMENTED_UNVERIFIED
- [ ] Technocopia floor 6 research quest logic and accessible panel views intact after the station kit lands; save and Continue intact (PDF p. 16). IMPLEMENTED_UNVERIFIED
- [ ] Convergence disc stays hidden until legitimately unlocked, on device (PDF p. 24). IMPLEMENTED_UNVERIFIED
- [ ] GL context loss: all new GL resources released and recreated on context loss, verified on device; no raw pointers into ephemeral world data held by GPU resources (PDF p. 24 tripwire). IMPLEMENTED_UNVERIFIED
- [ ] No new nonrecoverable JNI/GL or Android lifecycle behaviour on device (PDF p. 24 tripwire). IMPLEMENTED_UNVERIFIED

Baseline numbers the device runs must beat or match (quoted, not measured by
this worker; 01-audit.md section 5): best measured submission time was a
5-minute render-only fixture (4 player models, phase-2 chicken, 240 eggs,
simulation frozen) at 14.653 ms mean submission wall time, 13 draws, 216,960
dynamic-upload bytes; a 2-minute probe recorded 14.949 ms mean; the
pre-optimisation baseline in the same frozen counter scene was 51.512 ms.
These are submission wall time, not GPU execution time and not presented-frame
time. GPU execution time is unavailable (no timer query backend). Live
4-player combat frame time, district traversal frame time, rain frame time,
thermal behaviour over 30 minutes, and any P95/P99 on device are unmeasured
and therefore not claimable.

## (d) Known gaps and open decisions

### D1. Canal lock count: 48 vs 49. OPEN, do not resolve here.

The repo registry fact says 49 granite locks and the in-game Canal marker text
says "45 miles, 49 locks, last toll 1848" (`gameplay/world.h`, `worldText`,
Canal block). The PDF (p. 6) says NPS reports 48 and some accounts enumerate
49 using different conventions, and instructs: use NPS 48 for signage unless
an alternate count is explicitly attributed, or omit the count. The fact
register (02-fact-register.md) records this as DISPUTED and directs the same
action: change the in-game marker to 48 with NPS attribution, or drop the
count; do not leave 49 unqualified. This document records the conflict as open
and does not resolve it. The decision and the marker change belong to the
stream that owns the Canal work, with Boss's word where the fact register
requires it. QA must check the shipped marker text against whichever resolution
is chosen, and must fail the Canal row if 49 still appears unqualified.

### D2. Reference-pack gaps (reference/manifest.md, "Gaps" section; reference/areas.md)

No usable image was found for any of these five. The scene contract was
written to be buildable without them, but QA cannot verify the affected
details against a photo and must say so in the evidence for each area.

- Market interior photo: no CC-licensed interior photo of the Worcester Public
  Market was found on Commons. The Instagram Reel
  (https://www.instagram.com/reel/DHyzzm1Re0q/) tours the interior and the
  Kuru Kuru Ramen stall, and the carousel
  (https://www.instagram.com/p/DN_pb7qiRWR/) shows vendor stalls; both are
  social links in the manifest, not downloaded. The Market interior is
  therefore built from the scene contract (03-scene-contract.md section 1),
  not from a photo.
- Burnside Fountain close-up: no close-up of the boy-and-turtle figure or the
  pink granite basin was found in the downloaded set; the Common photos show
  the lawn and monuments at distance. The basin is documented as pink granite
  in 02-fact-register.md; use that plus the common-02.jpg panorama. The
  fountain silhouette cannot be photo-verified.
- Harding Street street-level photo: no CC street-level photo of Harding
  Street itself was found; the canal photos are of the waterway and stonework,
  and the Kelley Square photos cover the adjoining junction. The OSM tile and
  the downtown aerial cover layout only.
- Technocopia floor 6 interior: no photo of the sixth-floor workfloor was
  found; the Printers Building exterior and entrance are covered
  (portland-04.jpg, portland-05.webp). The interior is an authored space per
  02-fact-register.md, and the real lobby layout is unverified. Build from the
  scene contract, not from a photo.
- Norwich Street photo: no photo of Norwich Street was found; downtown
  Worcester facades (norwich-02.jpg, norwich-03.jpg) stand in for the
  streetscape. The 2024 Walking Dead: Dead City filming used Norwich Street
  with temporary boarded storefronts; that was a film set, not permanent
  streetscape, and the game must not carry permanent zombie set dressing
  (02-fact-register.md).

Related reference notes: no Google satellite tiles were downloaded; the USGS
aerials serve the same role and are public domain. portland-05.webp is WEBP
data, not JPEG; convert before use in the texture pipeline. greenhill-02.jpg
shows the Biotech Park area near Green Hill, not the park proper.
The George's mural rights are NOT cleared (02-fact-register.md); the game must
use an original placeholder and track the rights status as an asset field.
The George's sign photos show "Established 1917" in one image while the fact
register says the diner opened in 1918 and the neon dates to 1938; do not
assert a year in-game (reference/areas.md section 6).

### D3. The 6 static cache-slot constraint. OPEN, decide in Sprint A.

`GpuScene` has 6 static cache slots (01-audit.md section 1, citing `gfx.h:24`;
03-scene-contract.md, cross-area budget summary). The hall uses 1, the counter
uses 1, players use 4 (one per player, indices 2-5). A per-area facade cache
needs either more slots, a per-area swap on gate travel (the existing
detail-slot pattern), or one combined static model per area. The contract says:
decide in Sprint A; do not grow the slot count without profiling the memory
cost. This decision is still open as far as this document can verify; no
decision record was found in the files read. QA impact: if the slot count
grows, memory cost must be profiled and recorded, and the PERF checkpoints
must be re-run on device. If a per-area swap is chosen, gate-travel frame
time (PERF-07) and repeated traversal (PERF-08) become the gating checks.
Related stale-data note: the `worldText` detail literal is stale (01-audit.md
section 2; 40 chunks, 1 high plus 1 mid plus 1 low leaves 37 unloaded, not 5;
per area it would be 1 unloaded). If the HUD keeps a detail readout, it must
be computed from `DistrictWorld::lod`.

### D4. RTNPC v3 decision. OPEN, gated on Boss's word.

The roster route for the first city-life increment (Della, Ilya, Anselm; Boss
picked all three on 2026-11-09, proposal at
`~/workspace/ramen-time-world-first-slice-proposal.md`) needs an RTNPC v3
migration; the walk-up speaker route needs no save change but consequences
would not persist across Continue (05-city-life-gaps.md section 3). Nothing is
built yet and the route decision is still open and is Boss's call. Verified in
this copy: the roster is still RTNPC version 2
(`gameplay/worcester_npcs.h:137,144`, `gameplay/npc_memory.h:80`). QA impact:
no city-life NPC consequence may be claimed as persistent until the route is
decided and the migration (if any) is tested with save/Continue on device.
Sequencing from 05-city-life-gaps.md section 3: build Della and Ilya first,
then Anselm; do not start until Boss answers the route question; do not build
the ambient pedestrian system until this slice lands, because the slice
establishes the NPC visual identity pattern (one distinguishing part per NPC)
that pedestrians will reuse. Ambient pedestrians themselves are designed but
never built: `AmbientPedestrian` is defined with waypoint walking and pausing
but no pedestrian is ever stepped, drawn, or saved (01-audit.md section 4;
05-city-life-gaps.md section 2A).

### D5. Other open items QA must carry forward

- Susano, Broth Walker, Stuggle Brother, and Turtle Boy render paths were not
  read in the Sprint A audit; their visual state is UNVERIFIED (01-audit.md
  section 7). Do not assume Susano has a model or that the Stuggle Brother
  and Turtle Boy have distinct models.
- The PDF's source URLs [S01]-[S30] were not re-fetched in the audit
  (01-audit.md section 7). Any fact used in a public release must be rechecked
  against its source at build time, per the PDF's last-mile research rule
  (p. 27). Vendor lists change; whether the Public Market's current vendor
  list still includes Kuru Kuru Ramen is UNVERIFIED (02-fact-register.md).
- Union Station street number is DISPUTED (sources give both 2 and 34
  Washington Square); the game deliberately does not assert a number. Keep it
  that way. Union Station closure year is DISPUTED (boarded up 1972, closed
  1974, abandoned in the 1970s); keep the vague form "abandoned in the 1970s"
  (02-fact-register.md).
- Green Hill Park acreage is DISPUTED (470, 480, 482.4, and 549 for the estate
  at Andrew Green's death); the game under-claims as "almost 500 acres" and
  must not assert a single number (02-fact-register.md).
- Hurricane Betty's current operating status must never be asserted and must
  never enter dialogue, signage, or in-game documentation; the game keeps it
  strictly as an alternate-universe fictionalisation (02-fact-register.md).
  The PDF's audit step 0 cites `models.h` at `app/src/main/cpp/models.h`;
  that path is wrong, it is at `gameplay/models.h` (01-audit.md section 6).
  Any QA or build script using the PDF's path will fail.
- The Vance accountability quest is designed, not implemented, and needs its
  own design pass and Boss's word; it must not be folded into the visual
  sprints (05-city-life-gaps.md section 2C). NPC distribution is lopsided:
  5 of the 9 roster NPCs are in the Market, 3 in the Canal, 1 in Kelley
  Square, and 0 in the other 7 areas (05-city-life-gaps.md section 1). That is
  a city-life gap, not a visual-sprint defect, but it bounds what the re-haul
  alone can fix about the boss-hall feel.

## What this worker could not verify

- Whether any re-haul stream has actually delivered code. This copy contains
  no re-haul code (see the `WRS_BRICK_A` search note at the top), and this
  worker was docs-only by task. Every "After" entry is contract text, not a
  verified build.
- Any device measurement. No Pixel was available to this worker. All frame
  times, thermal behaviour, and visual checks in section (c) are
  IMPLEMENTED_UNVERIFIED by design.
- The PDF's source URLs [S01]-[S30] were not re-fetched, matching the audit's
  own limitation.
- The 6-slot cache decision (D3) and the RTNPC v3 route decision (D4) have no
  decision record in the files read; both are recorded as open.
- The 48 vs 49 lock count (D1) is recorded as open per the task instruction
  and the fact register; it is not resolved here.
