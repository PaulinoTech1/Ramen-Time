# Phase F: World Systems + Lobby + Character-Select UI

Expansion Phase F (2026-11-13). The lobby grows to twelve rows
(controller Stage E); character select and the save-migration
confirmation UI land; the HUD goes count-aware and compact at twelve
with per-player prompt labels; the counter seats twelve diners; story,
Susano, Convergence, and NPC systems run under host authority with
initiator attribution; and the shared camera accommodates the party
spread within the fixed oblique vantage. No boss scaling or retuning
(Phase G: the D6 divisor is unchanged), no renderer cache work
(Phase I: the gfx kind-9 fallback is unchanged), no haptic event
scaling (Stage F), no save-format changes, no JNI contract size
changes (132/139, the Phase D contract test still passes), no
CalibrationActivity. C1 stays open: no binding change, no pause-menu
entry, no cat-menu route decision. The provisional template-5 name
stays Noor. No per-character first-clear XP ledger work (Boss-gated).

## A. Lobby (controller Stage E)

ControllerActivity grows from 4 diagnostic rows to 12 (rumble test,
stop, per-player rumble enable, intensity slider, reclaim, release),
one per slot. The heading join-status loop already covered 12 slots
(Phase E); the inventory line now derives from LobbyRows, and every
detected device gets a device line: unregistered devices show their
rejection reason when the registry gave one (notably "registry
full"), registered ambiguous devices are flagged, registered
unambiguous devices show no suffix. The lobby works with 1-12
devices and degrades truthfully: a slot with no identity invites
joining, a slot with an identity but no device asks for reconnection,
and the whole roster/migration UI degrades to diagnostics plus arena
launch with a notice when the native library is missing, never a
crash.

Character-select input from controllers is D-pad up/down on a joined
device, routed in dispatchKeyEvent before Controllers.key: the press
cycles ONLY that device's own slot (input ownership is enforced by
CharacterSelect, not by the Activity). Reclaim and remap capture take
precedence; unassigned devices fall through to join handling. Full
controller-driven dialog navigation is a follow-up; the chooser,
create, rename, delete, and migration dialogs are host/touch driven.

startArena passes two new extras alongside the existing ones:
profileBindings (long[12], 0 for empty slots) and hostProfile (the
effective host profile id, 0 when none). Bindings cross by Intent,
not by live JNI state: GameActivity's beginProfileRestore clears
bindings, so lobby-side binds would be lost. GameActivity applies the
extras after its profile restore, then derives slots from profiles.

## B. Character select / save menu (spec section 8)

CharacterSelect is the Android-free state machine: twelve slots, the
roster snapshot, the template list, and the explicit host. Duplicate
prevention runs at the UI layer on top of the Phase E bindSlot
uniqueness: select() rejects an id already active in another slot.
Input ownership: a controller edit names its own slot and is rejected
for any other slot; host/touch edits (editor HOST) may change any
slot. cycle() moves a slot's selection with wrap-around, skipping
profiles active elsewhere; an empty slot lands on the first entry
cycling down and the last entry cycling up. setHost() is host-only
and requires the profile to be active; hostProfile() is the explicit
host when set and active, else the first bound slot's profile, else
0. setRoster() drops assignments naming profiles the new snapshot no
longer holds (a deleted profile never stays selected) and clears the
explicit host when its profile is gone or inactive. validate() pins
the invariant: every active id is in the roster, no id active twice.

The Activity renders one row per slot (P-number, name and level, HOST
marker, Change and Make-host buttons), the roster list with Rename
and Delete buttons per profile, and dialogs for choosing, creating
(naming + template spinner), renaming, and deleting. Roster
operations call the Phase B/C APIs through JNI against the live
store; the Activity persists with profileRosterSave plus ONE prefs
commit of the roster record plus profileRosterConfirm (the M-4
watermark: created profiles bind only after save, commit, and
confirm). Rename never resets progression (the API changes only the
display name; pinned by test). Delete requires explicit confirmation
in both the dialog copy and the API (confirmed=false is a no-op).

