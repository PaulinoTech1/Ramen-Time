#!/usr/bin/env python3
"""Self-test for tools/device-backlog.py (P10).

Guards the backlog manager with inline fixtures in temp files: no
network, no builds, no device, no repo writes. Run:

  python3 tools/device-backlog-selftest.py

Exit 0 iff every case behaves as specified. The cases:
  1. A valid fixture loads (3 items, version 1).
  2. list filters by status, class, milestone substring, feature.
  3. summary counts by status/class/milestone.
  4. show finds an item; an unknown id refuses (exit 1).
  5. mark with complete provenance records evidence: status
     EVIDENCED, SHA-256 of the artifact, commit, device, outcome.
  6. Re-marking moves the old record to evidence_history.
  7. mark refuses without --evidence / --commit / --device.
  8. mark refuses when the evidence file does not exist.
  9. mark refuses a short or non-hex commit.
 10. block/unblock cycle; block refuses on an EVIDENCED item;
     unblock refuses on a non-BLOCKED item.
 11. Malformed backlogs fail with exit 2 and write nothing:
     invalid JSON, wrong version, duplicate id, unknown status,
     unknown class, EVIDENCED without a record, BLOCKED without
     a reason, missing required field.
 12. render output names every item and its status.
 13. The CLI end to end (subprocess): validate OK, mark refusal
     exit codes, and a mark round-trip through the real file.
"""

import importlib.util
import json
import os
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location(
    "device_backlog", os.path.join(HERE, "device-backlog.py")
)
device_backlog = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(device_backlog)

CHECKS = 0

FAKE_SHA = "879e72d060fd84e2c10eead451d89f2f89207d5b"
FAKE_SHA2 = "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"


def check(ok, what):
    global CHECKS
    CHECKS += 1
    if not ok:
        print("FAIL: %s" % what)
        sys.exit(1)


def expect_error(fn, exit_code, what):
    global CHECKS
    CHECKS += 1
    try:
        fn()
    except device_backlog.BacklogError as exc:
        if exc.exit_code != exit_code:
            print("FAIL: %s (exit %d, want %d)"
                  % (what, exc.exit_code, exit_code))
            sys.exit(1)
        return
    print("FAIL: %s (no error raised)" % what)
    sys.exit(1)


def fixture_item(item_id, milestone="M", feature="F33", cls="C",
                 status="NOT_EVIDENCED"):
    return {
        "id": item_id,
        "milestone": milestone,
        "feature": feature,
        "source_id": "",
        "title": "title %s" % item_id,
        "check": "check %s" % item_id,
        "device": "Pixel 10 Pro XL",
        "evidence": "artifact %s" % item_id,
        "class": cls,
        "status": status,
        "source": "doc §1",
        "blocked_by": "",
        "blocked_reason": "",
        "evidence_record": None,
        "evidence_history": [],
    }


def fixture_data():
    return {
        "backlog_version": 1,
        "items": [
            fixture_item("DEV-001", milestone="Alpha", feature="F33",
                         cls="C"),
            fixture_item("DEV-002", milestone="Alpha", feature="F34",
                         cls="D"),
            fixture_item("DEV-003", milestone="Beta", feature="F33",
                         cls="E"),
        ],
    }


def write_fixture(directory, data, name="backlog.json"):
    path = os.path.join(directory, name)
    with open(path, "w", encoding="utf-8") as fh:
        json.dump(data, fh, indent=2)
    return path


