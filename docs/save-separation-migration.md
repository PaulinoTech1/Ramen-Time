# Save Separation and Migration

Expansion Phase C (2026-11-12). Who owns what between profiles and
campaigns, and how a legacy slot-keyed save becomes per-profile
progression without trusting the legacy bytes, duplicating a one-time
reward, or guessing a human identity. Implementation:
`gameplay/save_separation.h` (ownership, store, activation, credit,
campaign saves) and `gameplay/save_migration.h` (legacy parsing,
proposal, confirmation, journal protocol). Tests:
`tests/save_migration_tests.cpp` (ctest `save_migration`, runner
`tests/run-save-migration.cmd`, 565 checks).

## Ownership

A profile owns one human's character: name, appearance, level/XP,
loadout, equipment, techniques, mastery, achievements, history,
credits, and preferences. A campaign owns the shared world: story,
world state, NPCs, restaurants, bosses, quests, the clock, and Domain
state. Each datum lives in exactly one place: profile data lives ONLY
in the RTPROFILE roster record, campaign data ONLY in the campaign
bundle records. `recordOwner` in `save_separation.h` classifies every
record magic (Campaign, Profile, LegacyPersonal, Migration, Unknown);
the classification is pinned by test over the full magic list.

The roster lives in its own SharedPreferences file named `profiles`
(one key, `roster`, holding the Base64 of the RTPROFILE record),
separate from the campaign checkpoint files (`arena-checkpoint`,
`market-campaign`). Profiles are per-human, not per-campaign: a New
Game clears the checkpoint file and never touches the `profiles`
file. The roster commits with the lifecycle save (`persistFight` calls
`persistProfiles`); a JNI `saveProfiles`/`restoreProfiles` pair moves
the record across the boundary, following the `saveLevels`/
`restoreQuests` pattern, plus `beginProfileRestore` and
`confirmProfilesCommitted` (the M-4 acknowledgment, below). The JNI
size guard is 65536 (the RTPROFILE cap), not 2048: a full 32-profile
roster exceeds the per-record caps used by the slot arrays. Java and
native wiring are IMPLEMENTED_UNVERIFIED on the VM (no JDK, no .cmd
execution, native.cpp not host-compiled); Grok's compile run is owed.

### Duplication window (bounded, documented)

The legacy slot-keyed records RTLEVEL, RTLOADOUT, and RTMASTERY still
live in the campaign bundle and still drive the 4-player session load
path. This phase does not change that path, and existing saves load
byte-identically until migration runs (pinned by test). Migration
copies slot progression into profiles and leaves the legacy records
untouched, so during Phase C the same progression exists in both
places. The window closes in Phase E, when slots derive from profiles
and the legacy records become inert; Phase H removes them from the
bundle. The migration journal binds each migrated profile set to the
exact legacy bytes it came from, so the duplication is auditable,
never silent.

## M-4: commit before use

Grok G-030/G-031 demonstrated checkpoint-restore id reuse: ids issued
in memory but never committed are rewound by a restore, and the same
id is then issued to a different character. The `ProfileStore`
enforces the ordering structurally with a commit watermark:
`committedNextId` is the roster `nextId` as of the last successful
commit (or restore). An id is usable outside the roster only when it
exists in the roster AND is below the watermark, so every id is born
uncommitted no matter which code path created it (including direct
`createProfile` calls on the roster: the gate is structural, not
procedural), and only `storeConfirmCommitted` / `storeRestore` can
advance the watermark. Activation, credit, and host designation take
the store and reject uncommitted ids. `confirmMigration` takes a
`CharacterRoster`, creates only new ids, and does not use existing ones.
On device, `confirmProfilesCommitted` runs only after the
SharedPreferences `commit()` returns true; a failed commit leaves new
ids pending. A restore adopts the restored roster wholesale and
rewinds the watermark with it, so a pending id the restore rewinds
past was never usable elsewhere and nothing dangles. The watermark is
pinned by tests, including the restore-rewind-and-safe-reuse sequence
and the raw-mutation structural case; removing the watermark check
fails exactly the pending-id tests (mutation-verified).

## Activation and credit

