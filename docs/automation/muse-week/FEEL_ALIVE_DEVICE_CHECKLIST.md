# Feel Alive device verification checklist (Batch F)

Owner-facing checklist for the Sunday Pixel playtest. Every step needs a
build from main at or after `661fb23c` (Feel Alive Batch E SB5, gate 196/196,
HOST_BENCH_CHECKSUM=2629), signed with the RT_2 key (SHA-256 `8f69835b...9604`).
The build and install are Boss's hand in Android Studio: PS5Killer cannot sign
RT_2, and no install, uninstall, clear-data, or settings change happens
without Boss's word. Do not use screenshots from older builds as evidence for
any step below.

How to record results: for each step, note PASS / FAIL / NOT RUN, the build
SHA actually installed, and one line of what was observed. File the results in
`docs/automation/muse-week/DEVICE_RESULTS.md`.

D-numbers are the Batch A audit's device steps (2026-11-13), kept so results
stay comparable. F-numbers are new Batch B/C/D/E residuals. Steps marked
[PRE-EXISTING] predate this operation and are carried, not owned, by it.

## First hour and tutorial

- **F1. Full tutorial playthrough, controller.** New game, accept the moves
  offer (Dodge at the offer line). Play all 12 lessons through real inputs.
  PASS: every lesson completes on the real binding; the QTE practice prompt
  shows the big centered cue; the completion card names the map, explore,
  scooter, and pause bindings correctly for the connected controller; the
  opening fight starts normally after the card.
- **F2. Full tutorial playthrough, touch.** Same route, touch only. PASS:
  Move, Throw, Hit, Dodge, Pickup, Revive/Cure, and QTE lessons complete by
  touch; Guard, Charge, and Aim lessons say plainly they have no touch path
  and stay skippable; no lesson soft-locks a touch player.
- **F3. Tutorial skip paths.** Dodge through lessons; decline the offer
  (Confirm at the offer line); leave via the pause menu's Return to Main
  Menu. PASS: skipping never strands the player; declining starts lunch
  immediately; returning players are never forced through the tutorial.
- **F4. Geno lesson repeats.** Lose the opening fight twice. PASS: the full
  lesson plays once; the repeat is acknowledgeable immediately (no forced
  6.5s wait); the 30-tick neutral gate still blocks a held-button mash.
- **F5. Arrival pages.** New game, press Confirm during the first page's
  read window. PASS: the press is queued and advances the page when the
  90-tick gate opens; the page shows the wait honestly; no press is silently
  eaten.
- **F6. Entrance skip.** Controller: press Confirm during the 4s entrance.
  Touch: SKIP ARRIVAL. PASS: both skip; SKIP ARRIVAL and MARKET OPENING are
  hidden whenever they would do nothing; MARKET OPENING replay asks for
  confirmation.
- **F7. New Game confirmation.** Lobby, New Game. PASS: a confirmation
  dialog appears, defaulting to Cancel, on both the touch and controller
  paths; Cancel leaves the campaign untouched.
- **F8. Pause menu safety (D17).** Pause mid-fight. Press Square/Collect and
  Circle/Dodge at the pause root. PASS: no bare restart, no bare exit to the
  lobby; Restart fight is a labeled menu entry with a two-step arm; the
  touch RESTART FIGHT button asks for confirmation and hides when no
  restartable fight is paused.

## Combat feedback

- **F9. Hit feedback, regional bosses (D10).** Fight any regional boss.
  PASS: every egg connect plays the hit cue audibly, flashes the boss model,
  and rumbles the thrower's controller; feedback is not masked when damage
  lands on the same frame.
- **F10. Reload +N.** Pick up eggs in a fight, including at the cap.
  PASS: the HUD row shows the actual delta ("+N") for 60 ticks; a pickup at
  a full inventory shows +1 or nothing honestly, never a fixed +3. NOTE: the
  display is in the HUD row, not a 3D label over the player's head.
- **F11. QTE feel and mash tuning (D4).** Run QTE prompts including the
  black-hole mash. PASS: windows feel fair on real controllers; 12 presses
  in 90 ticks is achievable; the massive centered cue names the exact
  button; per-player pressed/not-pressed status is visible for every prompt
  type, not just mash; the result names who was SAFE and who was HIT.
- **F12. QTE legibility at 1/4/8/12 (D21, D3).** Run group QTEs at each
  player count. PASS: the status line wraps 4 players per line; cue text
  scales (30/24/20sp) so all lines fit the 350x180dp cue; 12-player fight
  rows, counter text, and QTE status stay readable at phone size.
