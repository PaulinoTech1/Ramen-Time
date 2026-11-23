# Ramen Time: Character Registry

Source of truth for code: `gameplay/players.h` (players),
`gameplay/conversations.h` (NPC bubbles + profiles). If this doc disagrees
with those headers, the headers win.

## The four players (fixed, not customizable)

Nobody picks a character. Each seat is a defined person with a fixed name,
color, and number (their 7-segment number glyph above the head, in the
player colour on a dark plate). The colors
are pinned in `tests/players_tests.cpp` because the native renderer draws
each player in their color; if the colors drift, the 3D figure no longer
matches the identity.

| Slot | Name | Color | Identity |
|---|---|---|---|
| P1 | June | Blue (.20, .68, .95) | The regular, first in every morning |
| P2 | Theo | Orange (1, .52, .18) | The night-shift cook's kid, here after close |
| P3 | Wren | Purple (.70, .40, .90) | The student, debating ramen between classes |
| P4 | Sol | Green (.30, .82, .50) | The night owl, last bowl before 2:13 AM |

HUD labels read "P1 (June)" etc.: the slot tag is kept (existing tests and
players rely on it) and the name is added. No player name collides with an
NPC name.

## NPCs (each one unique)

Every conversation speaker has a distinct glyph, bubble color (which is
also their 3D figure color in the renderer), blip pitch/length, home,
routine, and quirk. The district text lists who is nearby with their
profile (`nearbyProfiles`), so the world names people instead of showing a
generic crowd.

| Speaker | Glyph | Bubble / figure color | Blip | Home | Routine | Quirk |
|---|---|---|---|---|---|---|
| Kuru Kuru cook | 🍜 | Gold #FFD24A | 660 Hz / 90 ms | Kuru Kuru counter | First pot at dawn, every morning | Judges broth by steam posture |
| Mira | ✨ | Blue #7FD4FF | 880 Hz / 70 ms | Canal table | Winter evenings, after the plant watering | Remembers books she never finished |
| Eli | 📖 | Green #B8E986 | 520 Hz / 80 ms | Canal table | Winter evenings, after the plant watering | Rehearses greetings, then says hello |
| Tess - bowl runner | 🏃 | Orange #FF9E6B | 740 Hz / 60 ms | Market, bowl route | Lunch rush, 508 to the door | Labels even the empty bowls |
| Bram - noodle porter | 🥾 | Purple #C9A0FF | 440 Hz / 100 ms | Canal towpath | Morning route, Kelley Square to Polar Park | Counts noodles; they refuse the census |
| The clean floor panel | 🌫 | Grey #9AA5B1 | 330 Hz / 120 ms | The clean floor panel | After the fortune teller leaves | Nobody is here |

Notes:

- The cook's figure was white; it is now gold, matching her bubble.
- Tess and Bram previously shared one teal figure; they now draw in their
  own bubble colors (Tess orange in the Market, Bram purple in the Canal).
- Mira and Eli are the winter romance couple (Two Bowls in Winter). Their
  story lives in `gameplay/winter_romance.h`; their ambient lines do not
  replace or advance it.
- The fortune teller has no chat slot: she is the mandatory encounter in
  `gameplay/fortune.h`, and the empty panel is what remains after she moves
  on. The panel is listed in the district text only after she is met.

## Story NPCs (not conversation speakers)

- **The hospital visitor** (Solo Bowl, Quest 01): a young man who orders
  two bowls to go near the hospital, then one. See
  `gameplay/hospital.h` and `docs/narrative/quest_catalog.md`.
- **The Market customer** (The Right Ramen, Quest 02): the financially
  struggling man and the stray cat. See `gameplay/narrative.h`.
- **The Market cat** and strays: see `gameplay/cats.h`. Fictional
  cat-safe ramen only; the real-cats-must-not-be-fed-human-ramen notice
  stands.

## Rules

- Do not reuse a character ID for an unrelated NPC.
- Do not invent a contradictory backstory for an established character;
  extend, do not rewrite.
- A character's story is not a reward dispenser: witnessing grief, poverty,
  or loss grants no combat power.

## NPC memory tiers (The People Remember)

Every authored NPC has a memory tier in `gameplay/npc_memory.h`; see
`docs/narrative/npc_memory.md` for the full system. Tier 3 (Mira, Eli)
derives continuity from WinterRomance and is never duplicated. Tier 2
(Okafor, Vance, Silas, Ana and Ben, the Technocopia engineer, broth
optimizer, and chemist) keeps bounded event facts. Tier 1 (the Steam
Lantern cook, Mara, Dev, Abernathy, Priya, the Stuggle Brother, and the
remaining Technocopia researchers) keeps only introductions and one or two
meaningful facts. Tier 0 background pedestrians have no subject and no
record. A character's tier is fixed by authorship; repeated talk never
promotes anyone.
