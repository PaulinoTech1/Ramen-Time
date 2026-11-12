# Restaurant Interaction Audit — Day 2 (2026-11-11)

Host-only audit (code inspection + test verification). No source files modified. No push. Main clone HEAD 1985d5c7 (conversation-trap fix).

Second restaurant audited: **Miss Ramen** (Southbridge Street). Chosen over Hurricane Betty's because Miss Ramen sells ramen (3 bowls on the menu board) while Betty's deliberately does not sell ramen, so Betty's cannot be a "second restaurant" without contradicting its design. The two are structural twins (5-beat scripted interior, gated on a 5-beat exterior), so the findings transfer; Miss Ramen is the one that can become a real restaurant.

## Test verification (all pass, run 2026-11-11)

| Suite | Result |
|---|---|
| restaurant_tests | PASS, 1,013,883 checks; fuzz: counter opened 1167x, fights 10x, orders 7, meals 1 |
| counter_input_tests | PASS, 23 checks |
| miss_ramen_interior_tests | PASS, 47 checks |
| miss_ramen_exterior_tests | PASS, 46 checks |
| cooking_tests | PASS, 141 checks |
| bowl_builder_tests | PASS, 96 checks |
| customer_tests | PASS, 72 checks |

## Restaurant 1: Steam Lantern (the Market counter)

The counter is `gameplay/restaurant.h` (Restaurant, Diner, order/eat), driven by `Session::openCounter` / `Session::step` in `gameplay/session.h`. Talk targets: Mabel (`gameplay/customer.h`), the market cat (`gameplay/cats.h`), story (`gameplay/narrative.h`), festival (`gameplay/festival.h`). Prepare is the cooking modal (`gameplay/cooking.h`); bowl customization is the builder (`gameplay/bowl_builder.h`).

| Step | File:line | Status | Notes |
|---|---|---|---|
| Approach | session.h:1979, 2025 | works | Collect opens the counter: in Market exploration (1979) or after any fight ends (2025). Gated by `counterAllowed()` (session.h:1048): opening fight ready AND encounter ended, no Geno scene. Market area only; `openCounter` refuses other areas. |
| Enter | session.h:1171-1195 | works | `openCounter()` calls `meal.open()` (counterOpen, openTicks=0, requireRelease), grants one new tasting ingredient per player per visit (shio_tare first), syncs story quests, observes the counter visit for Quest 01. |
| Talk (Mabel) | customer.h:52-89, session.h:2015 | works | Counter action 13 (Talk) opens Mabel. Full loop: vague order -> clarify -> cook -> serve -> verdict. Match is broth+tare (Chintan+Shio), satisfied at overall >= 60, first satisfied service pays 25 XP once (RTCUST 1). Dodge closes the modal (customer.h:70). |
| Talk (cat) | cats.h:86-110, session.h:1160 | works, with gap | MARKET CAT button / `openCat()` toggles the cat menu (pet, feed, adopt, leave). See gap G2: touch dodge does NOT close it. |
| Talk (story) | narrative.h:60-76 | works, with gap | Story dialogue advances on confirm (Acknowledge). See gap G2: touch dodge does NOT close it. |
| Talk (festival) | festival.h:60-95 | works, with gap | Hub offers Competition / Tasting / Chicken / Leave. See gap G2: touch dodge does NOT close it. |
| Menu | restaurant.h:105-150, session.h:1081-1100 | works | 16 cursor actions: order 0-4, eat 5-9, FightAgain 10, Leave 11, Cook 12, Talk 13, Festival 14, Antidote 15. `counterMenuHint` describes the selection; `focusCounterAction` shortcuts (Eat = shortcut 3, FightAgain = shortcut 4). Nav uses z edges with navHeld; confirm uses edges with confirmHeld; `kCounterMinTicks=20` blocks input for the first 20 ticks. |
| Order | restaurant.h:55-63, 105-150 | works | `order()` charges tickets, respects tray capacity 6 and ticket cap 99. Verified by restaurant_tests (orders 7 in the fuzz run). |
| Prepare | cooking.h:201-310 | works | Cooking modal: Broth -> Noodles -> Heat -> Tare -> Assembly -> Done. Head cook drives selection; anyone can hold Confirm to heat. Scorch ruins the bowl back to Noodles. Empty option lists refuse to open (no softlock). Dodge abandons the bowl (cooking.h:272). Serve path returns Served to the Session for Mabel evaluation. Verified by cooking_tests (141 checks). |
| Consume | restaurant.h:64-70 | works | `eat()` moves tray to fullness, capped at TooFullToEat=90. Hunger tiers set the next fight's HP/eggs. Verified by restaurant_tests (meals 1 in the fuzz run). |
| Leave | restaurant.h:119-124, session.h:2013 | works, with gap | Two paths: cursor action 11 (Leave) and dodge (new fix, edge-triggered, `kCounterDodgeMinTicks=60`). Touch dodge closes the counter. See gap G3: controller dodge at the counter does NOT close it. |
| Return | session.h:2025, 1153, 1979 | works | After Leave, collect re-opens the counter (fight is over, so `counterAllowed()` holds). The player can also leave to explore via `beginExploration` (GameActivity exploreRequested, session.h:1153), then walk back to Market and press collect to re-open. Fuzz confirms re-open works (1167 opens). |

