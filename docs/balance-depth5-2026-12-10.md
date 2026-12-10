# Balance depth pass 5: the shipped-configuration cells (2026-12-10)

Base: main `4545204e`. Instrument: the shared archetype policies in
`tests/archetype_policy.h`, driven through `Session::step`, same as
depths 2-4. This pass measures the cells those passes never ran.
Depths 2-4 drove homogeneous archetype parties at 1/4/12 with the
NPC crew OFF (`setSoloOptions(false, false)`), but crew companions
are ON by default for live solo play: `ControllerActivity` defaults
`crewEnabled=true` ("Theo & Wren fill the party to 3") and
`GameActivity` defaults `soloCrewEnabled=true`. Every solo cell in
the depth 2-4 tables therefore measured a non-default mode. Real
co-op parties are also not five copies of one policy, and the
depth 4 intermediate-size probe was scratch-only.

Probe grids: 15 configurations x 19 bosses x 8 seeds = 2,280
fights, budget 28,800 ticks (8 minutes) each. The permanent suite
`balance_depth5` re-runs the shipped cells at 4 seeds (passive
crew at 8, its timeout cell lives in seeds 4/7) and pins the
structural results. No boss numbers change; Golden tuning stays
Boss's call.

Instrument limits, same as depth 4: base stats only, no builds,
levels, soy, mastery, or Domain.

## Headline correction: Golden 0/120 is a cell, not a fact

Golden rematch is 0/120 in the depth 4 grid (crew off, homogeneous
parties 1/4/12). In shipped configurations it falls:

| Configuration | Golden wins (8 seeds) |
|---|---|
| Solo aggressive, crew on (default) | 2/8 |
| Solo stochastic, crew on | 3/8 |
| Solo defensive, crew on | 2/8 |
| Solo passive, crew on | 1/8 |
| Solo support, crew on | 0/8 |
| Mixed 12P (cycling archetypes) | 1/8 |
| Solo aggressive, Second Wind only | 0/8 |
| Mixed 4P, mixed 2P, agg 2/3/6/8P | 0/8 each |

The `balance_depth4` pin (0 wins in its grid) stays true and
useful. It must not be read as "Golden is unwinnable at base
stats": the default solo party beats it. Whether that is the
intended rematch difficulty is Boss's call; this pass only
corrects the measurement scope.

## Crew-on solo (the shipped solo default)

Wins of 152 per archetype (19 bosses x 8 seeds), crew on, Second
Wind off. Crew-off depth 4 solo column beside it:

| Archetype | Crew on | Crew off (depth 4) | Timeouts (crew on) |
|---|---|---|---|
| Aggressive | 146/152 | 123/152 | 0 |
| Passive | 131/152 | 5/152 | 3 |
| Support | 144/152 | 88/152 | 0 |
| Defensive | 145/152 | 68/152 | 0 |
| Stochastic | 147/152 | 119/152 | 0 |

Susano solo aggressive goes 4/8 crew-off to 8/8 crew-on. The
Bellringer (2/8) and Tonkotsu (1/8) solo spikes from depth 4 are
crew-off cells; crew-on aggressive wins both 8/8. Solo difficulty
in the shipped game is the crew-on column.

Two crew-on cells recorded for Boss, no tuning here:

1. **Passive crew stall.** Passive wins 131/152 with the crew, but
   3 fights exceed the 8-minute budget: BrothBroker seeds 4/7
   (boss at 25/168 HP left, player at 75 HP) and Susano seed 7
   (537 HP left). Winning passive-crew fights also run minutes
   long (OrchardHen avg 298s, ArchivistChick 285s, BrothBroker
   318s). The companion damage cap means the crew cannot close a
   fight the player will not throw at; that is the cap working as
   designed, but the fight length is the cost. The suite pins
   131 wins / 3 timeouts so a cap change re-measures.
2. **Tonkotsu crew drag.** Aggressive crew wins Tonkotsu 8/8 but
   avg TTK is 309s (longest 25,580 ticks, 7.1 minutes; two seeds
   end at the identical tick 25,580) against a 27s median at 4P
   and 39s for the single crew-off solo win. Support crew avg
   120s, defensive 53s, passive 42s: the drag is specific to the
   aggressive policy plus crew in this arena. Recorded, not
   diagnosed to a mechanism in this pass.

Second Wind only (crew off, the toggle requires it): aggressive
144/152, Susano 8/8, Golden 0/8. The revive alone closes the solo
table except Golden. Passive Second Wind is 17/152, still far
below aggressive, so the toggle does not trivialize passive play.

## Mixed parties and intermediate sizes

Mixed 4P (aggressive/support/defensive/passive and
aggressive/aggressive/support/defensive) and mixed 2P
(aggressive/support) win every non-Golden fight; mixed 2P Susano
is 4/8. Mixed 12P wins 145/152, the only non-Golden losses none,
plus the Golden win above. No mixed composition underperforms its
homogeneous counterpart at the same size; support presence does
not cost wins in this instrument.

Intermediate homogeneous aggressive (now permanent in the suite at
2 seeds, probe at 8): 2P 143/152 (Susano 7/8, Golden 0/8), 3P/6P/8P
144/152 (losses all Golden). The depth 4 scratch-probe claim
reproduces with correct presence masks. No party-size inversion
anywhere 1 through 12.

## Charge-stack measurement gap

Stacked eggs (the 1.5x charge-stack) occur in mixed 12P and
crew-solo cells, and never in mixed or homogeneous 4P, agg
2/3/6/8P, or agg 12P probe fights. The archetype policies do not
coordinate touching same-time charge starts, so stack damage is
incidental in this instrument and largely unmeasured at party
sizes up to 8. Party balance numbers in depths 2-5 are therefore
no-stack numbers; a coordinated human party charging together
deals more. Pinning a stack-coordinating policy is future
instrument work, recorded here rather than silently assumed.

## Instrument fix

`balance_depth4`'s `runFight` hardcoded presence for party 1/4/12
and silently ran any other size as 12P. Presence now derives from
party size in both suites; behavior at 1/4/12 is identical, and
the depth 5 intermediate cells would have caught the old trap via
the scaling-table HP check.

## Pins added

`balance_depth5` suite: crew-on solo all 5 archetypes (passive at
8 seeds: exactly 131 wins, 3 timeouts, Golden 1), Golden falls to
crew solo aggressive/stochastic, Susano 4/4 crew solo
aggressive/stochastic/support, crew longest win past five minutes
(Tonkotsu drag), Second-Wind solo aggressive exactly 72/76 losing
only to Golden, mixed 4P/12P exactly 72/76 in the 4-seed subset
with charge-stack present at 12P and absent at 4P, intermediate
agg 2/3/6/8 regional sweep with Golden 0, scaling-table HP at
every party size, zero refusals.
