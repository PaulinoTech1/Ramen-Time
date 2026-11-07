# Pause Menu

The pause menu (Cinematic Combat and Visual Overhaul, M11, Section 29).
Functional entries only: every entry works, or it is omitted.

## Entries

| Entry | Action |
|---|---|
| Resume | Unpauses (the same as START). |
| Character | A read-only sheet for all four players: level, XP, unspent points, the seven attributes, the equipped bowl, the ingredient count, and the equipped techniques with their mastery tiers. |
| Bowl Builder | Opens the Bowl Builder modal and unpauses, so the player can use it. |
| Quest Journal | All 24 quests with their status (Undiscovered / Discovered / Active / Complete + ending) and the completed count. |
| Settings | The reduced-motion toggle (the cinematic camera setting from M5). Cross toggles it; the preference is saved immediately. |
| Controller Options | The current button mapping (from the configured controller buttons) and a note that rebinding happens in the controller lobby (the main menu). The entry also opens the controller lobby activity, where rebinding lives. |
| Return to Main Menu | Finishes the activity (back to the app's main menu / launcher). |

The **World Map** entry is OMITTED until the map exists (M12-M14 add it).
The directive's rule is that entries must be functional or omitted, and
a map entry with no map behind it would be a dead button.

## Navigation

- Gamepad: D-pad up/down moves the selection, Cross selects, Circle
  goes back (closes a panel, or exits when no panel is open). Square
  restarts the practice fight (as before); START toggles pause.
- Touch: the action bar gains seven MENU buttons (Resume, Character,
  Bowl Builder, Quests, Settings, Controllers, Exit), active only while
  paused. The action bar is already visible while paused.
- While a panel is open, Cross acts on the panel (Settings toggles
  reduced motion; the other panels close) and Circle closes the panel.

## Files

- `gameplay/pause_menu.h` — the entry list, `characterText(levels,
  loadouts, mastery)`, `questJournalText(quests)`.
- `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`
  — the menu state (`pauseSelection`, `pausePanel`), `pauseMenuText()`,
  `activatePauseEntry()`, `toggleReducedMotion()`, the showHud hook
  (the menu is appended to every HUD while paused), the paused
  dispatchKeyEvent branch, and the touch menu buttons.
- `app/src/main/cpp/native.cpp` — JNI `characterText`,
  `questJournalText`.
- Tests: `tests/pause_menu_tests.cpp` (17 checks).

## Known gaps

- Touch menu navigation is the action-bar buttons only; there is no
  touch D-pad for the menu (the gamepad D-pad is the primary path).
- The Settings panel holds only the reduced-motion toggle (the one
  setting that exists); there is no sound or graphics setting yet.
- The Controller Options panel shows the mapping and opens the lobby;
  rebinding itself stays in the lobby (where it already lives).
- All Java/JNI work is UNVERIFIED on device until Boss builds on the
  Pixel (the C++ text panels are host-tested).
