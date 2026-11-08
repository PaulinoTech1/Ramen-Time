# NPC Memory: The People Remember

Selective, deterministic NPC memory for Ramen Time. Important NPCs remember
meaningful interactions; ordinary NPCs stay ordinary. No transcripts, no
per-frame scans, no runtime LLM, no network. Fully playable offline.

Implementation: `gameplay/npc_memory.h` (store, facts, dialogue query,
RTNPCMEM 1). Session wiring: `gameplay/session.h` (event hooks, dialogue
override, save/restore). Tests: `tests/npc_memory_tests.cpp` (637 checks).

## Tiers

Four classifications, internal only, never shown to players.

| Tier | Who | Persistent record |
| --- | --- | --- |
| 0 Background | Random pedestrians, generic crowds, Broth Walkers, Tess/Bram/the empty panel | None. No subject exists for them; no record is ever created. |
| 1 Familiar | Steam Lantern cook, Mara, Dev, Abernathy, Priya, Stuggle Brother, CfdEngineer, RamenChef, Coordinator | Small fixed record: a few facts, per-player introduction mask. |
| 2 Significant | Chef Okafor, Vance, Silas, Ana and Ben, EmbeddedEngineer, BrothOptimizer, Chemist | Bounded event facts (trust-relevant events, promises, quest outcomes). |
| 3 Story-critical | Mira, Eli | Existing narrative state plus minimal supplementary memory. Their story is never duplicated here. |

Classification is authored and fixed. Talking to a background pedestrian
twenty times does not promote them. Promotion, when it happens, is an
authored configuration change, not an automatic level-up.

## Subjects and stable ids

18 subjects, one record each, in fixed order. Never rename an id without a
migration; never assign the same id to two characters.

- `npc.market.steam_lantern_cook` (Tier 1) — the chat cook at the counter.
- `npc.market.mara`, `npc.market.chef_okafor`, `npc.canal.dev`,
  `npc.market.abernathy`, `npc.canal.vance`, `npc.market.silas`,
  `npc.kelley.ana_ben`, `npc.canal.priya` — the eight roster NPCs.
- `npc.kelley.stuggle_brother` (Tier 1).
- `npc.canal.mira`, `npc.canal.eli` (Tier 3).
- `npc.technocopia.embedded_engineer`, `npc.technocopia.broth_optimizer`,
  `npc.technocopia.chemist`, `npc.technocopia.cfd_engineer`,
  `npc.technocopia.ramen_chef`, `npc.technocopia.research_coordinator`
  (engineer, optimizer, chemist Tier 2; the rest Tier 1).

## Facts and sources

Facts are durable semantic flags, not conversation transcripts. One record
holds seven numbers: `facts`, `rumored`, `introducedMask`, `helpedMask`,
`acknowledged`, `ackDay`, `lastVariant`. No relationship scores live here;
the roster owns those for its eight NPCs.

Recordable facts (single bits, `NpcFact`): Introduced, MetBefore,
KnowsUsualOrder, HelpedRepair, HelpedResearch, AttendedPerformance,
RecognizedMural, SharedRamen, SupportedChef, ExposedDeception, BrokePromise,
SawGoldenVictory, SusanoRecognized, QuestCompleted. `KnowsAdoption` and
`KnowsHousehold` are DERIVED from WinterRomance and can never be stored;
`recordFact` rejects them.

Every fact has an allowed source mask (`NpcKnowledgeSource`):

- Direct: Introduced, MetBefore, KnowsUsualOrder, HelpedRepair,
  RecognizedMural, SharedRamen, SupportedChef, BrokePromise.
- Quest: HelpedResearch, ExposedDeception, QuestCompleted.
- Witnessed: AttendedPerformance, SawGoldenVictory.
- Public: SawGoldenVictory, SusanoRecognized.
- Rumor: allowed for any fact, but a rumor is a belief, not a fact. It sets
  the `rumored` bit, never drives authoritative dialogue, and an established
  record clears it. A rumor never overwrites an established fact.

A fact is recorded exactly once, by the authoritative completion event:
not when a dialogue option is highlighted, not when a menu opens. Duplicate
records are idempotent, except that a second player introducing themselves
still sets their own bit in `introducedMask`.

