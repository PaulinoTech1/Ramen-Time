# Balance depth pass 2: difficulty curve measured (2026-12-09)

Base: main `b5561e05`. Instrument: the shared archetype policies in
`tests/archetype_policy.h` (extracted verbatim from
`player_archetypes_tests.cpp` in this batch; that suite still passes
404,431 checks), driven through `Session::step`. Probe grid: 17
regional bosses (14 seals + 3 optional pigs) x party sizes 1/4/12 x
5 archetypes (aggressive, passive, support, defensive, stochastic) x
8 seeds = 2,040 fights, budget 14,400 ticks (4 minutes) each. The
permanent suite `balance_depth2` re-runs the same grid at 2 seeds
(510 fights) and pins the structural results.

## Instrument limits, stated plainly

These policies have no telegraph-zone avoidance, no charge throws, no
revive channeling (0 revives in 2,040 fights), and no builds or level
progression: every party fights at base stats (100 HP, uncharged eggs).
A real party reaching seal 10+ carries levels, soy, mastery, and
Domain. Solo wipes against late bosses therefore measure the
instrument floor, not the shipped difficulty. PR #59's improved
instrument (zone-aware, charge throws, support revives) put all 19
bosses in band; nothing here re-tunes a boss number, and the Golden
rematch outlier stays recorded there. Golden rematch and Susano are
not regional fights (`startRegionalFight` refuses both, pinned in the
suite), so they are outside this grid.

## Results

Outcomes over 2,040 fights: 1,116 wins, 924 wipes, 0 timeouts. Every
fight resolves inside 4 minutes; no soft-lock at any party size.

Win rates by archetype (of 136 fights each: 17 bosses x 8 seeds):

| Party | Aggressive | Passive | Support | Defensive | Stochastic |
|---|---|---|---|---|---|
| Solo | 48/136 | 48/136 | 64/136 | 56/136 | 43/136 |
| 4P | 72/136 | 42/136 | 80/136 | 80/136 | 100/136 |
| 12P | 128/136 | 36/136 | 120/136 | 90/136 | 109/136 |

Passive play does not trivialize anything: worst win rate at 4P and
12P, and 12P passive parties take a median 1,187 of 1,200 party HP in
damage. Stochastic out-winning aggressive at 4P (100 vs 72) is the
instrument signature of zone blindness: deterministic policies walk
the same line into the same zones every seed, stochastic ones wander
out by luck. That is a policy gap PR #59 already addresses, not a
boss defect.

Aggressive party by boss (median time-to-kill of wins; party HP left
is median across all 8 seeds):

| Boss | Solo HP | Agg solo wins | Agg solo TTK med | Agg 4P wins | Agg 4P TTK med | Agg 12P wins | Agg 12P TTK med | Agg 12P party HP left med |
|---|---|---|---|---|---|---|---|---|
| KettleWarden | 400 | 8/8 | 25s | 8/8 | 29s | 8/8 | 17s | 67% |
| CensusHen | 600 | 8/8 | 39s | 8/8 | 48s | 8/8 | 25s | 97% |
| Glassbeak | 500 | 0/8 | - | 8/8 | 34s | 8/8 | 26s | 34% |
| RailConductor | 550 | 0/8 | - | 8/8 | 49s | 8/8 | 33s | 25% |
| BrineMatriarch | 600 | 8/8 | 38s | 8/8 | 41s | 8/8 | 23s | 62% |
| ChalkComb | 550 | 8/8 | 31s | 8/8 | 64s | 8/8 | 48s | 58% |
| LatticeBantam | 600 | 0/8 | - | 0/8 | - | 8/8 | 23s | 63% |
| BlizzardBroody | 650 | 0/8 | - | 0/8 | - | 8/8 | 24s | 62% |
| OrchardHen | 650 | 0/8 | - | 0/8 | - | 8/8 | 24s | 50% |
| ChimneyRooster | 700 | 8/8 | 42s | 8/8 | 47s | 8/8 | 24s | 57% |
| Bellringer | 750 | 0/8 | - | 0/8 | - | 0/8 | - | 1% |
| ArchivistChick | 800 | 0/8 | - | 0/8 | - | 8/8 | 30s | 62% |
| BrothBroker | 850 | 0/8 | - | 8/8 | 41s | 8/8 | 24s | 60% |
| LanternFowl | 900 | 0/8 | - | 0/8 | - | 8/8 | 24s | 35% |
| ChashuEmperor | 550 | 0/8 | - | 8/8 | 36s | 8/8 | 27s | 27% |
| TonkotsuTitan | 600 | 8/8 | 38s | 0/8 | - | 8/8 | 23s | 61% |
| TruffleTyrant | 650 | 0/8 | - | 0/8 | - | 8/8 | 36s | 40% |

