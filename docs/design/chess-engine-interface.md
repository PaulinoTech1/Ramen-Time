# Chess Engine Interface Design

Status: DESIGN PROPOSAL. Not approved, not implemented. No engine code
exists, no header was added under `gameplay/`, no build file was touched.
Base: main HEAD 10db7c0f. Date: 2026-11-10. Worker d05.

This doc builds on b08's `docs/design/stockfish15-plan.md` and designs the
one piece b08 left open: the narrow `ChessEngine` interface and the house
engine behind it. b08 recommended option C (small built-in house engine)
as the shipping default, with a bundled classical-only Stockfish 15
prototype (option B) measured only as a spike. This doc takes that
recommendation as its starting point and designs the interface so the
swap b08 describes stays a one-file change plus build wiring.

Scope of this doc: interface types and methods, error handling, house
engine internals at design level, difficulty levels, the save record,
the modal UI shape, CPU budget reasoning, the Stockfish swap, test
strategy, and open questions. No code is proposed as final; the C++
sketches below are interface shape, not code to paste in.

## 1. Design goals

1. The UI, the modal, the save record, the rewards, and the dialogue
   never see which engine is behind the interface. Swapping the house
   engine for Stockfish changes one implementation file and the build
   wiring, nothing else.
2. The engine never blocks the 60 Hz simulation tick
   (`gameplay/simulation.h`, `dt = 1/60 s`). All thinking is either
   synchronous and bounded to a small slice, or asynchronous on a
   worker thread with the result polled.
3. Deterministic given the same position and the same level. No
   wall-clock randomness in move choice, no unseeded RNG in search.
   The codebase is deterministic elsewhere (fixed tick, fixed seeds
   where randomness exists); chess must not be the exception, or
   host tests cannot assert exact moves.
4. No allocation in the hot path where the codebase avoids it. The
   search works on fixed-size stack buffers and a fixed-size
   transposition table allocated once at construction.
5. Full standard rules, or no chess at all. Castling, en passant,
   promotion, check, checkmate, stalemate, draw by repetition,
   insufficient material, and the fifty-move rule. b08's argument
   stands: a chess opponent that mishandles en passant is worse
   than no chess at all.
6. The engine is a game opponent, not a strength showcase. Every
   difficulty level is a handicap by construction. A level that
   plays at full strength is a design bug.

## 2. Where it lives (proposed)

- `gameplay/chess_engine.h`: the interface only. Types, enums, the
  abstract `ChessEngine` class, the `ChessLimits` and `ChessResult`
  structs, and the move type. No implementation, no third-party
  includes, no JNI, no threads in the header.
- `gameplay/chess_house.h` (later, at implementation time): the
  house engine. Implements `ChessEngine` with a bitboard or mailbox
  board, alpha-beta search, and hand-written evaluation. One file,
  header-only, following the existing `gameplay/` header-only style
  (`pressure_challenge.h`, `debate.h`, `customer.h`).
- `gameplay/chess_stockfish.h` (only if the b08 stage 2 spike adopts
  option B): the Stockfish adapter. Implements the same interface
  over a Stockfish build. One file plus build wiring.
- `gameplay/chess_game.h` (later): the modal and game state. Owns
  a `ChessEngine` (by value through the house type, or by pointer
  to the interface), the board the player sees, the cursor, the
  move list, and the outcome. Follows the `PressureChallenge` /
  `Debate` / `Customer` modal pattern.
- `gameplay/chess_record.h` (later, or folded into `chess_game.h`):
  the `RTCHESS 1` save/load pair, following the `saveCustomer` /
  `loadCustomer` pattern in `gameplay/customer.h`.
- No new JNI surface is needed for the engine itself. The modal
  opens from the counter like the other modals, its text rides the
  existing counter text channel, and the save record gets the
  standard `saveChess` / `restoreChess` JNI pair only if the
  Android save path requires a separate record (see section 8).

## 3. The interface

### 3.1 Core types

All types are plain, copyable, fixed-size values. No pointers, no
`std::string` in the hot path, no heap allocation after construction.

```cpp
enum class ChessColor : std::uint8_t { White = 0, Black = 1 };

// A square: 0 = a1, 7 = h1, 56 = a8, 63 = h8. Rank = sq / 8, file = sq % 8.
// Square 0..63 only; 64 is the "no square" sentinel (no en passant square).
using ChessSquare = std::uint8_t;

enum class ChessPiece : std::uint8_t { None = 0, Pawn, Knight, Bishop, Rook, Queen, King };

// Promotion piece: None means the move is not a promotion.
struct ChessMove {
  ChessSquare from{64};
  ChessSquare to{64};
  ChessPiece promotion{ChessPiece::None};
  // Equality is by from/to/promotion only. Flags (capture, castle,
  // en passant, double push) are derived from the position, never
  // stored on the move, so two moves that describe the same play
  // compare equal.
  bool operator==(const ChessMove&) const = default;
};
```

Why a struct and not a packed integer: readability at the call sites
and in tests. A move is 3 bytes; packing it into a `uint16_t` saves
nothing measurable and makes perft tests harder to read. If profiling
ever shows move storage matters (it should not: the move list is at
most 218 entries), the packing change is internal to the engine and
does not touch this interface, because callers pass `ChessMove` by
value either way.

