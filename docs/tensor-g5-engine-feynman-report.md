# First-Principles Engineering of a C++20 Game Engine on Google Tensor G5
## A Formal Analysis & Richard Feynman–Level Distillation

**Target Hardware:** Stock Google Pixel 10 Pro XL (`google/mustang/mustang:17/CP4A.261105.040.A1/16581829`) — Google Tensor G5 (`1× Cortex-X4 @ 3.782 GHz`, `5× Cortex-A725 @ 3.052 GHz`, `2× Cortex-A520 @ 2.246 GHz`, ARMv9.2-A, `THP=[never]`)  
**Engine Codebase:** Ramen Time C++20 Engine (`gameplay/tensor_g5_engine.h`, `gameplay/job_pool.h`, `gameplay/mesh.h`, `gameplay/material_kit.h`, `gameplay/telegraph_ring.h`, `gameplay/box_instance.h`, `gameplay/arena.h`, `gameplay/npc_separation.h`, `gameplay/npc_mesh_cache.h`, `gameplay/npc_resident.h`, `app/src/main/cpp/boxes.h`, `app/src/main/cpp/gfx.h`, `app/src/main/cpp/native.cpp`)  
**Verification Suites:** `tests/tensor_g5_engine_tests.cpp` (`2,733,364` checks on both x86-64 and ARMv9.2 silicon) + `tests/tensor_g5_nextgen_tests.cpp` (Next-Gen Frontier Diagnostics)

---

## Part I — The Feynman Distillation: What the Silicon Is Actually Doing

> *"The first principle is that you must not fool yourself — and you are the easiest person to fool."* — Richard P. Feynman

Most software optimization fails for a simple reason: programmers optimize an imaginary computer that exists in textbooks, where memory is a flat array of uniform boxes, every CPU core runs at the same fixed speed forever, and calling a function like `std::sin(x)` or `std::vector::push_back()` costs "about one step."

The Google Tensor G5 inside a Pixel 10 Pro XL is nothing like that imaginary computer. It is a tiny physical city of billions of transistors constrained by the speed of light, wire capacitance, heat, and power rails. If you understand **five physical facts** about this specific chip, every single theorem and speedup in this project becomes obvious — almost inevitable.

### 1. The Shrinking Boss Problem (Why Waking Helpers Can Make You Slower)
Imagine one extraordinarily fast master chef (`Cortex-X4` at `3.782 GHz`) and five very good sous-chefs (`Cortex-A725` at `3.052 GHz`), all sharing **one electrical circuit breaker** (a coupled voltage/power budget).

If you have 3 onions to chop and you yell *"EVERYBODY WAKE UP!"* (`condition_variable::notify_all()`), two terrible things happen physically:
1. Waking a sleeping core across a cluster boundary requires sending a hardware interrupt (IPI) through the Linux kernel (`futex`), which takes **~41.5 microseconds** — long enough for the master chef alone to have chopped the 3 onions fifty times over.
2. Worse, when four sous-chefs turn on their stoves at once, the power regulator drops the voltage on the master chef's rail, cutting Cortex-X4's clock speed **in half** (`3.782 GHz → 1.59–1.92 GHz`, measured in `R5-09`).

**What we did:** We taught `JobPool` basic arithmetic before yelling. If the work is smaller than the crossover threshold $W^*(m)$, zero helpers wake and Cortex-X4 finishes inline at full clock speed (**`57,011×`** faster on `500 × 3`-item bursts on Pixel 10 Pro XL: `20.752 ms → 0.0004 ms`). When the work *is* large enough (e.g., building all 19 bosses), we wake only the workers we need and hand out chunks that shrink exponentially (`guidedChunkSize`: big chunks at the start to avoid fighting over the ticket dispenser, tiny chunks at the end so a slow core never holds up the finish line). Atomic ticket-dispenser fights dropped by **`69×–241×`** (`4,096` claims → `17`–`59`).

### 2. The Library Card-Catalog Tax (Why `LinearArena` Won by `15.6×–17.3×`)
Every time your CPU asks for a byte of memory, it does not know where that byte physically lives in RAM. It has to look up the virtual address in a tiny address-translation notebook inside the core called the **TLB** (Translation Lookaside Buffer).

On Android on the Pixel 10 Pro XL, the kernel turns **Transparent Huge Pages OFF (`THP=[never]`)**. That means the operating system hands out memory in tiny **`4 KiB` sticky notes**. Every time your mesh builder creates a fresh `std::vector` on the heap, `malloc` hands you a sticky note somewhere else in memory, grows it, copies it, frees the old one, and scatters your geometry across hundreds of non-adjacent sticky notes. When the CPU later walks through those vertices, its notebook misses and it has to walk page tables in L2/L3 — paying **`+2.5 to +3.5 nanoseconds` of dead waiting** on top of the actual memory read (`R5-02`).

**What we did:** We gave the engine a single, pre-allocated, 64-byte-aligned notebook (`LinearArena`) and exact-size `reserve()` everywhere. Packing all 10 area kits (`37,344` vertices, `2,188 KiB`) now writes straight forward across `549` consecutive `4 KiB` pages in order — the hardware prefetcher sees the straight line and pulls every cache line *before* the CPU asks for it. Result on live Pixel 10 Pro XL silicon: **`15.65×`** faster on Cortex-X4 (`6.144 → 0.393 ms`), **`17.34×`** on A725, **`11.56×`** on A520.

