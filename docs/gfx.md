# Graphics pass: sustained-cost rendering

Owner goal: better graphics using supported hardware, with room for long sessions and future content. Work is confined to rendering, pacing and diagnostics. Established characters, story, combat tuning, collision and save formats are preserved.

## Contract and assumptions

| Item | Status / validation |
| --- | --- |
| The connected Pixel supports ES 3.0 core instancing and vertex shaders | Verified by successful shader/link/draw execution; device reports Imagination PowerVR D-Series DXT-48-1536, OpenGL ES 3.2 |
| Simple-looking graphics imply ample sustained headroom | Not assumed. The baseline measured expensive render submission despite thermal status 0 |
| Rendering can scale without changing combat time | Fixed 60 Hz simulation remains; only render scheduling and internal resolution change |
| Long-session thermal stability | Not established by short render-only probes; live encounters, surroundings, charging and ambient temperature can differ |
| Character and story preservation | Compared against `.tools/gfx0.zip`: all original gameplay headers are byte-identical except the render-only scaling helper; new visuals are decorative |

## Changes

- `app/src/main/cpp/gfx.h`: GPU world-space projection and vertex lighting; warm key light, cooler fill and three broad interior light pools. Lighting is calculated per vertex, avoiding a per-pixel loop over lights.
- Static dry-market geometry and new decorative joinery are uploaded once per GL context and drawn as a cached GPU buffer. Dynamic model parts share one bounded vertex upload/draw batch per model instead of one per part.
- Hardware-instanced rounded decorative eggs: one shared mesh and one instance draw for 240 eggs. Settled positions stay on the GPU. During arrival, the position upload is 2,880 bytes rather than the former 138,240-byte expanded geometry upload.
- Antialiased procedural tile seams, soft contact-shadow discs, stall framing, wood slats, brass-colored trim and lantern caps/suspensions. No new texture download, NPC definition or collision obstacle.
- `native.cpp`: retain the existing box/telegraph path and flush boundaries, restore program/VAO state when crossing pipelines, and invalidate offscreen depth after its final use. The final blit does not perform unnecessary depth testing/writes.
- Warm new shader paths once during initialization. A first-use hitch appeared in the initial device probe; warm-up moves preparation before gameplay. The sole explicit `glFinish` is in this initialization path, never the normal frame loop.
- `RenderBudget.java` and `GameActivity.java`: Choreographer requests cap rendering at 60; Android receives a matching surface-rate hint. Normal render height is capped at 900, mild thermal pressure lowers it to 720, and severe/predicted severe pressure lowers it to 540/30. A cool minute is required before each recovery step. A manual Performance preset remains capped at 720; small windows are never upscaled. Native HUD text retains window resolution.
- Thermal headroom is sampled no more than once per ten seconds, with thermal-status callbacks for immediate changes. NaN is treated as unavailable and status remains usable. These thermal policies do not modify device clocks, force performance mode or bypass Android throttling.
- `FramePacing.java` and `GameActivity.java` (pacing/GPU batch): the GL thread runs at display priority and reports each frame's measured submission span to an ADPF PerformanceHintManager session whose target is the frame period (16,666,666 ns at 60 fps, 33,333,333 ns at 30 fps under thermal pressure). The hint asks the system for CPU resources to meet the frame deadline; it does not force a performance mode or bypass throttling, and any hint failure disables pacing while the game continues exactly as before.

