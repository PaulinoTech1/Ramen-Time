# Hardware findings: Pixel 10 Pro XL, 2026-12-15

Device: Pixel 10 Pro XL (`58270DLCQ004Q8`), wireless adb, handheld screen only
(no HDMI). Input: virtual USB HID gamepads (`adb shell hid -`), generic
vendor, so the game labels buttons A/B/X/Y. Evidence is in
[hardware/2026-12-15-pixel-b92064ac/](hardware/2026-12-15-pixel-b92064ac/).

Two builds were on the phone. The first pass used the install that was
already there. The second pass replaced it with a build of `main` at
`b92064ac`.

| Build | Package | When |
|---|---|---|
| `0.1.110-cutscene` (versionCode 110) | `com.ramentime.game` | Already installed. Signed `6c323ad9…`. |
| `0.1.111-b92064ac` (versionCode 111) | `com.ramentime.game` | Built and installed from `main` `b92064ac`. Signed with the local debug key `8f69835b…`. |

The campaign save was backed up before the swap and restored afterward:
slot 0, controller prefs, profiles, and renderer prefs. A copied NPC brain
file in app storage came back truncated and was deleted, so the game uses
the model in the APK. The save reads Act I, Day 2, seals 2/14, 8 of 12
areas explored.

## 8-pad Boss Suite on 0.1.110-cutscene

Eight virtual pads (`RT Benchmark Pad 01`–`08`) registered, each produced
a button down and up, and the lobby read **Co-op Party Ready (8 players)**
with every slot Ready. Boss Suite then started **The Kettle Warden** on
the phone screen (render size 1869×900).

| Check | Result |
|---|---|
| Players reported by the renderer | 8 |
| Frame windows | 23 windows, 2760 frames |
| Callback rate | minimum 59.99 Hz |
| Callback time | worst p50 16.684 ms, max 19.942 ms |
| Crashes / GL errors | 0 |
| GC | 4 collections across 4 sampled windows; 3 of those windows had a collection |
| Thermal status | 0 |
| Boss HP at the end of the capture | 2500/2500 |

At about 2 seconds all eight were at 100 HP. At the end of the ~45 s
capture, P1 was at 20 HP, P4 at 5 HP, and P2, P3, P5, P6, P7, and P8 were
down. The results card later read “The party fell at 0:49.43.” The pads
have no analog triggers, so the scripted A taps do not charge a throw and
the boss took no damage. Shots: `8pad-lobby.png`, `8pad-fight-start.png`,
`8pad-fight-mid.png`, `8pad-fight-end.png`. Log: `8pad-fight-frames.log`.

## Old install: the map still had Main Street

On `0.1.110-cutscene`, standing on Portland Street, the world map did not
match the RT-13 grid in `gameplay/world.h`:

- Two unvisited rows were drawn above Worcester Common. Current map order
  starts with the Common.
- The Common row said “locked: west and south gates.” The current Common
  has no west gate.
- The Common’s cross-street read “Main Street to Kelley Square.”
  `tests/world_map_tests.cpp` requires that the Common and Kelley Square
  are not neighbors. That south street is Foster Street to Norwich Street.

Shot: `old-build-map-main-street.png`. Portland’s own west gate on that
build did agree with itself: the map said the west gate was locked, and
the prompt said a boss guards the west street to Worcester Common.

## Build fix required to install current main

`./gradlew :app:assembleDebug` for the Pixel failed under `-Werror`.
`gameplay/shop_interior_visit.h` had sixteen `break` statements indented
as if they belonged to the inner `for`, which clang reports as
`-Wmisleading-indentation`. Each `break` now sits on the outer `switch`
case. The dressing for each venue is unchanged. That is the binary that
was installed.

The new APK could not update the old install in place
(`INSTALL_FAILED_UPDATE_INCOMPATIBLE`). The old package was uninstalled,
`0.1.111-b92064ac` was installed, and the campaign prefs were restored.

## Topology pass on 0.1.111-b92064ac

Handheld, landscape framebuffer 2404×1080. One virtual pad. Continued
slot 1 (Day 2, seals 2/14, explored 8/12). The map was scrolled and read
with OCR. Shots: `map-0.png`, `map-2.png`, `map-4.png`. Full OCR:
`map-all.txt`.

| District | Map text | RT-13 grid |
|---|---|---|
| Worcester Common | Locked south gate only. Glassbeak’s door is on the east side. | No west gate. South is the Chalk Comb gate. |
| Portland Street | Current area. Locked west gate. South on Green Street and Franklin Street to Southbridge Street. | West is the Common. South is Southbridge. |
| Worcester Public Market | South on Shrewsbury Street to Quinsigamond Lake. | South is the Lake. |
| Canal District | Locked west and east gates. | Tonkotsu west, Kettle Warden east. |
| Kelley Square | Locked west gate. South on Grafton Street to Shrewsbury Street. | No street north to the Common. |
| Southbridge Street | North on Green Street and Franklin Street back to Portland Street. | |
| Quinsigamond Lake | North on Shrewsbury Street back to the Market. | |
| Shrewsbury Street | North on Grafton Street back to Kelley Square. | |

Elm Park, Norwich Street, and both Technocopia floors are the unvisited
rows, in that order. Main Street is not a gate. Foster Street is not
printed because Norwich Street is unvisited, so the map does not name
that exit yet.

Walking agreed with the same grid:

- Portland’s west gate refused the crossing: “A boss guards the west
  street to Worcester Common.” (`walk-Portland-West-0.png`)
- Walking east from Portland reached the Market. On the way the card
  said “East street: Worcester Public Market ahead.” At the Market,
  Green Street “runs west to Portland Street and east to Canal District.”
  (`walk-Portland-East-1.png`, `walk-Portland-East-2.png`)

The south push after that arrival stayed on the Market front and did not
reach the Lake. The map already names that south street. `findings.txt`
marks the east and south walks as failures because the arrival card did
not contain the `WALKING |` prefix the scorer looks for. The screens say
the east walk arrived at the Market.
