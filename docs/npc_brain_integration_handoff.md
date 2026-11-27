# Ramen Time — NPC Social Brain Code Integration Handoff

**Status:** Integrated into *Ramen Time* (`com.ramentime.controllers` `v0.1.49`, `versionCode=49`). All C++20 host tests, `tools/java-gate.ps1` checks, and `244` JNI bindings pass.

This document describes the application-level C++20 and Java integration for the *Ramen Time* NPC Social Brain: context encoding, canon-safe dialogue ranking, proximity pre-warm gating, `Session` talk hooks, bounded `VoiceSpeaker` prosody, and test verification.

---

## 1. Design Principles & Game Invariants

- **Zero save-schema changes:** All NPC brain state is transient and session-local. Existing save records (`RTNPC`, `RTCUST`, `RTNPCMEM`, `RTCHAT`, `RTWORLD`, and checkpoint/profile files) are untouched.
- **Zero frame-contract changes:** The `156/139` JNI frame packet (`gameplay/jni_contract.h`) is unchanged. All new JNI entry points are additive.
- **Strict canon & quest authority:** Authoritative story/memory lines (`memoryDialogue()`), quest dialogue overrides (`questDialogueOverrideForNpc()`), and first-talk walk-up liberation lines always take priority before the NPC brain is consulted.
- **Deterministic fallback:** When the brain backend is unavailable, inactive, or gated off, dialogue consumption returns `nullptr` in a single branch and existing deterministic `npcs.talk()` / `walkups.talk()` behavior runs unchanged — preserving host replay determinism bit-for-bit.
- **Non-blocking game loop:** All model execution runs asynchronously on a dedicated background daemon worker thread. Neither the GL render thread nor the UI thread ever blocks waiting for an inference result.

---

## 2. Runtime Data Flow & Threading

```mermaid
flowchart LR
    GL["GL Thread (GameActivity.onDrawFrame)"] -->|"every 10 exploring frames<br/>poll request"| GOV["C++ Session Governor<br/>+ Context Encoder"]
    GOV -->|"speakerSlot >= 0<br/>float[1024]"| WORKER["Async Background Worker Thread"]
    WORKER -->|"Backend.run()"| BACKEND["Pluggable Inference Backend"]
    BACKEND -->|"float[552] scores"| DEC["C++ Canon-Safe Decoder<br/>(under arenaMutex)"]
    DEC -->|"speaker / liberation /<br/>cooldown mask"| CACHE["Session Pre-Warm Cache<br/>(8 s TTL)"]
    TALK["Player Talk Input<br/>(Session::step)"] -->|"1. memoryDialogue()<br/>2. questOverride / firstLib<br/>3. consume cached line"| CACHE
    CACHE -->|"Canonical line +<br/>prosody [0.92..1.08]"| HUD_TTS["HUD Text + VoiceSpeaker"]
```

### Thread Ownership
- **GL Render Thread:** Polls the C++ governor every 10 frames during non-combat exploration, passing a pre-allocated reusable `float[1024]` buffer (zero per-frame allocations). Submits work asynchronously; if the worker already has a job queued, the request is dropped immediately without blocking.
- **Background Worker Thread:** Runs at `Process.THREAD_PRIORITY_BACKGROUND`. Owns backend initialization (`open`), execution (`run`), and teardown (`close`) on the same thread. Delivers completed `float[552]` outputs back to native code under `arenaMutex`.
- **UI Thread:** Receives bounded prosody multipliers (`rateScale`, `pitchScale`) on the existing `voiceEvent()` speech path.

---

## 3. C++20 Core Implementation

### 3.1 Input / Output Buffer Contract
- **Input:** `float[1024]` (`16` context tokens × `64` features), deterministically populated from live `Session` state:
  - **Token 0:** Speaker slot one-hot (`0..63`)
  - **Token 1:** Speaker memory tier, relationship stats (`familiarity`, `trust`, `respect`, `resentment` normalized `0..1`), transient mood (`-1..+1`), speaker area one-hot
  - **Token 2:** Known facts bitmask (`0..15`) + rumored facts bitmask (`16..31`) from `NpcMemoryStore`
  - **Token 3:** Liberation flag, relationship/weather/time/culinary buckets, and variation phase (`0..47`)
  - **Token 4:** Active area one-hot (`0..9`), liberation state, cyclical `WorldClock` (`sin`/`cos` hour, day), `WeatherPhase`, wetness, outdoors flag
  - **Token 5:** Party size (`1..4`), scooter state, opening victory flag, boss seal progress ratio (`0..1`)
  - **Token 6:** Culinary context tag and bowl metrics (clarity, salinity, grade)
  - **Tokens 7..15:** Nine district context/gossip slots