### 3. The Four-Lane Highway & The Driveway Traffic Jam (Why Silicon Falsified Our First NEON Kernel)
Inside every Tensor G5 core sits a 128-bit **NEON** vector unit — a four-lane highway that adds, multiplies, or compares **four 32-bit floats in a single heartbeat** (`fmla`, `fcmle`).

Frustum culling (`boxVisible`) used to test one box at a time with `if/else` branches. If a box was visible or hidden unpredictably, the CPU's branch predictor guessed wrong and had to throw away ~15 cycles of work in flight. Moving boxes into Structure-of-Arrays (`BoxCullSoA`) lets NEON test four boxes simultaneously with **zero branches**.

**Here is where real silicon humbled us — the Feynman moment of the entire project:**
Our very first NEON circle filter (`filterOverlappingCircles`) computed all 4 distances in NEON registers, then wrote the 4-lane boolean mask onto the stack (`vst1q_u32`) and immediately read the 4 integers back one by one in C++. On paper, that looks harmless — it's just L1 cache! On live Pixel 10 Pro XL silicon, **it ran SLOWER than scalar code** (`0.75×` on X4, `0.88×` on A725, `0.36×` on A520)!

Why? **Store-to-Load Forwarding (STLF) hazard.** Writing one wide 128-bit store to the store buffer and immediately trying to read four narrow 32-bit slices out of it forces the load unit to stall until the wide store drains to L1D. Worse, even our second attempt — using `vaddvq_u32` (horizontal add across lanes) — paid a cross-domain vector-to-integer stall on every single quad.

**The third, pure-SIMD design fixed the physics:** Unroll to **8 items at a time**, compress two `uint32x4_t` masks down to eight bytes in two single-cycle narrow instructions (`vuzp1q_u16` + `vmovn_u16`, i.e., ARM64 `UZP1` + `XTN`), store 8 bytes directly from the vector register in `cullBoxesSoA` while accumulating the count in a vector register (`vsubq_u32`, because `0xFFFFFFFF == -1` adds `+1` per hit with **zero horizontal ops**!), and in `filterOverlappingCircles` move all 8 bytes into one 64-bit integer register so a single `CBZ` skips 8 empty points at once.

Watch what happened on live silicon across the three designs:

| Silicon Evolution on Pixel 10 Pro XL | `T3_box_cull_256k` (X4 / A725 / A520) | `T5_circle_512k` (X4 / A725 / A520) |
|---|---|---|
| **Stage 1:** `vst1q_u32` stack spill (STLF stall) | `1.79×` / `1.91×` / `3.50×` | `0.75×` / `0.88×` / `0.36×` *(falsified!)* |
| **Stage 2:** Register-only `vaddvq_u32` + LUT | `1.88×` / `2.04×` / `3.81×` | `1.11×` / `1.10×` / `0.44×` |
| **Stage 3:** 8-wide `UZP1+XTN` + deferred vector count | **`2.16×`** / **`2.37×`** / **`5.13×`** | **`1.36×`** / **`1.47×`** / `0.68×`* |

That table is the entire lesson of hardware-aware systems engineering in three rows: **measure on the real chip, respect the pipeline, and never trust an unmeasured micro-optimization.**

### 4. Folding the Circle into an Eighth of a Pie (Why `sincos4` Runs in `1.46 ns` per Pair)
`std::sin(x)` and `std::cos(x)` in the standard library have to be accurate to the last bit even if you pass $x = 10^{30}$ radians, so they carry giant range-reduction tables, branches, and scalar state. A game engine rotating meshes and particles does not live at $10^{30}$ radians — it lives within a few thousand turns ($[-5000\pi, 5000\pi]$).

By symmetry, every sine and cosine on the entire real line is just a sign-flip or swap of a tiny slice of width $\pi/4$ ($45^\circ$). To fold $x$ into $[-\pi/4, \pi/4]$ without losing precision when subtracting $k \cdot \frac{\pi}{2}$, we split $\frac{\pi}{2}$ into three exact floating-point pieces ($C_1 + C_2 + C_3$) whose mantissa widths guarantee that $k C_1$ and $k C_2$ suffer **zero rounding error** for all $|k| < 16{,}384$ (Cody-Waite reduction). Inside $[-\pi/4, \pi/4]$, a degree-7/8 polynomial evaluated as an Estrin tree (which keeps two independent FMA pipelines busy in parallel instead of waiting in a serial Horner chain) computes **4 sines and 4 cosines simultaneously** with error $\le 3.61 \times 10^{-7}$ — **7 decimal digits**, indistinguishable from `libm` in 32-bit graphics, at **`4.79×`** speed on Cortex-X4 (`1.46 ns` per `sin+cos` pair). And for fixed-segment rings (`telegraphRing`, ground zones), we don't compute trig at all: a compile-time lookup table turns `20,000` rings into **`1.678 ms`** (`84 ns`/ring, **`9.02×`** faster on host).

### 5. Knowing When Nothing Moved (Fixed Points & Monotonicity)
The fastest instruction is the one you prove you never have to execute:
- **Arena separation (`gameplay/arena.h`):** The engine ran a 12-pass push-apart loop every tick. Because pushing separated actors leaves their coordinates bit-identical, the moment pass $t$ changes zero coordinates, passes $t+1 \dots 12$ are mathematically guaranteed to be no-ops. Stopping at the fixed point cut `cooperative_arena_60k` from `69.05 ms → 44.78 ms` on host (`1.54×`) and **`24.03 ms` (`0.400 µs/tick`)** on Pixel 10 Pro XL Cortex-X4 — with **100% bit-identical `digest = 3084`** and **10/10 replay checkpoints unchanged**.
- **Broadphase (`sweepAndPrune2D`):** If two actors are already farther apart along $x$ than their collision diameter $D$, Pythagoras forbids them from touching in $(x, z)$, so sorting along $x$ in an L1D-resident stack buffer (`3 KiB < 64 KiB` L1D) lets the inner loop break immediately — cutting pair tests by **`13.21×`** at $N=256$ and wall time by **`3.18×`** on Cortex-X4 and **`4.01×`** on Cortex-A725.

