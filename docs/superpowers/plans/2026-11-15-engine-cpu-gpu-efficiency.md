# Engine CPU Efficiency and GPU Utilisation Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Make the C++ engine spend less CPU per frame, remove frame-time spikes, and put the Pixel's mostly idle GPU to work on image quality, all independent of the ML upscaler.

**Architecture:** Measure live gameplay first, because every existing figure comes from paused probe scenes. Then move per-frame CPU geometry work (rebuilt models, rain) into GPU-resident buffers driven by uniforms, remove steady-state allocations on the Java side, and spend the freed GPU headroom on resolution, anti-aliasing and shadow filtering under a fixed frame and thermal budget.

**Tech Stack:** C++20 (`app/src/main/cpp/native.cpp`, header-only `gameplay/`), OpenGL ES 3.2 on PowerVR D-Series DXT-48-1536, Java (`GameActivity.java`), NDK r29 direct build (`tools/build-native-direct.ps1`), MSVC host tests under `tests/`.

**Spec:** None. This plan is its own statement of intent; the facts it argues from are in `docs/performance.md` ("Renderer efficiency pass", 2026-11-14) and `docs/session-perf-log.txt`.

## What is known today

- Drawing a whole scene, including GPU completion, costs 1.7 to 4.7 ms in the four measured probe scenes. The frame budget is 16.7 ms. The GPU is idle for most of every frame.
- The 15 ms "render submission" figure is 11 to 14 ms of waiting for a free window buffer. It is not work.
- The largest measured CPU cost left in rendering is per-frame model building: 0.6 to 0.8 ms in probe scenes 1 and 8.
- Live play in `docs/session-perf-log.txt` (2026-11-07, older build) holds 60 Hz at the median but spikes: frame callback 19.5 ms at the 95th percentile, 22.8 ms at the 99th, 30 ms worst.
- The game renders at 1869x900, not the panel's 2243x1080, because `graphicsHeightCap` is 900.
- Nothing is known about live gameplay on the current build: simulation cost, cost with 4 or 12 players, rain, districts, Java allocation rate, garbage collection.

## Global Constraints

