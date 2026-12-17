# Defect audit against main 5288ad52 (Task 1.1)

Plan: `docs/superpowers/plans/2026-12-16-finished-product.md`, Task 1.1.
Commit audited: `5288ad52` (main after PR #351). Run: 2026-12-16, HOST, no code changed.
Method: grep the symbol named in each defect, read the code, `git log -S` for the fix, grep `tests/` for a pin.

States: `FIXED-HOST` (a test pins it), `FIXED-UNPINNED` (fixed, no test), `OPEN`, `NEEDS-DEVICE`.

Host gate on the same commit (HOST, full run): 545/553 suites pass. The 8 failures are the owner's balance and golden suites (susano, balance_depth3/4/5, companions, replay, qa_lab, tensor_g5_nextgen). Checksum 3062, NDK leg PASS.

| ID | Sev | State | Evidence |
|---|---|---|---|
| D1 | P3 | FIXED-UNPINNED | `ControllerActivity.java:759-760` |
| D2 | P2 | NEEDS-DEVICE | HW-2 (HDMI) |
| D3 | P2 | FIXED-HOST (PR #360) | `LobbyRows` save-aware policy, `MenusDepth4Checks` |
| D4 | P2 | FIXED-HOST | `session.h:558`, `tutorial_refinement` line 240 |
| D5 | P3 | NEEDS-DEVICE | accent code no longer in Java |
| D6 | P3 | NEEDS-DEVICE | `GameActivity.java:1365` sets the bronze/gold stroke |
| D7 | P1 | FIXED-HOST | `e256d956`, `FightHudPolicyChecks`; device retest HW-0 S8 |
| D8 | P2 | FIXED-HOST | `GameActivity.java:2171`, `MenuControlsChecks` lines 16-17, `complete_game_cohesion` |
| D9 | P2 | NEEDS-DEVICE | HW-1/HW-2, DEC-6 bar |
| D10 | P3 | NEEDS-DEVICE | HW-2 |
| D11 | P3 | FIXED-HOST | `HudTextChecks` line 15 |
| D12 | P2 | FIXED-HOST (PR pending) | branch `finish/1.3-d12-suite-touch-bar`, `PauseScrollPolicyChecks` |
| D13 | P2 | FIXED-HOST (PR pending) | Task 0.5 branch `finish/0.5-virtual-gamepad` |
| D14 | P3 | NEEDS-DEVICE | HW-0 S5 |
| D15 | P1 | NEEDS-DEVICE | host world/street/traversal suites pass; HW-0 S6 |

## D1 (P3): drawer close loses focus — FIXED-UNPINNED
Back on an open Party or Extras drawer now hides it and requests focus on the button that opened it (`partyButton` / `extrasButton`), `ControllerActivity.java:759-760`. Fixed in `6bf03796` (2026-12-07, "certified HUD/title fixes"). No Java check reads this path. P3: no new test; device check in HW-0.

## D2 (P2): title not a full-screen card on 1080p HDMI — NEEDS-DEVICE
Only visible on the external monitor. Retest in HW-2.

## D3 (P2): misleading "New game" warning; Continue with no save — FIXED-HOST (PR #360)
`refresh()` hides Continue when `hasSavedCampaign()` is false and relabels New game "Start new game" (`ControllerActivity.java:417-419`). The erase warning appears only when the chosen slot is occupied (`showSlotDialog`, `:256-258`). Fixed in `6bf03796`. The slot labels are pinned (`MenusDepth4Checks` lines 38-41); the Continue visibility and the occupied-only warning live in the Activity and no check covers them. Pinned in PR #360: the decisions moved into `LobbyRows` (`continueShown`, `newGameLabel`, `continueFocusedFirst`, `overwriteWarning`), with 12 `MenusDepth4Checks`, including source checks that `ControllerActivity` uses them.

## D4 (P2): target-hit callout never shown — FIXED-HOST
`fieldManualHudText()` now appends `tutorialTargetHitBanner()` (`session.h:558`), so the Moves-Practice HUD shows it. Fixed in `6bf03796`. Pinned by `tutorial_refinement` (`tests/tutorial_refinement_tests.cpp:240`, "D4 fix: HUD shows attributed target-hit banner"). Device confirmation: HW-0 or OP-1.

## D5 (P3): rim accent tint overwritten — NEEDS-DEVICE
The Java HUD no longer reads `lastTargetHitTicks` (only `session.h:8416` does), so the code path the report named is gone. Whether a rim accent shows at all is visual. Known-issues list unless a device session sees it.

## D6 (P3): combat card rim grey — NEEDS-DEVICE
Combat mode sets the stroke to bronze `0xCCA86A28`, gold `0xFFFFD24C` on stagger (`GameActivity.java:1365`). Whether it composites as grey on the device is visual. Known-issues list unless HW-0 S8 shows it fixed.

## D7 (P1): boss-fight HUD takes over the screen — FIXED-HOST
Fixed in `e256d956` ("Fix boss-fight HUD for gate fights started from exploration"); `tests/java/FightHudPolicyChecks.java` pins it and passes in `run-java-checks.cmd`. Device retest: HW-0 row S8.

## D8 (P2): D-pad does not switch counter tabs — FIXED-HOST
The fix took a different route than the report suggested: `stepCounterTabCursor()` (`complete_game_cohesion.h:218`) is still unused, but D-pad Left/Right keys and the hat now fold into the menu horizontal axis while a menu is open (`GameActivity.java:2171`, comment "D8 fix", `MenuControls.horizontal`), and the counter reads that axis as stick X for tab jumps (`restaurant.h:250-259`, `tabNavEnabled`). Fixed in `6bf03796`. Pinned by `MenuControlsChecks` lines 16-17 (D-pad left/right on the menu axis) and the tab-jump checks in `complete_game_cohesion` / `endgame_depth2`. Device confirmation: HW-0 or OP-1 at a counter.

## D9 (P2): GC during fights — NEEDS-DEVICE
Measured in the HW-1 fight soak against the DEC-6 bar (GC in at most 25% of windows, no frame over 50 ms).

## D10 (P3): ghost HUD backdrop strip — NEEDS-DEVICE
Visual. Retest in HW-2.

## D11 (P3): double focus marker in Settings — FIXED-HOST
`HudText.readable()` collapses leading `>` markers into one `› ` (`HudText.java:247`). Fixed in `6bf03796`; pinned by `HudTextChecks` line 15 ("D11 fix: Settings double chevron renders as a single clean focus marker").

## D12 (P2): Boss Suite touch bar covers "Start fight" — FIXED-HOST (PR pending)
Cause: the suite's select and loadout screens are a wrap-content HUD card (no live fight, not in the world, `GameActivity.java:1303`), and in touch play that card kept only a 60dp bottom margin while the touch action bar needs the 88dp the paused panel reserves. The bar cannot simply hide there: it carries the touch controls (Left/Up/Down/Right, Interact, Dodge / Back) a touch-only player needs in the suite. Fixed on branch `finish/1.3-d12-suite-touch-bar`: unpaused touch play reserves the same 88dp (`PauseScrollPolicy.hudBottomMarginPx`), pinned by six new `PauseScrollPolicyChecks`. Device check: Boss Suite loadout in touch play.

## D13 (P2): `run-virtual-gamepad.cmd` compile failure — FIXED-HOST (PR pending)
Fixed on branch `finish/0.5-virtual-gamepad` (Task 0.5): the javac line gains `PadLabels.java` and `HapticPatterns.java`, and six stale harness checks are re-pinned to the commits that changed the behaviour.

## D14 (P3): old install map showed Main Street — NEEDS-DEVICE
Probably build-specific. Verify on the current build in HW-0 row S5.

## D15 (P1): south walk from the Market did not reach the Lake — NEEDS-DEVICE
Every world, street-connectivity and traversal suite passes in the full host gate on `5288ad52` (only the 8 owner suites fail). The host does not reproduce it. Device repro in HW-0 row S6 with a real walk south.

## Open P1s for Task 1.2
None on the host: D7 is FIXED-HOST and D15 does not reproduce on the host. Both wait for HW-0.

## OPEN P2s for Task 1.3
None left open on the host. D12 (#357) and the D3 pin (#360) are on their own PRs.
