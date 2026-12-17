# Ramen Time 1.0: Finished Product Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Ship Ramen Time 1.0: a build that a person can play on the Pixel 10 Pro XL from New Game to THE FIFTH BOWL, with no blockers, proven on the device by the owner and by recorded hardware sessions.

**Architecture:** This plan adds no new features. It is a stabilization program in seven phases:
- **Baseline:** prove what is green today.
- **Known defects:** fix the defects already on record.
- **Fresh checkpoints:** rebuild the act checkpoints from current `main`.
- **Hardware sessions:** run scheduled device sessions.
- **Owner playtests:** support the owner's act-by-act playtests and fix what they find.
- **Stability:** soak and lifecycle tests.
- **Release:** cut, verify, tag and install the release candidate.

Every code change goes through the defect loop in Appendix A: a failing host test, then the fix, the full gate, a branch, and a PR that the owner merges.

**Tech Stack:**
- C++20 header engine in `gameplay/`.
- JNI and OpenGL ES 3 renderer in `app/src/main/cpp/native.cpp`.
- Java Android shell in `app/src/main/java/com/ramentime/game/controllers/`.
- CMake/Ninja host tests (MSVC) run through `tools\run-host-gate.cmd`.
- Gradle (AGP), NDK `29.0.14206865`, SDK 37, Android Studio JBR.
- `adb` over Wi-Fi to the Pixel.

**Spec:** `docs/plans/playable-by-dec30.md` holds the owner's definition of done (2026-12-08). This plan supersedes its schedule from 2026-12-16 onward and keeps its "What done means" list word for word as the release bar (Task 6.4). Other inputs:
- `docs/qa/release-criteria.md`: severity rules P0 to P3.
- `docs/validation/hardware-certification-58eddb6.md`: defects D1 to D11.
- `docs/validation/hardware-topology-2026-12-15.md` and `docs/pixel-perf-2026-12-15.md`: the latest device facts.

---

## 0. How to use this plan (read this first, every session)

You are executing a long plan over about two weeks. You will forget things between sessions. Follow these rules exactly.

1. **Start of every session:**
   - Run `git fetch origin`.
   - Read `docs/validation/finish-status.md`, which Task 0.1 creates. It tells you the last finished task and the next one.
   - Then read only the section of this plan for that task.
2. **One task at a time.** Finish every checkbox of a task, update `finish-status.md`, then move on. Never start two tasks in parallel.
3. **Branches:** every task that changes files gets its own branch from fresh `origin/main`, named `finish/<task-id>-<short-name>`, for example `finish/1.3-d8-dpad-tabs`. Push it and open a PR with `gh pr create`. **The owner merges. You never push to `main` and never merge a PR yourself.**
4. **Commit messages** end with the attribution line the harness gives you (currently `Co-Authored-By: Claude ... <noreply@anthropic.com>`). PR descriptions end with `🤖 Generated with [Claude Code](https://claude.com/claude-code)`.
5. **Labels:** every result you write says where it ran:
   - `HOST` (Windows host tests).
   - `PIXEL-HANDHELD` or `PIXEL-HDMI` (the device, and which screen).
   - The input used: `DUALSENSE-USB`, `DUALSENSE-BT`, `VIRTUAL-PAD`, or `TOUCH`.

   A result you did not observe is `NOT_RUN`, never `PASS`.
6. **When in doubt, stop and ask** (section 0.2). Asking costs one message. Guessing wrong can cost the owner's save.

### 0.1 Never do these (hard rules)

- Never uninstall `com.ramentime.game`, clear its data, or start New Game in it. It holds the owner's campaign. The only exception is Task 6.3, with the owner's written "yes" that day.
- Never install an APK over `com.ramentime.game` before Task 6.3. All test builds go to the side-by-side package `com.ramentime.hwtest`. You may clear data of `com.ramentime.hwtest` and `com.ramentime.game.test` freely.
- Never change `EXPECTED_CHECKSUM` in `tools/run-host-gate.cmd` or the `tools/gate-report.py` default, which is currently **2796**. Never re-record golden replay files. If a fix changes either, stop and ask. That is a "game behavior changed" event.
- Never add a save record (`RT...` record), change a save codec, add a dependency, or add an Android permission. The canon rule in `docs/agents/DECISIONS.md` requires the owner's word for each.
- Never add features. The freeze is in effect (Decision DEC-4). Allowed changes: fixing a defect, making guidance clearer, tuning difficulty, and stability work.
- Never answer the "Open questions for Boss" in `docs/agents/DECISIONS.md`: Medicinal Bowl, canal locks, XP ledger.
- Never touch `gameplay/forge_bosses/`, `*.mp4`, `*.tflite`, or older evidence folders under `docs/validation/hardware/`.
- Never merge, rebase, or delete the old feature branches or worktrees: `feat/aaa-*`, `feat/complete-game-cohesion`, `hw-validation-*`, `lw2-*`, and the folders `..\Ramen-Time-*`. They are not part of 1.0.
- Never run two Ramen Time game windows at once on the phone (the single-window rule). Force-stop every other `com.ramentime.*` package before a capture.
- Never use `tools/device-session-smoke.py`. It hardcodes another PC's adb path and an old package.

### 0.2 Stop and ask the owner when

- The host gate has a failure you cannot explain after 2 honest attempts.
- The bench checksum or a replay hash changes.
- A fix would need a new save record, a permission, a dependency, or a canon change. Canon rules are in `docs/agents/DECISIONS.md` under "Canon rules".
- The phone is unreachable (`adb devices` shows no `device` line) for more than 10 minutes.
- Android thermal status reaches 2 or higher. Stop the session immediately.
- A device session needs something only the owner has: a real DualSense, a second controller, the HDMI monitor, the phone unlocked, or a playtest.
- A decision in section 2 has not been answered and the current task depends on it.

### 0.3 Status file format

`docs/validation/finish-status.md` is the single source of truth for progress. Keep it short. Template:

```markdown
# Finish status (plan: docs/superpowers/plans/2026-12-16-finished-product.md)

Last updated: <YYYY-MM-DD HH:MM> by <agent/model>
Next task: <task id and name>
Blocked on: <nothing | owner decision DEC-x | owner hardware | ...>

| Task | State | Branch / PR | Evidence | Date |
|---|---|---|---|---|
| 0.1 | DONE | finish/0.1-status #NNN | - | 2026-12-16 |

## Defect ledger
| ID | Sev | Source | State | Fix PR | Device-verified |
|---|---|---|---|---|---|
```

The State column takes one of `TODO`, `IN_PROGRESS`, `DONE`, `BLOCKED(<reason>)`, or `NOT_RUN(<reason>)`.

---

## 1. Global Constraints

- Target device: Pixel 10 Pro XL, serial `58270DLCQ004Q8`, Android 17, wireless adb. The screen is 2404×1080 handheld. An external 1080p HDMI monitor is the owner's hardware.
- Toolchain pins: NDK `29.0.14206865`, `compileSdk`/`targetSdk` 37, `minSdk` 29, build-tools `36.0.0`, JBR at `C:\Program Files\Android\Android Studio\jbr`, C++20.
- Host gate: `tools\run-host-gate.cmd` must end with `[gate] RESULT: PASS`, `0 tests failed`, `HOST_BENCH_CHECKSUM=2796`, and NDK leg `NDK_LEG_RESULT=PASS`.
- Java gate: `powershell -ExecutionPolicy Bypass -File tools\java-gate.ps1 -Keystore $env:USERPROFILE\.android\debug.keystore` exits 0.
- Signing (owner decision 2026-12-16: two working PCs): every APK is signed with the building PC's `%USERPROFILE%\.android\debug.keystore`. The owner's PC signs `8f69835b`, the key of the installed `com.ramentime.game`; PS5KILLER signs `6c323ad9`. `com.ramentime.hwtest` builds may use either key. A build of `com.ramentime.game` must be `8f69835b` (Task 6.3). An APK with any other certificate is rejected and never installed. The two keys cannot update each other's install: switching the PC that builds `hwtest` means `adb uninstall com.ramentime.hwtest` first (a test package, so allowed) and loses its test data.
- Package names:
  - `com.ramentime.game` is the owner's install. Only Task 6.3 touches it.
  - `com.ramentime.hwtest`, label `Ramen Time HWTest`, is every test build.
