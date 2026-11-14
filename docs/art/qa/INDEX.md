# Stage G host-render QA record

Host renders, NOT device screenshots. Every image here was rasterized on the
host from the actual model builders (the same dispatchers native.cpp calls),
with flat part colors and 3-band toon shading from face normals. No textures,
no shadow map, no outline, no post-processing. The renders prove what the
builders emit; they do not prove what the Pixel shows. Device evidence is
still owed (see ANIME_WORCESTER_QA_REPORT.md).

## How to read these images

- Each figure is framed to its own bounds, so figures are NOT to a common
  scale. Reed and Inez look smaller because their player-number marker rows
  are wider, not because the figures are shorter.
- Front views face +Z (the figure's facing). Quarter views are yaw 35,
  pitch -12.
- The white sphere floating in front of every player's knees is the HELD
  EGG, placed identically by the legacy builder (models.h, part 4). It is
  not a defect. The row of white boxes above each player's head is the
  player-number marker row (slot + 1 boxes), also legacy-identical.
- NPCs face their authored direction (look.facing, baked by the builder
  exactly as the legacy builder does). Ben and roster NPC 6 face sideways
  by design; they are not rotated in error.
- The Market hall has no ceiling: floor slab, low walls, and an open beam
  frame. Hanging lanterns attach to that frame. Exterior full-hall views
  were taken and discarded because the framing hides the stalls; the six
  Market views below are the judged record.

## Files

- `player-<name>-front.png`, `player-<name>-quarter.png`: all 12 playable
  characters, neutral expression, idle, no health bar (24 files).
- `golden-p<1|2|3>-front.png`, `golden-p<1|2|3>-quarter.png`: Golden Chicken
  phases 1-3 (6 files).
- `boss-<slug>-front.png`, `boss-<slug>-quarter.png`: the 14 seals plus the
  3 optional pigs (34 files). Slugs: kettle, census, glassbeak, rail,
  brine, chalk, lattice, blizzard, orchard, chimney, bellringer,
  archivist, broker, lantern, chashu, tonkotsu, truffle.
- `susano-s<1..5>-front.png`, `susano-s<1..5>-quarter.png`: the Susano
  Chicken at all 5 escalation stages (10 files).
- `npc-<tag>.png`: all 54 NPC looks, front view. Tags: roster0-8,
  south0-3, ben, regular, cook, walkup0-37 (54 files).
- `market-hall-front.png`, `market-hall-quarter.png`,
  `market-hall-oblique.png`: hall stalls + polish (scene + polish merge,
  as native.cpp draws it).
- `market-props-quarter.png`: counter props alone (bottles, rails, boxes;
  floats without the counter it sits on, by construction).
- `market-interior-oblique.png`: interior dressing alone (lanterns, crates,
  signs, arch posts).
- `market-counter-quarter.png`: counter + props + interior merge, as
  native.cpp:280 composes it.
- `sheet-players.png`, `sheet-bosses.png`, `sheet-npcs.png`: contact sheets
  of the individual renders above, for at-a-glance review.

## Verdicts

Per-figure verdicts, measured separations, budgets, and the defect list are
in `../ANIME_WORCESTER_QA_REPORT.md`. Two findings came out of these renders
plus the part-bounds probes behind them: the dodge-state shoe dip (fixed in
Stage G batch 1) and the Bellringer bell hidden inside its tower (deferred
to Boss; legacy-inherited, needs an art-direction call, not a QA patch).
