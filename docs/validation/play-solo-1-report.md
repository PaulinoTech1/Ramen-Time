# PLAY-SOLO-1 Completion Report

- **Date:** 2026-12-06 / 2026-12-07
- **Base commit:** `game/main` @ `4d453df` (includes Renderer R5 upload fix `99d6012`)
- **Phase branches (local + pushed to `game` remote; `main` untouched):**
  - `play-solo-phase-0` (`aacd601`) — baseline probe, strict text sweep harness, Pixel baseline screenshots
  - `play-solo-phase-1` (`c93deca`) — `gameplay/party_address.h`, 36 C++ + 2 Java solo-address fixes, `party_text_sweep` gate
  - `play-solo-phase-2` (`46cf79a`) — D-4 ambush protection & decline prompt, D-5 Wave 2 boss relocation, evening NPC hours, `solo-acceptance-script.md`
  - `play-solo-phase-3` (`085b311`) — `gameplay/companions.h` deterministic NPC crew (Theo & Wren) + optional solo Second Wind, JNI/Java HUD & Lobby toggles, `companions_tests`
  - `play-solo-phase-4` (HEAD) — `solo_path` ctest gate, full ctest regression verification, `0.1.69-playsolo` APK build, Pixel 10 Pro XL external-monitor hardware verification, validation deliverables
- **Installed APK on Pixel 10 Pro XL:** `0.1.69-playsolo` (`versionCode=69`, `com.ramentime.game` / `RT_2`, app data backed up at `ramen-device-backups/pre-play-solo-2026-12-06.tar`)

---

## 1. Outcomes Delivered

1. **Party-true address everywhere:**
   - Created `gameplay/party_address.h` (`PartyView`, `makePartyView`, `renderPartyTemplate`, `textPresumesGroupParty`, `npcBrainLinePartyAgrees`).
   - Fixed all 36 C++ + 2 Java solo-address defects across opening dialogue, voice/TTS (`voiceOpeningDialogue` + `voiceOpeningText`), boss intros/outros, ramen shops, guides, Boss Suite results, Moves Tutorial, Market Cat, cooking, all 13 Worcester landmarks, NPC TPU brain post-ranking filter, and Lobby/HUD UI.
   - `party_text_sweep_tests` enforces **0 group-address violations** and **0 unexpanded `{TOKEN}` leaks** across **1,422 count-1 strings** + **611 unit checks**.
2. **Concrete, soft-lock-free solo path (New Game -> Opening -> Recovery -> Rematch -> Seals 1–5):**
   - **D-4:** Solo players receive 0 open-gate ambushes during Recovery and before Seal 3 (`sealCount < 3`). From Seal 3 onward, ambushes present a transient `pendingGateAmbush` offer where `Dodge (Circle)` slips past cleanly and `Confirm (Cross)` starts the fight.
   - **D-5:** Relocated `BlizzardBroody` to `AreaId::ElmPark` and `BrothBroker` (+ `Shrewsbury Exchange Noodle Bar`) to `AreaId::ShrewsburyStreet`; 0/14 Wave 2 mismatches remain.
   - Extended evening NPC schedules (`Geno` 0–24, `Mara` 8–22, `Okafor` 10–21, `Dev` 9–23, `Priya` 11–22): **5/9 roster NPCs** present at 18:00 (was 0/9).
3. **Solo combat viability without hurting 4–12 player play:**
   - **D-1 / D-2 / D-3:** Implemented transient deterministic `CompanionState` (`gameplay/companions.h`) drawing unused player identities (`Theo`, `Wren`) via `clamp(3 - humans, 0, 2)` (default ON in Lobby for solo, OFF automatically at 3+ humans, instant mid-fight slot handoff on human late-join).
   - Boss HP scales on **humans only** (Golden Chicken 600/phase, Kettle Warden 400, Census Hen 600).
   - Companion damage capped at **`<= 35%` of `bossMaxHealth`** so the human stays the protagonist and companions can never solo-kill a boss.
   - Added optional **Second Wind** Lobby toggle (solo-only, 1 self-revive at 50 HP after 180 ticks downed).

---

## 2. Measured Combat & Path Numbers (Scripted Bot Policy — Not Human)

All runs below are Level 1 default build, 1 human (`presence=1`), deterministic `SoloCombatPolicy` (`tests/solo_path_probe.cpp`):

| Encounter | Solo Max HP | Pure Solo (Crew OFF) | Second Wind (Crew OFF) | Crew ON (June + Theo & Wren) | Crew Damage Share |
|---|---:|---|---|---|---|
| Golden Chicken (Opening 3-phase, 1800 total) | 600 / phase | WIPE (39.3s, P2 413 HP left) | WIPE (48.2s, 1 self-revive) | **WIN (53.8s)** | 402 / 1800 (**22.3%**) |
| Seal 1: Kettle Warden | 400 | WIN (28.9s) | WIN (28.9s) | **WIN (15.7s)** | 143 / 400 (**35.8%**) |
| Seal 2: Census Hen | 600 | WIN (46.5s) | WIN (46.5s) | **WIN (23.4s)** | 220 / 600 (**36.7%**) |
| Seal 3: Glassbeak | 500 | WIN (37.4s) | WIN (37.4s) | **WIN (22.6s)** | 176 / 500 (**35.2%**) |
| Seal 4: Rail Conductor | 550 | WIN (42.0s) | WIN (42.0s) | **WIN (24.6s)** | 198 / 550 (**36.0%**) |
| Seal 5: Brine Matriarch | 600 | WIN (45.5s) | WIN (45.5s) | **WIN (21.1s)** | 220 / 600 (**36.7%**) |