- Version numbers:
  - The installed `com.ramentime.game` is `0.1.119-worcester-stories`, code 119.
  - Test builds use codes 120 and up, incremented by 1 per build, named `0.1.<code>-<label>`.
  - Release candidates: `1.0.0-rc<N>` with code `200+N`.
  - The final release is `1.0.0`, code `210`.
- Frame target (Decision DEC-2 default): `callbackHz` of at least 59.5 in every 600-frame window. A window under 30 Hz is a P1 defect.
- Thermal: `dumpsys thermalservice` status at most 1 through every soak. At 2 or above, stop the session.
- Offline: the main path from New Game to THE FIFTH BOWL must work in airplane mode.
- Severity: from `docs/qa/release-criteria.md`. P0 and P1 must be fixed before release. P2 gets fixed if the fix takes under 2 hours and touches no save format; otherwise it goes on the known-issues list. P3 goes on the known-issues list.
- Freeze: no new features (Decision DEC-4).

## 2. Owner decisions (answer before the task that needs them)

Each decision has a recommended default. If the owner says "use the defaults", record that in `finish-status.md` and use every default. Do not decide these yourself.

| ID | Question | Recommended default | Needed by |
|---|---|---|---|
| DEC-1 | The manifest now has INTERNET, network-state, local-network and foreground-service permissions, plus the Shizuku, LiteRT and WebSocket dependencies, for Ramen Party, Bluetooth triggers and the NPC brain. The README still says "offline-first, only VIBRATE". Keep them? | Keep them. 1.0 must still work fully offline (tested in HW-1). Rewrite the README sentence to list the real permissions and what uses each. | Task 6.1 |
| DEC-2 | Frame target: 60 fps (Dec 30 plan) or 30 fps (older `PROJECT_STATE.md`)? | 60 fps, measured as `callbackHz` of at least 59.5. Under 30 Hz is P1. | HW-1 |
| DEC-3 | Shipping identity: debug or release variant? Which label? | Debug variant: debuggable, so saves can be backed up with `run-as`. Package `com.ramentime.game`, label `Ramen Time` (replacing `RT_2`), version `1.0.0` (code 210), same `8f69835b` key. | Task 6.1 |
| DEC-4 | Hard feature freeze from today? | Yes. Only defect fixes, guidance and clarity, difficulty tuning, and stability. A feature PR needs the owner to write "feature exception" in it. | Now |
| DEC-5 | Device testing days: the Nov 11 rule allows the real Pixel only on Sundays. Recent sessions ran on weekdays. | The section 4 schedule replaces the Sunday-only rule. Each agent device session still needs the owner's "go" in chat that day, because it is the owner's phone. | HW-0 |
| DEC-6 | D9 criterion: round 1 demanded `gc_count = 0`. The Dec 15 run shows 1 GC in some windows, with only 0.39% janky frames. | Pass if, in the fight soak, GC occurs in at most 25% of sampled windows and no fight frame has `callback_ms max` over 50 ms. Otherwise D9 stays open as P2. | HW-1 |
| DEC-7 | Canon versus code. Domain Expansion: canon says it unlocks after Poltriumph, code gates it at Convergence. Routing: `docs/ship-path.md` says east, shipped guidance says west. | For 1.0 the shipped code is canon. Annotate the docs only; change no code. | Task 6.2 |
| DEC-8 | Optional content in 1.0 (Ramen Party, Boss Suite, Kaedama NG+, festivals, side quests, Bluetooth adaptive triggers). | Ship as-is. The bar is "doesn't crash, doesn't break the main path". Defects there are P2 at most, unless it is a crash (P1). | Task 2.1 |
| DEC-9 | The owner's full run: in `com.ramentime.hwtest` (cleared), or in the final install? | Run it in `com.ramentime.hwtest` on the RC build, so the owner's existing campaign in `com.ramentime.game` is untouched until Task 6.3. | OP-4 |

## 3. Conflict register (what was found and how this plan resolves it)

| # | Conflict | Resolution in this plan |
|---|---|---|
| C1 | The Dec 8 plan declared a feature freeze, but about 40 feature PRs (Living Worcester, Topology of Rain, gear, Sit-In, and others) merged after it. Every one adds untested device surface. | Decision DEC-4 re-imposes the freeze. HW-0 re-smokes current `main` on the device. The act checkpoints are regenerated (Task 2.2). |
| C2 | The README says "offline, VIBRATE only". The manifest has 7 permissions and 3 network or IPC dependencies. | Decision DEC-1. Offline test in HW-1 (row L7). README fix in Task 6.1. |
| C3 | Frame target: 30 fps in `docs/agents/PROJECT_STATE.md`, 60 fps in `docs/plans/playable-by-dec30.md`. | Decision DEC-2. One number in section 1. |
| C4 | Signing. Old builds were signed `6c323ad9` or `baea7edf`. The installed game and this PC's key are `8f69835b`. A key mismatch forced an uninstall on Dec 15 (`INSTALL_FAILED_UPDATE_INCOMPATIBLE`). | `tools/build-rc.ps1` (Task 0.3) accepts `8f69835b` or `6c323ad9` for test packages (two PCs, owner decision 2026-12-16) and only `8f69835b` for `com.ramentime.game`. |
| C5 | Gradle defaults are `applicationId com.ramentime.controllers` and `versionCode 20`. The device has `com.ramentime.game` at code 119. | Defaults stay unchanged (Nov 17 decision). Every build goes through `tools/build-rc.ps1` with explicit package and version. Version numbering is in section 1. |
| C6 | `docs/testing-on-another-pc.md` says checksum 3521 and 512 suites. The gate expects 2796. | Fixed in Task 0.4. |
| C7 | The Java gate is red: `tests/run-virtual-gamepad.cmd` fails to compile. Its javac list is missing `PadLabels.java` and `HapticPatterns.java`. | Fixed in Task 0.5. |
| C8 | The M2 act checkpoints (`reports/m2-playtest-checkpoints.zip`) were exported from an older `main`. Save records have changed since (RTWORLD 6, the gate-less traversal, and more). | Regenerated from current `main` in Task 2.2 before any owner act playtest. |
| C9 | `tools/load-m3-checkpoint.py` only targets `com.ramentime.m3audit`, which is no longer installed. | Task 2.2 adds a `--package` option. |
| C10 | The Nov 11 rule says the real Pixel is for Sundays only, but weekday sessions are needed to finish by Dec 30. | Decision DEC-5. The schedule in section 4. |
| C11 | Canon versus code on Domain Expansion and on routing. | Decision DEC-7. Docs only. |
| C12 | Stale feature worktrees and branches (`feat/aaa-*`, `complete-game`, `lw2-*`). If merged by mistake, they would reintroduce old code. | Rule in 0.1: never merge or delete them. 1.0 is built only from `origin/main`. |
| C13 | Holidays: Dec 24 and 25 are inside the window. | No sessions are scheduled on those days. The schedule has a slip window (section 4.3). |
| C14 | Dec 15 topology pass: a south push from the Market did not reach Quinsigamond Lake, although the map names the street. | Investigated as defect D15 in Task 1.1. |

## 4. Hardware test schedule

Today is **Wednesday 2026-12-16**. Target release: **Wednesday 2026-12-30**. Sessions marked *owner* need the owner present with real hardware. Sessions marked *agent* need only the owner's "go" (Decision DEC-5) and the phone unlocked on Wi-Fi adb.

