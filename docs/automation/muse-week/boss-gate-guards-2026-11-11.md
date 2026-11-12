# Boss gate guards (Boss directive, 2026-11-11)

Boss directive (~20:54 EST): "I like that let's make it a feature you need
to beat the boss to go to that area make a it thing where the boss needs
to be taken down to go there." A boss whose trigger overlaps a gate
guards that gate: the boss must be defeated before the party can travel
through it. This supersedes the M2 gate rule (a `!nearGate` guard means
the gate wins over the branch) for BOSS branches only. Landmark, plaque,
NPC, and examine branches keep their guards.

Status: implemented on main clone HEAD 3c08bb4f, NOT pushed. Zero
native.cpp / Java changes. No new bosses, no new gates, no trigger moves,
no radius changes, no placement-rule change, no save-format change, no
canon change beyond the directive itself.

## 1. The verified overlap set

Computed programmatically from the `k*` trigger constants and `kAreas`
(boss radius 2, gate radius 1, overlap iff centre distance <= 3.0: the
triggers are inclusive, so discs touching at exactly 3.0 overlap too;
no pair sits on the boundary). The
G11 ledger note listed five lenses; the full computation found ten
overlaps. No pair sits on the 3.0 boundary: closest in is 2.50, closest
out is 3.10. The derivation is re-run by test on every build
(world_tests guard block), so the table cannot drift from the triggers.

| # | Gate | Guarding boss (trigger) | Centre distance | Coverage |
|---|------|-------------------------|-----------------|----------|
| 1 | Common south (0,3.8) | Chalk Comb, geometry hall (0,3) | 0.80 | FULL: the hall disc covers the whole gate disc |
| 2 | Canal east (6.5,0) | Kettle Warden, pressure house (5,-2) | 2.50 | Lens |
| 3 | Portland west (-6.5,0) | Census Hen, ledger office (-5,2) | 2.50 | Lens |
| 4 | Common east (6.5,0) | Glassbeak, glass garden (5,2) | 2.50 | Lens |
| 5 | Portland west (-6.5,0) | Lantern Fowl, lantern house (-5,-2) | 2.50 | Lens; second guard on the same gate |
| 6 | Portland east (6.5,0) | Rail Conductor, platform (5,2) | 2.50 | Lens |
| 7 | Kelley west (-6.5,0) | Chashu Emperor, pork house (-5,-2) | 2.50 | Lens |
| 8 | Canal west (-6.5,0) | Tonkotsu Titan, broth lab (-5,-2) | 2.50 | Lens |
| 9 | Common west (-6.5,0) | Truffle Tyrant, truffle house (-5,2) | 2.50 | Lens |
| 10 | Market west (-6.5,0) | Golden Chicken rematch (-5,-2) | 2.50 | Lens; EXCLUDED (see section 2) |

Near-misses, deliberately NOT guards: Archivist Chick, 3.10 from the
Kelley north gate; Broth Broker, 3.35 from the Market east gate. The
Convergence circle (5,-2) on the Common overlaps the east gate at 2.50
but is not a boss and guards nothing. All other boss/gate pairs are
farther apart.

## 2. Design decisions

**The guard table is the single source of truth.** `kGateGuards` in
gameplay/world_map.h: 9 entries (area, gate side, BossId), in BossId
order, next to `bossSpotPosition`. `livingGateGuard(area, side,
progress)` returns the first living guard for a gate, or `BossId::Count`.

**The Golden Chicken rematch is EXCLUDED from the table**, with the
reasoning pinned by test (the overlap exists, the entry is absent):
- The rematch opens only after all 14 seals
  (`goldenRematchAvailable = allSealsCollected`), so guarding would seal
  the direct Market-to-Portland link for the whole campaign behind a
  boss the party cannot challenge yet.
- The prompt would name a victory the opening fight already earned
  (`recordOpeningVictory` records victoryCount, never `defeated`;
  `GoldenChicken.defeated` is set only by rematch victory).
- When the rematch IS available, its branch routes before travel in the
  lens, which already covers the overlap. The gate stays open outside
  the lens, as before.

**Pig bosses ARE guards** (Titan, Chashu, Truffle): they are bosses
whose triggers overlap gates, per the mechanical rule. Consequences
(see section 6): the Truffle Tyrant becomes required for Norwich access.

