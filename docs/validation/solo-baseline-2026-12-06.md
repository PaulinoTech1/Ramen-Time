# PLAY-SOLO-1 Phase 0: Solo Baseline Audit (2026-12-06)

- **Base commit:** `game/main` @ `4d453df`
- **Branch:** `play-solo-phase-0` (no gameplay, simulation, or save-format changes)
- **Tools added:**
  - `tests/solo_path_probe.cpp` (host solo route & combat benchmark; not a ctest gate yet)
  - `tests/party_text_sweep_tests.cpp` (host count-1/2/3/4/12 text sweep; promoted to ctest gate in Phase 1)

---

## 1. Handoff Leads Verified Against Code (`4d453df`)

| Lead | Verified Fact | File:Line |
|---|---|---|
| Census Hen solo HP (450 comment vs 600 live) | **600 HP** (+350/extra player) is live via `encounterScaling(BossId::CensusHen)`. Header comment `boss_encounter.h:218` is stale (`450`). | `gameplay/boss_scaling.h:40`, `gameplay/boss_encounter.h:90,218` |
| Live revive reach (1.75 vs `kCoopReviveReach=2.4`) | **`1.75` units** (`nearest = 3.0625f`) is live in `Arena::step`. `coop_actions.h:17` (`2.4f`) is helper-only and unwired in combat. | `gameplay/arena.h:553`, `gameplay/coop_actions.h:17` |
| Recovery route (`Market -> Portland -> Southbridge`) | **Valid and unguarded.** `Market` west -> `PortlandStreet`, `PortlandStreet` south (Green/Franklin St) -> `SouthbridgeStreet`. Return by walking uses `SouthbridgeStreet` east -> `QuinsigamondLake` north -> `Market` (unguarded; `PortlandStreet` east is guarded by Rail Conductor); guide directs Collect (`Square`) retreat to `Market`. | `gameplay/world.h:57-70`, `gameplay/world_map.h:283-293`, `gameplay/session.h:808` |
| Wave 2 areas & boss placement | `AreaId::ElmPark` and `AreaId::ShrewsburyStreet` exist in `kAreas`, but `BlizzardBroody` still triggers on `WorcesterCommon` (`(0, -3.5)`) and `BrothBroker` still triggers in `Market` (`(5, 3)`), contradicting `bossDef().district`. | `gameplay/world.h:68-69,232-249`, `gameplay/world_map.h:208,213`, `gameplay/session.h:1256,1261` |
| NPC roster windows closing by 18:00 | **Confirmed.** All 9 roster NPCs in `kNpcDefs` have `endHour <= 18` (`7..12` through `12..18`). From **18:00 to 06:59** (13 of 24 hours), **0/9** roster NPCs are present. | `gameplay/worcester_npcs.h:40-59,88-91` |
| `"Solo Bowl"`, `"Warmth for Two"`, `"The Fourth Chair"` | Quest titles & achievement names (`kQuestRegistry` / `kAchievementNames`), not party-size-locked endings. | `gameplay/quests.h:31,34,50,72` |
| `PracticeRoosterTutorial` Step 4 | Already branches on `presenceCount > 1` (`"Press Guard (L1) or Dodge (Circle) to practice self-recovery!"` solo), though still unwired in live `Session::step`. | `gameplay/tutorial_boss.h:79-81` |

---

## 2. Solo Combat Benchmark (Host Scripted Policy, Level 1 Default Build, 1 Human)

Measured by `solo_path_probe.exe` (MSVC Release, `presence = 1u`, Level 1 default build, 0 antidotes, no companions).
The scripted policy aims directly at the boss, kites at 3.6–5.8 units, dodges on `BossState::Telegraph` / close `Execute` / incoming fireballs, avoids ash pools, refills eggs at working supply piles, and executes QTE prompts. **This is a deterministic bot, not a human player.**