## Event ownership: no duplicate story state

Authoritative state stays where it lives. NPC memory reads it through a
snapshot at talk time and never maintains a second copy.

- Mira and Eli: `WinterRomance` owns the relationship, the shared home
  (stage 4), and the Pip adoption (`householdAdopted`, stage 5). Memory
  derives `KnowsHousehold` / `KnowsAdoption` at query time via
  `tier3DerivedFacts`. The player cannot steer their romance.
- The Right Ramen customer: `Narrative` owns the stages; cat-friend is
  stage >= 5 (node 4, "The last portion"). Memory records nothing for him.
- Solo Bowl: `HospitalVisitor` owns the two-bowl to one-bowl transition.
  Memory records nothing for him.
- Vance exploitation: `NpcRoster` owns the three evidence events
  (SawExhaustion, HeardScheduling, HeardFormerEmployee);
  `ownerExploitationEstablished()` requires all three. Memory records
  `ExposedDeception` only when the roster says the chain is established.
- Technocopia research: `Technocopia` owns quest stages. Memory records
  `HelpedResearch` / `QuestCompleted` when the quest system says the work
  is done, and the dialogue query also reads the stage from the snapshot.
- Boss victories: `BossProgress` owns them. The cook's victory line fires
  from `progress.openingVictory` in the snapshot as well as from the
  stored fact, so an old save without RTNPCMEM still gets the right line.
- Public art: the artwork registry owns discovery. Memory never duplicates
  it.

## Dialogue priority and recency

`memoryDialogue` is pure: it never mutates the store. The caller shows the
line, then acknowledges `factUsed` and notes `variantToNote`. Priority,
highest first:

1. RequiredStory — Mira and Eli mid-conversation: silence is valid.
2. Unresolved — Vance, once the evidence is established.
3. QuestOutcome — the cook after the opening victory; the engineer after
   Ramen.exe.
4. Recent — the cook's usual order; the Stuggle Brother's repeat line.
5. Relationship — reserved; no subject uses it yet.
6. Ambient — `nullptr` line: fall through to the existing rotation.

