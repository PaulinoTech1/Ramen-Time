# Pixel smoke-test observations (2026-11-07)

Confidence: High for these recorded samples; low for extrapolation to sustained cooperative gameplay.

Device: Pixel 10 Pro XL, Android17, ARM64; OpenGL ES3 renderer PowerVR D-Series DXT-48-1536. Screen2404x1080; landscape app SurfaceView bounds[161,59][2404,992]. Wireless ADB; powered/cabled setup not independently identified in this run. Screenshot shows charging; ambient temperature, brightness, hub model/firmware and power mode were not controlled. No external-display acceptance was executed.

Workload: one touch-fallback player standing at a supply pile, twelve15-second active rounds with restarts. Automated script host duration192.938 seconds includes ADB/dump overhead, not exactly192.938 seconds of active simulation. This exercises flight/approach/telegraph/attacks and repeated restart; it does not exercise human dodging, throws, revives or two/four simultaneous controllers. See tools/device-session-smoke.py.

The retained log contains ten complete600-callback windows (6000 callbacks). Earlier windows may have rolled out of logcat; no complete-session percentile is claimed. Ranges below are per-window metrics, not percentiles pooled across the run.

| Metric | Minimum to maximum across retained windows |
|---|---|
| Callback rate (Hz) | 59.970 to 60.010 |
| Callback interval p50 (ms) | 16.604 to 16.724 |
| Callback interval p95 (ms) | 18.809 to 19.584 |
| Callback interval p99 (ms) | 20.083 to 22.757 |
| Callback interval maximum (ms) | 20.994 to 30.485 |
| JNI wall submission p50 (ms) | 15.198 to 15.271 |
| JNI wall submission p95 (ms) | 17.242 to 17.767 |
| JNI wall submission p99 (ms) | 18.025 to 20.650 |

Callback cadence is not displayed FPS. JNI wall time includes native simulation, renderer submission and any driver blocking in that call; it is not isolated CPU execution or GPU completion time. No GPU timestamps, presentation trace, input/haptic latency,1% low FPS or energy measurements were obtained. These are instrumentation observations, not proof of a30/60FPS sustained target or an optimization speedup.

Memory (dumpsys KiB): initial PSS152190/RSS286584; after two rounds PSS150325/RSS284696; final PSS149740/RSS284252. Final PSS is585KiB below the warm sample. No increase in these snapshots was observed; a short reset-heavy session cannot rule out leaks. Global thermal status was0 in both endpoint dumps; individual sensors have distinct states and invalid sentinel values, so no uniform-temperature or no-throttling conclusion is drawn.

Evidence: session-perf-log.txt, session-device-duration.txt, session-memory-{start,warm,end}.txt, session-thermal-{start,end}.txt. session-flight-verified.png visibly shows flight and stocked supplies. The final UI snapshot session-final-paused-ui.xml confirms PAUSED after subsequent settings/relaunch checks. No app crash appears in the retained filtered log; that is not exhaustive crash monitoring.

Settings checks: global rumble off / reduced intensity on persisted through a cold restart. Original on/off values were restored and persisted through a second restart. Lobby return and arena re-entry rendered. See session-settings-test.log and session-settings-{before,reloaded,restored}.xml. Private preference inspection via run-as was denied because the package is not debuggable; no protection was bypassed. Newly joined physical assignment roundtrip remains untested.
