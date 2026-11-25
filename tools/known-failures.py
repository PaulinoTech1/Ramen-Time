#!/usr/bin/env python3
"""Known-failure registry classifier (async validation spec, build step 2).

Decides whether a suite run is acceptable given a registry of confirmed,
filed defects. A registered failure does not stop the run: the suite stays
green while it fails with the exact signature on file. The suite FAILS on:

  NEW          a test failed and has no registry entry
  CHANGED      a test failed with a different signature than its entry
  RETIRE       a registered test passed: the fix landed, retire the entry

Inputs:
  --registry  tests/known_failures.tsv
              columns: test, defect_id, signature   (tab separated)
              `test` is the gate runner name used by verify-gameplay.ps1
              (for example "qa-lab"). Lines starting with # are ignored.
  --evidence  a gate evidence directory containing exit-codes.txt
              (lines "name=code") and one <name>.log per test, as written
              by verify-gameplay.ps1's Invoke-Logged.

Signature: the text after the first "FAIL: " line in the test's log. A
failing test with no such line uses "exit:<code>". Logs may be UTF-16
(Windows PowerShell Tee-Object) or UTF-8; both are read.

Exit status: 0 when every failure is registered and unchanged and no
registered test passes; 1 otherwise. A verdict file is written into the
evidence directory as known-failure-verdict.txt.
"""
import argparse
import os
import sys


def read_text(path):
    with open(path, "rb") as fh:
        raw = fh.read()
    if raw.startswith(b"\xff\xfe"):
        return raw[2:].decode("utf-16-le", errors="replace")
    if raw.startswith(b"\xfe\xff"):
        return raw[2:].decode("utf-16-be", errors="replace")
    if raw.startswith(b"\xef\xbb\xbf"):
        raw = raw[3:]
    return raw.decode("utf-8", errors="replace")


def load_registry(path):
    entries = {}
    if not os.path.exists(path):
        return entries
    for lineno, line in enumerate(read_text(path).splitlines(), 1):
        if not line.strip() or line.lstrip().startswith("#"):
            continue
        parts = line.split("\t")
        if len(parts) != 3:
            raise ValueError(f"{path}:{lineno}: expected 3 tab-separated columns, got {len(parts)}")
        test, defect, signature = (p.strip() for p in parts)
        if not test or not defect or not signature:
            raise ValueError(f"{path}:{lineno}: test, defect_id and signature must be non-empty")
        if test in entries:
            raise ValueError(f"{path}:{lineno}: duplicate registry entry for {test}")
        entries[test] = (defect, signature)
    return entries


def load_exit_codes(evidence_dir):
    path = os.path.join(evidence_dir, "exit-codes.txt")
    codes = {}
    for lineno, line in enumerate(read_text(path).splitlines(), 1):
        if "=" not in line:
            continue
        name, _, code = line.rpartition("=")
        name, code = name.strip(), code.strip()
        if not name:
            raise ValueError(f"{path}:{lineno}: missing test name")
        try:
            codes[name] = int(code)
        except ValueError:
            raise ValueError(f"{path}:{lineno}: exit code for {name} is not an integer: {code!r}") from None
    return codes


def observed_signature(evidence_dir, name, code):
    log = os.path.join(evidence_dir, f"{name}.log")
    if os.path.exists(log):
        for line in read_text(log).splitlines():
            if line.startswith("FAIL: "):
                return line[len("FAIL: "):].strip()
    return f"exit:{code}"


def classify(registry, codes, evidence_dir):
    """Return a list of (verdict, name, detail) tuples, in run order."""
    rows = []
    for name, code in codes.items():
        entry = registry.get(name)
        if code == 0:
            if entry is None:
                rows.append(("PASS", name, ""))
            else:
                defect, _ = entry
                rows.append(("RETIRE", name, f"registered as {defect} but passed; retire the entry"))
            continue
        sig = observed_signature(evidence_dir, name, code)
        if entry is None:
            rows.append(("NEW", name, f"unregistered failure: {sig}"))
        else:
            defect, expected = entry
            if sig == expected:
                rows.append(("KNOWN", name, f"{defect}: {sig}"))
            else:
                rows.append(("CHANGED", name, f"{defect}: expected {expected!r}, observed {sig!r}"))
    for name in registry:
        if name not in codes:
            rows.append(("STALE", name, "registered but absent from this run"))
    return rows


FAILING = {"NEW", "CHANGED", "RETIRE"}


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--registry", required=True)
    parser.add_argument("--evidence", required=True)
    args = parser.parse_args(argv)

    try:
        registry = load_registry(args.registry)
    except (OSError, ValueError) as exc:
        sys.stdout.write(f"suite: FAILED  [cannot read registry: {exc}]\n")
        return 1
    try:
        codes = load_exit_codes(args.evidence)
    except (OSError, ValueError) as exc:
        sys.stdout.write(f"suite: FAILED  [cannot read evidence: {exc}]\n")
        return 1
    if not codes:
        # An empty run must never read as green: zero failures from zero tests is not a pass.
        sys.stdout.write(f"suite: FAILED  [no test exit codes in {args.evidence}]\n")
        return 1
    rows = classify(registry, codes, args.evidence)

    counts = {}
    for verdict, _, _ in rows:
        counts[verdict] = counts.get(verdict, 0) + 1
    suite_ok = not any(v in FAILING for v, _, _ in rows)

    lines = [f"{v:8} {n}  {d}".rstrip() for v, n, d in sorted(rows, key=lambda r: (r[0], r[1]))]
    summary = ", ".join(f"{k}={counts[k]}" for k in sorted(counts))
    lines.append(f"suite: {'GREEN (known failures only)' if suite_ok else 'FAILED'}  [{summary}]")
    report = "\n".join(lines) + "\n"
    sys.stdout.write(report)
    with open(os.path.join(args.evidence, "known-failure-verdict.txt"), "w", encoding="utf-8") as fh:
        fh.write(report)
    return 0 if suite_ok else 1


if __name__ == "__main__":
    sys.exit(main())
