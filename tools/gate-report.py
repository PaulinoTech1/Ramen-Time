#!/usr/bin/env python3
"""Mechanical gate-report generator for Ramen Time (P1 + P2 replay, validation system).

Consumes ALREADY-RUN gate outputs and emits ONE machine-readable JSON report
per push. It never runs, modifies, or wraps any gate: build-and-test.sh,
CMakeLists.txt, the suites, and the baselines are read-only inputs. Every
reported success corresponds to an executed test named in a log this script
parsed; anything not run is reported ABSENT / NOT RUN, never claimed.

Fail-closed contract (see docs/validation/gate-report-schema.md):
  - The suite count comes from CMakeLists.txt add_test lines, never docs.
  - Every CMake suite must appear in the ctest log exactly as Passed; any
    Failed/Timeout/Skipped/Not-Run observation, any missing suite, or any
    observed suite not in CMake fails the report.
  - HOST_BENCH_CHECKSUM is parsed from the gate log and ASSERTED equal to
    the expected value (default 2796, re-baselined 2575 -> 2796 with
    Boss ack 2026-12-15 for the RT-13 flat world grid; 3521 -> 2575 with
    Boss ack 2026-12-13 for the 5-egg-stack change; earlier 3329 -> 3521
    with Boss ack 2026-12-09 for the gate-transition batch;
    the old 346/3542 baselines are stale). A missing, unparseable, or
    moved checksum fails the report with a nonzero exit. Changing the
    expected value is a re-baseline: it needs Boss's word with bisect
    evidence.
  - Java logs are parsed when supplied and marked ABSENT when not run.
    The NDK compile leg is REQUIRED before landing (Boss decision
    2026-12-15, after host-green main b92064ac proved not
    Pixel-buildable): an absent, unavailable, or probe-less NDK log
    fails the report unless --allow-absent-ndk records an explicit
    waiver. A supplied log this script cannot parse is UNPARSEABLE and
    fails the report; new log formats must extend the parser
    deliberately.
  - A replay log (--replay-log) is parsed the same way: REPLAY* lines from
    the replay suite's stdout, in header/checkpoint/result order, with the
    header counts cross-checked against the checkpoint lines. A divergent
    replay, an unparseable replay log, or a missing replay log fails the
    report; an absent replay log is ABSENT, never a pass.
  - The JSON report is written even on failure, so a failure is itself
    machine-readable. Exit code 0 means verdict PASS, 1 means anything else.

Usage:
  python3 tools/gate-report.py --gate-log <ctest log> [--java-log <log>]
      --ndk-log <log> [--replay-log <log>] [--tree <repo root>]
      [--commit <verified live ref>]
      [--expected-checksum 2796] [--out gate-report.json]

The commit comes from .github-sync.json in the tree, or from --commit when
the caller passes the live ref it verified via the GitHub API. It is never
typed from memory and never defaulted.
"""

import argparse
import hashlib
import json
import os
import re
import sys
from datetime import datetime, timezone

REPORT_VERSION = 2
GENERATOR_VERSION = "gate-report.py 2.0"
DEFAULT_EXPECTED_CHECKSUM = 2796

# ctest per-suite line, e.g.:
#   223/224 Test #220: npc_density ......................   Passed    0.26 sec
# Failed suites print "***Failed" (and "***Timeout" / "***Skipped").
CTEST_LINE = re.compile(
    r"^\s*\d+/\d+\s+Test\s+#\d+:\s+(\S+)\s+\.+\s*\*{0,3}"
    r"(Passed|Failed|Timeout|Skipped|Not Run)\b"
)
CTEST_SUMMARY = re.compile(
    r"(\d+)% tests passed,\s*(\d+) tests failed out of (\d+)"
)
CTEST_FAILED_SECTION = re.compile(r"^The following tests FAILED:")
CTEST_FAILED_ITEM = re.compile(r"^\s*\d+\s+-\s+(\S+)\s+\(")
ADD_TEST = re.compile(r"add_test\s*\(\s*NAME\s+(\S+)")
CHECKSUM_LINE = re.compile(r"HOST_BENCH_CHECKSUM=(\d+)")

