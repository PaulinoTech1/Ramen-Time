# World first slice: Della, Ilya, Anselm (UNLANDED design)

Status: DESIGN AND PREP ONLY. Nothing here has landed. The implementation
exists only as the unified diff at `docs/world-first-slice-unlanded.patch`
in this repo copy. Do not apply it, commit it, or push it without Boss's
explicit word on the save-format route (see "Approval still needed").

Source proposal: `~/workspace/ramen-time-world-first-slice-proposal.md`
(Boss picked all three characters on 2026-11-09). Gap analysis:
`~/workspace/ramen-time-visual-rehaul/05-city-life-gaps.md`, section 3.
Acceptance criteria: `docs/world.md`, "Acceptance for the first slice".

## 1. What the slice adds

Three Market regulars at the Steam Lantern, built on the existing roster
NPC system (`gameplay/worcester_npcs.h`) and the NPC memory system
(`gameplay/npc_memory.h`). No new quest engine, no new memory abstraction,
no new JNI, no XP, no ingredients, no rewards of any kind. Established
characters, dialogue, and quest behavior are unchanged.

| NPC | Id | Position | Hours | Voice | Ramen meaning |
| --- | --- | --- | --- | --- | --- |
| Della, bus driver on break | `BusDriverOnBreak`, `bus_driver_on_break` | Far seat (5.5, -2.5), moves to (-1.5, -2) | Market 12-16 | Happy-go-lucky, loud, hungry | Simple appetite and joy |
| Ilya, taxonomist | `Taxonomist`, `taxonomist` | Corner table (5.5, 3.5) | Market 10-16 | Intellectual, precise about categories, sloppy about everything else | Taxonomy |
| Anselm, silent regular | `SilentRegular`, `silent_regular` | Far stool (-5.5, -3) | Market 7-9 | Indifferent and cold, one-word answers | Routine and control |

Positions were chosen so each new NPC is at least 1.5 from every other
Market NPC (so `nearestNpc`, radius 2, can tell them apart) and so every
Market plaque stays clear: the Valentines plaque at (3, 2) is 2.92 from
Ilya's corner table, above the 2.5 clearance the
`historical_easter_eggs_tests` check enforces. Ilya sits at z 3.5 rather
than 3.0 for that clearance. All three are clear of the Market east and
west gates (radius-1 zones at x plus/minus 6.5, z 0); a player standing at
a gate is already excluded from talking by the existing `nearGate` guard,
so no new NPC can strand the party the way Silas once did.

## 2. Dialogue

Each NPC has four rotating lines in `kNpcDefs`, in ordinary language, no
moral labels, no boast that would trip the Geno boast-correction rule
(no new line names Geno, and nobody claims to be the best).

Della:
1. "Ha! Biggest bowl you have. I am starving, and the bus ran late, but my stomach did not."
2. "You are new here? Sit with me. Everyone sits with me eventually. I talk a lot."
3. "I was going to bring my friend next time. I forgot to ask her. I will ask her next time."
4. "Mara! Same recommendation as yesterday! ... What was it again? Never mind, surprise me."

Ilya:
1. "Chintan, paitan, tonkotsu. Three categories, and every broth in this city pretends it fits one."
2. "Taste it, do not label it, Okafor says. If I cannot name it, I cannot taste it. We disagree loudly."
3. "My notebook has forty-one broths. Forty-one, and the categories are still wrong. That is the interesting part."
4. "You cooked something new? Tell me exactly what went in the pot. Exactly. I lost my pen again."

Anselm:
1. "..."
2. "Same."
3. "No."
4. "Mm."

## 3. Consequence wiring (roster event system)

Three new `NpcEvent` bits record the consequences in the roster itself,
so each consequence is visible in the save record, not only in dialogue:
`ForgotOrder` (1u<<8, Della), `ClassifiedBroth` (1u<<9, Ilya),
`AcknowledgedRegular` (1u<<10, Anselm). None of them moves trust,
respect, resentment, or familiarity; `recordEvent` has no case for them,
so the relationship numbers stay exactly as the base game leaves them.

### Della: the seat and the forgotten order

