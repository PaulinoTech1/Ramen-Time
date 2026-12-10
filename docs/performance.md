## Walk-in continuation observations

No new Pixel frame-time, GPU, memory, thermal, input or haptic latency measurement: screen was locked.240 decorative eggs use one geometry upload/draw, no rigid bodies,138240-byte shared VBO capacity. This is a bounded implementation choice, not a measured optimization. Profile exterior, interior, dialogue, entrance/scatter and full combat after unlocking, recording identical device/power conditions. Prior host/device observations below retain their original scopes.

# Performance

60 FPS is the confirmed sustained project target (Boss, 2026-11-14), superseding the earlier 30 FPS initial target; the basis is thermal monitoring plus TPU access through Google's beta program. Achievement is NOT claimed: sustained 60 FPS is unverified until device measurements exist, and sustained thermal behavior is the case that counts. No Vulkan, SIMD, TPU, energy or comparative optimization advantage is claimed.

The first bounded Pixel callback/submission, memory and thermal observations are recorded in [session-device-summary.md](session-device-summary.md), with raw evidence and workload limits. Ten retained600-callback windows had roughly60Hz callback cadence; this is not display-presentation or sustained multiplayer acceptance.

Before optimization, record revision/APK hash, OS/driver/backend, resolution, power/charging/brightness, ambient conditions and hardware topology. Use representative cooperative gameplay after warmup over sustained thermal load. Capture CPU/GPU and presented frame timing, memory/allocation stalls and thermal state with Perfetto/AGI and supported APIs. Compare equivalent baseline runs without changing gameplay or protections. Historical pre-Phase14 JNI timing could not isolate simulation from driver wait; Phase14 below adds separately bounded simulation and CPU submission scopes, not GPU timing.

Paused/unfocused rendering now uses GLSurfaceView on-demand mode; no energy reduction was measured. FrameTiming uses bounded600-element arrays, nearest-rank percentiles and preserves active stalls. Window reset excludes paused intervals. Its periodic copies/sorting/logging add overhead and must be accounted for in future measurements.

## 2026-11-07
No new device performance measurements this session (no install). Phase II/III add O(players^2) contagion checks per tick (4 players, negligible on host). The 30 FPS target is still unverified.

## Phase 12 weather: structural budget, not device measurements
No Pixel installation or new on-device timing/performance measurement was made for this phase. Earlier device observations above are historical and do not validate this weather APK. No sustained FPS, GPU time, CPU update time, memory/power/thermal/latency or battery advantage is claimed. The 30FPS sustained target remains unverified.

Bounded implementation, established from code/tests (not profiling):96 analytic rain streaks maximum;192 vertices;4floats per vertex;3072-byte maximum upload. One rain GL_LINES draw per raining frame, none when Clear; one allocated rain VAO/VBO per GL context. CPU batch uses a fixed3072-byte stack array; no per-particle heap allocation. Exposed-floor panel and3 sheen boxes add at most4 box draws while wet; a single canopy box is added only when the quest cat is present. No new textures/shadow maps/reflections or blend-heavy full-screen passes. These bounds do NOT prove acceptable rendering cost on Tensor G5.

Weather update uses bounded integer phase/wetness/particle clocks at the existing60Hz simulation rate. The configured30s/5s/30s/5s cycle is simulation time, not observed display cadence. Host test soak200000 ticks is correctness evidence, not a speed benchmark. Build elapsed seconds in evidence measure Gradle only, not game performance. Native frame remains55 floats; weather HUD strings follow existing periodic updates. Weather-only label changes preserve counter scroll position so rain ramps do not continually reset the safety notice; UI behavior still needs device acceptance.

Next measurement protocol: approve a specific weather APK install, record its hash/config and the existing baseline, compare equivalent1/4-player Clear/Rain runs after warmup, capture Perfetto/AGI CPU/GPU/presented-frame timings, allocations/memory, thermals and power under matching brightness/charging/ambient/controller topology. Verify telegraph contrast and notice readability while rain is active. Do not infer FPS from host checks or callback/submission cadence. Environmental sound remains unmet until an audio subsystem is separately implemented.
Phase12 build evidence: docs/evidence/weather-phase12-20261107-023121/gradle.log records BUILD SUCCESSFUL in5s,115tasks (24executed). This is a Windows build duration, not a game timing number. No CPU/GPU/frame-speed benchmark was run.