```cpp
enum class ChessGameState : std::uint8_t {
  Ongoing = 0,
  Checkmate,        // side to move is checkmated; the other side won
  Stalemate,
  DrawRepetition,   // threefold repetition
  DrawFiftyMove,    // fifty moves (100 halfmoves) without pawn move or capture
  DrawInsufficient, // insufficient mating material
  DrawAgreement     // reserved: player resigns or agrees a draw via the modal
};

enum class ChessEngineError : std::uint8_t {
  None = 0,
  InvalidFen,       // setPosition rejected the FEN
  NoLegalMoves,     // bestMove called on a terminal position
  SearchAborted,    // search stopped by its own cap (not an error for the caller)
  InternalError     // engine invariant violated; never expected, always logged
};
```

### 3.2 The engine interface

```cpp
struct ChessLimits {
  int maxDepth{4};        // hard search depth cap, plies. 0 means unlimited by depth.
  int maxNodes{0};        // hard node cap. 0 means unlimited by nodes.
  int maxMillis{250};     // hard wall-clock cap per move, milliseconds. 0 means no cap.
  // At least one of maxDepth, maxNodes, maxMillis must be positive.
  // The engine stops at whichever cap is hit first. The cap is enforced
  // by the engine, not trusted to the caller: a runaway search on the
  // sim thread would break the 60 Hz tick, so the interface must enforce
  // the cap, not the modal.
};

struct ChessSearchResult {
  ChessMove move{};              // the chosen move; from == 64 when no move exists
  int scoreCentipawns{0};        // engine evaluation from the side-to-move view
  int depthReached{0};           // deepest depth completed
  std::uint64_t nodes{0};        // nodes searched, for diagnostics and tests
  ChessEngineError error{ChessEngineError::None};
  bool hasMove() const { return move.from != 64; }
};

class ChessEngine {
 public:
  virtual ~ChessEngine() = default;
  ChessEngine(const ChessEngine&) = delete;
  ChessEngine& operator=(const ChessEngine&) = delete;

  // Start a new game from the standard starting position. Clears
  // repetition history, halfmove clock, and any cached search state.
  virtual void newGame() = 0;

  // Set the position from a FEN string. Returns false and leaves the
  // current position untouched when the FEN is invalid. The FEN is
  // validated fully: piece placement, side to move, castling rights,
  // en passant square, halfmove clock, fullmove number. A FEN that
  // places the side to move in check from an impossible position is
  // still accepted if it is syntactically valid and the pieces are
  // legal; deeper legality (e.g. both kings in check) is rejected.
  // The interface takes a string_view: the caller owns the FEN text
  // and the engine copies what it needs into fixed-size state.
  virtual bool setPosition(std::string_view fen) = 0;

  // Current position as FEN. Used by the modal for display and by
  // tests. Returns the canonical FEN of the internal position.
  // The return is a small fixed string; the implementation writes
  // into a caller-provided buffer or returns std::string, since
  // this is called once per move, not per tick.
  virtual std::string fen() const = 0;

  // All legal moves in the current position, in a caller-provided
  // fixed-size buffer. Returns the count. The buffer must hold 218
  // moves (the known maximum legal moves in any position). Moves are
  // generated in a deterministic order (see section 4.2) so tests
  // can assert exact lists. No allocation.
  virtual int legalMoves(ChessMove* out, int capacity) const = 0;

  // Apply a move that must be legal. Returns false and changes
  // nothing when the move is not legal in the current position.
  // The modal validates the player's move through this call, so a
  // false return is a normal input-rejection path, not an error.
  virtual bool applyMove(ChessMove move) = 0;

  // Undo the last applied move. Returns false when there is nothing
  // to undo. Used by the modal for takeback (if Boss wants it) and
  // by tests. The engine keeps its own move stack; the modal never
  // reconstructs a position by replaying FEN.
  virtual bool undoMove() = 0;

  // The game state of the current position: ongoing, mate, stalemate,
  // or one of the draw kinds. Computed from the position, not cached
  // from the last search, so it is correct even before any search runs.
  virtual ChessGameState gameState() const = 0;

  // Synchronous search. Blocks until the best move is found or a
  // limit in ChessLimits is hit. The caller must only call this off
  // the sim thread, or with limits small enough that the worst case
  // still fits the frame budget (see section 7). Returns a
  // ChessSearchResult; error == NoLegalMoves when the position is
  // terminal. The search is deterministic: same position, same
  // limits, same move.
  virtual ChessSearchResult bestMove(const ChessLimits& limits) = 0;

  // Asynchronous search. Starts a search on the engine's own worker
  // thread and returns immediately. poll() reports whether a result
  // is ready; result() returns it and clears the ready flag. Calling
  // bestMoveAsync while a search is running cancels the old search
  // and starts the new one. Calling applyMove, setPosition, or
  // newGame while a search is running cancels the search first.
  // This is the expected call pattern for the modal: start the search
  // when the player's move lands, poll once per tick, apply the move
  // when ready. The sim thread never waits.
  virtual void bestMoveAsync(const ChessLimits& limits) = 0;
  virtual bool searchReady() const = 0;
  virtual ChessSearchResult searchResult() = 0;

  // Human-readable engine identity for diagnostics and the about
  // line, e.g. "House engine 1.0" or "Stockfish 15 (classical)".
  // Never shown as a gameplay claim; it exists so a bug report can
  // say which engine produced a move.
  virtual const char* name() const = 0;
};
```