- **F13. Retry confirm feel.** Lose a fight; press Confirm once, then again;
  hold Confirm. PASS: the first edge arms (prompt reads "press again to
  confirm"), the second edge after release restarts, holding never
  restarts; any player may confirm; opening the counter or exploring
  disarms.
- **F14. Discs and telegraph rings (D2, D23).** Stand at boss spots before
  and after beating them; fight a regional boss through telegraph and
  execute. PASS: a challengeable spot is one filled plate, a beaten spot a
  hollow frame, distinguishable in grayscale and without red/green
  distinction; telegraph shows one ring at 1.5, execute adds a second inner
  ring at 1.0; no pulsing.
- **F15. Bellringer zones (D5).** Fight the Bellringer. PASS: the expanding
  wave ring, the silence zone, and the floor pattern are all visible at
  their true sim positions and radii; the decorative tower rings no longer
  mislead; the fight's core mechanic is readable from the picture alone.
- **F16. Photosensitivity (D11).** Electric effects, Susano transitions,
  weather, steam, black-hole effects, with reduced motion on and off.
  PASS: no uncomfortable flashing pattern; reduced motion suppresses shake,
  damage flash, and camera motion as documented.

## Exploration, map, and travel

- **F17. District identity (D1).** Screenshot all 10 areas WITHOUT the name
  overlay. PASS: Market (4 marks) and Canal (4 marks) are now
  distinguishable from their surroundings; every district reads as itself
  from palette, marks, scene, and vista alone.
- **F18. Clock and stay-together lines.** Explore in co-op. PASS: the guide
  head shows "Day N, HH:MM" on every exploration screen; the standing line
  "Stay together: the party travels as one." is present; when a walker is
  clamped, the notice names the held player for 240 ticks.
- **F19. Retreat discoverability.** Explore outside the Market. PASS: the
  guide shows "Press Square (Collect) to return to the Market." (Technocopia lobby
  excluded); pressing Collect returns the party to the Market.
- **F20. NPC and chat prompts.** Walk near roster NPCs, Southbridge locals,
  walk-up speakers, and chat spots. PASS: a prompt names the talk target
  before the press; the prompt never lies about which press wins where a
  chat disc overlaps an NPC ring; Nearby profile lines appear in the guide.
- **F21. Chats on Confirm (D20).** Dodge and Collect near chat spots,
  including the cook spot at Market spawn. PASS: neither hijacks into a
  chat; Dodge mounts the scooter; chats open on Confirm only; the NPC CHAT
  touch button still works.
- **F22. Guarded-gate barrier.** Walk to a guarded gate. PASS: the gateway
  reads filled, not open (beam + stile + threshold bar, shape only, no
  boss name); the barrier appears exactly where travel refuses, and
  vanishes when the guard is beaten.
- **F23. Spoiler gating (C2).** Fresh campaign: explore every district
  before fighting. PASS: no boss name appears in the guide, prompts, floor
  discs, gate-guard prompts, or objective lines for an undiscovered boss;
  undiscovered spots show nothing (guide/discs) or generic wording
  ("challenge the boss here", "boss guarding this gate", "A seal holder
  waits in ..."); names appear only after the fight starts. Quest
  hints/journal content names targets by design and is exempt.
- **F24. Map behavior.** Open the map mid-fight (must not open); cycle
  destinations as a non-owner (must not cycle); disconnect the owner's
  controller with the map open; pick an unvisited destination. PASS: the
  map never hides a live fight; only the owner cycles; an ownerless map
  closes instead of stranding; an unvisited destination explains "No
  route: that district is unvisited." instead of silence.
- **F25. Neighbor drawing and travel feel (D6).** [PRE-EXISTING, seamless
  merge] Walk across gates; watch adjacent districts. PASS: neighbour
  tiling, marks, and vistas render correctly; no void past gates; frame
  pacing stays smooth.
- **D26. NDK gfx.h TU check.** [PRE-EXISTING, PC check, not device] The
  camera.h to world.h include TU check listed unverified in the merge doc.
  Run on PS5Killer, not the Pixel.

## NPCs, dialogue, and revisits

- **F26. Walk-up speakers.** Visit all 7 newly voiced areas; talk to
  speakers. PASS: all 38 speakers are visible in the 3D scene (including
  Technocopia interiors), talkable on Confirm, with distinct looks (shape
  and gear, never color alone); lines rotate 3 per speaker; no speaker
  blocks a walk lane, gate, or trigger.
- **F27. Liberation lines.** Liberate an area, then talk to its speakers.
  PASS: each speaker shows its liberation line once per session on the
  first talk in a liberated area, then the ordinary rotation resumes; no
  line names a boss; Market turns on the opening victory, Technocopia on
  the repaired controller, other areas on all trigger bosses defeated.
- **F28. Dev aftermath line.** Hear Vance's deflection, acknowledge it,
  return to Dev. PASS: Dev shows the aftermath line once, then the standard
  acknowledge protocol suppresses repeats; a new day re-arms both
  acknowledgements in order.
- **F29. Cook greeting.** Win the opening fight, return to the counter.
  PASS: the greeting says the regulars are still talking about the fight;
  the all-full branch no longer tells the player to go settle things with
  the chicken; the starving branch is unchanged.
- **F30. Festival and modal exits.** Open the festival; open the cat and
  story modals. PASS: Dodge/Back closes the festival (any player may
  leave); the touch DODGE/BACK button backs out of the cat and story
  modals exactly like the controller path.
- **F31. Companion label and Geno line.** Multiplayer with a non-adjacent
  second player (e.g. P1 + P5). PASS: companion lines name the real second
  present player, never a hardcoded PLAYER 2; Geno's leveling line names
  the real path, not unvisitable shops.
- **D18. C1 device verification.** [OWNER-GATED] Confirm on the Pixel that
  no controller path opens the cat menu, and that controller Dodge at the
  main counter closes the counter. This step is part of the C1 Boss call;
  do not improvise a route.

## Touch, lobby, and accessibility

- **F32. Lobby controller navigation (D19).** Controller only, no touch.
  PASS: D-pad up/down moves focus across all lobby buttons with a visible
  gold focus tint; Confirm activates; Dodge closes the settings panel;
  D-pad left/right cycles the own slot's character; the heading documents
  the controls.
- **F33. Touch targets (D12).** Tap the HUD pause control in and out of
  combat, and the world pause button. PASS: both are 48dp tall and reliably
  tappable; menu and counter bar buttons remain 48dp.
- **F34. Locked buttons and touch line.** Fresh touch playthrough. PASS:
  discovery-locked action-bar buttons stay visible but greyed and disabled,
  with reason lines grouped by discovery bit; the HUD shows the
  touch-controls line ("Tap right side: throw eggs" or equivalent); the
  Antidote button matches bar styling.
- **F35. Save feedback.** Background the game; restore with a rejected
  record if one can be staged. PASS: a "Saved." toast appears on pause/exit
  (or a failure notice naming the problem); restore rejections surface as
  "Save notices" in the HUD naming the subsystem, never silent.
- **F36. Counter refusal reason.** Press RAMEN COUNTER where it must refuse
  (outside the Market, mid-fight, soy shop open). PASS: a reason line
  appears, matching the explore/cat refusal pattern; the button never
  fails silently.
- **F37. Text scaling (D13).** UI Scale 14/16/20sp. PASS: critical text
  stays readable at every scale; no layout breaks.
- **F38. Reduced-motion coverage (D14).** Reduced motion on: camera, shake,
  damage flash, weather/steam effects. PASS: shake disabled, damage flash
  suppressed, camera locked; effect coverage matches the accessibility doc.
- **F39. Map button identity (D15).** With a DualSense in hand, find which
  physical button the default Map binding (BUTTON_1) is. PASS: the physical
  button is identified and recorded; the guide tip names it intelligibly.
- **F40. Remap-aware labels.** Remap Confirm, Dodge, Collect, and Map;
  visit the opening, pause menu, counter, festival, and guide. PASS: every
  surface renders the live binding (or a touch variant for touch-only
  players); no stale literal names a button the player no longer has.

## Full-game and hardware acceptance [PRE-EXISTING]

- **D22. Fourteen seals / Golden rematch / Convergence / Domain / Susano
  device playtest**, plus renderer frame times and thermal acceptance over
  a representative session. PASS: the full campaign arc plays end to end on
  the Pixel at the 30 FPS floor without thermal throttling failures.
- **D7. MSVC gate + 4 new.cmd runners.** [NOT RUNNABLE by muse-build; the
  MSVC toolchain lives in Grok's PS5Killer profile.] Recorded, not owed by
  this operation.
- **D8. Emulator Layer 2 (Stage H).** Needs the emulator up, an RT_2 build
  installed, and Boss's word. Not run.
- **D9. Physical Stage H.** Hub enumeration, power delivery, per-model
  quirks, real latency/feel, actual rumble motors. The virtual suite proves
  only above the USB layer. Not run.
- **D24. QF matrix combos (M15-36).** Status NOT_STARTED in the M15 doc.
  Not run.
- **D25. 25-NPC merge interaction.** The 25-NPC integrated tree was never
  merged with main; its interaction with the seamless merge and this
  operation is unassessed. Not run.

## Known gaps this checklist does not close

- The Technocopia interior rendering gap: players, roster NPCs, and
  pedestrians are not drawn indoors (walk-up speakers are). Routing of the
  fix (fix batch vs Batch E scope) is still unanswered; do not treat a
  screenshot showing the gap as a new finding.
- The degenerate all-players-disconnected modal case is untested and needs
  a reconnect to resolve.
- C1 (controller cat-menu route), C4 (voice), H4 (torn-commit re-grant),
  A9-1 (map routes vs guards), A34 (hint persistence), touch-only play
  scope (C8), and the Vance/Bram + Mara/cook position overlaps all await
  Boss decisions and have no device step here beyond D18.
