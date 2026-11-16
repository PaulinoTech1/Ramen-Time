# Operation Mathematical Advantage: boss state-sweep probe

Phase 1 follow-on. Isolated experiment: no production code
changed, no render path wired, no fallback removed. The probe
settles the three open questions Phase 1 left behind: the full
boss state sweep, the boss height question, and the per-boss
confirmation of the Phase 1 findings.

- Base revision: `2e87035ac8e9ef94b5aeee3370d660086716a80f`
  (Mathematical Advantage Phase 1).
- Probe: `gameplay/experiments/boss_state_sweep.h` (experiment
  header, included by no production file) and
  `tests/mathadv_boss_sweep_tests.cpp` (suite `mathadv_boss_sweep`,
  270,773 checks on the g++ run below).
- Host environment for the numbers in this report: Linux VM,
  x86_64, AMD EPYC 9D25, g++ 13.3.0, C++20, `-O1`, base
  `2e87035a`. MSVC agreement is part of the gate evidence (see
  DECISIONS.md entry); timings are not asserted anywhere.
- GPU time, presented frame time, and thermal behavior are
  UNMEASURED and never estimated. Nothing in this report is a
  performance claim.

## Verdicts

Every boss is cacheable with a stated state key under the
existing shader tag/uniform mechanism. The "not cacheable
without a stated mechanism" category is EMPTY: no boss needs a
new shader feature, a new uniform, or a new representation.
Five parts across two bosses (Bellringer pulse rings, Truffle
aroma rings) plus the Golden health bar stay on the existing
stream-rebuild path because their geometry itself changes
(radius/width); everything else is either a static slot core or
a per-draw uniform.

Per-boss table. "Key" is the minimal slot-content key derived
by the suite (section 8); `flash` is the 0..10 quantized flash
step, exact. "Draws" is the fixed-split slot-draw count in the
steady state (core + leg draw + dynamic groups); stream draws
are listed separately. "Boundary" is the anime/legacy selection
boundary (section 4a); - means none in [0, 2.2].

| Boss | Key | Moving parts | Draws | Stream | Boundary |
|---|---|---|---|---|---|
| Kettle Warden | telegraph, flash | 1 wisp, Y bob, period 60 | 2 | - | - |
| Census Hen | telegraph, flash | none | 1 | - | - |
| Glassbeak | flash | 3 shards, XYZ orbit, period 360 | 4 | - | - |
| Rail Conductor | telegraph, flash | none | 1 | - | - |
| Brine Matriarch | telegraph, flash | none | 1 | - | - |
| Chalk Comb | telegraph, flash | none | 1 | - | 0.35 (latent) |
| Lattice Bantam | telegraph, flash | none | 1 | - | - |
| Blizzard Broody | telegraph, flash | 3 shards, XZ orbit, no period | 4 | - | 0.35 (latent) |
| Orchard Hen | telegraph, flash | none | 1 | - | 0.35 (latent) |
| Chimney Rooster | telegraph, flash | 2 smoke puffs, Y bob, no period | 3 | - | 0.45 (latent) |
| Bellringer | flash | bell+clapper XZ swing (Telegraph); 3 rings pulse (Execute) | 2 | 3 rings (Execute) | - |
| Archivist Chick | flash | none | 1 | - | - |
| Broth Broker | flash | 2 ticker segments, X scroll, no period | 2 | - | - |
| Lantern Fowl | telegraph, flash | none | 1 | - | - |
| Golden, phase 1 | phase, telegraph, enraged, flash | 2 wings, Y flap, period 120 | 3 | bar (opening) | - |
| Golden, phase 2 | phase, telegraph, enraged, flash + regime bit | 6 flames XYZ orbit + 2 wings, period 120 | 9 | bar (opening) | 1.85 (LIVE) |
| Golden, phase 3 | phase, telegraph, enraged, flash | none | 2 | bar (opening) | - |
| Chashu Emperor | flash | none | 1 | - | - |
| Tonkotsu Titan | flash | 3 wisps, Y bob, no period | 2 | - | - |
| Truffle Tyrant | flash | 2 aroma rings, radius pulse, no period | 1 | 2 rings | - |
| Susano, stages 1-5 | stage, telegraph, enraged, flash | none (all stages) | 2 | - | - |

When stunned, the Golden adds 3 star draws (one per star;
distinct orbit phases, absolute placement, fixed y = 3.3).
The Golden leg draw is the second draw in every phase (legs
follow the leg rule, not +h). The Bellringer swing group is
one draw (bell + clapper share the swing uniform); the rings
are stream-rebuilt only while executing.

## The height question: answered

Height is representable with ZERO shader change. The complete
mechanism is three tag/uniform assignments, all inside the
existing `gfx.h` RESIDENT_ACTORS tag block:

1. Core parts that ride +h: tag 1, `actor.z = h`. This is the
   bulk of every boss (see the per-variant table below).
2. Parts fixed in Y (group-B legs, Susano stage-1 shards and
   stage-5 flames, Golden phase-2 flames): tag 7 in the SAME
   draw as the core. Tag 7 ignores `actor.z`, so fixed parts
   ride the core draw for free.
3. Golden/Susano legs: a second draw, tag 1,
   `actor.z = max(0, h - 0.22)`. The leg rule is exact: legs
   stand on the floor while grounded and dangle while airborne,
   verified out to the 2.2 flight cap.
4. Golden wings (phases 1-2): a separate draw, tag 1,
   `actor.z = h + flap`, where the flap (including its
   amplitude step at h > 0.1: 0.05 below, 0.4 above) is computed
   on the CPU when forming the uniform. The flap rule is pinned
   exactly by the suite, including the threshold behavior at
   exactly h = 0.1 (low amplitude applies).

No Y-translation uniform needs adding: `actor.z` is that
uniform, and tag 7's `actor.z` immunity is what makes fixed
parts free. The mirror check (section 9) proves the scheme
reproduces the direct world build within 1e-5 (measured max
deviation 4.77e-07) across facings, heights, and positions,
for every variant, in the anime regime and (for Golden
phase 2) in the legacy regime.

Height-kind table (part counts per variant; bar off):

| Variant | Rides | Fixed | Leg | Other |
|---|---:|---:|---:|---:|
| Kettle / Census / Glassbeak / Rail / Brine | 24/26/22/25/27 | 0 | 0 | 0 |
| Chalk / Blizzard / Orchard / Chimney | 19/17/18/20 | 2 legs | 0 | 0 |
| Lattice | 23 | 0 | 0 | 0 |
| Bellringer / Archivist / Broker / Lantern | 12/14/13/12 | 0 | 0 | 0 |
| Chashu / Tonkotsu / Truffle | 21/16/14 | 0 | 0 | 0 |
| Golden P1 / P2 / P3 | 12/12/14 | 0/6/0 | 2/2/2 | 2 wings/2 wings/0 |
| Susano S1 / S2-S4 / S5 | 14/18/15 | 4/0/3 | 2/2/2 | 0 |

Two qualifications, both measured:

- At runtime only the Golden ever has nonzero height. The
  Golden state machine is the only writer of `boss.height`
  (flight, dive, landing); regional and Susano height are
  always 0. The height machinery for regionals and Susano is
  therefore verified but latent.
- The Other kind (Golden wings) exists only because the flap
  amplitude couples to height. At ticks where the flap is
  exactly zero the wings classify as riding; the suite pins
  the full rule rather than the coincidence.

## Selection regimes: the finding Phase 1 did not see

Every dispatched builder validates the anime model against
bounding-box SPAN bounds and falls back to the legacy builder
when the span is out of range. Parts that stay fixed while the
rest rides make the span grow with h, so model selection is
itself height-dependent for five variants. Boundaries are
pinned at 0.05 resolution (first h where the total vertex
count differs from h = 0; the true boundary lies within 0.05
below the pinned value):

- Chalk Comb, Blizzard Broody, Orchard Hen: 0.35. Chimney
  Rooster: 0.45. All four are LATENT: regional height is
  always 0, so the dispatcher never crosses them at runtime.
- Golden phase 2: 1.85. LIVE: the bird flies to 2.2, so the
  phase-2 model pops from the anime model (3708 verts) to the
  legacy model (2004 verts, same 22-part layout) above h = 1.85
  in the current game. The probe does not judge whether the
  pop is intended; it reports the behavior and designs for it.

Consequences for the slot design:

- The Golden phase-2 key gains one REGIME bit (anime vs
  legacy), determined by running the dispatcher's existing
  validation at slot-fill time, never by a hardcoded height.
  The suite verifies the legacy regime has the same slot
  structure as the anime regime (same 8 moving parts at the
  same indices with the same kinds, same key fields, same
  height kinds 12/6/2/2, mirror max deviation 4.77e-07).
- The four regional boundaries need no key bit: the regime
  never changes at runtime. If a future change ever gives
  regionals nonzero height, the regime bit generalizes.
- Susano has no dispatcher fallback (the builder always
  returns the sculpted model; validation is the caller's
  concern), so Susano has no regime question.

## Input surface

The builders read exactly: position (x, z), height, direction
(Golden/Susano only), state (Telegraph, and Execute for the
Bellringer rings only), ticks, hit flash, phase/stage, enrage
(Golden/Susano), self-stun (Golden stars), and the health-bar
inputs (Golden only). Everything else the boss structs carry
(attack choice, mechanic fields, timers, elapsed, target,
hit masks, seeds, telemetry, suction) provably does not affect
the model: mutating every non-input field leaves all 25
variants bit-identical (section 1, with live positive
controls). Attack choice in particular is never a key field.

