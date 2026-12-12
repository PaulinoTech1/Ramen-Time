# Hunger Indicator and Per-Encounter Hunger Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Hunger drops 15 after every boss encounter (no more per-tick drain), sets the starting HP and eggs of every campaign boss fight, and is shown by a red "H" over a Starving player's head plus a per-player "growl" vibration.

**Architecture:** The hunger rules live in `Restaurant` (`gameplay/restaurant.h`). `Session` (`gameplay/session.h`) applies hunger when an encounter starts, takes the hunger step when one ends, and collects growl requests into a consume-on-read mask. Native exposes that mask to Java through one JNI call, and Java plays a new `Feedback.Event.HungerGrowl`. The H is an ordinary model (plate plus 5 segments) built in a new header and drawn by both renderers like any other model.

**Tech Stack:** C++20 header-only gameplay (host tests via CMake/MSVC), Android NDK native (`native.cpp`, GL + Vulkan v5), Java 17 controllers code, javac-based Java check runners.

**Spec:** `docs/superpowers/specs/2026-12-12-hunger-indicator-design.md`

## Global Constraints

- Work in the clean worktree `C:\Users\dalex\AndroidStudioProjects\Ramen-Time-main-d1a32ca`, on a new branch `hunger-indicator-2026-12-12` from `d1a32ca2`. Never touch the owner's WIP in `Ramen Time`. Copy the spec and this plan into the branch in Task 1's commit.
- `kHungerPerEncounter=15`. Fullness is clamped at 0.
- Tier thresholds and `fightStartFor` values are unchanged: Starving <20 → 90% HP / 9 eggs, Peckish → 100/12, Satisfied → 100/14, Full → 100/16.
- Excluded from both hunger at start and the hunger step: the scripted opening fight (`RunKind::Opening`) and Boss Suite fights (`suite.active`, `startSuiteEncounter`, `startSuiteOpeningFight`).
- Restarting a fight (`restartFight`, `restartRegionalFight`) is not an encounter end. Returning to the main menu mid-fight is not one either.
- There is no flee path: `retreatToMarket` refuses while a fight is active. A fight ends only by a win or a wipe.
- Save format: `Diner::decayTicks` stays in the save and in `validDiner` so old saves load. Nothing increments it anymore.
- H: shape "H" = 7-segment mask `0x76` (UR, LR, LL, UL, M) on a dark plate. Colour `(0.90f, 0.25f, 0.20f)`. Shown only while that player is Starving, outside fights and cinematics.
- Growl waveform `{120,60,40,60,160}`. It must be pairwise distinct from every other waveform. Vibration only, no sound. Routed per player. The fight-end growl is delayed 1500 ms. The reminder plays immediately.
- Known baseline gate failures that this work does not fix: `draw_result` (MSVC dangling-pointer test bug) and `balance_depth5`. Any *other* new failure is a regression.
- Commit only after the step says so. Never push or open a PR without the owner's approval.

## Review Focus

1. **Fight that ends while a player is disconnected or has left:** the step still applies to `presence|regionalParticipantMask`, and a never-present slot is untouched. Tested in Task 2.
2. **Hunger at a restarted fight:** a restart rebuilds the fight with the same tier and takes no step. Tested in Task 2.
3. **Boss Suite fight wins or wipes:** no fullness change, no growl, and starting stats ignore hunger. Tested in Task 2.
4. **Reminder spam:** standing at a boss gate or holding the cursor on "Challenge again" growls once, not every frame, and re-arms only after leaving. Tested in Task 3.
5. **Old save with `decayTicks` 1..599:** still loads and validates. Tested in Task 1.

---

### Task 1: Per-encounter hunger step in `Restaurant`

**Files:**
- Modify: `gameplay/restaurant.h` (constants near line 23; remove `hungerTick` at lines 137-142; add the new method)
- Modify: `gameplay/session.h:8142` (delete `if(active) meal.hungerTick(presence);`)
- Test: `tests/restaurant_tests.cpp` (replace the decay block at lines 107-112 and the assertion at line 138); `tests/economy_depth6_tests.cpp:77-79`

