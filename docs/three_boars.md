# The Three Boars of the Zodiac

Boss directive, 2026-11-08 ~10:05 EST: rework the three existing
optional pig bosses (Chashu Emperor, Tonkotsu Titan, Truffle Tyrant)
mechanics-first for difficulty. No HP inflation: the solo baselines
(550 / 600 / 650, +350 per extra player) are ceilings to hold, not
raise (reduce if the mechanics lengthen the fight). Preserve the boss
IDs and all nine attack IDs. Pigs stay OPTIONAL, no regional seals,
rewards emperors_chashu / titan_paitan / truffle_mayu preserved.
Difficulty hierarchy: pigs > most regional chickens but < the opening
Golden Chicken, achieved by mechanics only. No one-shot attacks, no
stun chains, no long invulnerability. Per-boss test suites +
comparative difficulty suite (PIG-04) + Android validation (PIG-05,
Boss's hand) + integration (PIG-06).

## Zodiac identities (verified)

Verified 2026-11-08 against the sexagenary-cycle table (Wikipedia,
"Sexagenary cycle" / "Ganzhi") and Japanese eto references
(onmarkproductions.com, japanese-names.info, kodack.net, nembutsu.cc,
chinesezodiacyear.com). In-game almanac entries cite the cycle, not
these web pages.

The system: ten heavenly stems (jikkan 十干) x twelve earthly branches
(junishi 十二支) = 60 combinations, the sexagenary cycle (eto/kanshi
干支). Pairing rule: yang stems pair only with yang branches, yin stems
only with yin branches. All three stems below are yin, and 亥 (boar)
is a yin branch, so all three combos are legitimate cycle members.
亥 = boar (Japanese inoshishi 猪). "Boar" is the better Japanese
rendering; "Pig" is the Chinese-zodiac rendering of the same branch.

| Boss | Combo | Reading | Cycle # | Element | Years (current cycle) |
|---|---|---|---|---|---|
| Chashu Emperor | 丁亥 | hinoto-i (丁 = yin fire) | 24 | Yin Fire Pig/Boar | 2007, 2067 |
| Tonkotsu Titan | 癸亥 | mizunoto-i (癸 = yin water) | 60 (last) | Yin Water Pig/Boar | 1983, 2043 |
| Truffle Tyrant | 己亥 | tsuchinoto-i (己 = yin earth) | 36 | Yin Earth Pig/Boar | 2019, 2079 |

- 丁 (tei/hinoto): 4th stem, fire, yin ("younger fire", 火の弟).
- 癸 (ki/mizunoto): 10th stem, water, yin ("younger water", 水の弟).
- 己 (ki/tsuchinoto): 6th stem, earth, yin ("younger earth", 土の弟).
- 癸亥 is the 60th and final combination of the cycle, the year the
  pattern completes and restarts.

## Adaptation boundary

- LEGITIMATE: the three combos, their elements, their yin status,
  their positions in the 60-year cycle, and the readings above.
- ORIGINAL INVENTION (say so in-game): the elemental combat powers,
  the culinary personalities, the three pigs as characters, and any
  claim that tradition describes a Chashu Emperor, Tonkotsu Titan, or
  Truffle Tyrant. No such figures exist in the tradition.
- Do NOT claim these are three different zodiac animals. All three are
  the same animal (boar) in three different elemental years.

## PIG-01: Chashu Emperor, the Fire Boar (DONE, pushed this run)

Heat-control states. The Emperor carries a heat gauge (0-3): Simmer /
Warm / Boil / Overheat. Heat rises by 1 every time an attack
completes, capped at Overheat. Only a fully-charged egg cools him (1
heat per charged hit; uncharged eggs never cool). As heat rises his
attacks come faster: Braised Impact bursts at execute tick 30 / 25 /
20 / 15, Fat Render reaches full width over 120 / 90 / 60 / 30 ticks,
Rolling Roast rolls at 0.12 / 0.15 / 0.18 / 0.21 per tick. At Overheat
he vents: eggs deal +50% damage, the payoff for letting him run hot
(or for surviving the fastest attacks). Damage numbers never change
with heat (30 / 10 / 25), the solo HP stays 550, he still never stuns,
poisons, or grabs. The player controls the pace: charge eggs to keep
him cool and safe, or let him overheat and burn him down in the vent
window.

Implementation: gameplay/bosses/chashu_emperor.h (heat gauge, heat
effects, eggDamageTaken/onEggHit hooks); gameplay/boss_encounter.h
(the encounter applies eggDamageTaken to the base egg damage and
reports the hit via onEggHit after the damage lands, so a cooling egg
still earns the vent bonus; the other nine bosses implement the hooks
as identity / no-op). Registry rows, attack IDs, reward, and the
optional/no-seal status are unchanged.

Tests: tests/chashu_heat_tests.cpp (106 checks: heat rise + cap,
burst/render/roll tables by heat, charged-only cooling + floor,
Overheat vent 11->16 / 33->49, defeat resets heat, no one-shot, no
stun/poison/grab, encounter integration) + tests/pig_difficulty_tests.cpp
(PIG-04, 18 checks: max single hit Kettle 25 < Chashu 30 < opening
Golden 35; mean cycle rate ~0.098 < ~0.114 < ~0.239; HP ladder
400 < 550 < 600). Both suites wired into CMake + verify-gameplay.ps1.

## PIG-02: Tonkotsu Titan, the Water Boar (DONE)

Emulsion cycle. The Titan carries a four-state emulsion: Mixing /
Stable / Unstable / Separating. The cycle advances one step every time
an attack completes (Mixing -> Stable -> Unstable -> Mixing, wrapping).
Separating is never scheduled: only a fully-charged egg, landed while
the emulsion is Unstable, forces a controlled separation (240 ticks),
and while the broth is separated eggs deal +50% (an uncharged egg
11 -> 16, a charged egg 33 -> 49). Uncharged eggs never disrupt the
cycle; charged eggs in Mixing or Stable do nothing. Each attack
snapshots the emulsion at Telegraph, so a separation forced mid-attack
opens the damage window without cancelling the attack already in
flight. In Unstable the attacks grow more complex: the cage widens
(radius 2.5 -> 3.0), the ring bursts a second time (execute tick 90,
same 12 damage), and a third slick appears at the target's feet. The
cage always has a weak opening: a 90-degree sector, fixed at Telegraph
from the deterministic seed, where a player standing off the exact
center is not stunned (the center is the sector's apex and is never
safe). Damage numbers never change with the emulsion (0 / 12 / 15),
the solo HP stays 600, he still never poisons or grabs. The player
controls the fight: let the broth run unstable and burn him down in
the separation window, or keep it calm and fight him plain.

Implementation: gameplay/bosses/tonkotsu_titan.h (emulsion cycle,
snapshot, weak opening, third slick, second burst, eggDamageTaken /
onEggHit hooks, separationsForced telemetry). The encounter hooks are
the ones PIG-01 added; the Titan is the second boss to use them (the
other eight bosses stay identity / no-op). Registry rows, attack IDs,
reward, and the optional/no-seal status are unchanged. No world, JNI,
or session changes: the fight, trigger, and intro are untouched.

Tests: tests/tonkotsu_emulsion_tests.cpp (86 checks: cycle advance +
wrap + snapshot, charged-only separation + floor, 240-tick window,
no advance while Separating, weak opening at every angle + center
apex, cage radius by state, second burst by state, third slick by
state, mid-attack separation keeps the attack's twists, defeat resets,
no one-shot, no poison/grab, encounter integration: 600 HP ceiling,
uncharged 11 in Mixing and Unstable, forcing egg 33 with no bonus on
itself, separated egg 16, weak-opening escape at encounter level).
tests/pigs_tests.cpp (142 checks) passes UNCHANGED: the Mixing/Stable
behavior is the pre-PIG-02 behavior exactly, and the existing cage
assertions probe the center and the outside, never the weak sector.
tests/pig_difficulty_tests.cpp (PIG-04, 18 checks) passes unchanged:
no registry change.

## PIG-03: Truffle Tyrant, the Earth Boar (DONE)

Palate Trial judgment clues. The Tyrant carries a trial that runs
alongside the fight: every Perfect Plate attack presents three plates
in a row across the target, the real one at the target's feet and two
decoys 2.5 units to either side; only the real plate steams, and the
steam never moves after the trial is presented. An egg that has flown
at least 0.25 s (about 3 units, so an egg thrown from atop a plate
cannot judge it on the way out) and lands on a plate judges the
trial: the correct plate spoils the NEXT attack (a 15-tick telegraph,
then it fizzles without executing), a decoy hurries it (its telegraph
is 15 ticks shorter). One judgment per trial; an unjudged trial
expires when the attack ends, and the correct answer never changes
after commitment. The fragrance cloud has three states by execute
thirds (Fresh / Concentrated / Dissipating); while Dissipating the
fragrance is spent (no poison, no boundary), so the last third is
safe to enter. Each Critics' Rejection announces one of three
judgments, fixed at Telegraph: Rejection shoves away (the old
behavior), Revision reverses the shove (the safe side flips), Approval
opens the Tyrant instead of shoving (no shove; eggs deal half again,
11 -> 16 / 33 -> 49). Damage numbers never change (0 / 15 / 0), the
solo HP stays 650, he still never stuns. The player controls the
fight: read the steam and spoil his patterns, or fight him plain and
take the full telegraphs.

Implementation: gameplay/bosses/truffle_tyrant.h (trial, aroma
states, judgments, eggDamageTaken/onEggHit/tryPlateHit hooks);
gameplay/boss_encounter.h (the encounter checks tryPlateHit before
the boss hit, so a judging egg is consumed by the plate; the other
nine bosses return false); gameplay/session.h (RegionalFight
bossTrial/bossJudgment/bossAroma/bossTrialCorrect accessors, 0 for
other bosses); app/src/main/cpp/native.cpp (the snapshot grows 55 ->
59 floats, slots [55..58] carry trial/judgment/aroma/trial-correct;
drawRegionalFight draws the trial plates and the aroma cloud);
app/src/main/java/com/ramentime/game/controllers/GameActivity.java
(HUD lines for the trial, the Revision/Approval announcements, and
the aroma states). Registry rows, attack IDs, reward, and the
optional/no-seal status are unchanged. No world or session flow
changes: the fight, trigger, and intro are untouched.

Tests: tests/truffle_trial_tests.cpp (109 checks: trial presentation
through the real transition, steam fixed, decoys never dangerous,
arming, correct/wrong/one-judgment-only, spoiled and hurried next
attacks through boss and encounter, unjudged expiry, aroma thirds,
judgment invariants through the real transition, defeat reset,
encounter egg judgments with real thrown eggs, Dissipating stops
poisoning, Approval no-shove + 16, Revision shoves toward the
Tyrant). tests/regional_presentation_tests.cpp extended to 58 (the
four PIG-03 accessors). tests/pigs_tests.cpp (142 checks) and
tests/pig_difficulty_tests.cpp (18 checks) pass UNCHANGED: the
default judgment is Rejection and the Fresh/Concentrated cloud is
the pre-PIG-03 behavior exactly.

## PIG-04: comparative difficulty suite (DONE with PIG-01)

tests/pig_difficulty_tests.cpp. See the metrics at the top of this
file; the suite recomputes them from the registry every run, so a
later timing change that breaks the ladder fails loudly.

## PIG-05: Android validation (Boss's hand)

The Tyrant's trial, judgment, and aroma states now travel the Pixel
path: the snapshot carries them (slots [55..58]), the native draw
renders the trial plates and the aroma cloud, and the HUD names the
trial, the Revision/Approval announcements, and the aroma states in
text. The heat and emulsion states (PIG-01/PIG-02) still have no
Pixel visual: the vent window and the separation window both need a
visual read (the Emperor's color/steam at Overheat and the Titan's
broth state are not yet drawn). No JDK/Android SDK on this VM;
nothing here is device-verified.

## PIG-06: integration (pending)

All three reworks landed + the comparative suite + a full campaign
regression. PIG-03 is still the M6 mechanics; the ladder assertions
in PIG-04 already cover all three pigs' registry rows.
