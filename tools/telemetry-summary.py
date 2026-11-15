#!/usr/bin/env python3
"""Summarize passive Pixel telemetry records (validation system P4).

Reads telemetry-*.jsonl files (one JSON object per line, schema v1)
from app-specific storage and prints one JSON summary: sessions,
per-kind counts, per-scenario window counts, thermal histogram,
sequence duplicates, and INSTRUMENTED *candidates* for the coverage
manifest. Candidates are never promotions: the manifest rules in
docs/validation/coverage-manifest.md require a criteria check before
any status moves, and this tool never writes the manifest.

A malformed line is fatal, except a torn tail: a final line without
a trailing newline that fails to parse (a write interrupted by
process death) is counted as torn_tail and skipped, never silently
repaired. Unknown schema versions are fatal: readers reject what
they do not understand.

Usage:
  telemetry-summary.py [--commit SHA] <file.jsonl>... | <dir>...
  telemetry-summary.py --selftest
The --commit value is operator-supplied build provenance: telemetry
records carry commit:null because the build does not embed its
commit. A summary without --commit says so explicitly.
"""
import json
import os
import sys
import tempfile

SCHEMA_VERSION = 1
KINDS = ("session", "frame_window", "timing_window", "thermal")
REQUIRED = {
    "session": ("package", "version_name", "version_code", "model", "sdk", "abi", "commit", "unix_ms"),
    "frame_window": ("samples", "mode", "scene", "width", "height", "scenario",
                     "cpu_mean_ms", "cpu_p95_ms", "cpu_p99_ms", "cpu_max_ms",
                     "gpu_span_mean_ms", "gpu_samples", "draws_mean", "uploads_mean", "upload_bytes_mean"),
    "timing_window": ("samples", "callback_p50_ms", "callback_p95_ms", "callback_p99_ms", "callback_max_ms",
                      "submission_p50_ms", "submission_p95_ms", "submission_p99_ms",
                      "boss_state", "players", "unix_ms"),
    "thermal": ("status", "headroom", "fps_cap", "height_cap", "unix_ms"),
}
# Mechanical candidate rules (see docs/validation/telemetry-design.md
# section 6). Each rule names the evidence it needs and the caveat a
# criteria check must still settle. No rule promotes anything.
RULES = (
    ("R1", ("F16", "F17"), "frame_window present: render-cost measurements exist; criteria check owed"),
    ("R2", ("F04", "F05"), "frame_window with scenario golden_chicken_four: 4-player live-fight rendering measured; boss identity is not recorded"),
    ("R3", ("F27",), "thermal present: thermal decisions logged with inputs"),
    ("R4", ("F16",), "timing_window present: callback/submission measurements exist"),
)


class Malformed(Exception):
    pass


def parse_file(path, summary):
    with open(path, "r", encoding="utf-8") as handle:
        text = handle.read()
    lines = text.split("\n")
    torn_tail = False
    if lines and lines[-1] == "":
        lines.pop()
    elif lines:
        # No trailing newline: the last line may be a torn write.
        try:
            json.loads(lines[-1])
        except (ValueError, UnicodeDecodeError):
            torn_tail = True
            summary["torn_tail_lines"] += 1
            lines.pop()
    for number, line in enumerate(lines, 1):
        if line.strip() == "":
            raise Malformed("%s:%d: blank line" % (path, number))
        try:
            record = json.loads(line)
        except ValueError as exc:
            raise Malformed("%s:%d: invalid JSON: %s" % (path, number, exc))
        if not isinstance(record, dict):
            raise Malformed("%s:%d: record is not a JSON object" % (path, number))
        if record.get("v") != SCHEMA_VERSION:
            raise Malformed("%s:%d: unknown schema version %r" % (path, number, record.get("v")))
        kind = record.get("kind")
        if kind not in KINDS:
            raise Malformed("%s:%d: unknown kind %r" % (path, number, kind))
        for field in ("seq",) + REQUIRED[kind]:
            if field not in record:
                raise Malformed("%s:%d: %s record missing field %r" % (path, number, kind, field))
        if kind == "session" and record.get("commit") is not None:
            raise Malformed("%s:%d: session commit must be null (builds do not embed it)" % (path, number))
        summary["records"] += 1
        summary["counts"][kind] += 1
        key = (kind, record["seq"])
        if key in summary["_seen"]:
            summary["duplicate_sequences"].append({"kind": kind, "seq": record["seq"], "file": path})
        summary["_seen"].add(key)
        if kind == "session":
            summary["sessions"].append({
                "file": path, "package": record["package"], "version_name": record["version_name"],
                "version_code": record["version_code"], "model": record["model"], "sdk": record["sdk"],
                "abi": record["abi"], "unix_ms": record["unix_ms"],
            })
        elif kind == "frame_window":
            scenario = record["scenario"]
            summary["scenarios"][scenario] = summary["scenarios"].get(scenario, 0) + 1
        elif kind == "thermal":
            status = record["status"]
            summary["thermal_statuses"][str(status)] = summary["thermal_statuses"].get(str(status), 0) + 1
    return torn_tail