- **Output:** `float[552]` unified advisory vector:
  - `[0..511]`: `512` canonical Worcester dialogue bank scores
  - `[512..517]`: `6` `BubbleTone` scores
  - `[518..522]`: `5` transient mood shift scores (`-2..+2`)
  - `[523..526]`: `4` voice prosody targets (`pitchScale`, `speedScale`, `warmth`, `emphasis`)
  - `[527..542]`: `16` culinary critique class scores
  - `[543..551]`: `9` district gossip affinity scores

### 3.2 Canonical Speaker Slot Table (`0..63`)
| Slot Range | Characters | Source Header |
|---|---|---|
| `0..8` | 9 Roster NPCs (`KindEmployee` .. `Geno`) | `gameplay/worcester_npcs.h` |
| `9..14` | 6 Chat Speakers | `gameplay/conversations.h` |
| `15..52` | 38 Walk-up Speakers | `gameplay/walkup_speakers.h` |
| `53` | Mabel | `gameplay/customer.h` |
| `54..59` | 6 Technocopia Researchers | `gameplay/technocopia.h` |
| `60` | Stuggle Brother | `gameplay/stuggle_brother.h` |
| `61..63` | Reserved ambient slots | — |

### 3.3 Compile-Time Canonical Vocabulary Bank (`512` Entries)
- All `512` authored Worcester lines are compiled into a static `constexpr` C++ table containing `{speakerSlot, areaIdx, liberatedOnly, text}` alongside matching metadata entries.
- No runtime JSON parsing or dynamic string allocation is performed during gameplay.

### 3.4 Dispatch Governor & Safety Gates
Every poll evaluates gating rules in strict priority order:
1. **Availability gate:** If the backend is unavailable, cancels any pending job and returns deterministic fallback.
2. **Combat / exploration lock:** If `bossFightActive() || !world.exploring || suite.active`, cancels any pending job and stays idle.
3. **Thermal gate:** Feeds Android `PowerManager` thermal status from the existing `setThermalState(status, headroom)` callback; halts dispatch whenever `thermalStatus > 1` (`THERMAL_STATUS_MODERATE` and above).
4. **Pending watchdog & hysteresis cancel:** Cancels an in-flight pre-warm if the nearest speaker changes, player distance exceeds `5.5` units (`cancelRadius`), or elapsed time exceeds `50 ms`.
5. **Proximity trigger:** Admits pre-warm only when a valid speaker is within `4.5` units (`prewarmRadius`, well ahead of the `2.0`-unit interact radius).
6. **Cache reuse:** Reuses a valid cached decision for the same speaker within an `8000 ms` TTL.
7. **Rate cap:** Enforces a minimum `250 ms` dispatch interval (`<= 4 Hz` max).

