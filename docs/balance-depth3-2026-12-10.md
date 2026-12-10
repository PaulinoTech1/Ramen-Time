# Balance depth pass 3: all 19 bosses, evolved instrument (2026-12-10)

Base: main `6c69a965`. Instrument: the shared archetype policies in
`tests/archetype_policy.h` (zone-reading, charge-throwing,
revive-channeling; the PR #59/#66 instrument unioned at balance
depth 2 merge), driven through `Session::step`. Depth 2 measured 17
regional bosses with the pre-union policy and its doc says re-measure
before quoting outlier numbers; this is that re-measure, extended to
all 19 bosses. Golden rematch and Susano launch through
`startSuiteEncounter` (same construction as the campaign starters, no
campaign guards). Probe grid: 19 bosses x party sizes 1/4/12 x 5
archetypes (aggressive, passive, support, defensive, stochastic) x 8
seeds = 2,280 fights, budget 28,800 ticks (8 minutes) each. The
permanent suite `balance_depth3` re-runs the grid at 2 seeds (570
fights) and pins the structural results.

## Instrument limits, stated plainly

Base stats only: 100 HP, no builds, levels, soy, mastery, or Domain.
A real party reaching the Golden rematch or Susano carries all of
those, so endgame cells measure the instrument floor, not shipped
difficulty. No boss numbers change in this batch; outliers are
recorded for Boss, and the Golden rematch outlier stays his call.

## Results

Outcomes over 2,280 fights: 1,802 wins, 478 wipes, 0 timeouts. Every
fight resolves inside 8 minutes; longest fight 9,900 ticks (165s).
No soft-lock at any party size.

Win rates by archetype (of 152 fights each: 19 bosses x 8 seeds):

| Party | Aggressive | Passive | Support | Defensive | Stochastic |
|---|---|---|---|---|---|
| Solo | 121/152 | 6/152 | 88/152 | 69/152 | 118/152 |
| 4P | 144/152 | 124/152 | 141/152 | 140/152 | 139/152 |
| 12P | 144/152 | 136/152 | 144/152 | 144/152 | 144/152 |

At 4P and 12P, aggressive wins every non-Golden fight (144 = 18
bosses x 8 seeds; the 8 losses are Golden). At 12P the only
non-Golden losses in the whole grid are passive Susano (0/8). Passive
solo wins 6/152, all against RailConductor, taking 40-80 damage over
66-91s: low pressure at seal 4, not a free win. Passive play does not
trivialize anything at any size.

Aggressive party by boss (median time-to-kill of wins; party HP left
is median across all 8 seeds at 12P):

| Boss | Solo HP | Agg solo wins | Agg solo TTK med | Agg 4P wins | Agg 4P TTK med | Agg 12P wins | Agg 12P TTK med | Agg 12P party HP left med |
|---|---|---|---|---|---|---|---|---|
| KettleWarden | 400 | 8/8 | 21s | 8/8 | 16s | 8/8 | 16s | 84% |
| CensusHen | 600 | 8/8 | 43s | 8/8 | 22s | 8/8 | 20s | 89% |
| Glassbeak | 500 | 8/8 | 23s | 8/8 | 17s | 8/8 | 16s | 82% |
| RailConductor | 550 | 8/8 | 33s | 8/8 | 22s | 8/8 | 18s | 73% |
| BrineMatriarch | 600 | 8/8 | 31s | 8/8 | 19s | 8/8 | 18s | 80% |
| ChalkComb | 550 | 8/8 | 30s | 8/8 | 18s | 8/8 | 17s | 95% |
| LatticeBantam | 600 | 8/8 | 25s | 8/8 | 18s | 8/8 | 16s | 92% |
| BlizzardBroody | 650 | 8/8 | 35s | 8/8 | 19s | 8/8 | 17s | 92% |
| OrchardHen | 650 | 8/8 | 39s | 8/8 | 27s | 8/8 | 17s | 92% |
| ChimneyRooster | 700 | 7/8 | 29s | 8/8 | 21s | 8/8 | 19s | 72% |
| Bellringer | 750 | 2/8 | 51s | 8/8 | 26s | 8/8 | 20s | 64% |
| ArchivistChick | 800 | 8/8 | 50s | 8/8 | 22s | 8/8 | 19s | 94% |
| BrothBroker | 850 | 8/8 | 55s | 8/8 | 26s | 8/8 | 20s | 93% |
| LanternFowl | 900 | 8/8 | 49s | 8/8 | 24s | 8/8 | 19s | 83% |
| ChashuEmperor | 550 | 8/8 | 19s | 8/8 | 16s | 8/8 | 17s | 72% |
| TonkotsuTitan | 600 | 1/8 | 39s | 8/8 | 28s | 8/8 | 21s | 78% |
| TruffleTyrant | 650 | 6/8 | 40s | 8/8 | 27s | 8/8 | 20s | 78% |
| GoldenChicken | 1200 | 0/8 | - | 0/8 | - | 8/8 | 0/8 | 2% |
| SusanoChicken | 2000 | 1/8 | 104s | 8/8 | 49s | 8/8 | 34s | 60% |

Depth 2 outliers, re-measured on the evolved policy: Bellringer
spike is solo-only now (2/8 solo, 8/8 at 4P and 12P); the Tonkotsu
4P inversion does not reproduce (1/8 solo, 8/8 4P, 8/8 12P, the solo
cell is the hard one); ChalkComb 4P TTK is 18s, not 64s; CensusHen
12P party HP left is 89%, not 97%. Seal order at base stats is close
to a ramp for aggressive solo: every seal boss falls 8/8 except
ChimneyRooster 7/8 and Bellringer 2/8, with solo TTK rising 21s to
55s across the ladder.

## Outliers recorded for Boss (no tuning in this batch)

1. **Golden rematch is unwinnable for this instrument at every size**
   (0/120 across party 1/4/12 and all 5 archetypes). 12P aggressive
   deals a median 4,709 of 7,800 HP and wipes at a median 32s with 2%
   party HP left; solo aggressive deals a median 269 of 1,200. The
   rematch party in campaign carries 14 seals of builds, soy, and
   mastery, so this is the base-stat floor. It stays the recorded
   Boss call from PR #59; the suite pins 0 wins so any tuning
   re-measures this table instead of drifting past it.
2. **Susano solo is near the floor** (aggressive 1/8, the one win
   taking 104s; every other archetype 0/8 solo, passive 0/8 even at
   12P). At 4P aggressive wins 8/8 and 12P 8/8 with 60% party HP
   left, so the endgame is reachable by a real party; solo base-stat
   is the instrument talking.
3. **TonkotsuTitan solo aggressive 1/8** is the hardest regional
   solo cell after Bellringer, while 4P/12P are 8/8. Optional pig
   content; recorded.
4. **Full parties are strong by design** (D6 flat regional damage):
   12P aggressive TTK 16-21s on regional bosses with 64-95% party HP
   left. Recorded, not changed.

## Pins added

`balance_depth3` suite: 570-fight grid (19x3x5x2) with zero timeouts
and zero refusals, fight HP matches the scaling table for 19/19
bosses at every party size, every non-Golden boss winnable at 12P by
some archetype, Golden 0 wins (outlier pin), Susano aggressive 2/2
at 4P and 12P, no aggressive party-size inversion per boss, passive
solo far below aggressive solo, 12P aggressive TTK inside 5s..120s.