# Java gate markers (exact set; see the schema doc). The terminal marker is
# the established worker convention (JAVA_GATES_OK); the fallback requires
# both a compile-OK line and at least one check-pass line.
JAVA_TERMINAL = re.compile(r"GATES_OK\s*$")
JAVA_COMPILE_OK = re.compile(r"controllers compile:\s*OK")
JAVA_CHECK_PASS = re.compile(r"(\d+)\s+checks?\s+passed|checks=\d+\s+PASS")
JAVA_FAILURE = re.compile(r"\.java:\d+:\s*error:|BUILD FAILED|FAILURE:")

# NDK gate markers. NATIVE_CLANG_EXIT=0 is the real check; NATIVE_PROBE_EXIT
# is the negative control (the #error probe must fail, proving the compiler
# actually ran). A probe exit of 0 makes the check vacuous: FAIL.
NDK_CLANG_EXIT = re.compile(r"NATIVE_CLANG_EXIT=(\d+)")
NDK_PROBE_EXIT = re.compile(r"NATIVE_PROBE_EXIT=(\d+)")

# Replay markers, emitted by the replay suite (gameplay/replay.h
# formatReplayLog) on stdout. One block per verified replay, in order:
# exactly one header, zero or more checkpoint lines in increasing tick
# order, exactly one result line. A zero-checkpoint FAIL block is failure
# evidence (the run was refused before stepping); a zero-checkpoint PASS
# block is impossible and unparseable.
REPLAY_HEADER = re.compile(
    r"^REPLAY name=(\S+) ticks=(\d+) checkpoints=(\d+) passed=(\d+) failed=(\d+)$"
)
REPLAY_CHECKPOINT = re.compile(
    r"^REPLAY_CHECKPOINT tick=(\d+) expected=(\d+) observed=(\d+) result=(PASS|FAIL)$"
)
REPLAY_RESULT = re.compile(r"^REPLAY_RESULT result=(PASS|FAIL) reason=(.*)$")


class GateReportError(Exception):
    """A failure that must appear in the report and on stderr."""


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def read_lines(path):
    with open(path, "r", encoding="utf-8", errors="replace") as f:
        return f.read().splitlines()


def cmake_suites(tree):
    """Suite names from CMakeLists.txt add_test lines. Duplicates fail."""
    path = os.path.join(tree, "CMakeLists.txt")
    if not os.path.isfile(path):
        raise GateReportError("CMakeLists.txt not found in tree: %s" % tree)
    names = ADD_TEST.findall("\n".join(read_lines(path)))
    seen = set()
    dups = sorted({n for n in names if n in seen or seen.add(n)})
    if dups:
        raise GateReportError(
            "duplicate add_test NAME entries in CMakeLists.txt: %s"
            % ", ".join(dups)
        )
    if not names:
        raise GateReportError("no add_test entries found in CMakeLists.txt")
    return sorted(names), path


def commit_from_tree(tree):
    path = os.path.join(tree, ".github-sync.json")
    if not os.path.isfile(path):
        return None, "absent"
    try:
        data = json.loads("\n".join(read_lines(path)))
    except ValueError:
        return None, "unparseable"
    sha = data.get("base_commit")
    if not sha:
        return None, "no base_commit"
    return sha, "sync-file"


def parse_ctest_log(path):
    """Per-suite observations, summary cross-check, and checksum values."""
    lines = read_lines(path)
    observations = {}  # name -> list of verdicts, in log order
    failed_section = False
    failed_names = set()
    summary = None
    checksums = []
    for line in lines:
        m = CTEST_LINE.match(line)
        if m:
            observations.setdefault(m.group(1), []).append(m.group(2))
            failed_section = False
            continue
        m = CTEST_SUMMARY.search(line)
        if m:
            summary = {
                "percent": int(m.group(1)),
                "failed": int(m.group(2)),
                "total": int(m.group(3)),
            }
            continue
        if CTEST_FAILED_SECTION.match(line):
            failed_section = True
            continue
        if failed_section:
            m = CTEST_FAILED_ITEM.match(line)
            if m:
                failed_names.add(m.group(1))
                continue
            if line.strip() == "":
                failed_section = False
        for c in CHECKSUM_LINE.findall(line):
            checksums.append(int(c))
    return {
        "observations": observations,
        "failed_section_names": sorted(failed_names),
        "summary": summary,
        "checksums": checksums,
    }


