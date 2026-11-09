# Tensor G5 first vertical slice

Goal: verify the actual ordinary-app hardware API surface and obtain working
Vulkan geometry/timestamp/presentation measurements before game migration.

Scope: the separate Ramen Hardware Lab, native CLI, repeatable evidence
collection and documented capability classifications. Ray tracing is removed.
Existing game identity, saves, mechanics and established characters remain
invariant. No engine replacement or model distribution is authorized by a
triangle benchmark.

## Assumption register

| Assumption | Status | Impact if wrong | Validation |
|---|---|---|---|
| App can query Vulkan 1.4 structures | Verified on connected phone | Wrong capability selection | Ordinary-app and CLI queries agree |
| Advertised features are useful optimizations | Unverified | Added work can cost more than it saves | Controlled visual/performance A/B experiments |
| G5 Gemma bundle/runtime matches installed firmware | Unverified, access blocked | Inference fails or falls back | Authorized bundle + runtime initialization + placement evidence |
| Native custom renderer is worth production maintenance | Unverified | Expensive rewrite without benefit | Same-scene comparison before changing game backend |
| Current CPU policy/max frequencies predict sustained clocks | Not assumed | Incorrect scheduling budget | Trace actual workloads/thermal relationship |

## Completed and partial execution steps

```text
TASK: 1 - inspect development environment
STATUS: Complete for this lab build
IMPLEMENTATION: Inspected repository, preserved production sources, pinned SDK/NDK/JBR build.
HARDWARE FEATURE USED: ARM64 Android target, ordinary ADB connection.
EVIDENCE: tools/build-hw.ps1 succeeds; native warnings-as-errors and SPIR-V validation pass.
MEASURED PERFORMANCE: No optimization measurement in this step.
LIMITATIONS: Byte-identical APK reproducibility and full Gradle build not established.
CONFIDENCE: High for the executed build path.
NEXT ACTION: Keep the lab separate while establishing renderer evidence.

TASK: 2 - identify connected stock Pixel
STATUS: Complete for reported identity/security state
IMPLEMENTATION: Android Build, PowerManager, ActivityManager, Display APIs and read-only ADB.
HARDWARE FEATURE USED: Exposed platform identification and telemetry.
EVIDENCE: docs/evidence/hw/app.json and environment.json; selected values in config JSON.
MEASURED PERFORMANCE: Not applicable; snapshots are not benchmark results.
LIMITATIONS: No firmware attestation, RAM technology or UFS revision verification.
CONFIDENCE: High for API-reported identity; unknown for inaccessible hardware details.
NEXT ACTION: Recollect after any OTA/driver update.

TASK: 3 - Vulkan capability probe
STATUS: Complete for the initial queried inventory
IMPLEMENTATION: Shared native probe callable through JNI and an ARM64 command-line utility.
HARDWARE FEATURE USED: Physical-device properties/features/formats/memory/queue enumeration.
EVIDENCE: Ordinary-app and shell CLI reports; 161 extensions, 186 nonzero format records.
MEASURED PERFORMANCE: No feature throughput inferred from queries.
LIMITATIONS: Query results advertise support, not functional tests of every extension.
CONFIDENCE: High for the queried driver values.
NEXT ACTION: Exercise candidate features individually with validation and readback.

TASK: 4 - selected rendering capabilities
STATUS: Inventory complete; functional feature experiments pending
IMPLEMENTATION: Core promotion-aware fields plus VRS and merge-feedback extension feature queries.
HARDWARE FEATURE USED: Vulkan 1.2/1.3/1.4 and advertised extension query structures.
EVIDENCE: config/pixel10proxl_capabilities.json classifications; raw app report.
MEASURED PERFORMANCE: No VRS/FP16/ASTC/local-read performance claim.
LIMITATIONS: No compressed texture sampling, VRS shading or merged subpass exercised yet. RT removed.
CONFIDENCE: High for advertised/unsupported classification, unknown for benefit.
NEXT ACTION: ASTC correctness/quality test and controlled attachment/subpass experiment.

TASK: 5 - TPU SDK and supported model investigation
STATUS: Documentation researched; actual compatibility unknown
IMPLEMENTATION: Identified official G5 Gemma3-1B q8 ekv1280 bundle and documented runtime/dispatch workflow.
HARDWARE FEATURE USED: None executed.
EVIDENCE: Primary Google sources and 401 Unauthorized for official model file; see tpu_capabilities.md.
MEASURED PERFORMANCE: None.
LIMITATIONS: Gated license/download, no built runtime, no initialization or operator-placement proof.
CONFIDENCE: High in documented candidate and observed access failure; unknown in device compatibility.
NEXT ACTION: Obtain authorized model access and pin/build compatible NPU runtime artifacts.

TASK: 6 - smallest instrumented Vulkan renderer
STATUS: Complete as a short correctness/presentation prototype
IMPLEMENTATION: Offscreen pixel-checked triangle; onscreen FIFO triangle; timestamps, actual presentation records.
HARDWARE FEATURE USED: Vulkan rasterization, render passes, fences, binary semaphores, GOOGLE display timing.
EVIDENCE: Successful app install, screenshot inspected, 120 offscreen frames and 300 onscreen submissions.
MEASURED PERFORMANCE: Five-second final test: presentation median 16.668ms, P95 16.935ms, P99 17.278ms, max 17.466ms.
LIMITATIONS: Triangle only, charging, ambient/case unknown; no gameplay, energy, long-run or improvement claim.
CONFIDENCE: High for executed smoke path; low for predicting a dense open world.
NEXT ACTION: Representative scene and frame pacing/attachment comparisons, then sustained tests.

TASK: 7 - PowerVR forward/deferred comparison
STATUS: Not implemented
IMPLEMENTATION: Measurement foundation is ready; required reference scene/pipelines are not present.
HARDWARE FEATURE USED: None beyond step 6.
EVIDENCE: No A/B results exist.
MEASURED PERFORMANCE: None.
LIMITATIONS: Triangle is not a substitute for the required geometry/vegetation/lights/characters scene.
CONFIDENCE: Unknown until measured.
NEXT ACTION: Build both scene-equivalent paths and validate matching output before timing.

TASK: 8 - TPU inference demo
STATUS: Not run; model access/runtime prerequisites unresolved
IMPLEMENTATION: No speculative inference wrapper or automatic fallback added.
HARDWARE FEATURE USED: None.
EVIDENCE: No TPU execution evidence exists.
MEASURED PERFORMANCE: None.
LIMITATIONS: Official model file access returned 401; runtime build/placement evidence needed.
CONFIDENCE: Unknown.
NEXT ACTION: Resolve authorized bundle/runtime availability; run explicit NPU-only correctness test.

TASK: 9 - rendering/inference concurrency benchmark
STATUS: Not run
IMPLEMENTATION: Deferred until standalone NPU execution is demonstrated.
HARDWARE FEATURE USED: None.
EVIDENCE: No coexistence measurement exists.
MEASURED PERFORMANCE: None.
LIMITATIONS: Cannot infer isolation from separate accelerators.
CONFIDENCE: Unknown.
NEXT ACTION: Compare renderer-only, resident-idle, prefill and decode with the same scene.

TASK: 10 - prioritized optimization backlog
STATUS: Initial backlog established; production optimization decisions pending A/B evidence
IMPLEMENTATION: Candidate ordering grounded in actual exposed capabilities and missing measurements.
HARDWARE FEATURE USED: Query and smoke-test evidence only.
EVIDENCE: Backlog below and driver_limitations.md.
MEASURED PERFORMANCE: No comparative gains yet.
LIMITATIONS: No production architecture choice or sustained acceptance justified.
CONFIDENCE: Medium in priority order; revise with representative workload measurements.
NEXT ACTION: Complete the first representative rendering experiment.
```