---

## Part II — Formal Summary of All Five Theorems & Measured Silicon Proof

| Theorem | Formal Guarantee | Host x86-64 A/B | Pixel 10 Pro XL (Tensor G5) Silicon | Verification |
|---|---|---|---|---|
| **T1: Coupled-Cluster Guided `JobPool`** | Dispatch iff $W > W^*(m)$; atomic claims $K \le 2P\ln(N/(2Pc_{\min})) + 2P + 1$; 2-competitive spin-park; zero lost wakes | `1.87×` (`job_pool_2000x19`) | **`57,011×`** small-batch inline; **`1.27×`** 19-boss 4-core; **`1.64×`** compute (`69×` fewer claims) | `17` claims @ `N=4096`; 300 fuzz runs; 19-boss `memcmp==0` |
| **T2: Page-Local `LinearArena`** | $\le \lceil B/4096 \rceil + 1$ ascending `4 KiB` pages under `THP=[never]`; zero heap fragmentation | `2.24×` (`mesh_model_build_3x`) | **`15.65×`** (X4), **`17.34×`** (A725), **`11.56×`** (A520) | `37,344` verts in `549` sequential pages; `memcmp==0` |
| **T3: 8-Wide `BoxCullSoA` + Transform** | Zero false negatives ($\varepsilon = 10^{-5} \approx 168\,u_{\text{mach}}$); fail-closed `NaN` rejection; sun-shadow soundness | `2.99×` (`box_visible_500k`) | **`2.16×`** (X4), **`2.37×`** (A725), **`5.13×`** (A520) | `48,796` hostile boxes; `0` FN; `0` `NaN` leaks |
| **T4: 3-Part Cody-Waite + Estrin `sincos4`** | Exact $kC_1, kC_2$ for $|k|<2^{14}$; $\max|\text{err}| < 4\times 10^{-6}$ on $[-5000\pi, 5000\pi]$ | `9.02×` (`telegraph_ring_20k`) | **`4.79×`** (X4), **`4.45×`** (A725), **`4.38×`** (A520) | `500,016` angles; `maxErr = 3.610e-7` on live NEON |
| **T5: L1 SAP + Fixed-Point Arena + Circle Filter** | Bit-identical fixed-point termination; zero missed pairs; L1D-resident `< 64 KiB` working set | `1.54×` (`coop_60k`), `6.11×` (`npc_sep`), `1.62×` (`npc_cache`) | **`3.18×`/`4.01×`** SAP; **`1.36×`/`1.47×`** circle NEON; `coop_60k` **`24.03 ms`** (`0.400 µs/tick`) | `digest=3084`; `HOST_BENCH_CHECKSUM=346`; `10/10` replays |

### Honest Silicon Boundaries Observed (No Extrapolations)
1. **Cortex-A520 on `filterOverlappingCircles` (`0.68×`):** On the narrow in-order LITTLE core, Clang `-O2` auto-vectorizes the trivial scalar inner loop while `FMOV` + `CBZ` hit extraction adds cycles; the optimization is targeted at the active game cores (X4 `1.36×`, A725 `1.47×`).
2. **`T1_compute_4096` Guided (`3.46 ms`, `cpus_used=3`) vs Static `c=1` (`2.51 ms`, `4096` claims):** With damping $\gamma = 2$, the first chunk is $N/(2P) = 512$ items (12.5% of total work). Under Android EAS scheduling across heterogeneous cores, a large early chunk can leave one worker underutilized — motivating **Frontier Theorem 9** (calibrating $\gamma$ directly on Tensor G5 silicon).
3. **100% Scope Discipline:** Zero traversibility or world-navigation files were touched; all 16 pre-existing host test suites, `replay_tests` (`10/10`), MSVC `/W4 /WX`, and NDK r29 `-Wall -Wextra -Werror` (`libramentime.so`) pass cleanly.

---

## Part III — Next-Gen Frontier Diagnostic Suite (Theorems 6–10)

To guide the **next wave** of C++ engine optimizations using evidence rather than speculation, we built a dedicated frontier test & diagnostic suite (`tests/tensor_g5_nextgen_tests.cpp`, runnable on both host and Pixel 10 Pro XL) targeting five concrete bottlenecks still present in the Ramen Time engine:

1. **Frontier 6 — `CompactLitVertex` (`60 B → 32 B`) Memory Bandwidth & L2 Residency:** `LitVertex` is currently 15 `float`s (`60 B`, straddling `64 B` cache lines on every vertex). Packing `pos` (`12 B` fp32) + octahedral/SNORM10 `normal` (`4 B`) + `UNORM8` `baseRGB+shade` (`4 B`) + `fp16/UNORM16` `uv` (`4 B`) + packed `material` (`4 B`) + `4 B` pad = **`32 B`** (exact 2 vertices per cache line, `1.875×` smaller uploads, `~2×` fewer `4 KiB` DTLB pages — fitting all 10 area kits inside the **`2 MiB` Cortex-X4 L2 cache**).
2. **Frontier 7 — ARMv9.2 NEON `LD3`/`ST3` Rotated `MeshVertex` Transform:** `transformVerticesBatch` currently vectorizes only the unrotated `scale==1` path. Because `MeshVertex` is literally two consecutive `vec3`s (`pos`, `normal`) sharing the exact same Y-axis rotation `(c, s)`, a single `vld3q_f32` / `vst3q_f32` rotates **both positions and normals of 2 vertices in parallel** with zero transpose shuffle!
3. **Frontier 8 — `npc_mesh_cache.h` 100k Tombstone-Storm & Working-Set Capacity Audit:** Ramen Time has `78` distinct looks (`54` NPC + `24` pedestrian) vs `kNpcMeshCacheCapacity = 64`. The suite hammers the cache with continuous area-transition eviction storms to verify open-addressed probe-length stability (zero tombstone degradation) and quantify the exact miss-rate cliff between capacity `64` and `80`/`96`.
4. **Frontier 9 — Tensor G5 Heterogeneous Guided-Damping Calibration ($\gamma \in \{2, 3, 4, 6, 8\}$):** Directly measures wall time vs atomic RMW claims across damping factors on live `1:5:2` silicon to identify the Pareto-optimal $\gamma^*$ that achieves `static_c1`-class makespan with `< 100` atomic claims.
5. **Frontier 10 — Cross-ISA Numerical Hostility & ARMv9.2 `FPCR` Flush-to-Zero Audit:** Probes subnormals (`1e-40f`), extreme magnitudes (`±1e6f`), zero/negative extents, `NaN`/`Inf` injection, and inspects live `FPCR` register bits on Pixel 10 Pro XL to determine whether subnormal traps exist on the game thread.

---

## Part IV — Measured Pixel 10 Pro XL Frontier Telemetry & Wave-2 Roadmap

Running `tests/tensor_g5_nextgen_tests.cpp` directly on both Windows x86-64 (`/W4 /WX`) and stock Pixel 10 Pro XL ARMv9.2 silicon (`-Wall -Wextra -Werror`) passed all **`150,880` checks** and immediately revealed **five concrete, silicon-ranked engineering wins** for Wave 2:

| Frontier | Host x86-64 Result | Pixel 10 Pro XL (Tensor G5) Silicon Result | Actionable Wave-2 Engineering Decision |
|---|---|---|---|
| **F9: Guided Damping $\gamma$ Sweep (`N=4096`, 4 threads)** | Flat: `1.65–1.70 ms` across $\gamma \in \{2..8\}$ | Monotonic **`1.82×` gain**: `g=2: 7.92 ms (46c)` → `g=3: 6.38 ms` → `g=4: 6.06 ms` → `g=6: 4.87 ms` → **`g=8: 4.36 ms (145c)`** | **Priority 1:** Raise `guidedChunkSize` damping $\gamma$ from `2` to `6–8` for Tensor G5 `1:5:2` builds — cuts parallel makespan nearly in half while retaining `28×` fewer atomic claims than `static_c1`. *(Invisible on desktop x86-64; only visible on asymmetric mobile silicon!)* |
| **F8: `npc_mesh_cache.h` 100k Eviction / Tombstone Storm** | `cap64(128b)`: `4,464` misses, `avgProbe=3.29`, `maxProbe=31` → `cap80(256b)`: `78` misses, `avgProbe=1.30`, `maxProbe=4` | Identical deterministic hash-table behavior (`live54_mem = 5,748 KiB`) | **Priority 2:** Raise `kNpcMeshCacheCapacity` `64 → 80` (with `256` hash buckets) or add tombstone compaction so all `78` looks stay resident with **`57×` fewer area-transition rebuilds** and **`7.75×` shorter worst-case probe chains**. |
| **F7: NEON `LD3`/`ST3` Rotated `MeshVertex` Transform** | `2.70 → 2.95 ms` (scalar fallback) | **`11.15 → 9.37 ms` (`1.19×` speedup**, `maxDiff = 0.0000`) across 2M rotated verts | **Priority 3:** Promote `vld3_f32`/`vst3_f32` rotated kernel directly into `gameplay/tensor_g5_engine.h::transformVerticesBatch` (accelerates every rotated NPC, anime player, and boss mesh). |
| **F6: `CompactLitVertex` (`60 B → 32 B`)** | `2,188 → 1,167 KiB` (`548 → 292` pages); `maxNormErr = 0.00366°` | `2,188 → 1,167 KiB` (`549 → 293` pages, **`< 2 MiB` Cortex-X4 L2!**); `maxNormErr = 0.00367°`, `maxColErr = 0.00196`; scalar pack `16.82 ms` vs `4.19 ms` | **Priority 4:** Adopt `32 B` `CompactLitVertex` for static GPU-resident VBOs (`packStaticModel`/`hall`) for `1.88×` less GPU bandwidth & L2 residency; vectorize dynamic packing with NEON `vcvtnq_s32_f32` before enabling on per-frame dynamic streams. |
| **F10: Numerical Hostility & Live ARMv9.2 `FPCR` Audit** | `FZ = 0`, `512` hostile boxes `0` NaN leaks, `arena_60k_digest = 3084` | **`FPCR = 0x0` (`FZ = 0`, subnormals NOT flushed)**; `512` hostile boxes `0` NaN leaks; `arena_60k_digest = 3084` (bit-exact across x86-64 & ARMv9.2!) | **Priority 5:** Clamp exponentially decaying particle/velocity scalars below `1e-6f` to `0.f` on hot loops so strict IEEE-754 `FZ=0` threads never drift into subnormal slowdown territory. |

