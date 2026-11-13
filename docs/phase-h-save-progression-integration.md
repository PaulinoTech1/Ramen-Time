# Phase H: Save/Progression Integration

Expansion Phase H (2026-11-13). The duplication window closes on the
WRITE side (governed sessions stop producing legacy records); the v2
save adoption policy is defined and pinned; credit applied-ids persist;
the completion policy lands with live producers; support/guard
statistics land with an RTPROFILE version bump; fresh campaigns get
durable ids; the RTCAMPAIGN record is wired end to end. No new RT*
record types: RTPROFILE 2 is a version bump on an existing magic,
RTAPPLIED is reused under a new prefs key, RTCAMPAIGN already exists.
No JNI size changes (132/139 frozen). The D6 divisor cap (Boss,
2026-11-13 11:49 EST: `damageScalePercent` capped at 200%) landed in
this integration, in that one function only; no other divisor or
retune work, and the regional flat-damage path is untouched. No
renderer changes (Phase I). C1 untouched. Template 5 stays Noor. No
first-clear XP ledger (Boss-gated). No new narrative content.

Implementation: `gameplay/credit_log.h` (new), `gameplay/session.h`,
`gameplay/character_profiles.h`, `gameplay/save_separation.h`,
`gameplay/arena.h`, `app/src/main/cpp/native.cpp`,
`GameActivity.java`, `ControllerActivity.java` /
`MigrationDriver.java`. Tests: `tests/save_progression_tests.cpp`
(ctest `save_progression`, runner `tests/run-save-progression.cmd`).

## 0. Decisions log (worker decisions, not Boss decisions)

- H1: removal semantics (section A). Governed sessions produce no
  legacy texts; the suppression is sticky within a load epoch.
- H2: the ungoverned fallback reads the fossil (section A).
- H3: v2 adoption policy (section B). Writers always v2; v1 loads
  with defaults; migration rejects mixed; session restores reject
  mismatched versions and latch suppression.
- H4: applied-ids persistence (section C). RTAPPLIED 1 under key
  `creditApplied` in the `profiles` prefs file; bound 2048 ids,
  oldest-eviction.
- H5: event-id derivation (section C). Domain-separated FNV-1a-64,
  forced odd; producers inert when the campaign id is 0.
- H6: completion policy (section D). Only the Golden rematch victory
  completes a campaign; every rematch victory counts.
- H7: victory credit (section D). Every present bound profile gets a
  boss-context event, kind Damage; guests accrue identically to
  hosts; ungoverned sessions accrue no profile credit.
- H8: act observation (section E). Arena counters + Session delta
  observation; revive/cure/guard acts carry no boss context.
- H9: statistics fields + RTPROFILE 2 (section F).
- H10: fresh-campaign id derivation (section G).
- H11: campaign record wiring (section G). Session holds the
  CampaignSave; host mirrors the bound host.
- H12: adoption decision (section H). Migration never modifies an
  existing profile; the Phase C rule is kept, not implemented around.

## A. Legacy record removal (write-side closure)

Phase E closed the duplication window on the LOAD side (governed
sessions never read legacy records). Phase H closes it on the WRITE
side: a governed session produces no RTLEVEL/RTLOADOUT/RTMASTERY
text at all.

Mechanism, two layers:

1. Native: `Session::saveLevelsText`, `saveLoadoutsText`, and
   `saveMasteryText` return the empty string when legacy writes are
   suppressed (below), and the live-array serialization otherwise.
   The A-E1 merge is REMOVED (superseded): with removal enforced, no
   governed serialization exists to merge, so the merge code and the
   `legacyLevels`/`legacyLoadouts`/`legacyMastery` snapshots are
   deleted. The A-E1 tests (profile_routing sections 10-11) are
   superseded by new tests pinning empty-when-suppressed and
   byte-identical-when-writable. Reason recorded: the merge protected
   governed writes; removal eliminates governed writes, so the merge
   is dead code that could mask a future write-path regression by
   producing plausible text. Deleting it makes any governed
   serialization visible as empty output, which the Java empty-guard
   drops.
2. Java: the length guard is the mechanism. `persistFight` and
   `onSaveInstanceState` skip a legacy key when the native text is
   empty (`levels.length > 0`), so an empty native text can never
   overwrite a stored record with empty bytes. No `profileGoverned()`
   JNI query is needed: governed always implies suppressed (bindings
   exist only via `bindSlotProfile`, which latches suppression), so
   the empty text and the governance predicate coincide exactly.
   The Bundle path uses the same guard (`nonEmpty`), falling back to
   the stored fossil on restore.