## Next measured work, in order

1. Add a compatible Vulkan validation layer and lifecycle/resize recovery.
   Exercise backgrounding, surface recreation and repeated start/stop. Test
   memory lifetime with an available Android native sanitizer workflow.
2. Build scene A/B: 200 static objects, 100 vegetation instances, 20 lights,
   animated characters, transparent surfaces and shadow geometry. Keep camera,
   materials, lighting and resolution equivalent across forward and tile-local
   deferred paths. Inspect merge feedback before claiming tile locality.
3. Compare attachment load/store, transient/lazy allocation, no/selective/full
   depth prepass, material batching and ASTC block sizes one factor at a time.
   Reject any change whose visual error or total cost outweighs its benefit.
4. Add paced frame/streaming/memory telemetry to representative scenes. Run
   5/15/30/60-minute tests with known ambient/case/brightness/charging conditions.
   GPU utilization/bandwidth remain unavailable until an exposed counter is found.
5. Only then decide dynamic resolution, shadows, lighting, simulation LOD,
   streaming budgets and quality hysteresis using bottleneck evidence.
6. In parallel in future work, resolve the licensed G5 model/runtime path, prove
   TPU operator placement, then measure coexistence and energy/thermal impact.

## Architecture decision boundary

This lab is an experiment, not a decision to replace the production GLES3
backend. The current game retains its implementation and authored content.

