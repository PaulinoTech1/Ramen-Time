# Stockfish 15 Plan: Chess Opponent for Ramen Time

Status: DESIGN ONLY. No engine code exists, no code was changed, no dependency
was added, no build file was touched. This doc is the design and integration
plan for complete-game milestone 16 (Stockfish 15). Base: main HEAD 10db7c0f.
Date: 2026-11-10. Worker b08.

## 1. Verified current state

Re-verified 2026-11-10 in the b08 copy. Do not assume; the greps below are
the evidence.

- `stockfish`: zero hits in `gameplay/`, `app/`, `tests/`, `tools/`, `config/`.
- `chess`: zero hits in the same trees.
- `uci`: only substring false positives (`introducing` in
  `gameplay/npc_memory.h:177`, `reducing` in test assertions about reducing
  a boss to 0 HP). No UCI protocol code.
- `engine` hits are all unrelated: the Technocopia engineer NPCs
  (`EmbeddedEngineer`, `CfdEngineer`), the "synergy engine" and "fortune
  engine" (generic system words), and the Perfect Pressure
  "cooking-engineering challenge". `app/src/main/cpp/` contains zero
  `engine` hits at all.
- Docs mentions, the only two files that name Stockfish:
  - `docs/progression-report.md:193`: expected final size ~5 MB (4-6 MB
    APK: ~2.6 MB music, ~1-3 MB native ARM64 library, ~0.2-0.4 MB DEX,
    no image/texture resources). "Stockfish 15 is not in the repo; if
    bundled with its NNUE network it would add ~20-100 MB and dominate."
  - `docs/progression-report.md:233`: "Stockfish 15 is not in the repo.
    It is in the complete-game feature list but has no code; if bundled
    it would dominate the APK size."
  - `docs/progression-report.md:253`: next priority 2 is "Stockfish 15
    integration (chess opponent) or an explicit deferral."
  - `docs/living_worcester.md:273`: "Stockfish 15 is still not
    implemented."
- No doc in the repo spells out what milestone 16 is supposed to contain.
  The complete-game directive (Milestones 0-20) is referenced in
  `docs/nightmare-playtest-checklist.md:99`, but the milestone list itself
  is not in the repo. The scope in section 2 below is therefore a proposal
  for Boss to approve, not a restatement of an existing spec.

## 2. Purpose: what Stockfish 15 would do for the player

Chess is the quiet game inside the loud game. Ramen Time is boss fights,
cooking, debates, and festivals; chess gives the player a slow, thoughtful
opponent with no timer pressure from the arena and no fail state that costs
a run. The fantasy is simple: sit down at a board in Worcester, play a
real game of chess against a character, and have the result matter a little
(a recorded win, a small bounded reward, a line of dialogue), without chess
becoming a second game that eats the first one.

Proposed scope, to be confirmed by Boss:

- One board, one opponent at a time, played through a blocking modal like
  the Perfect Pressure challenge (`gameplay/pressure_challenge.h`) and the
  Great Ramen Debate (`gameplay/debate.h`). Both are existing patterns:
  modal opens, input is captured by the modal, the rest of the game waits,
  the modal closes with a clean outcome. Chess reuses that shape.
- Full standard chess rules: castling, en passant, promotion, check,
  checkmate, stalemate, draw by repetition, insufficient material, and
  the fifty-move rule. Half rules are a bug farm and a trust problem; a
  chess opponent that mishandles en passant is worse than no chess at all.