Suppression flag. `Session::legacyWritesSuppressed` is sticky within
a load epoch: it is set when the first binding is created
(`bindSlotProfile`, i.e. the live arrays become profile-derived) and
when a version mismatch is detected (section B), and it is reset
only by `beginLevelRestore`, which opens every load sequence. It is
deliberately NOT reset by unbinding: a session that held bindings
this epoch keeps suppression after unbinding, because its live
arrays hold profile-derived values and fresh defaults, and writing
them would clobber the fossil (the pre-existing unbind edge, now
closed). It is NOT reset by `beginProfileRestore`: that call runs
after the legacy restores, and resetting there would wipe a
mismatch latch before persist. A fresh session starts writable; a
never-governed session writes legacy records exactly as before.

What removal does NOT do: it never deletes stored records. Java
never calls `remove()` on the three keys. The stored legacy texts
stay in the checkpoint prefs, frozen at the last ungoverned write:
the fossil. An ungoverned load reads the fossil (possibly stale
relative to profile progression, but real data, and the only
recovery source if the roster is lost). That staleness is the
documented tradeoff of removal: once governed, the roster is the
source of truth and the fossil is a frozen fallback, not a mirror.

## B. V2 adoption policy (D13)

The writers already emit v2 (12-slot) texts unconditionally since
Phase D. The policy pins the remaining behavior:

- Trigger: the first save after a v1 load adopts v2. The stored
  record is replaced by the v2 text; no v1 text is preserved in the
  bundle (the migration backup holds original bytes when a migration
  ran). Adoption never invents slot 4-11 progression: v1 loads fill
  slots 4-11 with fresh defaults, and the adopted v2 text carries
  exactly those defaults until play changes them.
- Migration: mixed versions are Invalid, fail-closed (existing
  `parseLegacyTexts` rule, unchanged). Migration copies data across
  a trust boundary and needs cross-record consistency.
- Session restores: a version mismatch across the three legacy
  records is rejected at the first mismatched restore, and the
  mismatch latches `legacyWritesSuppressed` for the epoch. Rationale:
  a v1 levels record (slots 4-11 at level 1) plus a v2 loadouts
  record (slots 4-11 with level-gated techniques) would fail
  `validLoadout`, fall back to defaults, and overwrite the valid v2
  loadouts on the next save. Rejecting the mismatched record with
  the standard rejected-record fallback (defaults) while suppressing
  writes preserves the fossil. Mixed stores are unreachable through
  normal flows (one atomic batch writes all three records, all v2
  since Phase D); the check is defense-in-depth for tampered or
  hand-built stores, and it extends the D13 rule to the session path
  consistently.
- Version tracking: one tracker, `legacyRestoreVersion` (0 = none
  seen this epoch). Each restore records its version after a
  successful load; `beginLevelRestore` resets the tracker with the
  latch (it opens the sequence). A restore whose version differs
  from the tracked version is rejected and latches suppression.
  Mastery has no level dependency but is checked identically, so a
  mixed store fails closed as a whole. A corrupt record (load
  failure) never reaches the check, so version tracking is
  untouched by corrupt restores.

## C. Applied-ids persistence + event-id derivation

`applyCredit` (Phase C) is idempotent on the caller-owned
`appliedIds` vector. Phase H persists that vector.

Storage: the applied credit ids live in the `profiles`
SharedPreferences file under the NEW KEY `creditApplied`, holding an
RTAPPLIED 1 record (the existing `saveAppliedLog`/`loadAppliedLog`
codec, reused verbatim). No new record type: the magic already
exists for the migration applied log, and the two logs are separate
keys with separate id domains (migration event ids vs credit event
ids never mix). The credit log commits WITH the roster in one
Editor batch (same prefs file), so a roster commit and its
applied-ids commit are atomic together: no torn state where credit
is durable but its id is not, or vice versa. Java persists the
credit log in `persistProfiles` (same batch as the roster) and
restores it in the `onCreate` sequence; the Bundle path carries it
for rotation. JNI: `saveCreditLog` / `restoreCreditLog` (65536 size
guard, same as the roster; the bound below keeps the record small).

`CreditLog` (`gameplay/credit_log.h`): a bounded ordered id set.
Bound: 2048 ids. Recording beyond the bound evicts the oldest id.
Rationale: replay protection covers the recent window; older events
cannot re-fire because their ordinals advance monotonically
(victory ordinals advance with `victoryCount`; act ordinals advance
with the durable counters), so an evicted id is never regenerated.
The bound keeps the record far under the 65536 guard (2048 ids at
~21 bytes is ~43KB worst case for 20-digit ids; typical ids are
shorter, and the codec rejects oversize records rather than
truncating). `creditLogRecord` enforces the bound on record;
`applyCredit` keeps its `vector<uint64_t>&` signature and Session
routes every credit grant through `Session::grantCredit`, which
applies then enforces the bound via `creditLogEnforceBound`. A
hand-built oversize log loads only if it parses and fits the guard;
the bound is enforced on record, never by silent truncation at save.