**Portland west has two guards.** Blocked while EITHER lives; the prompt
names the first living guard in table order (Census Hen, BossId 1,
before Lantern Fowl, BossId 13). After the Census Hen falls the prompt
names the Lantern Fowl; after both fall the gate opens.

**Enforcement is airtight in the travel path.** DistrictWorld gains two
transient members: `gateBlockMask` (4 bits, gateSideIndex order
west/east/south/north) and `gateGuardName[4]` (stable `const char*` via
the new `bossShortNameCStr` in boss_registry.h, agreeing with
`bossShortName` for all 19 bosses + Count). `Session::refreshGateGuards`
rebuilds both from the table + bossProgress. `travel()` checks the mask,
so the block covers the whole gate trigger including the part outside
the boss trigger. `gatePrompt()` renders "Defeat the \<guard\> to travel
to \<Area\>." when a guard name is set, else the exact pre-guard prompt,
so the prepended prompt and the trailing status line (both via
gateLine) agree automatically. Refresh points: top of `Session::step`
(before any early return, same pattern as the G9/G10 hint observations),
`restoreBossProgress`, `restoreWorldState`. Staleness is bounded to one
tick after a victory (the victory screen intervenes); the travel block
is never stale because the refresh precedes travel within step().

**Save format untouched.** saveWorld/loadWorld serialize named fields
only; the guard state leaves no trace in the record (pinned by test: a
save taken with a block set is byte-identical to one taken without).
loadWorld constructs a fresh world (mask 0), then the restore refresh
recomputes from RTBOSS + RTWORLD. Defeat state already persists in
RTBOSS; no record changes.

**Prompt rule.** At a guarded gate with a living guard the gate prompt
reads "Defeat the \<Boss\> to travel to \<Area\>."; the boss prompt stays
first in the overlap. After defeat the normal "Press Confirm to travel
to \<Area\>." returns. A Confirm press at a guarded gate outside the
boss trigger is a no-op; the prompt text is the feedback. Fire travels
gates too, so fire is blocked the same way (pinned by test).

**No native.cpp / Java changes.** The prompt goes through the guide
(JNI worldText fallback), so no drawing or input change was needed. A
visual distinction for guarded gates in native.cpp is a follow-up, not
built in this pass (see section 8).

## 3. The !nearGate audit: every guard found, what happened to each

REMOVED (boss branches, superseded by the guard rule):
- `bossSpotAt`: the Rail Conductor guard (was session.h:376). The
  platform now reports the Conductor in the overlap lens, as every other
  boss spot does. Comment rewritten.
- Routing loop: the Rail Conductor branch guard (was session.h:1837).
  The branch now fires in the lens; travel through the gate is blocked
  by the mask until the Conductor falls. M1 comment rewritten.

KEPT (landmark / plaque / NPC / examine branches; out of scope, the M2
gate rule still applies: a player standing at a gate travels, the gate
is not a chat or examine spot):
- Union Station (Portland), Green Hill Park (Market), WorcesterCommon
  examine (Common), Mechanics Hall (Common), Bancroft Tower (Common),
  Totality wall (Southbridge), Blackstone Canal (Canal), Antiquarian
  Society (Norwich), Southbridge NPC talk, roster NPC talk (the Silas
  1.5-from-the-gate stranding fix is preserved).

NOT GUARDS (kept, not branch guards): `gatePromptLines` uses nearGate
to find players at gates; world.h defines nearGate and gateLine uses it.

NO GUARD, LEFT ALONE: Miss Ramen / Betty's branches have no `!nearGate`
guard (Grok L1, under RT-007 review). Out of scope for this feature;
their triggers do not overlap gates, and the review owns the decision.

Comment corrections (world.h): the M3 comment claiming "no gate
conflict" for the geometry hall was wrong about the south gate (it named
only the east gate, 7.16 away); it now describes the guard feature.
kRailPlatformX, nearLanternHouse, and kGoldenRematchX comments corrected
/ clarified the same way. The remaining "no gate conflict exists" claims
(Brine 11.5, Mechanics Hall 4.92, Green Hill 4.5, Antiquarian 6.5) are
true and were kept. docs/boss_catalog.md: the Rail Conductor M1 line
corrected (M2 gate rule -> guards the east gate). The M2 gate-rule
mentions in docs/historical_worcester.md describe landmarks and stay
valid.