- Three difficulty levels, not a raw Elo slider. Named levels fit the
  game (for example Casual, Sharp, and Grandmaster's Table, exact names
  Boss's call). The engine is handicapped at the lower levels, never
  allowed to play at full strength against a casual player.
- Bounded rewards, consistent with the rest of the game. The cooking
  design already forbids an infinite XP farm; chess follows the same rule.
  First win against each level pays a small one-time XP amount (exact
  numbers Boss's call, in the same range as other one-time milestones,
  e.g. 25 XP). Repeat wins pay nothing, or a trivial amount capped per
  in-game day. Losing costs nothing.
- Persistent record, one new save key in the existing `RT*` family
  (proposed `RTCHESS 1` record holding wins per level and games played),
  following the `RTLEVEL` / `RTLOADOUT` / `RTMASTERY` / `RTCUST` pattern
  in `gameplay/session.h`. A new key needs no save migration; it is read
  as absent (zero) on old saves.
- Natural host: the mathematician at the counter
  (`gameplay/story_quests.h:55`, quest 4, "Topology of Rain"). He already
  sits with a notebook full of curves and predicts rain every day; a chess
  board is the same character beat with a playable surface. Alternative
  host is a new NPC (a retired postal worker who plays at Green Hill Park,
  for example). Host choice is open question 1 below.

Explicitly out of scope: online play, multiplayer chess, Chess960,
tablebases, puzzles, analysis mode, engine-vs-engine spectating, and any
chess content that requires a network call. Offline-first is a hard
constraint, so anything that phones home is out by definition.

## 3. Hard constraints the integration must satisfy

These come from the repo and from Boss's standing rules. Any option that
breaks one of them is rejected unless Boss explicitly moves the constraint.

1. Offline-first. No network at runtime, no download on first launch.
2. Final size around 5 MB (4-6 MB APK). Current budget per
   `docs/progression-report.md:193`: ~2.6 MB music, ~1-3 MB native ARM64
   library, ~0.2-0.4 MB DEX. That leaves roughly 0-1 MB of headroom.
3. Pixel 10 Pro XL, sustained 30 FPS. The 30 FPS target is still
   unverified on device (`docs/performance.md:16`); chess must not make
   that harder.
4. Fixed 60 Hz simulation (`gameplay/simulation.h`, 60 Hz tick). The
   engine must never block a tick and must never run inside the tick.
5. C++20 / OpenGL ES 3 codebase, JNI bridge in `app/src/main/cpp/`,
   gameplay in `gameplay/`. New code follows the existing header-only
   gameplay style.
6. No paid services. Stockfish itself is free, so this is satisfiable,
   but any hosted engine API is out.
7. Private build, never sold, never on the Google Play Store. This matters
   for licensing (section 6) and it does not relax the size budget.

## 4. Facts about Stockfish 15 (grounded, not assumed)

- Stockfish 15.1 released 2022-12-04 (stockfishchess.org blog). It is a
  UCI chess engine, not a complete chess program: it needs a GUI, and in
  this game the GUI is the Ramen Time modal. It speaks the Universal Chess
  Interface protocol over stdin/stdout in its normal form.
- License: GPL-3.0-or-later (Wikipedia, Stockfish article; Stockfish
  project sources). See section 6 for what that means here.
- Stockfish 15 still has a classical hand-crafted evaluation alongside
  NNUE (hybrid evaluation). The classical evaluation was only removed in
  July 2023, after Stockfish 15, in favor of NNUE-only. That matters:
  a Stockfish 15 build without the NNUE network is still a real, strong
  engine, just a weaker one than with the network. This is the only reason
  a bundled Stockfish has any chance of fitting the size budget.
- The NNUE network is the size problem. The repo's own estimate is
  ~20-100 MB added with NNUE (`docs/progression-report.md:193`). An
  independent data point: the "Legacy Chess Engines" Android listing puts
  the Stockfish 15.1 NNUE download at ~45 MB. Either number alone is
  4-20x the entire APK budget. Any option that bundles the NNUE network
  is dead on arrival; see option A.
- Stockfish 15 strength is far above human level (estimated ~3500 Elo
  class at full strength). For a game opponent that strength is a
  liability, not an asset: a full-strength Stockfish beats every player
  every time. Any Stockfish integration must handicap it (UCI skill level
  / Elo limit, depth cap, or time cap) to be playable. Paying megabytes
  for strength you then deliberately disable is the central irony of
  option B, and it is the strongest argument for option C.
- Stockfish is multi-threaded and uses a transposition-table hash. Both
  are configurable (Threads, Hash in UCI). For this game both must be
  pinned down: 1 thread, small hash (8-16 MB of RAM, not APK size), no
  pondering (no thinking on the player's turn).

Confidence: license, release, UCI nature, and NNUE size are high
confidence (project sources plus repo's own estimate). The exact stripped
size of a no-NNUE ARM64 Stockfish 15 binary is NOT known and must be
measured in the prototype stage; do not quote a number for it until then.

## 5. Integration options

### Option A: Bundled Stockfish 15 with NNUE, via JNI

Ship the full engine, NNUE network included, as a native library called
through JNI (or as a bundled executable driven over UCI pipes).

- Pros: maximum playing strength; the real "Stockfish 15" name on the
  feature; full rules correctness from a battle-tested move generator.
- Cons: adds ~20-100 MB (repo estimate) or ~45 MB for the network alone
  (Play listing) to a ~5 MB APK. That is a 5-20x size blowout, not a
  rounding error. It also pulls in the largest CPU and thermal cost, the
  most JNI/process plumbing, and the full GPL surface.
- Verdict: REJECTED. It violates constraint 2 by an order of magnitude.
  It stays in this doc only so nobody re-proposes it without reading
  the size numbers first.

### Option B: Bundled Stockfish 15, classical evaluation only (no NNUE), via JNI

Build Stockfish 15 from source for ARM64 with the NNUE network omitted
(or with NNUE disabled at runtime), link it into the native library, and
drive it in-process through a small UCI shim or a direct C++ call layer.
Handicap it with skill level / Elo limit plus a depth and time cap.

- Pros: real Stockfish move generation and search, so full rules
  correctness without writing a chess engine; still recognizably
  "Stockfish 15"; classical-only play is still far stronger than any
  human opponent in the game, so difficulty levels are all handicaps.
- Cons: size is unverified and is the whole question (must be measured;
  if the stripped ARM64 binary is over ~1 MB it does not fit with margin).
  Adds a large third-party C++ codebase to the build, a JNI boundary, and
  GPLv3 obligations (section 6). Build complexity is real: Stockfish's
  build expects a desktop toolchain and NNUE paths; cross-compiling it
  for Android ARM64 without the network is a small project by itself.
  The engine must run on its own thread, never on the sim thread, with
  strict time caps, or it will eat the 30 FPS budget.
- Verdict: VIABLE ONLY IF MEASURED. Prototype first, adopt only if the
  measured binary fits with margin and Boss accepts the GPL terms.

### Option C: Small built-in house engine (recommended shipping default)

Write a small chess engine inside the existing codebase: bitboard or
mailbox move generator, alpha-beta search with quiescence, and a
hand-written positional evaluation (material plus piece-square tables).
No third-party code, no JNI changes, no new dependency. It lives in
`gameplay/` like every other system, behind the same narrow interface
option B would use, so the two are swappable.

- Pros: fits the budget trivially (tens of KB of source, a few hundred KB
  of binary at most, and that is a generous upper bound); zero license
  risk; zero build-system risk; strength is tunable by construction
  (depth 1-2 for Casual, depth 3-4 for Sharp, depth 5-6 plus quiescence
  for the top level), which is exactly what a game opponent needs; runs
  in bounded time slices that respect the 60 Hz sim; fully owned code in
  the game's style, host-testable with the existing ctest harness.
- Cons: writing a correct move generator is real work and the main risk
  is subtle rules bugs (castling rights after rook moves, en passant
  pins, promotion under check, repetition detection). It needs its own
  test suite (perft counts against known positions, mate-in-N puzzles,
  stalemate and repetition cases) before it ships. It is also weaker than
  Stockfish by a wide margin, which matters only if Boss wants a genuinely
  strong opponent for strong players; for the game's audience that is
  unlikely to be the binding constraint.
- Verdict: RECOMMENDED as the shipping default. It is the only option
  that satisfies every hard constraint without a measurement gamble.

### Option D: Explicit deferral (no chess)

Ship the complete game without a chess opponent and record the deferral
in `docs/progression-report.md`, replacing "integration or an explicit
deferral" with the decision and the reason.

- Pros: zero cost, zero risk, keeps the 5 MB budget and the schedule.
- Cons: milestone 16 stays unbuilt; the mathematician keeps his notebook
  and rain predictions but never gets a playable surface.
- Verdict: legitimate fallback. If Boss judges chess a low-value
  diversion from the visual re-haul and the remaining milestones, defer
  rather than building a weak version. A deferred milestone with a reason
  is better than a rushed one.

### Rejected without a full section

- Optional NNUE download at runtime: violates offline-first unless the
  player pre-sideloads it, and there is no store channel for a private
  build. Out.
- Hosted engine API (cloud Stockfish): violates offline-first and the
  no-paid-services rule. Out.
- Shipping a Stockfish executable and driving it over pipes: same size
  problem as option A, plus process-lifecycle complexity on Android and
  no benefit over in-process JNI. Out.

## 6. Recommended approach

Ship option C (house engine) behind a narrow engine interface, and
prototype option B (classical-only Stockfish) only far enough to measure
it. Concretely: define a small `ChessEngine` interface in `gameplay/`
(`newGame`, `setPosition` from FEN, `bestMove` with a time/depth cap,
`isGameOver` with the result) that knows nothing about Stockfish, JNI, or
threads. Implement it first with the house engine. Then, as a separate
measurement spike, build Stockfish 15 classical-only for ARM64, measure
the stripped binary size and the host CPU cost per move, and only swap
the implementation if the binary fits with margin (under ~1 MB including
any glue) and Boss accepts the GPL terms in section 7. The UI, the modal,
the save record, the rewards, and the dialogue never see which engine is
behind the interface, so the swap is a one-file change plus build wiring.

Reasoning: the player-facing need is a fun, beatable, characterful chess
opponent, not 3500 Elo. Stockfish at full strength is unplayable as a game
opponent and must be handicapped down to house-engine strength anyway, so
option B pays megabytes, build complexity, and GPL obligations to arrive
at the same play experience option C delivers in tens of KB with zero
license risk. Option C also respects every hard constraint without a
measurement gamble, and the interface keeps option B available later if
Boss wants the Stockfish name or a stronger top level. Option A is
rejected outright on size.

## 7. Licensing (Stockfish, option B only)

Stockfish 15 is GPL-3.0-or-later. For a private build that is never sold
and never distributed, the GPL's distribution obligations are not
triggered: private use and private modification are permitted without
disclosure. That is the current posture of the whole game (private, never
on the Play Store), so option B is licensable today. The guardrail is
durability: if the game were ever distributed in any form, a bundled
Stockfish would require the corresponding source of the combined work to
be offered under GPLv3, which would cover the game's own code linked with
it. That is the same class of guardrail the visual re-haul already records
for OSINT textures (usable in the private build, must be re-sourced if
distributed). If option B is ever adopted, record the Stockfish version,
source commit, and build flags in the repo, keep the Stockfish source
available alongside the game source, and add a note to the distribution
guardrail doc. Option C has no licensing issue at all: the house engine
is original code. This section is not legal advice; Boss's call if the
game's distribution posture ever changes.

## 8. Staged plan

### Stage 0: Design (this doc) DONE

Deliverable is this file. Exit when Boss approves the scope in section 2
and picks a host NPC, or picks option D (deferral) instead.

### Stage 1: Interface plus house engine, host only

- Define the `ChessEngine` interface and the board representation
  (FEN in, FEN out, move as from/to/promotion squares).
- Implement the house engine: move generator, alpha-beta with
  quiescence, material plus piece-square evaluation, draw detection
  (repetition, fifty-move, insufficient material).
- Test suite in the existing ctest harness: perft counts on standard
  positions, mate-in-1 and mate-in-2 puzzles, stalemate and repetition
  cases, castling and en passant cases. No host test is a substitute for
  perft; perft is the correctness proof for a move generator.
- Modal UI following the PressureChallenge / Debate pattern: blocking
  modal, anti-mash input, clean deferral (Not now), transient state
  with only the result persisted.
- Save record `RTCHESS 1` and bounded one-time rewards.
- Exit criteria: full host regression green, perft counts match known
  values, no sim-thread blocking (engine runs only while the modal is
  open, on its own thread or in bounded slices between ticks).

### Stage 2: Stockfish measurement spike (option B, prototype only)

- Cross-compile Stockfish 15 classical-only for ARM64 without the NNUE
  network. Record the exact source commit and build flags.
- Measure: stripped binary size, host CPU time per move at the capped
  settings (skill level, depth, time), and peak memory with Threads=1
  and Hash=16.
- Decision gate: adopt B only if size is under ~1 MB with margin and
  CPU per move fits the device budget; otherwise keep C and close the
  spike with the numbers recorded. No UI or save changes in this stage.

### Stage 3: Device test on the Pixel 10 Pro XL

- Build the APK, record the size delta against the ~5 MB budget.
- Play full games at each difficulty level; measure frame times and
  thermals during chess and confirm 30 FPS holds and the sim tick is
  never blocked.
- Confirm the modal, input, save record, and rewards behave on device.
  Host green is not device acceptance; this stage is the acceptance.

### Stage 4: Polish and narrative

- Host NPC dialogue (mathematician or Boss's pick), win/loss lines,
  first-win rewards, and a short entry in `docs/boss_catalog.md` style
  docs if Boss wants chess listed alongside other systems.
- Update `docs/progression-report.md` and `docs/living_worcester.md` to
  remove the "not implemented" lines.

## 9. Risks

- Binary size (option B). The only option-B risk that can kill it
  outright. Mitigation: measure in stage 2 before committing; option C
  is the fallback that always fits.
- CPU cost during fights. The engine must never think during a boss
  fight or while the player is moving through the world. Mitigation:
  the engine only runs while the chess modal is open; search is capped
  by time (a few hundred ms per move) and depth; 1 thread; no pondering.
  A runaway search on the sim thread would break the 60 Hz tick, so the
  interface must enforce the cap, not trust the caller.
- Rules bugs (option C). A wrong move generator ships a broken game.
  Mitigation: perft tests against known positions are mandatory, not
  optional, and the engine does not ship until they pass.
- Strength tuning. Too strong and nobody wins; too weak and the top
  level is a joke. Mitigation: three named levels with fixed depths and
  caps, playtested on device, not tuned by feel on the host.
- JNI and build complexity (option B). Stockfish's build is not an
  Android NDK build out of the box. Mitigation: the stage 2 spike is
  timeboxed; if the cross-compile fights back, close it and keep C.
- Licensing (option B). GPLv3 on a private build is fine today and a
  real obligation if distribution ever happens. Mitigation: section 7
  guardrail, recorded at adoption time.
- Scope creep. Chess invites Chess960, puzzles, analysis, online play.
  Mitigation: section 2 scope is closed; anything else is a new
  milestone, not part of 16.
- Input UX. A chess board on a fixed oblique view with controller-first
  input needs a cursor or square-selection scheme that does not fight
  the existing controls. Mitigation: design the modal input with the
  existing anti-mash and cursor patterns; device-test it in stage 3.

## 10. Open questions for Boss

1. Host NPC: the mathematician at the counter, or a new character? The
   mathematician is the natural fit and costs no new NPC.
2. Does the name "Stockfish 15" matter to you, or is a good house
   opponent enough? If the name matters, option B is worth the spike;
   if the experience matters, option C ships sooner.
3. Difficulty and rewards: three levels as proposed, and one-time XP per
   first win per level? What amounts, and should a win pay anything else
   (a title, a line of dialogue, a broth)?
4. Size budget: is the ~5 MB APK budget hard, or would you grow it for
   real Stockfish? If it is hard, option A is permanently out and option
   B lives or dies on the stage 2 measurement.
5. Is chess worth building now, or is explicit deferral (option D) the
   right call while the visual re-haul and remaining milestones come
   first?
6. GPL comfort: if option B is adopted, are you comfortable with the
   section 7 guardrail (private use is fine; distribution would require
   GPL compliance for the combined work)?
7. Should the chess record (`RTCHESS`) be per-save like other records,
   and should a loss have any consequence at all, or is losing free?

## 11. Sources

- Repo: `docs/progression-report.md:193,233,253`,
  `docs/living_worcester.md:273`,
  `docs/nightmare-playtest-checklist.md:99`,
  `docs/performance.md:16`, `gameplay/pressure_challenge.h`,
  `gameplay/debate.h`, `gameplay/story_quests.h:55`,
  `gameplay/session.h` (`RT*` save keys), `gameplay/simulation.h`.
- Stockfish 15.1 release, 2022-12-04: stockfishchess.org blog.
- Stockfish license GPL-3.0-or-later and UCI engine description:
  Wikipedia, "Stockfish (chess)"; Stockfish project sources.
- NNUE size data point (~45 MB for the Stockfish 15.1 network):
  "Legacy Chess Engines" Android listing. The repo's own 20-100 MB
  estimate is the operative number for the size decision.
- Classical evaluation removed July 2023 (post-15, NNUE-only from then):
  Wikipedia, "Stockfish (chess)", NNUE section.
