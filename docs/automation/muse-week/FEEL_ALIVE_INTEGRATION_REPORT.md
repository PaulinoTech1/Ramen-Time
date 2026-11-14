# Operation Make Worcester Feel Alive: integration report (Batch F)

Closing report for the operation. Brief:
`~/workspace/ramen-time-operation-feel-alive-brief.md`. Batch A audit:
`~/workspace/ramen-time-feel-alive-audit-2026-11-13.md`. Device checklist:
`FEEL_ALIVE_DEVICE_CHECKLIST.md` (same directory). All DECISIONS.md entries
for this operation are marked shipped without a Grok challenge: Grok ran out
of tokens 2026-11-13 09:26 EST (Boss-confirmed 15:43 EST); no verdicts exist
and none are owed.

## End state

- Main HEAD: `661fb23c9c0523abca33797c5978ff7e33f9b9b4` (Batch E SB5).
- Host gate: 196/196 ctest suites, HOST_BENCH_CHECKSUM=2629 held across the
  whole operation (no re-baseline; the 2629 baseline was Boss-authorized
  2026-11-13 18:12 EST for the seamless merge).
- Batch F gate: clean `--clean` re-run on main `661fb23c`, 196/196 ctest
  suites, 0 failed, HOST_BENCH_CHECKSUM=2629, exit 0. Log:
  `~/workspace/feel-alive-batch-f-gate-2026-11-14.log`.
- No save-format change, no JNI 132/139 contract change, no canon rewrite,
  no new network requirement, no new subscription or paid dependency, no
  fast travel, no cars. Every batch stayed inside brief section 9.

## What each batch shipped

### Batch A: fresh experience audit (2026-11-13, no push)

Read-only audit of the first-hour journey against main `dc16e067`
(190/190, 2629). 36 verified problems (A1-A36), ~40 already-resolved or
non-defects with evidence, 9 conflicts (C1-C9), 26 device/human steps
(D1-D26). Deliverable is the audit file above; no repo change.

### Batch B: interaction and navigation polish (5 pushes)

| Push | Contents |
|---|---|
| `b4391ea2` SB1 | A1 New Game confirmation (touch + controller, Cancel default). A2 pause-menu safety: bare Square-restart and Circle-exit removed, Restart fight a labeled 9th entry with two-step arm, touch RESTART FIGHT confirmed and hidden when not restartable. A9 lobby controller navigation (focusable buttons, gold focus tint, D-pad + Confirm + Dodge-back). |
| `b8d44291` SB2 | A6 hit feedback: hit cue on event bit 4, hit-flash parameter in all regional model builders, EggImpact unmasked in the haptic priority list. A7 QTE per-player status lines from `results[]` for every prompt type + per-player result attribution. A8 reload +N: actual cap-clipped delta, 60-tick window, shown in the HUD row. |
| `e02f1a54` SB3 | C2 spoiler gating (Boss decision 2026-11-13 21:49 EST): BossRecord.discovered is the single source; guide challenge lines, Lake arrival line, boss prompts, gate-guard prompts, exploration goal, and floor discs all gate on it. A3 text fix (cat line no longer says Circle). A4 Susano offer text (Press Confirm). A5 stay-together line + clamp notice naming the held player. A13 clock line in the guide head. A14 NPC talk prompts. A25 retreat line outside the Market. A26 counter per-player blocks compacted to one line. A33 guide static block collapses after the first visit. New suite exploration_guide. Gate 191/191. |
| `ec5c7574` SB4a | A10 chats move to Confirm (no more Dodge/Collect hijack), Nearby profile lines wired into the guide, shared prompt/routing predicate. A16 festival dodge close. A22 Geno lesson repeats skip the forced wait. A23 arrival presses queue through the read gate. Gate 191/191. |
| `11c15739` SB4b | A15 counter refusal reason displayed. A17 touch DODGE/BACK mirrors the controller path at panels 2-4. A18 remap-aware rendering extended (HudText tokens, pause footer, per-surface labels). A19 map: owner-disconnect force-close, fight-start force-close, owner-only cycling, no-route explanation. A24 controller entrance skip + dead-button hiding + MARKET OPENING confirmation. A27 "Saved." toast + restore-rejection notices. A32 locked touch buttons greyed with reason lines + touch-controls line + Antidote styling. Gate 191/191. |

### Batch C: environmental identity (4 pushes, gate 192/192 throughout)