## 4. Defect-discovery analysis (Boss's standing rule)

**Invariants.** (1) A guarded gate is blocked exactly while its guard
is undefeated. (2) The gate prompt names the guard + destination while
blocked, and the normal prompt after defeat. (3) The guard table matches
the triggers exactly (recomputed by test). (4) No unguarded gate changes
behavior. (5) A press in the overlap lens challenges the boss, never
travels. (6) The guard state is transient: never serialized, rebuilt on
every refresh.

**All code paths that modify the same state.** `travel()` is the one
choke point (the mask check); its callers are `DistrictWorld::step`
 (the travel edge) and direct test calls. The mask is written only by
 `refreshGateGuards` (step top, both restores) and cleared only there.
 `bossProgress.bosses[].defeated` is written by victory recording and
 by RTBOSS load; both flow through the refresh. The routing loop's
 boss branches are unchanged except the two Rail guards removed. No
 other code writes `gateBlockMask` / `gateGuardName`.

**Cross-system interactions examined.**
- G6 gate prompt: the guard text flows through gatePrompt, one
  derivation for the prepended prompt and the status line.
- G11 boss prompt + discs: the boss prompt stays first in the overlap;
  discs are unchanged (no discovery gate, as before).
- G3 objective: the objective line stays first in the guide; the guard
  prompt surfaces below it on arrival (pinned by test). No code change.
- Map: `mapRoute` BFS ignores guards and may route through a guarded
  gate. Documented limitation, not changed: the guard is always
  challengeable from the gate's area, so the route never strands the
  player, and the guard prompt is the feedback at the gate.
- G5 banner: fires on travel after defeat (area change across
  world.step); a blocked press fires no banner (pinned by test).
- Seamless adjacent-area drawing: the guard logic lives in travel() +
  Session, which the seamless tree shares; a later merge must preserve
  the new members and refresh calls (noted for the merge).
- Save/load: covered in section 2; restore refresh rebuilds the block
  before any step (pinned by test: the mask is set immediately after
  the restores, with no step in between).
- Multiplayer: guard state is party-wide via RTBOSS (session-level
  bossProgress); 4-player presence does not change it. A disconnect
  mid-block changes nothing (pinned by test).
- Invalid input: mashing the press 10x cannot force a crossing; the
  block survives (pinned by test). Fire is blocked the same as Confirm.

**Adversarial tests.** The guard blocks (section 7) drive: every
guarded gate from the gate centre, from a lens point, and from a point
inside the gate trigger but outside the boss trigger; the two-guard
gate in both orders; save/reload in both states; 4-player + disconnect;
all unguarded gates with zero defeats; the full 18-leg campaign walk;
fire; mashing; objective coexistence; the map-route limitation.

**Persistence / interruption / multiplayer / invalid input.** Covered
above. Interruption: a victory mid-sequence leaves the mask stale for
at most one tick (victory screen intervenes); the refresh at the top of
the next step corrects it before any travel can happen. A Continue
mid-block restores the block from RTBOSS.

**Independent challenge (step 6): OWED, not done in this pass.** Grok's
RT-007 review (verify H1/H2/H3/H4/M3/L1 + Miss Ramen wiring) predates
this feature. The parent should fold the guard feature into Grok's
review scope (RT-007 extension or a new RT) before this is treated as
fully verified under the rule. This note does not claim step 6 is
satisfied.

**Defects found during implementation.** No product defect was found in
the guard implementation itself. The failures hit while writing the
tests were test-authoring errors, each fixed in the test, not the
product: (a) a backwards assertion (required the guard text to REMAIN
after defeat); (b) two save records that were invalid because
exploreIn teleports without marking the area visited (validWorld
requires the current area visited); (c) a post-restore press swallowed
by requireRelease + the load cooldown (release tick + cooldown clear
needed, per the standing input conventions); (d) an assertion that the
whole Canal mask clears when only the Kettle falls (the Titan's bit
correctly stays set; the assertion now pins the per-gate state).
One PRE-EXISTING interaction surfaced: returning to the Market can
leave a story branch pending that consumes the frame until answered
(the world_tests comment documents it). The campaign walk answers it
with bounded presses; this is not a guard defect and no product code
was changed for it. The guard blocks ARE the permanent regression tests
for this feature (step 9).