Facing: the 17 regional builders ignore direction entirely
(bit-identical across facings; the resident design uses a zero
facing uniform for them). Golden and Susano rotate rigidly
about Y (Y preserved, radii preserved, rotation equivalence
within 1e-5, degenerate direction falls back to +z). The
exceptions are absolute-placed parts, which ignore facing and
take a zero facing uniform in their own draws: Golden
phase-2 flames, stun stars, and the health bar.

Defeat: defeated bosses are not drawn (the draw guard
requires health > 0 and state != Defeated), and no builder
reads Defeated, Flight, or Transition distinctly from the
other non-telegraph states. The Defeated column of the sweep
is therefore moot for caching and is pinned as sharing the
Approach core.

## Tick dependence, refined

Phase 1 reported 12 tick-free and 7 moving bosses in the
default state. The full sweep (25 variants x 7 states x 3
tick pairs) refines this: the moving set is state-independent
EXCEPT the Bellringer (bell/clapper move only while
telegraphing, rings only while executing). No boss gains or
loses a moving part in any other state. Colors never change
with ticks at fixed flash.

Periods (exact, bit-identical repetition): Kettle 60,
Glassbeak 360 (lcm of orbit 90 and bob 40), Golden phases 1-2
120, stun stars 90. Blizzard, Chimney, Broker, Tonkotsu,
Truffle, and the Bellringer Execute rings use unbounded tick
arguments (sin(ticks * k)) and have no integer period in
1..720; their motion must be computed per frame, never
tabulated. The periodic motions COULD be tabulated, but the
uniform drivers below make tabulation unnecessary.

Motion drivers (all existing uniforms, zero shader change):

- Y bob (Kettle wisp, Chimney puffs, Tonkotsu wisps, Golden
  wings): tag 1, `actor.z` carries h + bob. Chimney's two
  puffs have different phases (2 draws); Tonkotsu's three
  wisps share one offset (1 draw); the Golden wings share one
  flap (1 draw). Grouping is measured by equal delta triples
  across three tick pairs, not assumed.
- XZ orbit (Blizzard shards, Bellringer swing): tag 7 (Blizzard
  shards ride +h in Y, so tag 1 with `actor.z = h` and
  `actor.xy` = orbit position; the Bellringer swing is X-only
  at fixed Y, tag 7 with `actor.x` = swing). Each Blizzard
  shard is its own draw (distinct phases); bell + clapper
  share one draw.
- XYZ orbit (Glassbeak shards, Golden flames): tag 1,
  `actor.xy` = orbit position, `actor.z` = h + bob (Glassbeak)
  or bob only (flames, which do not ride height). Each shard
  and each flame is its own draw (distinct phases). Flame
  draws use zero facing (absolute placement); Glassbeak shard
  draws use zero facing too (regionals ignore direction).
- X scroll (Broker segments): tag 7, `actor.x` = scroll; both
  segments share one draw.
- Stream rebuild (Bellringer rings in Execute, Truffle rings,
  Golden bar): radius/width changes have no uniform. These
  parts stay on the current CPU path, rebuilt per frame, but
  only these parts: 3 + 2 + 2 parts respectively.

## Hit flash

Flash changes colors only, never vertices, on all 19 bosses.
The quantized flash step (0..10, from the 10-tick linear decay
at both draw sites) is EXACT: 11 steps give 11 distinct models
and 11 distinct cores for every variant. The key must carry
the flash step because there is no color uniform in the actor
path (Phase 1 finding, unchanged).

Per-part accounting is pinned: every part either recolors,
is saturated white (all channels 1.0, so the flash formula is
the identity: Glassbeak light facet, Lantern great eye,
Truffle toque, 3 Tonkotsu wisps), or is a Golden part the
per-part flash lambda never touches (eyes, flames, stars,
health bar; verified by index and fixed color). Regional and
Susano builders use `applyHitFlash`, which recolors every
part; only the Golden uses the excluding lambda.

Design note (not a probe result, flagged for integration):
the flash step changes every tick during the 10-tick decay
after a hit, so a flash-keyed slot cache rebuilds on every
such tick. The cache policy for the flash window (rebuild per
step vs. a flash uniform vs. accepting the churn) is an
integration design decision, owed before boss integration.
The probe pins only that the step is a real key field.

## Residency

Core = static parts (moving union excluded; bar excluded for
the Golden). Bytes use the 60-byte LitVertex (Phase 1).
One 65,536-vert slot holds any boss core with 16x headroom;
only one boss fights at a time, so 1-2 boss slots suffice
(one live, one for the key transition), re-uploaded on boss
change (rare).

