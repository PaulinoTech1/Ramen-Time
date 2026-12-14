# Public Art in Ramen Time

The Art of Worcester (Boss directive 2026-11-07 ~16:41 ET) and The Walls of
Worcester (Boss directive 2026-11-07 ~16:55 ET). Two directives, one registry:
`gameplay/public_art.h`. A verified real-world reference is NOT permission to
reproduce the artwork. Every entry carries an asset status; nothing here claims
a license. Placeholder art only until an entry reaches AUTHORIZED_REPRODUCTION.

## Registry

`PublicArtwork` fields: id, title, artists (up to 3), year, real location,
host building, game area (`AreaId::Count` = not yet placed; its geography
arrives in a later milestone), category, asset status, interaction, and a
verification/rights note. `validArtRegistry()` enforces unique ids, non-empty
attribution/location, year 1900-2026, a placed area that exists, and
OpticalViewer only for optical art.

Asset statuses: REFERENCE_VERIFIED, LICENSE_PENDING, AUTHORIZED_REPRODUCTION,
ORIGINAL_INSPIRED_ASSET, RETIRED_OR_RELOCATED. Historical statuses (Walls
directive): CURRENTLY_VERIFIED, HISTORICALLY_DOCUMENTED, REPLACED, REMOVED,
LOCATION_UNCERTAIN, NEEDS_REVERIFICATION. Do not use an old travel article as
proof that an artwork still exists unchanged in November 2026.

## M1/M2 (DONE 2026-11-07)

- **Totality** (totality_coney): Kai Griffiths and Ryan Gardell, 2017,
  158 Southbridge Street, George's Coney Island (in-game: George's Coney
  Ramen). Placed on Southbridge Street. LICENSE_PENDING, Inspect. Location
  and the Artifakt Studios credit corroborated by a 2026 street photo of the
  wall; title, artists and 2017 date per the directive's Artifakt Studios
  reference. The in-game host name check passed in code: George's Coney
  Ramen is already the established shop name in `kWorldShops`
  (historical: that list was removed 2026-12-14, Living Worcester
  Phase B PR1; the host-building name itself is unchanged).
- **Mooncake** (mooncake): Insane51, 2018, Federal Street side of the Hanover
  Theatre, 2 Southbridge Street. Unplaced until M5 (Hanover Theatre
  geography). LICENSE_PENDING, OpticalViewer. Red/blue anaglyph: the blue lens
  shows the embracing couple, the red lens shows the skeletons. Large viewing
  glasses by Michael D'Angelo (ninjamotofab), installed April 2021. Year
  disputed in sources: 2018 per contemporary festival reporting, 2019 per
  the artist's page as cited by Street Art Utopia; the registry records 2018
  with the dispute noted.

New suite `tests/public_art_tests.cpp`: 38 checks. Regression 64/64 green
with Historical Worcester M2 (before the Walls expansion below).

## M3 (DONE 2026-11-07)

- **Southbridge art environment (Totality wall)**: the first playable art
  environment. Totality stands on the side wall of George's Coney Island
  (in-game: George's Coney Ramen), 158 Southbridge Street, center of the
  street's north side, clear of Miss Ramen (west) and Hurricane Betty's
  (east). Square near the wall examines it, one verified fact per press:
  geometric faces, surreal detail, Kai Griffiths and Ryan Gardell, 2017 /
  Artifakt Studios, 158 Southbridge Street. LICENSE_PENDING is preserved:
  the examine text describes verified facts only, never claims a license,
  and no artwork pixels ship; rendering stays placeholder boxes until M4.
  New module `gameplay/totality_wall.h` (RTTOTALITY 1 persistence, JNI
  trio + GameActivity key totalityWall wired, UNVERIFIED on device) and
  new suite `tests/totality_wall_tests.cpp` (54 checks, registry-tied).
  Session integration covers the wall entry and the diner/wall
  separation; world text names the wall on Southbridge Street.
  Regression 69/69 green.

## Walls of Worcester roster (verified 2026-11-07, registry expansion DONE
2026-11-07; registry now 19 entries)

- **Marka27 family portrait**: Victor "Marka27" Quiñonez, 2016, Federal
  Plaza Garage, 570 Main St. The three most important women in his life:
  his wife and two daughters; the family did not know they were the models
  until completion. Tall, narrow, triangular composition; still present
  Sept 2026. Sources: Downtown Worcester BID mural tour, Discover Central
  MA, MassDayTripping. (The Marka27 photograph referenced in the directive
  did not arrive as a file in chat; verification was from public sources.)
- **Christina Angelina**: Federal Plaza Garage, 570 Main St, opposing side
  from Marka27 (left vs right per MassDayTripping). Massive portrait of
  strength and vulnerability.
- **Worcester Wall of Women**: lead Sharinna Travieso, contributing Jennessa
  Burks, unveiled Sat Oct 24, 2026, Franklin Street and Francis J. McGrath
  Boulevard. 120 feet, 40 women, ~40 gallons of paint, $65k project, large
  painted QR code at the Franklin Street end. Replaced Mother Maiden Crone
  (Travieso's first public work, on the wall 10 years); never render both on
  the same wall. Sources: Telegram Oct 24 2026, YWCA.
- Further roster (all registered in the expansion, all unplaced until the
  downtown geography exists; year 0 means unverified, never invented):
  Morgan Blair (Mechanics Hall, 321 Main), OG Slick + Arlin Graff Bird #6
  (Palladium, 261 Main), Askew One + Sydney James (YWCA, 1 Salem; the 2016
  YWCA works may have been painted over, current state needs
  reverification), Greg Mike (3 Salem), WRDSMTH (library), Tavar Zawacki
  (DCU Center, 50 Foster), Ben Johnston (832 Main), TomBob (Jacob Hiatt
  School, 772 Main), Max Sansing (Chandler Elementary, 114 Chandler; Major
  Taylor tribute, Historical interaction), Austin TX (Salem/Franklin,
  artistCount 0: the Jason Eatherly suggestion is NOT recorded as fact),
  The Block Player (Main/Chatham, artistCount 0, never attributed to
  POW! WOW! without evidence). Newer works: You Belong Here (Rinna,
  library, 2024); The More I Wonder, The More I Love (Worcester Art Museum,
  2025, interior only: do not place it on a public exterior wall).

## Dependency

The Federal Plaza Garage, the Wall of Women, and the rest of the downtown
roster need downtown geography that does not exist yet (no Main Street /
Federal Street / Franklin Street area). Registry expansion lands first; the
garage environment (Phase 2) needs the downtown area build.

## Not yet built

M4 large mural rendering, M5 Hanover Theatre area, M6 optical viewer, M7 anaglyph simulation,
M8 accessibility, M9 Federal Plaza Garage, M10 Salem Street, M11 Mechanics
Hall, M12 Palladium, M13 DCU Center, M14 WooBoxes, M15 additional
neighborhoods, M16 art journal, M17 map integration, M18 NPC reactions,
M19 performance, M20 Android validation (Boss's hand).

## Verification levels

Host C++ tests only. All JNI/Java/GL rendering is UNVERIFIED on device until
Boss builds on the Pixel. No artwork is reproduced in shipped assets without
permission; placeholders only.