## 5. Progression safety: NO hard deadlock (verified)

Every guard's trigger sits in the area being left, so every guard is
challengeable the moment its gate is reached. A fixpoint reachability
proof over the area graph (world_tests) reaches all 8 outdoor areas
from the Market. The 18-leg campaign walk (session_integration) travels
every gate, defeating each guard on arrival, and visits every outdoor
area. Specific checks:
- Opening route: unaffected (the opening plays in the Market; the first
  exploration step is the Market east gate, unguarded).
- First seal path: open with zero defeats (Market east to Canal), but
  one-way until a boss falls: both Canal gates are guarded, so the
  first east walk strands the party in Canal without the C9-1 retreat
  (Collect returns the party to the Market; see section 10). The
  "safe walk" reading of this bullet was corrected 2026-11-12.
- Miss Ramen: reachable with zero defeats (Market west, unguarded by
  the Golden exclusion, to Portland; Portland south, unguarded, to
  Southbridge Street).
- Full campaign: completable via loops (Market, Canal, Kelley,
  Southbridge, Portland, Common, Norwich, Lake; all 14 seals, Golden
  rematch, Convergence, Susano).
- Save/reload: defeated guards stay defeated, living guards still block
  after Continue (pinned by test).
- 4-player: party-wide block and travel (pinned by test).
- G5 banner: fires on travel after defeat (pinned by test).

Routing consequences that are real but not deadlocks (report to Boss):
- The Truffle Tyrant becomes REQUIRED for Norwich access: the Common
  west gate is the only entrance to Norwich Street, and the Lattice
  Bantam seal sits behind it. An optional pig is now de facto required
  for campaign completion. This follows mechanically from the
  directive; whether it is intended is Boss's call.
- Return-home routing: Collect (Square) returns the party to the
  Market from any outdoor area (C9-1 retreat, section 10), so no
  return route requires a defeat. The Titan still guards the direct
  Canal-to-Market gate return and the Chashu still guards
  Kelley-to-Canal, but the retreat is always available.
- The map route may lead the player to a guarded gate; the guard prompt
  surfaces the requirement on arrival (section 4).

## 6. Files changed

- gameplay/boss_registry.h: `bossShortNameCStr` (stable short-name
  pointer for the transient guard names).
- gameplay/world_map.h: `GateGuard`, `kGateGuards` (9 entries),
  `livingGateGuard`, with the full rationale comment.
- gameplay/world.h: `gateBlockMask` + `gateGuardName[4]`,
  `gateSideIndex`, guard-aware `gatePrompt`, mask check in `travel`,
  comment corrections.
- gameplay/session.h: `refreshGateGuards` + calls (step top,
  restoreBossProgress, restoreWorldState); the two Rail `!nearGate`
  guards removed; M1/M3/M11 branch comments rewritten.
- gameplay (docs): docs/boss_catalog.md Rail line corrected.
- tests/world_tests.cpp: guard block (overlap recomputation, table
  match, Golden exclusion, near-misses, livingGateGuard behavior,
  short-name agreement, gateSideIndex, travel/prompt unit test,
  save/load transient proof, fixpoint reachability proof); the Canal
  west return leg defeats the Titan first (the return is now guarded).
- tests/session_integration_tests.cpp: `defeat()` helper; four landmark
  gate tests defeat the guard in setup (Common west/Truffle x2, Portland
  east/Rail, Canal west/Titan); G5 return-crossing defeats Rail; G11
  Rail lens + Chalk south-gate tests updated; the main guard block
  (section 7).
- tests/winter_tests.cpp: the 20,000-tick soak defeats the Tonkotsu
  Titan in setup (see section 9).

## 7. Test inventory (new / updated)