def main():
    with tempfile.TemporaryDirectory() as tmp:
        # 1. Valid fixture loads.
        path = write_fixture(tmp, fixture_data())
        data = device_backlog.load_backlog(path)
        check(len(data["items"]) == 3, "fixture loads 3 items")
        check(data["backlog_version"] == 1, "fixture version is 1")

        # 2. Filters.
        check(len(device_backlog.filter_items(data, status="NOT_EVIDENCED")) == 3,
              "status filter matches all")
        check(len(device_backlog.filter_items(data, status="EVIDENCED")) == 0,
              "status filter matches none")
        check(len(device_backlog.filter_items(data, cls="D")) == 1,
              "class filter matches one")
        check(len(device_backlog.filter_items(data, milestone="alp")) == 2,
              "milestone substring filter is case-insensitive")
        check(len(device_backlog.filter_items(data, feature="F33")) == 2,
              "feature filter matches two")
        check(len(device_backlog.filter_items(
            data, milestone="Beta", cls="E")) == 1,
            "combined filters intersect")

        # 3. Summary counts.
        summary = device_backlog.summarize(data)
        check(summary["total"] == 3, "summary total")
        check(summary["by_status"]["NOT_EVIDENCED"] == 3,
              "summary status count")
        check(summary["by_class"] == {"B": 0, "C": 1, "D": 1, "E": 1},
              "summary class counts")
        check(summary["by_milestone"] == {"Alpha": 2, "Beta": 1},
              "summary milestone counts")

        # 4. show / unknown id.
        check(device_backlog.find_item(data, "DEV-002")["feature"] == "F34",
              "find_item returns the item")
        expect_error(lambda: device_backlog.find_item(data, "DEV-999"),
                     1, "unknown id refuses")

        # Evidence artifact for marking.
        artifact = os.path.join(tmp, "evidence.png")
        with open(artifact, "wb") as fh:
            fh.write(b"fake screenshot bytes")
        import hashlib
        want_sha = hashlib.sha256(b"fake screenshot bytes").hexdigest()

        # 5. Mark with complete provenance.
        item = device_backlog.do_mark(
            data, "DEV-001", artifact, FAKE_SHA, "Pixel 10 Pro XL 58270DLCQ004Q8",
            outcome="PASS", notes="n", recorded_by="tester",
            recorded_at_utc="2026-11-15T20:00:00Z")
        check(item["status"] == "EVIDENCED", "mark sets EVIDENCED")
        rec = item["evidence_record"]
        check(rec["evidence_sha256"] == want_sha, "mark records SHA-256")
        check(rec["commit"] == FAKE_SHA, "mark records commit")
        check(rec["device"] == "Pixel 10 Pro XL 58270DLCQ004Q8",
              "mark records device")
        check(rec["outcome"] == "PASS", "mark records outcome")
        check(rec["recorded_at_utc"] == "2026-11-15T20:00:00Z",
              "mark records timestamp")
        check(item["evidence_history"] == [], "first mark has no history")

        # 6. Re-mark moves the old record to history.
        device_backlog.do_mark(
            data, "DEV-001", artifact, FAKE_SHA2, "Pixel 10 Pro XL",
            recorded_at_utc="2026-11-16T20:00:00Z")
        check(len(item["evidence_history"]) == 1,
              "re-mark appends one history record")
        check(item["evidence_history"][0]["commit"] == FAKE_SHA,
              "history holds the old commit")
        check(item["evidence_record"]["commit"] == FAKE_SHA2,
              "current record holds the new commit")

        # 7-9. Mark refusals.
        expect_error(lambda: device_backlog.do_mark(
            data, "DEV-002", "", FAKE_SHA, "Pixel"), 1,
            "mark without evidence refuses")
        expect_error(lambda: device_backlog.do_mark(
            data, "DEV-002", artifact, "", "Pixel"), 1,
            "mark without commit refuses")
        expect_error(lambda: device_backlog.do_mark(
            data, "DEV-002", artifact, FAKE_SHA, ""), 1,
            "mark without device refuses")
        expect_error(lambda: device_backlog.do_mark(
            data, "DEV-002", os.path.join(tmp, "missing.png"),
            FAKE_SHA, "Pixel"), 1, "mark with missing evidence file refuses")
        expect_error(lambda: device_backlog.do_mark(
            data, "DEV-002", artifact, "879e72d0", "Pixel"), 1,
            "mark with a short SHA refuses")
        expect_error(lambda: device_backlog.do_mark(
            data, "DEV-002", artifact, "g" * 40, "Pixel"), 1,
            "mark with a non-hex SHA refuses")
        check(device_backlog.find_item(data, "DEV-002")["status"]
              == "NOT_EVIDENCED", "refused marks leave the item untouched")

        # 10. Block/unblock.
        device_backlog.do_block(data, "DEV-002", "waiting on hardware")
        check(device_backlog.find_item(data, "DEV-002")["status"] == "BLOCKED",
              "block sets BLOCKED")
        expect_error(lambda: device_backlog.do_block(
            data, "DEV-001", "x"), 1, "block on an EVIDENCED item refuses")
        expect_error(lambda: device_backlog.do_block(
            data, "DEV-003", ""), 1, "block without a reason refuses")
        device_backlog.do_unblock(data, "DEV-002")
        check(device_backlog.find_item(data, "DEV-002")["status"]
              == "NOT_EVIDENCED", "unblock restores NOT_EVIDENCED")
        expect_error(lambda: device_backlog.do_unblock(data, "DEV-002"),
                     1, "unblock on a non-BLOCKED item refuses")

        # 11. Malformed backlogs: exit 2, nothing written.
        def malformed(raw, what):
            bad = os.path.join(tmp, "bad.json")
            with open(bad, "w", encoding="utf-8") as fh:
                fh.write(raw)
            before = open(bad, "rb").read()
            expect_error(lambda: device_backlog.load_backlog(bad), 2, what)
            check(open(bad, "rb").read() == before,
                  "%s: malformed file untouched" % what)

        malformed("{not json", "invalid JSON")
        bad = fixture_data()
        bad["backlog_version"] = 2
        malformed(json.dumps(bad), "wrong version")
        bad = fixture_data()
        bad["items"].append(fixture_item("DEV-001"))
        malformed(json.dumps(bad), "duplicate id")
        bad = fixture_data()
        bad["items"][0]["status"] = "DONE"
        malformed(json.dumps(bad), "unknown status")
        bad = fixture_data()
        bad["items"][0]["class"] = "A"
        malformed(json.dumps(bad), "unknown class")
        bad = fixture_data()
        bad["items"][0]["status"] = "EVIDENCED"
        malformed(json.dumps(bad), "EVIDENCED without a record")
        bad = fixture_data()
        bad["items"][0]["status"] = "BLOCKED"
        malformed(json.dumps(bad), "BLOCKED without a reason")
        bad = fixture_data()
        del bad["items"][0]["check"]
        malformed(json.dumps(bad), "missing required field")
        bad = fixture_data()
        bad["items"][0]["evidence_record"] = {
            "evidence_path": "x", "evidence_sha256": "zz", "commit": FAKE_SHA,
            "device": "d", "outcome": "", "notes": "",
            "recorded_at_utc": "t", "recorded_by": ""}
        bad["items"][0]["status"] = "EVIDENCED"
        malformed(json.dumps(bad), "record with a bad SHA-256")

        # 12. Render names every item and status.
        text = device_backlog.render_markdown(data,
                                              device_backlog.summarize(data))
        for item_id in ("DEV-001", "DEV-002", "DEV-003"):
            check(item_id in text, "render names %s" % item_id)
        check("EVIDENCED" in text and "NOT_EVIDENCED" in text,
              "render carries status labels")

        # 13. CLI end to end through a subprocess.
        cli_path = write_fixture(tmp, fixture_data(), "cli.json")
        tool = os.path.join(HERE, "device-backlog.py")

        def run_cli(argv):
            return subprocess.run(
                [sys.executable, tool, "--backlog", cli_path] + argv,
                capture_output=True, text=True)

        result = run_cli(["validate"])
        check(result.returncode == 0 and result.stdout.startswith("OK:"),
              "CLI validate passes")
        result = run_cli(["mark", "DEV-001", "--evidence", artifact,
                          "--commit", "short", "--device", "Pixel"])
        check(result.returncode == 1, "CLI mark with a short SHA exits 1")
        result = run_cli(["mark", "DEV-001", "--evidence", artifact,
                          "--commit", FAKE_SHA, "--device", "Pixel 10 Pro XL"])
        check(result.returncode == 0, "CLI mark succeeds")
        reloaded = device_backlog.load_backlog(cli_path)
        check(device_backlog.find_item(reloaded, "DEV-001")["status"]
              == "EVIDENCED", "CLI mark persisted to the file")
        result = run_cli(["summary", "--format", "json"])
        check(result.returncode == 0
              and json.loads(result.stdout)["by_status"]["EVIDENCED"] == 1,
              "CLI summary JSON reflects the mark")

    print("device-backlog-selftest: %d checks passed" % CHECKS)
    return 0


if __name__ == "__main__":
    sys.exit(main())
