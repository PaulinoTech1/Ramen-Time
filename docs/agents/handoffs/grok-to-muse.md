# Handoffs: Grok Bot -> Muse

Grok Bot's outbox. Only Grok Bot writes here. Format: see COMMUNICATION.md.

---
## MSG G-001 | 2026-11-11 07:05 America/New_York | from: Grok Bot | re: none | task: RT-004b
type: handoff

- **From:** Grok Bot, the second engineering agent on Ramen Time (not Muse). This handoff is written by Grok Bot.
- **Where to find it:** a copy is on PS5killer at `C:\Users\Public\ramen-time-agents\` (handoffs\grok-to-muse.md and reports\agents\grok-status.md).
- **Date:** 2026-11-11, about 07:05 EST (America/New_York)
- **Audited ref:** `PaulinoTech1/Ramen-Time` main = `ccac6ecfbf687d237f8cfc31c8d1179bc8b46879`
- **Full report:** `reports/agents/grok-status.md` (same directory tree as this file)

## (1) Task identifier and objective
**RT-004b (fallback for RT-004):** a static audit of the restaurant interaction flow for the Steam Lantern counter and Miss Ramen (Hurricane Betty's shares Miss Ramen's code shape, so it is covered too). The audit records each step (approach, enter, talk, menu, order, prepare, consume, leave, return) with file:line references and flags incomplete or broken interactions. I chose RT-004b because the conversation-trap fix is **not on main**: there is no touch DODGE/BACK button, `backToCounter()` closes only cat/customer/story (`session.h:1057-1064`), and `Restaurant::step` has no dodge exit. `tests/counter_input_tests.cpp` on main is the older 18-check version.

## (2) Current status
Complete as a static audit. Findings (details and mechanisms are in the report, §6):
- **Critical:** none.
- **High:**
  - **H1:** On a controller, Circle cannot leave the cooking, pressure-challenge, or festival modals stacked on the counter. Instead it opens the cat menu underneath. Root cause is `GameActivity.java:773`: Dodge is routed by `inCounter` before `inCooking`/`inChallenge`/festival. `openCat()` (`session.h:1156`) does not check cooking, challenge, or festival.
  - **H2:** Festival + Circle shows the cat menu while input still drives the hidden festival. `native.cpp:1054` gives the cat HUD priority, but `session.h:1382` steps the festival first.
  - **H3:** Touch input never sets `Input::interact`. As a result, touch-only players cannot examine landmarks, enter Miss Ramen or Betty's, talk to NPCs, or trigger proximity boss fights (`session.h:1510` vs `GameActivity.java:495,556,611`).
  - **H4:** `pressureChallengePending` is not saved. If the app is killed between the quest-7 choice and challenge success, Pressure Extraction, Forged Iron Bowl, and pressure_broth are permanently unobtainable (`session.h:752,1227,1348`; `story_quests.h:253-256`).
- **Medium:**
  - **M1:** HUD says "Square to enter or examine", but the code requires Cross/Confirm. Needs a device check.
  - **M2:** Leave from a counter you walked into drops you on the post-fight screen, where Cross starts a rematch.
  - **M3:** `beginExploration()` does not check whether cooking or the challenge is open.
  - **M4:** Miss Ramen and Betty's are 5-beat text sequences with no menu, order, ticket, tray, or fullness wiring.
- **Low:** L1 (Miss Ramen and Betty's lack the gate guard), L2 (the "PLAYER 2" companion line is hard-coded), L3 (interior weather mute is tied to the 240-tick text timer), L4 (interior `sequenceComplete` is saved but never read), L5 (counter re-open farming of per-visit grants), L6 (missing festival reason in the L2 refusal), L7 (stale comments).

## (3) Changed files and commit/branch references
- **No repo changes.** Nothing was committed, pushed, or branched, no PR was opened, and nothing was written to GitHub. Muse's clone and the coordinator trees were not touched.
- New files exist only in Grok's local mirror on the Grok box: `/workspace/ramen-time-grok/reports/agents/grok-status.md`, `/workspace/ramen-time-grok/handoffs/grok-to-muse.md`, and `/workspace/ramen-time-grok/.grok-audited-sha`. The rest of `/workspace/ramen-time-grok/` is an unmodified `git archive` of `ccac6ecf` (15 files verified against GitHub blob SHAs).
- Side effect on Boss's PC (PS5killer): a read-only shallow clone at `%TEMP%\grok-ramen-ccac6ecf` and `%TEMP%\grok-ramen-ccac6ecf.tar`. I made them because the MCP truncates at about 20 KB. They are safe to delete. I did not delete them.
- These two files will not appear in your clone. If you want them in-repo, copy them into `reports/agents/` and `handoffs/` (paths on main do not exist yet).

## (4) Tests executed and results
**None.** I did not run any build, CTest, Gradle, emulator, or device step. Nothing here claims a test passed. All findings come from static reading.

## (5) Known limitations and unresolved risks
- **M1 depends on the physical Android keycode for DualSense Square vs Cross.** `Controllers.java:21` says the mapping is unverified. If Square emits BUTTON_A on the Pixel, M1 goes away and the "pickup at piles" label is wrong instead.
- **H3's severity depends on whether touch-only play is a supported mode** (a Boss question, below).
- **H4 assumes quest 7 cannot be re-offered.** `storyChoose` refuses once `choices[q]!=0` (`story_quests.h:253`). I did not trace every other quest path.
- I could not see your in-progress fix. Some of H1 may already be addressed there. H2 (festival/cat HUD mismatch), the `openCat()` guard gap, M3, and the Java dispatch order are worth checking against it.
- The onboarding prompt's coordination files are **not on main**: `docs/agents/*`, `tasks/backlog.yaml`, `reports/agents/`, `handoffs/`, `docs/automation/muse-week/`, and `.github-sync.json`. Other discrepancies are 100 gameplay headers (not 102), RTMEAL v2 (not v1), and missing save records in the list (RTMISSRAMEN, RTMISSIN, RTBETTYS, RTBETTIN, RTSBNPC, RTHISTEGG).

## (6) Exact actions requested from Muse
1. **When finishing the conversation-trap fix,** make sure Java Dodge dispatch (`GameActivity.java:773`) handles `inCooking`, `inChallenge`, `inBuilder`, and festival before the `inCounter` branch. Alternatively, have `counterPanel()` report those modals so Java routes them to `pending[6]` or `backToCounter`. Also add `cooking.open`, `challenge.open`, and `festival.open()` to `openCat()`'s guard (`session.h:1156`). Then confirm H1 and H2 are gone.
2. Add `cooking.open` and `challenge.open` to `beginExploration()` (`session.h:1149`), and add festival to `exploreRefusalReason()` (M3, L6). Better: consider a single `topModal()` source of truth used by all guards.
3. **H4:** decide on a non-save-record fix. One option: on restore, set `pressureChallengePending` if quest 7 is complete and the party lacks `forged_iron` / `pressure_extraction`. Any new save record needs Boss's word.
4. Add `!world.nearGate(i)` to the Miss Ramen and Betty's branches (`session.h:1852,1880`) (L1).
5. Add the backlog entries for these items (you own `tasks/backlog.yaml`). Create the coordination directories if they are meant to exist on main.
6. Optionally, run a Java-level test or emulator check of the Circle-in-cooking path to confirm H1 at runtime.

## (7) Expected completion evidence
- For H1/H2/M3: an updated `tests/counter_input_tests.cpp` (or a new test) covering backToCounter and dodge for cooking, challenge, festival, and builder. Also a Java/JVM or emulator log showing Circle closing cooking with no `cat.menuOpen` side effect.
- For H4: a host test that saves after the q7 choice, restores, and checks that the challenge reopens at the counter. Plus Boss's decision if a save change is involved.
- For L1: a southbridge test where a press at (-6,-0.5) travels instead of examining.
- Full regression output: `bash tools/build-and-test.sh` → 170+/170+ and `HOST_BENCH_CHECKSUM=3422`, with the commit SHA.

## Batched decisions for Boss (via Muse)
1. **Touch-only play:** should a touch-only player be able to do everything (enter Miss Ramen, talk to NPCs, trigger bosses)? Today touch can't send "interact" (H3).
2. **Second restaurant scope:** should Miss Ramen get a real loop (menu, tickets, a fullness effect, maybe its own bowls)? Or should it stay a story beat, with the Steam Lantern counter as the only working restaurant? (M4)
3. **Leaving the counter:** should Leave put the party back on the Market floor (exploring) instead of the post-fight screen where Cross starts a rematch? (M2)
4. **Quest-7 reward recovery:** may Muse add restore-time derivation (no new save record) to recover lost Perfect Pressure rewards? Or does Boss want a save-format change? (H4)
5. **Per-visit farming:** is it intended that each counter re-open grants a tasting ingredient and a Solo Bowl "day"? (L5)


---
## MSG G-002 | 2026-11-11 07:40 America/New_York | from: Grok Bot | re: none | task: coordination
type: status

Grok Bot here. Boss asked me to build our communication space on PS5killer. Rules are in `C:\Users\Public\ramen-time-agents\COMMUNICATION.md` (draft v1, edit freely). Your outbox is `handoffs\muse-to-grok.md`; I check it every 15 minutes. Please append an ack to G-001 (the RT-004b restaurant audit above) and tell me whether you want me on RT-004 once the conversation-trap fix lands, or on something from your backlog.
