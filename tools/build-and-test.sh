#!/usr/bin/env bash
# build-and-test.sh: fast host build + full regression for Ramen-Time.
#
# Why this exists: hand-compiling each suite with g++ rebuilds everything,
# every time, sequentially. This script uses the repo's own CMakeLists.txt
# with an incremental build directory and runs the suites in parallel.
# The quality gate is unchanged: ALL ctest suites (597 in CMakeLists.txt) must pass, plus the
# profile_bench determinism check. A fast smoke subset is NOT a substitute;
# run this script before reporting anything green.
#
# Usage: ./tools/build-and-test.sh [--clean]
#   --clean  wipe the build directory and configure from scratch.
# Windows users keep using tools/verify-gameplay.ps1.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
JOBS="$(nproc 2>/dev/null || echo 4)"

if [ "${1:-}" = "--clean" ]; then
  rm -rf "$BUILD"
fi

# Configure once; re-runs are no-ops unless CMakeLists.txt changed.
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release >/dev/null

# Incremental parallel build: only changed translation units recompile.
cmake --build "$BUILD" -j"$JOBS"

# Parallel full regression. music_assets already carries a WORKING_DIRECTORY
# in CMakeLists.txt, so it runs from the repo root as it requires.
ctest --test-dir "$BUILD" -j"$JOBS" --output-on-failure

# Determinism + performance smoke check (not a ctest entry).
"$BUILD/profile_bench"

echo "build-and-test: ALL GREEN"
# Why this exists: hand-compiling each suite with g++ rebuilds everything,
# every time, sequentially. This script uses the repo's own CMakeLists.txt
# with an incremental build directory and runs the suites in parallel.
# The quality gate is unchanged: ALL 298 ctest suites must pass, plus the
# profile_bench determinism check. A fast smoke subset is NOT a substitute;
# run this script before reporting anything green.
#
# Usage: ./tools/build-and-test.sh [--clean]
#   --clean  wipe the build directory and configure from scratch.
# Windows users keep using tools/verify-gameplay.ps1.
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="$ROOT/build"
JOBS="$(nproc 2>/dev/null || echo 4)"

if [ "${1:-}" = "--clean" ]; then
  rm -rf "$BUILD"
fi

# Configure once; re-runs are no-ops unless CMakeLists.txt changed.
cmake -S "$ROOT" -B "$BUILD" -DCMAKE_BUILD_TYPE=Release >/dev/null

# Incremental parallel build: only changed translation units recompile.
cmake --build "$BUILD" -j"$JOBS"

# Parallel full regression. music_assets already carries a WORKING_DIRECTORY
# in CMakeLists.txt, so it runs from the repo root as it requires.
ctest --test-dir "$BUILD" -j"$JOBS" --output-on-failure

# Determinism + performance smoke check (not a ctest entry).
"$BUILD/profile_bench"

echo "build-and-test: ALL GREEN"
