# Counter ordering/input repair - 0.1.7

## Observed state and causes

The connected Pixel initially showed the cat interaction while the HUD also advertised general ordering controls. That side panel consumes input ahead of the food menu. Inspecting the regular counter subsequently showed P1 at fullness 0, with 9 tickets and a full tray: five ajitama and one Shoyu Ramen. Orders had reached the tray; additional orders were being refused because its six slots were occupied. Food in the tray does not raise fullness until eaten.

Two input/UI gaps compounded the confusion: counter menus consumed left-stick Y but did not consistently merge D-pad key/HAT input, and the old touch action strip was hidden with a connected controller. Touch fallback also tested whether an identity was reserved instead of whether its device was connected.

This is the regular counter after an encounter. Its existing rematch action starts the chicken fight. Replaying the opening/four-egg story or starting a new campaign is not required.

## Changes

- `MenuControls.java` merges menu D-pad keys, HAT and stick input. Key releases and cancellation clear held navigation. A disconnected identity reservation remains intact while touch fallback can use the slot.
- `GameActivity.java` and `GameHudView.java` provide visible Up/Select/Down controls in menus even with a controller connected. The actor is labeled. Cat/customer/story side panels expose Back to counter; controller Circle closes those panels instead of opening another cat interaction over them.
- The current Order/Eat/Fight selection is displayed above the scrollable menu text, so navigation remains visible on the phone. Counter titles and hints reflect the active panel. The ordinary counter prominently explains a full tray and the difference between ordering and eating.
- Choose food focuses an existing Eat action; Fight option focuses the existing rematch action. **Neither shortcut consumes food or starts combat without a separate confirmation.** Another panel or pending counter story cannot be bypassed through those shortcuts.
- `Session` exposes validated counter context, close-panel and action-focus helpers. Existing dialogue, character relationships, order inventory, prices, opening script and combat difficulty remain intact. The mandatory fortune gate remains enforced.

## Verification

- Eight focused native suites passed: counter input, restaurant, cat, customer, opening, walk-in, pause menu and Session integration. The new counter regression contains 17 checks covering cat exit, ajitama/ramen ordering, held-confirm protection, eating from a full tray, rematch selection, preservation of Mabel's order/character progress and mandatory-gate protection.
- 37 pure Java menu-input checks passed, including D-pad/HAT/stick merging, connected-actor selection, reserved-slot touch fallback and distinct paused/unpaused counter titles. Full Android Java and ARM64 native compilation passed; 187 JNI bindings and music packaging were verified.
- The first new native test incorrectly left the standalone fortune fixture unarmed; it was corrected to use `FortuneEncounter::mainStory`, then passed. No production gate or assertion was removed.
- A live touch test confirmed Choose food, Down, Select on an empty Miso tray item, and Fight option. No food/tickets were consumed or spent; combat was not started.
- The first live pause check caught a patch regression: the new counter header omitted a paused marker, allowing the HUD's text-deduplication check to suppress the pause display. Distinct headers were restored and covered by Java regression checks. Final live pause/resume results are recorded in `docs/evidence/order/live.json`.

Physical controller acceptance of this final build still requires the owner's check; host checks exercise its key/HAT routing and real native menu behavior, not the controller hardware.

## Delivery

The final signed replacement is version 0.1.7, code 7, package `com.ramentime.controllers`. No uninstall, data clearing or New Game. Exact artifact/hash and same-install identity checks are in `docs/evidence/order` and the matching `docs/evidence/u-*` preparation record. Graphics/thermal controls from 0.1.6 and the earlier repository/local reconciliation are retained.

Use Resume, then Choose food and Select to eat (Down can choose another owned food). Use Fight option and Select when ready for the chicken. Ordering more requires a free tray slot.

Final APK: `rt-261109-021121502.apk`. SHA-256: `BDAE6D2BBF9E9328A4997CF29C47B61C65AC662224DA29213D5A5D74B8972A69`. Installed APK hash verified by replacement preparation.
