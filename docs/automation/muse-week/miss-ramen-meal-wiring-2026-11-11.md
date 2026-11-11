# Miss Ramen Meal Wiring — Day 2 task 8 (2026-11-11)

Miss Ramen (302 Southbridge Street, diner #812) is now a real second restaurant, not just narration. A player who has finished the exterior examine and the interior tour presses Square at the diner and gets a real ordering menu: three bowls, ticket prices, a tray, and a fullness effect. The bowls share the Diner's tickets and fullness with the Steam Lantern counter. No second cooking engine, no second meal system, no push (parent runs the full regression).

## What changed

### gameplay/restaurant.h — the meal system
- `kMissMenuCount=3`, `kMissMenu`: #812 (4 tickets, +35 fullness, house shoyu), Showroom Special (5 tickets, +42, premium), Blue Pillar (3 tickets, +25, lighter). Prices match the Steam Lantern's range.
- `Diner` gains `missTray[3]` (Miss Ramen bowls) and `missTrayCount()`. The Steam Lantern tray is untouched.
- `orderMiss(Diner&, int)` / `eatMiss(Diner&, int)`: mirrors of `order`/`eat` on the Miss Ramen menu and missTray. The combined tray (Steam Lantern + Miss Ramen) is capped at `kTrayCapacity` (6), so one player cannot carry more than 6 bowls total. They do NOT touch `d.last`/`d.lastItem` (those describe the Steam Lantern menu); the caller keeps the Miss Ramen result text.
- `validDiner` now validates missTray bounds and the combined cap.
- RTMEAL bumps to version 3 (`saveMealState` writes "RTMEAL 3"). `loadMealState` accepts v1, v2 (missTray zeroed), and v3. Old saves migrate without losing inventory.
- `restaurantText` shows Miss Ramen bowls in the tray line when present, and the tray count is the combined count.

### gameplay/miss_ramen_interior.h — the ordering menu
- Includes `restaurant.h` (for Diner/Restaurant/menu).
- Ordering state (transient, not persisted): `ordering`, `orderPlayer`, `orderCursor`, `orderTicks`, `orderConfirmHeld`/`orderNavHeld`/`orderDodgeHeld`, `lastOrderResult`.
- Cursor actions: 0-2 order a bowl, 3-5 eat a bowl, 6 leave (`missActionCount()=7`, `missLeaveAction()=6`). The cursor is shared by the party (one menu board); the bowl goes on the tray of the player who confirms.
- `beginOrder(player)` / `closeOrder()` / `requireOrderRelease()` / `stepOrder(in, presence, meal)` / `orderText(meal, presence)`. Input handling mirrors the counter: nav edges on z, confirm edges on interact/fire (20-tick min), dodge edges leave (60-tick min, same as the counter).
- `orderText` renders the menu with prices, June's cook line, each present player's fullness/tickets/tray, the cursor, and the last result.
- `validMissRamenInterior` validates the ordering state. A mid-order save loads with the menu closed (ordering is not persisted).

### gameplay/session.h — wiring
- Square branch (~1860): when `missRamen.sequenceComplete && missInterior.sequenceComplete`, Square calls `missInterior.beginOrder()` and shows the menu instead of replaying the tour beats (audit gap 4). Otherwise the exterior/interior beats run as before.
- Modal chain (after the festival block): while `missInterior.ordering`, inputs route to `missInterior.stepOrder()` and the menu text rides `ambientText` (refreshed each tick). Leaving clears the text and calls `world.requireRelease()` + `meal.requireRelease()`.
- `inInterior()` now includes `missInterior.ordering` (no rain inside while ordering).

### Tests
- `tests/miss_ramen_interior_tests.cpp`: 47 → 80 checks. New ordering unit tests: menu contents, beginOrder guards, order (tickets/tray), held confirm never repeats, nav + eat (fullness), eating from an empty tray, Leave via cursor, dodge before/after the 60-tick minimum, no-tickets / full-tray / too-full limits, mid-order save loads closed.
- `tests/restaurant_tests.cpp`: RTMEAL 3 header, round-trip preserves missTray, v2 migration (empty missTray), v3 combined-capacity rejection, v4 rejection. Fixture tray reduced to 3 Steam Lantern items so the combined tray respects the cap. 1,013,887 checks.
- `tests/session_integration_tests.cpp`: new Session-level block — finish exterior + interior tour, Square opens the menu (no tour replay), order the #812, eat it (+35 fullness), dodge leaves, Square re-opens directly. 206 checks.

No new suite was added (all three are extensions of existing suites), so the gate stays at 170 and no CMakeLists.txt / verify-gameplay.ps1 / build-and-test.sh changes were needed.

## Test results (all pass, run 2026-11-11, -j 2)
| Suite | Result |
|---|---|
| restaurant_tests | PASS, 1,013,887 checks (fuzz: 1167 opens, 7 orders, 1 meal) |
| counter_input_tests | PASS, 23 checks |
| miss_ramen_interior_tests | PASS, 80 checks |
| miss_ramen_exterior_tests | PASS, 46 checks |
| cooking_tests | PASS, 141 checks |
| bowl_builder_tests | PASS, 96 checks |
| customer_tests | PASS, 72 checks |
| session_integration_tests | PASS, 206 checks |
| boss_flow_tests | PASS, 32 checks (v1 migration) |
| narrative_tests | PASS, 122,857 checks |
| weather_tests | PASS, 690,381 checks |
| cat_tests | PASS, 181,293 checks |

The full regression was NOT run (parent will do that).

## Gaps and decisions left open
- **June has no talk interaction.** The menu gives her a cook line ("Sit down. The board is the menu. Three bowls.") but there is no June NPC or dialogue (audit gap 5). A full June talk target is a separate task.
- **Shared cursor.** The ordering menu has one cursor for the whole party (unlike the counter, where each player has their own cursor). Any present player can navigate or confirm; the bowl goes on the confirming player's tray. This fits a sit-down diner (one menu board) but is a deliberate simplification.
- **Miss Ramen bowls are not rendered as 3D tray props.** `gameplay/environment.h` draws the Steam Lantern tray items; it does not draw missTray bowls. Carried Miss Ramen bowls are invisible in the 3D view until that is wired (visual work, Day 5).
- **First-time tour beats are unchanged.** The 5-beat tour still plays once (240 ticks per beat, unskippable) before ordering unlocks. Only returning players skip straight to ordering.
- **Gap G2 (touch dodge does not close cat menu / story modal / festival) and gap G3 (controller dodge at the counter opens the cat menu) were NOT touched.** Both are out of scope for this task; G3 needs Boss's decision.
- **RTMEAL is now version 3.** v1/v2 saves migrate (missTray empty). The `RTMEAL 1` label in `tests/narrative_tests.cpp` and the `RTMEAL 1` reference in `gameplay/narrative.h:101` are stale labels (they describe the meal schema generally); they were left alone as out of scope.
