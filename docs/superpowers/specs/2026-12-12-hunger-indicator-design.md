# Hunger indicator and per-encounter hunger: design

Date: 2026-12-12 · Status: approved by owner 2026-12-12 (option 1 added the same day)

## Intent

Players can't tell they're hungry without reading the dense counter
panel ("Fullness 37 PECKISH · Tickets 4 · Tray 1/6 ..."). Give each player a
glanceable cue that doesn't add to the HUD: an **H over their own character**
and a **growl on their own controller**. At the same time, make hunger a
simple fight-to-fight resource rather than something that drains on a timer.

## Rules (owner decisions)

- Hunger affects **only the starting stats of a boss fight**
  (`fightStartFor` in `gameplay/restaurant.h`: Starving 90 HP / 9 eggs,
  Peckish 100 / 12, Satisfied 100 / 14, Full 100 / 16. HP is a percentage of build max HP).
- **Every boss fight uses hunger (owner decision, option 1).** Today only the
  Market Golden Chicken rematch (`startHungryFight` → `applyHunger`) does;
  the regional, open-world, Golden-rematch and Susano encounters start at full
  build HP regardless. After this change they all start from the hunger
  tier. Boss Suite practice fights and the scripted opening fight stay
  unaffected.
- **After every boss encounter, each present player gets a little hungrier.**
  The per-tick drain during fights (`hungerTick`, −1 per 600 ticks) is removed.
- Indicator: **approach A**, described below.

## Approaches considered

- **A. Minimal (chosen).** H only at Starving (the only tier with a penalty);
  one growl when a player drops a tier after a fight; one reminder growl at a
  boss gate or on "Challenge again" while Starving.
- **B. Two levels.** Dim H at Peckish, bright H at Starving, growl on every
  drop. Rejected: players spend much of the game at Peckish, so the H would
  be on screen most of the time, which is the clutter the owner wants to avoid.
- **C. Only near decisions.** H hidden while exploring, shown near a boss gate
  or at the counter. Rejected: players can't plan their next meal ahead of time.

## Design

### Hunger step (my calls, owner to confirm)
- **−15 fullness per encounter, win or lose**, applied once when the
  encounter ends (where `progress.observe(...)` reports a result), to each
  player present in the fight. A meal of about 75 keeps the Satisfied bonus for
  about two fights; doing nothing reaches Starving after two fights.
- **The scripted opening Golden Chicken loss does not count.** A new player
  shouldn't leave the tutorial closer to Starving.
- **There is no way to flee a fight.** Square/Collect retreat is refused while
  a fight is active (`retreatToMarket`). A fight ends only by a win or a
  wipe, and both count.
- Fullness is clamped at 0. The constant is named (e.g. `kHungerPerEncounter=15`).
- Save format: keep the `decayTicks` field so old saves still load; it is
  no longer incremented and has no effect.

### H over the head
- Shown above a player's existing number tag (1–12) **only while that
  player's tier is Starving**, in exploration and at the counter. Hidden in
  fights and cinematics, because hunger can't change mid-fight anymore.
- It's a letter shape, so it reads without relying on colour (colourblind-safe).
  Colour: a warm red, as an extra cue only.
- Per player: only Starving players show it, never the whole party.

### Growl (vibration)
- New `Feedback.Event.HungerGrowl` with its own waveform in `HapticPatterns`
  (low–short–low, e.g. `{120,60,40,60,160}`). It must pass the existing check
  that every pattern feels different from the others.
- It fires, per player, on that player's own controller (or the phone if they
  play by touch, through the existing fallback):
  1. **when a fight ends and the player's tier drops** (e.g. Satisfied→Peckish,
     Peckish→Starving), once. This happens right after a fight, when the controller is quiet;
  2. **one reminder** while Starving when they reach a boss gate
     ("A boss waits just inside") or highlight "Challenge the Golden Chicken
     again". At most once per approach, never repeating.
- Carried by its **own consume-on-read mask** (a new JNI call), not a new bit
  in the per-player `events` mask: `events` travels to Java as a `float` in the
  snapshot and bits 0–24 are all in use, so a bit 25 would be corrupted by
  float rounding. It plays as a vibration only, with no sound.
- The fight-end growl waits about 1.5 s, so it never overlaps the existing
  BossDefeated / PartyDefeated vibration that plays at the same moment.

### Tests
- `restaurant` tests: −15 per encounter, the clamp, the opening loss excluded,
  wins and wipes both counted, and the tier changes.
- Remove or rework tests that assumed the per-tick drain (search for `hungerTick` and
  `kHungerDecayTicks`).
- Re-run the balance suites (`balance_depth*`): starting stats now depend on
  how many fights since the last meal rather than on fight length.
- Java: the waveform-distinctness check covers `HungerGrowl`; the vibration router
  sends it to the right player.
- Hardware: feel the growl on a real controller; see the H on the external
  monitor at Starving.

## Not in scope
- No new HUD text, bar or meter. No change to the menu, prices or the fullness
  each food gives. No change to what each tier does to starting stats.

## Left to the builder
- The H is a 7-segment "H" (segments UL, LL, UR, LR, M; mask `0x76`) built
  with the existing `gameplay/player_number.h` boxes, on its own dark plate just above
  the number tag. Because it's ordinary model parts, both renderers draw it with no new
  renderer code.
- Boss Suite fights are **excluded** from both the hunger step and hunger
  starting stats (practice mode; my call).
- **Restarting a fight from Pause doesn't count as an encounter ending** (my
  call): the fight is redone, so no hunger is dodged, and counting it would
  punish retries.
- Players who left a regional fight before it ended (`regionalParticipantMask`)
  still get the hunger step: they took part in the encounter.
