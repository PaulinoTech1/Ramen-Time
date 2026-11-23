# World navigation and clutter — design

Date: 2026-11-16. Source: Boss's RT_2 play-test on the Pixel 10 Pro XL with a DualSense.

## Why

Walking around Worcester is hard work. Boss ranked the problems in this order:

1. **Things block the view.** Buildings and tall props cover the player.
2. **"I don't know where to go."**
3. **Buildings get in the way.**
4. **Too much on the screen at once.**
5. **NPCs make it hard to pick the right building.** Talking and entering compete for the same Confirm press.

The game is meant to be played on a PS5 controller. Boss does not want new HUD furniture: information should live in the world, over or under the characters.

**Success:** a player can walk any street with their chef always visible and always know which way to go. One button press reaches the thing they meant: a person or a door.

## Goals
- No building or tall prop ever hides a player.
- A glance at your chef tells you which way the next objective is.
- The thing Confirm will act on is always visible in the world before you press.
- The exploration screen carries less text by default.

## Non-goals
- No change to the camera angle, which was option C and was rejected.
- No transparency or fade effects. The renderer has no alpha path.
- No map redesign. The world map stays as it is.
- No new buttons. This must fit inside the agreed DualSense plan (see `dualsense-button-plan`).

## Anti-goals (a failure even if it works)
- Adding a corner HUD, minimap or quest tracker.
- A wayfinding marker that itself clutters the screen, such as a full trail or blinking icons.
- Buildings that flicker as players walk past.
- Any change to collision, triggers, NPC positions or gameplay rules. This is presentation and target selection only.

## Constraints
- **Camera:** the camera is a fixed oblique projection (`gameplay/camera.h`: tilt .8/.55, offset −1.6). Anything with a larger world z (the camera side) and some height is drawn over whatever lies north of it.
- **Rendering:** scenes are static cached models built per area (`gameplay/scenes/*_scene.h`, `npc_mesh_cache.h`, the `render_cache` path). A cutaway must not rebuild a whole area every frame. The render budgets in `render-budgets.md` forbid per-tick rebuilds.
- **Players:** up to 12, so every rule works per player and in combination.
- **Verification:** host tests stay green (235 suites), and `HOST_BENCH_CHECKSUM` changes only if the simulation changes, which it must not.

## Approaches considered (blocked view)
- **A. Cutaway (chosen by Boss).** Buildings and tall props between the camera and any player drop to a low stub, then snap back once no player is behind them. Keeps the city's look; per-building work.
- B. Always draw the near side of each street short. Simple and permanent, but streets look half-built.
- C. A steeper camera tilt. It only reduces blocking, flattens every scene including fights, and the projection is shared with cinematics.

## Design

### 1. Cutaway (blocked view, buildings in the way)
- **Split each area's scene into occluder groups.** These are buildings and tall props (height > 1.2 world units: trees, poles, signs, awnings, building blocks). Each group has its world AABB and two prebuilt meshes: full and stub. The stub keeps every part below about waist height (y ≤ 0.6), so the footprint, doorway and ground details stay visible.
- **Test each frame:** a group is "blocking" when any present player's projected screen point (feet, plus head at height 1.5) falls inside the group's projected screen rectangle, and the group's front face is on the camera side of that player (group max z > player z).
- **Draw:** blocking groups use the stub mesh and everything else uses the full mesh. Both are prebuilt, so switching is a draw choice, not a rebuild. The rest of the area stays one cached batch.
- **Avoiding flicker:** a group goes back to full height only after no player has been behind it for 20 ticks. Hysteresis also covers players standing right on the edge.
- **Scope:** every exploration area, plus regional fights held in those areas. Interiors keep their current look unless an interior prop blocks a player, in which case the same rule applies.
- **Tests:** host tests check the projected-rectangle test, the hysteresis, the 12-player union, and that a stub never contains a vertex above the stub height. The collision and trigger tables must be byte-identical before and after.

### 2. Wayfinding arrow ("where do I go")
- **What it is:** a small flat arrow on the ground under each present player's feet, in a warm accent colour. It points toward that player's next waypoint.
- **Where it points:** the objective already exists (`explorationGoal()` / the "Next:" text). It becomes a target: in the objective's area, the arrow points to the objective's door or spot; in any other area, it points to the gate on the first step of `mapRoute()` from the current area.
- **Hidden** when the player is within 1.5 units of the waypoint (you're there), during conversations, while the map is open, and in fights.
- **One mesh, rotated in the shader,** like the facing tag on the player model, so it never forces a rebuild.
- **Tests:** a host test checks the waypoint for each objective state and area, that the arrow faces the first route gate, and that it hides at arrival.

### 3. What Confirm will act on (NPC versus building)
- **One target list:** the existing per-player talk candidates (`talkCandidates`) grow to include doors and examinable buildings within reach. People and places then share one list.
- **Default pick:** the candidate most in front of the player (smallest angle to their facing), with distance as the tie-breaker. Today proximity alone decides, which is why a passing NPC steals the press meant for a door.
- **Shown in the world:** the current target gets a thin ring on the ground, in the player's identity colour: under a person, or at the door's threshold. No text is needed to know what Confirm will do.
- **Changing target:** flick the right stick, which the existing "Flick the right stick to choose" mechanic already does for NPCs. It is extended to doors.
- **Tests:** host tests check facing-based selection order, that a door in front beats an NPC beside you, and that the flick cycles across both people and doors. Existing NPC selection tests keep passing, or are updated with the reason recorded.

### 4. Less on screen
- **Compact guide by default:** while exploring, the text panel shows only the nearest one or two action prompts (for example "Press X to enter Miss Ramen"). The objective line leaves the panel because the arrow carries it. The full guide stays in the pause menu's Quest Journal and on the map. The panel width drops from 420dp to fit a single compact strip at the top-left.
- **Player markers:** each head carries the player's number as a
  7-segment glyph in the player's identity colour on a dark plate
  (dots-to-numbers fix, Boss 2026-11-23; the earlier proposal of one
  small marker in the identity colour alone was superseded, because a
  colour-only marker would be colour-only identity).
- **Create still hides the panel completely,** and the forced-visible screens are unchanged. The Create-button fault Boss reported is diagnosed separately (RT_2 v32 logs `RamenInput`).
- **Tests:** Java checks cover the compact panel's line limit, and a host test checks one number glyph per player (tests/player_number_tests.cpp).

## Decided by Boss
- Cutaway (A) for the blocked view.
- "Go with your recommended fixing for everything here": the wayfinding arrow at the feet (option 1), facing-based targeting with a ground ring, and the compact panel.
- No HUD for items or targets, consistent with the D-pad item icon over the head.

## Left to the builder (my calls; Boss may override)
- Stub height of 0.6, tall-prop threshold of 1.2, and the 20-tick hysteresis.
- Arrow colour and size, ring thickness, and whether the arrow pulses (default: no pulse).
- How occluder groups are identified per scene: tag at build time in each `*_scene.h`, or split by AABB clustering of parts taller than the threshold. Tagging is preferred for stability.
- Build order: cutaway first (Boss's top problem), then the arrow, the targeting, and the compact panel. Each ships as its own RT_2 build for a device check.

## Related, separate work
- The DualSense button plan: D-pad sauces plus the to-go bowl, R3 lock-on, L3 taunt, L2 aim/explore. It gets its own design document after this one.
- Create-button diagnosis (v32 logging).
