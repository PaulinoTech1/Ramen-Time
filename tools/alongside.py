#!/usr/bin/env python3
"""Keep two Ramen Time worktrees off the same files.

The other claim is read live from that worktree: the branch diff against
the merge-base with main, plus staged, unstaged, and untracked paths.
This script writes nothing to either worktree.

  py -3 tools/alongside.py --other <other-worktree>
  py -3 tools/alongside.py --self . --other <other-worktree> --next

Exit 0 when this branch does not touch the other claim.
Exit 1 when a path is in both claims.
Exit 2 when a path or the queue is unusable.

A queued task is free when none of its declared paths equal a claimed
file or contain one. Directory declarations match files underneath them.
build-host/, build/, app/build/, and .gradle/ are not claims.
"""
import argparse
import json
import subprocess
import sys
from pathlib import Path

SKIP_PREFIXES = ("build-host/", "build/", "app/build/", ".gradle/")
MAIN_REFS = ("game/main", "origin/main", "main")


def covers(declared, claimed):
    """True when the two repo paths are the same file or one contains the other."""
    left = declared.replace("\\", "/").strip("/")
    right = claimed.replace("\\", "/").strip("/")
    if not left or not right:
        return False
    return left == right or right.startswith(left + "/") or left.startswith(right + "/")


def skipped(path):
    text = path.replace("\\", "/")
    for prefix in SKIP_PREFIXES:
        root = prefix.rstrip("/")
        if text == root or text.startswith(prefix):
            return True
    return False


def git(repo, args):
    proc = subprocess.run(
        ["git", "-C", str(repo), *args],
        capture_output=True,
    )
    if proc.returncode != 0:
        err = proc.stderr.decode("utf-8", "replace").strip()
        raise RuntimeError(err or "git exited %s" % proc.returncode)
    return proc.stdout


def git_ok(repo, args):
    proc = subprocess.run(
        ["git", "-C", str(repo), *args],
        capture_output=True,
    )
    return proc.returncode == 0, proc.stdout, proc.stderr


def decode_path(raw):
    return raw.decode("utf-8", "surrogateescape").replace("\\", "/")


def status_paths(repo):
    """Porcelain v1 -z paths, including the new name of a rename or copy."""
    raw = git(repo, ["status", "--porcelain=v1", "-z"])
    parts = raw.split(b"\0")
    found = []
    index = 0
    while index < len(parts):
        entry = parts[index]
        index += 1
        if len(entry) < 4:
            continue
        status = entry[:2].decode("ascii", "replace")
        path = decode_path(entry[3:])
        found.append(path)
        if "R" in status or "C" in status:
            if index < len(parts) and parts[index]:
                found.append(decode_path(parts[index]))
            index += 1
    return found


def changed_paths(repo, extra):
    """Paths in a diff, including both sides of a rename or copy.

    `git diff --name-only` keeps only the destination of a rename, so the
    source would look free while the other branch still owns that change.
    """
    raw = git(repo, ["diff", "--name-status", "-z", "--find-renames", *extra])
    parts = raw.split(b"\0")
    found = []
    index = 0
    while index < len(parts):
        status = parts[index]
        index += 1
        if not status:
            continue
        if index >= len(parts) or not parts[index]:
            break
        found.append(decode_path(parts[index]))
        index += 1
        if status[:1] in (b"R", b"C") and index < len(parts) and parts[index]:
            found.append(decode_path(parts[index]))
            index += 1
    return found


def main_ref(repo):
    for ref in MAIN_REFS:
        ok, _, _ = git_ok(repo, ["rev-parse", "--verify", "--quiet", ref])
        if ok:
            return ref
    return None


def claimed_files(repo):
    """Files this worktree is responsible for right now."""
    names = set()
    ref = main_ref(repo)
    if ref is not None:
        base = git(repo, ["merge-base", ref, "HEAD"]).decode().strip()
        if base:
            names.update(changed_paths(repo, ["%s...HEAD" % ref]))
    names.update(changed_paths(repo, ["HEAD"]))
    names.update(changed_paths(repo, ["--cached", "HEAD"]))
    names.update(status_paths(repo))
    return sorted(path for path in names if path and not skipped(path))


