#!/usr/bin/env python3
"""Self-test for tools/consolidated-report.py (P8).

Guards the consolidation rules with inline fixtures in temp files: no
network, no builds, no device contact. Run:

  python3 tools/consolidated-report-selftest.py

Exit 0 iff every case behaves as specified. The cases:
  1. Full evidence (gate PASS + java/ndk/replay PASS + telemetry +
     QA Lab + emulator, class C) -> verdict PASS, HARDWARE VALIDATION
     PENDING, F01/F31/F33/F34 HOST VALIDATED, F32 EMULATOR VALIDATED,
     telemetry candidates carried but never promoted, QA evidence
     attached without promotion, markdown renders every section.
  2. Class A with the same full evidence -> release VALIDATED.
  3. Host-only (gate report only) -> emulator/pixel sections explicit
     NOT RUN / NOT OBSERVED / NOT TESTED ON DEVICE, never silent.
  4. Failed gate (one suite FAIL) -> verdict FAIL, exit 1, F01 FAILED,
     regressions list names the suite, report still written.
  5. Missing evidence: --qa on an empty dir and a missing gate-report
     file both fail loudly (exit 2, stderr, no report file).
  6. Malformed inputs fail loudly (exit 2, no report): gate JSON with
     a wrong verdict value, QA record with schema v2, emulator
     manifest whose result contradicts its phases, manifest with an
     unknown status, --features naming an unknown feature.
  7. Telemetry candidates are never promotions: F16 PIXEL stays
     NO_ASSESSMENT with the candidate attached; F33 PIXEL EXERCISED
     (records prove the path ran).
  8. QA Lab FAIL -> verdict FAIL, regressions name the check; F34
     PIXEL stays EXERCISED (the Lab ran); F31 PIXEL stays
     NO_ASSESSMENT with lab evidence attached.
  9. Commit mismatch (emulator manifest from another build) -> FAIL.
 10. Unstated telemetry provenance -> warning risk, not a failure.
 11. No evidence at all -> exit 2.
 12. A v1 gate report (no replay key) is accepted; replay is ABSENT.
"""

import importlib.util
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
TOOL = os.path.join(HERE, "consolidated-report.py")
SPEC = importlib.util.spec_from_file_location("consolidated_report", TOOL)
consolidated_report = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(consolidated_report)

CHECKS = 0
COMMIT = "578c6d0182799ffc6c6e1fa50f30ffdee52d3b99"
OTHER = "a6858420a0b55cbc3a9b399f8799d3e04f201fde"

MANIFEST = """# Manifest fixture

## 2. Feature table

| ID | Feature | HOST | EMULATOR | PIXEL | Evidence / note |
|---|---|---|---|---|---|
| F01 | Native regression gate | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | P8 populates. |
| F02 | Save-record integrity + migration | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F04 | Opening Golden fight (3 phases) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F05 | Regional boss fights (14 seals) | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F16 | Render cache | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F17 | Shadow-buffer upload dedup | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F27 | Thermal + render budget | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F31 | Deterministic replay | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F32 | Emulator automation | NOT EXERCISED | NOT EXERCISED | NOT EXERCISED |  |
| F33 | Passive Pixel telemetry | VALIDATED | NOT EXERCISED | NOT EXERCISED | HOST gate. |
| F34 | One-tap QA Lab | VALIDATED | NOT EXERCISED | NOT EXERCISED | HOST gate. |
"""


def check(ok, what):
    global CHECKS
    CHECKS += 1
    if not ok:
        print("FAIL: %s" % what)
        sys.exit(1)


def write(path, text):
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text)