The profile list crosses the bridge as tab-separated lines: `T` lines
(index, name, blurb) per template, `P` lines (id, hex-encoded name,
level) per profile. Malformed lines are skipped and counted in the
status text; the roster never fails to load over one bad line.

## C. Migration confirmation driver (A-C1)

MigrationDriver is the user-facing driver for the Phase C
propose/confirm API, and the A-C1 constraint is structural: every
protocol step applies its batch through EXACTLY ONE Store.putBatch
call, and the production adapter implements putBatch as ONE
SharedPreferences Editor commit(), never separate applies. An empty
batch (a refusal) applies no putBatch call at all. Prepare and commit
are SEPARATE batches by design: a crash between them is the recovery
case the journal exists for.

The run order is recover first, then confirm, prepare, commit,
verify. Recovery runs before every run because AlreadyApplied does
not itself remove a leftover journal: a stale prepared journal is
adjudicated (rolled back or forward) or the run refuses to start.
AlreadyApplied short-circuits with no batch and no duplicate
profiles. Corrupt or inconsistent journals refuse before confirm.
Each step reads a fresh snapshot (roster/journal/backup/applied plus
a presence mask: bit 1 roster, 2 journal, 4 backup, 8 applied), so a
step never acts on a stale read.

Outcome codes are pinned to the C++ enum order in save_migration.h.
MigrationOutcome: 0 Prepared, 1 Committed, 2 AlreadyApplied,
3 JournalInFlight, 4 RosterChanged, 5 NotPrepared, 6 InvalidCommit,
7 CorruptStore, 8 StorageFailed, 9 VerifyFailed. RecoveryOutcome:
0 NoJournal, 1 RolledBack, 2 RolledForward, 3 CorruptJournal,
4 Inconsistent, 5 StorageFailed. BRIDGE_FAILED (-1) is the driver's
own code for a malformed bridge result or an unappliable batch.
Step results encode as the outcome code line plus `W` lines
(key, hex value) and `R` lines (key); parsing is strict (known keys
only, hex-decodable values, no duplicate keys). Proposals encode as
the slot count plus `S` lines (slot, template, hex name, level, boss
wins, repeat wins); parsing requires exactly slotCount lines, slots
in order, templates 0-11, levels >= 1. Confirmations encode twelve
lines always (slot, confirmed flag, template override, hex name
override); the C++ confirm step reads only the proposal's slots.

The Phase F migration UI confirms or skips each proposed slot (all
checked by default). Template and name overrides are supported by the
API and the bridge but NOT exposed in the Phase F dialog; exposing
them is a follow-up. The checkpoint read is market-campaign when it
holds an opening record, else arena-checkpoint, mirroring startArena.

## D. HUD (spec section 17)

The HUD is count-aware and compact at twelve. The damage-flash loop
and the impact-sound loop (including the boss-cluck bit) grow from 4
to 12, fixing the slots-0-3-only edge: sounds were missed when slots
0-3 were ALL absent. The opening status line grows to 12 with a line
break every four players (identical output for four players). The
fight-rows loop and the downed check grow to 12. The haptic event
loops STAY at 4: haptic event scaling belongs to controller Stage F,
not Phase F, and the loops carry comments saying so.

GameHudView grows its damage mask loop to 12 and its party regex to
P1-P12 (groups renumbered). Above four party lines the view compacts:
a single-line separator, 11sp text, tighter padding, a 2dp top
margin. Rows keep the P-number plus the profile or template name, so
identity never rests on color alone. HudText.partyLine matches
P1-P12 and rejects P0/P13. The twelve player colors already exist in
the renderer and models; the counter colors are aligned to the same
table (section E). Three-dimensional overhead numbers are now built
(dots-to-numbers fix, 2026-11-23): each head carries the player's
number as a 7-segment glyph in the player colour on a dark plate;
the HUD name/number identifiers remain the Phase F answer to spec
section 16.

