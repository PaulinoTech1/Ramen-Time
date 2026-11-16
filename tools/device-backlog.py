#!/usr/bin/env python3
"""Device-evidence backlog manager (validation system P10).

The backlog is the INPUT-side tracker for device evidence: every check
owed on the Pixel, the emulator, or external hardware, each with the
exact steps, the expected artifact, its A-E class, and its status.
Every item starts NOT_EVIDENCED. An item moves to EVIDENCED only when
an operator records a real artifact with full provenance (evidence
file + commit + device identity); the tool refuses to mark without
all three, and it never invents, synthesizes, or backdates evidence.

This tool is the complement of tools/consolidated-report.py (P8),
which is the OUTPUT-side aggregator: the consolidated report consumes
evidence files, while this backlog records where evidence lives and
what is still owed. This tool never writes the coverage manifest and
never promotes a manifest status; promotion stays a human criteria
check per docs/validation/coverage-manifest.md.

The backlog file lives in the repo at docs/validation/device-backlog.json
and is edited through this tool only. Marking evidence edits the repo
file; the change reaches main through the normal push train (full gate,
no force-push). The tool itself never pushes, never contacts a device,
and never edits evidence files: it reads an evidence file once to hash
it, and writes only the backlog file (and a render file when asked).

Usage:
  python3 tools/device-backlog.py list [--status S] [--class C]
      [--milestone TEXT] [--feature Fxx] [--format table|json]
  python3 tools/device-backlog.py summary [--format table|json]
  python3 tools/device-backlog.py show DEV-001
  python3 tools/device-backlog.py mark DEV-001 --evidence <path>
      --commit <40-hex SHA> --device "<identity>"
      [--outcome TEXT] [--notes TEXT] [--by NAME]
  python3 tools/device-backlog.py block DEV-001 --reason TEXT
  python3 tools/device-backlog.py unblock DEV-001
  python3 tools/device-backlog.py render [--out <report.md>]
  python3 tools/device-backlog.py validate

  --backlog <path> overrides the backlog file (default: the tree's
  docs/validation/device-backlog.json, resolved from this script).

Exit codes: 0 success; 1 refusal or usage error (unknown id, missing
provenance, unreadable evidence file, invalid commit); 2 malformed
backlog (invalid JSON, wrong version, duplicate ids, unknown status
or class, inconsistent status/record pairs). On exit 2 nothing is
written. Statuses render as text labels plus a symbol; the symbol is
never the sole indicator (manifest rule 5).
"""

import argparse
import hashlib
import json
import os
import re
import sys
import tempfile

BACKLOG_VERSION = 1
STATUSES = ("NOT_EVIDENCED", "EVIDENCED", "BLOCKED")
CLASSES = ("B", "C", "D", "E")
STATUS_SYMBOLS = {"NOT_EVIDENCED": "[ ]", "EVIDENCED": "[x]", "BLOCKED": "[!]"}

REQUIRED_FIELDS = ("id", "milestone", "feature", "title", "check",
                   "device", "evidence", "class", "status", "source")
RECORD_FIELDS = ("evidence_path", "evidence_sha256", "commit", "device",
                 "outcome", "notes", "recorded_at_utc", "recorded_by")

ID_RE = re.compile(r"^DEV-\d{3}$")
SHA_RE = re.compile(r"^[0-9a-f]{40}$")
SHA256_RE = re.compile(r"^[0-9a-f]{64}$")


class BacklogError(Exception):
    """An error that maps to a CLI exit code. exit_code 1 = refusal /
    usage error; 2 = malformed backlog or invocation."""

    def __init__(self, message, exit_code=1):
        super().__init__(message)
        self.exit_code = exit_code


def default_backlog_path():
    here = os.path.dirname(os.path.abspath(__file__))
    return os.path.join(os.path.dirname(here), "docs", "validation",
                        "device-backlog.json")


def fail_malformed(message):
    raise BacklogError("DEVICE-BACKLOG MALFORMED: %s" % message, 2)