**Interfaces:**
- Produces: `inline constexpr int kHungerPerEncounter=15;` and `unsigned Restaurant::encounterEnded(unsigned mask)`. It subtracts 15 (clamped at 0) from each diner whose bit is in `mask & 4095u`, and returns the mask of diners whose `tierOf` dropped.
- `kHungerDecayTicks` stays (save validation only). Change its comment to `// legacy: validates old saves' decayTicks; nothing ticks it`.

- [ ] **Step 1: Create the branch and copy the docs**

```powershell
cd C:\Users\dalex\AndroidStudioProjects\Ramen-Time-main-d1a32ca
git switch -c hunger-indicator-2026-12-12
Copy-Item "..\Ramen Time\docs\superpowers\specs\2026-12-12-hunger-indicator-design.md" docs\superpowers\specs\
Copy-Item "..\Ramen Time\docs\superpowers\plans\2026-12-12-hunger-indicator.md" docs\superpowers\plans\
```

- [ ] **Step 2: Write the failing tests.** Replace the "Hunger decay" block in `tests/restaurant_tests.cpp` with:

```cpp
 { // Per-encounter hunger: -15 per encounter, present only, floored at 0, returns tier drops.
  ramen::Restaurant r; r.diners[0].fullness=70; r.diners[1].fullness=25; r.diners[2].fullness=10; r.diners[3].fullness=40;
  const unsigned dropped=r.encounterEnded(0b0111);
  require(r.diners[0].fullness==55 && r.diners[1].fullness==10 && r.diners[2].fullness==0 && r.diners[3].fullness==40,"-15 to present diners only, floored at 0");
  require(dropped==0b0011,"tier drops reported: Satisfied->Peckish and Peckish->Starving; Starving->Starving is not a drop");
  require(r.encounterEnded(0)==0u && r.diners[0].fullness==55,"empty mask changes nothing");
  require(r.encounterEnded(1u<<12)==0u,"bits past slot 11 ignored");
  for(const auto& d:r.diners) require(ramen::validDiner(d),"stepped diner valid");
  ramen::Diner legacy; legacy.decayTicks=599; require(ramen::validDiner(legacy),"old save decayTicks still validates");
 }
```

In the same file, replace line 138 (fight ticks decay hunger) with:

```cpp
  const int before=s.meal.diners[1].fullness; for(int t=0;t<1200;t++) { for(auto& p:s.arena.players) p.health=100; tick(s,idle()); } require(s.meal.diners[1].fullness==before,"fight ticks no longer drain hunger");
```

In `tests/economy_depth6_tests.cpp:77-79`, replace the `hungerTick` call with `r.encounterEnded(1u);` and keep the bounds assertions on `fullness`. Drop the `decayTicks` assertion, which is no longer exercised.

- [ ] **Step 3: Run to verify it fails**

Run: `tools\run-host-gate.cmd`
Expected: build error `'encounterEnded': is not a member of 'ramen::Restaurant'`.

