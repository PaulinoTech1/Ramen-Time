# TEST_RESULTS.md — Operation Seven-Day Autonomous Development

Exact commands, revisions, and results. Record every test run.

## Baseline (2026-11-11 ~02:51 EST)

- Command: `bash tools/build-and-test.sh` in `~/workspace/ramen-time`
- Revision: main `ccac6ecf`
- Result: **ALL GREEN, 170/170, HOST_BENCH_CHECKSUM=3422**

## Conversation-trap fix (Workstream 1)

- Edits: GameActivity.java (touch dodge button), gameplay/restaurant.h (dodge exit), gameplay/session.h (backToCounter branches), tests/counter_input_tests.cpp (new checks)
- Build: `cmake --build build --target counter_input_tests -j 2` — started 2026-11-11 ~06:03 EST, running in background. Previous attempt (default parallelism) was OOM-killed after ~5.7 min; the "17 checks passed" in that output was the stale pre-change binary.
- Status: awaiting build result. Then run `./build/counter_input_tests`, then full regression.

## Golden fight expansion + checksum re-baseline (2026-11-12 ~15:56 EST)

- Command: build-and-test.sh commands run manually at -j 2 (configure, build, ctest --output-on-failure, profile_bench), log `~/workspace/ramen-regression-2026-11-12-golden-gameplay-push.log`
- Revision: working tree at base 8fd09133 + Golden fight expansion (cluck, black hole mash QTE, Ember Ring, Triple Volley) + re-baseline docs
- Result: **ALL GREEN, 170/170, HOST_BENCH_CHECKSUM=2626** (re-baselined from 3422, Boss-approved 2026-11-12 ~15:54 EST; bisect-verified, new attack pools the sole cause), 0 Terminated

## (Add new results below with date, command, revision, result.)