| Push | Contents |
|---|---|
| `977053c3` SC1 | A11: all 38 walk-up speakers wired (routing branch, guide prompts, 3D models, pedestrian keep-outs, placement solver-verified). 5 collision renames: June to Fern, Theo to Kit, Tess to Vera, Eddie to Marco, Rosa to Selma. New suite walkup_speakers (8815 checks). |
| `629b55ea` SC2 | A12: Bellringer danger zones rendered from the sim (wave ring, silence zone, floor pattern). |
| `e7334cdf` SC3 | A36: guarded gates draw a barrier (beam + stile + threshold bar, shape only, no boss name), reading the same gateBlockMask bit as the travel block. |
| `2b778419` SC4 | Weakest districts gain identity marks: Market 0 to 4, Canal 1 to 4. |

### Batch D: world reactivity (1 push, `38d66e70`, gate 192/192)

Single union-gate push (flagged as a process deviation in the batch report;
each difference was targeted-verified first). Step 1 verdicts: NO Vance quest
exists (only the 3-fact evidence chain + dialogue outcome, persisting via
RTNPC/RTNPCMEM); the held-Confirm sweep was exhaustive with zero defects.
Three revisit differences, all on existing durable state, no save change:

1. Walk-up liberation lines: all 38 speakers, once per session, per-area
   liberation rules pinned (Market on opening victory, Technocopia on the
   repaired controller, other areas on all trigger bosses defeated).
2. Dev chain-aftermath line: fires once after Vance's deflection is
   acknowledged, ordering enforced, daily re-arm preserved.
3. Counter cook remembers the opening victory: greeting gains the
   regulars line; the stale all-full instruction is replaced; hunger
   dominance unchanged.

### Batch E: multiplayer and accessibility polish (5 pushes)

| Push | Contents |
|---|---|
| `8bd2ad14` SB1 | A29 companion label names the real second present player. A30 Geno leveling line names the real path. New suite companion_label. |
| `b86460ec` SB2 | A20/A21: discs and telegraph rings differ by shape, never hue alone (filled plate vs hollow frame; telegraph ring vs added inner execute ring). New suite boss_disc. |
| `389e229b` SB3 | A28: per-modal ownership assessment documented in `docs/modal-ownership.md`; post-fight retry becomes a two-press confirm (arm party-visible, any player may confirm, disarms on every post-fight exit). New suite post_fight_retry. |
| `e6ad7b5f` SB4 | A35: HUD pause control and world pause button raised to 48dp. QTE legibility: status wraps 4 players per line, cue text scales 30/24/20sp at 1-4/5-8/9-12 players; wire format unchanged. |
| `661fb23c` SB5 | Focused playable moves tutorial: 12 lessons, transient, skippable, real bindings, touch-completable except Guard/Charge/Aim (which say so and stay skippable). New suite moves_tutorial. Gate 196/196. |

Suite count across the operation: 190 (baseline) to 191 (SB3) to 192 (SC1)
to 196 (Batch E: companion_label, boss_disc, post_fight_retry,
moves_tutorial). Checksum 2629 held at every push.

## Batch F cross-batch consistency audit

Verified by code trace against main `661fb23c`, in addition to the full gate:

- **C2 spoiler gating holds across all surfaces.** One derivation
  (BossRecord.discovered) feeds the guide challenge lines, the Lake arrival
  line, boss prompts (generic "challenge the boss here" when undiscovered),
  gate-guard prompts ("boss guarding this gate"), the exploration goal
  (Recovery guardian wording, NextSeal "A seal holder waits in ..."), the
  floor discs (no disc until discovered), and the guarded-gate barrier (no
  text at all). The Golden Chicken is the documented exception: its lines
  gate on defeat/rematch-availability (story knowledge), and its disc on
  rematch availability. Quest hints/journal content names targets by design
  and is untouched. The tutorial names no boss anywhere.
- **Tutorial + guide do not contradict.** The tutorial teaches moves with
  live `{Action}` bindings; the guide teaches navigation and objectives.
  Shared claims agree: scooter 2x speed, Explore leaves the Market, Map
  opens the world map, Collect picks up eggs at piles, the soy case opens
  at the counter after the opening fight. The Dodge lesson (combat dodge)
  and the completion card (Dodge rides the scooter in the world) are
  context-scoped and consistent.
