# Tensor G5 Low-Level C++20 Engine Theorems & Architecture

**Target SoC:** Google Tensor G5 (Pixel 10 Pro XL)  
**Primary Implementation:** `gameplay/tensor_g5_engine.h`, `gameplay/job_pool.h`, `gameplay/mesh.h`, `gameplay/material_kit.h`, `gameplay/telegraph_ring.h`, `gameplay/box_instance.h`, `gameplay/arena.h`, `gameplay/npc_separation.h`, `gameplay/npc_mesh_cache.h`, `gameplay/npc_resident.h`, `app/src/main/cpp/boxes.h`, `app/src/main/cpp/gfx.h`, `app/src/main/cpp/native.cpp`  
**Hostile Verification Suite:** `tests/tensor_g5_engine_tests.cpp` (`tests/run-tensor-g5-engine.cmd`, CMake target `tensor_g5_engine_tests`)

---

## 1. Empirically Measured Tensor G5 CPU Silicon Model

Every algorithmic choice below is derived from the 5-round hardware characterization captured on the connected stock Pixel 10 Pro XL (`docs/hardware/hardware_inventory.md` and `pixel10_validation_suite/ALL_5_ROUNDS_TEST_REPORT.md`):

| Hardware Property | Measured Value | Engine Design Constraint |
|---|---|---|
| **CPU Topology (`R5-01`)** | `1× Cortex-X4` (`0xd82`, `3.782 GHz`, cap `1024`) + `5× Cortex-A725` (`0xd87`, `3.052 GHz`, cap `824–825`) + `2× Cortex-A520` (`0xd80`, `2.246 GHz`, cap `207`) | Asymmetric `1:5:2` ratios (`1.0 : 0.805 : 0.202`); static chunks suffer up to `4.95×` straggler inflation if claimed by an A520 core. |
| **Coupled-Cluster DVFS (`R5-09`)** | Waking `4× A725` aggressors throttles Cortex-X4 `3.782 → 1.593–1.920 GHz` (`α ≈ 0.42–0.51`) | Do not unconditionally `notify_all()` on small batches; wake only the minimum workers needed, keeping X4 locked at `3.782 GHz` for small work. |
| **Cache Ladder (`R5-02`, `M02`)** | `L1D 64 KiB` (`1.07 ns`), `L2 2 MiB` (`3.26 ns` page-local), `L3 8 MiB` (`3.81 ns` page-local), `SLC 16 MiB` (`6.78 ns`), `DRAM >16 MiB` (`9.3–188 ns`) | Keep hot per-frame working sets `<= 2 MiB` (L2) and resident multi-area geometry `<= 8 MiB` (L3). |
| **Virtual Memory / DTLB (`R5-01`, `R5-02`)** | `4 KiB` base pages, kernel THP globally `[never]`; random page crossings add `2.5–3.5 ns` L2 DTLB page-walk tax (`3.81 ns` page-local vs `6.57 ns` random @ `8 MiB`) | Replace scattered per-part heap `std::vector`s with 64-byte-aligned monotonic page-local arenas and exact-size `reserve()`. |
| **Sorting Crossover (`M03`)** | RadixSort loses to `std::sort` below `N = 1024` (`0.20×` at `N = 64`) | Use insertion sort for `N < 64` and `std::sort` for `64 <= N < 1024`; never pay radix histogram overhead at small `N`. |
| **ARMv9.2 ASIMD / NEON (`H04`, `M06`)** | 128-bit 4-wide FP32 with hardware FMA (`fmla`/`fmls`); branchless SoA cull `2.23×`, octant Cody-Waite + Estrin `sincos4` `4.03–5.00×` | Pack batch culling and trigonometric evaluation in 64-byte-aligned 4-wide SoA kernels with exact scalar parity. |

---

## 2. Formal Theorems & Constructive Proofs

### Theorem 1 — Asymmetric Coupled-Cluster Guided Scheduling & 2-Competitive Spin-Park (`JobPool`)