def suggest(summary):
    candidates = {}
    counts = summary["counts"]
    scenarios = summary["scenarios"]
    fired = set()
    if counts["frame_window"] > 0:
        fired.add("R1")
    if scenarios.get("golden_chicken_four", 0) > 0:
        fired.add("R2")
    if counts["thermal"] > 0:
        fired.add("R3")
    if counts["timing_window"] > 0:
        fired.add("R4")
    for rule_id, features, caveat in RULES:
        if rule_id not in fired:
            continue
        for feature in features:
            candidates.setdefault(feature, []).append({"rule": rule_id, "caveat": caveat})
    return [{"feature": feature, "status_candidate": "INSTRUMENTED",
             "rules": candidates[feature],
             "note": "Candidate only. Promotion requires the criteria check in docs/validation/coverage-manifest.md."}
            for feature in sorted(candidates)]


def summarize(paths, commit):
    summary = {
        "tool": "telemetry-summary",
        "schema_version": SCHEMA_VERSION,
        "commit": commit if commit else "UNSTATED (operator-supplied provenance required)",
        "files": [],
        "records": 0,
        "torn_tail_lines": 0,
        "counts": {kind: 0 for kind in KINDS},
        "sessions": [],
        "scenarios": {},
        "thermal_statuses": {},
        "duplicate_sequences": [],
        "_seen": set(),
    }
    files = []
    for path in paths:
        if os.path.isdir(path):
            for name in sorted(os.listdir(path)):
                if name.startswith("telemetry-") and name.endswith(".jsonl"):
                    files.append(os.path.join(path, name))
        else:
            files.append(path)
    if not files:
        raise Malformed("no telemetry-*.jsonl files found")
    for path in files:
        summary["files"].append(path)
        parse_file(path, summary)
    summary["manifest_candidates"] = suggest(summary)
    del summary["_seen"]
    return summary


