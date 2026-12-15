#!/usr/bin/env python3
"""Selftest for tools/ndk-compile-leg.py. No NDK required.

Covers: unavailable is distinct (exit 2, UNAVAILABLE, never PASS),
negative-control probe rejection is required, a vacuous compiler
fails, a failing source fails, an all-pass tree passes, and (when a
host clang++ exists) the real misleading-indentation pattern from
gameplay/shop_interior_visit.h is rejected by clang -Werror.
"""

import os
import shutil
import stat
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
LEG = os.path.join(HERE, "ndk-compile-leg.py")
FAILURES = []


def check(cond, name):
    print(("ok   " if cond else "FAIL ") + name)
    if not cond:
        FAILURES.append(name)


def run_leg(tree, compiler=None, env_extra=None):
    env = dict(os.environ)
    for k in ("RAMEN_NDK_CLANGXX", "ANDROID_NDK_HOME", "ANDROID_NDK_ROOT",
              "ANDROID_SDK_ROOT", "ANDROID_HOME", "LOCALAPPDATA"):
        env.pop(k, None)
    env["HOME"] = tree  # keep ~/Android/Sdk search inside the sandbox
    if env_extra:
        env.update(env_extra)
    cmd = [sys.executable, LEG, "--tree", tree]
    if compiler:
        cmd += ["--compiler", compiler]
    r = subprocess.run(cmd, capture_output=True, text=True, env=env)
    return r.returncode, r.stdout + r.stderr


def make_tree(root, sources):
    os.makedirs(root, exist_ok=True)
    with open(os.path.join(root, "CMakeLists.txt"), "w") as f:
        f.write("add_library(ramentime SHARED %s)\n" % " ".join(sources))
    for s in sources:
        p = os.path.join(root, s)
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "w") as f:
            f.write("int ramen_selftest_symbol;\n")


def make_compiler(root, name, body):
    p = os.path.join(root, name)
    with open(p, "w") as f:
        f.write("#!/bin/sh\n" + body)
    os.chmod(p, os.stat(p).st_mode | stat.S_IEXEC)
    return p


def main():
    with tempfile.TemporaryDirectory() as tmp:
        tree = os.path.join(tmp, "tree")
        make_tree(tree, ["app/native.cpp", "gameplay/tu.cpp"])

        # 1. No compiler anywhere: UNAVAILABLE, exit 2, never PASS.
        rc, out = run_leg(tree)
        check(rc == 2, "unavailable exits 2")
        check("NDK_LEG_RESULT=UNAVAILABLE" in out, "unavailable marker")
        check("NATIVE_CLANG_EXIT=127" in out, "unavailable clang exit 127")
        check("NDK_LEG_RESULT=PASS" not in out, "unavailable never passes")

        # 2. Explicit missing compiler: also UNAVAILABLE.
        rc, out = run_leg(tree, compiler=os.path.join(tmp, "nope"))
        check(rc == 2 and "UNAVAILABLE" in out, "missing --compiler unavailable")

        # 3. Vacuous compiler (accepts everything incl. probe): FAIL.
        vacuous = make_compiler(
            tmp, "vacuous-clang++",
            'if [ "$1" = "--version" ]; then echo "fake clang 1"; exit 0; fi\n'
            "exit 0\n")
        rc, out = run_leg(tree, compiler=vacuous)
        check(rc == 1, "vacuous compiler exits 1")
        check("NATIVE_PROBE_EXIT=0" in out, "vacuous probe recorded")
        check("NDK_LEG_RESULT=FAIL" in out, "vacuous leg fails")

        # 4. Good compiler: rejects probe, accepts sources: PASS.
        good = make_compiler(
            tmp, "good-clang++",
            'if [ "$1" = "--version" ]; then echo "fake clang 1"; exit 0; fi\n'
            'for a in "$@"; do case "$a" in *ndk_probe*) '
            'echo "error: misleading indentation" >&2; exit 1;; esac; done\n'
            "exit 0\n")
        rc, out = run_leg(tree, compiler=good)
        check(rc == 0, "good compiler exits 0")
        check("NATIVE_PROBE_EXIT=1" in out, "probe rejection recorded")
        check("NATIVE_CLANG_EXIT=0" in out, "clang exit 0 recorded")
        check("NDK_LEG_RESULT=PASS" in out, "leg passes")

        # 5. Source failure: FAIL with the source named.
        bad = make_compiler(
            tmp, "bad-clang++",
            'if [ "$1" = "--version" ]; then echo "fake clang 1"; exit 0; fi\n'
            'for a in "$@"; do case "$a" in *ndk_probe*) exit 1;; '
            '*tu.cpp) echo "error: boom" >&2; exit 1;; esac; done\n'
            "exit 0\n")
        rc, out = run_leg(tree, compiler=bad)
        check(rc == 1 and "NDK_LEG_RESULT=FAIL" in out, "source failure fails")
        check("gameplay/tu.cpp" in out, "failing source named")

        # 6. Missing source file: FAIL, never skipped silently.
        os.remove(os.path.join(tree, "gameplay", "tu.cpp"))
        rc, out = run_leg(tree, compiler=good)
        check(rc == 1 and "MISSING gameplay/tu.cpp" in out,
              "missing source fails closed")

        # 7. Real clang, when present, rejects the exact pattern.
        clang = shutil.which("clang++") or "/usr/lib/llvm-23/bin/clang++"
        if os.path.isfile(clang):
            make_tree(tree, ["app/native.cpp"])
            rc, out = run_leg(tree, compiler=clang)
            check("NATIVE_PROBE_EXIT=1" in out,
                  "real clang rejects misleading-indentation probe")
        else:
            print("skip real-clang probe (no clang++ on this host)")

    if FAILURES:
        print("ndk-compile-leg-selftest: %d FAILURES" % len(FAILURES))
        return 1
    print("ndk-compile-leg-selftest: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
