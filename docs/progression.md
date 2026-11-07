# Soy sauce and encounter progression

Current Android development build adds a postfight counter shop and recorded outcomes. The owner requested development without interactive test prompts; this build is packaged for a later playtest and does not replace the last physically accepted two-player build.

## Play loop

The guided opening still starts an unupgraded three-phase fight. A defeat preserves campaign facts and offers Cross retry, Square ramen counter, Triangle district exploration. At the counter, L1 (configured Guard binding) opens the soy case; the touch SOY SAUCES action does the same. Close with Circle or that action. Shop input is independent per player: left-stick up/down selects, Confirm/Cross or Throw/R1 buys/equips. One player can close the shared menu. Food, quests and cat menus cannot open through the shop.

Each player owns a separate sauce collection, loadout and noodle-ticket balance. Equipment costs once and can be re-equipped free. No sauce can be used before purchase. No-sauce is always free. Food and sauce use the same existing per-player tickets; a complete boss victory awards the existing six tickets once, capped99. Victory/defeat counters saturate100000. Late joining cannot silently revive a resolved defeat. Square takes priority over simultaneous retry input; held confirmation cannot leak from a menu into retry.

| Sauce | Price | Implemented effect |
|---|---:|---|
| None |0|Original fight tuning|
| Light Shoyu |4|Walking4.0->4.6 units/s; dodge cooldown0.65->0.55s; dodge burst unchanged|
| Dark Shoyu |6|Fire/burnt-egg damage ceil(base*0.65), minimum1|
| Tamari |6|Electric-egg damage ceil(base*0.65), minimum1|
| White Shoyu |5|Scream stun45->27 ticks|
| Aged Shoyu |6|Egg damage floor(base*1.25): quick10->12, full charge30->37|
| Black Garlic Shoyu |6|Poison damage on alternating30-tick checks, roughly twice survival time; dose/contagion and cure rules unchanged|

Only one sauce is equipped per player. All six are functional, not placeholders. Smoked/Legendary and broader district discovery are future work. No claims about physical properties of real soy sauce.

## Fairness and victory

The opening/replayed original sequence forces no-sauce, regardless of owned equipment; rematches use selected gear and existing hunger rules. No artificial boss health floor or opening loss script was introduced. Full three-phase victory records a real result. An opening victory records a persistent secret-win fact, with a provisional alternate route; no complete alternate ending or Domain grant is claimed. Legacy saves without progress records do not invent an opening victory.

The ordinary chicken presentation derives from the existing defeat tick: collapse, green-to-white transition, scream ring, stand, walk, then disappear. It never dies. The battle music ends; deliberate arrival/farewell silence is selected by the pure music policy. Actual scream/impact sound effects are still missing. Poltriumph feather parts are green and no longer flap; body/phase mechanics are preserved. Native health bars and a shorter combat HUD retain readable health/egg/charge/help state.

## Persistence and ownership

Session owns CampaignProgress; Arena owns a four-slot derived Soy array. RPG progression is RTPROGRESS1 (512-byte input limit), checksum/version/range/ownership checks and transactional decode. Shop/cursor/held inputs are ephemeral and close on restore. Existing save records remain separate. Java writes progress, meal and encounter records together in the existing SharedPreferences editor when a purchase/run/outcome revision changes, plus lifecycle saving. Autosave uses apply(), not a confirmed synchronous disk flush; crash-durability acceptance is pending. No recurring per-frame disk save.

RTARENA2 field layout remains unchanged and old saves still load. Its projectile damage bound expands30->37 to admit the real upgraded egg;38+ remains rejected. Older APKs may reject a save containing an active upgraded projectile: backward loading is supported, downgrade compatibility is not guaranteed. Derived gear is reapplied by Session, not duplicated in the fight record. Counter revisions are bounded and excluded from persistence.

## Verification

New progression suite covers purchases/costs, isolation, held inputs, actual modifier pipelines, contagion, save bounds/corruption/roundtrip, upgraded projectiles, outcome idempotence/reload/saturation, legacy migration, menu/late-join boundaries and a12000-tick upgraded four-player soak. The full native regression set and JVM music policy tests pass. These are software results, not new hardware/FPS/rumble acceptance. Exact local evidence and the staged APK are recorded in docs/latest_codex_delivery.md on the development workstation; raw diagnostics and APKs are excluded from source control.
