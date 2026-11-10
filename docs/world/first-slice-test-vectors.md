# First slice landing test vectors: Della, Ilya, Anselm

Status: PREP ONLY. The patch stays unlanded until Boss picks the route.

Nothing in this document is implemented. No code in this copy has been
changed by this prep work. No save format has been changed. This file
is the exact landing test-vector list for the w18 patch, to be run by
whoever lands it after Boss approves a route. Do not apply the patch,
commit it, or push it on the strength of this file alone.

Base: main HEAD 10db7c0f. This copy is
~/workspace/ramen-time-workers/g04. Prep worker g04, 2026-11-10. Work
runs until 18:00 EST 2026-11-10.

Sources read for this prep (all read-only, none edited):

- w18 design: ~/workspace/ramen-time-workers/w18/docs/world-first-slice-design.md
  (304 lines).
- w18 patch: ~/workspace/ramen-time-workers/w18/docs/world-first-slice-unlanded.patch
  (553 lines, 6 files). The patch is NOT in this copy.
- b09 implementation prep:
  ~/workspace/ramen-time-workers/b09/docs/world/first-slice-implementation-prep.md
  (745 lines, 29 dialogue lines, full Route B spec).
- Base verified in this copy before writing: gameplay/worcester_npcs.h
  has kNpcCount 9, RTNPC v2, 9 NPCs (Mara through Geno);
  gameplay/npc_memory.h has kMemorySubjectCount 18, RTNPCMEM v1;
  gameplay/cooking.h has kCookingBrothIds in order chintan, paitan,
  tonkotsu, chicken, vegetable, pressure, so pressure_broth is index 5.

Acceptance this list is measured against (docs/world.md, "Acceptance
for the first slice"): distinct first meeting and return; a meaningful
consequence shown through behavior or scene detail; bounded knowledge;
Save/Continue preserves the consequence without duplicating rewards;
solo and co-op understandable including interrupted dialogue; phone-HUD
review for voice, reading load, discovery leaks, and repetition;
established characters, dialogue, and quest behavior unchanged.

No em dashes anywhere in this document.

## 0. How to use this list, and what is out of scope

Each vector has an id, a setup, an action, and the exact expected
result. A vector passes only when the expected result matches exactly,
including the exact quoted strings. Where a vector names a host test
runner, the check belongs in that runner. Where a vector is marked
DEVICE, it runs on the Pixel by Boss's hand after the host regression
is green; host tests cannot prove it.

Route note: every vector below assumes Route A (the roster route, what
the w18 patch implements). If Boss picks Route B (walk-up speakers, no
save change), vectors SF-01 through SF-08, M-04, M-05, D-07, D-08,
I-11, I-12, A-09, A-10, and N-04 are void, and the Route B session
reset vectors in section 7 replace them: a fresh session has no flags
set, the flags set within a session, and a second fresh session
(simulating Continue with no save of the flags) has them clear again.
Do not run Route A vectors against a Route B landing, or the reverse.

Not in the w18 patch, and therefore not covered by these vectors: the
14 extra dialogue drafts in b09 sections 2 to 4 (first-meeting
openers, exit lines, extra rotating alternates, and the five per-broth
notebook lines other than pressure_broth). If Boss wants any of them
added at landing, add host tests pinning their exact strings first,
the same way the vectors below pin "Same as last time?" and "Pressure
broth. Not in my taxonomy. It is now." Do not treat an unpinned added
line as covered.

Interpretation calls baked into the vectors below (w18's calls, b09
agrees, each changeable with a one-line edit before landing except
I-09, which is not a one-line edit):

1. Della's return line fires once, on the first return (vectors D-05,
   D-06, N-01).
2. Anselm's nod appears on the third visit's talk and on later talks,
   not only once ever (vectors A-05, A-06, N-03).
3. A visit is presence, not conversation (vectors A-07, A-08).
4. Ilya's presence is sampled from the last exploration step before
   the cooking modal opened, not at bowl completion time (vector I-09).
5. Della's seat moves the moment the first talk ends (vectors D-04,
   D-07).