| Variant | Core verts | Core bytes | Dynamic verts | Slot draws |
|---|---:|---:|---:|---:|
| Kettle | 2766 | 165960 | 288 | 2 |
| Census | 2238 | 134280 | 0 | 1 |
| Glassbeak | 1470 | 88200 | 108 | 4 |
| Rail | 1986 | 119160 | 0 | 1 |
| Brine | 3258 | 195480 | 0 | 1 |
| Chalk | 2046 | 122760 | 0 | 1 |
| Lattice | 1674 | 100440 | 0 | 1 |
| Blizzard | 2118 | 127080 | 432 | 4 |
| Orchard | 2370 | 142200 | 0 | 1 |
| Chimney | 2046 | 122760 | 288 | 3 |
| Bellringer | 1026 | 61560 | 1392 | 2 |
| Archivist | 1344 | 80640 | 0 | 1 |
| Broker | 1452 | 87120 | 72 | 2 |
| Lantern | 2232 | 133920 | 0 | 1 |
| Golden P1 | 3036 | 182160 | 540 | 3 |
| Golden P2 | 2736 | 164160 | 972 | 9 |
| Golden P3 | 3132 | 187920 | 0 | 2 |
| Chashu | 2172 | 130320 | 0 | 1 |
| Tonkotsu | 1536 | 92160 | 432 | 2 |
| Truffle | 1728 | 103680 | 576 | 1 |
| Susano S1-S5 | 3732/3972/3804/3684/3960 | 223920/238320/228240/221040/237600 | 0 | 2 |

Largest core: Susano stage 2, 3972 verts (238,320 B). Vertex
shade is exactly 1.0 on every vertex of every variant, so the
tag encoding (which needs base shade in [0, 1]) is safe for
bosses exactly as Phase 1 found for NPCs.

Draw-count cost is device-owed, as in Phase 1: the resident
design trades one stream draw per boss for 1-9 slot draws
(plus stream draws for rings/bar). Whether the extra commands
cost anything on the Tensor G5 is a device measurement, not
a host inference. A state-dependent merge (folding static
dynamic parts into the core draw when their motion is idle,
e.g. the Bellringer swing group outside Telegraph) is a
possible refinement; the table above uses the conservative
fixed split.

## Follow-on recommendation

No further host probing is needed before the device gate.
The next experiment is the one Phase 1 already named: device
evidence gathering for scenarios B and E (GpuClock/FrameStats
+ presented frame time + screenshot comparison), which gates
ALL renderer integration, boss caching included. Boss
integration additionally needs, before it starts:

1. The device evidence above (if upload volume does not cost
   frame time, re-scope; the boss upload volume is smaller
   than the NPC volume Phase 1 measured).
2. A product call on the Golden phase-2 legacy pop at h > 1.85
   (intended fallback behavior, or a validator-bounds defect
   to fix in production code). The probe designs for the
   behavior as-is; changing it is a production decision.
3. The flash-key cache policy (see the design note above).
4. Slot allocation + kind numbering shared with the NPC
   design, draw-site migration with the mode < 2 fallback
   preserved, and context-loss revision reset (Phase 1's
   architectural work list, unchanged).

Phase 2 screen-space LOD is still NOT recommended next: the
boss and NPC residency designs are now both fully specified
and host-verified, and the binding constraint is device
evidence, not more host design.

## Residual risks and limitations

- The mirror is a transcription of the `gfx.h` tag block, not
  the shader itself. Device screenshot comparison (Phase 1
  gate item 2) is what proves the GLSL computes what the
  mirror computes. The mirror bound is 1e-5, not 0, because
  device float behavior may differ by ulps; the measured
  deviation (4.77e-07) is the atan2/cos/sin vs. direct-division
  difference in yaw recovery.
- The sweep covers the builder input space exhaustively for
  the fields the builders read, but builder behavior under
  non-finite inputs (NaN position/height/flash) is out of
  scope: the draw sites sanitize, and the probe does not
  re-verify sanitization.
- The mirror verifies the static core only. Dynamic-part
  placement (centering the part mesh at its local origin and
  supplying the per-frame offset by uniform) is proven
  possible by the pure-translation classification, not
  mirror-verified; integration verifies it by the same mirror
  method before landing.
- The stunned-star draw grouping (3 draws) follows from the
  distinct orbit phases in the builder source; the grouping
  measurement (section 9b) covers the non-stunned union only.
  A stunned grouping check is trivial follow-on work if the
  integration wants it pinned.
- Host numbers only. No multiplier, no FPS claim, no thermal
  claim. The suite asserts no timings.