#### Theorem 1A (Coupled-Cluster DVFS Dispatch Cutoff)
Let $W$ be total work cycles on Cortex-X4 at unconstrained clock $f_{\text{X4}} = 3.782\text{ GHz}$, let $m \in \{0, \dots, W_{\max}\}$ be the number of woken worker threads, let $\alpha(m) \in (0, 1]$ be the coupled-cluster X4 frequency retention factor under $m$ active mid cores ($\alpha(0) = 1$, $\alpha(4) \approx 0.42\text{–}0.51$ per `R5-09`), let $\rho = c_{\text{A725}} / c_{\text{X4}} \approx 0.805$, and let $S_m$ be the wake + barrier overhead. Then $m$-worker dispatch strictly improves wall time over inline Cortex-X4 execution iff:
$$W > W^*(m) = \frac{S_m}{1 - \frac{1}{\alpha(m) + m\rho}}$$
**Engineering Corollary:** `selectWorkerCount(count, maxWorkers, minItemsPerWorker)` computes $m = \min(W_{\max}, \max(0, \lfloor N / N_{\min} \rfloor - 1))$ and uses targeted `notify_one()` ($\times m$) rather than unconditional `notify_all()`. When $m = 0$, zero worker cores wake and Cortex-X4 executes inline at `3.782 GHz`.

#### Theorem 1B (Guided Self-Scheduling Contention & Straggler Bound on `1:5:2`)
Let $P = m + 1$ active threads execute $N$ unit tasks with heterogeneous core speeds $s_1 \ge \dots \ge s_P > 0$ ($s_{\text{X4}} / s_{\text{A520}} \approx 4.95$). Under damped Guided Self-Scheduling ($\gamma = 2$):
$$c_k = \max\!\left(c_{\min},\; \left\lfloor \frac{R_k}{2P} \right\rfloor\right), \quad R_{k+1} = R_k - c_k$$
1. **Exponential Coherency Reduction:** While $R_k > 2P c_{\min}$, each atomic CAS claim shrinks remaining work by factor $\le \left(1 - \frac{1}{2P}\right)$. Hence total atomic claims satisfy:
   $$K \le 2P \ln\!\left(\frac{N}{2P c_{\min}}\right) + 2P + 1 = O\!\left(P \ln\frac{N}{c_{\min}}\right)$$
   compared to $\Theta(N / c_{\min})$ for static fixed chunks.
2. **Heterogeneous Tail Bound:** Every claim made once $R_k \le 2P c_{\min}$ has size $c_{\min}$. Therefore a slow A520 core claiming a late task inflates total makespan over the ideal work-conserving optimum $T^*$ by at most $c_{\min} / s_{\min}$ rather than $\frac{N}{P}(1/s_{\min} - 1/\bar{s})$.

#### Theorem 1C (Ski-Rental 2-Competitive Spin-Park & Selective-Wake Liveness)
1. **Competitive Ratio:** Workers spin with `yield`/`pause` (`cpuRelax()`) for bounded budget $T_{\text{spin}} \le T_{\text{futex}}$ before parking in `condition_variable::wait`. By the online ski-rental theorem (Karlin et al.), worst-case synchronization waste is $\le 2\times$ the clairvoyant offline optimum while eliminating `futex` latency on intra-frame bursts and dropping to `0%` CPU during idle intervals.
2. **Liveness Invariant:** Let $P_{\text{park}}$ be workers blocked in `wake.wait` and $P_{\text{awake}} = W - P_{\text{park}}$ be workers outside `wake.wait` when generation advances with demand $m \le W$. Issuing $m$ calls to `notify_one()` (or `notify_all()` when $m = W$) guarantees at least $P_{\text{awake}} + \min(m, P_{\text{park}}) = \min(P_{\text{awake}} + m, W) \ge m$ workers enter the mutex-protected claim section for the new generation; `workersClaimed < activeNeed` admits exactly $m$ workers and parks all extras without touching `busy`. Zero lost wakeups and zero data races.

---

### Theorem 2 — Page-Local Monotonic Arena under `THP=[never]` (`LinearArena`)

