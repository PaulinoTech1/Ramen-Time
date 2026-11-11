# G2 touch interact — defect-discovery note

Date: 2026-11-11 (Day 3, task 10, Phase 3)
Audit: `docs/automation/muse-week/navigation-audit-2026-11-11.md` (G2, CRITICAL)
Fix: GameActivity.java touch INTERACT + in-world button visibility; host tests in
`tests/counter_input_tests.cpp` (23 to 32 checks) and `tests/cooperative_tests.cpp`.
Main HEAD at work: dcd6f344 (G1+G7). No push made by this task.

## The defect (verified by code inspection before the fix)

1. The touch INTERACT button set only `pending[4]` (fire). The touch
   right-half tap also sets only `pending[4]`. `pending[9]` (interact) was
   set only from controller Confirm via `interacting[]`
   (`GameActivity.java:612,753`). Session interact routing
   (`session.h:1563`) requires `in[i].interact`, so touch players could not
   challenge bosses, read plaques, examine landmarks, enter Miss Ramen /
   Betty's, talk to locals, or trigger proximity fights.
2. In-world (`GameActivity.java:596`), only D-pad / INTERACT / NPC CHAT
   stayed visible. PICK UP EGGS (Collect) and RAMEN COUNTER were hidden and
   the pause menu has no counter entry, so a touch-only player who entered
   exploration could not return to the counter: no ordering, cooking, Mabel,
   rest, or soy shop. Counter return needs `in[i].collect`
   (`session.h:2032`, Market area) or the RAMEN COUNTER button
   (`openCounterRequested`, `GameActivity.java:969`).
3. Found while fixing (2): the DODGE / BACK button was also hidden
   in-world, so touch players could not mount/dismount the scooter
   (`world.h:688`, dodge edge toggles the scooter in exploration). Added to
   the whitelist in the same pass; audit G9 (scooter undiscoverability)
   still owns the hint text.

## Defect-discovery analysis (standing rule)

### Invariants affected
- `interact` and `fire` are distinct inputs with distinct meanings.
  Controller mapping is the reference: Confirm (Cross) = interact (held),
  Throw = fire (one-shot), Collect (Square) = collect (one-shot mask),
  Dodge (Circle) = dodge (one-shot). Touch must preserve that separation.
- Edge semantics: `world.confirmHeld` converts held interact/fire into one
  edge per press (`world.h:685`, `session.h:1563`). `requireRelease()`
  (confirmHeld all true) after any handled interaction means a held press
  can never double-fire; a fresh edge needs release first.
- `interact` WITHOUT `fire` is a meaningful state, not just "interact
  held": revive/cure (`arena.h:308`) and the Domain-edge guard
  (`reviveTargetInRange`, `session.h:148`) both require
  `in.interact && !in.fire`. One press must never do both (the comment at
  `session.h:130-137` says so explicitly).

### All code paths that modify the same state
- `pending[9]` writers: `publish()` from `interacting[]` only.
  `interacting[]` writers: controller Confirm key down/up only (before
  this fix). No touch writer existed.
- `pending[4]` writers: touch INTERACT (before this fix), touch right-half
  tap, controller Throw key, QTE prompt. Cleared at frame submission
  (`GameActivity.java:978`) and per tick in native (`native.cpp:765`).
- `collectPending` writers: PICK UP EGGS button, controller Collect key.
  Cleared at frame submission. `collect` rides `collectMask`, not
  `pending[]`.
- Consumers of `interact`: exploration routing (`session.h:1563`),
  post-fight retry (`session.h:2081`, interact-only), antidote
  (`session.h:2103`, guard+interact), revive/cure (`arena.h:308`),
  Domain guard (`session.h:148`), and every modal's confirm
  (`interact || fire`: cooking, builder, cats, customer, debate, festival,
  fortune, geno scene, late night, Miss Ramen interior, narrative,
  opening, pressure challenge, progression shop, restaurant, restaurant
  quest, story quests).
- Consumers of `fire` alone: egg throw (`arena.h:166`), gate travel
  (with interact, `world.h:685`).

### Cross-system interactions examined
- Exploration routing runs BEFORE `world.step` in the same tick and
  returns early when it handles a press, so one press cannot both
  challenge a boss and travel a gate. A press at a gate with no trigger
  nearby falls through to travel (interact OR fire).
- The post-fight retry is interact-only (`session.h:2081`). A tap that
  also set interact would let a mash-attack tap instantly retry a fight
  the moment the victory screen appears. Controller mashers cannot do
  this (Throw and Confirm are separate buttons). The tap therefore stays
  fire-only.