## Phase 14: observational profiling facilities (2026-11-07 America/New_York)
This is facilities + HOST-ONLY measurement, not Pixel performance acceptance. No Pixel install or new device observation was performed. Historical device observations above concern earlier builds and do not validate this APK. No FPS, GPU, power, thermal, TPU or device frame-time figure is claimed. No working gameplay system was optimized or rewritten on the basis of these microbenchmarks.

### Reading the counters / exact scope
PROFILE is a horizontally scrollable action-bar button, initially OFF. Tap to toggle and start a fresh diagnostic window; long-press to reset without changing enabled state. The existing scrollable HUD appends a PROFILE section without resetting customer/cat notice scroll for telemetry-only changes. JSON is emitted with logcat tag `RamenProfile` every600 eligible active callbacks (not every600 simulation ticks); JVM heap is sampled every120 eligible callbacks. Activity restore disables/resets diagnostics; GL surface-only recreation retains them. Pause/unfocus excludes callback intervals and heap samples; native input/render scopes may still record an on-demand draw. UI/lifecycle behavior remains device-unverified.

| Requested facility | Recorded field and honest boundary |
|---|---|
| Frame Time | `frame_callback`: Java monotonic callback-to-callback interval in ns, NOT display presentation or FPS; existing FrameTiming remains separate. |
| CPU Simulation Time | `cpu_simulation`: steady-clock wall span around Session.step; includes nested diagnostic overhead, not thread CPU utilization. |
| GPU Rendering Time | `gpu_rendering`: UNAVAILABLE, no GPU timer query backend; count0 and null measurements. |
| Input Processing Time | `input_native_packet`: native packet copy/decoding plus presence/cancel/event preparation; excludes controller transport, Android event queue and end-to-end latency. |
| Memory Usage | `memory_jvm_heap`: Runtime.totalMemory-freeMemory in bytes, JVM used heap only, NOT native/RSS/GPU/total application footprint. |
| Asset Streaming Time | `streaming_cache_refresh`: synchronous procedural world LOD refresh/rebuild only, NOT disk/network/texture I/O; explicit enter/restore paths without a profiler are not covered. |
| NPC Update Time | `npc_counter_updates`: individual counter cat.tick and story.step calls; two samples possible per tick, no broad NPC world simulation. |
| Physics Time | `physics_arena_inclusive`: whole Arena.step, including boss/combat; NOT isolated collision solver cost. |
| Thermal State | `thermal`: UNAVAILABLE, no thermal backend, NOT a temperature or a measured zero state. |
| Optional TPU Inference Time | `tpu_inference`: UNAVAILABLE, no inference engine/integration. |
| Additional CPU rendering scope | `cpu_render_submission`: native GL draw/submission wall span, may include driver blocking, NOT GPU duration or present time. |

Fixed11-counter arrays store uint64 count/sum/min/max/last with saturating overflow detection; saturated HUD means reset, no valid mean. Unsampled and unavailable JSON measurements are null, not measured zero; `available` describes a facility, not evidence that it ran on a device. CPU scope units in JSON are ns, memory is JVM bytes, thermal has state_unavailable unit. Nested scopes are NOT additive. No profiling save record, preference or gameplay feedback exists; diagnostic JSON is not a campaign restore format. Disabled spans do not read the clock. Enabled clock calls, HUD formatting, logging and synchronization add unmeasured overhead; no profiling overhead reduction is claimed.

Scenario changes reset counters. Native priority: opening > market_canal_streaming > counter > golden_chicken_four (4 present players in a live encounter, all boss phases) > rain > four_player > courtyard. Tags are coarse and conditions can overlap; record weather/phase/player count separately for comparisons. `courtyard` is a fallback tag and does not by itself certify an empty scene. Logs may occur before the new scenario has accumulated a full600 callbacks. Synthetic profile test JSON is explicitly marked synthetic_test_data and is not runtime measurement.