Event-id derivation (H5). Two domain-separated functions, both
FNV-1a-64 over a canonical encoding, forced odd (0 stays reserved).
The recipient profile id is part of BOTH derivations: the
applied-ids set is global, not per-profile, so two profiles
granted for the same victory must carry distinct ids or the second
grant drops as AlreadyApplied.

- Victory: `victoryCreditEventId(campaignId, bossId, victoryCount,
  profileId)`. The ordinal is the boss's `victoryCount` AFTER the
  increment (durable campaign state), so a replayed victory after a
  campaign rollback regenerates the same id and dedups.
- Act: `actCreditEventId(campaignId, profileId, kind, ordinal)`. The
  ordinal is the profile's durable counter for that kind + 1
  (revives/supports/guards), so a crash between grant and roster
  commit regenerates the same id and dedups.

Producers are inert when `campaignId == 0`: without a campaign
identity, two campaigns would derive colliding ids and the second
campaign's grants would drop as AlreadyApplied. Section G assigns
every campaign a durable id at load/new-game/migration time, so
inertness only covers degenerate states (tests, graphics probe).

Torn-batch residual (documented, pre-existing): the checkpoint file
and the `profiles` file commit separately. A failed checkpoint
commit with a successful roster commit can leave profile credit
durable while the campaign rolls back; the re-fought victory then
re-grants under the SAME event id (same ordinal) and dedups for the
bit, but a counter increment (campaignsCompleted on a rematch) is
protected by the same dedup. The residual that remains is credit
LOSS (checkpoint committed, roster not): the boss stays defeated
and the credit never re-fires. Closing it needs a two-phase
protocol across the two files; out of scope, recorded here.

## D. Reward ownership + completion credit

Ownership rule (unchanged from Phase C, now with producers): a
profile owns its own credit. `applyCredit` touches only the store,
never campaign state. A guest accrues personal credit in the roster
without touching the host campaign's records or their own campaign.
Completion credit is per profile, not per slot: `campaignsCompleted`
increments on the PROFILE, and slot arrays never hold it.

Victory credit (H7). At each of the three victory record sites
(`recordRegionalVictory`, `recordOpeningVictory`,
`recordSusanoVictory`), every PRESENT slot with a binding receives
one credit event: boss context = the defeated boss, kind = Damage.
Kind Damage is the combat-participation marker: it increments no
counter (damage has no counter field) and sets the boss bit. The
bit means "defeated this boss while participating": supporting,
reviving, and guarding participants earn it identically to
damage-dealers, because the event fires at victory for every
present participant. Ungoverned sessions accrue no profile credit
(no profiles exist; slot arrays hold `bossWins` as before). Guests
and hosts accrue identically; no host/guest distinction exists in
credit. Victory credit fires exactly once per victory because the
record sites fire exactly once per victory, and the event id makes
a replayed call a no-op.

Completion policy (H6). `campaignCompleted` is set ONLY on the
Golden rematch victory: `recordRegionalVictory` with
`id == BossId::GoldenChicken` (the fight that marks the boss
defeated and gates convergence). Every rematch victory counts,
including repeats: each is a completed campaign run, and the
counter saturates at the `validProfile` cap. The opening victory,
Susano victory, and regional victories never complete a campaign.
Considered and rejected: the Ramen Convergence as the completion
point. The Convergence is a ritual/choice sequence, not a fight
victory, and the rematch is the campaign's final boss
(`requiredForCampaign`); the seal campaign completes at the
rematch, and the Convergence opens the Domain endgame after it.

## E. Act observation (revive / cure / guard)

Mid-fight acts are observed, not polled from event bits (event bits
feed the Java snapshot and must not be consumed by Session).

Arena counters (behavior-neutral additions to `Arena`):
`reviveCompletions[12]`, `cureCompletions[12]`, `guardBlocks[12]`.
Incremented at the existing sites: revive completion (revived
player restored), cure completion (poison cleared by a teammate),
and each damage application halved by guarding (four sites: three
in `Arena::step` for the opening fight, one in `RegionalFight::step`
for regional fights; the regional arena is non-combat, so the two
sets never double-count). Counters never feed decisions; they are
observation-only, and `checkpoint.h` does not serialize them (its
explicit field list is unchanged).