def parse_java_log(path):
    """PASS / FAIL / UNPARSEABLE from the documented marker set."""
    lines = read_lines(path)
    text = "\n".join(lines)
    failure_markers = sorted({m.group(0) for m in JAVA_FAILURE.finditer(text)})
    terminal = any(JAVA_TERMINAL.search(ln) for ln in lines)
    compile_ok = any(JAVA_COMPILE_OK.search(ln) for ln in lines)
    check_lines = [ln.strip() for ln in lines if JAVA_CHECK_PASS.search(ln)]
    if failure_markers:
        return {
            "result": "FAIL",
            "reason": "failure markers present: %s" % ", ".join(failure_markers),
            "terminal_marker": terminal,
            "compile_ok": compile_ok,
            "evidence_lines": check_lines,
        }
    if terminal:
        return {
            "result": "PASS",
            "reason": "terminal GATES_OK marker present, no failure markers",
            "terminal_marker": True,
            "compile_ok": compile_ok,
            "evidence_lines": check_lines,
        }
    if compile_ok and check_lines:
        return {
            "result": "PASS",
            "reason": "compile OK + check-pass lines, no terminal marker, "
            "no failure markers",
            "terminal_marker": False,
            "compile_ok": True,
            "evidence_lines": check_lines,
        }
    return {
        "result": "UNPARSEABLE",
        "reason": "no recognized Java gate markers (need GATES_OK, or "
        "compile OK + check-pass lines)",
        "terminal_marker": terminal,
        "compile_ok": compile_ok,
        "evidence_lines": check_lines,
    }


def parse_ndk_log(path):
    """PASS / FAIL / UNAVAILABLE / UNPARSEABLE from NATIVE_* markers."""
    lines = read_lines(path)
    if any("NDK_LEG_RESULT=UNAVAILABLE" in ln for ln in lines):
        return {
            "result": "UNAVAILABLE",
            "reason": "NDK compile leg unavailable (pinned NDK clang++ "
                      "not found); required before landing, never a pass",
            "clang_exits": [int(m.group(1)) for ln in lines
                            for m in [NDK_CLANG_EXIT.search(ln)] if m],
            "probe_exits": [],
            "probe_control": "ABSENT",
        }
    clang_exits = [int(m.group(1)) for ln in lines for m in [NDK_CLANG_EXIT.search(ln)] if m]
    probe_exits = [int(m.group(1)) for ln in lines for m in [NDK_PROBE_EXIT.search(ln)] if m]
    probe_control = (
        "OK" if probe_exits and all(p == 1 for p in probe_exits)
        else ("VACUOUS" if probe_exits else "ABSENT")
    )
    if not clang_exits:
        return {
            "result": "UNPARSEABLE",
            "reason": "no NATIVE_CLANG_EXIT marker",
            "clang_exits": clang_exits,
            "probe_exits": probe_exits,
            "probe_control": probe_control,
        }
    if any(c != 0 for c in clang_exits):
        return {
            "result": "FAIL",
            "reason": "NATIVE_CLANG_EXIT nonzero: %s" % clang_exits,
            "clang_exits": clang_exits,
            "probe_exits": probe_exits,
            "probe_control": probe_control,
        }
    if probe_control == "ABSENT":
        return {
            "result": "FAIL",
            "reason": "no NATIVE_PROBE_EXIT negative control; the "
                      "required NDK leg (tools/ndk-compile-leg.py) "
                      "always emits one",
            "clang_exits": clang_exits,
            "probe_exits": probe_exits,
            "probe_control": probe_control,
        }
    if probe_control == "VACUOUS":
        return {
            "result": "FAIL",
            "reason": "negative-control probe exited 0; the NDK check is "
            "vacuous (the compiler may not have run)",
            "clang_exits": clang_exits,
            "probe_exits": probe_exits,
            "probe_control": probe_control,
        }
    return {
        "result": "PASS",
        "reason": "NATIVE_CLANG_EXIT=0; probe control OK",
        "clang_exits": clang_exits,
        "probe_exits": probe_exits,
        "probe_control": probe_control,
    }


