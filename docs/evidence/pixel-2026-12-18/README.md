# Pixel hardware test â€” 2026-12-18

## Build and device

- Pixel 10 Pro XL, connected over USB.
- Installed package `com.ramentime.game` (launcher label RT_2), version `0.1.132-main-c5a96f27`, code 132.
- The installed APK and local `app-debug.apk` matched SHA-256 `865D2B6420BD6EE271272C523C20F86B0E2C96E5BD0152C912ED63DF76561521`. The version name identifies `c5a96f27`; the local APK was built with a local CMakeLists.txt change and was not independently proven identical to the clean commit tree.
- GitHub `main` resolved to `c5a96f27aa4b44bd48528615ab18bb8e79115ac7` when checked.

## Observations

| Check | Result | Evidence |
| --- | --- | --- |
| Lobby and empty save slots | Pass | [Lobby](lobby.png), [slot selection](slots.xml) |
| Fresh campaign and opening screen | Pass | [Opening](game-entry.png), [UI hierarchy](game-entry.xml) |
| Touch movement after opening pages | Pass | [Outside](outside.png), [after walking](after-walk.png) |
| Companions and Market entrance | Pass | [Market interior](market.png) |

The first movement attempt occurred while opening page 3 was still active. After advancing it, the lead player moved and the party entered the Market. The game remained foregrounded during the observed flow. A new campaign was created in empty slot 1; no install was performed during this test.

At the time of the initial checks, combat, physical controllers, save reload, frame pacing, thermals, battery use, and the full campaign had not been tested. The images are screenshots and do not establish walking animation quality over time. The installed APK itself remains in local test artifacts and is not included here.

## Follow-up: four-controller campaign and world access

The same installed debug APK was exercised on the Pixel using four virtual USB HID controllers. The four-player lobby registered the players; the opening Golden Chicken encounter proceeded to its scripted loss and the Geno tutorial. The party progressed from the Market through Portland Street to Southbridge Street, completed the Miss Ramen errand, and traveled through Norwich Street to Elm Park. Player 2 interacted with the Footbridge shop; the result reported party recovery, a recovery buff and a passport entry. Evidence: [lobby](four-lobby.xml), [battle](four-fight.png), [Southbridge](south-cross.xml), [Norwich](norwich-live.xml), [Elm Park](elm-final.xml), [shop result](p2-shop-result.xml), and [errand completion](quest-complete.xml).

From Norwich, the party entered [Worcester Common](common-arrival.xml). The game displayed boss requirements for its south and [east exits](common-walk.xml); those bosses were not defeated in this run. The return-to-Market action worked ([arrival story](retreat.xml)). From the Market, the four-player party reached [Quinsigamond Lake](lake-attempt.xml), then [Shrewsbury Street](shrewsbury-attempt.xml). Gate alignment and party position mattered: a Market south gate message asked for players to regroup ([screen](market-south.xml)); moving the other players to the gate allowed the transition. The remaining routes and districts, including the route north from Shrewsbury, have not been validated. These observations do not establish that the entire world is accessible.

**Issue observed:** after cooking the Miss Ramen errand, the [result screen](cooking-result.xml) identified the cooking location as the Kuru Kuru counter. The task completed, but the location label was inconsistent with the visited shop.

This was gameplay with emulated controllers on physical hardware, not a test of physical controllers. Save reload compatibility, full campaign, boss-gated exits, performance, thermals, and battery endurance remain unverified. The run changed the campaign save through normal play; it did not reinstall the app.