*(Note: Companion damage cap triggers once `companionDamageDealt >= 35% * bossMaxHealth`; final in-flight egg can land ~1–2% past the threshold, and companions never solo-kill a boss when the human is passive — verified by `companions_tests`.)*

**Campaign spine audit (`solo_path_probe`):**
- Soft-locks across New Game -> Opening -> Recovery (Miss Ramen) -> Rematch -> Seals 1–5: **0**
- Unprompted gate ambushes during Recovery or Seals 1–3: **0**
- Declinable ambush verified on Seal 4 (`Dodge` slips past cleanly): **PASS**
- Wave 2 district/area mismatches across all 14 seals: **0/14**
- NPCs available at 18:00: **5/9** (up from 0/9)

---

## 3. Gates Actually Executed

### Host C++ (MSVC 19.41 Release, `build-host`)
- `party_text_sweep`: **PASS** (611 unit checks + 1,422 count-1 strings, 0 violations, 0 token leaks)
- `open_world_gate_boss`: **PASS** (31 checks)
- `companions`: **PASS** (333 checks — slot scaling, late-join handoff, D-2 HP invariance, revive priority, poison cure, charge stacking, <=35% cap, Second Wind, exploration isolation, determinism, voice/PartyView)
- `solo_path`: **PASS** (`wave2Mismatches=0`, `npc18Count=5`, `crewWins=6/6`)
- `voice`: **PASS** (6,417 checks)
- `opening`: **PASS** (511,044 checks)
- `turtle_boy`: **PASS** (57 checks)
- Full suite (`ctest -C Release -j 8 --timeout 300 -E '^restaurant$'`): **272 / 310 PASS** (38 failed — **0 new regressions** vs `main`'s 39-of-307 pre-existing failures)
- `profile_bench`: **`HOST_BENCH_CHECKSUM=3329`** (bit-identical to `game/main` @ `4d453df` with flags OFF)

### Java Policy Unit Checks (Android Studio JBR)
- `VoicePolicyChecks`: **86 checks PASS**
- `FightHudPolicyChecks`: **188 checks PASS**
- `LobbyRowsChecks`: **62 checks PASS**
- `HudFocusChecks`: **71 checks PASS**
- `HudTextChecks`: **55 checks PASS**

### Android Build & Pixel 10 Pro XL Hardware Testing (External HDMI Monitor `1920x1080` @ 60 Hz)
- Gradle + NDK ARM64 (`-Wall -Wextra -Werror`) debug APK `0.1.69-playsolo`: **BUILD SUCCESSFUL** (1m 26s)
- Installed via `adb install -r` onto Pixel 10 Pro XL (`versionCode=69`, `versionName=0.1.69-playsolo`)
- Verified on **external HDMI monitor** (`displayId=15`, physical `1`, `1920x1080` @ 60 Hz) with 1 virtual HID gamepad:
  - **60 Hz frame pacing with Crew ON (June + Theo + Wren fighting Golden Chicken):**
    - `RamenPerf` steady-state windows (`n=600` frames each): **`callbackHz=59.89–59.99 Hz`**, `callback_ms p50=16.659–16.669 ms`, `p95=17.261–17.301 ms`, `p99=17.654–17.712 ms`, `JNI_submission_ms p50=1.577–2.092 ms`, `cpu_simulation mean=0.041 ms`.
    - `RamenGfx`: `scene_draws=14–26`, `gl_error=0`, `stream_orphans=0`, `stream_drains=0`, `0` crashes (`AndroidRuntime:E` empty).
  - **Visual & copy verification on glass (`docs/validation/hardware/2026-12-06-solo-after/`):**
    - Lobby Crew ON: `01-lobby-crew-on.png` (`"Solo play ready"`, Crew checked, Second Wind unchecked, all primary buttons visible above the fold).
    - Outside Market & Counter Dialogue (Crew ON): `03a-outside-market-crew.png`, `04-opening-crew-on-line-1.png` (`"The three of you line up..."`), `04-opening-crew-on-line-4.png` (`"You all look hungry. Make that two ajitama."`) with June (1), Theo (2), and Wren (3).
    - Golden Chicken Opening Fight (Crew ON): `05-fight-crew-start.png` (`Phase I 468 / 600`, `P1 74 E12/24 · Theo(NPC) 100 · Wren(NPC) 100`), `06-fight-crew-mid.png` (Chef Geno's Recovery lesson with June, Theo, and Wren).
    - Pure Solo (Crew OFF): `01-lobby-crew-off.png`, `03-inside-market-crew-off.png`, `04-opening-crew-off-line-1.png`, `04-opening-crew-off-line-4.png` (only June spawned; singular solo phrasing on glass).

---

## 4. Invariants Confirmed

- **Zero save-format changes** (`RTWORLD`, `RTOPEN`, `RTBOSS`, `RTMISSIN`, `RTNPC`, `RTCHAT`, `RTPROGRESS`, etc. untouched; companions 100% transient).
- **Zero JNI frame-contract changes** (`156/139`, snapshot `139`, input stride `13`, `kMaxPlayers` `12` unchanged; `setSoloOptions` and `companionMask` are purely additive).
- **Zero `HOST_BENCH_CHECKSUM` drift** (`3329` bit-identical with flags OFF).
- **Zero changes to 4–12 player combat or NPC TPU brain contract** (`float[1024]` -> `float[552]`, 1..4 clamp preserved).
- **Human playtest still owed:** Bot win rates are deterministic simulation checks, not human playtest evidence; use `docs/validation/boss-solo-playtest-sheet.md` for Boss's DualSense check before merging to `main`.