QTE, cinematic, and prompt labels use PER-PLAYER bindings for
TARGETED prompts: PromptLabels.targetSlot parses the LAST P-number
from the header (PHASE, PLAYER, P0, and P13+ never match), and the
label resolves through that slot's device MappingProfile, falling
back to global when the prompt is untargeted or the slot has no
device. Group prompts keep global resolution: the shared overlay
shows one label, and per-device labels for group prompts need
per-player prompt UI, a follow-up, not a silent wrong label. The
world guide text ("Press Confirm") stays global with a comment: it
is untargeted, any player may press. The pause menu and the
controller-options panel stay global (C1 untouched).

## E. Counter seats (D9)

buildCounterModel seats twelve diners. Slots 0-3 keep their EXACT
authored seats (-1.8, -0.6, 0.6, 1.8), colors, markers, and fullness
geometry, so a 4-player counter is unchanged part for part (11 parts
empty, 45 full, 540 triangles). Slots 4-11 extend the row
symmetrically at the same 1.2 spacing (-3.0/3.0, -4.2/4.2, -5.4/5.4,
-6.6/6.6); the counter body and top extend to cover them (half-widths
6.9/7.05). Colors are the twelve player colors, identical to
playerColor. Markers are (slot%4)+1 dots in tiers of four (tier
height 1.85 + 0.16*(slot/4)), so the part count grows linearly: a
12-player counter is 113 parts and 1356 triangles, inside a
documented 1400-triangle bound of its own; the 800-triangle budget
pin for the 4-player counter is untouched. Diner boxes participate
in the existing shadow path unchanged; no new shadow code. Phase I
owns any performance re-baseline.

SNAPSHOT DECISION: the snapshot diner globals STAY FOUR. The brief's
item E (grow the globals to 12) conflicts with its own rule against
changing the 132/139 JNI contract sizes: eight more floats would
displace the PIG-03 trial state at snapshot [135..138]. The frozen
contract governs. No Java code reads the diner globals, and all
twelve diners render because buildCounterModel reads meal state
directly. The decision is documented in a native.cpp comment at the
snapshot line and must stay visible: growing the globals needs a
contract change owned by a later phase, not a quiet displacement.

## F. World systems / narrative (spec section 18)

Host authority applies ONLY when profile-governed. Ungoverned
sessions keep the legacy any-player rule everywhere, so solo and
legacy play is untouched. When governed, the host campaign is
authoritative for irreversible story decisions and the initiator
attribution is preserved:

- Generic story choices (storyStep): the confirm edge is gated to
  the host slot; navigation stays shared deliberation; the resolving
  slot is recorded in lastChoicePlayer.
- The four modal delegates (debate, restaurant, competition,
  late-night) take hostSlot and gate their confirm edges the same
  way; the wrappers record lastChoicePlayer=hostSlot on resolve
  (-1 in legacy means unknown, exact when governed).
- Susano: the offer is any-player (discovery plus attribution via
  activePlayer); the accept is host-only, and confirm(player)
  records confirmedBy. A non-host accept is ignored and the offer
  stands.
- Convergence: bowls 1-6 are a shared ritual (any player, attribution
  via activePlayer); the seventh bowl unlocks the Domain, so when
  governed only the host may offer it (nextUnlocks() names the
  unlock bowl). A non-host seventh press falls through without
  consume, so the host's press later in the same tick still lands.
- Boss-fight starts are NOT gated: a defeat returns the party, so
  starting a fight is not irreversible.

The host lifecycle lives in Session: hostSlot defaults to slot 0;
the first binding becomes host; setHostProfile names another BOUND
profile host (unbound ids are refused); unbind, delete, and restore
revalidate through revalidateHost (current host binding wins, else
the lowest bound slot is promoted, else slot 0 with no profile).
hostConfirms(slot) is the single predicate; storyHostSlot() is the
story routing input (host slot governed, -1 ungoverned).