An acknowledged fact stops firing until a new in-game day re-arms it
(`advanceMemoryDay`, called from `Session::step` after `clock.step()`).
Permanent facts stay known; only the acknowledgement resets. The engineer
rotates line A ("It's fixed. Still working.") then line B ("You know what
the problem is now? We need a better recipe.") across days, then goes quiet.

## Party-wide versus character-specific memory

Facts are party-wide; introductions and help are per-player masks
(`introducedMask`, `helpedMask`, one bit per slot 0-3). June helping a
researcher does not make the researcher thank Theo for it. A liberated
restaurant or a defeated boss is party-wide and may be acknowledged by the
group. Simultaneous choices resolve through the existing single-owner
conversation path; the memory commit is idempotent, so a duplicate choice
cannot double-record a fact or a reward.

## The vertical slice

Four characters prove the system end to end (meet, interact, leave, do
something else, return, save, exit, reload, return again):

1. **Steam Lantern cook (Tier 1).** After the opening victory: "Four
   ajitama again? After the chicken, I thought you'd want something
   quieter." Then the usual order: "Four ajitama again?" Then the ordinary
   rotation. The victory line never carries the cat-safety notice.
2. **Technocopia engineer (Tier 2).** After Ramen.exe completes, the
   research floor shows "It's fixed. Still working.", then the recipe line
   on a later day. Surfaces as ambient text until the Technocopia modal UI
   exists.
3. **Stuggle Brother (Tier 1).** The mandatory VIBE CHECK still fires on
   every distinct first encounter. A repeat encounter's follow-up is "YOU
   AGAIN. THE NOODLES HAVE FILED AN APPEAL!" Once. After Susano, the
   existing recognition line still fires once via `susanoRecognized`.
4. **Mira and Eli (Tier 3).** Their dialogue derives from WinterRomance.
   No new lines are authored for them here; the memory system only records
   introductions and enforces silence while they are mid-conversation.

## Knowledge is not omniscience

A fact reaches an NPC only through an authored path: direct conversation,
witnessed event, public result, quest conclusion, or an established
relationship. The cook knows about the Golden Chicken because the fight
happened at his counter. Vance knows the player has been asking questions
only after the evidence chain is established. A random employee does not
congratulate the player for a secret boss. No gossip simulation exists.

## Save format: RTNPCMEM 1

Versioned, bounded, transactional. Payload is 18 subjects x 7 numbers in
fixed order, with a `mealHash` header; total under 2 KiB, cap 4096 bytes.
Validation rejects unknown fact bits, `rumored` outside `facts`,
`acknowledged` outside `facts`, masks above 15, `ackDay` outside
0..100000, `lastVariant` outside 0..2, wrong version, hash mismatch,
truncation, and trailing tokens. A failed load leaves the destination
untouched. An absent record means an empty store: existing saves migrate
with no memory, and authoritative quest progress still comes from its own
records. JNI trio (`beginNpcMemoryRestore` / `saveNpcMemory` /
`restoreNpcMemory`) and the GameActivity bundle key `npcMemory` mirror the
RTNPC pattern; device restore is unverified (no Android toolchain on the
host).

## Test coverage

`tests/npc_memory_tests.cpp`, 637 checks, in the full regression
(67/67 green, `HOST_BENCH_CHECKSUM=2739`):

- Tiers/registry: 18 subjects, unique `npc.` ids, tier assignments, no
  Background subject.
- Facts/events: valid records, wrong-source rejection, derived-fact
  rejection, unknown-bit rejection, duplicate idempotence, rumor vs fact,
  invalid player/day rejection.
- Dialogue: Vance (stored fact and snapshot paths), engineer A to B to
  none across days, cook victory to usual to rotation, Stuggle repeat,
  Mara/Okafor/Priya fall-through, Mira/Eli silence.
- Multiplayer: per-player introductions, party-wide facts, helper masks.
- Persistence: exact roundtrip, per-character corruption rejection,
  wrong version, empty, oversized, truncated, out-of-range payloads,
  trailing tokens, no partial mutation on failed load.
- Canon continuity: Solo Bowl never returns to two bowls; the Right Ramen
  customer never replays the first scene; Tier 3 derivation matches the
  winter stages.
- Session: Mara talk, Vance evidence line once, Dev's first evidence fact
  in play, cook chat sequence, engineer line on the research floor, winter
  introductions, Stuggle VIBE CHECK plus repeat follow-up.

## Known limitations

- The engineer's memory line surfaces as ambient text; there is still no
  Technocopia modal UI driving its mini-games in GameActivity.
- Vance's HeardScheduling and HeardFormerEmployee evidence facts are
  wired by Historical M6: Rosa (former Vance's cook) wires
  HeardFormerEmployee and Tomas (Vance's line cook on break) wires
  HeardScheduling, so the three-fact chain completes in live play and
  sets the Vance ExposedDeception memory fact. Talking to Dev wires
  SawExhaustion.
- RecognizedMural is wired by Historical M16: talking to a roster NPC
  (or the cook, in the counter chat) after the player completes the
  Totality wall examine records it (Direct source), and the mural
  dialogue line fires once, below every subject-specific line.
- HelpedRepair is wired (2026-11-08): the Ramen.exe quest IS the
  temperature-controller repair, so completing it records HelpedRepair
  for the EmbeddedEngineer (Direct source). The authoritative completion
  event (the XP grant in grantTechnocopiaRewards) records it per-player
  for each present player (the helpedMask); syncTechnocopiaMemory also
  records it party-wide, so an existing save that already finished
  Ramen.exe heals on the next sync. The repair dialogue ("It's fixed.
  Still working." / "We need a better recipe.") is driven by
  QuestCompleted, which was already recorded.
- Facts defined but not yet recorded by any gameplay event:
  AttendedPerformance, SharedRamen, SupportedChef,
  BrokePromise. They arrive with their quests and venues.
- The Super Bowl public event does not exist yet, so no NPC records
  attendance or a winner. When it lands, the event system must own the
  winner; memory reads it, never stores a second one.
- No global reputation score and no morality score by design. Reactions
  come from character identity and explicit facts.
- Recency uses the world-clock day (`clock.day`). Visit-based clocks in
  older narratives are untouched.