Notes on the shape:

- The interface is a virtual base class, not a template. The modal
  holds a `ChessEngine*` (or a `std::unique_ptr<ChessEngine>`) and
  never names the concrete type. The Stockfish swap is then exactly
  what b08 describes: construct a different implementation behind
  the same pointer.
- `legalMoves` takes a caller-provided buffer because the hot path
  must not allocate. The 218 cap is a known constant of chess, not
  a guess; the implementation asserts `capacity >= 218` in debug.
- `bestMove` and `bestMoveAsync` both exist because the two call
  patterns serve different owners. Host tests use `bestMove`
  synchronously with tight limits. The modal uses `bestMoveAsync`
  and polls. Keeping both on the interface means the modal never
  has to wrap a blocking call in its own thread, and the tests
  never have to fake an async loop.
- `searchResult()` is destructive (it clears the ready flag) so a
  result is consumed exactly once. A double consume is a bug the
  interface makes visible instead of silently replaying a move.
- `setPosition` validates and rejects rather than trusting the
  caller. The only FEN the game itself generates is the starting
  position and positions produced by `fen()` round-tripping, but
  tests and future debug tools will feed arbitrary FEN, and a bad
  FEN must never corrupt engine state. Rejection leaves the current
  position untouched, so a failed set is recoverable.
- No `setDifficulty` or `setSkill` method. Difficulty is expressed
  entirely through `ChessLimits` plus the level table in section 5.
  The engine does not know what "Casual" means; the modal passes
  the limits for the level. This keeps the interface minimal and
  keeps level tuning in one place.

### 3.3 What the interface deliberately does not include

- No board rendering, no square highlighting, no cursor state.
  Those belong to the modal (`chess_game.h`), not the engine.
- No UCI, no pipes, no process management. If the Stockfish
  adapter needs UCI, it speaks UCI internally and exposes only
  this interface. The modal never sees a UCI string.
- No opening book, no endgame tablebase, no network. Out of scope
  per b08 section 2; adding any of them later is a new design, not
  a silent extension of this interface.
