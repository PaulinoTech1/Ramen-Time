# Chicken pressure and story handoff

The opening remains player-paced: three short arrival beats, walking to the counter, the order, and the real chicken encounter. A loss leads to the protected Geno scene, not an immediate retry. Chef Geno (Tenka Manmen no Hasha · Ajitama Musō no Shinsen) names the east gate to the Canal District, then the pressure house on its east side. Beating the Kettle Warden pays the 100 XP that reaches level 2; cooking and Mabel's first service pay 25 each and cannot finish that level alone. Pause keeps this route. From the Market it says to take the east gate. From west of the Market, such as Worcester Common, it says to head east through the Market first. Any party member reaching level 2 advances it, and victory retires it. Existing quest, cooking, customer and regional progression remain authoritative. No new XP grants or save fields were added.

## Encounter changes

- Approach intervals: 24/22/20 -> 18/18/16 ticks. Ordinary recovery: 24/20/20 -> 18/16/16. Phase-one repositioning: 30 -> 20 ticks. Closing speeds increase; attack telegraphs retain their existing lengths. Guaranteed recovery and self-stun punish windows remain.
- Phase one adds Dive -> Electric and Scramble -> Fire follow-ups; combo cooldown is one completed attack rather than two. Existing bounded projectile pools and two-turn tracking limits stay intact.
- Phase-two black flames use the same six orbital positions as the visible model. Contact within 0.5 units deals base 12 fire damage, no more than once per 30 ticks using the existing hazard cooldown. Party pressure, fire resistance, build resistance, guarding, charge shield and garlic mitigation apply. Dodge and revive protection avoid flame contact damage. Transformation, ring-impact and defeated frames do not burn.
- A living connected player within 1.8 units can trigger a proximity QTE during approach or execution. There is a one-in-four check each 30 simulation ticks when eligible and a five-second cooldown. This is seeded randomness, not a guaranteed response on every approach. Recovery remains an uninterrupted punish window.
- The prompt identifies the target player and chooses Dodge, Confirm, Left or Right. Preparation is 15 ticks and response window 57 ticks. Combat freezes during the event. Success escapes; a miss deals one base-35 fire hit with party/build mitigation and throws the target four units within arena bounds. A short protection window prevents an immediate second hit. Disconnect timeout applies no damage or throw.
- First-chicken QTEs stop on their first miss and skip later prompts/rescues. Generic regional/rescue definitions remain available for other encounters. In a group event, a failed player receives no more prompts while teammates finish their own sequence; only players actually recorded as failing lose their transition exemption. A solo or targeted event ends on the first miss.

Boss health and party health scaling are unchanged. Level-one victory remains mechanically possible; no claimed solo/four-player win probability is established by host tests. Difficulty needs human playtesting rather than a fabricated success rate.

## Verification

`chicken_pressure_tests` reproduces the previously harmless flames and covers damage cooldown, spatial bounds, phase exclusions, unchanged HP, proximity triggering, frozen simulation, success, throw-on-miss, disconnect timeout, transient restore, first-miss termination and staged post-defeat goals. Existing phase-cinematic tests now assert the requested single-miss outcome instead of the former second-chance/rescue behavior. General QTE rescue tests remain intact.

## Current validation

2026-11-10: all 144 native suites passed in the Windows host runner (`pressure-host-final.log`); these are not a new CTest run. Focused pressure checks: 27; phase cinematic checks: 73; general QTE checks: 101. Java checks: 11 HUD, 37 menu, 12 render-budget passed. Android `assembleDebug` passed using the existing signer. Installed v0.1.17 over v0.1.16 with matching APK hash, UID and first-install time; no uninstall, storage clear or New Game. APK SHA256: `bf48e64e5cdf1ce6ca289ae4d8f5cd245133dde118f5d52df25a31cbef0e2756`.

Failures resolved: compiler rejected narrowing the 64-bit arena clock into the flame helper; helpers now accept the actual clock type. Faster approach exposed incomplete landing; descent now finishes within the shorter approach. Attack-isolation fixtures now keep players outside body flames, and the gravity-well test separates well behavior from flame contact. Geno tests assert the new destination and useful guidance. Cooperative QTE tests keep every player present while only one presses. No damage/geometry assertions were relaxed to hide failures.

Human solo/four-player balance and a complete fresh-campaign controller playthrough remain unverified. No new sustained-performance claim is made. Changes are local and uncommitted; no GitHub push was performed.