Boss HP scaling is base + 350 per extra player (Kettle Warden +300),
so solo-to-12P HP grows 5.3x-9.3x while party DPS grows up to 12x:
12P aggressive TTK (17-48s median) is shorter than solo everywhere it
wins, and 12P parties finish with 25-97% party HP. Full parties are
strong, by the D6 design (flat regional boss damage); recorded, not
changed.

## Outliers recorded for Boss (no tuning in this batch)

1. **Bellringer is the curve's spike.** Only boss aggressive cannot
   beat at any party size (0/8 solo, 4P, and 12P; 12P party HP left
   median 1%). Stochastic wins 6/8 at 12P, so it is winnable, but the
   deterministic-policy wipe at full party plus PR #64's finding that
   its zones did not draw on main makes it the first boss to re-check
   on glass once #59/#64 merge.
2. **Seal order is not a difficulty ramp at base stats.** Glassbeak
   (seal 3) and RailConductor (seal 4) wipe solo aggressive 8/8 while
   BrineMatriarch (5), ChalkComb (6), and ChimneyRooster (10) fall
   8/8. Real parties gain levels between seals, so this may be fine
   in campaign; it is the solo base-stat floor talking. Recorded.
3. **TonkotsuTitan inverts at 4P.** Solo aggressive wins 8/8, 4P
   aggressive wipes 8/8, 12P wins 8/8. The cage/ring geometry punishes
   a clustered mid-size party that never revives; with revive
   channeling (PR #59 instrument) this cell should be re-measured
   before any number moves.
4. **ChalkComb 4P TTK 64s** is the longest aggressive median at any
   size, double its solo 31s: +350/player HP outruns this instrument's
   4P DPS (egg-supply contention, no charge throws). Recorded.
5. **CensusHen 12P is free** (97% party HP left, 25s): its only
   damaging attack is a single-target debt orb. By design for seal 2;
   recorded so the number is known.

## Defects fixed in this batch

Stale balance documentation that contradicted the registry and the
scaling table (the numbers a tuner reads first): Glassbeak Fractured
Horizon header said 15 damage, registry and code say 18; BrothBroker
Margin Call header said 15, registry and code say 25; CensusHen
Unpaid Balance header said 10, registry and code say 25; TonkotsuTitan
Broth Tension header said 12, registry and code say 15; CensusHen
encounter comment said solo base 450 HP, scaling table says 600.
Comments now match the authoritative tables. No gameplay numbers
changed; checksum unchanged.

## Pins added

`balance_depth2` suite: scaling formula and monotonicity for 19/19
bosses, Golden/Susano regional refusal, 510-fight grid with zero
timeouts, every regional boss winnable at 12P by some archetype,
12P aggressive and support out-win passive, aggressive wins monotonic
in party size, 12P aggressive TTK inside a 5s..120s band.

## Merge union note (2026-12-09)

At merge, the shared archetype policy was unioned with main's evolved
zone-reading, charge-throwing, revive-channeling instrument (PR #59/#66).
The table above was measured with the pre-union policy; the suite pins
are structural and re-measured on the unioned policy. Re-measure the
table before quoting outlier numbers. Unioned-policy grid (2 seeds):
wins of 34 solo/4P/12P aggressive 27/34/34, passive 1/33/34, support
24/34/34, defensive 18/34/34, stochastic 28/34/34; zero timeouts at an
8-minute budget (solo defensive Chimney Rooster needed past 4 minutes).
