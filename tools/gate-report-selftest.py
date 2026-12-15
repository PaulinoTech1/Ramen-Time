#!/usr/bin/env python3
"""Self-test for tools/gate-report.py (P2).

Guards the checksum assertion and the replay parsing with inline fixtures
in temp files. No new data files, no network, no builds. Run:

  python3 tools/gate-report-selftest.py

Exit 0 iff every case behaves as specified. The cases:
  1. report_version == 2 (the replay bump).
  2. A minimal gate log + replay log verifies PASS end to end.
  3. A divergent replay fails, naming the first divergent tick.
  4. A zero-checkpoint FAIL block is failure evidence, not unparseable.
  5. A zero-checkpoint PASS block is UNPARSEABLE.
  6. A header/checkpoint count mismatch is UNPARSEABLE.
  7. A log with no REPLAY lines is UNPARSEABLE.
  8. An absent replay log is ABSENT and does not fail the report.
  9. A missing replay log file is LOG MISSING and fails the report.
 10. A moved checksum (2630) fails with the re-baseline message.
 11. A missing checksum fails.
 12. Absent NDK leg fails (required before landing, Boss 2026-12-15);
     explicit waiver records ABSENT-WAIVED and does not fail.
 13. Unavailable NDK leg fails distinctly; probe-less log fails.
"""

import argparse
import importlib.util
import json
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location(
    "gate_report", os.path.join(HERE, "gate-report.py")
)
gate_report = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(gate_report)

CHECKS = 0


def check(ok, what):
    global CHECKS
    CHECKS += 1
    if not ok:
        print("FAIL: %s" % what)
        sys.exit(1)


FAKE_SHA = "5ecc117f44d9eacdee9b0b773fc2cd10fc89842e"

GATE_LOG = """\
1/2 Test #1: alpha ........................   Passed    0.01 sec
2/2 Test #2: beta .........................   Passed    0.01 sec
100% tests passed, 0 tests failed out of 2
HOST_BENCH_CHECKSUM=2629
"""

REPLAY_PASS = """\
REPLAY name=opening_fight_600 ticks=600 checkpoints=2 passed=2 failed=0
REPLAY_CHECKPOINT tick=60 expected=111 observed=111 result=PASS
REPLAY_CHECKPOINT tick=600 expected=222 observed=222 result=PASS
REPLAY_RESULT result=PASS reason=ok
"""

REPLAY_DIVERGENT = """\
REPLAY name=opening_fight_600 ticks=600 checkpoints=2 passed=1 failed=1
REPLAY_CHECKPOINT tick=60 expected=111 observed=111 result=PASS
REPLAY_CHECKPOINT tick=120 expected=222 observed=999 result=FAIL
REPLAY_RESULT result=FAIL reason=diverged at checkpoint tick 120
"""


def write(path, text):
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def make_tree(tmp, gate_log_text=GATE_LOG):
    write(os.path.join(tmp, "CMakeLists.txt"),
          "add_test(NAME alpha COMMAND alpha_tests)\n"
          "add_test(NAME beta COMMAND beta_tests)\n")
    write(os.path.join(tmp, ".github-sync.json"),
          json.dumps({"base_commit": FAKE_SHA}) + "\n")
    gate_log = os.path.join(tmp, "gate.log")
    write(gate_log, gate_log_text)
    return gate_log


NDK_PASS = "NATIVE_PROBE_EXIT=1\nNDK_LEG_RESULT=PASS\nNATIVE_CLANG_EXIT=0\n"


def run_report(tmp, gate_log, replay_log=None, replay_text=None,
               expected_checksum=2629, ndk_text=NDK_PASS,
               allow_absent_ndk=False):
    replay_path = None
    if replay_text is not None:
        replay_path = os.path.join(tmp, "replay.log")
        write(replay_path, replay_text)
    elif replay_log is not None:
        replay_path = replay_log
    ndk_path = None
    if ndk_text is not None:
        ndk_path = os.path.join(tmp, "ndk.log")
        write(ndk_path, ndk_text)
    out = os.path.join(tmp, "report.json")
    args = argparse.Namespace(
        gate_log=gate_log, java_log=None, ndk_log=ndk_path,
        allow_absent_ndk=allow_absent_ndk,
        replay_log=replay_path, tree=tmp, commit=None,
        expected_checksum=expected_checksum, out=out,
    )
    report = gate_report.build_report(args)
    return report, out