def gate_report(verdict="PASS", failed_suite=None, version=2, commit=COMMIT):
    suites = {
        "telemetry": {"result": "PASS", "observations": []},
        "qa_lab": {"result": "PASS", "observations": []},
        "replay": {"result": "PASS", "observations": []},
        "boss_tests": {"result": "PASS", "observations": []},
    }
    if failed_suite:
        suites[failed_suite] = {"result": "FAIL", "observations": []}
    report = {
        "report_version": version,
        "generator": "gate-report.py 2.0",
        "commit": commit,
        "commit_source": "cli-verified-live-ref",
        "verdict": verdict,
        "failures": [] if verdict == "PASS" else ["suite %s failed" % failed_suite],
        "host": {
            "gate": {
                "suites_total": 4, "suites_passed": 3 if failed_suite else 4,
                "suites": suites,
                "checksum": {"printed": 2629, "expected": 2629, "asserted": True, "ok": True},
                "log": "/tmp/gate.log", "log_sha256": "aa",
            },
            "java": {"result": "PASS", "reason": "terminal marker", "log": "/tmp/java.log"},
            "ndk": {"result": "PASS", "reason": "clang exit 0", "log": "/tmp/ndk.log"},
        },
    }
    if version == 2:
        report["replay"] = {"result": "PASS", "reason": "ok", "replays": [
            {"name": "opening_fight_600", "ticks": 600, "passed": 10, "failed": 0,
             "result": "PASS", "first_divergent_tick": None}]}
    return report


def telemetry_summary(commit=COMMIT):
    return {
        "tool": "telemetry-summary", "schema_version": 1, "commit": commit,
        "files": ["/tmp/telemetry-000001.jsonl"], "records": 6, "torn_tail_lines": 0,
        "counts": {"session": 1, "frame_window": 2, "timing_window": 1, "thermal": 2},
        "sessions": [{"file": "/tmp/telemetry-000001.jsonl", "package": "com.ramentime.controllers",
                      "version_name": "0.1.20", "version_code": 20, "model": "Pixel 10 Pro XL",
                      "sdk": 37, "abi": "arm64-v8a", "unix_ms": 1792400000000}],
        "scenarios": {"courtyard": 1, "golden_chicken_four": 1},
        "thermal_statuses": {"2": 1, "0": 1},
        "duplicate_sequences": [],
        "manifest_candidates": [
            {"feature": "F04", "status_candidate": "INSTRUMENTED",
             "rules": [{"rule": "R2", "caveat": "boss identity is not recorded"}],
             "note": "Candidate only."},
            {"feature": "F16", "status_candidate": "INSTRUMENTED",
             "rules": [{"rule": "R1", "caveat": "criteria check owed"},
                       {"rule": "R4", "caveat": "criteria check owed"}],
             "note": "Candidate only."},
            {"feature": "F17", "status_candidate": "INSTRUMENTED",
             "rules": [{"rule": "R1", "caveat": "criteria check owed"}], "note": "Candidate only."},
            {"feature": "F27", "status_candidate": "INSTRUMENTED",
             "rules": [{"rule": "R3", "caveat": "criteria check owed"}], "note": "Candidate only."},
        ],
    }


def qa_lines(outcome="PASS"):
    return "\n".join([
        '{"v":1,"kind":"qa_run","seq":0,"package":"com.ramentime.controllers","version_name":"0.1.20","version_code":20,"model":"Pixel 10 Pro XL","sdk":37,"abi":"arm64-v8a","commit":null,"check":"replay","unix_ms":1792400000000}',
        '{"v":1,"kind":"qa_result","seq":1,"check":"replay","outcome":"%s","started_ms":1792400000000,"finished_ms":1792400000500,"duration_ms":500,"detail":"checkpoints 10/10, golden match"}' % outcome,
        '{"v":1,"kind":"qa_run","seq":0,"package":"com.ramentime.controllers","version_name":"0.1.20","version_code":20,"model":"Pixel 10 Pro XL","sdk":37,"abi":"arm64-v8a","commit":null,"check":"codec","unix_ms":1792400001000}',
        '{"v":1,"kind":"qa_result","seq":2,"check":"codec","outcome":"PASS","started_ms":1792400001000,"finished_ms":1792400001200,"duration_ms":200,"detail":"43/43 records byte-identical"}',
    ]) + "\n"


def emulator_manifest(commit=COMMIT, result="PASS"):
    phases = [{"name": "environment", "result": "PASS", "detail": "ok"},
              {"name": "launch", "result": "PASS", "detail": "ok"},
              {"name": "crash_scan", "result": "PASS", "detail": "no FATAL"}]
    if result == "FAIL":
        phases[2] = {"name": "crash_scan", "result": "FAIL", "detail": "FATAL found"}
    return {
        "environment": "EMULATOR",
        "environment_note": "Generic x86_64 emulator, NOT Tensor G5.",
        "host": "PAULINOPOWER1", "emulator_version": "37.2.13.0", "avd": "ramen_qa_api36",
        "image_sysdir": "system-images\\android-36\\google_apis\\x86_64\\",
        "apk": {"path": "C:\\x\\app-debug.apk", "sha256": "8E3BA4A0"},
        "commit": commit, "package": "com.ramentime.controllers",
        "serial": "emulator-5554", "result": result, "phases": phases,
        "evidence": ["docs\\evidence\\x\\logcat.txt"],
    }