def parse_replay_log(path):
    """PASS / FAIL / UNPARSEABLE from REPLAY* lines (see the schema doc).

    Supports multiple replay blocks in one log (one per suite run); every
    block must be well-formed, and every block must pass, for the section
    to pass. Structural problems are UNPARSEABLE; well-formed blocks with
    a FAIL result are FAIL with the first divergent tick named.
    """
    lines = read_lines(path)
    replays = []
    problems = []
    block = None

    def close_block(lineno):
        nonlocal block
        if block is None:
            return
        if block["result"] is None:
            problems.append(
                "replay %s: header at line %d has no REPLAY_RESULT"
                % (block["name"], block["header_line"])
            )
        else:
            cps = block["checkpoints"]
            if len(cps) != block["header_checkpoints"]:
                problems.append(
                    "replay %s: header claims %d checkpoints, %d lines found"
                    % (block["name"], block["header_checkpoints"], len(cps))
                )
            passed = sum(1 for c in cps if c["result"] == "PASS")
            failed = sum(1 for c in cps if c["result"] == "FAIL")
            if passed != block["header_passed"] or failed != block["header_failed"]:
                problems.append(
                    "replay %s: header claims passed=%d failed=%d, "
                    "checkpoint lines say passed=%d failed=%d"
                    % (block["name"], block["header_passed"],
                       block["header_failed"], passed, failed)
                )
            if not cps and block["result"] == "PASS":
                problems.append(
                    "replay %s: zero checkpoints cannot PASS" % block["name"]
                )
            if block["result"] == "PASS" and failed:
                problems.append(
                    "replay %s: result PASS with %d failed checkpoints"
                    % (block["name"], failed)
                )
            if block["result"] == "FAIL" and not failed and cps:
                problems.append(
                    "replay %s: result FAIL with no failed checkpoint"
                    % block["name"]
                )
        for key in ("header_line", "header_checkpoints", "header_passed",
                    "header_failed"):
            block.pop(key, None)
        replays.append(block)
        block = None

    for lineno, line in enumerate(lines, 1):
        m = REPLAY_HEADER.match(line)
        if m:
            if block is not None:
                problems.append(
                    "replay %s: new header at line %d before the previous "
                    "block closed" % (block["name"], lineno)
                )
                close_block(lineno)
            block = {
                "name": m.group(1),
                "ticks": int(m.group(2)),
                "checkpoints": [],
                "passed": int(m.group(4)),
                "failed": int(m.group(5)),
                "result": None,
                "reason": None,
                "first_divergent_tick": None,
                "header_line": lineno,
                "header_checkpoints": int(m.group(3)),
                "header_passed": int(m.group(4)),
                "header_failed": int(m.group(5)),
            }
            continue
        m = REPLAY_CHECKPOINT.match(line)
        if m:
            if block is None:
                problems.append(
                    "REPLAY_CHECKPOINT at line %d outside a replay block"
                    % lineno
                )
                continue
            if block["result"] is not None:
                problems.append(
                    "replay %s: checkpoint at line %d after REPLAY_RESULT"
                    % (block["name"], lineno)
                )
                continue
            tick = int(m.group(1))
            if block["checkpoints"] and tick <= block["checkpoints"][-1]["tick"]:
                problems.append(
                    "replay %s: checkpoint ticks not increasing at line %d"
                    % (block["name"], lineno)
                )
            cp = {
                "tick": tick,
                "expected": int(m.group(2)),
                "observed": int(m.group(3)),
                "result": m.group(4),
            }
            block["checkpoints"].append(cp)
            if cp["result"] == "FAIL" and block["first_divergent_tick"] is None:
                block["first_divergent_tick"] = tick
            continue
        m = REPLAY_RESULT.match(line)
        if m:
            if block is None:
                problems.append(
                    "REPLAY_RESULT at line %d outside a replay block" % lineno
                )
                continue
            if block["result"] is not None:
                problems.append(
                    "replay %s: second REPLAY_RESULT at line %d"
                    % (block["name"], lineno)
                )
                continue
            block["result"] = m.group(1)
            block["reason"] = m.group(2)
            close_block(lineno)
            continue
    if block is not None:
        close_block(len(lines) + 1)
    if not replays and not problems:
        return {
            "result": "UNPARSEABLE",
            "reason": "no REPLAY lines in the replay log",
            "replays": [],
        }
    if problems:
        return {
            "result": "UNPARSEABLE",
            "reason": "; ".join(problems),
            "replays": replays,
        }
    failed = [r for r in replays if r["result"] == "FAIL"]
    if failed:
        first = failed[0]
        return {
            "result": "FAIL",
            "reason": "replay %s diverged%s: %s"
            % (
                first["name"],
                (
                    " at tick %d" % first["first_divergent_tick"]
                    if first["first_divergent_tick"] is not None
                    else " before stepping"
                ),
                first["reason"],
            ),
            "replays": replays,
        }
    return {
        "result": "PASS",
        "reason": "%d replay(s) verified, all checkpoints match" % len(replays),
        "replays": replays,
    }


