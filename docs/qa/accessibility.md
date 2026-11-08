# Quality Fortress: Accessibility

Accessibility is a functional requirement, tested rather than assumed.

## What the host audit covers

- **Text content (PASS):** Bowl Builder state is carried by words, not color
  alone: Equipped / Cannot equip (reason) / No free slot / Would exceed the
  bowl's capacity / mastery tier names / synergy names / Slots n/m and
  Capacity n/m as numbers. Verified by qf_accessibility.
- **Selection marker (PASS):** the pause menu marks its selection with `>> `
  plus bold yellow. The marker is the non-color channel. Verified by the
  runner's static audit of GameActivity.java.
- **Color independence (PARTIAL):** HUD text and Bowl Builder text do not
  depend on color alone. Boss telegraphs, health bars, poison indicators,
  and Mooncake's optical interaction still need a device-side audit with
  protanopia / deuteranopia / tritanopia simulations. Not asserted here.

## Open findings

- **P2, text scaling: CLOSED IN CODE (DM-01 defect fixes, D11).** The HUD
  text size now comes from a user setting (GameActivity `uiScale`,
  14/16/20sp, persisted in the "display" prefs, cycled from the Display
  settings panel). The runner's static audit tracks the
  `uiScaleTextSize()` / `cycleUiScale()` implementation, and
  qf_accessibility verifies reduced-motion camera behavior behaviorally.
  Device verification of the setting is still owed
  (IMPLEMENTED_UNVERIFIED).
- **Device-only (BLOCKED):** touch-target sizes (aim 48dp, larger for
  critical combat controls), 2-player and 4-player HUD legibility, long
  dialogue scrolling, reduced-motion behavior during boss attacks / camera
  zooms / weather / black-hole / steam, photosensitivity review of electric
  effects and Susano stage transitions, QTE timing assistance, audio
  alternatives for sound-dependent mechanics (Bellringer especially: audio
  must never be the only cue).

## Rules for future work

- Never communicate critical information with red/green alone. Add shape,
  symbol, label, pattern, position, or animation.
- Reduced motion must reduce motion, not just disable a label.
- Every QTE needs an explicit assistance path (extended timing, simplified
  input) that does not silently change difficulty.
- Do not require both touch and controller for any ordinary action.