def validate_record(record, where):
    if not isinstance(record, dict):
        fail_malformed("%s: evidence record is not an object" % where)
    for field in RECORD_FIELDS:
        if field not in record:
            fail_malformed("%s: evidence record missing field %r"
                           % (where, field))
        if not isinstance(record[field], str):
            fail_malformed("%s: evidence record field %r is not a string"
                           % (where, field))
    if not SHA256_RE.match(record["evidence_sha256"]):
        fail_malformed("%s: evidence_sha256 is not 64 hex chars" % where)
    if not SHA_RE.match(record["commit"]):
        fail_malformed("%s: commit is not a 40-char hex SHA" % where)
    if not record["evidence_path"]:
        fail_malformed("%s: evidence_path is empty" % where)
    if not record["device"]:
        fail_malformed("%s: device is empty" % where)


def validate_item(item, seen_ids):
    where = "item %r" % (item.get("id") if isinstance(item, dict) else item)
    if not isinstance(item, dict):
        fail_malformed("%s: backlog item is not an object" % where)
    for field in REQUIRED_FIELDS:
        if field not in item:
            fail_malformed("%s: missing field %r" % (where, field))
        if not isinstance(item[field], str):
            fail_malformed("%s: field %r is not a string" % (where, field))
    if not ID_RE.match(item["id"]):
        fail_malformed("%s: id is not of the form DEV-NNN" % where)
    if item["id"] in seen_ids:
        fail_malformed("duplicate item id %s" % item["id"])
    seen_ids.add(item["id"])
    if item["class"] not in CLASSES:
        fail_malformed("%s: unknown class %r" % (where, item["class"]))
    if item["status"] not in STATUSES:
        fail_malformed("%s: unknown status %r" % (where, item["status"]))
    if not item["title"] or not item["check"] or not item["evidence"]:
        fail_malformed("%s: title/check/evidence must be non-empty" % where)
    record = item.get("evidence_record")
    if item["status"] == "EVIDENCED" and record is None:
        fail_malformed("%s: EVIDENCED without an evidence record" % where)
    if record is not None:
        validate_record(record, where)
    history = item.get("evidence_history", [])
    if not isinstance(history, list):
        fail_malformed("%s: evidence_history is not a list" % where)
    for i, old in enumerate(history):
        validate_record(old, "%s history[%d]" % (where, i))
    if item["status"] == "BLOCKED" and not item.get("blocked_reason"):
        fail_malformed("%s: BLOCKED without a blocked_reason" % where)


def load_backlog(path):
    try:
        with open(path, "r", encoding="utf-8") as fh:
            data = json.load(fh)
    except FileNotFoundError:
        raise BacklogError("DEVICE-BACKLOG FAILURE: backlog file not found: "
                           "%s" % path, 1)
    except (OSError, UnicodeDecodeError) as exc:
        raise BacklogError("DEVICE-BACKLOG FAILURE: cannot read backlog "
                           "file %s: %s" % (path, exc), 1)
    except json.JSONDecodeError as exc:
        fail_malformed("backlog file %s is not valid JSON: %s" % (path, exc))
    if not isinstance(data, dict):
        fail_malformed("backlog root is not an object")
    if data.get("backlog_version") != BACKLOG_VERSION:
        fail_malformed("backlog_version is %r, expected %d"
                       % (data.get("backlog_version"), BACKLOG_VERSION))
    items = data.get("items")
    if not isinstance(items, list):
        fail_malformed("items is not a list")
    seen = set()
    for item in items:
        validate_item(item, seen)
    return data


def save_backlog(path, data):
    text = json.dumps(data, indent=2, ensure_ascii=False) + "\n"
    directory = os.path.dirname(os.path.abspath(path))
    fd, tmp = tempfile.mkstemp(prefix=".device-backlog-",
                               dir=directory, text=True)
    try:
        with os.fdopen(fd, "w", encoding="utf-8") as fh:
            fh.write(text)
        os.replace(tmp, path)
    except BaseException:
        try:
            os.unlink(tmp)
        except OSError:
            pass
        raise