def main():
    check(gate_report.REPORT_VERSION == 2, "report_version is 2")
    check(gate_report.GENERATOR_VERSION == "gate-report.py 2.0",
          "generator version is 2.0")

    with tempfile.TemporaryDirectory() as tmp:
        gate_log = make_tree(tmp)

        # 2. End-to-end PASS with a replay log.
        report, _ = run_report(tmp, gate_log, replay_text=REPLAY_PASS)
        check(report["verdict"] == "PASS", "gate + replay PASS verdict")
        check(report["replay"]["result"] == "PASS", "replay section PASS")
        check(report["replay"]["replays"][0]["name"] == "opening_fight_600",
              "replay name recorded")
        check(report["replay"]["replays"][0]["first_divergent_tick"] is None,
              "no divergent tick on a pass")
        check(report["host"]["gate"]["checksum"]["ok"] is True,
              "checksum asserted ok")

        # 3. Divergent replay fails, naming tick 120.
        report, _ = run_report(tmp, gate_log, replay_text=REPLAY_DIVERGENT)
        check(report["verdict"] == "FAIL", "divergent replay fails")
        check(report["replay"]["result"] == "FAIL", "replay section FAIL")
        check(report["replay"]["replays"][0]["first_divergent_tick"] == 120,
              "first divergent tick is 120")
        check("120" in report["replay"]["reason"],
              "replay reason names tick 120")

        # 4. Zero-checkpoint FAIL is failure evidence.
        report, _ = run_report(tmp, gate_log, replay_text=
            "REPLAY name=x ticks=600 checkpoints=0 passed=0 failed=0\n"
            "REPLAY_RESULT result=FAIL reason=seed mismatch\n")
        check(report["replay"]["result"] == "FAIL",
              "zero-checkpoint FAIL is FAIL, not unparseable")

        # 5. Zero-checkpoint PASS is unparseable.
        report, _ = run_report(tmp, gate_log, replay_text=
            "REPLAY name=x ticks=600 checkpoints=0 passed=0 failed=0\n"
            "REPLAY_RESULT result=PASS reason=ok\n")
        check(report["replay"]["result"] == "UNPARSEABLE",
              "zero-checkpoint PASS is UNPARSEABLE")

        # 6. Header/checkpoint count mismatch is unparseable.
        report, _ = run_report(tmp, gate_log, replay_text=
            "REPLAY name=x ticks=600 checkpoints=2 passed=2 failed=0\n"
            "REPLAY_CHECKPOINT tick=60 expected=1 observed=1 result=PASS\n"
            "REPLAY_RESULT result=PASS reason=ok\n")
        check(report["replay"]["result"] == "UNPARSEABLE",
              "count mismatch is UNPARSEABLE")

        # 7. No REPLAY lines is unparseable.
        report, _ = run_report(tmp, gate_log, replay_text="nothing here\n")
        check(report["replay"]["result"] == "UNPARSEABLE",
              "empty replay log is UNPARSEABLE")

        # 8. Absent replay log is ABSENT, report still passes.
        report, _ = run_report(tmp, gate_log)
        check(report["replay"]["result"] == "ABSENT", "absent replay is ABSENT")
        check(report["verdict"] == "PASS", "absent replay does not fail")

        # 9. Missing replay log file fails.
        report, _ = run_report(tmp, gate_log,
                               replay_log=os.path.join(tmp, "nope.log"))
        check(report["replay"]["result"] == "LOG MISSING",
              "missing replay log is LOG MISSING")
        check(report["verdict"] == "FAIL", "missing replay log fails")

        # 10. Moved checksum fails with the re-baseline message.
        moved = GATE_LOG.replace("2629", "2630")
        gate2 = os.path.join(tmp, "gate-moved.log")
        write(gate2, moved)
        report, _ = run_report(tmp, gate2, replay_text=REPLAY_PASS)
        check(report["verdict"] == "FAIL", "moved checksum fails")
        check(any("re-baseline" in f for f in report["failures"]),
              "moved checksum names the re-baseline rule")

        # 11. Missing checksum fails.
        nocheck = GATE_LOG.replace("HOST_BENCH_CHECKSUM=2629\n", "")
        gate3 = os.path.join(tmp, "gate-nocheck.log")
        write(gate3, nocheck)
        report, _ = run_report(tmp, gate3, replay_text=REPLAY_PASS)
        check(report["verdict"] == "FAIL", "missing checksum fails")

        # 12. Absent NDK leg fails; explicit waiver does not.
        report, _ = run_report(tmp, gate_log, replay_text=REPLAY_PASS,
                               ndk_text=None)
        check(report["host"]["ndk"]["result"] == "ABSENT",
              "absent ndk is ABSENT")
        check(report["verdict"] == "FAIL", "absent ndk fails report")
        report, _ = run_report(tmp, gate_log, replay_text=REPLAY_PASS,
                               ndk_text=None, allow_absent_ndk=True)
        check(report["host"]["ndk"]["result"] == "ABSENT-WAIVED",
              "waived ndk is ABSENT-WAIVED")
        check(report["verdict"] == "PASS", "waived ndk does not fail")

        # 13. Unavailable and probe-less NDK logs fail distinctly.
        report, _ = run_report(
            tmp, gate_log, replay_text=REPLAY_PASS,
            ndk_text="NDK_LEG_RESULT=UNAVAILABLE\nNATIVE_CLANG_EXIT=127\n")
        check(report["host"]["ndk"]["result"] == "UNAVAILABLE",
              "unavailable ndk is UNAVAILABLE")
        check(report["verdict"] == "FAIL", "unavailable ndk fails")
        report, _ = run_report(tmp, gate_log, replay_text=REPLAY_PASS,
                               ndk_text="NATIVE_CLANG_EXIT=0\n")
        check(report["verdict"] == "FAIL", "probe-less ndk log fails")

        # CLI smoke: main() returns 0 on the PASS fixture and writes JSON.
        out = os.path.join(tmp, "cli-report.json")
        replay_path = os.path.join(tmp, "replay.log")
        write(replay_path, REPLAY_PASS)
        ndk_path = os.path.join(tmp, "ndk.log")
        write(ndk_path, NDK_PASS)
        code = gate_report.main(["--gate-log", gate_log,
                                 "--ndk-log", ndk_path,
                                 "--replay-log", replay_path,
                                 "--expected-checksum", "2629",
                                 "--tree", tmp, "--out", out])
        check(code == 0, "CLI exit 0 on PASS fixture")
        with open(out, "r", encoding="utf-8") as f:
            cli = json.load(f)
        check(cli["report_version"] == 2, "CLI report is version 2")
        check(cli["commit"] == FAKE_SHA, "CLI report commit from sync file")

    print("gate-report-selftest: %d checks passed" % CHECKS)
    return 0


if __name__ == "__main__":
    sys.exit(main())