def selftest():
    failures = []
    def check(ok, why):
        if not ok:
            failures.append(why)
    good = "\n".join([
        '{"v":1,"kind":"session","seq":0,"package":"com.ramentime.controllers","version_name":"0.1.20","version_code":20,"model":"Pixel 10 Pro XL","sdk":37,"abi":"arm64-v8a","commit":null,"unix_ms":1792400000000}',
        '{"v":1,"kind":"frame_window","seq":1,"samples":120,"mode":2,"scene":0,"width":2243,"height":1080,"scenario":"courtyard","cpu_mean_ms":16.500000,"cpu_p95_ms":17.500000,"cpu_p99_ms":18.500000,"cpu_max_ms":19.500000,"gpu_span_mean_ms":7.500000,"gpu_samples":30,"draws_mean":410.500000,"uploads_mean":12.250000,"upload_bytes_mean":274512.000000}',
        '{"v":1,"kind":"frame_window","seq":2,"samples":120,"mode":2,"scene":0,"width":2243,"height":1080,"scenario":"golden_chicken_four","cpu_mean_ms":16.500000,"cpu_p95_ms":17.500000,"cpu_p99_ms":18.500000,"cpu_max_ms":19.500000,"gpu_span_mean_ms":-1.000000,"gpu_samples":0,"draws_mean":410.500000,"uploads_mean":12.250000,"upload_bytes_mean":274512.000000}',
        '{"v":1,"kind":"timing_window","seq":1,"samples":600,"callback_p50_ms":16.667000,"callback_p95_ms":17.500000,"callback_p99_ms":18.250000,"callback_max_ms":33.000000,"submission_p50_ms":0.500000,"submission_p95_ms":0.750000,"submission_p99_ms":1.000000,"boss_state":2,"players":4,"unix_ms":1792400001000}',
        '{"v":1,"kind":"thermal","seq":1,"status":2,"headroom":0.500000,"fps_cap":60,"height_cap":900,"unix_ms":1792400002000}',
        '{"v":1,"kind":"thermal","seq":2,"status":0,"headroom":null,"fps_cap":60,"height_cap":900,"unix_ms":1792400012000}',
    ]) + "\n"
    with tempfile.TemporaryDirectory() as tmp:
        path = os.path.join(tmp, "telemetry-000001.jsonl")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(good)
        out = summarize([path], "deadbeef")
        check(out["records"] == 6, "six records counted")
        check(out["counts"] == {"session": 1, "frame_window": 2, "timing_window": 1, "thermal": 2}, "per-kind counts")
        check(out["scenarios"] == {"courtyard": 1, "golden_chicken_four": 1}, "per-scenario counts")
        check(out["thermal_statuses"] == {"2": 1, "0": 1}, "thermal histogram")
        check(len(out["sessions"]) == 1 and out["sessions"][0]["model"] == "Pixel 10 Pro XL", "session labels kept")
        check(out["commit"] == "deadbeef", "operator commit kept")
        check(out["duplicate_sequences"] == [], "no duplicates in the good fixture")
        got = {c["feature"]: sorted(r["rule"] for r in c["rules"]) for c in out["manifest_candidates"]}
        check(got == {"F04": ["R2"], "F05": ["R2"], "F16": ["R1", "R4"], "F17": ["R1"], "F27": ["R3"]}, "candidate rules fire exactly: %r" % (got,))
        # Torn tail: last line without a trailing newline, unparseable.
        with open(path, "a", encoding="utf-8") as handle:
            handle.write('{"v":1,"kind":"thermal","seq":3,"status":1,"headro')
        out2 = summarize([path], None)
        check(out2["torn_tail_lines"] == 1, "torn tail counted")
        check(out2["records"] == 6, "torn tail adds no record")
        check(out2["commit"].startswith("UNSTATED"), "missing commit is explicit")
        # Duplicate sequences are flagged, not fatal.
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(good + good.split("\n")[1] + "\n")
        out3 = summarize([path], None)
        check(len(out3["duplicate_sequences"]) == 1 and out3["duplicate_sequences"][0]["seq"] == 1, "duplicate flagged")
        # Fatal cases: bad version, bad kind, missing field, mid-file garbage.
        for name, blob in (
            ("bad version", '{"v":2,"kind":"session","seq":0}\n'),
            ("bad kind", '{"v":1,"kind":"nope","seq":0}\n'),
            ("missing field", '{"v":1,"kind":"thermal","seq":1,"status":0}\n'),
            ("mid-file garbage", good + "not json\n" + good.split("\n")[1] + "\n"),
            ("non-null commit", '{"v":1,"kind":"session","seq":0,"package":"p","version_name":"v","version_code":1,"model":"m","sdk":37,"abi":"a","commit":"abc","unix_ms":1}\n'),
        ):
            with open(path, "w", encoding="utf-8") as handle:
                handle.write(blob)
            try:
                summarize([path], None)
                check(False, name + " must fail")
            except Malformed:
                pass
        # Directory input picks up only telemetry-*.jsonl, sorted.
        with open(os.path.join(tmp, "notes.txt"), "w", encoding="utf-8") as handle:
            handle.write("not telemetry\n")
        with open(path, "w", encoding="utf-8") as handle:
            handle.write(good)
        out4 = summarize([tmp], None)
        check(out4["files"] == [path], "directory input selects telemetry files only")
    if failures:
        print("telemetry-summary selftest FAILED:")
        for failure in failures:
            print("  - " + failure)
        return 1
    print("telemetry-summary selftest: PASS")
    return 0


def main(argv):
    args = argv[1:]
    if "--selftest" in args:
        return selftest()
    commit = None
    paths = []
    i = 0
    while i < len(args):
        if args[i] == "--commit" and i + 1 < len(args):
            commit = args[i + 1]
            i += 2
        else:
            paths.append(args[i])
            i += 1
    if not paths:
        print("usage: telemetry-summary.py [--commit SHA] <file.jsonl>... | <dir>...", file=sys.stderr)
        return 2
    try:
        summary = summarize(paths, commit)
    except Malformed as exc:
        print("telemetry-summary: %s" % (exc,), file=sys.stderr)
        return 2
    except OSError as exc:
        print("telemetry-summary: %s" % (exc,), file=sys.stderr)
        return 2
    print(json.dumps(summary, indent=1, sort_keys=True))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