Vector totals: shared save format 8, Della 10, Ilya 12, Anselm 10,
must-not-happen boundaries 10, memory 6, regression 5, device 5.
Total: 66 vectors.

## 1. Shared save-format vectors (Route A only)

Record shapes, from the w18 patch:

- RTNPC v1: 8 NPCs x 6 numbers. RTNPC v2: 9 NPCs x 6 numbers. RTNPC
  v3: 12 NPCs x 9 numbers per NPC (familiarity, trust, respect,
  resentment, knownEvents, lineIndex, visits, lastVisitDay,
  classifiedBroths). The save writes "RTNPC 3". Size bound rises
  2048 to 4096; a v3 record is under 500 characters worst case.
- RTNPCMEM v1: 18 subjects. RTNPCMEM v2: 21 subjects. The save writes
  "RTNPCMEM 2".
- New event bits: ForgotOrder 1u<<8 (Della), ClassifiedBroth 1u<<9
  (Ilya), AcknowledgedRegular 1u<<10 (Anselm). New NpcState fields,
  persisted for every NPC so the record shape stays uniform: visits,
  lastVisitDay, classifiedBroths. Every NPC other than the one that
  uses a field leaves it zero.

SF-01 RTNPC v3 roundtrip is exact. Setup: a roster with first-slice
state set (Della talked to twice so ForgotOrder fired, Ilya classified
pressure_broth, Anselm visited on three distinct days). Action: save
with saveNpcRoster, then load with loadNpcRoster, then save again.
Expected: the saved record starts "RTNPC 3 "; the load succeeds; the
second save equals the first save byte for byte; restored Della has
ForgotOrder set; restored Ilya has classifiedBroths == (1u<<5);
restored Anselm has visits == 3 and lastVisitDay == 3; restored Della
keeps the near-counter seat (posX -1.5, posZ -2).

SF-02 RTNPC v2 migration loads with the new NPCs zeroed. Setup: a
hand-built v2 record (9 NPCs x 6 numbers, correct mealHash), with Mara
set to familiarity 2, trust 5, respect 5, knownEvents 1 (Talked),
lineIndex 0, and the other eight NPCs zero. Action: load it.
Expected: the load succeeds; Mara restores exactly (familiarity 2,
Talked set); Della (index 9), Ilya (index 10), and Anselm (index 11)
all have familiarity 0, knownEvents 0, visits 0, lastVisitDay 0, and
classifiedBroths 0; no first-slice event bit is set for any of them.

SF-03 RTNPC v1 migration loads with Geno and the new NPCs defaulted.
Setup: a hand-built v1 record (8 NPCs x 6 numbers, correct mealHash).
Action: load it. Expected: the load succeeds; Geno (index 8) defaults
to familiarity 0 and lineIndex 0; Della, Ilya, and Anselm default to
zero exactly as in SF-02.

SF-04 Corrupt RTNPC records are rejected without mutating the loaded
roster. Setup: a valid v3 record loaded into a roster, then each bad
input in turn. Action: attempt to load each of: an empty string; a
wrong-version record ("RTNPC 4 0\n0"); a record with a flipped payload
character (hash mismatch); a record with trailing tokens after the
last number; a record with visits above 100000 or lastVisitDay above
100000; a record with classifiedBroths >= 64; a record larger than
4096 bytes. Expected: every load returns false, and the roster still
saves identically to its pre-attempt save after each rejection.

SF-05 RTNPCMEM v2 roundtrip is exact. Setup: a memory store with
first-slice facts recorded (Della Introduced and MetBefore, Ilya
MetBefore, plus the pre-existing Mara and Vance facts from the base
test). Action: save with saveNpcMemory, load, save again. Expected:
the load succeeds; the second save equals the first save byte for
byte; Della Introduced and Ilya MetBefore restore.

SF-06 RTNPCMEM v1 migration loads with the new subjects zeroed.
Setup: a hand-built v1 record (18 subjects x 7 numbers, correct
mealHash) with Mara set to facts 3 (Introduced and MetBefore),
introducedMask 1, ackDay 1, and the other subjects zero. Action: load
it. Expected: the load succeeds; Mara restores (Introduced and
MetBefore set); Della, Ilya, and Anselm all have facts == 0, no
introductions, no acknowledged lines.

