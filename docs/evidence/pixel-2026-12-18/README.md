# Pixel hardware test — 2026-12-18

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

Combat, physical controllers, save reload, frame pacing, thermals, battery use, and the full campaign were not tested. The images are screenshots and do not establish walking animation quality over time. The installed APK itself remains in local test artifacts and is not included here.