- [ ] **Step 4: Implement.** Add `kHungerPerEncounter` and `encounterEnded` to `gameplay/restaurant.h`. Delete `hungerTick`, and the call at `gameplay/session.h:8142`. Update the stale action-label hint at `restaurant.h:256` only if it mentions decay (it doesn't today; leave it).

- [ ] **Step 5: Run to verify it passes**

Run: `tools\run-host-gate.cmd`
Expected: `restaurant` and `economy_depth6` pass. The only failures are the two known baseline ones (`draw_result`, `balance_depth5`). Bench checksum 3521.

- [ ] **Step 6: Commit**

```powershell
git add gameplay/restaurant.h gameplay/session.h tests/restaurant_tests.cpp tests/economy_depth6_tests.cpp docs/superpowers
git commit -m "Hunger drops per boss encounter instead of per fight tick"
```

---

### Task 2: Every campaign boss fight starts from hunger, and every encounter end takes the step

**Files:**
- Modify: `gameplay/session.h`. Changes:
  - `constructEncounter` (3472): add a parameter.
  - Its callers: `startOpenWorldRematch` (~628), `startRegionalFight` (3526), `startGoldenRematch` (3553), `startSusanoFight` (3579), `startSuiteEncounter` (3605).
  - The regional victory tail, just before `regional.reset();` at 4014.
  - The regional wipe tail, before `regional.reset();` at 4059.
  - The Market `progress.observe` branch at 8145.
  - A new member.
- Test: new file `tests/hunger_encounter_tests.cpp`, registered in `CMakeLists.txt` next to `restaurant_tests` as `add_test(NAME hunger_encounter COMMAND hunger_encounter_tests)`.

**Interfaces:**
- Consumes: `Restaurant::encounterEnded(unsigned)` and `Restaurant::applyHunger(Arena&) const` (existing).
- Produces:
  - `bool constructEncounter(BossId id,unsigned presence,bool allowGoldenAndSusano,bool hungerApplies)`. When `hungerApplies` is true, `meal.applyHunger(regional->arena())` runs right after `regional->startAtBuildHealth()`. `startSuiteEncounter` passes `false`; every other caller passes `true`.
  - `unsigned Session::hungerGrowlAfterFight{}`: transient, never saved, OR-ed with each `encounterEnded` result. Task 3 adds the reminder mask beside it.
  - `void Session::endEncounterHunger(unsigned mask)`: calls `meal.encounterEnded(mask&4095u)` and ORs the result into `hungerGrowlAfterFight`.
- Hooks, each calling `endEncounterHunger`:
  - **Regional victory** (covers the Susano and other branches): mask `presence|regionalParticipantMask`.
  - **Regional wipe:** the same mask.
  - **Market fight:** when `progress.observe(...)` returns true and `progress.kind!=RunKind::Opening && !suite.active`, mask `presence`.
- Suite tails already `return` before these hooks (lines 3936, 4038). Keep it that way.

- [ ] **Step 1: Write the failing tests** in `tests/hunger_encounter_tests.cpp`. Use the `require`/`idle` style of `tests/restaurant_tests.cpp`, and copy `resolveIntro`/`winRegional` from `tests/fourteen_seals_campaign_tests.cpp:45-60`.

```cpp
// regional fight starts from hunger
{ ramen::Session s; s.meal.diners[0].fullness=10; // Starving
  require(s.startRegionalFight(ramen::BossId::KettleWarden,1),"fight starts");
  const auto& p=s.regional->arena().players[0];
  require(p.health==90*s.regional->arena().build[0].maxHealth/100 && p.inventory==9,"Starving: 90% build HP, 9 eggs"); }
{ ramen::Session s; s.meal.diners[0].fullness=95; require(s.startRegionalFight(ramen::BossId::KettleWarden,1),"fight starts");
  require(s.regional->arena().players[0].inventory==16,"Full: 16 eggs"); }
// win takes the step and reports the tier drop
{ ramen::Session s; s.meal.diners[0].fullness=70; s.startRegionalFight(ramen::BossId::KettleWarden,1); winRegional(s,1);
  require(s.meal.diners[0].fullness==55 && (s.hungerGrowlAfterFight&1u)!=0,"win: -15, Satisfied->Peckish growl queued"); }
// wipe takes the step too
{ ramen::Session s; s.meal.diners[0].fullness=40; s.startRegionalFight(ramen::BossId::KettleWarden,1); resolveIntro(s,1);
  s.regional->arena().players[0].health=0; for(int t=0;t<10 && s.regionalActive();t++) s.step(idle(),1);
  require(!s.regionalActive() && s.meal.diners[0].fullness==25 && s.hungerGrowlAfterFight==0u,"wipe: -15, no tier drop, no growl"); }
// restart is not an encounter end
{ ramen::Session s; s.meal.diners[0].fullness=40; s.startRegionalFight(ramen::BossId::KettleWarden,1); resolveIntro(s,1);
  require(s.restartRegionalFight(1) && s.meal.diners[0].fullness==40,"restart: no step"); }
// suite fights ignore hunger entirely
{ ramen::Session s; s.meal.diners[0].fullness=10; /* launch via the same call tests/boss_suite*_tests.cpp use */
  // assert: starting inventory != 9 (hunger not applied), after a suite win or wipe fullness==10 and hungerGrowlAfterFight==0
}
// the scripted opening loss does not count
{ ramen::Session s; finishOpening(s); const int before=s.meal.diners[0].fullness; for(auto& p:s.arena.players) p.health=0; tick(s,idle());
  require(s.meal.diners[0].fullness==before,"opening loss: no step"); }
// a Market rematch (startHungryFight) counts: win -> -15 for each present player
```

Fill in the suite block using the launcher an existing `tests/boss_suite*` test uses (grep `launchSuiteFight`). Fill in the Market-rematch block with `restaurant_tests.cpp`'s "Full loop after the fight" setup and `winFight`.

- [ ] **Step 2: Run to verify it fails**

Run: `tools\run-host-gate.cmd`
Expected: build errors on `hungerGrowlAfterFight`. After a stub member exists, failures on "Starving: 90% build HP, 9 eggs".

- [ ] **Step 3: Implement** the `constructEncounter` parameter, `endEncounterHunger`, the member, and the three hooks, as listed under Interfaces.

- [ ] **Step 4: Run the gate**

Run: `tools\run-host-gate.cmd`
Expected: `hunger_encounter` passes. Any other suite that pinned regional starting HP/eggs (e.g. tests asserting `inventory==12` or full build HP at a regional start) may now fail; update each one to set fullness explicitly or to expect the tier's value. Re-run `balance_depth*` and record the before/after win rates in the commit message. `balance_depth5` was already failing. If another balance suite newly fails, stop and report the numbers to the owner rather than retuning.

- [ ] **Step 5: Commit**

```powershell
git add gameplay/session.h tests/hunger_encounter_tests.cpp CMakeLists.txt tests
git commit -m "Every campaign boss fight starts from hunger; each encounter end costs 15 fullness"
```

---

### Task 3: Growl reminder at boss gates and on "Challenge again"

**Files:**
- Modify: `gameplay/session.h` (`gatePromptLines` at 1870-1932 and the step's exploring branch)
- Test: `tests/hunger_encounter_tests.cpp`

**Interfaces:**
- Produces:
  - `int Session::gateApproachSide(unsigned i) const`: the `approachSide` lambda at line 1880, lifted unchanged into a member. `gatePromptLines` calls it, so the prompt text is byte-identical.
  - `bool Session::nearBossGate(unsigned i) const`: true when the player has a gate side (`world.gateSide(i)` or `gateApproachSide(i)`) whose destination exists, and either `livingGateGuard(world.area,side,bossProgress)!=BossId::Count` or `livingGateGuard(dest,-side,bossProgress)!=BossId::Count`. These are the same conditions that produce "[LOCKED GATE] Defeat the …" and "A boss waits just inside."
  - `std::array<bool,12> Session::hungerReminderLatched{}` and `unsigned Session::hungerGrowlNow{}`: transient, never saved.
  - `void Session::stepHungerReminders(unsigned presence)`: called once per step. For each present i, `cue = tierOf(meal.diners[i].fullness)==HungerTier::Starving && ((world.exploring && !regional.has_value() && nearBossGate(i)) || (meal.counterOpen && meal.diners[i].cursor==kActionFightAgain))`. On a rising edge (`cue && !latched`) it sets bit i in `hungerGrowlNow`. `latched=cue`.

- [ ] **Step 1: Write the failing tests:**
  - **gate:** a Starving P1 placed in the trigger disc of a guarded gate (use an existing gate-prompt test's placement, e.g. from tests that assert "A boss waits just inside"). Step 1 tick: bit 0 set. Clear the mask and step 30 more ticks: still 0. Walk away for 1 tick, then back: bit 0 set again.
  - **counter:** a Starving P1 at the open counter, `moveCursor(s,0,kActionFightAgain)`. Assert the bit is set once.
  - **not Starving:** the same setup at fullness 40 never sets the bit.
  - **prompt unchanged:** `gatePromptLines` output for 3 fixed positions equals the strings captured before the refactor. Capture them first by running the old build.

- [ ] **Step 2: Run, expect FAIL** (`tools\run-host-gate.cmd`: unknown member `hungerGrowlNow`).
- [ ] **Step 3: Implement** the members above.
- [ ] **Step 4: Run, expect PASS.** All `gate*` and prompt suites are unchanged; only the baseline failures remain.
- [ ] **Step 5: Commit** — `git commit -m "Starving players feel one growl at a boss gate or on Challenge again"`

---

### Task 4: The H mark model

**Files:**
- Create: `gameplay/hunger_mark.h`
- Modify:
  - `gameplay/environment.h` (`buildCounterModel`, after the fullness fill at ~line 221).
  - `gameplay/session.h` (one predicate).
- Test: `tests/player_models_tests.cpp`

**Interfaces:**
- Produces:
  - `inline constexpr int kHungerMarkSegments=0x76;`
  - `inline constexpr float kHungerMarkY=2.20f;` (the number plate tops out at 2.00). At the counter the mark goes at `2.40f`, above the fullness bar at 2.1.
  - `inline int hungerMarkPartCount()`, which returns 6.
  - `inline void appendHungerMark(Model& m,float x,float y,float z)`: a plate `boxMesh(.13f,kPlayerNumberPlateHY,kPlayerNumberPlateHZ)` coloured `.12,.12,.12`, plus the 5 segments of mask `0x76`, built with the `kPlayerNumberSeg*` tables from `player_number.h`, coloured `.90,.25,.20`, at `z+.01f`.
  - `inline Model buildHungerMark(float x,float z)`: an empty `Model` plus `appendHungerMark(m,x,kHungerMarkY,z)`.
  - `bool Session::hungerMarkVisible(unsigned i) const`: `i<12 && world.exploring && !regional.has_value() && cinematicDef==nullptr && tierOf(meal.diners[i].fullness)==HungerTier::Starving`.
  - `buildCounterModel` appends `appendHungerMark(m,x,2.40f,z)` when diner i is Starving. If `native.cpp`'s counter cache key (~line 995) doesn't already change with fullness tier, add the tier to the key.

- [ ] **Step 1: Write the failing tests** in `tests/player_models_tests.cpp`:
  - `buildHungerMark(1.f,2.f).parts.size()==6`.
  - Every part's colour is the plate's `.12` or `(.90,.25,.20)`.
  - The segment bounding box is centred at x=1, y=2.20.
  - The H's lowest vertex y is above the number plate's top, 2.00.
  - The counter model with diner 0 at fullness 10 has exactly `hungerMarkPartCount()` more parts than at fullness 40.
  - `Session::hungerMarkVisible`: false at fullness 40; true at 10 while exploring; false during a regional fight.

- [ ] **Step 2: Run, expect FAIL** (missing header).
- [ ] **Step 3: Implement.**
- [ ] **Step 4: Run, expect PASS.** If a counter part-count test pins counts at default fullness 40, it is unaffected.
- [ ] **Step 5: Commit** — `git commit -m "Add the hunger H mark model"`

---

### Task 5: Native: draw the H and expose the growl masks

**Files:**
- Modify: `app/src/main/cpp/native.cpp`:
  - `drawPlayer` (420) and `vkDrawPlayer` (643): after the player model, if `session.hungerMarkVisible(index)`, draw `ramen::buildHungerMark(player.x,player.z)` with `drawModel` / `vkModel` respectively.
  - Add a JNI function next to `GameActivity_videoRequest` (4610).

**Interfaces:**
- Produces:
  - `extern "C" JNIEXPORT jint JNICALL Java_com_ramentime_game_controllers_GameActivity_takeHungerGrowls(JNIEnv*,jobject)`.
  - Under `arenaMutex` it returns `(hungerGrowlAfterFight&4095u) | ((hungerGrowlNow&4095u)<<12)` and zeroes both.
  - Java declares `private native int takeHungerGrowls();`.

- [ ] **Step 1:** Implement both edits. The H model is 6 parts, built per frame only for Starving players, so no cache is needed.
- [ ] **Step 2: Build**

Run (JAVA_HOME = Android Studio jbr):

```powershell
.\gradlew.bat :app:assembleDebug --console=plain "-PramenDebugKeystore=$HOME\.android\debug.keystore" "-PramenApplicationId=com.ramentime.game" "-PramenAppLabel=RT_2" "-PramenVersionCode=89" "-PramenVersionName=0.1.89-hunger"
```

Expected: BUILD SUCCESSFUL.

- [ ] **Step 3: Commit** — `git commit -m "Draw the hunger H in both renderers; expose growl masks over JNI"`

---

### Task 6: Java: the HungerGrowl haptic

**Files:**
- Modify:
  - `app/src/main/java/com/ramentime/game/controllers/Feedback.java`: append `HungerGrowl` at the end of `enum Event`, after `TeleportHit`, so existing ordinals don't move.
  - `HapticPatterns.java`: add `case HungerGrowl: return new long[]{120,60,40,60,160};` plus amplitudes in the same style as its neighbours, low and soft.
  - `HapticRouter.java`.
  - `GameActivity.java`: the snapshot loop at ~2649.
- Test: `tests/java/HapticPatternsChecks.java` and `tests/java/HapticRouterChecks.java` (run by `tests/run-haptic-router.cmd` and the Java check runners).

**Interfaces:**
- Consumes: `takeHungerGrowls()` from Task 5.
- Produces:
  - `static boolean HapticRouter.growlAfterFight(int packed,int player)`, which reads bit `player`.
  - `static boolean HapticRouter.growlNow(int packed,int player)`, which reads bit `player+12`.
  - `static final long HapticRouter.GROWL_AFTER_FIGHT_DELAY_MS=1500;`

- [ ] **Step 1: Write the failing checks:**
  - `HapticPatternsChecks`: the existing all-events and pairwise-distinct loops cover `HungerGrowl` automatically. Add `check(Arrays.equals(HapticPatterns.timings(Feedback.Event.HungerGrowl),new long[]{120,60,40,60,160}));`.
  - `HapticRouterChecks`:
    - `check(HapticRouter.growlAfterFight(1<<3,3)); check(!HapticRouter.growlAfterFight(1<<3,2)); check(HapticRouter.growlNow(1<<(12+5),5)); check(!HapticRouter.growlNow(1<<5,5));`
    - `check(HapticRouter.resolve(0)==null);`: the growl never comes from the events float.

- [ ] **Step 2: Run, expect FAIL**

Run: `tests\run-haptic-router.cmd` and `tests\run-java-checks.cmd`
Expected: a compile error on `HungerGrowl`.

- [ ] **Step 3: Implement** the enum entry, pattern, router helpers, and the GameActivity poll.
  - Once per frame, beside the per-player haptic loop, call `final int growls=takeHungerGrowls();`.
  - For each player with `growlNow`, `runOnUiThread` → `controllers.feedback.play(p,Feedback.Event.HungerGrowl)`, using the same `focused && !paused` guard.
  - For each player with `growlAfterFight`, `mainHandler.postDelayed(...,GROWL_AFTER_FIGHT_DELAY_MS)` with the same guard.
  - Touch players get it through the existing phone-vibration fallback in `feedback.play`. No new code is needed.

- [ ] **Step 4: Run, expect PASS** (both runners exit 0).

- [ ] **Step 5: Commit** — `git commit -m "Add the HungerGrowl haptic and play it per player"`

---

### Task 7: Full verification on hardware

- [ ] **Step 1:** Run `tools\run-host-gate.cmd`. Only `draw_result` and `balance_depth5` may fail, and the checksum must be 3521. Run `.\gradlew.bat :app:assembleDebug :app:testDebugUnitTest` with the Task 5 properties: BUILD SUCCESSFUL, 0 JVM test failures.
- [ ] **Step 2:** Install with `adb install -r` (keep the save; never uninstall or clear data). The device serial and the HID pad daemon are in `docs/validation/hardware/2026-12-12-main-d1a32ca/`. Save evidence to `docs/validation/hardware/2026-12-12-hunger-indicator/`.
- [ ] **Step 3:** Play this check.
  1. In the current save P1 is Peckish 37. Fight the Golden Chicken from the counter ("Challenge again").
  2. After the fight, P1 must be 22 (Peckish, no growl). After a second fight, 7 (Starving).
  3. Confirm that the controller growls about 1.5 s after the result vibration.
  4. Screenshot the H over P1 in the Market.
  5. Walk to a boss gate: one growl.
  6. Eat to Satisfied: the H disappears.
  7. Note in `NOTES.md` that the virtual HID pad can't feel vibration. The owner must confirm the growl on a real controller.
- [ ] **Step 4:** Report the results to the owner. Don't push or open a PR without approval.
