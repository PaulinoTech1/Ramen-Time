# The reading voice (C4)

One on-device reading voice for all game text. Boss decision
2026-11-14: on-device TTS, the same voice for everything. No network,
no cloud voices, no downloads: the voice is the device's own
text-to-speech engine, and a missing engine leaves the game silent
and fully playable.

## Principle

CURRENT SCOPE (Boss play-test feedback 2026-11-16, audio depth
pass 3 re-verified against speakableText): the native voice speaks
character dialogue only: fortune scene text, Coach and Practice
Rooster coaching, Geno scenes, chat lines, winter dialogue,
speaker ambient lines, counter dialogue, and opening dialogue.
Menus, shops, builder, cooking, challenge, QTE commands, other
tutorial prompts, map, guide prompts, arrival banners, opening
narration, and fight results are silent. The all-surfaces
derivation below is the pre-2026-11-16 behavior, kept in code as
speakableTextAllSurfaces for correspondence tests; the surface
list under "What each surface speaks" describes that older
derivation except where it names dialogue. The Java pause menu
still speaks its selection, rows, and headings, always whole in
the narrator voice: UI labels are never character-voiced or
stripped. Per-character pitch/rate variation shipped after this
document was written and defaults ON (Settings "Character
voices"); that sits against the C4 same-voice decision above and
is recorded for Boss (PR #84), not silently settled here.

Dialogue and prompts are spoken; status is never spoken. Status
lines (HP, clock, tether, fullness/tickets/tray, QTE countdowns and
per-player status, per-player cursors, static hints, the repeated cat
safety notice) change constantly or repeat identically, so speaking
them would chatter or dump. What speaks: dialogue lines, exploration
prompts, tutorial lessons, QTE commands, modal headings and the
selected option, fight-result headings, and the pause-menu selection.

Delta only: a menu speaks its heading plus the current selection
when it opens, and only the newly selected option when the choice
moves, never the full option list. Option groups speak the selected
line bare; the queue speaks only the lines that changed between
consecutive derivations, so a move re-speaks one line. Multi-cursor
menus speak headings and static content only, because there is no
single focus to name; a group with several cursors speaks each
marked line.

Travel speaks the arrival area name once on entry and nothing
about places passed: gate prompts and map route intermediates stay
silent, and the arrival banner speaks its area-name line only.

The voice runs at 1.05x (`VoicePolicy.SPEECH_RATE`, one named
constant): the 1.0x engine default read too slowly in playthrough,
and a slow re-read of a whole page is what made menu chatter
unbearable. Same voice, same pitch, same toggle/mute gating.

## Architecture

Two speak paths feed one speaker:

- Native surfaces: a pure derivation `speakableText(session,
  presence)` (gameplay/voice_text.h) answers what the player is
  reading each rendered frame. `GameActivity::frame()` refreshes the
  transient `VoiceQueue` (gameplay/voice_queue.h) once per frame
  after the step loop, including steps=0 pause renders, so a
  presence change during a pause is observed. The queue tracks the
  full derivation for change detection but speaks only the changed
  lines between consecutive derivations (the delta); the first
  announcement after silence speaks whole. The Java poll reads
  the queue through the additive JNI getter `voiceEvent()`, which
  returns the packed event atomically under the arena mutex.
- Pause menu: the menu is Java-composed, so its speakable is derived
  on the Java side by `VoicePolicy.pauseSpeakable()` from the
  composed menu text, in `showHud()`, the choke point every pause
  state change funnels through. The derivation is line surgery on
  the display text, never duplicated literals, exactly like the
  native `voiceShapeModalText`.

Both paths speak through the one `VoiceSpeaker` (TextToSpeech
wrapper, main-thread-owned like MusicController). The speaker owns
the engine; `VoicePolicy` (pure, no Android APIs) owns the gating
decisions and the text shaping. Errors yield silence, like the other
audio owners: gameplay never depends on the voice.

## Priority

The native derivation mirrors the display branches (the
GameActivity HUD else-if chain plus the restaurantText JNI
composition):

1. Pressure challenge
2. Cooking
3. Bowl builder
4. Soy case
5. Fortune
6. QTE overlay (Geno-gated: the Geno-armed prompt is spoken by the
   Geno branch as its own control line)
7. Tutorial
8. Map summary, only while exploring (a map opened over dialogue
   does not silence the story; a map under a modal loses to the
   modal)
9. The in-world chain: Geno, chat, winter, ambient, guide prompts
10. Counter (cat panel alone when the cat menu is open, else
    customer / festival / story panel, else restaurant plus story
    observe prompt plus cat preview; hospital and quest text append
    whenever the counter is open and the cat menu is closed)
11. Opening
12. Fight result

While paused, the pause menu owns the voice: the native poll is
gated off, and the pause speakable speaks instead. The native queue
keeps refreshing during the pause, so a change during the pause
(a disconnect) speaks on resume. Every branch reuses the display's
own predicates and component functions, so the voice cannot drift
from the screen: where the speakable differs from the display text
it is strictly a subset (plus the "Moment X of 6" normalization),
pinned by correspondence tests.

## What each surface speaks

- World / guide: objective, boss prompts, selection line, talk,
  chat, walk-up prompts, first-time hints, the retreat line.
  Nearby profiles, the clock, the tether, the area detail, and
  the gate prompts stay silent. Gate prompts name the place
  beyond the gate and appear whenever a walker passes a gate;
  travel speaks the arrival name once instead.
- Arrival: the arrival banner speaks the area name only. The
  objective/arrival line under the name stays silent. Other
  ambient banners (talk lines, boss lines, victory lines) speak
  verbatim.
- Opening: arrival pages, walking directions, entrance beats,
  dialogue lines with the selected option only, response lines.
  The read-gate footer and the "Order so far" line stay silent.
- Chat: the bubble line verbatim. Headers, tone tags, glyphs, and
  continue hints stay silent.
- Winter: title, moment position, node title and text, the
  selected choice, the completion line; when no moment is
  playing, the table line and the availability line. The calendar
  preamble, the continue footer, and the safety notice stay silent.
  The unselected choice never speaks.
- QTE: title plus command only. Countdowns and per-player status
  stay silent.
- Tutorial: the lesson text verbatim.
- Pressure challenge: title, flavor, the cursor parameter, the
  last-run line, the hint. Adjusting a parameter changes its
  value line, so new values speak as feedback; the other
  parameters stay silent until the cursor reaches them.
- Cooking: all 6 stages (headings, instructions, the selected
  option, order hint, head cook, entry lines, handoff, grade,
  scores, serve prompt). The live Heat meter line is dropped; a
  static "Band min-max" line speaks at the Heat stage, and the
  speakable is frozen across live temperature values. Heat-threshold
  announcements are future work.
- Bowl builder / soy case: heading plus one notice line per present
  player with a live notice. Per-player sections, cursors, and stats
  stay silent as multi-cursor status.
- Cat: menu closed, the preview line verbatim; menu open, the
  header, temperament/activity without hunger, the adopter line,
  the BLOCKED feeding-rule line, and per-player result lines. The
  safety notice, trust lines, multi-cursor actions, and control
  footer stay silent.
- Restaurant: counter name plus "prices in noodle tickets", the
  cook greeting, the menu line, per-player result lines.
  Fullness/tickets/tray, per-player cursors, and the address/phone
  header tail stay silent.
- Map: "WORLD MAP", the current area, and the destination name
  when a route exists. The route intermediates and the walk/scooter
  times stay silent: they are places passed. The weather line, area
  list, boss lines, cross-streets, and historical text stay silent.
- Fight result: the result heading plus the progress text minus its
  first line. Mid-fight is silent.
- Fortune: the scene title and text.
- Pause menu: the selection only (the entry name, or the armed
  restart confirm prompt). Re-speaking all nine entries on every
  move would chatter; the player learns the list by moving through
  it. Settings speaks the selected row with its value, so a changed
  value speaks as feedback; the Cast Gameplay explanation speaks
  with its row. The character panel speaks its heading only (the
  sheet is pure status). The quest journal speaks its heading plus
  the progress summary. Controller options speak the heading plus
  the rebind note. Place, weather, and the control footer stay
  silent as status and static hints.

## Toggle and mute semantics

PROPOSED DEFAULTS, implemented as proposed and awaiting Boss
correction (easy to flip; the decision itself is recorded in
DECISIONS.md):

1. The voice honors the music mute AND has its own toggle,
   defaulting to ON, surfacing as Settings row 4 "Reading voice:
   ON/OFF". The toggle lives in the "voice-settings" prefs file
   (`enabled`, default true), NEVER in the checkpoint save format.
2. Advancing mid-line interrupts the current utterance and starts
   the next. This falls out of the queue: advancing changes the
   line, the sequence bumps, and Java uses QUEUE_FLUSH.

Speech stops on: content change (the derivation changes: area
change, fight start, disconnect via the presence mask), pause
(togglePause and onPause stop), mute (the music button applies the
mute to the speaker at once; the poll re-syncs it on every voice
event), and toggle-off. Re-enabling does not replay the current
line: the next new line speaks. Queueing is one utterance at a
time, at 1.05x rate, with the engine default voice (per-character
pitch/rate variation applies when Character voices is on).
Utterances that arrive before the engine finishes initializing are
held as ONE pending utterance (the latest wins); if the engine
never initializes, the pending utterance is dropped on close.
There is no music ducking while speaking (music at 0.25 volume
plus speech is acceptable v1, recorded as future work).

## Text shaping

Two shaping stages, in order on the native path:
`HudText.readable()` resolves {placeholders} to the player's real
button labels, then `VoicePolicy.clean()` strips tone tags, color
codes, line-start markers and indents, converts separators
(" | ", middot, em dash, route arrows " -> " to " to ", breadcrumb
" > " to a pause), expands P1-P12 to "Player N", strips leftover
placeholders to the word, drops emoji/dingbats, and collapses
whitespace (single newlines kept as pauses). The pause path applies
clean() only: pause text carries no placeholders (button labels are
already resolved). Display text is never modified; shaping copies
for the ear only.

The native `voiceShapeModalText` filter shapes modal display text
for speech: it drops control footers, the live Heat meter line, and
empty lines; strips the hint suffix from "STAGE " and "PRESSURE
CHALLENGE" headings; drops the cat safety notice when asked; and
turns option groups into their marked lines only (the cursor is the
selection, so unmarked options never speak), while a group with no
marker speaks whole as static content. Dash-list lines are not
options and stay verbatim.

## JNI boundary

One additive getter: `voiceEvent()` returns
"<sequence>\n<stopSequence>\n<text>", packed atomically under the
arena mutex. The JNI 156/139 controller frame contract is untouched.
The `<text>` is the queue's spoken utterance: the whole derivation
on an open or a surface change, only the changed lines when the
derivation shares lines with the previous one. The Java poll claims
the sequence/stop pair on the GL thread so
each event queues once, and applies mute/stop/speak on the UI
thread at HUD cadence (a change flag or every 10th frame).
Malformed events are ignored entirely (the poll keeps its last-seen
values). Sequence 0 always pairs with empty text; the first
announcement bumps to 1. The queue is transient Session state,
never saved: a Continue re-derives from the restored session on
the next frame, so no stale utterance can survive a load.

## Deliberate boundaries

- Lobby and character-select text is Java-composed and out of scope
  for this milestone; it needs a Java-side speak path later.
- The MainActivity legacy path has no voice.
- The full quest journal and the full character sheet are not read
  aloud (no cursor anchors them; the journal is a monster dump and
  the sheet is status). Reading them aloud is future work needing
  a cursor.
- Heat-threshold announcements and music ducking are future
  work, not part of this milestone.
- The voice never speaks boss names for undiscovered bosses: it
  reuses the display's own C2-gated derivations.

## Verification

- tests/voice_tests.cpp: queue semantics, the changed-lines
  delta (menu nav speaks the selection alone, prompt appearance
  speaks the new line, pure deletion falls back to whole),
  derivation correspondence per branch, priority, no-chatter
  stability (3600 idle ticks, the QTE countdown), advance-interrupt,
  modal churn x100, presence masking including garbage bits,
  12-player presence, fresh-Session restart, presence change during
  a pause render, gate-prompt silence, arrival-name-only banners,
  destination-only map routes, and a scripted playthrough.
- tests/java/VoicePolicyChecks.java: the parse/clean/gating
  contracts, the 1.05x speech-rate constant, the pause-menu
  derivation for every panel, and a consecutive nav sequence
  speaking exactly one line per step, run on a plain JVM via
  tests/run-java-checks.cmd.
- The Java compile gate (real android.jar) and the NDK syntax
  check run on PS5Killer per batch; the host gate holds
  HOST_BENCH_CHECKSUM=3521 throughout.

## Device evidence still owed

- TTS engine presence on the Pixel, and audibility of dialogue,
  guide, QTE, tutorial, and fight-result speech.
- Speech rate: lines read at 1.05x, still intelligible, no
  clipping at utterance starts.
- Menu delta: moving a choice in the cooking, challenge, counter,
  story, festival, and opening menus speaks only the newly
  selected option, never the page; opening a menu speaks its
  heading plus the current selection once.
- Travel limit: walking past gates speaks nothing about the
  places beyond them; entering an area speaks the area name
  once; traveling with the map open speaks the current area on
  arrival and the destination, never the route intermediates.
- Interrupt behavior on advance (the new line cuts in).
- Toggle plus mute interaction on every surface: silent when
  muted, silent when toggled off, speaks when both allow; muting
  mid-utterance stops speech at once, including while paused.
- Behavior with no TTS engine (silence, no crash).
- Speech stopping on pause, and the pause menu speaking the
  selection on move, panel open, settings change, and the armed
  restart confirm; a disconnect during a pause speaks the new
  content on resume, never over the menu.
- The Settings row 4 toggle rendering and activating, including
  the "Reading voice: ON" confirmation when re-enabled.
- Modal silence rules: open counter/cooking modals speak nothing
  from underneath; no re-speak while the Heat meter moves;
  safety-notice silence on the story pages that display it.
- Speech on each separate modal (challenge parameter changes
  speaking as feedback, cooking stages, builder/soy notices),
  counter panel speech and priority (cat alone, customer/festival/
  story over restaurant, hospital appends), and map summary speech
  with and without a route.