| Boss | Solo Max HP | Result | Time (s) | Boss HP Left | Phase | Eggs Thrown | Hits Landed | Hits Taken | Dodges |
|---|---:|---|---:|---:|---:|---:|---:|---:|---:|
| Golden Chicken (Opening 3-phase) | 600 × 3 | **WIPE** | 39.3 | 413 (P2) | 2 | 85 | 72 | 5 | 26 |
| Kettle Warden (Seal 1) | 400 | WIN | 28.9 | 0 | 1 | 40 | 36 | 2 | 17 |
| Census Hen (Seal 2) | 600 | WIN | 46.5 | 0 | 1 | 56 | 54 | 37* | 30 |
| Glassbeak (Seal 3) | 500 | WIN | 37.4 | 0 | 1 | 47 | 45 | 5 | 24 |
| Rail Conductor (Seal 4) | 550 | WIN | 42.0 | 0 | 1 | 51 | 49 | 3 | 37 |
| Brine Matriarch (Seal 5) | 600 | WIN | 45.5 | 0 | 1 | 61 | 54 | 5 | 20 |
| Blizzard Broody (Seal 8) | 650 | WIN | 45.5 | 0 | 1 | 60 | 59 | 1 | 19 |
| Chashu Emperor (Optional Pig) | 550 | WIN | 33.6 | 0 | 1 | 44 | 40 | 1 | 18 |
| Tonkotsu Titan (Optional Pig) | 600 | WIN | 42.2 | 0 | 1 | 55 | 54 | 1 | 18 |

\* `Census Hen` inflicted poison (`1 HP / 30 ticks`), accounting for most of the 37 damage events with 0 antidotes carried.

**Key combat takeaways:**
1. **Opening Golden Chicken wipes even a frame-accurate solo bot in Phase 2 (39.3 s)** because solo has zero revive margin (first knockdown ends the fight immediately).
2. **Regional Seals 1–5 are mechanically winnable solo** by a frame-accurate kiting/dodging policy, taking 29–47 s each at Level 1 — **but** with zero revive margin, any human mistiming 3–5 hits or taking un-cured Census Hen poison immediately loses the fight.

---

## 3. Solo Campaign Route Audit (New Game -> Recovery -> Seals 1–5)

Measured by `solo_path_probe.exe` driving `Session::step` with `presence = 1u`.

### 3.1 New Game -> Opening -> Recovery Errand
- Arrival (3 pages): 270 ticks (4.5 s) -> Outside Market doorway: 141 ticks -> Inside Market counter: 103 ticks -> Counter dialogue (9 lines): 214 ticks -> Entrance + Fourth Egg QTE: 291 ticks.
- Opening fight: **DEFEAT** at 2360 ticks (39.3 s, Phase 2, 413 HP left).
- Geno scene: cleared in 390 ticks (6.5 s forced wait + neutral gate).
- Recovery route: `Market --(west)--> Portland Street --(south)--> Southbridge Street` (0 guarded hops, 0 pockets).
- Miss Ramen exterior (5 examines) + interior (5 beats): completed cleanly; `stayInAreaReason` cleared on completion.
- Return to Market: Collect (`Square`) returned directly to `Market`; walking route `Southbridge -> Quinsigamond Lake -> Market` is also unguarded (`usesGuardedHop=0`).

### 3.2 Seals 1–5 Critical Path & Soft-Lock / Hazard List

**Hard geometric soft-locks found on Recovery and Seals 1–5:** **0** (every objective area is reachable via `objectiveRoute` with `guarded=0, pocket=0`).

**Critical-path hazards, interruptions, and coherence defects found:**

| # | Severity | Category | Where | Observed Behavior |
|---|---|---|---|---|
| H-1 | **High** | Open-gate ambush on critical path | Seal 2: `Southbridge (north) -> Portland`, Seal 3: `Kelley (north) -> Common`, Seal 5: `Market (south) -> Lake` | `gateAmbushBoss` (`session.h:344-362`) forced **3 unprompted surprise boss fights** (Census Hen, Glassbeak, Brine Matriarch) with **no decline or retreat option**. Also active once `gateInteractions >= 2` — meaning a solo player detouring during Geno's non-combat Recovery errand can be ambushed at Level 1. |
| H-2 | **Medium** | Stacked mandatory Market modals | Seal 5 return through `Market` | Entering `Market` en route to Quinsigamond Lake stacked **3 consecutive blocking modals**: `FortuneEncounter` (3 pages) -> Market StoryQuest 12 ("The Alleyway Chairman") -> Market StoryQuest 13 ("The Restaurant at 2:13 AM"). |
| H-3 | **Medium** | Wave 2 district/area mismatch | Seals 8 & 13 (`world_map.h:208,213`, `session.h:1256,1261`) | `Blizzard Broody` says `"Elm Park"` but triggers on `Worcester Common`; `Broth Broker` says `"Shrewsbury Street"` but triggers in `Market`, despite `AreaId::ElmPark` and `AreaId::ShrewsburyStreet` existing. |
| H-4 | **Medium** | 13-hour NPC dead zone | `worcester_npcs.h:40-59` | All 9 roster NPCs vanish at `18:00` and stay absent until `07:00`, leaving a solo player exploring in the evening with nobody to talk to. |
| H-5 | **Medium** | First-knockdown instant loss | `session.h:96-103`, `boss_encounter.h:172-192` | Solo has no revive and takes flat regional damage; first knockdown immediately ends the fight. |