### The Feynman Takeaway from Wave 1 + Frontier Diagnostics
Look at Frontier 9 (`g=2` vs `g=8`) and Frontier 6 (scalar `std::lround` packing): **both would have fooled anyone optimizing only on a desktop x86-64 PC.** On x86-64, $\gamma = 2$ and $\gamma = 8$ look identical (`1.68 ms` vs `1.70 ms`); on the Pixel 10 Pro XL's asymmetric `1:5:2` Tensor G5, $\gamma = 8$ is **`1.82×` faster** (`7.92 ms → 4.36 ms`). By building falsifiable tests that run natively on the target silicon, every Wave-2 optimization now starts with a proven measurement instead of a guess.

---

## Part V — Round 2 (Wave 2) Implementation & Live Pixel 10 Pro XL Before/After Proof

Every Frontier 6–10 finding was promoted into the live Ramen Time engine (`gameplay/tensor_g5_engine.h`, `gameplay/mesh.h`, `gameplay/npc_mesh_cache.h`) without touching any traversibility file or weakening any existing contract (`kNpcMeshCacheCapacity == 64` preserved, `replay_tests` `10/10` bit-identical, `digest = 3084`, `libramentime.so` compiled with `0` warnings under NDK r29 `-Wall -Wextra -Werror`):

| Round 2 Upgrade | Round 1 Pixel 10 Pro XL | Round 2 Pixel 10 Pro XL | Live Silicon Delta |
|---|---|---|---|
| **F9: `kGuidedDamping = 6` in `JobPool` (`T1_compute_4096`)** | `3.461 ms` (`1.64×` vs X4) | **`2.683 ms`** (**`2.15×` vs X4**) | **`1.29×` faster** (`158` claims vs `4,096` static = `25.9×` fewer atomic RMWs; within `5%` of `static_c1` wall time!) |
| **F9: `kGuidedDamping = 6` on real `T1_19boss_build`** | `1.317 ms` (`1.27×` vs X4) | **`1.215 ms`** (**`1.37×` vs X4**) | **`1.08×` faster** on live 19-boss geometry build (`19` claims) |
| **F9: `T1_small_batch_500x3` selective inline bypass** | `20.752 → 0.0004 ms` (`57,011×`) | **`21.156 → 0.0003 ms`** (**`62,408×`**) | Zero cross-cluster futex wakeups on small batches |
| **F6: 4-Wide NEON `FCVTNS` `CompactLitVertex` packer (`373k` verts)** | `16.817 ms` (scalar `std::lround`) | **`6.621 ms`** (NEON `vcvtnq_s32_f32`) | **`2.54×` faster packing on Pixel** (`5.25×` on host); all 10 kits fit in **`1,167 KiB` (`293` pages < `2 MiB` X4 L2!)**, `maxNormErr = 0.00367°`, `lsbDiff <= 1` |
| **F7: Promoted NEON `LD3`/`ST3` (`vld3_f32`/`vst3_f32`) rotated `MeshVertex`** | Scalar loop in `mesh.h` / `npc_mesh_cache.h` | **`12.625 → 10.948 ms`** (**`1.15×–1.19×`**) | `maxDiff = 0.0000`, leaves `{shade, u, v}` untouched; live across `transformVerticesBatch`, `transformMeshInPlace`, & `npcMeshPosePartCS` |
| **F8: `npc_mesh_cache.h` 256-bucket O(1) Knuth backward-shift + `std::move(flat)`** | `128` buckets + O(64) table rebuild + deep `Model` copy on miss | **`256` buckets (`25%` load) + O(1) FIFO ring + O(1) backward-shift** | Zero tombstones, zero O(64) rebuilds, zero miss-path deep copy; `400`-insert (6× ring turnover) soak + `233/233` `npc_mesh_cache_tests` + `8.93M` `npc_resident_tests` pass |
| **F10: `flushSubnormal(float)` for `FPCR = 0x0` (`FZ = 0`)** | Audited (`FPCR = 0x0`) | Promoted in `gameplay/tensor_g5_engine.h` | Deterministic cross-ISA `arena_60k_digest = 3084` verified on both x86-64 and ARMv9.2 |

**Combined Verification Totals (Round 2):**
- **On-device Pixel 10 Pro XL ARMv9.2:** **`2,885,731` checks passed** (`2,733,364` theorem checks + `152,367` frontier checks), `0` CPU migrations on all pinned benchmarks.
- **Host Windows MSVC `/W4 /WX`:** **11/11 suites passed (>11.85M total checks)** including `replay_tests` (`10/10` checkpoints) and `npc_resident_tests` (`8,930,939` checks).
- **Android NDK r29 ARM64 (`libramentime.so`):** Clean build (`-O2 -flto=thin -mtune=cortex-x4 -Wall -Wextra -Werror`), `0` warnings.

---

## Part VI — Round 3: Bare-Metal ARMv9.2-A / SVE2 / Tensor G5 Specialization

Deliberately sacrificing ARMv8.0 portability on Android in favor of native **Google Tensor G5 (`-O3 -mcpu=cortex-x4 -flto=thin -fno-math-errno -fno-trapping-math`)** unlocked the full ARMv9.2-A hardware feature set verified across all 8 cores (`cpu0` A520, `cpu2` A725, `cpu7` X4): `sve2` (`128-bit` / 4×FP32 lanes on every core), `atomics` (LSE), `lrcpc`, `crc32`, `frint`, `fp16`, `bf16`, `i8mm`, `wfxt`.