Once-per-campaign: storyChoose refuses a completed quest; the Geno
guidance guard fires only while owed (pinned at 12-player presence);
a completed Convergence takes no more bowls; cinematic fired flags
stay single-fire. NPC/narrative equivalence: NpcChats request/route
already iterate all twelve slots with initiator attribution and
12-bit heard masks; the Phase F suite pins initiation from every
slot, the heard-mask round-trip, and the "started by P<n>" text. No
new narrative content was authored; existing systems were wired to
the twelve-player presence model.

## G. Camera accommodation (spec section 16)

The shared camera accommodates the party spread within the FIXED
oblique vantage: accommodation moves ONLY pan and zoom. Tilt,
offset, and the projection itself are canon and never change; no
view matrix change, no rotation.

accommodateCameraFrame(base, points, count, aspect, baseHalfHeight)
is pure. When the party fits the base frame it returns the base
EXACTLY (bit-identical fields), so clustered play never moves the
camera. Pan shifts only as far as the fit requires (zero when
centered). Zoom steps out from 1.0 to 0.5 in 0.05 steps, never in
past 1.0, only when panning cannot fit the spread. The bounding box
is quantized outward to a 0.5-unit grid and zoom to 0.05 steps, so
slow drift does not swim the frame. Headroom 1.5 covers heads, not
just feet; the edge margin is 0.08 NDC. Pan stays inside the existing
arena bounds (X 8, Z 6); a spread that fits neither is centered as
well as possible at zoom 0.5 (best effort, documented). Invalid
inputs (null list, non-positive count, non-positive or non-finite
aspect or half-height, non-finite points INCLUDING points[0]) return
the base unchanged.

CinematicCamera gains gameplayBase (defaulting to the gameplay
frame) plus setGameplayBase/baseFrame. The idle frame and the
return-blend target use gameplayBase; holdCloseUp starts from it.
Reduced motion ignores it and pins the raw gameplay frame. Default
behavior is identical until accommodation runs.

Session wiring: viewAspect defaults to 0 (unknown, accommodation
disabled), so all existing tests and the benchmark see the exact
gameplay frame; the renderer feeds the live aspect via resize.
updatePartyCamera runs before camera.update each step: it gathers
present walkers when exploring, else present arena players; it uses
the market half-height formula when the renderer would (inside the
market, opening stage not OutsideMarket) and the default formula
otherwise, mirroring native.cpp exactly; it skips when the aspect is
unknown or reduced motion is on. Cinematics, close-ups, and shake
still override the accommodated base. The benchmark never runs
Session or CinematicCamera, so accommodation cannot move the
checksum through the bench.

## H. JNI bridge

Fifteen new JNI functions in native.cpp. Two on GameActivity
(mutex-guarded): bindSlotProfile(int,long) and setHostProfile(long).
Thirteen on ControllerActivity. Roster functions (mutex-guarded,
live store): profileRosterLoad(byte[]),
profileRosterSave(), profileRosterConfirm(), profileList(),
profileCreate(int,String), profileRename(long,String),
profileDelete(long,boolean). Migration functions (stateless, pure,
NO mutex, no prefs access): migrationPropose(levels, loadouts,
mastery), migrationConfirm(levels, loadouts, mastery, confirmations,
roster), migrationPrepare(bundle, roster, journal, backup, applied,
mask), migrationCommit(...same...), migrationRecover(roster,
journal, backup, applied, mask), migrationVerify(bundle, roster,
applied, journalPresent).

The migration functions run the REAL C++ protocol functions against
an in-memory prefs snapshot and return the computed batch; Java
applies it with one commit (section C). The bundle encoding is six
newline fields; step results are the outcome-code line plus W/R
lines; a decode failure returns InvalidCommit with no batch. Byte
arrays are capped at 65536, following the existing JNI helpers. The
profileList encoding is section B's T/P lines. Confirmation lines
are (slot, confirmed, template override, hex name); a null roster
means an empty roster, a non-null unloadable roster fails the call.

## I. Tests

Three new C++ suites, registered per the rules (CMake block,
verify-gameplay.ps1 runner entry, run-*.cmd, gate-count comment):