| Option | Potential advantage | Cost / evidence still needed |
|---|---|---|
| Existing GLES3 backend | Current playable game, lowest migration cost | Less explicit attachment/extension control; representative GPU profile needed |
| Custom Vulkan backend | Direct extension queries, pass/resource/timestamp control | Own synchronization, swapchain recovery, asset tooling, validation, renderer maintenance |
| Existing mobile engine | Established scene/asset/LOD/streaming tooling | Same-scene overhead, extension/framegraph access and build/tool compatibility need measurement |

No engine comparison has been benchmarked. Prefer the smallest custom lab
for the immediate hardware experiment; choose production architecture after
same-scene evidence, including maintenance cost. Raw API access alone does
not justify a full rewrite.

Future boundaries: immutable render snapshots from fixed-step game state;
explicit renderer resource budgets and timing reports; asynchronous streaming
requests with cancellation and residency accounting; bounded dialogue jobs
returning text/validated action requests, never mutating save state directly.
Keep inference outside the renderer and no global synchronous model call in
the game loop. Interfaces will be implemented with each functional slice,
not as a speculative engine hierarchy.

## Final verification and corrections

- Native C++20 ARM64 shared library and CLI built with `-Wall -Wextra -Werror`;
  SPIR-V validation, Java compilation, D8 packaging and APK signature verification passed.
- Five host report tests passed, including duplicate/missing presentation IDs,
  invalid sample handling and prevention of failed-probe success reports.
- Ordinary-app and shell CLI feature/format/limit inventories matched.
- All five Java native declarations matched exported JNI symbols.
- Final APK installed and completed normal collection plus onscreen rendering.
  Home cancellation stopped after 76 submissions; laboratory process stopped afterward.
- README and ignore-file cleanup initially truncated those two files. Both were
  restored from HEAD with only the intended additions; final tracked diff is
  two added lines in each file. No production source was changed.
- Pipeline-helper cleanup briefly failed compilation because the old local
  scissor variable had moved into the helper. The render-area extent is now
  explicit, and the full final build/device checks passed afterward.
- `git diff --check` passed. SDK signing tools emitted JBR native-access warnings;
  APK verification still passed. Compiler warnings were not suppressed.
- Vulkan validation layers and native memory sanitizers: not run; no layer
  enumerated and no sanitizer configuration established in this slice.

Installable artifact: `artifacts/rt-hw.apk`, package `com.ramentime.hw`.
SHA256: `109c93b28eac15159fb348bf20074aecc2fca235c1f366ada8f931339efb743d`.
Raw measurements are under ignored `docs/evidence/hw/`; the 09:55 reference
capture is retained in its `reference/` subdirectory. Selected final results
and raw input hashes are in the checked-in capability JSON.
