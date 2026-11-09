# Operation Overdrive: current delivery

## Implemented GLES changes

The production backend remains OpenGL ES. Resident indexed cube geometry with compact instances replaces repeated CPU projection and triangle uploads. Resident player meshes apply position, bob and facing in the vertex shader; pose/material changes invalidate their caches. Counter and wet-floor meshes retain explicit dirty keys. Dynamic geometry is staged into bounded storage and uploaded before queued draws; three fenced stores rotate without blocking waits. Overflow drains and orphans a bounded store, with counters. Cached program, VAO and array-buffer state resets at context initialization. New-context failures can explicitly recover to the original backend.

`gl_stats.h`, `gpu_clock.h`, `stream.h`, `boxes.h`, `gfx.h` and `native.cpp` implement these changes. `box_instance.h` and `actor_pose.h` keep geometry and transforms independently host-testable. The optional Vulkan scaffolding is unconnected to this game build.

## Matched physical Pixel result

Both modes ran in the same signed 0.1.10 APK on the Pixel 10 Pro XL, Android 17, PowerVR D-Series OpenGL ES 3.2, at 1869 x 900 internal resolution. Scene 6 is a frozen, four-player phase-two rendering fixture; these are not live combat or presented-FPS results. Source hashes are embedded in the APK as `rt-build.json`. Raw reports: `docs/evidence/gfx/od-p2-base` and `od-p2-opt`; comparison: `docs/evidence/od/p2.json`.

| Metric | Original mode 0 | Optimized mode 2 |
|---|---:|---:|
| Capture duration | 122.19 s | 122.77 s |
| CPU submission samples | 6,120 | 7,320 |
| Mean CPU submission | 19.000 ms | 3.581 ms |
| P95 CPU submission | 23.406 ms | 4.828 ms |
| P99 CPU submission | 25.546 ms | 15.501 ms |
| Maximum CPU submission | 516.925 ms | 373.531 ms |
| Mean draw calls/frame | 38 | 20 |
| Mean uploads/frame | 35.000 | 1.001 |
| Mean upload bytes/frame | 238,113 | 79,419 |
| Maximum observed PSS | 180,223 KiB | 162,842 KiB |
| Maximum Android thermal status | 0 | 0 |
| GPU execution time | N/A | N/A |
| Presented FPS | N/A | N/A |

Mean CPU submission decreased 81.2%; dynamic bytes decreased 66.6%. Submission includes driver waits; it is not pure CPU arithmetic or GPU execution. The largest baseline subspans were box submission/projection (10.405 ms) and model packing/submission (3.267 ms), both inclusive of driver interaction. Remaining initialization outliers require investigation. One paired run gives medium confidence for this fixture, not long-session performance. Instrumentation is identical across modes but its absolute overhead is not independently measured. Ambient conditions/case were not recorded. GPU elapsed timing was disabled after capability validation; SurfaceFlinger latency supplied no usable presentation intervals.

Numerical screenshot comparison: mean absolute RGB-channel difference 0.00134/255 overall, 0.00104 in the world region, with no world-region pixels exceeding 16/255. This does not replace human inspection of dynamic hazards.

## Verification and limits

The existing full native run passed 123 suites; subsequent focused runs also passed the newly added stream and GL-state suites and reran geometry/pose checks (125 distinct suites total). Fake-GL ownership/state tests are host evidence only. Java frame-budget, navigation, assignment, timing and trigger checks passed. Six Python reporting checks passed. APK preparation verifies the original signer/package, music assets, JNI exports and installed APK hash. A 33.6-second optimized Pixel smoke reported no GL errors or fallback.

Two earlier captures lost foreground and are explicitly failed/incomparable. The hardened harness checks foreground throughout, validates process continuity and records thermal early stops separately. Newest user direction prioritizes installing working gameplay updates; the requested 30-minute run remains **not run**. No sustained 60-FPS or battery-life claim is made.

Remaining risks: driver-managed orphan backing storage, full EGL-loss/lifecycle acceptance, actual controller and combat visual acceptance, cold driver-cache compilation, and sustained memory/thermal behavior. Native memory diagnostics were not run. Do not drive resolution from CPU submission alone.

Next priorities: sustained synthetic combat with `python tools/gfx-probe.py SERIAL od-long 1800 8 2`; then repeat matched live workload captures, physical controller/lifecycle checks, and GPU timing through a verified supported facility. Retain the original GLES path. A Vulkan comparison is a separate experiment after these bottlenecks are measured.
