#!/usr/bin/env python3
"""Static wiring check for the Windows gate (tools/verify-gameplay.ps1).

Catches drift that would otherwise show up only as a broken or silently
skipped gate run:

  - every runner named in the gate's foreach list has tests/run-<name>.cmd
  - every such .cmd compiles a source file that exists
  - entry-state is in the gate, the CMake target matches, and its source exists
  - the known-failure classifier step is present and counts runner failures
    through $runnerFailed (not $failed)
  - every registry row names a test the gate actually runs (else it is STALE)
  - the registry parses with the classifier's own loader
  - runner names are unique

Read-only. Exit 0 when every check passes; exit 1 listing each violation.
Run from anywhere: paths are resolved from this file's location.
"""
import importlib.util
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GATE = os.path.join(ROOT, "tools", "verify-gameplay.ps1")
CMAKE = os.path.join(ROOT, "CMakeLists.txt")
REGISTRY = os.path.join(ROOT, "tests", "known_failures.tsv")

_spec = importlib.util.spec_from_file_location("known_failures", os.path.join(ROOT, "tools", "known-failures.py"))
kf = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(kf)

problems = []
checks = 0


def check(ok, message):
    global checks
    checks += 1
    if not ok:
        problems.append(message)


def read(path):
    with open(path, "rb") as fh:
        return fh.read().decode("utf-8", errors="replace")


def gate_runners(text):
    """Names from the single `foreach($runner in @(...))` list in the gate."""
    match = re.search(r"foreach\(\$runner in @\((.*?)\)\)", text)
    if not match:
        return None
    return re.findall(r"'([^']+)'", match.group(1))


gate_text = read(GATE)
runners = gate_runners(gate_text)
check(runners is not None, "gate: foreach($runner in @(...)) list not found")
runners = runners or []

check(len(runners) == len(set(runners)),
      "gate: duplicate runner names: " + ", ".join(sorted({r for r in runners if runners.count(r) > 1})))
check("entry-state" in runners, "gate: entry-state is not in the runner list")

for name in runners:
    cmd = os.path.join(ROOT, "tests", f"run-{name}.cmd")
    check(os.path.isfile(cmd), f"gate: runner {name} has no tests/run-{name}.cmd")
    if not os.path.isfile(cmd):
        continue
    sources = re.findall(r"\\(tests\\[^\s\"]+?\.cpp)", read(cmd))
    for src in sources:
        rel = src.replace("\\", "/")
        check(os.path.isfile(os.path.join(ROOT, rel)),
              f"tests/run-{name}.cmd compiles {rel}, which does not exist")

# Entry-state wiring is specific: the .cmd, the source, and the CMake target agree.
cmd_text = read(os.path.join(ROOT, "tests", "run-entry-state.cmd")) if os.path.isfile(
    os.path.join(ROOT, "tests", "run-entry-state.cmd")) else ""
check("tests\\entry_state_tests.cpp" in cmd_text, "run-entry-state.cmd does not compile tests\\entry_state_tests.cpp")
check(os.path.isfile(os.path.join(ROOT, "tests", "entry_state_tests.cpp")), "tests/entry_state_tests.cpp missing")
check(os.path.isfile(os.path.join(ROOT, "tests", "entry_state_fixtures.h")), "tests/entry_state_fixtures.h missing")
cmake_text = read(CMAKE)
check(re.search(r"add_executable\(entry_state_tests tests/entry_state_tests\.cpp\)", cmake_text) is not None,
      "CMakeLists.txt: entry_state_tests executable missing or points elsewhere")
check(re.search(r"add_test\(NAME entry_state COMMAND entry_state_tests\)", cmake_text) is not None,
      "CMakeLists.txt: entry_state ctest entry missing")

# The classifier step must exist and count runner exits separately.
check("tools\\known-failures.py" in gate_text, "gate: known-failures.py step not invoked")
check("$runnerFailed++" in gate_text, "gate: runner exit codes are not counted via $runnerFailed")
check("$runnerFailed=0" in gate_text, "gate: $runnerFailed is not initialised before the runner loop")
check("known-failure-verdict.txt" in gate_text, "gate: verdict file is not surfaced")
# JUnit totals must come only from results written by this run (stale XML once reported as current).
check("$gateStart=Get-Date" in gate_text, "gate: run start time is not recorded")
check("LastWriteTime -ge $gateStart" in gate_text, "gate: JUnit totals are not limited to this run's results")

# Registry: parses, and every row names a test the gate runs.
try:
    registry = kf.load_registry(REGISTRY)
    check(True, "")
except ValueError as exc:
    registry = {}
    check(False, f"registry does not parse: {exc}")
for name in registry:
    check(name in runners, f"registry row {name} names a test the gate does not run (would be STALE forever)")

# Coverage gap (informational, not a failure): ctest targets with no Windows gate runner.
# Adding a suite to the gate is a policy decision, so this only reports it.
def norm(name):
    s = name.lower().replace("_", "-")
    for suffix in ("-tests", "-test"):
        if s.endswith(suffix):
            s = s[: -len(suffix)]
    return s


ctest_targets = re.findall(r"add_test\(NAME (\S+) COMMAND (\S+)\)", cmake_text)
gate_norm = {norm(r) for r in runners}
ctest_only = sorted(name for name, exe in ctest_targets
                    if norm(name) not in gate_norm and norm(exe) not in gate_norm)

print(f"{checks - len(problems)} gate-wiring checks passed; "
      f"{len(runners)} runners; {len(registry)} registry rows; {len(ctest_targets)} ctest targets")
if ctest_only:
    print(f"WARN: {len(ctest_only)} ctest targets have no Windows gate runner (not failing; policy decision):")
    for name in ctest_only:
        print("   " + name)
if problems:
    for p in problems:
        print("FAIL: " + p)
    sys.exit(1)
sys.exit(0)