SF-07 Corrupt RTNPCMEM records are rejected without mutating the
store. Setup: a valid v2 record loaded into a store, then each bad
input in turn. Action: attempt to load each of: an empty string; a
wrong-version record ("RTNPCMEM 3 0\n"); a record with a flipped
character (hash mismatch); a record larger than 4096 bytes; a
truncated record; a record with an unknown fact bit (65536) in any
subject; a record with an introduced or helped mask of 16; a record
with lastVariant 3; a record with 22 subject entries (trailing
tokens). Expected: every load returns false, and the store still saves
identically to its pre-attempt save after each rejection.

SF-08 No other save record changes, and the roster size pins at 12.
Setup: the patched tree. Action: inspect the save/load sites and run
the geno suite. Expected: RTCOOK, RTCUST, RTQUEST, RTBROTH, and all
other versioned records are untouched by the patch; kNpcCount == 12;
the Geno title scan still passes with the exact title "Tenka Manmen
no Hasha · Ajitama Musō no Shinsen"; no new line names Geno.

## 2. Della vectors (D-01 to D-10)

Def: id BusDriverOnBreak, idStr "bus_driver_on_break", name "Della
(Bus Driver on Break)", Market, far seat (5.5, -2.5), hours 12-16.
Near seat after the first meeting: (-1.5, -2). Voice:
happy-go-lucky, loud, hungry. Return line: "You are back! Same as
last time?"

D-01 Schedule. Setup: a fresh roster. Action: step at 08:00, 11:00,
13:00, and 16:00 in the Market, and at 13:00 in the Canal District.
Expected: Della is absent at 08:00 and 11:00, present at 13:00,
absent at 16:00, and absent in the Canal District at 13:00.

D-02 Starting seat. Setup: a fresh roster stepped to 13:00 in the
Market. Action: read posX/posZ and call nearestNpc at (5.5, -2.5).
Expected: posX == 5.5 and posZ == -2.5; nearestNpc(5.5, -2.5) is
BusDriverOnBreak.

D-03 First talk is the rotation opener. Setup: as D-02. Action: call
talk(BusDriverOnBreak) once. Expected: the returned line contains
"Biggest bowl"; Talked is set for Della; familiarity grew by exactly
1; ForgotOrder is not set.

D-04 Seat moves the moment the first talk ends. Setup: as D-03, after
the first talk. Action: read posX/posZ and call nearestNpc at
(-1.5, -2). Expected: posX == -1.5 and posZ == -2; nearestNpc(-1.5,
-2) is BusDriverOnBreak; the far seat (5.5, -2.5) no longer routes
to Della.

D-05 First return talk fires the return line once. Setup: as D-04.
Action: call talk(BusDriverOnBreak) a second time. Expected: the
returned line contains "Same as last time?"; ForgotOrder is now set.

D-06 Later talks rotate and never repeat the return line. Setup: as
D-05. Action: call talk(BusDriverOnBreak) a third and fourth time.
Expected: neither returned line contains "Same as last time?"; both
come from the four rotating lines; ForgotOrder stays set.

D-07 Seat survives Save/Continue. Setup: a roster in the D-05 state.
Action: save as RTNPC v3, load into a fresh roster, read posX/posZ.
Expected: the load succeeds; posX == -1.5 and posZ == -2; ForgotOrder
is still set; the next talk rotates instead of repeating the return
line.

D-08 A v2 save meets Della for the first time. Setup: the SF-02
migrated roster, stepped to 13:00 in the Market. Action: read the seat
and call talk(BusDriverOnBreak) twice. Expected: the seat is the far
seat (5.5, -2.5) before the first talk; the first talk returns a
rotating line, not the return line; the seat moves to (-1.5, -2)
after it; the second talk returns the return line.

D-09 Co-op: party-wide seat and greeting, clean disconnect. Setup: a
two-player session with Della present. Action: player 2 starts the
chat and ends it; then player 1 talks to her. Expected: the seat moved
after player 2's talk; player 1's talk is the return line, not a
fresh first meeting; if the initiator disconnects mid-chat, the chat
closes and no partial talk state is held (no Talked set by an
unfinished chat, no ForgotOrder set by an unfinished chat).

