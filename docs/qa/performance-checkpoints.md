# Quality Fortress: Performance Checkpoints

Sustained target: 30 FPS on the Pixel 10 Pro XL, 33.33 ms frame budget.
Provisional device targets: P50 and P95 at or below 33.33 ms, investigate
P99 above 50 ms, flag gaps above 100 ms. These are device budgets; host sim
times are not gated against them.

## Measurement integrity

Keep separate: simulation tick rate, render callback rate, CPU submission
time, GPU execution time, frame presentation rate, display refresh rate.
`FrameTiming` and `Profiler` measure callback intervals and CPU wall scopes
only. No presented-frame backend exists for the GLSurfaceView path yet;
Perfetto / SurfaceFlinger timing must be verified against the actual
rendering path before any FPS claim. Unavailable metrics are `null`, never
zero.

## Checkpoints

| ID | Checkpoint | Status |
|---|---|---|
| PERF-01 | Market exterior, idle | NOT_STARTED (device) |
| PERF-02 | Market interior and counter | NOT_STARTED (device) |
| PERF-03 | Opening Golden Chicken, Phase 1 | NOT_STARTED (device) |
| PERF-04 | Golden Chicken, Phase 2 | HOST_ONLY (qf_perf_checkpoint: host sim percentiles + determinism; device BLOCKED) |
| PERF-05 | Golden Chicken, Phase 3 | NOT_STARTED (device) |
| PERF-06 | Four-player Golden Chicken | NOT_STARTED (device) |
| PERF-07 | District transition, Market to Canal | NOT_STARTED (device) |
| PERF-08 | Repeated world traversal | HOST_ONLY (profile_bench world workload; not a device checkpoint) |
| PERF-09 | Heavy rain outdoors | NOT_STARTED (device) |
| PERF-10 | Indoor transition during rain | NOT_STARTED (device) |
| PERF-11 | Worcester Common | NOT_STARTED (device) |
| PERF-12 | Historical map with discoveries | NOT_STARTED (device) |
| PERF-13 | Technocopia research interaction | NOT_STARTED (device) |
| PERF-14 | Bowl Builder, four players | NOT_STARTED (device) |
| PERF-15 | Regional boss encounter | BLOCKED_CONTENT_NOT_IMPLEMENTED for 11 of 14 bosses |
| PERF-16 | Susano, stages 1 through 5 | SYNTHETIC fixture only; campaign reachability not proven |
| PERF-17 | Broth Walker encounter | NOT_STARTED (device) |
| PERF-18 | NPC-heavy environment | NOT_STARTED (device) |
| PERF-19 | Mural-heavy downtown | BLOCKED_CONTENT_NOT_IMPLEMENTED (downtown geography missing) |
| PERF-20 | Extended gameplay soak | NOT_STARTED (device; 30 min thermal/memory) |

## Protocol (device runs, when authorized)

Warmup 60 s, measure 120 s, repeat 3 times, record commit, APK SHA256,
device model, Android version, resolution, refresh rate, player/controller
counts, weather, RNG seed, battery, charging, thermal status. Compare
equivalent runs only. Flag reproducible P95 +10%, P99 +15%, memory +10%.
Never compare charging and discharging runs as equivalent.
