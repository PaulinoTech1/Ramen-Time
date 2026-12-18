# Pixel gameplay traversal validation — 18 December 2026

## Scope and build

This exploratory playthrough looked for places where the player could become trapped during normal gameplay on a Pixel 10 Pro XL running Android 17, in the main Android profile. The installed package was `com.ramentime.hwtest`, version `0.1.130-slot-focus`. It was built from repository commit `8ec0e54a` plus local, uncommitted changes. **The exact tested source is not available at that GitHub commit**, so the commit alone does not reproduce this build.

## Observed traversal

- The player crossed west from Market to Portland Street ([screenshot](west.png)) and traveled east through Market to Canal District ([screenshot](returneast.png)).
- A westward exit attempt in Canal District produced a locked-gate prompt ([screenshot](canalwest.png)). Using Collect returned the player to Market ([screenshot](collectreturn.png)); the session also encountered a fortune dialogue.
- After returning to Portland, the player moved away from an obstruction ([screenshot](northescape.png)). The player subsequently reached a scene displaying the Miss Ramen objective ([screenshot](southmove.png)); the precise area transition was not conclusively established from the evidence.
- A northbound return was attempted, but successful return was not confirmed ([screenshot](northreturn.png)).

No unrecoverable player trap was confirmed in the observed portions of this session. This is not evidence that all areas or routes are traversable. The captured crash log for this session was empty; that observation does not establish that the entire game is crash-free.

## Related fix and verification

An earlier playthrough reproduced a save-slot dialog gamepad Confirm failure in version `0.1.129`. A local fix in `ControllerActivity.java` was included in the installed `0.1.130` build. On the Pixel, Confirm was then observed to work for Continue and for choosing an empty New Game slot. The Android build and unit tests passed for that build. These checks do not establish complete save compatibility or full-game controller coverage.

## Remaining work

- Confirm the attempted northbound return and exercise both directions of each visited transition.
- Explore the remaining areas, gates, corners, obstacles and combat exits for recoverable and unrecoverable traps.
- Publish the exact tested source changes or otherwise preserve a reproducible build before attributing these results to a GitHub commit.
- Expand controller and gameplay coverage; this report does not claim a completed twelve-controller playthrough.

Evidence shown here is selected from the local `artifacts/pixel-traversal-20261218` session. Earlier save-dialog evidence and build logs are in `artifacts/pixel-playthrough-20261218` locally.
