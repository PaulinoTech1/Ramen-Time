#!/usr/bin/env python3
"""Quality Fortress host runner (QF-02, Phase 2). Stdlib only.

Runs the QF host suites (ctest -R 'qf_'), the static source audits, and writes
a machine-readable JSON report plus a human-readable Markdown report under
docs/qa/reports/. Device work is never faked: when no device is attached the
device section is BLOCKED_DEVICE_UNAVAILABLE.

Classification (MAKE IT WORK Phase 2; a P1 finding must not hide inside PASS):
  PASS               every suite green, no open findings, no open audits
  PASS_WITH_FINDINGS every suite green, but at least one open finding exists
  INCOMPLETE         the run could not complete (configure/build failed, or a
                     suite binary was not found by ctest)
  FAIL               a suite failed, a P0 finding exists, or --full failed
FAIL dominates INCOMPLETE dominates PASS_WITH_FINDINGS dominates PASS.
Exit code is 0 for PASS and PASS_WITH_FINDINGS (open findings are tracked,
not build failures) and 1 for FAIL and INCOMPLETE.

Commit identification prefers real Git HEAD plus dirty status. This repo is
cloned via the GitHub API without a local .git, so the runner falls back to
.github-sync.json base_commit and says so: the base is the last pushed
commit, and dirty status is unavailable (null), not assumed clean.

Findings are machine-readable: suite output lines of the form
  OPEN FINDING P<n>: <text>
are parsed into {suite, severity, text}. Lines of the form
  MATRIX BLOCKED: <pair> (<reason>)
are recorded separately as blocked device/content work, not findings.
Suites print OPEN FINDING for known defects that pass overall; a hard
assertion is a suite failure instead.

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
    "qf_input_cancel",
    "qf_attack_coverage",
    "qf_map_navigation",
    "qf_cross_system",
]

# Static audits: (id, description, file, needle, severity).
# These track Java-only behavior the host cannot execute; the needles name
# the real implementation tokens, not guessed strings. Two needles went
# stale when D11 landed (setTextSize(16) became uiScaleTextSize(), and the
# fontScale guess never existed); Phase 2 replaced them with the actual
# setting code, and the behavioral host tests (qf_accessibility scale
# independence, qf_input_race cancel coverage) carry the verifiable half.
# A failed audit is an open finding at its severity, never a silent pass.
STATIC_AUDITS = [
    ("a11y-pause-marker", "pause menu selection has a non-color marker",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     '">> "', "P2"),
    ("a11y-hud-16sp", "HUD text size comes from the UI-scale function "
     "(default 16sp)",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "uiScaleTextSize()", "P2"),
    ("a11y-text-scaling", "a user text-scaling control exists",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "cycleUiScale()", "P2"),
    ("race-cancel-on-pause", "pause cancels held controls",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "togglePause() { paused=!paused; cancelControls();", "P1"),
    ("race-cancel-on-focus-loss", "focus loss cancels held controls",
     "app/src/main/java/com/ramentime/game/controllers/GameActivity.java",
     "if(!focus && controllers!=null) cancelControls();", "P1"),
    ("save-blackhole-bound", "RTARENA validator accepts BlackHole (attack 19)",
     "gameplay/checkpoint.h", ">19", "P0"),
]

FINDING_RE = re.compile(r"OPEN FINDING\s+(P[0-3])\s*:\s*(.*)")
FINDING_LOOSE_RE = re.compile(r"OPEN FINDING\s*:?\s*(.*)")
BLOCKED_RE = re.compile(r"MATRIX BLOCKED\s*:\s*(.*)")

# Classification ranks: FAIL dominates INCOMPLETE dominates
# PASS_WITH_FINDINGS dominates PASS.
RANK = {"PASS": 0, "PASS_WITH_FINDINGS": 1, "INCOMPLETE": 2, "FAIL": 3}
RANK_NAME = {v: k for k, v in RANK.items()}


def run(cmd, cwd):
    r = subprocess.run(cmd, cwd=cwd, capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def identify_commit(root):
    """Real Git HEAD + dirty status when a .git exists; otherwise the sync
    file's last-pushed base_commit, labeled as such with dirty unknown."""
    code, out = run(["git", "-C", root, "rev-parse", "HEAD"], root)
    if code == 0 and out.strip():
        _, status = run(["git", "-C", root, "status", "--porcelain"], root)
        return {"commit": out.strip(), "commit_source": "git",
                "dirty": bool(status.strip()), "commit_note": ""}
    try:
        with open(os.path.join(root, ".github-sync.json")) as f:
            base = json.load(f).get("base_commit", "UNKNOWN")
    except OSError:
        base = "UNKNOWN"
    return {"commit": base, "commit_source": "sync-file", "dirty": None,
            "commit_note": "no local .git; base_commit is the last pushed "
                           "commit and dirty status is unavailable, not "
                           "assumed clean"}


