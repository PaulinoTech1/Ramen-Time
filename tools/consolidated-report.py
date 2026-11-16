#!/usr/bin/env python3
"""Consolidated validation report generator (P8, validation system).

Consumes ALREADY-PRODUCED validation evidence and emits ONE consolidated
report per commit: machine-readable JSON first, human-readable Markdown
second. It never runs, modifies, or wraps any gate, test, or device
interaction: it reads evidence files produced by tools/gate-report.py
(P1/P2), tools/telemetry-summary.py (P4), the RAMEN QA LAB qa/ records
(P5), and the emulator evidence manifests (P3), plus the coverage
manifest (docs/validation/coverage-manifest.md), and assembles them
into a single report with explicit NOT RUN / NOT TESTED / NOT MEASURED
sections wherever evidence is absent.

Status honesty (non-negotiable, see docs/validation/coverage-manifest.md
and docs/validation/consolidated-reports.md):
  - The tool READS the coverage manifest; it NEVER writes it.
  - VALIDATED requires assertions to pass, never mere encounter. This
    tool derives manifest-status assessments ONLY through the mechanical
    rules in ASSESSMENT RULES below. Every other (feature, context)
    pair gets NO_ASSESSMENT: this report makes no claim about it.
  - Telemetry candidates and QA Lab outcomes are recorded as EVIDENCE.
    They never promote a manifest status on their own; the criteria
    check in the manifest doc is still owed, by a human, per feature.
  - Host evidence never implies device behavior. Emulator evidence never
    implies Pixel behavior. A report section with no evidence says so.

Fail-closed contract:
  - Malformed evidence input (unparseable JSON, wrong schema, missing
    required fields, cross-check contradictions) fails LOUDLY: an error
    to stderr, exit code 2, and NO report file is written. Nothing
    honest can be assembled from evidence that does not parse.
  - Evidence that parses but FAILS (a failed gate, a divergent replay,
    a failed emulator phase, a failed QA check) produces a report with
    verdict FAIL and exit code 1. The failure is machine-readable.
  - Evidence whose commit provably differs from the report commit fails
    the report: evidence from another build must never silently attach
    to this commit. Unstated provenance (telemetry/QA records carry
    commit:null by design) is a recorded warning, never a silent pass.
  - Exit 0 if and only if verdict is PASS.

Usage:
  python3 tools/consolidated-report.py --commit <verified live ref>
      [--tree <repo root>] [--gate-report <gate-report.json>]
      [--telemetry-summary <telemetry-summary.json>]
      [--qa <qa-*.jsonl file or dir> ...]
      [--emulator-evidence <emulator-evidence.json or evidence dir> ...]
      [--manifest <coverage-manifest.md>] [--classification A|B|C|D|E]
      [--features F01,F02,...] [--pixel-commit <SHA>]
      [--out consolidated-report.json] [--markdown consolidated-report.md]

At least one evidence input (--gate-report, --telemetry-summary, --qa,
or --emulator-evidence) is required. --commit defaults to the tree's
.github-sync.json base_commit when omitted, exactly like gate-report.py;
it is never typed from memory.
"""

import argparse
import hashlib
import json
import os
import re
import sys
from datetime import datetime, timezone

REPORT_VERSION = 1
GENERATOR_VERSION = "consolidated-report.py 1.0"

MANIFEST_STATUSES = ("NOT EXERCISED", "EXERCISED", "INSTRUMENTED", "VALIDATED", "FAILED")
GATE_RESULTS = ("PASS", "FAIL", "UNPARSEABLE", "ABSENT", "LOG MISSING")
SUITE_RESULTS = ("PASS", "FAIL", "MISSING", "UNEXPECTED")
QA_KINDS = ("qa_run", "qa_result")
QA_CHECKS = ("replay", "codec", "render")
QA_OUTCOMES = ("PASS", "FAIL", "CANCELLED", "TIMEOUT", "ERROR")
QA_REQUIRED = {
    "qa_run": ("package", "version_name", "version_code", "model", "sdk", "abi",
               "commit", "check", "unix_ms"),
    "qa_result": ("check", "outcome", "started_ms", "finished_ms", "duration_ms", "detail"),
}
# QA check -> feature whose evidence the check's outcome is associated
# with. An association, not a promotion: the criteria check is owed.
QA_FEATURE = {"replay": "F31", "codec": "F02", "render": "F16"}
TELEMETRY_KINDS = ("session", "frame_window", "timing_window", "thermal")
FEATURE_ROW = re.compile(r"^\|\s*(F\d+)\s*\|([^|]*)\|\s*([^|]*?)\s*\|\s*([^|]*?)\s*\|\s*([^|]*?)\s*\|")
SHA_RE = re.compile(r"^[0-9a-f]{40}$")