- Branch `engine-efficiency` from `game/main` (the live game), not from `tpu-upscaler-on-current`. Commit `888aacb` (one vertex upload per frame, shadow pass first) is not in `game/main`; cherry-pick it as the first commit.
- No ML, LiteRT or upscaler change. UPSCALE stays OFF in every measurement.
- No gameplay, balance, save-format or JNI packet-size change (132 floats in, 139 out).
- `HOST_BENCH_CHECKSUM` stays 2629 (the live game's value after the 2026-11-15 rebase; was 2626). `tests/profile_bench.cpp` is not edited.
- Android build keeps `-Wall -Wextra -Werror`, arm64-v8a, minSdk 29. Host tests stay MSVC-buildable.
- Device tests run in RT_2, `com.ramentime.game` (owner's direction, 2026-11-15), built with `-PramenDirectNative=true -PramenApplicationId=com.ramentime.game -PramenVersionCode=26 -PramenVersionName=0.1.26` and installed with `adb install -r`. RT_2 is never uninstalled and its data never cleared; the original `com.ramentime.controllers` is never touched.
- Tasks 2 to 5 are output-neutral: static-scene screenshots must be byte-identical before and after, except Task 3 (rain), which is compared by eye. Tasks 7 to 9 change the image on purpose and each needs the owner's approval of before-and-after screenshots before it is merged.
- Every claimed gain is a device measurement recorded in `docs/performance.md` with the scenario, graphics mode, player count and run length. No figure from a paused scene is presented as live performance.
- Budget for the GPU tasks: worst-scenario frame work (simulation plus scene drawing including GPU completion) at or under 10 ms at the 95th percentile, Android thermal status 0 after a 15 minute run.

## Review Focus

- **GL context loss with GPU-resident buffers.** Backgrounding and returning must redraw every cached mesh; a stale buffer name from the old context must never be drawn. Test in Task 2.
- **Twelve players.** Slots 4 to 11 take different draw paths from slots 0 to 3; a change verified with one player can leave them rebuilding every frame or drawing the wrong mesh. Test in Task 2.
- **Area change mid-frame.** A cache keyed on area and wetness must rebuild on the frame the area changes, not one frame late. Test in Task 2.
- **Thermal throttling during a GPU-heavy setting.** When Android reports a raised thermal status, the new resolution and anti-aliasing must step down through the existing fallback, not hold. Test in Task 7.
- **Devices without the multisampled-render-to-texture extension.** Anti-aliasing must fall back to no anti-aliasing, not a black screen. Test in Task 8.

---

### Task 1: Live-gameplay measurement baseline

Everything after this task is ordered by its result. If the ranking it produces contradicts the order below, reorder Tasks 2 to 6 and note why in `docs/performance.md`.

**Files:**
- Modify: `gameplay/profiler.h` (frame-span fields), `app/src/main/cpp/native.cpp` (`GameActivity_frame`, the `RamenFrame` JSON), `app/src/main/java/com/ramentime/game/controllers/GameActivity.java` (emit `RamenFrame` whenever PROFILE is on, not only in the probe; allocation and collection counters)
- Create: `tools/perf/capture.sh`, `tools/perf/summarise.py`
- Test: `tests/profile_tests.cpp` (existing profiler host test; extend)
- Modify: `docs/performance.md`

**Interfaces:**
- Produces: `RamenFrame` JSON gains `sim_ms`, `scene_cpu_ms`, `present_wait_ms`, `java_pre_ms`, `java_post_ms` (each with mean, p95, p99, max over the 120-frame window), `java_alloc_bytes_per_frame`, `gc_count`, `players`, `scenario`. `tools/perf/capture.sh <scenario-label> <seconds>` writes `docs/evidence/perf/<date>/<label>.log`; `summarise.py <log>` prints one table row.
- `present_wait_ms` is the span around the final blit or `upscaler.present()` to the end of the frame call. `scene_cpu_ms` is draw submission before it. These two must not overlap.

- [ ] **Step 1:** Extend the profiler host test: a window fed spans 1, 2, 3 ... 120 ms reports mean 60.5, p95 114, p99 119, max 120 for a new span; an unsampled span serialises as `null`, not 0.
- [ ] **Step 2:** Run `tests\run-profile.cmd`; expect failure on the unknown span.
- [ ] **Step 3:** Add the spans and percentiles to the profiler; time the five spans in the frame path; add the Java counters (`Debug.getGlobalAllocSize` deltas are unavailable on release runtimes, so use `Debug.getRuntimeStat("art.gc.gc-count")` and `"art.gc.bytes-allocated"`).
- [ ] **Step 4:** Run the host test; expect pass. Build the test package; confirm `RamenFrame` lines appear in live play with PROFILE on.
- [ ] **Step 5:** Capture five minutes each on the Pixel, device cool, graphics mode 2, UPSCALE OFF: market hall idle; district exploration in rain; ramen counter; Golden Chicken fight with 4 players (probe scene 8 drives inputs live); 12 players in a fight; a regional fight. Record thermal status at start and end.
- [ ] **Step 6:** Write the table into `docs/performance.md` and rank the costs. Commit.

**Done when:** each scenario has sim, scene, present-wait and Java figures at mean, p95, p99 and max, plus allocation rate and collection count, and the three largest costs are named.

---

### Task 2: Stop rebuilding animated models every frame

Per-frame `drawModel(ramen::build...Model(...))` calls build a full vertex list on the CPU and upload it each frame: NPCs (`buildNpcModel`, `native.cpp:524, 783-804`), the pedestrian crowd (`:816`), walk-ups, the customer, the chicken boss (`:1218, :466, :1309`), and any player the cache does not cover.

**Files:**
- Modify: `gameplay/render_cache.h` (cache key and slot table), `app/src/main/cpp/native.cpp` (draw paths above, `GpuScene` cache array and `issue()` uniforms), `gameplay/models.h` (split each builder into a rest-pose mesh and a small animation state)
- Test: `tests/render_cache_tests.cpp`

**Interfaces:**
- Produces: `struct MeshKey { std::uint32_t kind, look, variant; }` and `struct Pose { float x, y, z, yaw, bob, squash; }`. `RenderCache::acquire(MeshKey) -> CachedMesh&` builds once per key and per GL context generation. `drawCachedMesh(const MeshKey&, const Pose&)` issues one draw with the pose as uniforms.
- A model whose animation cannot be expressed by `Pose` (a limb swing that moves vertices relative to each other) is split into rigid parts, each its own `MeshKey` with its own `Pose`. It is not rebuilt.

- [ ] **Step 1:** Write failing host tests: 600 frames of one NPC with advancing ticks produce exactly one build; two NPCs with the same look share one mesh; a different look builds a second; bumping the context generation rebuilds each mesh exactly once; twelve players produce twelve valid, distinct cache entries and none lands on the egg-scatter slot; an area change rebuilds on the same frame.
- [ ] **Step 2:** Run `tests\run-render-cache.cmd`; expect failures.
- [ ] **Step 3:** Implement the keyed cache and pose uniforms; convert NPCs first, then crowd, walk-ups, customer, boss, remaining players.
- [ ] **Step 4:** Host tests pass. Byte-identical screenshots for probe scenes 0, 2, 4 and 10; side-by-side screenshots of an animated NPC and the boss at three fixed ticks for the owner (animation moves from CPU floats to shader floats, so these are compared by eye).
- [ ] **Step 5:** Re-run the Task 1 district, counter and 4-player captures. Commit with the before and after rows.

**Done when:** `build_mean_ms` is under 0.1 ms and `upload_bytes_mean` falls by at least half in the district and fight scenarios.

---

### Task 3: Rain on the GPU

`drawRain()` (`native.cpp:828`) calls `ramen::rainBatch`, which computes every drop's line on the CPU and uploads it each frame.

**Files:**
- Modify: `gameplay/weather.h` (expose the analytic drop function's constants), `app/src/main/cpp/native.cpp` (`drawRain`, one new shader program and one static buffer)
- Test: `tests/weather_tests.cpp`

**Interfaces:**
- Produces: `rainSeeds(int count) -> std::vector<RainSeed>` (static per-drop seed, built once), and a vertex shader that reproduces `rainBatch`'s position from seed, time and wind uniforms.
- Consumes: the existing fixed-pool analytic rain model (`weather.h:33`): no per-particle state exists, which is what makes this possible.

- [ ] **Step 1:** Failing host test: a C++ mirror of the shader's formula, `rainDropAt(seed, time, wind)`, matches `rainBatch`'s endpoints to within 1e-4 for 1,000 seeds at five times.
- [ ] **Step 2:** Run; expect failure.
- [ ] **Step 3:** Implement the seeds, the mirror function and the shader; `drawRain` becomes one uniform update and one draw.
- [ ] **Step 4:** Test passes. Owner compares rain screenshots and a ten-second screen recording before and after.
- [ ] **Step 5:** Re-run the rain capture. Commit.

**Done when:** rain adds no per-frame upload and under 0.05 ms of CPU.

---

### Task 4: No steady-state allocation or garbage collection in the frame loop

The 2026-11-07 log shows spikes to 30 ms at a steady 60 Hz median, the signature of collection pauses or main-thread work. Task 1 says which.

**Files:**
- Modify: `app/src/main/java/com/ramentime/game/controllers/GameActivity.java` (`onDrawFrame` and the HUD update it posts), `app/src/main/cpp/native.cpp` (`profileText`, `upscaleText`, any per-frame `std::string` or `std::vector` on the frame path)
- Test: `tests/java/.../FrameLoopAllocationTest.java` (JUnit, existing `tests/java` source set)

**Interfaces:**
- Produces: HUD strings rebuilt only when `hudDirty` is set by a state change; reusable `StringBuilder` and layout-parameter objects; native frame path free of heap allocation (the existing `allocations_mean` counter reads 0 in every scenario).

- [ ] **Step 1:** Failing JUnit test: 600 calls of the extracted pure HUD-formatting function with unchanged state return the same `String` instance.
- [ ] **Step 2:** Run `gradlew :app:testDebugUnitTest`; expect failure.
- [ ] **Step 3:** Remove the allocations Task 1 attributed to the frame loop, largest first.
- [ ] **Step 4:** Test passes. On device, five minutes of the 4-player fight: `java_alloc_bytes_per_frame` under 1 KiB, `gc_count` increase of 0 or 1.
- [ ] **Step 5:** Commit with the before and after spike figures.

**Done when:** frame callback p99 is under 18.5 ms and the worst frame under 22 ms in the 4-player fight. If spikes remain with no collection, record what Task 1's spans blame and stop; do not guess.

---

### Task 5: Simulation cost at 12 players (conditional)

Do this only if Task 1 shows `sim_ms` p95 above 3 ms in any scenario. Otherwise record "not needed" with the figures and skip.

**Files:**
- Modify: `gameplay/session.h`, `gameplay/world.h` (the loops Task 1 and `tests/profile_bench.cpp` identify)
- Test: the existing host suites plus `tests/profile_bench.cpp` (run, not edited)

- [ ] **Step 1:** Profile the host bench with the 12-player workload under the MSVC profiler; list the top five functions by self time.
- [ ] **Step 2:** For each, write a host test pinning current behaviour on the inputs the optimisation touches, if none exists.
- [ ] **Step 3:** Optimise one function at a time (remove per-tick allocation, hoist invariant work, replace quadratic scans with the existing spatial ordering). Run all host suites and confirm the checksum is 2629 after each.
- [ ] **Step 4:** Re-run the 12-player capture. Commit.

**Done when:** `sim_ms` p95 is under 3 ms with 12 players, checksum unchanged.

---

### Task 6: Compiler settings

**Files:**
- Modify: `tools/build-native-direct.ps1`, `app/build.gradle.kts` (`cppFlags`), `CMakeLists.txt`

- [ ] **Step 1:** Build three variants of the test package: current `-O2`; `-O3`; `-O3 -fvisibility=hidden -ffunction-sections -fdata-sections` with `-Wl,--gc-sections`. No fast-math flag of any kind: it would change simulation results.
- [ ] **Step 2:** For each, run the district-rain and 12-player captures for three minutes and record `sim_ms`, `scene_cpu_ms` and library size.
- [ ] **Step 3:** Adopt a variant only if it improves `sim_ms` or `scene_cpu_ms` by 5% or more at the mean in both scenarios and all host suites pass. Otherwise keep `-O2` and record the figures. Commit either way.

---

### Task 7: Render at the panel's resolution (image change, owner approval)

**Files:**
- Modify: `gameplay/display_scaling.h` (`renderTargetSize`), `app/src/main/cpp/native.cpp` (`graphicsHeightCap`, currently 900), the thermal fallback that lowers render quality
- Test: `tests/display_scaling_tests.cpp`

**Interfaces:**
- Produces: `renderTargetSize(windowW, windowH, quality, budgetCap)` returns the window size when thermal status is nominal and quality is full; the existing lower tiers are unchanged.

- [ ] **Step 1:** Failing host tests: 2243x1080 at full quality and nominal thermal returns 2243x1080; a raised thermal status returns the current 1869x900; lower quality settings return what they return today.
- [ ] **Step 2:** Run; expect failure. Implement. Run; expect pass.
- [ ] **Step 3:** Capture the district-rain and 12-player scenarios for 15 minutes each. Check the budget in Global Constraints.
- [ ] **Step 4:** Give the owner 1869x900 and 2243x1080 screenshots of three scenes. Merge only on approval. Commit with figures.

**Done when:** native resolution holds the budget, or the figures show it does not and the cap stays.

---

### Task 8: Multisample anti-aliasing (image change, owner approval)

On a tile-based GPU, 4x multisampling resolved inside the tile costs little.

**Files:**
- Modify: `app/src/main/cpp/native.cpp` (`ensureFbo`, `prepareSceneTarget`)
- Test: `tests/upscale_gl_tests.cpp` pattern: a new `tests/scene_target_tests.cpp` against the fake GL headers

**Interfaces:**
- Produces: the scene framebuffer uses `GL_EXT_multisampled_render_to_texture` (`glFramebufferTexture2DMultisampleEXT`, 4 samples) when the extension is present, and the current single-sample target when it is not. A graphics setting `antiAliasing` (off, 4x), default off until approved.

- [ ] **Step 1:** Failing host tests: with the extension reported, the target is created multisampled at 4 samples; without it, the single-sample path is used and no error is logged; an incomplete multisampled framebuffer falls back to single-sample.
- [ ] **Step 2:** Run; expect failure. Implement. Run; expect pass.
- [ ] **Step 3:** Measure both settings in the two heavy scenarios for 15 minutes. Check the budget.
- [ ] **Step 4:** Owner compares off and 4x screenshots. Make 4x the default only on approval. Commit with figures.

---

### Task 9: Hardware shadow filtering (image change, owner approval)

The shadow lookup takes four manual depth taps per pixel. A comparison sampler gives filtered results in one tap.

**Files:**
- Modify: `app/src/main/cpp/native.cpp` (shadow texture setup near `:1049-1079`), `gameplay/shadow_map.h` (the generated shader code that samples the shadow map and `kShadowMapSize`)

- [ ] **Step 1:** Set `GL_TEXTURE_COMPARE_MODE` to `GL_COMPARE_REF_TO_TEXTURE` with `GL_LINEAR` on the shadow texture; change the samplers to `sampler2DShadow`; replace the four manual comparisons with four `texture()` calls on the comparison sampler at the same offsets (each now bilinear, so 16 effective samples), then try one tap.
- [ ] **Step 2:** Measure scene cost with the existing glFinish-bracketed method for: current, four filtered taps, one filtered tap.
- [ ] **Step 3:** Owner compares shadow-edge screenshots of the three. Adopt the approved one. If the freed time allows, repeat the comparison with `kShadowMapSize` doubled. Commit with figures.

---

## Order and stopping points

1. Task 1 (nothing else starts before it).
2. Tasks 2, 3, 4 in the order Task 1's ranking gives; the order written here is the expectation, not a commitment.
3. Task 5 only if its condition is met. Task 6 any time after Task 1.
4. Tasks 7, 8, 9 after the CPU tasks, each gated on the owner's approval of the picture.

Not in this plan, and why: moving simulation to its own thread (the buffer wait already leaves the CPU idle, so it buys nothing unless Task 1 shows simulation near the budget); a depth pre-pass (this GPU removes hidden surfaces itself); Vulkan (a rewrite with no measured need).