After the first meeting she takes the seat next to the player's cooking
spot at the counter. Implementation: her def position is the far-end seat
(5.5, -2.5). `NpcRoster::posX/posZ` return the near seat (-1.5, -2)
whenever `Talked` is known for her, and `nearestNpc` uses `posX/posZ`,
so the move is visible to talk routing and to any future draw code that
reads the effective position. The seat changes the moment the first talk
ends, which matches the proposal ("after the first meeting").

On the first return talk, `talk()` returns the return line instead of
the rotation and sets `ForgotOrder`: "You are back! Same as last time?"
Later talks rotate the normal four lines. Interpretation call: the line
fires once, on the first return, not on every return. A greeting that
repeats identically on every visit would read as a stuck line; the once
firing matches the acknowledged-fact pattern used elsewhere in
`npc_memory.h`. Boss can change this to every return with a one-line
change (drop the `ForgotOrder` gate).

Co-op: any player can start the chat; she addresses the initiator by
player label through the existing talk path, and if the initiator
disconnects mid-chat the chat closes with no state held. The seat and
the greeting are party-wide (the roster is party-wide), not per player.

### Ilya: the notebook

When the player cooks a bowl with a broth Ilya has not classified while
he is present, he adds it to his notebook on the spot, once per broth.
Implementation: `noteBrothCookedInPresence(NpcRoster&, int brothIndex)`
in `worcester_npcs.h`, called from `Session::grantCookingRewards`
exactly once per finished bowl, with the broth index in
`kCookingBrothIds` order. It returns the line to display, or empty when
nothing is recorded. The classified set is `NpcState::classifiedBroths`,
one bit per broth index, persisted in RTNPC v3. The line is
"<Name> broth. Not in my taxonomy. It is now." For pressure_broth
(index 5) that is exactly the proposal line: "Pressure broth. Not in my
taxonomy. It is now." The display names live in `kIlyaBrothNames`, in
`kCookingBrothIds` order; if that order ever changes, the table must
change with it, and the host test pins pressure_broth at index 5.

Idempotence: a second bowl with the same broth returns empty and records
nothing, no matter which player cooked it. The entry is party-wide, and
the line is shown through the ambient text slot, the same slot the talk
path uses for roster dialogue. No XP and no ingredient is granted here;
the first-bowl XP still comes only from the existing RTCOOK mask.

Known edge, to verify on device: cooking runs in a modal, so Ilya's
`present` flag reflects the last exploration step before the modal
opened, not the clock at the moment the bowl finishes. A bowl started
at 09:59 and finished at 10:01 does not count, and a bowl started at
15:59 and finished at 16:01 does count. That is the conservative reading
("cooked in his presence" means present when cooking started). If Boss
wants completion-time presence instead, the hook must re-step the roster
from the clock at completion time.

Co-op: the notebook entry is recorded once no matter which player cooked
the bowl; the line is addressed to the head cook because the cooking
modal already names the head cook.

### Anselm: the nod

After three visits he nods once, no words. Implementation: `NpcState`
gains `visits` and `lastVisitDay`. `NpcRoster::step` runs every tick
during exploration, so the count is day-edged: when Anselm is present
and `lastVisitDay` is not the current day, `visits` increments and
`lastVisitDay` is set. Re-entering the Market on the same day counts
once. When `visits >= 3`, `talk()` returns the nod line instead of the
rotation and sets `AcknowledgedRegular`:
"(Anselm nods once, and goes back to his bowl.)"

Interpretation calls: (a) a visit is presence, not conversation, per the
proposal ("any player's presence counts as a visit", per party, not per
player); walking through the Market at 08:00 without talking to him
counts. (b) The nod appears on the third visit's talk and on later
talks, not only once ever; a nod is a repeatable greeting, not a reward.
The `AcknowledgedRegular` event records the first time it fired.
(c) The nod is a stage direction, not speech. The phone-HUD review must
confirm it reads as a gesture, not a spoken line, since the talk path
renders it as "Anselm (Silent Regular): (Anselm nods once, ...)".

## 4. Save-format impact