- **QTE display (B) + legibility scaling (E) agree at 1/4/8/12.** The wire
  format is TITLE/ACTION/SECONDS/status in both the live and result
  branches: the result branch keeps the seconds line empty and puts the
  per-player outcomes on the fourth line, exactly where the live status
  sits. The cue path shows only live prompts (parts[1] must be a prompt
  action) and applies wrapStatus + cueTextSizeSp to the fourth line; the
  mash counts line ("P1 7/12") has the same pair shape and wraps the same
  way; non-matching shapes return unchanged by design. The HUD path wraps
  naturally and is untouched. A wire-format scare during this audit (a
  miscount suggesting the outcomes line would render with a "SECONDS"
  suffix) was resolved against the pinned test expectations
  (`cinematic_tests.cpp`): the format is correct, no defect.
- **Disc/ring shapes (E) + C2 gating agree.** bossDiscBoxes renders the
  shape distinction; the native.cpp loop applies the C2 skip before
  drawing; the Golden rematch disc stays a filled plate while available.
  The Bellringer zones (C) and the generic stateRings (E) are separate
  geometry in the same draw path and do not conflict.
- **Liberation lines (D) + walk-up speakers (C) agree.** 38 liberation
  lines in spot-table order, no boss names (Vera's "the chicken" is the
  public opening story, the same story knowledge the guide keeps);
  walkupAreaLiberated derives from the boss-prompt area mapping and is
  pinned boss by boss, so a moved trigger breaks the test.
- **Modal ownership doc matches implementation.** `docs/modal-ownership.md`
  states the retry confirm rule; `retryArmed` in progression.h arms on the
  first Confirm edge, fires on the second after release, and clears on
  requireRelease, openCounter, beginExploration, and the defeat
  forced-outside, exactly as documented. The festival any-player-leave
  rule matches the A16 dodge close.
- **No integration defects found.** Batch F made no production change. The
  only Batch F push is documentation (this report, the device checklist,
  the DECISIONS.md entry, and the queue-doc end-state updates).

## Acceptance areas (brief section 10), evidence mapping

| Area | Coverage |
|---|---|
| 1. First-hour fresh state | arrival, opening, moves_tutorial, exploration_guide suites; scripted routes through real Session transitions. |
| 2. Opening victory/defeat | boss_flow, arena, geno, post_fight_retry, checkpoint suites. |
| 3. Exploration to restaurant return | restaurant, session_integration, world_systems suites. |
| 4. Dialogue completion/exit | dialogue, narrative, story, debate, festival, customer suites; modal close matrix re-verified in code. |
| 5. Map routes + objective agreement | world_map, qf_map_navigation, exploration_guide suites; A9-1 (routes ignore guards) stays a Boss decision. |
| 6. District travel | seamless_gate, street_connectivity, world, tether suites. |
| 7. NPC first/return visits | npc_memory, walkup_speakers, worcester_npcs, southbridge_npcs suites. |
| 8. Save/Continue across world changes | save_migration, save_progression, save_integrity, checkpoint, qf_save_fuzz, profile_routing suites. |
| 9. Controller disconnect during dialogue/travel | qte disconnect suspension, cooking handoff, map owner disconnect, retry-arm disconnect, mid-elevator and mid-meal disconnect routes in session_integration, walker freeze in world_tests. EXCEPT the degenerate all-players-disconnected modal case, which is untested (residual). |
| 10. Accessible prompts/readable status | qf_accessibility, boss_disc, exploration_guide, companion_label, display_scaling suites; PromptLabels Java checks on the PC gate. Device legibility (D3/D21) still owed. |

## Evidence levels

- **HOST_VERIFIED:** all 196 suites on the VM host gate; the full
  cross-batch trace audit above; every batch's targeted suites.
- **PC-gate (PS5Killer, ANDROID_BUILD_VERIFIED for compile only):** the
  full-package Java compile gate passed at SB1, SB2, SB4b, and SB5;
  haptic-router checks (246306), pause-navigation (286), java-checks
  (HudText/MenuControls/RenderBudget), and PromptLabels checks passed on
  the PC; NDK 29 `-fsyntax-only` checks passed for the native.cpp
  translation unit at SC2, SC3, Batch D, and SB2/SB5 (syntax-only: proves
  the TU compiles, nothing about device behavior).
- **UNVERIFIED on device:** everything in FEEL_ALIVE_DEVICE_CHECKLIST.md.
  No Pixel verification was performed by any batch in this operation.
  No emulator verification was performed (emulator Layer 2 still owed).
  The MSVC gate is not runnable by muse-build.
- **BLOCKED:** none for host/PC work. Device work is blocked on Boss's
  hand (build + install + playtest) and the RT_2 signing key, which moves
  PC-to-PC by Boss's hand only.

## Residual issues