def build_report(args):
    failures = []
    tree = os.path.abspath(args.tree)

    # Commit: explicit verified ref, else the tree's sync file. Never typed.
    if args.commit:
        commit, commit_source = args.commit, "cli-verified-live-ref"
    else:
        commit, commit_source = commit_from_tree(tree)
        if commit is None:
            failures.append(
                "cannot determine commit: .github-sync.json %s; pass "
                "--commit with the live ref verified via the GitHub API"
                % commit_source
            )
            commit = None

    # Suite universe from CMake, never docs.
    try:
        expected, cmake_path = cmake_suites(tree)
    except GateReportError as e:
        failures.append(str(e))
        expected, cmake_path = [], os.path.join(tree, "CMakeLists.txt")
    expected_set = set(expected)

    # Gate log (required).
    gate = {"log": os.path.abspath(args.gate_log)}
    if not os.path.isfile(args.gate_log):
        failures.append("gate log not found: %s" % args.gate_log)
        gate["log_sha256"] = None
        parsed = None
    else:
        gate["log_sha256"] = sha256_file(args.gate_log)
        parsed = parse_ctest_log(args.gate_log)

    suites = {}
    if parsed is not None:
        observed = parsed["observations"]
        for name in expected:
            verdicts = observed.get(name, [])
            if not verdicts:
                suites[name] = {"result": "MISSING", "observations": []}
            elif all(v == "Passed" for v in verdicts):
                suites[name] = {"result": "PASS", "observations": verdicts}
            else:
                suites[name] = {"result": "FAIL", "observations": verdicts}
        unexpected = sorted(set(observed) - expected_set)
        for name in unexpected:
            suites[name] = {
                "result": "UNEXPECTED",
                "observations": observed[name],
            }
        missing = sorted(n for n, s in suites.items() if s["result"] == "MISSING")
        failed = sorted(n for n, s in suites.items() if s["result"] == "FAIL")
        if missing:
            failures.append(
                "suites in CMakeLists.txt with no ctest observation: %s"
                % ", ".join(missing)
            )
        if failed:
            failures.append(
                "suites with a non-Pass observation: %s" % ", ".join(failed)
            )
        if unexpected:
            failures.append(
                "suites observed in the log but not in CMakeLists.txt "
                "(log/tree mismatch): %s" % ", ".join(unexpected)
            )
        for name in parsed["failed_section_names"]:
            if name in suites and suites[name]["result"] == "PASS":
                suites[name]["result"] = "FAIL"
                suites[name]["observations"].append("FAILED-section")
                failures.append(
                    "suite %s listed in the ctest FAILED section" % name
                )
            elif name not in suites:
                failures.append(
                    "suite %s listed in the ctest FAILED section but "
                    "observed nowhere else" % name
                )
        gate["ctest_summary"] = parsed["summary"]
        if parsed["summary"] is not None:
            passed_count = sum(1 for s in suites.values() if s["result"] == "PASS")
            if parsed["summary"]["total"] != len(expected):
                failures.append(
                    "ctest summary total (%d) != CMake suite count (%d)"
                    % (parsed["summary"]["total"], len(expected))
                )
            if parsed["summary"]["failed"] != 0:
                failures.append(
                    "ctest summary reports %d failed tests"
                    % parsed["summary"]["failed"]
                )
            if parsed["summary"]["failed"] == 0 and passed_count != len(expected):
                failures.append(
                    "ctest summary claims 0 failed but %d of %d CMake "
                    "suites passed" % (passed_count, len(expected))
                )
        # Checksum: asserted, never advisory.
        checksums = parsed["checksums"]
        if not checksums:
            gate["checksum"] = {
                "printed": None,
                "expected": args.expected_checksum,
                "asserted": True,
                "ok": False,
            }
            failures.append(
                "HOST_BENCH_CHECKSUM missing from the gate log: no "
                "determinism evidence; this is a failure, never a pass"
            )
        elif len(set(checksums)) != 1:
            gate["checksum"] = {
                "printed": checksums,
                "expected": args.expected_checksum,
                "asserted": True,
                "ok": False,
            }
            failures.append(
                "HOST_BENCH_CHECKSUM inconsistent within the log: %s"
                % checksums
            )
        elif checksums[0] != args.expected_checksum:
            gate["checksum"] = {
                "printed": checksums[0],
                "expected": args.expected_checksum,
                "asserted": True,
                "ok": False,
            }
            failures.append(
                "HOST_BENCH_CHECKSUM MOVED: expected %d, printed %d. "
                "STOP: this is a re-baseline event and needs Boss's word "
                "with bisect evidence; do not ship past it."
                % (args.expected_checksum, checksums[0])
            )
        else:
            gate["checksum"] = {
                "printed": checksums[0],
                "expected": args.expected_checksum,
                "asserted": True,
                "ok": True,
            }
    else:
        gate["ctest_summary"] = None
        gate["checksum"] = {
            "printed": None,
            "expected": args.expected_checksum,
            "asserted": True,
            "ok": False,
        }

    suites_passed = sum(1 for s in suites.values() if s["result"] == "PASS")

    # Java log: parsed when present, ABSENT when not run, never claimed.
    if args.java_log:
        java = {"log": os.path.abspath(args.java_log)}
        if not os.path.isfile(args.java_log):
            failures.append("java log not found: %s" % args.java_log)
            java.update({"result": "LOG MISSING", "log_sha256": None})
        else:
            java["log_sha256"] = sha256_file(args.java_log)
            java.update(parse_java_log(args.java_log))
            if java["result"] in ("FAIL", "UNPARSEABLE"):
                failures.append("java gate: %s" % java["reason"])
    else:
        java = {"result": "ABSENT", "log": None, "reason": "java gate not run"}

    # NDK log: REQUIRED before landing (Boss 2026-12-15). Absent fails
    # unless an explicit --allow-absent-ndk waiver is recorded.
    if args.ndk_log:
        ndk = {"log": os.path.abspath(args.ndk_log)}
        if not os.path.isfile(args.ndk_log):
            failures.append("ndk log not found: %s" % args.ndk_log)
            ndk.update({"result": "LOG MISSING", "log_sha256": None})
        else:
            ndk["log_sha256"] = sha256_file(args.ndk_log)
            ndk.update(parse_ndk_log(args.ndk_log))
            if ndk["result"] in ("FAIL", "UNPARSEABLE", "UNAVAILABLE"):
                failures.append("ndk gate: %s" % ndk["reason"])
    elif getattr(args, "allow_absent_ndk", False):
        ndk = {"result": "ABSENT-WAIVED", "log": None,
               "reason": "ndk gate not run; explicit --allow-absent-ndk "
                         "waiver recorded, not a pass"}
    else:
        ndk = {"result": "ABSENT", "log": None,
               "reason": "ndk compile leg not run; required before "
                         "landing (tools/ndk-compile-leg.py)"}
        failures.append("ndk gate: %s" % ndk["reason"])

    # Replay log: same contract. The log is the replay suite's stdout
    # (often the gate log itself); the parser only reads REPLAY* lines.
    if args.replay_log:
        replay = {"log": os.path.abspath(args.replay_log)}
        if not os.path.isfile(args.replay_log):
            failures.append("replay log not found: %s" % args.replay_log)
            replay.update({"result": "LOG MISSING", "log_sha256": None})
        else:
            replay["log_sha256"] = sha256_file(args.replay_log)
            replay.update(parse_replay_log(args.replay_log))
            if replay["result"] in ("FAIL", "UNPARSEABLE"):
                failures.append("replay gate: %s" % replay["reason"])
    else:
        replay = {"result": "ABSENT", "log": None, "reason": "replay gate not run"}

    gate.update(
        {
            "suites_total": len(expected),
            "suites_passed": suites_passed,
            "suites": suites,
            "cmake_lists": os.path.abspath(cmake_path),
            "cmake_lists_sha256": (
                sha256_file(cmake_path) if os.path.isfile(cmake_path) else None
            ),
        }
    )

    verdict = "PASS" if not failures else "FAIL"
    report = {
        "report_version": REPORT_VERSION,
        "generator": GENERATOR_VERSION,
        "generated_at_utc": datetime.now(timezone.utc).isoformat(),
        "commit": commit,
        "commit_source": commit_source,
        "tree": tree,
        "verdict": verdict,
        "failures": failures,
        "host": {"gate": gate, "java": java, "ndk": ndk},
        "replay": replay,
        # This generator covers host evidence only. Emulator and Pixel
        # sections are explicit NOT RUN so no consumer mistakes absence
        # for a pass; P3/P4 own those evidence paths.
        "emulator": {"result": "NOT RUN", "note": "no emulator evidence consumed by this generator"},
        "pixel": {
            "passive": {"result": "NOT OBSERVED", "note": "no Pixel evidence consumed by this generator"},
            "interactive": {"result": "NOT TESTED ON DEVICE", "note": "no Pixel evidence consumed by this generator"},
        },
    }
    return report