---

## 4. Party-Address Text Sweep (`party_text_sweep_tests.exe`)

Swept **1,424** rendered count-1 strings across opening, guide/objective, world footer, roster NPCs, walk-up speakers, Southbridge locals, ramen shops, all 13 landmark scenes, moves tutorial, Practice Rooster, boss intros/outros, Boss Suite results, cinematics, Convergence, cooking, cats, soy, festival, fortune, quest records, pause/map/journal, and the 512-line NPC TPU brain bank.

- **Total raw hits at count 1:** **78** (plus **2** Java UI strings from static scan of `app/src/main/java/`)
- **Actionable Phase 1 solo-address defects:** **32 distinct source sites** (excluding 3rd-person world lore such as Mira & Eli "together", "Four friends meet at the counter", "shortcut everyone takes", and verb "cooks").

### 4.1 Phase 1 Worklist (Actionable Solo-Address Defects)

| # | File:Line | Surface | Current Count-1 Text / Issue |
|---|---|---|---|
| 1 | `gameplay/opening.h:27` | Opening script line 1 | `"Your party lines up at a ramen counter inside the market..."` |
| 2 | `gameplay/opening.h:30` | Opening script line 4 | `"You all look hungry. Make that two ajitama."` |
| 3 | `gameplay/world.h:1157` | World/Guide footer (all 12 areas) | `"Stand at a gate and press Confirm to move the whole party."` |
| 4 | `gameplay/session.h:1402` | Regional wipe retry banner | `"The party fell to <boss>. No progress was lost..."` |
| 5 | `gameplay/session.h:3897` | Retreat to Market ambient | `"The party returns to the Worcester Public Market."` |
| 6 | `gameplay/session.h:5216` | Susano wake ambient | `"...Five stages stand between the party and the crownless bowl."` |
| 7 | `gameplay/boss_suite.h:396` | Boss Suite loss result | `" - The party fell at <time>"` |
| 8 | `gameplay/cinematic.h:271` | Susano stage transition title | `"THE EXAMINER CITES THE PARTY"` |
| 9 | `gameplay/convergence.h:51` | Convergence bowl 7 | `"...Eggs without limit, once a day, for the whole party."` |
| 10 | `gameplay/cooking.h:354` | Cooking modal header | `"Head cook: P1 (June) drives the choices. Everyone present holds Confirm to heat the pot."` |
| 11 | `gameplay/cooking.h:368` | Cooking stage 1 (Broth) | `"Pick the broth foundation. The party's owned broths are listed"` |
| 12 | `gameplay/cats.h:115` | Market Cat already adopted | `"Already adopted by the local party. It keeps visiting its familiar warm tile."` |
| 13 | `gameplay/cats.h:126` | Market Cat status line | `"Adopted by P1 / local party; remains a market companion."` |
| 14 | `gameplay/voice_text.h:391` | Market Cat TTS mirror | `"Adopted by P1 / local party; remains a market companion."` |
| 15 | `gameplay/moves_tutorial.h:442` | Lesson 9 (`ChargeTogether`) | `"With friends, charge together for more..."` |
| 16 | `gameplay/moves_tutorial.h:454` | Lesson 13 (`Poison`) | `"...at 2 doses it spreads to a teammate... A teammate can also cure you..."` |
| 17 | `gameplay/soy.h:22` | Black Garlic Shoyu effect | `"Poison hurts half as often; teammate infection remains possible"` |
| 18 | `gameplay/boss_dialogue.h:15` | Kettle Warden intro | `"...Step off the pressure line, cooks!..."` |
| 19 | `gameplay/boss_dialogue.h:22` | Glassbeak outro | `"...Well played, cooks!"` |
| 20 | `gameplay/boss_dialogue.h:34` | Lattice Bantam outro | `"...Solid engineering, cooks — the machine shop tips its cap!"` |
| 21 | `gameplay/boss_dialogue.h:43` | Chimney Rooster outro | `"...Fine fire control, cooks — the flue is clear!"` |
| 22 | `gameplay/boss_dialogue.h:58` | Golden Chicken outro | `"...Worcester's finest cooks stand before me!"` |
| 23 | `gameplay/ramen_shops.h:29` | Market shop chef line | `"...on the house for Worcester's cooks."` |
| 24 | `gameplay/antiquarian_society.h:105` | Landmark step 4 | Unconditional `COMPANION: "Same hall next time..."` when solo |
| 25 | `gameplay/bancroft_tower.h:107` | Landmark step 4 | Unconditional `COMPANION: "Same tower next time..."` when solo |
| 26 | `gameplay/blackstone_canal.h:105` | Landmark step 4 | Unconditional `COMPANION: "Under our feet the whole time."` when solo |
| 27 | `gameplay/green_hill_park.h:103` | Landmark step 4 | Unconditional `COMPANION: "Same park next time..."` when solo |
| 28 | `gameplay/hurricane_bettys_exterior.h:82` | Landmark step 4 | Unconditional `COMPANION: "One bowl. Let's see..."` when solo |
| 29 | `gameplay/hurricane_bettys_interior.h:84` | Landmark step 4 | Unconditional `COMPANION: "Same stool next time..."` when solo |
| 30 | `gameplay/mechanics_hall.h:102` | Landmark step 4 | Unconditional `COMPANION: "Same hall next time..."` when solo |
| 31 | `gameplay/miss_ramen_exterior.h:81` | Landmark step 4 | Unconditional `COMPANION: "Then let's eat. The outside has told us..."` when solo |
| 32 | `gameplay/miss_ramen_interior.h:196` | Landmark step 4 | Unconditional `COMPANION: "Same stool next time. It is ours now."` when solo |
| 33 | `gameplay/totality_wall.h:80` | Landmark step 4 | Unconditional `COMPANION: "Same wall next time..."` when solo |
| 34 | `gameplay/turtle_boy.h:61` | Landmark step 4 | Unconditional `COMPANION: "We've been standing here..."` when solo |
| 35 | `gameplay/union_station.h:94` | Landmark step 4 | Unconditional `COMPANION: "Same station next time..."` when solo |
| 36 | `gameplay/worcester_common.h:91` | Landmark step 4 | Unconditional `COMPANION: "Same green next time..."` when solo |
| 37 | `app/src/main/java/.../ControllerActivity.java:90,241` | Lobby heading | `"Gather your party"` even when 1 pad is connected |
| 38 | `app/src/main/java/.../GameActivity.java:2118` | Downed prompt | `"Hold <Confirm> near a downed teammate to revive."` (verify solo reachability) |