### Representative later device scenarios (not executed)
Record exact APK hash, hardware/OS/driver, power/brightness/ambient conditions, player/controller topology, resolution, save/setup, boss phase, weather and actual duration. Obtain separate device-install approval. Warm up, reset PROFILE, record logs and Perfetto/AGI presentation/CPU/GPU data where supported; repeat an equivalent baseline with diagnostics OFF to quantify instrumentation cost. No new gameplay cheats or fixture selectors were added.
1. Minimal courtyard: complete the mandatory opening/fight, leave menus closed, one player idle; note remaining decorative/NPC geometry and Clear weather. Not literally an empty renderer.
2. Restaurant/counter: return to Market and open RAMEN COUNTER after a fight; record dialogue/cat menu state and NPC counters.
3. Rain: allow the natural Clear/Gathering/Rain/Easing cycle; reset in a stable Rain window and record wetness/active rain.
4. Four-player: four joined slots, postfight Clear courtyard; compare equal inputs and controller topology.
5. Four-player Golden Chicken: four present slots during the normal three-phase encounter; record phase/attacks/revives and weather, do not bypass opening or combat.
6. Market/Canal streaming: enter EXPLORE DISTRICT postfight, walk and cross both cyan gates repeatedly; record gate count and LOD changes. Streaming counters cover procedural refresh, not disk loading.
These are setup instructions, not completed hardware tests. Sustained30FPS, thermals, power, GPU timing, input latency, native/GPU memory and Pixel process/surface restoration remain unmeasured for this APK.

### Actual HOST-ONLY optimized microbenchmarks
Authoritative evidence: `docs/evidence/profile-phase14-20261107-025035/host-bench.log` and `host-environment.txt`. AMD Ryzen9 5900X (12cores/24logical), Microsoft Windows11 Home64-bit version10.0.26200/build26200. MSVC x64 C++20 /O2 /DNDEBUG /W4 /WX, steady_clock wall timing, profiler OFF. Each workload warms up1000 updates then repeats5 times; timed region includes fixture setup, updates and final digest, not compilation, correctness assertions, paired replay or rendering. Final digests agree across repeats. Optimized host microbenchmarks are compiler/workload-specific, not Android game throughput or FPS.

| Host workload | Updates/repeat | Min ms | Median ms | Max ms |
|---|---:|---:|---:|---:|
| Weather state only | 200000 | 0.552400 | 0.561400 | 0.573900 |
| World four-walker traversal + forced gate every700 updates | 100000 | 6.334900 | 6.346500 | 6.404700 |
| Cooperative Arena seeded inputs + reset every1200 updates | 60000 | 32.194200 | 32.210900 | 32.257900 |

One host harness working-set sample after all workloads:3727360bytes, including harness/runtime, NOT Android/JVM/GPU memory. Host measurements cannot establish a Pixel advantage, full game frame budget, optimization target or sustained performance. No measured bottleneck was used to change gameplay.
## Upscaler milestone 1 (2026-11-14)
Engine plumbing only, no ML: the scene renders to an offscreen target at an internal resolution and a GPU base upscale presents it (modes Off/GPU/GPU+ML behind a debug button, Off default). cpu_render_submission now includes the upscale pass in the GPU modes, and the scene is rendered at reduced resolution there, so comparisons with earlier figures need the upscale mode recorded alongside the numbers. Device observation to date (Ramen-TPU repository, Pixel 10 Pro XL, static paused scene only): GPU mode rendered at 1122x540 and upscaled to the 2243x1080 surface with no border or offset, survived background and return, and logged no GL errors. Live gameplay, frame time, power, and sustained thermal behavior are UNMEASURED. No frame-rate, GPU-time, or quality claim is made. The 60 FPS target above is a target only.

## Renderer efficiency pass (2026-11-14, Pixel 10 Pro XL)
Measured on device with an -O2 side-by-side test package in the paused graphics probe, graphics mode 2, 1869x900 internal target, UPSCALE OFF. Raw logs and screenshots are in docs/evidence/gfx/efficiency-20261114/ (local, not committed).

Finding: the `cpu_mean_ms` / "render-submission wall time" of about 15.5 ms is the same in every probe scene (3 to 36 draws). Temporary span timing showed 11 to 14 ms of it is the final blit waiting for a free window buffer (display back-pressure), not rendering work. It must not be read as renderer cost; the 14.6 ms figures in docs/gfx.md include that wait.

Two changes, both output-neutral (screenshots of static scenes 0, 2, 4 and 10 are byte-identical before and after; no GL errors in modes 0, 1 and 2):

