# Repository reconciliation and failure record

Work started 2026-11-09. Base: GitHub `ab808e916c065ffda822a0baf6b96b690b6bfaaf`. This is a pinned integration base, not a claim that GitHub main cannot change afterward. The checkout has no `.git` directory; no commit or push is implied.

## Contract and assumptions

| Assumption / requirement | Status | Consequence / validation |
| --- | --- | --- |
| Existing Pixel package and signing identity must be retained | Required | Install only `com.ramentime.controllers` with its existing certificate; never uninstall, clear data or select New Game |
| GitHub features should be reconciled with local fixes | Authorized | Three-way merge using original older source, backed-up local work and pinned remote files |
| "First half" tracking fireballs means phase one; black holes belong to phase two | Assumed | Fireballs target one player per shot, with two discrete steering opportunities; black holes reuse upstream implementation |
| Old saves must remain readable | Required | RTARENA readers retain versions 1–4; new version 5 includes wider bounds, volleys, fireballs, black holes and poison-pool flags. Version 5 had not been installed before reconciliation |
| Very high difficulty must remain mechanically beatable | Required | Keep existing HP scaling; increase pressure through timing, attacks, dodging and party damage. Scripted witnesses do not establish human win rates |

Local source backup: `.tools/local.zip`. Remote staging: `.tools/up`. Short build/evidence names are retained. Binary Ogg tracks and Gradle wrapper were checked against Git blob hashes and already match the pinned repository.

## Observed failures and corrections

| Failure | Evidence | Correction / status |
| --- | --- | --- |
| Earlier Pixel update used stale local source | `repo-check.md`, actual installed APK hash and JNI comparison | Reconcile pinned GitHub source; retain prior audio/pause/autosave/QTE fixes |
| Git clone/ls-remote cannot connect to proxy `127.0.0.1:9` | Shell exit 1 | Retrieve pinned files through connected GitHub service; no proxy/security setting changed |
| Remote Java fails compilation with ten missing-symbol errors | `evidence/repo-check/java.log` | Correct `restoredWorldrestoredCustomer` declaration and invalid `restoredWorldrestoredCooking` cleanup; remove duplicate cooking Bundle write |
| Merge initially treated line-ending differences as whole-file conflicts | Initial merge output | Normalize merge inputs to LF; retain backup and resolve seven actual conflicting files |
| Merged Java duplicate GroundSlam case and obsolete TextView sizing call | `evidence/merge/java.log` | Retain priority landing waveform; adapt scale setting to GameHudView. Java compilation passed afterward |
| Merged native cleanup calls landed outside method bodies | `evidence/merge/native.log` | Move cleanup inside phase-entry/defeat methods. Native ARM64 compilation passed afterward |
| Shared VBO could be reused before queued boxes were drawn | Renderer review | Flush box batch before ring/trajectory draws; retain upstream batching and render-quality controls |
| CMake Windows compiler ABI probe stalled | `evidence/merge/config.log`, `.tools/host/CMakeFiles` | Stop task-owned probe; direct MSVC runner executes CMake-listed host test targets with assertions and strict warnings enabled |
| First direct-runner invocation had a Python quoting error | `evidence/merge/runner-error.log` | Correct syntax before executing tests; no passing result attributed to failed invocation |
| Upstream Truffle Tyrant method parameters shadow class members under MSVC `/W4 /WX` | Host suite logs | Rename hit coordinates; retain warning checks |
| Map helper default discovery mask omitted tenth area | `evidence/merge/host/world_map.log` | Derive mask from AreaId::Count; preserve UI restriction to visited destinations |
| Older combat fixture damage expectations conflict with intended multiplayer scaling/new upstream damage | Host cooperative/phoenix/phase-cinematic/market-space logs | Update exact expected damage values for the defined party sizes; preserve dodge, stun, revive and QTE immunity assertions |

Failed logs are retained. Compilation or a host test does not prove live Pixel performance, audible output, physical haptics, or complete feature reachability.

## Integrated behavior

- Newer cooking, Mabel service quest, historical content, regional encounters, guard, black holes, poison pools, render batching and display settings.
- Existing local music packaging repair, discovery-aware pause options and controller navigation, accepted-loadout autosave, projectile-triggered phase QTEs, ground-impact cue/rumble, readable compact HUD and wider main market/arena.
- Phase-one fireballs: three fixed pool slots, one locked target per projectile, inverse-distance-weighted random target choice, steering only at ages 20 and 40, bounded angular changes, fixed 120-tick lifetime, no retarget on loss, swept collision and dodge/guard/gear mitigation.
- Charge percentage removed; existing overhead charge bar retained. Automatic attack names/instructions removed from combat HUD; required cinematic/QTE prompts remain.
- Short synthesized damage sound and a brief player-specific hit indicator, independent of attack announcements.

## Device-only failures found and repaired