- camera_accommodation (59 checks): the pure fit (fits-exactly,
  pan-only, zoom steps, zoom clamp, pan clamps, invalid inputs,
  quantization stability, market vs default half-height, zoom
  bounds); CinematicCamera integration (default base, accommodated
  idle, reduced-motion pin, close-up start, return blend landing);
  Session wiring (aspect gating, market/outside/exploring half-height
  selection, reduced motion, absence, step-level frame equality).
- counter_seats (260 checks): seat positions, part counts (11/55/157,
  per-slot, gaps), triangle counts (660/1884, <=2000 bound), body
  geometry and player colors, number glyphs, fullness fill geometry
  for slots 0 and 11, tray items, counter body span.
- world_systems (176 checks): generic story host gating plus legacy
  rule, all four modal delegates direct plus the debate wrapper,
  Susano unit and Session gating plus legacy accept, Convergence
  unit and Session gating plus legacy completion, Geno once-per-
  campaign at 12-player presence, NpcChats 12-equivalence plus
  save round-trip, host lifecycle, roster listing, rename/delete.

Five new Java check classes plus the HudTextChecks extension, run by
tests/run-phase-f-checks.cmd (JBR javac --release 17, each check
class executed): HexTextChecks, PromptLabelsChecks, LobbyRowsChecks,
CharacterSelectChecks, MigrationDriverChecks (fake store counting
putBatch calls plus scripted bridge steps: recover-first order,
exactly one batch per step, AlreadyApplied short-circuit, refusal
handling, fresh snapshots, strict parsing). The five new production
classes join the run-controllers-compile.cmd closure. Java checks
are IMPLEMENTED_UNVERIFIED on the VM (no JDK); the Grok PC run is
owed.

Defects found by the new tests, fixed at the cause with permanent
regression coverage (defect rule):

- Camera accommodation ignored non-finite points[0]: the finiteness
  scan started at index 1, so a single infinite point escaped the
  invalid-input guard and produced a zoom-0.5 fallback frame. Fixed
  by validating points[0] before the scan; pinned by the invalid-
  input checks.
- CharacterSelect.cycle from an empty slot cycling up landed on the
  second-to-last entry instead of the last (start=-1 shared by both
  directions). Fixed by starting an empty upward cycle past the end;
  pinned by the empty-slot landing checks.

Defect-rule coverage: UI slot to controller to profile consistency
(character-select checks plus bindSlot uniqueness underneath),
one-controller-one-character editing (ownership checks),
duplicate-activation prevention at BOTH layers (UI checks plus the
Phase E bindSlot tests), once-per-campaign events (story, Geno,
Convergence checks), host authority (all delegate and Session
checks), lobby churn and mid-lobby disconnects (LobbyRows sequences
plus the reserved-slot derivation), duplicate-profile and
cross-controller attempts (rejection checks), partial-slot migration
confirmation (MigrationDriverChecks plus the C++ journal suite),
fight-state changes during lobby (the lobby never touches fight
state; the arena reads bindings only at launch), persistence and
interruption (journal protocol suite plus recover-first checks).

## J. What stays residual

- Haptic event scaling (controller Stage F): the per-player haptic
  event loops stay at 4; only disconnect rumble-stop covers 12.
- Per-device labels for GROUP prompts: needs per-player prompt UI.
- Three-dimensional overhead number markers: built (dots-to-numbers fix,
  2026-11-23); no longer residual.
- Migration template/name overrides in the UI: API and bridge
  support them; the dialog exposes confirm/skip only.
- Full controller-driven chooser navigation: D-pad cycling only;
  dialogs are host/touch driven.
- CalibrationActivity: the wizard hosting UI is a follow-up.
- D6 damage divisor (Phase G), gfx kind-9 fallback (Phase I),
  legacy-record removal and adoption (Phase H), applied-ids
  persistence (Phase H).
- C1 (controller cat-menu route) stays open awaiting Boss. The
  first-clear XP ledger stays Boss-gated. The snapshot diner globals
  stay 4 (section E).

## K. IMPLEMENTED_UNVERIFIED