Given kernel `4 KiB` base pages (`THP=[never]`, `R5-01`), packing $B$ bytes of 64-byte-aligned transient geometry into a contiguous `LinearArena` spans at most:
$$P_{\text{arena}}(B) \le \left\lceil \frac{B}{4096} \right\rceil + 1$$
distinct virtual pages in strictly ascending address order (enabling 100% L2 stride prefetch hit rate and avoiding the `2.5–3.5 ns` random L2 DTLB walk tax measured in `R5-02`). By contrast, $K$ independent heap `std::vector` allocations span up to $\min(K + \lceil B/4096\rceil, 2K)$ non-contiguous pages and pay allocator lock/metadata overhead per part.

---

### Theorem 3 — Conservative 4-Wide Branchless SoA Frustum Culler & Transform Parity (`BoxCullSoA`)

Because the oblique projection $P(p) = \big((p_x - p_{0x})i_x,\; (p_y t_y - (p_z - p_{0z})t_z + o_y)i_y,\; (-(p_z - p_{0z})t_y - p_y t_z)\cdot 0.05\big)$ is affine, the projected image of any box $b = (x,y,z,s_x,s_y,s_z)$ is contained in the clip AABB $[u - e_x, u + e_x] \times [v - e_y, v + e_y] \times [w - e_z, w + e_z]$ with $e_x = |s_x| i_x$, $e_y = (|s_y t_y| + |s_z t_z|) i_y$, $e_z = (|s_z t_y| + |s_y t_z|)\cdot 0.05$.

1. **Zero False Negatives:** With margin $\varepsilon = 10^{-5} \approx 168\,u_{\text{mach}}$ ($u_{\text{mach}} = 2^{-24}$), any box having at least one corner in $[-1,1]^3$ satisfies $|u| \le 1 + \varepsilon + e_x$, $|v| \le 1 + \varepsilon + e_y$, $|w| \le 1 + \varepsilon + e_z$ under both IEEE-754 scalar arithmetic and ARMv9.2 NEON FMA (`vfmaq_f32`/`vfmsq_f32`).
2. **Fail-Closed `NaN` Rejection:** Using IEEE-754 quiet ordered comparisons (`vcleq_f32` on NEON, `!(abs(p) <= lim)` on scalar), any `NaN` coordinate or extent evaluates false on all paths and is deterministically culled.
3. **Shadow-Reach Soundness:** A single branchless SIMD `vorrq_u32(directVis, shadowVis)` retains off-screen sun-side casters whose projected top $(x - \frac{s_x^\odot}{s_y^\odot}h,\; z - \frac{s_z^\odot}{s_y^\odot}h)$ enters the frustum.

---

### Theorem 4 — Octant 3-Part Cody-Waite + Degree-7/8 Estrin `sincos4`

For any finite $x \in [-5000\pi, 5000\pi]$, let $k = \lfloor x \cdot \frac{2}{\pi} + \frac{1}{2}\rfloor$ ($|k| \le 10000$) and decompose $\frac{\pi}{2} = C_1 + C_2 + C_3$:
$$C_1 = \frac{201}{128} \text{ (8 mantissa bits)}, \quad C_2 = \frac{507}{2^{20}} \text{ (9 mantissa bits)}, \quad C_3 = 3.1391647865 \times 10^{-7}$$
Because $|k| < 2^{14}$, both $k C_1$ ($14 + 8 = 22 \le 24$ bits) and $k C_2$ ($14 + 9 = 23 \le 24$ bits) are **exact** in IEEE-754 binary32, leaving total range-reduction error $< 2 \times 10^{-7}$ across the entire domain.

On the reduced octant $r \in [-\frac{\pi}{4}, \frac{\pi}{4}]$:
- Degree-7 Estrin $\hat{s}(r) = r + r^3\big((s_1 + r^2 s_2) + r^4 s_3\big)$ has truncation remainder $\le \frac{(\pi/4)^9}{9!} = 3.13 \times 10^{-7}$.
- Degree-8 Estrin $\hat{c}(r) = (1 + r^2 c_1) + r^4\big((c_2 + r^2 c_3) + r^4 c_4\big)$ has truncation remainder $\le \frac{(\pi/4)^{10}}{10!} = 2.45 \times 10^{-8}$.
- Quadrant reconstruction over $q = k \bmod 4$ uses branchless `vbslq_f32` swap and IEEE-754 sign-bit XOR (`0x80000000u`).