| Date | Session | Who | Hardware | Purpose | Task |
|---|---|---|---|---|---|
| Wed Dec 16 | (host only) | agent | PC | Status file, host and Java gate baseline, build script | 0.1–0.5 |
| Thu Dec 17 | **HW-0** | agent | Pixel handheld, virtual pads | Smoke current `main` as `hwtest`: launch, lobby, join, New Game to Market, Continue, map, pause | 3.1 |
| Thu Dec 17–Sat Dec 19 | (host only) | agent | PC | Defect audit and fixes; regenerate checkpoints | 1.1–1.4, 2.1–2.2 |
| Fri Dec 18 | **HW-1** | agent | Pixel handheld, virtual pads | Performance and thermal soaks, lifecycle matrix, offline, checkpoint load | 3.2 |
| **Sun Dec 20** | **OP-1** | owner | Pixel handheld, DualSense | Act 1: New Game, Practice Rooster, opening fight (lose once on purpose), Geno, errand, rematch, Seal 1. Then Act 2 from checkpoint `02-seal-03` if time remains. | 4.1 |
| Mon Dec 21–Tue Dec 22 | (host only) | agent | PC | Triage OP-1, fix P0/P1 | 4.2 |
| Tue Dec 22 | **HW-2** | agent + owner for the monitor | Pixel HDMI and handheld | Regression on the OP-1 fixes; D2, D9, D10 in their original HDMI setup | 3.3 |
| **Wed Dec 23** (evening, owner to confirm) | **OP-2** | owner | Pixel, DualSense | Rest of Act 2 (Seals 4–7), Act 3 from `03-seal-07` | 4.1 |
| Thu Dec 24–Fri Dec 25 | none | none | none | Holiday. No sessions. Host fixes only if the owner asks. | none |
| Sat Dec 26 | **HW-3** | agent + owner (second controller) | Pixel, 2× DualSense, touch | Two-player, solo with crew, touch-only, Bluetooth DualSense, controller disconnect | 3.4 |
| **Sun Dec 27** | **OP-3** | owner | Pixel, DualSense | Act 3 to Seal 14, Golden rematch, Finale from `05-before-susano` to THE FIFTH BOWL | 4.1 |
| Mon Dec 28 | **HW-4** | agent | Pixel handheld | RC1 acceptance: build, 30-minute soak, lifecycle, offline | 5.1 |
| Mon Dec 28–Tue Dec 29 | **OP-4** | owner | Pixel, DualSense | Full run from New Game to THE FIFTH BOWL in one save on RC1 (Decision DEC-9) | 5.2 |
| **Wed Dec 30** | **SHIP** | agent + owner approval | Pixel | Tag `v1.0.0`, back up the owner's save, install over `com.ramentime.game`, verify Continue | 6.1–6.4 |

### 4.1 Rules for every device session (follow Appendix B)

- Do the preflight (B.1) before anything else. If preflight fails, the session is `NOT_RUN(<reason>)`. Do not improvise.
- Back up first (B.2). Back up the `hwtest` data before you load checkpoints. Back up the `com.ramentime.game` data in every session, as insurance.
- Single window: force-stop all other `com.ramentime.*` packages.
- Write the session report to `docs/validation/hardware/<date>-<session>/report.md`, using the template in B.5. Put the evidence files next to it, with no APKs (they are git-ignored).
- If thermal status reaches 2 or above, or the app crashes, stop. Record it and save `adb logcat -d` to the evidence folder.

### 4.2 Owner session protocol (OP-1 to OP-4)

- The agent prepares the device the evening before:
  - The `hwtest` build is installed and its identity checked.
  - The checkpoint for the act is loaded.
  - The controller is paired.
  - The owner gets a one-page script: `docs/validation/playtest/<OP-id>-script.md`, made from the template in Appendix C.
- The owner plays and notes issues in any form: voice notes, text, photos.
- After the session, the agent transcribes every note into `docs/validation/playtest/<OP-id>-notes.md`, one row per issue, with a severity (P0–P3), a category (`blocker`, `confusing`, `annoying`, `cosmetic`), and repro steps. Ask the owner about anything ambiguous instead of guessing.

### 4.3 Slip rule

The date is a target. The release bar (Task 6.4) is not negotiable. If OP-4 has not reached THE FIFTH BOWL by the evening of Dec 29:
- Hold the tag.
- Keep fixing only P0 and P1.
- Use Dec 31 to Jan 3 as the slip window.
- Tell the owner the new date in chat.

Never tag `v1.0.0` without a completed OP-4.

---

## 5. Review Focus

These failure modes follow from the spec ("quit and resume at any point", "never a soft-lock", "offline-first"), but no existing host test covers them on the device. Each is pinned by a row in a hardware session:

1. **Quitting at an awkward moment.** This covers mid-dialogue, mid-shop, mid-cooking, the counter tab hub, and mid-fight. Expected: Continue resumes at a sensible point, with no modal stuck open and no held input. Pinned by HW-1 lifecycle rows L1–L6 (Task 3.2).
2. **Controller disconnect and reconnect mid-fight or mid-menu.** Expected: the game pauses or keeps the slot, nothing stays held, and the player can rejoin. Pinned by HW-3 rows M5–M6 (Task 3.4).
3. **Losing the opening Golden Chicken, the expected first result.** Expected: guidance leads to Geno and the errand. The player is not trapped retrying. Pinned by OP-1 script step 4 (Task 4.1).
4. **No network (airplane mode).** Expected: launch, New Game, Continue, map, counter, fights and music all work. Optional network features fail gracefully. Pinned by HW-1 row L7 (Task 3.2).
5. **Long handheld session heat.** Expected: over 30 minutes of mixed play, thermal status stays at 1 or below and `callbackHz` stays at 59.5 or above. Pinned by the HW-1 soaks and the HW-4 30-minute soak (Tasks 3.2, 5.1).

---

## Phase 0: Baseline (Wed Dec 16)

### Task 0.1: Status file and working branch

**Files:**
- Create: `docs/validation/finish-status.md`

**Interfaces:**
- Produces: the status file that every later task updates (format in 0.3).

- [ ] **Step 1:** Run `git fetch origin`, then `git switch -c finish/0.1-status origin/main`.
- [ ] **Step 2:** Create `docs/validation/finish-status.md` from the template in 0.3. Add one row per task in this plan (0.1 through 6.4), all `TODO`. Copy the defect ledger rows from Task 1.1's list (D1–D15), all with State `TODO`.
- [ ] **Step 3:** In the file, list Decisions DEC-1–DEC-9 with "answer: PENDING". Ask the owner in chat: "Please answer decisions DEC-1–DEC-9 in section 2 of the plan, or say 'use the defaults'." Record the answer when it arrives.
- [ ] **Step 4:** Commit with message `Add finish-status tracker for the 1.0 plan`. Push, then open a PR titled "1.0 plan: status tracker".

### Task 0.2: Host gate baseline

**Files:**
- Create: `docs/validation/finish-baseline-2026-12-16.md`

- [ ] **Step 1:** On a clean checkout of `origin/main`, run `tools\run-host-gate.cmd` from PowerShell in the repo root. It takes about 12 minutes or more, so run it in the background if your harness allows that.
- [ ] **Step 2:** Read `host-build\gate-ctest.log`, `host-build\gate-bench.log` and `host-build\gate-ndk.log`. Expected: `100% tests passed, 0 tests failed out of N`, `HOST_BENCH_CHECKSUM=2796`, `NDK_LEG_RESULT=PASS`, `[gate] RESULT: PASS`.
- [ ] **Step 3:** Write the baseline file with:
  - the commit hash;
  - N, the number of suites;
  - the pass and fail counts;
  - the checksum;
  - the NDK result;
  - the names of any failing suites.
