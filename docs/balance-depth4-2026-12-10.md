# Balance depth pass 4: re-measure after the merge wave (2026-12-10)

Base: main `01cbe4bc`. Instrument: the shared archetype policies in
`tests/archetype_policy.h`, driven through `Session::step`, same as
depth 3. This pass re-measures after the merge wave that landed
balance depth 3 itself, the Rail Conductor lane fix (PR #199:
departure lanes clamp to player arena bounds instead of boss bounds,
so a wall-pinned player no longer escapes every discharge), arena
spawn/grab clearing, and the companion damage-cap reservation. Probe
grid: 19 bosses x party sizes 1/4/12 x 5 archetypes (aggressive,
passive, support, defensive, stochastic) x 8 seeds = 2,280 fights,
budget 28,800 ticks (8 minutes) each. The permanent suite
`balance_depth4` re-runs the grid at 4 seeds (1,140 fights) and pins
the structural results.

Instrument limits, same as depth 3: base stats only, no builds,
levels, soy, mastery, or Domain. Endgame cells measure the
instrument floor, not shipped difficulty. No boss numbers change in
this batch.

## Results

Outcomes over 2,280 fights: 1,804 wins, 476 wipes, 0 timeouts
(depth 3: 1,802 / 478 / 0). Longest fight 9,900 ticks (165s), same
as depth 3. No soft-lock at any party size.

Win rates by archetype (of 152 fights each: 19 bosses x 8 seeds):

| Party | Aggressive | Passive | Support | Defensive | Stochastic |
|---|---|---|---|---|---|
| Solo | 123/152 | 5/152 | 88/152 | 68/152 | 119/152 |
| 4P | 144/152 | 124/152 | 141/152 | 141/152 | 139/152 |
| 12P | 144/152 | 136/152 | 144/152 | 144/152 | 144/152 |

At 4P and 12P, aggressive still wins every non-Golden fight. At 12P
the only non-Golden losses are passive Susano (0/8). Passive solo
wins 5/152, all against RailConductor.

Aggressive party by boss (median time-to-kill of wins; party HP left
is median across all 8 seeds at 12P):

| Boss | Solo HP | Agg solo wins | Agg solo TTK med | Agg 4P wins | Agg 4P TTK med | Agg 12P wins | Agg 12P TTK med | Agg 12P party HP left med |
|---|---|---|---|---|---|---|---|---|
| KettleWarden | 400 | 8/8 | 20s | 8/8 | 16s | 8/8 | 16s | 84% |
| CensusHen | 600 | 8/8 | 46s | 8/8 | 22s | 8/8 | 20s | 89% |
| Glassbeak | 500 | 8/8 | 23s | 8/8 | 17s | 8/8 | 16s | 82% |
| RailConductor | 550 | 7/8 | 33s | 8/8 | 21s | 8/8 | 18s | 73% |
| BrineMatriarch | 600 | 8/8 | 31s | 8/8 | 18s | 8/8 | 17s | 80% |
| ChalkComb | 550 | 8/8 | 29s | 8/8 | 18s | 8/8 | 17s | 95% |
| LatticeBantam | 600 | 8/8 | 24s | 8/8 | 17s | 8/8 | 16s | 91% |
| BlizzardBroody | 650 | 8/8 | 35s | 8/8 | 19s | 8/8 | 17s | 92% |
| OrchardHen | 650 | 8/8 | 40s | 8/8 | 28s | 8/8 | 17s | 92% |
| ChimneyRooster | 700 | 7/8 | 28s | 8/8 | 20s | 8/8 | 19s | 73% |
| Bellringer | 750 | 2/8 | 54s | 8/8 | 25s | 8/8 | 20s | 64% |
| ArchivistChick | 800 | 8/8 | 50s | 8/8 | 22s | 8/8 | 18s | 94% |
| BrothBroker | 850 | 8/8 | 56s | 8/8 | 25s | 8/8 | 19s | 93% |
| LanternFowl | 900 | 8/8 | 49s | 8/8 | 23s | 8/8 | 19s | 82% |
| ChashuEmperor | 550 | 8/8 | 20s | 8/8 | 15s | 8/8 | 17s | 71% |
| TonkotsuTitan | 600 | 1/8 | 39s | 8/8 | 29s | 8/8 | 21s | 77% |
| TruffleTyrant | 650 | 6/8 | 42s | 8/8 | 28s | 8/8 | 20s | 78% |
| GoldenChicken | 1200 | 0/8 | - | 0/8 | - | 0/8 | - | 1% |
| SusanoChicken | 2000 | 4/8 | 113s | 8/8 | 48s | 8/8 | 33s | 75% |

## What moved since depth 3

1. **RailConductor, the lane-fix cell.** Aggressive solo 8/8 to
   7/8, passive solo 6/8 to 5/8 (median TTK 75s, 10% HP left on the
   median seed): the lanes now reach the wall, so the fight got
   slightly harder for exactly the players the fix targeted, and
   passive solo still does not trivialize it. 4P/12P unchanged at
   8/8 aggressive. No inversion.
2. **Susano solo aggressive 1/8 to 4/8** (median winning TTK 113s).
   The endgame solo cell is hard but no longer near the floor for
   this instrument. Support and defensive at 4P are 5/8 each;
   passive Susano is 0/8 at every size including 12P.
3. Everything else is within one seed of depth 3. Bellringer solo
   spike (2/8) and Tonkotsu solo (1/8) persist as recorded solo
   cells; both are 8/8 at 4P and 12P.

Intermediate party sizes were also probed for inversion (aggressive
and stochastic, party 2/3/6/8, 4 seeds, 608 fights, 0 timeouts):
aggressive wins every non-Golden fight from 3P up, and at 2P loses
only Susano seeds (3/4). Golden is 0 at every size 1 through 8 as
well as 12. No party-size inversion anywhere.

## Outliers recorded for Boss (no tuning in this batch)

1. **Golden rematch still 0/120** across party 1/4/12 and all 5
   archetypes (0 at 2/3/6/8 too). 12P aggressive deals a median
   4,891 of 7,800 HP. Recorded Boss call from PR #59; the suite
   pins 0 wins so any tuning re-measures this table.
2. **Passive Susano 0/8 at 12P** is the only non-Golden 12P loss
   cell. Passive play at full party still cannot close the endgame.
3. **Bellringer 2/8 and TonkotsuTitan 1/8 solo aggressive** remain
   the hardest regional solo cells; party cells are clean.
4. **Full parties strong by design** (D6 flat regional damage):
   12P aggressive TTK 16-21s regional, 64-95% party HP left.

No clear free-win, unwinnable (beyond recorded Golden), or
inversion defect was found, so no numbers changed. One doc fix:
the depth 3 table's GoldenChicken row had the 12P wins/TTK cells
transposed (read 8/8 wins); corrected to 0/8.

## Pins added

`balance_depth4` suite: 1,140-fight grid (19x3x5x4) with zero
timeouts and zero refusals, fight HP matches the scaling table for
19/19 bosses at every party size, every non-Golden boss winnable at
12P by some archetype, Golden 0 wins (outlier pin), Susano
aggressive 4/4 at 4P and 12P and at least 1 solo, RailConductor
aggressive solo at least 3/4 with non-aggressive solo wins beside
it, aggressive 4P/12P exactly 72/76 (losses only Golden), no
aggressive party-size inversion per boss, passive solo far below
aggressive solo, 12P aggressive TTK inside 5s..120s.