`Session::observeParticipationCredit` runs at the end of each step
path (opening fight and regional fight) and reads counter deltas
against last-seen values. The opening arena's last-seen values
persist for the session; the regional arena's reset at every
encounter creation (`startRegionalFight`, `startGoldenRematch`,
`startSusanoFight`). A current value BELOW last-seen means the
arena reset (encounter creation, checkpoint restore): the observer
grants nothing that step and re-syncs the baseline DOWN to the
current value, so post-reset acts grant normally (see Defects:
the first implementation kept a high-water mark and swallowed
post-reset acts). Each delta applies one credit event to the
slot's bound profile (unbound slots accrue nothing): revive deltas
are kind Revive, cure deltas kind Support, guard-block deltas kind
Guard. All act events carry `bossId = -1`: a mid-fight act must
never set the boss bit (the bit means DEFEATED, section D); the
kind increments the profile's counter only. Ordinals come from the
durable counters (section C). The observation is exact-once per act
because counters are monotonic within an encounter and deltas are
consumed by advancing the last-seen values; multi-step frames
cannot double-observe.

## F. Statistics fields + RTPROFILE 2

`CharacterStatistics` gains `supports` and `guards` (caps 100000,
mirroring `revives`). Phase C's `applyCredit` already incremented
revives, set the boss bit for any kind with boss context, and
incremented campaignsCompleted; Phase H adds the Support and Guard
increments (Damage still increments no counter). Bounded counters
saturate at the caps and the event is still recorded as applied.
Templates start at zero; parity tests pin the fresh baseline.

RTPROFILE 2: the per-profile statistics section gains two tokens
(supports, guards), appended after revives. `loadRoster` accepts
versions 1 and 2; v1 texts load with supports/guards zeroed.
`saveRoster` writes v2. Round-trip canonicality is checked against
the SAVED version of the parsed value in the SAME version (a
version-parameterized serializer), so v1 texts keep loading
canonically and v2 texts are canonical in v2. No other field moves.
The JNI size guard (65536) is unchanged; the two tokens add at most
~14 bytes per profile. Java passes the record opaquely (Base64) and
needs no change for the version bump.

## G. Campaign identity + RTCAMPAIGN wiring

`Session` holds a `CampaignSave campaign` member. The campaign id
is the credit event-id domain (section C) and the campaign's
durable identity.

- Fresh campaigns: `deriveFreshCampaignId(nonce)` =
  FNV-1a-64 over a domain-separated encoding of the nonce, forced
  odd/nonzero. Java supplies `System.nanoTime()` as the nonce when
  no campaign record exists at load (new game or a pre-Phase-H
  save). The id is assigned once and persisted in the RTCAMPAIGN
  record; later loads restore it. Uniqueness rests on the nonce
  (nanosecond time is unique per call on a device); the derivation
  is tested for nonzero + distinctness, never for secrecy.
- Migrated campaigns: DEFERRED. The Phase C rule says a migrated
  campaign's id IS its migration event id, but adopting it needs
  lobby plumbing that does not exist: the migration event id must
  travel through `MigrationDriver.Result` to ControllerActivity,
  which must write the RTCAMPAIGN record to the checkpoint file
  (a different prefs file from the migration's atomic batch, so it
  cannot join the commit). Phase H does NOT implement that path. A
  post-migration campaign instead adopts a FRESH id on its first
  Phase H launch (no record exists, so the fresh-id rule applies).
  The invariant (a unique, durable campaign identity; credit dedup
  within it) holds either way; the migration-event-id linkage is
  auditability, not correctness, and `saveMigratedCampaignRecord`
  (the record builder, tested) exists for the follow-up. The
  follow-up must also decide the checkpoint file (arena vs market)
  the lobby writes to. No Session adoption method exists: the
  record is adopted through `restoreCampaign` on launch like any
  other campaign record.