D-10 Separation and gate clearance. Setup: a roster stepped to 13:00
in the Market. Action: check distances from Della's far seat and near
seat to every other Market NPC, and to the Market east and west gates
(radius-1 zones at x plus/minus 6.5, z 0). Expected: each seat is at
least 1.5 from every other Market NPC, so nearestNpc at radius 2 can
tell them apart; neither seat is inside a gate zone; a player standing
at a gate is still excluded from talking by the existing nearGate
guard.

## 3. Ilya vectors (I-01 to I-12)

Def: id Taxonomist, idStr "taxonomist", name "Ilya (Taxonomist)",
Market, corner table (5.5, 3.5), hours 10-16. Voice: intellectual,
precise about categories, sloppy about everything else. Notebook
line pattern: "<Name> broth. Not in my taxonomy. It is now."
kCookingBrothIds order (cooking.h): 0 chintan, 1 paitan, 2 tonkotsu,
3 chicken, 4 vegetable, 5 pressure. Display names in kIlyaBrothNames
order: Chintan, Paitan, Tonkotsu, Chicken, Vegetable, Pressure.

I-01 Schedule. Setup: a fresh roster. Action: step at 08:00, 09:00,
11:00, 13:00, and 16:00 in the Market. Expected: Ilya is absent at
08:00 and 09:00, present at 11:00 and 13:00, absent at 16:00.

I-02 Corner table and plaque clearance. Setup: the def. Action: read
the position and measure to the Valentines plaque at (3, 2).
Expected: the position is (5.5, 3.5); the distance to the plaque is
2.92, above the 2.5 clearance the historical_easter_eggs_tests check
enforces; the position is at least 1.5 from every other Market NPC.

I-03 Absent Ilya records nothing. Setup: a fresh roster with no step
(or stepped to 08:00 in the Market). Action: call
noteBrothCookedInPresence(r, 5). Expected: the return is empty;
classifiedBroths == 0; ClassifiedBroth is not set.

I-04 Pressure broth classifies on the spot. Setup: a roster stepped
to 11:00 in the Market (Ilya present). Action: call
noteBrothCookedInPresence(r, 5). Expected: the return is exactly
"Pressure broth. Not in my taxonomy. It is now."; classifiedBroths
== (1u<<5); ClassifiedBroth is set.

I-05 Same broth classifies once. Setup: as I-04, after the first
call. Action: call noteBrothCookedInPresence(r, 5) again. Expected:
the return is empty; classifiedBroths is still (1u<<5); no new event
is recorded.

I-06 A second broth classifies separately. Setup: as I-05. Action:
call noteBrothCookedInPresence(r, 0). Expected: the return is exactly
"Chintan broth. Not in my taxonomy. It is now."; classifiedBroths ==
((1u<<5)|(1u<<0)).

I-07 Every broth has its exact line. Setup: a fresh roster stepped to
11:00 in the Market. Action: call noteBrothCookedInPresence once per
index 0 through 5, in order. Expected: the returns are exactly
"Chintan broth. Not in my taxonomy. It is now.", "Paitan broth. Not
in my taxonomy. It is now.", "Tonkotsu broth. Not in my taxonomy. It
is now.", "Chicken broth. Not in my taxonomy. It is now.",
"Vegetable broth. Not in my taxonomy. It is now.", and "Pressure
broth. Not in my taxonomy. It is now."; after all six,
classifiedBroths == 0x3F (bits 0 through 5 set).

I-08 Bad indexes record nothing. Setup: a roster stepped to 11:00 in
the Market. Action: call noteBrothCookedInPresence(r, -1) and
noteBrothCookedInPresence(r, 6). Expected: both returns are empty;
classifiedBroths == 0; ClassifiedBroth is not set.

