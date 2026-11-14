# Modal ownership rules (Feel Alive A28, Batch E)

Single-screen co-op means every modal is shared. The rule is not "every
modal has an owner": it is "a stray press must never cost the party."
Each modal below states its rule and why. Assessed 2026-11-14 on the
Batch E tree; the only code change in the assessment is the post-fight
retry confirm step.

## Rules

- Counter (restaurant.h): per-player cursors. Each player acts on their
  own cursor; no shared state to strand. GOOD, unchanged.
- Cooking (cooking.h): one head cook plus a visible handoff ("Handoff:
  P# takes over the pot."). Ownership is explicit and transferable.
  GOOD, unchanged.
- Chats (conversations.h): the initiator is recorded; any player may
  continue the conversation. Advancing chat text costs nothing.
  First-input-wins, kept deliberately.
- QTE (qte.h): per-player targets with disconnect protection. GOOD,
  unchanged.
- Map: single owner (toggleMap records the opener). Flawed but owned;
  out of scope for this batch.
- Festival (festival.h): first-input-wins for nav, confirm, and Dodge.
  Kept: every action is flavor or reopenable (the Chicken choice is
  transient, tasting grants an ingredient, cooking hands off to the
  owned cooking modal), and "any player may leave" is the deliberate
  A16 rule. A stray press costs at most a reopen.
- Story choices (storyStep, story_quests.h): governed sessions gate
  the confirm to the host slot; navigation is first-edge from any
  player (anyone may point, only the host decides). Ungoverned
  sessions share the confirm, matching the opening-dialogue
  convention. Kept: inventing a host concept for ungoverned sessions
  is out of scope, and the common ungoverned case is solo play.
- Opening dialogue and arrival (opening.h): first-input-wins with the
  Batch B 90-tick read gate and queued confirm (A23). A press during
  the read window is queued, not applied, so the page stays readable
  for its minimum time. The read gate IS the confirm step here. Kept.
- Winter romance and customer narrative (winter_romance.h,
  narrative.h): first-input-wins with the kCounterMinTicks read gate.
  The stages are a linear acknowledgment, not a branching choice; the
  stage-0 selection sets one flavor flag (one line at page 2), and the
  epilogue is re-readable after completion. Kept.
- Miss Ramen ordering: one shared menu board, deliberate per
  miss-ramen-meal-wiring-2026-11-11.md ("one menu board"; the bowl
  goes on the confirming player's tray). Kept.
- Post-fight retry (Session::step, progression.h): TWO-PRESS CONFIRM
  STEP, changed in Batch E. Any player's stray Confirm used to
  restart the fight for the whole party. Now the first Confirm edge
  arms (the prompt changes to "Cross: retry the fight (press again to
  confirm)"), and a second edge after release starts the fight. Any
  player may confirm: the arm is party-visible, so there is no
  ownership to strand on a disconnect. Leaving the post-fight screen
  disarms: opening the counter, starting exploration, the defeat
  forced-outside, a new run, and any requireRelease. This mirrors the
  A2 pause-menu restart arming. The counter's own Fight Again action
  (per-player cursor) is unchanged.

## Residual

The degenerate all-players-disconnected case (a modal open with nobody
present to close it) is untested and would need a reconnect to resolve.
The disconnect block covers one player leaving only. Left open: fixing
it is a subsystem change, not a Batch E polish item. See
restaurant-integration-tests-2026-11-11.md, gaps left open.