1. One vertex upload per frame. The shadow pass and the color pass each uploaded the same staged vertices; the second upload hit a buffer that queued draws already referenced. They now share one upload (`VertexStream::flushStaged`). Upload bytes per frame halved (scene 1: 467.9 to 234.0 KiB; scene 8: 251.5 to 132.3 KiB). CPU time of the color replay step: scene 0 0.95 to 0.24 ms, scene 4 1.35 to 0.34 ms, scene 1 1.8 to 0.8 ms, scene 8 2.2 to 1.2 ms.
2. Shadow pass before the scene target is touched. The scene target was bound and cleared, then the shadow map was rendered, then the target was rebound, splitting its render pass. The bind and clear are now deferred until the first color draw (`prepareSceneTarget`). Cost of drawing the whole scene including GPU completion (one diagnostic glFinish after the color replay, 4 windows of 120 frames each): scene 0 2.13 to 1.72 ms, scene 4 2.82 to 2.41 ms, scene 1 4.18 to 3.99 ms, scene 8 4.90 to 4.65 ms. Run-to-run spread was about 0.05 ms.

Limits: paused probe scenes only, simulation frozen; no live gameplay, district, rain, power or thermal measurement. GPU timer queries are unsupported on this driver, so GPU cost is inferred from glFinish-bracketed spans, which add their own overhead. The temporary span and glFinish instrumentation was removed after measuring. Not changed because they would alter the image: shadow filtering (4 manual taps) and shadow map size. Remaining measured CPU cost is mostly per-frame model building (`build_mean_ms` 0.6 to 0.8 ms in scenes 1 and 8).

## Frame-span baseline (2026-11-15, Pixel 10 Pro XL)
Side-by-side test package, -O2, graphics mode 2, 1869x900, UPSCALE OFF, thermal status 0 at start and end of every run. Captured with `tools/perf/capture.sh`; raw logs in docs/evidence/perf/20261115/. Milliseconds; p95 and p99 are the worst 120-frame window's.

| Run | Length | Players | sim mean / p95 | scene CPU mean / p95 / p99 / max | present wait mean | model build mean | upload bytes/frame | draws |
|---|---|---|---|---|---|---|---|---|
| Probe 8: Golden Chicken fight, inputs driven | 60 s | 4 | 0.03 / 0.06 | 2.45 / 4.29 / 5.54 / 10.08 | 13.14 | 0.893 | 145,615 | 36 |
| Probe 1: district fixture, frozen | 60 s | 0 | 0.00 / 0.00 | 2.07 / 3.14 / 4.67 / 4.84 | 13.52 | 0.725 | 242,656 | 19 |
| Live saved game: market opening, no controller | 120 s | 0 | 0.01 / 0.01 | 0.38 / 0.59 / 1.85 / 2.60 | 15.23 | 0.000 | 1,822 | 3.5 |

Live run, Java side (600-frame windows): frame callback worst p95 18.2 ms, p99 19.6 ms, max 40.0 ms; java_pre worst max 1.3 ms; java_post worst p95 0.78 ms, max 6.7 ms; 18,516 bytes allocated per frame; 10 collections in 120 s. Native allocations per frame: 0 in all three runs.

Ranking from these runs:
1. Java allocation in the frame loop (18.5 KB per frame, a collection every 12 s, 40 ms worst frame). This is the only measured source of missed frames. Plan Task 4.
2. Per-frame model building: 0.7 to 0.9 ms, about a third of scene CPU in the two heavy runs, and the source of the 146 to 243 KB uploaded per frame. Plan Task 2.
3. Simulation is not a cost in anything measured (0.03 ms mean with 4 players), so Task 5's condition is not met so far.

Limits: the plan asked for six five-minute live scenarios. Only these three runs exist. No controller was attached, so the live run has no players and sits at the market opening text; rain, the ramen counter, 12 players and a regional fight are UNMEASURED. Probe 1 is frozen. The present wait is display back-pressure, not work.

Capture fixes made on the way: `tools/build-native-direct.ps1` did not compile `upscale/gl_upscaler.cpp`, so the test package installed at 06:15 failed to load its library and logged nothing; the live capture now switches profiling on with the `perfProfile` launch extra because the UI dump that located the PROFILE button does not work while the game renders.


