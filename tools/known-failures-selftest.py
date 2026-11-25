#!/usr/bin/env python3
"""Self-test for tools/known-failures.py.

Every case builds its own temporary evidence folder and registry, so the
test never reads real gate output and never depends on the repo state.
Sections:
  A. verdict classification (each verdict, each edge of the signature rule)
  B. input decoding (UTF-8, UTF-16 with BOM, UTF-8 BOM, CRLF, malformed rows)
  C. registry validation (format, duplicates, empty fields, missing file)
  D. gate-level exit status (the rules that decide whether the suite passes)
  E. command-line behaviour, run as a real subprocess
"""
import contextlib
import importlib.util
import io
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
CLI = os.path.join(HERE, "known-failures.py")
spec = importlib.util.spec_from_file_location("known_failures", CLI)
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


def write_bytes(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "wb") as fh:
        fh.write(data)


def encode(text, encoding):
    if encoding == "utf-16":
        return b"\xff\xfe" + text.encode("utf-16-le")
    if encoding == "utf-8-bom":
        return b"\xef\xbb\xbf" + text.encode("utf-8")
    return text.encode("utf-8")


def make_evidence(root, codes, logs=None, encoding="utf-8", eol="\n"):
    os.makedirs(root, exist_ok=True)
    exit_text = "".join(f"{n}={c}{eol}" for n, c in codes.items())
    write_bytes(os.path.join(root, "exit-codes.txt"), encode(exit_text, encoding))
    for name, text in (logs or {}).items():
        write_bytes(os.path.join(root, f"{name}.log"), encode(text, encoding))
    return root


def make_registry(path, text, encoding="utf-8"):
    write_bytes(path, encode(text, encoding))
    return path


def classify_map(registry_path, evidence):
    registry = kf.load_registry(registry_path)
    rows = kf.classify(registry, kf.load_exit_codes(evidence), evidence)
    return {name: (verdict, detail) for verdict, name, detail in rows}


def main_quiet(args):
    """Run the classifier CLI in-process without spamming the self-test output."""
    buf = io.StringIO()
    with contextlib.redirect_stdout(buf):
        return kf.main(args)


def expect_raises(exc_type, fn, name):
    try:
        fn()
    except exc_type:
        check(True, name)
    except Exception as exc:  # wrong exception type is a failure, not a pass
        check(False, f"{name}: raised {type(exc).__name__} instead of {exc_type.__name__}")
    else:
        check(False, f"{name}: no exception raised")