- [ ] **Step 4:** If any suite fails, classify each one in the file using the M1 method from `docs/plans/playable-by-dec30.md`:
  - Run `git log -S` or `git bisect` on the suite's test file and on the header it covers, to find the commit that started the failure.
  - Decide whether the commit was an **intentional change** (the test pins old behavior and the PR description says the behavior changed) or a **regression** (the game is wrong).
  - Each failure becomes a defect ledger row, `D-G<n>`, P1 by default. Fix it with Appendix A before Phase 3. If a test needs re-pinning, that still goes through a PR, and the PR quotes the intentional change.
- [ ] **Step 5:** Commit the baseline file on branch `finish/0.2-baseline`, then open a PR.

### Task 0.3: RC build script with an identity and signing check

**Files:**
- Create: `tools/build-rc.ps1`

**Interfaces:**
- Produces: `tools/build-rc.ps1 -VersionCode <int> -VersionName <string> [-ApplicationId <string>] [-Label <string>] [-Keystore <path>]`. On success it writes `.tools\apk\<ApplicationId>-<VersionName>.apk`, prints `RC_APK=<path>` and `RC_SHA256=<hex>`, and exits 0. On any mismatch it exits non-zero.

- [ ] **Step 1: Write the script.** Parameter defaults:
  - `ApplicationId='com.ramentime.hwtest'`
  - `Label='Ramen Time HWTest'`
  - `Keystore="$env:USERPROFILE\.android\debug.keystore"`
  - `$ExpectedCertPrefix=@('8f69835b','6c323ad9')` (either PC); `com.ramentime.game` accepts only `8f69835b`

  Behavior, in order:
  1. If `JAVA_HOME` is unset, set it to `C:\Program Files\Android\Android Studio\jbr`.
  2. Run `.\gradlew.bat :app:assembleDebug --console=plain`, quoting each property: `"-PramenDebugKeystore=$Keystore"`, `"-PramenApplicationId=$ApplicationId"`, `"-PramenAppLabel=$Label"`, `"-PramenVersionCode=$VersionCode"`, `"-PramenVersionName=$VersionName"`. Fail if the exit code is non-zero.
  3. Find the APK at `app\build\outputs\apk\debug\app-debug.apk`.
  4. Run `$sdk\build-tools\36.0.0\aapt2.exe dump badging <apk>`, where `$sdk` comes from `local.properties` `sdk.dir`. Check that `package: name='<ApplicationId>'`, `versionCode='<VersionCode>'`, `versionName='<VersionName>'`, and `launchable-activity: name='com.ramentime.game.controllers.ControllerActivity'` are all present.
  5. Run `$sdk\build-tools\36.0.0\apksigner.bat verify --print-certs <apk>`. Check that the line `Signer #1 certificate SHA-256 digest:` starts with `$ExpectedCertPrefix`.
  6. Copy the APK to `.tools\apk\`. Print `RC_APK=` and `RC_SHA256=` (from `Get-FileHash -Algorithm SHA256`).

  Every failed check prints `build-rc: <what> expected <x> got <y>` and runs `exit 1`.
- [ ] **Step 2: Negative test.** Run `powershell -ExecutionPolicy Bypass -File tools\build-rc.ps1 -VersionCode 120 -VersionName 0.1.120-baseline -Keystore C:\nonexistent.keystore`. Expected: non-zero exit, and Gradle's "Existing Pixel signing key is missing" error.
- [ ] **Step 3: Positive test.** Run `powershell -ExecutionPolicy Bypass -File tools\build-rc.ps1 -VersionCode 120 -VersionName 0.1.120-baseline`. Expected: exit 0, plus `RC_APK=.tools\apk\com.ramentime.hwtest-0.1.120-baseline.apk` and an `RC_SHA256=` line.
- [ ] **Step 4:** Commit on `finish/0.3-build-rc`, then open a PR. Record versionCode 120 as used in `finish-status.md`.

### Task 0.4: Fix stale gate numbers in the docs

**Files:**
- Modify: `docs/testing-on-another-pc.md` (section 3, the "A good run ends with" block and the "checksum must stay" sentence)

- [ ] **Step 1:** Replace `HOST_BENCH_CHECKSUM=3521 ok` with `HOST_BENCH_CHECKSUM=2796 ok`. Replace `out of 512` with `out of <N from Task 0.2>`. Change "The checksum must stay 3521" to "The checksum must stay 2796 (re-baselined by the owner 2026-12-15, see docs/agents/DECISIONS.md)".
- [ ] **Step 2:** Add a line after the block: `A good run also prints NDK_LEG_RESULT=PASS in gate-ndk.log.`
- [ ] **Step 3:** Commit on `finish/0.4-doc-gate-numbers`, then open a PR.

### Task 0.5: Make the Java gate green (virtual gamepad compile)

**Files:**
- Modify: `tests/run-virtual-gamepad.cmd` (the single `javac.exe` line)
- Possibly create: stubs under `tests/fake-android/android/...` (only if the compiler names a missing `android.*` class)

- [ ] **Step 1: Reproduce.** Run `cmd /c tests\run-virtual-gamepad.cmd` from the repo root. Expected: javac errors naming `PadLabels` and `HapticPatterns` (16 errors on Dec 15).
- [ ] **Step 2: Fix.** Add `app\src\main\java\com\ramentime\game\controllers\PadLabels.java` and `app\src\main\java\com\ramentime\game\controllers\HapticPatterns.java` to the javac source list, right after `PauseMenu.java`. Rerun.
- [ ] **Step 3: Iterate, at most 3 rounds:**
  - If javac names another missing class from `com.ramentime.game.controllers`, add that source file the same way.
  - If it names a missing `android.*` class or method, add the smallest stub under `tests/fake-android/` that mirrors an existing stub's style (for example, `tests/fake-android/android/os/Vibrator.java`).
  - If javac names `com.ramentime.game.R`, stop and ask. The production code broke the "never reference R from the controllers package" rule in `docs/build.md`.
- [ ] **Step 4: Verify.** `cmd /c tests\run-virtual-gamepad.cmd` exits 0 and prints the three check mains' pass lines. Then run the full Java gate: `powershell -ExecutionPolicy Bypass -File tools\java-gate.ps1 -Keystore $env:USERPROFILE\.android\debug.keystore` exits 0.
- [ ] **Step 5:** Commit on `finish/0.5-virtual-gamepad`. Open a PR whose description lists the files added to the javac line. Ledger row D13 becomes `DONE`.

---

## Phase 1: Known defects (Thu Dec 17 – Sat Dec 19)

### Task 1.1: Defect audit against current `main`

**Files:**
- Modify: `docs/validation/finish-status.md` (defect ledger)
- Create: `docs/validation/defect-audit-2026-12-17.md`

For each defect below, determine its state on current `origin/main` **without changing code**:
- `FIXED-HOST`: a host or Java test pins the fix. Name the test.
- `FIXED-UNPINNED`: the code is fixed but nothing tests it.
- `OPEN`: still broken.
- `NEEDS-DEVICE`: only observable on the phone.

To audit one defect:
1. Grep for the function or symbol named in its "cause" note. Line numbers in old reports have moved; search by name.
2. Read the code.
3. Check `git log --oneline -S '<symbol>'` for a fix commit.
4. Grep `tests/` for a test that mentions the symbol.

| ID | Sev | Defect (source) | Where to look |
|---|---|---|---|
| DEC-1 | P3 | Closing a lobby drawer with Circle moves focus to Continue (cert 58eddb6) | `ControllerActivity.java`, drawer close handlers |
| DEC-2 | P2 | Title is not a full-screen card on 1080p HDMI (cert) | `ControllerActivity.java` backdrop. NEEDS-DEVICE (HW-2) |
| DEC-3 | P2 | "New game" warns about erasing a save on a fresh campaign; Continue offered with no save (cert) | `ControllerActivity.java`, New game / Continue enablement |
| DEC-4 | P2 | Target-hit callout never shown in the tutorial (cert) | `Session::tutorialTargetHitBanner` in `gameplay/session.h`, and its callers |
| DEC-5 | P3 | Rim accent tint is overwritten on the next HUD refresh (cert) | `GameActivity.java`, `lastTargetHitTicks` |
| DEC-6 | P3 | Combat card rim is grey instead of bronze or gold (cert) | `GameHudView.java` / `GlassTextStylePolicy` |
| DEC-7 | P1 | Boss-fight HUD takes over the screen (cert; fixed in `e256d95`) | `FightHudPolicy.java`. Confirm the test exists. NEEDS-DEVICE retest (HW-0) |
| DEC-8 | P2 | D-pad does not switch counter tabs; `stepCounterTabCursor()` has no caller (cert) | `gameplay/complete_game_cohesion.h` and its callers |
| DEC-9 | P2 | GC during fights (cert; Decision DEC-6 sets the bar) | NEEDS-DEVICE (HW-1, HW-2) |
| D10 | P3 | Ghost HUD backdrop strip (cert) | NEEDS-DEVICE (HW-2) |
| D11 | P3 | Double focus marker in Settings (cert) | Settings row renderer, search for `"›"` |
| D12 | P2 | Boss Suite loadout: the touch bar covers "Start fight" and the hint line (perf report Dec 15) | `GameActivity.java`, touch action bar visibility with `bossSuite` |
| D13 | P2 | `run-virtual-gamepad.cmd` compile failure (Dec 15) | Fixed by Task 0.5 |
| D14 | P3 | An old install's map showed Main Street (Dec 15) | Probably build-specific. Verify the map on current `main` in HW-0. |
| D15 | P1 | South walk from the Market did not reach Quinsigamond Lake (Dec 15 topology) | Run `tools\run-host-gate.cmd -R "world\|street_connectivity\|traversal"`. Then reproduce on the device in HW-0 with a real walk south. |

- [ ] **Step 1:** Audit D1–D15 and write one paragraph per defect in `defect-audit-2026-12-17.md`: state, evidence (file:line, test name, or commit), and the proposed fix if `OPEN`.
- [ ] **Step 2:** Update the ledger in `finish-status.md`.
- [ ] **Step 3:** Commit on `finish/1.1-defect-audit`, then open a PR.

### Task 1.2: Fix the OPEN P1 defects

**Files:** decided per defect by the audit.

- [ ] **Step 1:** For each `OPEN` P1 from Task 1.1, in ledger order, run the defect loop in Appendix A. Use one branch and one PR per defect, named `finish/1.2-<id>-<slug>`.
- [ ] **Step 2:** Update the ledger: `FIXED-HOST`, with the PR number and the device session that will verify it.

### Task 1.3: Fix the OPEN P2 defects that fit the P2 rule

- [ ] **Step 1:** For each `OPEN` P2, estimate the fix. If it takes 2 hours or less and touches no save format, codec, permission or dependency, fix it with Appendix A (one PR each). Otherwise, mark it `KNOWN-ISSUE` in the ledger with a one-line reason.
- [ ] **Step 2:** Specific guidance:
  - **D8:** call the existing `stepCounterTabCursor()` from the D-pad Left/Right handling while the counter hub is open. The test drives `Input` D-pad left and right in a `Session` at the counter hub, then checks the tab index changes by ±1 and wraps or clamps the way the stick does. Reuse the stick's existing expectation from `tests/` (grep `stepCounterTabCursor` or `counter tab`).
  - **D12:** while the Boss Suite select or loadout screen is up, which is `bossSuite && !fightActiveCached` (the same predicate `restartable()` uses), hide the touch action bar. Alternatively, give the HUD bottom padding equal to the bar's measured height. Pin the predicate in `PauseMenu`-style pure Java policy, so a Java check covers it. Verify on the device in HW-1.
  - **D3:** "New game" must not warn about erasing when no campaign save exists. "Continue game" must be disabled or hidden when no save exists. Pin this with a pure-policy Java check that takes a "save exists" flag.

### Task 1.4: P3 batch, known issues only

- [ ] **Step 1:** Do not fix P3 defects now. Copy each into `docs/release/1.0.0-known-issues.md` (create it) under the heading "Cosmetic". Exception: when a P3's fix is a single-line change in a file you are already changing for a P1 or P2, include it in that PR and say so.

---

## Phase 2: Optional content and fresh act checkpoints (Fri Dec 18 – Sat Dec 19)

### Task 2.1: Optional-content crash sweep (host)

**Interfaces:**
- Consumes: Decision DEC-8.

- [ ] **Step 1:** List the optional entry points from `ControllerActivity.java`: Boss Suite, Extras & Arcade, Ramen Party, Kaedama NG+, festivals. Write the list into `finish-status.md`.
- [ ] **Step 2:** For each, confirm a host or Java suite exercises its entry and exit. Grep `tests/` for its name. Any entry point with no test gets a device check row added to HW-1 (B.4) instead of new code.

### Task 2.2: Regenerate the act checkpoints from current `main`

**Files:**
- Modify: `tools/load-m3-checkpoint.py` (add `--package`)
- Create: the folder `.tools/checkpoints-<commit>/`. It is git-ignored; do not commit it.
- Modify: `docs/validation/finish-status.md` (record the commit and the checkpoint SHA-256s)

**Interfaces:**
- Produces: five checkpoint files, `01-after-opening`, `02-seal-03`, `03-seal-07`, `04-seal-14` and `05-before-susano`, loadable into `com.ramentime.hwtest` with `python tools/load-m3-checkpoint.py --serial <serial> --package com.ramentime.hwtest --act <name>`.

- [ ] **Step 1:** In `tools/load-m3-checkpoint.py`, replace the constant `PACKAGE = "com.ramentime.m3audit"` with an argparse option `--package`, default `"com.ramentime.m3audit"`, so existing usage still works. Use it everywhere `PACKAGE` was used.
- [ ] **Step 2:** Run `python tools/load-m3-checkpoint.py --help`. Expected: `--package` is listed. If the file has a selftest or a test script, run it.
- [ ] **Step 3:** Export the checkpoints from current `main` with these two commands (the build folder is `host-build` from Task 0.2):

  ```powershell
  .\host-build\human_path_audit_tests.exe --export .tools/m2-records-<commit>
  python tools/package-m2-checkpoints.py .tools/m2-records-<commit> .tools/checkpoints-<commit>
  ```

  Expected: both exit 0, and five act files exist.
- [ ] **Step 4:** Record the commit and the SHA-256 of each file in `finish-status.md`.
- [ ] **Step 5:** Commit only the script change, on `finish/2.2-checkpoint-package`, then open a PR. The device load test happens in HW-1.

---

## Phase 3: Agent hardware sessions

Every session follows Appendix B. Use a fresh `hwtest` build of current `origin/main` (with the next free versionCode) unless the session says otherwise.

### Task 3.1: HW-0 smoke of current `main` (Thu Dec 17)

- [ ] **Step 1:** Preflight (B.1). Back up both packages (B.2).
- [ ] **Step 2:** Build with `tools\build-rc.ps1 -VersionCode <next> -VersionName 0.1.<next>-hw0` and install it into `hwtest` (B.3).
- [ ] **Step 3:** Run these rows on PIXEL-HANDHELD with VIRTUAL-PAD (setup in B.6), recording PASS, FAIL or NOT_RUN for each:

| Row | Action | Pass when |
|---|---|---|
| S1 | Cold launch `com.ramentime.hwtest/com.ramentime.game.controllers.ControllerActivity` | The lobby is shown within 10 s. There is no `AndroidRuntime:E` in logcat. |
| S2 | Join P1 with Confirm | The lobby shows P1 Ready |
| S3 | Clear `hwtest` data, then New game | The Market arrival appears and the Practice Rooster starts |
| S4 | Skip the warm-up (hold L1+L2, or touch Skip Warm-up for 2.4 s) | Returns to the Market arrival |
| S5 | Pause, World Map | The map opens. The Common row does not mention Main Street (D14). |
| S6 | Walk south from the Market toward Shrewsbury Street and the Lake (D15) | The area changes to the Lake, or the HUD clearly explains why not |
| S7 | Back out to the lobby, force-stop, relaunch, Continue | The campaign state is kept (day, seals, quest, party HP and points, visited areas on the map), and the party resumes at its furthest ramen-shop checkpoint, the Market before the first seal (shop-checkpoint design 2026-12-09, `Session::applyCheckpointPlacement`; owner rule 2026-12-17) |
| S8 | Start any regional boss fight that can be reached; screenshot the HUD (D7) | A compact top combat strip, not the full-height card |

- [ ] **Step 4:** Write the report (B.5). Every FAIL becomes a ledger row with a severity, then goes to Appendix A.

### Task 3.2: HW-1 performance, thermal, lifecycle and offline (Fri Dec 18)

**Interfaces:**
- Consumes: Decisions DEC-2 and DEC-6, and the checkpoints from Task 2.2.

- [ ] **Step 1:** Preflight and backups. Install the newest `hwtest` build containing all merged Phase 1 fixes.
- [ ] **Step 2: Exploration soak.**
  - In Git Bash, run `RAMEN_PACKAGE=com.ramentime.hwtest bash tools/perf/capture.sh hw1-explore 900 live`.
  - Before you run it, load checkpoint `03-seal-07` (B.4), so Continue lands in a busy district.
  - Every 60 s, record `adb shell dumpsys thermalservice | findstr /C:"Thermal Status"`. Use `grep` in Git Bash.
  - Then run `python tools/perf/summarise.py <log>`.
  - Pass when: every window has `callbackHz` of at least 59.5, thermal status is at most 1, there are 0 crashes, and there are 0 `gl_error`.
- [ ] **Step 3: Fight soak.**
  - Run `RAMEN_PACKAGE=com.ramentime.hwtest bash tools/perf/capture.sh hw1-fight 900 probe 8` (probe scene 8 is a live four-player fight).
  - The same pass criteria apply, plus the D9 criterion from Decision DEC-6.
- [ ] **Step 4: Lifecycle matrix.** Load checkpoint `02-seal-03`. For each row: get into the state, press Home, wait 10 s, run `adb shell am kill com.ramentime.hwtest` (this kills the process in the background), relaunch, and press Continue.

| Row | State when leaving | Pass when after Continue |
|---|---|---|
| L1 | Mid NPC dialogue (page 2 of a multi-page talk) | No dialogue is stuck open, the player can move, and the talk can be restarted |
| L2 | In a shop or counter menu with an item selected | The menu is closed or cleanly reopened, and no tickets were lost or doubled |
| L3 | Mid cooking (heat held) | Cooking is closed or resumed. Heat is not stuck held. |
| L4 | Mid boss fight | The fight restarts cleanly or the player is back in exploration. The checkpoint is not corrupted. |
| L5 | Right after a seal is awarded | The seal count is kept |
| L6 | Force-stop instead of Home (`adb shell am force-stop`) during exploration | Continue works, the campaign state is kept, and the party resumes at its furthest ramen-shop checkpoint (same rule as S7) |
| L7 | Airplane mode on (`adb shell cmd connectivity airplane-mode enable`); cold launch, Continue, walk, open the map, enter a counter, start and leave a fight. Then run `adb shell cmd connectivity airplane-mode disable`. Note: this drops Wi-Fi adb. Ask the owner to switch airplane mode off by hand if adb does not come back within 2 minutes, then reconnect with `adb connect`. | Everything works offline. Optional network features show a clear message and do not crash. |

  > Warning for L7: airplane mode breaks the wireless adb link. Arrange it with the owner before you run the row (ask in chat). Otherwise mark it `NOT_RUN(needs owner)` and move it to HW-3.
- [ ] **Step 5: Checkpoint loads.** Load each of the 5 checkpoints in turn and press Continue. Pass when each shows the area and seal count listed in `reports/m3-pixel-checkpoints.md`. If the guidance text has changed because of later features, record the new text; that is not a FAIL. A FAIL is a rejected restore, a crash, or the wrong seal count.
- [ ] **Step 6:** Write the report. Add each FAIL to the ledger and fix it per Appendix A before OP-1, starting with P0 and P1.

### Task 3.3: HW-2 regression and HDMI defects (Tue Dec 22)

- [ ] **Step 1:** Preflight. Ask the owner to connect the HDMI monitor. Find the display ID fresh: `adb shell dumpsys display | grep mDisplayId`. Follow "Device setup and gotchas" in `handoffs/pixel_hardware_testing_handoff.md`.
- [ ] **Step 2:** Re-run every OP-1 issue that was fixed, using the repro steps from `OP-1-notes.md`. Each one is PASS or FAIL.
- [ ] **Step 3:** Run D2, D9 and D10 exactly as in the "Focused D2, D9 and D10 retest" section of that handoff. For D9, use its PowerShell capture and `tools/perf/summarise.py`, and apply Decision DEC-6.
- [ ] **Step 4:** Write the report and update the ledger.

### Task 3.4: HW-3 multiplayer and input variety (Sat Dec 26)

Needs the owner with two DualSense controllers.

| Row | Setup | Pass when |
|---|---|---|
| M1 | Two DualSense on USB-C, from checkpoint `02-seal-03` | Both join. Movement is independent. Throw and dodge work for each player. |
| M2 | Solo with crew (one pad, crew on) | Crew follows and the fights are winnable |
| M3 | Touch only, no pads; New game through the Practice Rooster, then one fight | Every needed action has a touch control, including Guard and Skip |
| M4 | DualSense over Bluetooth | Join, move, and fight work. Rumble works. Adaptive triggers are optional (DEC-8): record what you feel. |
| M5 | Pull one USB pad mid-fight, wait 5 s, plug it back in | Nothing stays held, the player can rejoin or the slot resumes, and there is no crash |
| M6 | Turn off a Bluetooth pad while a menu is open | The menu can still be closed. Nothing is stuck. |
| M7 | Lifecycle L7 from HW-1, moved here by the owner 2026-12-17 (needs the owner at the phone): airplane mode on (`adb shell cmd connectivity airplane-mode enable`); cold launch, Continue, walk, open the map, enter a counter, start and leave a fight; then airplane mode off (by hand if adb does not come back within 2 minutes) and `adb connect` | Everything works offline. Optional network features show a clear message and do not crash. |

- [ ] **Step 1:** Preflight, backups, and install the latest `hwtest`.
- [ ] **Step 2:** Run M1–M6 and write the report. Add every FAIL to the ledger.

---

## Phase 4: Owner playtests

### Task 4.1: Prepare and run OP-1, OP-2 and OP-3

| Session | Start point | End point | Script focus |
|---|---|---|---|
| OP-1 (Sun Dec 20) | Clear `hwtest` data, New game | Seal 1. Then from `02-seal-03` while time remains. | Step 4: **lose** the opening Golden Chicken once on purpose, then follow only the on-screen guidance to Geno and the errand |
| OP-2 (Wed Dec 23) | Where OP-1 stopped (Continue), otherwise `02-seal-03` | Seal 7. Then from `03-seal-07`. | Guidance clarity between districts; difficulty of Seals 4–7 |
| OP-3 (Sun Dec 27) | `04-seal-14` | Golden rematch, then from `05-before-susano` to THE FIFTH BOWL and the Campaign Complete summary | Finale difficulty; the ending plays and can be dismissed |

- [ ] **Step 1 (evening before):** Do the preflight and backups. Install the latest `hwtest`. Load the start checkpoint if the session uses one. Write the owner script from Appendix C to `docs/validation/playtest/<OP-id>-script.md`. Tell the owner in chat that the device is ready and give the script path.
- [ ] **Step 2 (after):** Transcribe the owner's notes into `<OP-id>-notes.md` (format in 4.2). Add every P0–P2 to the ledger.
- [ ] **Step 3:** Commit the script and notes on `finish/4.1-<OP-id>-notes`, then open a PR.

### Task 4.2: Fix loop after each owner session

- [ ] **Step 1:** Fix order: P0, then P1, then the `confusing` P2s. Use Appendix A, one PR per issue.
- [ ] **Step 2: Difficulty tuning.** Only when the owner says a fight is unfair. Change the tuning constants only: HP, damage, timings. Use the files the boss's own suite tests. Expect balance-pin tests to fail (`balance_depth*`, the boss suites). Re-pinning them is an intentional change and needs the owner's "accepted" in the PR, as in the Dec 14 "Balance re-pins accepted by Boss" commit. **If `HOST_BENCH_CHECKSUM` changes, stop and ask** (section 0.1).
- [ ] **Step 3:** Every fix must be device-verified in the next HW or OP session. List it in that session's script under "Retest".

---

## Phase 5: Release candidate (Mon Dec 28 – Tue Dec 29)

### Task 5.1: HW-4 RC1 acceptance

- [ ] **Step 1:** Confirm these, and record each in `finish-status.md`:
  - Every P0 and P1 in the ledger is `FIXED` and device-verified.
  - The host gate shows PASS on the RC commit.
  - The Java gate shows PASS.
- [ ] **Step 2:** Tag the commit locally as `v1.0.0-rc1`. Do not push the tag yet. Build with `tools\build-rc.ps1 -VersionCode 201 -VersionName 1.0.0-rc1`.
- [ ] **Step 3:** Install into `hwtest` and clear its data (Decision DEC-9). Run these:
  - HW-0 rows S1–S8.
  - Lifecycle rows L1, L4 and L6.
  - L7 offline, if the owner is available.
  - A **30-minute** mixed soak: 15 minutes with `capture.sh ... live`, then 15 minutes with `capture.sh ... probe 8`, with thermal status recorded every 60 s.

  The pass criteria are those of section 1.
- [ ] **Step 4:** Write the report. If anything FAILs at P0 or P1, fix it and cut `rc2` (code 202), then repeat this task.

### Task 5.2: OP-4 full run in one save

- [ ] **Step 1:** Give the owner the RC in `hwtest` with fresh data and the script from Appendix C (full-run variant). The owner plays New Game to THE FIFTH BOWL in one save, possibly over several sittings. Continue between sittings is part of the test.
- [ ] **Step 2:** After each sitting, transcribe the notes. Only P0 and P1 fixes are allowed now. Any fix means a new RC (`rcN+1`). The owner continues the **same save** on the new RC, which installs over `hwtest` with no data clear. Never clear data mid-run.
- [ ] **Step 3:** When the owner reaches the Campaign Complete summary, record the date, total play time if shown, and the RC version in `finish-status.md`.

---

## Phase 6: Ship (Wed Dec 30, or the slip window)

### Task 6.1: Final identity and README

**Files:**
- Modify: `README.md`
- Create: `docs/release/1.0.0-release-notes.md`
- Modify: `docs/release/1.0.0-known-issues.md`

**Interfaces:**
- Consumes: Decisions DEC-1 and DEC-3.

- [ ] **Step 1:** Rewrite the first paragraph of `README.md` to say "Ramen Time 1.0.0". Replace the permissions sentence with the real list (Decision DEC-1): VIBRATE, INTERNET, ACCESS_NETWORK_STATE, CHANGE_NETWORK_STATE, ACCESS_LOCAL_NETWORK, FOREGROUND_SERVICE, FOREGROUND_SERVICE_CONNECTED_DEVICE. Say what each is for (Ramen Party wireless controllers and the Bluetooth trigger relay), and that the campaign needs no network. Leave the Kuru Kuru permission and CC0 music sentences unchanged.
- [ ] **Step 2:** Release notes, under 40 lines: what 1.0 contains (the campaign from New Game to THE FIFTH BOWL, 14 seals, Golden rematch, Susano), supported play modes, and the hardware it was verified on, with session report links.
- [ ] **Step 3:** Finish the known-issues list: every `KNOWN-ISSUE` and P3 ledger row, plus every `NOT_RUN` row from the hardware sessions, each in one line.
- [ ] **Step 4:** Commit on `finish/6.1-release-docs`, then open a PR. The owner merges.

### Task 6.2: Canon annotations (Decision DEC-7)

- [ ] **Step 1:** Add a dated line to the coordinator annotation at the top of `docs/ship-path.md`: "1.0 decision (owner, <date>): shipped code is canon for 1.0; Domain Expansion gates at Convergence; routing is west." Use the owner's actual answer to DEC-7. Change no code. Include this in the 6.1 PR.

### Task 6.3: Build, tag and install 1.0.0 into the main profile

Target (owner decision 2026-12-17): the Pixel's **main profile, user 0**. At HW-0 (2026-12-17) `com.ramentime.game` 0.1.119 was installed only in the Private space (user 10), never launched, with no campaign anywhere; user 0 had no install.

- [ ] **Step 1:** After the 6.1 PR merges, run `git fetch origin`. The host and Java gates must PASS on the merge commit.
- [ ] **Step 2:** On the owner's PC (key `8f69835b`; `build-rc.ps1` refuses any other key for this package), build with `tools\build-rc.ps1 -VersionCode 210 -VersionName 1.0.0 -ApplicationId com.ramentime.game -Label "Ramen Time"`. Use the label decided in DEC-3.
- [ ] **Step 3:** Ask the owner in chat: "Install Ramen Time 1.0.0 (com.ramentime.game) into the Pixel's main profile? Any save there is backed up first." Wait for "yes".
- [ ] **Step 4:** Check where the game is: `adb shell pm list packages --user 0 com.ramentime.game` and `--user 10`. If user 0 already has it with data, back it up (B.2) and check the tar is non-empty; if user 0 has no install or no data, record that instead. Then run `adb -s <serial> install -r --user 0 <RC_APK>`. The Private-space copy (user 10) shares the package, so it moves to 1.0.0 too; its data is untouched. **Never** `uninstall`, and never use `-d`. If the install fails with `INSTALL_FAILED_UPDATE_INCOMPATIBLE`, stop and ask. Do not uninstall.
- [ ] **Step 5:** Run `adb shell dumpsys package com.ramentime.game`. Expected: `versionCode=210`, `versionName=1.0.0`, and `User 0: ... installed=true`. Launch it in the main profile (`adb shell am start --user 0 -n com.ramentime.game/com.ramentime.game.controllers.ControllerActivity`). Pass when the lobby opens with no crash. With no earlier campaign in user 0 it shows "Fresh Campaign"; if user 0 had a campaign before the install, Continue must load it with the same day and seal count.
- [ ] **Step 6:** Push the tag. Run `git tag -a v1.0.0 <merge-commit> -m "Ramen Time 1.0.0"`, then `git push origin v1.0.0`, only after the owner's "yes" to tagging.

### Task 6.4: Release bar sign-off

Tick each item only with evidence: a session report link, or the owner's words.

- [ ] 1. New game, the Practice Rooster, the opening and the opening Golden Chicken, won or lost (OP-1).
- [ ] 2. The player always knows what to do and where to go from the HUD, map and journal (OP-1 to OP-4 notes: no open `confusing` P1).
- [ ] 3. All 14 seals, the Golden rematch, Susano, THE FIFTH BOWL and Campaign Complete (OP-4).
- [ ] 4. Quit and resume at any point (HW-1 L1–L7, HW-4, OP-4 sittings).
- [ ] 5. No soft-lock, crash, unwinnable fight, or screen that cannot be closed. Solo, solo with crew, and 2 players each work (HW-3 M1–M2, OP notes, ledger with no open P0 or P1).
- [ ] 6. A steady 60 fps without overheating (HW-1 and HW-4 soaks, Decision DEC-2).
- [ ] 7. `docs/qa/release-criteria.md`: no unresolved P0, no unacceptable P1.
- [ ] Update `finish-status.md` to "1.0.0 SHIPPED <date>". Remove the leftover test packages only with the owner's approval: `adb uninstall com.ramentime.hwtest` and `com.ramentime.game.test`.

---

## Appendix A: Defect loop (every code fix)

1. **Branch:** `git fetch origin`, then `git switch -c finish/<task>-<id>-<slug> origin/main`.
2. **Reproduce:** write down the exact steps and what you saw (copy them from the ledger or notes).
3. **Failing test first.** Choose the smallest test that shows the bug:
   - **C++ gameplay** (`gameplay/*.h`): create `tests/finish_<id>_tests.cpp` using this pattern:

     ```cpp
     #include "gameplay/session.h"
     #include <cstdio>
     #include <cstdlib>
     using namespace ramen;
     static int checks;
     static void check(bool ok,const char* what){ ++checks; if(!ok){ std::fprintf(stderr,"finish_<id> check %d failed: %s\n",checks,what); std::exit(1);} }
     int main(){
      // Arrange a Session the way tests/counter_input_tests.cpp does (exploreIn helper, fixed Input arrays, s.step(in,1)).
      // Act: step it into the buggy situation.
      // Assert: check(<expected condition>,"<plain words>");
      std::printf("finish_<id>: %d checks passed\n",checks); return 0; }
     ```

     Register it in `CMakeLists.txt` next to similar suites, with three lines:

     ```cmake
     add_executable(finish_<id>_tests tests/finish_<id>_tests.cpp)
     target_include_directories(finish_<id>_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
     add_test(NAME finish_<id> COMMAND finish_<id>_tests)
     ```

     If an existing suite already covers this area, add the checks to it instead of creating a new file.
   - **Java UI policy:** put the decision in a small pure class or method (like `PauseMenu.restartable` or `FightHudPolicy`), and add a check to the existing Java checks that `tests\run-java-checks.cmd` or `tools\java-gate.ps1` runs. Do not test Android views directly.
   - **Device-only** (rendering, timing, hardware): no host test is possible. Write the device repro row into the next HW session instead, and say so in the PR.
4. **Run it and see it fail:** `tools\run-host-gate.cmd -R finish_<id>`. Expected: FAIL, with your check's message.
5. **Fix:** the smallest change. Follow the style of the file, which is dense one-liners in many headers. Do not reformat lines you did not change.
6. **Run it and see it pass:** `tools\run-host-gate.cmd -R finish_<id>`, then PASS.
7. **Full gates:** `tools\run-host-gate.cmd` must show `RESULT: PASS`, checksum 2796, and NDK PASS. If you touched Java, also run `tools\java-gate.ps1`. A newly failing suite that is not yours means your fix changed behavior elsewhere. Investigate it; do not re-pin it.
8. **Commit and PR:** message `Fix <id>: <what the player sees now>`, plus the attribution line. Open the PR with `gh pr create`. The body has a Summary (the bug, the cause, the fix), a Test (suite name plus "gate PASS 2796, NDK PASS"), and a Device check (which session will verify it). The owner merges.
9. **Ledger:** set the row to `FIXED-HOST #<PR>`. After device verification, set it to `DONE`.

## Appendix B: Device session procedure

### B.1 Preflight (every session)

```powershell
$adb = "$env:LOCALAPPDATA\Android\Sdk\platform-tools\adb.exe"
& $adb devices -l                       # expect a line ending "device" with model:Pixel_10_Pro_XL
$serial = '<serial from the line above>'
& $adb -s $serial shell dumpsys power | Select-String 'mWakefulness'   # expect Awake
& $adb -s $serial shell dumpsys thermalservice | Select-String 'Thermal Status'  # expect 0
& $adb -s $serial shell pm list packages com.ramentime
& $adb -s $serial logcat -G 16M
```

If the device is missing: ask the owner to open Wireless debugging and pair. Do not try anything else. If the phone is locked, ask the owner to unlock it.

### B.2 Backup (both packages, every session)

```powershell
$stamp = Get-Date -Format yyyyMMdd-HHmm
New-Item -ItemType Directory -Force ".tools\save-backups\$stamp" | Out-Null
cmd /c "`"$adb`" -s $serial exec-out run-as com.ramentime.game tar -cf - shared_prefs files > .tools\save-backups\$stamp\game.tar"
cmd /c "`"$adb`" -s $serial exec-out run-as com.ramentime.hwtest tar -cf - shared_prefs files > .tools\save-backups\$stamp\hwtest.tar"
Get-Item .tools\save-backups\$stamp\*.tar | Select-Object Name,Length   # game.tar must be > 10 KB
```

If `game.tar` is empty or under 10 KB, stop and ask. Never restore a backup yourself. Restoring is done with the owner.

### B.3 Install a test build (`hwtest` only)

```powershell
foreach ($p in 'com.ramentime.game','com.ramentime.hwtest','com.ramentime.game.test') { & $adb -s $serial shell am force-stop $p }
& $adb -s $serial install -r <RC_APK from build-rc.ps1>
& $adb -s $serial shell dumpsys package com.ramentime.hwtest | Select-String 'versionCode|versionName'
& $adb -s $serial shell am start -n com.ramentime.hwtest/com.ramentime.game.controllers.ControllerActivity
```

To clear `hwtest` data (allowed): `& $adb -s $serial shell pm clear com.ramentime.hwtest`.

### B.4 Load an act checkpoint into `hwtest`

Exit to the lobby in the app first, so the current campaign is saved. Then run:
`python tools/load-m3-checkpoint.py --serial $serial --package com.ramentime.hwtest --act <01-after-opening|02-seal-03|03-seal-07|04-seal-14|05-before-susano>`
Open the app and press Continue.

### B.5 Session report template (`docs/validation/hardware/<date>-<session>/report.md`)

```markdown
# <Session id> — <date>
Device: Pixel 10 Pro XL <serial>, Android <ver>, screen <PIXEL-HANDHELD|PIXEL-HDMI>
Build: <package> <versionName> (code <n>), commit <hash>, APK SHA-256 <hex>
Input: <DUALSENSE-USB|DUALSENSE-BT|VIRTUAL-PAD|TOUCH>
Thermal start/end: <status/temp> / <status/temp>

| Row | Result | Notes / evidence file |
|---|---|---|

## Perf (from tools/perf/summarise.py)
<paste the summary rows verbatim>

## New defects
<ID, severity, repro steps>
```

### B.6 Virtual pads (agent sessions without a real controller)

Follow the "Virtual HID gamepad" section of `handoffs/pixel_hardware_testing_handoff.md`. Its rules: `"bus": "usb"` in the register JSON, LF line endings only, no analog triggers (so charged throws cannot be tested), and re-register the pads if the sticks stop working. Anything that needs charge or stagger is `NOT_RUN(virtual pad)` and moves to an owner session.

## Appendix C: Owner playtest script template

```markdown
# <OP-id> playtest — <date>
Build: Ramen Time HWTest <versionName>. Open "Ramen Time HWTest" (not your regular Ramen Time).
Start: <New game | Continue from checkpoint X, which is already loaded>
Goal for today: <end point from Task 4.1 table>

While you play, note anything that:
- stops you (crash, stuck, can't close a screen, can't win)  -> say "BLOCKER"
- confuses you (didn't know where to go or what to press)    -> say "CONFUSING"
- annoys you (too long, too hard, repetitive)                -> say "ANNOYING"
- looks wrong                                                -> say "LOOKS WRONG"
For each: what you did just before, and a photo/screenshot if easy.

Specific checks today:
1. <e.g. Lose the first Golden Chicken fight on purpose. Then follow only the HUD/map/journal. Did it lead you to Geno?>
2. ...
Retest (fixed since last time): <list from Task 4.2 step 3>

Stop whenever you like. Back out to the lobby before closing the app so the game saves.
```

Full-run variant (OP-4): Start is "New game (fresh)". The goal is THE FIFTH BOWL. Add: "Across sittings, always use Continue. Tell us if anything about your progress looks different after Continue."