def find_item(data, item_id):
    for item in data["items"]:
        if item["id"] == item_id:
            return item
    raise BacklogError("DEVICE-BACKLOG FAILURE: unknown item id %s" % item_id,
                       1)


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as fh:
        for chunk in iter(lambda: fh.read(65536), b""):
            digest.update(chunk)
    return digest.hexdigest()


def filter_items(data, status=None, cls=None, milestone=None, feature=None):
    out = []
    for item in data["items"]:
        if status is not None and item["status"] != status:
            continue
        if cls is not None and item["class"] != cls:
            continue
        if milestone is not None and milestone.lower() not in item["milestone"].lower():
            continue
        if feature is not None and item["feature"] != feature:
            continue
        out.append(item)
    return out


def summarize(data):
    by_status = {s: 0 for s in STATUSES}
    by_class = {c: 0 for c in CLASSES}
    by_milestone = {}
    for item in data["items"]:
        by_status[item["status"]] += 1
        by_class[item["class"]] += 1
        by_milestone[item["milestone"]] = by_milestone.get(item["milestone"], 0) + 1
    return {
        "total": len(data["items"]),
        "by_status": by_status,
        "by_class": by_class,
        "by_milestone": by_milestone,
    }


def format_status(status):
    return "%s %s" % (STATUS_SYMBOLS[status], status)


def format_table(items):
    lines = ["ID       CLASS  STATUS          FEATURE  TITLE"]
    for item in items:
        lines.append("%-8s %-6s %-15s %-8s %s" % (
            item["id"], item["class"], format_status(item["status"]),
            item["feature"] or "-", item["title"]))
    lines.append("%d item(s)" % len(items))
    return "\n".join(lines) + "\n"


def format_summary_table(summary):
    lines = ["Device-evidence backlog: %d item(s)" % summary["total"], ""]
    lines.append("By status:")
    for status in STATUSES:
        lines.append("  %-15s %d" % (format_status(status),
                                     summary["by_status"][status]))
    lines.append("By class:")
    for cls in CLASSES:
        lines.append("  %s  %d" % (cls, summary["by_class"][cls]))
    lines.append("By milestone:")
    for name in sorted(summary["by_milestone"]):
        lines.append("  %s: %d" % (name, summary["by_milestone"][name]))
    return "\n".join(lines) + "\n"


def format_detail(item):
    lines = ["%s  %s" % (item["id"], item["title"]),
             "  milestone: %s" % item["milestone"],
             "  feature:   %s" % (item["feature"] or "(none)"),
             "  class:     %s" % item["class"],
             "  status:    %s" % format_status(item["status"]),
             "  device:    %s" % item["device"],
             "  source:    %s" % item["source"]]
    if item.get("source_id"):
        lines.append("  source id: %s" % item["source_id"])
    if item.get("blocked_by"):
        lines.append("  blocked by: %s" % item["blocked_by"])
    if item["status"] == "BLOCKED":
        lines.append("  blocked reason: %s" % item.get("blocked_reason", ""))
    lines.append("  check:     %s" % item["check"])
    lines.append("  evidence expected: %s" % item["evidence"])
    record = item.get("evidence_record")
    if record is not None:
        lines.append("  evidence recorded:")
        for field in RECORD_FIELDS:
            lines.append("    %s: %s" % (field, record[field]))
    history = item.get("evidence_history", [])
    if history:
        lines.append("  prior evidence records: %d" % len(history))
        for old in history:
            lines.append("    %s @ %s (%s)"
                         % (old["commit"][:12], old["recorded_at_utc"],
                            old["device"]))
    return "\n".join(lines) + "\n"


