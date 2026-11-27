#!/usr/bin/env python3
"""Mutation check for tools/known-failures.py.

A self-test is only worth something if it fails when the code is wrong. This
tool plants one deliberate defect per mutant into a scratch copy of the
classifier, runs the self-test against that copy, and requires every mutant to
be CAUGHT (the self-test exits nonzero). A SURVIVED mutant means the self-test
does not guard that rule, and the script exits 1.

The repo files are never modified: each mutant is written to a temporary
directory.
"""
import os
import shutil
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))

# (label, original text, mutated text). Each anchor must occur exactly once.
MUTANTS = [
    ("known-ignores-signature",
     "            if sig == expected:\n",
     "            if True:\n"),
    ("empty-run-is-green",
     "    if not codes:\n",
     "    if False:\n"),
    ("retire-does-not-fail",
     "    suite_ok = not any(v in FAILING for v, _, _ in rows)\n",
     '    suite_ok = not any(v in (FAILING - {"RETIRE"}) for v, _, _ in rows)\n'),
    ("new-does-not-fail",
     "    suite_ok = not any(v in FAILING for v, _, _ in rows)\n",
     '    suite_ok = not any(v in (FAILING - {"NEW"}) for v, _, _ in rows)\n'),
    ("changed-does-not-fail",
     "    suite_ok = not any(v in FAILING for v, _, _ in rows)\n",
     '    suite_ok = not any(v in (FAILING - {"CHANGED"}) for v, _, _ in rows)\n'),
    ("first-fail-line-ignored",
     '            if line.startswith("FAIL: "):\n                return line[len("FAIL: "):].strip()\n',
     '            if line.startswith("FAIL: "):\n                return line[len("FAIL: "):].strip() + "!"\n'),
    ("utf16-not-decoded",
     '    if raw.startswith(b"\\xff\\xfe"):\n        return raw[2:].decode("utf-16-le", errors="replace")\n',
     ""),
    ("signature-prefix-match",
     "            if sig == expected:\n",
     "            if sig.startswith(expected):\n"),
    ("empty-registry-field-accepted",
     "        if not test or not defect or not signature:\n",
     "        if False:\n"),
    ("duplicate-registry-allowed",
     '            raise ValueError(f"{path}:{lineno}: duplicate registry entry for {test}")\n',
     "            pass\n"),
    ("stale-counted-as-failure",
     '            rows.append(("STALE", name, "registered but absent from this run"))\n',
     '            rows.append(("NEW", name, "registered but absent from this run"))\n'),
    ("bad-exit-code-silently-zero",
     '            raise ValueError(f"{path}:{lineno}: exit code for {name} is not an integer: {code!r}") from None\n',
     "            codes[name] = 0\n"),
]


def main():
    source_path = os.path.join(HERE, "known-failures.py")
    selftest_path = os.path.join(HERE, "known-failures-selftest.py")
    original = open(source_path, "rb").read().decode("utf-8")

    survivors = []
    setup_errors = []
    with tempfile.TemporaryDirectory() as tmp:
        for label, old, new in MUTANTS:
            count = original.count(old)
            if count != 1:
                setup_errors.append(f"{label}: anchor occurs {count} times")
                continue
            work = os.path.join(tmp, label)
            os.makedirs(work)
            with open(os.path.join(work, "known-failures.py"), "wb") as fh:
                fh.write(original.replace(old, new).encode("utf-8"))
            shutil.copy(selftest_path, work)
            proc = subprocess.run([sys.executable, os.path.join(work, "known-failures-selftest.py")],
                                  capture_output=True, text=True, timeout=300, stdin=subprocess.DEVNULL)
            caught = proc.returncode != 0
            first = next((ln for ln in proc.stdout.splitlines() if ln.startswith("FAIL:")), "")
            print(f"{'CAUGHT  ' if caught else 'SURVIVED'} {label}  {first}".rstrip())
            if not caught:
                survivors.append(label)

    if setup_errors:
        print("SETUP ERROR (mutant anchors out of date with known-failures.py):")
        for e in setup_errors:
            print("  " + e)
        return 2
    print(f"{len(MUTANTS) - len(survivors)} of {len(MUTANTS)} mutants caught; survivors: {survivors or 'none'}")
    return 1 if survivors else 0


if __name__ == "__main__":
    sys.exit(main())