## Frame-span baseline on RT_2 (2026-11-15, Pixel 10 Pro XL)
Branch rebased onto the live game at `76e0723` and installed over RT_2 (`com.ramentime.game`, v0.1.26, save kept). -O2, graphics mode 2, 1869x900, UPSCALE OFF, thermal status 0 at start and end of every run. Raw logs: docs/evidence/perf/20261115/rt2-*.log. Milliseconds; p95 and p99 are the worst 120-frame window's.

| Run | Length | Players | sim mean / p95 | scene CPU mean / p95 / p99 / max | present wait mean | model build mean | pack mean | upload bytes/frame | draws |
|---|---|---|---|---|---|---|---|---|---|
| Probe 8: Golden Chicken fight, inputs driven | 60 s | 4 | 0.03 / 0.06 | 2.31 / 4.42 / 6.63 / 9.52 | 13.28 | 0.714 | 0.073 | 248,820 | 36 |
| Probe 1: district fixture, frozen | 60 s | 0 | 0.00 / 0.00 | 2.43 / 3.67 / 4.66 / 5.10 | 13.02 | 0.809 | 0.157 | 470,144 | 28 |
| Live saved game: Canal Ramen District (Green / Harding link), clear weather, no controller, standing still | 120 s | 0 | 0.06 / 0.14 | 3.32 / 6.19 / 7.10 / 11.94 | 1.32 | 0.687 | 0.568 | 977,808 | 21.6 |

Live run, Java side (600-frame windows): frame callback worst p95 17.6 ms, p99 20.4 ms, max 23.8 ms; java_post worst p95 1.94 ms, max 3.5 ms; 9,848 bytes allocated per frame; 5 collections in 120 s. Native allocations per frame: 0 in all three runs.

What changed against the earlier baseline, and the ranking now:
1. The live district uploads 978 KB of vertices every frame and spends 1.26 ms building and packing them, of 3.32 ms scene CPU. This is the largest measured cost and the first live-district figure; the earlier live run sat at the market opening and uploaded 1.8 KB. Plan Task 2.
2. Upload bytes in both probe scenes rose by 70 to 94 percent against the old base (146 KB to 249 KB, 243 KB to 470 KB) with build time unchanged. The live game's commits between `439473f` and `76e0723` added geometry; not yet attributed to a commit.
3. Java allocation is 9.8 KB per frame with a collection every 24 s, about half the earlier figure; worst frame 23.8 ms against 40 ms. Plan Task 4.
4. Simulation remains negligible (0.06 ms mean).

Limits: one live scenario only, no controller, player standing still, clear weather. Rain, the ramen counter, 12 players and a regional fight are UNMEASURED. The live run's 1.32 ms present wait against 13 ms in the probes is unexplained and is not presented as a gain.

## Resident NPC meshes (Task 2, first step, 2026-11-15, RT_2)
NPCs and pedestrians at graphics mode 2 now keep their mesh in a GPU slot (one per NPC mesh cache entry) and draw with position and bob as uniforms, instead of being posed on the CPU and uploaded every frame. Same scenario as the RT_2 live run above (Canal district, clear, no controller, standing still, 120 s, thermal 0 to 0). Raw log: docs/evidence/perf/20261115/rt2-live-canal-district-resident-npcs.log.

| | scene CPU mean / p95 / p99 / max | model build + pack mean | upload bytes/frame |
|---|---|---|---|
| Before | 3.32 / 6.19 / 7.10 / 11.94 | 1.26 | 977,808 |
| After | 0.70 / 1.57 / 3.16 / 3.99 | 0.00 | 3,278 |

Before the change, per-call-site logging attributed the 974 KB to roster NPCs (631 KB), walk-up speakers (227 KB) and the pedestrian crowd (117 KB). Frozen probe scenes 1, 3, 5 and 10 are byte-identical before and after. The NPC geometry is pinned by `tests/npc_resident_tests.cpp`: a C++ mirror of the shader transform lands every look where the CPU pose put it. Frame callback and Java allocation are unchanged (9.9 KB per frame, 6 collections), so Task 4 is still open.


## GPU completion timeline (2026-11-15, RT_2, Pixel 10 Pro XL)

This Pixel gives no GPU timer and no GPU counters to this game:
- `GL_EXT_disjoint_timer_query` is absent, so `timer_supported=0`.
- Android GPU Inspector validation fails 0/62, because the PowerVR counters are blocked.
- The driver registers no Perfetto `gpu.renderstages` source for a GLES app.

