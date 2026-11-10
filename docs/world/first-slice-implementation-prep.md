# First slice implementation prep: Della, Ilya, Anselm

Status: UNLANDED / PREP ONLY / GATED ON BOSS'S WORD.

Nothing in this document is implemented. No code in this repo copy has
been changed by this prep work. No save format has been changed. No
dialogue line in this document exists in the game. Do not present any of
it as implemented, do not apply any patch from it, do not commit it, and
do not push it until Boss picks the route in section 7.

Base: main HEAD 10db7c0f. This copy is ~/workspace/ramen-time-workers/b09.
Prep worker b09, 2026-11-10. Work runs until 18:00 EST 2026-11-10.

Sources read for this prep (all read-only, none edited):

- Proposal: ~/workspace/ramen-time-world-first-slice-proposal.md. Boss
  picked all three characters on 2026-11-09. The proposal recommends
  starting with Della and Ilya and holding Anselm for a second slice;
  Boss overrode that and picked all three.
- w18 deliverables (read-only, in ~/workspace/ramen-time-workers/w18):
  docs/world-first-slice-design.md (304 lines) and
  docs/world-first-slice-unlanded.patch (553 lines, 6 files). w18 already
  did the full Route A design and wrote a complete unlanded patch, and
  verified it in scratch: worcester_npcs_tests 1421 checks PASS,
  npc_memory_tests 766 checks PASS, geno_tests 35 checks PASS,
  historical_easter_eggs_tests 266 checks PASS. That patch is NOT in this
  copy. This prep doc builds on w18's design, adds the full dialogue
  drafts w18 did not write (first-meeting openers, return lines, exits,
  co-op addressing, Ilya's per-broth notebook lines), and writes the
  Route B (walk-up speakers) spec w18 only sketched. Where this doc and
  w18 disagree, the disagreement is flagged in section 8.
- Base code verified in this copy before writing: gameplay/worcester_npcs.h
  has kNpcCount 9, RTNPC v2, 9 NPCs (Mara through Geno); gameplay/npc_memory.h
  has kMemorySubjectCount 18, RTNPCMEM v1; gameplay/cooking.h has
  kCookingBrothIds in order chintan, paitan, tonkotsu, chicken, vegetable,
  pressure, so pressure_broth is index 5; gameplay/broth_walkers.h has the
  RTBROTH v1 to v2 migration pattern; gameplay/conversations.h has the
  walk-up chat system with 6 speakers (kChatLines, kChatNames,
  kChatBubbleStyles, NpcChats); docs/world.md has the first-slice
  acceptance criteria quoted in section 9.

Acceptance this prep is measured against (docs/world.md, "Acceptance for
the first slice"): distinct first meeting and return; a meaningful
consequence shown through behavior or scene detail; bounded knowledge;
Save/Continue preserves the consequence without duplicating rewards;
solo and co-op understandable including interrupted dialogue; phone-HUD
review for voice, reading load, discovery leaks, and repetition;
established characters, dialogue, and quest behavior unchanged.

No em dashes anywhere in this document.

## 1. The three characters at a glance

All three are Market regulars at the Steam Lantern. All three use
ordinary language, no moral labels, no boast that would trip the Geno
boast-correction rule (no new line names Geno, nobody claims to be the
best). No XP, no ingredients, no rewards of any kind attach to any of
them. Established characters are unchanged.

| Character | Id (Route A) | Position | Hours | Voice | Ramen meaning |
| --- | --- | --- | --- | --- | --- |
| Della, bus driver on break | BusDriverOnBreak, bus_driver_on_break | Far seat (5.5, -2.5), moves to near seat (-1.5, -2) | Market 12-16 | Happy-go-lucky, loud, hungry | Simple appetite and joy |
| Ilya, taxonomist | Taxonomist, taxonomist | Corner table (5.5, 3.5) | Market 10-16 | Intellectual, precise about categories, sloppy about everything else | Taxonomy |
| Anselm, silent regular | SilentRegular, silent_regular | Far stool (-5.5, -3) | Market 7-9 | Indifferent and cold, one-word answers | Routine and control |

Positions are w18's, chosen so each new NPC is at least 1.5 from every
other Market NPC (nearestNpc uses radius 2) and every Market plaque stays
clear: the Valentines plaque at (3, 2) is 2.92 from Ilya's corner table,
above the 2.5 clearance the historical_easter_eggs_tests check enforces.
All three are clear of the Market east and west gates (radius-1 zones at
x plus/minus 6.5, z 0); a player standing at a gate is already excluded
from talking by the existing nearGate guard, so no new NPC can strand the
party the way Silas once did.

No draw code is part of this slice. The three NPCs are text-only until
Sprint B visual identity work gives each roster NPC a distinguishing
part. Suggested parts, for Sprint B only, not this slice: Della, a
bus-driver cap or high-visibility vest; Ilya, a notebook and a
misbuttoned coat; Anselm, a flat cap, with a spotless stacked bowl as a
scene detail, not a part.

## 2. Della: full dialogue draft

Voice: happy-go-lucky, loud, hungry. Short sentences, laughs
mid-sentence, talks to everyone, remembers nothing. Orders the biggest
bowl. Ramen meaning: simple appetite and joy. A bowl is a good thing
that is happening right now.

Relationships (canon, from the proposal, do not change): she sits near
Mabel in the morning and talks at her; Mabel answers in one word. She
asks Mara for the same recommendation every day and never takes it. She
promises to bring a friend and never does. She is cheerful and generous
with strangers but unreliable.

Schedule: Market, afternoons 12-16, near the counter. Present when
Abernathy leaves (his window ends at 12).

### 2.1 First meeting

The first talk is the rotating opener. The four rotating lines are
w18's, kept verbatim:

1. "Ha! Biggest bowl you have. I am starving, and the bus ran late, but my stomach did not."
2. "You are new here? Sit with me. Everyone sits with me eventually. I talk a lot."
3. "I was going to bring my friend next time. I forgot to ask her. I will ask her next time."
4. "Mara! Same recommendation as yesterday! ... What was it again? Never mind, surprise me."

### 2.2 The consequence: seat and forgotten order

After the first meeting she takes the seat next to the player's cooking
spot at the counter (near seat -1.5, -2), instead of the far-end seat
(5.5, -2.5). The seat change is the scene-detail payoff. On the first
return talk she says the return line instead of the rotation:

"You are back! Same as last time?"

She has forgotten what last time was. That is the joke and the point:
she knows the player came before, and nothing else. Bounded knowledge:
she knows the player came before. She does not know what they cooked,
what they won, or who they are.

Draft return and follow-up lines for later talks (rotation resumes
after the return line fires; these are alternates the implementer may
use as extra rotating lines 5 and 6, or discard):

5. "Ha! You again! I was just telling Mara about the bus. The bus was late. Or was I early? Ha!"
6. "Biggest bowl, same as always. What was always? Something big. You know what I like."

Draft exit line (when the player ends the chat):

"Eat up! I have to run, the bus waits for no one. Not even me. Ha!"

### 2.3 Co-op

Any player can start the chat; she addresses the initiator by player
label through the existing talk path. If the initiator disconnects
mid-chat, the chat closes and no state is held. The seat and the
greeting are party-wide (the roster is party-wide), not per player.

### 2.4 Della dialogue line count

Rotating lines: 4. Return line: 1. Extra rotating alternates: 2. Exit
line: 1. Total drafted: 8 lines.

## 3. Ilya: full dialogue draft

Voice: intellectual, precise about categories, sloppy about everything
else. Long sentences, corrects himself mid-sentence, loses his pen. His
coat is always buttoned wrong. Ramen meaning: taxonomy. If you cannot
name it, you cannot taste it. He keeps a notebook of broths and argues
the categories are wrong.

Relationships (canon, from the proposal, do not change): he argues with
Okafor. Okafor says "taste it, do not label it." Ilya says "if you
cannot name it, you cannot taste it." Okafor tolerates him because Ilya
is the only regular who can tell chintan from paitan blindfolded.

Schedule: Market, late morning to afternoon 10-16, at a corner table
with a notebook.

### 3.1 First meeting

The four rotating lines are w18's, kept verbatim:

1. "Chintan, paitan, tonkotsu. Three categories, and every broth in this city pretends it fits one."
2. "Taste it, do not label it, Okafor says. If I cannot name it, I cannot taste it. We disagree loudly."
3. "My notebook has forty-one broths. Forty-one, and the categories are still wrong. That is the interesting part."
4. "You cooked something new? Tell me exactly what went in the pot. Exactly. I lost my pen again."

Draft first-meeting opener (fires only on the very first talk, before
the rotation starts; implementer may fold it into line 1 instead):

"Ah, a cook. Sit. No, do not sit, I need the table. Tell me: what is a broth, really? Wrong answers only take a minute. Right answers take a lifetime."

### 3.2 The consequence: the notebook

If the player cooks a bowl with a broth Ilya has not classified while he
is present, he adds it to his notebook on the spot, once per broth. The
line is "<Name> broth. Not in my taxonomy. It is now." Starting with
pressure_broth, the newest broth, the proposal line is exactly:

"Pressure broth. Not in my taxonomy. It is now."

Full per-broth notebook lines, one per entry in kCookingBrothIds order
(pressure_broth is index 5; the display names are w18's kIlyaBrothNames
table and must change with kCookingBrothIds if that order ever changes):

1. Chintan (index 0): "Chintan broth. Not in my taxonomy. It is now."
2. Paitan (index 1): "Paitan broth. Not in my taxonomy. It is now."
3. Tonkotsu (index 2): "Tonkotsu broth. Not in my taxonomy. It is now."
4. Chicken (index 3): "Chicken broth. Not in my taxonomy. It is now."
5. Vegetable (index 4): "Vegetable broth. Not in my taxonomy. It is now."
6. Pressure (index 5): "Pressure broth. Not in my taxonomy. It is now."

The line only fires once per broth, and only for broths the player
actually cooked while he was present. That is the cross-system payoff:
cooking changes what an NPC knows. Bounded knowledge: he knows only the
broths the player cooked in front of him. He does not know the player's
quests, wins, or story.

Draft return line for a later talk after at least one broth is
classified (optional; implementer may use it as a rotating alternate
once ClassifiedBroth is set):

"My notebook has forty-two broths now. Or forty-one. I lost count when I lost my pen. The categories are still wrong."

Draft exit line:

"Write down what you cooked. No, wait, I will write it down. Where is my pen? Never mind, I remember. Probably."

### 3.3 Co-op

The notebook entry is recorded once (idempotent) no matter which player
cooked the bowl; the line is addressed to the head cook, because the
cooking modal already names the head cook.

### 3.4 Ilya dialogue line count

Rotating lines: 4. First-meeting opener: 1. Per-broth notebook lines:
6. Return line after a classification: 1. Exit line: 1. Total drafted:
13 lines.

## 4. Anselm: full dialogue draft

Voice: indifferent and cold. He does not talk. He orders the same bowl,
eats in silence, leaves. Short answers when spoken to, usually one word.
Ramen meaning: routine and control. The same bowl, the same seat, the
same time. A bowl is the one thing that does not change.

Relationships (canon, from the proposal, do not change): he sits alone.
Mara leaves him alone. Okafor once told him to "eat faster or slower,
pick one" and Anselm did neither. The Cook knows his order without
asking. He is cold and indifferent, but he always leaves his bowl
spotless and stacks it neatly, a quiet respect for the cook, never
stated.

Schedule: Market, early morning 7-9, the far stool, before Mabel's
window overlaps.

### 4.1 First meeting and rotation

The four rotating lines are w18's, kept verbatim. They are the whole
spoken vocabulary, and that spareness is the character:

1. "..."
2. "Same."
3. "No."
4. "Mm."

Draft extra one-word alternates for the rotation (use at most two, so
the rotation stays tight; the implementer picks or discards):

5. "Busy."
6. "Later."

Draft first-meeting line (visit 1, talk 1; replaces the rotation once,
so the first meeting is recognizably silent rather than random):

"(Anselm does not look up from his bowl.)"

### 4.2 The consequence: the nod

After several visits (three), he nods at the player. One nod, no words.
It is the smallest possible acknowledgment, and it is meaningful because
he is cold. The nod is a dialogue line that only appears after the
third visit; before that he says nothing (or one word). The nod line is
w18's, kept verbatim:

"(Anselm nods once, and goes back to his bowl.)"

The nod is a stage direction, not speech. The phone-HUD review must
confirm it reads as a gesture, not a spoken line, since the talk path
renders it as "Anselm (Silent Regular): (Anselm nods once, ...)".

Draft later-visit line (visit 4 and after, optional alternate to the
nod, so the nod does not become a stuck line; implementer picks one
behavior, see open question 3 in section 8):

"(Anselm nods once, and goes back to his bowl.)"

That is, the nod repeats on later talks. The alternative is that the
nod fires once ever and later talks return to the one-word rotation.
w18 chose repeat; this prep keeps w18's choice as the default and flags
it as changeable with a one-line edit.

Draft exit line: none. Anselm does not say goodbye. The chat simply
closes. Do not write him a farewell line; silence is the voice.

### 4.3 Co-op

The visit count is per party (not per player); any player's presence
counts as a visit.

### 4.4 Anselm dialogue line count

Rotating lines: 4. Extra one-word alternates: 2. First-meeting line: 1.
Nod line: 1. Exit line: 0, deliberately. Total drafted: 8 lines.

## 5. Route A spec: roster route with RTNPC v3 (recommended by w18 and by the proposal)

This is the route w18 already designed in full and implemented as an
unlanded patch (docs/world-first-slice-unlanded.patch in the w18 copy,
553 lines, 6 files, verified in scratch). This section restates the
spec so the implementer does not need the w18 copy, and records the
exact save-record implications.

### 5.1 New defs

File: gameplay/worcester_npcs.h.

- NpcId grows 9 to 12: BusDriverOnBreak, Taxonomist, SilentRegular
  appended before Count, so existing ids 0 to 8 are unchanged.
  kNpcCount 9 to 12. kNpcDefs 9 to 12 entries.
- Della def: idStr "bus_driver_on_break", name "Della (Bus Driver on
  Break)", title null, AreaId::Market, x 5.5, z -2.5, hours 12-16,
  personality "Happy-go-lucky, loud, hungry. Short sentences, laughs
  mid-sentence, talks to everyone, remembers nothing. Orders the biggest
  bowl.", lines 1 to 4 from section 2.1.
- Ilya def: idStr "taxonomist", name "Ilya (Taxonomist)", title null,
  AreaId::Market, x 5.5, z 3.5, hours 10-16, personality
  "Intellectual, precise about categories, sloppy about everything else.
  Long sentences, corrects himself mid-sentence, loses his pen.", lines
  1 to 4 from section 3.1.
- Anselm def: idStr "silent_regular", name "Anselm (Silent Regular)",
  title null, AreaId::Market, x -5.5, z -3, hours 7-9, personality
  "Indifferent and cold. He does not talk. He orders the same bowl, eats
  in silence, leaves. Short answers, usually one word.", lines 1 to 4
  from section 4.1.
- New consequence lines as constants, not in lines[4]: kDellaReturnLine
  ("You are back! Same as last time?"), kAnselmNodLine ("(Anselm nods
  once, and goes back to his bowl.)"), kDellaNearSeatX -1.5 and
  kDellaNearSeatZ -2, kIlyaBrothNames table in kCookingBrothIds order
  (Chintan, Paitan, Tonkotsu, Chicken, Vegetable, Pressure).
- New NpcEvent bits: ForgotOrder 1u<<8 (Della), ClassifiedBroth 1u<<9
  (Ilya), AcknowledgedRegular 1u<<10 (Anselm). None of them moves trust,
  respect, resentment, or familiarity; recordEvent has no case for them,
  so the relationship numbers stay exactly as the base game leaves them.

### 5.2 Consequence wiring, per character

Della, seat: NpcRoster::posX/posZ return the near seat (-1.5, -2)
whenever Talked is known for her, else the def position. nearestNpc
uses posX/posZ, so the move is visible to talk routing and to any
future draw code that reads the effective position. The seat changes
the moment the first talk ends, which matches the proposal ("after the
first meeting").

Della, return greeting: in talk(), if the id is BusDriverOnBreak and
Talked was already known and ForgotOrder is not set, set ForgotOrder
and return kDellaReturnLine instead of the rotation. Later talks rotate
the normal four lines. Interpretation call (w18's, changeable with a
one-line edit by dropping the ForgotOrder gate): the line fires once,
on the first return, not on every return. A greeting that repeats
identically on every visit would read as a stuck line.

Ilya, notebook: noteBrothCookedInPresence(NpcRoster&, int brothIndex)
in worcester_npcs.h, called from Session::grantCookingRewards exactly
once per finished bowl, with the broth index in kCookingBrothIds order.
It returns the line to display, or empty when nothing is recorded. The
classified set is NpcState::classifiedBroths, one bit per broth index,
persisted in RTNPC v3. The line is "<Name> broth. Not in my taxonomy.
It is now." For pressure_broth (index 5) that is exactly the proposal
line. Idempotence: a second bowl with the same broth returns empty and
records nothing, no matter which player cooked it. The entry is
party-wide, and the line is shown through the ambient text slot, the
same slot the talk path uses for roster dialogue. No XP and no
ingredient is granted here; the first-bowl XP still comes only from the
existing RTCOOK mask. Known edge, to verify on device: cooking runs in
a modal, so Ilya's present flag reflects the last exploration step
before the modal opened, not the clock at the moment the bowl finishes.
A bowl started at 09:59 and finished at 10:01 does not count, and a bowl
started at 15:59 and finished at 16:01 does count. That is the
conservative reading ("cooked in his presence" means present when
cooking started). If Boss wants completion-time presence instead, the
hook must re-step the roster from the clock at completion time.

Anselm, nod: NpcState gains visits and lastVisitDay. NpcRoster::step
runs every tick during exploration, so the count is day-edged: when
Anselm is present and lastVisitDay is not the current day, visits
increments and lastVisitDay is set. Re-entering the Market on the same
day counts once. When visits is 3 or more, talk() returns the nod line
instead of the rotation and sets AcknowledgedRegular the first time it
fires. Interpretation calls (w18's): (a) a visit is presence, not
conversation, per the proposal ("any player's presence counts as a
visit", per party, not per player); walking through the Market at 08:00
without talking to him counts. (b) The nod appears on the third visit's
talk and on later talks, not only once ever; a nod is a repeatable
greeting, not a reward. The AcknowledgedRegular event records the first
time it fired.

### 5.3 Memory subjects

File: gameplay/npc_memory.h. The three become memory subjects so the
talk path records per-player introductions and party-wide meetings:
Della ("npc.market.della"), Ilya ("npc.market.ilya"), Anselm
("npc.market.anselm"), all Familiar tier (the default; no tier change
needed). kMemorySubjectCount goes 18 to 21. Session::memorySubjectForNpc
gains the three mappings, so recordNpcTalkMemory records Introduced and
MetBefore for them exactly as it does for Mara through Geno. No new
NpcFact is needed: the consequences live in the roster events (section
5.2), and the memory store only carries the introductions and meetings.
The store stays bounded: 21 records at 24 bytes is 504 bytes, under
the 512-byte test bound, and the serialized record stays under the
2048-byte JNI cap asserted by the test.

### 5.4 Exact save-record implications

RTNPC v2 to v3 (gameplay/worcester_npcs.h):

- Record shape: v1 is 8 NPCs x 6 numbers, v2 is 9 NPCs x 6 numbers, v3
  is 12 NPCs x 9 numbers (familiarity, trust, respect, resentment,
  knownEvents, lineIndex, visits, lastVisitDay, classifiedBroths).
  The save writes "RTNPC 3". The loader accepts versions 1, 2, and 3
  and reads a version-dependent count and field width, following the
  exact pattern of the v1 to v2 migration (Geno joining).
- Migration semantics: an old record loads with the new NPCs zeroed. A
  v2 save restores Mara through Geno exactly and meets Della, Ilya, and
  Anselm for the first time, with visits 0, no classified broths, and no
  first-slice events set. A v1 save does the same plus Geno defaulted.
  Corrupt records, wrong versions, trailing tokens, and out-of-range
  fields are rejected without mutating the loaded roster, as before.
- Size bound rises 2048 to 4096; a v3 record is under 500 characters
  worst case, so the bound is headroom, not a tight fit.
- This follows the same migration pattern as RTBROTH v1 to v2
  (gameplay/broth_walkers.h): versioned header with a mealHash, old
  versions accepted, new fields defaulted on old loads, corrupt records
  rejected without mutation. The RTBROTH v1 case also shows the
  sentinel-handling care a migration needs; RTNPC v3 needs no sentinel
  remapping because the new fields are plain counts and a bitmask that
  default to zero.

RTNPCMEM v1 to v2 (gameplay/npc_memory.h):

- The save writes "RTNPCMEM 2". The loader accepts v1 (18 records) and
  v2 (21 records); a v1 record loads with the three new subjects zeroed.
  No other save record changes. RTCOOK, RTCUST, RTQUEST, RTBROTH, and
  all other versioned records are untouched.
- No existing NPC's def, position, hours, lines, or relationship
  numbers change. nearestNpc behaves identically for the nine existing
  NPCs (their effective position is their def position). The Geno title
  scan and the boast-correction rule are unaffected: no new line names
  Geno or claims to be the best.

Files touched by Route A (per w18's patch, 6 files):

- gameplay/worcester_npcs.h: NpcId 9 to 12, three defs, three event
  bits, NpcState fields, day-edged visit counting in step(), posX/posZ
  and nearestNpc on effective positions, talk() consequence lines,
  noteBrothCookedInPresence, RTNPC v3 save/load.
- gameplay/npc_memory.h: three subjects, stable ids, RTNPCMEM v2
  save/load with v1 migration, roster-count comment updates.
- gameplay/session.h: memorySubjectForNpc mappings, and the Ilya hook
  in grantCookingRewards (one call site, ambient text slot).
- tests/worcester_npcs_tests.cpp: roster and schedule checks, Della
  seat and return-line test, Ilya notebook test (including idempotence
  and bad indexes), Anselm three-day visit test, RTNPC 3 roundtrip with
  first-slice state, v2 and v1 migration tests.
- tests/npc_memory_tests.cpp: 21 subjects, ids and tiers, RTNPCMEM 2
  roundtrip with first-slice facts, v1 migration test, updated bounds.
- tests/geno_tests.cpp: the kNpcCount assertion 9 to 12. This file pins
  the roster size, so the route is incomplete without it.

## 6. Route B spec: walk-up speakers, no save change

This is the alternative Boss has not picked. w18 sketched it in one
paragraph; this section writes the full spec so the choice is a real
choice, not a blank.

### 6.1 What changes

File: gameplay/conversations.h (and its tests). Della, Ilya, and Anselm
become chat speakers in the existing NpcChats walk-up system, alongside
the current 6 speakers (kChatLines, kChatNames, kChatBubbleStyles, and
the speaker count bounds in chatTone, chatCueHz, chatCueMs, and chatText
all move from 6 to 9). Each gets a bubble style (glyph and colorHex)
distinct from the existing six, a tone per variant, and three chat
variants (the NpcChats system has 3 variants per speaker, not the
roster's 4 rotating lines, so each character's dialogue is cut to three
lines plus the consequence line where it fits).

Suggested variant mapping, using the drafts in sections 2 to 4:

- Della: variant 0, the hungry opener (section 2.1 line 1); variant 1,
  the friend promise (line 3); variant 2, the Mara recommendation (line
  4). The return line "You are back! Same as last time?" becomes variant
  2 on a return visit within the session, or is dropped; there is no
  roster event to gate it on, so the speaker code would need a
  session-only flag to show it once per session.
- Ilya: variant 0, the three categories (section 3.1 line 1); variant 1,
  the Okafor argument (line 2); variant 2, the forty-one broths (line
  3). The notebook line cannot be a talk variant: it must fire from
  cooking, so the grantCookingRewards hook still calls a session-only
  notebook function, but the classified set lives in a session-only
  field (not in any save record), and the line is shown through the
  ambient text slot as in Route A.
- Anselm: variant 0 "...", variant 1 "Same.", variant 2 "No.". The nod
  needs a session-only visit counter (distinct days in this session
  only, or talks in this session; see open question 3) and a session-only
  flag for whether it fired.

### 6.2 Consequence wiring, per character (Route B)

All consequence state is session-only and lives in NpcChats or in a
small session struct next to it. Nothing is written to any save record.
Nothing survives Continue. Nothing survives a quit to title and reload.

- Della: a session-only bool metThisSession. First talk in the session
  shows the opener; the seat does not move, because there is no roster
  position to move and no persisted Talked event. On the first return
  talk in the same session, show "You are back! Same as last time?" and
  set a session-only bool returnLineShownThisSession. After Continue,
  she is back at the far seat and the greeting fires again as if the
  player were new, because the session flags are gone.
- Ilya: a session-only classifiedBroths bitmask (one bit per
  kCookingBrothIds index, same layout as Route A but never serialized).
  The grantCookingRewards hook is identical to Route A except it reads
  and writes the session mask instead of the roster state, and presence
  is checked against the session's last stepped area and clock instead
  of the roster's present flag. After Continue, the notebook is empty
  again and every broth classifies again.
- Anselm: a session-only visits count and lastVisitDay, counted the same
  day-edged way as Route A but only within the current session. After
  Continue, the count is zero and he needs three more visits. If the
  counter is per-session talks instead of days (simpler in the chat
  system, which has no step() tick), say so explicitly at implementation
  time; it changes the payoff from three mornings to three talks.

### 6.3 Exact save-record implications (Route B)

None. No save record changes. RTNPC stays v2 with 9 NPCs, RTNPCMEM
stays v1 with 18 subjects. No migration of any kind. Zero migration
risk. That is the whole benefit, and the whole price is in section 6.4.

### 6.4 What Route B loses

- The consequences do not persist across Continue. Della sits at the
  far seat again, Ilya's notebook is empty again, and Anselm needs
  three more visits after every Continue.
- World.md acceptance criterion 4 (Save/Continue preserves the
  consequence and does not duplicate rewards or conversations) FAILS
  under Route B for all three characters. The proposal and the world.md
  acceptance both point at Route A. The call is still Boss's.
- The seat move, the notebook, and the nod all become session tricks
  rather than facts about the world. A player who meets Della, quits,
  and continues has the same first meeting twice, which is the exact
  repetition the phone-HUD review is meant to catch.
- Route B still needs new code in conversations.h, new bubble styles,
  new tests, and the same Ilya cooking hook, so it is not free work; it
  is roughly half the code of Route A for a third of the payoff, and it
  leaves a second migration to do later if Boss ever wants persistence.

### 6.5 Route B test note

Route B tests assert the session-only behavior directly: a fresh
session has no flags set; the flags set within a session; a second
fresh session (simulating Continue with no save of the flags) has them
clear again. There are no migration tests, because there is no
migration.

## 7. What is still missing: the decision

One decision, with two options. Nothing lands until Boss picks one.

Option A (recommended, by the proposal and by w18, and what w18's
patch implements): the roster route. Land w18's patch (copied from the
w18 copy, or re-applied to a clean main checkout and re-verified), plus
the extra dialogue drafts in sections 2 to 4 of this doc as rotating
alternates, openers, and exits. Cost: RTNPC v2 to v3 and RTNPCMEM v1 to
v2 migrations, both with old records loading zeroed as described in
section 5.4. Benefit: every consequence survives Continue, exactly
once, with no duplicated reward.

Option B: walk-up speakers, section 6. Cost: no save change at all.
Benefit: zero migration risk. Price: the consequences do not persist
across Continue, and world.md acceptance criterion 4 fails.

Related but separate, not in either route and needing no decision for
this slice to land: Mabel as a memory subject (needed to wire
SharedRamen) is also a save-format question and can be decided together
with this one.

## 8. Open questions and interpretation calls

These ride along with the route decision. Each can be changed with a
one-line edit before landing, except where noted.

1. Della's return line fires once, on the first return (w18's call,
   this prep agrees). Alternative: every return. A greeting that repeats
   identically on every visit reads as a stuck line; the once firing
   matches the acknowledged-fact pattern used elsewhere in npc_memory.h.
   Boss can flip it by dropping the ForgotOrder gate.
2. Anselm's visit is presence, not conversation (w18's call, this prep
   agrees, per the proposal: "any player's presence counts as a visit",
   per party, not per player). Walking through the Market at 08:00
   without talking to him counts. Alternative: only talks count. That
   would make the nod slower and would contradict the proposal text.
3. Anselm's nod appears on the third visit's talk and on later talks,
   not only once ever (w18's call, this prep agrees). A nod is a
   repeatable greeting, not a reward. The AcknowledgedRegular event
   records the first time it fired. Alternative: nod once ever, then
   back to one-word rotation. Needs Boss's word only if he disagrees;
   default is repeat.
4. Ilya's presence is sampled from the last exploration step before the
   cooking modal opened, not at bowl completion time (w18's call, this
   prep agrees as the conservative reading). A bowl started at 09:59
   and finished at 10:01 does not count; a bowl started at 15:59 and
   finished at 16:01 does count. If Boss wants completion-time
   presence, the hook must re-step the roster from the clock at
   completion time. This is the one interpretation call that is not a
   one-line edit.
5. Della's seat moves the moment the first talk ends (w18's call, this
   prep agrees, per the proposal "after the first meeting"). Alternative:
   the seat moves on the next day, or on the next return. The talk-end
   timing is the simplest and the most visible.
6. First-meeting openers and exit lines (sections 2.1, 3.1, 4.1 drafts
   marked as openers and exits) are new in this prep doc; w18's patch
   has only the four rotating lines per NPC plus the consequence lines.
   The implementer must decide whether to add them as extra rotation
   entries, as one-shot first-talk lines, or to drop them. They add
   reading load, which the phone-HUD review must check. This prep
   recommends: keep the Ilya opener (it establishes the taxonomy joke
   before the rotation), drop the Della exit line or keep it short (it
   is the only exit line of the three, which is inconsistent), and keep
   Anselm's first-meeting stage direction (it makes visit 1 visibly
   different from a random "...").
7. Where this prep disagrees with w18: none on the design. Two additions
   only: this doc adds the opener, exit, alternate, and per-broth lines
   (sections 2 to 4), and writes the full Route B spec (section 6) that
   w18 only sketched. The w18 patch itself is not reproduced here; the
   landing step must fetch it from the w18 copy.
8. Unresolved from the proposal: the proposal recommends starting with
   Della and Ilya and holding Anselm for a second slice. Boss picked
   all three. This prep follows Boss's pick. If Boss later narrows the
   slice, Anselm is the one to hold, and his NpcId, def, event bit, and
   memory subject drop out of Route A cleanly (kNpcCount 12 to 11, one
   def, one bit, one subject).

## 9. Test plan (for the implementer, after Boss picks a route)

Host tests (g++ 13.3, -std=c++20 -O0, same as w18's scratch run):

- worcester_npcs_tests: roster and schedule checks for all three
  (Della present 12-16, Ilya 10-16, Anselm 7-9, all Market, absent
  elsewhere); Della seat test (far seat before first talk, near seat
  after, nearestNpc follows the effective position); Della return-line
  test (fires once, sets ForgotOrder, later talks rotate); Ilya
  notebook test (pressure_broth at index 5 classifies, idempotence,
  second broth classifies separately, bad indexes -1 and 6 record
  nothing, absent Ilya records nothing); Anselm three-day visit test
  (day 1 counts 1, same-day re-entry counts no second visit, day 2
  counts 2, day 3 counts 3, nod fires at 3, sets AcknowledgedRegular);
  RTNPC 3 roundtrip with first-slice state (exact, including restored
  Della seat, restored Ilya bits, restored Anselm visits and
  lastVisitDay); v2 migration test (Mara through Geno restore exactly,
  three new NPCs zeroed); v1 migration test (Geno and the three new
  NPCs defaulted); corrupt-record rejection without mutation.
  w18's scratch run: 1421 checks PASS with these blocks included.
- npc_memory_tests: 21 subjects, stable ids (npc.market.della,
  npc.market.ilya, npc.market.anselm), Familiar tier for all three,
  RTNPCMEM 2 roundtrip with first-slice facts, v1 migration test (three
  new subjects zeroed), updated bounds (store 504 bytes under the
  512-byte bound, serialized record under the 2048-byte JNI cap).
  w18's scratch run: 766 checks PASS.
- geno_tests: kNpcCount assertion 9 to 12, title scan still green, no
  new line names Geno. w18's scratch run: 35 checks PASS.
- historical_easter_eggs_tests: all plaques clear of the new def
  positions, including the Valentines plaque at 2.92 from Ilya.
  w18's scratch run: 266 checks PASS.
- Full host regression (ctest) on the patched tree before any landing.
  The four runners above are necessary but not sufficient.
- If Route B is picked instead: the same dialogue and behavior tests
  rewritten against the session-only flags, plus the session-reset test
  in section 6.5, and no migration tests. The full regression still
  runs.
- If the extra dialogue drafts in sections 2 to 4 are added (openers,
  exits, alternates, per-broth lines), add host tests pinning the exact
  strings, the same way w18's tests pin "Same as last time?" and
  "Pressure broth. Not in my taxonomy. It is now."

Device verification (Pixel, Boss's hand, after the host regression is
green):

- Della's seat visibly moves after the first meeting; the return line
  fires once and never again; later talks rotate.
- Ilya's line fires when pressure_broth is cooked in his presence and
  never twice; a second broth classifies separately; cooking the same
  broth twice shows nothing the second time.
- Anselm nods on the third morning; walking through without talking
  still counts as a visit.
- Continue preserves all three consequences and never duplicates them.
- An old v2 save loads, plays, and re-saves as v3 with the three NPCs
  meeting the player for the first time (Route A only).

Phone-HUD review (world.md acceptance criterion 6, per character):

- Voice: Della loud and short, Ilya long and precise, Anselm nearly
  silent. Check each line reads in the character's voice and none of
  them sounds like Mara, Okafor, or Geno.
- Reading load: Ilya's lines are the longest in the slice; check the
  longest (the opener, if kept) fits the phone HUD without scrolling
  past the bubble. Della's lines are short; Anselm's are one word.
- Discovery leaks: no line reveals a quest, a boss, a broth the player
  has not cooked, or another NPC's private facts. Ilya's notebook line
  names only the broth just cooked. Della's return line claims no
  knowledge beyond "you came before".
- Repetition: Della's return line fires once; Anselm's nod repeats by
  design (open question 3); Ilya's notebook line never repeats per
  broth. Check the rotation does not feel stuck across three consecutive
  talks with each NPC.

## 10. Landing checklist (for whoever lands it, after Boss approves)

1. Fetch w18's patch from the w18 copy
   (~/workspace/ramen-time-workers/w18/docs/world-first-slice-unlanded.patch)
   or re-derive it; it is not in this copy. Apply it to a clean main
   checkout; confirm patch -p1 applies with no rejects.
2. Add the extra dialogue drafts from sections 2 to 4 that Boss wants
   (openers, exits, alternates), with host tests pinning the exact
   strings.
3. Run the full host regression (ctest) on the patched tree; the four
   runners in section 9 are necessary but not sufficient.
4. Phone-HUD review per section 9: voice, reading load, discovery
   leaks, repetition. In particular: Anselm's nod as a stage direction,
   Della's return line, and Ilya's notebook line shown through the
   ambient text slot.
5. Device verification on the Pixel per section 9, by Boss's hand.
6. Confirm an old v2 save loads, plays, and re-saves as v3 with the
   three NPCs meeting the player for the first time (Route A only).
7. No commit, no push, until the full regression is green and Boss has
   said the route and the landing are approved.

## 11. Dialogue line counts (this prep doc)

- Della: 8 lines drafted (4 rotating, 1 return, 2 extra rotating
  alternates, 1 exit).
- Ilya: 13 lines drafted (4 rotating, 1 first-meeting opener, 6
  per-broth notebook lines, 1 return after a classification, 1 exit).
- Anselm: 8 lines drafted (4 rotating, 2 extra one-word alternates, 1
  first-meeting stage direction, 1 nod; 0 exit lines, deliberately).
- Total drafted in this prep doc: 29 lines. Of those, 12 rotating lines
  and 3 consequence lines are w18's verbatim (the 4 rotating lines per
  character plus Della's return line, Ilya's pressure_broth notebook
  line pattern, and Anselm's nod line); the remaining 14 are new drafts
  in this doc (openers, exits, alternates, and the other 5 per-broth
  notebook lines).
