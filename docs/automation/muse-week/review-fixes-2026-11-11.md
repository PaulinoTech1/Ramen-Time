# Review fixes — 2026-11-11

Boss's review (High confidence on all three) of the Miss Ramen work. All three fixed in the main clone (HEAD 27a213ab). No push (parent's job).

## Fix 1 — Tray capacity enforced across both restaurants (correctness, blocks RTMEAL v3)

The combined tray cap (6 bowls total) was enforced in `orderMiss` but NOT in `order`, so a player could fill the Miss Ramen tray and then keep ordering at the Steam Lantern past the cap.

- `gameplay/restaurant.h:73` — `order()` now checks `d.trayCount()+d.missTrayCount()>=kTrayCapacity`, matching `orderMiss()` at line 93.
- `gameplay/session.h:1096` — `counterMenuHint` "tray is full" now uses the combined count.
- `gameplay/session.h:1097` — `counterMenuHint` "food is on your tray" now uses the combined count.
- `validDiner` (restaurant.h:227-232) already enforced the combined cap on load (`trayCount()+missTrayCount()<=kTrayCapacity`); unchanged.

Regression test (tests/restaurant_tests.cpp, new block after the existing tray-capacity block): fills the tray with Miss Ramen bowls and verifies the Steam Lantern refuses with TrayFull and no charge; then the reverse (fill with Steam Lantern bowls, Miss Ramen refuses). Verified it fails before the fix and passes after: before the fix, `./build/restaurant_tests` aborted with "restaurant assertion failed: Steam Lantern refuses when the Miss Ramen tray is full"; after the fix, restaurant_tests passes (1,013,903 checks).

## Fix 2 — Controller Dodge leaves the Steam Lantern counter (P2 usability)

`app/src/main/java/com/ramentime/game/controllers/GameActivity.java:774` — controller Dodge at the counter with counterPanel==1 (main counter) sent `openCatRequested=true` (opened the cat menu) instead of the dodge input. Changed the else branch to `pending[p*11+6]=1`, so the dodge input reaches the C++ exit handler in restaurant.h (edge-triggered, 60-tick minimum). The counterPanel 2-4 branch (counterBackRequested) and the inSoy branch are unchanged. The cat menu remains accessible via the MARKET CAT touch button (GameActivity.java:503); no new controller mapping for the cat menu was added (separate UX decision).

**NOT host-verified.** GameActivity.java is Java, not host-compiled; no host test exercises it. This change needs an Android build and a device/emulator check (controller Dodge at the main counter must close the counter; Dodge at panels 2-4 must still request Back). No Android build was attempted (no SDK access from this VM for the home PC; the work PC is unreachable).

## Fix 3 — Miss Ramen first-visit pacing lock (P2 pacing)

First-time visitors had to work through 5 exterior + 5 interior beats, each with a 240-tick (4 s) active interval during which a Square press was ignored (interact() returned false while active), so roughly 40 s of mandatory pacing before reaching the menu.

- `gameplay/miss_ramen_exterior.h` — `interact()` no longer returns false while a beat is active. A press during an active beat advances to the next beat immediately (step and interaction counts increment, dialogueTicks resets to 240). The 240-tick timeout in `stepInteraction()` remains as a fallback for a player who never presses.
- `gameplay/miss_ramen_interior.h` — same change to `interact()`.
- Beat content, order, and the 5-beat structure are unchanged. No June talk interaction and no 3D interior were added (separate tasks).

Tests updated (the old tests explicitly asserted the ignored-press behavior):
- `tests/miss_ramen_exterior_tests.cpp` — the "second examine cannot start" check is now "a press during an active beat advances to the next beat" (step 1, interactionsThisVisit 2, totalInteractions 2); the 240-tick timeout fallback is still verified. Suite: 45 checks PASS (was 46; two checks became one).
- `tests/miss_ramen_interior_tests.cpp` — same update for the interior beats. Suite: 79 checks PASS (was 80).

## Verification (all pass, -j 2)

| Suite | Checks |
|---|---|
| restaurant_tests | 1,013,903 PASS (includes the new combined tray cap regression test) |
| counter_input_tests | 23 PASS |
| miss_ramen_interior_tests | 79 PASS |
| miss_ramen_exterior_tests | 45 PASS |
| session_integration_tests | 262 PASS |
| cooking_tests | 141 PASS |
| bowl_builder_tests | 96 PASS |
| customer_tests | 72 PASS |

Full regression NOT run (parent's job).

## Files changed

- gameplay/restaurant.h (Fix 1: order() combined cap)
- gameplay/session.h (Fix 1: counterMenuHint combined count)
- tests/restaurant_tests.cpp (Fix 1: combined tray cap regression test)
- app/src/main/java/com/ramentime/game/controllers/GameActivity.java (Fix 2: controller Dodge at counterPanel==1 sends dodge input) — NOT host-verified, needs an Android build/device check
- gameplay/miss_ramen_exterior.h (Fix 3: press advances the beat)
- gameplay/miss_ramen_interior.h (Fix 3: press advances the beat)
- tests/miss_ramen_exterior_tests.cpp (Fix 3: updated pacing assertions)
- tests/miss_ramen_interior_tests.cpp (Fix 3: updated pacing assertions)