The driver does expose EGL native fences and `EGL_ANDROID_get_frame_timestamps`. The GPU completion timeline uses those two, and it runs only while profiling:

- **Per pass:** one `EGL_SYNC_NATIVE_FENCE_ANDROID` fence after the shadow pass, the scene pass and the present (blit or upscale).
  - The fence is flushed and dup'd to a sync_file.
  - The kernel's signal timestamp is read later through `SYNC_IOC_FILE_INFO`, without blocking. Polling latency therefore adds no error.
  - A pass's time is its fence signal minus the later of its kick and the previous fence's signal (`gameplay/gpu_timeline.h`, `gpu_timeline` suite).
- **Per frame:** EGL render-complete and display-present times, giving full present-interval coverage from inside the game.
- **Output:** one `RamenGpu` JSON line per 120 frames. Summarise with `python tools/perf/gpu_timeline_summary.py LOG`.
- **Self-check:** the `--ei gfxGpuLoad k` probe extra renders the scene pass k times (cleared and flushed each time). The fence-measured scene time must then grow linearly while the other passes stay flat.

Measured at `a57f6a1`: graphics mode 2, UPSCALE off, 20 s per run, thermal status 0. The first window of each run is skipped.

| Probe | GPU busy mean ms | worst p99 | shadow | scene | present | Present p99 ms | Present max ms | Frames >25 ms |
|---|---|---|---|---|---|---|---|---|
| 2 empty hall | 2.45 | 3.07 | 0.58 | 0.94 | 0.93 | 16.82 | 16.89 | 0 |
| 4 hall + 4 players | 2.77 | 3.41 | 0.68 | 1.15 | 0.94 | 16.88 | 16.91 | 0 |
| 5 | 3.50 | 4.43 | 0.85 | 1.70 | 0.95 | 16.86 | 16.91 | 0 |
| 8 live 4-player fight | 3.46 | 4.19 | 0.87 | 1.64 | 0.94 | 16.90 | 17.02 | 0 |
| 10 hall + eggs | 2.89 | 3.53 | 0.57 | 1.39 | 0.93 | 16.83 | 17.11 | 0 |
| 1 saved fight (see note) | 2.93 | 3.82 | 2.22 | 0.12 | 0.59 | 17.02 | 17.04 | 0 |

Load check: the scene pass for load 1/2/4 measured as follows.

| Probe | ×1 | ×2 | ×4 | Added per extra copy |
|---|---|---|---|---|
| 8 | 1.64 | 2.85 | 5.42 ms | 1.21, then 1.28 ms |
| 2 | 0.94 | 1.46 | 2.77 ms | 0.52, then 0.66 ms |

Shadow and present stayed flat (0.56–0.87 and 0.92–0.95 ms), so the fences track real GPU work.

Present intervals from EGL timestamps (1309 per run) agree with SurfaceFlinger `--latency`. Render-complete after the last submit (0.88–0.92 ms) agrees with the present-pass fence time.

Readings:
- The GPU is busy 2.5–3.5 ms of each 16.7 ms frame in these fixtures, so about 13 ms is free.
- A full blit/present pass costs about 0.93 ms at 1869x900 → 2243x1080. That is roughly a quarter of the GPU frame, and is worth a look.

Known limits:
- **Probe 1 overflows the vertex stream, so it drains mid-frame.** Its colour draws then run before the shadow pass and are counted under the shadow fence. Its total busy time is right; its split is not. It also had 34 of 1320 frames unresolved.
- **Presentation is still the scene's own fixture.** These are probe scenes, not scenarios B/E, and 20 s runs are not a sustained or thermal claim.

## Host performance audit (2026-12-09, autonomous refinement run)

Host-side budget picture on main `5fc7522d`. No device measurement;
frame proof stays Boss's on return. Method: deterministic model
counts from the scene builders, boss venue boxes counted from the
spec data the renderer draws, tick costs from a Release host build
(min of 5 runs, shared-CPU VM, so treat microseconds as relative,
not absolute). Confidence: high on counts, medium on tick costs.

### Scene budgets (parts / verts, measured)