This is the decision Boss has to make. The patch implements the roster
route in full. The alternative (walk-up speakers) is described in
section 6.

### RTNPC v2 to v3 (`gameplay/worcester_npcs.h`)

`NpcId` grows 9 to 12 (`BusDriverOnBreak`, `Taxonomist`,
`SilentRegular` before `Count`); `kNpcCount` 9 to 12; `kNpcDefs` 9 to
12 entries. `NpcState` gains three fields, persisted for every NPC so
the record shape stays uniform: `visits` (Anselm), `lastVisitDay`
(Anselm), `classifiedBroths` (Ilya). Every other NPC leaves them zero.

Record shape: v1 is 8 NPCs x 6 numbers, v2 is 9 NPCs x 6 numbers, v3 is
12 NPCs x 9 numbers (familiarity, trust, respect, resentment,
knownEvents, lineIndex, visits, lastVisitDay, classifiedBroths). The
save writes "RTNPC 3". The loader accepts versions 1, 2, and 3 and reads
a version-dependent count and field width, following the exact pattern
of the v1 to v2 migration (Geno joining). An old record loads with the
new NPCs zeroed: a v2 save restores Mara through Geno exactly and meets
Della, Ilya, and Anselm for the first time, with visits 0, no
classified broths, and no first-slice events set. A v1 save does the
same plus Geno defaulted. Corrupt records, wrong versions, trailing
tokens, and out-of-range fields are rejected without mutating the loaded
roster, as before. The size bound rises 2048 to 4096; a v3 record is
under 500 characters worst case, so the bound is headroom, not a
tight fit.

### RTNPCMEM v1 to v2 (`gameplay/npc_memory.h`)

The three become memory subjects so the talk path records per-player
introductions and party-wide meetings for them: `Della`
(`npc.market.della`), `Ilya` (`npc.market.ilya`), `Anselm`
(`npc.market.anselm`), all Familiar tier (the default; no tier change
needed). `kMemorySubjectCount` goes 18 to 21. The save writes
"RTNPCMEM 2". The loader accepts v1 (18 records) and v2 (21 records);
a v1 record loads with the three new subjects zeroed. `Session::
memorySubjectForNpc` gains the three mappings, so `recordNpcTalkMemory`
records Introduced and MetBefore for them exactly as it does for Mara
through Geno. No new `NpcFact` is needed: the consequences live in the
roster events (section 3), and the memory store only carries the
introductions and meetings. The store stays bounded: 21 records at 24
bytes is 504 bytes, under the 512-byte test bound, and the serialized
record stays under the 2048-byte JNI cap asserted by the test.

### What does not change

No other save record changes. RTCOOK, RTCUST, RTQUEST, RTBROTH, and all
other versioned records are untouched. No existing NPC's def, position,
hours, lines, or relationship numbers change. `nearestNpc` behaves
identically for the nine existing NPCs (their effective position is
their def position). The Geno title scan and the boast-correction rule
are unaffected: no new line names Geno or claims to be the best.

## 5. Patch contents

`docs/world-first-slice-unlanded.patch`, 553 lines, 6 files, unified
diff against this copy's base. Apply with `patch -p1` from the repo
root. It does not apply to any other base without checking.

- `gameplay/worcester_npcs.h`: NpcId 9 to 12, three defs, three event
  bits, `NpcState` fields, day-edged visit counting in `step()`,
  `posX/posZ` and `nearestNpc` on effective positions, `talk()`
  consequence lines, `noteBrothCookedInPresence`, RTNPC v3 save/load.
- `gameplay/npc_memory.h`: three subjects, stable ids, RTNPCMEM v2
  save/load with v1 migration, roster-count comment updates.
- `gameplay/session.h`: `memorySubjectForNpc` mappings, and the Ilya
  hook in `grantCookingRewards` (one call site, ambient text slot).
- `tests/worcester_npcs_tests.cpp`: roster and schedule checks, Della
  seat and return-line test, Ilya notebook test (including idempotence
  and bad indexes), Anselm three-day visit test, RTNPC 3 roundtrip with
  first-slice state, v2 and v1 migration tests.