class Malformed(Exception):
    pass


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for chunk in iter(lambda: handle.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()


def load_json(path, what):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            return json.load(handle)
    except OSError as exc:
        raise Malformed("%s: cannot read %s: %s" % (what, path, exc))
    except ValueError as exc:
        raise Malformed("%s: %s is not valid JSON: %s" % (what, path, exc))


def require(condition, message):
    if not condition:
        raise Malformed(message)


def require_keys(obj, keys, what):
    require(isinstance(obj, dict), "%s: expected a JSON object" % what)
    for key in keys:
        require(key in obj, "%s: missing required field %r" % (what, key))


# ---------------------------------------------------------------- inputs

def parse_gate_report(path):
    data = load_json(path, "gate report")
    what = "gate report %s" % path
    require_keys(data, ("report_version", "verdict", "commit", "host"), what)
    require(data["report_version"] in (1, 2),
            "%s: unsupported report_version %r (expected 1 or 2)" % (what, data["report_version"]))
    require(data["verdict"] in ("PASS", "FAIL"),
            "%s: verdict must be PASS or FAIL, got %r" % (what, data["verdict"]))
    require(isinstance(data["commit"], str) and data["commit"],
            "%s: commit must be a non-empty string" % what)
    host = data["host"]
    require_keys(host, ("gate", "java", "ndk"), what + " host")
    gate = host["gate"]
    require_keys(gate, ("suites_total", "suites_passed", "checksum", "suites"), what + " host.gate")
    require(isinstance(gate["suites_total"], int) and isinstance(gate["suites_passed"], int),
            "%s: suite counts must be integers" % what)
    require_keys(gate["checksum"], ("printed", "expected", "asserted", "ok"), what + " checksum")
    require(isinstance(gate["suites"], dict), "%s: suites must be an object" % what)
    for name, suite in gate["suites"].items():
        require_keys(suite, ("result",), "%s: suite %r" % (what, name))
        require(suite["result"] in SUITE_RESULTS,
                "%s: suite %r has unknown result %r" % (what, name, suite["result"]))
    for section in ("java", "ndk"):
        require_keys(host[section], ("result",), "%s: host.%s" % (what, section))
        require(host[section]["result"] in GATE_RESULTS,
                "%s: host.%s has unknown result %r" % (what, section, host[section]["result"]))
    replay = data.get("replay")
    if data["report_version"] == 2:
        require(replay is not None, "%s: report_version 2 requires a replay section" % what)
        require_keys(replay, ("result",), what + " replay")
        require(replay["result"] in GATE_RESULTS,
                "%s: replay has unknown result %r" % (what, replay["result"]))
    elif replay is not None:
        require_keys(replay, ("result",), what + " replay")
        require(replay["result"] in GATE_RESULTS,
                "%s: replay has unknown result %r" % (what, replay["result"]))
    return data


def parse_telemetry_summary(path):
    data = load_json(path, "telemetry summary")
    what = "telemetry summary %s" % path
    require_keys(data, ("tool", "schema_version", "commit", "files", "records",
                        "counts", "sessions", "scenarios", "thermal_statuses",
                        "manifest_candidates"), what)
    require(data["tool"] == "telemetry-summary",
            "%s: tool must be telemetry-summary, got %r" % (what, data["tool"]))
    require(data["schema_version"] == 1,
            "%s: unsupported schema_version %r" % (what, data["schema_version"]))
    require(isinstance(data["records"], int) and data["records"] >= 0,
            "%s: records must be a non-negative integer" % what)
    require_keys(data["counts"], TELEMETRY_KINDS, what + " counts")
    for kind in TELEMETRY_KINDS:
        require(isinstance(data["counts"][kind], int) and data["counts"][kind] >= 0,
                "%s: counts[%s] must be a non-negative integer" % (what, kind))
    require(sum(data["counts"].values()) == data["records"],
            "%s: per-kind counts sum %d, records says %d"
            % (what, sum(data["counts"].values()), data["records"]))
    require(isinstance(data["files"], list) and isinstance(data["sessions"], list)
            and isinstance(data["scenarios"], dict) and isinstance(data["thermal_statuses"], dict)
            and isinstance(data["manifest_candidates"], list),
            "%s: files/sessions/scenarios/thermal_statuses/manifest_candidates have wrong types" % what)
    for candidate in data["manifest_candidates"]:
        require_keys(candidate, ("feature", "status_candidate", "rules"), what + " candidate")
        require(candidate["status_candidate"] == "INSTRUMENTED",
                "%s: telemetry candidates must be INSTRUMENTED, got %r"
                % (what, candidate["status_candidate"]))
    require(isinstance(data["commit"], str) and data["commit"],
            "%s: commit must be a non-empty string" % what)
    return data


def parse_qa_files(paths):
    files = []
    for path in paths:
        if os.path.isdir(path):
            for name in sorted(os.listdir(path)):
                if name.startswith("qa-") and name.endswith(".jsonl"):
                    files.append(os.path.join(path, name))
        else:
            files.append(path)
    if not files:
        raise Malformed("qa input: no qa-*.jsonl files found in %r" % (paths,))
    runs = []
    results = []
    torn_tail_lines = 0
    pairing_flags = []
    for path in files:
        try:
            with open(path, "r", encoding="utf-8") as handle:
                text = handle.read()
        except OSError as exc:
            raise Malformed("qa file %s: cannot read: %s" % (path, exc))
        lines = text.split("\n")
        if lines and lines[-1] == "":
            lines.pop()
        elif lines:
            try:
                json.loads(lines[-1])
            except (ValueError, UnicodeDecodeError):
                torn_tail_lines += 1
                lines.pop()
        last_run_check = None
        for number, line in enumerate(lines, 1):
            where = "%s:%d" % (path, number)
            if line.strip() == "":
                raise Malformed("%s: blank line" % where)
            try:
                record = json.loads(line)
            except ValueError as exc:
                raise Malformed("%s: invalid JSON: %s" % (where, exc))
            if not isinstance(record, dict):
                raise Malformed("%s: record is not a JSON object" % where)
            if record.get("v") != 1:
                raise Malformed("%s: unknown schema version %r" % (where, record.get("v")))
            kind = record.get("kind")
            if kind not in QA_KINDS:
                raise Malformed("%s: unknown kind %r" % (where, kind))
            for field in ("seq",) + QA_REQUIRED[kind]:
                if field not in record:
                    raise Malformed("%s: %s record missing field %r" % (where, kind, field))
            if kind == "qa_run":
                if record.get("commit") is not None:
                    raise Malformed("%s: qa_run commit must be null (builds do not embed it)" % where)
                if record["check"] not in QA_CHECKS:
                    raise Malformed("%s: unknown check id %r" % (where, record["check"]))
                last_run_check = record["check"]
                runs.append({"file": path, "check": record["check"],
                             "package": record["package"], "version_name": record["version_name"],
                             "version_code": record["version_code"], "model": record["model"],
                             "sdk": record["sdk"], "abi": record["abi"], "unix_ms": record["unix_ms"]})
            else:
                if record["check"] not in QA_CHECKS:
                    raise Malformed("%s: unknown check id %r" % (where, record["check"]))
                if record["outcome"] not in QA_OUTCOMES:
                    raise Malformed("%s: unknown outcome %r" % (where, record["outcome"]))
                if last_run_check != record["check"]:
                    pairing_flags.append(
                        "%s: qa_result for check %r has no preceding qa_run header "
                        "for that check in this file" % (where, record["check"]))
                last_run_check = None
                results.append({"file": path, "check": record["check"], "outcome": record["outcome"],
                                "started_ms": record["started_ms"], "finished_ms": record["finished_ms"],
                                "duration_ms": record["duration_ms"], "detail": record["detail"]})
    return {"files": files, "runs": runs, "results": results,
            "torn_tail_lines": torn_tail_lines, "pairing_flags": pairing_flags}


def parse_emulator_manifests(paths):
    manifests = []
    files = []
    for path in paths:
        if os.path.isdir(path):
            candidate = os.path.join(path, "emulator-evidence.json")
            require(os.path.isfile(candidate),
                    "emulator evidence dir %s: no emulator-evidence.json inside" % path)
            files.append(candidate)
        else:
            files.append(path)
    for path in files:
        data = load_json(path, "emulator evidence")
        what = "emulator evidence %s" % path
        require_keys(data, ("environment", "avd", "image_sysdir", "apk", "commit",
                            "package", "serial", "result", "phases"), what)
        require(data["environment"] == "EMULATOR",
                "%s: environment must be EMULATOR, got %r" % (what, data["environment"]))
        require_keys(data["apk"], ("sha256",), what + " apk")
        require(data["result"] in ("PASS", "FAIL"),
                "%s: result must be PASS or FAIL, got %r" % (what, data["result"]))
        require(isinstance(data["phases"], list) and data["phases"],
                "%s: phases must be a non-empty list" % what)
        for phase in data["phases"]:
            require_keys(phase, ("name", "result", "detail"), what + " phase")
            require(phase["result"] in ("PASS", "FAIL"),
                    "%s: phase %r result must be PASS or FAIL, got %r"
                    % (what, phase["name"], phase["result"]))
        failed = [p["name"] for p in data["phases"] if p["result"] == "FAIL"]
        if data["result"] == "PASS":
            require(not failed, "%s: result is PASS but phases failed: %s" % (what, ", ".join(failed)))
        else:
            require(failed, "%s: result is FAIL but no phase failed" % what)
        require(isinstance(data["commit"], str) and data["commit"],
                "%s: commit must be a non-empty string" % what)
        manifests.append({"file": path, "data": data, "failed_phases": failed})
    if not manifests:
        raise Malformed("emulator evidence: no manifests supplied")
    return manifests


def parse_manifest(path):
    try:
        with open(path, "r", encoding="utf-8") as handle:
            text = handle.read()
    except OSError as exc:
        raise Malformed("coverage manifest %s: cannot read: %s" % (path, exc))
    features = {}
    order = []
    for line in text.split("\n"):
        match = FEATURE_ROW.match(line)
        if not match:
            continue
        fid, name, host, emulator, pixel = match.groups()
        if fid in features:
            raise Malformed("coverage manifest %s: duplicate feature %s" % (path, fid))
        for context, status in (("HOST", host), ("EMULATOR", emulator), ("PIXEL", pixel)):
            require(status in MANIFEST_STATUSES,
                    "coverage manifest %s: feature %s %s has unknown status %r"
                    % (path, fid, context, status))
        features[fid] = {"name": name.strip(), "HOST": host, "EMULATOR": emulator, "PIXEL": pixel}
        order.append(fid)
    if not features:
        raise Malformed("coverage manifest %s: no feature table rows found" % path)
    return {"path": path, "features": features, "order": order}


# ------------------------------------------------------------- assessment

def no_assessment(basis):
    return {"status": "NO_ASSESSMENT", "basis": basis, "candidates": [], "lab_evidence": []}


def assess(gate, telemetry, qa, emulator_manifests, manifest, commit):
    """Mechanical per-(feature, context) assessments. Only the rules
    documented in docs/validation/consolidated-reports.md may set a
    manifest status here; everything else is NO_ASSESSMENT."""
    table = {}
    for fid in manifest["order"]:
        table[fid] = {"HOST": no_assessment("no mechanical P8 rule in v1"),
                      "EMULATOR": no_assessment("no mechanical P8 rule in v1"),
                      "PIXEL": no_assessment("no mechanical P8 rule in v1")}
    if gate is not None:
        suites = gate["host"]["gate"]["suites"]
        checksum = gate["host"]["gate"]["checksum"]
        failed_suites = sorted(n for n, s in suites.items() if s["result"] != "PASS")
        # R-HOST-GATE (F01): verdict PASS + checksum asserted and ok.
        if "F01" in table:
            if gate["verdict"] == "PASS" and checksum.get("ok") and checksum.get("asserted"):
                table["F01"]["HOST"] = {
                    "status": "VALIDATED",
                    "basis": "R-HOST-GATE: gate verdict PASS, %d/%d suites, checksum %s asserted == expected"
                             % (gate["host"]["gate"]["suites_passed"], gate["host"]["gate"]["suites_total"],
                                checksum.get("printed")),
                    "candidates": [], "lab_evidence": []}
            else:
                table["F01"]["HOST"] = {
                    "status": "FAILED",
                    "basis": "R-HOST-GATE: gate verdict %s; failing/missing/unexpected suites: %s; checksum ok=%s asserted=%s"
                             % (gate["verdict"], ", ".join(failed_suites) or "none",
                                checksum.get("ok"), checksum.get("asserted")),
                    "candidates": [], "lab_evidence": []}
        # R-HOST-REPLAY (F31): the replay section of a v2 gate report.
        replay = gate.get("replay")
        replay_result = replay["result"] if isinstance(replay, dict) else "ABSENT"
        if "F31" in table:
            if replay_result == "PASS":
                table["F31"]["HOST"] = {
                    "status": "VALIDATED",
                    "basis": "R-HOST-REPLAY: replay section PASS (all checkpoint hashes verified)",
                    "candidates": [], "lab_evidence": []}
            elif replay_result in ("FAIL", "UNPARSEABLE", "LOG MISSING"):
                table["F31"]["HOST"] = {
                    "status": "FAILED",
                    "basis": "R-HOST-REPLAY: replay section %s" % replay_result,
                    "candidates": [], "lab_evidence": []}
            else:
                table["F31"]["HOST"] = no_assessment(
                    "R-HOST-REPLAY: replay section %s; no replay evidence in this gate report" % replay_result)
        # R-HOST-SUITE (F33 telemetry, F34 qa_lab): native suite green
        # plus the JVM gate green validates; suite green alone exercises.
        java_result = gate["host"]["java"]["result"]
        for fid, suite_name, rule in (("F33", "telemetry", "R-HOST-TELEMETRY"),
                                      ("F34", "qa_lab", "R-HOST-QALAB")):
            if fid not in table:
                continue
            suite = suites.get(suite_name)
            if suite is None:
                table[fid]["HOST"] = no_assessment(
                    "%s: suite %r not in this gate report's suite universe" % (rule, suite_name))
            elif suite["result"] != "PASS":
                table[fid]["HOST"] = {
                    "status": "FAILED",
                    "basis": "%s: suite %s result %s" % (rule, suite_name, suite["result"]),
                    "candidates": [], "lab_evidence": []}
            elif java_result == "PASS":
                table[fid]["HOST"] = {
                    "status": "VALIDATED",
                    "basis": "%s: suite %s PASS and Java gate PASS" % (rule, suite_name),
                    "candidates": [], "lab_evidence": []}
            else:
                table[fid]["HOST"] = {
                    "status": "EXERCISED",
                    "basis": "%s: suite %s PASS; Java gate %s, so the JVM checks are not evidenced"
                             % (rule, suite_name, java_result),
                    "candidates": [], "lab_evidence": []}
    if emulator_manifests:
        # R-EMU-SMOKE (F32): every supplied manifest PASS, all phases
        # PASS, commit matches the report commit.
        if "F32" in table:
            mismatched = [m for m in emulator_manifests if m["data"]["commit"] != commit]
            failed = [m for m in emulator_manifests if m["data"]["result"] == "FAIL"]
            if mismatched:
                table["F32"]["EMULATOR"] = no_assessment(
                    "R-EMU-SMOKE: emulator evidence belongs to another commit (%s); "
                    "it cannot assess this commit" % ", ".join(m["data"]["commit"] for m in mismatched))
            elif failed:
                table["F32"]["EMULATOR"] = {
                    "status": "FAILED",
                    "basis": "R-EMU-SMOKE: emulator manifest FAIL; failed phases: %s"
                             % ", ".join(p for m in failed for p in m["failed_phases"]),
                    "candidates": [], "lab_evidence": []}
            else:
                table["F32"]["EMULATOR"] = {
                    "status": "VALIDATED",
                    "basis": "R-EMU-SMOKE: %d emulator manifest(s) PASS, all phases PASS, commit matches"
                             % len(emulator_manifests),
                    "candidates": [], "lab_evidence": []}
    if telemetry is not None:
        # R-PIXEL-TELEMETRY: candidates are carried, never promotions.
        for candidate in telemetry["manifest_candidates"]:
            fid = candidate["feature"]
            if fid in table:
                table[fid]["PIXEL"]["candidates"].append(candidate)
                table[fid]["PIXEL"]["basis"] = (
                    "R-PIXEL-TELEMETRY: telemetry evidence present; INSTRUMENTED is a "
                    "candidate only, criteria check owed; no status claimed")
        # F33 PIXEL EXERCISED: telemetry records existing on the Pixel
        # prove the telemetry code path executed there.
        if "F33" in table and telemetry["records"] > 0:
            table["F33"]["PIXEL"] = {
                "status": "EXERCISED",
                "basis": "R-PIXEL-TELEMETRY: %d telemetry records from %d file(s); the telemetry path ran on the Pixel"
                         % (telemetry["records"], len(telemetry["files"])),
                "candidates": table["F33"]["PIXEL"]["candidates"], "lab_evidence": []}
    if qa is not None and qa["results"]:
        # R-PIXEL-QALAB: Lab outcomes are evidence, never promotions.
        # F34 PIXEL EXERCISED: Lab check runs on the Pixel prove the Lab
        # feature executed there. Per-check outcomes attach to their
        # features as lab_evidence with no status claimed.
        if "F34" in table:
            table["F34"]["PIXEL"] = {
                "status": "EXERCISED",
                "basis": "R-PIXEL-QALAB: %d QA Lab check run(s) recorded on the Pixel"
                         % len(qa["results"]),
                "candidates": [], "lab_evidence": []}
        for result in qa["results"]:
            fid = QA_FEATURE[result["check"]]
            if fid in table:
                table[fid]["PIXEL"]["lab_evidence"].append({
                    "check": result["check"], "outcome": result["outcome"],
                    "duration_ms": result["duration_ms"], "detail": result["detail"],
                    "file": result["file"],
                    "note": "Lab outcome only. Criteria check owed; never itself a promotion."})
                if table[fid]["PIXEL"]["status"] == "NO_ASSESSMENT":
                    table[fid]["PIXEL"]["basis"] = (
                        "R-PIXEL-QALAB: QA Lab evidence present; criteria check owed; no status claimed")
    return table


# ------------------------------------------------------------------ build

def build_report(args, commit, commit_source, gate, telemetry, qa, emulator_manifests, manifest):
    failures = []
    risks = []
    regressions = []

    # --- host section (from the gate report, or NOT RUN) ---
    if gate is None:
        host = {"gate": {"result": "NOT RUN", "note": "no gate report supplied"},
                "java": {"result": "NOT RUN", "note": "no gate report supplied"},
                "ndk": {"result": "NOT RUN", "note": "no gate report supplied"},
                "replay": {"result": "NOT RUN", "note": "no gate report supplied"}}
        risks.append("No host gate evidence supplied: the host section is NOT RUN, not a pass.")
    else:
        g = gate["host"]["gate"]
        checksum = g["checksum"]
        failed_suites = sorted(n for n, s in g["suites"].items() if s["result"] != "PASS")
        host = {
            "gate": {"result": gate["verdict"], "suites_passed": g["suites_passed"],
                     "suites_total": g["suites_total"], "failed_suites": failed_suites,
                     "checksum": checksum, "log": g.get("log"), "log_sha256": g.get("log_sha256"),
                     "cmake_lists_sha256": g.get("cmake_lists_sha256"),
                     "gate_report": args.gate_report, "gate_report_sha256": sha256_file(args.gate_report),
                     "gate_report_version": gate["report_version"], "generator": gate.get("generator")},
            "java": gate["host"]["java"],
            "ndk": gate["host"]["ndk"],
            "replay": gate.get("replay") or {"result": "ABSENT",
                                             "reason": "report_version 1 gate report has no replay section"},
        }
        if gate["commit"] != commit:
            failures.append("Gate report commit %s does not match report commit %s: "
                            "the gate evidence belongs to another build." % (gate["commit"], commit))
        if gate["verdict"] == "FAIL":
            failures.append("Host gate verdict FAIL.")
            for name in failed_suites:
                regressions.append("host suite %s: %s (gate log %s)"
                                   % (name, g["suites"][name]["result"], g.get("log")))
            for reason in gate.get("failures", []):
                regressions.append("gate report failure: %s" % reason)
        if not checksum.get("ok") or not checksum.get("asserted"):
            failures.append("Host checksum not asserted-ok: printed=%s expected=%s asserted=%s ok=%s."
                            % (checksum.get("printed"), checksum.get("expected"),
                               checksum.get("asserted"), checksum.get("ok")))
        for section in ("java", "ndk"):
            result = gate["host"][section]["result"]
            if result in ("FAIL", "UNPARSEABLE", "LOG MISSING"):
                failures.append("Host %s gate result %s." % (section, result))
                regressions.append("host %s gate: %s (%s)"
                                   % (section, result, gate["host"][section].get("reason")))
        replay = host["replay"]
        if replay["result"] in ("FAIL", "UNPARSEABLE", "LOG MISSING"):
            failures.append("Replay section result %s." % replay["result"])
            for item in replay.get("replays", []):
                if item.get("result") != "PASS":
                    regressions.append("replay %s: %s, first divergent tick %s"
                                       % (item.get("name"), item.get("result"),
                                          item.get("first_divergent_tick")))

    # --- emulator section ---
    if not emulator_manifests:
        emulator = {"result": "NOT RUN", "note": "no emulator evidence supplied", "manifests": []}
        risks.append("No emulator evidence supplied: the emulator section is NOT RUN, not a pass.")
    else:
        entries = []
        overall = "PASS"
        for item in emulator_manifests:
            data = item["data"]
            entries.append({
                "file": item["file"], "sha256": sha256_file(item["file"]),
                "avd": data["avd"], "image_sysdir": data["image_sysdir"],
                "emulator_version": data.get("emulator_version"), "host": data.get("host"),
                "apk_sha256": data["apk"]["sha256"], "apk_path": data["apk"].get("path"),
                "commit": data["commit"], "commit_matches_report": data["commit"] == commit,
                "package": data["package"], "serial": data["serial"],
                "result": data["result"], "phases": data["phases"],
                "evidence": data.get("evidence", []),
                "environment_note": data.get("environment_note"),
            })
            if data["result"] == "FAIL":
                overall = "FAIL"
                failures.append("Emulator manifest %s result FAIL (failed phases: %s)."
                                % (item["file"], ", ".join(item["failed_phases"])))
                for phase in item["failed_phases"]:
                    regressions.append("emulator phase %s FAILED (%s)" % (phase, item["file"]))
            if data["commit"] != commit:
                failures.append("Emulator manifest %s commit %s does not match report commit %s: "
                                "the emulator evidence belongs to another build."
                                % (item["file"], data["commit"], commit))
        emulator = {"result": overall, "manifests": entries,
                    "note": "Generic x86_64 emulator evidence proves Android integration only; "
                            "never Pixel performance, thermals, TPU, or feel."}

    # --- pixel passive section (telemetry) ---
    if telemetry is None:
        pixel_passive = {"result": "NOT OBSERVED", "note": "no telemetry summary supplied"}
        risks.append("No passive Pixel telemetry supplied: the passive section is NOT OBSERVED, not a pass.")
    else:
        pixel_passive = {
            "result": "OBSERVED",
            "summary_file": args.telemetry_summary, "summary_sha256": sha256_file(args.telemetry_summary),
            "commit": telemetry["commit"], "records": telemetry["records"],
            "counts": telemetry["counts"], "files": telemetry["files"],
            "sessions": telemetry["sessions"], "scenarios": telemetry["scenarios"],
            "thermal_statuses": telemetry["thermal_statuses"],
            "torn_tail_lines": telemetry.get("torn_tail_lines", 0),
            "duplicate_sequences": telemetry.get("duplicate_sequences", []),
            "manifest_candidates": telemetry["manifest_candidates"],
            "note": "Telemetry records carry commit:null by design; provenance is operator-supplied. "
                    "Candidates are never promotions.",
        }
        tcommit = telemetry["commit"]
        if SHA_RE.match(tcommit):
            if tcommit != commit:
                failures.append("Telemetry summary commit %s does not match report commit %s: "
                                "the telemetry evidence belongs to another build." % (tcommit, commit))
        elif tcommit.startswith("UNSTATED"):
            risks.append("Telemetry provenance UNSTATED: the operator did not supply --commit to "
                         "telemetry-summary.py, so the build the records came from is not established.")
        else:
            risks.append("Telemetry summary commit value %r is neither a full SHA nor UNSTATED; "
                         "provenance is unclear." % tcommit)
        if telemetry.get("duplicate_sequences"):
            risks.append("%d duplicate telemetry sequence(s) flagged by the summary tool; "
                         "duplicates indicate a recording bug." % len(telemetry["duplicate_sequences"]))
        if telemetry.get("torn_tail_lines"):
            risks.append("%d torn telemetry tail line(s) counted and skipped by the summary tool."
                         % telemetry["torn_tail_lines"])

    # --- pixel interactive section (QA Lab) ---
    if qa is None:
        pixel_interactive = {"result": "NOT TESTED ON DEVICE",
                             "note": "no QA Lab records supplied"}
        risks.append("No QA Lab records supplied: the interactive section is NOT TESTED ON DEVICE, not a pass.")
    else:
        outcomes = [r["outcome"] for r in qa["results"]]
        bad = [r for r in qa["results"] if r["outcome"] in ("FAIL", "ERROR", "TIMEOUT")]
        if bad:
            overall = "FAIL"
        elif outcomes:
            overall = "PASS"
        else:
            overall = "NOT TESTED ON DEVICE"
        pixel_interactive = {
            "result": overall,
            "files": qa["files"],
            "file_sha256": {path: sha256_file(path) for path in qa["files"]},
            "runs": qa["runs"], "results": qa["results"],
            "torn_tail_lines": qa["torn_tail_lines"], "pairing_flags": qa["pairing_flags"],
            "pixel_commit": args.pixel_commit if args.pixel_commit else
                            "UNSTATED (operator-supplied provenance required)",
            "note": "QA Lab records outcomes, never manifest statuses. A Lab PASS is "
                    "evidence for the criteria check, never itself a promotion.",
        }
        for result in bad:
            failures.append("QA Lab check %s outcome %s (%s)."
                            % (result["check"], result["outcome"], result["file"]))
            regressions.append("QA Lab check %s: %s; detail: %s"
                               % (result["check"], result["outcome"], result["detail"]))
        if args.pixel_commit:
            if not SHA_RE.match(args.pixel_commit):
                risks.append("--pixel-commit %r is not a full SHA; provenance is unclear."
                             % args.pixel_commit)
            elif args.pixel_commit != commit:
                failures.append("--pixel-commit %s does not match report commit %s: "
                                "the QA Lab evidence belongs to another build."
                                % (args.pixel_commit, commit))
        else:
            risks.append("QA Lab provenance UNSTATED: QA records carry commit:null by design; "
                         "no --pixel-commit was supplied, so the build is not established.")
        for flag in qa["pairing_flags"]:
            risks.append("QA pairing flag: %s" % flag)
        if qa["torn_tail_lines"]:
            risks.append("%d torn QA tail line(s) counted and skipped." % qa["torn_tail_lines"])
        if not qa["results"]:
            risks.append("QA files supplied but no qa_result records found: no check ran.")

    # --- feature assessments ---
    assessments = assess(gate, telemetry, qa, emulator_manifests, manifest, commit)
    features = []
    for fid in manifest["order"]:
        info = manifest["features"][fid]
        features.append({
            "feature": fid, "name": info["name"],
            "manifest": {"HOST": info["HOST"], "EMULATOR": info["EMULATOR"], "PIXEL": info["PIXEL"]},
            "assessment": assessments[fid],
        })

    # --- performance section: measured values only, no comparisons ---
    if telemetry is not None:
        performance = {
            "result": "MEASURED",
            "scenarios": telemetry["scenarios"],
            "thermal_statuses": telemetry["thermal_statuses"],
            "counts": telemetry["counts"],
            "comparisons": [],
            "note": "Window summaries only (callback-interval and GPU-span means live in the "
                    "raw .jsonl records; P8 v1 does not re-parse raw telemetry). No FPS, no "
                    "presented-frame, and no GPU-execution claim is made. No before/after "
                    "comparison: no baseline store exists in v1, and comparisons require "
                    "matched thermal/power conditions.",
        }
    else:
        performance = {"result": "NOT MEASURED", "comparisons": [],
                       "note": "no telemetry evidence supplied"}

    # --- release classification ---
    classification = args.classification
    if failures:
        release = "FAILED"
    elif classification == "A":
        release = "VALIDATED"
    else:
        release = "HARDWARE VALIDATION PENDING"
    pending = []
    if classification is None:
        pending.append("Classification unstated: no hardware-requirement determination is possible. "
                       "Declare --classification A-E for the batch.")
    elif classification in ("B", "C", "D", "E"):
        if classification in ("B", "C", "D", "E") and not emulator_manifests:
            pending.append("Class %s: emulator evidence owed (disposable AVD smoke run; "
                           "see docs/validation/emulator-automation.md)." % classification)
        if classification in ("C", "D", "E") and telemetry is None:
            pending.append("Class %s: passive Pixel telemetry owed (opt-in, bounded session; "
                           "see docs/validation/telemetry-design.md §8)." % classification)
        if classification in ("D", "E"):
            pending.append("Class %s: explicit device interaction owed (human checklist on the "
                           "Pixel; QA Lab outcomes alone do not close class D)." % classification)
        if classification == "E":
            pending.append("Class E: external-hardware evidence owed (named controllers, phones, "
                           "or hub; no hardware evidence input exists in P8 v1).")
    if failures:
        next_action = "Fix the failures listed in regressions_detected; do not treat this report as a pass."
    elif pending:
        next_action = "Collect the hardware evidence listed in hardware_tests_pending."
    elif release == "VALIDATED":
        next_action = "None: class A batch, host evidence green."
    else:
        next_action = "None outstanding in this report."

    report = {
        "report_version": REPORT_VERSION,
        "generator": GENERATOR_VERSION,
        "generated_at_utc": datetime.now(timezone.utc).isoformat().replace("+00:00", "Z"),
        "commit": commit,
        "commit_source": commit_source,
        "classification": classification,
        "features_touched": args.features or [],
        "verdict": "FAIL" if failures else "PASS",
        "failures": failures,
        "release_classification": release,
        "host": host,
        "emulator": emulator,
        "pixel": {"passive": pixel_passive, "interactive": pixel_interactive},
        "performance": performance,
        "features": features,
        "manifest": {"file": manifest["path"], "sha256": sha256_file(manifest["path"]),
                     "note": "Read only. This tool never writes the manifest; assessments "
                             "do not change manifest statuses."},
        "regressions_detected": regressions,
        "hardware_tests_pending": pending,
        "integration_risks": risks,
        "next_automated_action": next_action,
    }
    return report


# --------------------------------------------------------------- markdown

def render_markdown(report):
    lines = []
    lines.append("RAMEN TIME VALIDATION — CONSOLIDATED REPORT")
    lines.append("Commit: %s (%s)" % (report["commit"], report["commit_source"]))
    lines.append("Generated: %s by %s" % (report["generated_at_utc"], report["generator"]))
    lines.append("Classification: %s" % (report["classification"] or "UNSTATED"))
    lines.append("Features touched: %s" % (", ".join(report["features_touched"]) or "UNSTATED"))
    lines.append("Verdict: %s" % report["verdict"])
    lines.append("Release classification: %s" % report["release_classification"])
    lines.append("")
    host = report["host"]
    gate = host["gate"]
    if gate["result"] == "NOT RUN":
        lines.append("Host gate: NOT RUN (no gate report supplied)")
    else:
        lines.append("Host gate: %s %d/%d suites, checksum printed=%s expected=%s asserted=%s ok=%s"
                     % (gate["result"], gate["suites_passed"], gate["suites_total"],
                        gate["checksum"].get("printed"), gate["checksum"].get("expected"),
                        gate["checksum"].get("asserted"), gate["checksum"].get("ok")))
        if gate["failed_suites"]:
            lines.append("  Failing/missing/unexpected suites: %s" % ", ".join(gate["failed_suites"]))
    lines.append("Java gate: %s" % host["java"]["result"])
    lines.append("NDK gate: %s" % host["ndk"]["result"])
    lines.append("Replay: %s" % host["replay"]["result"])
    lines.append("")
    emulator = report["emulator"]
    if emulator["result"] == "NOT RUN":
        lines.append("Emulator: NOT RUN (no emulator evidence supplied)")
    else:
        lines.append("Emulator: %s (%d manifest(s))" % (emulator["result"], len(emulator["manifests"])))
        for item in emulator["manifests"]:
            lines.append("  %s: %s, AVD %s, image %s, APK sha256 %s, commit match: %s"
                         % (item["file"], item["result"], item["avd"], item["image_sysdir"],
                            item["apk_sha256"][:16] + "...", item["commit_matches_report"]))
    lines.append("")
    passive = report["pixel"]["passive"]
    if passive["result"] == "NOT OBSERVED":
        lines.append("Pixel passive telemetry: NOT OBSERVED (no telemetry summary supplied)")
    else:
        lines.append("Pixel passive telemetry: OBSERVED, %d records, commit %s"
                     % (passive["records"], passive["commit"]))
        lines.append("  Counts: %s" % ", ".join("%s=%d" % kv for kv in sorted(passive["counts"].items())))
        lines.append("  Scenarios: %s" % (", ".join("%s=%d" % kv for kv in sorted(passive["scenarios"].items())) or "none"))
        if passive["manifest_candidates"]:
            lines.append("  INSTRUMENTED candidates (never promotions): %s"
                         % ", ".join(c["feature"] for c in passive["manifest_candidates"]))
    interactive = report["pixel"]["interactive"]
    if interactive["result"] == "NOT TESTED ON DEVICE":
        lines.append("Pixel interactive (QA Lab): NOT TESTED ON DEVICE (no QA Lab records supplied)")
    else:
        lines.append("Pixel interactive (QA Lab): %s, %d run(s), commit %s"
                     % (interactive["result"], len(interactive["results"]), interactive["pixel_commit"]))
        for result in interactive["results"]:
            lines.append("  %s: %s (%d ms)" % (result["check"], result["outcome"], result["duration_ms"]))
    lines.append("")
    perf = report["performance"]
    lines.append("Performance: %s" % perf["result"])
    if perf["result"] == "MEASURED":
        lines.append("  Scenarios: %s" % (", ".join("%s=%d" % kv for kv in sorted(perf["scenarios"].items())) or "none"))
        lines.append("  Comparisons: none (no baseline store in P8 v1)")
    lines.append("")
    lines.append("Feature assessments (manifest status shown for reference; assessments do not change it):")
    lines.append("")
    lines.append("| Feature | HOST manifest -> assessment | EMULATOR manifest -> assessment | PIXEL manifest -> assessment |")
    lines.append("|---|---|---|---|")
    for row in report["features"]:
        cells = []
        for context in ("HOST", "EMULATOR", "PIXEL"):
            assessment = row["assessment"][context]
            cell = "%s -> %s" % (row["manifest"][context], assessment["status"])
            if assessment["candidates"]:
                cell += " (candidate: %s)" % ", ".join(
                    "%s %s" % (c["feature"], c["status_candidate"]) for c in assessment["candidates"])
            if assessment["lab_evidence"]:
                cell += " (lab: %s)" % ", ".join(
                    "%s %s" % (e["check"], e["outcome"]) for e in assessment["lab_evidence"])
            cells.append(cell)
        lines.append("| %s %s | %s | %s | %s |" % (row["feature"], row["name"], cells[0], cells[1], cells[2]))
    lines.append("")
    lines.append("Regressions detected: %s" % ("none" if not report["regressions_detected"] else ""))
    for item in report["regressions_detected"]:
        lines.append("  - %s" % item)
    lines.append("Hardware tests pending: %s" % ("none" if not report["hardware_tests_pending"] else ""))
    for item in report["hardware_tests_pending"]:
        lines.append("  - %s" % item)
    lines.append("Integration risks: %s" % ("none" if not report["integration_risks"] else ""))
    for item in report["integration_risks"]:
        lines.append("  - %s" % item)
    lines.append("Failures: %s" % ("none" if not report["failures"] else ""))
    for item in report["failures"]:
        lines.append("  - %s" % item)
    lines.append("Next automated action: %s" % report["next_automated_action"])
    lines.append("")
    lines.append("Honesty note: NO_ASSESSMENT means this report makes no claim about that "
                 "feature/context. Host evidence never implies device behavior; emulator "
                 "evidence never implies Pixel behavior.")
    return "\n".join(lines) + "\n"


# -------------------------------------------------------------------- main

def resolve_commit(args, tree):
    if args.commit:
        return args.commit, "cli-verified-live-ref"
    sync_path = os.path.join(tree, ".github-sync.json")
    try:
        with open(sync_path, "r", encoding="utf-8") as handle:
            sync = json.load(handle)
    except (OSError, ValueError) as exc:
        raise Malformed("no --commit given and %s is absent or unparseable: %s" % (sync_path, exc))
    base = sync.get("base_commit")
    if not isinstance(base, str) or not base:
        raise Malformed("%s has no usable base_commit" % sync_path)
    return base, "sync-file"


def main(argv):
    parser = argparse.ArgumentParser(description="Consolidated validation report generator (P8).")
    parser.add_argument("--commit")
    parser.add_argument("--tree", default=None)
    parser.add_argument("--gate-report")
    parser.add_argument("--telemetry-summary")
    parser.add_argument("--qa", action="append", default=[])
    parser.add_argument("--emulator-evidence", action="append", default=[])
    parser.add_argument("--manifest")
    parser.add_argument("--classification", choices=["A", "B", "C", "D", "E"])
    parser.add_argument("--features")
    parser.add_argument("--pixel-commit")
    parser.add_argument("--out")
    parser.add_argument("--markdown")
    args = parser.parse_args(argv)
    tree = args.tree or os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    features = None
    if args.features:
        features = [f.strip() for f in args.features.split(",") if f.strip()]
        for fid in features:
            if not re.match(r"^F\d+$", fid):
                print("consolidated-report: --features entry %r is not a feature id" % fid, file=sys.stderr)
                return 2
    args.features = features
    if not args.gate_report and not args.telemetry_summary and not args.qa and not args.emulator_evidence:
        print("consolidated-report: no evidence supplied; pass at least one of --gate-report, "
              "--telemetry-summary, --qa, --emulator-evidence", file=sys.stderr)
        return 2
    try:
        commit, commit_source = resolve_commit(args, tree)
        manifest_path = args.manifest or os.path.join(tree, "docs", "validation", "coverage-manifest.md")
        manifest = parse_manifest(manifest_path)
        if features:
            for fid in features:
                if fid not in manifest["features"]:
                    raise Malformed("--features entry %s is not in the coverage manifest" % fid)
        gate = parse_gate_report(args.gate_report) if args.gate_report else None
        telemetry = parse_telemetry_summary(args.telemetry_summary) if args.telemetry_summary else None
        qa = parse_qa_files(args.qa) if args.qa else None
        emulator_manifests = parse_emulator_manifests(args.emulator_evidence) if args.emulator_evidence else []
        report = build_report(args, commit, commit_source, gate, telemetry, qa,
                              emulator_manifests, manifest)
    except Malformed as exc:
        print("CONSOLIDATED-REPORT FAILURE: %s" % (exc,), file=sys.stderr)
        return 2
    text = json.dumps(report, indent=1, sort_keys=True)
    if args.out:
        with open(args.out, "w", encoding="utf-8") as handle:
            handle.write(text + "\n")
    else:
        print(text)
    if args.markdown:
        with open(args.markdown, "w", encoding="utf-8") as handle:
            handle.write(render_markdown(report))
    if report["verdict"] == "FAIL":
        for failure in report["failures"]:
            print("CONSOLIDATED-REPORT FAILURE: %s" % failure, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