world_tests guard block: exact table match recomputed from triggers;
10 overlaps / 9 entries; 2 Portland-west guards; near-miss absences;
livingGateGuard fresh / one-fallen / both-fallen / unguarded /
Market-west; bossShortNameCStr agreement (19 bosses + Count);
gateSideIndex mapping; travel() block + prompt with directly-set
transient state; save/load transient proof; fixpoint reachability
(all 8 outdoor areas; Miss Ramen + first-seal zero-defeat assertions).

session_integration guard block: per-gate loop over 7 gates (gate
centre blocked, outside-point blocked, lens challenges the boss, prompt
both states, travel + banner after defeat); Portland west two-guard
block (prompt order, both-fall opening, both lenses); save/reload
(living blocks, beaten travels, per-gate mask state after restore);
4-player + disconnect; unguarded-gates loop (10 gates, zero defeats);
18-leg campaign walk; fire blocked; 10x mash; objective + guard prompt
coexistence; map-route limitation documented by test.

## 8. Follow-ups (not built in this pass)

- Guarded-gate visual distinction in native.cpp (e.g. a red tint or
  marker on a guarded gate disc). Noted, not built; needs Android build
  + device check if done.
- Map route guard-awareness (mapRoute could avoid guarded gates or
  annotate them). Documented limitation; no change in this pass.
- Grok independent challenge (step 6, section 4): fold into RT-007 or a
  new RT.
- Boss decisions: the Truffle/Norwich requirement (section 5); the
  Golden exclusion (section 2). Both follow mechanically from the
  directive + the exclusion reasoning; both are Boss's call to confirm.

## 9. Verification

Full regression, `bash tools/build-and-test.sh` steps at -j 2 (the
script hardcodes nproc=4; the VM had ~540 MB free, so the script's exact
commands were run manually at -j 2), log at
~/workspace/ramen-regression-2026-11-11-gate-guards.log (817 lines, 0
Terminated lines).

First run: 169/170. The single failure was the `winter` suite: its
20,000-tick soak oscillates Market/Canal through the Canal west gate,
which the Titan now guards, so with no defeats the party stuck in Canal
after the first arrival and winter visits stalled at 1 (assertion
needs >5). This is the intended feature behavior, not a product defect:
the soak measures record identity across profiling and winter visits,
not gate blocks. Fix: the soak defeats the Titan in setup (both the
profiled and unprofiled copies inherit it). Confirmation run after the
fix: **170/170, ctest exit 0, HOST_BENCH_CHECKSUM=3422** (unchanged, as
expected: profile_bench traverses a standalone world with mask 0).

Suite counts that moved: world_tests 4,005,629 checks PASS;
session_integration 476 checks PASS (was 262 before the G8-G11 phases
and the guard block); winter 21,258 checks PASS.

Android / device verification needed: NONE. Zero native.cpp / Java
changes; the feature is C++ gameplay + guide text, fully host-testable,
and the prompt flows through the existing guide path.

## 10. C9-1 amendment: the safe return (Boss decision 2026-11-12)

Grok's RT-009 challenge (G-011) showed the progression-safety claim
was incomplete: Canal and Worcester Common are no-retreat pockets
whose every street gate is guarded, and openCounter() is Market-only,
so a party that walks in with zero defeats cannot reach the
restaurant, healing, or the counter until it wins a boss fight. A
regional wipe does not free them (regional.reset() leaves the world
where it was). Boss chose to add a safe return rather than accept
the pocket (~10:02 EST 2026-11-12).

Mechanism: Collect (Square) while exploring outside the Market calls
Session::retreatToMarket, which moves the party to the Market spawn
in exploration via DistrictWorld::retreatToMarket. No guard, trigger,
or gate changed; no counter visit (no tasting, no Solo Bowl day); no
seals, XP, or quest state; no save-format change. Availability
mirrors beginExploration's modal list plus area/interior checks, and
a Collect release guard stops a held Collect from opening the
counter on arrival. The input path is the existing collectMask
(controller Square + touch PICK UP EGGS button), already one-shot at
the JNI boundary: zero Java/native changes, fully host-verified.
Defect-discovery analysis for the retreat lives in the session
integration tests (Canal/Common pockets, every outdoor area,
predicate battery, held Collect, multiplayer + disconnect,
save/reload, repeated retreats) and the world tests (retreat unit
block). Step 6 (Grok re-challenge) is owed after the push.
