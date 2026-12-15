#!/usr/bin/env python3
"""Required NDK compile leg for Ramen Time landings.

Boss decision 2026-12-15: this leg is required before landing, after
main b92064ac proved host-green but not Pixel-buildable
(-Wmisleading-indentation in gameplay/shop_interior_visit.h, introduced
in Living Worcester Phase D1/D2, PRs #320/#321). Host gates missed it
because host CMake enables no -Wall/-Wextra/-Werror, MSVC has no
misleading-indentation warning, g++ does not flag this pattern even
with -Wall, and app/src/main/cpp/native.cpp only compiles in the
ANDROID branch of CMakeLists.txt. Only clang with the native warning
set sees it.

What this leg does, fail-closed:
  1. Finds the pinned NDK r29 clang++ (29.0.14206865, same pin as
     tools/build-native-direct.ps1). Search order: --compiler,
     RAMEN_NDK_CLANGXX, ANDROID_NDK_HOME / ANDROID_NDK_ROOT,
     ANDROID_SDK_ROOT / ANDROID_HOME, %LOCALAPPDATA%\\Android\\Sdk,
     ~/Android/Sdk. If none exists it prints
     NDK_LEG_RESULT=UNAVAILABLE and NATIVE_CLANG_EXIT=127 and exits 2.
     Unavailable is a distinct failure, never a pass.
  2. Negative control: compiles a scratch TU carrying the exact
     misleading-indentation pattern. It MUST be rejected; the result
     is recorded as NATIVE_PROBE_EXIT=1 (rejected) or 0 (vacuous).
  3. Syntax-compiles every source in add_library(ramentime SHARED ...)
     from CMakeLists.txt with --target=aarch64-linux-android29
     -std=c++20 -Wall -Wextra -Werror -fsyntax-only, the warning set
     the Pixel build uses. Source list is parsed, never hand-kept.
  4. Prints NATIVE_CLANG_EXIT=0 only when every source passes, else 1,
     plus NDK_LEG_RESULT=PASS/FAIL. Exit code mirrors that (0/1),
     with 2 reserved for UNAVAILABLE.

Usage:
  python3 tools/ndk-compile-leg.py [--tree <repo root>]
      [--compiler <path to NDK clang++>] [--log <path>]

PC gate path: tools\\run-host-gate.cmd runs this leg and fails the
gate when it fails or is unavailable. The full native link remains
tools\\build-native-direct.ps1; this leg is the smallest reliable
compile check, not a substitute for device proof.
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile

PINNED_NDK = "29.0.14206865"
TARGET = "aarch64-linux-android29"

# The exact pattern that broke the Pixel build: a break indented as if
# it belonged to the inner for/switch, closing the outer switch case.
PROBE_SOURCE = (
    "int ramen_ndk_probe(int x) {\n"
    "  switch (x) {\n"
    "   case 1:\n"
    "    for (int i = 0; i < 3; i++) switch (i) {\n"
    "     case 0: x += 1; break;\n"
    "     default: break;\n"
    "    } break;\n"
    "   case 2: x += 2; break;\n"
    "   default: break;\n"
    "  }\n"
    "  return x;\n"
    "}\n"
)


def compiler_candidates():
    exe = "clang++.exe" if os.name == "nt" else "clang++"
    host = "windows-x86_64" if os.name == "nt" else (
        "darwin-x86_64" if sys.platform == "darwin" else "linux-x86_64")
    rel = os.path.join("toolchains", "llvm", "prebuilt", host, "bin", exe)
    seen = []
    for env in ("ANDROID_NDK_HOME", "ANDROID_NDK_ROOT"):
        if os.environ.get(env):
            seen.append(os.path.join(os.environ[env], rel))
    for env in ("ANDROID_SDK_ROOT", "ANDROID_HOME"):
        if os.environ.get(env):
            seen.append(os.path.join(os.environ[env], "ndk", PINNED_NDK, rel))
    if os.environ.get("LOCALAPPDATA"):
        seen.append(os.path.join(
            os.environ["LOCALAPPDATA"], "Android", "Sdk", "ndk",
            PINNED_NDK, rel))
    seen.append(os.path.join(
        os.path.expanduser("~"), "Android", "Sdk", "ndk", PINNED_NDK, rel))
    return seen


def find_compiler(explicit):
    if explicit:
        return explicit if os.path.isfile(explicit) else None
    if os.environ.get("RAMEN_NDK_CLANGXX"):
        p = os.environ["RAMEN_NDK_CLANGXX"]
        return p if os.path.isfile(p) else None
    for cand in compiler_candidates():
        if os.path.isfile(cand):
            return cand
    return None


def native_sources(tree):
    with open(os.path.join(tree, "CMakeLists.txt"), encoding="utf-8") as f:
        cmake = f.read()
    m = re.search(r"add_library\(\s*ramentime\s+SHARED\s+([^)]*)\)", cmake)
    if not m:
        raise SystemExit("ndk-leg: add_library(ramentime SHARED ...) not "
                         "found in CMakeLists.txt")
    sources = [s for s in m.group(1).split() if s]
    if not sources:
        raise SystemExit("ndk-leg: ramentime source list is empty")
    return sources


def run_compiler(compiler, args):
    return subprocess.run([compiler] + args, capture_output=True, text=True)


def main(argv=None):
    here = os.path.dirname(os.path.abspath(__file__))
    parser = argparse.ArgumentParser(
        description="Required NDK compile leg (fail-closed).")
    parser.add_argument("--tree", default=os.path.dirname(here),
                        help="repo root (default: parent of tools/)")
    parser.add_argument("--compiler",
                        help="explicit path to NDK clang++ (overrides search)")
    parser.add_argument("--log", help="also write all output to this path")
    args = parser.parse_args(argv)
    tree = os.path.abspath(args.tree)

    lines = []

    def emit(line=""):
        print(line, flush=True)
        lines.append(line)

    def finish(code):
        if args.log:
            with open(args.log, "w", encoding="utf-8") as f:
                f.write("\n".join(lines) + "\n")
        return code

    compiler = find_compiler(args.compiler)
    if compiler is None:
        emit("ndk-leg: pinned NDK r29 clang++ (%s) not found; searched "
             "--compiler, RAMEN_NDK_CLANGXX, ANDROID_NDK_HOME/ROOT, "
             "ANDROID_SDK_ROOT/ANDROID_HOME, LOCALAPPDATA Android Sdk, "
             "~/Android/Sdk" % PINNED_NDK)
        emit("ndk-leg: install NDK %s via SDK Manager or set "
             "RAMEN_NDK_CLANGXX; on the PC gate this leg is required "
             "before landing" % PINNED_NDK)
        emit("NDK_LEG_RESULT=UNAVAILABLE")
        emit("NATIVE_CLANG_EXIT=127")
        return finish(2)

    emit("ndk-leg: compiler %s" % compiler)
    ver = run_compiler(compiler, ["--version"])
    emit("ndk-leg: %s" % (ver.stdout.splitlines() or ["<no version>"])[0])

    base_flags = ["--target=" + TARGET, "-std=c++20",
                  "-Wall", "-Wextra", "-Werror", "-fsyntax-only",
                  "-I", tree]

    # Negative control first: if the probe compiles, the leg is vacuous.
    with tempfile.TemporaryDirectory() as tmp:
        probe = os.path.join(tmp, "ndk_probe.cpp")
        with open(probe, "w", encoding="utf-8") as f:
            f.write(PROBE_SOURCE)
        r = run_compiler(compiler, base_flags + [probe])
    if r.returncode == 0:
        emit("ndk-leg: negative-control probe COMPILED; leg is vacuous")
        emit("NATIVE_PROBE_EXIT=0")
        emit("NDK_LEG_RESULT=FAIL")
        emit("NATIVE_CLANG_EXIT=1")
        return finish(1)
    emit("ndk-leg: negative-control probe rejected as required")
    emit("NATIVE_PROBE_EXIT=1")

    sources = native_sources(tree)
    emit("ndk-leg: syntax-compiling %d ramentime sources" % len(sources))
    failures = []
    for rel in sources:
        path = os.path.join(tree, rel)
        if not os.path.isfile(path):
            failures.append(rel)
            emit("ndk-leg: MISSING %s" % rel)
            continue
        r = run_compiler(compiler, base_flags + [path])
        if r.returncode != 0:
            failures.append(rel)
            emit("ndk-leg: FAIL %s" % rel)
            for ln in (r.stderr or r.stdout).splitlines()[:40]:
                emit("  " + ln)
        else:
            emit("ndk-leg: ok %s" % rel)

    if failures:
        emit("ndk-leg: %d of %d sources failed: %s"
             % (len(failures), len(sources), ", ".join(failures)))
        emit("NDK_LEG_RESULT=FAIL")
        emit("NATIVE_CLANG_EXIT=1")
        return finish(1)
    emit("ndk-leg: all %d sources passed -Wall -Wextra -Werror "
         "(%s)" % (len(sources), TARGET))
    emit("NDK_LEG_RESULT=PASS")
    emit("NATIVE_CLANG_EXIT=0")
    return finish(0)


if __name__ == "__main__":
    sys.exit(main())
