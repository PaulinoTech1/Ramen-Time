# Worcester flavor pass (2026-11-07)

Boss direction: speech bubbles more exciting, different noise cues, more
interactive, and load the game with Worcester detail: the number 508, the
word "woostah", and real Worcester business names ramen-ified. In this world
everyone only sells different types of ramen.

## Verified real names (web search, 2026-11-07)

All 28 checked names exist in Worcester. The eight storefronts that
were in `gameplay/world.h` (`kWorldShops`) were (removed 2026-12-14,
Living Worcester Phase B PR1: the list was cycled as a false
"nearest ramen shop" by chunk index, Boss doc section 6; the names
below are the historical record, not live guide text):

- Market: Worcester Public Ramen Market (160 Green St), Kuru Kuru Ramen
  (160 Green St, inside the market; canon anchor, already sells ramen),
  BirchTree Ramen Broth Company (138 Green St), George's Coney Ramen
  (158 Southbridge St, since 1918).
- Canal: Bay State Ramen and Soup Room (112 Harding St; Boss's example),
  Armsby Ramen Abbey (144 Main St), Polar Ramen Park (100 Madison St),
  Union Ramen Station (2 Washington Sq).

Left out deliberately: Flying Rhino Cafe (permanently closed) and O'Connor's
(closure reported March 2026, conflicting sources). Chashu Ramen + Izakaya
(38 Franklin St) already sells ramen, so it needs no rename; it is the
"original" shop the others copied, along with Kuru Kuru.

Area names: "Worcester Public Ramen Market" and "Canal Ramen District -
Green / Harding link". District signage: "Woostah, the city of 7 Bowls, MA
01610 - every storefront sells ramen. Daily special: call 508-555-RAMN."
(555 range is fictional; 508 is Worcester's real area code.)

## Landmarks (Boss, 2026-11-07)

Worcester's "City of Seven Hills" becomes the city of 7 Bowls. Seven more
ramen-ified places live in `kWorldLandmarks` in `gameplay/world.h` and are
listed in the district text:

- Great Bowl Valley (Great Brook Valley) - the valley neighborhood, where
  the broth runs deep.
- Worcester Broth Center (business center) - downtown, where every deal
  closes over noodles.
- The Scroll & Bowl Library (Worcester Public Library) - traditional ramen
  shop aesthetics mixed with an archival theme.
- Venture Slurp (Venture X coworking) - the tech hub, where everyone
  aggressively slurps noodles while coding.
- The Chashu Collective (Crompton Collective) - melt-in-your-mouth braised
  pork belly (chashu); rare bowls, antique chopsticks, vintage ramen merch.
  Boss listed it twice; it is one entry.
- Bocado Tare Bar (Bocado Tapas Bar) - mix and match small, modular flavor
  shots for your ramen bowls. The flavor-shot mixing is a future gameplay
  hook, not a mechanic yet.
- Wachusett Stock Yard (Wachusett Brew Yard) - cooking stock and live
  livestock, the same word twice.

## Speech bubbles and noise cues

- C++ model (`gameplay/conversations.h`): each of the six speakers has a
  glyph, a #RRGGBB color, a delivery tone per line (neutral, excited, shout,
  whisper, laugh, thoughtful), and a distinct blip pitch (330-880 Hz, 60-120
  ms). `chatText()` emits a `[TONE]` tag and the speaker color; the old
  `SPEAKER:` prefix and the cat-safety notice are unchanged.
- `CuePlayer.java`: synthesized tones, no audio assets. Pop + speaker blip
  when a bubble opens; descending slurp sweep when a bowl is eaten.
- `GameActivity.showHud` now takes a `CharSequence` and styles the bubble
  line from the tone tag and color (shouts bigger + bold, whispers smaller +
  italic). `chatCue()` JNI packs blip Hz/ms for the player.
- Java + native bridge are written carefully but UNVERIFIED on device: no
  JDK or NDK on the host VM, so they do not compile here. The C++ model and
  all host tests are verified green.

## Tests

- `dialogue_tests`: bubble style/color/cue distinctness, tone tag and cue
  match per speaker, Woostah + 508 present in NPC lines (181 checks).
- `world_tests`: Bay State Ramen and Soup Room present, Woostah + 508 in
  district text, Market area name (804,919 checks).
- `restaurant_tests`: counter header names Woostah and the 508.
- Full regression: 24/24 ctest suites pass + profile_bench.