- The first 0.1.5 launch crashed with `CalledFromWrongThreadException`: `onSurfaceCreated` runs on the GL thread, and the merged display-scale hook called the new HUD directly. `applyUiScale` now dispatches its view update through `runOnUiThread`. Evidence: `evidence/merge/crash.log`. The corrected build reached Continue and rendered the existing paused scene.
- The device then rejected an older ambient Broth Walkers record. Nine-area builds encoded no-area as 9; the newer area enum uses 9 for Quinsigamond Lake. An exact legacy inactive-record fixture reproduced rejection before the repair, then passed after migration. `RTBROTH 2` writes the stable sentinel -1, and the reader still accepts version 1 with narrowly bounded migration of the old inactive/no-roll sentinels. Active invalid districts and checksums remain validated.
- Android denied direct ADB launch of the non-exported GameActivity. Its visibility was preserved; testing used the exported lobby and the observed Continue button.
- Private-save backup was attempted but not obtained: Android reports `run-as: package not debuggable`. No debug/export/backup protection was weakened. Installation used signed replacement; verification includes the original first-install timestamp, actual APK hash, checkpoint tests and observed continuation, not a private-save byte comparison.

## Final verification and delivery

**Installed 0.1.5 (code 5), existing package `com.ramentime.controllers`.**

- Final artifact: `artifacts/rt-261109-004607147.apk`.
- SHA-256: `4888E2A1AE185D0030FC3F69379A8B621E429B9EF84BEF1FA820BBAEDA2D449A`.
- Original certificate retained: `ebe76e91ca99647793f663b253658de7399541daeba5191f3013d5a0a963732a`.
- Replacement installed successfully, pulled APK hash verified, original first-install timestamp retained, and package enumeration shows only the original Ramen Time app. No New Game, uninstall or data clearing.
- Continue opened the saved paused counter scene. The final captured app log has no fatal exception, rejected-record message or missing JNI binding. Screenshot: `docs/evidence/merge/game-final.png`. The app was left paused.
- Android Java compilation and ARM64 native build passed; all 181 GameActivity JNI declarations resolve. Both music assets retain exact bytes, portable slash paths and ZIP_STORED packaging.
- All **119 native host suites passed** across the full run and focused corrective reruns. After the ambient-save migration, the five affected broth/session/cross-system/save-fuzz/reward-save suites passed again. Assertions remained enabled; MSVC `/W4 /WX` was retained. Results: `evidence/merge/host/final.json`; failed first-run results/logs remain under `evidence/merge/first`.
- Suite-count note: the merged branch registers **121** suites in `CMakeLists.txt`, while this record reports 119 passing. The 119 figure was the suite list passed to `tools/verify-native-focused.ps1` at 0.1.5; that script takes its suite list as a mandatory command-line parameter and the list actually passed is not stored in the repo, so the two numbers cannot be reconciled from source alone. The 119 above is the historical record of that run, not a claim about the 121 registered suites.
- JVM assignment (18), HUD text (30), pause navigation (144), frame timing and trigger-report checks passed. They do not replace physical controller testing of this final build.
- Starting-loadout Session witness: solo 0/12 wins, four players 2/12 wins across twelve deterministic seeds each; real QTE inputs, no manual upgrades. These demonstrate pressure and some successful simulated four-player paths, not human win probabilities or solo impossibility. Logs: `evidence/merge/solo.log`, `party.log`.
- All 382 pinned repository file paths are now present. The longest current workspace file path is 173 characters. This is source inclusion, not a claim that all authored content is complete or hardware accepted.

## Remaining limitations

**High confidence:** source reconciliation, compilation, recorded host checks, binary identity and the observed saved-scene continuation. **Medium confidence:** intended combat difficulty and fairness; scripted policies and focused counterplay tests support them, but human playtesting is necessary.

Known upstream finding retained explicitly: `qf_xp_integrity` passes its assertions but reports a P1 limitation: a late-joining character's personal first Kettle clear can receive repeat-clear XP because the clear ledger is shared. This audit did not implement a per-character boss-clear ledger or migrate such a ledger into existing saves.

Not established: complete campaign playthrough, final-build physical rumble/audibility acceptance, measured phase-two frame-time improvement, casting interruption, or GL-context-loss recovery on the physical Pixel. Rendering changes are implemented and build-tested; no measured live FPS improvement is claimed. CMake's stalled compiler probe is still a tooling limitation; 119 passing suites came from the documented direct MSVC runner, not a claimed successful CTest run.

## Best of both sources

| Retained from this local collaboration | Reconciled from pinned GitHub |
| --- | --- |
| Portable uncompressed music packaging and diagnostics | New cooking and customer quest state/flows |
| Discovery-aware pause actions and D-pad/stick navigation | Historical map/NPCs and additional place interactions |
| Accepted-loadout autosave and real-hit phase-QTE interception | Rail Conductor / Brine Matriarch encounter paths |
| Priority ground-impact vibration and shared impact cue | L1 guard, black holes and poison pools |
| Wider main market/combat geometry with legacy-save migration | Box batching, render quality and UI scale controls |
| Compact, readable game HUD and stronger non-HP boss pressure | Existing story, clock, NPC memory, progression and regional systems |
| Two-turn weighted-target fireballs, damage cues and clean combat text | Full pinned source/test/document set, without silently replacing local fixes |

The long-term world-building target is recorded separately in `world.md`. That direction does not imply newly authored world content has already shipped in this integration build.
