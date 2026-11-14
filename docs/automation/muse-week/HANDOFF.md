# HANDOFF.md — Operation Seven-Day Autonomous Development

**END-STATE NOTICE (Feel Alive Batch F, 2026-11-14):** The actions below are
stale (Nov 11) and must not be executed as written. Current state: main
`661fb23c`, gate 196/196, HOST_BENCH_CHECKSUM=2629. Operation Make Worcester
Feel Alive is closed; start from FEEL_ALIVE_INTEGRATION_REPORT.md in this
directory, re-verify the live main ref via API, and re-run the gate before
any new work. The next operation is dispatched separately by the parent.

Immediate next actions for context recovery. A successor session must be able to resume by reading this file and the repo.

**Last updated:** 2026-11-11 ~06:05 EST
**Active branch/commit:** main `ccac6ecf` (local clone `~/workspace/ramen-time`, no .git; push via github-api.py with `.github-sync.json` base_commit/base_tree)
**Push authority:** Main, host-test gated (Boss, 2026-11-11 ~05:15 EST). Push when full regression is green (190/190, checksum 2629; re-baselined from 2626 on 2026-11-13, Boss-approved 18:12 EST).

## Next three executable actions

1. **Finish conversation-trap fix:** The `counter_input_tests -j 2` build is running in the background (started ~06:03 EST). When it completes, run `./build/counter_input_tests`, then the full regression `bash tools/build-and-test.sh` (must be 170/170, checksum 2626). Park `build/` outside the repo before pushing (`mv build ~/workspace/ramen-time-build-aside`), push with `PYTHONPATH=/opt/muse/skills/custom-connector-setup/bin python3 ~/workspace/custom-connectors/custom.legacy-github/bin/github-api.py push --branch main --message "<msg>" ~/workspace/ramen-time`, restore `build/`.
2. **Check the two coordinators:** 25-NPC (`a36c8476`, quiet ~1.5h, may be stuck) and seamless (`c6e31e3b`, active). When they land, merge their integrated trees carefully, run full regression, then push under the host-test gate.
3. **Resolve the emulator blocker:** Boss has not picked an option (wait for work PC / install SDK on home PC / Boss sets it up). Until resolved, use host tests + real Pixel (home PC Wi-Fi adb) for device work.

## Commands to reproduce state

- Host regression: `cd ~/workspace/ramen-time && bash tools/build-and-test.sh`
- Targeted build: `cd ~/workspace/ramen-time && cmake --build build --target counter_input_tests -j 2`
- Coordinator status: `subagent.list`
- Pixel keep-alive: cron `pixel-keep-alive` every 15 min; remove at 8 AM EST or when Boss returns; restore Pixel screen_off_timeout to 1800000.

## Unresolved failures

- Emulator blocked (work PC unreachable, home PC no SDK for muse-build). See BLOCKERS.md.
- 25-NPC coordinator quiet; status unclear.
- Conversation-trap fix build outcome pending.

## Key facts

- Scope: gameplay, UX, UI (Boss, 2026-11-11 ~04:43 EST).
- 7-day directive: gameplay coherence first, performance second, visual experimentation third. RamenSR is research, not a dependency.
- Atmosphere shader patch: REFUSED by safety policy 2026-11-10; do not retry, rephrase, or route around it.
- Per-character first-clear XP ledger remains GATED on Boss's save-format decision; do not implement unilaterally.
- Medicinal Bowl (quest 9) question open for Boss. Canal locks fact conflict (49 vs 48) open.
- Pixel keep-alive cron must be removed at 8 AM EST or when Boss returns; restore screen_off_timeout to 1800000.