**NPC TPU Brain 512-line bank (`npc_tpu_brain_vocab.h`):**
- Only 3 raw matches (`vocab[34]` Geno `"Everyone else"`, `vocab[72]` `"shortcut everyone takes"`, `vocab[178]` `"cable tray holds it all together"`). **All 3 are 3rd-person world idioms, not player-party group address.** Still, Phase 1 will add a `partyAgreement` classifier/test on `npc_tpu_brain_vocab.h` so no future bank entry can slip past count-1 gating.

---

## 5. Device Baseline Capture (Pixel 10 Pro XL, `0.1.68-forgemorph`, 1 virtual HID pad)

Captured on 2026-12-06 (app data backed up first to `ramen-device-backups/pre-play-solo-2026-12-06.tar`; focus guard active; returned to HOME afterward). Screenshots live in `docs/validation/hardware/2026-12-06-solo-baseline/`:

- `01-lobby.png`: Solo lobby with 1 pad (`Player 1: Ready`, `Player 2..12: Press X to join`) displays `"Gather your party"`.
- `02-arrival-0..2.png`, `03-inside-market.png`: Arrival pages and Market hall entry with June (P1) alone. Note: P1 spawns at `(-1.8, 3.5)` outside the Market, left of the center doorway (`|x| < 1.2`).
- `04-opening-line-0..8.png`:
  - `04-opening-line-1.png`: displays `"WORCESTER PUBLIC MARKET: Your party lines up at a ramen counter inside the market."` with only June standing at the counter.
  - `04-opening-line-4.png`: displays `Cook: "You all look hungry. Make that two ajitama."` with only June present.
- `05-opening-fight-start.png`, `06-opening-fight-mid.png`: Opening Golden Chicken fight (Phase I, 600 HP solo); the virtual pad fighter dropped to 10 HP within seconds and wiped without revive margin.