I-09 Presence is sampled at cooking start, not at bowl completion.
Setup: a roster stepped to 09:59 in the Market (Ilya absent), then a
bowl finished at 10:01 without re-stepping; and separately a roster
stepped to 15:59 (Ilya present), then a bowl finished at 16:01
without re-stepping. Action: call the notebook hook for pressure_broth
in each case, through Session::grantCookingRewards. Expected: the
09:59 start does NOT classify (return empty, no bit set); the 15:59
start DOES classify (exact pressure line, bit set). This is the
conservative reading of "cooked in his presence". If Boss wants
completion-time presence instead, this vector changes and the hook
must re-step the roster from the clock at completion time; that is not
a one-line edit.

I-10 Hook call site: exactly once per finished bowl, ambient slot, no
reward. Setup: a session with Ilya present. Action: finish one bowl
with pressure_broth through grantCookingRewards, then finish a second
bowl with the same broth. Expected: the hook is called exactly once
per finished bowl; the first bowl shows the notebook line through the
ambient text slot (the same slot the talk path uses for roster
dialogue); the second bowl shows nothing from Ilya; no XP and no
ingredient is granted by the hook; the first-bowl XP still comes only
from the existing RTCOOK mask.

I-11 Notebook survives Save/Continue and never re-fires. Setup: a
roster with pressure_broth classified (I-04 state). Action: save as
RTNPC v3, load into a fresh roster, step to 11:00 in the Market, and
call noteBrothCookedInPresence(r, 5). Expected: the load succeeds;
classifiedBroths == (1u<<5) after the load; the post-Continue call
returns empty; a different broth (index 0) still classifies after
Continue.

I-12 A v2 save starts Ilya's notebook empty. Setup: the SF-02
migrated roster, stepped to 11:00 in the Market. Action: call
noteBrothCookedInPresence(r, 5). Expected: the return is the exact
pressure line; the bit was 0 before the call, so the migration did
not leak any classified broth from the old record.

## 4. Anselm vectors (A-01 to A-10)

Def: id SilentRegular, idStr "silent_regular", name "Anselm (Silent
Regular)", Market, far stool (-5.5, -3), hours 7-9. Voice:
indifferent and cold, one-word answers. Nod line: "(Anselm nods once,
and goes back to his bowl.)" Visits count distinct days of presence,
per party, not per player, and not per conversation.

A-01 Schedule. Setup: a fresh roster. Action: step at 08:00, 09:00,
and 13:00 in the Market, and at 08:00 in the Canal District.
Expected: Anselm is present at 08:00 in the Market, absent at 09:00
and 13:00, and absent in the Canal District at 08:00.

A-02 Day 1 counts one visit. Setup: a fresh roster. Action: step
with clock day 1, 08:00, Market. Expected: visits == 1 and
lastVisitDay == 1.

A-03 Same-day re-entry counts no second visit. Setup: as A-02.
Action: step again with clock day 1, 08:00, Market, twice more.
Expected: visits is still 1 and lastVisitDay is still 1.

A-04 Day 2 counts two visits, and the talk is still the rotation.
Setup: as A-03. Action: step with clock day 2, 08:00, Market, then
call talk(SilentRegular). Expected: visits == 2; the returned line is
one of the four rotating lines ("...", "Same.", "No.", "Mm."), not
the nod; AcknowledgedRegular is not set.

A-05 Day 3 counts three visits, and the talk is the nod. Setup: as
A-04. Action: step with clock day 3, 08:00, Market, then call
talk(SilentRegular). Expected: visits == 3; the returned line contains
"nods once"; AcknowledgedRegular is now set.

A-06 The nod repeats on later talks. Setup: as A-05. Action: step
with clock day 4, 08:00, Market (visits == 4), then call
talk(SilentRegular) twice. Expected: both talks return the nod line;
AcknowledgedRegular stays set (the event bit records the first firing
and is not duplicated). This is the repeat-by-design interpretation
call; the once-ever alternative would return the one-word rotation
here instead.

A-07 Presence counts, conversation does not matter. Setup: a fresh
roster. Action: step with clock day 1, 08:00, Market, and do NOT call
talk. Expected: visits == 1. Walking through the Market at 08:00
without talking to him counts as a visit.

A-08 Visits are per party, not per player. Setup: a session with two
players present in the Market at 08:00 on day 1. Action: step once
with both players present. Expected: visits increments by exactly 1,
not 2; any player's presence counts as one party visit.