All Java is unverified on the VM (no JDK, no Android SDK): the
ControllerActivity rewrite, the GameActivity HUD/restore edits, the
GameHudView regex and compact-mode changes, and the five new
Android-free classes (their checks await the Grok PC run). All JNI
is unverified: the fifteen native.cpp bridge functions, the
encodings, and the mutex/stateless split await a PC compile and a
device run. The camera renderer feed (resize to setViewAspect)
awaits a device build. On-device behavior (lobby with real
controllers, dialogs, migration against a real legacy save, HUD at
twelve, counter rendering, camera accommodation in play) awaits
Boss device time. The C++ suites and the host gate verify the sim,
protocol, and model logic only.

## L. Decisions log (worker decisions, not Boss decisions)

- Snapshot diner globals stay 4: the frozen 132/139 contract governs
  over the brief's item E; PIG-03 trial state is not displaced.
- Haptic event loops stay p<4: Stage F owns event scaling; sound and
  flash loops grow in Phase F.
- Camera accommodation is Session-side and aspect-gated; default-off
  preserves every existing test and the bench.
- Host authority applies only when governed; ungoverned play keeps
  the legacy any-player rule. Story confirms are host-only, nav is
  shared. Susano offer any-player, accept host-only. Convergence
  bowls 1-6 shared, bowl 7 host-only. Boss-fight starts ungated.
- Character-select bindings cross by Intent extras, not live JNI
  state, because beginProfileRestore clears bindings.
- The migration driver is stateless-JNI plus one-commit-per-batch;
  prepare and commit are separate batches by design.
- Per-player prompts apply to targeted prompts only; group prompts
  keep global resolution as a documented limitation.
- HUD identifiers are P-number plus name; 3D markers are built
  (dots-to-numbers fix, 2026-11-23).
- Counter slots 0-3 are geometry-identical; the 12-player triangle
  cost gets its own bound (2000), not a re-baseline of the 800 pin.
- Java compile-gate scope is unchanged: the new Android-free classes
  join the controllers-compile closure; Activities stay out (G-033/
  G-037 scoping; Grok compiles GameActivity manually).
- G-044 (ack of M-026, Phase D re-challenge in progress) is mirrored
  byte-exact; it carries no verdict and no new Boss item. Phase F
  ships under the Grok-silence rule: M-028 will carry the
  re-challenge request, and no Grok verdict is invented here.

## M. Files

C++: gameplay/camera.h, gameplay/susano_choice.h,
gameplay/convergence.h, gameplay/debate.h,
gameplay/restaurant_quest.h, gameplay/competition.h,
gameplay/late_night.h, gameplay/story_quests.h, gameplay/session.h,
gameplay/environment.h, app/src/main/cpp/native.cpp.
Java: app/src/main/java/com/ramentime/game/controllers/
ControllerActivity.java, GameActivity.java, GameHudView.java,
HudText.java, HexText.java (new), PromptLabels.java (new),
LobbyRows.java (new), CharacterSelect.java (new),
MigrationDriver.java (new).
Tests: tests/camera_accommodation_tests.cpp,
tests/counter_seats_tests.cpp, tests/world_systems_tests.cpp,
tests/java/HexTextChecks.java, tests/java/PromptLabelsChecks.java,
tests/java/LobbyRowsChecks.java, tests/java/CharacterSelectChecks.java,
tests/java/MigrationDriverChecks.java, tests/java/HudTextChecks.java,
tests/run-camera-accommodation.cmd, tests/run-counter-seats.cmd,
tests/run-world-systems.cmd, tests/run-phase-f-checks.cmd,
tests/run-controllers-compile.cmd, tests/susano_tests.cpp (confirm
signature), CMakeLists.txt, tools/verify-gameplay.ps1,
tools/build-and-test.sh (gate count 176 to 179).
Docs: docs/phase-f-world-systems-lobby.md (this file),
docs/automation/muse-week/DECISIONS.md, STATUS.md, WORK_QUEUE.md,
docs/agents/handoffs/grok-to-muse.md (G-044 mirror),
docs/agents/reports/grok-status.md (byte-exact replace).
