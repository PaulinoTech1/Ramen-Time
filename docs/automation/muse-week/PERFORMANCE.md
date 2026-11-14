# PERFORMANCE.md — Operation Seven-Day Autonomous Development

Profiling results and comparisons. Record actual measurements and unavailable metrics separately. Do not equate host tests, emulator functionality, and physical device performance.

## Targets

- Sustained 30 FPS. Nominal frame budget 33.33 ms.
- P50 at or below 33.33 ms. P95 at or below 33.33 ms. Investigate P99 above 50 ms. Investigate repeated stalls above 100 ms. No substantial sustained thermal degradation. No unexplained memory growth.

## Baseline

- Host: HOST_BENCH_CHECKSUM=2629 (190/190 regression; re-baselined from 2626 on 2026-11-13, Boss-approved: walk-across gates + the tether clamp move the seeded bench trajectories). Host benchmarks are not device frame times.
- Device frame times: NOT yet measured this week. RamenProbe/gfx-probe not yet run. 25-NPC benchmark: host only so far; device measurements pending physical Pixel access.

## (Add measurements below with date, target, method, results.)