- No ponder (thinking on the player's turn). b08 already pins this
  down: no pondering. The engine thinks only after the player's
  move lands, and only while the modal is open.
- No per-move time management beyond `ChessLimits`. The engine
  does not decide how long to think; the level table decides.
  This is a game opponent, not a tournament player.

## 4. House engine internals (design level)

This section designs the house engine far enough that an implementer
can build it without re-deciding the architecture. It is not code.

### 4.1 Board representation: bitboards, with a mailbox fallback noted

Recommended: bitboards. Twelve `uint64_t` bitboards (one per
piece type per color), plus side to move, castling rights (4 bits),
en passant square (0..63 or 64 for none), halfmove clock, fullmove
number, and a Zobrist hash of the position. Move generation is by
bitboard attack tables: precomputed knight and king attacks,
magic or plain-array sliding attacks for bishops, rooks, and queens,
pawn pushes and captures by shift and mask.

Why bitboards over 0x88 or a 64-square mailbox array:

- Move generation is the hot loop of the search, and bitboards make
  it fast and branch-light. At the depths in section 5 (1-6 plies
  plus quiescence), speed is not the binding constraint, but it is
  the difference between a comfortable time cap and a tight one.
- Zobrist hashing falls out naturally: XOR the piece-square keys
  for each occupied square. Repetition detection and the
  transposition table both key on it.
- Attack detection (is the king in check, is a square attacked)
  is a bitboard operation, not a loop over the board.

Trade-offs, stated honestly:

- Bitboards are the hardest representation to get right the first
  time. Sliding-piece attacks need either magic bitboards (fast,
  fiddly tables) or a simpler scheme (plain attack arrays indexed
  by occupancy, or on-the-fly ray walks). The recommended
  implementation choice is plain attack tables or ray walks first,
  magic bitboards only if profiling shows the generator is the
  bottleneck. At depth 6 with quiescence, it will not be.
- A mailbox (64-square array) generator is simpler to write and
  simpler to debug, and its perft counts are just as valid a
  correctness proof. If the implementer is more confident in
  mailbox, mailbox is acceptable: the interface does not care, and
  the search and evaluation sit above the generator either way.
  The cost is speed (roughly an order of magnitude slower move
  generation in the worst case) and a more awkward check-detection
  path. At the proposed depths that cost is affordable.
- Decision rule: implement bitboards if the author is comfortable;
  fall back to mailbox if the bitboard generator fails perft twice
  in a row. Either way the perft suite in section 9 is the gate,
  not the representation choice.

Fixed-size state, no allocation: the board is a struct of twelve
`uint64_t` plus small scalars, about 120 bytes. The undo stack is a
fixed array of 512 move records (a game cannot exceed 512 halfmoves
in practice before the fifty-move rule or repetition ends it; the
stack asserts on overflow rather than growing). The transposition
table is a fixed array allocated once at construction (see 4.4).

### 4.2 Move generation

- Pseudo-legal generation followed by a legality filter, or fully
  legal generation directly. Either is acceptable; the filter must
  be exact. The classic bug farm is here: castling through check,
  castling out of check, en passant pins, and discovered check on
  the king after a move. The design rule is: generate the move,
  make it on a scratch board, test whether the mover's king is
  attacked, unmake it. That test is the single source of legality.
  No special-case legality code per move type.
- Move ordering (for alpha-beta efficiency, not correctness):
  hash move first, then captures by MVV-LVA (most valuable victim,
  least valuable attacker), then killers, then history heuristic.
  Ordering is deterministic: ties break by from-square, then
  to-square, then promotion piece, so the same position always
  produces the same search.
- Castling: rights are tracked as four bits (white kingside,
  white queenside, black kingside, black queenside). Rights are
  lost when the king moves, when the rook on the castling square
  moves, and when that rook is captured. A castling move is legal
  only when the king is not in check, does not pass through an
  attacked square, and does not land on an attacked square.
- En passant: the en passant square is set only on a double pawn
  push, and only when an enemy pawn could actually capture there.
  (Setting it unconditionally is legal in FEN but changes the
  Zobrist key and therefore repetition detection; the engine sets
  it only when a capture is possible, which is the standard
  correctness-preserving choice.)
- Promotion: all four promotion pieces are generated for every
  promotion move. Underpromotion is legal and must be generatable;
  the modal offers the choice (see section 6) and the engine must
  accept whichever piece the player picks.
- Perft is the correctness proof. The move generator does not ship
  until perft counts match known values on the standard positions
  (see section 9). No host test is a substitute for perft.

### 4.3 Search: alpha-beta with quiescence

- Negamax alpha-beta with iterative deepening. Iterative deepening
  is what makes the time cap safe: the search completes depth 1,
  then depth 2, and so on, and when the time cap hits it returns
  the best move from the last completed depth. A fixed-depth search
  with no iterative deepening has no graceful stop; it either
  finishes or it does not, and the cap cannot be honored.
- Quiescence search at the leaves: when the depth limit is reached,
  keep searching captures (and, in check, evasions) until the
  position is quiet. Without quiescence the engine blunders by
  stopping mid-exchange ("I am up a queen" when the queen is about
  to be recaptured). Quiescence is capped too: a node cap and a
  depth cap on the quiescence extension, so a capture-heavy
  position cannot run away.
- Aspiration windows are optional and not recommended for the first
  version. They add speed at the cost of re-search complexity.
  The depths are small; plain alpha-beta with good ordering is
  enough.
- Draw detection inside the search: repetition (same Zobrist key
  three times in the game history, counting the current line),
  fifty-move rule, insufficient material. A drawn position scores
  0 regardless of material. The search must not prefer a drawn
  line over a winning one, and must not avoid a draw when losing.
- Mate scoring: mate in N scores as a large constant minus N, so
  the engine prefers faster mates and slower losses. Stalemate
  scores 0. The constants are fixed at design time and named, not
  magic numbers inline.
- Node counting: every node visited increments a counter. The
  node cap in `ChessLimits` is checked every 1024 nodes (cheap
  amortized check, not per node). The time cap is checked at the
  same interval using a monotonic clock read, not per node.
- Determinism: the search uses no wall-clock randomness. The time
  cap can make two runs of the same position return different
  moves if the machine is loaded differently, because iterative
  deepening may complete a different depth. That is accepted and
  documented: determinism holds for fixed node caps and fixed
  depths, and time-capped searches are deterministic only in the
  sense that the same limits produce the same move on the same
  machine under the same load. Host tests therefore assert with
  node caps or fixed depths, never with wall-clock caps.

### 4.4 Transposition table

- Fixed-size array of entries, allocated once at construction.
  Recommended size: 1 MB, which is 65536 entries of 16 bytes
  (key, depth, score, flag, best move). The size is a constructor
  parameter with a 1 MB default; the modal never changes it.
- Entry replacement: always-replace is acceptable at this size and
  depth. Depth-preferred replacement is a later optimization, not
  a first-version requirement.
- The table is cleared on `newGame()` and on `setPosition()` when
  the FEN differs from the current position. Stale entries from a
  different game are a correctness risk only if the key collides;
  clearing on new game removes the risk entirely and costs nothing.
- The table is keyed by Zobrist hash. Collisions are possible in
  principle and harmless in practice at this size: a wrong table
  hit can only change which move is picked, never the legality of
  a move, because every move the search returns is re-validated
  against the legal move list before it is applied.

### 4.5 Evaluation: hand-written, material plus piece-square tables

- Material values in centipawns: pawn 100, knight 320, bishop 330,
  rook 500, queen 900, king 0 (the king is never captured; its
  value is infinite by rule, not by number).
- Piece-square tables: one 64-entry table per piece type (pawn,
  knight, bishop, rook, queen, king), with separate middlegame and
  endgame king tables. The tables are fixed constants, written by
  hand, tuned by playtesting, not by any training run. They encode
  simple positional sense: knights near the center, rooks on open
  files, pawns advanced, king castled and safe in the middlegame,
  king active in the endgame.
- Tapered evaluation: interpolate between middlegame and endgame
  tables by the remaining material (phase). This is a standard,
  small, well-understood technique; it is included because the
  king table flip is the single largest positional effect and
  getting it wrong makes the engine play absurd endgames.
- Tempo: a small bonus (about 10 centipawns) for the side to move.
- What is deliberately not in the first version: pawn structure
  (doubled, isolated, passed pawns), mobility beyond the
  piece-square tables, king safety beyond the king table, or any
  learned weights. Each of those is a real improvement and each is
  a tuning risk. The first version ships material plus
  piece-square tables plus tapered king evaluation, and any of the
  extras is a later proposal with its own playtest evidence.
- Evaluation is from the side-to-move view (negamax convention),
  in centipawns, as an `int`. No floating point in the search or
  the evaluation. The codebase avoids float where integers do;
  the evaluation follows that.

### 4.6 Difficulty levels as search caps

Difficulty is a table, not a slider. The modal passes the limits
for the chosen level; the engine never sees the level name.

| Level (proposed names, Boss's call) | maxDepth | maxNodes | maxMillis | Notes |
|---|---|---|---|---|
| Casual | 2 | 0 (unlimited) | 100 | Plays like a beginner. Blunders tactically; beatable by any careful player. |
| Sharp | 4 | 0 (unlimited) | 250 | Plays like a decent club casual. Punishes one-move blunders; misses deeper tactics. |
| Grandmaster's Table | 6 | 0 (unlimited) | 500 | The strongest the house engine gets. Still far below Stockfish; a strong player wins, a casual player loses. |

Notes:

- Depth is the primary handicap. Time caps are the safety net, not
  the tuning knob: they exist so a pathological position cannot
  stall the modal, not so the level can be tuned by milliseconds.
- Node caps are 0 (unlimited) at every level in the first version.
  They exist in the interface for host tests (deterministic
  assertions) and as an emergency brake, not as a level parameter.
- Randomness as a handicap is rejected. Some engines weaken lower
  levels by picking a random move from the top N. That makes the
  engine feel arbitrary rather than weak, and it breaks
  determinism. Depth is the honest handicap: a depth-2 engine
  genuinely cannot see a 3-move tactic, which is exactly what a
  beginner opponent should be.
- The level names above are b08's proposed names. Exact names are
  Boss's call. The table works with any three names.
- Strength tuning is by playtest on device, not by feel on the
  host. The host can verify the engine does not crash and does not
  hang; only a human playing on the Pixel can say whether Casual
  is actually casual.

## 5. The Stockfish swap stays a one-file change

The design constraint from b08 section 6 is: the UI, the modal, the
save record, the rewards, and the dialogue never see which engine is
behind the interface. Concretely, that means:

1. The modal holds a `ChessEngine*` and calls only the methods in
   section 3.2. It never includes a Stockfish header, never names
   a UCI command, never passes a thread count or hash size.
2. The house implementation and the Stockfish adapter are separate
   files that both implement `ChessEngine`. The build selects one
   by which file is compiled in, or by a factory function that
   returns one or the other. The factory is the only place that
   names both types.
3. The Stockfish adapter's job is translation, not chess. It maps:
   `setPosition(FEN)` to a UCI `position fen` command (or the
   equivalent in-process call), `bestMove(limits)` to a UCI `go`
   with `depth` / `movetime` derived from `ChessLimits`, and the
   UCI `bestmove` reply back to a `ChessMove`. It owns the Stockfish
   thread, the UCI pipe or in-process call boundary, and the
   `Threads=1`, `Hash=16`, `Ponder=false` settings. None of that
   leaks into the modal.
4. The swap checklist, for the day it happens:
   - Add the Stockfish adapter file and its build wiring.
   - Change the factory to construct the adapter instead of the
     house engine.
   - Record the Stockfish version, source commit, and build flags
     in the repo (b08 section 7 guardrail).
   - Re-run the full host test suite plus the perft suite; the
     interface tests must pass unchanged against the new engine.
   - Re-run the device acceptance in b08 stage 3: APK size delta,
     frame times during chess, modal behavior, save record, rewards.
   - No modal, save, reward, or dialogue change is expected. If
     the swap requires one, the interface is wrong and the swap
     stops.
5. What the swap cannot change: the `RTCHESS 1` record shape, the
   XP amounts, the level names, or the modal flow. Those are game
   design, not engine internals. A stronger engine behind the same
   interface changes how hard the top level plays, which is a
   tuning question for Boss, not a code change in the modal.

## 6. Modal UI shape

The modal follows the `PressureChallenge` / `Debate` pattern, which
b08 already identified as the right shape. This section pins down
the details that pattern implies for chess.

### 6.1 Blocking modal, like PressureChallenge and Debate

- While the modal is open, the rest of the game waits. Exploration,
  boss fights, and the counter loop do not step. The modal owns the
  frame: it steps from the session's modal branch, the same way
  `PressureChallenge::step` and `Debate::step` do.
- The modal is transient state, never persisted. If the game is
  closed mid-game, the game is gone and the record is untouched.
  Only the outcome (win, loss, draw, per level) is persisted, in
  `RTCHESS 1`. This matches the customer modal (`customer.h`):
  "The talk modal itself is never saved."
- Exit paths, all clean deferrals, none of which cost the player:
  - Not now (offered before the first move and after the game ends):
    closes the modal, no record change, the opponent can be
    challenged again.
  - Resign (offered during the game): closes the modal, records a
    loss (games played increments, no win), no XP, no penalty.
    A loss costs nothing, per b08 section 2.
  - Dodge / Circle: closes the modal the same as Not now when no
    game is in progress; during a game, Dodge is the resign path
    only if Boss wants a one-button resign, otherwise Dodge does
    nothing during a game so an accidental press cannot throw away
    a winning position. Open question 4 below.
- Anti-mash: the modal uses the `confirmHeld` / `navHeld` pattern
  from `PressureChallenge` and `Debate`. Every button must be
  released before its next edge registers. The press that opened
  the modal must not also select a square.

### 6.2 Board interaction

- The board is drawn as an 8x8 grid in the modal's text/render
  area. The exact rendering is a visual re-haul question (the
  renderer owns it); this doc specifies the interaction model the
  renderer must support.
- Square selection: a cursor starts on e2 (the king pawn's square,
  a natural first move). Left stick or D-pad moves the cursor one
  square. Confirm selects the square if it holds one of the
  player's pieces; confirm again on a destination square attempts
  the move. Confirm on a different friendly piece re-selects.
  Confirm on an empty square with no selection does nothing.
- Legal-move hint: when a piece is selected, its legal destination
  squares are highlighted. This is a usability requirement, not a
  nicety: without it the player cannot tell a legal move from an
  illegal one on a controller, and every illegal attempt is a
  frustrating dead press.
- Illegal move feedback: attempting an illegal move (a destination
  with no legal move from the selected piece) shows a short line
  ("That move is not legal here.") and leaves the selection in
  place. It is never an error, never a penalty.
- Promotion: when a pawn reaches the last rank, the modal offers
  the four promotion pieces (queen, rook, bishop, knight) as a
  short selection list, navigated the same way as the debate
  options. Queen is the default. The choice is confirmed before
  the move is applied.
- Engine thinking indicator: while the engine search is running
  (after the player's move, before the reply), the modal shows a
  short line ("The mathematician studies the board.") and ignores
  board input. The player cannot select squares while the engine
  is thinking, because the position is about to change.
- Game end: checkmate, stalemate, or a draw shows the result line
  and the first-win reward line if one was earned, then a single
  confirm returns to the counter. The modal does not auto-close;
  the player reads the result and dismisses it.
- Single player only. Chess is a one-player modal even in a
  four-player session: the player who opened it plays. The other
  players wait, the same way they wait during the pressure
  challenge and the debate. Spectating is not a feature; the
  other players see the board and the result line.

### 6.3 Host NPC and dialogue

- Proposed host, per b08: the mathematician at the counter
  (`gameplay/story_quests.h:55`, quest 4, "Topology of Rain").
  He already sits with a notebook and predicts rain; a chess
  board is the same character beat with a playable surface.
  Host choice is Boss's call (b08 open question 1).
- Dialogue is minimal and authored, not generated: an opening line
  when the modal opens, a win line, a loss line, a draw line, and
  a first-win-per-level line. The lines live in the modal text
  function, the same way `pressureChallengeText` and `debate.h`
  carry their text. No dialogue is persisted; only the result is.

## 7. CPU budget reasoning (design cap, not a measured fit)

This section states the budget as a design cap. No number here is a
measured fit on the Pixel. The 30 FPS target is still unverified on
device (`docs/performance.md`), and no chess timing measurement
exists. Any claim that chess "fits" the frame budget before a device
measurement would be an over-claim, and this doc does not make it.

- The frame budget: 30 FPS sustained means 33.3 ms per presented
  frame. The simulation runs at 60 Hz (`dt = 1/60 s`, about 16.7 ms
  per tick). The engine must never consume a tick.
- The design cap: the engine's synchronous work on any thread is
  capped by `ChessLimits`, and the modal never calls the blocking
  `bestMove` on the sim thread. The expected modal pattern is
  `bestMoveAsync` plus a once-per-tick `searchReady()` poll, which
  costs the sim thread a single boolean check per tick.
- The per-move wall-clock caps in section 4.6 (100 ms Casual,
  250 ms Sharp, 500 ms Grandmaster's Table) are caps on the worker
  thread, not on the sim thread. The sim thread keeps ticking at
  60 Hz while the worker thinks; the modal simply shows the
  thinking line until the result is ready. A 500 ms think is half
  a second of the player waiting at a chess board, which is
  acceptable pacing for chess and invisible to the sim.
- Worst-case bound: the engine runs only while the chess modal is
  open. It never thinks during a boss fight, while the player is
  moving through the world, or while any other modal is open. The
  modal is the only call site for `bestMove` and `bestMoveAsync`,
  and the engine is idle (no thread running, no search active)
  whenever the modal is closed. This is enforced by construction:
  the modal owns the engine, and closing the modal cancels any
  in-flight search.
- Threads: exactly one worker thread, owned by the engine, created
  at construction and joined at destruction. No thread pool, no
  per-move thread spawn (spawning a thread per move would cost
  more than the search at depth 2). The worker thread is idle
  (blocked on a condition variable, not spinning) whenever no
  search is running.
- Memory: the transposition table is 1 MB, allocated once. The
  board is about 120 bytes. The undo stack is a fixed array. No
  per-move allocation, no per-node allocation. Peak engine memory
  is therefore bounded and known at construction time.
- What still needs measuring (b08 stage 3): actual wall-clock time
  per move at each level on the Pixel 10 Pro XL, frame times during
  chess, thermals during a full game, and confirmation that the
  sim tick is never blocked. Host timing is not a substitute: the
  host is faster than the Pixel, and a host measurement would
  understate the device cost. The caps above are chosen to be
  conservative on the host and must be re-validated on device;
  if the device shows a level is too slow, the cap comes down, not
  the frame budget.

## 8. Save record: RTCHESS 1

Proposed shape, following the `RTCUST 1` pattern in
`gameplay/customer.h` and the `RT*` family in `gameplay/session.h`.

### 8.1 Record shape

Per-save, one record. The record holds wins per level and games
played. Nothing else persists: no move history, no in-progress
game, no engine state.

```
RTCHESS 1 <hash>
<winsCasual> <winsSharp> <winsGrandmaster> <gamesPlayed> <gamesWon> <gamesDrawn>
```

Field meanings:

- `winsCasual`, `winsSharp`, `winsGrandmaster`: first-win flags
  per level, 0 or 1. Set to 1 when the player wins at that level
  for the first time. They are the reward gate: the one-time XP
  pays only when the flag flips from 0 to 1.
- `gamesPlayed`: total games finished (win, loss, or draw),
  capped at 100000 like the other counters in the codebase
  (`Customer::served`, `BossProgress` victory counts).
- `gamesWon`, `gamesDrawn`: totals, capped the same way. Losses
  are derived (`gamesPlayed - gamesWon - gamesDrawn`), not stored,
  so the three numbers cannot contradict each other.
- The hash is `mealHash(payload)`, the same integrity pattern as
  `saveCustomer`. The record is transactional: `loadChess` parses
  into a temporary, validates every field, and only then commits.
  A rejected record keeps the defaults, never partial state. This
  is the `begin*/restore*` pattern in `session.h`.

### 8.2 Restore and defaults

- A save made before `RTCHESS` existed has no record. It reads as
  absent (zero): no wins, no games. No save migration is needed.
  This is the same rule as every other `RT*` record.
- `beginChessRestore()` resets to defaults. `restoreChess(text)`
  returns false on a bad hash, a bad version, an out-of-range
  field, or trailing garbage, and the defaults stand.
- Size bound: the record is under 1024 bytes, the same bound as
  the other small records. The JNI save/restore pair, if one is
  added, follows the `saveCustomer` / `restoreCustomer` shape in
  `app/src/main/cpp/native.cpp`, including the 1024-byte size check
  on restore.

### 8.3 Rewards

- First win against each level pays a small one-time XP amount.
  Proposed amount: 25 XP per first win per level, matching
  `kCustomerFirstServiceXp` (25 XP, first satisfied service only)
  and the same range as other one-time milestones in the game.
  Exact amounts are Boss's call (b08 open question 3).
- Repeat wins pay nothing. Losing costs nothing. A draw pays
  nothing. The reward is granted through the single XP entry
  point (`Session::awardXp`), so it flows through the same
  level-up and build re-application path as every other XP grant.
- The grant is idempotent by construction: it fires only when the
  per-level flag flips from 0 to 1, and the flag is set in the
  same step as the grant. A second win at the same level finds
  the flag already set and grants nothing.
- No other reward is proposed in the first version: no title, no
  broth, no item. If Boss wants a non-XP reward for a first win,
  that is a separate decision, and it should be recorded here
  before implementation.

### 8.4 What the record does not hold

- No per-game move list. A finished game is summarized by its
  result, not replayed.
- No engine identity. The record does not say whether the win was
  against the house engine or Stockfish. If the engine is swapped
  later, the wins still count. Whether a swap should reset the
  first-win flags is an open question (see section 10, question 6).
- No difficulty history beyond the three flags. The record does
  not remember which level the player played most, or their last
  level. The modal defaults to the lowest unbeaten level, or to
  Casual; the exact default is a modal detail, not a save field.

## 9. Test strategy

The engine does not ship until these pass. The tests live in the
existing ctest harness, alongside the other `gameplay/` tests.

1. Perft counts on standard positions. The move generator's
   correctness proof. Minimum set:
   - Starting position: depth 1: 20, depth 2: 400, depth 3: 8902,
     depth 4: 197281, depth 5: 4865609.
   - Kiwipete (a position rich in castling, en passant, and
     promotion): depth 1: 48, depth 2: 2039, depth 3: 97862,
     depth 4: 4085603, depth 5: 193690690 (depth 5 is slow;
     run it as a long test, not in the default suite).
   - Position 3 (en passant and promotion heavy), position 4
     (castling heavy), position 5, position 6: standard perft
     suite positions with known counts.
   - A position with an en passant pin (the classic generator
     killer): the generator must not allow the en passant capture
     that exposes the king.
   Perft counts are asserted exactly. A single wrong count is a
   failed test, not a warning.
2. Mate-in-1 and mate-in-2 puzzles. The engine, at the top level,
   must find the mate. These are search tests, not generator
   tests: they prove alpha-beta and quiescence return the winning
   move, not just a legal one.
3. Stalemate and repetition cases. Positions that are stalemate
   must report `ChessGameState::Stalemate`; a threefold repetition
   line must report `DrawRepetition`; the fifty-move rule and
   insufficient material (king vs king, king and bishop vs king,
   king and knight vs king) must report their draws.
4. Castling and en passant cases. Targeted positions: castling
   through check is illegal, castling out of check is illegal,
   castling after the rook moved is illegal, en passant capture
   removes the captured pawn, en passant is only available on the
   move immediately after the double push.
5. Interface tests. `setPosition` rejects a bad FEN and leaves the
   position untouched. `applyMove` rejects an illegal move and
   changes nothing. `bestMove` on a terminal position returns
   `NoLegalMoves`. `searchResult` consumed twice returns no move
   the second time. The async path returns the same move as the
   sync path for the same position and node-capped limits.
6. Determinism tests. Same position, same node-capped limits, same
   move, across runs. Same position, same fixed depth, same move.
7. Save record tests. Round-trip: save a record with known flags,
   load it, assert every field. Corrupt the hash, assert rejection.
   Truncate the payload, assert rejection. Load a record with an
   out-of-range field, assert rejection and defaults. Load with no
   record present, assert zeros.
8. Modal tests (host). The modal opens, the cursor moves, a legal
   move applies, an illegal move is rejected with the selection
   intact, promotion offers four pieces, resign records a loss,
   Not now records nothing, a first win sets the flag and pays XP
   once, a second win at the same level pays nothing.
9. Regression. The full host regression stays green. Chess adds
   tests; it does not break existing ones. No existing test changes
   behavior because chess exists.

## 10. Open questions

1. Host NPC: the mathematician at the counter, or a new character?
   b08's open question 1, unchanged. The mathematician is the
   natural fit and costs no new NPC.
2. Does the name "Stockfish 15" matter, or is a good house opponent
   enough? b08's open question 2, unchanged. If the name matters,
   the stage 2 spike is worth running; if the experience matters,
   the house engine ships sooner.
3. Difficulty and rewards: three levels as proposed, and one-time
   XP per first win per level? What amounts (proposed 25 XP each),
   and should a win pay anything else (a title, a line of dialogue,
   a broth)? b08's open question 3, with the 25 XP proposal added.
4. Dodge during a game: does Circle resign, or does it do nothing
   while a game is in progress? Doing nothing protects against an
   accidental resign; resigning on Circle is faster but riskier.
   The pressure challenge uses Dodge to close; chess is the first
   modal where closing mid-game throws away progress, so the
   choice deserves its own call.
5. Takeback: should the player be able to undo their last move
   (and the engine's reply)? The interface provides `undoMove`,
   but the modal need not expose it. A takeback makes Casual
   friendlier and makes the engine's blunders forgivable; it also
   makes the first-win reward easier to farm by undoing losses,
   which the one-time-per-level rule already bounds. Boss's call
   whether the button exists.
6. Engine swap and the record: if Stockfish replaces the house
   engine later, do the `RTCHESS` first-win flags reset, or do
   wins against the house engine still count? Resetting is honest
   (a different opponent) but punishes players who already won;
   keeping them is generous but lets a player claim a first win
   against a weaker engine and keep it against a stronger one.
   Decide at swap time, record the decision here.
7. Draw offers and draw agreement: the `DrawAgreement` state is
   reserved in the interface but the modal has no draw-offer flow
   in the first version. Should the player be able to offer a draw,
   and should the engine ever accept one? The engine accepts a
   draw when its evaluation is near zero and the position is dead;
   that rule needs its own design if the feature is wanted.
8. Level default: when the modal opens, which level is selected?
   Proposed: the lowest unbeaten level, falling back to Casual
   when all three are beaten. Alternative: always Casual, or
   remember nothing and let the player pick every time.
9. Is chess worth building now, or is explicit deferral (option D)
   the right call while the visual re-haul and remaining milestones
   come first? b08's open question 5, unchanged. This doc assumes
   chess is built; the deferral decision overrides it entirely.

## 11. Sources and dependencies

- b08, `docs/design/stockfish15-plan.md`: the recommended approach
  (house engine behind a narrow interface, Stockfish prototype
  only to measure size), the scope, the constraints, the licensing
  guardrail, and open questions 1, 2, 3, 5, 7 carried into section
  10 above.
- `gameplay/pressure_challenge.h`: the blocking modal pattern,
  anti-mash `confirmHeld` / `navHeld`, `requireRelease`, the
  `step` returning a success boolean, and the `*Text` function.
- `gameplay/debate.h`: the blocking modal with stages, the Not now
  clean deferral, the transient-state-never-persisted rule, and
  the `DebateOutcome` enum shape.
- `gameplay/customer.h`: the `RTCUST 1` save/load pattern
  (`mealHash`, transactional load into a temporary, 1024-byte
  bound, `validCustomer`), the one-time 25 XP rule, and the
  "modal is never saved" boundary.
- `gameplay/session.h`: the `begin*/restore*` pattern, the single
  XP entry point (`awardXp`), and the per-boss repeat rule that
  the chess first-win flags mirror.
- `gameplay/simulation.h`: the 60 Hz tick the engine must never
  block.
- `docs/performance.md`: the 30 FPS target is still unverified on
  device; no chess timing claim in this doc is a measured fit.
- `app/src/main/cpp/native.cpp`: the `saveCustomer` /
  `restoreCustomer` JNI pair shape, if `RTCHESS` needs one.
- Perft reference counts: the standard perft suite (starting
  position, Kiwipete, positions 3-6). These are published counts
  in the chess programming community; the implementation must cite
  the exact source it takes them from when the tests are written.