def main(argv=None):
    here = os.path.dirname(os.path.abspath(__file__))
    default_tree = os.path.dirname(here)
    parser = argparse.ArgumentParser(
        description="Emit one machine-readable JSON gate report from "
        "already-run gate logs. Never runs or modifies any gate."
    )
    parser.add_argument("--gate-log", required=True, help="ctest gate log (already run)")
    parser.add_argument("--java-log", help="java gate log (already run); absent = ABSENT")
    parser.add_argument("--ndk-log", help="ndk compile-leg log (already run); "
                        "REQUIRED before landing, absent fails")
    parser.add_argument("--allow-absent-ndk", action="store_true",
                        help="explicit waiver: record ABSENT-WAIVED instead "
                             "of failing when no --ndk-log is supplied; "
                             "never renders as a pass")
    parser.add_argument("--replay-log", help="replay log (replay suite stdout, already run); absent = ABSENT")
    parser.add_argument("--tree", default=default_tree, help="repo tree root (default: parent of tools/)")
    parser.add_argument("--commit", help="full SHA of the live ref, verified via the GitHub API")
    parser.add_argument("--expected-checksum", type=int, default=DEFAULT_EXPECTED_CHECKSUM,
                        help="expected HOST_BENCH_CHECKSUM (default 2796; changing it is a re-baseline)")
    parser.add_argument("--out", default="gate-report.json", help="output JSON path")
    args = parser.parse_args(argv)

    report = build_report(args)
    with open(args.out, "w", encoding="utf-8") as f:
        json.dump(report, f, indent=2, sort_keys=False)
        f.write("\n")

    gate = report["host"]["gate"]
    print("gate-report: commit=%s verdict=%s suites=%d/%d checksum=%s java=%s ndk=%s replay=%s"
          % (report["commit"], report["verdict"], gate["suites_passed"],
             gate["suites_total"], gate["checksum"]["printed"],
             report["host"]["java"]["result"], report["host"]["ndk"]["result"],
             report["replay"]["result"]))
    print("gate-report: wrote %s" % os.path.abspath(args.out))
    if report["failures"]:
        for failure in report["failures"]:
            print("GATE-REPORT FAILURE: %s" % failure, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