def branch_line(repo):
    ok, out, _ = git_ok(repo, ["status", "-sb"])
    if not ok or not out:
        return "(unknown)"
    first = out.decode("utf-8", "replace").splitlines()[0]
    return first[3:].strip() if first.startswith("## ") else first.strip()


def head_line(repo):
    ok, out, _ = git_ok(repo, ["log", "-1", "--oneline"])
    if not ok:
        return "(no commits)"
    return out.decode("utf-8", "replace").strip()


def load_tasks(path):
    data = json.loads(Path(path).read_text(encoding="utf-8"))
    if data.get("version") != 1 or not isinstance(data.get("tasks"), list):
        raise ValueError("queue must be version 1 with a tasks list")
    return data["tasks"]


def blocking(task, other_files):
    declared = task.get("files") or []
    hit = []
    for claimed in other_files:
        if any(covers(path, claimed) for path in declared):
            hit.append(claimed)
    return hit


def pick_next(tasks, other_files):
    for task in tasks:
        if task.get("status") != "open":
            continue
        if not (task.get("files") or []):
            continue
        if not blocking(task, other_files):
            return task
    return None


def report(self_repo, other_repo, queue_path, show_next):
    self_files = claimed_files(self_repo)
    other_files = claimed_files(other_repo)
    self_set = set(self_files)
    overlap = [path for path in other_files if path in self_set]
    lines = [
        "self: %s" % branch_line(self_repo),
        "self head: %s" % head_line(self_repo),
        "other: %s" % branch_line(other_repo),
        "other head: %s" % head_line(other_repo),
        "other claim: %d" % len(other_files),
    ]
    for path in other_files:
        lines.append("  %s" % path)
    if overlap:
        lines.append("overlap: %d" % len(overlap))
        for path in overlap:
            lines.append("  %s" % path)
    else:
        lines.append("overlap: none")
    if show_next:
        if queue_path is None:
            raise ValueError("--next needs a queue file")
        tasks = load_tasks(queue_path)
        chosen = pick_next(tasks, other_files)
        if chosen is None:
            lines.append("next: none free")
        else:
            lines.append("next: %s" % chosen.get("id", "(no id)"))
            title = chosen.get("title")
            if title:
                lines.append("  %s" % title)
    return "\n".join(lines) + "\n", overlap


def emit(text):
    """Write a report as UTF-8 when the console has a buffer.

    Windows PowerShell can reject characters outside the console code
    page if the text is encoded for it. A redirected StringIO has no
    buffer, so tests still capture the text.
    """
    buffer = getattr(sys.stdout, "buffer", None)
    if buffer is None:
        sys.stdout.write(text)
        return
    buffer.write(text.encode("utf-8", "replace"))


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--self", default=".", help="this worktree")
    parser.add_argument("--other", required=True, help="the other agent's worktree")
    parser.add_argument("--queue", help="task queue JSON (default: docs/agents/alongside-queue.json)")
    parser.add_argument("--next", action="store_true", help="print the first free open task")
    args = parser.parse_args(argv)
    self_repo = Path(args.self).resolve()
    other_repo = Path(args.other).resolve()
    for label, path in (("self", self_repo), ("other", other_repo)):
        if not (path / ".git").exists() and not path.exists():
            print("alongside: %s path does not exist: %s" % (label, path), file=sys.stderr)
            return 2
    queue = args.queue
    if queue is None and args.next:
        queue = str(self_repo / "docs" / "agents" / "alongside-queue.json")
    try:
        text, overlap = report(self_repo, other_repo, queue, args.next)
    except (RuntimeError, ValueError, OSError, json.JSONDecodeError) as exc:
        print("alongside: %s" % exc, file=sys.stderr)
        return 2
    emit(text)
    return 1 if overlap else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