A-09 Visits survive Save/Continue and the nod needs no fourth visit.
Setup: a roster in the A-05 state (visits 3, lastVisitDay 3).
Action: save as RTNPC v3, load into a fresh roster, step to day 3,
08:00, Market, then call talk(SilentRegular). Expected: the load
succeeds; visits == 3 and lastVisitDay == 3 after the load; the step
on the same day does not increment visits; the talk returns the nod
line.

A-10 A v2 save starts Anselm at zero visits. Setup: the SF-02
migrated roster. Action: step with clock day 1, 08:00, Market, then
day 2, then day 3, calling talk on day 3. Expected: visits counts 1,
2, 3 across the three days; the day 3 talk returns the nod; before day
3 no talk returned the nod.

## 5. Must-not-happen boundaries (N-01 to N-10)

These are the failure modes the landing must prove absent. Each one is
a veto: any single failure blocks landing, even if every vector in
sections 1 to 4 passes.

N-01 Della's return line never fires twice. After D-05, no later
talk, no Save/Continue cycle, and no re-entry to the Market returns
"Same as last time?" again. The ForgotOrder bit is the gate; dropping
the gate would be a behavior change, not a fix.

N-02 Ilya's notebook line never repeats per broth. After I-04, no
later bowl with the same broth, no Save/Continue cycle, and no second
player cooking the same broth produces the line again. Each of the six
broth bits is set at most once.

N-03 Anselm's AcknowledgedRegular event never double-counts. The nod
may repeat (A-06), but the event bit is set once; no counter, no XP,
and no reward increments on repeat nods.

N-04 Consequences never leak across Continue in either direction. A
v2 record loaded and re-saved as v3 must NOT carry any first-slice
state it never had (SF-02, D-08, I-12, A-10). A v3 record loaded
after Continue must NOT reset first-slice state it already had (D-07,
I-11, A-09).

N-05 A v2 record never fails to load. A v1 record never fails to
load. Old saves are loadable or the landing is broken, even if the
new NPCs work. See SF-02 and SF-03.

N-06 A corrupt record never mutates the loaded roster or memory
store. Every rejection in SF-04 and SF-07 leaves the destination
byte-identical to its pre-attempt save. A failed load must not
half-apply: no NPC keeps a new value from a rejected record.

N-07 No XP, no ingredient, and no reward of any kind comes from any
first-slice consequence. Della's seat, Della's return line, Ilya's
notebook entry, and Anselm's nod grant nothing. The only XP in play
is the pre-existing first-bowl XP from the RTCOOK mask (I-10).

N-08 No relationship number moves for the new consequences. Trust,
respect, and resentment do not move for Della, Ilya, or Anselm on any
first-slice event; recordEvent has no case for ForgotOrder,
ClassifiedBroth, or AcknowledgedRegular. Familiarity moves only by
the standard plus 1 per talk, exactly as for every roster NPC.

N-09 No existing NPC changes. Mara through Geno keep their defs,
positions, hours, lines, and relationship behavior exactly; nearestNpc
behaves identically for the nine existing NPCs (their effective
position is their def position); the Geno title scan is green; no new
line names Geno or claims anyone is the best. See SF-08 and R-03.

N-10 No Route B leakage into a Route A landing. If Route A lands, the
persistence mechanism must be the RTNPC v3 and RTNPCMEM v2 records,
not session-only flags. Quitting to title and continuing must preserve
all three consequences (D-07, I-11, A-09). If Boss picks Route B
instead, this vector inverts: nothing persists across Continue, and
world.md acceptance criterion 4 fails for all three characters by
design, which is the price Boss accepted.

## 6. Memory vectors (M-01 to M-06)

M-01 Registry: 21 subjects, stable ids, Familiar tier. Setup: the
patched npc_memory.h. Action: iterate all subjects. Expected:
kMemorySubjectCount == 21; memorySubjectId(Della) ==
"npc.market.della"; memorySubjectId(Ilya) == "npc.market.ilya";
memorySubjectId(Anselm) == "npc.market.anselm"; all three are
Familiar tier; no id is duplicated and no existing id changed.