The techniques follow the vendor's [instancing guidance](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/reducing-overhead-with-draw-indirect-and-multidraw-indirect-ext.html), [depth-buffer bandwidth guidance](https://docs.imgtec.com/performance-guides/graphics-recommendations/html/topics/using-glclear-and-glcolormask-on-powervr.html), and Android's [thermal API guidance](https://developer.android.com/games/optimize/adpf/thermal). They use core ES 3 functionality; there is no Vulkan rewrite, ray tracing, neural accelerator dependency, or full-screen shadow/ambient-occlusion pipeline.

## Device comparison

Two bounded probes rendered the same saved paused counter scene with simulation frozen, the same 60 request cap and 900 height cap. No New Game or diagnostic campaign saves. `tools/gfx-probe.py` stops its process in `finally` so the probe cannot keep rendering indefinitely.

| Probe | Duration | Native render samples at last report | Mean render-submission wall time | Thermal status |
| --- | --- | --- | --- | --- |
| Original renderer, capped baseline | 121.2 s | 2,279 | 51.512 ms | 0 throughout |
| GPU lighting/cache renderer | 122.8 s | 7,199 | 14.949 ms | 0 throughout |

This is about 71% less **render-submission wall time in this one frozen paused-counter scene** (two ~2-minute probes, simulation frozen, not live gameplay). The metric includes driver waits; it is not GPU execution time, CPU utilization, presented-frame timing, or a promise of a 71% improvement in every scene. GPU completion timing is still unavailable. The original profiler's unavailable fields remain unavailable rather than filled with zeros.

Before: `docs/evidence/gfx/base/scene.png`. After: `docs/evidence/gfx/lit/scene.png`. Raw profiles and logs are retained in those directories. Initial thermal JSON contains both cached and current HAL entries; temperature comparisons must select the current HAL values rather than stale cached values. The probe script now records the raw service output and parses the current HAL section explicitly.

## Verification and limits

- Android Java and strict ARM64 native compilation, packaging, existing certificate/package checks, exact music asset verification and JNI binding checks passed for the graphics candidate.
- Six focused native suites passed: visuals, display scaling, meshes, models, environment and market space. The new visual checks bound decorative geometry and keep it behind the walking floor, verify vertex layout and preserve preset/aspect behavior.
- JVM assignment, frame-timing, trigger-report, HUD text (30), pause navigation (144) and render-budget (12) checks passed. Thermal reductions and delayed recovery were tested with synthetic inputs; the phone did not naturally enter those hotter states in the short tests.
- A separate five-minute render-only fixture exercises four player models, a phase-two chicken model and 240 instanced eggs. This is a rendering fixture, not a live four-player fight. Its final results and installation identity are recorded below after completion.
- Charging was reported active. Ambient conditions were not controlled. No power draw, battery-runtime improvement, hours-long stability, maximum player/NPC capacity, or full live-fight performance is claimed.
- Private save extraction remains unavailable for the non-debuggable installed app. Diagnostic mode freezes simulation and skips campaign persistence; normal delivery uses the existing signed package and Continue.

## Completed stress fixture and delivery

The render-only fixture completed **301.7 seconds**. The last profiler report contained 17,759 rendering samples with a 14.653 ms mean submission wall time. All sampled `gl_error` values were zero; Android thermal status remained 0. Current-HAL battery readings were 28.3 to 28.5 C, and the vendor virtual skin estimate was 29.92 to 30.34 C (maximum 30.37 C). These are named sensor readings, not independently measured surface temperatures.

PSS samples ranged from 186,080 to 203,647 KiB and ended at 188,029 KiB; they did not show monotonic growth during this five-minute run. This does not establish leak freedom. The model/instance pipeline logged 13 draws and 216,960 dynamic-upload bytes for the fixture; legacy box draws and the final blit are additional. Per-model vertices now carry normals/colors and are larger than the old projected vertices; static caching, fewer draw calls and GPU transformation are the important savings, not a claim that every dynamic upload became smaller.

The initial fixture recorded an 848.8 ms maximum first-use submission hitch. This prompted explicit initialization warm-up. A subsequent 21.6-second fixture on the corrected build passed, with 1,079 samples, 13.211 ms mean and 77.632 ms maximum submission time. Driver shader caches were already warm, so that follow-up does not isolate the benefit of initialization warm-up or prove cold-start hitch elimination. First-use/startup behavior remains an acceptance item.

Final delivery is **0.1.6, code 6**, installed over `com.ramentime.controllers` with its original signer:

- APK: `artifacts/rt-261109-012432942.apk`.
- SHA-256: `5471AA505D074DEF8C903ABA15768433493AAD0B7DD6A9D619FEFEC6763E8FC9`.
- All **183 JNI bindings** verified, music packaging checked, installed APK pulled and hash checked.
- Normal mode was relaunched through the lobby and Continue. The original paused counter scene was restored; no New Game or data clearing. The original first-install timestamp remains unchanged.
- The normal-mode captured log contains no fatal exception, rejected record or shader error, and no diagnostic-probe messages. Final screenshot: `docs/evidence/gfx/final.png`.
- The diagnostic process was stopped and the game was left paused in normal mode; a paused game does not keep the render probe or continuous frame pump running.

**Confidence:** High for the recorded build/install, static source-preservation checks and these bounded rendering results. Medium for general performance improvement outside the measured counter/fixture. Long-session live combat, touch/controller latency at reduced render rates, broader district art consistency and thermal behavior across charging/ambient conditions still require playtesting. No new hours-long thermal or physical haptic claim is made.