## Restaurant 2: Miss Ramen (302 Southbridge Street, diner #812)

The diner is `gameplay/miss_ramen_exterior.h` (5-beat exterior examine) and `gameplay/miss_ramen_interior.h` (5-beat interior sequence), wired in `Session::step` at session.h:1856-1865 and ticked at session.h:1454-1455. Both structs are environmental interactions, not mechanics: no tickets, no tray, no hunger, no quest, no reward. Save records RTMISSRAMEN 1 and RTMISSIN 1 persist only the interaction counts and sequenceComplete.

| Step | File:line | Status | Notes |
|---|---|---|---|
| Approach | miss_ramen_exterior.h:43-47, world.h:97, 370 | works | Walk to Southbridge Street; `nearDiner` is radius 2 around (-5,-2). World text prompts "Square to examine it" (door closed) or "Square to enter Miss Ramen" (door open). |
| Enter | session.h:1856-1865, miss_ramen_exterior.h:51-65, miss_ramen_interior.h:51-65 | works | Square near the diner: exterior examine until `sequenceComplete`, then the interior. Gate lives in Session. Each press is one beat; `interact()` returns false while a beat is active. |
| Talk | miss_ramen_interior.h:75-83 | stub | No NPC dialogue. The interior text is scripted first-person narration; the cook never speaks and cannot be addressed. World text names "June cooks at Miss Ramen" (world.h:742) but June has no talk interaction. |
| Menu | miss_ramen_interior.h:37, 75 | stub | Beat 1 text lists three bowls (#812, Showroom Special, Blue Pillar) but there is no selection, no cursor, no prices, no tickets. The menu is a line of dialogue, not a menu. |
| Order | miss_ramen_interior.h:39, 79 | stub | Beat 3 text narrates "One #812, please" and the bowl arriving. The order is not chosen by the player and costs nothing. No tray, no ticket deduction. |
| Prepare | (none) | stub | No cooking. There is no cooking modal, no broth/noodle/tare choice, no heat stage. The bowl arrives in the narration. |
| Consume | miss_ramen_interior.h:40, 80 | stub | Beat 4 text narrates "Empty bowl. Clean spoon." No fullness change, no hunger effect, no ticket or stat effect. Eating at Miss Ramen changes no game state. |
| Leave | miss_ramen_interior.h:66-69, session.h:1455 | incomplete | No explicit leave action. Each beat times out after 240 ticks (4 s) via `stepInteraction()`; the text is ambient, non-modal, so the player can walk away mid-beat and is never trapped. But there is no "step back outside" action; the visit just expires. |
| Return | miss_ramen_interior.h:53-56 | works, with gap | Re-entering works (Square near the diner again), but `interactionsThisVisit` resets on every new visit to Southbridge Street (`world.visits[7]`), so the 5 beats replay from step 0 each visit. `sequenceComplete` persists but does not change the beats. No progression. |

Additional Miss Ramen notes:
- Pacing lock: each beat locks for 240 ticks (4 s); a Square press during a beat is ignored (`interact()` returns false while active). Five beats take a minimum of 20 s, unskippable, with no way to advance early.
- The interior is explicitly game fiction (counter, stools, menu, cook invented); only the car (1948, Lunch Car #812, National Register 2003) is a verified fact, recorded in `gameplay/historical_landmarks.h`.
- `inInterior()` (session.h:1119) returns true while `missInterior.active`, which only affects weather (no rain inside). No other gameplay effect.

## Conversation-trap fix consistency

The fix (1985d5c7) is consistent with the Steam Lantern flow and introduces no new traps. Verified per modal:

Correction 2026-11-12 (G-006 A1): the original table claimed cooking, builder, challenge, and festival close "via backToCounter". That was wrong. HUD Back is offered only at counter panels 2-4 (cat, story, customer); those four modals leave the panel at 1, so the backToCounter branches for them have no production caller. In production they close through their own dodge handlers (cooking, builder, challenge) or their own actions (festival: Hub Leave). The table below is corrected to current main; the backToCounter branches remain as unit-covered fallback code, not the production path.

| Modal | Touch dodge closes? | Controller dodge closes? | HUD Back closes? | Own close action? |
|---|---|---|---|---|
| Counter itself | Yes (restaurant.h dodge exit, edge + 60-tick min) | Yes since e0b33870 (pending[6] at panel 1 reaches the same dodge exit; no longer opens the cat menu) | N/A (top level) | Yes, Leave cursor action |
| Cooking | Yes (own handler, cooking.h) | Yes, own handler via pending[6] (panel stays 1; backToCounter branch unreachable) | No (panel stays 1) | Yes, Done + Confirm |
| Bowl builder | Yes (own handler, bowl_builder.h) | Yes, own handler via pending[6] (panel stays 1; backToCounter branch unreachable) | No (panel stays 1) | Yes, dodge is the close |
| Customer (Mabel) | Yes (customer.h:70) | Yes via backToCounter (panel 4) | Yes (panel 4) | Yes, confirm |
| Challenge | Yes, own handler (pressure_challenge.h) via pending[6] | Yes, own handler via pending[6] (panel stays 1; backToCounter branch unreachable) | No (panel stays 1) | N/A (dodge out, or success) |
| Cat menu | **No** (cats.h stepMenu has no dodge handling) | Yes via backToCounter (panel 2) | Yes (panel 2) | Yes, cursor 3 + confirm |
| Story modal | **No** (narrative.h step has no dodge handling) | Yes via backToCounter (panel 3) | Yes (panel 3) | Yes, confirm Acknowledge |
| Festival | **No** (festival.h step has no dodge handling) | **No** (festival.h ignores dodge; panel stays 1, so backToCounter is never requested) | No (panel stays 1) | Yes, Hub Leave selection |

Nothing is a hard trap: every modal has at least one close path (an own close action, a dodge handler, or HUD Back where offered). HUD Back reaches only panels 2-4. But touch dodge is inconsistent: it closes cooking, builder, customer, challenge, and the counter itself, yet is silently ignored by the cat menu, story modal, and festival.

## Prioritized gaps for Day 2 task 8 (complete second restaurant)

1. **Miss Ramen has no ordering or consumption mechanics (stubs at Talk/Menu/Order/Prepare/Consume).** The five interior beats are narration only. To be a real second restaurant, wire Miss Ramen to the meal system (or a scoped variant): a real 3-bowl menu (#812, Showroom Special, Blue Pillar) with player selection, ticket cost, tray, and a fullness/hunger effect. This is the whole of task 8; everything else below is smaller.
2. **Touch dodge does not close the cat menu, story modal, or festival (G2).** The conversation-trap fix is incomplete for touch. Add dodge handling to `cats.h` stepMenu, `narrative.h` step, and `festival.h` step, or route touch dodge through `backToCounter()` when a counter modal is open. Until then a touch player mashing DODGE in those three modals gets no response, which reads as a trap even though a close path exists.
3. **Controller dodge at the counter opens the cat menu instead of leaving (G3).** GameActivity.java:774 intercepts controller Dodge inCounter at panel 1 and sets openCatRequested; the engine dodge-close in restaurant.h never fires for controller players. Touch dodge closes the counter; controller dodge toggles the cat menu. Decide the mapping: either controller dodge at panel 1 closes the counter (matching touch) or document the cat toggle as deliberate. If deliberate, the counter needs a visible "Dodge = cat menu" hint so players do not expect it to leave.
4. **Miss Ramen beats replay every visit and each beat is a 4 s unskippable lock.** `interactionsThisVisit` resets per Southbridge Street visit, so the same 5 beats replay forever; `interact()` ignores presses while a beat is active (240 ticks). If Miss Ramen becomes a real restaurant, replace the beat replay with a persistent state (or a "skip the tour" path once sequenceComplete) and let a press advance the beat instead of waiting out the timer.
5. **June (the cook at Miss Ramen) is named but not talkable.** World text says "June cooks at Miss Ramen" (world.h:742); there is no June NPC, no talk target, and no cook dialogue. A real second restaurant needs at least a cook the player can address (order, verdict, or flavor lines), mirroring Mabel's role at the Steam Lantern.