### 3.5 Canon-Safe Decoder & `Session` Talk Hooks
- **CPU-side masking before selection:**
  - Rejects output immediately if an authoritative `memoryDialogue()` line is active.
  - Hard-masks out any candidate whose `speakerSlot` does not match the target speaker (an NPC can never speak another character's line).
  - Hard-masks out any `liberatedOnly` line when `!areaLiberated`.
  - Applies a `-6.0f` penalty to the 4 most recently spoken dialogue IDs (4-slot ring buffer) so consecutive talks stay fresh.
  - Clamps non-finite or out-of-range prosody floats (`pitchScale`, `speedScale` in `[0.80, 1.25]`; `warmth`, `emphasis` in `[0.0, 1.0]`).
- **Talk priority in `gameplay/session.h`:**
  1. **Roster NPC talk:** `memoryDialogue()` -> `questDialogueOverrideForNpc()` -> `npcs.talk(near)` (always runs so familiarity and `NpcEvent::Talked` advance identically) -> substitutes the cached canonical line if valid, else keeps `baseLine`.
  2. **Walk-up Speaker talk:** First-talk area liberation line (`firstLib`) -> `walkups.talk(speaker, areaLib)` -> substitutes the cached canonical line if `!firstLib` and valid, else keeps `baseLine`.
- After a cached line is consumed, the cache entry is invalidated so the next approach after cooldown can refresh cleanly.

---

## 4. Java / Android Integration Seam

### 4.1 Pluggable Backend & Standalone Compile Isolation
- The async worker runner defines two clean interfaces:
  - `Backend`: `open(Context, String modelPath)`, `run(float[] input1024, float[] output552)`, `close()`
  - `Listener`: `onReadyChanged(boolean ready)`, `onInferenceComplete(int speakerSlot, float[] logits552, float latencyMs)`
- The controller package (`com.ramentime.game.controllers`) has **zero** external ML library imports. The concrete backend implementation lives in a separate package and is resolved once at startup via `Class.forName(...)`; all per-inference calls go through the direct `Backend` interface.
- This preserves `tests/run-controllers-compile.cmd` (`javac -Xlint:all` against `android.jar` + wireless JARs only) and allows host JUnit tests to inject a fake `Backend`.
- Fail-closed startup: if the backend class, model asset, or initialization fails, the runner logs once, reports `ready = false`, and leaves the game running identically on deterministic fallback.

### 4.2 Additive JNI Bridge (`app/src/main/cpp/native.cpp`)
All new JNI methods are declared `private native` on `GameActivity` and guarded by `arenaMutex`:
- **Availability setter:** `(boolean available) -> void` — enables/disables runtime dispatch.
- **Pre-warm poll:** `(int presence, long nowMs, float[] inputOut) -> int` — runs the governor and encoder; returns `speakerSlot >= 0` and fills `inputOut[0..1023]`, or returns `-1` when idle/gated/cached.
- **Output submit:** `(int speakerSlot, long nowMs, float[] logitsIn, float latencyMs) -> boolean` — decodes `logitsIn[0..551]` with canon masks and caches the decision.
- **Voice prosody getter:** `(long nowMs, float[] out2) -> void` — writes `[rateMul, pitchMul]` for active dialogue.
- **Diagnostic status:** `() -> String` — reports runtime state, thermal level, completed calls, served lines, and combat/thermal/rate-limit block counts.
- **Thermal feed:** The existing `setThermalState(int status, float headroom)` JNI forwards `status` directly to the NPC brain governor.

### 4.3 `GameActivity` & `VoiceSpeaker` Integration
- **`GameActivity.java`:**
  - Creates the async runner in `onCreate` (alongside `MusicController`, `CuePlayer`, and `VoiceSpeaker`) and calls `close()` in `onDestroy()`.
  - Polls the pre-warm request every 10 frames in `onDrawFrame` only when `inWorld && !paused && !fightActiveCached` and the runner is ready.
  - Queries bounded prosody `[rateMul, pitchMul]` only when `inWorld` dialogue triggers on `voiceEvent()`.
- **`VoiceSpeaker.java`:**
  - Adds overload `speak(String text, float rateScale, float pitchScale)` with strict clamping to `[0.92f, 1.08f]` around `VoicePolicy.SPEECH_RATE` (`1.25f`) and pitch `1.0f`.
  - Existing `speak(String text)` delegates to `(1.0f, 1.0f)` so all menus, opening lines, and non-brain speech keep the exact baseline voice.

---

## 5. Verification & Maintenance Checklist

1. **C++20 host unit & regression tests** (`-std=c++20 -O2 -Wall -Wextra -Werror`):
   - NPC brain unit suite: buffer contract, speaker slot mapping, deterministic encoding, speaker/liberation/cooldown/authoritative-memory masking, governor combat/thermal/rate/hysteresis gates, 512-entry vocab integrity, and full `Session` pre-warm -> submit -> consume flow.
   - Regression suites: `npc_memory_tests`, `npc_selection_tests`, `voice_tests`, `walkup_speakers_tests`, `session_integration_tests`.
2. **Java & Android build gate (`tools/java-gate.ps1`):**
   - `:app:assembleDebug`, `:app:assembleDebugAndroidTest`, `:app:testDebugUnitTest` (async worker dispatch, fail-closed init, and shutdown tests), `:app:lintDebug`, `:controller-diagnostics:assembleDebug`.
   - `tests/run-controllers-compile.cmd` (`-Xlint:all`), `tests/run-virtual-gamepad.cmd`, `tests/run-haptic-router.cmd`.
3. **Pre-install APK verification:**
   - Verify all `private native` methods in `GameActivity.java` resolve cleanly in `lib/arm64-v8a/libramentime.so`.
   - Verify packaged dialogue/model assets are stored uncompressed when required by the loader and that no save records or `156/139` frame contract sizes were altered.
