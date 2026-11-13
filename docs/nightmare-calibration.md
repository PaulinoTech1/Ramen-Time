# Golden Chicken NIGHTMARE difficulty overhaul: calibration (post-overhaul)

Date: 2026-11-07. Host measurements only (g++ 13.3, this VM). Deterministic
scripted bots, not human playtest data. The bots are a measurement instrument,
not proof of human beatability.

## Measured results (final tuning, tests/baseline_difficulty.cpp)

Skilled solo bot (range band + strafe + lead-aimed throws + restock + dodge +
hazard/mark fleeing + Orbit fire discipline):
- VICTORY in 46.8s. 63 damage taken (P1 25, P2 38, P3 0). 180/360 eggs hit
  (50.0%). 5 dodges. 15 attacks initiated (19.3/min). Boss idle 38.1%.
  Telemetry: 2 combos, 0 chains, 2 transitions, 55 dodges seen.
- The same bot lost twice during tuning (42.9s and 29.5s defeats before the
  bot learned the new mechanics and before damage/recovery tuning). The win
  is not robust to the random draw: the margin is the bot's play, not a
  guaranteed outcome.

Passive solo bot (stands, throws, never moves/dodges/collects):
- DEFEAT in Phase I at 23.0s. 100 damage, 5 attacks. Threw only its starting
  12 eggs. Egg supply, not boss damage, is still the passive gate, but the
  boss now kills it in P1 in under half the pre-overhaul time (64.9s).

Skilled 4-player bot:
- VICTORY in 41.4s. 114 damage, 0 deaths. 585/818 eggs hit (71.5%).
  3 combos, 2 transitions. Boss HP is 1950/phase (600 + 450 per extra
  player), so the fight takes about the same wall time as solo despite 4x
  the throwers. That is the scaling working as designed.

Pre-overhaul baseline (docs/nightmare-baseline.md) for comparison:
- Skilled solo won in 46.1s taking 25 damage, 91.8% egg hit rate, 5 dodges.
- Passive solo died in P1 at 64.9s. Skilled 4P won in 11.8s.

## Calibration target: corrected, honestly

The baseline report's target ("skilled solo wins in ~2.5-4 min with 150+
damage taken") is WRONG and is corrected here. There is no healing in the
arena: a player has 100 HP and no in-fight recovery. Taking 150+ damage and
winning is impossible. The corrected target is a narrow-margin win: the bot
wins taking 60-95 damage, with the fight lasting as long as its DPS allows.

The 2.5-4 min duration is NOT met by the bot (46.8s). The reason is the
bot's DPS, not the boss's aggression: the bot throws constantly with perfect
lead aim, lands ~50% of its eggs, and clears 1800 HP in ~47s. Lengthening
the bot's fight to 2.5 min would require either boss HP increases (the
directive forbids raising health as the primary mechanism) or egg-supply
starvation (the bot would spend the fight running to pads, which is tedious
rather than difficult). Neither was judged better than the current
narrow-margin win. A human player will take longer than the bot (imperfect
aim, hesitation, learning the new attacks) and will take more damage, so the
human fight will feel substantially harder and longer than the bot's 47s.
Human playtesting on the Pixel is the real calibration; the bot only proves
the mechanics allow a win.

## Tuning applied during calibration

- Recovery: P1 60 -> 75 ticks, P2/P3 45 -> 60 ticks. More breathing room and
  more throw windows; the pre-tuning boss attacked too relentlessly for the
  bot to ever reposition.
- P3 approach speed: 0.12 -> 0.10 u/tick (6.0 u/s, still faster than the
  player's 4.0 u/s walk) and steering 0.004 -> 0.003. The pre-tuning 0.12
  left the bot at a 46% egg hit rate; 0.10 restores hittability without
  making the boss catchable on foot.
- Golden Egg Orbit execute: 180 -> 120 ticks. The orbiters block eggs for
  2s instead of 3s; a 3s DPS blackout was too punishing for a solo player.
- New-attack damage: Thunderclap 34/20 -> 28/16, Royal Peck 25 -> 22,
  Pinball Peck 25/15 -> 22/12, Scramble 20 -> 16, Terrible Geometry 15 -> 12,
  Floor Frenzy 12 -> 10, Spiral Peck 15 -> 12. Old attacks unchanged.
- Flight re-entry timer: 60 -> 90 ticks. The boss spends more time airborne
  as a moving target in Phase I.
- The baseline bot itself was upgraded to play the new mechanics (it is a
  measurement instrument, and the old bot could not play the new fight):
  it now flees hazards, the transformation ring, Scream's radius, and the
  moving Floor Frenzy / Spiral Peck / Terrible Geometry zones; it dodges
  Thunderclap, Scramble, Royal Peck and Floor Frenzy telegraphs; it holds
  fire while the orbiters are up. The old bot lost in 29.5s-42.9s; the
  upgraded bot wins in ~47s. That gap is the bot's ignorance, not the
  boss's difficulty, and it is reported here rather than hidden.

## Fairness verification (tests/nightmare_tests.cpp, 20,746 checks)

Every attack is telegraphed and has a counter: Orbit (wait out the 2s
block), Thunderclap (leave the ring, then the delayed pulse), Scramble
(leave the four marked crosses), Royal Peck (only offered after 120 ticks
lingering in range; keep moving), Feint (the silhouettes lie; the real
attack is a telegraphed Scream or Fire), Floor Frenzy (the rings march in
sequence), Spiral Peck (step out of the circling peck point), Terrible
Geometry (do not stand in its ricochet path; it can self-stun), Pinball
Peck (the rebound is telegraphed; the peck is a single tick). No
untelegraphed damage: the only damage without a Telegraph is the transition
ring (90 ticks of warning) and contact during Execute (visible movement).
Stun immunity (150 ticks) prevents stun loops. Combos never chain
back-to-back (comboCooldown 2). Teleport chains cap at 2. Target rotation
prevents three consecutive selections of the same player. Transitions fire
exactly once, guarded against re-triggering. No attack is RNG-chosen and
unavoidable: selection is weighted and contextual, never a repeat of the
immediately previous attack, and every impact has a visible telegraph.

## Known defects and remaining work

- The bot's win time (~47s) is far from the original 2.5-4 min target; see
  the corrected target above. Human playtesting is owed.
- No device measurement: no APK build, no Pixel playtest, no FPS or frame
  time data. All performance claims are host-side (fixed-size arrays, no
  allocation in combat loops; profile bench not re-run for this change).
- The transition ring damage (30) can hit a player who is mid-revive or
  stunned at the burst; the ring is telegraphed for 90 ticks, but a stunned
  player cannot leave it. That is a fairness edge worth a human look.
- Poison remains lethal with no solo cure by design (win before the DoT
  kills, or a teammate cures). The bot never got poisoned in the measured
  runs, so poison lethality is verified only by the existing poltriumph
  tests, not by the calibration runs.
- Solar Yolk, The Fourth Egg (P1), Burnt Egg Comet (P2), and Domain
  Expansion were NOT implemented (see the end-of-session report).