def parse_findings(suite, out):
    """Structured findings + blocked markers from one suite's verbose output."""
    findings, blocked = [], []
    for ln in out.splitlines():
        m = FINDING_RE.search(ln)
        if m:
            findings.append({"suite": suite, "severity": m.group(1),
                             "text": m.group(2).strip()})
            continue
        m2 = FINDING_LOOSE_RE.search(ln)
        if m2 and "OPEN FINDING" in ln:
            findings.append({"suite": suite, "severity": "unknown",
                             "text": m2.group(1).strip()})
            continue
        m3 = BLOCKED_RE.search(ln)
        if m3:
            blocked.append({"suite": suite, "text": m3.group(1).strip()})
    return findings, blocked


def main():
    root = os.path.abspath(os.path.join(os.path.dirname(__file__), "..", ".."))
    build_dir = "build"
    full = "--full" in sys.argv
    if "--build-dir" in sys.argv:
        build_dir = sys.argv[sys.argv.index("--build-dir") + 1]
    build_path = os.path.join(root, build_dir)

    build_info = identify_commit(root)
    report = {
        "schema_version": 2,
        "framework": "RAMEN TIME QUALITY FORTRESS",
        "generated_utc": datetime.now(timezone.utc).isoformat(),
        "build": dict(build_info, host="HOST_ONLY"),
        "environment": {
            "device": "BLOCKED_DEVICE_UNAVAILABLE",
            "device_reason": "no adb or Pixel attached to this VM; "
                             "hardware checkpoints are not run, not passed",
        },
        "host_tests": [],
        "static_audits": [],
        "open_findings": [],
        "blocked": [],
        "full_regression": None,
    }
    rank = RANK["PASS"]

    def write_reports(overall):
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
            f.write(f"Commit: {report['build']['commit']} "
                    f"({report['build']['commit_source']}")
            if report['build']['dirty'] is not None:
                f.write(f", dirty={report['build']['dirty']}")
            f.write(")\n\n")
            if report['build']['commit_note']:
                f.write(f"Commit note: {report['build']['commit_note']}\n\n")
            f.write(f"Overall: {overall}\n\n")
            f.write("Classification: PASS = all green, no findings; "
                    "PASS_WITH_FINDINGS = all green with open findings; "
                    "INCOMPLETE = the run could not complete; "
                    "FAIL = a suite failed or a P0 finding exists.\n\n")
            f.write("## Host correctness\n\n")
            for t in report["host_tests"]:
                f.write(f"- {t['suite']}: {t['status']}\n")
            f.write("\n## Static audits\n\n")
            for a in report["static_audits"]:
                f.write(f"- {a['id']}: {a['status']} ({a['description']})\n")
            f.write("\n## Device\n\nBLOCKED_DEVICE_UNAVAILABLE: no adb or "
                    "Pixel attached to this VM.\n\n")
            f.write("## Open findings\n\n")
            if report["open_findings"]:
                for o in report["open_findings"]:
                    f.write(f"- [{o['severity']}] [{o['suite']}] {o['text']}\n")
            else:
                f.write("None.\n")
            f.write("\n## Blocked (device or content, not findings)\n\n")
            if report["blocked"]:
                for b in report["blocked"]:
                    f.write(f"- [{b['suite']}] {b['text']}\n")
            else:
                f.write("None.\n")
            f.write("\n## Performance\n\nPERF-04 host sim timings only; see "
                    "the qf_perf_checkpoint JSON in the test output. No FPS, "
                    "GPU, thermal, or device figure is claimed.\n")
        print(f"QF report: {json_path}")
        print(f"QF report: {md_path}")
        print(f"QF overall: {overall}")
        return json_path, md_path

    # Configure + build once (incremental; same CMake as build-and-test.sh).
    code, out = run(["cmake", "-S", root, "-B", build_path,
                     "-DCMAKE_BUILD_TYPE=Release"], root)
    if code != 0:
        print("QF configure failed:\n" + out)
        report["host_tests"].append({
            "suite": "(configure)", "status": "INCOMPLETE",
            "open_findings": [], "output_tail": out.splitlines()[-5:],
        })
        write_reports("INCOMPLETE")
        return 1
    code, out = run(["cmake", "--build", build_path, "-j", str(os.cpu_count() or 4)],
                    root)
    if code != 0:
        print("QF build failed:\n" + out)
        report["host_tests"].append({
            "suite": "(build)", "status": "INCOMPLETE",
            "open_findings": [], "output_tail": out.splitlines()[-5:],
        })
        write_reports("INCOMPLETE")
        return 1

    for suite in QF_SUITES:
        # -V (verbose): ctest 3.28 has no --output-on-success, so a passing
        # suite's stdout is only visible with -V. The runner parses it for
        # OPEN FINDING and MATRIX BLOCKED lines from tests that pass overall.
        code, out = run(["ctest", "--test-dir", build_path, "-R", "^" + suite + "$",
                         "-V"], root)
        findings, blocked = parse_findings(suite, out)
        if "No tests were found" in out:
            status = "INCOMPLETE"
            rank = max(rank, RANK["INCOMPLETE"])
        else:
            status = "PASS" if code == 0 else "FAIL"
            if code != 0:
                rank = max(rank, RANK["FAIL"])
        report["host_tests"].append({
            "suite": suite, "status": status,
            "open_findings": findings, "output_tail": out.splitlines()[-5:],
        })
        report["open_findings"].extend(findings)
        report["blocked"].extend(blocked)
        for f in findings:
            if f["severity"] == "P0":
                rank = max(rank, RANK["FAIL"])
            else:
                rank = max(rank, RANK["PASS_WITH_FINDINGS"])
        print(f"QF {suite}: {status}")

    for audit_id, desc, rel, needle, severity in STATIC_AUDITS:
        path = os.path.join(root, rel)
        try:
            with open(path, errors="replace") as f:
                found = needle in f.read()
        except OSError:
            found = False
        report["static_audits"].append({
            "id": audit_id, "description": desc, "file": rel,
            "severity": severity,
            "status": "PASS" if found else "OPEN",
        })
        if not found:
            report["open_findings"].append({
                "suite": "static-audit", "severity": severity,
                "text": f"{audit_id}: {desc} ({rel})"})
            rank = max(rank, RANK["FAIL"] if severity == "P0"
                       else RANK["PASS_WITH_FINDINGS"])
        print(f"QF audit {audit_id}: {'PASS' if found else 'OPEN'}")

    if full:
        code, out = run(["bash", "tools/build-and-test.sh"], root)
        report["full_regression"] = {
            "status": "PASS" if code == 0 else "FAIL",
            "output_tail": out.splitlines()[-10:],
        }
        if code != 0:
            rank = max(rank, RANK["FAIL"])
        print(f"QF full regression: {'PASS' if code == 0 else 'FAIL'}")

    overall = RANK_NAME[rank]
    write_reports(overall)
    return 0 if overall in ("PASS", "PASS_WITH_FINDINGS") else 1


if __name__ == "__main__":
    sys.exit(main())