`ActiveProfiles` is the session's active-profile set: at most 12
profiles, no duplicates, each flagged host or guest. Activation is
gated on the M-4 watermark. A restore can invalidate a previously
valid set (the store rewinds under it); callers re-validate after
every restore (fail closed).

`applyCredit` grants one participation-credit event to a profile in
the store. It is gated on the watermark and idempotent on the event
id: replaying the same event returns `AlreadyApplied` and changes
nothing (mutation-verified: removing the dedup check fails exactly the
replay tests). Effects: Revive increments `statistics.revives`; ANY
kind with a boss context sets the boss credit bit, because
participation (support, revives, guarding), not damage, earns credit;
`campaignCompleted` increments `campaignsCompleted` (the completion
policy is Phase H; this is only the idempotent mechanism). Bounded
counters saturate at the `validProfile` caps. The caller owns the
applied-ids set; Phase H persists it. Credit touches only the store,
never campaign state: a guest accrues personal credit without
overwriting their own campaign or the host's. Support/guard/revive
COUNTS beyond the existing fields are Phase H statistics work; the
kinds exist in the event now so the eligibility rule is pinned before
any producer exists.

## Host campaign (data level)

`CampaignSave` names a campaign, its host profile, and the migration
event that created it, serialized as RTCAMPAIGN 1 (transactional load
with round-trip canonicality, same discipline as RTPROFILE). A
migrated campaign's id IS its migration event id: the migration is
the campaign's birth event. The host is NEVER guessed from slot order:
migration leaves `hostId` undesignated, and `designateHost` requires a
committed id. Voting and host-authority runtime logic are later
phases; fresh-campaign id assignment is Phase H. No Java reads or
writes RTCAMPAIGN yet; the format is specified so Phase F/H can wire
it.

## Migration

### Identifying a legacy save

A legacy save is a campaign checkpoint whose personal progression
still lives in RTLEVEL, RTLOADOUT, and RTMASTERY.
`identifyLegacySave` parses all three with the existing validated
loaders (`loadLevels`, `loadLoadouts` against the loaded levels,
`loadMastery`); any failure is `Invalid`, never a silent default. The
one documented absence is mastery: older saves without an RTMASTERY
record load all-zero mastery, and migration matches that. Levels or
loadouts absent while the other is present is `Invalid` (no documented
default case covers a partial pair); both absent is
`NothingToMigrate`. The exact original record texts are captured for
the backup and are never modified by any step.

### Proposal and confirmation