- `progress.observe()` calls `requireRelease()` when a fight result is
  decided, so a held Confirm cannot carry an edge through the victory
  moment; only a NEW press retries. The INTERACT button's down/up
  semantics preserve this exactly.
- `openCounter()` (C++, `session.h:1210`) refuses when exploring outside
  the Market area, so showing RAMEN COUNTER in-world everywhere is safe:
  in the Market it returns via `world.returnMarket()`; elsewhere it is
  refused. Note: `counterRefused` is set (`GameActivity.java:969`) but
  never displayed in the HUD; silent refusal outside the Market is a
  G5-adjacent feedback gap, not fixed here.
- `mapToggle` (native) refuses when the map is not open and bit 4 is not
  known, so the new touch MAP button is safe before the map unlocks. It
  shares discovery bit 1<<4 with NPC CHAT.

### Decision: INTERACT sets interact ONLY, tap stays fire-only
The brief said "in addition to fire". Verification against the code
rejects that literal reading:
- INTERACT setting fire+interact would suppress every revive/cure
  attempt (both guards require `!in.fire`) and would make the touch
  INTERACT button throw eggs in a fight (fire = throw) while also
  holding interact. Controller Confirm never sets fire. The fix maps
  INTERACT to `interacting[0]` (held, down/up) and nothing else.
- The right-half tap setting interact as well would break the
  attack/retry separation (post-fight retry is interact-only). The tap
  stays fire-only: it remains the touch attack, the universal modal
  confirm (fire is accepted in every modal), and the gate-travel input.
- Touch attack discoverability (the tap is the only egg throw; no HUD
  line says so in combat) is a known UX follow-up, not fixed here.

### Adversarial sequences tested (host)
- Fire-only at the Kettle Warden pressure house: no fight, no travel.
  Interact at the same spot: fight starts, boss discovered.
  (Proves the routing needs exactly what touch now sends.)
- Interact at the Market west gate: travels to Portland Street.
  (East gate NOT used: Silas stands at (5,0) and the Broker floor at
  (5,3), so an east-gate interact would talk/fight instead of travel.
  The west gate is clean: nearest NPC Abernathy (-4,2) is d=10.25 away,
  eggs are at (0,2)/(3,2).)
- Collect in the Market while exploring: counter opens, exploring ends.
  Collect in the Canal while exploring: counter stays closed, still
  exploring.
- Revive: interact-only for 90 ticks revives (existing test);
  interact+fire for 90 ticks leaves reviveTicks 0 and no target
  (new test). This pins why INTERACT must not also set fire.
- Not host-testable (Java, flagged NEEDS ANDROID BUILD + DEVICE CHECK):
  the button/tap wiring itself, the in-world visibility whitelist, the
  MAP button. No host test can drive `GameActivity.java`.

### Assumption (flagged, Boss has not decided)
Touch-only play is treated as a supported mode for this fix, since the
game ships touch buttons. Boss has NOT yet decided whether touch-only
play is a supported mode (question batched to him with the RT-004b
findings). If he decides it is not, the INTERACT routing change is
still correct (it aligns touch with the controller Confirm mapping)
and only the button-visibility work would be reconsidered.

## Files changed
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`
  (NEEDS ANDROID BUILD + DEVICE CHECK):
  - INTERACT button: `OnClickListener` setting `pending[4]=1` replaced
    with `OnTouchListener` driving `interacting[0]` on down/up (held,
    like controller Confirm). Returns false early when a controller
    owns player 0, paused, or unfocused. `performClick()` on up.
  - New WORLD MAP button (after NPC CHAT): `mapToggle(0)`, clear
    destination, `hudDirty`. Discovery tag 1<<4 (same bit as NPC CHAT).
  - In-world whitelist (`showHud`): added `ramen counter`,
    `pick up eggs`, `world map`, `dodge / back`.
  - Right-half tap: UNCHANGED (fire-only), per the analysis above.
- `tests/counter_input_tests.cpp`: 23 to 32 checks (exploreIn helper +
  pressure-house fire/interact, west-gate interact travel, collect
  counter return in Market vs Canal).
- `tests/cooperative_tests.cpp`: fire+interact never starts a revive
  (90 ticks, reviveTicks 0, no target).

## Open follow-ups (not this task)
- `counterRefused` is never displayed: tapping RAMEN COUNTER outside
  the Market silently does nothing. G5 feedback scope.
- Touch attack discoverability: no HUD line in combat says the
  right-half tap throws eggs.
- G2 in the Day 2 restaurant audit (touch dodge ignored by cat menu,
  story modal, festival) is a separate input issue, untouched here.
- June talk interaction, Miss Ramen 3D interior: separate tasks.
