#!/usr/bin/env python3
"""One entry point for the validation-environment test suite.

Runs, in order, every check that guards the async validation tooling:
  1. known-failures-selftest.py   classifier verdicts, decoding, registry, exit rules, CLI
  2. known-failures-mutation.py   the self-test must catch every planted classifier defect
  3. gate-wiring-selftest.py      gate runner list, per-suite .cmd files, CMake, registry
  4. gate-parse-check.ps1         the Windows gate script parses (Windows only)

Each step runs as its own process. The overall exit status is 0 only when
every step exits 0. A step that cannot run (missing interpreter or script) is a
failure, never a skip.
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))


def run(label, argv):
    print(f"== {label}")
    sys.stdout.flush()
    try:
        proc = subprocess.run(argv, cwd=os.path.dirname(HERE), timeout=900, stdin=subprocess.DEVNULL)
    except (OSError, subprocess.SubprocessError) as exc:
        print(f"   could not run: {exc}")
        return False
    ok = proc.returncode == 0
    print(f"   {'OK' if ok else 'FAILED'} (exit {proc.returncode})")
    return ok


def main():
    steps = [
        ("known-failures self-test", [sys.executable, os.path.join(HERE, "known-failures-selftest.py")]),
        ("known-failures mutation check", [sys.executable, os.path.join(HERE, "known-failures-mutation.py")]),
        ("gate wiring check", [sys.executable, os.path.join(HERE, "gate-wiring-selftest.py")]),
    ]
    if os.name == "nt":
        ps = shutil.which("powershell") or "powershell"
        steps.append(("gate parse check",
                      [ps, "-NoProfile", "-File", os.path.join(HERE, "gate-parse-check.ps1")]))

    results = [(label, run(label, argv)) for label, argv in steps]
    failed = [label for label, ok in results if not ok]
    print()
    for label, ok in results:
        print(f"{'PASS' if ok else 'FAIL'}  {label}")
    print(f"validation-env: {'ALL GREEN' if not failed else 'FAILED: ' + ', '.join(failed)}")
    return 0 if not failed else 1


if __name__ == "__main__":
    sys.exit(main())
