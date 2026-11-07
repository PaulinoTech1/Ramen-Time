# Broth Walkers

A rare ambient comedy encounter paying tribute to the filming of *The
Walking Dead: Dead City* in Worcester, Massachusetts. Ordinary hungry
residents shuffle and say "Brooooooth..."; feeding them a bowl returns
them to normal. Not zombies, not hostile, no combat, no new enemy
faction, no mandatory quest, no copyrighted assets.

## What Boss authorized

Boss directive 2026-11-07 ~16:55 ET (Section 16: start with one complete
encounter near Norwich Street). The directive said "begin near Norwich
Street" but no Norwich Street area existed, so the choice was: build the
area first, or start on Portland Street. Boss answered 2026-11-07 ~17:20
ET: "build it all out." That is taken as the full option: the Norwich
Street area first, then the encounter there, plus the spawn system
covering the other modeled filming district (Portland Street).

## Verified filming facts

Season 2 (2024, crews from April 25): 8 Norwich St, 316-339 Main St,
Norwich and Foster, Portland and Franklin, Chandler Hill Park, Cedar St,
Ziggy Bombs, Union Station, Canal District. Season 3 (2025, September
to December): Bancroft on the Grid roof (50 Franklin St, September 22),
closed set inside Mechanics Hall (September 23), Mechanic St scene at
Main and Mechanic, Negan throwing bricks and an air conditioner at
zombies on Norwich, November 17-18 closures (Mechanic, Norwich,
Commercial, Main Foster-MLK, Foster, MLK Jr Blvd), December hordes on
Salem, Portland, Franklin, Mechanic, and Main, Denholm and McKay (484
Main St) as "New York City Hospital", Memorial Auditorium (150 extras),
Allen Court / 20 Franklin St.

Only Norwich Street and Portland Street exist as modeled areas, so only
those two districts are eligible. Main, Federal, Franklin, Mechanic, and
Union Station have no area yet; no walker ever spawns there. Never spawn
in Elm Park, Green Hill Park, or Technocopia. No cars anywhere: the
encounter stays pedestrian-and-scooter.

## Norwich Street

AreaId 8, west of Worcester Common, the west end of the outdoor chain:
Norwich <-> Common <-> Portland <-> Market <-> Canal <-> Kelley <->
Southbridge. Compressed geography: the real Norwich Street sits near
Main Street; here it anchors the west end so the existing area indices
0-7 stay unchanged. kWorldAreas 8 -> 9, kWorldChunks 32 -> 36,
RTWORLD 4 -> 5 (v4 records migrate with Norwich unvisited; v1/v2/v3
migrate with Southbridge and Norwich unvisited).

World map: Norwich is the first marker, routes are BFS-derived, so
Market to Norwich is 39 units and Norwich to Southbridge is 78. The
map destination cycling in GameActivity now covers all 9 areas (%9,
clear is Count 9); this also fixes the open follow-up from Historical
M2, where Southbridge Street (7) was not cyclable.

## The encounter

Implementation: `gameplay/broth_walkers.h`. One shared event for all
four players; the walker is fed exactly once.

- Spawn: 8% per eligible district visit (inside the 5-10% target), at
  most one event per in-game day, one roll per district visit. The roll
  is deterministic from the world clock's LCG constants and the world
  day, area, and visit count. Never the device clock, no new generator
  per frame. Blocked during cinematics, regional fights, chats, and the
  winter modal.
- Stages: Inactive -> Shuffling -> BrothRequest (a player comes within
  4 units) -> PlayerInteraction (Square, 240 ticks) -> Fed (posture
  straightens, speed returns to the ordinary 0.04/tick) ->
  NormalPedestrian -> Despawn -> Inactive. Ignored for 600 ticks, or
  left behind when the party leaves the district, the walker resolves
  offscreen by shuffling to a ramen shop. No punishment, no death.
- Dialogue: six variations by id (0 "Brooooooth..." through 5
  "Brrrrrooooooth..."), the employee line "Oh, come on. Not again.",
  the reveal "They haven't eaten.", the fed lines "Oh, thanks." /
  "Yeah. I skipped lunch." Dialogue is stored as ids, never strings.
- Movement: hunched shuffle at 0.01/tick toward the nearest present
  player (0.25x pedestrian speed), never fast, never hostile, no
  damage, no chase. No reward: no XP, no achievement, no quest.
- Persistence: RTBROTH 1 (`saveBrothWalkers` / `loadBrothWalkers`),
  wired into Session (`beginBrothWalkersRestore` /
  `restoreBrothWalkers`), JNI, and GameActivity like RTTURTLE and
  RTMISSRAMEN. A failed event never touches boss progression: this
  system holds no boss state at all.

## Verification

Host regression: 66/66 green (was 65/65), HOST_BENCH_CHECKSUM=2739
(unchanged: the bench traversal starts at the Market and walks east,
so the new west-end area does not move the digest; determinism holds).
New suite `tests/broth_walkers_tests.cpp` (172 checks): dialogue
variation, eligibility, rarity, daily cap, one roll per visit,
determinism, interaction, slow bounded movement, offscreen resolution,
return to normal, four-player sharing, RTBROTH roundtrip and corrupt
rejection, and Session integration (the encounter starts on entering
Norwich Street on a spawning day, Square feeds the walker, no fight
starts, boss progress untouched). Updated suites: world (Norwich walk,
RTWORLD 5, v3/v4 migration), world_map (Norwich routes), winter
(soak direction), scooter (RTWORLD 5 roundtrip).

## Gaps and next steps

- JNI/Java wiring is host-checked by signature and name only;
  UNVERIFIED on device until Boss builds on the Pixel.
- One walker per event in this first build. Section 5 allows one or
  two usually, occasionally three; extending the count is a later step.
- Stuggle Brother variation D ("THE BROTH HAS CLAIMED THEM!") is not
  built: it requires the Stuggle Brother to be nearby on his own
  schedule, and is extremely rare by design.
- The remaining documented filming districts (Main, Federal, Franklin,
  Mechanic, Union Station) need their areas built before walkers can
  spawn there. The Federal Plaza Garage (Walls Phase 2) and the
  downtown roster share that dependency.
- Environmental details from Section 11 (fictional zombie-movie
  poster, film-equipment prop, historical-information entry) are not
  built yet.
