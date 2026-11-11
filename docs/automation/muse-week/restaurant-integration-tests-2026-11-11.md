# Restaurant Integration Tests — Day 2 task 9 (2026-11-11)

Cross-restaurant integration tests in `tests/session_integration_tests.cpp` (206 → 262 checks, +56). No new suite was added; all five blocks extend the existing session-integration suite, so the gate stays at 170 and no CMakeLists.txt / verify-gameplay.ps1 / build-and-test.sh changes were needed. No gameplay code was modified and no defect was found; every new check passed on the first run. No push (parent runs the full regression).

## What was tested

All five blocks run in a single `Session` each, using the established `exploreIn` setup and the `idle()` input helper. Presence 15 means all four players; presence 1 or 3 is used for the disconnect block.

### 1. Cross-restaurant flow (Steam Lantern → Miss Ramen, one shared Diner)
- Open the Market counter, order an Ajitama (1 ticket), dodge out (past the 60-tick minimum). The carried bowl and the spent ticket survive the leave.
- Travel to Southbridge Street (area set directly; gate travel is covered by other tests). The tour is pre-completed (covered in the existing Miss Ramen block); Square opens the ordering menu directly.
- Order the #812 (4 tickets) from the shared purse. The combined tray holds the Ajitama (Steam Lantern) and the #812 (Miss Ramen) — 2 bowls, tickets 8 → 3.
- Eat the #812 (+35 fullness). The Steam Lantern Ajitama stays on the tray.
- Leave via the Leave cursor (cursor 6), not dodge — both leave paths are exercised across the two restaurants. The carried Ajitama and the spent tickets survive.

### 2. Save/reload across both restaurants
- Visit both restaurants via the real ordering paths (Ajitama at the counter, #812 at Miss Ramen), leave both via dodge, then save RTMEAL 3, RTMISSRAMEN 1, and RTMISSIN 1.
- Reload into a fresh Session: the tray holds both bowls, tickets and fullness match, both Miss Ramen sequences stay complete, the menu starts closed.
- Revisit the Steam Lantern counter after reload: the tray is still there; eating the reloaded Ajitama adds 8 fullness.
- Revisit Miss Ramen after reload: Square opens the menu directly (no tour replay, `interactionsThisVisit` still 5) and the #812 is still on the tray.

### 3. Mabel rewards-once across save/reload
- Clarified order (Chintan + Shio), serve a matching bowl (overall 95): 25 XP paid once, `orderState` becomes 3.
- Serve the same matching bowl again in the same session: no more XP.
- Save RTCUST 1, reload into a fresh Session: `orderState` stays 3; serving again pays no XP.
- A mismatched serve (right broth, wrong tare) on a fresh order pays no XP and does not satisfy the order.

### 4. Dodge leave mid-order at the counter preserves state
- Order an Ajitama, dodge out before eating, re-enter: the bowl and the spent ticket are exactly where they were.
- Order a second Ajitama after re-entering, then eat one: the counter is fully functional after the dodge leave (tray 2 → 1, fullness +8).

### 5. Controller disconnect mid-meal does not strand the session
- Two players present at the counter. Player 0 orders. Player 1 disconnects (presence drops to 1): the counter stays open, player 0 keeps ordering, player 1's tickets and tray are untouched.
- Player 1 reconnects and orders on their own tray; player 0's tray is untouched by the reconnect.
- Miss Ramen: with player 1 disconnected, player 0 still leaves the ordering menu cleanly with dodge and no phantom order appears.

## Test results (all pass, run 2026-11-11, -j 2)
| Suite | Result |
|---|---|
| session_integration_tests | PASS, 262 checks (was 206) |
| restaurant_tests | PASS, 1,013,887 checks |
| counter_input_tests | PASS, 23 checks |
| miss_ramen_interior_tests | PASS, 80 checks |
| miss_ramen_exterior_tests | PASS, 46 checks |
| cooking_tests | PASS, 141 checks |
| bowl_builder_tests | PASS, 96 checks |
| customer_tests | PASS, 72 checks |

The full regression was NOT run (parent's job).

## Defects found
None. No gameplay code was changed.

## Gaps left open
- **June has no talk interaction.** The menu gives her a cook line but there is no June NPC or dialogue (audit gap 5). A full June talk target is a separate task; there is no staff interaction at Miss Ramen to test.
- **Miss Ramen bowls are not rendered as 3D tray props.** Carried Miss Ramen bowls are invisible in the 3D view (visual work, Day 5). The tray state is verified by data, not by rendering.
- **Gate travel between the restaurants is not exercised here.** The cross-restaurant block moves areas directly (the `exploreIn` pattern); walking the Market → Portland Street → Southbridge Street gates is covered by other tests.
- **All-players-disconnected is not tested.** The disconnect block covers one of two players leaving; the degenerate case where every player disconnects mid-order (menu open, nobody present to close it) is untested and would need a reconnect to resolve.
- **G2 and G3 untouched.** Touch dodge still does not close the cat menu / story modal / festival (G2), and controller dodge at the counter still opens the cat menu instead of leaving (G3). G3 needs Boss's decision.