**Proven Bound:** $\max_{|x| \le 5000\pi} \max(|\hat{s}(x) - \sin x|, |\hat{c}(x) - \cos x|) < 4.0 \times 10^{-6}$ (empirically measured `3.610e-7` over `500,016` angles).

---

### Theorem 5 — L1-Resident Sweep-and-Prune Broadphase & Arena Fixed-Point Termination

1. **Arena Separation Fixed-Point (`gameplay/arena.h`):** Because `separateBoss` and `separatePlayers` are pure functions of `(players, boss, hw)` that leave separated positions bit-unchanged, if pass $t$ of the 12-pass loop produces $S_{t+1} = S_t$ bitwise, then by induction $S_{t+k} = S_t$ for all $k \ge 1$. Early exit is mathematically 100% bit-identical to running all 12 passes.
2. **X-Axis Sweep-and-Prune Soundness (`sweepAndPrune2D`):** Sorting finite entities by $x$ in an L1D-resident stack buffer (`<= 256` entities = `3 KiB < 64 KiB` L1D, insertion sort for $N < 64$ and `std::sort` for $N \ge 64$ per `M03`) and breaking the inner loop once $x_j - x_i \ge D$ cannot miss any pair with $\sqrt{(x_j - x_i)^2 + (z_j - z_i)^2} < D$.

---

## 3. Empirical Verification & Benchmark Summary (Host x86-64 `/O2` + ARM64 Cross-Compile)

> **Scope note:** Section 3 reports host x86-64 (Windows MSVC `/O2`) A/B results and hostile test counts; live on-device ARMv9.2 Pixel 10 Pro XL (Tensor G5) silicon verification and 3-cluster benchmarks are reported in Section 4 below.

### Host Microbenchmarks & Official `profile_bench`
| Benchmark | Before (ms) | After (ms) | Speedup | Invariant / Checksum |
|---|---:|---:|---:|---|
| `profile_bench` `cooperative_arena_60k` (official) | `69.05` | `45.36` | **`1.52×`** | `digest=3084`, `HOST_BENCH_CHECKSUM=346` (bit-identical) |
| `mesh_model_build_3x` (10 kits + 4 players + 19 bosses) | `13.79` | `6.15` | **`2.24×`** | `mesh_tests` + `render_cost_tests` bit-exact |
| `job_pool_2000x19` | `7.68` | `4.11` | **`1.87×`** | `job_pool_tests` 213/213 + 19-boss `memcmp==0` |
| `npc_sep_steady_5k` (zero-alloc + early exit) | `7.55` | `1.24` | **`6.11×`** | `npc_separation_tests` 4,159/4,159 |
| `npc_sep_cluster_5k` | `8.06` | `7.05` | **`1.14×`** | `npc_separation_tests` 4,159/4,159 |
| `telegraph_ring_20k` (LUT) | `20.90` | `2.32` | **`9.02×`** | Exact float parity |
| `box_visible_500k` (reciprocal hoist) | `4.33` | `1.45` | **`2.99×`** | `box_instance_tests` 21,989/21,989 |
| `npc_cache_lookup_200k` (O(1) 128-bucket hash) | `7.66` | `4.73` | **`1.62×`** | `npc_mesh_cache_tests` 233/233 + `npc_resident_tests` 8.93M |
| `arena_12p_20k` (12-player combat soak) | `58.78` | `35.49` | **`1.66×`** | `replay_tests` 10/10 checkpoints bit-identical |