M-02 Roster-to-memory mapping. Setup: Session::memorySubjectForNpc.
Action: map BusDriverOnBreak, Taxonomist, and SilentRegular.
Expected: they map to Della, Ilya, and Anselm respectively; every
other mapping is unchanged.

M-03 Introductions and meetings record like Mara through Geno.
Setup: a fresh session. Action: talk to each of the three once, then
a second time, through recordNpcTalkMemory. Expected: the first talk
records Introduced (per player) and the second records MetBefore
(party-wide), exactly as for the existing roster NPCs; no new NpcFact
is needed, because the consequences live in the roster events.

M-04 RTNPCMEM v2 roundtrip with first-slice facts. See SF-05.

M-05 RTNPCMEM v1 migration zeroes the new subjects. See SF-06.

M-06 Bounds hold. Setup: a full store with all 21 subjects populated.
Action: measure sizeof(NpcMemoryStore) and the serialized record.
Expected: the store is 21 records at 24 bytes, 504 bytes, under the
512-byte test bound; the serialized record stays under the 2048-byte
JNI cap asserted by the test.

## 7. Route B replacement vectors (only if Boss picks Route B)

If Boss picks Route B, sections 1, 5 (N-04, N-10), and the
persistence vectors D-07, D-08, I-11, I-12, A-09, A-10, M-04, M-05
do not apply. These five vectors replace them. The dialogue and
behavior vectors (D-01 to D-06, D-09, D-10, I-01 to I-10, A-01 to
A-08, N-01 to N-03, N-05 to N-09, M-01 to M-03, M-06) are rewritten
against the session-only flags and still run.

RB-01 A fresh session has no flags set. Della's session met flag,
Ilya's session classified mask, and Anselm's session visit count are
all clear.

RB-02 The flags set within a session. One session drives Della's
return line, Ilya's pressure classification, and Anselm's third-visit
nod, and each flag reads set afterward.

RB-03 A second fresh session has the flags clear again. This simulates
Continue with no save of the flags: Della is back at the far seat,
Ilya's notebook is empty, Anselm needs three more visits.

RB-04 No migration tests exist, because there is no migration. RTNPC
stays v2 with 9 NPCs and RTNPCMEM stays v1 with 18 subjects.

RB-05 The full host regression still runs green on the Route B tree,
and the world.md acceptance criterion 4 failure is recorded as the
accepted price of the route, not hidden.

## 8. Regression suites that must stay green (R-01 to R-05)

The four named runners below are necessary but not sufficient. The
full host regression (ctest) on the patched tree must be green before
any landing. w18's scratch-run check counts are the expected counts
for the patched runners; a lower count means a test block is missing,
and a higher count needs an explanation (a new block was added).

R-01 worcester_npcs_tests: 1421 checks PASS. Covers the roster and
schedule checks, the Della seat and return-line blocks, the Ilya
notebook block (including idempotence and bad indexes), the Anselm
three-day visit block, the RTNPC v3 roundtrip with first-slice state,
and the v2 and v1 migration blocks. File:
tests/worcester_npcs_tests.cpp. Host: g++ 13.3, -std=c++20 -O0.

R-02 npc_memory_tests: 766 checks PASS. Covers the 21-subject
registry, the stable ids and Familiar tiers, the RTNPCMEM v2
roundtrip with first-slice facts, the v1 migration block, and the
updated bounds. File: tests/npc_memory_tests.cpp.

R-03 geno_tests: 35 checks PASS. Covers the kNpcCount assertion at
12, the exact Geno title, the title scan across all lines, and the
boast-correction rule (no new line names Geno, nobody claims to be
the best). File: tests/geno_tests.cpp.

R-04 historical_easter_eggs_tests: 266 checks PASS. Covers all Market
plaques clear of the new def positions, including the Valentines
plaque at 2.92 from Ilya's corner table. File:
tests/historical_easter_eggs_tests.cpp.