_RUN_SEQ = [0]


def run_tool(tmp, extra_args):
    _RUN_SEQ[0] += 1
    out = os.path.join(tmp, "out-%d.json" % _RUN_SEQ[0])
    md = os.path.join(tmp, "out-%d.md" % _RUN_SEQ[0])
    cmd = [sys.executable, TOOL, "--commit", COMMIT, "--out", out, "--markdown", md] + extra_args
    proc = subprocess.run(cmd, capture_output=True, text=True)
    report = None
    if os.path.exists(out):
        with open(out, "r", encoding="utf-8") as handle:
            report = json.load(handle)
    md_text = None
    if os.path.exists(md):
        with open(md, "r", encoding="utf-8") as handle:
            md_text = handle.read()
    return proc, report, md_text, out


def feature(report, fid):
    for row in report["features"]:
        if row["feature"] == fid:
            return row
    raise AssertionError("feature %s missing" % fid)


def main():
    with tempfile.TemporaryDirectory() as tmp:
        manifest = os.path.join(tmp, "coverage-manifest.md")
        write(manifest, MANIFEST)
        gate_path = os.path.join(tmp, "gate.json")
        write(gate_path, json.dumps(gate_report()))
        tele_path = os.path.join(tmp, "tele.json")
        write(tele_path, json.dumps(telemetry_summary()))
        qa_path = os.path.join(tmp, "qa-000001.jsonl")
        write(qa_path, qa_lines())
        emu_dir = os.path.join(tmp, "emu")
        os.mkdir(emu_dir)
        write(os.path.join(emu_dir, "emulator-evidence.json"), json.dumps(emulator_manifest()))
        base = ["--manifest", manifest, "--gate-report", gate_path,
                "--telemetry-summary", tele_path, "--qa", qa_path,
                "--emulator-evidence", emu_dir, "--pixel-commit", COMMIT,
                "--features", "F01,F31", "--classification", "C"]

        # Case 1: full evidence, class C.
        proc, report, md_text, _ = run_tool(tmp, base)
        check(proc.returncode == 0, "case 1: exit 0 (stderr: %s)" % proc.stderr)
        check(report["verdict"] == "PASS", "case 1: verdict PASS")
        check(report["release_classification"] == "HARDWARE VALIDATION PENDING",
              "case 1: class C cannot be release-VALIDATED")
        check(feature(report, "F01")["assessment"]["HOST"]["status"] == "VALIDATED", "case 1: F01 HOST VALIDATED")
        check(feature(report, "F31")["assessment"]["HOST"]["status"] == "VALIDATED", "case 1: F31 HOST VALIDATED")
        check(feature(report, "F33")["assessment"]["HOST"]["status"] == "VALIDATED", "case 1: F33 HOST VALIDATED")
        check(feature(report, "F34")["assessment"]["HOST"]["status"] == "VALIDATED", "case 1: F34 HOST VALIDATED")
        check(feature(report, "F32")["assessment"]["EMULATOR"]["status"] == "VALIDATED", "case 1: F32 EMULATOR VALIDATED")
        check(feature(report, "F02")["assessment"]["HOST"]["status"] == "NO_ASSESSMENT",
              "case 1: F02 HOST has no rule, NO_ASSESSMENT")
        check(report["pixel"]["passive"]["result"] == "OBSERVED", "case 1: passive OBSERVED")
        check(report["pixel"]["interactive"]["result"] == "PASS", "case 1: interactive PASS")
        check("Host gate: PASS 4/4 suites" in md_text, "case 1: markdown host line")
        check("Emulator: PASS (1 manifest(s))" in md_text, "case 1: markdown emulator line")
        check("Pixel passive telemetry: OBSERVED" in md_text, "case 1: markdown passive line")
        check("Pixel interactive (QA Lab): PASS" in md_text, "case 1: markdown interactive line")
        check("F16 Render cache | NOT EXERCISED -> NO_ASSESSMENT" in md_text, "case 1: markdown feature row")

        # Case 2: class A with the same evidence -> VALIDATED.
        proc, report, _, _ = run_tool(tmp, base[:-1] + ["A"])
        check(proc.returncode == 0 and report["release_classification"] == "VALIDATED",
              "case 2: class A release VALIDATED")

        # Case 3: host-only.
        proc, report, md_text, _ = run_tool(tmp, ["--manifest", manifest, "--gate-report", gate_path])
        check(proc.returncode == 0, "case 3: exit 0")
        check(report["emulator"]["result"] == "NOT RUN", "case 3: emulator NOT RUN")
        check(report["pixel"]["passive"]["result"] == "NOT OBSERVED", "case 3: passive NOT OBSERVED")
        check(report["pixel"]["interactive"]["result"] == "NOT TESTED ON DEVICE", "case 3: interactive NOT TESTED")
        check("Emulator: NOT RUN" in md_text, "case 3: markdown says NOT RUN")
        check("NOT TESTED ON DEVICE" in md_text, "case 3: markdown says NOT TESTED ON DEVICE")
        check(report["performance"]["result"] == "NOT MEASURED", "case 3: performance NOT MEASURED")

        # Case 4: failed gate.
        bad_gate = os.path.join(tmp, "gate-bad.json")
        write(bad_gate, json.dumps(gate_report(verdict="FAIL", failed_suite="boss_tests")))
        proc, report, _, out_path = run_tool(tmp, ["--manifest", manifest, "--gate-report", bad_gate])
        check(proc.returncode == 1, "case 4: exit 1 on failed gate")
        check(report is not None, "case 4: report still written on failure")
        check(report["verdict"] == "FAIL", "case 4: verdict FAIL")
        check(feature(report, "F01")["assessment"]["HOST"]["status"] == "FAILED", "case 4: F01 FAILED")
        check(any("boss_tests" in r for r in report["regressions_detected"]), "case 4: regression names the suite")
        check(report["release_classification"] == "FAILED", "case 4: release FAILED")

        # Case 5: missing evidence fails loudly, no report.
        empty_dir = os.path.join(tmp, "empty")
        os.mkdir(empty_dir)
        proc, report, _, out_path = run_tool(tmp, ["--manifest", manifest, "--qa", empty_dir])
        check(proc.returncode == 2, "case 5a: empty qa dir exits 2")
        check(report is None, "case 5a: no report written")
        check("CONSOLIDATED-REPORT FAILURE" in proc.stderr, "case 5a: loud stderr")
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--gate-report",
                                            os.path.join(tmp, "nope.json")])
        check(proc.returncode == 2 and report is None, "case 5b: missing gate file exits 2, no report")

        # Case 6: malformed inputs fail loudly.
        bad = os.path.join(tmp, "bad.json")
        broken = gate_report()
        broken["verdict"] = "MAYBE"
        write(bad, json.dumps(broken))
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--gate-report", bad])
        check(proc.returncode == 2 and report is None, "case 6a: bad verdict value exits 2")
        bad_qa = os.path.join(tmp, "qa-bad.jsonl")
        write(bad_qa, '{"v":2,"kind":"qa_run","seq":0}\n')
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--qa", bad_qa])
        check(proc.returncode == 2 and report is None, "case 6b: QA schema v2 exits 2")
        bad_emu = os.path.join(tmp, "emu-bad.json")
        contradicted = emulator_manifest()
        contradicted["phases"][0]["result"] = "FAIL"  # result still PASS: contradiction
        write(bad_emu, json.dumps(contradicted))
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--emulator-evidence", bad_emu])
        check(proc.returncode == 2 and report is None, "case 6c: contradictory emulator manifest exits 2")
        bad_manifest = os.path.join(tmp, "manifest-bad.md")
        write(bad_manifest, MANIFEST.replace("NOT EXERCISED | NOT EXERCISED | NOT EXERCISED | P8 populates.",
                                             "MAYBE | NOT EXERCISED | NOT EXERCISED | P8 populates.", 1))
        proc, report, _, _ = run_tool(tmp, ["--manifest", bad_manifest, "--gate-report", gate_path])
        check(proc.returncode == 2 and report is None, "case 6d: unknown manifest status exits 2")
        proc, report, _, _ = run_tool(tmp, base + ["--features", "F99"])
        check(proc.returncode == 2 and report is None, "case 6e: unknown feature id exits 2")

        # Case 7: candidates never promote.
        proc, report, _, _ = run_tool(tmp, base)
        f16 = feature(report, "F16")["assessment"]["PIXEL"]
        check(f16["status"] == "NO_ASSESSMENT", "case 7: F16 PIXEL stays NO_ASSESSMENT")
        check(len(f16["candidates"]) == 1 and f16["candidates"][0]["status_candidate"] == "INSTRUMENTED",
              "case 7: F16 candidate carried")
        check(feature(report, "F33")["assessment"]["PIXEL"]["status"] == "EXERCISED",
              "case 7: F33 PIXEL EXERCISED (records prove the path ran)")

        # Case 8: QA Lab FAIL.
        qa_fail = os.path.join(tmp, "qa-fail.jsonl")
        write(qa_fail, qa_lines(outcome="FAIL"))
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--gate-report", gate_path,
                                            "--qa", qa_fail, "--pixel-commit", COMMIT])
        check(proc.returncode == 1 and report["verdict"] == "FAIL", "case 8: QA FAIL fails the report")
        check(any("replay" in r and "FAIL" in r for r in report["regressions_detected"]),
              "case 8: regression names the check")
        check(feature(report, "F34")["assessment"]["PIXEL"]["status"] == "EXERCISED",
              "case 8: F34 PIXEL EXERCISED (the Lab ran)")
        f31pix = feature(report, "F31")["assessment"]["PIXEL"]
        check(f31pix["status"] == "NO_ASSESSMENT" and len(f31pix["lab_evidence"]) == 1
              and f31pix["lab_evidence"][0]["outcome"] == "FAIL",
              "case 8: F31 PIXEL NO_ASSESSMENT with lab evidence attached")

        # Case 9: commit mismatch.
        emu_other = os.path.join(tmp, "emu-other.json")
        write(emu_other, json.dumps(emulator_manifest(commit=OTHER)))
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--gate-report", gate_path,
                                            "--emulator-evidence", emu_other])
        check(proc.returncode == 1 and report["verdict"] == "FAIL", "case 9: mismatch fails the report")
        check(any("another build" in f for f in report["failures"]), "case 9: failure names the mismatch")
        check(feature(report, "F32")["assessment"]["EMULATOR"]["status"] == "NO_ASSESSMENT",
              "case 9: F32 NO_ASSESSMENT on mismatched evidence")

        # Case 10: unstated telemetry provenance warns, does not fail.
        tele_unstated = os.path.join(tmp, "tele-unstated.json")
        summary = telemetry_summary(commit="UNSTATED (operator-supplied provenance required)")
        write(tele_unstated, json.dumps(summary))
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--gate-report", gate_path,
                                            "--telemetry-summary", tele_unstated])
        check(proc.returncode == 0, "case 10: unstated provenance does not fail")
        check(any("UNSTATED" in r for r in report["integration_risks"]), "case 10: unstated provenance is a risk")

        # Case 11: no evidence at all.
        proc = subprocess.run([sys.executable, TOOL, "--commit", COMMIT, "--manifest", manifest],
                              capture_output=True, text=True)
        check(proc.returncode == 2, "case 11: no evidence exits 2")

        # Case 12: v1 gate report accepted; replay ABSENT.
        v1_gate = os.path.join(tmp, "gate-v1.json")
        write(v1_gate, json.dumps(gate_report(version=1)))
        proc, report, _, _ = run_tool(tmp, ["--manifest", manifest, "--gate-report", v1_gate])
        check(proc.returncode == 0, "case 12: v1 gate report accepted")
        check(report["host"]["replay"]["result"] == "ABSENT", "case 12: replay ABSENT for v1")
        check(feature(report, "F31")["assessment"]["HOST"]["status"] == "NO_ASSESSMENT",
              "case 12: F31 NO_ASSESSMENT without replay evidence")

    print("consolidated-report selftest: PASS (%d checks)" % CHECKS)
    return 0


if __name__ == "__main__":
    sys.exit(main())