Slot order does not prove human identity, so migration is two API
steps. `proposeMigration` builds a reviewable proposal: the parsed
legacy state, the default slot assignments (slot i to the fixed
identity's template and name), and the backup text. It mutates
nothing. `confirmMigration` takes the proposal plus one confirmation
per slot (confirmed, optional template override, optional name
override) and builds the commit bundle. Unconfirmed slots are skipped:
their progression stays in the backup only, and a later migration can
pick them up. Migration NEVER modifies an existing profile: every
confirmed slot becomes a NEW profile with a fresh id, and adopting
slot progression into an existing profile is a Phase H decision. At
least one confirmed slot is required; the roster cap and the INT64_MAX
id bound are enforced by building the candidate through
`createProfile` and validating the whole candidate before anything is
written. The confirmation UI lands in Phase F; this API is the
contract it will call, and nothing on device triggers a migration in
this phase.

### No fabrication, no duplicate rewards

Migration copies slot progression (level, loadout, mastery) verbatim
into the new profiles. It fabricates nothing: `bossCredits`,
`achievements`, and `campaignsCompleted` start at zero, because the
legacy save records only per-slot boss-win COUNTS (`bossWins`/
`repeatWins`, preserved in the profile level), never which bosses a
slot defeated. Per-boss credit starts accruing post-migration through
participation credit events. Campaign-owned one-time rewards (RTBOSS
seals, quest marks, campaign achievements) stay campaign-owned and
are never re-granted as profile rewards. Pinned by test: a slot with
`bossWins` 3 migrates to a profile with `bossWins` 3 and
`bossCredits` 0.

### Journal/commit protocol

The protocol runs against the `profiles` store (keys: `roster`,
`journal`, `backup`, `applied`) and relies on exactly one platform
guarantee: a SharedPreferences `commit()` writes its whole Editor
batch atomically. The `ProfilePrefs` interface abstracts the store so
the protocol is host-testable with crash injection; the Java driver
lands in Phase F.

1. PREPARE: validate the commit bundle, check the applied log for this
   event id (replay guard), refuse when another migration's journal is
   present, compare-and-swap the current roster text against the base
   roster text the candidate was built from (a concurrent roster
   mutation aborts the run), then atomically write backup + journal
   (prepared). The journal's EXISTENCE means prepared; there is no
   committed journal state.
2. COMMIT: re-check the journal and the compare-and-swap, append the
   event id to the applied log, then ONE atomic batch writes roster +
   applied and removes the journal. A crash before the batch leaves
   the prepared journal; a crash after it leaves the committed roster
   with no journal. There is no intermediate state.
3. VERIFY: read back roster + applied log + journal presence and
   confirm they match the commit bundle exactly.

Recovery (`recoverMigration`) adjudicates a leftover prepared
journal: a roster already holding the candidate result rolls forward
(complete the applied log, remove the journal); anything else rolls
back (remove the journal, leave the roster untouched). A corrupt
journal, or an applied log claiming an event the roster does not
show, fails closed and touches nothing. The backup is written by
prepare and never removed by the protocol: it holds the most recent
migration's unchanged source, is inert without its journal, and is
overwritten by the next migration.

Single-writer assumption: one migration runs at a time per device, and
the roster is not mutated concurrently with a migration run. The
compare-and-swap check catches roster mutations between runs
(prepare, crash, normal play, resume); within a run the protocol is
synchronous. Concurrent execution is refused by the journal check,
not serialized.

### Event ids and idempotency

Every migration has a unique event id, derived deterministically from
its content (FNV-1a-64 over backup + roster texts, forced odd so 0
stays reserved). The same legacy source with the same confirmations
yields the same id, so replaying a migration (retry after a crash,
double execution) hits the applied log and is a no-op returning
`AlreadyApplied`, never a second set of profiles. A different
migration yields a different id with overwhelming probability; the
64-bit content hash is the same class of guarantee as the `mealHash`
record integrity.

### Formats

- RTBACKUP 1: header + exactly three hex lines (levels, loadouts,
  mastery; the mastery line is empty when the save has no mastery
  record). Load validates the decoded texts with the record parsers
  and requires round-trip canonicality.
- RTJOURNAL 1: header + `<eventId> <legacyHash> <rosterHash>
  <baseHash> <profileCount>`, then one `<slot> <profileId>` line per
  assigned slot in increasing slot order. Strict parse, canonicality.
- RTAPPLIED 1: header + one event id per line in application order.
  No duplicates, no zero ids, canonicality.

All three loaders are transactional (a corrupt record is rejected
without mutating the destination) and reject non-canonical spellings
(leading zeros, signs, uppercase hex, CRLF, extra whitespace,
trailing junk) via round-trip canonicality, pinned by tests.

## What is NOT in this phase

No gameplay expansion (the sim stays 4-player); no lobby/menu UI
(Phase F); no native 12-player expansion (Phase D); no balance
changes; no controller Stages C/D work; no change to the frame JNI
contract (44 in / 59 out untouched). The Java migration driver
(prefs sequencing + the human confirmation step) lands in Phase F
with the confirmation UI; the C++ protocol is complete and
host-tested now. The per-character first-clear XP ledger remains
gated on Boss's save-format decision and is NOT implemented here.
No existing RT* record format changed; existing saves load
byte-identically until migration runs.

## Deferrals recorded

- Java migration driver + confirmation UI: Phase F.
- Profile-to-slot gameplay wiring: Phase E (closes the duplication
  window; legacy records become inert).
- Legacy record removal from the bundle: Phase H.
- Applied-ids persistence for credit events: Phase H.
- Support/guard/revive count statistics: Phase H.
- Fresh-campaign id assignment: Phase H.
- Adoption of slot progression into an existing profile: Phase H
  decision (migration never modifies an existing profile).
- Device/PC verification of the Java + JNI wiring: Grok compile run
  owed (IMPLEMENTED_UNVERIFIED on the VM).