R-05 Full host regression plus the cooking hook suite. Run ctest on
the patched tree; every suite passes. Pay particular attention to
cooking_tests (the Ilya hook lives in Session::grantCookingRewards in
gameplay/session.h, one call site) and to dialogue_tests (the talk
path renders the consequence lines). A failure in any suite blocks
landing even if R-01 through R-04 pass.

## 9. Device verification vectors (V-01 to V-05, Pixel, Boss's hand)

Host tests cannot prove what the player sees. Each vector below runs
on the Pixel after the host regression is green, and each is a veto
on the same terms as section 5.

V-01 Della's seat visibly moves after the first meeting. Talk to
Della once at 13:00 in the Market; leave and return. Expected: she
is at the near-counter seat (-1.5, -2) on return, not the far seat.

V-02 Della's return line fires once and never again. Talk to her a
second time. Expected: "You are back! Same as last time?" appears.
Talk a third time. Expected: it does not appear again; the rotation
resumes.

V-03 Ilya's line fires when pressure_broth is cooked in his presence
and never twice. Cook pressure_broth at 11:00 in the Market with Ilya
present. Expected: "Pressure broth. Not in my taxonomy. It is now."
appears once. Cook pressure_broth again. Expected: nothing from Ilya
the second time. Cook a second broth. Expected: its line appears once.

V-04 Anselm nods on the third morning. Walk through the Market at
08:00 on three distinct days (talking is not required; presence
counts). Expected: on the third morning's talk, "(Anselm nods once,
and goes back to his bowl.)" appears. Confirm on the phone HUD that
it reads as a gesture, not a spoken line, since the talk path renders
it as "Anselm (Silent Regular): (Anselm nods once, ...)".

V-05 Continue preserves all three and never duplicates them. With
Della moved, Ilya having classified pressure_broth, and Anselm having
nodded, quit to title and Continue. Expected: Della is still at the
near seat, Ilya's notebook still holds pressure_broth (cooking it
again shows nothing), Anselm still nods on talk. Then load an old v2
save (Route A only). Expected: it loads, plays, and re-saves as v3
with the three NPCs meeting the player for the first time.

## 10. Phone-HUD review (world.md acceptance criterion 6)

Not a host vector; a review pass on the Pixel by Boss's hand, per
character, before landing.

- Voice: Della loud and short, Ilya long and precise, Anselm nearly
  silent. Check each line reads in the character's voice and none of
  them sounds like Mara, Okafor, or Geno.
- Reading load: Ilya's lines are the longest in the slice; check the
  longest fits the phone HUD without scrolling past the bubble.
  Della's lines are short; Anselm's are one word.
- Discovery leaks: no line reveals a quest, a boss, a broth the
  player has not cooked, or another NPC's private facts. Ilya's
  notebook line names only the broth just cooked. Della's return line
  claims no knowledge beyond "you came before".
- Repetition: Della's return line fires once; Anselm's nod repeats by
  design (A-06); Ilya's notebook line never repeats per broth. Check
  the rotation does not feel stuck across three consecutive talks
  with each NPC.

## 11. Landing checklist (for whoever lands it, after Boss approves)

1. Boss picks Route A or Route B. Nothing lands before that pick.
2. If Route A: fetch w18's patch from the w18 copy
   (~/workspace/ramen-time-workers/w18/docs/world-first-slice-unlanded.patch)
   or re-derive it; it is not in this copy. Apply it to a clean main
   checkout with patch -p1; confirm no rejects.
3. If Route B: implement per b09 section 6 instead; sections 1, 5
   (N-04, N-10), and the persistence vectors do not apply; run the
   section 7 replacement vectors instead.
4. If Boss wants any of the 14 extra b09 dialogue drafts added, add
   host tests pinning their exact strings first.
5. Run every vector in sections 1 to 6 and 8 on the patched tree.
   All 66 vectors pass, or landing stops.
6. Run the phone-HUD review in section 10.
7. Run the device vectors in section 9 on the Pixel, by Boss's hand.
8. Confirm an old v2 save loads, plays, and re-saves as v3 with the
   three NPCs meeting the player for the first time (Route A only).
9. No commit, no push, until the full regression is green and Boss
   has said the route and the landing are approved. This prep file
   does not authorize either.