| Scene | Parts | Verts | Prefetch chunk frames |
|---|---:|---:|---:|
| Market hall Layer A | 225 | 11,352 | 4 |
| Market hall weather (wet) | 37 | 1,332 | 1 |
| Market counter (12p) | 157 | 5,652 | 2 |
| Canal | 273 | 10,104 | 4 |
| Kelley | 208 | 7,728 | 3 |
| Common | 184 | 8,568 | 3 |
| Portland | 178 | 6,408 | 3 |
| Southbridge | 90 | 3,324 | 2 |
| Norwich hi / lo | 150 / 147 | 5,400 / 5,292 | 2 / 2 |
| Lake (wet or dry) | 65 | 3,144 | 2 |
| Technocopia lobby | 51 | 1,836 | 1 |
| Technocopia F6 hi / lo | 116 / 71 | 4,416 / 2,556 | 2 / 1 |
| Vistas (3 non-empty) | 8-27 | 360-1,296 | 1 |

Chunk frames use the 3,072-vert prefetch budget against a ~75-frame
gate approach: worst margin is Canal at 4 of ~75 frames. Norwich
lo saves only 108 verts against hi (2%); the neighbor role there is
nearly full price, recorded, not changed. These counts are pinned
with ~25% headroom in `tests/perf_budget_tests.cpp`.

Boss arena venue: 42-43 boxes per fight frame for every one of the
19 bosses (floor/trim, 4 structures, 30-box shop interior, 6
differential props, 1-2 hazard boxes, 4 rails), pinned at a 52
ceiling in the same suite. The shop interior addition is uniform;
no boss trends over budget.

### Tick costs (host, archetype-driven inputs, min of 5)

| Path | 1p | 4p | 12p | Allocs/tick |
|---|---:|---:|---:|---:|
| Session exploration | ~6 us | ~10 us | ~5 us (entered regional fight) | 4 -> 0 after fix below |
| Arena fight | ~0.3-0.7 us | ~0.4-1.0 us | ~1.2-1.9 us | 0 |

Simulation is not a frame cost at any player count; arena cost
scales roughly linearly, no O(n^2) term visible at 12 players.
Guidance text derivation is the largest measured host cost:
`explorationGoal()` ~10-16 us with 39 allocations (5.5 KB) per
call, `explorationGuideText()` ~26-44 us with 66-74 allocations
(~15 KB) per call. Java polls `worldText` every 10 frames, so this
is ~6 Hz, not per frame; recorded as the top remaining host-side
churn, not changed in this batch because the guide is re-derived
live by design and pinned byte-for-byte by guidance suites.

### Waste fixed

`Session::separationFigures()` built a fresh `std::vector` every
exploring tick: 4 heap allocations, 240 bytes, per tick at 60 Hz,
for at most 57 figures that fit a fixed array by construction. The
per-tick path now fills a stack array and calls the solver's
pointer/count form; the vector forms remain for tests. Behavior is
identical (same figures, same order, same solver); exploration
ticks now allocate zero. Checksum unchanged at 3521.

## Host performance depth pass 2 (2026-12-09, autonomous refinement run)

Re-measured on main b5561e05 (host Release, shared-CPU VM, relative
only; allocation counts are the deterministic figures). Scene budgets
unchanged from the PR #71 audit: worst district Canal 273 parts /
10,104 verts / 4 prefetch chunk frames, Market hall 225 / 11,352 / 4,
boss arena venue 42-43 boxes for all 19 bosses. Arena tick 0.32 us
(1p), 0.40 us (4p), 0.94 us (12p), zero allocations; roughly linear,
no O(n^2) term visible at 12 players.

Guidance derivation, the largest host churn PR #71 recorded, reduced
with byte-identical output (hash-verified over 48 seal/area states):
explorationGuideText mid-campaign 64 -> 39 allocations per call
(12,367 -> 9,246 bytes), worldText 27 -> 9, explorationGoal 16 -> 12.
Fixes: dedupeRepeatedLine compares line views and reserves once
(was a substring allocation per line), worldText and the guide head
reserve their final size, the 12-player gate status list appends in
place (appendGateLine), and both BFS route searches use a fixed
array queue instead of std::queue deque chunks. Allocation ceilings
pinned by tests/perf_depth2_tests.cpp. No behavior change;
HOST_BENCH_CHECKSUM=3521 unchanged. Device frame proof remains
Boss's on return.