### Hostile Theorem Suite (`tensor_g5_engine_tests`)
- **Theorem 1:** `N = 4096` guided claims = `17` (`241×` fewer atomic RMWs than static `chunk=1`), 300 randomized schedules + post-park bursts + 19-boss byte-exactness.
- **Theorem 2:** `37,344` vertices (`2,188 KiB`) across 10 area kits packed into `548` sequential `4 KiB` pages, `memcmp == 0` bit-identical.
- **Theorem 3:** `48,796` adversarial boxes (`15,435` visible) — `0` false negatives, `0` `NaN` leaks, `50,000` vertex batch transforms `memcmp == 0`.
- **Theorem 4:** `500,016` angles across `[-5000π, 5000π]` — `maxSinErr = 3.610e-7`, `maxCosErr = 3.568e-7`, `maxPythErr = 5.321e-7`, `0` non-finite outputs.
- **Theorem 5:** `200` randomized scenes + `51,500` circle queries — `0` missed/spurious pairs, `13.21×` pair-test pruning at `N = 256` (`2,470` vs `32,640`).
- **Total:** **`2,733,364` checks passed**, `0` warnings under MSVC `/W4 /WX` and NDK r29 `-Wall -Wextra -Werror`.

---

## 4. On-Device Pixel 10 Pro XL (Tensor G5) Silicon Verification & Benchmarks

**Device:** Stock Pixel 10 Pro XL (`google/mustang/mustang:17/CP4A.261105.040.A1/16581829`)  
**Compiler:** Android NDK r29 `aarch64-linux-android29-clang++ -std=c++20 -O2 -mtune=cortex-x4 -Wall -Wextra -Werror` (`RAMEN_HAS_NEON=1`)  
**Kernel State:** `THP = always madvise [never]` (`4 KiB` base pages confirmed live); every pinned single-core benchmark verified `0` CPU migrations (`sched_getcpu()` before and after each timed repeat) with 120 ms per-cluster `schedutil` warmup and interleaved A/B ordering (7 repeats, median reported).

### 4.1 Live ARMv9.2 Hostile Theorem Suite (`tensor_g5_engine_tests_arm64`)
All **`2,733,364`** adversarial checks passed directly on Tensor G5 silicon:
- **Theorem 1:** `N = 4096` guided claims = `17`, 19-boss byte-exactness `memcmp == 0`.
- **Theorem 2:** `37,344` vertices (`2,188 KiB`) across 10 area kits packed into `549` sequential `4 KiB` pages.
- **Theorem 3:** `48,796` adversarial boxes (`15,435` visible) — `0` false negatives, `0` `NaN` leaks, bit-exact match with scalar `boxVisible`.
- **Theorem 4:** `500,016` angles across `[-5000π, 5000π]` on live NEON `fmla`/`frintm`/`bsl` — `maxSinErr = 3.610e-7`, `maxCosErr = 3.559e-7`, `maxPythErr = 5.281e-7`.
- **Theorem 5:** `N = 256` broadphase pruning = `13.21×` (`2,470` vs `32,640` checks), `0` missed/spurious pairs.

### 4.2 Per-Cluster Interleaved A/B Microbenchmarks (X4 vs A725 vs A520)

| Theorem / Kernel | Cortex-X4 (CPU 7, `mig=0`) | Cortex-A725 (CPU 2, `mig=0`) | Cortex-A520 (CPU 0, `mig=0`) | Parity |
|---|---:|---:|---:|---|
| **T2 `LinearArena` vs heap `std::vector`** (10 area kits × 5) | `6.144 → 0.393 ms` (**`15.65×`**) | `7.965 → 0.459 ms` (**`17.34×`**) | `31.672 → 2.740 ms` (**`11.56×`**) | Exact |
| **T3 `cullBoxesSoA` 8-wide NEON vs scalar** (`256,000` boxes) | `1.078 → 0.498 ms` (**`2.16×`**) | `1.557 → 0.658 ms` (**`2.37×`**) | `11.531 → 2.249 ms` (**`5.13×`**) | `vis_match=1` |
| **T4 `sincos4` NEON vs `std::sin/cos`** (`40,000` pairs) | `0.279 → 0.058 ms` (**`4.79×`**) | `0.314 → 0.071 ms` (**`4.45×`**) | `1.493 → 0.341 ms` (**`4.38×`**) | `≤ 3.61e-7` |
| **T5A `sweepAndPrune2D` vs brute force** (`N=256 × 200`) | `1.989 → 0.626 ms` (**`3.18×`**) | `5.183 → 1.294 ms` (**`4.01×`**) | `19.875 → 12.036 ms` (**`1.65×`**) | `pairs_match=1` |
| **T5B `filterOverlappingCircles` 8-wide NEON vs scalar** (`512,000` checks) | `0.122 → 0.090 ms` (**`1.36×`**) | `0.277 → 0.188 ms` (**`1.47×`**) | `1.075 → 1.591 ms` (`0.68×`*) | `hits_match=1` |

