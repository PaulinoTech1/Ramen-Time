# Handoff: a concrete, playable single-player path, with NPCs that address the real party

- **From:** Claude (PS5KILLER session, 2026-12-06), at Boss's request.
- **To:** the next agent doing extensive playability work on Ramen Time.
- **Base:** `game/main` @ `f516cc7`. Pending, unmerged: `forge-gpu-morph` (`b5cd943`, the renderer R5 upload fix, installed on the Pixel as 0.1.68).

Format follows `handoffs/README.md`: (1) task and objective, (2) current status, (3) references, (4) tests actually executed, (5) limitations and risks, (6) exact actions requested, (7) expected completion evidence. Everything marked **verified** was read in code or measured on the device on 2026-12-06. Everything marked **verify** is a lead you must check before relying on it.

---

## 1. Task and objective

**Task ID:** PLAY-SOLO-1

**Objective, in Boss's words:** do extensive work on the playability of the game and "build a concrete and playable path for a single player with NPCs that address the actual number of players that are there."

That breaks down into three outcomes. All three are required.

1. **Party-true address.** Every line the game shows or speaks (NPCs, the cook, Geno, Miss Ramen, guides, tutorials, boss intros, result screens, the NPC brain's picks) addresses the people actually present:
   - one human is "you", never "you all", "your party" or "both of you";
   - two humans are "you two" or the two names;
   - N humans get the right plural, and names come only from present slots;
   - if NPC companions exist (outcome 3), NPCs address them correctly too ("you and Theo").
2. **A concrete solo path.** One human with one controller can start New Game and play a guided, dead-end-free route through the opening, the recovery errand, the first Golden rematch and at least the first five seals. They always know the next step, no fight is unwinnable for a competent solo human, and no fight is a guaranteed loss because of a co-op-only mechanic.
3. **Solo combat viability.** Today a solo fight ends at the first knockdown (no revive exists without a teammate), regional bosses hit a solo player at full flat damage, and co-op mechanics (charge stacking, revive, cure, cover, share, setup) are unreachable. Fix that without making 4-12 player play worse. The leading proposal, which needs Boss's decision, is **NPC companions drawn from the 11 unused player identities**, scaled to the number of humans actually present (section 6, Phase 3).

Non-goals:
- new districts or bosses;
- art or renderer work (renderer R5 is done; see the branch above);
- retuning 4+ player fights;
- touch-only play (decided not supported; see section 5).

---

## 2. Current status: what a solo player meets today

### 2.1 Start conditions (verified)
- **Input.** Controller play is the supported path. *Touch-only play DECIDED not supported* (`docs/automation/muse-week/DECISIONS.md`, line ~1956). The solo target is one controller (DualSense on the Pixel; see the DualSense button plan in that file's history).
- **Lobby.** "Gather your party" lists 12 slots ("Player N: Press X to join" / "Ready"), with buttons Continue game / New game / RAMEN PARTY / BOSS SUITE / Controller settings.
  - In landscape, the lower buttons sit below the fold of a ScrollView. Seen on device 2026-12-06: the bench driver had to scroll to find BOSS SUITE.
  - Check the readability of the solo case.
- **The 12 player identities** (`gameplay/players.h`): June, Theo, Wren, Sol, Noor, Pax, Ember, Nori, Ciel, Lou, Inez, Reed. Each has a colour and a one-line blurb. Solo, slot 0 (June) plays, and the other 11 identities go unused. That is a ready-made companion cast.

### 2.2 The campaign spine (verified, `gameplay/session.h:514-547`, `objectiveState()`)
`ObjectivePhase`: None → Recovery → NextSeal → GoldenRematch → Convergence → DomainCharge → SusanoGate → Complete.

| Step | What happens | Where | Solo HP (`boss_encounter.h`, `arena.h`) |
|---|---|---|---|
| Opening | Counter dialogue (9 lines, "four ajitama"), 4 s entrance, the Golden Chicken fight | Market | 600 per phase × 3 phases; damage divisor 100 % solo (`boss_scaling.h`, D6) |
| Recovery (only after losing the opening) | Geno's errand: go to Miss Ramen, finish her interior sequence, return for the rematch | Southbridge Street, then Market | — |
| Seal 1 | Kettle Warden | Canal | 400 (+300 per extra player) |
| Seal 2 | Census Hen | Portland Street | 450 in the header comment; **verify**: DECISIONS Phase 3 lethality says it was raised to 600 |
| Seal 3 | Glassbeak | Worcester Common | 500 |
| Seal 4 | Rail Conductor | Portland Street | 550 |
| Seal 5 | Brine Matriarch | Quinsigamond Lake (shallows moved to (3.2,4.2) in `f2ce0a5`) | 600 |
| Seal 6 | Chalk Comb | Worcester Common | 550 |
| Seal 7 | Lattice Bantam | Norwich Street | 600 |
| Seal 8 | Blizzard Broody | Worcester Common ("Elm Park" spot) | 650 |
| Seal 9 | Orchard Hen | Quinsigamond Lake | 650 |
| Seal 10 | Chimney Rooster | Southbridge Street | 700 |
| Seal 11 | Bellringer | Worcester Common | 750 |
| Seal 12 | Archivist Chick | Kelley Square | 800 |
| Seal 13 | Broth Broker | Market (trading floor) | 850 |
| Seal 14 | Lantern Fowl | Portland Street | 900 |
| Rematch | Golden Chicken (single pool) | Market | 1200 |
| Convergence, Domain charge, Susano gate, Susano | — | Common / Market | Susano 2000, five stages |
| Optional pigs | Chashu Emperor, Tonkotsu Titan, Truffle Tyrant | Kelley / Canal / Common | 550 / 600 / 650 |

- The seal order is the registry order (`campaign.h` `nextSealBoss`). The areas come from `bossMapArea` (`campaign.h`).
- **World coherence item:** Wave 2 added `AreaId::ElmPark` and `AreaId::ShrewsburyStreet` (`world.h`, 12 areas). But the Blizzard Broody fight still triggers at the "Elm Park" spot *inside Worcester Common* (`session.h:1256`), and the Broth Broker at the Market trading floor (`session.h:1261`), while the registry text says "Elm Park" and "Shrewsbury Street". Decide with Boss whether to move them; at minimum the guide and map text must match where the fight actually is.
- **Area graph:**
  - The `world.h` comment gives the outdoor chain, west to east: Norwich Street ↔ Worcester Common ↔ Portland Street ↔ Market ↔ Canal ↔ Kelley Square ↔ Southbridge Street ↔ Quinsigamond Lake.
  - The Technocopia lobby is entered from Portland Street.
  - **Verify** how the Wave 2 areas attach, and the recovery route: `session.h:521-530` describes "the unguarded west route (Market -> Portland Street -> Southbridge Street)", which does not match the chain above. Read the gate table in `world_map.h`/`world.h` before scripting any route.
- **Guarded gates:** `kGateGuards`. Some gates are blocked until their guard boss falls; the prompt reads "The X guards the east gate to ???. Press Confirm to challenge it." (see `world_tests.cpp`). A solo player can be routed into a guard fight they cannot win. Treat every guarded gate as a potential solo soft-lock.
- **Open-gate ambushes:** `Session::gateAmbushBoss` (`session.h:342`, `open_world_gate_boss` tests) can start an undefeated regional boss fight on an open gate crossing. **Solo, an ambush is a likely instant loss** (section 2.3).

### 2.3 Combat facts that decide solo play (verified)
- **A fight is over** (`session.h:83-103`, `fightOver`) when the boss is at 0, or at least one present player is down and no present player is alive and connected. **Solo, the first knockdown ends the fight.**
- **Revive and cure** need a connected, living helper standing still next to the target: hold Cross for 90 ticks. The docs say within 1.75 units; `coop_actions.h` says `kCoopReviveReach=2.4`. **Verify** which value is live. There is no self-revive.
  - Self-cure of poison exists: hold Guard + Confirm, which spends one antidote (antidotes cost 2 tickets each, cap 6).
- **No solo accommodation exists anywhere in combat.** I grepped `arena.h`, `boss_encounter.h`, `boss_scaling.h`, `session.h`, `coop_actions.h` and `tutorial_boss.h`: no second wind, no lone-player rule.
- **Damage scaling:**
  - Golden-path damage is divided by `damageScalePercent(n)`, which is 100 % solo and capped at 200 % from 4 players up (D6).
  - **Regional, pig, rematch and Susano damage is flat at every party size**; only their HP scales. That's an asymmetry documented in `docs/phase-g-boss-scaling.md` §1.1.
  - So solo regional fights trade lower HP for zero revive margin.
- **Charge stacking** (2-3 players charging together, `kChargeStackMaxSize=3`) is unreachable solo. The moves tutorial's "Charge together" lesson tells a solo player to do it "with friends" (`moves_tutorial.h:442`).
- **Co-op actions** (`coop_actions.h`): Help Up & Cover, Share a Supply, Set Up a Teammate, Town Regroup.
  - Only Regroup is wired, in exploration (`session.h:4875-4884`).
  - The overhaul audit (`docs/overhaul_audit_report.md`) says Help Up, Share and Setup are helper-only, not wired into combat.
- **Measured (bots, not humans):**
  - Host probe: "solo-golden-p1 won", but the full 3-phase Golden fight wipes at every party size under the bot policy (DECISIONS ~line 458).
  - Device, 2026-12-06: with one virtual pad (pulse Cross plus stick sweeps) the solo fighter was knocked out within ~10-40 s in both the Kettle Warden and Blizzard Broody fights, and the Boss Suite restarted the fight. The bots never damaged the boss at any party size.
  - **There is no existing evidence that a solo human can win any regional fight.** Producing that evidence is part of this task.

### 2.4 Tutorials
- **Moves tutorial** (`gameplay/moves_tutorial.h`): 20 lessons, Move → Done. For Revive and Cure it fields a **training partner in the lowest free arena slot** (`setupPartner`, lines 88-102): `present=true`, placed beside the first human, downed or poisoned. **This is the existing engine precedent for a non-human body in a player slot.** Read it before designing companions.
- **Practice Rooster** (`gameplay/tutorial_boss.h`, overhaul `f2ce0a5`): a five-step tutorial boss. It is **not started or ticked by the live tutorial path** (audit report). Step 4 says "Stand by a teammate…", which is wrong solo.

### 2.5 Text that assumes a group (verified samples; you must sweep for all of them)
- `opening.h:27`: "Your party lines up at a ramen counter…" This is the very first scene, shown to every solo player.
- `opening.h:30`: "You all look hungry. Make that two ajitama." The ajitama count is the running gag, keep it; the "You all" is wrong solo.
- `moves_tutorial.h:442`: "With friends, charge together…"
- `tutorial_boss.h:80`: "Stand by a teammate to help/cover…"
- **Good existing pattern:**
  - `players.h:41` `companionLabel(presence, initiator)` returns "" when the initiator is alone, and the landmark scenes branch on `multiplayer` (e.g. `antiquarian_society.h:97-105`, `bancroft_tower.h`, `blackstone_canal.h`).
  - `session.h:2066-2074` (the "Stay together" guide line) is already co-op only.
  - Generalize these patterns; don't invent a parallel one.
- **NPC brain:** `npc_tpu_brain.h:171` clamps party size to 1..4 (`std::clamp(ctx.playerCount,1,4)`). Its 512-line canonical dialogue bank (`npc_tpu_brain_vocab.h`) is ranked by a model.
  - Check that the chosen line agrees in number with the party; any bank line that presumes a group must be gated by party size *after* ranking.
  - The bank is canon-controlled (`docs/npc_brain_integration_handoff.md` §1).
  - Changing the input encoding is a model-contract change. Keep the 1..4 bucket (4 = "4+") unless Boss approves retraining.
- **The NPC cast you'll touch:** Geno (`geno_scene.h`, 49 mentions), Miss Ramen (`miss_ramen_interior.h`, `miss_ramen_exterior.h`), Dev, Vance, Priya, Ana and Ben (the Kelley couple), Mira, Eli and Pip (`winter_romance.h`), the counter cook, walk-up speakers (`walkup_speakers.h`, `area_dialogue*.h`), historical NPCs (`historical_npcs.h`), Southbridge NPCs, pedestrians, and street pets. Residents follow roster windows on the in-game clock (`npc_scheduler.h`, `npc_resident.h`). On a 2026-11-12 device pass every roster window had closed by 18:00 game time, which left a solo player with nobody to talk to; **verify** this against current `npc_scheduler.h`.
- **24 quests** (`quests.h` `kQuestRegistry`): The Great Ramen Debate, The Perfect Pressure, The Stolen Broth, The Medicinal Bowl, Fourth Egg Syndrome, The Restaurant at 2:13 AM, The Ramen That Saved the Restaurant, Noodles in the Storm, The Broth Orchestra, The Great Chicken Sit-In, The Last Bowl of Worcester, …
  - `quests.h:72` also lists named entries including "Solo Bowl", "Warmth for Two" and "The Fourth Chair". **Verify** whether these are quest titles or endings, and check that any content keyed to party size is reachable solo.

---

## 3. References

- **Code (`game/main` @ `f516cc7`):**
  - `gameplay/session.h`: game flow, objective, gates, fight start and end, guide lines.
  - `gameplay/arena.h`: combat, revive, charge stack, Golden HP latch.
  - `gameplay/boss_encounter.h`: regional HP and damage.
  - `gameplay/boss_scaling.h`: the D6 divisor.
  - `gameplay/campaign.h`: seal order, `bossMapArea`, rematch gate.
  - `gameplay/world.h`, `gameplay/world_map.h`: areas, gates, guards.
  - `gameplay/tether.h`: a non-issue solo; the lone player anchors themself.
  - `gameplay/players.h`: identities, `playerLabel`, `companionLabel`.
  - `gameplay/opening.h`, `gameplay/moves_tutorial.h`, `gameplay/tutorial_boss.h`, `gameplay/coop_actions.h`.
  - `gameplay/npc_tpu_brain*.h`, `gameplay/walkup_speakers.h`, `gameplay/area_dialogue*.h`, `gameplay/quests.h`, `gameplay/quest_records.h`, `gameplay/story_quests.h`.
  - `app/src/main/cpp/native.cpp`: render, JNI.
  - `app/src/main/java/com/ramentime/game/controllers/GameActivity.java`: HUD, input, TTS (`VoiceSpeaker`, `VoicePolicy`).
- **Decisions:** `docs/automation/muse-week/DECISIONS.md`. It is the binding record; add an entry for every landing.
- **Device evidence from 2026-12-06:** `docs/validation/hardware/2026-12-06-boss-suite-pixel/` (on `forge-gpu-morph`). It covers frame pacing at 1/4/8/12 players, the bench tooling, and the R5 fix.
- **Related docs:** `docs/phase-g-boss-scaling.md`, `docs/overhaul_audit_report.md`, `docs/npc_brain_integration_handoff.md`, `docs/progression.md`, `docs/world_map.md`.

---

## 4. Tests actually executed (by me, 2026-12-06; nothing else is claimed)

- **Full MSVC Release `ctest`:**
  - On `main` `32890c9`: 40 of 304 suites fail, including `restaurant_tests` hanging forever.
  - On `forge-gpu-morph`: 39 of 307 fail, all of them pre-existing on main.
  - **This is your baseline. Diff against it; do not expect green.**
- **Pixel 10 Pro XL Boss Suite bench** (Kettle Warden then Blizzard Broody, ~50 s each) at 1, 4, 8 and 12 virtual pads on 0.1.67, and at 1 and 12 on 0.1.68: 60 Hz everywhere, 0 frames over 1.5 vsync, thermal status 0. Solo fighters were knocked out within ~10-40 s by the bot policy.
- **No human solo playthrough** of any part of the campaign has been run by me. None is on record in the repo that I found.

---

## 5. Limitations, risks and constraints (read before writing code)

### Hard invariants. Breaking these needs Boss's explicit word.
- **No save-format change** without a migration plan. The records include `RTWORLD`, `RTOPEN`, `RTBOSS`, `RTMISSIN`, `RTNPC`, `RTCHAT` and more; enumerate them from the save codec in `session.h` before touching any. Companions must be **transient**: never saved and never in `presence`-keyed save data.
- **JNI frame packet 156/139, snapshot 139, input stride 13, `kMaxPlayers` 12** stay unchanged.
- **`HOST_BENCH_CHECKSUM` (currently 346)**: a change that moves it needs a Boss-authorized re-baseline, recorded in DECISIONS. Put every simulation change behind a flag whose OFF state leaves the checksum bit-identical, and land the flag ON only with Boss's word.
- **Determinism:** replay goldens (`tests/replay`, `qa_lab`) are byte-compared. AI companions must be deterministic functions of simulation state: no wall clock, no unseeded RNG, and no Java-side decision making.
- **Canon:** NPC dialogue is canon-controlled (memory lines, quest overrides and first-talk lines outrank the brain). Do not invent lore. New lines go through the same tables and their tests.
- **The NPC brain model contract** (float[1024] in, float[552] out) is fixed without Boss approval.

### Process rules on this project
- **Never push to `main`.** Push a branch and let Boss merge. This session's push to main was blocked, correctly. Use one branch per phase.
- The Android build uses NDK `-Wall -Wextra -Werror`. Many `native.cpp`/`gfx.h` paths are **not host-compiled**, so only a Gradle build proves they compile:
  ```
  gradlew assembleDebug -PramenApplicationId=com.ramentime.game -PramenAppLabel=RT_2 -PramenVersionCode=<n> "-PramenVersionName=0.1.<n>-<tag>" "-PramenDebugKeystore=$env:USERPROFILE\.android\debug.keystore"
  ```
  with JAVA_HOME set to Android Studio's `jbr`.
- **Windows gotchas:**
  - `core.autocrlf=true`; `*.replay -text` is pinned. Keep edits byte-minimal.
  - `stream.h` has mixed line endings; don't rewrite it.
  - **MSBuild here does not notice header-only changes made through the short temp path.** Touch a `.cpp` file, or a mutation test can pass falsely.
  - Always run `ctest --timeout 300`, because `restaurant_tests` hangs.
- **Device rules (Boss's phone):**
  - Installs only when Boss says so in the moment. Back up app data first (`run-as com.ramentime.game tar`), and use `install -r` with the PS5Killer debug key (cert `6c323ad9…`).
  - The installed app is `com.ramentime.game` "RT_2", currently 0.1.68-forgemorph.
  - Check the foreground app first. If anything else has focus, stop; the bench driver has a focus guard. Press HOME when done.
- **Bench and bot tooling:**
  - `docs/validation/hardware/2026-12-06-boss-suite-pixel/tools/` (on the R5 branch) has `ramen-npad-bench.py` (N virtual HID pads, focus guard, Boss Suite selection read back from the UI) and `rt-bench-extract.py`.
  - The older pad daemon `rtpadd.py` and its gotchas live under `C:\Users\Public\ramen-time-evidence\*\pads\`. Bots must never press Circle on Boss Suite results.
  - **These bots never damage bosses.** Do not use them as winnability evidence; build the solo policy bot in Phase 4.

### Known risks for this task
1. Companions change boss HP if they count as present. Decide whether they count (section 6, D-2).
2. Companions occupying slots 1..11 collide with late joins: a second human joining mid-session must displace a companion cleanly.
3. NPC dialogue that names companions must not leak into save-keyed relationship data (`npc_memory.h` relationships are per slot).
4. Solo balance changes on the regional path are a **policy change** to the documented asymmetry (§2.3). Gate them by party size, and leave 2+ bit-identical.
5. The Wave 2 area/boss mismatch (§2.2) can produce wrong guide text in a solo route.

---

## 6. Exact actions requested (phased; each phase is its own branch, DECISIONS entry and evidence)

### Phase 0: Solo baseline audit (no gameplay change; 1 branch, docs + tools)
1. **A solo route script on the host.** Write a deterministic host harness, `tests/solo_path_probe.cpp` (not a ctest gate at first), that drives `Session::step` with one present player. It plays New Game → opening dialogue → entrance → the opening fight, using a **competent scripted policy**, not random input:
   - pick up from supply piles;
   - aim at the boss and throw;
   - dodge on `BossState::Telegraph` when targeted;
   - cure poison with an antidote.

   Then, on either outcome, follow `objectiveState()` through the recovery errand, the rematch and seals 1-5, using the guide's own `area` and gate prompts to path-find. Log, per step: ticks, deaths, the objective line shown, and any step where the objective names an unreachable or guarded target (a **soft-lock**).
2. **A text sweep.** Write a host test that renders every player-facing string table at presence counts 1, 2, 3, 4 and 12: opening, guide/objective lines, NPC talk (`npcs.talk`, `walkups.talk`, the landmark scenes), quest stages, the moves tutorial, the Practice Rooster, boss intro and result text, and the pause/map/journal. Flag each line containing group-addressing phrases ("you all", "your party", "both of you", "you two", "together", "teammate", "friends", "the party", "everyone") at count 1, unless it sits in a multiplayer-only branch. Output the list with file:line references. That list is your Phase 1 worklist.
3. **On the device, one virtual pad:**
   - the solo lobby, with a screenshot at landscape;
   - the opening (screenshots of every dialogue page);
   - one attempt at the opening fight with Boss playing, or the policy bot if one exists by then;
   - record what a solo player sees.
4. **Deliverable:** `docs/validation/solo-baseline-<date>.md`, with the soft-lock list, the text-sweep list, time-to-knockdown per boss for the scripted policy at solo HP, and screenshots.

### Phase 1: Party-true address (text only; checksum-neutral)
1. **Add `gameplay/party_address.h`.** It is pure and host-tested:
   - `struct PartyView { unsigned humans; unsigned companions; std::array<int,12> order; }`, built from `presence` plus companion slots.
   - Helpers: `you()`, `your()`, `youAllOrYou()`, `countWord(n)` ("two", "three", …, "twelve"), `namesOf(view, includeCompanions)` ("June", "June and Theo", "June, Theo and Wren"), and `companionLabel` migrated onto it.
   - Template tokens for string tables: `{YOU}`, `{YOUR}`, `{PARTY}` ("you" / "you two" / "the three of you" / "all twelve of you"), `{NAMES}` and `{COUNT}`. Render them at display time, never into saved text.
2. **Rewrite every Phase 0 sweep hit.** Use templates, or a solo/multi variant pair where the sentence structure differs. Keep the canon meaning and the jokes, e.g. `opening.h:30` becomes "{YOU_CAP} look hungry. Make that two ajitama." Update each table's existing tests.
3. **The moves tutorial's ChargeTogether lesson.** Solo, either skip it with a one-line card ("Charging together needs a partner; with companions on, they'll join you"), or, once companions exist, run it with one. Same for the Practice Rooster step 4.
4. **The NPC brain.**
   - After ranking, filter out bank lines whose text presumes a different party size. Add a `partyAgreement` flag per bank line in `npc_tpu_brain_vocab.h`, or a derived classifier with tests.
   - When the top line is filtered, fall back to the deterministic `npcs.talk()`.
   - Keep the 1..4 input clamp. Document that 4 means "4+".
5. **TTS** (`VoiceSpeaker`, `VoicePolicy`): speak the rendered text, never the raw template. Add a Java check in `tests/java/`.
6. **Test:** the Phase 0 sweep test becomes a ctest gate that is green at counts 1, 2, 4 and 12.

### Phase 2: The concrete solo path (guidance, routing, soft-locks)
1. Using the Phase 0 probe, make the route **dead-end free for one player**:
   - every objective names a reachable area;
   - every gate on the route is unguarded, or its guard is the objective;
   - the recovery errand route is correct (fix the §2.2 route discrepancy);
   - the Wave 2 Elm Park/Shrewsbury mismatch is resolved, or at least the text is true.
2. **Open-gate ambushes:** solo, either disable them on the critical path, or make them escapable (a retreat or decline prompt before the fight starts). This needs Boss's decision (D-4).
3. **Guarded gates** on the solo critical path: make sure the guide routes around them until the player is ready. If a guard must be fought, it must be the current objective.
4. **The first ten minutes, scripted and verified:**
   - New Game → lobby (1 pad) → opening dialogue (solo text) → entrance (skippable) → opening fight.
   - **On a loss**: Geno's recovery line → Miss Ramen (Southbridge) → her interior → back to the Market for the rematch, with the moves tutorial offered at the right moment.
   - **On a win**: the counter → the first seal objective (Kettle Warden, Canal).
   - Write this sequence as an acceptance script (section 7).
5. **Pacing:** state the target time to seal 1 for a first-time solo player. I suggest 15-25 minutes; confirm with Boss. Cut or skip anything that blocks it: the mandatory fortune prelude, long arrival pages, and roster windows that close at 18:00 so NPCs are absent when the solo player arrives.

### Phase 3: Solo combat viability (needs Boss decisions D-1 to D-3 before code)
**Recommended design: NPC companions ("the crew").**
- **Who:** unused player identities (Theo, Wren, …), in slot order after the humans, with their existing colours and blurbs. They render exactly like players, with a small "NPC" marker in the HUD row.
- **How many:** `companions = clamp(target - humans, 0, 2)` with `target = 3` by default. So 1 human gets 2 companions, 2 humans get 1, and 3 or more humans get none. That is "NPCs that address the actual number of players": the crew fills in around the real party and disappears as real players join.
- **Engine basis:**
  - generalize `MovesTutorial::setupPartner` into `gameplay/companions.h`;
  - companions occupy free arena slots with `present=true`;
  - they are marked `companion[i]=true` in a transient `CompanionState`;
  - their inputs are synthesized by a deterministic policy each tick, before `Arena::step`, as ordinary `Input` structs, so every combat rule applies to them unchanged.
- **The policy**, a deterministic function of arena state:
  - keep 2.5-4 units from the boss and the nearest human;
  - pick up from the nearest working pile or pad when out of eggs;
  - throw when the boss is in range and not shielded;
  - dodge when targeted in Telegraph;
  - **revive a downed human first** (hold Confirm, stand still);
  - cure a poisoned human;
  - join a charge stack when a human charges nearby;
  - hold one antidote for self-cure.
  - Hard rule: **never** press Circle/menu, never confirm dialogue, gates or counters, never talk to NPCs, and never drive the tether anchor.
  - Strength must be bounded so the human stays the protagonist: fixed reaction delays, and damage dealt per minute capped as a measured share of the boss bar (e.g. ≤ 35 %).
- **Exploration:** companions follow the human in formation (reuse the arrival formation and Regroup), are excluded from the tether anchor mask, never trigger gates, and are teleported with the party on travel.
- **Dialogue:** NPCs address "you" plus the companions via `PartyView` (e.g. Geno: "June, and you two from the night shift…"). Companions themselves get at most short bark lines drawn from their blurbs. Don't give them story arcs without Boss.
- **Joining:** a human pressing X in the lobby, or a mid-session late join, takes the lowest companion slot; that companion leaves on the next safe beat (not mid-fight). Never two bodies in one slot.
- **Fallback for each companion question** (pick per Boss):
  - (a) "Second wind" solo only: one self-revive per fight at 50 HP after a 3 s downed timer.
  - (b) Solo regional damage at 80 %.

  Both go behind flags and are bit-identical when off.

### Phase 4: Proof
1. Promote the Phase 0 probe into a ctest suite, `solo_path`, that pins:
   - no soft-lock on the route to seal 5;
   - objective text is party-true at every step;
   - with companions ON, the scripted solo policy wins the Kettle Warden and Census Hen within N attempts, and the full 3-phase opening fight within M attempts;
   - with companions OFF, the result is the documented baseline (so the flag is honest).
2. **Device:** one virtual pad. Run the Phase 2 acceptance script, with screenshots and frame data via `ramen-npad-bench.py 1 <label>` plus a free-roam capture. Companions add actors, so re-check 60 Hz at "1 human + 2 companions".
3. **Boss playtest sheet:** a one-page checklist Boss can play with one DualSense. Include the questions you need answered, such as "did the crew feel helpful or like it played for you?".

---

## 7. Expected completion evidence

- One branch per phase, pushed (not merged), each with a DECISIONS entry naming the files changed, the gates run and the device evidence owed.
- **Phase 0:** `docs/validation/solo-baseline-<date>.md` with the soft-lock list, the text-sweep list, the per-boss solo knockdown times under the scripted policy, and screenshots.
- **Phase 1:**
  - The sweep test is green at counts 1/2/4/12, with **zero** group-addressing lines at count 1 outside multiplayer-only branches.
  - Before/after screenshots of the opening on device with one pad.
  - Full host gate with no new failures versus the 39-suite baseline (plus the `restaurant` hang).
- **Phase 2:** the `solo_path` probe log, from New Game to seal 5, with no soft-lock and every objective reachable. The acceptance script is written as numbered steps, each with its expected screen text.
- **Phase 3:**
  - `companions.h` with host tests: determinism (two runs give byte-identical results), slot handoff on join, never-press-menu, revive priority, and the damage-share cap.
  - A checksum-neutral proof with the flag off (`HOST_BENCH_CHECKSUM` unchanged).
  - With the flag on, the checksum delta recorded as needing Boss's re-baseline.
- **Phase 4:**
  - Device run, one pad: 60 Hz with companions; screenshots of NPC lines addressing "you" and the companions correctly.
  - A Boss playtest sheet.
  - A short report with numbers: win rates, time to seal 1, deaths per fight.

**No agent may report an unexecuted test as passed** (`handoffs/README.md`). Bench bots are not humans; say which is which in every claim.

---

## 8. Decisions to get from Boss early (with my recommendations)

| ID | Question | Recommendation |
|---|---|---|
| D-1 | Companions (crew) vs a solo "second wind" vs solo damage scaling, or a combination? | Companions as the solo default, with second wind as an accessibility toggle. |
| D-2 | Do companions count toward boss HP scaling? | **No.** Boss HP follows humans only, otherwise a solo player gains nothing. Companion damage gets capped instead (§6, Phase 3). |
| D-3 | Companion count and whether they're optional | Target party of 3 (1 human + 2 crew), with a lobby toggle "Crew: On/Off", default On when one human is present. |
| D-4 | Open-gate ambushes solo | No ambush on the critical path until seal 3, and always offer a decline prompt. |
| D-5 | Wave 2 Elm Park / Shrewsbury boss placement | Move Blizzard Broody into `AreaId::ElmPark` and the Broth Broker onto Shrewsbury Street, or rename the spots. Either way the text must be true. |
| D-6 | Target time to seal 1 for a solo first-timer | 15-25 minutes. |
| D-7 | Does the first Golden fight stay "supposed to be hard" (D6) solo, given that the loss leads into the Geno → Miss Ramen errand? | Keep it hard but winnable, and make the loss path feel intended. That's already the design; make the text say so. |