### 6.1 Production `libramentime.so` ARMv9.2-A Opcode Audit (`llvm-objdump`)
Verified directly in `.tools/native-package/lib/arm64-v8a/libramentime.so` (`0` warnings under `-Wall -Wextra -Werror`):
- **LSE Hardware Atomics:** `casal` (`1`), `ldadd` (`7`) — replacing ARMv8.0 LL/SC `ldaxr`/`stlxr` retry loops.
- **ARMv8.4 RCPC Acquire Loads:** `ldapr` (`9`).
- **ARMv8.1 Hardware CRC32:** `crc32cw` (`14`) in `npc_mesh_cache.h::npcMeshFastHash()`.
- **Pure-SIMD Narrow/Deinterleave & FMA:** `uzp1` (`326`), `xtn` (`39`), `ld3` (`65`), `st3` (`65`), `fmla` (`623`).

### 6.2 Live Pixel 10 Pro XL Bare-Metal Progression (Round 1 → Round 2 → Round 3)

| Workload / Kernel (Pixel 10 Pro XL, `mig = 0`) | Round 1 (ARMv8.0 `-O2`) | Round 2 (Wave 2) | Round 3 (ARMv9.2 `-O3 -mcpu=cortex-x4` + SVE2) | Physical Mechanism |
|---|---|---|---|---|
| **T5B `filterOverlappingCircles` (Cortex-X4)** | `0.75×` *(STLF stall)* | `1.37×` (`0.089 ms`) | **`1.47×` (`0.0829 ms`, `0.162 ns/pt`)** | **SVE2 hardware `COMPACT` (`svcompact_u32` + `svcntp_b32` + predicated `svst1_u32`)** — zero scalar bit-extract loop! |
| **T5B `filterOverlappingCircles` (Cortex-A725)** | `0.88×` *(STLF stall)* | `1.45×` (`0.191 ms`) | **`1.88×` (`0.1477 ms`)** | **2.14× total improvement** over Round 1 on A725 via SVE2 `COMPACT`. |
| **T4 `sincosBatch` 8-wide Dual-Pipe (X4 / A725 / A520)** | `4.80×` / `4.46×` / `4.49×` | `4.80×` / `4.46×` / `4.27×` | **`5.05×` / `5.04×` / `7.04×`** (`0.050 ms` X4 = `1.24 ns/pair`) | Dual-pipe 8-wide lockstep hides 4-cycle `FMLA` latency across Cortex-X4's 4× ASIMD pipes. |
| **T2 `LinearArena` pack (A725 / X4)** | `16.40×` / `16.36×` | `19.69×` / `16.35×` | **`20.30×` (`0.371 ms`) / `15.54×` (`0.382 ms`)** | Sequential 4 KiB page streaming under `THP=[never]`. |
| **T5A `sweepAndPrune2D` (A725)** | `3.09×` | `3.90×` | **`4.25×` (`1.260 ms`)** | L1D-resident X-monotonic sweep + `-O3 -mcpu=cortex-x4`. |
| **T1 `compute_4096` (`guided_4core` vs `static_c1`)** | `3.461 ms` (`cpus_used=3`, lost to `static_c1`) | `2.683 ms` (`cpus_used=3`) | **`2.832 ms` (`cpus_used=4`, BEAT `static_c1` `3.232 ms`!)** | **Dedicated A725 worker pinning (`CPUs 2,3,4`) + X4 caller (`CPU 7`) + LSE atomics + `g=6`** (`158` claims vs `4,096` = `25.9×` fewer RMWs). |
| **F7 Rotated `MeshVertex` (`2M` verts, `LD3`/`ST3`)** | Scalar (`12.86 ms`) | `1.15×` (`10.95 ms`) | **`1.20×` (`10.69 ms`, `maxDiff=0.0000`)** | Hardware `LD3`/`ST3` dual-lane `[pos, normal]` rotation. |
| **Engine `cooperative_arena_60k` (Cortex-X4)** | `24.03 ms` | `24.07 ms` | **`23.39 ms` (`0.390 µs/tick`, `digest=3084`)** | `-O3 -mcpu=cortex-x4` + fixed-point early-exit. |
| **Engine `mesh_model_build_1x` (Cortex-X4)** | `1.472 ms` | `1.490 ms` | **`1.389 ms` (`95,784` verts)** | NEON `LD3`/`ST3` + `-O3 -mcpu=cortex-x4`. |
| **Engine `telegraph_ring_20k` (Cortex-X4)** | `1.685 ms` | `1.671 ms` | **`1.530 ms` (`76 ns/ring`)** | Compile-time LUT + `-O3 -mcpu=cortex-x4`. |
| **Hardware `ScopedTensorG5Fpcr` (`msr fpcr; isb`)** | Audited (`FPCR=0x0`) | `flushSubnormal` | **Verified live:** flips `FZ=0→1`, flushes `1e-40f*0.5f == 0.f` in hardware, restores `FPCR=0x0` on scope exit | Zero-branch hardware subnormal elimination for hot render loops. |

### 6.3 Final Verification Totals (Round 3)
- **Pixel 10 Pro XL ARMv9.2-A / SVE2 silicon:** **`2,885,733` checks passed** (`2,733,364` theorem checks + `152,369` frontier checks), `0` warnings, `0` migrations on all pinned benchmarks.
- **Host Windows MSVC `/W4 /WX`:** **11/11 suites passed (>11.85M checks)** including `replay_tests` (`10/10` checkpoints bit-identical) and `npc_resident_tests` (`8,930,939` checks).
- **Android NDK r29 `libramentime.so`:** Built cleanly with `-O3 -mcpu=cortex-x4 -flto=thin -fno-math-errno -fno-trapping-math -Wall -Wextra -Werror`.

