#!/usr/bin/env python3
"""Self-test for tools/known-failures.py. Uses temporary evidence folders only."""
import importlib.util
import os
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location("known_failures", os.path.join(HERE, "known-failures.py"))
kf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(kf)

failures = 0
checks = 0


def check(ok, name):
    global failures, checks
    checks += 1
    if not ok:
        failures += 1
        print(f"FAIL: {name}")


def write(path, text, encoding="utf-8"):
    with open(path, "wb") as fh:
        if encoding == "utf-16":
            fh.write(b"\xff\xfe" + text.encode("utf-16-le"))
        else:
            fh.write(text.encode("utf-8"))


def make_evidence(root, codes, logs=None, encoding="utf-8"):
    os.makedirs(root, exist_ok=True)
    write(os.path.join(root, "exit-codes.txt"), "".join(f"{n}={c}\n" for n, c in codes.items()))
    for name, text in (logs or {}).items():
        write(os.path.join(root, f"{name}.log"), text, encoding)
    return root


def verdicts(rows):
    return {name: verdict for verdict, name, _ in rows}


with tempfile.TemporaryDirectory() as tmp:
    reg_path = os.path.join(tmp, "known_failures.tsv")
    write(reg_path, "# header comment\n"
                    "qa-lab\tDEF-1\tsample check\n"
                    "arena\tDEF-2\tarena wrong\n"
                    "retired-test\tDEF-3\tgone\n")
    registry = kf.load_registry(reg_path)
    check(set(registry) == {"qa-lab", "arena", "retired-test"}, "registry loads, comments skipped")

    # Every verdict in one run.
    ev = make_evidence(
        os.path.join(tmp, "run1"),
        {"ok-test": 0, "qa-lab": 1, "arena": 1, "brand-new": 1, "retired-test": 0, "uncaught": 3},
        logs={
            "qa-lab": "noise\nFAIL: sample check\n",            # registered, same signature
            "arena": "FAIL: arena now different\n",             # registered, changed signature
            "brand-new": "FAIL: fresh regression\n",            # no entry
            "retired-test": "all good\n",                       # registered but passing
        },
    )
    rows = kf.classify(registry, kf.load_exit_codes(ev), ev)
    v = verdicts(rows)
    check(v["ok-test"] == "PASS", "passing unregistered test is PASS")
    check(v["qa-lab"] == "KNOWN", "registered failure with same signature is KNOWN")
    check(v["arena"] == "CHANGED", "registered failure with changed signature is CHANGED")
    check(v["brand-new"] == "NEW", "unregistered failure is NEW")
    check(v["retired-test"] == "RETIRE", "registered test that passes is RETIRE")
    check(v["uncaught"] == "NEW", "failure without FAIL line falls back to exit:<code>")
    uncaught = [d for vv, n, d in rows if n == "uncaught"][0]
    check("exit:3" in uncaught, "exit fallback signature is exit:3")
    check(kf.main(["--registry", reg_path, "--evidence", ev]) == 1, "run with NEW/CHANGED/RETIRE exits 1")
    check(os.path.exists(os.path.join(ev, "known-failure-verdict.txt")), "verdict file written")

    # Only registered, unchanged failures: suite stays green (the core promise).
    ev2 = make_evidence(os.path.join(tmp, "run2"), {"qa-lab": 1, "arena": 1},
                        logs={"qa-lab": "FAIL: sample check\n", "arena": "FAIL: arena wrong\n"})
    check(kf.main(["--registry", reg_path, "--evidence", ev2]) == 0,
          "only known, unchanged failures exit 0 (suite green, testing continues)")

    # UTF-16 logs as written by PowerShell Tee-Object.
    ev3 = make_evidence(os.path.join(tmp, "run3"), {"qa-lab": 1},
                        logs={"qa-lab": "FAIL: sample check\n"}, encoding="utf-16")
    check(kf.classify(registry, kf.load_exit_codes(ev3), ev3)[0][0] == "KNOWN",
          "UTF-16 (BOM) log is decoded and matched")

    # Registry entry absent from this run is STALE, reported but not a failure.
    ev4 = make_evidence(os.path.join(tmp, "run4"), {"ok-test": 0})
    rows4 = kf.classify(registry, kf.load_exit_codes(ev4), ev4)
    check(any(v == "STALE" for v, _, _ in rows4), "absent registry entry is reported STALE")
    check(kf.main(["--registry", reg_path, "--evidence", ev4]) == 0, "STALE alone does not fail the suite")

    # Registry validation.
    bad = os.path.join(tmp, "bad.tsv")
    write(bad, "qa-lab\tDEF-1\n")
    try:
        kf.load_registry(bad)
        check(False, "two-column row is rejected")
    except ValueError:
        check(True, "two-column row is rejected")
    dup = os.path.join(tmp, "dup.tsv")
    write(dup, "qa-lab\tDEF-1\ta\nqa-lab\tDEF-2\tb\n")
    try:
        kf.load_registry(dup)
        check(False, "duplicate test entry is rejected")
    except ValueError:
        check(True, "duplicate test entry is rejected")
    check(kf.load_registry(os.path.join(tmp, "missing.tsv")) == {},
          "missing registry means no known failures (empty, not an error)")

print(f"{checks - failures} known-failure checks passed")
sys.exit(1 if failures else 0)