def render_markdown(data, summary):
    lines = ["# Device-evidence backlog (generated rendering)",
             "",
             "Generated by `tools/device-backlog.py render` from",
             "`docs/validation/device-backlog.json`. The JSON file is the",
             "record; this rendering is a readable snapshot and is never",
             "edited by hand. Statuses are text labels plus symbols; the",
             "symbol is never the sole indicator.",
             "",
             "Total: %d item(s). NOT_EVIDENCED: %d. EVIDENCED: %d. "
             "BLOCKED: %d." % (summary["total"],
                               summary["by_status"]["NOT_EVIDENCED"],
                               summary["by_status"]["EVIDENCED"],
                               summary["by_status"]["BLOCKED"]),
             ""]
    current = None
    for item in data["items"]:
        if item["milestone"] != current:
            current = item["milestone"]
            lines.append("## %s" % current)
            lines.append("")
            lines.append("| ID | Class | Status | Feature | Check | Evidence expected |")
            lines.append("|---|---|---|---|---|---|")
        lines.append("| %s | %s | %s | %s | %s | %s |" % (
            item["id"], item["class"], item["status"],
            item["feature"] or "-",
            item["title"], item["evidence"]))
    lines.append("")
    evidenced = [i for i in data["items"] if i["status"] == "EVIDENCED"]
    lines.append("## Recorded evidence")
    lines.append("")
    if not evidenced:
        lines.append("None yet. Every item starts NOT_EVIDENCED; evidence "
                     "is recorded only with a real artifact, a commit, "
                     "and a device identity.")
    for item in evidenced:
        record = item["evidence_record"]
        lines.append("- %s: `%s` (SHA-256 `%s`), commit `%s`, device %s, "
                     "recorded %s by %s. Outcome: %s" % (
                         item["id"], record["evidence_path"],
                         record["evidence_sha256"], record["commit"],
                         record["device"], record["recorded_at_utc"],
                         record["recorded_by"] or "operator",
                         record["outcome"] or "(not stated)"))
    lines.append("")
    return "\n".join(lines)


def do_mark(data, item_id, evidence_path, commit, device, outcome="",
            notes="", recorded_by="", recorded_at_utc=None):
    """Record evidence for one item. Raises BacklogError on any refusal.
    Mutates the loaded data in place; the caller saves."""
    item = find_item(data, item_id)
    if not SHA_RE.match(commit or ""):
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: --commit must be a 40-char hex SHA "
            "(verified live ref), got %r" % (commit,), 1)
    if not device:
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: --device is required: the identity "
            "of the device/emulator the evidence came from", 1)
    if not evidence_path:
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: --evidence is required: a real "
            "artifact file must exist before an item can be marked", 1)
    if not os.path.isfile(evidence_path):
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: evidence file does not exist or is "
            "not a file: %s" % evidence_path, 1)
    try:
        digest = sha256_file(evidence_path)
    except OSError as exc:
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: cannot read evidence file %s: %s"
            % (evidence_path, exc), 1)
    if recorded_at_utc is None:
        import datetime
        recorded_at_utc = datetime.datetime.now(
            datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    record = {
        "evidence_path": evidence_path,
        "evidence_sha256": digest,
        "commit": commit,
        "device": device,
        "outcome": outcome,
        "notes": notes,
        "recorded_at_utc": recorded_at_utc,
        "recorded_by": recorded_by,
    }
    previous = item.get("evidence_record")
    if previous is not None:
        history = item.setdefault("evidence_history", [])
        history.append(previous)
    item["evidence_record"] = record
    item["status"] = "EVIDENCED"
    item["blocked_reason"] = ""
    return item


def do_block(data, item_id, reason):
    item = find_item(data, item_id)
    if item["status"] == "EVIDENCED":
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: %s already has recorded evidence; "
            "a BLOCKED flag must not hide it" % item_id, 1)
    if not reason:
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: --reason is required to block an item",
            1)
    item["status"] = "BLOCKED"
    item["blocked_reason"] = reason
    return item


def do_unblock(data, item_id):
    item = find_item(data, item_id)
    if item["status"] != "BLOCKED":
        raise BacklogError(
            "DEVICE-BACKLOG FAILURE: %s is %s, not BLOCKED"
            % (item_id, item["status"]), 1)
    item["status"] = "NOT_EVIDENCED"
    item["blocked_reason"] = ""
    return item