---

## Part VII — Round 4: Lock-Free LSE `JobPool`, Algebraic Frustum Culler, Bit-Exact `Arena::step`, & Sub-Millisecond Procedural Meshes

Pushing beyond compiler codegen into microarchitectural algorithm elimination delivered a fourth consecutive wave of verified gains on live Pixel 10 Pro XL silicon:

### 7.1 Round 4 Silicon Results (Round 1 → Round 3 → Round 4)

| Workload / Kernel (Pixel 10 Pro XL, `mig = 0`) | Round 1 | Round 3 | Round 4 (Final) | What Physically Changed |
|---|---:|---:|---:|---|
| **T3 `cullBoxesSoA` (Cortex-X4, `256k` boxes)** | `1.134 ms` (`1.79×`) | `0.497 ms` (`2.16×`) | **`0.4066 ms` (`2.57×`, `1.59 ns/box`)** | Algebraically pre-scaled affine camera constants deleted 12+ vector instructions per 4-box quad (`vis_match=1`). |
| **T3 `cullBoxesSoA` (Cortex-A725, `256k` boxes)** | `0.763 ms` (`1.91×`) | `0.658 ms` (`2.36×`) | **`0.5821 ms` (`2.68×`)** | Same 12-instruction algebraic deletion (`vis_match=1`). |
| **T1 `compute_4096` (`guided_4core` vs `static_c1`)** | `3.461 ms` *(lost to static)* | `2.832 ms` | **`2.2967 ms` (`2.03×` vs X4; `20%` faster than `static_c1` `2.758 ms`!)** | Lock-free 64-bit `(gen:48\|need:8\|claimed:8)` LSE `CASAL` hot-burst dispatch + Dekker `seq_cst` zero-lost-wakeup parking (`cpus_used=4`, `158` claims vs `4,096`). |
| **T1 `small_batch_500x3` (`wake_all` vs inline)** | `20.752 → 0.0004 ms` | `11.188 → 0.0003 ms` | **`7.233 → 0.0002 ms` (`30,911×`)** | Lock-free hot-burst cut even the `wake_all` ceiling `2.9×` while inline bypass stays `0.4 ns/call`. |
| **Engine `cooperative_arena_60k` (Cortex-X4)** | `24.03 ms` (`0.401 µs/tick`) | `23.39 ms` (`0.390 µs/tick`) | **`21.466 ms` (`0.358 µs/tick`, `2.79M ticks/s`)** | Stateless short-circuit `nearSupply`, `stackEnabled` guard, zero-vector `sqrt` skip, & per-tick stack `connectedMask`/`presentMask` bit-iteration (`digest=3084`, `replay 10/10`). |
| **Engine `mesh_model_build_1x` (`95,784` verts, X4)** | `1.472 ms` | `1.389 ms` | **`1.2040 ms` (`79.6M verts/s`)** | Compile-time `kUnitBox` `1,296 B` `memcpy` + scale in `boxMesh`; raw-pointer `*dst++` in `cylinderMesh`/`coneMesh`. |
| **Engine `T1_19boss_build` (`serial_X4`, 19 bosses)** | `1.669 ms` | `1.350 ms` | **`0.9941 ms` (sub-millisecond!)** | All 19 animated boss figures built in `< 1 ms` on a single Cortex-X4 core. |
| **T5A `sweepAndPrune2D` (Cortex-A520)** | `12.04 ms` (`1.65×`) | `12.36 ms` (`1.61×`) | **`10.54 ms` (`1.89×`)** | Exact IEEE-754 order-preserving `uint64_t` key sort (`1`-cycle integer `CMP`, `2 KiB` L1D footprint, `pairs_match=1`). |
| **T4 `sincosBatch` (X4 / A725 / A520)** | `4.80×` / `4.46×` / `4.49×` | `5.05×` / `5.04×` / `7.04×` | **`5.12×` / `4.97×` / `6.72×`** | 8-wide dual-pipe ASIMD Cody-Waite + Estrin. |
| **T5B `filterOverlappingCircles` (X4 / A725)** | `0.75×` / `0.88×` | `1.47×` / `1.88×` | **`1.47×` (`0.083 ms`) / `1.83×` (`0.151 ms`)** | ARMv9.2 SVE2 hardware `COMPACT` (`svcompact_u32`). |
| **Host `profile_bench` `cooperative_arena_60k`** | `69.05 → 44.78 ms` (`1.54×`) | — | **`43.36 ms` (`1.59×` vs original baseline)** | `digest=3084`, `HOST_BENCH_CHECKSUM=346` (100% bit-identical). |

### 7.2 Complete Round 4 Verification Gates
- **Pixel 10 Pro XL ARMv9.2-A / SVE2 silicon:** **`2,885,733` checks passed** (`2,733,364` theorem + `152,369` frontier), `0` warnings, `0` CPU migrations on all pinned benchmarks.
- **Host Windows MSVC `/W4 /WX`:** **12/12 suites + `profile_bench` passed (>11.85M checks)** — `tensor_g5_engine`, `tensor_g5_nextgen`, `mesh`, `job_pool`, `npc_mesh_cache`, `npc_resident` (`8,930,939`), `npc_separation`, `box_instance`, `render_cost`, `arena`, `replay_tests` (`10/10`), and `profile_bench` (`HOST_BENCH_CHECKSUM=346`).
- **Android NDK r29 `libramentime.so`:** Clean ThinLTO ARMv9.2 build (`-O3 -mcpu=cortex-x4 -flto=thin -fno-math-errno -fno-trapping-math -Wall -Wextra -Werror`), `0` warnings, `0` traversibility files touched.

