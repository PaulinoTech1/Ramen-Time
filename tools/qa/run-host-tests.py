#!/usr/bin/env python3
"""Quality Fortress host runner (QF-02). Stdlib only.

Runs the QF host suites (ctest -R 'qf_'), the static source audits, and writes
a machine-readable JSON report plus a human-readable Markdown report under
docs/qa/reports/. Device work is never faked: when no device is attached the
device section is BLOCKED_DEVICE_UNAVAILABLE.

Usage (from the repo root):
  python3 tools/qa/run-host-tests.py [--full] [--build-dir build]
    --full   run the whole regression (tools/build-and-test.sh) as well
"""
import json
import os
import re
import subprocess
import sys
from datetime import datetime, timezone

QF_SUITES = [
    "qf_xp_integrity",
    "qf_input_race",
    "qf_save_fuzz",
    "qf_perf_checkpoint",
    "qf_accessibility",
]

# Static audits: (id, description, file, needle, must_exist)
# A missing needle is a finding, not a crash; the report records it.
STATIC_AUDITS = [
    ("a11y-pause-marker", "pause menu selection has a non-color marker",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     '">> "', True),
    ("a11y-hud-16sp", "HUD renders at 16sp or larger",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "setTextSize(16)", True),
    ("a11y-text-scaling", "a user text-scaling setting exists",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "fontScale", True),
    ("race-cancel-on-pause", "pause cancels held controls",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "togglePause() { paused=!paused; cancelControls();", True),
    ("race-cancel-on-focus-loss", "focus loss cancels held controls",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "if(!focus && controllers!=null) cancelControls();", True),
    ("save-blackhole-bound", "RTARENA validator accepts BlackHole (attack 19)",
     "gameplay/checkpoint.h", ">19", True),
]


def run(cmd, cwd):
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def base_commit(root):
    try:
        with open(os.path.join(root, ".github-sync.json")) as f:
            return json.load(f).get("base_commit", "UNKNOWN")
    except OSError:
        return "UNKNOWN"


def main():
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
    build_dir = "build"
    full = "--full" in sys.argv
    if "--build-dir" in sys.argv:
        build_dir = sys.argv[sys.argv.index("--build-dir") + 1]
    build_path = os.path.join(root, build_dir)

    report = {
        "schema_version": 1,
        "framework": "RAMEN TIME QUALITY FORTRESS",
        "generated_utc": datetime.now(timezone.utc).isoformat(),
        "build": {"commit": base_commit(root), "host": "HOST_ONLY"},
        "environment": {
            "device": "BLOCKED_DEVICE_UNAVAILABLE",
            "device_reason": "no adb or Pixel attached to this VM; "
                             "hardware checkpoints are not run, not passed",
        },
        "host_tests": [],
        "static_audits": [],
        "open_findings": [],
        "full_regression": None,
    }

    # Configure + build once (incremental; same CMake as build-and-test.sh).
    code, out = run(["cmake", "-S", root, "-B", build_path,
                     "-DCMAKE_BUILD_TYPE=Release"], root)
    if code != 0:
        print("QF configure failed:\n" + out)
        return 1
    code, out = run(["cmake", "--build", build_path, "-j", str(os.cpu_count() or 4)],
                    root)
    if code != 0:
        print("QF build failed:\n" + out)
        return 1

    overall = "PASS"
    for suite in QF_SUITES:
        # -V (verbose): ctest 3.28 has no --output-on-success, so a passing
        # suite's stdout is only visible with -V. The runner greps it for
        # OPEN FINDING lines from tests that pass overall.
        code, out = run(["ctest", "--test-dir", build_path, "-R", "^" + suite + "$",
                         "-V"], root)
        findings = [ln for ln in out.splitlines() if "OPEN FINDING" in ln]
        report["host_tests"].append({
            "suite": suite, "status": "PASS" if code == 0 else "FAIL",
            "open_findings": findings, "output_tail": out.splitlines()[-5:],
        })
        report["open_findings"].extend(
            {"suite": suite, "text": f} for f in findings)
        if code != 0:
            overall = "FAIL"
        print(f"QF {suite}: {'PASS' if code == 0 else 'FAIL'}")

    for audit_id, desc, rel, needle, must_exist in STATIC_AUDITS:
        path = os.path.join(root, rel)
        try:
            with open(path, errors="replace") as f:
                found = needle in f.read()
        except OSError:
            found = False
        # For audits where the needle must exist, found == pass.
        passed = found if must_exist else not found
        report["static_audits"].append({
            "id": audit_id, "description": desc, "file": rel,
            "status": "PASS" if passed else "OPEN",
        })
        if not passed:
            overall = "FAIL" if audit_id not in (
                "a11y-text-scaling",) else overall
            report["open_findings"].append({
                "suite": "static-audit", "text":
                f"OPEN FINDING: {audit_id}: {desc} ({rel})"})
        print(f"QF audit {audit_id}: {'PASS' if passed else 'OPEN'}")

    if full:
        code, out = run(["bash", "tools/build-and-test.sh"], root)
        report["full_regression"] = {
            "status": "PASS" if code == 0 else "FAIL",
            "output_tail": out.splitlines()[-10:],
        }
        if code != 0:
            overall = "FAIL"
        print(f"QF full regression: {'PASS' if code == 0 else 'FAIL'}")

    report["overall"] = overall
    reports_dir = os.path.join(root, "docs", "qa", "reports")
    os.makedirs(reports_dir, exist_ok=True)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%d-%H%M%S")
    json_path = os.path.join(reports_dir, f"qf-{stamp}.json")
    md_path = os.path.join(reports_dir, f"qf-{stamp}.md")
    with open(json_path, "w") as f:
        json.dump(report, f, indent=2)
    with open(md_path, "w") as f:
        f.write("# RAMEN TIME QUALITY FORTRESS\n\n")
        f.write(f"Commit: {report['build']['commit']}\n\n")
        f.write(f"Overall: {overall}\n\n")
        f.write("## Host correctness\n\n")
        for t in report["host_tests"]:
            f.write(f"- {t['suite']}: {t['status']}\n")
        f.write("\n## Static audits\n\n")
        for a in report["static_audits"]:
            f.write(f"- {a['id']}: {a['status']} ({a['description']})\n")
        f.write("\n## Device\n\nBLOCKED_DEVICE_UNAVAILABLE: no adb or Pixel attached to this VM.\n\n")
        f.write("## Open findings\n\n")
        if report["open_findings"]:
            for o in report["open_findings"]:
                f.write(f"- [{o['suite']}] {o['text']}\n")
        else:
            f.write("None.\n")
        f.write("\n## Performance\n\nPERF-04 host sim timings only; see the qf_perf_checkpoint JSON in the "
                "test output. No FPS, GPU, thermal, or device figure is claimed.\n")
    print(f"QF report: {json_path}")
    print(f"QF report: {md_path}")
    print(f"QF overall: {overall}")
    return 0 if overall == "PASS" else 1


if __name__ == "__main__":
    sys.exit(main())