1. Technocopia interior rendering gap: players, roster NPCs, and
   pedestrians are not drawn indoors (walk-up speakers are). Pre-existing,
   recorded at SC1. Routing (fix batch vs Batch E scope) still unanswered.
2. Degenerate all-players-disconnected modal case: untested, needs a
   reconnect to resolve. Fixing it is a subsystem change, not polish.
3. A31 audio cue mute: not in scope, unimplemented. Cues have no
   mute/volume control; music mute covers music only. Interacts with the
   C4 voice decisions.
4. A34 hint persistence: hints re-show after Continue (session-local
   flags). Fix needs a save-record change; refused by the operation's
   bounds. Documented as a proposed schema change only.
5. A9-1: map routes ignore guards. Deferred Boss decision, unchanged.
6. Touch gap: Guard/Charge/Aim have no touch path (pre-existing, C8). The
   tutorial says so plainly and stays skippable; no touch player is
   soft-locked.
7. Reload +N renders in the HUD row, not as a 3D label over the player's
   head. The audit allowed either; the HUD row is what shipped.
8. Vance stands exactly on Bram's chat spot (Canal 3,2); Mara stands 0.4
   from the cook chat spot (Market 0,-2.4). The ring resolution (chat wins
   inside its small disc, NPC wins in the ring) stands; moving authored
   NPC positions needs Boss's word.
9. The 25-NPC merge interaction with the seamless merge and this operation
   is unassessed; the integrated tree was never merged.
10. WORK_QUEUE.md / STATUS.md / HANDOFF.md carried stale Day 1 content;
    Batch F prepended end-state notices. A full rewrite of those files is
    still owed by whoever owns the next operation's bookkeeping.
11. M-2 mash tuning (12 presses / 90 ticks) held pending device feel.
12. Stage H-virtual doc "IMPLEMENTED_UNVERIFIED" staleness and the
    cfbe49fd v0.1.13 thermal acceptance remain open from before this
    operation.

## Open decisions for Boss (complete list)

- **C4 voice choices (BLOCKING ALL voice work):** on-device TTS vs
  prerecorded audio, mute/volume interaction with cues and music, mid-line
  advance behavior, voicing order. Offline-first rules out cloud TTS. No
  voice work was done in this operation; nothing assumes a voice approach.
- **A3/C1 controller cat-menu route:** the text fix shipped; the route
  itself needs a Boss call + device verification (checklist D18).
- **H4 torn-commit re-grant:** roster + campaign survive a torn commit,
  credit log lost, replay re-grants to 2 completions. Needs a Boss
  save-format decision.
- **A9-1 map routes vs guards:** route semantics change, deferred.
- **Technocopia interior rendering gap routing:** fix batch vs Batch E
  scope, still unanswered.
- **A31 audio cue mute:** separate cues mute/volume control, unscoped.
- **A34 schema change:** hint-persistence record, refused by bounds until
  Boss approves a record design.
- **Vance/Bram + Mara/cook position overlaps:** moving authored NPC
  positions is a design change needing Boss's word.
- **C8 touch-only play scope:** whether touch-only is a supported mode,
  undecided; affects the Guard/Charge/Aim touch gap and QTE touch scope.
- **Template-5 rename:** provisional name "Noor"; Boss rename owed.
- **Medicinal Bowl (quest 9):** does the medical-story exclusion stand, or
  is quest 9 (already authored as data) a narrow exception?
- **G3 controller-dodge vs touch-close canonical choice:** modal matrix
  verified; the canonical choice is Boss's where it applies.
- **Leave destination (M2), per-visit farming (L5), quest-7 recovery:**
  open from before this operation, unchanged.
- **Canal locks 49 vs 48:** repo/marker say 49, the visual guide PDF says
  NPS reports 48. Fact decision open; the marker was not changed.
- **APK size budget:** textures will push past the ~5 MB target; budget
  owed (matters to the queued Anime Worcester operation).
- **Della/Ilya/Anselm first-slice route:** RTNPC v3 migration vs walk-up
  speakers; save route pending Boss.
- **World.md first-slice and Ramen Time space kind pick:** open from
  before this operation, unchanged.

## Operation close

Operation Make Worcester Feel Alive is closed pending Boss's device pass
(checklist above) and the C4 answers. Batch F starts no next initiative:
Operation Anime Worcester is queued and dispatched separately by the
parent, as is the C++ engine performance work (adjacent-district rebuild
and shadow-upload duplication findings). The next writer re-verifies HEAD
and the gate expectation before starting; the suite count grows with valid
new suites and is never hardcoded as eternal.