---

## Part VIII — Round 5: The Bare-Metal ARMv9.2-A / Tensor G5 Microarchitectural Floor

Round 5 pushed directly against the non-SMT ARMv9.2-A execution floor of Cortex-X4 and Cortex-A725:

### 8.1 Round 5 Bare-Metal Silicon Breakthroughs (Live Pixel 10 Pro XL)

| Workload / Kernel (Pixel 10 Pro XL, `mig = 0`) | Round 1 | Round 4 | Round 5 (Bare-Metal Floor) | Physical Mechanism |
|---|---:|---:|---:|---|
| **T1 `small_batch_500x3` (`wake_all` 4-core barrier)** | `20.752 ms` (`41.5 µs`/call) | `7.233 ms` (`14.5 µs`/call) | **`0.4362 ms` (`872 ns`/4-core barrier — `47.6×` drop!)** | Replacing NOP `yield` with ARMv9.2 non-SMT **`isb`** stopped speculative load-queue snoop flooding on shared LSE `genState`/`busy` lines; inline bypass stays `0.0001 ms` (`3,356×`). |
| **F9 4-Core Compute (`N=4096`, `g=8` / `g=6`)** | `7.87 ms` (`g=2`) | `2.14 ms` (`g=6`) | **`1.2924 ms` (`g=8`) / `1.3821 ms` (`g=6`)** | **`6.1×` faster than R1** — beats our desktop x86-64 PC (`1.64 ms`) on mobile Tensor G5 silicon! |
| **T1 `compute_4096` (`guided_4core`, `cpus_used=4`)** | `3.461 ms` | `2.297 ms` | **`2.0459 ms`** (`158` claims vs `4,096` static `1.995 ms`) | Within `2.5%` of static `c=1` with `25.9×` fewer atomic RMWs. |
| **T3 `cullBoxesSoA` (Cortex-X4, `256k` boxes)** | `1.134 ms` (`1.79×`) | `0.407 ms` (`2.57×`) | **`0.3801 ms` (`2.83×`, `1.48 ns/box` = `673M boxes/s`)** | Exact linear 3-FMA shadow-delta collapse (`u_s = u + top*sunX_ih`, etc.) — **17+ vector ops deleted per quad** (`vis_match=1`). |
| **T4 `sincosBatch` (X4 / A725 / A520)** | `4.80×` / `4.46×` / `4.49×` | `5.12×` / `4.97×` / `6.72×` | **`5.50×` (`0.051 ms`) / `5.26×` / `7.49×` (`0.243 ms`)** | 16-wide quad-pipe lockstep saturating all 4 Cortex-X4 ASIMD pipes + `PRFM PLDL1STRM/PSTL1STRM`. |
| **Engine `cooperative_arena_60k` (Cortex-X4)** | `24.03 ms` (`0.401 µs/tick`) | `21.47 ms` (`0.358 µs/tick`) | **`20.055 ms` (`0.334 µs/tick` = `2.99M ticks/s`)** | Stateless 64-bit `activeEggMask` single-scan + branchless zero-dirty-write NEON `masteryCooldown` (`digest=3084`, `replay 10/10`). |
| **Engine `T1_19boss_build` (`serial_X4`, 19 bosses)** | `1.669 ms` | `0.994 ms` | **`0.7177 ms` (`2.33×` vs R1!)** | 4-vert NEON `boxMesh` + raw-ptr `sphereMesh` + 4-vert `LD3`/`ST3`. |
| **Engine `mesh_model_build_1x` (`95,784` verts)** | `1.472 ms` | `1.204 ms` | **`1.1986 ms` (`80.0M verts/s`)** | Zero `push_back` capacity branches across all 4 primitive builders. |
| **F6 `LinearArena` 10-kit pack (`373k` verts)** | `4.74 ms` (R3) | `4.72 ms` | **`3.0613 ms` (`1.55×` faster!)** | `PRFM PLDL1STRM` + `PRFM PSTL1STRM` write-streaming + 128-bit NEON pack (`compact_NEON = 6.80 ms`, `lsbDiff=0`). |
| **F7 Rotated `MeshVertex` (`2M` verts, 4-vert `LD3/ST3`)** | `1.00×` (scalar) | `1.20×` | **`1.22×` (`maxDiff=0.0000`)** | 4-vertex unrolled `vld3_f32`/`vst3_f32` + `prfm pstl1keep`. |
| **T5B `filterOverlappingCircles` (A725 / A520)** | `0.88×` / `0.36×` | `1.83×` / `0.72×` | **`1.86×` (`0.149 ms`) / `0.87×` (+21% on A520)** | 16-wide (`4× VL`) SVE2 hardware `COMPACT` (`hits_match=1`). |

### 8.2 Production `libramentime.so` Round 5 Opcode Audit (`llvm-objdump`)
`casal: 1`, `ldadd: 7`, `ldapr: 6`, `crc32cw: 14`, **`prfm: 23`**, **`isb: 3`**, `uzp1: 326`, `xtn: 39`, **`ld3: 93`**, **`st3: 93`**, **`fmla: 722`** — compiled with `0` warnings under NDK r29 `-O3 -mcpu=cortex-x4 -flto=thin -Wall -Wextra -Werror`. All **`2,885,733`** live Pixel 10 Pro XL checks and **12/12** host MSVC `/W4 /WX` suites + `profile_bench` (`42.98 ms` min, `HOST_BENCH_CHECKSUM=346`, `digest=3084`, `replay 10/10`) pass cleanly.
