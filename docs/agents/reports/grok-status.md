# Grok Bot status: RT-004b restaurant interaction audit

- **Date:** 2026-11-11, about 07:00 EST (America/New_York)
- **Agent:** Grok Bot (second engineering agent)
- **Repo / ref audited:** `PaulinoTech1/Ramen-Time` at `main` = **`ccac6ecfbf687d237f8cfc31c8d1179bc8b46879`** ("D7 resolved: remove the Canal districtLook blue marks that overlapped the scene inlay", 2026-11-10 18:57 EST)
- **Task picked:** **RT-004b (fallback): restaurant interaction audit.** The conversation-trap fix is **not on main** (see §2).
- **Build/test status:** **I did not run any build or test.** Every finding below comes from reading the source. I have no runtime measurements.
- **Mode:** read-only. Nothing was pushed, committed, or written to GitHub. Muse's clone and the coordinator trees were not touched.

---

## 1. How the source was obtained (reproducibility)

1. I used the GitHub MCP (`user-GitHub-xai`): `list_commits(sha=main)` showed HEAD = `ccac6ecf…`. `get_file_contents` / `get_repository_tree` at `sha=ccac6ecf…` read the root, `gameplay/`, and `docs/` listings plus 15 files.
2. The MCP gateway cuts results off at about 20 KB, so `session.h` (138 KB), `world.h` (62 KB), `cooking.h`, `GameActivity.java`, and `CMakeLists.txt` came back truncated. To get full files, I ran a **read-only shallow clone of `main`** on Boss's PC (PS5killer), using its existing git credential, into `%TEMP%\grok-ramen-ccac6ecf`. I ran `git archive HEAD` to make `%TEMP%\grok-ramen-ccac6ecf.tar` and copied that tar to the Grok box. The clone's `HEAD` = `ccac6ecfbf687d237f8cfc31c8d1179bc8b46879`.
3. **Integrity check:** `git hash-object` on the extracted files matches the blob SHAs the GitHub API returned for all 15 MCP-read files: `restaurant.h` e4c8db7d, `session.h` 5f18e00f, `GameActivity.java` 21f07d81, `CMakeLists.txt` e9781feb, `world.h` aeebea76, `cooking.h` 4dc4816b, `bowl_builder.h` c9e28f9c, `customer.h` c9b14605, `conversations.h` 649e0681, `restaurant_quest.h` 2fec32f3, `miss_ramen_exterior.h` e76b5874, `miss_ramen_interior.h` a03fb274, `hurricane_bettys_exterior.h` a6fd9a9d, `hurricane_bettys_interior.h` e8aa2a86, `app/build.gradle.kts` ef7793ca.
4. **Local mirror:** the full `ccac6ecf` tree is at `/workspace/ramen-time-grok/` on the Grok box, with the same relative paths. The audited SHA is recorded in `.grok-audited-sha`. All line numbers below refer to this SHA.
5. Separately, Boss's local Android Studio project (`C:\Users\PS5Killer\AndroidStudioProjects\Ramen Time`, local commit `2b8ba72`) is **not** the same tree. For example, its `restaurant.h` blob is dd92e66f, not e4c8db7d. I did not use it for the audit.

Commands run on the box (excerpt): `grep -c 'add_test' CMakeLists.txt` → 170; `ls gameplay/*.h | wc -l` → 100; `ls gameplay/bosses | wc -l` → 22; `ls gameplay/scenes | wc -l` → 10; `ls tests | wc -l` → 291; `grep -o 'check(' tests/counter_input_tests.cpp | wc -l` → 18; plus many `grep -n` / `sed -n` reads of the files cited below.

---

## 2. State verification and discrepancies with the onboarding document

