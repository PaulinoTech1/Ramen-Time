#!/usr/bin/env bash
# mathadv-baseline.sh: reproduce the Operation Mathematical Advantage
# Phase 0 baseline numbers (docs/validation/mathadv-phase0-baseline.md).
#
# Builds ONLY the mathadv_baseline suite via the repo's CMakeLists.txt
# and runs it, printing the MATHADV lines to stdout. Timings are
# printed, never asserted; counts, digests, and cache invariants are
# asserted, so a non-zero exit means the baseline itself changed shape
# (or broke), not that the machine is slower.
#
# Usage: ./tools/mathadv-baseline.sh [output-file]
#   With no argument, prints to stdout. The full gate remains
#   tools/build-and-test.sh; this script is the single-suite
#   reproducer for the Phase 0 fixtures.
set -euo pipefail
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT"
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release > /dev/null
cmake --build build --target mathadv_baseline_tests -j 2
if [ $# -ge 1 ]; then
  ./build/mathadv_baseline_tests | tee "$1"
else
  ./build/mathadv_baseline_tests
fi