- `tests/npc_memory_tests.cpp`: 21 subjects, ids and tiers, RTNPCMEM 2
  roundtrip with first-slice facts, v1 migration test, updated bounds.
- `tests/geno_tests.cpp`: the `kNpcCount` assertion 9 to 12. This file
  pins the roster size, so the patch would be incomplete without it.

No draw code is included. The three NPCs are text-only until Sprint B
visual identity work gives each roster NPC a distinguishing part
(Della: bus-driver cap or high-visibility vest; Ilya: notebook and
misbuttoned coat; Anselm: flat cap and a spotless stacked bowl is a
scene detail, not a part). The patch deliberately does not touch
`drawDistrict`.

## 6. Approval still needed from Boss

One decision, with two options. Nothing lands until Boss picks one.

Option A (recommended, what the patch implements): the roster route.
Land the patch as written. Cost: RTNPC v2 to v3 and RTNPCMEM v1 to v2
migrations, both with old records loading zeroed as described in
section 4. Benefit: every consequence survives Continue, exactly once,
with no duplicated reward.

Option B: walk-up speakers. Add Della, Ilya, and Anselm as chat
speakers in `conversations.h` instead of roster NPCs. Cost: no save
change at all. Benefit: zero migration risk. Price: the consequences
do not persist across Continue. Della would sit at the far seat again,
Ilya's notebook would be empty again, and Anselm would need three more
visits after every Continue. The proposal and the world.md acceptance
criterion 4 (Save/Continue preserves the consequence) both point at
Option A, but the call is Boss's.

Three interpretation calls ride along with the decision and can be
changed with one-line edits before landing: (1) Della's return line
fires once, on the first return; (2) Anselm's nod appears on the third
visit's talk and later talks, and a visit is presence, not conversation;
(3) Ilya's presence is sampled from the last exploration step before
the cooking modal opened, not at bowl completion time.

Related but separate: Mabel as a memory subject (needed to wire
SharedRamen) is also a save-format question and can be decided together
with this one, but it is not in this patch and needs no decision for
this slice to land.

## 7. Verification done (in scratch, not in this copy)

The patch was generated by diffing edited copies against pristine base
copies in /tmp, so the hunks are mechanical, not hand-written. It was
applied with `patch -p1 --dry-run` and then for real to a scratch copy
of this repo, and the affected host test runners were compiled with
g++ 13.3 (`-std=c++20 -O0`) and run there. No full build was run, and
no game file in this copy was edited; the only files written here are
this doc and the patch.

- `patch -p1 --dry-run`: clean, all 6 files.
- `worcester_npcs_tests`: 1421 checks PASS (includes the new Della,
  Ilya, and Anselm blocks, the RTNPC 3 roundtrip, and the v2/v1
  migration tests).
- `npc_memory_tests`: 766 checks PASS (includes the 21-subject
  registry, the RTNPCMEM 2 roundtrip, and the v1 migration test).
- `geno_tests`: 35 checks PASS (roster size 12, title scan still
  green, no new line names Geno).
- `historical_easter_eggs_tests`: 266 checks PASS (all plaques clear
  of the new def positions, including the Valentines plaque at 2.92
  from Ilya).
- No em dashes anywhere in the patch or this doc.

## 8. Landing checklist (for whoever lands it, after Boss approves)

1. Apply the patch to a clean main checkout; confirm `patch -p1`
   applies with no rejects.
2. Run the full host regression (ctest) on the patched tree; the four
   runners above are necessary but not sufficient.
3. Phone-HUD review per world.md acceptance: voice, reading load,
   discovery leaks, repetition. In particular: Anselm's nod as a stage
   direction, Della's return line, and Ilya's notebook line shown
   through the ambient text slot.
4. Device verification on the Pixel: Della's seat visibly moves after
   the first meeting; Ilya's line fires when pressure_broth is cooked
   in his presence and never twice; Anselm nods on the third morning;
   Continue preserves all three and never duplicates them.
5. Confirm an old v2 save loads, plays, and re-saves as v3 with the
   three NPCs meeting the player for the first time.
