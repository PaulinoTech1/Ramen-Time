#!/usr/bin/env python3
"""Self-test for tools/alongside.py. No network and no repo writes."""
import importlib.util
import io
import json
import os
import subprocess
import sys
import tempfile
from contextlib import redirect_stderr, redirect_stdout

HERE = os.path.dirname(os.path.abspath(__file__))
SPEC = importlib.util.spec_from_file_location(
    "alongside", os.path.join(HERE, "alongside.py"))
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)

CHECKS = 0


def check(cond, message):
    global CHECKS
    CHECKS += 1
    if not cond:
        raise SystemExit("FAIL: " + message)


def test_covers():
    check(MODULE.covers("gameplay/world.h", "gameplay/world.h"), "exact path matches")
    check(MODULE.covers("gameplay/scenes/", "gameplay/scenes/elm.h"), "directory covers a file under it")
    check(not MODULE.covers("gameplay/world.h", "gameplay/world.h.bak"), "a longer filename is not the same file")
    check(not MODULE.covers("gameplay/world", "gameplay/world.h"), "a path prefix without a slash does not match")
    check(not MODULE.covers("", "gameplay/world.h"), "an empty declaration matches nothing")


def test_skip():
    check(MODULE.skipped("build-host/app.apk"), "build-host output is not a claim")
    check(MODULE.skipped("app/build/outputs/apk/debug/app-debug.apk"), "gradle output is not a claim")
    check(not MODULE.skipped("app/src/main/cpp/native.cpp"), "source stays a claim")


def test_pick():
    tasks = [
        {"id": "taken", "status": "theirs", "files": ["a.java"]},
        {"id": "blocked", "status": "open", "files": ["gameplay/scenes/"]},
        {"id": "free", "status": "open", "files": ["docs/notes.md"]},
    ]
    other = ["gameplay/scenes/kelley_scene.h", "a.java"]
    chosen = MODULE.pick_next(tasks, other)
    check(chosen is not None and chosen["id"] == "free", "the first open task with a clear path is next")
    check(MODULE.blocking(tasks[1], other) == ["gameplay/scenes/kelley_scene.h"], "a scene file blocks a scenes task")
    check(MODULE.pick_next([tasks[0], tasks[1]], other) is None, "no free task when the rest are taken or blocked")
    blank = {"id": "blank", "status": "open", "files": []}
    check(MODULE.pick_next([blank, tasks[2]], other)["id"] == "free", "a task with no files is not free by omission")


def git_commit(repo, name, body):
    path = os.path.join(repo, name)
    parent = os.path.dirname(path)
    if parent and not os.path.isdir(parent):
        os.makedirs(parent)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(body)
    subprocess.check_call(["git", "-C", repo, "add", name])
    subprocess.check_call(
        ["git", "-C", repo, "-c", "user.email=alongside@example.com",
         "-c", "user.name=alongside", "commit", "-q", "-m", name])


def test_claim():
    with tempfile.TemporaryDirectory() as temp:
        repo = os.path.join(temp, "repo")
        subprocess.check_call(["git", "init", "-q", "-b", "main", repo])
        git_commit(repo, "keep.txt", "base")
        subprocess.check_call(["git", "-C", repo, "branch", "feature"])
        subprocess.check_call(["git", "-C", repo, "switch", "-q", "feature"])
        git_commit(repo, "mine.txt", "branch")
        subprocess.check_call(["git", "-C", repo, "mv", "keep.txt", "moved.txt"])
        subprocess.check_call(
            ["git", "-C", repo, "-c", "user.email=alongside@example.com",
             "-c", "user.name=alongside", "commit", "-q", "-m", "rename"])
        with open(os.path.join(repo, "dirty.txt"), "w", encoding="utf-8") as handle:
            handle.write("dirty")
        host = os.path.join(repo, "build-host")
        os.makedirs(host)
        with open(os.path.join(host, "out.apk"), "w", encoding="utf-8") as handle:
            handle.write("apk")
        claimed = MODULE.claimed_files(repo)
        check("mine.txt" in claimed, "a branch commit is claimed against main")
        check("keep.txt" in claimed, "a rename still claims the source path")
        check("moved.txt" in claimed, "a rename claims the destination path")
        check("dirty.txt" in claimed, "an untracked source file is claimed")
        check(not any(path.startswith("build-host/") for path in claimed), "build-host is ignored")


def test_cli():
    out = io.StringIO()
    err = io.StringIO()
    with redirect_stdout(out), redirect_stderr(err):
        code = MODULE.main(["--other", os.path.join(tempfile.gettempdir(), "alongside-missing-path")])
    check(code == 2, "a missing worktree exits 2")
    check("does not exist" in err.getvalue(), "a missing worktree names the path")
    with tempfile.TemporaryDirectory() as temp:
        repo = os.path.join(temp, "repo")
        subprocess.check_call(["git", "init", "-q", "-b", "main", repo])
        git_commit(repo, "keep.txt", "base")
        subprocess.check_call(["git", "-C", repo, "switch", "-q", "-c", "feature"])
        git_commit(repo, "mine.txt", "branch")
        queue = os.path.join(temp, "queue.json")
        with open(queue, "w", encoding="utf-8") as handle:
            json.dump({"version": 1, "tasks": [
                {"id": "blocked", "status": "open", "files": ["mine.txt"]},
                {"id": "later", "status": "open", "files": ["docs/later.md"]},
            ]}, handle)
        out = io.StringIO()
        err = io.StringIO()
        with redirect_stdout(out), redirect_stderr(err):
            code = MODULE.main(["--self", repo, "--other", repo, "--queue", queue, "--next"])
        check(code == 1, "the same claim on both sides exits 1")
        check("overlap:" in out.getvalue() and "mine.txt" in out.getvalue(), "the overlap names the shared file")
        check("next: later" in out.getvalue(), "a blocked task is skipped for the next free one")
        with redirect_stdout(io.StringIO()), redirect_stderr(err):
            bad = MODULE.main(["--self", repo, "--other", repo, "--queue", os.path.join(temp, "nope.json"), "--next"])
        check(bad == 2, "a missing queue exits 2")


def main():
    test_covers()
    test_skip()
    test_pick()
    test_claim()
    test_cli()
    print("OK %d" % CHECKS)
    return 0


if __name__ == "__main__":
    sys.exit(main())