def build_parser():
    parser = argparse.ArgumentParser(
        description="Manage the device-evidence backlog "
                    "(docs/validation/device-backlog.json).")
    parser.add_argument("--backlog", default=None,
                        help="backlog JSON path (default: the tree's "
                             "docs/validation/device-backlog.json)")
    sub = parser.add_subparsers(dest="command", required=True)

    p = sub.add_parser("list", help="list items, optionally filtered")
    p.add_argument("--status", choices=list(STATUSES))
    p.add_argument("--class", dest="cls", choices=list(CLASSES))
    p.add_argument("--milestone")
    p.add_argument("--feature")
    p.add_argument("--format", dest="fmt", choices=("table", "json"),
                   default="table")

    p = sub.add_parser("summary", help="count items by status/class/milestone")
    p.add_argument("--format", dest="fmt", choices=("table", "json"),
                   default="table")

    p = sub.add_parser("show", help="show one item in full")
    p.add_argument("item_id")

    p = sub.add_parser("mark", help="record evidence for one item")
    p.add_argument("item_id")
    p.add_argument("--evidence", required=True,
                   help="path to the real artifact file (must exist)")
    p.add_argument("--commit", required=True,
                   help="full 40-char SHA of the build the evidence came from")
    p.add_argument("--device", required=True,
                   help="identity of the device/emulator the evidence came from")
    p.add_argument("--outcome", default="")
    p.add_argument("--notes", default="")
    p.add_argument("--by", dest="recorded_by", default="")

    p = sub.add_parser("block", help="mark one item BLOCKED with a reason")
    p.add_argument("item_id")
    p.add_argument("--reason", required=True)

    p = sub.add_parser("unblock", help="return a BLOCKED item to NOT_EVIDENCED")
    p.add_argument("item_id")

    p = sub.add_parser("render", help="render the backlog as Markdown")
    p.add_argument("--out", default=None,
                   help="write to this file instead of stdout")

    sub.add_parser("validate", help="validate the backlog file and report OK")
    return parser


def main(argv=None):
    args = build_parser().parse_args(argv)
    path = args.backlog or default_backlog_path()
    try:
        if args.command == "validate":
            data = load_backlog(path)
            print("OK: %d item(s), backlog_version %d"
                  % (len(data["items"]), BACKLOG_VERSION))
            return 0
        data = load_backlog(path)
        if args.command == "list":
            items = filter_items(data, status=args.status, cls=args.cls,
                                 milestone=args.milestone,
                                 feature=args.feature)
            if args.fmt == "json":
                print(json.dumps(items, indent=2, ensure_ascii=False))
            else:
                print(format_table(items), end="")
        elif args.command == "summary":
            summary = summarize(data)
            if args.fmt == "json":
                print(json.dumps(summary, indent=2, ensure_ascii=False))
            else:
                print(format_summary_table(summary), end="")
        elif args.command == "show":
            print(format_detail(find_item(data, args.item_id)), end="")
        elif args.command == "mark":
            do_mark(data, args.item_id, args.evidence, args.commit,
                    args.device, outcome=args.outcome, notes=args.notes,
                    recorded_by=args.recorded_by)
            save_backlog(path, data)
            print("Marked %s EVIDENCED (evidence %s, commit %s, device %s)"
                  % (args.item_id, args.evidence, args.commit, args.device))
        elif args.command == "block":
            do_block(data, args.item_id, args.reason)
            save_backlog(path, data)
            print("Marked %s BLOCKED" % args.item_id)
        elif args.command == "unblock":
            do_unblock(data, args.item_id)
            save_backlog(path, data)
            print("Marked %s NOT_EVIDENCED" % args.item_id)
        elif args.command == "render":
            text = render_markdown(data, summarize(data))
            if args.out:
                with open(args.out, "w", encoding="utf-8") as fh:
                    fh.write(text)
            else:
                print(text, end="")
        return 0
    except BacklogError as exc:
        print(str(exc), file=sys.stderr)
        return exc.exit_code


if __name__ == "__main__":
    sys.exit(main())