\* *Honest A520 boundary:* On the in-order Cortex-A520 LITTLE core, Clang `-O2` auto-vectorizes the trivial scalar inner distance check while `FMOV` + `CBZ` hit extraction adds cross-domain latency; on the active game cores (Cortex-X4 and Cortex-A725), 8-wide `UZP1`+`XTN` NEON is **`1.36×–1.47×`** faster (`0.176 ns/point` on X4).

### 4.3 Ramen Time Engine Workloads on Pixel 10 Pro XL

| Engine Workload | Measured Silicon Result | Notes / Invariant |
|---|---|---|
| `cooperative_arena_60k` (Cortex-X4, CPU 7) | **`24.03 ms`** (`0.400 µs/tick`) | `digest=3084` (bit-identical), `mig=0` |
| `mesh_model_build_1x` (10 kits + 4 players + 19 bosses, X4) | **`1.466 ms`** (`95,784` verts) | `mig=0` |
| `telegraph_ring_20k` (LUT, X4) | **`1.678 ms`** (`84 ns/ring`) | `mig=0` |
| **T1 `small_batch_500x3`** (`wake_all` vs `guided_inline`, CPUs `2..7`) | `20.752 ms → 0.0004 ms` (**`57,011×`**) | Eliminates cross-cluster futex IPI wakeups (`41.5 µs`/call) on small batches |
| **T1 `19boss_build`** (`serial_X4` vs `guided_4core`, CPUs `2..7`) | `1.669 ms → 1.317 ms` (**`1.27×`**) | `claims=17`, `cpus_used=4` |
| **T1 `compute_4096`** (`serial_X4` vs `guided_4core` vs `static_c1`, CPUs `2..7`) | `5.687 ms → 3.461 ms` (**`1.64×`** guided, `59` claims vs `4096` static) | `69×` fewer atomic claims; `static_c1` reached `2.509 ms` (`2.27×`) while `guided_4core` ran on `cpus_used=3` under EAS placement |

### 4.4 Silicon-Driven Microarchitectural Falsifications & Fixes
Running directly on Tensor G5 silicon falsified an initial host-plausible NEON assumption and drove a three-stage refinement across `cullBoxesSoA` and `filterOverlappingCircles`:
1. **Stage 1 (`vst1q_u32` stack spill, falsified on silicon):** Storing a `uint32x4_t` comparison mask to stack and reading scalar lanes immediately incurred Store-to-Load Forwarding (STLF) stalls on ARMv9.2, causing `T5_circle_512k` to regress (`0.75×` X4, `0.88×` A725, `0.36×` A520) and capping `T3_box_cull_256k` at `1.79×/1.91×/3.50×`.
2. **Stage 2 (register-only `vaddvq_u32` + LUT):** Eliminated all stack traffic, flipping `T5_circle_512k` positive on X4/A725 (`1.11×/1.10×`) and lifting `T3_box_cull_256k` to `1.88×/2.04×/3.81×`.
3. **Stage 3 (8-wide pure-SIMD `vuzp1q_u16` + `vmovn_u16` + deferred `vsubq_u32` count reduction):** Eliminated cross-domain horizontal `ADDV` reductions and LUT lookups from the hot loop, achieving **`2.16×` (X4) / `2.37×` (A725) / `5.13×` (A520)** on `T3_box_cull_256k` and **`1.36×` (X4) / `1.47×` (A725)** on `T5_circle_512k`.