- Host: `campaign.hostId` mirrors `hostProfileId` (maintained in
  `revalidateHost`/`setHostProfile` and on the first bind; the host
  is always a bound, committed id). `designateHost` remains the
  explicit API. The record's host is informational; runtime host
  authority still keys on `hostSlot`/`hostProfileId`.
  `restoreCampaign` does NOT revalidate the host (bindings do not
  exist yet at restore time; revalidating then would wipe the
  record's host id): it preserves the record's host id when the
  restored store resolves it, and the first host change in the
  session mirrors the live host. Restoring the designated host
  across launches (lobby reads the record's host and calls
  `setHostProfile`) is a lobby follow-up; the live host is
  authoritative meanwhile.
- Wiring: JNI `saveCampaign` / `restoreCampaign` (+
  `beginCampaignRestore` resetting the member); Java persists the
  `campaign` key in `persistFight`, restores it in the `onCreate`
  sequence (after profiles, before clock), and carries it in the
  Bundle. No campaign record is written when the id is 0 (degenerate
  states only; every real load assigns or restores an id first).

## H. Adoption decision (no implementation)

Migration NEVER modifies an existing profile. The Phase C rule is
KEPT: every confirmed slot becomes a NEW profile with a fresh id.
Adopting slot progression into an existing profile is NOT
implemented in Phase H. Rationale: slot order does not prove human
identity, and adopting unverified slot data into a human's existing
profile would overwrite progression that human earned. A returning
player with an existing profile who migrates a legacy save gets a
separate new profile; merging is a human decision that needs Boss's
word and a UI that does not exist. Pinned by test: `confirmMigration`
leaves every pre-existing profile byte-identical (existing
save_migration coverage, re-pinned here).

## I. Restoration invariants (tested sequences)

The new suite drives REAL save texts through adversarial sequences
and pins: bind/unbind/re-bind convergence (both orders, repeated);
restore-clears-bindings + re-bind; profile restore rewinding the
store past bound ids (bindings drop, no dangling credit); governed
save producing no legacy text at every point of every sequence;
ungoverned save byte-identical after a full legacy round-trip;
migration confirm + interrupt (journal left prepared) + recovery
(roll forward / roll back) + replay (AlreadyApplied, no duplicate
profiles); partial binds + governed saves (no fossil clobber, no
legacy write at all); credit events across save/restore (applied
log round-trip, replay dedup after restore, eviction boundary);
version-mismatch sequences (reject + suppress + fossil preserved);
v1 adoption (first save writes v2, slots 4-11 defaults preserved).
All fixtures are synthetic; no real device save is read or written.

## J. What stays residual

- Torn checkpoint/roster commits (section C residual).
- Java/JNI changes are IMPLEMENTED_UNVERIFIED on the VM (no JDK, no
  device); Grok's compile + checks run is owed.
- Guard-block observation covers the four guard-halving sites (three
  in `Arena::step`, one in `RegionalFight::step`); a future damage
  path must increment the counter or guard acts on that path go
  uncounted (documented at the counter declaration).
- The fossil (section A) is frozen, not live: an ungoverned load
  after governed play reads pre-governance progression.
- Campaign completion counts every rematch victory (H6); a
  first-only rule would need Boss's word.

## K. Defect-rule coverage

Invariants: one datum in one place (ownership); no governed legacy
write from any path; no duplicate reward (idempotent credit +
migration replay); no fabricated progression (v1 defaults, migration
verbatim, no adoption); M-4 ordering (credit/bind/host gated on the
watermark). Code paths: all three victory sites, both step paths
(observation), all restore/save paths, the migration protocol, the
Java persist/restore paths (by inspection + Grok compile). Adversarial
sequences: section I. Every confirmed defect gets a permanent
regression test; defects found during this phase are recorded in
DECISIONS.md with their tests.

## L. Defects found and fixed in this phase

1. Observation high-water mark (found by the new suite, section 7):
   the first `observeArenaParticipation` implementation kept
   `lastSeen = max(lastSeen, current)` on counter regression, so
   after a checkpoint restore (counters reset to 0) every act below
   the pre-restore count was swallowed: a player who had 5 observed
   revives, restored, then revived 3 more got credit for none of
   them. Fixed at cause: the baseline re-syncs DOWN to the current
   value on regression (grant nothing that step, track the new
   baseline). Regression test: "counter regression re-syncs without
   granting" + "credit resumes from the new baseline".
2. `restoreCampaign` host wipe (caught during implementation,
   before any test ran): the first draft called `revalidateHost()`
   after loading the record, but bindings do not exist yet at
   restore time, so revalidation would have wiped the record's host
   id on every load. Fixed: `restoreCampaign` preserves the
   record's host id (dropping only ids the restored store does not
   resolve); the mirror runs on host changes only. Regression test:
   "campaign with resolvable host restores" + "resolvable host
   preserved".
3. Victory event ids missing the recipient (caught during design,
   before implementation): the first derivation draft keyed victory
   ids on (campaign, boss, ordinal) only, which would have dropped
   the second recipient's grant as AlreadyApplied against the
   global applied-ids set. Fixed: profileId is part of both
   derivations. Regression test: "recipient distinguishes victory
   ids" + the two-profile victory test.