| Claim in onboarding | Actual at `ccac6ecf` | Status |
|---|---|---|
| `.github-sync.json` exists with base_commit ccac6ecf… | **Not on main.** The repo root holds only `.gitignore, CMakeLists.txt, LICENSE, README.md, app, build.gradle.kts, config, controller-diagnostics, docs, gameplay, gradle, gradlew(.bat), settings.gradle.kts, tests, tools`. The file may exist in Muse's VM clone, which I cannot see. | DISCREPANCY (or local-only) |
| Main = ccac6ecf | Confirmed. `git ls-remote` gives `ccac6ecf… refs/heads/main` at about 06:55 EST. | OK |
| GameActivity has a DODGE/BACK touch button (pending[6]=1) | **No.** The only touch writes to `pending[6]` are the QTE prompt (`GameActivity.java:548`). Touch "Back" is `menuTouch(2)` → `counterBackRequested` (`:28`). | Fix not on main |
| `Session::backToCounter()` closes cooking/builder/festival/challenge (`session.h:1057`) | **No.** `session.h:1057-1064` closes only cat, customer, and story, and returns false otherwise. | Fix not on main |
| `tests/counter_input_tests.cpp` exists (23 checks) | **Exists on main, with 18 `check(` calls** (blob 5d0bf07b). It is the older test: it covers backToCounter for cat, customer, and story only. | Pre-existing file; the 23-check version is not on main |
| `Restaurant::step` dodge exit around `restaurant.h:119`, min 20 ticks | **No dodge exit.** Line 119 is the confirm edge computation. `kCounterMinTicks=20` (`:25`) gates only confirm (`:125`). `Restaurant::step` never reads `Input::dodge`. | Fix not on main |
| docs/agents/{COORDINATION,PROJECT_STATE,ASSUMPTIONS,DECISIONS,BLOCKERS}.md | **None exist on main.** There is no `docs/agents/`. | DISCREPANCY |
| tasks/backlog.yaml, reports/agents/, handoffs/ | **None exist on main.** So there is no `handoffs/muse-to-grok.md` or `tasks/backlog.yaml` to read. | DISCREPANCY |
| docs/automation/muse-week/ | **Does not exist on main.** | DISCREPANCY |
| CMakeLists.txt has 170 add_test | 170 | OK |
| tests/ has 291 entries | 291 | OK |
| gameplay/ has 102 headers | **100** `gameplay/*.h` | DISCREPANCY (−2) |
| gameplay/bosses 22, gameplay/scenes 10 | 22, 10 | OK |
| app/build.gradle.kts versionCode 20 / versionName 0.1.20, applicationId com.ramentime.controllers, namespace com.ramentime.game | Confirmed (`app/build.gradle.kts:6,10,13,14`) | OK |
| "All modals close on Input.dodge" | **False for some modals.** Cooking (`cooking.h:272`), builder (`bowl_builder.h:97`), pressure challenge (`pressure_challenge.h:87`), and customer (`customer.h:70`) close on dodge. **Festival (`festival.h:57-96`), the cat menu (`cats.h` stepMenu), the story/Narrative (`narrative.h:64`), and the counter itself (`restaurant.h:112-133`) do not read `dodge`.** Cat and story close only through the Java `backToCounter()` path. | DISCREPANCY |
| Save record list "RTMEAL 1 …" | `saveMealState` writes **RTMEAL 2** and loads v1 or v2 (`restaurant.h:194,201`). The comment at `restaurant.h:180` still says RTMEAL 1. The list also leaves out records that exist on main, including **RTMISSRAMEN 1, RTMISSIN 1, RTBETTYS 1, RTBETTIN 1** (Miss Ramen / Betty's) and RTSBNPC, RTHISTEGG. | DISCREPANCY (list incomplete/stale) |
| Session comment says the pressure challenge cannot be closed with dodge | `session.h:745` says "Dodge does not close it", but `pressure_challenge.h:87` closes on dodge and `session.h:753-756` documents a dodge-close path. The comments contradict each other. | Internal inconsistency |

**Conclusion:** the conversation-trap fix has not reached main, so I ran the **fallback task RT-004b**.

---

## 3. Restaurant choice

- **(a) Steam Lantern counter** (`kCounterName`, `restaurant.h:34`) at the Worcester Public Market.
- **(b) Miss Ramen** (Southbridge Street, west, `world.h:97`). Why: Miss Ramen is a ramen shop. It has a named cook NPC (June, Southbridge locals) and an in-fiction menu (#812 / Showroom Special / Blue Pillar, `miss_ramen_interior.h:75`). Hurricane Betty's is wired exactly the same way (same session routing pattern at `session.h:1880-1889`, and an interior state machine that is line-for-line equivalent), and by design it does not sell ramen (`hurricane_bettys_interior.h:1-18`). Neither is more fully wired than the other. **Every Miss Ramen finding below also applies to Betty's**, and I list Betty's line numbers next to them.

---

## 4. Per-step audit: (a) Steam Lantern counter

Input glossary from the code: `Input{x,z,aimX,aimZ,fire,connected,dodge,charge,cancel,interact,collect,guard}` (`arena.h:26`). JNI mapping (`native.cpp:749`): raw[+4] = fire, +6 = dodge, +8 = cancel, +9 = interact, and collect comes from `collectMask`. Controller bindings (`Controllers.java:27-28`): Confirm = BUTTON_A (Cross, `docs/controllers.md:15`) → `interacting[p]` → interact (`GameActivity.java:752,611`); Throw = R1 → fire (`:772`); Dodge = BUTTON_B (Circle); Collect = BUTTON_X (HUD calls it "Square pickup at piles", `:1069`); Explore = L2. Touch input is P1 only and goes to fire (`:33,495,556`), left-half movement (`:557-561`), collect (`:494`), and `menuTouch` nav/back/shortcuts (`:26-35`). **Touch never sets interact.**

| Step | What the code does | Refs |
|---|---|---|
| **Approach** | Two routes: (1) **Exploring the Market.** Collect (Square / touch "PICK UP EGGS") anywhere in the Market area calls `openCounter()`. It is not proximity-based. The Market HUD says "Square / RAMEN COUNTER: return to restaurant." (2) **Post-fight arena screen.** Collect calls `openCounter()`. The touch "RAMEN COUNTER" button also calls `openCounter()`. | `session.h:1974-1975`, `:2021`; `world.h:725`; `GameActivity.java:498,968` |
| **Enter** | `openCounter()` is refused while the soy shop, builder, fortune, or chat is open, before the fight ends, or when exploring anywhere other than the Market. If the party is exploring, `world.returnMarket()` ends exploration (`exploring=false`). `meal.open()` resets cursors and `requireRelease()`. Each open also fires the CounterVisit story event, one tasting ingredient per player, the hospital/Solo Bowl day observation, and story sync. | `session.h:1167-1186`; `restaurant.h:77`; `world.h:303` |
| **Talk** | Cursor action 13 "Talk to Mabel" → `CounterAction::Talk` → `customer.openTalk()`. The customer modal consumes frames, and dodge closes it. Controller Circle reaches it only through Java `counterBackRequested` → `backToCounter()`, which closes customer. Touch uses Back (menuTouch 2). Story beats (Narrative) and the cat (Circle / MARKET CAT) also sit on the counter. | `restaurant.h:100`; `session.h:2009,1372-1381,1057-1064`; `customer.h:69-70`; `GameActivity.java:28,773,973` |
| **Menu** | 16 cursor actions per player (`kCounterActions=2*5+6`). Vertical stick or D-pad with edge nav, per-player cursors, and confirm = interact or fire. Confirm is ignored for 20 ticks after open. The HUD text comes from the `restaurantText` JNI, which shows the cat, customer, festival, or story text in that priority order and otherwise the menu. | `restaurant.h:35-37,112-133`; `native.cpp:1053-1054`; `GameActivity.java:1034-1045` |
| **Order** | Actions 0-4 → `order()`. Checks tray capacity 6 and tickets, then deducts. Antidote is action 15 (2 tickets, max 6). | `restaurant.h:55-61,102-107` |
| **Prepare** | Action 12 "Cook a bowl" → `cooking.openCooking(...)` on top of the open counter. It runs 5 stages (Broth → Noodles → Heat → Tare → Assembly → Done), dodge closes it, and Done + confirm serves Mabel if her order is active. Story quests (restaurant / competition / late-night) and the Festival can also open cooking. | `session.h:2011-2018,1352-1366,1991-2005`; `cooking.h:244-318` |
| **Consume** | Actions 5-9 → `eat()` adds fullness, blocked at ≥90. Fullness tier sets **the next fight's** starting HP and eggs (`applyHunger`). Fullness decays only during active fights. **A bowl from the cooking modal is never eaten.** `grantCookingRewards` gives XP and stats only, with no tray item or fullness. | `restaurant.h:62-68,50-53,80-94`; `session.h` `grantCookingRewards` |
| **Leave** | Action 11 "Leave the counter" → `counterOpen=false`, `story.close()`, `progress.requireRelease()`. The player lands on the **post-fight arena results screen, not the Market floor they walked in from**. There, Cross = `startHungryFight` (Golden Chicken rematch) and Square = reopen the counter. Alternatively, L2 Explore → `beginExploration()` closes the counter and enters the world. Action 10 "Fight Again" closes the counter and starts the rematch. | `restaurant.h:98,131`; `session.h:2007-2008,2021-2025,1149`; `GameActivity.java:1067` |
| **Return** | Re-open via Collect or RAMEN COUNTER. Each open re-runs the per-visit effects (tasting grant, hospital day, story visit counter). Save/restore: `RTMEAL 2` persists `counterOpen`, `fightRewarded`, diners (fullness, tickets, decay, tray, antidotes). Restoring with open=1 re-calls `open()`. Cooking, festival, and challenge modal state is transient. | `restaurant.h:188-213`; `session.h:1110,1167-1186` |

## 5. Per-step audit: (b) Miss Ramen (Betty's is the same)

| Step | What the code does | Refs |
|---|---|---|
| **Approach** | Travel to Southbridge Street. West gate from Kelley Square: arrivals spawn at x=-5, z∈{-0.6,-0.2,0.2,0.6}, so P1 and P2 arrive already inside the diner's radius-2 trigger. The world HUD says "Square to examine it" or, once open, "Square to enter Miss Ramen." | `world.h:54,97,630-650,742`; `miss_ramen_exterior.h:41-45` |
| **Enter** | Session interaction routing runs only on **`in[i].interact`** (controller Cross/Confirm). The Miss Ramen branch runs before the Totality wall, Betty's, eggs, locals, and NPCs. Until `missRamen.sequenceComplete`, each press examines one exterior beat (5 beats), and the 5th press sets `sequenceComplete`. After that, each press calls `missInterior.interact()`. There is **no teleport and no area change**: the party stays on the street, and "inside" is a 240-tick text beat. While the beat is active, `inInterior()` is true, which suppresses weather. **The branch has no `!world.nearGate(i)` guard**, unlike the Totality wall (`:1869`) and other landmarks. | `session.h:1509-1512,1852-1861,1115`; `miss_ramen_interior.h:51-62` (Betty's: `session.h:1880-1889`, `hurricane_bettys_interior.h:54-65`) |
| **Talk** | Interior beat 2 is a hard-coded companion line. June (the Miss Ramen cook) is a separate Southbridge local, reached by pressing Cross near her (-2.5,-2), and is not tied to the interior. No conversation modal. | `miss_ramen_interior.h:76-78`; `tests/southbridge_npcs_tests.cpp:127-129` |
| **Menu** | Beat 1 is text naming 3 bowls. **There is no menu data structure, cursor, or selection.** | `miss_ramen_interior.h:75` |
| **Order** | Beat 3: "One #812, please." Text only. **No tickets spent, no tray, no Diner/`Restaurant` interaction.** | `miss_ramen_interior.h:79` |
| **Prepare** | None. There is no cooking hook or customer. | — |
| **Consume** | Beat 4: "Empty bowl…" Text only. **Fullness and hunger tier are unchanged.** | `miss_ramen_interior.h:80` |
| **Leave** | No explicit leave. `active` clears after 240 ticks (`stepInteraction`). The player can walk away mid-beat, and the text and weather suppression persist until the timer runs out. Further presses in the same visit repeat beat 4 ("step back outside"). | `miss_ramen_interior.h:55,63-66`; `session.h:1451` |
| **Return** | The beat counter resets only when `world.visits[7]` changes (re-travel into Southbridge). Save: RTMISSRAMEN 1 / RTMISSIN 1 persist position, counts, `sequenceComplete`, and lastVisit, and are wired through JNI and Java (`GameActivity.java:136-138,346-347,815-817,1168`; `native.cpp:1364-1376`). **`missInterior.sequenceComplete` is persisted but nothing reads it.** Only the exterior's flag feeds the historical map (`session.h:873`). | `miss_ramen_interior.h:92-111` |

---

## 6. Issues by severity

The mechanism is stated for each. "Controller" means a DualSense mapped as in `Controllers.java`.

### Critical
None. Every modal I traced has at least one exit path, though some exits are unusable or obscure (see High).

### High
- **H1. Circle cannot leave counter-hosted modals (cooking, pressure challenge, festival). It opens the cat menu underneath instead.** Mechanism: `GameActivity.java:773` routes controller Dodge on `inSoy` first, then on `inCounter` (`snapshot[50] = meal.counterOpen`, `native.cpp:951`). Cooking, challenge, festival, and builder all keep `meal.counterOpen` true. `counterPanel()` returns 1 or 5 for them (`session.h:1049-1056`), so Dodge sets `openCatRequested`, `pending[6]` is never set, and the native dodge closers (`cooking.h:272`, `pressure_challenge.h:87`, `bowl_builder.h:97`) never fire. `openCat()` (`session.h:1156`) checks builder and customer but **not cooking, challenge, or festival**, so `cat.menuOpen` becomes true underneath. Cooking can be left only by finishing the bowl. The challenge can be left only by succeeding (it re-opens on every counter visit while pending, `session.h:1403`). The builder can be left via the BOWL BUILDER toggle or the pause-menu entry. This is the "conversation trap" Muse is fixing. Note that the root cause is in the **Java dispatch**, not only in `backToCounter()`.
  *Repro (static):* open the counter → Cook → press Circle. Cooking stays open and the cat menu opens under it. Finish the bowl and the cat menu appears.
- **H2. Festival plus Circle shows the cat menu while input drives the hidden festival.** Mechanism: same Dodge path as H1 → `cat.open()` succeeds once the stray has arrived (`cats.h:82-85`). `restaurantText` gives the cat text priority (`native.cpp:1054`) and the title becomes "Market cat" (`MenuControls.java:11-12`), but `Session::step` handles `festival.open()` (`session.h:1382-1400`) before the counter/cat block (`:1981-1983`). Stick and Cross presses move and confirm festival choices the player cannot see, which can start a Competition cook. A second Circle closes the cat (panel 2 → `backToCounter`).
- **H3. Touch-only players cannot interact with anything in the world, including entering Miss Ramen or Betty's.** Mechanism: world interaction routing requires `in[i].interact` (`session.h:1510`), and only the controller Confirm key sets `interacting[p]` → raw[+9] (`GameActivity.java:752,611`). The touch "INTERACT" button and right-half tap set `pending[4]` (fire) (`:495,556`). Gate travel still works because `world.step` takes interact or fire (`world.h:685`). This affects every landmark, NPC talk, Broth Walker, and regional-boss trigger. *Product question:* is touch-only play a supported mode? If not, this is Medium.
- **H4. The Perfect Pressure rewards can be lost permanently across a restart.** Mechanism: quest 7 completes when the choice is made (`story_quests.h:250-256`). The Pressure Extraction, Forged Iron Bowl, and pressure_broth rewards are granted only on challenge success (`session.h:1348`). `pressureChallengePending` (`session.h:752`) is not in any save record (grep finds no save/load use). If the process dies between the choice and success, the challenge never reopens. The fix must not add a save record without Boss's word. One option: on load, derive "pending" from quest 7 being complete while `forged_iron` or `pressure_extraction` is unowned.

### Medium
- **M1. Button labels say "Square" for world interactions, but the code needs Cross.** Mechanism: world HUD and landmark texts say "Square to enter Miss Ramen" or "Square to step inside" (`world.h:742`), while routing uses interact = Confirm = BUTTON_A = Cross (`docs/controllers.md:15`; `GameActivity.java:752`). The same HUD labels Square as "pickup at piles" (= Collect, `GameActivity.java:1069`), and Collect does nothing on Southbridge (`session.h:1974` is Market-only). Code comments and tests also use "Square" for interact (`tests/southbridge_npcs_tests.cpp:141`). The physical mapping is marked "unverified" (`Controllers.java:21`), so this **needs a device check**.
- **M2. Leaving the counter does not return the party to where it came from.** Mechanism: `openCounter()` calls `world.returnMarket()`, which ends exploration (`session.h:1167`, `world.h:303`). Leave then drops the party on the post-fight results screen, where the next Cross press starts a Golden Chicken rematch with the current hunger (`session.h:2022-2025`). `progress.requireRelease()` (`:2007`) blocks only the same held press.
- **M3. `beginExploration()` does not check cooking or the challenge.** Mechanism: the guard at `session.h:1149` checks festival but not `cooking.open` or `challenge.open`. L2 during cooking or the challenge closes the counter and enters the world while the modal is still open and still consuming frames (`:1342-1366` run before `world.exploring`). Side effect: Circle now works (inCounter is false), which is an accidental escape hatch. Same root cause as H1: the modal guard lists are maintained by hand in many places (`openSoy`, `openBowlBuilder`, `openCat`, `openCounter`, `beginExploration`, `exploreRefusalReason`, `restUntilMorning`, `backToCounter`) and none of them agree. `restUntilMorning` (`:1163`) is the only complete list.
- **M4. The second restaurant is a 5-beat text sequence, not a restaurant loop.** No menu, order, ticket, tray, fullness, or cooking hooks (`miss_ramen_interior.h:33-82`; Betty's is the same). This matches the onboarding note "second restaurant not completed." It is listed here so the scope is explicit, not as a regression.

### Low
- **L1. Miss Ramen and Betty's branches have no gate guard.** Mechanism: no `!world.nearGate(i)` at `session.h:1852` / `:1880`. At (-6,-0.5), a player is inside both the west-gate radius 1 (-6.5,0) and the diner radius 2 (-5,-2), so Cross examines the diner instead of travelling. R1 still travels. The Betty's east gate mirrors this. Other landmarks already have this guard ("M2 gate rule").
- **L2. The companion line hard-codes "PLAYER 2".** Mechanism: `miss_ramen_interior.h:77`, `hurricane_bettys_interior.h:80` (and the exterior equivalents) print "PLAYER 2:" whenever any other player is present. If P2 starts the beat, the text reads "PLAYER 2 … PLAYER 2 …".
- **L3. Interior weather suppression is tied to the 240-tick text timer.** Mechanism: `inInterior()` (`session.h:1115`) uses `missInterior.active`, so rain stops for 4 s while the party stands on the street, including after they walk away. Scooters are not dismounted on "entering", unlike Technocopia (`world.h` `enterTechnocopiaLobby`).
- **L4. `missInterior.sequenceComplete` / `bettysInterior.sequenceComplete` are persisted but nothing reads them** (data not wired).
- **L5. Repeated counter opens advance per-visit systems.** Mechanism: each `openCounter()` grants a tasting ingredient, counts a hospital/Solo Bowl "day", and bumps story visits (`session.h:1167-1186`). Leave → Square → repeat lets a player farm these. Whether that is intended is a design question.
- **L6. The HUD tells the player to press L2 while L2 is refused during the festival.** Mechanism: `exploreRefusalReason()` (`session.h:1123-1135`) has no festival entry, but `beginExploration()` refuses on `festival.open()`. The reason is empty, so the HUD shows "Press L2 to leave the market." (`GameActivity.java:1043`) while L2 is refused with no explanation.
- **L7. Stale or contradictory comments:** `restaurant.h:180` (RTMEAL 1 vs v2), `session.h:745` vs `pressure_challenge.h:87` (dodge closes the challenge), and the `miss_ramen_exterior` test banner "entry not wired (M4)" (`tests/miss_ramen_exterior_tests.cpp:80`), even though entry is wired and tested (`tests/session_integration_tests.cpp:111-128`).

### Adjacent-system note (same root cause)
H1 and M3 come from one design pattern: modals stacked on an open counter, plus hand-maintained guard lists. In Java, `inCounter` is true for **any** modal stacked on the counter. In C++, `counterPanel()` knows only cat, story, customer, and pending story. Anything new stacked on the counter will inherit the trap: restaurant-quest cooking (`:1991`), competition cooking (`:2000`), and festival cooking (`:1392`) already do. Late-night cooking (`:1436-1440`) opens with the counter **closed**, so Circle reaches it and it is **not** trapped. Suggested direction, for Muse to decide: one `Session::topModal()` used by `counterPanel()`, `backToCounter()`, `openCat()`, `beginExploration()`, and the JNI snapshot, so Java dispatches Dodge from a single source of truth.

### Test-coverage gaps observed (static)
- No JVM or Java test covers `GameActivity` Dodge dispatch (`:773`). That is where H1 and H2 live, and host C++ tests cannot catch them.
- `counter_input_tests.cpp` covers `backToCounter` for cat, customer, and story only (18 checks).
- No test drives interaction from touch input (fire only) in the world.
- No save round-trip test covers the quest-7 pending challenge (H4).

---

## 7. What I checked / what I did not check

**Checked (static reading at `ccac6ecf`):** `restaurant.h` (all of it); `session.h` step routing (`1311-1470`, `1505-2073`), counter/modal guards (`1015-1186`), q7 challenge (`1215-1230`, `743-756`); `world.h` areas, gates, travel, Southbridge text; `miss_ramen_{exterior,interior}.h`; `hurricane_bettys_{exterior,interior}.h`; `cooking.h` step/heat; `festival.h` step; `pressure_challenge.h` step; `bowl_builder.h` dodge; `customer.h` step; `cats.h` open; `GameActivity.java` input, touch, dispatch, and HUD paths; `native.cpp` frame input mapping, snapshot[50], restaurantText, backToCounter JNI, Miss/Betty save JNI; `Controllers.java` bindings; `docs/controllers.md` mapping notes; the relevant tests listed above (by grep/read).

**Not checked:** any build, compile, or test run (none executed); runtime behaviour on the emulator or the Pixel; the physical DualSense keycode for Square/Cross on Android 17 (M1 depends on it); `vk_game.cpp`; rendering of the Southbridge scene; `Narrative`/story internals beyond the dodge grep; the `storyStep` choice flow beyond quest 7; whether quest 7 can be re-offered by any other path (H4 assumes it cannot, based on `story_quests.h:253` (choice is one-shot once `choices[q]!=0`)); Muse's in-progress fix (not on main, not visible to me); `.github-sync.json`, `docs/agents/`, `tasks/backlog.yaml`, `handoffs/muse-to-grok.md`, `docs/automation/muse-week/` (none exist on main).

## 8. Exact tool calls / commands
- MCP `user-GitHub-xai.list_commits {owner:PaulinoTech1, repo:Ramen-Time, sha:main, perPage:5}`
- MCP `user-GitHub-xai.get_file_contents` at `sha=ccac6ecf…` for `/`, `gameplay`, `docs`, plus the 15 files listed in §1
- MCP `user-GitHub-xai.get_repository_tree {tree_sha:ccac6ecf…, recursive:true, path_filter: gameplay/ | app/ | tests/}` (truncated by the gateway at 20 KB)
- PS5killer (PowerShell): `git ls-remote https://github.com/PaulinoTech1/Ramen-Time.git refs/heads/main` → `ccac6ecf…`; `git clone --depth 1 --branch main … %TEMP%\grok-ramen-ccac6ecf`; `git rev-parse HEAD` → `ccac6ecf…`; `git archive --format=tar -o %TEMP%\grok-ramen-ccac6ecf.tar HEAD` (8,888,320 bytes)
- CopyToBox → `/workspace/grok-ramen-ccac6ecf.tar`; `tar -xf` into `/workspace/ramen-time-grok`; `git hash-object` verification (15/15 MATCH)
- Box: `grep`/`sed`/`ls`/`wc` reads as cited