with tempfile.TemporaryDirectory() as tmp:
    REG = make_registry(os.path.join(tmp, "reg.tsv"),
                        "# comment line\n\n"
                        "qa-lab\tDEF-1\tsample check\n"
                        "arena\tDEF-2\tarena wrong\n"
                        "retired-test\tDEF-3\tgone\n"
                        "exit-only\tDEF-4\texit:7\n")

    # ---------------- A. verdict classification ----------------
    ev = make_evidence(
        os.path.join(tmp, "A1"),
        {"ok-test": 0, "qa-lab": 1, "arena": 1, "brand-new": 1, "retired-test": 0, "uncaught": 3},
        logs={
            "qa-lab": "noise line\nFAIL: sample check\n",
            "arena": "FAIL: arena now different\n",
            "brand-new": "FAIL: fresh regression\n",
            "retired-test": "all good\n",
        },
    )
    m = classify_map(REG, ev)
    check(m["ok-test"][0] == "PASS", "A: passing unregistered test is PASS")
    check(m["qa-lab"][0] == "KNOWN", "A: registered failure with same signature is KNOWN")
    check(m["arena"][0] == "CHANGED", "A: registered failure with changed signature is CHANGED")
    check(m["brand-new"][0] == "NEW", "A: unregistered failure is NEW")
    check(m["retired-test"][0] == "RETIRE", "A: registered test that now passes is RETIRE")
    check(m["uncaught"][0] == "NEW" and "exit:3" in m["uncaught"][1], "A: no FAIL line falls back to exit:3")
    check(m["exit-only"][0] == "STALE", "A: registry row absent from the run is STALE")

    # Exit-code signature is matched when a registry row names it.
    ev_exit = make_evidence(os.path.join(tmp, "A2"), {"exit-only": 7})
    check(classify_map(REG, ev_exit)["exit-only"][0] == "KNOWN", "A: registered exit:N signature is KNOWN")
    ev_exit_bad = make_evidence(os.path.join(tmp, "A3"), {"exit-only": 8})
    check(classify_map(REG, ev_exit_bad)["exit-only"][0] == "CHANGED", "A: exit code change is CHANGED")

    # The FIRST FAIL line is the signature; later ones do not matter.
    ev_first = make_evidence(os.path.join(tmp, "A4"), {"qa-lab": 1},
                             logs={"qa-lab": "FAIL: sample check\nFAIL: something else\n"})
    check(classify_map(REG, ev_first)["qa-lab"][0] == "KNOWN", "A: first FAIL line is the signature")

    # Trailing whitespace on the FAIL line is not part of the signature.
    ev_ws = make_evidence(os.path.join(tmp, "A5"), {"qa-lab": 1},
                          logs={"qa-lab": "FAIL: sample check   \n"})
    check(classify_map(REG, ev_ws)["qa-lab"][0] == "KNOWN", "A: trailing whitespace is stripped from the signature")

    # A substring of the signature is not a match (no prefix matching).
    ev_sub = make_evidence(os.path.join(tmp, "A6"), {"qa-lab": 1},
                           logs={"qa-lab": "FAIL: sample check extended\n"})
    check(classify_map(REG, ev_sub)["qa-lab"][0] == "CHANGED", "A: a longer signature does not match by prefix")

    # A line that merely contains FAIL is not a signature line.
    ev_mid = make_evidence(os.path.join(tmp, "A7"), {"brand-new": 1},
                           logs={"brand-new": "summary: 2 FAIL: items were noted\n"})
    check(classify_map(REG, ev_mid)["brand-new"][1].endswith("exit:1"),
          "A: FAIL mid-line is not a signature; falls back to exit:1")

    # Signature with punctuation and unicode survives intact.
    REG2 = make_registry(os.path.join(tmp, "reg2.tsv"), "uni\tDEF-9\tcheck ✓ (n=3): µs\n")
    ev_uni = make_evidence(os.path.join(tmp, "A8"), {"uni": 1},
                           logs={"uni": "FAIL: check ✓ (n=3): µs\n"}, encoding="utf-8")
    check(classify_map(REG2, ev_uni)["uni"][0] == "KNOWN", "A: punctuated and unicode signatures match")

    # A registered test that is KNOWN must not change its verdict when another test is NEW.
    ev_mixed = make_evidence(os.path.join(tmp, "A9"), {"qa-lab": 1, "brand-new": 1},
                             logs={"qa-lab": "FAIL: sample check\n", "brand-new": "FAIL: x\n"})
    mm = classify_map(REG, ev_mixed)
    check(mm["qa-lab"][0] == "KNOWN" and mm["brand-new"][0] == "NEW", "A: verdicts are independent per test")

    # ---------------- B. input decoding ----------------
    for enc in ("utf-16", "utf-8-bom", "utf-8"):
        ev_enc = make_evidence(os.path.join(tmp, f"B-{enc}"), {"qa-lab": 1},
                               logs={"qa-lab": "FAIL: sample check\n"}, encoding=enc)
        check(classify_map(REG, ev_enc)["qa-lab"][0] == "KNOWN", f"B: {enc} log is decoded and matched")

    ev_crlf = make_evidence(os.path.join(tmp, "B-crlf"), {"qa-lab": 1, "ok-test": 0},
                            logs={"qa-lab": "FAIL: sample check\r\n"}, eol="\r\n")
    cm = classify_map(REG, ev_crlf)
    check(cm["qa-lab"][0] == "KNOWN" and cm["ok-test"][0] == "PASS", "B: CRLF exit-codes and CRLF logs are read")

    ev_junk = os.path.join(tmp, "B-junk")
    make_evidence(ev_junk, {"qa-lab": 1})
    write_bytes(os.path.join(ev_junk, "exit-codes.txt"),
                b"not a row\nqa-lab=1\nok-test=0\n")
    codes = kf.load_exit_codes(ev_junk)
    check(codes == {"qa-lab": 1, "ok-test": 0}, "B: lines without '=' are ignored, valid rows kept")

    ev_bad_code = os.path.join(tmp, "B-badcode")
    make_evidence(ev_bad_code, {})
    write_bytes(os.path.join(ev_bad_code, "exit-codes.txt"), b"qa-lab=one\n")
    expect_raises(ValueError, lambda: kf.load_exit_codes(ev_bad_code), "B: non-integer exit code is rejected")

    ev_noname = os.path.join(tmp, "B-noname")
    make_evidence(ev_noname, {})
    write_bytes(os.path.join(ev_noname, "exit-codes.txt"), b"=3\n")
    expect_raises(ValueError, lambda: kf.load_exit_codes(ev_noname), "B: row with empty test name is rejected")

    # ---------------- C. registry validation ----------------
    bad_cols = make_registry(os.path.join(tmp, "bad_cols.tsv"), "qa-lab\tDEF-1\n")
    expect_raises(ValueError, lambda: kf.load_registry(bad_cols), "C: two-column row is rejected")

    empty_sig = make_registry(os.path.join(tmp, "empty_sig.tsv"), "qa-lab\tDEF-1\t\n")
    expect_raises(ValueError, lambda: kf.load_registry(empty_sig), "C: empty signature is rejected")

    dup = make_registry(os.path.join(tmp, "dup.tsv"), "qa-lab\tDEF-1\ta\nqa-lab\tDEF-2\tb\n")
    expect_raises(ValueError, lambda: kf.load_registry(dup), "C: duplicate test entry is rejected")

    check(kf.load_registry(os.path.join(tmp, "missing.tsv")) == {},
          "C: missing registry means no known failures (empty, not an error)")

    crlf_reg = make_registry(os.path.join(tmp, "crlf.tsv"), "qa-lab\tDEF-1\tsample check\r\n")
    check(kf.load_registry(crlf_reg).get("qa-lab") == ("DEF-1", "sample check"),
          "C: CRLF registry rows parse")

    # ---------------- D. gate-level exit status ----------------
    # D1: only registered, unchanged failures -> green. This is the whole point.
    ev_known = make_evidence(os.path.join(tmp, "D1"), {"qa-lab": 1, "arena": 1},
                             logs={"qa-lab": "FAIL: sample check\n", "arena": "FAIL: arena wrong\n"})
    reg_known = make_registry(os.path.join(tmp, "regD1.tsv"), "qa-lab\tDEF-1\tsample check\narena\tDEF-2\tarena wrong\n")
    check(main_quiet(["--registry", reg_known, "--evidence", ev_known]) == 0,
          "D1: only registered unchanged failures exit 0 (suite green, testing continues)")
    check(os.path.exists(os.path.join(ev_known, "known-failure-verdict.txt")), "D1: verdict file written")

    # D2: each failing verdict alone makes the suite fail.
    ev_new = make_evidence(os.path.join(tmp, "D2a"), {"brand-new": 1}, logs={"brand-new": "FAIL: x\n"})
    check(main_quiet(["--registry", REG, "--evidence", ev_new]) == 1, "D2: a NEW failure fails the suite")
    ev_changed = make_evidence(os.path.join(tmp, "D2b"), {"arena": 1}, logs={"arena": "FAIL: other\n"})
    check(main_quiet(["--registry", REG, "--evidence", ev_changed]) == 1, "D2: a CHANGED signature fails the suite")
    ev_retire = make_evidence(os.path.join(tmp, "D2c"), {"retired-test": 0})
    check(main_quiet(["--registry", REG, "--evidence", ev_retire]) == 1,
          "D2: a registered test that passes fails the suite (retire the row)")

    # D3: STALE alone does not fail (a registry row for a test not in this run).
    ev_stale = make_evidence(os.path.join(tmp, "D3"), {"ok-test": 0})
    check(main_quiet(["--registry", REG, "--evidence", ev_stale]) == 0, "D3: STALE alone does not fail the suite")

    # D4: an empty run must NEVER read as green.
    ev_empty = os.path.join(tmp, "D4")
    make_evidence(ev_empty, {})
    check(main_quiet(["--registry", REG, "--evidence", ev_empty]) == 1, "D4: zero test exit codes fails the suite")

    # D5: missing or unreadable evidence fails the suite.
    check(main_quiet(["--registry", REG, "--evidence", os.path.join(tmp, "nope")]) == 1,
          "D5: missing evidence directory fails the suite")

    # D6: a registry that names a passing test still fails even if others are KNOWN.
    ev_d6 = make_evidence(os.path.join(tmp, "D6"), {"qa-lab": 1, "retired-test": 0},
                          logs={"qa-lab": "FAIL: sample check\n"})
    check(main_quiet(["--registry", REG, "--evidence", ev_d6]) == 1,
          "D6: one RETIRE among KNOWN failures still fails the suite")

    # D7: a malformed registry fails the run, it does not silently become empty.
    check(main_quiet(["--registry", bad_cols, "--evidence", ev_known]) == 1,
          "D7: malformed registry fails the run (not treated as empty)")

    # ---------------- E. command line, as a subprocess ----------------
    def run_cli(*args):
        return subprocess.run([sys.executable, CLI, *args], capture_output=True, text=True, timeout=60,
                              stdin=subprocess.DEVNULL)

    proc = run_cli("--registry", reg_known, "--evidence", ev_known)
    check(proc.returncode == 0, f"E: CLI exits 0 on a green run (got {proc.returncode}: {proc.stderr[:200]})")
    check("suite: GREEN" in proc.stdout, "E: CLI prints a GREEN suite line")
    proc = run_cli("--registry", REG, "--evidence", ev_new)
    check(proc.returncode == 1 and "suite: FAILED" in proc.stdout, "E: CLI exits 1 and prints FAILED on NEW")
    proc = run_cli("--registry", REG, "--evidence", os.path.join(tmp, "missing-dir"))
    check(proc.returncode == 1 and "suite: FAILED" in proc.stdout,
          "E: CLI reports unreadable evidence as FAILED, not a traceback-only exit")
    proc = run_cli("--evidence", ev_known)
    check(proc.returncode != 0, "E: CLI requires --registry")

    verdict_text = open(os.path.join(ev_new, "known-failure-verdict.txt"), encoding="utf-8").read()
    check("NEW" in verdict_text and "suite: FAILED" in verdict_text, "E: verdict file contains rows and suite line")

print(f"{checks - failures} known-failure checks passed")
sys.exit(1 if failures else 0)
